// Host test of tools/sora/driver/sora_totk_worldlv.h (s323 worldlv: LoK's world level from TotK's story + the installer's TotK
// enemy table), no game. Parts:
//  1. the GameData hashes (murmur3 seed 0) of the flags read, and LoK's world level formula;
//  2. the "TKEN 1" table parser + lookup and the KH2 enmp parser, on MADE-UP text (no game data, no KH2 numbers);
//  3. the credit (LoK sl_credit): a table row, a boss row (its own level unless mode 2), an unknown name, an unknown animal;
//     the attacker level for sora_totk_def.h; the EXP;
//  4. the world-level sweep (24 flags a call, every 5 s, a failed paraglider read keeps the level) with a made-up GameData;
//  5. the glue: today's sora_totk_hits.h (#embed) calls the table hook and keeps LoK's boss rule in sl_dmg_lv;
//  6. (when the files are there) the REAL tables: the installer's totk_enemies.txt (arg 1) + the dev KH2 bake through wv_init,
//     compared with LoK's own SL_ENEMY (pct, flags) and SL_BOSS_HP (HP %, cap, min) read from SORA_BOTW_SRC's sora_levels.h.
// Build + run: sh tools/sora/driver/worldlv_test.sh [out dir] [totk_enemies.txt]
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
#define WV_HOST_TEST 1

static int fails, runs;
#define CHECK(c) do { runs++; if (!(c)) { fails++; printf("  FAIL %s:%d %s\n", __FILE__, __LINE__, #c); } } while (0)

static char g_log[1 << 16];
static size_t g_logn;
static void lg(const char *fmt, ...) {
    va_list a;
    va_start(a, fmt);
    size_t room = sizeof g_log - g_logn;
    int n = vsnprintf(g_log + g_logn, room, fmt, a);
    va_end(a);
    if (n > 0) g_logn += (size_t)n < room ? (size_t)n : room - 1;
    if (g_logn < sizeof g_log - 1) g_log[g_logn++] = '\n', g_log[g_logn] = 0;
}
#define LOG(...) lg(__VA_ARGS__)
static const char *g_cfg[16][2];
static const char *sora_totk_cfg(const char *n) {
    for (int i = 0; i < 16 && g_cfg[i][0]; i++)
        if (!strcmp(g_cfg[i][0], n)) return g_cfg[i][1];
    return NULL;
}
static void cfg_set(int i, const char *n, const char *v) { g_cfg[i][0] = n, g_cfg[i][1] = v, g_cfg[i + 1][0] = NULL; }
typedef struct { uint64_t actor; uint32_t id; int32_t state; float pos[3]; float dist; int32_t life, max_life; char name[48]; } SoraTotkEnemy;

#include "sora_totk_kh2data.h"
// ---- = sora_totk_hits.h's credit list (the parts worldlv uses; part 5 checks today's file has the same rule lines)
typedef struct {
    uint64_t actor;
    uint32_t id;
    int32_t max_life;
    uint8_t kh_level;
    uint16_t hp_pct, cap, mind;
    bool used;
    char name[48];
    uint8_t tab, named, pct, flags;
    uint16_t exp;
    bool boss;
} SlCredit;
static int g_worldlv = 1, g_worldlv_all;
static void (*g_sl_tab)(SlCredit *c);
static int (*g_sl_enemy_lv)(const SoraTotkEnemy *e);
static int sl_life_level(int32_t life) { return slc_life_level(life); }
static int sl_dmg_lv(const SlCredit *c) {
    int lv = g_worldlv > 0 && (g_worldlv_all || !c->boss) ? g_worldlv : c->kh_level;
    return lv < 1 ? 1 : lv > 99 ? 99 : lv;
}
static int sl_kh_hp_of(const SlCredit *c) {
    int hp = (c->hp_pct * SL_LVPM[sl_dmg_lv(c) - 1].hp_mul + 99) / 100;
    return hp < 1 ? 1 : hp;
}
static SlCredit credit(const char *name, uint32_t id, int32_t max_life) {   // (= sl_credit's new-entry half)
    SlCredit c;
    memset(&c, 0, sizeof c);
    c.used = true, c.id = id, c.max_life = max_life;
    snprintf(c.name, sizeof c.name, "%s", name);
    c.kh_level = (uint8_t)sl_life_level(c.max_life), c.hp_pct = 100;
    c.cap = 10000, c.mind = (uint16_t)((50000 + c.hp_pct / 2) / c.hp_pct);
    if (g_sl_tab) g_sl_tab(&c);
    return c;
}
#include "sora_totk_worldlv.h"

