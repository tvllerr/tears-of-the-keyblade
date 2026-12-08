// Host test of tools/sora/driver/sora_totk_abil.h with sora_totk_levels.h (s320 menuc): the ability masks in the save slot's
// sidecar through levels' generic hook (tl_extra_add): written at a save commit, read back at a load, missing = a new game's
// set (learned + auto-equipped for the level), the Debug "All Abilities" layer never saved, and NO hook = the sidecar bytes
// exactly as before. The ability rows are a FIXTURE of MADE-UP names / numbers written at run time (no KH2 data). The menu
// side (the Abilities page / Status AP / Debug row) is in driver/camp_test.c.
// Build + run: sh tools/sora/hosttest/test_abil.sh [scratch dir]
#define TL_HOST_TEST 1
#define ABT_HOST_TEST 1
#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

static int g_fail, g_pass;
#define CHECK(c, ...) do { if (c) g_pass++; else { g_fail++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static char g_last[1400];
static void LOG(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(g_last, sizeof g_last, fmt, ap);
    va_end(ap);
    if (getenv("AB_TEST_VERBOSE")) printf("  log: %s\n", g_last);
}

// ---- stubs (as sora_kb_test.c)
typedef struct { uint64_t actor; uint32_t id; int32_t state; float pos[3]; float dist; int32_t life, max_life; char name[48]; } SoraTotkEnemy;
typedef struct { uint64_t actor; uint32_t id; int32_t max_life; uint8_t kh_level; uint8_t tab, named, pct, flags; uint16_t exp; bool boss; } SlCredit;   // (s324 fixups: + the s323 worldlv members levels.h reads, as chests2's sora_chestabil_test.c)
static SlCredit g_cr;
static const SlCredit *sl_credit(const SoraTotkEnemy *e) { g_cr.actor = e->actor, g_cr.id = e->id; return &g_cr; }
static double sora_totk_world_s(void) { return 0; }
static int sora_totk_enemy_life(uint64_t a, uint32_t id, int32_t *life, int32_t *mx) { (void)a, (void)id, (void)life, (void)mx; return -1; }
static const char *g_cfg_ab = "1", *g_cfg_ab_file, *g_cfg_params;
static const char *sora_totk_cfg(const char *n) {
    return !strcmp(n, "TOTK_SORA_ABIL") ? g_cfg_ab : !strcmp(n, "TOTK_SORA_ABIL_FILE") ? g_cfg_ab_file
         : !strcmp(n, "TOTK_SORA_PARAMS_DIR") ? g_cfg_params : NULL;
}

#include "../driver/sora_totk_kh2data.h"
#define SL_SORA_STR ((int)TL_LV[0].str)
#include "../driver/sora_totk_levels.h"
#include "../driver/sora_totk_abil.h"

static int slurp(const char *p, char *b, size_t n) {
    FILE *f = fopen(p, "rb");
    if (!f) return -1;
    size_t k = fread(b, 1, n - 1, f);
    fclose(f);
    b[k] = 0;
    return (int)k;
}
static abm_t bit(int r) { return (abm_t)1 << r; }

// (s320 fixrev #6) the Drive's form levels (sora_totk_form.h fm_abil_form_lv)
static int g_vlv, g_wlv;
static int test_form_lv(int f) { return f == 0 ? g_vlv : f == 1 ? g_wlv : 0; }
static bool learned(int id) {
    for (int i = 0; i < ABT.n; i++)
        if (ABT.order[i] == id) return true;
    return false;
}

