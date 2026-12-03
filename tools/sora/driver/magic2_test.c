// Host test of tools/sora/driver/sora_totk_magic2.h's pure part (s322 magic2: Magnet / Reflect + Scan / Leaf Bracer /
// Magic Lock-On, LoK sora_magic2.h + sora_abil_use.h), no game.
// Build + run: sh tools/sora/driver/magic2_test.sh [out dir]
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#pragma clang diagnostic ignored "-Wunused-function"
#pragma clang diagnostic ignored "-Wunused-const-variable"
#define SORA_MG2_HOST
#include "sora_totk_magic2.h"

static int fails, runs;
#define CHECK(c) do { runs++; if (!(c)) { fails++; printf("  FAIL %s:%d %s\n", __FILE__, __LINE__, #c); } } while (0)
static bool near(float a, float b) { return fabsf(a - b) < 1e-3f; }

int main(void) {
    // LoK's numbers (sora_magic2.h, KH2 03system magi / 00battle atkp)
    CHECK(MG_MAG_H[0] == 180 && MG_MAG_H[2] == 360 && MG_MAG_R[0] == 250 && MG_MAG_R[1] == 500 && MG_MAG_R[2] == 800);
    CHECK(MG_MAG_HOLD[0] == 135 && MG_MAG_GROW[2] == 32 && MG_PULL_KB1[0] == 40 && MG_PULL_KB2[2] == 220 && MG_PULL_SWIRL[2] == -12);
    CHECK(MG_REF_LIFE == 55 && MG_REF_R[2][2] == 440 && MG_REF_ROW_B[2] == 669 && MG_REF_IV[1] == 8 && MG_REF_TA == 28 && MG_REF_TB == 6);
    // the scale curve: 0 at the start, 1 at the end, 0.5 half way, clamped
    CHECK(near(mg_curve(0), 0) && near(mg_curve(1), 1) && near(mg_curve(0.5f), 0.5f) && near(mg_curve(-3), 0) && near(mg_curve(9), 1));
    // learned: Magnet at 2 temples, Reflect at 3, keys off = never; the others always
    CHECK(!mg_owned_at(4, 1, true, true) && mg_owned_at(4, 2, true, true) && !mg_owned_at(4, 4, false, true));
    CHECK(!mg_owned_at(5, 2, true, true) && mg_owned_at(5, 3, true, true) && !mg_owned_at(5, 4, true, false));
    CHECK(mg_owned_at(0, 0, false, false) && mg_owned_at(3, 0, false, false));
    // the pull: far = the 20 cm cap toward the centre; at the hold radius = no radial move, only the swirl (flat tangent)
    float o[3];
    float d1[3] = {1000, 0, 0};
    CHECK(mg_pull_step(d1, 80, 0, o) && near(o[0], 20) && near(o[1], 0) && near(o[2], 0));
    float d2[3] = {0, 100, 0};   // straight up 1 m, hold 40: (100 - 40) x 0.1 = 6 cm up; no flat tangent
    CHECK(mg_pull_step(d2, 40, -6, o) && near(o[1], 6) && near(o[0], 0) && near(o[2], 0));
    float d3[3] = {0, 0, 80};    // at the hold radius: radial 0, swirl -3 along (u.z, -u.x) = (1, 0) -> x -3
    CHECK(mg_pull_step(d3, 80, -3, o) && near(o[0], -3) && near(o[2], 0));
    float d4[3] = {0, 0, 10};    // inside the hold radius: pushed out (negative), capped at -20
    CHECK(mg_pull_step(d4, 220, 0, o) && near(o[2], -20));
    float d0[3] = {0, 0, 0};
    CHECK(!mg_pull_step(d0, 40, 0, o));
    // Reflect's burst tier
    CHECK(mg_burst_tier(0) == -1 && mg_burst_tier(1) == 0 && mg_burst_tier(4) == 0 && mg_burst_tier(5) == 1 && mg_burst_tier(9) == 1 && mg_burst_tier(10) == 2);
    CHECK(mg_burst_in(2.0f, 0, 0, 2.4f, 1.5f) && !mg_burst_in(2.5f, 0, 0, 2.4f, 1.5f) && mg_burst_in(0, 2.9f, 0, 2.4f, 1.5f) &&
          !mg_burst_in(0, -1.6f, 0, 2.4f, 1.5f));
    // the abilities (LoK sora_abil_use.h): gate off = as before
    CHECK(pab_gauge_ok(false, false, false, false, false) && !pab_gauge_ok(true, false, false, false, false) && pab_gauge_ok(true, true, false, false, false) &&
          pab_gauge_ok(true, false, false, true, false) && pab_gauge_ok(true, false, false, false, true));
    CHECK(!pab_cure_keeps(false, true, true, 0) && pab_cure_keeps(true, true, true, 0) && !pab_cure_keeps(true, true, true, 1) &&
          !pab_cure_keeps(true, true, false, 0) && !pab_cure_keeps(true, false, true, 0));
    CHECK(pab_maglock_ok(true, true, false, 0) && pab_maglock_ok(true, true, false, 4) && !pab_maglock_ok(true, true, false, 3) &&
          !pab_maglock_ok(true, true, false, 5) && !pab_maglock_ok(true, true, true, 0) && !pab_maglock_ok(false, true, false, 0) && !pab_maglock_ok(true, false, false, 0));
    // the test aid's list
    static const char *const nm[6] = {"fire", "blizzard", "thunder", "cure", "magnet", "reflect"};
    Mg2Test t[8];
    int n = mg2_test_parse("magnet@18.5,reflect@16-40,bogus@3,cure", nm, 6, t, 8);
    CHECK(n == 2 && t[0].spell == 4 && t[0].once && near((float)t[0].from, 18.5f) && t[1].spell == 5 && !t[1].once && near((float)t[1].to, 40));
    CHECK(mg2_test_parse("", nm, 6, t, 8) == 0 && mg2_test_parse("fire@1,fire@2,fire@3", nm, 6, t, 2) == 2);
    printf("magic2_test: %d/%d passed\n", runs - fails, runs);
    return fails != 0;
}
