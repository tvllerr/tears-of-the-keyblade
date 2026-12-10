// Host test of tools/sora/driver/sora_totk_cmdlock.h (s328 lwtears2: Legend of Kairi's s327 command lock, KH2's command groups, on
// Tears' command menu), no game. The menu's state (magic's M / MG, the pad, the page ids, the hooks) is stubbed with the names the
// driver has; the real cl_* functions run: no lock = every hook passes through unchanged; Attack locked = the attack press (PAD_Y) and
// the party Limits refused, Magic / Items / spells / Limit Form's limits not; Magic locked = the Magic / Items rows, the spells (Magic
// page, shortcuts), the dish page and the Limit page rows refused, Attack and Drive / Summon / page 2 not; the HUD page greyed as LoK's
// cl_hud; the 500 ms lease. (LoK's own runtime/test/cmdlock_test.c checks LoK's menu; this one Tears' mapping.)
// Build + run: sh tools/sora/driver/cmdlock_test.sh [out dir]
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../../runtime/sora_hud.h"   // (SoraHudPage)

static int g_fail, g_n;
#define CHECK(c, ...) do { g_n++; if (!(c)) { g_fail++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

// ---- stubs: the driver's names (sora_totk_magic.h / combo.h / items / limit / plimit / summon_menu), values as there
static uint64_t g_now = 1000;
static uint64_t GetTickCount64(void) { return g_now; }
static char g_last_log[256];
static int g_logs;
#define LOG(...) (snprintf(g_last_log, sizeof g_last_log, __VA_ARGS__), g_logs++)
static int g_err;
static int sora_sfx_event(const char *name, float gain) { (void)gain; if (!strcmp(name, "error")) g_err++; return 0; }
#define PAD_Y (1ull << 3)
static uint64_t g_mg_face[4] = {1ull << 3, 1ull << 2, 1ull << 0, 1ull << 1};   // (KH2 layout: Circle = Y = the attack, as the driver's default)
#define MG_A (g_mg_face[0])
#define MG_B (g_mg_face[1])
#define MG_RIGHT (1ull << 14)
#define MG_L (1ull << 6)
#define NSPELL 6
typedef struct { const char *name; } KhSpell;
static const KhSpell KH_SPELLS[NSPELL] = {{"Fire"}, {"Blizzard"}, {"Thunder"}, {"Cure"}, {"Magnet"}, {"Reflect"}};
static struct { int cursor, sub, sub_cursor; bool shortcut; float dead; } M = {0, -1, 0, false, 0};
static struct { int pending; } MG = {-1};
static struct { uint32_t size; uint64_t held, pressed; } g_pad;
static bool g_pad_ok = true;
#define PL_SUB 7
#define IT_SUB 4
#define LM_SUB 5
static bool g_page2, g_in_limit;
static bool smn_page2(void) { return g_page2; }
static bool lm_in_limit(void) { return g_in_limit; }
static int g_it_on = 1, g_mg_on = 1;
static void (*g_pad_filter)(void);
static void (*g_mg_page_hook)(SoraHudPage *pg);
static unsigned (*g_pl_grey)(void);
// the menu under the lock: menu_tick's stand-in (a spell for a shortcut / the Magic page's A) + the page hook before ours
static int g_menu_cast = -1, g_menu_ran, g_page_ran;
static uint64_t g_menu_saw;
static void stub_menu_filter(void) {
    g_menu_ran++, g_menu_saw = g_pad.pressed;
    if (g_menu_cast >= 0 && (g_pad.pressed & MG_A)) MG.pending = g_menu_cast, g_pad.pressed &= ~MG_A;
}
static void stub_page(SoraHudPage *pg) { g_page_ran++, pg->top_state[0] = 0, pg->top_state[1] = 0, pg->top_state[2] = 0, pg->top_state[3] = 0; }

#include "sora_totk_cmdlock.h"
#include "sora_totk_hlgo.h"   // (s328 hlgo: the Game Over -> Continue edge for the removal model below)

static void frame(uint64_t press) {   // one pad latch: combo.h pad_tick's filter call
    g_pad.pressed = press, MG.pending = -1;
    if (g_pad_filter) g_pad_filter();
}
static SoraHudPage page(void) {
    SoraHudPage pg;
    memset(&pg, 0, sizeof pg);
    pg.size = sizeof pg, pg.n_sub = 4;
    for (int i = 0; i < 4; i++) pg.sc_label[i] = (int8_t)i;
    if (g_mg_page_hook) g_mg_page_hook(&pg);
    return pg;
}
static void hold(unsigned m) { cl_hold(m, "test"); }