static const char g_hits[] = {
#embed "sora_totk_hits.h"
    , 0};

// ---- a made-up GameData (part 4)
static uint32_t g_gd_glider, g_gd_vow[4];
static int g_gd_clear_n, g_gd_calls, g_gd_glider_fail;
static int gd_u32(int type, uint32_t h, uint32_t *v) {
    g_gd_calls++;
    if (h == wv_mm3("IsGet.Parasail")) { if (g_gd_glider_fail) return 0; *v = g_gd_glider; return 1; }
    for (int i = 0; i < 4; i++)
        if (h == wv_mm3(WV_VOW[i])) { *v = g_gd_vow[i]; return 1; }
    for (int i = 0; i < WV_SHRINES; i++)
        if (h == WV.h_shrine[i]) { *v = i < g_gd_clear_n ? wv_mm3("Clear") : wv_mm3("Open"); return type == 2; }
    return 0;
}

static const char TAB[] =
    "# TKEN 1: test (made up)\n"
    "# E actor life danger class kh_level pct exp_pct flags enmp kh2 src name\n"
    "E\tAnimal_Deer_T\t8\t0\t-\t16\t100\t0\t2\t-1\t-\tlok\tTest Deer\n"
    "E\tAnimal_Wolf_T\t16\t1\t-\t21\t50\t50\t6\t-1\t-\tlok\tTest Wolf\n"
    "E\tEnemy_Test_Big\t800\t-1\tMiniBoss\t49\t200\t200\t0\t7\tTest Boss Row\tlife-guess\t-\n"
    "E\tEnemy_Test_King\t2500\t50\tBoss\t64\t0\t0\t1\t7\tTest Boss Row\tlok-row\tTest King\n"
    "E\tEnemy_Test_Robot\t15\t6\tNormalEnemy\t8\t100\t100\t0\t-1\t-\tlok\tTest Robot\n"
    "E\tEnemy_Test_Small\t13\t6\tNormalEnemy\t8\t50\t100\t0\t-1\t-\tlok\t-\n"
    "E\tEnemy_Test_A_Very_Long_Name_For_A_Dungeon_Boss_Battle_X\t40\t20\tNormalEnemy\t26\t150\t150\t0\t-1\t-\ttk-guess\t-\n"
    "E\tEnemy_Bad_Level\t15\t6\tNormalEnemy\t0\t100\t100\t0\t-1\t-\tlok\t-\n"
    "E\tEnemy_Bad_Short\t15\t6\n"
    "X\tnot a row\n";
static const char ENMP[] = "{\"lvpm\": [], \"enmp\": [{\"id\": 0, \"hp\": 50, \"max_dmg\": 9000, \"min_dmg\": 900, \"exp\": 1},"
                           " {\"id\": 7, \"hp\": 1234, \"max_dmg\": 321, \"min_dmg\": 45, \"weak\": {\"phys\": 100}}]}";

static void part1(void) {
    CHECK(wv_mm3("IsGet.Parasail") == 0x3ab92852u);   // (TOTK_HOOKS_MAP s8, sora_totk_kbmile.h)
    CHECK(wv_mm3("IsGet.Obj_SageSoul_Rito") == 0x3d8e285bu && wv_mm3("IsGet.Obj_SageSoul_Goron") == 0x0695f2c9u);
    CHECK(wv_mm3("IsGet.Obj_SageSoul_Zora") == 0xe39184a3u && wv_mm3("IsGet.Obj_SageSoul_Gerudo") == 0x9a01509du);
    CHECK(wv_mm3("") == 0 && wv_mm3("a") != wv_mm3("b"));
    CHECK(wv_level_of(0, 4, 152) == 1);           // (no paraglider: KH2's prologue)
    CHECK(wv_level_of(1, 0, 0) == 7 && wv_level_of(1, 0, 9) == 7 && wv_level_of(1, 0, 10) == 8);
    CHECK(wv_level_of(1, 2, 35) == 24 && wv_level_of(1, 4, 140) == 49 && wv_level_of(1, 4, 152) == 49);   // (at most 49, LoK)
}

