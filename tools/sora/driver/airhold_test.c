// Host test of tools/sora/driver/sora_totk_airhold.h's pure part (Legend of Kairi's sora_airhold.h rules + KH2's
// curves), no game. Build + run: sh tools/sora/driver/airhold_test.sh
#include <stdint.h>
#include <stdio.h>
#include "sora_params.h"   // (Sora in BotW runtime/: KH_G, KH_FALL_MAX, as the driver build)
#define PI 3.14159265358979f
#define SORA_AH_HOST
#include <stdarg.h>
static void LOG(const char *f, ...) { va_list a; va_start(a, f); vprintf(f, a); va_end(a); putchar('\n'); }
static const char *sora_totk_cfg(const char *k) { (void)k; return NULL; }
#include "sora_totk_kh2data.h"   // (kd_* for the params reader)
#include "sora_totk_params.h"    // (s321 s1: the atkp rows from the bake's params/atkp.json)
#include "sora_totk_airhold.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { g_n++; if (!(c)) { g_fail++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

// run a curve at kh KH frames a step until it is back at its start height (or max_t); out: the top, the time at the
// top's start and end (the hang), the end time
static void run_curve(AhEnt *e, float kh, float max_t, float *top, float *t_top0, float *t_top1, float *t_end) {
    *top = -1e9f, *t_top0 = *t_top1 = *t_end = -1;
    while (e->t < max_t) {
        ah_curve(e, kh);
        if (e->cy > *top + 1e-3f) *top = e->cy, *t_top0 = e->t;
        if (fabsf(e->cy - *top) <= 1.0f) *t_top1 = e->t;   // (the hang sits just under the last rising step)
        if (e->t > 4 && e->cy < 0) { *t_end = e->t; return; }
    }
}

