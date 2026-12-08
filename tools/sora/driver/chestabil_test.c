// Host test of tools/sora/driver/sora_totk_chestabil.h (TotK's chests teach KH2 abilities) after it started compiling LoK's own
// rules (sw-a41 runtime/sora_chestabil_core.h, s321 share2), no game. Two parts:
//  1. the core in Tears' setup: the bake's rows (MADE-UP ids, no KH2 data), fewer rows than LoK (the AB_N guards), chestfirst
//     passed in (Tears' default 0, user s321);
//  2. DIFFERENTIAL: the pinned pre-share Tears file (chestabil_old_s320.inc, sora-totk e9aecf5) and today's file run side by side
//     on the same random chest flags / loads / levels / AP / settings / sidecars / clamps; every update the chest state, the
//     ability masks, chestfirst, the paraglider and every call out (log text, panels, clamp arming, syncs) must match.
// Build + run: sh tools/sora/driver/chestabil_test.sh [scenarios]
#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#pragma clang diagnostic ignored "-Wunused-function"
#pragma clang diagnostic ignored "-Wunused-parameter"
#define CHT_HOST_TEST 1

static int fails, runs;
#define CHECK(c) do { runs++; if (!(c)) { fails++; printf("  FAIL %s:%d %s\n", __FILE__, __LINE__, #c); } } while (0)

