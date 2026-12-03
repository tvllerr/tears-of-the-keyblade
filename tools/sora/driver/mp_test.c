// Host test of tools/sora/driver/sora_totk_magic.h's MP + tier rules after they started compiling LoK's own (sw-a41
// runtime/sora_mp_core.h, s321 share3), no game. Two parts:
//  1. the core in Tears' setup (the four spells, the Cure rule, the tier rows);
//  2. DIFFERENTIAL: the pinned pre-share functions (mp_old_s321.inc, sora-totk eaf8e57, renamed) and today's sora_totk_magic.h
//     (its pure part, SORA_MG_HOST) side by side on random scripts: casts of each spell (its cost: Cure = all MP), MP orbs /
//     items / Limit / throw spends, MP Charge ticks incl. 0 / huge / tiny, a gain ending a charge at exactly 0, the forms'
//     no-Magic hook, out-of-range spells, start settings (TOTK_SORA_MP_CHARGE, _SPTIER*), Sora's LV: after every step MP (memcmp)
//     and every return must match, and the no-Magic hook must be asked the same number of times.
// Build + run: sh tools/sora/driver/mp_test.sh [out dir] [scenarios]
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#pragma clang diagnostic ignored "-Wunused-function"
#pragma clang diagnostic ignored "-Wunused-const-variable"
#define SORA_MG_HOST
#include "sora_totk_magic.h"

static int fails, runs;
#define CHECK(c) do { runs++; if (!(c)) { fails++; printf("  FAIL %s:%d %s\n", __FILE__, __LINE__, #c); } } while (0)

// ---------------------------------------------------------------- side 0: the pinned pre-share functions, renamed
#define MP O_MP
#define g_mp_charge_time o_g_mp_charge_time
#define mp_charging o_mp_charging
#define mp_change o_mp_change
#define mp_tick o_mp_tick
#define mp_cost_delta o_mp_cost_delta
#define g_mg_no_magic o_g_mg_no_magic
#define spell_state o_spell_state
#define magic_ok o_magic_ok
#define g_sp_lv2 o_g_sp_lv2
#define g_sp_lv3 o_g_sp_lv3
#define g_sp_force o_g_sp_force
#define SP_FIRE_R O_SP_FIRE_R
#define SP_FIRE_LAST O_SP_FIRE_LAST
#define SP_FIRE_H O_SP_FIRE_H
#define SP_POW O_SP_POW
#define SP_THU_R O_SP_THU_R
#define SP_BLIZ_SPD O_SP_BLIZ_SPD
#define SP_BLIZ_LIFE O_SP_BLIZ_LIFE
#define SP_BLIZ_RAD O_SP_BLIZ_RAD
#define SP_CURE_X2 O_SP_CURE_X2
#define spell_tier_of o_spell_tier_of
#include "mp_old_s321.inc"
#undef MP
#undef g_mp_charge_time
#undef mp_charging
#undef mp_change
#undef mp_tick
#undef mp_cost_delta
#undef g_mg_no_magic
#undef spell_state
#undef magic_ok
#undef g_sp_lv2
#undef g_sp_lv3
#undef g_sp_force
#undef SP_FIRE_R
#undef SP_FIRE_LAST
#undef SP_FIRE_H
#undef SP_POW
#undef SP_THU_R
#undef SP_BLIZ_SPD
#undef SP_BLIZ_LIFE
#undef SP_BLIZ_RAD
#undef SP_CURE_X2
#undef spell_tier_of

static bool g_nomagic;
static int g_asked[2], g_side;
static bool no_magic(void) { g_asked[g_side]++; return g_nomagic; }

