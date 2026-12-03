// Host test of tools/sora/driver/sora_totk_dream.h's pure part (LoK's Dream Weapon picker state machine, the panel, the
// sidecar member read), no game. Build + run: sh tools/sora/driver/dream_test.sh
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define SORA_DREAM_HOST
#include "sora_totk_dream.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { g_n++; if (!(c)) { g_fail++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

#define BA (1ull << 3)   // KH2 layout: Circle = Y
#define BB (1ull << 2)   // Cross = X
static DrCore fresh(int gu) {
    DrCore d;
    memset(&d, 0, sizeof d);
    d.pick = d.giveup = -1, d.gu_on = gu, d.btn_a = BA, d.btn_b = BB;
    drc_open(&d);
    return d;
}
// the test aid's sequence (sora_totk_dream.h DREAM_TEST_SEQ): returns presses taken until done (or -1)
static int run_seq(DrCore *d, const char *seq, double *t) {
    const char *se;
    for (int i = 0; seq[i]; i++) {
        *t += 0.7;
        if (drc_press(d, seq[i] == 'A' ? d->btn_a : DREAM_BTN_DOWN, *t, &se)) return i + 1;
    }
    return -1;
}

int main(void) {
    const char *se;
    double t = 0;
    // ---- LoK constants
    CHECK(DREAM_L_ROW == 0 && DREAM_L_DESC == 3 && DREAM_L_ASK == 9 && DREAM_L_NO == 12 && DREAM_L_YES == 13 && DREAM_L_GOT == 14,
          "dream.bin label ids = LoK SORA_DREAM_L_*");
    CHECK(DREAM_BTN_UP == 1ull << 13 && DREAM_BTN_DOWN == 1ull << 15, "d-pad up / down = HidNpadButton 13 / 15");
    CHECK(DREAM_WAIT_DEF == 3.0 && DREAM_GOT_HOLD == 3.0, "LoK's 90 presents at 30 a second");

    // ---- open: LIST of three, the panel = the cursor weapon's two examine lines
    DrCore d = fresh(0);
    CHECK(d.st == DR_LIST && d.nrows == 3 && d.cur == 0, "open: LIST, 3 rows, cursor 0");
    int nt, nr, cur;
    int16_t tx[4], rw[4];
    drc_panel(&d, &nt, tx, &nr, rw, &cur);
    CHECK(nt == 2 && tx[0] == 3 && tx[1] == 4 && nr == 3 && rw[0] == 0 && rw[2] == 2 && cur == 0, "LIST panel: sword's lines");
    drc_press(&d, DREAM_BTN_DOWN, t, &se);
    drc_panel(&d, &nt, tx, &nr, rw, &cur);
    CHECK(d.cur == 1 && tx[0] == 5 && tx[1] == 6 && se && !strcmp(se, "cursor"), "down: shield's lines, cursor SE");
    drc_press(&d, DREAM_BTN_UP, t, &se), drc_press(&d, DREAM_BTN_UP, t, &se);
    CHECK(d.cur == 2, "up wraps to staff");
    drc_press(&d, BB, t, &se);
    CHECK(d.st == DR_LIST && se && !strcmp(se, "error"), "B in LIST: error SE, the choice can't be skipped");

    // ---- ASK: "Not really." / B = back on that weapon; "You bet it is!" = pick
    drc_press(&d, BA, t, &se);
    CHECK(d.st == DR_ASK && d.w == 2 && d.cur == 0, "A: ask about staff, cursor on Not really.");
    drc_panel(&d, &nt, tx, &nr, rw, &cur);
    CHECK(nt == 1 && tx[0] == 11 && nr == 2 && rw[0] == 12 && rw[1] == 13, "ASK panel: staff's question + No / Yes");
    drc_press(&d, BA, t, &se);
    CHECK(d.st == DR_LIST && d.cur == 2 && d.pick == -1 && !strcmp(se, "cancel"), "Not really.: back to LIST on staff");
    drc_press(&d, BA, t, &se), drc_press(&d, BB, t, &se);
    CHECK(d.st == DR_LIST && d.cur == 2 && d.pick == -1, "B in ASK: back to LIST");
    drc_press(&d, BA, t, &se), drc_press(&d, DREAM_BTN_DOWN, t, &se);
    bool done = drc_press(&d, BA, t = 10, &se);
    CHECK(!done && d.st == DR_GOT && d.pick == 2 && d.changed, "You bet it is!: staff picked -> GOT");
    drc_panel(&d, &nt, tx, &nr, rw, &cur);
    CHECK(nt == 1 && tx[0] == 16 && nr == 0 && cur == -1, "GOT panel: the mystic's line, no rows");
    CHECK(!drc_press(&d, 0, 12.9, &se) && d.st == DR_GOT, "GOT stays under 3 s");
    CHECK(drc_press(&d, 0, 13.0, &se) && d.st == DR_OFF, "GOT: 3 s -> done (no give-up step, LoK default)");
    CHECK(!drc_press(&d, BA, 14, &se) && d.pick == 2, "closed: presses do nothing");

    // ---- the test aid's sequence, no give-up step: sword after 3 presses + A
    d = fresh(0), t = 0;
    CHECK(run_seq(&d, DREAM_TEST_SEQ, &t) == 4 && d.pick == 0 && d.giveup == -1, "ADAA: sword picked, closed by A in GOT");

    // ---- with the give-up step (LoK dreamgu 1): the whole sequence = sword picked, staff given up
    d = fresh(1), t = 0;
    CHECK(run_seq(&d, DREAM_TEST_SEQ, &t) == 7 && d.pick == 0 && d.giveup == 2, "ADAADAA: picked sword, gave up staff");
    d = fresh(1), t = 0;
    run_seq(&d, "ADAA", &t);
    CHECK(d.st == DR_GLIST && d.nrows == 2 && d.rows[0] == 1 && d.rows[1] == 2, "GLIST: shield + staff");
    drc_press(&d, BA, t, &se);
    CHECK(d.st == DR_GASK && d.w == 1, "GASK about shield");
    drc_press(&d, DREAM_BTN_DOWN, t, &se), drc_press(&d, BA, t, &se);
    CHECK(d.st == DR_GLIST && d.cur == 0 && d.giveup == -1, "You bet it is! in GASK: back to GLIST on shield");
    drc_press(&d, BA, t, &se);
    CHECK(drc_press(&d, BB, t, &se) && d.giveup == 1, "B in GASK gives it up (LoK's code)");

    // ---- a new pick clears a give-up of the same weapon (LoK)
    d = fresh(0), d.giveup = 1, t = 0;
    run_seq(&d, "DADA", &t);
    CHECK(d.pick == 1 && d.giveup == -1, "picked the given-up weapon: give-up cleared");

    // ---- growth column + names + the sidecar members
    CHECK(drc_col(-1) == 0 && drc_col(0) == 0 && drc_col(1) == 1 && drc_col(2) == 2 && drc_col(7) == 0, "column: no pick = sword");
    CHECK(!strcmp(drc_str(-1), "-") && !strcmp(drc_str(1), "shield"), "names");
    int w = 9;
    const char *js = "{\"v\":1,\"exp\":0,\"dream\":\"shield\",\"dream_giveup\":\"-\"}";
    CHECK(drc_json(js, "dream", &w) && w == 1, "sidecar dream = shield");
    CHECK(drc_json(js, "dream_giveup", &w) && w == -1, "sidecar dream_giveup - = none");
    CHECK(!drc_json("{\"v\":1}", "dream", &w), "no member = false (the pick is kept)");
    CHECK(drc_json("{\"dream\":\"-\"}", "dream", &w) && w == -1, "dream - = forgotten");
    CHECK(drc_json("{\"dream\":\"staff\"}", "dream", &w) && w == 2, "staff");
    CHECK(drc_json("{\"dream\":\"swordx\"}", "dream", &w) && w == -1, "unknown name = none");

    // (s321 zipfix, prezip P1) the picker only with a panel the exe can draw
    CHECK(drc_panel_ok(1, 1, 0) && drc_panel_ok(1, 0, 0), "exe: dream.bin loaded / not tried yet (its first draw loads it) = may open");
    CHECK(!drc_panel_ok(1, -1, 1), "exe says never (no dream / cmd / hud bake) = no picker, whatever the file");
    CHECK(drc_panel_ok(1, -2, 1) && !drc_panel_ok(1, -2, -1) && !drc_panel_ok(1, -2, 0), "old exe: the file test decides");
    CHECK(drc_panel_ok(0, -1, -1) && drc_panel_ok(0, -2, -1), "TOTK_SORA_DREAM_READY=0 = as before (opens)");
    printf("dream_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