// ---------------------------------------------------------------- the world both sides see (stubs), one copy per side where written
static int g_side;                     // 0 = the pinned old file, 1 = today's
static char g_ev[2][1 << 16];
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
// the hot-reload env (CH_ENV): one per side
static char g_envv[2][200];
static BOOL t_setenv(LPCSTR n, LPCSTR v) { snprintf(g_envv[g_side], sizeof g_envv[0], "%s", v ? v : ""); return TRUE; }
static DWORD t_getenv(LPCSTR n, LPSTR b, DWORD sz) { size_t k = strlen(g_envv[g_side]); if (!k || k >= sz) return (DWORD)k; memcpy(b, g_envv[g_side], k + 1); return (DWORD)k; }
#define SetEnvironmentVariableA t_setenv
#define GetEnvironmentVariableA t_getenv
// settings (sora_totk_cfg)
static const char *g_cfg_on, *g_cfg_fx, *g_cfg_first, *g_cfg_log, *g_cfg_fake, *g_cfg_file;
static const char *sora_totk_cfg(const char *n) {
    return !strcmp(n, "TOTK_SORA_CHESTABIL") ? g_cfg_on : !strcmp(n, "TOTK_SORA_CHESTFX") ? g_cfg_fx : !strcmp(n, "TOTK_SORA_CHESTFIRST") ? g_cfg_first
         : !strcmp(n, "TOTK_SORA_CHESTLOG") ? g_cfg_log : !strcmp(n, "TOTK_SORA_CHESTFAKE") ? g_cfg_fake : !strcmp(n, "TOTK_SORA_CHESTS_FILE") ? g_cfg_file
         : !strcmp(n, "TOTK_SORA_CHESTSHRINE") ? "0"   // (s324 chests2: the pinned s320 file has no shrine chests; key off = it, exactly)
         : NULL;
}
// the abilities (sora_totk_abil.h's part this header uses), rows from a MADE-UP bake
#include "sora_abil.h"   // (LoK's, -DSORA_AB_RUNTIME: AB_TAB filled below)
static struct { uint16_t order[AB_CAP]; int n; abm_t m_on, m_seen; int all, gen, key; } g_abt[2];
#define ABT g_abt[g_side]
static int g_abt_is_on = 1, g_aplv = 1, g_vlv, g_wlv;
static uint16_t g_lvab[99];
static struct { int on, lv; } TL = {1, 1};
static abm_t (*g_acm[2])(void);
#define g_abt_chest_mask g_acm[g_side]
static bool abt_on(void) { return g_abt_is_on; }
static int abt_ap_max(void) { return ABT.all ? 999 : 2 + g_aplv * (TL.lv - 1); }
static const char *abt_name(int id) {
    static char b[8][16];
    static int k;
    char *s = b[k++ & 7];
    snprintf(s, sizeof b[0], "ab%d", id);
    return s;
}
static int abt_order(uint16_t order[AB_CAP]) {   // (= sora_totk_abil.h abt_order, no Dream Weapon)
    if (ABT.all) {
        for (int i = 0; i < AB_N; i++) order[i] = AB_TAB[i].id;
        return AB_N;
    }
    int n = ab_learned(g_lvab, TL.lv, g_vlv, g_wlv, 0, 0, 0, order);
    abm_t cm = g_abt_chest_mask ? g_abt_chest_mask() : 0, have = ab_mask(order, n);
    for (int i = 0; cm && i < AB_N && n < AB_CAP; i++)
        if ((cm >> i & 1) && !(have >> i & 1)) order[n++] = AB_TAB[i].id;
    return n;
}
static void abt_changed(void) { ev("abt changed on %llx seen %llx\n", (unsigned long long)ABT.m_on, (unsigned long long)ABT.m_seen); }
static void abt_sync(const char *why) {
    ABT.n = abt_order(ABT.order);
    bool ch = ab_sync(&ABT.m_on, &ABT.m_seen, ABT.order, ABT.n, abt_ap_max());
    ev("abt sync (%s) n %d\n", why, ABT.n);
    if (ch) abt_changed();
}
static void abt_tick(void) {
    int key = TL.lv | g_chestfirst << 8 | g_ab_glider << 9 | ABT.gen << 10;
    if (key == ABT.key) return;
    ABT.key = key;
    abt_sync("tick");
}
// the levels sidecar hook (one reader per side) + the LEVEL UP panel
typedef void (*ScOut)(FILE *);
typedef void (*ScIn)(const char *, int, const char *);
static ScOut g_sco[2];
static ScIn g_sci[2];
static void tl_extra_add(const char *name, ScOut out, ScIn in) { g_sco[g_side] = out, g_sci[g_side] = in; ev("tl_extra_add %s\n", name); }
typedef struct { int level, n_lines; uint32_t line[2], name; } TlLevelUp;
#define TL_LVUP_ABILITY(id) (0x10000u + (uint32_t)(id))
#define TL_LVUP_NAME_SORA 0u
static void lvup(const TlLevelUp *u) { ev("panel lv %d %#x\n", u->level, u->line[0]); }
static void (*g_tl_lvup_fn)(const TlLevelUp *u);
static bool tl_lvup_has_label(uint32_t key) { return key % 7 != 0; }
// the exe: chest flags by hash, the paraglider flag, the clamp
#define HBASE 0xA000000000000000ull
static int g_open[2000], g_gone[2000], g_parasail, g_u32_ok = 1, g_surv_n, g_surv_what;
static int b64(uint64_t key, int *v) {
    uint64_t i = key - HBASE;
    if (i >= 2000 || g_gone[i]) { *v = 0; return 0; }
    *v = g_open[i];
    return 1;
}
static int u32(int type, uint32_t hash, uint32_t *v) { if (!g_u32_ok) return 0; *v = (uint32_t)g_parasail; return 1; }
static void surv_set(int m) { ev("survive_set %d\n", m); }
static int surv_count(int *what) { if (what) *what = g_surv_what; return g_surv_n; }

