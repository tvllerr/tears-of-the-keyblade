// Host test of tools/sora/driver/sora_totk_levels.h (s320 levels): the KH2 level table, the EXP curve, the kill credit
// (life 0 within the window of Sora's hit), level-up stats, the save-slot sidecar link and the hot-reload env.
// Built by tools/sora/hosttest/test_levels.sh. (s320 kh2free) The tables come from a JSON FIXTURE the test writes at run
// time with MADE-UP numbers (fx_* below), read through sora_totk_kh2data.h as the driver reads the installer's bake: no
// KH2 number is in this test. Also the loader's refusals (missing / cut / short / duplicate / bad rows).
#define TL_HOST_TEST 1
#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

static int g_fail, g_pass;
#define CHECK(c, ...) do { if (c) g_pass++; else { g_fail++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static char g_last[512], g_logs[8192];   // (fixrev: g_logs = every line since the test cleared it)
static int g_quiet = 1;
static void LOG(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(g_last, sizeof g_last, fmt, ap);
    va_end(ap);
    size_t ln = strlen(g_logs);
    if (ln + strlen(g_last) + 2 < sizeof g_logs) snprintf(g_logs + ln, sizeof g_logs - ln, "%s\n", g_last);
    if (!g_quiet) printf("  log: %s\n", g_last);
}

// ---- stubs of what sora_totk_hits.h / the world API give the header
typedef struct { uint64_t actor; uint32_t id; int32_t state; float pos[3]; float dist; int32_t life, max_life; char name[48]; } SoraTotkEnemy;
typedef struct { uint64_t actor; uint32_t id; int32_t max_life; uint8_t kh_level; uint8_t tab, named, pct, flags; uint16_t exp; bool boss; } SlCredit;   // (s324 fixups: + the s323 worldlv members levels.h reads, as chests2's sora_chestabil_test.c)
static SlCredit g_cr;
static const SlCredit *sl_credit(const SoraTotkEnemy *e) { g_cr.actor = e->actor, g_cr.id = e->id; return &g_cr; }
static double g_now;
static double sora_totk_world_s(void) { return g_now; }
static int g_life_r = 1;
static int32_t g_life = 5;
static int sora_totk_enemy_life(uint64_t a, uint32_t id, int32_t *life, int32_t *mx) {
    (void)a, (void)id;
    if (g_life_r < 0) return -1;
    if (life) *life = g_life;
    if (mx) *mx = 15;
    return 1;
}
static const char *g_cfg_levels = "1", *g_cfg_file;
static const char *sora_totk_cfg(const char *n) {
    return !strcmp(n, "TOTK_SORA_LEVELS") ? g_cfg_levels : !strcmp(n, "TOTK_SORA_LEVELS_FILE") ? g_cfg_file : NULL;
}

#include "../driver/sora_totk_kh2data.h"
#define SL_SORA_STR ((int)TL_LV[0].str)   // (= sora_totk_hits.h)

#include "../driver/sora_totk_levels.h"

// fake exe save counters (runtime/sora_host_win.c sora_totk_save_slots)
static char f_loaded[64], f_saved[64], f_prof[600];
static unsigned f_loads, f_saves;
static void fake_slots(char *loaded, int lcap, unsigned *loads, char *saved, int scap, unsigned *saves, char *profile, int pcap) {
    if (loads) *loads = f_loads;
    if (saves) *saves = f_saves;
    if (loaded && lcap > 0) snprintf(loaded, (size_t)lcap, "%s", f_loaded);
    if (saved && scap > 0) snprintf(saved, (size_t)scap, "%s", f_saved);
    if (profile && pcap > 0) snprintf(profile, (size_t)pcap, "%s", f_prof);
}

static void reset_tl(void) {   // = a new process (statics reset), env cleared
    memset(&TL, 0, sizeof TL);
    TL.curve = 3, TL.win = 10, TL.se = 1, TL.test_exp = -1, TL.lv = 1, TL.on = 1, TL.read_at = -1;
    SetEnvironmentVariableA(TL_ENV, NULL);
}
static SoraTotkEnemy enemy(uint64_t a, uint32_t id, const char *name) {
    SoraTotkEnemy e;
    memset(&e, 0, sizeof e);
    e.actor = a, e.id = id, e.max_life = 15;
    snprintf(e.name, sizeof e.name, "%s", name);
    return e;
}
static int file_exp(const char *dir, const char *name, uint32_t *exp) {
    char p[800], b[256];
    snprintf(p, sizeof p, "%s/sora_kh2/%s.json", dir, name);
    FILE *f = fopen(p, "rb");
    if (!f) return 0;
    size_t n = fread(b, 1, sizeof b - 1, f);
    fclose(f);
    b[n] = 0;
    uint32_t k;
    return tl_parse(b, exp, &k);
}

