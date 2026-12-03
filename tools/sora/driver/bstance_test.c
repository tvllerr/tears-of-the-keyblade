// Host test of tools/sora/driver/sora_totk_bstance.h's pure part (LoK's battle stance: the state, the hold, the variant
// order, the phase kept at a switch, bsnoanimal), no game. Build + run: sh tools/sora/driver/bstance_test.sh
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define SORA_BSTANCE_HOST
#include "sora_totk_bstance.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { g_n++; if (!(c)) { g_fail++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)
static bool near(float a, float b) { return fabsf(a - b) < 1e-3f; }

int main(void) {
    BsState b;
    // ---- defaults = LoK's
    CHECK(BSTANCE_DEFAULT == 1, "default ON (LoK g_bstance 1)");
    CHECK(BS_KBF_CM == 3400.0f && BS_HOLD_S == 3.0f, "range 3400 cm (kbfieldcm), hold 3 s");
    const int *v = bsg_var();
    CHECK(v[0] == 0 && v[1] == 1 && v[2] == 3 && v[3] == 2, "battle order {0, 1, 3, 2} (LoK mot_st var)");

    // ---- an enemy comes in range: ON at once
    memset(&b, 0, sizeof b);
    CHECK(!bsg_tick(&b, true, -1, 3400, false, 3, 1) && !b.on, "no enemy: field");
    CHECK(!bsg_tick(&b, true, 3500, 3400, false, 3, 1) && !b.on, "enemy at 35 m: field");
    CHECK(!bsg_tick(&b, true, 3400, 3400, false, 3, 1) && !b.on, "exactly the range: not in it (d < range)");
    CHECK(bsg_tick(&b, true, 3399, 3400, false, 3, 1) && b.on && near(b.left, 180), "in range: ON, hold 3 s = 180 KH frames");
    CHECK(!bsg_tick(&b, true, 500, 3400, false, 3, 2) && b.on && near(b.left, 180), "still in range: hold refilled");

    // ---- the enemy is gone: the hold counts down by the KH time, then off
    CHECK(!bsg_tick(&b, true, -1, 3400, false, 3, 2) && b.on && near(b.left, 178), "gone: hold 178 left");
    int ups = 0;
    bool off = false;
    for (int i = 0; i < 200 && !off; i++, ups++) off = bsg_tick(&b, true, -1, 3400, false, 3, 2);
    CHECK(off && !b.on && b.left == 0, "off after the hold");
    CHECK(ups == 89, "178 KH frames left at 2 a tick = 89 more ticks (got %d)", ups);

    // ---- a hit on Sora with no enemy near: ON (reason hit)
    memset(&b, 0, sizeof b);
    CHECK(bsg_tick(&b, true, -1, 3400, true, 3, 1) && b.on && b.hit, "hurt reaction: ON, Sora was hit");
    CHECK(!bsg_tick(&b, true, -1, 3400, false, 3, 1) && b.on && !b.hit, "hurt over: the hold runs");

    // ---- key off: never on; switching the key off while on turns it off at once
    memset(&b, 0, sizeof b);
    for (int i = 0; i < 3; i++) CHECK(!bsg_tick(&b, false, 100, 3400, true, 3, 1) && !b.on, "key off: field (%d)", i);
    CHECK(bsg_tick(&b, true, 100, 3400, false, 3, 1) && b.on, "key on: ON");
    CHECK(bsg_tick(&b, false, 100, 3400, false, 3, 1) && !b.on && b.left == 0, "key off while on: off at once, no hold");

    // ---- hold 0 (bstancehold 0): off the first update with no enemy
    memset(&b, 0, sizeof b);
    CHECK(bsg_tick(&b, true, 100, 3400, false, 0, 1) && b.on, "hold 0: ON in range");
    CHECK(bsg_tick(&b, true, -1, 3400, false, 0, 1) && !b.on, "hold 0: off as soon as the enemy is gone");

    // ---- the distance (hd, dy)
    CHECK(near(bsg_dist(300, 400), 500), "sqrt(hd^2 + dy^2)");

    // ---- bsnoanimal (LoK names rule)
    CHECK(!bsg_animal("Enemy_Bokoblin_Junior", true), "an Enemy_ is a fight");
    CHECK(bsg_animal("Animal_Deer_A", true), "a deer is no fight");
    CHECK(!bsg_animal("Animal_Wolf_A", true) && !bsg_animal("Animal_Bear_A", true), "wolves / bears are");
    CHECK(!bsg_animal("Animal_Deer_A", false), "bsnoanimal 0: every listed actor");

    // ---- the phase kept at a switch (LoK bs_tick, s66 lphase)
    // walk: 40 frames, loops from 0 (flags 1, loop 0): clock 10 -> phase 0.25 -> a 60-frame run looping from 0 -> 15
    float ph = bsg_phase(40, 0, 1, 10);
    CHECK(near(ph, 0.25f) && near(bsg_clock(60, 0, 1, ph), 15), "phase 0.25 kept (15 of 60)");
    // a loop start: 50 frames looping from 10: clock 30 -> (30 - 10) / 40 = 0.5 -> 30 frames looping from 6: 6 + 12 = 18
    ph = bsg_phase(50, 10, 1, 30);
    CHECK(near(ph, 0.5f) && near(bsg_clock(30, 6, 1, ph), 18), "loop start kept out of the phase (got %.2f)", bsg_clock(30, 6, 1, ph));
    CHECK(near(bsg_clock(30, 6, 1, 0), 0), "phase 0 = frame 0 (lo x (ph > 0))");
    CHECK(near(bsg_phase(40, 0, 1, 99), 1) && near(bsg_phase(40, 0, 1, -3), 0), "phase clamped to 0..1");
    CHECK(bsg_phase(0, 0, 1, 5) == 0 && bsg_clock(0, 0, 1, 0.5f) == 0, "no frames: 0");

    printf("bstance_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail != 0;
}
