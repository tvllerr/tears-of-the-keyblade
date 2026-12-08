// Host test of tools/sora/driver/sora_totk_chestabil.h (s320 chestabil, LoK sora_chestabil.h) with sora_totk_abil.h +
// sora_totk_levels.h: the chest list file, LoK's reward thresholds + pool order (by row), chestfirst (Guard first, Guard's
// story LV 10, the Dodge Roll with the paraglider), no reward before the slot's sidecar was read, the chest mask in the
// sidecar ("chest_mask") and back at a load, the re-deal of an old order, chestfake, the loading gate, Second Chance /
// Once More armed for the exe's clamp, an exe without the reader, and CHESTABIL off = nothing. The ability rows and the
// chest hashes are a FIXTURE of MADE-UP names / numbers written at run time (no KH2 or TotK data).
// Build + run: sh tools/sora/hosttest/test_chestabil.sh [scratch dir]
#define TL_HOST_TEST 1
#define ABT_HOST_TEST 1
#define CHT_HOST_TEST 1
#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

static int g_fail, g_pass;
#define CHECK(c, ...) do { if (c) g_pass++; else { g_fail++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static char g_last[1400], g_seen[8000];
static void LOG(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(g_last, sizeof g_last, fmt, ap);
    va_end(ap);
    if (strlen(g_seen) + strlen(g_last) + 2 < sizeof g_seen) strcat(g_seen, g_last), strcat(g_seen, "\n");
    if (getenv("CH_TEST_VERBOSE")) printf("  log: %s\n", g_last);
}
static bool logged(const char *s) { return strstr(g_seen, s) != NULL; }

// ---- stubs (as sora_abil_test.c)
typedef struct { uint64_t actor; uint32_t id; int32_t state; float pos[3]; float dist; int32_t life, max_life; char name[48]; } SoraTotkEnemy;
typedef struct { uint64_t actor; uint32_t id; int32_t max_life; uint8_t kh_level; uint8_t tab, named, pct, flags; uint16_t exp; bool boss; } SlCredit;   // (s324 chests2: + the s323 worldlv members levels.h reads)
static SlCredit g_cr;
static const SlCredit *sl_credit(const SoraTotkEnemy *e) { g_cr.actor = e->actor, g_cr.id = e->id; return &g_cr; }
static double sora_totk_world_s(void) { return 0; }
static int sora_totk_enemy_life(uint64_t a, uint32_t id, int32_t *life, int32_t *mx) { (void)a, (void)id, (void)life, (void)mx; return -1; }
static const char *g_cfg_ab = "1", *g_cfg_ab_file, *g_cfg_ch = "1", *g_cfg_chfile, *g_cfg_fx, *g_cfg_first, *g_cfg_fake, *g_cfg_shrine;
static const char *sora_totk_cfg(const char *n) {
    return !strcmp(n, "TOTK_SORA_ABIL") ? g_cfg_ab : !strcmp(n, "TOTK_SORA_ABIL_FILE") ? g_cfg_ab_file
         : !strcmp(n, "TOTK_SORA_CHESTSHRINE") ? g_cfg_shrine
         : !strcmp(n, "TOTK_SORA_CHESTABIL") ? g_cfg_ch : !strcmp(n, "TOTK_SORA_CHESTS_FILE") ? g_cfg_chfile
         : !strcmp(n, "TOTK_SORA_CHESTFX") ? g_cfg_fx : !strcmp(n, "TOTK_SORA_CHESTFIRST") ? g_cfg_first
         : !strcmp(n, "TOTK_SORA_CHESTFAKE") ? g_cfg_fake : !strcmp(n, "TOTK_SORA_LVUP_BIN") ? "0" : NULL;
}

#include "../driver/sora_totk_kh2data.h"
#define SL_SORA_STR ((int)TL_LV[0].str)
#include "../driver/sora_totk_levels.h"
#include "../driver/sora_totk_abil.h"
#include "../driver/sora_totk_chestabil.h"

static int slurp(const char *p, char *b, size_t n) {
    FILE *f = fopen(p, "rb");
    if (!f) return -1;
    size_t k = fread(b, 1, n - 1, f);
    fclose(f);
    b[k] = 0;
    return (int)k;
}
static abm_t bit(int r) { return (abm_t)1 << r; }
static int id_of(int r) { return 1000 + r; }

