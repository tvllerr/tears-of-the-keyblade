// Host test of tools/sora/driver/sora_totk_levels.h's level rules after they started compiling LoK's own (sw-a41
// runtime/sora_levels_core.h, s321 share3; the sidecar / save-link glue is untouched), no game. Three parts:
//  1. the core in Tears' setup (a bake's table: MADE-UP numbers, no KH2 data);
//  2. DIFFERENTIAL: the pinned pre-share functions (levels_old_s321.inc, sora-totk eaf8e57, renamed) and today's
//     sora_totk_levels.h side by side: tl_exp_max / tl_level_of / tl_next / tl_curve_exp on random tables, and the kill credit
//     update tl_credit_tick on random credit lists (hit times, the clock incl. one set back by a load, the window, lives: gone /
//     0 / alive): after every update TL (memcmp), the env, every log line and every call out (life reads, kill hooks) must match;
//  3. the glue check: today's sora_totk_hits.h (read in at compile time with #embed) forwards sl_life_level to the core
//     (its old body is the pinned sl_life_level, compared with the core in part 2).
// Build + run: sh tools/sora/driver/levels_test.sh [out dir] [scenarios]
#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#pragma clang diagnostic ignored "-Wunused-function"
#pragma clang diagnostic ignored "-Wunused-parameter"
#pragma clang diagnostic ignored "-Wc23-extensions"
#define TL_HOST_TEST 1

static int fails, runs;
#define CHECK(c) do { runs++; if (!(c)) { fails++; printf("  FAIL %s:%d %s\n", __FILE__, __LINE__, #c); } } while (0)

// ---------------------------------------------------------------- the world both sides see (stubs)
static int g_side;                     // 0 = the pinned old functions, 1 = today's
static char g_ev[2][1 << 15];
static size_t g_evn[2];
static void ev(const char *fmt, ...) {
    va_list a;
    va_start(a, fmt);
    size_t room = sizeof g_ev[0] - g_evn[g_side];
    int n = vsnprintf(g_ev[g_side] + g_evn[g_side], room, fmt, a);
    va_end(a);
    if (n > 0) g_evn[g_side] += (size_t)n < room ? (size_t)n : room - 1;
}
#define LOG(...) (ev(__VA_ARGS__), ev("\n"))   // (Tears' LOG adds the line end)
static char g_envv[2][200];                    // (TL_ENV, the hot-reload state: one per side)
static BOOL t_setenv(LPCSTR n, LPCSTR v) { (void)n; snprintf(g_envv[g_side], sizeof g_envv[0], "%s", v ? v : ""); return TRUE; }
static DWORD t_getenv(LPCSTR n, LPSTR b, DWORD sz) { (void)n; size_t k = strlen(g_envv[g_side]); if (!k || k >= sz) return (DWORD)k; memcpy(b, g_envv[g_side], k + 1); return (DWORD)k; }
#define SetEnvironmentVariableA t_setenv
#define GetEnvironmentVariableA t_getenv
typedef struct { uint64_t actor; uint32_t id; int32_t state; float pos[3]; float dist; int32_t life, max_life; char name[48]; } SoraTotkEnemy;
typedef struct { uint64_t actor; uint32_t id; int32_t max_life; uint8_t kh_level, tab, pct, flags; uint16_t exp; } SlCredit;   // (s323 worldlv: + tab / pct / flags / exp)
static SlCredit g_cr;
static const SlCredit *sl_credit(const SoraTotkEnemy *e) { g_cr.actor = e->actor, g_cr.id = e->id; return &g_cr; }
static double g_now;
static double sora_totk_world_s(void) { return g_now; }
static int32_t g_life_of[16];   // (this update's life of credit entry i's enemy; -2 = gone from the world)
static int sora_totk_enemy_life(uint64_t a, uint32_t id, int32_t *life, int32_t *mx) {
    int i = (int)(a & 15);
    ev("life? %llx %u\n", (unsigned long long)a, id);
    if (g_life_of[i] == -2) return -1;
    if (life) *life = g_life_of[i];
    if (mx) *mx = 15;
    return 1;
}
static const char *sora_totk_cfg(const char *n) { (void)n; return NULL; }
static void kill_hook(uint64_t actor, uint32_t id, const char *name) { ev("kill hook %llx %u %s\n", (unsigned long long)actor, id, name); }
static void on_kill(int pct, int flags) { ev("on_kill %d %d\n", pct, flags); }

#include "sora_totk_kh2data.h"
#define SL_SORA_STR ((int)TL_LV[0].str)   // (= sora_totk_hits.h)
#include "sora_totk_levels.h"

// ---------------------------------------------------------------- side 0: the pinned pre-share functions, renamed
#define tl_exp_max o_tl_exp_max
#define tl_level_of o_tl_level_of
#define tl_next o_tl_next
#define tl_curve_exp o_tl_curve_exp
#define tl_credit_tick o_tl_credit_tick
#define sl_life_level o_sl_life_level
#include "levels_old_s321.inc"
#undef tl_exp_max
#undef tl_level_of
#undef tl_next
#undef tl_curve_exp
#undef tl_credit_tick
#undef sl_life_level

