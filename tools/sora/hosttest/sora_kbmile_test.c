// Host test of tools/sora/driver/sora_totk_kbmile.h (s320 kbmile): Sora's Keyblades unlock at TotK milestones. A FAKE
// GameData (hash -> value, as the exe's sora_totk_gdt_u32 returns them) stands in for the game; the Keyblade rows are a
// FIXTURE of 28 MADE-UP names written at run time (no KH2 data). Checks: the game's hash (murmur3 seed 0) on names whose
// hash the game's GameDataList has, the user's mapping row by row, no repeat unlock / log, the shrine steps, the TEST AID,
// the wait for the sidecar, the owned mask in the sidecar, an exe without the reader = off.
// Build + run: sh tools/sora/hosttest/test_kbmile.sh [scratch dir]
#define TL_HOST_TEST 1
#define KBT_HOST_TEST 1
#define KBM_HOST_TEST 1
#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

static int g_fail, g_pass, g_unlock_logs;
#define CHECK(c, ...) do { if (c) g_pass++; else { g_fail++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static char g_last[1024];
static void LOG(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(g_last, sizeof g_last, fmt, ap);
    va_end(ap);
    if (strstr(g_last, " unlocked (")) g_unlock_logs++;
    if (getenv("KB_TEST_VERBOSE")) printf("  log: %s\n", g_last);
}

// ---- stubs (as sora_kb_test.c)
typedef struct { uint64_t actor; uint32_t id; int32_t state; float pos[3]; float dist; int32_t life, max_life; char name[48]; } SoraTotkEnemy;
typedef struct { uint64_t actor; uint32_t id; int32_t max_life; uint8_t kh_level; uint8_t tab, named, pct, flags; uint16_t exp; bool boss; } SlCredit;   // (s324 fixups: + the s323 worldlv members levels.h reads, as chests2's sora_chestabil_test.c)
static SlCredit g_cr;
static const SlCredit *sl_credit(const SoraTotkEnemy *e) { g_cr.actor = e->actor, g_cr.id = e->id; return &g_cr; }
static double sora_totk_world_s(void) { return 0; }
static int sora_totk_enemy_life(uint64_t a, uint32_t id, int32_t *life, int32_t *mx) { (void)a, (void)id, (void)life, (void)mx; return -1; }
static const char *g_cfg_kb = "1", *g_cfg_kb_file, *g_cfg_test, *g_cfg_mile, *g_cfg_lvup = "0", *g_cfg_buster;
static const char *sora_totk_cfg(const char *n) {
    return !strcmp(n, "TOTK_SORA_KB") ? g_cfg_kb : !strcmp(n, "TOTK_SORA_KB_FILE") ? g_cfg_kb_file
         : !strcmp(n, "TOTK_SORA_KB_MILE_TEST") ? g_cfg_test : !strcmp(n, "TOTK_SORA_KB_MILE") ? g_cfg_mile
         : !strcmp(n, "TOTK_SORA_LVUP_BIN") ? g_cfg_lvup : !strcmp(n, "TOTK_SORA_KBBUSTER") ? g_cfg_buster : NULL;
}

#include "../driver/sora_totk_kh2data.h"
#define SL_SORA_STR ((int)TL_LV[0].str)
#include "../driver/sora_totk_levels.h"
#define SL_KEY_STR 3
#define MG_KEY_MAG 1
#include "../driver/sora_totk_kb.h"
#include "../driver/sora_totk_kbmile.h"