int main(int argc, char **argv) {
    const char *dir = argc > 1 ? argv[1] : ".";
    char fx[600], side[700], b[1400];
    snprintf(fx, sizeof fx, "%s/ab_fixture.json", dir);
    FILE *f = fopen(fx, "wb");
    if (!f) { printf("cannot write %s\n", fx); return 1; }
    // 51 made-up rows (ids 1000 + row, AP 1, row 50 AP 2); the sword column teaches row 0 at LV 1 and row 1 at LV 2,
    // the shield column row 2 at LV 1; story: rows 25 / 47 at LV 1, row 26 at LV 3
    fputs("{\"_meta\": {\"v\": 1},\n \"abilities\": [\n", f);
    for (int r = 0; r < 51; r++)
        fprintf(f, "  {\"row\": %d, \"key\": %d, \"id\": %d, \"name\": \"Made Up %d\", \"ap\": %d, \"kind\": %d, \"rec\": %d, \"ptya\": 0, "
                   "\"lvup\": [%d, %d, 0], \"story\": 0}%s\n", r, r < 25 ? 100 + 2 * r : 500 + 2 * (r - 25), 1000 + r, r, r == 50 ? 2 : 1,
                r >= 25 && r <= 46 ? 2 : 0, r, r == 0 ? 1 : r == 1 ? 2 : 0, r == 2 ? 1 : 0, r < 50 ? "," : "");
    fputs(" ],\n \"learn_story\": [[25, 1], [47, 1], [26, 3]],\n \"kb_abilities\": [\n", f);
    for (int i = 0; i < 8; i++) fprintf(f, "  {\"key\": %d, \"id\": %d, \"name\": \"Made Up Kb %d\"}%s\n", 610 + i, 2000 + i, i, i < 7 ? "," : "");
    fputs(" ]}\n", f);
    fclose(f);
    g_cfg_ab_file = fx;
    memset(&TL, 0, sizeof TL);
    TL.on = 1, TL.lv = 1, TL.read_at = -1;
    snprintf(TL.profile, sizeof TL.profile, "%s", dir);
    snprintf(side, sizeof side, "%s/sora_kh2/slot_05.json", dir);
    TL_LV[0].ap = 0, TL_LV[1].ap = 0, TL_LV[2].ap = 1;   // (made up: LV 3's row gives 1 AP)

    // no hook: the levels sidecar exactly as before
    CHECK(tl_file_write("slot_05") && slurp(side, b, sizeof b) > 0, "write without a hook");
    CHECK(!strcmp(b, "{\"v\":1,\"exp\":0,\"kills\":0,\"lv\":1,\"str\":0,\"slot\":\"slot_05\"}\n"), "no hook: the old bytes (%s)", b);

    // bad files: refused whole, abilities off
    static const char *const BAD[] = {
        "{\"_meta\": {\"v\": 2}, \"abilities\": [], \"learn_story\": [], \"kb_abilities\": []}",
        "{\"_meta\": {\"v\": 1}, \"abilities\": [{\"row\": 0, \"key\": 100, \"id\": 1, \"name\": \"a\", \"ap\": 1, \"kind\": 0, \"rec\": 0, "
        "\"ptya\": 0, \"lvup\": [0, 0, 0], \"story\": 0}], \"learn_story\": [], \"kb_abilities\": []}",
        "{\"_meta\": {\"v\": 1}, \"abilities\": [{\"row\": 0, \"key\": 102, \"id\": 1, \"name\": \"a\", \"ap\": 1, \"kind\": 0, \"rec\": 0, "
        "\"ptya\": 0, \"lvup\": [0, 0, 0], \"story\": 0}], \"learn_story\": [], \"kb_abilities\": []}",
    };
    for (int i = 0; i < (int)(sizeof BAD / sizeof BAD[0]); i++) {
        char why[200] = "";
        CHECK(!abt_parse(BAD[i], why, sizeof why) && g_ab_n == 0 && why[0], "bad file %d refused (%s)", i, why);
    }

    // ABIL on: abt_init adds the hook; LV 1 = rows 0 (sword LV 1), 25, 47 learned; AP 2: 0 + 25 on, 47 seen, off
    SetEnvironmentVariableA(ABT_ENV, NULL);
    // (s320 fixrev #17) KH2's sstm numbers from the params folder: a MADE-UP sstm.json
    char pd[600], sp[700];
    snprintf(pd, sizeof pd, "%s/params", dir), CreateDirectoryA(pd, NULL);
    snprintf(sp, sizeof sp, "%s/sstm.json", pd);
    f = fopen(sp, "wb");
    fputs("{\"_meta\": {\"v\": 1}, \"sstm\": {\"ComboDamageUp\": 7, \"ElementUp\": 33.0, \"Name\": \"x\"}}\n", f);
    fclose(f);
    g_cfg_params = pd, PJS.state = 0;
    abt_init();
    CHECK(abt_on() && g_tl_nx == 1 && g_ab_n == 51, "ABIL on, one sidecar hook, 51 rows");
    CHECK(ABT.combo_up == 7 && ABT.elem_up == 33, "sstm ComboDamageUp / ElementUp read (%d %d)", ABT.combo_up, ABT.elem_up);
    CHECK(pj_sstm("Name", 5, "test") == 5 && strstr(g_last, "sstm Name not read (not a number in sstm.json)"), "a non-number: the fallback, logged (%s)", g_last);
    CHECK(pj_sstm("Nope", 4, "test") == 4 && strstr(g_last, "uses Legend of Kairi's compiled 4"), "a missing key: the fallback, logged (%s)", g_last);
    abt_tick();
    CHECK(ABT.n == 3 && ABT.m_on == (bit(0) | bit(25)) && ABT.m_seen == (bit(0) | bit(25) | bit(47)) && abt_ap_max() == 2,
          "LV 1: learned + auto-equipped while AP fits (on %#llx)", (unsigned long long)ABT.m_on);
    // LV 3: + row 1 (sword LV 2) + row 26 (story LV 3); AP 2 + 1 + 2 = 5: rows 1 + 26 on (47 stays off: seen)
    TL.lv = 3;
    abt_tick();
    CHECK(ABT.n == 5 && abt_ap_max() == 5 && ABT.m_on == (bit(0) | bit(25) | bit(1) | bit(26)), "LV 3: rows 1 + 26 learned and on");
    CHECK(abt_menu_set(ABT.m_on & ~bit(25), 1025) == 1 && !ab_on(ABT.m_on, 1025), "the menu turns row 25 off");
    CHECK(tl_file_write("slot_05") && slurp(side, b, sizeof b) > 0, "save commit: sidecar written");
    char want[300];
    snprintf(want, sizeof want, "{\"v\":1,\"exp\":0,\"kills\":0,\"lv\":3,\"str\":0,\"slot\":\"slot_05\",\"ab_on\":%llu,\"ab_seen\":%llu}\n",
             (unsigned long long)(bit(0) | bit(1) | bit(26)), (unsigned long long)(bit(0) | bit(1) | bit(25) | bit(26) | bit(47)));
    CHECK(!strcmp(b, want), "the ability members after slot (%s)", b);
    // another process: nothing, then the game loads slot_05 (levels sets LV from EXP: the made-up table has none, so by hand)
    ABT.m_on = ABT.m_seen = 0;
    tl_load_slot("slot_05", "test load");
    TL.lv = 3;
    abt_tick();
    CHECK(ABT.m_on == (bit(0) | bit(1) | bit(26)) && ab_on(ABT.m_seen, 1025), "load: row 25 still off (seen), the rest back");
    // the Dream Weapon column: shield = row 2 at LV 1 instead of rows 0 / 1 (on-bits not learned drop)
    ABT.dream = 1, ABT.key = -1;
    abt_tick();
    CHECK(ab_on(ABT.m_on, 1002) && !ab_on(ABT.m_on, 1000) && !ab_on(ABT.m_on, 1001), "shield column: row 2 instead of rows 0 / 1");
    ABT.dream = 0, ABT.key = -1;
    // a slot with no sidecar: a new game's set
    tl_load_slot("slot_09", "test load");
    TL.lv = 1;   // (the made-up level table has no EXP: the load's level by hand)
    abt_tick();
    CHECK(ABT.m_seen == (bit(0) | bit(25) | bit(47)) && ABT.m_on == (bit(0) | bit(25)) && ABT.n == 3,
          "no sidecar: LV 1's set (the load's level)");
    // an old sidecar (levels only): levels read, a new game's set
    f = fopen(side, "wb");
    fputs("{\"v\":1,\"exp\":0,\"kills\":7,\"lv\":1,\"str\":0,\"slot\":\"slot_05\"}\n", f);
    fclose(f);
    tl_load_slot("slot_05", "test load");
    TL.lv = 1;
    abt_tick();
    CHECK(TL.kills == 7 && ABT.m_on == (bit(0) | bit(25)), "an older sidecar: levels read, a new game's set");
    // the Debug layer is never saved
    abt_set_all(1, "test");
    CHECK(abt_all() && ABT.n == 51 && ABT.m_on == ((bit(50) << 1) - 1), "All Abilities: every row on");
    CHECK(tl_file_write("slot_05") && slurp(side, b, sizeof b) > 0 && strstr(b, "\"ab_on\":33554433,") != NULL,
          "All Abilities: the sidecar keeps the real masks (%s)", b);
    abt_set_all(0, "test");
    CHECK(!abt_all() && ABT.m_on == (bit(0) | bit(25)), "off: the real ones back");

    // (s320 fixrev, review #6; LoK ab_order) Auto Valor / Auto Wisdom (rows 23 / 24) from form LV 2; a form level-up resyncs
    CHECK(!learned(1023) && !learned(1024), "no Drive (no form levels): no form autos");
    g_vlv = g_wlv = 1, g_abt_form_lv = test_form_lv;
    abt_tick();
    CHECK(!learned(1023) && !learned(1024), "Valor / Wisdom LV 1: none");
    g_vlv = 2;
    abt_tick();
    CHECK(learned(1023) && !learned(1024), "Valor LV 2: Auto Valor learned at the next tick (the key holds the form level)");
    g_wlv = 3;
    abt_tick();
    CHECK(learned(1023) && learned(1024) && ABT.order[ABT.n - 1] == 1024, "Wisdom LV 3: Auto Wisdom too, after Auto Valor (KH2 order)");
    g_abt_form_lv = NULL;
    abt_tick();
    CHECK(!learned(1023) && !learned(1024), "Drive gone: the autos not listed");
    // (fixrev #17) no params folder: LoK's compiled numbers, one line each
    PJS.state = 0, g_cfg_params = "Z:/no/such/params";
    CHECK(pj_sstm("ElementUp", 20, "test") == 20 && strstr(g_last, "sstm.json missing"), "no params: the fallback, logged (%s)", g_last);
    abt_unload();
    printf("abil_test: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail != 0;
}