static const char HITS_H[] = {
#embed "sora_totk_hits.h"
    , 0};

// ---------------------------------------------------------------- random
static uint64_t g_rng = 0x7ea2321;
static uint32_t rr(void) { g_rng ^= g_rng << 13, g_rng ^= g_rng >> 7, g_rng ^= g_rng << 17; return (uint32_t)(g_rng >> 16); }
static uint32_t r32(void) { return rr() << 16 ^ rr(); }
static int pick(int lo, int hi) { return lo + (int)(rr() % (uint32_t)(hi - lo + 1)); }

static void made_up_table(void) {   // (MADE-UP rows: EXP 0, 50, 150, ... rising by 100 more each level; stats rising)
    for (int i = 0; i < 99; i++) TL_LV[i] = (TlLevel){(uint32_t)(50 * i * (i + 1)), (uint8_t)(2 + i / 3), (uint8_t)(6 + i / 4), (uint8_t)(2 + i / 2), (uint8_t)(i / 5)};
    for (int i = 0; i < 99; i++) SL_LVPM[i] = (SlLvpm){(uint16_t)(10 + i), (uint16_t)(3 + 2 * i)};
}

static void core_tests(void) {
    made_up_table();
    CHECK(tl_level_of(0) == 1 && tl_level_of(99) == 1 && tl_level_of(100) == 2 && tl_level_of(299) == 2 && tl_level_of(300) == 3);
    CHECK(tl_next(1) == 100 && tl_next(2) == 300 && tl_next(99) == TL_LV[98].exp && tl_exp_max() == 50u * 98 * 99);
    CHECK(tl_curve_exp(60, 21, 9, 3) == 42 && tl_curve_exp(60, 21, 10, 3) == 60 && tl_curve_exp(60, 21, 20, 3) == 120 && tl_curve_exp(60, 21, 30, 3) == 180);
    CHECK(tl_curve_exp(4, 1, 1, 3) == 3 && tl_curve_exp(1, 1, 1, 3) == 1 && tl_curve_exp(60, 21, 1, 0) == 60);
    CHECK(slc_life_level(15) == 20 && slc_life_level(0) == 1 && slc_life_level(2000000000) == 60);
    CHECK(TL.win == SLC_WIN && SLC_WIN == 10);   // (the setting's default = the old 10)
}