int main(void) {
    // ---- install: the hooks wrap the ones before them
    g_pad_filter = stub_menu_filter, g_mg_page_hook = stub_page;
    cl_install();
    CHECK(g_pad_filter == cl_pad_filter && CL.prev_filter == stub_menu_filter && g_mg_page_hook == cl_page && CL.prev_page == stub_page &&
          g_pl_grey == cl_pl_grey, "cl_install chains the pad filter + the page hook, sets plimit's grey");
    // ---- no lock: everything passes through unchanged
    M.sub = -1, M.cursor = 0;
    frame(PAD_Y);
    CHECK(g_pad.pressed == PAD_Y && g_menu_saw == PAD_Y && g_err == 0, "no lock: the attack press reaches the combo");
    M.cursor = 1, g_menu_cast = 0;
    frame(MG_RIGHT);
    CHECK(g_pad.pressed == MG_RIGHT && g_err == 0, "no lock: Right on Magic reaches the menu");
    M.sub = 1;
    frame(MG_A);
    CHECK(MG.pending == 0 && g_err == 0, "no lock: the Magic page's Fire is cast");
    SoraHudPage pg = page();
    CHECK(g_page_ran == 1 && pg.top_state[0] == 0 && pg.top_state[1] == 0 && pg.sub_state[0] == 0 && pg.sc_state[0] == 0 && !g_pl_grey(),
          "no lock: the page as the hooks made it");
    // ---- Attack locked (group 1, mask bit 1 = 0x2)
    hold(2);
    M.sub = -1, M.cursor = 0, g_menu_cast = -1;
    frame(PAD_Y);
    CHECK(!(g_pad.pressed & PAD_Y) && g_err == 1 && strstr(g_last_log, "Attack: locked"), "Attack locked: the attack press refused (%s)", g_last_log);
    M.shortcut = true;
    frame(PAD_Y);
    CHECK((g_pad.pressed & PAD_Y) && g_err == 1, "Attack locked: L held (shortcut page): Square is not the Attack row's");
    M.shortcut = false, M.sub = 1;
    frame(PAD_Y);
    CHECK((g_pad.pressed & PAD_Y) && g_err == 1, "Attack locked: a page open: the press is not the top Attack");
    M.sub = PL_SUB;
    frame(MG_A);
    CHECK(!(g_menu_saw & MG_A) && g_err == 2 && strstr(g_last_log, "party Limit"), "Attack locked: a party Limit row refused before the menu");
    M.sub = 1, g_menu_cast = 2;
    frame(MG_A);
    CHECK(MG.pending == 2 && g_err == 2, "Attack locked: Thunder still cast (group 2 is free)");
    M.sub = IT_SUB, g_menu_cast = -1;
    frame(MG_A);
    CHECK((g_menu_saw & MG_A) && g_err == 2, "Attack locked: a dish still used");
    M.sub = PL_SUB;
    pg = page();
    CHECK(pg.top_state[0] == 5 && pg.top_state[1] == 0 && pg.top_state[2] == 0 && pg.sub_state[0] == 5 && pg.sub_state[3] == 5 && pg.sc_state[0] == 0 &&
          g_pl_grey() == 2, "Attack locked: Attack greyed, the party Limits greyed (page + plimit), Magic / Items / shortcuts not");
    // ---- Magic locked (group 2, mask bit 2 = 0x4)
    hold(4);
    M.sub = -1, M.cursor = 0, g_menu_cast = -1;
    frame(PAD_Y);
    CHECK((g_pad.pressed & PAD_Y) && g_err == 2, "Magic locked: the attack press goes on");
    M.cursor = 1;
    frame(MG_RIGHT);
    CHECK(!(g_menu_saw & MG_RIGHT) && g_err == 3 && strstr(g_last_log, "Magic: locked"), "Magic locked: Right on Magic refused (%s)", g_last_log);
    frame(MG_A);
    CHECK(!(g_menu_saw & MG_A) && g_err == 4, "Magic locked: A on Magic refused");
    g_in_limit = true;
    frame(MG_A);
    CHECK((g_menu_saw & MG_A) && g_err == 4, "Magic locked: in Limit Form the slot is the \"Limit\" page (group 0): it opens");
    g_in_limit = false, M.cursor = 2;
    frame(MG_A);
    CHECK(!(g_menu_saw & MG_A) && g_err == 5 && strstr(g_last_log, "Items: locked"), "Magic locked: the Items row refused");
    g_it_on = 0;
    frame(MG_A);
    CHECK((g_menu_saw & MG_A) && g_err == 5, "Magic locked: items off (the slot is the Slate's / abilities'): not locked");
    g_it_on = 1, M.cursor = 3;
    frame(MG_A);
    CHECK((g_menu_saw & MG_A) && g_err == 5, "Magic locked: Drive (group 0) opens");
    M.cursor = 1, g_page2 = true;
    frame(MG_A);
    CHECK((g_menu_saw & MG_A) && g_err == 5, "Magic locked: page 2's slot 1 (Summon, group 0) opens");
    g_page2 = false, M.sub = 1, g_menu_cast = 0;
    frame(MG_A);
    CHECK(MG.pending == -1 && g_err == 6 && strstr(g_last_log, "Fire: locked"), "Magic locked: the Magic page's Fire refused (%s)", g_last_log);
    M.sub = -1, M.shortcut = true, g_menu_cast = 3;
    frame(MG_A);
    CHECK(MG.pending == -1 && g_err == 7 && strstr(g_last_log, "Cure"), "Magic locked: the shortcut's Cure refused");
    M.shortcut = false, M.sub = IT_SUB, g_menu_cast = -1;
    frame(MG_A);
    CHECK(!(g_menu_saw & MG_A) && g_err == 8 && strstr(g_last_log, "dish"), "Magic locked: the dish page's A refused");
    frame(MG_B);
    CHECK((g_menu_saw & MG_B) && g_err == 8, "Magic locked: B still closes the dish page");
    M.sub = LM_SUB;
    frame(MG_A);
    CHECK(!(g_menu_saw & MG_A) && g_err == 9 && strstr(g_last_log, "Limit Form's limit"), "Magic locked: a Limit page row refused");
    M.sub = PL_SUB;
    frame(MG_A);
    CHECK((g_menu_saw & MG_A) && g_err == 9, "Magic locked: a party Limit (group 1) goes on");
    M.sub = 1;
    pg = page();
    CHECK(pg.top_state[0] == 0 && pg.top_state[1] == 5 && pg.top_state[2] == 5 && pg.top_state[3] == 0 && pg.sub_state[0] == 5 && pg.sc_state[2] == 5 &&
          !g_pl_grey(), "Magic locked: Magic / Items / the spells / shortcuts greyed, Attack / Drive not");
    g_in_limit = true, M.sub = LM_SUB;
    pg = page();
    CHECK(pg.top_state[1] == 0 && pg.sub_state[1] == 5, "Magic locked, Limit Form: the \"Limit\" slot open, its rows greyed");
    g_in_limit = false, g_page2 = true, M.sub = -1;
    pg = page();
    CHECK(pg.top_state[1] == 0 && pg.top_state[2] == 0, "Magic locked: page 2's slots are not Magic / Items");
    g_page2 = false;
    // ---- both
    hold(6);
    M.sub = -1, M.cursor = 0;
    frame(PAD_Y);
    CHECK(!(g_pad.pressed & PAD_Y) && strstr(g_last_log, "Attack"), "both: the attack refused");
    // ---- the unlock (command_enable_group(0)) and the lease
    hold(0);
    frame(PAD_Y);
    CHECK((g_pad.pressed & PAD_Y) && cl_mask() == 0, "unlocked: every command back");
    hold(2);
    g_now += 400;
    CHECK(cl_mask() == 2, "the lease holds at 400 ms");
    g_now += 200;
    CHECK(cl_mask() == 0 && strstr(g_last_log, "holder stopped"), "a holder gone 600 ms: every command back (%s)", g_last_log);
    frame(PAD_Y);
    CHECK((g_pad.pressed & PAD_Y), "after the lease: the attack again");
    // ---- no pad this update: nothing is refused (the filter still calls the menu's)
    hold(2);
    g_pad_ok = false, g_menu_ran = 0;
    frame(PAD_Y);
    CHECK(g_menu_ran == 1 && (g_pad.pressed & PAD_Y), "no pad read: the chain runs, nothing refused");
    // ---- (s328 review L2) a pause longer than the lease never opens the lock (sora_mod_present calls cl_paused while TotK is paused)
    hold(2);
    for (int i = 0; i < 20; i++) g_now += 1000, cl_paused();   // 20 s of paused frames
    g_pad_ok = true, M.sub = -1, M.cursor = 0, M.shortcut = false;
    frame(PAD_Y);   // the first frame back, before the holder's tick
    CHECK(cl_mask() == 2 && !(g_pad.pressed & PAD_Y) && strstr(g_last_log, "Attack: locked"), "after a 20 s pause: a cast on the first frame back is refused (%s)", g_last_log);
    hold(2);
    CHECK(cl_mask() == 2, "the holder is back: still locked");
    g_now += CL_LEASE_MS + 1;
    CHECK(cl_mask() == 0, "the holder never back after the pause: the lease runs out again");
    frame(PAD_Y);
    CHECK((g_pad.pressed & PAD_Y), "after that: the attack goes");
    hold(0);   // (no lock held: cl_paused changes nothing)
    { uint64_t at0 = CL.at; g_now += 5000, cl_paused(); CHECK(cl_mask() == 0 && CL.at == at0, "no lock: cl_paused changes nothing"); }
    // ---- (s328 tclhole, review328b L1) Game Over: the player update RUNS but sora_mod_frame returns at gameover_frame() before the
    // pad filter and the holder (heartless_late). TotK's Continue reloads the save inside that stretch without the driver's load
    // branch, and the Heartless live on (user log sb/s327/playtears/userbundle_1216.log: screen 5.6 s + paused tick + 6.1 s "after the
    // screen", world flags 1 -> 0 with no load, Soldiers acting after it). UPDATE = sora_mod_frame's order: the Game Over return
    // (with / without the fix's cl_paused), then the pad filter (combo / camp pad_tick), then the holder (heartless_late's hl_lw5_hold).
    {
        uint64_t got = 0;
#define UPDATE(go, fix, press, m) do { if (go) { if (fix) cl_paused(); break; } frame(press); got = g_pad.pressed; hold(m); } while (0)
        g_pad_ok = true, M.sub = -1, M.cursor = 0, M.shortcut = false;
        // the old order (no cl_paused on the Game Over return): the first free-play update opens the lock for one press
        UPDATE(false, false, 0, 2);
        for (int i = 0; i < 700; i++) { g_now += 17; UPDATE(true, false, 0, 2); }   // ~11.9 s of Game Over updates
        g_now += 17;
        UPDATE(false, false, PAD_Y, 2);
        CHECK((got & PAD_Y) && cl_mask() == 2, "control (no fix): after Game Over the first press goes through, then the holder locks again");
        // the fix: the Game Over return renews the lease, the first update back still refuses
        UPDATE(false, true, 0, 2);
        for (int i = 0; i < 700; i++) { g_now += 17; UPDATE(true, true, 0, 2); }
        g_now += 17;
        UPDATE(false, true, PAD_Y, 2);
        CHECK(!(got & PAD_Y) && cl_mask() == 2 && strstr(g_last_log, "Attack: locked"), "fix: after ~12 s of Game Over the first press is refused (%s)", g_last_log);
        // the holder gone after Game Over (the driver's load branch: no Game Over return, no holder, no cl_paused): the lease runs out
        for (int i = 0; i < 40; i++) { g_now += 17; UPDATE(true, true, 0, 2); }
        g_now += CL_LEASE_MS + 1;
        UPDATE(false, true, PAD_Y, 0);
        CHECK((got & PAD_Y), "fix: a holder gone after Game Over still lets go after the lease");
        // no lock held: the Game Over return changes nothing
        hold(0);
        { uint64_t at0 = CL.at; for (int i = 0; i < 100; i++) { g_now += 17; UPDATE(true, true, 0, 0); } CHECK(cl_mask() == 0 && CL.at == at0, "no lock: the Game Over return changes nothing"); }
#undef UPDATE
    }
    // ---- (s328 hlgo) the holder REMOVED (sora_totk_heartless.h hl_remove_all / hl_remove_kind -> cl_drop): TotK's Game Over -> Continue
    // with TOTK_SORA_HLGO 1 (heartless_gameover before gameover_frame: the GameOver_* screen gone after it was up = they go), then the
    // "after the screen" stretch (Game Over returns, tclhole's cl_paused) and free play. LoK's end state: no lock after Continue.
    {
        uint64_t got = 0;
        HlGoEdge eg = {0};
        bool will = true;   // the Lingering Will out (holds 2 while out)
#define UPDATE2(open, gor, press, drop) do { if (hlgo_edge(&eg, true, will, open)) { will = false; if (drop) cl_drop("Game Over -> Continue"); } \
                                             if (gor) { cl_paused(); break; } frame(press); got = g_pad.pressed; if (will) hold(2); } while (0)
        g_pad_ok = true, M.sub = -1, M.cursor = 0, M.shortcut = false, g_now += 1000;
        // control: removed at Continue WITHOUT cl_drop: tclhole's cl_paused renews a lock whose Will is gone
        UPDATE2(false, false, 0, false);
        CHECK(cl_mask() == 2, "hlgo control: the Will holds");
        for (int i = 0; i < 330; i++) { g_now += 17; UPDATE2(true, true, 0, false); }    // ~5.6 s GameOver_00 up
        CHECK(will && eg.armed, "hlgo: the screen up with the Will out arms the edge");
        for (int i = 0; i < 360; i++) { g_now += 17; UPDATE2(false, true, 0, false); }   // ~6.1 s "after the screen"
        CHECK(!will && !eg.armed, "hlgo: the first update with the screen gone removes him (once)");
        g_now += 17;
        UPDATE2(false, false, PAD_Y, false);
        CHECK(!(got & PAD_Y) && strstr(g_last_log, "Attack: locked"), "hlgo control (no cl_drop): the first free-play press refused by a holder already gone (%s)", g_last_log);
        g_now += CL_LEASE_MS + 1;
        UPDATE2(false, false, PAD_Y, false);
        CHECK((got & PAD_Y) && strstr(g_last_log, "holder stopped"), "hlgo control: only the lease lets go, 500 ms into free play (%s)", g_last_log);
        // with cl_drop: every command back at the removal; the after-stretch's cl_paused then renews nothing
        will = true, eg.armed = false, g_now += 1000;
        UPDATE2(false, false, 0, true);
        for (int i = 0; i < 330; i++) { g_now += 17; UPDATE2(true, true, 0, true); }
        int logs0 = g_logs;
        g_now += 17;
        UPDATE2(false, true, 0, true);
        CHECK(!will && CL.mask == 0 && g_logs == logs0 + 1 && strstr(g_last_log, "was removed (Game Over -> Continue)"), "cl_drop: the removal lets every group back at once (%s)", g_last_log);
        uint64_t at0 = CL.at;
        for (int i = 0; i < 359; i++) { g_now += 17; UPDATE2(false, true, 0, true); }
        CHECK(CL.mask == 0 && CL.at == at0, "cl_drop: the after-stretch's cl_paused renews nothing");
        g_now += 17;
        logs0 = g_logs;
        UPDATE2(false, false, PAD_Y, true);
        CHECK((got & PAD_Y) && g_logs == logs0, "cl_drop: the first free-play press goes, no \"holder stopped\" line");
        // no lock held: cl_drop does nothing (TOTK_SORA_LWLOCK 0 = CL.mask always 0)
        logs0 = g_logs, at0 = CL.at;
        cl_drop("heartless clear");
        CHECK(CL.mask == 0 && CL.at == at0 && g_logs == logs0, "cl_drop with no lock: nothing (no line)");
        // a new Will after the drop locks again as before
        hold(4);
        CHECK(cl_mask() == 4 && strstr(g_last_log, "Magic + Items locked"), "after cl_drop: a new holder locks again (%s)", g_last_log);
        cl_drop("lw 0");
        CHECK(cl_mask() == 0 && strstr(g_last_log, "was removed (lw 0)"), "cl_drop: lw 0 / a clear lets go at once too");
#undef UPDATE2
    }
    printf("cmdlock_test: %d checks, %d failed: %s\n", g_n, g_fail, g_fail ? "FAIL" : "PASS");
    return g_fail != 0;
}