static void part2(void) {
    CHECK(wv_parse("hello") == -1 && wv_parse(NULL) == -1);
    CHECK(wv_parse(TAB) == 7);   // (2 bad rows + 1 not a row)
    const WvRow *r = wv_find("Enemy_Test_Robot");
    CHECK(r && r->life == 15 && r->danger == 6 && r->kh == 8 && r->pct == 100 && r->exp_pct == 100 && r->flags == 0 && r->enmp == -1);
    r = wv_find("Enemy_Test_King");
    CHECK(r && r->kh == 64 && r->pct == 0 && r->exp_pct == 0 && r->flags == 1 && r->enmp == 7);
    r = wv_find("Animal_Wolf_T");
    CHECK(r && r->flags == 6 && r->danger == 1);
    CHECK(!wv_find("Enemy_Bad_Level") && !wv_find("Enemy_Bad_Short") && !wv_find("Enemy_Nope") && !wv_find(""));
    // (a name over 47 characters: matched by the game's cut name)
    CHECK(wv_find("Enemy_Test_A_Very_Long_Name_For_A_Dungeon_Boss_") && strlen("Enemy_Test_A_Very_Long_Name_For_A_Dungeon_Boss_") == 47);
    for (int i = 1; i < WV.n; i++) CHECK(strcmp(WV.rows[i - 1].name, WV.rows[i].name) < 0);
    char why[160] = "";
    CHECK(wv_enmp_parse(ENMP, why, sizeof why) == 2 && WV.ne == 2);
    const WvEnmp *b = wv_enmp(7);
    CHECK(b && b->hp == 1234 && b->cap == 321 && b->mind == 45 && !wv_enmp(8));
    CHECK(wv_enmp_parse("{\"lvpm\": []}", why, sizeof why) == -1 && strstr(why, "enmp"));
    CHECK(wv_enmp_parse("{\"enmp\": [{\"id\": 1}]}", why, sizeof why) == -1 && strstr(why, "row 0"));
    CHECK(wv_enmp_parse(ENMP, why, sizeof why) == 2);
}