int main(void) {
    // ---- re:0x3CE980 classes (LoK net_react_class)
    CHECK(ah_class(3) == 3 && ah_class(6) == 3 && ah_class(8) == 3 && ah_class(10) == 3, "class 3 rows");
    CHECK(ah_class(4) == 4 && ah_class(7) == 4 && ah_class(9) == 4 && ah_class(11) == 4 && ah_class(0x11) == 4, "class 4 rows");
    CHECK(ah_class(1) == 1 && ah_class(0xc) == 1 && ah_class(5) == 5 && ah_class(0x103) == 3, "class 1, others as-is, low byte");
    // ---- the atkp rows (LoK AH_ATKP's ids; s321 s1: the values from the bake's params/atkp.json, PARAMS_DIR or the dev data)
    int r = -1, k1 = -1, k2 = -1;
    CHECK(!ah_atkp(126, &r, &k1, &k2) && r == -1, "no atkp.json read yet: no override");
    {
        const char *pd = getenv("PARAMS_DIR");
        char why[240] = "";
        PjTab t;
        bool ok = pj_load_table(pd && *pd ? pd : "D:/SoraBotW/data/params", "atkp.json", &t, why, sizeof why);
        CHECK(ok, "atkp.json read (%s)", why);
        if (ok) { CHECK(ah_rows_from(&t) == 204, "all 204 of LoK's rows found (%d)", g_ah_rows); pj_free(&t); }
    }
    CHECK(ah_atkp(126, &r, &k1, &k2) && r == 3 && k1 == 125 && k2 == 0, "A300 126 = (3, 125, 0)");
    CHECK(ah_atkp(130, &r, &k1, &k2) && r == 7 && k1 == 5 && k2 == 45, "A304 130 = (7, 5, 45): the finisher's fling");
    CHECK(ah_atkp(1256, &r, &k1, &k2) && r == 11 && k1 == -100 && k2 == 45, "Master 1256 = the slam down");
    CHECK(ah_atkp(1100, &r, &k1, &k2) && r == 5 && k1 == 150 && k2 == 250, "1100 = (5, 150, 250)");
    r = 9, k1 = 0x7fff, k2 = 0;
    CHECK(!ah_atkp(250, &r, &k1, &k2) && r == 9 && k1 == 0x7fff, "no row (Thunder 250, Wisdom 859): the caller's values kept");
    CHECK(!ah_atkp(859, &r, &k1, &k2), "859 has no row (LoK s74)");
    int dup = 0;
    for (size_t i = 0; i < AH_NATKP; i++)
        for (size_t j = i + 1; j < AH_NATKP; j++) dup += AH_ATKP_ID[i] == AH_ATKP_ID[j];
    CHECK(!dup, "no atkp twice (%d)", dup);
    CHECK(AH_NATKP == 204, "LoK's 204 rows (%zu; diffed against sw-a41 sora_airhold.h s321: the same)", AH_NATKP);
    // ---- sizes (LoK ah_small, its table by name; ahsize 100)
    CHECK(ah_small_name("Enemy_Bokoblin_Junior") && ah_small_name("Enemy_Bokoblin_Bone_Junior"), "Bokoblins lifted");
    CHECK(ah_small_name("Enemy_Chuchu_Middle") && ah_small_name("Enemy_Keese") && ah_small_name("Enemy_Octarock"), "Chuchu / Keese / Octorok lifted");
    CHECK(!ah_small_name("Enemy_Moriblin_Junior") && !ah_small_name("Enemy_Lizalfos_Junior") && !ah_small_name("Enemy_Lynel_Junior"),
          "Moblin / Lizalfos / Lynel stay down (150 / 200)");
    CHECK(ah_small_name("Enemy_Golem_Little") && !ah_small_name("Enemy_Golem_Junior") && !ah_small_name("Enemy_Giant_Junior"),
          "Pebblit lifted, Talus / Hinox not (longest prefix)");
    CHECK(!ah_small_name("Enemy_Drake_Fire") && !ah_small_name("Enemy_Zonau_BlockMaster_Junior") && !ah_small_name("Enemy_DungeonBoss_Rito"),
          "TotK bosses never");
    CHECK(ah_small_name("Enemy_Zonau_Robot_Junior_Beginning") && ah_small_name("Enemy_Something_New"), "unknown names lifted (LoK's rule)");
    g_ah_size = 150;
    CHECK(ah_small_name("Enemy_Moriblin_Junior") && !ah_small_name("Enemy_Lynel_Junior"), "ahsize 150: Moblins too, Lynels not");
    g_ah_size = 100;
    // ---- the spells' rows (LoK spell_hit)
    ah_spell_react(2, 0, 250, false, &r, &k1, &k2);
    CHECK(r == 4 && k1 == 30 && k2 == 0, "Thunder = blow 30 (%d %d %d)", r, k1, k2);
    ah_spell_react(2, 0, 250, true, &r, &k1, &k2);
    CHECK(r == 7 && k1 == 45, "Thunder as the finisher = react 7, 1.5 x (%d %d)", r, k1);
    ah_spell_react(2, 2, 375, false, &r, &k1, &k2);
    CHECK(r == 4 && k1 == 42, "Thundaga kb 42 (%d)", k1);
    ah_spell_react(0, 0, 50, false, &r, &k1, &k2);
    CHECK(r == 4 && k1 == 6, "Fire's ticks = blow 6");
    ah_spell_react(0, 0, 150, false, &r, &k1, &k2);
    CHECK(r == 3 && k1 == 0, "Fire's last wave = react 3");
    ah_spell_react(1, 0, 250, false, &r, &k1, &k2);
    CHECK(r == 3 && k1 == 50, "Blizzard = react 3, 50");
    // ---- which curve (LoK ah_hit_ex)
    AhEnt e;
    memset(&e, 0, sizeof e);
    CHECK(ah_pick(&e, 4, 30, 0, false, true, true, false, true, false) == AH_BLOW && e.vy == -30 && e.h == 0 && e.hold == 30,
          "Thunder on a small grounded enemy with the lift: BLOW 30 up, 0 across, hang 30");
    memset(&e, 0, sizeof e);
    CHECK(ah_pick(&e, 4, 30, 0, false, false, true, false, true, false) == AH_FREE, "big enemy: no blow");
    memset(&e, 0, sizeof e);
    CHECK(ah_pick(&e, 4, 30, 0, false, true, false, false, true, false) == AH_FREE, "no lift + on the ground: nothing (LoK: BotW did not blow it)");
    memset(&e, 0, sizeof e);
    CHECK(ah_pick(&e, 4, 30, 0, true, true, false, false, true, false) == AH_BLOW, "already airborne: blow again");
    memset(&e, 0, sizeof e);
    CHECK(ah_pick(&e, 4, 0, 0, false, true, true, true, false, false) == AH_BLOW && e.vy == -AH_BLOW_UP && e.h == AH_BLOW_SPEED,
          "both strengths 0: sstm BlowUp 24 / BlowSpeed 40");
    memset(&e, 0, sizeof e);
    CHECK(ah_pick(&e, 4, 100, 0, false, true, true, true, false, true) == AH_BLOW && fabsf(e.vy + 94) < 1e-3f, "a Drive form: rise x 94 %%");
    memset(&e, 0, sizeof e);
    CHECK(ah_pick(&e, 4, 30, 0, false, true, true, false, true, true) == AH_BLOW && e.vy == -30, "Thunder in a form: full rise");
    memset(&e, 0, sizeof e);
    CHECK(ah_pick(&e, 7, 5, 45, false, true, true, true, false, false) == AH_FREE, "react 7 is a raw reaction, not a class (ah_class first)");
    memset(&e, 0, sizeof e);
    CHECK(ah_pick(&e, ah_class(7), 5, 45, false, true, true, true, false, false) == AH_BLOW && e.vy == -5 && e.h == 45,
          "A304's fling: rise 5, 45 across");
    memset(&e, 0, sizeof e);
    CHECK(ah_pick(&e, 3, 125, 0, true, true, true, true, false, false) == AH_HOP && e.jh == 50 && fabsf(e.hv - 6) < 1e-4f,
          "air hit: HOP 50 cm, 125 x 0.048 = 6 cm/frame");
    memset(&e, 0, sizeof e);
    CHECK(ah_pick(&e, 3, 0x7fff, 0, true, false, false, false, false, false) == AH_HOP && fabsf(e.hv - 9.6f) < 1e-4f,
          "air hit with the 0x7fff default: HitBackSmall 200 (big or not: LoK hops any held enemy)");
    memset(&e, 0, sizeof e);
    CHECK(ah_pick(&e, 3, 125, 0, false, true, true, true, false, false) == AH_SLIDE && fabsf(e.hv - 12.5f) < 1e-4f,
          "grounded blade hit: SLIDE 12.5 cm/frame");
    memset(&e, 0, sizeof e);
    CHECK(ah_pick(&e, 3, 125, 0, false, true, true, false, false, false) == AH_FREE, "grounded non-blade: no slide (LoK: blade only)");
    memset(&e, 0, sizeof e);
    CHECK(ah_pick(&e, 3, 0, 0, false, true, true, true, false, false) == AH_FREE, "kb 0: too weak to slide");
    g_ah_slide = 0;
    memset(&e, 0, sizeof e);
    CHECK(ah_pick(&e, 3, 125, 0, false, true, true, true, false, false) == AH_FREE, "ahslide 0: no slide");
    g_ah_slide = 1;
    // ---- the curves
    float top, t0, t1, tend;
    memset(&e, 0, sizeof e);
    ah_pick(&e, 4, 30, 0, false, true, true, false, true, false);
    run_curve(&e, 2.0f, 400, &top, &t0, &t1, &tend);
    CHECK(top > 185 && top < 195, "Thunder's top %.1f cm (KH2 ~1.9 m; live s321 run ah1: +1.89 m)", top);
    CHECK(t1 - t0 >= 29.9f && t1 - t0 <= 32.1f, "the hang at the top %.1f KH frames (ahthhold 30)", t1 - t0);
    CHECK(tend > 60 && tend < 120, "back at the start after %.0f KH frames", tend);
    memset(&e, 0, sizeof e);
    ah_pick(&e, 4, 30, 0, false, true, true, false, true, false);
    float top1, a, b, c;
    run_curve(&e, 1.0f, 400, &top1, &a, &b, &c);
    CHECK(top1 > 185 && top1 < 215, "at 60 fps (kh 1: LoK's half sub-steps) %.1f cm, at 30 fps %.1f", top1, top);
    memset(&e, 0, sizeof e);
    ah_pick(&e, 3, 125, 0, true, true, true, true, false, false);
    run_curve(&e, 1.0f, 400, &top, &t0, &t1, &tend);
    CHECK(fabsf(top - 50) < 0.5f && fabsf(t0 - e.apex) < 1.01f, "HOP: 50 cm at its apex %.1f (frame %.0f)", top, t0);
    memset(&e, 0, sizeof e);
    ah_pick(&e, 3, 125, 0, false, true, true, true, false, false);
    while (e.hv >= AH_PUSH_END && e.t < 400) ah_curve(&e, 2.0f);
    CHECK(e.cx > 100 && e.cx < 125 && e.cy == 0, "SLIDE: %.0f cm on the ground (KH2 ~1.2 m)", e.cx);
    // ---- the flinch kind sent (LoK ah_hit_f54 / ah_f54 / ah_thunder_dmg; 0 = LoK's Shock 7)
    CHECK(ah_kind_rule(0, 3, false, false, true, true, -1) == 0, "grounded small blade hit: plain (Shock)");
    CHECK(ah_kind_rule(1, 4, false, false, true, true, -1) == 0, "a finisher's blow on a small grounded enemy (ahcchit 2): plain");
    CHECK(ah_kind_rule(1, 4, false, false, false, true, -1) == 1, "big enemy: the caller's kind");
    CHECK(ah_kind_rule(1, 4, false, false, true, false, -1) == 1, "no lift: the caller's kind");
    CHECK(ah_kind_rule(1, 5, true, true, false, true, -1) == 0, "a hit on an enemy the lift holds: plain (ahccheld)");
    CHECK(ah_kind_rule(1, 4, true, false, false, false, -1) == 1, "airborne on the body path: the caller's kind (LoK BlownOff: GUESS)");
    g_ah_cchit = 1;
    CHECK(ah_kind_rule(1, 4, false, false, true, true, -1) == 1, "ahcchit 1: grounded blows keep the caller's kind");
    g_ah_cchit = 2;
    CHECK(ah_kind_rule(1, 0, false, false, true, true, 2) == 0, "Thunder, small + lift: plain (ahlf54 7)");
    CHECK(ah_kind_rule(1, 0, false, false, false, true, 2) == 0, "Thunder, big: plain (0x11, as Fire / Blizzard)");
    CHECK(ah_kind_rule(1, 0, false, false, true, false, 2) == 1, "Thunder, small, no lift: the caller's (LoK 0x14)");
    CHECK(ah_kind_rule(1, 0, false, false, true, true, 0) == 1 && ah_kind_rule(1, 0, true, true, true, true, 0) == 0,
          "Fire: the caller's kind, plain on a held enemy");
    printf("airhold_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail != 0;
}
