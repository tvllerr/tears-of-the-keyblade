// Host test of tools/sora/driver/sora_totk_firelight.h's pure part (LoK firelight_tick / flamefront_tick / ff_shape /
// fire_name_ok rules), no game. Build + run: sh tools/sora/driver/firelight_test.sh
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define FIRELIGHT_HOST
#include "sora_totk_firelight.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { g_n++; if (!(c)) { g_fail++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static FlFire mk(uint64_t a, const char *n, float x, float y, float z) {
    FlFire f = {.actor = a, .id = (uint32_t)a};
    f.pos[0] = x, f.pos[1] = y, f.pos[2] = z;
    snprintf(f.name, sizeof f.name, "%s", n);
    return f;
}

int main(void) {
    // ---- LoK fire_name_ok on TotK's names (S323_HELPER_WORLDRECON C4 + actors.txt)
    const char *yes[] = {"FireWood", "FireWoodLong", "Item_CookSetOnFire", "Item_CookSet", "DgnObj_Fire_Torch_A_01", "FidObj_TorchStandOn_A_01",
                         "MinusObj_EnemySpot_PoleTorch_A_00", "FldObj_HangedLamp_A", "DgnObj_Candlestick", "Obj_Plant_IvyBurn_A_01",
                         "DgnObj_IvyBurn", "TwnObj_BaseCampPoleTorch_A_01"};
    for (size_t i = 0; i < sizeof yes / sizeof *yes; i++) CHECK(fl_name_ok(yes[i]), "%s is a fire object", yes[i]);
    const char *no[] = {"Enemy_Bokoblin_Junior", "Animal_Boar_A", "Weapon_Sword_043", "FldObj_EnemyBaseCampBonfire_A_01", "Obj_Tree", "", NULL};
    for (size_t i = 0; i < sizeof no / sizeof *no; i++) CHECK(!fl_name_ok(no[i]), "%s is not (LoK's name list)", no[i] ? no[i] : "NULL");
    CHECK(fl_name_ok("Animal_Insect_Lamp"), "LoK: Animal_Insect_ is not an enemy name");

    // ---- ff_shape = LoK's
    float up, r;
    ff_shape("FireWood", &up, &r);
    CHECK(up == 0.5f && r == 0.7f, "campfire 0.5 / 0.7");
    ff_shape("Item_CookSetOnFire", &up, &r);
    CHECK(up == 0.4f && r == 0.6f, "cooking pot 0.4 / 0.6");
    ff_shape("DgnObj_Candle", &up, &r);
    CHECK(up == 0.15f && r == 0.15f, "candle 0.15 / 0.15");
    ff_shape("DgnObj_Fire_Torch_A_01", &up, &r);
    CHECK(up == 0.6f && r == 0.35f, "torch 0.6 / 0.35");

    // ---- firelight's pick: the nearest within 9 m (strictly)
    const float lp[3] = {0, 0, 0};
    FlFire f[4] = {mk(10, "FireWood", 5, 0, 0), mk(11, "Item_CookSetOnFire", 0, 0, 3), mk(12, "DgnObj_Fire_Torch_A_01", 8.99f, 0, 0),
                   mk(13, "FldObj_HangedLamp_A", 9, 0, 0)};
    CHECK(fl_nearest(f, 4, lp) == 1, "nearest = the pot at 3 m");
    CHECK(fl_nearest(f + 3, 1, lp) == -1, "9.0 m is out (LoK: d < FL_SCAN^2)");
    CHECK(fl_nearest(f + 2, 1, lp) == 0, "8.99 m is in");
    CHECK(fl_nearest(f, 0, lp) == -1, "no fire");

    // ---- flamefront's two nearest within 14 m, held in slot 1
    float out[8];
    int nf = ff_two(f, 4, lp, NULL, out);
    CHECK(nf == 2, "two flames (%d)", nf);
    CHECK(out[0] == 0 && fabsf(out[1] - 0.4f) < 1e-6f && out[2] == 3 && out[3] == 0.6f, "slot 0 = the pot + its shape");
    CHECK(out[4] == 5 && fabsf(out[5] - 0.5f) < 1e-6f && out[7] == 0.7f, "slot 1 = the campfire + its shape");
    FlFire far = mk(20, "FireWood", 14.01f, 0, 0);
    CHECK(ff_two(&far, 1, lp, NULL, out) == 0 && out[3] == 0, "14.01 m: none");
    const float hp[3] = {1, 2, 3};
    nf = ff_two(f, 4, lp, hp, out);
    CHECK(nf == 2 && out[4] == 1 && fabsf(out[5] - 2.35f) < 1e-6f && out[6] == 3 && out[7] == 0.3f, "the torch in hand takes slot 1 (LoK)");
    nf = ff_two(NULL, 0, lp, hp, out);
    CHECK(nf == 1 && out[3] == 0 && out[7] == 0.3f, "only the torch: slot 1 alone");
    // order independence of the two picks
    FlFire g[3] = {mk(1, "FireWood", 10, 0, 0), mk(2, "FireWood", 2, 0, 0), mk(3, "FireWood", 6, 0, 0)};
    ff_two(g, 3, lp, NULL, out);
    CHECK(out[0] == 2 && out[4] == 6, "2 m then 6 m (got %.0f, %.0f)", out[0], out[4]);

    // ---- the fade: in over FL_FADE s, a new fire only after the old one faded out
    FlFade s = {0};
    const float p1[3] = {1, 0, 0}, p2[3] = {2, 0, 0};
    CHECK(fl_fade(&s, 10, p1, 0.1f) == 1 && fabsf(s.w - 0.1f / FL_FADE) < 1e-5f, "fire 10 takes over, fades in");
    for (int i = 0; i < 10; i++) fl_fade(&s, 10, p1, 0.1f);
    CHECK(s.w == 1 && s.cur == 10, "full after FL_FADE");
    CHECK(fl_fade(&s, 11, p2, 0.1f) == 0 && s.cur == 10 && s.w < 1, "another fire: the old one fades out first");
    int ev = 0, k = 0;
    while (s.cur == 10 && k++ < 20) ev = fl_fade(&s, 11, p2, 0.1f);
    CHECK(ev == 2 && s.w == 0, "faded out (ev %d)", ev);
    CHECK(fl_fade(&s, 11, p2, 0.1f) == 1 && s.cur == 11 && s.cur_p[0] == 2, "then fire 11 fades in");
    for (k = 0; k < 20 && s.cur; k++) fl_fade(&s, 0, p2, 0.1f);
    CHECK(s.cur == 0 && s.w == 0, "no fire: off");
    FlFade s2 = {0};
    CHECK(fl_fade(&s2, FL_HELD, p1, 0) == 1 && s2.w == 1, "dt 0 = a full step (LoK)");

    // ---- the flicker + the block
    float lo = 9, hi = -9;
    for (int i = 0; i < 20000; i++) {
        float v = fl_flicker(i * 0.0137);
        lo = fminf(lo, v), hi = fmaxf(hi, v);
    }
    CHECK(lo >= 0.76f - 1e-5f && hi <= 1.0f + 1e-5f && hi - lo > 0.1f, "flicker in 0.76 .. 1.0 (%.3f .. %.3f)", lo, hi);
    float blk[8];
    FlFade s3 = {.cur = 10, .cur_p = {1, 2, 3}, .w = 1};
    fl_block(&s3, 0.0, 100, 60, blk);
    CHECK(blk[0] == 1 && fabsf(blk[1] - 2.6f) < 1e-6f && blk[2] == 3 && blk[3] == 6.0f, "flame 0.6 m up, reach 6 m");
    CHECK(blk[4] == 1.0f && blk[5] == 0.55f && blk[6] == 0.22f, "LoK's warm colour");
    CHECK(fabsf(blk[7] - fl_flicker(0.0)) < 1e-6f, "strength 100 %% x w 1 x flicker");
    s3.w = 0.5f;
    fl_block(&s3, 0.0, 200, 60, blk);
    CHECK(fabsf(blk[7] - fl_flicker(0.0)) < 1e-6f, "200 %% x w 0.5");
    CHECK(FIRELIGHT_DEFAULT == 0 || FIRELIGHT_DEFAULT == 1, "default key");

    printf("firelight_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
