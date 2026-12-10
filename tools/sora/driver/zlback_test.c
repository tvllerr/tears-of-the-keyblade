// Host test of tools/sora/driver/sora_totk_zlback.h's pure part (the ZL give-back gate), no game.
// Build + run: sh tools/sora/driver/zlback_test.sh [verb table, default D:/SoraBotW/sb/s318/totk/ghidra/verbs143.txt]
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define SORA_ZLB_HOST
#include "sora_totk_zlback.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { g_n++; if (!(c)) { g_fail++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

enum { V_WALK = 1, V_JUMP = 13, V_SURF = 30, V_FALL = 33, V_WAIT = 40, V_USP = 61, V_LOCKWAIT = 65, V_GUARDKEEP = 248 };

// the verb table (index name per line, '#' comments): every name this gate uses must be TotK's own for that number
static int verb_table_check(const char *path) {
    FILE *f = fopen(path, "r");
    if (!f) { printf("note: no verb table at %s (names not checked)\n", path); return 0; }
    static char names[300][48];
    char line[200];
    int n = 0;
    while (fgets(line, sizeof line, f)) {
        int i;
        unsigned hx;
        char nm[48];
        if (line[0] == '#' || sscanf(line, "%d 0x%x %47s", &i, &hx, nm) != 3 || i < 0 || i >= 300) continue;
        snprintf(names[i], sizeof names[i], "%s", nm), n = i + 1 > n ? i + 1 : n;
    }
    fclose(f);
    int checked = 0;
    for (int v = 0; v < 300; v++) {
        const char *s = zlb_shield_verb(v);
        if (!s) continue;
        checked++;
        CHECK(v < n && !strcmp(names[v], s), "verb %d: gate says %s, the table %s", v, s, v < n ? names[v] : "(none)");
    }
    CHECK(!strcmp(names[ZLB_VERB_ABILITY], "UseSpecialPower"), "verb 61 is %s", names[ZLB_VERB_ABILITY]);
    // plain free-play verbs never give ZL back (Sora's lock-on works there)
    static const char *const plain[] = {"None", "Walk", "Run", "Jump", "Fall", "Land", "Wait", "Glide", "ParasailGlide", "Climb",
                                        "Swim", "Crouch", "Dash", "BasicAttack", "InterruptSmallHit"};
    for (unsigned k = 0; k < sizeof plain / sizeof *plain; k++)
        for (int v = 0; v < n; v++)
            if (!strcmp(names[v], plain[k])) CHECK(!zlb_shield_verb(v) && v != ZLB_VERB_ABILITY, "plain verb %d %s gives ZL back", v, plain[k]);
    printf("verb table %s: %d entries, %d shield verbs checked\n", path, n, checked);
    return checked;
}

