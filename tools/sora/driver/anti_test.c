// Host test of tools/sora/driver/sora_totk_anti.h's pure part (LoK sora_anti.h: the chance rows, the roll / points rules of
// anti_choice, the 6-bar gauge, the Revert rule, the life watch's no-heal / x1.5 arithmetic), no game.
// Build + run: sh tools/sora/driver/anti_test.sh
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define SORA_ANTI_HOST
#include "sora_totk_anti.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { g_n++; if (!(c)) { g_fail++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

// KH2 FM's numbers as the bake has them (sstm AntiForm* / FinalFormSubCount, fmlv form 6): a fixture here, never in the driver
static AnCore mk(void) {
    AnCore c;
    memset(&c, 0, sizeof c);
    c.on = 1, c.sub = 6, c.final_sub = 10, c.drive_count = 5, c.dmg_pct = 150, c.revert = 1, c.cap = -1;
    c.ch[0] = (AnChance){25, 10}, c.ch[1] = (AnChance){10, 5}, c.ch[2] = (AnChance){0, 0}, c.nch = 3;
    c.rng = 1;
    return c;
}
// a seed whose next anc_rand100 is below / at or above <lim>
static uint32_t seed_for(bool below, int lim) {
    for (uint32_t s = 1; s < 100000; s += 2) {
        AnCore t = mk();
        t.rng = s;
        int r = anc_rand100(&t);
        if (below ? r < lim : r >= lim) return s;
    }
    return 1;
}
static AnIn base_in(void) { return (AnIn){.allowed = true, .party = true, .battle = true, .ready = true}; }