// ---- the exe (made up): chests 0x1000 + i (i < 40); open = i < g_open; i >= 38 not in GameData
static int g_open, g_b64_calls, g_parasail = 0, g_surv_mask = -1, g_surv_n, g_surv_what;
static int fake_b64(uint64_t key, int *v) {
    g_b64_calls++;
    int i = (int)(key - 0x1000);
    if (i < 0 || i >= 38) return 0;
    *v = i < g_open;
    return 1;
}
// (s324 chests2) the IsTreasureBoxOpen Bools: shrine chests 0x9000 + j (j < 4) open = j < g_sopen; field chest 0x1005's Bool = g_fbool
static int g_sopen, g_fbool, g_bool_calls;
static int fake_u32(int type, uint32_t hash, uint32_t *v) {
    if (type != 0) return 0;
    if (hash == CH_PARASAIL) { *v = (uint32_t)g_parasail; return 1; }
    g_bool_calls++;
    for (int j = 0; j < 4; j++)
        if (hash == ch_open_bool(0x9000ull + (unsigned)j)) { *v = j < g_sopen; return 1; }
    if (hash == ch_open_bool(0x1005)) { *v = (uint32_t)g_fbool; return 1; }
    return 0;
}
static void fake_surv_set(int m) { g_surv_mask = m; }
static int fake_surv_count(int *what) { if (what) *what = g_surv_what; return g_surv_n; }
static void bind_exe(void) { CH.b64 = fake_b64, CH.u32 = fake_u32, CH.surv_set = fake_surv_set, CH.surv_count = fake_surv_count; }

static double g_t = 100;
static void sweep(void) {   // one whole sweep (the list is 40 long: 2 updates), then the rest
    unsigned s = CH.sweeps;
    for (int k = 0; k < 10 && CH.sweeps == s; k++) cht_tick(g_t, 0), g_t += 0.033;
    g_t += CH_EVERY + 0.1;
}
// a load (the made-up level table has no EXP: levels would say LV 99, so LV 1 by hand as sora_abil_test.c)
static void load_slot(const char *slot, const char *why) { tl_load_slot(slot, why); TL.lv = 1; }
static bool learned(int id) {
    for (int i = 0; i < ABT.n; i++)
        if (ABT.order[i] == id) return true;
    return false;
}

