// Host test of s322 hurtdef: KH2's Defense on Link's incoming damage. The driver's pure parts (sora_totk_def.h hd_pct,
// hd_def_add, hd_dmgctl) and the exe's (runtime/sora_hurt_core.h hs_scale / hs_apply) against Legend of Kairi's OWN code:
// LoK's runtime/sora_abil_use2.h compiled from SORA_BOTW_SRC with its SORA_PAB_TEST (pab_def_add, pab_dmgctl), and the
// lines of sw-a41 runtime/sora_levels.h sl_def_tick (:1696-1703) + runtime/linkpos.c hurt_scale (:2901-2911) pinned
// below (copied at sw-a41 HEAD of s322, unchanged but for names).
// Build + run: sh tools/sora/driver/hurtdef_test.sh
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define SORA_PAB_TEST
#include "sora_abil_use2.h"   // LoK's (the -I of SORA_BOTW_SRC/runtime)
#define HD_HOST_TEST
#include "sora_totk_def.h"
#include "sora_hurt_core.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { g_n++; if (!(c)) { g_fail++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

// ---- pinned LoK lines (oracle)
static int lok_pct(int str, int min_str, int max_str, int def) {   // sora_levels.h sl_def_tick, difficulty Standard (x100)
    typedef struct { int str, min_str, max_str; } Row;
    const Row *e = &(const Row){str, min_str, max_str};
    int lo = e->min_str > 1 ? e->min_str : 1, hi = e->max_str > lo ? e->max_str : lo;
    int v = e->str - (def), v0 = e->str;
    v = v < lo ? lo : v > hi ? hi : v, v0 = v0 < lo ? lo : v0 > hi ? hi : v0;
    int pct = (100 * v + v0 - 1) / v0;
    pct = (pct * 100 + 99) / 100;   // SL_DIFF_TAKEN[1] = 100 (Standard: the only Tears difficulty)
    return pct;
}
static int32_t lok_hurt(int32_t dmg, int pct) {   // linkpos.c linkpos_hurt_scale_set clamp + hurt_scale's damage
    pct = pct < 0 ? 0 : pct > 1000 ? 1000 : pct;
    if (pct == 100 || dmg <= 0) return dmg;
    int32_t d = (int32_t)(((int64_t)dmg * pct + 99) / 100);
    if (d < 1) d = 1;
    return d;
}

int main(void) {
    // the formula, every row shape: str 0..120, MinStr 0..12, MaxStr 0..40, Def 0..80 (KH2 lvpm: Str <= 86, MaxStr <= 30)
    long diff = 0;
    for (int s = 0; s <= 120; s++)
        for (int mn = 0; mn <= 12; mn++)
            for (int mx = 0; mx <= 40; mx += 1)
                for (int d = 0; d <= 80; d += 1) diff += hd_pct(s, mn, mx, d) != lok_pct(s, mn, mx, d);
    CHECK(diff == 0, "hd_pct = LoK sl_def_tick's percent on every row (%ld differ)", diff);
    // Defender / Damage Control = LoK's own pab_def_add / pab_dmgctl (gate on, the ability equipped or not)
    long dd = 0, dc = 0;
    for (int eq = 0; eq < 2; eq++)
        for (int mx = -1; mx <= 120; mx++)
            for (int l = -2; l <= mx + 2; l++) {
                dd += hd_def_add(eq, l, mx) != pab_def_add(true, eq, l, mx);
                for (int p = 0; p <= 200; p += 17) dc += hd_dmgctl(eq, l, mx, p) != pab_dmgctl(true, eq, l, mx, p);
            }
    CHECK(dd == 0 && dc == 0, "Defender / Damage Control = LoK's (%ld / %ld differ)", dd, dc);
    CHECK(HD_DEFENDER_DEF == PAB_DEFENDER_DEF && HD_DMGCTL_PCT == PAB_DMGCTL_PCT && HD_DMGCTL_FRAC == PAB_DMGCTL_FRAC &&
          HD_DEFENDER_ID == PAB_DEFENDER && HD_DMGCTL_ID == PAB_DAMAGE_CONTROL, "the KH2 constants and ids = LoK's");
    // the exe's scale = LoK's hurt_scale (damage, pct incl. the clamp)
    long hd = 0;
    for (int dmg = -3; dmg <= 400; dmg++)
        for (int p = -5; p <= 1100; p += 3) hd += hs_scale(dmg, hs_clamp_pct(p)) != lok_hurt(dmg, p);
    CHECK(hd == 0, "hs_scale = LoK's hurt_scale (%ld differ)", hd);
    // the pair: attack sum always, non-attack sum unless a fall type is in it
    int32_t a, b;
    CHECK(!hs_apply(2, 0, 0, 100, &a, &b) && a == 2 && b == 0, "pct 100 = nothing changes");
    CHECK(hs_apply(2, 0, 0, 34, &a, &b) && a == 1 && b == 0, "a 2 hit at x34%% = 1");
    CHECK(hs_apply(0, 8, 0x400, 50, &a, &b) && a == 0 && b == 4, "a non-attack (fire / cold) 8 at x50%% = 4");
    CHECK(!hs_apply(0, 18, HS_FALL_BITS, 34, &a, &b) && b == 18, "a fall is never scaled");
    CHECK(hs_apply(4, 18, HS_FALL_BITS | 0x400, 50, &a, &b) && a == 2 && b == 18, "fall mixed in: the hit scaled, the non-attack sum whole");
    CHECK(hs_apply(3, 0, 0, 1, &a, &b) && a == 1, "at least 1");
    // the live cases (KH2 lvpm LV1 row of the bake: Str 5, MinStr 1, MaxStr 3; Sora Def LV1 2, LV20 13, LV50 28)
    CHECK(hd_pct(5, 1, 3, 2) == 100, "LV1 Sora vs a world-LV1 enemy = x100%% (Str 5 - Def 2 = 3 = MaxStr)");
    CHECK(hd_pct(5, 1, 3, 13) == 34 && hd_pct(5, 1, 3, 28) == 34, "LV20 / LV50 Sora vs world LV1 = x34%% (V 1 of 3)");
    CHECK(hd_pct(5, 1, 3, 2 + 3) == 34, "LV1 + Defender = x34%%");
    CHECK(hd_pct(5, 1, 3, 2 + 1) == 67, "LV1 + a Guard 10..19 shield (Def +1) = x67%%");
    CHECK(hd_dmgctl(true, 3, 12, 100) == 50 && hd_dmgctl(true, 4, 12, 100) == 100, "Damage Control at 3 / 12 halves, at 4 / 12 not");
    CHECK(hd_def_add(true, 3, 12) == 3 && hd_def_add(true, 4, 12) == 0 && hd_def_add(false, 3, 12) == 0, "Defender at <= 1/4");
    CHECK(hs_scale(2, 34) == 1 && hs_scale(2, 50) == 1 && hs_scale(2, 67) == 2 && hs_scale(8, 34) == 3, "a Construct's 2 / a Bokoblin's 8");
    printf("hurtdef_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail != 0;
}