int main(int argc, char **argv) {
    ZlBack z;
    // ---- key off: nothing ever changes (= the driver before zlback: ZL always Sora's)
    memset(&z, 0, sizeof z);
    CHECK(zlb_step(&z, false, true, V_USP, true, 0.0f, 0.5f) == 0 && !z.given, "key off: an ability gives nothing");
    CHECK(zlb_step(&z, false, false, V_SURF, true, 0.0f, 0.5f) == 0 && !z.given && !z.press_totk, "key off: a surf gives nothing");

    // ---- plain free play: ZL stays Sora's, also held (the lock-on's own press)
    memset(&z, 0, sizeof z);
    CHECK(zlb_step(&z, true, false, V_WALK, false, 0.0f, 0.5f) == 0 && !z.given, "walk: Sora's");
    CHECK(zlb_step(&z, true, false, V_WAIT, true, 0.0f, 0.5f) == 0 && !z.given, "ZL held in free play is Sora's lock-on, no give-back");
    CHECK(zlb_step(&z, true, false, V_JUMP, false, 0.0f, 0.5f) == 0 && !z.given, "jump: Sora's");

    // ---- an ability (abilcmd's busy flag): given while busy, back when it ends with ZL up
    memset(&z, 0, sizeof z);
    CHECK(zlb_step(&z, true, true, V_WAIT, false, 0.0f, 0.5f) == 1 && z.given && z.gives == 1, "ability: give-back");
    CHECK(!z.press_totk, "the read of the give-back update ran under the old block: its press is still Sora's");
    CHECK(!strcmp(z.why, "Link's ability in use"), "why = %s", z.why);
    CHECK(zlb_step(&z, true, true, V_WAIT, false, 0.0f, 0.5f) == 0 && z.given && z.press_totk, "ability goes on: TotK's, its presses TotK's");
    CHECK(zlb_step(&z, true, false, V_WAIT, false, 0.0f, 0.5f) == -1 && !z.given && z.takes == 1, "ability over, ZL up: take-back");
    CHECK(z.press_totk, "the take-back update's read was still TotK's");
    CHECK(zlb_step(&z, true, false, V_WAIT, false, 0.0f, 0.5f) == 0 && !z.press_totk, "then presses are Sora's again");

    // ---- verb 61 alone (no abilcmd flag): given
    memset(&z, 0, sizeof z);
    CHECK(zlb_step(&z, true, false, V_USP, false, 0.0f, 0.5f) == 1 && !strcmp(z.why, "UseSpecialPower"), "verb 61 gives ZL back");
    CHECK(zlb_step(&z, true, false, V_WALK, false, 0.0f, 0.5f) == -1, "walk after it: taken back");

    // ---- fusing onto a shield: Fuse in use + ZL held, Fuse ends while the shield stays up (held), then let go
    memset(&z, 0, sizeof z);
    CHECK(zlb_step(&z, true, true, V_WAIT, false, 0.0f, 0.5f) == 1, "Fuse in use: given");
    CHECK(zlb_step(&z, true, true, V_LOCKWAIT, true, 0.0f, 0.5f) == 0 && z.given, "ZL held during Fuse (shield as target): TotK's");
    CHECK(zlb_step(&z, true, false, V_LOCKWAIT, true, 0.0f, 0.5f) == 0 && z.given && !strcmp(z.why, "LockOnWait"), "Fuse done, shield up (LockOnWait): TotK's");
    CHECK(zlb_step(&z, true, false, V_WALK, true, 0.0f, 0.5f) == 0 && z.given && !strcmp(z.why, "ZL still held"), "other verb but ZL held: kept (no shield drop mid-hold)");
    CHECK(zlb_step(&z, true, false, V_WALK, false, 0.0f, 0.5f) == -1 && !z.given, "ZL let go: back to Sora");

    // ---- shield surf: Surf gives, the fall after it with ZL up takes back
    memset(&z, 0, sizeof z);
    CHECK(zlb_step(&z, true, false, V_SURF, false, 0.0f, 0.5f) == 1 && !strcmp(z.why, "Surf"), "Surf gives");
    CHECK(zlb_step(&z, true, false, V_SURF, false, 0.0f, 0.5f) == 0, "Surf goes on");
    CHECK(zlb_step(&z, true, false, V_FALL, false, 0.0f, 0.5f) == -1, "Fall after the surf, ZL up: taken back");

    // ---- holding the shield / guard reactions
    for (int v = 160; v <= 165; v++) {
        memset(&z, 0, sizeof z);
        CHECK(zlb_step(&z, true, false, v, true, 0.0f, 0.5f) == 1, "guard reaction verb %d gives", v);
    }
    memset(&z, 0, sizeof z);
    CHECK(zlb_step(&z, true, false, V_GUARDKEEP, true, 0.0f, 0.5f) == 1 && !strcmp(z.why, "GuardKeep"), "GuardKeep gives");

    // ---- key turned off while given: taken back at once (held or not)
    memset(&z, 0, sizeof z);
    zlb_step(&z, true, true, V_WAIT, true, 0.0f, 0.5f);
    CHECK(zlb_step(&z, false, true, V_WAIT, true, 0.0f, 0.5f) == -1 && !z.given, "key off while given: back");

    // ---- a rest: everything starts over
    memset(&z, 0, sizeof z);
    zlb_step(&z, true, true, V_WAIT, false, 0.0f, 0.5f);
    zlb_step(&z, true, true, V_WAIT, false, 0.0f, 0.5f);
    zlb_reset(&z);
    CHECK(!z.given && !z.press_totk, "reset clears");
    CHECK(zlb_step(&z, true, true, V_WAIT, false, 0.0f, 0.5f) == 1 && z.gives == 2, "after a rest the next ability gives again (counted)");

    // ---- (user s321) hold ZL = TotK's shield; a tap stays Sora's lock-on
    zlb_reset(&z);
    CHECK(zlb_step(&z, true, false, V_WAIT, true, 0.10f, 0.5f) == 0 && !z.given, "hold: a tap (0.1 s) stays Sora's");
    CHECK(zlb_step(&z, true, false, V_WAIT, true, 0.49f, 0.5f) == 0 && !z.given, "hold: 0.49 s still Sora's");
    CHECK(zlb_step(&z, true, false, V_WAIT, true, 0.50f, 0.5f) == 1 && z.given && !strcmp(z.why, "ZL held (shield)"), "hold: 0.5 s -> TotK");
    CHECK(zlb_step(&z, true, false, V_LOCKWAIT, true, 1.20f, 0.5f) == 0 && z.given, "hold: shield up (verb 65) kept");
    CHECK(zlb_step(&z, true, false, V_WAIT, false, 0.0f, 0.5f) == -1 && !z.given, "hold: let go -> back to Sora");
    CHECK(zlb_step(&z, true, false, V_WAIT, true, 2.0f, 0.0f) == 0 && !z.given, "hold rule off (0): a long hold stays Sora's");
    CHECK(zlb_step(&z, false, false, V_WAIT, true, 2.0f, 0.5f) == 0 && !z.given, "key off: a long hold stays Sora's");

    // ---- (s324 tfix) the pass: a held ZL the exe still keeps from TotK is handed over only while given
    CHECK(ZLPASS_DEFAULT, "pass: compiled default ON (s324 main lab z2m PASS)");
    CHECK(!zlb_pass(false, true, true, true), "pass key off: never (= the driver before s324)");
    CHECK(zlb_pass(true, true, true, true), "pass: given + held + kept by the exe -> inject");
    CHECK(!zlb_pass(true, false, true, true), "pass: not given (Sora's lock-on hold) -> no inject");
    CHECK(!zlb_pass(true, true, false, true), "pass: ZL up -> no inject (the pass ends with the let-go)");
    CHECK(!zlb_pass(true, true, true, false), "pass: ZL not kept (pressed after the give-back: TotK has it) -> no inject");
    {   // the hold sequence of run z1 (tap stays Sora's, 0.5 s -> TotK + pass, let go -> back, no pass)
        ZlBack h;
        memset(&h, 0, sizeof h);
        zlb_step(&h, true, false, V_WAIT, true, 0.1f, 0.5f);
        CHECK(!zlb_pass(true, h.given, true, true), "pass: 0.1 s hold (Sora's) -> none");
        zlb_step(&h, true, false, V_WAIT, true, 0.5f, 0.5f);
        CHECK(zlb_pass(true, h.given, true, true), "pass: 0.5 s hold given -> inject");
        zlb_step(&h, true, false, V_LOCKWAIT, true, 1.5f, 0.5f);
        CHECK(zlb_pass(true, h.given, true, true), "pass: shield up, still held -> inject renewed");
        zlb_step(&h, true, false, V_LOCKWAIT, false, 0.0f, 0.5f);
        CHECK(h.given && !zlb_pass(true, h.given, false, false), "pass: let go in verb 65 -> still TotK's (shield verb), no inject");
        zlb_step(&h, true, false, V_WAIT, false, 0.0f, 0.5f);
        CHECK(!h.given && !zlb_pass(true, h.given, false, false), "pass: shield down -> back to Sora, no inject");
    }

    int vt = verb_table_check(argc > 1 ? argv[1] : "D:/SoraBotW/sb/s318/totk/ghidra/verbs143.txt");
    printf("zlback_test: %d checks, %d failed (verb table: %d shield verbs)\n", g_n, g_fail, vt);
    return g_fail != 0;
}