int main(void) {
    AnCore c = mk();
    int ch, r, b;
    // ---- the chance rows (LoK ANTI_CHANCE walk: the points BEFORE this Drive)
    CHECK(anc_chance(&c, 0) == 0 && anc_chance(&c, 4) == 0, "0..4 points: 0 %%");
    CHECK(anc_chance(&c, 5) == 10 && anc_chance(&c, 9) == 10, "5..9 points: 10 %%");
    CHECK(anc_chance(&c, 10) == 25 && anc_chance(&c, 99) == 25, "10+ points: 25 %%");

    // ---- off / already Anti / free / Infinite Drive: nothing changes
    AnIn in = base_in();
    c.pts = 7, c.on = 0;
    CHECK(anc_choice(&c, &in, &ch, &r, &b) == ANR_OFF && c.pts == 7, "fmanti 0: no roll, no points");
    c.on = 1, in.is_anti = true;
    CHECK(anc_choice(&c, &in, &ch, &r, &b) == ANR_SAME && c.pts == 7, "Anti itself: as is");
    in = base_in(), in.free_cost = true;
    CHECK(anc_choice(&c, &in, &ch, &r, &b) == ANR_FREE && c.pts == 7, "free (test aid / Debug row): no roll");
    in = base_in(), in.inf = true;
    CHECK(anc_choice(&c, &in, &ch, &r, &b) == ANR_INF && c.pts == 7, "Infinite Drive: no roll, no point");

    // ---- antiforce: +1 - AntiFormSubCount (floor 0), once; the Debug row keeps it
    in = base_in(), c.force = 1, c.pts = 10;
    CHECK(anc_choice(&c, &in, &ch, &r, &b) == ANR_FORCED && c.pts == 5 && !c.force, "forced: 10 + 1 - 6 = 5, used up");
    c.force = 1, c.pts = 2;
    CHECK(anc_choice(&c, &in, &ch, &r, &b) == ANR_FORCED && c.pts == 0, "forced: 2 + 1 - 6 = floor 0");
    c.force = 1, c.pts = 3, in.ready = false;
    CHECK(anc_choice(&c, &in, &ch, &r, &b) == ANR_FORCE_NOT_READY && c.pts == 3 && !c.force, "forced, body not loaded: the form as picked");
    in = base_in(), in.free_cost = true, in.no_force = true, c.force = 1;
    CHECK(anc_choice(&c, &in, &ch, &r, &b) == ANR_FREE && c.force == 1, "the Debug row: no Anti, antiforce kept");
    in = base_in(), in.free_cost = true, c.force = 1, c.pts = 0;
    CHECK(anc_choice(&c, &in, &ch, &r, &b) == ANR_FORCED, "a free drive (the live \"form N\") still takes antiforce");
    c.force = 0;

    // ---- Final: - FinalFormSubCount, no roll
    in = base_in(), in.is_final = true, c.pts = 14;
    CHECK(anc_choice(&c, &in, &ch, &r, &b) == ANR_FINAL && c.pts == 4 && r == -1, "Final: 14 - 10 = 4, no roll");
    c.pts = 6;
    CHECK(anc_choice(&c, &in, &ch, &r, &b) == ANR_FINAL && c.pts == 0, "Final: floor 0");

    // ---- locked / the party check first: no roll, no point
    in = base_in(), in.allowed = false, c.pts = 8;
    CHECK(anc_choice(&c, &in, &ch, &r, &b) == ANR_LOCKED && c.pts == 8, "not unlocked: no roll");
    in = base_in(), in.party = false;
    CHECK(anc_choice(&c, &in, &ch, &r, &b) == ANR_PARTY && c.pts == 8, "no Donald + Goofy: no roll, no point");

    // ---- the roll: the points before, then + 1; a hit in battle = Anti, - AntiFormSubCount
    in = base_in(), c.pts = 0;
    CHECK(anc_choice(&c, &in, &ch, &r, &b) == ANR_MISS && ch == 0 && b == 0 && c.pts == 1, "0 points: 0 %%, + 1");
    c.pts = 10, c.rng = seed_for(true, 25);
    CHECK(anc_choice(&c, &in, &ch, &r, &b) == ANR_HIT && ch == 25 && r < 25 && c.pts == 5, "10 points, roll < 25 in battle: Anti, 11 - 6 = 5");
    c.pts = 10, c.rng = seed_for(false, 25);
    CHECK(anc_choice(&c, &in, &ch, &r, &b) == ANR_MISS && r >= 25 && c.pts == 11, "10 points, roll >= 25: no, 11");
    in.battle = false, c.pts = 10, c.rng = seed_for(true, 25);
    CHECK(anc_choice(&c, &in, &ch, &r, &b) == ANR_MISS && c.pts == 11, "a hit outside battle: no Anti, + 1");
    in = base_in(), in.ready = false, c.pts = 5, c.rng = seed_for(true, 10);
    CHECK(anc_choice(&c, &in, &ch, &r, &b) == ANR_HIT_NOT_READY && ch == 10 && c.pts == 6, "a hit, body not loaded: no, + 1");
    in = base_in(), c.pts = 5, c.rng = seed_for(true, 10);
    CHECK(anc_choice(&c, &in, &ch, &r, &b) == ANR_HIT && c.pts == 0, "5 points, a 10 %% hit: 6 - 6 = 0");
    // the roll's spread (LoK's LCG): about 25 % hits at 10 points
    int hits = 0;
    c.rng = 12345;
    for (int i = 0; i < 4000; i++) {
        c.pts = 10;
        hits += anc_choice(&c, &in, &ch, &r, &b) == ANR_HIT;
    }
    CHECK(hits > 850 && hits < 1150, "4000 rolls at 25 %%: %d hits", hits);

    // ---- the gauge (re:0x3C17C0: AntiFormDriveCount - 2 + 3) and the Revert rule
    CHECK(anc_gauge_bars(&c) == 6.0f, "6 bars");
    c.revert = 1;
    CHECK(!anc_revert_ok(&c, true) && anc_revert_ok(&c, false), "KH2: no Revert in battle, allowed outside");
    c.revert = 0;
    CHECK(!anc_revert_ok(&c, false), "antirevert 0: never");
    c.revert = 2;
    CHECK(anc_revert_ok(&c, true), "antirevert 2: always");

    // ---- the life watch (quarter hearts)
    c = mk();
    int what, d;
    CHECK(anc_life(&c, 40, true, &what, &d) == -1 && what == 1 && c.cap == 40, "first tick: the cap");
    CHECK(anc_life(&c, 48, true, &what, &d) == 40 && what == 2 && c.cap == 40 && c.blocked == 1, "a heal: undone to 40");
    CHECK(anc_life(&c, 36, true, &what, &d) == 34 && what == 3 && d == 4 && c.cap == 34, "4 taken x1.5: 2 more, 34");
    CHECK(anc_life(&c, 33, true, &what, &d) == -1 && what == 3 && c.cap == 33, "1 taken: 0.5 carried, nothing written");
    CHECK(anc_life(&c, 32, true, &what, &d) == 31 && c.cap == 31, "1 taken + 0.5 carried: 1 more, 31");
    CHECK(anc_life(&c, 31, true, &what, &d) == -1 && what == 0, "no change: nothing");
    CHECK(anc_life(&c, 0, true, &what, &d) == -1 && what == 0 && c.cap == 31, "0 life: left alone (the game's death)");
    c.dmg_pct = 300, c.frac = 0, c.cap = 4;
    CHECK(anc_life(&c, 1, true, &what, &d) == -1 && c.cap == 1, "x3 at 1 left: the extra never takes the last quarter");
    c.dmg_pct = 100, c.cap = 20;
    CHECK(anc_life(&c, 16, true, &what, &d) == -1 && what == 0 && c.cap == 16, "antidmg 100: off");
    c.heal = 1;
    CHECK(anc_life(&c, 20, true, &what, &d) == -1 && c.cap == 20, "antiheal 1: the heal stays");
    c.heal = 0, c.cap = 20;
    CHECK(anc_life(&c, 24, false, &what, &d) == -1 && c.cap == 24, "not writable: followed");

    printf("anti_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail != 0;
}