static bool own_magnet_only(int sp) { return sp == SPELL_MAGNET; }
static void core_tests(void) {
    MP = (MpState){100, 100, 0, 0};
    CHECK(mp_change(-12) == 0 && MP.mp == 88 && spell_state(SPELL_FIRE) == 0 && magic_ok());
    CHECK(mp_change(-74) == 0 && spell_state(SPELL_FIRE) == 0 && spell_state(SPELL_BLIZZARD) == 2 && spell_state(SPELL_CURE) == 0);
    CHECK(mp_change(mp_cost_delta(SPELL_CURE)) == 1 && mp_charging() && MP.mp == 0 && MP.charge == 3000 && spell_state(SPELL_FIRE) == 5);
    CHECK(mp_change(+100) == 0 && MP.charge == 1800 && mp_tick(1800) == 1 && !mp_charging() && MP.mp == 100);
    CHECK(spell_state(-1) == 5 && spell_state(NSPELL) == 5);
    // (s322 magic2) Magnet / Reflect: greyed while not owned (no hook = the menu before), else their own cost (30 / 10)
    MP = (MpState){100, 100, 0, 0};
    CHECK(spell_state(SPELL_MAGNET) == 5 && spell_state(SPELL_REFLECT) == 5 && !spell_owned(SPELL_MAGNET) && spell_owned(SPELL_CURE));
    int lst[NSPELL];
    CHECK(spell_list(lst) == 4 && lst[0] == SPELL_FIRE && lst[3] == SPELL_CURE);
    g_mg_owned = own_magnet_only;
    CHECK(spell_state(SPELL_MAGNET) == 0 && spell_state(SPELL_REFLECT) == 5 && spell_list(lst) == 5 && lst[4] == SPELL_MAGNET);
    CHECK(mp_change(-80) == 0 && spell_state(SPELL_MAGNET) == 2 && mp_cost_delta(SPELL_MAGNET) == -30 && KH_SPELLS[SPELL_REFLECT].cost == 10);
    g_mg_owned = NULL;
    CHECK(spell_label_t(SPELL_FIRE, 2) == 4 && spell_label_t(SPELL_MAGNET, 0) == 36 && spell_label_t(SPELL_MAGNET, 2) == 38 &&
          spell_label_t(SPELL_REFLECT, 0) == 39 && spell_label_t(SPELL_REFLECT, 2) == 41);
    MP = (MpState){100, 100, 0, 0};
    CHECK(spell_tier_of(24) == 0 && spell_tier_of(25) == 1 && spell_tier_of(50) == 2);
    CHECK(cure_quarters(8, 0) == 8 && cure_quarters(8, 1) == 12 && cure_quarters(8, 2) == 16 && cure_quarters(1, 0) == 1);   // (Tears' Cure: glue, the x2 row is the core's)
    CHECK(!memcmp(SP_FIRE_R, O_SP_FIRE_R, sizeof SP_FIRE_R) && !memcmp(SP_FIRE_LAST, O_SP_FIRE_LAST, sizeof SP_FIRE_LAST) &&
          !memcmp(SP_POW, O_SP_POW, sizeof SP_POW) && !memcmp(SP_THU_R, O_SP_THU_R, sizeof SP_THU_R) &&
          !memcmp(SP_BLIZ_SPD, O_SP_BLIZ_SPD, sizeof SP_BLIZ_SPD) && !memcmp(SP_BLIZ_LIFE, O_SP_BLIZ_LIFE, sizeof SP_BLIZ_LIFE) &&
          !memcmp(SP_CURE_X2, O_SP_CURE_X2, sizeof SP_CURE_X2) && !memcmp(SP_FIRE_H, O_SP_FIRE_H, sizeof SP_FIRE_H) &&
          !memcmp(SP_BLIZ_RAD, O_SP_BLIZ_RAD, sizeof SP_BLIZ_RAD));
}

