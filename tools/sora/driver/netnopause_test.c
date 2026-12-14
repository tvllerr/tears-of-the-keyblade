// Host test of tools/sora/driver/sora_totk_netnopause.h (s332 tnopause: "menus don't pause" in co-op): its pure core, LoK's
// sora_nopause.h core (NP_HOST) and the logic itself (TNOP_HOST) against a FAKE exe (fake_pause: the ops + ledger of
// runtime/sora_pause_win.c over one fake count) and a fake game (flags, screens, room, pad). No game.
// Rows for review332d F1c (key 0 after a put-back, net off, unload + a new copy, a count of 2), F2 (start rule), F3/S7
// (run), the close's window (F1a) and the heal (F1b).
// Build + run: sh tools/sora/driver/netnopause_test.sh [out dir]
#include <stdio.h>
#include <string.h>

static char g_last_log[400];
static int g_logs;
#define LOG(...) (snprintf(g_last_log, sizeof g_last_log, __VA_ARGS__), g_logs++, printf("   log: %s\n", g_last_log))
#define TNOP_HOST 1
#include "sora_totk_netnopause.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { g_n++; if (!(c)) { g_fail++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static NpWhy decide(uint32_t ps, bool active) {
    NpIn in = {.key = true, .exe_ok = true, .room = true, .active = active, .ps = ps};
    return np_decide(&in);
}

// ---- the fake exe (runtime/sora_pause_win.c's rules) + game
static struct {
    int count, others;           // the menu type's count, other types with a count
    uint32_t ledger;             // survives a "hot reload" (the exe's statics)
    int calls_pm;                // ops that touched the PauseMgr (READ / TAKE / PUT / HEAL)
    int calls_any;
    unsigned flags;
    const char *screens;
    bool room, dead, link;
    float hour;
    int owner;
    uint64_t held;
    int move_offs;
    unsigned upd;
    bool read_fail;              // (review333b D4d) a READ the exe refuses
    int surv_mask, surv_sets, surv_n, surv_what, ko_n;   // (D2) the exe's survive clamp + the KO owners' seen count
    // (s334 tnopause3) the freeze types + test knobs
    int edc, edcc;               // EDC / EDCC counts (ours + an event's)
    bool old_exe;                // an exe before s334: ops 6..8 = -1 without filling *o
    bool refuse_edc_unhold;      // (s334 tfollow334) EDC's UNHOLD = -1 (its count read above 8 / entry not found)
    bool refuse_edcc;            // EDCC's HOLD = -1 (a check failed)
    int cas_lose_edcc;           // EDCC's next n compare-exchanges lose (the count moved)
    int verb;
    char seq[256];               // the op letters in order: T take, P put, H heal, h hold, u unhold
    int ops_frz;                 // HOLD / UNHOLD calls
} F;
static void seq_add(char ch) { size_t n = strlen(F.seq); if (n + 1 < sizeof F.seq) F.seq[n] = ch, F.seq[n + 1] = 0; }
// the exe's sora_totk_pause over 4 entries, with runtime/sora_pause.h's own op rules (review334e 6: one copy of the rules)
static int fake_pause(uint32_t hash, int op, SoraTotkPause *o) {
    F.calls_any++;
    SoraTotkPause r = {.count = -1};
    if (op == SORA_PAUSE_LEDGER || op == SORA_PAUSE_SETTLE) {
        if (op == SORA_PAUSE_SETTLE) F.ledger &= ~SORA_PAUSE_TAKEN;
        r.ledger = F.ledger, *o = r;
        return 1;
    }
    if (op < SORA_PAUSE_READ || op > SORA_PAUSE_HOLDS || (F.old_exe && op > SORA_PAUSE_HEAL)) return -1;   // (before s334: no fill)
    if (op == SORA_PAUSE_UNHOLD && hash == SORA_PAUSE_EDC && F.refuse_edc_unhold) return -1;
    F.calls_pm++;
    if (op == SORA_PAUSE_HOLD || op == SORA_PAUSE_UNHOLD) F.ops_frz++;
    if (op == SORA_PAUSE_READ && F.read_fail) { r.ledger = F.ledger, *o = r; return -1; }   // (the exe fills the ledger on every return)
    SoraPauseEnt e[4] = {{SORA_PAUSE_MENU, {1, 0, 0}, (uint32_t)F.count}, {SORA_PAUSE_EDC, {2, 0, 0}, (uint32_t)F.edc},
                         {SORA_PAUSE_EDCC, {4, 0, 0}, (uint32_t)F.edcc}, {0x90ddf88bu, {8, 0, 0}, (uint32_t)F.others}};
    uint32_t raw = F.count || F.edc || F.edcc || F.others;
    if (op == SORA_PAUSE_HOLDS) { r.count = F.edc, r.others = F.edcc, r.ledger = F.ledger, *o = r; return 1; }
    int i = hash == SORA_PAUSE_MENU ? 0 : hash == SORA_PAUSE_EDC ? 1 : hash == SORA_PAUSE_EDCC ? 2 : -1, res = -1;
    if (i >= 0) {
        uint32_t c = e[i].count, want, to;
        int p = sora_pause_plan(hash, op, c, F.ledger, &want, &to);
        if (p == 1 && hash == SORA_PAUSE_EDCC && op == SORA_PAUSE_HOLD && F.refuse_edcc) p = -1;
        if (p == 1 && hash == SORA_PAUSE_EDCC && F.cas_lose_edcc > 0) F.cas_lose_edcc--, res = 0;
        else if (p == 1) c = to, res = 1;
        else res = p == 2 ? 1 : p;
        F.ledger = sora_pause_ledger_after(hash, op, res, c, F.ledger);
        e[i].count = c, r.count = (int32_t)c;
        if (i == 0) F.count = (int)c;
        if (i == 1) F.edc = (int)c;
        if (i == 2) F.edcc = (int)c;
        if (res == 1 && op != SORA_PAUSE_READ) seq_add(op == SORA_PAUSE_TAKE ? 'T' : op == SORA_PAUSE_PUT ? 'P' : op == SORA_PAUSE_HEAL ? 'H' : op == SORA_PAUSE_HOLD ? 'h' : 'u');
    }
    sora_pause_view(e, 4, hash, F.ledger, raw, &r.others, &r.stopped);
    r.ledger = F.ledger, *o = r;
    return res;
}
static int f_verb(void) { return F.verb; }
static unsigned f_flags(void) { return F.flags; }
static int f_screens(char *out, int n) { snprintf(out, (size_t)n, "%s", F.screens ? F.screens : ""); return (int)strlen(out); }
static bool f_room(void) { return F.room; }
static bool f_dead(void) { return F.dead; }
static float f_hour(void) { return F.hour; }
static int f_owner(void) { return F.owner; }
static uint64_t f_held(int o) { (void)o; return F.held; }
static void f_move_off(void) { F.move_offs++; }
static bool f_link(float p[3]) { p[0] = 1, p[1] = 2, p[2] = 3; return F.link; }
static unsigned f_upd(void) { return F.upd; }
static void f_surv_set(int m) { F.surv_mask = m, F.surv_sets++; }
static int f_surv_count(int *what) { if (what) *what = F.surv_what; return F.surv_n; }
static void f_ko_taken(int n) { F.ko_n = n; }
static void clamp_save(void) { if (F.surv_mask & 4) F.surv_n++, F.surv_what = 3; }   // (a fatal hit, the clamp armed)