int main(int argc, char **argv) {
    const char *dir = argc > 1 ? argv[1] : ".";
    char fx[600], lst[600], bad[600], side[700], b[1400];
    snprintf(fx, sizeof fx, "%s/ab_fixture.json", dir);
    FILE *f = fopen(fx, "wb");
    if (!f) { printf("cannot write %s\n", fx); return 1; }
    // 51 made-up rows (ids 1000 + row, AP 1, row 50 AP 2; kinds as LoK's table: 23..46 = 2 / 1, 50 = 3, the rest 0);
    // the sword column teaches row 0 at LV 1; story: rows 25 (Guard) / 47 / 50 (Dodge Roll) at LV 1, row 26 at LV 3
    fputs("{\"_meta\": {\"v\": 1},\n \"abilities\": [\n", f);
    for (int r = 0; r < 51; r++)
        fprintf(f, "  {\"row\": %d, \"key\": %d, \"id\": %d, \"name\": \"Made Up %d\", \"ap\": %d, \"kind\": %d, \"rec\": %d, \"ptya\": 0, "
                   "\"lvup\": [%d, 0, 0], \"story\": 0}%s\n", r, r < 25 ? 100 + 2 * r : 500 + 2 * (r - 25), 1000 + r, r, r == 50 ? 2 : 1,
                r >= 23 && r <= 46 ? 2 : r == 50 ? 3 : 0, r, r == 0 ? 1 : 0, r < 50 ? "," : "");
    fputs(" ],\n \"learn_story\": [[25, 1], [47, 1], [50, 1], [26, 3]],\n \"kb_abilities\": [\n", f);
    for (int i = 0; i < 8; i++) fprintf(f, "  {\"key\": %d, \"id\": %d, \"name\": \"Made Up Kb %d\"}%s\n", 610 + i, 2000 + i, i, i < 7 ? "," : "");
    fputs(" ]}\n", f);
    fclose(f);
    g_cfg_ab_file = fx;
    // the chest list: 40 made-up hashes in two areas
    snprintf(lst, sizeof lst, "%s/chests.txt", dir);
    f = fopen(lst, "wb");
    fputs("# TKCH 1: made up\n# hash\tarea (40 chests)\n", f);
    for (int i = 0; i < 40; i++) fprintf(f, "%016llx\t%s\n", 0x1000ull + (unsigned)i, i < 30 ? "MainField" : "Sky");
    fclose(f);
    snprintf(bad, sizeof bad, "%s/bad.txt", dir);
    f = fopen(bad, "wb");
    fputs("# TKSH 1: not a chest list\n", f);
    fclose(f);

    // ---- pure parts
    CHECK(ch_list_parse("# TKCH 1\n0000000000001000\tA\r\n0000000000001001\tB\n") == 2 && CH.n_area == 2 && CH.hash[1] == 0x1001,
          "a list parses (CRLF too)");
    CHECK(ch_list_parse("# TKCH 1\n1000\tA\n") == -1 && CH.n == 0, "a short hash: the file refused whole");
    CHECK(ch_list_parse("# TKSH 1\n") == -1, "not TKCH: refused");
    CHECK(ch_list_parse("# TKCH 1\n") == 0, "an empty list: 0");
    ch_list_free();
    g_chestfirst = 1;
    static const int RW[][2] = {{0, 0}, {1, 1}, {2, 2}, {3, 3}, {5, 3}, {6, 4}, {10, 5}, {15, 6}, {500, 26}, {9999, 26}};
    for (int i = 0; i < (int)(sizeof RW / sizeof RW[0]); i++)
        CHECK(cac_rewards_for(RW[i][0], g_chestfirst) == RW[i][1], "chestfirst: %d chests -> %d rewards (got %d)", RW[i][0], RW[i][1], cac_rewards_for(RW[i][0], g_chestfirst));
    g_chestfirst = 0;
    CHECK(cac_rewards_for(2, g_chestfirst) == 1 && cac_rewards_for(3, g_chestfirst) == 2 && cac_rewards_for(500, g_chestfirst) == 25, "chestfirst 0: LoK's plain thresholds");

    memset(&TL, 0, sizeof TL);
    TL.on = 1, TL.lv = 1, TL.read_at = -1;
    snprintf(TL.profile, sizeof TL.profile, "%s", dir);
    snprintf(side, sizeof side, "%s/sora_kh2/slot_05.json", dir);
    TL_LV[0].ap = 10, TL_LV[1].ap = 10, TL_LV[2].ap = 10;   // (made up: room for every row)

    // ---- CHESTABIL off: nothing (no hook, chestfirst stays 0)
    SetEnvironmentVariableA(ABT_ENV, NULL), SetEnvironmentVariableA(CH_ENV, NULL);
    abt_init();
    g_cfg_ch = "0";
    cht_init();
    CHECK(!CH.on && g_abt_chest_mask == NULL && g_tl_nx == 1 && g_chestfirst == 0, "off: no hook, no sidecar member, chestfirst 0");
    cht_tick(g_t, 0);
    CHECK(g_b64_calls == 0 && g_surv_mask == -1, "off: no reads, no clamp armed");
    abt_tick();
    CHECK(learned(id_of(25)) && learned(id_of(50)), "off: Guard + Dodge Roll at LV 1 as before");

    // ---- an exe without the reader: on, but nothing counted and chestfirst never switches on
    g_cfg_ch = "1", g_cfg_chfile = lst;
    cht_init();
    CHECK(CH.on && CH.n == 40 && CH.n_area == 2 && CH.area_n[1] == 10 && g_abt_chest_mask == ch_mask_hook && g_tl_nx == 2,
          "on: 40 chests from the list, 2 areas, the hooks");
    CHECK(logged("40 chests from") && logged("MainField 30, Sky 10") && logged("NONE (no sora_totk_gdt_b64"), "the on line names the list + no reader");
    load_slot("slot_05", "test load");
    for (int k = 0; k < 5; k++) sweep();
    CHECK(CH.sweeps == 0 && g_chestfirst == 0 && CH.mask == 0, "no reader: no sweep, chestfirst 0, no reward");
    cht_unload();

    // ---- a bad list path: the next candidate (the dev copy may or may not exist on this PC: only the log is checked)
    g_cfg_chfile = bad;
    cht_init();
    CHECK(logged("not a chest list (TKCH 1)"), "a bad list is named and skipped");
    cht_unload();
    g_cfg_chfile = "0";
    cht_init();
    CHECK(CH.n == 0 && logged("none (TOTK_SORA_CHESTS_FILE=0)"), "CHESTS_FILE=0: no list");
    cht_unload();

    // ---- the real run: reader bound; before the sidecar read no reward
    g_cfg_chfile = lst;
    memset(&CH, 0, sizeof CH), CH.fx = 1, CH.first = 1, CH.fake = -1;
    SetEnvironmentVariableA(CH_ENV, NULL);
    g_chestfirst = 0, g_ab_glider = 0;
    cht_init();
    bind_exe();
    CH.loaded = false;
    g_open = 3;
    sweep();
    CHECK(CH.sweeps == 1 && CH.last_open == 3 && CH.last_found == 38 && CH.mask == 0 && logged("(waiting: the save's sidecar is not read yet)"),
          "3 of 40 open (38 found), no reward before the sidecar");
    CHECK(g_chestfirst == 1 && logged("chestfirst on (LoK)") && g_ab_glider == 0, "chestfirst on at the first sweep that read chests; no paraglider");
    // the loading flag: the sweep stands still
    int i0 = CH.i;
    cht_tick(g_t, 2);
    CHECK(CH.i == i0, "loading: no keys read");
    // the game loads slot_05 (no sidecar yet): the next whole sweep gives 3 rewards (1, 2, 3 chests): Guard, Second Chance, Once More
    g_seen[0] = 0;
    load_slot("slot_05", "test load");
    CHECK(CH.loaded && !CH.synced && CH.i == 0, "sidecar read: the sweep restarts");
    sweep();
    CHECK(CH.mask == (bit(25) | bit(19) | bit(20)), "3 chests: Guard, Second Chance, Once More (mask %#llx)", (unsigned long long)CH.mask);
    CHECK(learned(id_of(25)) && learned(id_of(19)) && learned(id_of(20)) && ab_on(ABT.m_on, id_of(19)) && ab_on(ABT.m_on, id_of(25)),
          "learned + equipped (AP fits)");
    CHECK(!learned(id_of(50)), "chestfirst: no Dodge Roll without the paraglider");
    CHECK(logged("chest: Sora learned Made Up 25, equipped") && logged("popup: sora_hud_levelup not in this exe"), "the award lines");
    // the clamp: both equipped = 3; Second Chance off in the menu = 2; CHESTFX off = 0
    cht_tick(g_t, 0);
    CHECK(g_surv_mask == 3, "Second Chance + Once More armed (mask %d)", g_surv_mask);
    CHECK(abt_menu_set(ABT.m_on & ~bit(19), id_of(19)) == 1, "the menu turns Second Chance off");
    cht_tick(g_t, 0);
    CHECK(g_surv_mask == 2, "Once More only (mask %d)", g_surv_mask);
    g_surv_n = 1, g_surv_what = 2;
    cht_tick(g_t, 0);
    CHECK(logged("Once More saved Sora (1 so far)"), "the exe's save is logged");
    CH.fx = 0;
    cht_tick(g_t, 0);
    CHECK(g_surv_mask == 0, "CHESTFX 0: nothing armed");
    CH.fx = 1;
    abt_menu_set(ABT.m_on | bit(19), id_of(19));
    // the same count again: no more; 6 chests: one more = Leaf Bracer (row 10)
    sweep();
    CHECK(cac_popcount(CH.mask) == 3, "the same count: no new reward");
    g_open = 6;
    sweep();
    CHECK(CH.mask == (bit(25) | bit(19) | bit(20) | bit(10)), "6 chests: + Leaf Bracer (row 10)");
    // the paraglider: the Dodge Roll is learned at the next sweep
    g_parasail = 1;
    sweep();
    CHECK(g_ab_glider == 1 && learned(id_of(50)) && logged("paraglider got"), "paraglider: Dodge Roll learned");
    // the sidecar keeps the chest mask
    CHECK(tl_file_write("slot_05") && slurp(side, b, sizeof b) > 0, "save commit: sidecar written");
    char want[80];
    snprintf(want, sizeof want, ",\"chest_mask\":%llu", (unsigned long long)CH.mask);
    CHECK(strstr(b, want) != NULL, "chest_mask in the sidecar (%s)", b);
    // another slot without a sidecar: no chest abilities; its own sweep counts again
    load_slot("slot_09", "test load");
    CHECK(CH.mask == 0 && !CH.synced, "slot_09: none until its sweep");
    g_open = 1;
    sweep();
    CHECK(CH.mask == bit(25), "slot_09, 1 chest: Guard only");
    // back to slot_05: its mask back, no new award (6 chests = 4 given)
    g_open = 6;
    unsigned given = CH.given;
    load_slot("slot_05", "test load");
    CHECK(cac_popcount(CH.mask) == 4, "slot_05 again: 4 chest abilities from the sidecar");
    sweep();
    CHECK(CH.given == given && cac_popcount(CH.mask) == 4, "no new award (4 earned, 4 given)");
    // chestfake 10 = 5 rewards: + Magic Lock-On (row 11)
    CH.fake = 10;
    sweep();
    CHECK((CH.mask & bit(11)) && cac_popcount(CH.mask) == 5, "chestfake 10: 5 rewards, + row 11");
    CH.fake = -1;
    // the re-deal (LoK s110): a mask without Guard while Guard is not known
    CH.mask = bit(19) | bit(20);
    ABT.key = -1;
    sweep();
    CHECK(logged("re-dealing 2 chest reward(s)") && (CH.mask & bit(25)) && cac_popcount(CH.mask) == 4, "re-dealt with Guard first (mask %#llx)",
          (unsigned long long)CH.mask);
    // the pool order: Guard, then LoK's CA_FIRST rows, then the other support rows in table order
    uint16_t pool[AB_CAP];
    int np = cac_pool(pool, g_chestfirst);
    CHECK(np > 12 && pool[0] == id_of(25) && pool[1] == id_of(19) && pool[2] == id_of(20) && pool[3] == id_of(10) && pool[10] == id_of(21) &&
          pool[11] == id_of(0) && pool[12] == id_of(1), "pool order (n %d: %d %d %d %d .. %d %d %d)", np, pool[0], pool[1], pool[2], pool[3], pool[10], pool[11], pool[12]);
    bool kind_ok = true;
    for (int i = 11; i < np; i++) kind_ok &= AB_TAB[ab_idx(pool[i])].kind == 0;
    CHECK(kind_ok, "after CA_FIRST only support rows (kind 0)");
    // the hot reload keeps the state
    abm_t m = CH.mask;
    ch_env_save();
    CH.mask = 0, CH.synced = CH.loaded = CH.first_on = false, g_chestfirst = 0, g_ab_glider = 0;
    CHECK(ch_env_load() && CH.mask == m && CH.synced && CH.loaded && CH.first_on && g_chestfirst == 1 && g_ab_glider == 1, "hot reload: state kept");
    cht_unload();
    CHECK(g_surv_mask == 0 && logged("[chestabil] sweeps"), "unload: the clamp disarmed, the summary line");

    // ---- CHESTFIRST=0 (LoK "set chestfirst 0"): chest #1 = Second Chance, Guard + the roll at LV 1
    memset(&CH, 0, sizeof CH), CH.fx = 1, CH.first = 1, CH.fake = -1;
    SetEnvironmentVariableA(CH_ENV, NULL);
    g_chestfirst = 0, g_ab_glider = 0, g_cfg_first = "0";
    cht_init();
    bind_exe();
    load_slot("slot_07", "test load");
    g_open = 1;
    sweep();
    CHECK(g_chestfirst == 0 && CH.mask == bit(19) && learned(id_of(25)) && learned(id_of(50)), "chestfirst 0: Second Chance first, Guard + roll at LV 1");
    cht_unload();

    // ---- (s324 chests2) the shrine chests: GameData Bool "IsTreasureBoxOpen.<decimal Hash>", TOTK_SORA_CHESTSHRINE
    CHECK(ch_mm3("IsGet.Parasail") == CH_PARASAIL && ch_mm3("abc") == 0xb3dd93fau && ch_mm3("ab") == 0x9bbfd75fu && ch_mm3("a") == 0x3c2569b2u &&
          ch_mm3("") == 0, "murmur3 vectors (python mm3)");
    CHECK(ch_open_bool(0x9000) == 0x741f6b5au && ch_open_bool(~0ull) == 0x4e514546u, "IsTreasureBoxOpen.<decimal> hashes (%#x %#x)",
          ch_open_bool(0x9000), ch_open_bool(~0ull));
    char chlist2[600];
    snprintf(chlist2, sizeof chlist2, "%s/chests2.txt", dir);
    f = fopen(chlist2, "wb");
    fputs("# TKCH 1: made up, with shrine rows\n# hash\tarea (44 chests)\n", f);
    for (int i = 0; i < 40; i++) fprintf(f, "%016llx\t%s\n", 0x1000ull + (unsigned)i, i < 30 ? "MainField" : "Sky");
    for (int j = 0; j < 4; j++) fprintf(f, "%016llx\tSmallDungeon\n", 0x9000ull + (unsigned)j);
    fclose(f);
    g_cfg_first = "0", g_cfg_chfile = chlist2;
    // key off (default): the SmallDungeon rows are left out, no Bool read: today's 40 chests
    memset(&CH, 0, sizeof CH), CH.fx = 1, CH.fake = -1;
    SetEnvironmentVariableA(CH_ENV, NULL);
    g_chestfirst = 0, g_ab_glider = 0, g_seen[0] = 0;
    cht_init();
    bind_exe();
    CHECK(!CH.shrine && CH.n == 40 && CH.n_skip == 4 && CH.n_area == 2 && !CH.bh && logged("40 chests from") &&
          logged("4 SmallDungeon (shrine) chests in the list left out"), "CHESTSHRINE off: 40 chests, 4 shrine rows left out (n %d skip %d)", CH.n, CH.n_skip);
    load_slot("slot_11", "test load");
    g_open = 2, g_sopen = 3, g_fbool = 1, g_bool_calls = 0;
    sweep();
    CHECK(CH.last_open == 2 && CH.last_found == 38 && g_bool_calls == 0, "off: Bool64bitKey only (open %d found %d, Bool reads %d)", CH.last_open,
          CH.last_found, g_bool_calls);
    cht_unload();
    // an old list (no shrine rows), key off: no new line
    g_cfg_chfile = lst, g_seen[0] = 0;
    memset(&CH, 0, sizeof CH), CH.fx = 1, CH.fake = -1;
    cht_init();
    CHECK(CH.n == 40 && !CH.n_skip && !logged("SmallDungeon") && !logged("shrine chests"), "off + an old list: no shrine line");
    cht_unload();
    // key on: 44 chests; shrine chests count by their Bool, a field chest with Bool64bitKey 0 but its Bool set counts once
    g_cfg_chfile = chlist2, g_seen[0] = 0;
    memset(&CH, 0, sizeof CH), CH.fx = 1, CH.fake = -1;
    SetEnvironmentVariableA(CH_ENV, NULL);
    g_cfg_shrine = "1";
    cht_init();
    bind_exe();
    CHECK(CH.shrine && CH.n == 44 && !CH.n_skip && CH.n_area == 3 && CH.bh && CH.bh[40] == ch_open_bool(0x9000) && CH.bh[0] == ch_open_bool(0x1000) &&
          logged("shrine chests ON") && logged("(4 SmallDungeon rows in the list)"), "CHESTSHRINE on: 44 chests, the Bool hashes");
    load_slot("slot_12", "test load");
    g_open = 2, g_sopen = 3, g_fbool = 1, g_bool_calls = 0;
    sweep();
    CHECK(CH.last_open == 2 + 3 + 1 && CH.last_found == 38 + 4 && g_bool_calls > 0,
          "on: 2 field + 3 shrine + 1 by its Bool = 6 open, 42 found (open %d found %d)", CH.last_open, CH.last_found);
    g_open = 6;   // (0x1005 open in Bool64bitKey AND its Bool: counted once)
    sweep();
    CHECK(CH.last_open == 6 + 3, "a chest open in both stores counts once (open %d)", CH.last_open);
    CHECK(cac_popcount(CH.mask) == cac_rewards_for(9, g_chestfirst), "rewards for 9 chests (%d)", cac_popcount(CH.mask));
    CH.u32 = NULL;   // an exe without the Bool reader: Bool64bitKey only
    sweep();
    CHECK(CH.last_open == 6 && CH.last_found == 38, "no u32 reader: Bool64bitKey only (open %d)", CH.last_open);
    cht_unload();
    g_cfg_shrine = NULL, g_cfg_first = NULL, g_cfg_chfile = lst;

    // ---- ABIL off: chest abilities off
    memset(&CH, 0, sizeof CH), CH.fx = 1, CH.first = 1, CH.fake = -1;
    ABT.on = 0;
    cht_init();
    CHECK(!CH.on && logged("needs TOTK_SORA_ABIL=1"), "ABIL off: chest abilities off");
    printf("chestabil_test: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail != 0;
}