// ---------------------------------------------------------------- side 0: the pinned pre-share file, every name renamed
#define CH O_CH
#define ChB64Fn O_ChB64Fn
#define ChU32Fn O_ChU32Fn
#define CH_FIRST_ROWS O_CH_FIRST_ROWS
#define CH_T O_CH_T
#define ch_area_idx o_ch_area_idx
#define ch_list_free o_ch_list_free
#define ch_list_parse o_ch_list_parse
#define ch_list_load o_ch_list_load
#define ch_env_save o_ch_env_save
#define ch_env_load o_ch_env_load
#define ch_pool o_ch_pool
#define ch_next o_ch_next
#define ch_mask_hook o_ch_mask_hook
#define ch_popcount o_ch_popcount
#define ch_rewards_for o_ch_rewards_for
#define ch_popup o_ch_popup
#define ch_award o_ch_award
#define ch_sc_out o_ch_sc_out
#define ch_sc_in o_ch_sc_in
#define ch_survive o_ch_survive
#define cht_init o_cht_init
#define cht_rest o_cht_rest
#define cht_tick o_cht_tick
#define cht_unload o_cht_unload
#include "chestabil_old_s320.inc"
#undef CH
#undef ChB64Fn
#undef ChU32Fn
#undef CH_FIRST_ROWS
#undef CH_T
#undef CH_ENV
#undef CH_DEV_FILE
#undef CH_MAX
#undef CH_PER_UPDATE
#undef CH_EVERY
#undef CH_PARASAIL
#undef CH_AREAS
#undef CH_ROW_SECOND_CHANCE
#undef CH_ROW_ONCE_MORE
#undef CH_NT
#undef ch_area_idx
#undef ch_list_free
#undef ch_list_parse
#undef ch_list_load
#undef ch_env_save
#undef ch_env_load
#undef ch_pool
#undef ch_next
#undef ch_mask_hook
#undef ch_popcount
#undef ch_rewards_for
#undef ch_popup
#undef ch_award
#undef ch_sc_out
#undef ch_sc_in
#undef ch_survive
#undef cht_init
#undef cht_rest
#undef cht_tick
#undef cht_unload
// ---------------------------------------------------------------- side 1: today's file (+ LoK's core)
#include "sora_totk_chestabil.h"

// ---------------------------------------------------------------- the test
static uint32_t g_r = 4242;
static uint32_t rr(void) { g_r ^= g_r << 13, g_r ^= g_r >> 17, g_r ^= g_r << 5; return g_r; }
static int g_cf[2], g_gl[2];   // g_chestfirst / g_ab_glider (sora_abil.h globals) per side
static void side(int s) { g_side = s, g_chestfirst = g_cf[s], g_ab_glider = g_gl[s]; }
static void unside(void) { g_cf[g_side] = g_chestfirst, g_gl[g_side] = g_ab_glider; }

static int g_bad;
static void same_state(int scen, int step, const char *what) {
#define F(x) (O_CH.x == CH.x)
    bool ok = F(on) && F(fx) && F(first) && F(log) && F(fake) && F(n) && F(n_area) && !memcmp(O_CH.area_name, CH.area_name, sizeof CH.area_name) &&
              !memcmp(O_CH.area_n, CH.area_n, sizeof CH.area_n) && !strcmp(O_CH.path, CH.path) && F(i) && F(open) && F(found) && F(last_open) &&
              F(last_found) && F(last_want) && F(open1) && F(last_open1) && F(next) && F(have) && F(synced) && F(loaded) && F(first_on) && F(sweeps) &&
              F(mask) && F(surv_seen) && F(given) && F(popups) && F(none_said) &&
              !memcmp(&g_abt[0], &g_abt[1], sizeof g_abt[0]) && g_cf[0] == g_cf[1] && g_gl[0] == g_gl[1] &&
              !strcmp(g_envv[0], g_envv[1]) && g_evn[0] == g_evn[1] && !memcmp(g_ev[0], g_ev[1], g_evn[0]);
#undef F
    runs++;
    if (!ok) {
        fails++;
        if (++g_bad <= 3)
            printf("  FAIL differential: scenario %d step %d (%s): mask %llx / %llx on %llx / %llx\n--- old:\n%.*s--- new:\n%.*s", scen, step, what,
                   (unsigned long long)O_CH.mask, (unsigned long long)CH.mask, (unsigned long long)g_abt[0].m_on, (unsigned long long)g_abt[1].m_on,
                   (int)g_evn[0], g_ev[0], (int)g_evn[1], g_ev[1]);
    }
    g_evn[0] = g_evn[1] = 0;
}