// ---- the fake GameData: name hash -> (type, value)
#define GD_MAX 1024
static struct { uint32_t h; int type; uint32_t v; } g_gd[GD_MAX];
static int g_gdn, g_gd_reads;
static void gd_set(int type, const char *name, uint32_t v) {
    uint32_t h = km_mm3(name);
    for (int i = 0; i < g_gdn; i++)
        if (g_gd[i].h == h) { g_gd[i].type = type, g_gd[i].v = v; return; }
    if (g_gdn < GD_MAX) g_gd[g_gdn].h = h, g_gd[g_gdn].type = type, g_gd[g_gdn++].v = v;
}
static uint32_t fake_u32(int type, uint32_t h, uint32_t *v) {
    g_gd_reads++;
    for (int i = 0; i < g_gdn; i++)
        if (g_gd[i].h == h && g_gd[i].type == type) { *v = g_gd[i].v; return 1; }
    return 0;
}
static const char *const CHALLENGES[] = {"Step_MainChallenge", "Step_SageOfWind", "Step_SageOfFire", "Step_SageOfZora", "Step_SageOfGerudo",
                                         "Step_SageOfSoul", "Step_GetMasterSword", "Step_MemoryOfTheDragon", "Step_MinusYiga"};
// an early save (as tk_sky_1201 slot_05: every quest Ready, GetMasterSword NotReady, 33 shrines Hidden + 119 Appear, every Lightroot Close)
static void gd_early(void) {
    g_gdn = 0;
    char b[64];
    for (size_t i = 0; i < sizeof CHALLENGES / sizeof *CHALLENGES; i++) gd_set(SORA_GDT_ENUM, CHALLENGES[i], km_mm3(i == 6 ? "NotReady" : "Ready"));
    for (int i = 0; i < 152; i++) snprintf(b, sizeof b, "DungeonState.Dungeon%03d", i), gd_set(SORA_GDT_ENUM, b, km_mm3(i < 33 ? "Hidden" : "Appear"));
    for (int i = 0; i < 120; i++) snprintf(b, sizeof b, "ArrivalPointState.CheckPoint%03d", i + (i >= 60 ? 20 : 0)), gd_set(SORA_GDT_ENUM, b, km_mm3("Close"));
    gd_set(SORA_GDT_BOOL, "IsGet.Weapon_Sword_070", 0);
    gd_set(SORA_GDT_BOOL, "IsGameClear", 0);
}
static void shrines_clear(int n) {
    char b[64];
    for (int i = 0; i < 152; i++) snprintf(b, sizeof b, "DungeonState.Dungeon%03d", i), gd_set(SORA_GDT_ENUM, b, km_mm3(i < n ? "Clear" : "Appear"));
}
static void roots_open(int n) {
    char b[64];
    for (int i = 0; i < 120; i++)
        snprintf(b, sizeof b, "ArrivalPointState.CheckPoint%03d", i + (i >= 60 ? 20 : 0)), gd_set(SORA_GDT_ENUM, b, km_mm3(i < n ? "Open" : "Close"));
}
static uint32_t own(void) { return KBT.own; }
// (s320 fixrev #9) the exe's sora_hud_levelup
static TlLevelUp g_pan[8];
static int g_npan;
static void fake_panel(const TlLevelUp *u) { if (g_npan < 8) g_pan[g_npan] = *u; g_npan++; }
static int owned(int row) { return (int)(KBT.own >> row & 1); }

static void fresh(const char *test) {   // a new process: KB + milestones init, the sidecar read (no sidecar), the world
    memset(&KM, 0, sizeof KM);
    KM.every = 5, KM.step = 20, KM.next = -1, KM.first_t = -1, KM.test_shrines = KM.test_roots = -1;
    g_cfg_test = test;
    KBT.on = 0, KBT.own = 0, KBT.loads = 0, KBT.kept = false, KBT.all = 0;
    SetEnvironmentVariableA(KBT_ENV, NULL);
    kbt_init();
    KM.u32 = fake_u32;   // (the exe's sora_totk_gdt_u32; kbm_init leaves it as found)
    kbm_init();
    g_unlock_logs = 0;
}
static double g_t;
static void run(double secs) { for (double e = g_t + secs; g_t < e; g_t += 0.5) kbm_tick(g_t, 0); }