// ---- (s320 fixrev #3) fake sidecar hooks: "drive" (as sora_totk_drive.h dv_side_out) and "keyblades"
static int fk_drive = 250, fk_valor = 40, fk_wis = 7, fk_kb = 3;
static long in_drive = -1, in_valor = -1, in_wis = -1, in_kb = -1;
static int in_found = -1;
static void fk_drive_out(FILE *f) { fprintf(f, ",\"drive\":%d,\"valor\":%d,\"wisdom\":%d", fk_drive, fk_valor, fk_wis); }
static void fk_drive_in(const char *json, int found, const char *why) {
    (void)why;
    in_found = found, in_drive = in_valor = in_wis = -1;
    if (!found) return;
    kd_int(json, "drive", 0, 100000, &in_drive), kd_int(json, "valor", 0, 100000, &in_valor), kd_int(json, "wisdom", 0, 100000, &in_wis);
}
static void fk_kb_out(FILE *f) { fprintf(f, ",\"keyblade\":%d,\"kb_owned\":[1,2,{\"x\":\"a,b}\"}]", fk_kb); }
static void fk_kb_in(const char *json, int found, const char *why) {
    (void)why;
    in_kb = -1;
    if (found) kd_int(json, "keyblade", 0, 100, &in_kb);
}
static char g_ft[4096];
static const char *file_text(const char *dir, const char *name) {
    char p[800];
    snprintf(p, sizeof p, "%s/sora_kh2/%s.json", dir, name);
    FILE *f = fopen(p, "rb");
    g_ft[0] = 0;
    if (!f) return g_ft;
    size_t n = fread(g_ft, 1, sizeof g_ft - 1, f);
    fclose(f);
    g_ft[n] = 0;
    return g_ft;
}
static long file_int(const char *dir, const char *name, const char *key) {
    long v = -1;
    return kd_int(file_text(dir, name), key, -1000000, 1000000, &v) ? v : -1;
}
static int count_key(const char *t, const char *key) {   // how many times "key": appears
    char k[80];
    int n = 0;
    snprintf(k, sizeof k, "\"%s\":", key);
    for (const char *p = t; (p = strstr(p, k)) != NULL; p++) n++;
    return n;
}
static TlLevelUp g_lvl;
static int g_lvl_n;
static void fake_lvup(const TlLevelUp *u) { g_lvl = *u, g_lvl_n++; }
static int fake_lv_ability(int lv) { return lv == 3 ? 1234 : 0; }
static void new_process(const char *prof, bool drive, bool kb) {   // statics reset, the hooks of that run's keys
    reset_tl();
    g_tl_nx = 0, g_tl_text_ok = false, g_tl_text[0] = 0;
    if (kb) tl_extra_add("keyblades", fk_kb_out, fk_kb_in);
    if (drive) tl_extra_add("drive", fk_drive_out, fk_drive_in);
    TL.slots = fake_slots, TL.bound = true;
    snprintf(TL.profile, sizeof TL.profile, "%s", prof);
    in_drive = in_valor = in_wis = in_kb = -1, in_found = -1;
}