static void part3(void) {
    for (int i = 0; i < 99; i++) SL_LVPM[i] = (SlLvpm){(uint16_t)(20 + 3 * i), (uint16_t)(2 + 2 * i)};   // (made up)
    WV.tab = 1, g_sl_tab = wv_credit, g_sl_enemy_lv = wv_enemy_lv;
    g_worldlv = 1, g_worldlv_all = 0;
    SlCredit c = credit("Enemy_Test_Robot", 5, 15);
    CHECK(c.tab && c.named && c.kh_level == 8 && c.pct == 100 && c.hp_pct == 100 && !c.boss && c.flags == 0);
    CHECK(c.cap == 10000 && c.mind == 500 && c.exp == SL_LVPM[7].exp && sl_dmg_lv(&c) == 1 && sl_kh_hp_of(&c) == 20);
    CHECK(strstr(g_log, "Enemy_Test_Robot id 5: TotK enemy table: KH LV8 (DangerLevel 6), pct 100") != NULL);
    c = credit("Enemy_Test_Small", 6, 13);   // (LoK's s110 kind: HP% 50, EXP of pct 100)
    CHECK(c.pct == 50 && c.hp_pct == 50 && c.exp == SL_LVPM[7].exp && c.cap == 10000 && c.mind == 1000 && sl_kh_hp_of(&c) == 10);
    c = credit("Enemy_Test_King", 7, 9999);   // (a boss row: its enmp numbers, its own level, no EXP; a bigger seen life stays)
    CHECK(c.boss && c.hp_pct == 1234 && c.cap == 321 && c.mind == 45 && c.flags == 1 && c.exp == 0 && c.max_life == 9999);
    CHECK(sl_dmg_lv(&c) == 64 && sl_kh_hp_of(&c) == (1234 * SL_LVPM[63].hp_mul + 99) / 100);
    CHECK(strstr(g_log, "bosshp: Enemy_Test_King = KH2 enmp 7") != NULL);
    g_worldlv_all = 1;   // (LoK worldlv 2: bosses at the world level too)
    CHECK(sl_dmg_lv(&c) == 1);
    g_worldlv_all = 0;
    c = credit("Enemy_Test_Big", 8, 100);   // (a big one: its table life wins over a smaller seen one)
    CHECK(c.boss && c.max_life == 800 && c.exp == SL_LVPM[48].exp * 2 && c.pct == 200);
    c = credit("Enemy_Not_In_Table", 9, 15);   // (unknown: the life rule, pct 100, lvpm EXP)
    CHECK(c.tab && !c.named && c.kh_level == sl_life_level(15) && c.pct == 100 && c.hp_pct == 100 && c.flags == 0 && !c.boss);
    CHECK(c.exp == SL_LVPM[c.kh_level - 1].exp && strstr(g_log, "Enemy_Not_In_Table id 9 not in the TotK enemy table") != NULL);
    c = credit("Animal_Unknown", 10, 8);   // (an unknown animal: no EXP)
    CHECK(c.flags == 2 && c.exp == 0 && c.pct == 100);
    c = credit("Animal_Wolf_T", 11, 16);   // (hostile: pct 50, EXP at 50 %)
    CHECK(c.flags == 6 && c.pct == 50 && c.exp == SL_LVPM[20].exp / 2 && c.hp_pct == 50);
    SL_LVPM[0].exp = 1;
    WvRow *w = (WvRow *)wv_find("Enemy_Test_Small");
    uint8_t kh = w->kh;
    w->kh = 1, w->exp_pct = 50;   // (at least 1 EXP)
    c = credit("Enemy_Test_Small", 12, 13);
    CHECK(c.exp == 1);
    w->kh = kh, w->exp_pct = 100;
    // the attacker level (sora_totk_def.h): world level for normal enemies, a boss row's own, the table's / by life without one
    SoraTotkEnemy e = {.life = 15, .max_life = 15};
    snprintf(e.name, sizeof e.name, "Enemy_Test_Robot");
    CHECK(wv_enemy_lv(&e) == 1);
    snprintf(e.name, sizeof e.name, "Enemy_Test_King");
    CHECK(wv_enemy_lv(&e) == 64);
    g_worldlv = 0;   // (worldlv 0: every enemy its own level)
    snprintf(e.name, sizeof e.name, "Enemy_Test_Robot");
    CHECK(wv_enemy_lv(&e) == 8);
    snprintf(e.name, sizeof e.name, "Enemy_Nope");
    CHECK(wv_enemy_lv(&e) == sl_life_level(15));
    g_worldlv = 1;
}