#define S_PLAY "BalloonMessage_00 EnemyInfo_00 PlayerStatus3D_00 PlayerStatus_00"
#define S_PAUSE "BalloonMessage_00 EnemyInfo_00 PauseMenuBG_00 Pouch_00 PauseMenuOverlay_00 BoxCursor_00"
#define S_MAP "BalloonMessage_00 EnemyInfo_00 PauseMenuBG_00 AppMenuBG_00 AppMap_00 AppMenuOverlay_00"
#define S_QUICK "BalloonMessage_00 EnemyInfo_00 PlayerStatus_00 ShortCutBG_00 ShortCut_00"
#define S_SHOP "BalloonMessage_00 ShopMenu_00"

// a fresh DLL copy (the exe's ledger and the game stay)
static void new_copy(void) {
    memset(&TNOP, 0, sizeof TNOP);
    TNOP.io = (TnopIo){.pause = fake_pause, .flags = f_flags, .screens = f_screens, .room = f_room, .dead = f_dead, .hour = f_hour,
                       .pad_owner = f_owner, .pad_held = f_held, .move_off = f_move_off, .link_pos = f_link, .updates = f_upd,
                       .surv_set = f_surv_set, .surv_count = f_surv_count, .ko_taken = f_ko_taken, .verb = f_verb};
    g_tnop_key = 1, g_tnop_log = 0, g_tnop_freeze = 1;
}
static void fresh_game(void) {
    memset(&F, 0, sizeof F);
    F.screens = S_PLAY, F.room = F.link = true, F.hour = 12, F.owner = NP_PAD_BOTW;
}
static uint64_t g_now = 1000;
static int g_key_at_start = -1;   // (s336 tnop5) g_tnop_key's compiled start value
static bool tick(void) {   // one mod tick: the heal, then LoK net_frame's np_frame
    g_now += 16;
    tnop_always(g_now);
    float feet[3];
    return tnop_frame(g_now, feet);
}
static void open_menu(const char *scr, unsigned fl) { F.count++, F.screens = scr, F.flags = fl; }
// TotK's close: release(menu) (never below 0), request(close type) back to back, the screen a tick later, then the close type goes
static void close_release(void) { if (F.count > 0) F.count--; F.others++; }
static void close_done(void) { F.others--, F.screens = S_PLAY, F.flags = 0; }