// ---- the fixture: MADE-UP level tables (not KH2's), in the bake's JSON shape (kh2_sora_levels.json keys)
static uint32_t fx_exp(int l) { return 10u * (uint32_t)(l - 1) * (uint32_t)(l + 3); }   // LV 2 at 50, LV 3 at 120, LV 99 at 99960
static int fx_str(int l) { return 3 + 2 * ((l - 1) / 2); }                              // 3, 3, 5, 5, ... 101
static int fx_mag(int l) { return 7 + l / 4; }
static int fx_def(int l) { return 1 + l / 3; }
static int fx_ap(int l) { return l / 5; }
static int fx_hp(int k) { return 10 + k; }
static int fx_kexp(int k) { return 5 + 3 * k; }                                         // KH LV 1 = 8, 21 = 68, 99 = 302
// flags: 1 = drop level 99's row, 2 = level 5 twice (no level 6), 4 = no "ap" in level 7, 8 = exp_total down at level 10,
// 16 = no "lvpm" key
static bool write_fixture(const char *path, int flags) {
    FILE *f = fopen(path, "wb");
    if (!f) return false;
    // (_meta + a row's string with braces / quotes / a "str" key inside, a nested object and the enmp array before lvpm:
    // the walker must take only each row's own top-level members)
    fprintf(f, "{\n \"_meta\": {\"tool\": \"made-up fixture\", \"notes\": [\"a \\\"str\\\": 99 {not a row} [x]\", 1.5e2, true, null]},\n");
    fprintf(f, " \"sora_levels\": [\n");
    for (int l = 1; l <= 99; l++) {
        if ((flags & 1) && l == 99) break;
        int lv = (flags & 2) && l == 6 ? 5 : l;
        uint32_t e = (flags & 8) && l == 10 ? fx_exp(9) - 1 : fx_exp(l);
        fprintf(f, "  {\"level\": %d, \"exp_next\": %u, \"str\": %d, \"mag\": %d, \"def\": %d, ", lv, fx_exp(l + 1), fx_str(l), fx_mag(l),
                fx_def(l));
        if (!((flags & 4) && l == 7)) fprintf(f, "\"ap\": %d, ", fx_ap(l));
        fprintf(f, "\"src\": \"x@0x%x {\\\"str\\\": 1}\", \"sword_name\": null, \"exp_total\": %u}%s\n", l, e,
                l < 99 && !((flags & 1) && l == 98) ? "," : "");
    }
    fprintf(f, " ],\n \"enmp\": [{\"id\": 0, \"level\": 3, \"weak\": {\"phys\": 100, \"str\": 7}, \"exp\": 50}],\n");
    if (!(flags & 16)) {
        fprintf(f, " \"lvpm\": [\n");
        for (int k = 1; k <= 99; k++)
            fprintf(f, "  {\"level\": %d, \"hp_mul\": %d, \"str\": %d, \"def\": %d, \"max_str\": %d, \"min_str\": 1, \"exp\": %d, \"src\": \"y\"}%s\n",
                    k, fx_hp(k), k, k / 2, k / 3 + 1, fx_kexp(k), k < 99 ? "," : "");
        fprintf(f, " ],\n");
    }
    fprintf(f, " \"items_used\": {\"1\": \"a\"}\n}\n");
    return fclose(f) == 0;
}
static bool tables_zero(void) {
    for (int i = 0; i < 99; i++)
        if (TL_LV[i].exp || TL_LV[i].str || SL_LVPM[i].hp_mul || SL_LVPM[i].exp || SL_LVPM2[i].def) return false;
    return true;
}
static void loader_tests(const char *scratch, char *good, size_t gn) {
    char p[700];
    // missing
    snprintf(p, sizeof p, "%s/no_such_levels.json", scratch);
    DeleteFileA(p);
    CHECK(!kh2data_load(p) && g_kh2d.state == -1 && !strcmp(g_kh2d.why, "no file") && tables_zero(), "missing file refused");
    // the bad fixtures
    static const struct { int flags; const char *why; } BAD[] = {
        {1, "98 sora_levels rows"}, {2, "level 5 twice"}, {4, "row 6"}, {8, "goes down at level 10"}, {16, "no \"lvpm\""}};
    for (size_t i = 0; i < sizeof BAD / sizeof *BAD; i++) {
        snprintf(p, sizeof p, "%s/bad%d.json", scratch, BAD[i].flags);
        CHECK(write_fixture(p, BAD[i].flags), "write %s", p);
        int ok = kh2data_load(p);
        CHECK(!ok && g_kh2d.state == -1 && strstr(g_kh2d.why, BAD[i].why) && tables_zero(), "bad fixture %d refused (%s)",
              BAD[i].flags, g_kh2d.why);
    }
    // the good one, then cut in half (bad JSON), then empty
    snprintf(good, gn, "%s/levels_fixture.json", scratch);
    CHECK(write_fixture(good, 0), "write fixture");
    CHECK(kh2data_load(good) && g_kh2d.state == 1, "fixture read (%s)", g_kh2d.why);
    FILE *f = fopen(good, "rb");
    static char b[64 << 10];
    size_t n = f ? fread(b, 1, sizeof b, f) : 0;
    if (f) fclose(f);
    snprintf(p, sizeof p, "%s/cut.json", scratch);
    f = fopen(p, "wb");
    if (f) fwrite(b, 1, n / 2, f), fclose(f);
    CHECK(n > 1000 && !kh2data_load(p) && tables_zero(), "cut file refused (%s)", g_kh2d.why);
    snprintf(p, sizeof p, "%s/empty.json", scratch);
    f = fopen(p, "wb");
    if (f) fclose(f);
    CHECK(!kh2data_load(p) && g_kh2d.state == -1, "empty file refused (%s)", g_kh2d.why);
    // (dev PC only, never committed: the real bake parses; no KH2 number checked here)
    const char *real = getenv("KH2_LEVELS_JSON") ? getenv("KH2_LEVELS_JSON") : KH2D_DEFAULT;
    if (GetFileAttributesA(real) != INVALID_FILE_ATTRIBUTES) {
        CHECK(kh2data_load(real) && TL_LV[98].exp > TL_LV[1].exp && SL_LVPM[98].hp_mul > 0, "real bake %s read (%s)", real, g_kh2d.why);
        printf("  (real bake %s: read)\n", real);
    }
    CHECK(kh2data_load(good), "fixture again");
}