static void part4(void) {
    WV.story = 1, WV.fix = 0, WV.mode = 1, WV.have = false, WV.sweep_i = WV.sweep_n = 0, WV.lv = 1, WV.next = 0;
    WV.u32 = gd_u32, WV.h_glider = wv_mm3("IsGet.Parasail"), WV.h_clear = wv_mm3("Clear");
    for (int i = 0; i < 4; i++) WV.h_vow[i] = wv_mm3(WV_VOW[i]);
    char b[48];
    for (int i = 0; i < WV_SHRINES; i++) snprintf(b, sizeof b, "DungeonState.Dungeon%03d", i), WV.h_shrine[i] = wv_mm3(b);
    g_worldlv = 1, g_gd_glider = 0, g_gd_clear_n = 0;
    g_logn = 0, g_log[0] = 0;
    // 152 shrine flags at 24 a call: 7 calls, the level on the 7th
    for (int k = 0; k < 6; k++) { wv_tick(true, 1.0 + k * 0.05); CHECK(!WV.have); }
    wv_tick(true, 1.3);
    CHECK(WV.have && WV.lv == 1 && g_worldlv == 1 && strstr(g_log, "world level 1 (paraglider 0, sage vows 0, shrines 0)"));
    // the next read after 5 s of world time
    g_gd_glider = 1, g_gd_vow[0] = g_gd_vow[2] = 1, g_gd_clear_n = 35;
    g_gd_calls = 0;
    wv_tick(true, 3.0);
    CHECK(g_gd_calls == 0 && g_worldlv == 1);
    for (int k = 0; k < 7; k++) wv_tick(true, 6.4 + k * 0.05);
    CHECK(WV.lv == 24 && g_worldlv == 24 && WV.vows == 2 && WV.shrines == 35 && strstr(g_log, "world level 24 (paraglider 1, sage vows 2, shrines 35)"));
    // a failed paraglider read (title / a load): the level stays, the sweep starts over
    g_gd_glider_fail = 1;
    for (int k = 0; k < 7; k++) wv_tick(true, 12.0 + k * 0.05);
    CHECK(WV.lv == 24 && g_worldlv == 24 && WV.sweep_i == 0);
    g_gd_glider_fail = 0;
    // a load sets the clock back: read at once (no 5 s wait)
    for (int k = 0; k < 7; k++) wv_tick(true, 0.5 + k * 0.05);
    CHECK(WV.next > 5.0 && WV.next < 6.0);
    // out of the world: the half sweep is dropped
    wv_tick(true, 20.0); CHECK(WV.sweep_i == 24);
    wv_tick(false, 20.1); CHECK(WV.sweep_i == 0);
    // all 152 + 4 vows: 7 + 28 + 15 = 50 -> 49
    g_gd_vow[1] = g_gd_vow[3] = 1, g_gd_clear_n = 152;
    for (int k = 0; k < 7; k++) wv_tick(true, 30.0 + k * 0.05);
    CHECK(WV.lv == 49 && g_worldlv == 49);
    // a fixed level / mode 0: no reads
    WV.fix = 12, g_gd_calls = 0;
    for (int k = 0; k < 9; k++) wv_tick(true, 40.0 + k);
    CHECK(g_gd_calls == 0);
    WV.fix = 0, WV.mode = 0;
    for (int k = 0; k < 9; k++) wv_tick(true, 50.0 + k);
    CHECK(g_gd_calls == 0);
    WV.mode = 1, WV.story = 0, g_worldlv = 1;
}

static void part5(void) {
    CHECK(strstr(g_hits, "    if (g_sl_tab) { g_sl_tab(c); return c; }") != NULL);
    CHECK(strstr(g_hits, "    int lv = g_worldlv > 0 && (g_worldlv_all || !c->boss) ? g_worldlv : c->kh_level;") != NULL);
    CHECK(strstr(g_hits, "    int hp = (c->hp_pct * SL_LVPM[sl_dmg_lv(c) - 1].hp_mul + 99) / 100;") != NULL);
    CHECK(strstr(g_hits, "g_on_kill(c->tab ? c->pct : c->hp_pct, c->tab ? c->flags : 0);") != NULL);
    CHECK(strstr(g_hits, "uint8_t tab, named, pct, flags;\n    uint16_t exp;\n    bool boss;\n} SlCredit;") != NULL);
}