int main(int argc, char **argv) {
    const char *dir = argc > 1 ? argv[1] : ".";
    char fx[600], side[700], b[1400];
    // hashes the game's GameDataList has (recon/s320/S320_HELPER_KBMILE.md), and the GameData value hashes
    CHECK(km_mm3("IsGet.Obj_UltraHand") == 0x8816dc32u, "mm3 IsGet.Obj_UltraHand %08x", km_mm3("IsGet.Obj_UltraHand"));
    CHECK(km_mm3("Step_MainChallenge") == 0x3ee80d28u, "mm3 Step_MainChallenge");
    CHECK(km_mm3("DungeonState.Dungeon000") == 0x3eb899d5u, "mm3 DungeonState.Dungeon000");
    CHECK(km_mm3("ArrivalPointState.CheckPoint000") == 0x7983cce0u, "mm3 ArrivalPointState.CheckPoint000");
    CHECK(km_mm3("IsGameClear") == 0xb4962feeu && km_mm3("Clear") == 0x62965740u && km_mm3("Open") == 0x1818ec02u && km_mm3("") == 0,
          "mm3 IsGameClear / Clear / Open / empty");

    // the fixture: 28 made-up rows
    snprintf(fx, sizeof fx, "%s/kb_fixture28.json", dir);
    FILE *f = fopen(fx, "wb");
    if (!f) { printf("cannot write %s\n", fx); return 1; }
    fputs("{\"_meta\": {\"v\": 1}, \"keyblades\": [\n", f);
    for (int i = 0; i < 28; i++)
        fprintf(f, "  {\"alt\": %d, \"id\": %d, \"name\": \"Made Up %02d\", \"str\": %d, \"mag\": 1, \"ability\": 0, \"kh2\": true, \"reach\": [[1, 0, 40]]}%s\n",
                i + 1, 300 + i, i, 2 + i % 5, i < 27 ? "," : "");
    fputs(" ]}\n", f);
    fclose(f);
    g_cfg_kb_file = fx;
    memset(&TL, 0, sizeof TL);
    TL.on = 1, TL.lv = 1, TL.read_at = -1;
    snprintf(TL.profile, sizeof TL.profile, "%s", dir);
    snprintf(side, sizeof side, "%s/sora_kh2/slot_05.json", dir);
    snprintf(b, sizeof b, "%s/sora_kh2", dir), CreateDirectoryA(b, NULL);

    // 1. the early save: nothing reached
    gd_early();
    fresh(NULL);
    CHECK(KM.on && KM.n_rest == 11, "milestones on, 11 rest rows (%d)", KM.n_rest);
    CHECK(KM.rest[0] == 4 && KM.rest[1] == 6 && KM.rest[2] == 9 && KM.rest[3] == 10 && KM.rest[4] == 13 && KM.rest[10] == 19,
          "the rest = rows 4 6 9 10 13..19 in order");
    g_t = 0, g_gd_reads = 0;
    run(10);
    CHECK(KM.checks == 0 && g_gd_reads == 0, "levels on: no check before the sidecar read (%u checks)", KM.checks);
    tl_load_slot("slot_09", "test load");   // (no sidecar file: the start set; KBT.loads 1)
    run(1.5);
    CHECK(KM.checks == 1 && KM.n_shrine == 152 && KM.n_root == 120, "first check 1 s after the read: 152 + 120 found (%u, %d, %d)", KM.checks,
          KM.n_shrine, KM.n_root);
    CHECK(own() == 0 && g_unlock_logs == 0, "early save: nothing unlocked (own 0x%x)", own());
    CHECK(strstr(g_last, "Hidden 33 Appear 119") != NULL && strstr(g_last, "MainChallenge Ready") != NULL, "the check line: %s", g_last);
    run(5);
    CHECK(KM.checks == 2, "every 5 s (%u)", KM.checks);

    // 2. left the Great Sky Island -> Oathkeeper + Oblivion (rows 2 + 3), once
    gd_set(SORA_GDT_ENUM, "Step_MainChallenge", km_mm3("LookingForZelda"));
    run(5);
    CHECK(owned(2) && owned(3) && g_unlock_logs == 2, "LookingForZelda: rows 2 + 3 (own 0x%x, %d logs)", own(), g_unlock_logs);
    CHECK(strstr(g_last, "2 unlocked now") != NULL, "one check line: %s", g_last);
    run(15);
    CHECK(g_unlock_logs == 2, "no repeat unlock lines (%d)", g_unlock_logs);
    // the owned mask goes into the sidecar at the next save commit
    CHECK(tl_file_write("slot_05") && (f = fopen(side, "rb")) != NULL, "sidecar written");
    if (f) { size_t k = fread(b, 1, sizeof b - 1, f); b[k] = 0; fclose(f); }
    CHECK(strstr(b, "\"kb_owned\":12") != NULL, "sidecar kb_owned 12 (%s)", b);

    // 3. the bosses, one row each; GetBack (before the boss) = nothing
    gd_set(SORA_GDT_ENUM, "Step_SageOfWind", km_mm3("BossBattle"));
    run(5);
    CHECK(!owned(5), "Wind BossBattle: not yet");
    gd_set(SORA_GDT_ENUM, "Step_SageOfWind", km_mm3("TouchSecretStone"));
    gd_set(SORA_GDT_ENUM, "Step_SageOfFire", km_mm3("Complete"));
    gd_set(SORA_GDT_ENUM, "Step_SageOfZora", km_mm3("Finish"));
    gd_set(SORA_GDT_ENUM, "Step_SageOfGerudo", km_mm3("DungeonBossDead"));
    gd_set(SORA_GDT_ENUM, "Step_SageOfSoul", km_mm3("Dungeon_DefeatedBoss"));
    run(5);
    CHECK(owned(5) && owned(7) && owned(8) && owned(11) && owned(12), "4 bosses + Spirit: rows 5 7 8 11 12 (own 0x%x)", own());
    // Master Sword by its IsGet Bool alone; Geoglyphs; first Lightroot; Kohga
    gd_set(SORA_GDT_BOOL, "IsGet.Weapon_Sword_070", 1);
    gd_set(SORA_GDT_ENUM, "Step_MemoryOfTheDragon", km_mm3("Step2"));
    roots_open(1);
    run(5);
    CHECK(owned(24) && !owned(26) && owned(25) && !owned(20), "Master Sword row 24, Depths row 25; Dragon Step2 not yet (own 0x%x)", own());
    gd_set(SORA_GDT_ENUM, "Step_MemoryOfTheDragon", km_mm3("Complete"));
    gd_set(SORA_GDT_ENUM, "Step_MinusYiga", km_mm3("Complete"));
    run(5);
    CHECK(owned(26) && owned(23), "Geoglyphs row 26, Kohga row 23");
    // shrines: 45 Clear = 2 steps of 20 = rows 4 + 6; 152 = every rest row + Ultima (21); every Lightroot = Fenrir (20)
    shrines_clear(45);
    run(5);
    CHECK(owned(4) && owned(6) && !owned(9), "45 shrines: rows 4 + 6 (own 0x%x)", own());
    shrines_clear(152);
    roots_open(120);
    run(5);
    CHECK(owned(9) && owned(10) && owned(13) && owned(14) && owned(15) && !owned(16) && owned(21) && owned(20),
          "152 shrines: 7 rest rows (20..140) + Ultima; 120 Lightroots: Fenrir (own 0x%x)", own());
    // Ganondorf by IsGameClear
    gd_set(SORA_GDT_BOOL, "IsGameClear", 1);
    run(5);
    CHECK(owned(27) && owned(22), "Ganondorf: rows 27 + 22");
    CHECK(!owned(16) && !owned(17) && !owned(18) && !owned(19), "rows 16-19: no milestone with steps of 20 (152 / 20 = 7)");
    // (user s320) the shipped step is 13: all 11 rest rows by 143 shrines, so rows 16-19 come too
    KM.step = 13;
    run(5);
    CHECK(owned(16) && owned(17) && owned(18) && owned(19), "step 13 (default): rows 16-19 by 152 shrines (own 0x%x)", own());
    KM.step = 20;

    // 4. a load of the early slot: the sidecar's set (none) + the flags agree: nothing again
    gd_early();
    tl_load_slot("slot_09", "test load");
    g_unlock_logs = 0;
    run(6);
    CHECK(own() == 0 && g_unlock_logs == 0, "load of an early slot: start set, nothing unlocked (own 0x%x)", own());

    // 5. TEST AID: one flag pretended reached
    gd_early();
    fresh("Step_SageOfWind");
    g_t = 100;
    tl_load_slot("slot_09", "test load");
    run(2);
    CHECK(owned(5) && g_unlock_logs == 1, "TEST Step_SageOfWind: row 5 only (own 0x%x)", own());
    fresh("shrines=40");
    tl_load_slot("slot_09", "test load");
    run(2);
    CHECK(owned(4) && owned(6) && !owned(9), "TEST shrines=40: rows 4 + 6 (own 0x%x)", own());
    fresh("IsGameClear");
    tl_load_slot("slot_09", "test load");
    run(2);
    CHECK(owned(27) && owned(22) && !owned(2), "TEST IsGameClear: Ganondorf's rows, not the island's (own 0x%x)", own());

    // 6. off: KB off, TOTK_SORA_KB_MILE=0, an exe without the reader
    fresh(NULL);
    g_cfg_mile = "0";
    kbm_init();
    CHECK(!KM.on, "TOTK_SORA_KB_MILE=0: off");
    g_cfg_mile = NULL;
    KM.u32 = NULL;
    kbm_init();
    CHECK(!KM.on && strstr(g_last, "lacks sora_totk_gdt_u32") != NULL, "no exe reader: off (%s)", g_last);
    g_cfg_kb = "0";
    fresh(NULL);
    gd_set(SORA_GDT_ENUM, "Step_MainChallenge", km_mm3("Complete"));
    g_gd_reads = 0;
    run(30);
    CHECK(!kbt_on() && g_gd_reads == 0 && own() == 0, "KB off: no read, nothing");

    // 7. (s320 fixrev, review #9; LoK ul_kb_panel) the Keyblade's "obtained" panel: KH2's level-up panel with its item line
    {
        char lp[700];
        snprintf(lp, sizeof lp, "%s/lvup_fixture.bin", dir);
        FILE *lf = fopen(lp, "wb");
        uint32_t h[8] = {0, 1, 1, 2, 64, 64, 3, 1};
        memcpy(h, "SKLV", 4);
        fwrite(h, 4, 8, lf);
        uint8_t z[16 + 2 * 20];
        memset(z, 0, sizeof z), fwrite(z, 1, sizeof z, lf);   // (1 group, 2 frames: skipped)
        uint32_t keys[3] = {0x101, 0x10000u + 327, 0x10000u + 322};
        for (int i = 0; i < 3; i++) {
            uint8_t rec[24];
            memset(rec, 0, sizeof rec), memcpy(rec + 20, &keys[i], 4), fwrite(rec, 1, 24, lf);
        }
        fclose(lf);
        g_cfg_kb = "1", g_cfg_lvup = lp;
        fresh(NULL);
        TL.lv = 7, g_npan = 0, g_kbm_panel_fn = fake_panel;
        kbm_panel(27);
        CHECK(g_npan == 1 && g_pan[0].level == 7 && g_pan[0].n_lines == 1 && g_pan[0].line[0] == 0x10000u + 327 && g_pan[0].name == 0,
              "row 27 (item 327): one panel, LV 7, its item line, Sora (n %d)", g_npan);
        kbm_panel(5);
        CHECK(g_npan == 1 && strstr(g_last, "no label for item 305"), "no label in lvup.bin: the log line only (%s)", g_last);
        g_cfg_lvup = "0";
        kbm_panel(27);
        CHECK(g_npan == 1, "TOTK_SORA_LVUP_BIN=0: no panel");
        g_cfg_lvup = lp;
        g_kbm_panel_fn = NULL;
        kbm_panel(27);
        CHECK(g_npan == 1 && strstr(g_last, "sora_hud_levelup not in this exe"), "an older exe: log only (%s)", g_last);
        // a milestone's unlocks: a panel each (IsGameClear: rows 22 + 27)
        fresh("IsGameClear");
        g_kbm_panel_fn = fake_panel, g_npan = 0;
        tl_load_slot("slot_09", "test load");
        run(2);
        CHECK(owned(27) && owned(22) && g_npan == 2 && g_kbm_panels >= 2, "the milestone's two Keyblades: two panels (%d)", g_npan);
        g_kbm_panel_fn = NULL, g_cfg_lvup = "0";
    }

    // 8. (s324 bustertears, LoK s324 buster) a bake with the Buster Sword as row 28 (alt 29, id 0x7e05): key off = the 28 rows of
    // before (no unlock at any shrine count, the same 11 rest rows); key on = row 28 unlocks at 40 shrines Clear, not 39
    {
        char fx29[600];
        snprintf(fx29, sizeof fx29, "%s/kb_fixture29.json", dir);
        FILE *g = fopen(fx29, "wb");
        if (!g) { printf("cannot write %s\n", fx29); return 1; }
        fputs("{\"_meta\": {\"v\": 1}, \"keyblades\": [\n", g);
        for (int i = 0; i < 28; i++)
            fprintf(g, "  {\"alt\": %d, \"id\": %d, \"name\": \"Made Up %02d\", \"str\": %d, \"mag\": 1, \"ability\": 0, \"kh2\": true, \"reach\": [[1, 0, 40]]},\n",
                    i + 1, 300 + i, i, 2 + i % 5);
        fputs("  {\"alt\": 29, \"id\": 32261, \"name\": \"Made Up Cut\", \"str\": 6, \"mag\": 0, \"ability\": 0, \"kh2\": false, \"reach\": [[1, 0, 40]], \"tip\": 196}\n ]}\n", g);
        fclose(g);
        g_cfg_kb = "1", g_cfg_kb_file = fx29, g_cfg_buster = "0";  /* (s328: kbbuster default ON: the off case sets 0) */
        gd_early();
        shrines_clear(152);
        fresh(NULL);
        g_t = 300;
        tl_load_slot("slot_09", "test load");
        run(2);
        CHECK(g_kb_n == 28 && KBT.buster_cut && KM.n_rest == 11 && !owned(28) && (own() >> 28) == 0 && kb_index(0x7e05) < 0,
              "kbbuster 0: 28 rows, 11 rest rows, no row 28 at 152 shrines (n %d own 0x%x)", g_kb_n, own());
        CHECK(own() == 0x20e650u, "kbbuster off: the other shrine unlocks as before (step 20: rows 4 6 9 10 13 14 15 + every shrine 21; own 0x%x)", own());
        g_cfg_buster = "1";
        gd_early();
        shrines_clear(39);
        fresh(NULL);
        g_t = 400;
        tl_load_slot("slot_09", "test load");
        run(2);
        CHECK(g_kb_n == 29 && !KBT.buster_cut && KM.n_rest == 11 && KM.rest[10] == 19 && !owned(28) && kb_index(0x7e05) == 28,
              "kbbuster 1: 29 rows, the same 11 rest rows, 39 shrines: no Buster (n %d rest %d own 0x%x)", g_kb_n, KM.n_rest, own());
        shrines_clear(40);
        g_unlock_logs = 0;
        run(6);
        CHECK(owned(28) && g_unlock_logs >= 1, "kbbuster 1: 40 shrines Clear -> row 28 (own 0x%x)", own());
        CHECK(kbt_set_v(KB_MAIN, 0x7e05, "test") == 1 && kbt_key_str() == 6 && kbt_tip_cm(0x7e05) == 196, "kbbuster 1: equip it (Str %d)", kbt_key_str());
        fresh("shrines=40");
        tl_load_slot("slot_09", "test load");
        run(2);
        CHECK(owned(28), "kbbuster 1: TEST shrines=40 unlocks it too (own 0x%x)", own());
        g_cfg_buster = NULL;
    }

    printf("sora_kbmile_test: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail != 0;
}