int main(int argc, char **argv) {
    const char *scratch = argc > 1 ? argv[1] : ".";
    if (getenv("TL_VERBOSE")) g_quiet = 0;
    char fixture[700];
    loader_tests(scratch, fixture, sizeof fixture);
    g_cfg_file = fixture;

    // ---- the table (the made-up fixture: LV 2 at 50, LV 3 at 120, LV 99 at 99960; Str 3, 3, 5) + level_of
    CHECK(TL_LV[0].exp == 0 && TL_LV[1].exp == 50 && TL_LV[2].exp == 120 && TL_LV[98].exp == 99960, "table EXP");
    CHECK(TL_LV[0].str == 3 && TL_LV[1].str == 3 && TL_LV[2].str == 5 && TL_LV[98].str == 101, "table Str");
    CHECK(TL_LV[1].def == (uint8_t)fx_def(2) && TL_LV[0].mag == (uint8_t)fx_mag(1) && TL_LV[50].ap == (uint8_t)fx_ap(51), "table Def / Mag / AP");
    int rows_ok = 1;
    for (int l = 1; l <= 99; l++)
        rows_ok &= TL_LV[l - 1].exp == fx_exp(l) && TL_LV[l - 1].str == fx_str(l) && SL_LVPM[l - 1].hp_mul == fx_hp(l) &&
                   SL_LVPM[l - 1].exp == fx_kexp(l) && SL_LVPM2[l - 1].str == l && SL_LVPM2[l - 1].def == l / 2 &&
                   SL_LVPM2[l - 1].max_str == l / 3 + 1 && SL_LVPM2[l - 1].min_str == 1;
    CHECK(rows_ok, "all 99 rows of the three tables = the fixture");
    CHECK(tl_level_of(0) == 1 && tl_level_of(49) == 1 && tl_level_of(50) == 2 && tl_level_of(119) == 2 && tl_level_of(120) == 3,
          "level_of low");
    CHECK(tl_level_of(99959) == 98 && tl_level_of(99960) == 99 && tl_level_of(0xffffffffu) == 99, "level_of high");
    CHECK(tl_next(1) == 50 && tl_next(2) == 120 && tl_next(99) == 99960, "next");

    // ---- the curve (BotW expcurve: 3 = bands, 0 = as is) and the life rule's EXP
    CHECK(tl_curve_exp(60, 21, 1, 3) == 42, "x0.7 below LV 10: 60 -> %u", tl_curve_exp(60, 21, 1, 3));
    CHECK(tl_curve_exp(4, 1, 1, 3) == 3, "x0.7 of 4 = 2.8 -> 3: %u", tl_curve_exp(4, 1, 1, 3));
    CHECK(tl_curve_exp(60, 21, 10, 3) == 60 && tl_curve_exp(60, 21, 20, 3) == 120 && tl_curve_exp(60, 21, 30, 3) == 180, "bands");
    CHECK(tl_curve_exp(60, 21, 1, 0) == 60 && tl_curve_exp(1, 1, 1, 3) == 1, "curve 0 / at least 1");
    CHECK(tl_enemy_exp(1) == 8 && tl_enemy_exp(21) == 68 && tl_enemy_exp(0) == 8 && tl_enemy_exp(150) == 302, "lvpm EXP");

    // ---- Str: off = LV 1's 2 whatever the level; on = the level row
    reset_tl();
    TL.on = 0, TL.lv = 3;
    CHECK(tl_sora_str() == 3, "off: Str 3 (LV 1's)");
    TL.on = 1;
    CHECK(tl_sora_str() == 5, "on: LV 3 Str 5");
    TL.lv = 1;

    // ---- kill credit
    // (a) Sora's killing hit pays at once (KH LV 21: fixture EXP 68 x 0.7 = 48)
    reset_tl();
    SoraTotkEnemy a = enemy(0x1000, 7, "Enemy_Zonau_Robot_Small");
    g_now = 1.0;
    tl_on_hit_kh(&a, 21, 15, 10, g_now, NULL);
    CHECK(TL.exp == 0 && TL.kills == 0, "a non-lethal hit pays nothing");
    tl_on_hit_kh(&a, 21, 15, 0, g_now, NULL);
    CHECK(TL.exp == 48 && TL.kills == 1 && TL.lv == 1, "a kill: +48, LV 1 (exp %u)", TL.exp);
    tl_on_hit_kh(&a, 21, 15, 0, g_now, NULL);
    g_life = 0, g_life_r = 1;
    tl_credit_tick(2.0);
    CHECK(TL.exp == 48 && TL.kills == 1, "paid once only");
    // (b) life 0 seen 5 s after the hit (a fall): paid; LV 2 (48 + 48 = 96 >= 50), one level-up
    SoraTotkEnemy b = enemy(0x2000, 8, "Enemy_Zonau_Robot_Small");
    g_now = 10.0, g_life = 5;
    tl_on_hit_kh(&b, 21, 15, 5, g_now, NULL);
    tl_credit_tick(12.0);
    CHECK(TL.exp == 48, "alive: nothing");
    g_life = 0;
    tl_credit_tick(15.0);
    CHECK(TL.exp == 96 && TL.lv == 2 && TL.lvup_pending == 1, "seen at life 0 within 10 s: +48, LV 2 (exp %u lv %d)", TL.exp, TL.lv);
    CHECK(strstr(g_last, "LEVEL UP -> LV 2") != NULL, "level-up line: %s", g_last);
    // (c) life 0 only after the window: nothing
    SoraTotkEnemy c = enemy(0x3000, 9, "Enemy_Keese");
    g_now = 20.0, g_life = 1;
    tl_on_hit_kh(&c, 1, 1, 1, g_now, NULL);
    tl_credit_tick(29.0);
    g_life = 0;
    tl_credit_tick(30.5);
    CHECK(TL.exp == 96, "life 0 after 10.5 s: no EXP (exp %u)", TL.exp);
    // (d) left the world before life 0 was seen: nothing, counted as missed
    SoraTotkEnemy d = enemy(0x4000, 10, "Enemy_Keese");
    g_now = 40.0, g_life = 1;
    tl_on_hit_kh(&d, 1, 1, 1, g_now, NULL);
    g_life_r = -1;
    tl_credit_tick(41.0);
    CHECK(TL.exp == 96 && TL.missed == 1, "left the world: no EXP");
    g_life_r = 1;
    // (e) a KH LV 1 kill: 8 x 0.7 = 6; LV 3 at 120: EXP 114 + 6 = 120 -> LV 3, Str 5
    TL.exp = 114, TL.lv = tl_level_of(114);
    SoraTotkEnemy k = enemy(0x5000, 11, "Enemy_Keese");
    tl_on_hit_kh(&k, 1, 1, 0, 50.0, NULL);
    CHECK(TL.exp == 120 && TL.lv == 3 && tl_sora_str() == 5, "LV 3, Str 5 (exp %u lv %d)", TL.exp, TL.lv);
    // (f) off: nothing at all
    TL.on = 0;
    uint32_t before = TL.exp;
    SoraTotkEnemy f = enemy(0x6000, 12, "Enemy_Keese");
    tl_on_hit_kh(&f, 1, 1, 0, 60.0, NULL);
    CHECK(TL.exp == before && tl_find(0x6000, 12) < 0, "off: no credit");
    // (g) a big jump: summary line only
    reset_tl();
    TL.exp = 0;
    tl_on_hit_kh(&a, 99, 15, 0, 1.0, NULL);   // (fixture lvpm 99 = 302 x 0.7 = 211 -> LV 4 (210): 3 levels, one line each)
    CHECK(TL.exp == 211 && TL.lv == 4 && TL.lvup_pending == 3 && strstr(g_last, "levels at once") == NULL,
          "3 levels: per-level lines (exp %u lv %d pend %d)", TL.exp, TL.lv, TL.lvup_pending);

    // ---- the save link: a load reads the slot's sidecar, a commit writes it
    char prof[600];
    snprintf(prof, sizeof prof, "%s/prof", scratch);
    CreateDirectoryA(prof, NULL);
    char side[800];
    snprintf(side, sizeof side, "%s/sora_kh2/slot_01.json", prof), DeleteFileA(side);
    snprintf(side, sizeof side, "%s/sora_kh2/slot_02.json", prof), DeleteFileA(side);
    snprintf(side, sizeof side, "%s/sora_kh2/profile.json", prof), DeleteFileA(side);
    reset_tl();
    snprintf(f_prof, sizeof f_prof, "%s", prof);
    TL.slots = fake_slots, TL.bound = true;
    snprintf(TL.profile, sizeof TL.profile, "%s", prof);
    f_loads = 1, f_saves = 0, snprintf(f_loaded, sizeof f_loaded, "slot_01");
    tl_world_tick(0.1, false);   // fresh world after the read: no sidecar = LV 1
    CHECK(TL.exp == 0 && TL.lv == 1 && !strcmp(TL.slot, "slot_01"), "loaded slot_01 without a sidecar: LV 1");
    tl_on_hit_kh(&a, 21, 15, 0, 0.2, NULL);
    tl_world_tick(0.3, false);
    CHECK(TL.exp == 48, "gain");
    f_saves = 1, snprintf(f_saved, sizeof f_saved, "slot_02");   // (the game saved into slot_02)
    tl_world_tick(0.5, false);
    uint32_t fe = 0;
    CHECK(file_exp(prof, "slot_02", &fe) && fe == 48, "commit wrote slot_02.json with 48 (%u)", fe);
    CHECK(!file_exp(prof, "slot_01", &fe), "nothing written for slot_01");
    f_loads = 2, snprintf(f_loaded, sizeof f_loaded, "slot_02");   // (a read while the world stays: ignored)
    tl_on_hit_kh(&b, 21, 15, 0, 0.6, NULL);
    tl_world_tick(0.7, false);
    CHECK(TL.exp == 96 && TL.read_at >= 0, "a read: pending, state kept (exp %u)", TL.exp);
    tl_world_tick(5.0, false);
    CHECK(TL.exp == 96 && TL.read_at >= 0, "still pending 4.3 s later");
    tl_world_tick(11.0, false);
    CHECK(TL.exp == 96 && TL.read_at < 0 && TL.loads_fresh == 2, "a read without a load: ignored after 10 s (exp %u)", TL.exp);
    // a quick load (run s320lv3): the read, then the next update has the loading flag, the clock goes on
    f_loads = 3;
    tl_world_tick(11.5, true);
    CHECK(TL.exp == 48 && TL.kills == 1 && TL.lv == 1, "read + loading flag: slot_02's 48 (exp %u)", TL.exp);
    tl_on_hit_kh(&b, 21, 15, 0, 12.0, NULL);
    tl_world_tick(12.1, false);
    CHECK(TL.exp == 96, "gain after the load");
    // death: the world goes, the game reads slot_02 again, the world comes back with the clock set back
    tl_world_gone();
    f_loads = 4;
    tl_world_tick(0.05, false);
    CHECK(TL.exp == 48 && TL.lv == 1 && TL.kills == 1, "reload: slot_02's 48 (exp %u)", TL.exp);
    // the clock set back without a "gone" (a load the driver never saw): a load too
    tl_on_hit_kh(&c, 21, 15, 0, 0.2, NULL);
    tl_world_tick(5.0, false);
    f_loads = 5, snprintf(f_loaded, sizeof f_loaded, "slot_01");
    tl_world_tick(0.1, false);
    CHECK(TL.exp == 0 && !strcmp(TL.slot, "slot_01"), "clock reset + read of slot_01 (no sidecar): LV 1");
    // a new process: the test aid over the sidecar at the first world
    reset_tl();
    TL.slots = fake_slots, TL.bound = true, TL.test_exp = 39;
    snprintf(TL.profile, sizeof TL.profile, "%s", prof);
    f_loads = 1, snprintf(f_loaded, sizeof f_loaded, "slot_02");
    tl_world_tick(0.1, false);
    CHECK(TL.exp == 39 && TL.first_world_done, "test aid EXP 39");
    // a save not a slot (option.sav commit): no file
    f_saves = 2, snprintf(f_saved, sizeof f_saved, "option.sav");
    tl_world_tick(0.2, false);
    CHECK(TL.saves_seen == 2, "non-slot commit seen, nothing written");

    // ---- the hot reload env
    reset_tl();
    TL.exp = 1500, TL.kills = 33, TL.loads_fresh = 7, TL.saves_seen = 4, TL.first_world_done = true;
    snprintf(TL.slot, sizeof TL.slot, "slot_03");
    tl_env_save();
    memset(&TL, 0, sizeof TL);
    TL.read_at = -1;
    CHECK(tl_env_load() && TL.exp == 1500 && TL.kills == 33 && TL.loads_fresh == 7 && TL.saves_seen == 4 && TL.lv == 11 &&
              !strcmp(TL.slot, "slot_03") && TL.first_world_done,
          "env round trip (exp %u lv %d slot %s)", TL.exp, TL.lv, TL.slot);
    SetEnvironmentVariableA(TL_ENV, NULL);

    // ---- an older exe: one profile.json, written at every change
    reset_tl();
    TL.slots = NULL, TL.bound = true;
    snprintf(TL.profile, sizeof TL.profile, "%s", prof);
    tl_world_tick(0.1, false);
    CHECK(TL.exp == 0 && TL.first_world_done, "no profile.json: LV 1");
    tl_on_hit_kh(&a, 21, 15, 0, 0.2, NULL);
    CHECK(file_exp(prof, "profile", &fe) && fe == 48, "profile.json 48 (%u)", fe);
    reset_tl();
    TL.slots = NULL, TL.bound = true;
    snprintf(TL.profile, sizeof TL.profile, "%s", prof);
    tl_world_tick(0.1, false);
    CHECK(TL.exp == 48, "profile.json read back (exp %u)", TL.exp);

    // ---- (s320 fixrev, review #3) a feature off for one run keeps its saved members: DRIVE=1 -> DRIVE=0 -> DRIVE=1
    {
        snprintf(side, sizeof side, "%s/sora_kh2/slot_05.json", prof), DeleteFileA(side);
        snprintf(side, sizeof side, "%s/sora_kh2/slot_06.json", prof), DeleteFileA(side);
        // run 1: DRIVE=1 (+ KB): load slot_05 (no sidecar), play to Valor LV 3, save slot_05
        new_process(prof, true, true);
        f_loads = 10, f_saves = 10, snprintf(f_loaded, sizeof f_loaded, "slot_05");
        tl_world_tick(0.1, false);
        CHECK(in_found == 0 && TL.exp == 0, "run 1: slot_05 without a sidecar (found %d)", in_found);
        fk_drive = 250, fk_valor = 40, fk_wis = 7, fk_kb = 3;
        f_saves = 11, snprintf(f_saved, sizeof f_saved, "slot_05");
        tl_world_tick(0.2, false);
        CHECK(file_int(prof, "slot_05", "drive") == 250 && file_int(prof, "slot_05", "valor") == 40 && file_int(prof, "slot_05", "wisdom") == 7,
              "run 1 wrote drive / valor / wisdom (%s)", file_text(prof, "slot_05"));
        CHECK(!strstr(g_last, "keeps"), "run 1: a fresh slot keeps nothing (%s)", g_last);
        // run 2: DRIVE=0 (no drive hook): load slot_05, the Keyblade changes, save slot_05 again
        new_process(prof, false, true);
        f_loads = 11, snprintf(f_loaded, sizeof f_loaded, "slot_05");
        tl_world_tick(0.1, false);
        CHECK(in_kb == 3, "run 2 read keyblade 3 (%ld)", in_kb);
        fk_kb = 4, g_logs[0] = 0;
        f_saves = 12, snprintf(f_saved, sizeof f_saved, "slot_05");
        tl_world_tick(0.2, false);
        const char *t2 = file_text(prof, "slot_05");
        CHECK(file_int(prof, "slot_05", "drive") == 250 && file_int(prof, "slot_05", "valor") == 40 && file_int(prof, "slot_05", "wisdom") == 7,
              "run 2 (DRIVE=0) kept drive / valor / wisdom (%s)", t2);
        t2 = file_text(prof, "slot_05");
        CHECK(file_int(prof, "slot_05", "keyblade") == 4 && count_key(t2, "keyblade") == 1 && count_key(t2, "kb_owned") == 1 &&
                  count_key(t2, "exp") == 1 && count_key(t2, "slot") == 1 && count_key(t2, "drive") == 1,
              "run 2: ours win, each member once (%s)", t2);
        CHECK(strstr(t2, "{\"x\":\"a,b}\"}") != NULL, "a nested value with a comma in a string kept whole (%s)", t2);
        CHECK(strstr(g_logs, "levels: sidecar slot_05 keeps 3 members no part of this run owns: drive valor wisdom") != NULL, "run 2: the keep line");
        // run 2b: a second save in the same run (no new read) keeps them again
        f_saves = 13, tl_world_tick(0.3, false);
        CHECK(file_int(prof, "slot_05", "valor") == 40, "run 2, second save: still kept (%s)", file_text(prof, "slot_05"));
        // run 3: DRIVE=1 again: the form levels come back
        new_process(prof, true, true);
        f_loads = 12, snprintf(f_loaded, sizeof f_loaded, "slot_05");
        tl_world_tick(0.1, false);
        CHECK(in_found == 1 && in_drive == 250 && in_valor == 40 && in_wis == 7 && in_kb == 4,
              "run 3 (DRIVE=1) read drive %ld valor %ld wisdom %ld keyblade %ld", in_drive, in_valor, in_wis, in_kb);
        // run 3 saves with new form EXP: ours replace the old values, no doubles
        fk_valor = 55, f_saves = 14, snprintf(f_saved, sizeof f_saved, "slot_05");
        tl_world_tick(0.2, false);
        const char *t3 = file_text(prof, "slot_05");
        CHECK(file_int(prof, "slot_05", "valor") == 55 && count_key(t3, "valor") == 1 && count_key(t3, "drive") == 1, "run 3 wrote valor 55 once (%s)", t3);
        // the state carried is the slot LOADED: DRIVE=0 run loads slot_05, saves into slot_06 (older drive there) -> slot_05's
        {
            char p6[800];
            snprintf(p6, sizeof p6, "%s/sora_kh2/slot_06.json", prof);
            FILE *f6 = fopen(p6, "wb");
            fputs("{\"v\":1,\"exp\":0,\"kills\":0,\"lv\":1,\"str\":2,\"slot\":\"slot_06\",\"drive\":1,\"valor\":2,\"wisdom\":3}\n", f6);
            fclose(f6);
        }
        new_process(prof, false, false);
        f_loads = 13, snprintf(f_loaded, sizeof f_loaded, "slot_05");
        tl_world_tick(0.1, false);
        f_saves = 15, snprintf(f_saved, sizeof f_saved, "slot_06");
        tl_world_tick(0.2, false);
        CHECK(file_int(prof, "slot_06", "valor") == 55 && file_int(prof, "slot_06", "keyblade") == 4 && file_int(prof, "slot_06", "drive") == 250,
              "save into another slot carries the loaded slot's members (%s)", file_text(prof, "slot_06"));
        // a hot reload (no read in this copy): the file the write replaces
        new_process(prof, false, false);
        TL.first_world_done = true, TL.loads_fresh = 13, TL.saves_seen = 15;   // (as tl_env_load leaves it: no first-world read)
        f_saves = 16, snprintf(f_saved, sizeof f_saved, "slot_05");
        tl_world_tick(0.4, false);
        CHECK(file_int(prof, "slot_05", "valor") == 55 && file_int(prof, "slot_05", "keyblade") == 4, "hot reload: the replaced file's members kept (%s)",
              file_text(prof, "slot_05"));
        // a cut / bad old file keeps nothing (logged), the write itself still happens
        {
            char p6[800];
            snprintf(p6, sizeof p6, "%s/sora_kh2/slot_06.json", prof);
            FILE *f6 = fopen(p6, "wb");
            fputs("{\"v\":1,\"exp\":7,\"drive\":250,\"valor\":", f6);
            fclose(f6);
        }
        new_process(prof, false, false);
        TL.first_world_done = true, TL.loads_fresh = 13, TL.saves_seen = 16;
        g_quiet = 1;
        f_saves = 17, snprintf(f_saved, sizeof f_saved, "slot_06");
        tl_world_tick(0.5, false);
        const char *t6 = file_text(prof, "slot_06");
        CHECK(count_key(t6, "drive") == 0 && count_key(t6, "exp") == 1 && strstr(t6, "\"slot\":\"slot_06\"}") != NULL,
              "a cut old file: nothing kept, ours written (%s)", t6);
        // a slot read without a sidecar, then saved: nothing extra (the fresh slot's defaults)
        snprintf(side, sizeof side, "%s/sora_kh2/slot_07.json", prof), DeleteFileA(side);
        new_process(prof, false, false);
        f_loads = 14, snprintf(f_loaded, sizeof f_loaded, "slot_07");
        tl_world_tick(0.1, false);
        f_saves = 18, snprintf(f_saved, sizeof f_saved, "slot_07");
        tl_world_tick(0.2, false);
        const char *t7 = file_text(prof, "slot_07");
        CHECK(count_key(t7, "drive") == 0 && count_key(t7, "keyblade") == 0, "a fresh slot: no members from elsewhere (%s)", t7);
        // 16 hooks fit now (review #15)
        new_process(prof, false, false);
        static const char *nm[17] = {"a", "b", "c", "d", "e", "f", "g", "h", "i", "j", "k", "l", "m", "n", "o", "p", "q"};
        for (int i = 0; i < 17; i++) tl_extra_add(nm[i], NULL, NULL);
        CHECK(g_tl_nx == 16 && strstr(g_last, "sidecar hook q refused (16 already)"), "16 hooks, the 17th refused (%d, %s)", g_tl_nx, g_last);
        g_tl_nx = 0;
    }

    // ---- (s320 fixrev, review #9; LoK sl_lvup_hud) KH2's LEVEL UP panel per level, its lines
    {
        TlLevel keep[3];
        memcpy(keep, TL_LV, sizeof keep);
        TL_LV[0].str = 2, TL_LV[0].mag = 6, TL_LV[0].def = 2, TL_LV[0].ap = 0;
        TL_LV[1].str = 3, TL_LV[1].mag = 6, TL_LV[1].def = 3, TL_LV[1].ap = 1;   // Str, Def, AP grew: the first two
        TL_LV[2].str = 3, TL_LV[2].mag = 7, TL_LV[2].def = 3, TL_LV[2].ap = 1;   // Mag only, + the level's ability
        uint32_t l[2] = {0, 0};
        g_tl_lv_ability = NULL;
        CHECK(tl_lvup_lines(2, l) == 2 && l[0] == TL_LVUP_STR && l[1] == TL_LVUP_DEF, "LV 2: Strength, Defense (AP left out) (%#x %#x)", l[0], l[1]);
        CHECK(tl_lvup_lines(3, l) == 1 && l[0] == TL_LVUP_MAG, "LV 3 without abilities: Magic only");
        g_tl_lv_ability = fake_lv_ability;
        CHECK(tl_lvup_lines(3, l) == 2 && l[0] == TL_LVUP_MAG && l[1] == 0x10000u + 1234, "LV 3: Magic + the level's ability (%#x)", l[1]);
        CHECK(tl_lvup_lines(1, l) == 0 && tl_lvup_lines(100, l) == 0, "LV 1 / out of range: none");
        reset_tl();
        g_lvl_n = 0, g_tl_lvup_fn = fake_lvup;
        tl_level_up_log(3);
        CHECK(g_lvl_n == 1 && g_lvl.level == 3 && g_lvl.n_lines == 2 && g_lvl.line[1] == 0x10000u + 1234 && g_lvl.name == 0 && TL.panels == 1 &&
                  TL.lvup_pending == 1, "a level-up: one panel to the exe, Sora's (n %d lv %d)", g_lvl_n, g_lvl.level);
        g_tl_lvup_fn = NULL;
        tl_level_up_log(2);
        CHECK(g_lvl_n == 1 && TL.lvup_pending == 2, "an older exe: the chime's count only");
        g_tl_lv_ability = NULL;
        memcpy(TL_LV, keep, sizeof keep);
    }

    // ---- levels_init off / on
    reset_tl();
    g_cfg_levels = "0";
    levels_init();
    CHECK(!TL.on && strstr(g_last, "levels OFF") != NULL, "off by the key");
    g_cfg_levels = NULL;
    reset_tl();
    TL.on = 0;
    levels_init();
    CHECK(!TL.on, "off by default");
    // (s320 kh2free) on, with / without the table file: one line each, never a crash
    reset_tl();
    g_cfg_levels = "1";
    char nofile[760];
    snprintf(nofile, sizeof nofile, "%s/no_such_levels.json", scratch);
    g_cfg_file = nofile, g_kh2d.state = 0;
    levels_init();
    CHECK(!TL.on && strstr(g_last, "levels OFF: no KH2 level table") && strstr(g_last, "no file") && tables_zero(),
          "no table file: levels off (%s)", g_last);
    levels_tick(true, 1.0, 0);
    CHECK(TL.exp == 0, "off: the tick does nothing");
    reset_tl();
    g_cfg_file = fixture, g_kh2d.state = 0;
    levels_init();
    CHECK(TL.on && strstr(g_last, "levels ON") && strstr(g_last, "state from") && strstr(g_last, "levels_fixture.json"),
          "table file: levels on (%s)", g_last);

    printf("sora_levels_test: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail != 0;
}