static uint64_t g_rng = 0x4ea3321;
static uint32_t rr(void) { g_rng ^= g_rng << 13, g_rng ^= g_rng >> 7, g_rng ^= g_rng << 17; return (uint32_t)(g_rng >> 16); }
static int pick(int lo, int hi) { return lo + (int)(rr() % (uint32_t)(hi - lo + 1)); }
static int g_bad;
static void fail(int sc, int st, const char *what, long a, long b) {
    fails++;
    if (g_bad++ < 8)
        printf("  FAIL differential: scenario %d step %d %s: %ld / %ld  MP %a/%a %a/%a %a/%a %a/%a asked %d/%d\n", sc, st, what, a, b, O_MP.mp, MP.mp,
               O_MP.mp_max, MP.mp_max, O_MP.charge, MP.charge, O_MP.charge_total, MP.charge_total, g_asked[0], g_asked[1]);
}
static void differential(int scenarios) {
    long casts = 0, charges = 0, ends = 0, exact0 = 0, gains = 0, states = 0, tiers = 0;
    for (int sc = 0; sc < scenarios; sc++) {
        float mx = sc % 4 ? 100 : (float)pick(1, 400) + (rr() % 3 ? 0 : (float)(rr() % 100) / 7.0f);
        O_MP = (__typeof__(O_MP)){mx, mx, 0, 0}, MP = (MpState){mx, mx, 0, 0};
        o_g_mp_charge_time = g_mp_charge_time = sc % 3 ? 3000 : (float)pick(1, 6000) / (float)pick(1, 4);   // (TOTK_SORA_MP_CHARGE > 0)
        o_g_sp_lv2 = g_sp_lv2 = 25, o_g_sp_lv3 = g_sp_lv3 = 50, o_g_sp_force = g_sp_force = 0;
        o_g_mg_no_magic = g_mg_no_magic = sc % 2 ? no_magic : NULL;
        for (int st = 0; st < 1500; st++) {
            int op = (int)(rr() % 100), r0 = 0, r1 = 0;
            const char *what = "?";
            if (op < 25) {   // a cast fires (magic_post: mp_change(mp_cost_delta(spell)))
                int sp = pick(0, SPELL_CURE);   // (s322 magic2: the pinned side knows the first four; Magnet / Reflect: core_tests)
                bool was = mp_charging();
                r0 = o_mp_change(o_mp_cost_delta(sp)), r1 = mp_change(mp_cost_delta(sp));
                casts++, charges += !was && mp_charging(), what = "cast";
            } else if (op < 45) {   // MP Charge ticks (magic_post: the update's KH frames)
                float kh = rr() % 5 ? (float)pick(0, 40) / (rr() % 2 ? 10.0f : 1.0f) : rr() % 2 ? (float)pick(0, 4000) : (float)rr() / 65536.0f;
                bool was = mp_charging();
                r0 = o_mp_tick(kh), r1 = mp_tick(kh);
                ends += was && !mp_charging(), what = "tick";
            } else if (op < 60) {   // an MP orb / an item / a Limit / a throw
                int d = rr() % 3 ? pick(1, 30) : rr() % 2 ? -pick(1, 120) : pick(-100000, 100000);
                if (rr() % 9 == 0) d = 0;
                float q = MP.charge / 12.0f;
                if (mp_charging() && rr() % 3 == 0 && q == floorf(q) && q > 0 && q < 100000) d = (int)q;
                exact0 += mp_charging() && d > 0 && MP.charge == (float)d * 12.0f;
                r0 = o_mp_change(d), r1 = mp_change(d);
                gains++, what = "change";
            } else if (op < 85) {   // the Magic page / shortcut states + the top page
                g_nomagic = rr() % 6 == 0;
                for (int sp = -1; sp <= SPELL_CURE; sp++) {   // (s322 magic2: the four both sides know)
                    g_side = 0, r0 = o_spell_state(sp);
                    g_side = 1, r1 = spell_state(sp);
                    runs++;
                    if (r0 != r1) fail(sc, st, "spell_state", r0, r1);
                    states++;
                }
                g_side = 0, r0 = o_magic_ok();
                g_side = 1, r1 = magic_ok();
                what = "magic_ok";
            } else if (op < 95) {   // the tier
                int lv = rr() % 4 ? pick(1, 99) : pick(-5, 140);
                if (rr() % 5 == 0) o_g_sp_force = g_sp_force = pick(-2, 6);
                if (rr() % 7 == 0) o_g_sp_lv2 = g_sp_lv2 = pick(0, 99), o_g_sp_lv3 = g_sp_lv3 = pick(0, 99);
                r0 = o_spell_tier_of(lv), r1 = spell_tier_of(lv);
                tiers++, what = "tier";
            } else {   // a full refill (save point, form exit) / MP set
                float v = rr() % 2 ? (float)pick(-50, 500) : MP.mp_max;
                O_MP.mp = MP.mp = v, O_MP.charge = O_MP.charge_total = MP.charge = MP.charge_total = 0;
                what = "set";
            }
            runs++;
            if (r0 != r1 || memcmp(&O_MP, &MP, sizeof MP) || g_asked[0] != g_asked[1]) fail(sc, st, what, r0, r1);
            g_asked[0] = g_asked[1] = 0;
        }
    }
    printf("  differential: %d scenarios x 1500 steps, %ld casts (%ld started MP Charge), %ld charges ended by ticks, %ld gains / spends"
           " (%ld ending a charge at exactly 0), %ld entry states, %ld tiers, %d mismatches\n",
           scenarios, casts, charges, ends, gains, exact0, states, tiers, g_bad);
    CHECK(charges > scenarios && ends > scenarios / 2 && exact0 > scenarios / 4 && states > scenarios * 100);
}

int main(int argc, char **argv) {
    core_tests();
    differential(argc > 1 ? atoi(argv[1]) : 300);
    printf("mp_test: %d/%d passed\n", runs - fails, runs);
    return fails ? 1 : 0;
}