// ---------------------------------------------------------------- part 2
static int g_bad;
#define SAME(what, a, b, fmt, ...) do { runs++; if ((a) != (b)) { fails++; if (g_bad++ < 12) printf("  FAIL differential %s: " fmt ": old %lld new %lld\n", what, __VA_ARGS__, (long long)(a), (long long)(b)); } } while (0)
static void table(int kind) {
    uint32_t v = kind == 3 ? 0 : r32() % 50;
    for (int i = 0; i < 99; i++) {
        if (kind == 0) v += 1 + r32() % 200000;
        else if (kind == 1) v += rr() % 4 ? 0 : r32() % 5000;
        else if (kind == 2) v = r32();
        else if (kind == 3) v = i < 50 ? 0 : v + r32() % 9;
        else v = 0xffffffffu - (uint32_t)(98 - i) * (rr() % 3);
        TL_LV[i].exp = v;
        TL_LV[i].str = (uint8_t)rr(), TL_LV[i].mag = (uint8_t)rr(), TL_LV[i].def = (uint8_t)rr(), TL_LV[i].ap = (uint8_t)(rr() % 60);
    }
    if (rr() % 3 == 0) TL_LV[0].exp = 0;
}
static uint32_t pick_exp(void) {
    switch (rr() % 6) {
    case 0: return r32();
    case 1: return TL_LV[rr() % 99].exp + (uint32_t)(rr() % 3) - 1;
    case 2: return rr() % 2 ? 0 : 0xffffffffu;
    case 3: return r32() % 2000000;
    case 4: return TL_LV[98].exp;
    default: return r32() >> (rr() % 32);
    }
}
static void credits(double now) {   // a random credit list around now (whole microseconds, as sora_totk_world_s)
    for (int i = 0; i < TL_NC; i++) {
        memset(&TL.c[i], 0, sizeof TL.c[i]);
        TL.c[i].used = rr() % 5 != 0, TL.c[i].paid = rr() % 4 == 0;
        TL.c[i].actor = 0x7100000000ull + (uint64_t)(r32() & ~15u) + (uint64_t)i, TL.c[i].id = r32() % 4000;
        int64_t ago_us = rr() % 3 ? (int64_t)(r32() % 30000000) : rr() % 2 ? (int64_t)TL.win * 1000000 + pick(-2, 2) : -(int64_t)(r32() % 5000000);
        TL.c[i].hit_at = (double)((int64_t)(now * 1e6 + 0.5) - ago_us) / 1e6;
        TL.c[i].kh = (uint8_t)pick(1, 99), TL.c[i].max_life = pick(1, 500);
        snprintf(TL.c[i].name, sizeof TL.c[i].name, "Enemy_%u", r32() % 100);
        g_life_of[i] = rr() % 4 == 0 ? -2 : rr() % 2 ? 0 : rr() % 3 ? pick(1, 500) : -pick(1, 9);
    }
}
static void differential(int scenarios) {
    long pure = 0, updates = 0, paid = 0, dropped = 0;
    static __typeof__(TL) before, after0;
    for (int sc = 0; sc < scenarios; sc++) {
        table(sc % 5);
        SAME("exp_max", o_tl_exp_max(), tl_exp_max(), "scenario %d", sc);
        for (int k = 0; k < 1000; k++) {
            uint32_t x = pick_exp();
            SAME("level_of", o_tl_level_of(x), tl_level_of(x), "scenario %d exp %u", sc, x);
            int lv = pick(0, 130);
            SAME("next", o_tl_next(lv), tl_next(lv), "scenario %d lv %d", sc, lv);
            int c = rr() % 4 ? pick(0, 3) : pick(-3, 9), kh = pick(-20, 140), sl = pick(-5, 130);
            uint32_t e = rr() % 3 ? r32() % 70000 : pick_exp();
            SAME("curve_exp", o_tl_curve_exp(e, kh, sl, c), tl_curve_exp(e, kh, sl, c), "scenario %d e %u kh %d lv %d curve %d", sc, e, kh, sl, c);
            int32_t life = rr() % 4 ? (int32_t)(r32() % 100000) - 100 : (int32_t)r32();
            SAME("life_level", o_sl_life_level(life), slc_life_level(life), "scenario %d life %d", sc, life);
            pure += 4;
        }
        // the kill credit: one levels state, then updates of a random credit list
        memset(&TL, 0, sizeof TL);
        TL.on = 1, TL.curve = pick(0, 3), TL.win = rr() % 3 ? pick(1, 60) : rr() % 2 ? SLC_WIN : pick(1, 100000), TL.se = 1, TL.test_exp = -1;
        TL.log = rr() % 2, TL.exp = r32() % 500000, TL.lv = tl_level_of(TL.exp), TL.read_at = -1;
        g_tl_kill_hook = rr() % 3 ? kill_hook : NULL, g_on_kill = rr() % 2 ? on_kill : NULL;
        for (int u = 0; u < 40; u++) {
            g_now = (double)(int64_t)(r32() % 100000000 + (uint32_t)u * 1000) / 1e6;
            credits(g_now);
            if (rr() % 9 == 0) g_now = TL.c[rr() % TL_NC].hit_at - (rr() % 2 ? 0.000001 : 0);   // (the clock set back by a load / exactly at a hit)
            before = TL;
            g_envv[0][0] = g_envv[1][0] = 0;
            g_side = 0, o_tl_credit_tick(g_now);
            after0 = TL, TL = before;
            g_side = 1, tl_credit_tick(g_now);
            runs++;
            bool ok = !memcmp(&after0, &TL, sizeof TL) && g_evn[0] == g_evn[1] && !memcmp(g_ev[0], g_ev[1], g_evn[0]) && !strcmp(g_envv[0], g_envv[1]);
            if (!ok) {
                fails++;
                if (g_bad++ < 8) printf("  FAIL differential: scenario %d update %d now %.6f win %d\n--- old:\n%.*s--- new:\n%.*s", sc, u, g_now, TL.win,
                                        (int)g_evn[0], g_ev[0], (int)g_evn[1], g_ev[1]);
            }
            for (int i = 0; i < TL_NC; i++) paid += !before.c[i].paid && TL.c[i].paid, dropped += before.c[i].used && !TL.c[i].used;
            updates++;
            g_evn[0] = g_evn[1] = 0;
        }
    }
    printf("  differential: %d tables, %ld level / curve / life answers, %ld credit updates (%ld kills paid, %ld entries dropped), %d mismatches\n",
           scenarios, pure, updates, paid, dropped, g_bad);
    CHECK(paid > scenarios && dropped > scenarios * 10);   // (the run did reach the paths)
}

static void glue_check(void) {
    bool ok = strstr(HITS_H, "static int sl_life_level(int32_t life) { return slc_life_level(life); }") != NULL;
    CHECK(ok);
    printf("  glue: sora_totk_hits.h's sl_life_level %s the core\n", ok ? "forwards to" : "NO LONGER forwards to");
}

int main(int argc, char **argv) {
    core_tests();
    differential(argc > 1 ? atoi(argv[1]) : 300);
    glue_check();
    printf("levels_test: %d/%d passed\n", runs - fails, runs);
    return fails ? 1 : 0;
}