// part 6: wv_init on the real files, then LoK's own rows (read from its source) against them
static void part6(const char *tab) {
    const char *botw = getenv("SORA_BOTW_SRC");
    char lp[400];
    snprintf(lp, sizeof lp, "%s/runtime/sora_levels.h", botw && *botw ? botw : "D:/SoraBotW/src/sw-a41");
    FILE *t = tab ? fopen(tab, "rb") : NULL, *k = fopen(KH2D_DEFAULT, "rb");
    char *lok = wv_slurp(lp, 8 << 20);
    if (!t || !k || !lok) {
        printf("  part 6 skipped (table %s, KH2 bake %s, LoK %s)\n", t ? "ok" : "missing", k ? "ok" : "missing", lok ? "ok" : "missing");
        if (t) fclose(t);
        if (k) fclose(k);
        free(lok);
        return;
    }
    fclose(t), fclose(k);
    g_sl_tab = NULL, g_sl_enemy_lv = NULL, free(WV.rows), WV.rows = NULL, WV.n = 0, WV.tab = 0, WV.u32 = NULL;
    cfg_set(0, "TOTK_SORA_ENEMY_TAB", "1");
    cfg_set(1, "TOTK_SORA_ENEMIES_FILE", tab);
    cfg_set(2, "TOTK_SORA_WORLDLV_STORY", "1");
    g_logn = 0, g_log[0] = 0;
    wv_init();
    CHECK(WV.tab && WV.n >= 200 && WV.ne >= 200 && g_sl_tab == wv_credit && g_sl_enemy_lv == wv_enemy_lv);
    CHECK(strstr(g_log, "lacks sora_totk_gdt_u32") != NULL && !WV.story);   // (host: no exe export -> story off, logged)
    // LoK SL_ENEMY {"name", life, kh, pct, exp, flags}: every name both games have gets LoK's pct + flags
    int both = 0, same_kh = 0, boss_rows = 0;
    for (const char *p = lok; (p = strstr(p, "{\"")) != NULL; p++) {
        char name[64];
        int life, kh, pct, xp, fl;
        if (sscanf(p, "{\"%63[A-Za-z0-9_]\", %d, %d, %d, %d, %d}", name, &life, &kh, &pct, &xp, &fl) == 6 &&
            (!strncmp(name, "Enemy_", 6) || !strncmp(name, "Animal_", 7))) {
            const WvRow *r = wv_find(name);
            if (!r) continue;
            both++, same_kh += r->kh == kh;
            CHECK(r->pct == pct && r->flags == fl);
            if (r->pct != pct || r->flags != fl) printf("    %s: LoK pct %d flags %d, Tears %d %d\n", name, pct, fl, r->pct, r->flags);
        }
    }
    // LoK SL_BOSS_HP {"prefix", hp, cap, mind, "KH2 (enmp N)"}: the enmp row of the bake = LoK's numbers
    for (const char *p = lok; (p = strstr(p, "{\"Enemy_")) != NULL; p++) {
        char pre[64];
        int hp, cap, mind, id;
        const char *q = strstr(p, "(enmp ");
        const char *end = strchr(p, '}');
        if (sscanf(p, "{\"%63[A-Za-z0-9_]\", %d, %d, %d, \"", pre, &hp, &cap, &mind) == 4 && q && end && q < end &&
            sscanf(q, "(enmp %d)", &id) == 1) {
            const WvEnmp *b = wv_enmp(id);
            boss_rows++;
            CHECK(b && b->hp == hp && b->cap == cap && b->mind == mind);
        }
    }
    CHECK(both >= 100 && boss_rows >= 20);
    // the live enemy: Soldier Construct I (tk_enemy_1201)
    SlCredit c = credit("Enemy_Zonau_Robot_Junior_Beginning", 521, 15);
    CHECK(c.named && c.kh_level == 8 && c.pct == 100 && !c.boss && c.exp == SL_LVPM[7].exp && sl_dmg_lv(&c) == 1);
    c = credit("Enemy_Lynel_Junior", 1, 2000);
    CHECK(c.boss && sl_dmg_lv(&c) == c.kh_level && c.hp_pct == wv_enmp(19)->hp);
    printf("  part 6: %d table rows, %d enmp rows; %d names in LoK's SL_ENEMY too (pct + flags all LoK's, %d the same KH level), "
           "%d LoK SL_BOSS_HP rows = the bake's enmp rows\n", WV.n, WV.ne, both, same_kh, boss_rows);
    free(lok);
}

int main(int argc, char **argv) {
    part1();
    part2();
    part3();
    part4();
    part5();
    part6(argc > 1 ? argv[1] : NULL);
    printf("worldlv_test: %d/%d passed\n", runs - fails, runs);
    return fails ? 1 : 0;
}