int main(void) {
    g_key_at_start = g_tnop_key;   // (s336 tnop5: before any section changes it)
    // ---- core: screens, TotK's state -> LoK's value
    CHECK(tnop_scr_kind(S_PAUSE) == TNOP_SCR_MENU, "pause menu");
    CHECK(tnop_scr_kind(S_MAP) == TNOP_SCR_MENU, "map");
    CHECK(tnop_scr_kind(S_QUICK) == TNOP_SCR_QUICK, "quick menu");
    CHECK(tnop_scr_kind(S_PLAY) == TNOP_SCR_NONE && tnop_scr_kind(S_SHOP) == TNOP_SCR_NONE && tnop_scr_kind("") == TNOP_SCR_NONE, "others");
    CHECK(tnop_ps(false, false, TNOP_SCR_NONE, false, false, false) == 0, "playing = 0");
    CHECK(tnop_ps(true, false, TNOP_SCR_MENU, false, false, false) == NP_PS_MENU, "menu count + screen = 2");
    CHECK(tnop_ps(true, false, TNOP_SCR_QUICK, false, false, false) == NP_PS_QUICK, "quick = 4");
    CHECK(tnop_ps(false, true, TNOP_SCR_MENU, false, false, false) == NP_PS_MENU, "taken + screen = 2");
    CHECK(tnop_ps(true, false, TNOP_SCR_NONE, false, false, false) == TNOP_PS_OTHER, "F2: a count with no screen = other");
    CHECK(tnop_ps(false, true, TNOP_SCR_NONE, false, false, false) == 0, "taken, no screen = settled");
    CHECK(tnop_ps(false, true, TNOP_SCR_MENU, true, false, false) == TNOP_PS_OTHER, "F1a: another type first, even taken + screen");
    CHECK(tnop_ps(true, false, TNOP_SCR_MENU, true, true, false) == 0x200u, "a load wins");
    CHECK(decide(tnop_ps(true, false, TNOP_SCR_NONE, false, false, false), false) == NP_OTHERUI, "F2: never starts on an unknown holder");
    CHECK(np_owed(tnop_ps(false, true, TNOP_SCR_MENU, true, false, false)) == 0, "F1a: a stop waits while another type counts");
    CHECK(np_owed(tnop_ps(false, true, TNOP_SCR_MENU, false, false, false)) == 1, "menu alone: put back now");
    CHECK(tnop_ps(false, true, TNOP_SCR_NONE, false, false, true) == TNOP_PS_OTHER, "D4c: taken, no listed screen, flag 4 = other (kept)");
    CHECK(tnop_ps(false, false, TNOP_SCR_NONE, false, false, true) == 0, "D4c: flag 4 alone (nothing of ours) = 0");
    CHECK(tnop_ps(false, true, TNOP_SCR_NONE, false, true, true) == 0x200u, "D4c: a load still wins");
    uint64_t since = 0;
    CHECK(!tnop_heal_due(true, 1, false, false, 100, &since) && since == 100, "heal: starts counting");
    CHECK(!tnop_heal_due(true, 1, false, false, 100 + TNOP_HEAL_MS - 1, &since), "heal: not before 500 ms");
    CHECK(tnop_heal_due(true, 1, false, false, 100 + TNOP_HEAL_MS, &since), "heal: due");
    CHECK(!tnop_heal_due(true, 1, false, true, 2000, &since) && since == 0, "heal: flag 4 resets");
    CHECK(!tnop_heal_due(true, 1, true, false, 2000, &since) && since == 0, "heal: a menu screen resets");
    CHECK(!tnop_heal_due(true, 0, false, false, 2000, &since), "heal: count 0 = nothing");

    // ---- 1. key 0: nothing touches the PauseMgr, ever (F4.6)
    fresh_game(), new_copy(), g_tnop_key = 0;
    for (int i = 0; i < 5; i++) tick();
    open_menu(S_PAUSE, 4);
    for (int i = 0; i < 5; i++) CHECK(!tick(), "key 0: never runs");
    CHECK(F.calls_pm == 0 && F.calls_any == 1, "key 0: one ledger read, no PauseMgr op (%d / %d)", F.calls_pm, F.calls_any);
    CHECK(F.count == 1, "key 0: the menu's count untouched");

    // ---- 2. the plain round: open, runs, close at our 0 = settled
    fresh_game(), new_copy();
    CHECK(!tick(), "playing: off");
    CHECK(F.calls_pm == 1, "key 1 playing: one READ a tick, no screen scan needed");
    open_menu(S_PAUSE, 4);
    CHECK(tick(), "pause menu + friend: runs");
    CHECK(F.count == 0 && (F.ledger & SORA_PAUSE_TAKEN) && TNOP.active && TNOP.run && F.move_offs == 1, "taken back, move off once");
    CHECK(tick() && F.count == 0, "keeps running");
    close_release();   // (the menu's release finds our 0)
    CHECK(F.count == 0, "release never below 0");
    CHECK(!tick(), "S7: another type (the close) = not a running world");
    CHECK(TNOP.active && F.count == 0, "still on (LoK: another UI keeps it), nothing put back (F1a)");
    close_done();
    CHECK(!tick() && !TNOP.active && !TNOP.owed, "menu gone: off");
    CHECK(F.count == 0 && F.ledger == 0, "settled: count 0, ledger clean");

    // ---- 3. the map and a quick menu run too; F2: a shop-like holder never starts
    fresh_game(), new_copy();
    open_menu(S_MAP, 4);
    CHECK(tick() && F.count == 0, "the map runs");
    F.count = 0, F.screens = S_PLAY, F.flags = 0, tick();
    CHECK(!TNOP.active, "map closed");
    open_menu(S_QUICK, 0);
    CHECK(tick() && F.count == 0, "a quick menu runs (no flag 4)");
    F.screens = S_PLAY, tick();
    open_menu(S_SHOP, 4);
    CHECK(!tick() && F.count == 1, "F2: the type with no allow-listed screen: never starts");
    F.count = 0, F.screens = S_PLAY, F.flags = 0, tick();

    // ---- 4. stop paths with the menu up: key 0, the friend leaves, DOWNED, midnight, the pouch rule
    const char *names[] = {"key 0", "friend gone", "dead / DOWNED", "midnight", "A in the pouch"};
    for (int w = 0; w < 5; w++) {
        fresh_game(), new_copy();
        open_menu(S_PAUSE, 4);
        CHECK(tick() && F.count == 0, "%s: runs first", names[w]);
        if (w == 0) g_tnop_key = 0;
        if (w == 1) F.room = false;
        if (w == 2) F.dead = true;
        if (w == 3) F.hour = 23.99f;
        if (w == 4) F.held = 1;   // (A)
        CHECK(!tick(), "%s: stops", names[w]);
        CHECK(F.count == 1 && (F.ledger & SORA_PAUSE_PUT_OUT) && !(F.ledger & SORA_PAUSE_TAKEN), "%s: put back", names[w]);
        CHECK(!tick() && F.count == 1, "%s: stays stopped behind the menu", names[w]);
        close_release(), tick(), close_done(), tick();   // (the menu's own release takes the put-back)
        CHECK(F.count == 0 && !(F.ledger & SORA_PAUSE_PUT_OUT), "%s: the menu's close ends it, ledger clean", names[w]);
        for (int i = 0; i < 60; i++) tick();
        CHECK(F.count == 0 && TNOP.heals == 0, "%s: no heal needed", names[w]);
    }

    // ---- 5. F1: a stop reason in the close's window (screen still listed, release + close type done) never puts back
    fresh_game(), new_copy();
    open_menu(S_PAUSE, 4);
    tick();
    close_release();   // (count 0 ours, the close type counts, PauseMenuBG still listed)
    g_tnop_key = 0;
    CHECK(!tick() && F.count == 0, "F1a: key 0 in the close's window: nothing put back");
    close_done();
    tick();
    CHECK(F.count == 0 && F.ledger == 0 && !TNOP.owed, "F1a: settled after the close");

    // ---- 6. F1b: an orphan put-back anyway (the 3-instruction window) is healed: key 0, net off, after 500 ms, with retries
    fresh_game(), new_copy();
    open_menu(S_PAUSE, 4);
    tick();
    F.count = 0;   // (the menu released: count was ours) ... and the close type not yet requested: the window
    g_tnop_key = 0;
    tick();        // (key 0: put back on a menu that is already going)
    CHECK(F.count == 1 && (F.ledger & SORA_PAUSE_PUT_OUT), "the orphan exists");
    F.screens = S_PLAY, F.flags = 0, F.room = false;   // (the menu gone; net off too)
    int t = 0;
    while (F.count && t < 100) tick(), t++;
    CHECK(F.count == 0 && TNOP.heals == 1, "F1b: healed with key 0 + net off (%d ticks)", t);
    CHECK(t * 16 >= (int)TNOP_HEAL_MS && t * 16 <= (int)TNOP_HEAL_MS + 64, "F1b: after ~500 ms (%d ms)", t * 16);
    CHECK(strstr(g_last_log, "HEALED") != NULL, "F1b: always one log line");

    // ---- 7. F1.4: orphan + a real new request (count 2): no heal while that menu is up, heal after it closes
    fresh_game(), new_copy(), g_tnop_key = 0;
    F.count = 1, F.ledger = SORA_PAUSE_PUT_OUT;   // (the copy before left an orphan: from the ledger)
    open_menu(S_PAUSE, 4);   // (count 2)
    for (int i = 0; i < 60; i++) tick();
    CHECK(F.count == 2, "count 2 with the menu up: no heal");
    F.count = 1, F.screens = S_PLAY, F.flags = 0;   // (the menu's own release)
    for (int i = 0; i < 60; i++) tick();
    CHECK(F.count == 0 && TNOP.heals == 1, "count 2 -> the menu closes -> healed to 0");

    // ---- 8. F1.3: unload with the menu up puts back; the next copy (key 0) heals if the menu went meanwhile
    fresh_game(), new_copy();
    open_menu(S_PAUSE, 4);
    tick();
    tnop_unload();
    CHECK(F.count == 1 && (F.ledger & SORA_PAUSE_PUT_OUT), "unload: put back");
    F.screens = S_PLAY, F.flags = 0;   // (the menu closed between: its release came first: an orphan)
    new_copy(), g_tnop_key = 0;
    for (int i = 0; i < 60; i++) tick();
    CHECK(F.count == 0 && TNOP.heals == 1, "new copy, key 0: the orphan is healed from the exe's ledger");
    // the same, but the menu still up: the new copy with key 1 takes over
    fresh_game(), new_copy();
    open_menu(S_PAUSE, 4);
    tick();
    tnop_unload();
    new_copy();
    CHECK(tick() && F.count == 0 && TNOP.active, "new copy, key 1, menu still up: runs again");
    // unload while another type is up: the take-back stays in the ledger, the next copy settles it
    fresh_game(), new_copy();
    open_menu(S_PAUSE, 4);
    tick();
    close_release();
    tnop_unload();
    CHECK(F.count == 0 && (F.ledger & SORA_PAUSE_TAKEN), "unload in the close: nothing put back");
    new_copy(), g_tnop_key = 0;
    close_done();
    tick();
    CHECK(F.ledger == 0 && F.count == 0 && !TNOP.owed, "next copy (key 0): settled");
    // a take-back left with the menu still up, next copy key 0: put back (LoK np_unload's rule)
    fresh_game(), new_copy();
    open_menu(S_PAUSE, 4);
    tick();
    new_copy(), g_tnop_key = 0;   // (a copy that died without its unload)
    tick();
    CHECK(F.count == 1 && !(F.ledger & SORA_PAUSE_TAKEN), "next copy, key 0, menu up: put back");

    // ---- 9. N1: the menu asks again while it runs (a tab change): taken again
    fresh_game(), new_copy();
    open_menu(S_PAUSE, 4);
    tick();
    F.count = 1;
    CHECK(tick() && F.count == 0 && TNOP.retakes == 1, "N1: taken back again");

    // ---- 10. no exe (an old totk.exe): refused, nothing happens
    fresh_game(), new_copy();
    TNOP.io.pause = NULL;
    open_menu(S_PAUSE, 4);
    CHECK(!tick() && F.count == 1 && TNOP.said_refused, "old exe: refused, the menu pauses");

    // ---- 11. a load while it runs = settled (fast travel from the map)
    fresh_game(), new_copy();
    open_menu(S_MAP, 4);
    tick();
    F.count = 0, F.flags = 2, F.screens = "LoadingFade_00";
    CHECK(!tick() && !TNOP.active && F.ledger == 0, "a load: off, settled");

    // ---- 12. the pouch rule under the KH2 camp: the camp's own pad (owner CAMP) never stops it
    fresh_game(), new_copy();
    F.owner = NP_PAD_CAMP, F.held = 1;
    open_menu(S_PAUSE, 4);
    CHECK(tick() && tick(), "the camp owns the pad: A is the camp's");
    F.owner = NP_PAD_HANDOVER;   // (the camp's BotW Menu pick, A still down)
    CHECK(tick(), "the A of the camp's pick is not a take");
    F.held = 0, tick(), F.held = 4;   // (X)
    CHECK(!tick() && F.count == 1, "X in TotK's inventory after the handover: stops");

    // ---- 13. review333b D3: while it runs, a count with NO allow-listed screen is another holder's: never taken
    fresh_game(), new_copy();
    open_menu(S_PAUSE, 4);
    CHECK(tick() && F.count == 0, "D3: runs");
    close_release(), close_done();   // (the menu went: its release found our 0) ...
    F.count = 1, F.screens = S_SHOP, F.flags = 0;   // (... and another holder of the type asks before our next tick)
    unsigned t13 = TNOP.takes;
    CHECK(!tick() && F.count == 1 && TNOP.takes == t13, "D3: the other holder's count is not taken (the world stops for it)");
    F.count = 0, F.screens = S_PLAY;
    CHECK(!tick() && !TNOP.active && F.ledger == 0, "D3: it goes: off, settled");

    // ---- 14. review333b D4c: a tab change that drops PauseMenuBG_ with flag 4 up is not "the menu went"
    fresh_game(), new_copy();
    open_menu(S_PAUSE, 4);
    CHECK(tick() && F.count == 0, "D4c: runs");
    F.screens = "BalloonMessage_00 SystemMenu_00";   // (a sub-screen with no listed name; flag 4 still up)
    CHECK(tick() && TNOP.active && (F.ledger & SORA_PAUSE_TAKEN), "D4c: kept on, nothing settled");
    F.screens = S_PAUSE;
    CHECK(tick() && F.count == 0 && TNOP.retakes == 0, "D4c: back on the pause menu: still running, no re-take");
    g_tnop_key = 0;
    CHECK(!tick() && F.count == 1, "D4c: key 0 after the tab trip: put back (the stop still works)");
    close_release(), tick(), close_done(), tick();
    CHECK(F.count == 0 && F.ledger == 0, "D4c: the close ends it");

    // ---- 15. review333b D4d: a failed READ with a take-back out settles nothing
    fresh_game(), new_copy();
    open_menu(S_PAUSE, 4);
    CHECK(tick() && F.count == 0, "D4d: runs");
    F.read_fail = true;
    CHECK(!tick() && (F.ledger & SORA_PAUSE_TAKEN) && TNOP.taken && TNOP.read_fails == 1, "D4d: READ fails: not running, ledger kept");
    CHECK(!tick() && TNOP.read_fails == 2, "D4d: again");
    F.read_fail = false;
    CHECK(tick() && F.count == 0 && TNOP.read_fails == 0, "D4d: READ back: runs again");
    g_tnop_key = 0;
    CHECK(!tick() && F.count == 1, "D4d: key 0: put back");

    // ---- 16. review333b D2: LoK's "never the last quarter heart behind a menu" = the exe's clamp bit 2 armed while it runs
    fresh_game(), new_copy();
    CHECK(!tick() && F.surv_sets == 0, "D2: playing: the clamp is the body's, never armed here");
    open_menu(S_PAUSE, 4);
    CHECK(tick() && F.surv_mask == 4 && F.surv_sets == 1, "D2: running: bit 2 armed");
    CHECK(tick() && F.surv_sets == 2, "D2: armed again every tick (the exe lapses it after 3 updates)");
    clamp_save();   // (a fatal hit behind the menu: 1 quarter heart left)
    CHECK(tick() && TNOP.saves == 1 && F.ko_n == 1, "D2: the save is ours: logged, chestabil / Mickey / revive skip it");
    F.room = false;   // (the friend leaves: the key stays 1, so the guard still looks every tick)
    int s16 = F.surv_sets;
    CHECK(!tick() && F.count == 1 && F.surv_sets == s16, "D2: stopped (friend gone): not armed any more");
    F.surv_n++, F.surv_what = 3;   // (a save of the body's own mask after it)
    tick();
    CHECK(TNOP.saves == 1 && F.ko_n == 1, "D2: a save we did not arm is not ours");
    fresh_game(), new_copy();
    TNOP.io.surv_set = NULL, TNOP.io.surv_count = NULL;   // (an exe without the clamp)
    open_menu(S_PAUSE, 4);
    CHECK(tick() && TNOP.saves == 0, "D2: no clamp export: runs, no guard (logged at start)");

    // ==== s334 tnopause3: the freeze (TotK's EventDisableController + _Camera), review334e 1-6
    // ---- 17. order: hold before the take-back, kept while it runs, released the tick the menu goes (after the settle)
    fresh_game(), new_copy();
    open_menu(S_PAUSE, 4);
    CHECK(tick() && F.count == 0 && F.edc == 1 && F.edcc == 1, "17: runs, both held");
    CHECK(strcmp(F.seq, "hhT") == 0, "17: hold, hold, then take (%s)", F.seq);
    CHECK((F.ledger & SORA_PAUSE_HELD) == SORA_PAUSE_HELD && TNOP.frz_on, "17: ledger bits 4 + 8");
    SoraTotkPause v;
    fake_pause(SORA_PAUSE_MENU, SORA_PAUSE_READ, &v);
    CHECK(v.others == 0 && v.stopped == 0, "17: our hold alone is not another type, stops nothing (review334e 2): others %d stopped %u", v.others, v.stopped);
    for (int i = 0; i < 60; i++) tick();
    CHECK(TNOP.run && F.edc == 1 && F.edcc == 1 && F.ops_frz == 2, "17: 1 s on: still held, no more ops (%d)", F.ops_frz);
    close_release();
    CHECK(!tick() && F.edc == 1, "17: the close's window: kept");
    close_done();
    CHECK(!tick() && F.edc == 0 && F.edcc == 0 && F.ledger == 0, "17: the menu went: released, ledger clean (%u)", F.ledger);
    CHECK(strcmp(F.seq, "hhTuu") == 0, "17: released once (%s)", F.seq);

    // ---- 18. every stop path with the menu up: put back FIRST, then released (review334e 4)
    for (int w = 0; w < 5; w++) {
        fresh_game(), new_copy();
        open_menu(S_PAUSE, 4);
        tick();
        if (w == 0) g_tnop_key = 0;
        if (w == 1) F.room = false;
        if (w == 2) F.dead = true;
        if (w == 3) F.hour = 23.99f;
        if (w == 4) F.held = 1;
        CHECK(!tick() && F.count == 1 && F.edc == 0 && F.edcc == 0, "18 %s: put back + released", names[w]);
        CHECK(strcmp(F.seq, "hhTPuu") == 0, "18 %s: put before release (%s)", names[w], F.seq);
        for (int i = 0; i < 40; i++) tick();
        CHECK(F.edc == 0 && F.ops_frz == 4, "18 %s: nothing more (%d ops)", names[w], F.ops_frz);
    }
    // a load while it runs (fast travel): settled + released
    fresh_game(), new_copy();
    open_menu(S_MAP, 4);
    tick();
    F.count = 0, F.flags = 2, F.screens = "LoadingFade_00";
    CHECK(!tick() && F.edc == 0 && F.ledger == 0, "18 load: settled + released");

    // ---- 19. review334e 1 (HIGH): a put-back, then the UNHOLD takes EDC to 0: PUT_OUT stays, the heal still fires
    fresh_game(), new_copy();
    open_menu(S_PAUSE, 4);
    tick();
    F.count = 0;   // (the menu released at our 0; the close type not yet asked: the window)
    g_tnop_key = 0;
    tick();        // (key 0: put back on a menu that is going, then released: EDC 1 -> 0)
    CHECK(F.count == 1 && F.edc == 0 && (F.ledger & SORA_PAUSE_PUT_OUT), "19: the orphan put-back's PUT_OUT survives the UNHOLD's 0");
    fake_pause(SORA_PAUSE_EDC, SORA_PAUSE_READ, &v);
    CHECK(v.count == 0 && (F.ledger & SORA_PAUSE_PUT_OUT), "19: a READ of EDC at 0 keeps PUT_OUT too");
    F.screens = S_PLAY, F.flags = 0;
    int t19 = 0;
    while (F.count && t19 < 100) tick(), t19++;
    CHECK(F.count == 0 && TNOP.heals == 1, "19: healed (%d ticks)", t19);

    // ---- 20. old exe (before s334): ops 6..8 = -1: refused once; behind TotK's own menu nopause does not run; the camp does
    fresh_game(), new_copy();
    F.old_exe = true, g_tnop_log = 1;
    open_menu(S_PAUSE, 4);
    int l20 = g_logs;
    CHECK(!tick() && F.count == 1 && TNOP.frz_refused, "20: old exe + TotK's menu: the world stops (no take)");
    CHECK(g_logs > l20 && strstr(g_last_log, "refused") != NULL, "20: logged");
    CHECK(strchr(F.seq, 'T') == NULL, "20: never taken (%s)", F.seq);
    close_release(), tick(), close_done(), tick();
    fresh_game(), new_copy();
    F.old_exe = true, F.owner = NP_PAD_CAMP;
    open_menu(S_PAUSE, 4);
    CHECK(tick() && F.count == 0, "20: old exe under the KH2 camp: runs (the camp eats the pad)");
    F.owner = NP_PAD_HANDOVER;   // (the camp hands the pad to TotK's menu: checked every tick, review334e 5)
    CHECK(!tick() && F.count == 1, "20: the handover to TotK's menu: stops that tick");
    g_tnop_log = 0;

    // ---- 21. partial: EDCC's exchange lost once = no take that tick, both held + taken the next; EDCC refused = EDC back
    fresh_game(), new_copy();
    F.cas_lose_edcc = 1;
    open_menu(S_PAUSE, 4);
    CHECK(!tick() && F.count == 1 && F.edc == 1 && F.edcc == 0 && !TNOP.frz_refused, "21: half held: no take yet");
    CHECK(tick() && F.count == 0 && F.edcc == 1, "21: next tick: both, taken");
    fresh_game(), new_copy();
    F.refuse_edcc = true;
    open_menu(S_PAUSE, 4);
    CHECK(!tick() && F.count == 1 && F.edc == 0 && F.edcc == 0 && TNOP.frz_refused, "21: EDCC refused: EDC back, refused, no take");

    // ---- 22. an event holds EDC already: nopause never starts (another type, as ever); one asks while it runs: kept, waits
    fresh_game(), new_copy();
    F.edc = 1;   // (the event's)
    open_menu(S_PAUSE, 4);
    CHECK(!tick() && F.count == 1 && F.edc == 1 && F.ops_frz == 0, "22: an event's EDC: never starts, nothing of ours");
    fresh_game(), new_copy();
    open_menu(S_PAUSE, 4);
    tick();
    F.edc++;   // (an event asks while the world runs behind the menu: 2)
    fake_pause(SORA_PAUSE_MENU, SORA_PAUSE_READ, &v);
    CHECK(v.others == 1, "22: ours + the event's (2) = another type (review334e 2)");
    CHECK(!tick() && TNOP.active && F.edc == 2, "22: not running while it counts, our hold kept");
    F.edc--;   // (the event's release)
    CHECK(tick() && F.edc == 1, "22: the event went: runs again, ours still out");
    g_tnop_key = 0, tick();
    CHECK(F.edc == 0 && F.edcc == 0, "22: key 0: ours back, never below 0");

    // ---- 23. orphans: an earlier copy's hold in the ledger (key 0 copy) goes at once; a hold nobody asks for goes in 500 ms
    fresh_game(), new_copy(), g_tnop_key = 0;
    F.edc = F.edcc = 1, F.ledger = SORA_PAUSE_HELD;
    tick();
    CHECK(F.edc == 0 && F.edcc == 0 && F.ledger == 0, "23: an earlier copy's hold released at the first tick");
    CHECK(strstr(g_last_log, "orphan") != NULL, "23: always logged");
    fresh_game(), new_copy();
    open_menu(S_PAUSE, 4);
    tick();
    int t23 = 0;
    while (F.edc && t23 < 100) g_now += 16, tnop_always(g_now), t23++;   // (tnop_frame stops asking: no net_frame)
    CHECK(F.edc == 0 && t23 * 16 > (int)TNOP_FREEZE_STALE_MS && t23 * 16 <= (int)TNOP_FREEZE_STALE_MS + 32, "23: stale ask: released after ~500 ms (%d ms)", t23 * 16);
    // the game cleared our count itself (a load zeroing): UNHOLD at 0 = ledger off, no underflow
    fresh_game(), new_copy();
    open_menu(S_PAUSE, 4);
    tick();
    F.edc = 0;
    g_tnop_key = 0, tick();
    CHECK(F.edc == 0 && F.edcc == 0 && !(F.ledger & SORA_PAUSE_HELD), "23: UNHOLD at count 0: bit off, count stays 0");

    // ---- 24. unload: released unconditionally, also behind its early returns (review334e 4)
    fresh_game(), new_copy();
    open_menu(S_PAUSE, 4);
    tick();
    F.read_fail = true;   // (tnop_unload_menu returns early: its READ fails)
    tnop_unload();
    CHECK(F.edc == 0 && F.edcc == 0 && !(F.ledger & SORA_PAUSE_HELD), "24: unload with a failed READ: released anyway");
    fresh_game(), new_copy();
    open_menu(S_PAUSE, 4);
    tick();
    TNOP.active = TNOP.owed = false, TNOP.hbits = 0;   // (a copy that lost its own state: the ledger is read fresh)
    tnop_unload();
    CHECK(F.edc == 0 && F.ledger == SORA_PAUSE_TAKEN, "24: unload with no state of its own: released from the ledger (%u)", F.ledger);

    // ---- 25. netnopausefreeze: 0 = tnopause2 exactly (no freeze op at all); flips while it runs
    fresh_game(), new_copy(), g_tnop_freeze = 0;
    open_menu(S_PAUSE, 4);
    CHECK(tick() && F.count == 0 && F.ops_frz == 0 && F.edc == 0, "25: freeze 0: runs, no freeze op");
    close_release(), tick(), close_done(), tick();
    CHECK(F.ops_frz == 0 && F.ledger == 0 && strcmp(F.seq, "T") == 0, "25: freeze 0: the s333 ops only (%s)", F.seq);
    fresh_game(), new_copy();
    open_menu(S_PAUSE, 4);
    tick();
    tnop_live_set("netnopausefreeze", 0);
    CHECK(tick() && F.count == 0 && F.edc == 0 && F.edcc == 0, "25: 1 -> 0 while it runs: released that tick, still running");
    tnop_live_set("netnopausefreeze", 1);
    CHECK(tick() && F.edc == 1 && F.edcc == 1, "25: 0 -> 1: held that tick");
    g_tnop_key = 0, tick();

    // ---- 26. review334e 3a: quick menus are never held (tnopause2's way)
    fresh_game(), new_copy();
    open_menu(S_QUICK, 0);
    CHECK(tick() && F.count == 0 && F.ops_frz == 0, "26: a quick menu runs, nothing held");
    F.screens = S_PLAY, tick();

    // ---- 27. D4c: a tab change that reads OTHER keeps the hold; key 0 there puts back + releases
    fresh_game(), new_copy();
    open_menu(S_PAUSE, 4);
    tick();
    F.screens = "BalloonMessage_00 SystemMenu_00";
    CHECK(tick() && F.edc == 1 && F.edcc == 1, "27: tab trip: still held");
    g_tnop_key = 0;
    CHECK(!tick() && F.count == 0 && F.edc == 1 && F.edcc == 1, "27: key 0 on the sub-screen: the stop waits (OTHER), the hold stays with it");
    for (int i = 0; i < 40; i++) tick();
    CHECK(F.edc == 1, "27: ... and is not an orphan while the stop waits");
    F.screens = S_PAUSE;
    CHECK(!tick() && F.count == 1 && F.edc == 0 && F.edcc == 0, "27: back on the pause menu: put back, then released");

    // ---- 28. key 0 = no new line, no freeze op (review334c N1 kind)
    fresh_game(), new_copy(), g_tnop_key = 0, g_tnop_log = 1;
    int l28 = g_logs;
    open_menu(S_PAUSE, 4);
    for (int i = 0; i < 5; i++) tick();
    CHECK(F.ops_frz == 0 && g_logs - l28 <= 1, "28: key 0: no freeze op, no freeze line (%d lines)", g_logs - l28);
    g_tnop_log = 0;

    // ---- 29. (s334 tnopause4, review334l F2) one long frame (700 ms) behind the menu is not an orphan: tnop_always runs
    // before np_frame in the same update, so the hold stays (no release + re-take, no orphan line); a real stale ask still goes
    fresh_game(), new_copy();
    open_menu(S_PAUSE, 4);
    tick(), tick();
    CHECK(F.edc == 1 && F.edcc == 1, "29: held behind the menu");
    int l29 = g_logs, f29 = F.ops_frz;
    g_now += 700;
    tick();
    CHECK(F.edc == 1 && F.edcc == 1 && F.ops_frz == f29 && g_logs == l29, "29: a 700 ms frame: still held, no freeze op, no line (%d ops, %d lines)",
          F.ops_frz - f29, g_logs - l29);
    g_now += 700, tnop_always(g_now), g_now += 16, tnop_always(g_now);
    CHECK(F.edc == 1, "29: 2 calls after a stale ask: kept");
    g_now += 16, tnop_always(g_now);
    CHECK(F.edc == 0 && F.edcc == 0 && strstr(g_last_log, "orphan") != NULL, "29: the 3rd call after > 500 ms: released as an orphan");

    // ---- 30. (s334 tnopause4, review334l F1b) the exe's release after any driver's unload (sora_pause_release_holds over the
    // fake exe): nothing held = one LEDGER call only; held + EDCC's exchange lost twice = released in the 3rd round; a count that
    // keeps moving = 8 rounds then left; an exe that refuses (-1) stops at once; a menu put-back of ours (PUT_OUT) is left alone
    fresh_game();
    int ops = -1, c30 = F.calls_pm;
    CHECK(sora_pause_release_holds(fake_pause, 8, &ops) == 0 && ops == 0 && F.calls_pm == c30, "30: nothing held: no op, no guest memory");
    F.edc = F.edcc = 2, F.count = 1, F.ledger = SORA_PAUSE_HELD | SORA_PAUSE_PUT_OUT;   // (an event's count on top of ours)
    F.cas_lose_edcc = 2;
    uint32_t left = sora_pause_release_holds(fake_pause, 8, &ops);
    CHECK(left == 0 && F.edc == 1 && F.edcc == 1 && F.ledger == SORA_PAUSE_PUT_OUT && F.count == 1 && ops == 4,
          "30: released after 2 lost exchanges (left %u, edc %d, edcc %d, ledger %u, ops %d)", left, F.edc, F.edcc, F.ledger, ops);
    F.edc = F.edcc = 1, F.ledger = SORA_PAUSE_HELD, F.cas_lose_edcc = 100;
    left = sora_pause_release_holds(fake_pause, 8, &ops);
    CHECK(left == SORA_PAUSE_HELD_CAM && F.edc == 0 && ops == 9, "30: a count that keeps moving: 8 rounds, then left (left %u, ops %d)", left, ops);
    F.cas_lose_edcc = 0, F.edc = F.edcc = 1, F.ledger = SORA_PAUSE_HELD;
    CHECK(sora_pause_release_holds(NULL, 8, &ops) == 0 && ops == 0, "30: no op function: nothing");
    F.old_exe = true;
    left = sora_pause_release_holds(fake_pause, 8, &ops);
    CHECK(left == SORA_PAUSE_HELD && ops == 2 && F.edc == 1, "30: a refusing exe (-1 on both types): both tried once, then stops (left %u, ops %d)", left, ops);
    F.old_exe = false;
    // ---- 31. (s334 tfollow334, review334m T2) -1 on the controller type: the camera type is still tried that round
    F.edc = F.edcc = 1, F.ledger = SORA_PAUSE_HELD, F.refuse_edc_unhold = true;
    left = sora_pause_release_holds(fake_pause, 8, &ops);
    CHECK(left == SORA_PAUSE_HELD_CTRL && F.edcc == 0 && F.edc == 1 && ops == 2, "31: EDC refuses: EDCC released anyway, one round (left %u, edcc %d, ops %d)", left, F.edcc, ops);
    F.refuse_edc_unhold = false;

    // ---- 32. (s334 tfollow334, review334m T1) the verb note never runs inside sora_mod_present (g_tnop_body_off is stale there)
    fresh_game(), new_copy(), g_tnop_log = 1, F.verb = 7;
    open_menu(S_PAUSE, 4);
    CHECK(tick() && TNOP.nverbs == 0, "32: warm-up tick (body not off): no note");   // (the first tick starts the run)
    g_tnop_body_off = true, g_tnop_in_present = true;
    CHECK(tick() && TNOP.nverbs == 0, "32: in the present with a stale body-off: no verb read (nverbs %d)", TNOP.nverbs);
    g_tnop_in_present = false;
    CHECK(tick() && TNOP.nverbs == 1 && TNOP.verbs[0] == 7, "32: a player update (body off): the verb is noted (nverbs %d)", TNOP.nverbs);
    g_tnop_body_off = false, g_tnop_log = 0;

    // ---- 33. (s334 tfollow334, review334m T3) key 0 -> 1 live on an exe without the clamp: the MISSING line
    fresh_game(), new_copy(), g_tnop_key = 0;
    TNOP.io.surv_set = NULL, TNOP.io.surv_count = NULL;
    g_last_log[0] = 0;
    tnop_live_set("netnopause", 1);
    CHECK(strstr(g_last_log, "survive clamp MISSING") != NULL, "33: live 0 -> 1: the MISSING line follows the key line");
    g_last_log[0] = 0, g_tnop_key = 0;
    tnop_clamp_note();
    CHECK(g_last_log[0] == 0, "33: key 0: no clamp line");
    g_tnop_key = 1;
    tnop_clamp_note();
    CHECK(strstr(g_last_log, "survive clamp MISSING") != NULL, "33: key 1, no clamp: the MISSING line");

    // ---- 31. (s336 tnop5, Duet D5 feature 4) the default-ON cases: the compiled default is the key's start value; with the
    // key on and NO friend in the room nothing is ever written (every menu kind, A in the pouch, midnight, the camp's pad)
    CHECK(g_key_at_start == TNOP_KEY_DEFAULT, "31: g_tnop_key starts at TNOP_KEY_DEFAULT (%d / %d)", g_key_at_start, TNOP_KEY_DEFAULT);
    CHECK(TNOP_KEY_DEFAULT == 1, "31: shipped ON like LoK (s336 tnop5 lab PASS); TOTK_SORA_NET_NOPAUSE=0 is the way back");
    const char *k31[] = {S_PAUSE, S_MAP, S_QUICK};
    for (int m = 0; m < 3; m++) {
        fresh_game(), new_copy(), F.room = false;
        int c31 = F.calls_any;
        open_menu(k31[m], m == 2 ? 0 : 4);
        for (int i = 0; i < 30; i++) {
            if (i == 10) F.held = 1;          // (A in the pouch)
            if (i == 15) F.hour = 23.99f;     // (midnight)
            if (i == 20) F.owner = NP_PAD_CAMP;
            CHECK(!tick(), "31: no friend, menu %d: never runs (tick %d)", m, i);
        }
        CHECK(F.count == 1 && F.edc == 0 && F.edcc == 0 && F.ledger == 0 && F.seq[0] == 0, "31: no friend, menu %d: nothing written (count %d, edc %d, ledger %u, ops '%s')",
              m, F.count, F.edc, F.ledger, F.seq);
        CHECK(F.move_offs == 0 && F.surv_sets == 0 && TNOP.heals == 0, "31: no friend, menu %d: no move-off, no clamp, no heal", m);
        F.count = 0, F.screens = S_PLAY, F.flags = 0;
        for (int i = 0; i < 40; i++) tick();
        CHECK(F.count == 0 && F.ledger == 0 && F.seq[0] == 0 && F.calls_any - c31 > 0, "31: no friend, menu %d: closed as ever (reads only)", m);
    }

    // ---- 32. a friend JOINS while the pause menu is up: it starts then (LoK np_frame decides every frame); he leaves in the same
    // menu: put back + released, stopped; he comes back in the same menu: taken again (LoK: NP_NOROOM is not sticky); the
    // menu's close settles all of it, no heal
    fresh_game(), new_copy(), F.room = false;
    open_menu(S_PAUSE, 4);
    for (int i = 0; i < 5; i++) CHECK(!tick() && F.count == 1, "32: alone behind the menu: stopped (tick %d)", i);
    F.room = true;
    CHECK(tick() && F.count == 0 && (F.ledger & SORA_PAUSE_TAKEN) && F.edc == 1 && F.edcc == 1, "32: the friend joins: runs + Link held (count %d, edc %d)", F.count, F.edc);
    for (int i = 0; i < 5; i++) CHECK(tick(), "32: keeps running (tick %d)", i);
    F.room = false;
    CHECK(!tick() && F.count == 1 && (F.ledger & SORA_PAUSE_PUT_OUT) && F.edc == 0 && F.edcc == 0, "32: the friend leaves: put back + released (count %d, edc %d, ledger %u)",
          F.count, F.edc, F.ledger);
    CHECK(!tick() && F.count == 1, "32: stays stopped while alone");
    F.room = true;
    CHECK(tick() && F.count == 0 && F.edc == 1, "32: the friend comes back in the same menu: runs again (count %d, edc %d)", F.count, F.edc);
    close_release(), tick(), close_done();
    for (int i = 0; i < 60; i++) tick();
    CHECK(F.count == 0 && F.edc == 0 && F.edcc == 0 && !(F.ledger & (SORA_PAUSE_PUT_OUT | SORA_PAUSE_TAKEN | SORA_PAUSE_HELD)) && TNOP.heals == 0,
          "32: closed: settled, released, no heal (count %d, edc %d, ledger %u, heals %u)", F.count, F.edc, F.ledger, TNOP.heals);
    // the friend leaves during the close's own window (release + close type done, screen still up): never a put-back (F1a)
    fresh_game(), new_copy();
    open_menu(S_PAUSE, 4);
    tick(), tick();
    close_release();
    F.room = false;
    tick(), close_done();
    for (int i = 0; i < 60; i++) tick();
    CHECK(F.count == 0 && F.edc == 0 && !(F.ledger & (SORA_PAUSE_PUT_OUT | SORA_PAUSE_TAKEN | SORA_PAUSE_HELD)) && TNOP.heals == 0,
          "32: the friend leaves in the close's window: nothing left (count %d, ledger %u, heals %u)", F.count, F.ledger, TNOP.heals);

    // ---- 33. an old exe (no sora_totk_pause) with the key on: a friend there or joining, two menus: menus pause as ever, one line
    fresh_game(), new_copy(), F.room = false;
    TNOP.io.pause = NULL;
    int l33 = g_logs;
    for (int round = 0; round < 2; round++) {
        open_menu(round ? S_MAP : S_PAUSE, 4);
        for (int i = 0; i < 10; i++) {
            if (i == 3) F.room = true;
            CHECK(!tick() && F.count == 1, "33: old exe, menu %d: stopped as ever (tick %d)", round, i);
        }
        F.count = 0, F.screens = S_PLAY, F.flags = 0, tick();
    }
    CHECK(TNOP.said_refused && g_logs - l33 == 1 && F.calls_pm == 0 && F.edc == 0 && F.move_offs == 0,
          "33: old exe: refused once (%d lines), no op, no hold", g_logs - l33);

    printf("netnopause_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail != 0;
}