static void fill_rows(int nrows) {   // a MADE-UP bake (camp_test.c's fixture shape): ids 1000 + row, LoK's row kinds, random AP
    memset(AB_TAB, 0, sizeof AB_TAB), memset(AB_STORY, 0, sizeof AB_STORY);
    g_ab_n = nrows;
    for (int r = 0; r < nrows; r++)
        AB_TAB[r] = (AbDef){.id = (uint16_t)(1000 + r), .ap = (uint8_t)(r == 48 ? 0 : 1 + rr() % 4), .kind = (uint8_t)(r == 50 ? 3 : r >= 23 && r <= 46 ? 2 : 0), .rec = (uint16_t)r};
    g_ab_story_n = 0;
    static const int SR[][2] = {{25, 1}, {47, 1}, {50, 1}, {26, 3}};
    for (int k = 0; k < 4; k++)
        if (SR[k][0] < nrows) AB_STORY[g_ab_story_n++] = (AbStory){(uint16_t)(1000 + SR[k][0]), (uint8_t)SR[k][1]};
}

static void core_tests(void) {
    fill_rows(51);
    for (int r = 0; r < 51; r++) AB_TAB[r].ap = 1;
    uint16_t p[AB_CAP];
    int n = cac_pool(p, true);
    // Guard (row 25), then LoK's first rows 19 20 10 11 12 13 17 22 18 21, then the other kind-0 rows in order
    static const uint16_t first[] = {1025, 1019, 1020, 1010, 1011, 1012, 1013, 1017, 1022, 1018, 1021};
    CHECK(!memcmp(p, first, sizeof first) && p[11] == 1000 && n == 1 + 26);
    CHECK(cac_pool(p, false) == 26 && p[0] == 1019);   // chestfirst 0 (Tears' default): no Guard in the pool
    CHECK(cac_next(0, false) == 1019 && cac_next(ab_bit(1019), false) == 1020 && cac_next(0, true) == 1025);
    CHECK(cac_fx_mask(ab_bit(1019)) == 1 && cac_fx_mask(ab_bit(1020) | ab_bit(1000)) == 2);
    // fewer rows than LoK (an old / short bake): no Guard row (< 26), the first rows past the end skipped, no clamp mask (< 21)
    fill_rows(20);
    n = cac_pool(p, true);
    CHECK(p[0] == 1019 && p[1] == 1010 && p[2] == 1011 && p[3] == 1012 && p[4] == 1013 && p[5] == 1017 && p[6] == 1018 && n == 20);
    CHECK(cac_fx_mask(~(abm_t)0) == 0);
    fill_rows(21);
    CHECK(cac_fx_mask(ab_bit(1020)) == 2);
}

static char g_list_path[MAX_PATH], g_exe_list[MAX_PATH], g_exe_dirs[2][MAX_PATH];
static void write_one(const char *path, int n) {
    FILE *f = fopen(path, "wb");
    if (!f) return;
    fputs("# TKCH 1\r\n# a made-up list: hashes " "a000000000000000 + i\n", f);
    static const char *const A[] = {"Sky", "Surface", "Depths"};
    for (int i = 0; i < n; i++) fprintf(f, "%016llx\t%s\n", (unsigned long long)(HBASE + (uint64_t)i), A[i % 3]);
    fclose(f);
}
static void write_list(int n) {
    char d[MAX_PATH];
    GetTempPathA(sizeof d, d);
    snprintf(g_list_path, sizeof g_list_path, "%stotk_chestabil_test_list.txt", d);
    write_one(g_list_path, n);
    // (s324 fixups) the missing-path scenarios fall back to <exe dir>/sora-data/world/totk_chests.txt, then to the dev copy
    // D:/SoraBotW/data/world/totk_chests.txt: the same made-up list next to the test exe keeps the user's real list (166
    // shrine rows since s324, which key CHESTSHRINE 0 leaves out and the s320 oracle counts) out of the differential
    char exe[MAX_PATH];
    DWORD k = GetModuleFileNameA(NULL, exe, sizeof exe);
    char *s = k > 0 && k < sizeof exe ? strrchr(exe, '\\') : NULL, *s2 = k > 0 && k < sizeof exe ? strrchr(exe, '/') : NULL;
    if (s2 > s) s = s2;
    if (!s) return;
    *s = 0;
    snprintf(g_exe_dirs[0], sizeof g_exe_dirs[0], "%s/sora-data", exe);
    snprintf(g_exe_dirs[1], sizeof g_exe_dirs[1], "%s/sora-data/world", exe);
    CreateDirectoryA(g_exe_dirs[0], NULL), CreateDirectoryA(g_exe_dirs[1], NULL);
    snprintf(g_exe_list, sizeof g_exe_list, "%s/totk_chests.txt", g_exe_dirs[1]);
    write_one(g_exe_list, n);
}

static void differential(int scenarios) {
    static const char *const ONOFF[] = {NULL, "", "0", "1"};
    static char fakebuf[16];
    int sweeps = 0, awards = 0, popups = 0, redeals = 0, room = 0, firsts = 0, loads = 0;
    typeof(CH) ch0 = CH;
    typeof(O_CH) och0 = O_CH;
    for (int sc = 0; sc < scenarios; sc++) {
        int nrows = rr() % 8 == 0 ? 15 + (int)(rr() % 15) : 51;
        fill_rows(nrows);
        memset(g_abt, 0, sizeof g_abt), memset(g_envv, 0, sizeof g_envv), g_acm[0] = g_acm[1] = NULL, g_sci[0] = g_sci[1] = NULL;
        g_abt[0].key = g_abt[1].key = -1;
        g_abt[0].all = g_abt[1].all = rr() % 10 == 0;   // (the Debug Menu's All Abilities)
        TL.on = rr() % 12 != 0, TL.lv = 1 + (int)(rr() % 20), g_abt_is_on = rr() % 12 != 0;
        g_aplv = (int)(rr() % 3), g_vlv = (int)(rr() % 4), g_wlv = (int)(rr() % 4);
        for (int l = 0; l < 99; l++) g_lvab[l] = rr() % 3 == 0 ? AB_TAB[rr() % (unsigned)nrows].id : 0;
        if (rr() % 3 == 0) {   // TIGHT: a new game, 2-3 AP, both form autos on: Guard (chestfirst) has to make room
            TL.lv = 1 + (int)(rr() % 2), g_aplv = 1, g_vlv = g_wlv = 2, memset(g_lvab, 0, sizeof g_lvab);
            for (int r = 23; r <= 24 && r < nrows; r++) AB_TAB[r].ap = 1;
        }
        int dens = (int)(rr() % 3);
        for (int i = 0; i < 2000; i++) g_open[i] = dens == 1 ? rr() % 8 == 0 : dens == 2 ? rr() % 2 == 0 : 0, g_gone[i] = rr() % 60 == 0;
        g_parasail = rr() & 1, g_u32_ok = rr() % 6 != 0;
        g_cf[0] = g_cf[1] = 0, g_gl[0] = g_gl[1] = 0;   // (sora_totk_abil.h abt_init: Tears starts with chestfirst 0)
        g_cfg_on = rr() % 10 ? "1" : ONOFF[rr() % 4], g_cfg_fx = ONOFF[rr() % 4], g_cfg_first = rr() & 1 ? "1" : ONOFF[rr() % 4];
        g_cfg_log = ONOFF[rr() % 4];
        snprintf(fakebuf, sizeof fakebuf, "%d", (int)(rr() % 30) - 3);
        g_cfg_fake = rr() % 5 == 0 ? fakebuf : NULL;
        g_cfg_file = rr() % 15 == 0 ? "0" : rr() % 15 == 0 ? "Z:/no/such/list.txt" : g_list_path;
        g_tl_lvup_fn = rr() % 6 ? lvup : NULL;
        bool fns = rr() % 10 != 0;
        // init: both sides from their pristine state
        O_CH = och0, CH = ch0;
        O_CH.b64 = CH.b64 = fns ? b64 : NULL, O_CH.u32 = CH.u32 = fns ? u32 : NULL;
        O_CH.surv_set = CH.surv_set = fns ? surv_set : NULL, O_CH.surv_count = CH.surv_count = fns ? surv_count : NULL;
        side(0), o_cht_init(), unside();
        side(1), cht_init(), unside();
        same_state(sc, -1, "init");
        double t = (double)(rr() % 100);
        for (int step = 0; step < 500; step++) {
            t += rr() % 40 == 0 ? -(double)(rr() % 20) : 0.033;   // (a load: the clock goes back)
            unsigned wf = rr() % 25 == 0 ? 2 : 0;
            if (rr() % 20 == 0) g_open[rr() % 300] = 1;
            if (rr() % 300 == 0) g_open[rr() % 300] = 0;
            if (rr() % 120 == 0) TL.lv += 1 + (int)(rr() % 2);
            if (rr() % 200 == 0) g_parasail = !g_parasail;
            if (rr() % 40 == 0) g_surv_n++, g_surv_what = 1 + (int)(rr() % 3);
            if (rr() % 90 == 0 && g_sci[0] && g_sci[1]) {   // the slot's sidecar is read (a load), with or without a chest mask
                char js[96];
                unsigned long long m = rr() % 3 == 0 ? 0 : (unsigned long long)rr() << 20 | rr();
                snprintf(js, sizeof js, "{\"ab_on\":1,\"chest_mask\":%llu,\"x\":2}", m);
                int found = rr() % 4 != 0;
                const char *j = rr() % 4 ? js : "{\"ab_on\":1}";
                side(0), g_sci[0](j, found, "load"), unside();
                side(1), g_sci[1](j, found, "load"), unside();
                same_state(sc, step, "sidecar");
                loads++;
            }
            if (rr() % 150 == 0) { side(0), o_cht_rest(), unside(); side(1), cht_rest(), unside(); }
            side(0), o_cht_tick(t, wf), unside();
            side(1), cht_tick(t, wf), unside();
            sweeps += strstr(g_ev[1], "] sweep:") != NULL;
            for (const char *s = g_ev[1]; (s = strstr(s, "Sora learned")); s++) awards++;
            for (const char *s = g_ev[1]; (s = strstr(s, "popup shown")); s++) popups++;
            redeals += strstr(g_ev[1], "re-dealing") != NULL, room += strstr(g_ev[1], "Guard needs the AP") != NULL;
            firsts += strstr(g_ev[1], "chestfirst on") != NULL;
            same_state(sc, step, "tick");
        }
        // the sidecar text + the unload line
        char b[2][128] = {"", ""};
        for (int s = 0; s < 2; s++)
            if (g_sco[s]) {
                FILE *f = tmpfile();
                side(s), g_sco[s](f), unside();
                rewind(f);
                b[s][fread(b[s], 1, sizeof b[s] - 1, f)] = 0;
                fclose(f);
            }
        CHECK(!strcmp(b[0], b[1]));
        side(0), o_cht_unload(), unside();
        side(1), cht_unload(), unside();
        same_state(sc, 999, "unload");
        g_sco[0] = g_sco[1] = NULL;
    }
    printf("  differential: %d scenarios x 500 updates, %d sweep lines, %d awards, %d popups, %d re-deals, %d Guard-room, %d chestfirst on, %d sidecar loads, %d step mismatches\n",
           scenarios, sweeps, awards, popups, redeals, room, firsts, loads, g_bad);
    CHECK(sweeps > scenarios && awards > scenarios && popups > 0 && room > 0 && firsts > 0 && loads > 0);
}

int main(int argc, char **argv) {
    write_list(1406);
    core_tests();
    differential(argc > 1 ? atoi(argv[1]) : 300);
    remove(g_list_path);
    if (*g_exe_list) remove(g_exe_list), RemoveDirectoryA(g_exe_dirs[1]), RemoveDirectoryA(g_exe_dirs[0]);
    printf("chestabil_test: %d/%d passed\n", runs - fails, runs);
    return fails ? 1 : 0;
}
