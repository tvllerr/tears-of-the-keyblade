// Sora in TotK (Tears of the Keyblade), s323 worldlv: KH2's WORLD level from TotK's story and each TotK enemy's own KH2
// level / HP% / EXP / boss row, as Legend of Kairi. Included once by sora_totk.c after sora_totk_levels.h (it fills
// sora_totk_hits.h's hooks g_sl_tab / g_sl_enemy_lv and reads the KH2 tables of sora_totk_kh2data.h). Game thread only.
//
// Ported from sw-a41 runtime/sora_levels.h (Legend of Kairi):
//   sl_world_lv (s110 worldlv, user s109d): KH2's enemies fight at the WORLD battle level (KH2 exe FUN_1403ee1d0, BotW
//     recon/S109_HELPER_KH2DMG.md); BotW's story picks it: no paraglider = 1 (KH2's prologue), paraglider = 7 + 7 per
//     Divine Beast freed + 1 per 10 shrines cleared, at most 49 (TWTNW). Tears (GUESS mapping, the s322 gap audit B5):
//     IsGet.Parasail (the paraglider: the end of the Great Sky Island) / the 4 regional temples' sage vows
//     IsGet.Obj_SageSoul_Rito / _Goron / _Zora / _Gerudo (the Divine Beasts' place; the Spirit Temple, _Zonau, not counted,
//     as sora_totk_form.h) / DungeonState.Dungeon000..151 == "Clear" (TotK's 152 shrines, sora_totk_kbmile.h). LoK's pace:
//     24 shrine flags a call, the whole read every 5 s of world time; a failed paraglider read (title / loading) keeps the level.
//   sl_dmg_lv + sl_worldlv 0 / 1 / 2: normal enemies use the world level, the boss rows keep their own (2 = bosses too,
//     0 = every enemy its own level); worldlvfix N = TOTK_SORA_WORLDLV=N (the key sora_totk_hits.h always had).
//   sl_credit's table half (SL_ENEMY by name: KH level, pct, EXP, flags; SL_BOSS_HP by prefix: the KH2 enmp row's HP % /
//     Damage Cap / Minimum Damage) and its unknown-name half (the life rule, pct 100, an unknown Animal_ = no EXP); the
//     credit's pct / flags go to the kill hooks (LoK sl_kill: dg_kill(pct, flags)), EXP 0 = no EXP (bosses, animals).
//   sl_def_tick's attacker level (sora_totk_def.h): the world level, else a boss row's own / the table's / by its life.
// The table is NOT compiled in (Tears ships no game data): the installer's enemies step reads the player's own TotK romfs
// (tools/sora/installer/enemies.py: LoK's rules with TotK's DangerLevel in place of BotW's Enemy.Rank, every TotK-only
// choice marked GUESS) into sora-data/world/totk_enemies.txt ("TKEN 1"); the enmp rows' numbers come from the player's KH2
// bake (sora-data/levels/kh2_sora_levels.json "enmp", by id), as the level tables do (sora_totk_kh2data.h).
// Not here (user s320: a slot without a sidecar starts at LV 1): LoK's story floor (LV 5 + 6 per beast for a save with the
// paraglider and no sidecar): a question for the user, not built.
//
// Keys (sora_totk_cfg: env, else totk.ini without TOTK_): TOTK_SORA_WORLDLV_STORY (default WV_STORY_DEFAULT: the world level
// from the story; 0 = the fixed level of before, 1), TOTK_SORA_ENEMY_TAB (default WV_TAB_DEFAULT: the enemy table; 0 = every
// enemy by its life as before), TOTK_SORA_WORLDLV_MODE=0/1/2 (LoK's worldlv, default 1), TOTK_SORA_WORLDLV=<n> (as before:
// > 0 = that world level (LoK worldlvfix), 0 = each enemy its own level = mode 0), TOTK_SORA_ENEMIES_FILE=<path> (the table:
// else <exe dir>/sora-data/world/totk_enemies.txt, else the dev copy D:/SoraBotW/data/world/totk_enemies.txt),
// TOTK_SORA_WORLDLV_LOG=1 (the flag counts at every read). Both keys 0 = exactly the hits / EXP of before.
#pragma once
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef WV_STORY_DEFAULT
#define WV_STORY_DEFAULT 1   // (s323: ON after the live PASS, fight.sh tk_enemy_1201; LoK has it ON)
#endif
#ifndef WV_TAB_DEFAULT
#define WV_TAB_DEFAULT 1     // (s323: ON after the live PASS; LoK has it ON)
#endif
#define WV_SHRINES 152   // DungeonState.Dungeon000..151 (TotK 1.4.3, sora_totk_kbmile.h KM_SHRINE_N)
#define WV_SWEEP 24      // flags a call (LoK sl_world_lv)
#define WV_EVERY 5.0     // s of world time between reads (LoK SW.next)
#define WV_ROWS 1024
#define WV_ENMP 512

typedef struct { char name[48]; int32_t life; int16_t danger, enmp; uint8_t kh, pct, exp_pct, flags; } WvRow;
typedef struct { uint16_t id, hp, cap, mind; } WvEnmp;
static struct {
    int story, tab, mode, fix, log;
    int (*u32)(int type, uint32_t hash, uint32_t *v);   // the exe's sora_totk_gdt_u32 (NULL: an older exe)
    uint32_t h_glider, h_vow[4], h_shrine[WV_SHRINES], h_clear;
    int lv, glider, vows, shrines, sweep_i, sweep_n, reads;
    double next;
    bool have;
    WvRow *rows;
    int n;
    WvEnmp enmp[WV_ENMP];
    int ne;
    char path[420], why[160];
} WV = {.mode = 1, .lv = 1};
static const char *const WV_VOW[4] = {"IsGet.Obj_SageSoul_Rito", "IsGet.Obj_SageSoul_Goron", "IsGet.Obj_SageSoul_Zora",
                                      "IsGet.Obj_SageSoul_Gerudo"};

// murmur3 x86_32, seed 0 (the game's GameData key hash; = sora_totk_kbmile.h km_mm3, which a no-Keyblade driver lacks)
static uint32_t wv_mm3(const char *s) {
    const uint8_t *d = (const uint8_t *)s;
    size_t len = strlen(s), n = len / 4;
    uint32_t h = 0, c1 = 0xcc9e2d51u, c2 = 0x1b873593u, k;
    for (size_t i = 0; i < n; i++) {
        memcpy(&k, d + 4 * i, 4);
        k *= c1, k = k << 15 | k >> 17, k *= c2;
        h ^= k, h = h << 13 | h >> 19, h = h * 5 + 0xe6546b64u;
    }
    const uint8_t *t = d + 4 * n;
    k = 0;
    switch (len & 3) {
    case 3: k ^= (uint32_t)t[2] << 16; // fall through
    case 2: k ^= (uint32_t)t[1] << 8;  // fall through
    case 1: k ^= t[0], k *= c1, k = k << 15 | k >> 17, k *= c2, h ^= k;
    }
    h ^= (uint32_t)len, h ^= h >> 16, h *= 0x85ebca6bu, h ^= h >> 13, h *= 0xc2b2ae35u, h ^= h >> 16;
    return h;
}

// (pure) LoK's world level: no paraglider = 1, else 7 + 7 per beast (Tears: sage vow) + 1 per 10 shrines, at most 49
static int wv_level_of(int glider, int vows, int shrines) {
    int lv = !glider ? 1 : 7 + 7 * vows + shrines / 10;
    return lv > 49 ? 49 : lv;
}

// ---- the enemy table (enemies.py's "TKEN 1" file)
static int wv_row_cmp(const void *a, const void *b) { return strcmp(((const WvRow *)a)->name, ((const WvRow *)b)->name); }
// text -> WV.rows (owns nothing: copies); returns the row count, -1 = not a TKEN 1 file
static int wv_parse(const char *b) {
    if (!b || strncmp(b, "# TKEN 1", 8)) return -1;
    free(WV.rows), WV.rows = NULL, WV.n = 0;
    WV.rows = (WvRow *)calloc(WV_ROWS, sizeof *WV.rows);
    if (!WV.rows) return -1;
    for (const char *p = b; *p && WV.n < WV_ROWS;) {
        const char *e = strchr(p, '\n');
        size_t len = e ? (size_t)(e - p) : strlen(p);
        if (len > 2 && p[0] == 'E' && p[1] == '\t' && len < 400) {
            char ln[400], *f[12];
            int nf = 0;
            memcpy(ln, p, len), ln[len] = 0;
            for (char *s = ln; nf < 12;) {
                f[nf++] = s;
                char *t = strchr(s, '\t');
                if (!t) break;
                *t = 0, s = t + 1;
            }
            long life = nf >= 12 ? strtol(f[2], NULL, 10) : 0, kh = nf >= 12 ? strtol(f[5], NULL, 10) : 0;
            if (nf >= 12 && life > 0 && kh >= 1 && kh <= 99) {
                WvRow *r = &WV.rows[WV.n++];
                snprintf(r->name, sizeof r->name, "%.47s", f[1]);   // (cut at 47 as SoraTotkEnemy.name: the game gives the cut name)
                long dg = strtol(f[3], NULL, 10), pct = strtol(f[6], NULL, 10), xp = strtol(f[7], NULL, 10), fl = strtol(f[8], NULL, 10),
                     en = strtol(f[9], NULL, 10);
                r->life = (int32_t)life, r->kh = (uint8_t)kh, r->danger = (int16_t)(dg < -1 ? -1 : dg > 999 ? 999 : dg);
                r->pct = (uint8_t)(pct < 0 ? 0 : pct > 250 ? 250 : pct), r->exp_pct = (uint8_t)(xp < 0 ? 0 : xp > 250 ? 250 : xp);
                r->flags = (uint8_t)(fl & 7), r->enmp = (int16_t)(en < -1 || en > 9999 ? -1 : en);
            }
        }
        if (!e) break;
        p = e + 1;
    }
    qsort(WV.rows, (size_t)WV.n, sizeof *WV.rows, wv_row_cmp);
    return WV.n;
}
static const WvRow *wv_find(const char *name) {
    int lo = 0, hi = WV.n - 1;
    while (lo <= hi) {
        int mid = (lo + hi) / 2, c = strcmp(name, WV.rows[mid].name);
        if (!c) return &WV.rows[mid];
        if (c < 0) hi = mid - 1;
        else lo = mid + 1;
    }
    return NULL;
}
// the KH2 bake's enmp rows (kh2_sora_levels.json "enmp": id, hp, max_dmg, min_dmg), by id
static bool wv_enmp_row(const char *r, int i, char *why, size_t n) {
    long id, hp, mx, mn;
    if (!kd_int(r, "id", 0, 65535, &id) || !kd_int(r, "hp", 0, 65535, &hp) || !kd_int(r, "max_dmg", 0, 65535, &mx) ||
        !kd_int(r, "min_dmg", 0, 65535, &mn)) {
        snprintf(why, n, "enmp row %d: id / hp / max_dmg / min_dmg missing", i);
        return false;
    }
    if (WV.ne < WV_ENMP) WV.enmp[WV.ne++] = (WvEnmp){(uint16_t)id, (uint16_t)hp, (uint16_t)mx, (uint16_t)mn};
    return true;
}
static int wv_enmp_parse(const char *b, char *why, size_t wn) {
    WV.ne = 0;
    const char *root = kd_ws(b), *a = *root == '{' ? kd_member(root, "enmp") : NULL;
    if (!a) { snprintf(why, wn, "no \"enmp\" in the KH2 table"); return -1; }
    return kd_rows(a, wv_enmp_row, why, wn);
}
static const WvEnmp *wv_enmp(int id) {
    for (int i = 0; i < WV.ne; i++)
        if (WV.enmp[i].id == id) return &WV.enmp[i];
    return NULL;
}
static char *wv_slurp(const char *p, long max) {
    FILE *f = fopen(p, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    char *b = n > 0 && n < max ? (char *)malloc((size_t)n + 1) : NULL;
    size_t got = b ? fread(b, 1, (size_t)n, f) : 0;
    fclose(f);
    if (b) b[got] = 0;
    return b;
}

// (s324 user, not in LoK) the Sky Island Flux Construct I (Zonau_BlockMaster_Junior_Beginning) is a MiniBoss but fights at the
// world level with no KH2 boss row, so the first fight fits a LV1-3 Sora (S323_HELPER_WORLDLV Q4, his call s323)
static bool wv_world_only(const char *name) { return name && strstr(name, "BlockMaster_Junior_Beginning") != NULL; }

// ---- the credit (sora_totk_hits.h sl_credit calls this after its life-rule defaults; LoK sl_credit's table half)
static void wv_credit(SlCredit *c) {
    const WvRow *t = WV.rows ? wv_find(c->name) : NULL;
    c->tab = 1;
    if (t) {
        c->named = 1, c->kh_level = t->kh, c->pct = t->pct, c->flags = t->flags;
        c->exp = t->exp_pct ? (uint16_t)((SL_LVPM[t->kh - 1].exp * t->exp_pct / 100) > 0 ? SL_LVPM[t->kh - 1].exp * t->exp_pct / 100 : 1) : 0;
        if (t->life > c->max_life) c->max_life = t->life;
    } else {   // (unknown name: the life rule, pct 100; an unknown Animal_ gives nothing - LoK, user: only fighters)
        bool animal = !strncmp(c->name, "Animal_", 7);
        c->pct = 100, c->flags = animal ? 2 : 0;
        c->exp = animal ? 0 : (uint16_t)(SL_LVPM[c->kh_level - 1].exp > 0 ? SL_LVPM[c->kh_level - 1].exp : 1);
    }
    const WvEnmp *b = t && t->enmp >= 0 && !wv_world_only(c->name) ? wv_enmp(t->enmp) : NULL;
    c->hp_pct = b ? b->hp : c->pct ? c->pct : 200;
    c->boss = b != NULL;
    c->cap = b ? b->cap : c->hp_pct <= 100 ? 10000 : c->hp_pct <= 160 ? 5000 : 2500;
    c->mind = b ? b->mind : (uint16_t)((50000 + c->hp_pct / 2) / c->hp_pct);
    if (t) {
        char bs[32] = "";
        if (b) snprintf(bs, sizeof bs, ", KH2 boss row enmp %d", t->enmp);
        LOG("levels: %s id %u: TotK enemy table: KH LV%d (DangerLevel %d), pct %u, HP%% %u, cap %u, min %u%s, EXP %u%s; max life %d; "
            "damage at %s (LV%d)", c->name, c->id, c->kh_level, t->danger, c->pct, c->hp_pct, c->cap, c->mind, bs, c->exp,
            c->flags & 1 ? " (boss: no EXP)" : c->flags & 2 && !(c->flags & 4) ? " (animal: no EXP)" : "", c->max_life,
            g_worldlv > 0 && (g_worldlv_all || !c->boss) ? "the world level" : "its own level", sl_dmg_lv(c));
    }
    else
        LOG("levels: %s id %u not in the TotK enemy table: KH LV%d by its life %d, HP%% %u, cap %u, min %u, EXP %u (GUESS); damage at %s",
            c->name, c->id, c->kh_level, c->max_life, c->hp_pct, c->cap, c->mind, c->exp, g_worldlv > 0 ? "the world level" : "its own level");
    if (b) LOG("bosshp: %s = KH2 enmp %d: HP %u%% of lvpm LV%d (KH HP %d), cap %u, min %u", c->name, t->enmp, b->hp, sl_dmg_lv(c),
               sl_kh_hp_of(c), b->cap, b->mind);
}
// sora_totk_def.h's attacker level for an enemy not in the credit list (LoK sl_def_tick: the world level unless a boss row,
// else the table's level, else by its life now)
static int wv_enemy_lv(const SoraTotkEnemy *e) {
    const WvRow *t = WV.tab && WV.rows ? wv_find(e->name) : NULL;
    bool boss = t && t->enmp >= 0 && !wv_world_only(e->name) && wv_enmp(t->enmp);
    return g_worldlv > 0 && (g_worldlv_all || !boss) ? g_worldlv : t ? t->kh : sl_life_level(e->life);
}

// ---- the world level (LoK sl_world_lv)
static int wv_read(int type, uint32_t h, uint32_t *v) { return WV.u32 && WV.u32(type, h, v) == 1; }
static void wv_world_tick(double t) {
    if (!WV.story || WV.fix > 0 || WV.mode == 0) return;
    if (!WV.u32) return;
    if (WV.sweep_i == 0 && WV.have && t < WV.next && t >= WV.next - WV_EVERY - 1) return;   // (a load set the clock back: read now)
    uint32_t v = 0;
    for (int k = 0; k < WV_SWEEP && WV.sweep_i < WV_SHRINES; k++, WV.sweep_i++)
        if (wv_read(2 /* SORA_GDT_ENUM */, WV.h_shrine[WV.sweep_i], &v) && v == WV.h_clear) WV.sweep_n++;
    if (WV.sweep_i < WV_SHRINES) return;
    uint32_t g = 0;
    if (!wv_read(0 /* SORA_GDT_BOOL */, WV.h_glider, &g)) { WV.sweep_i = WV.sweep_n = 0; return; }   // (title / loading: keep)
    int vows = 0;
    for (int i = 0; i < 4; i++) { v = 0; if (wv_read(0, WV.h_vow[i], &v) && v) vows++; }
    int lv = wv_level_of(g != 0, vows, WV.sweep_n);
    WV.reads++;
    if (!WV.have || lv != WV.lv || (int)(g != 0) != WV.glider || vows != WV.vows || WV.sweep_n != WV.shrines || WV.log)
        LOG("worldlv: world level %d (paraglider %d, sage vows %d, shrines %d)%s", lv, g != 0, vows, WV.sweep_n,
            WV.mode == 2 ? " [mode 2: bosses too]" : "");
    WV.lv = lv, WV.glider = g != 0, WV.vows = vows, WV.shrines = WV.sweep_n, WV.have = true;
    WV.sweep_i = WV.sweep_n = 0, WV.next = t + WV_EVERY;
    g_worldlv = WV.lv;
}

static void wv_init(void) {
    const char *e;
    WV.story = WV_STORY_DEFAULT, WV.tab = WV_TAB_DEFAULT;
    if ((e = sora_totk_cfg("TOTK_SORA_WORLDLV_STORY")) && *e) WV.story = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_ENEMY_TAB")) && *e) WV.tab = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_WORLDLV_MODE")) && *e) WV.mode = atoi(e) < 0 ? 0 : atoi(e) > 2 ? 2 : atoi(e);
    if ((e = sora_totk_cfg("TOTK_SORA_WORLDLV_LOG")) && *e) WV.log = *e == '1';
    if ((e = sora_totk_cfg("TOTK_SORA_WORLDLV")) && *e) WV.fix = atoi(e) > 99 ? 99 : atoi(e), WV.mode = WV.fix > 0 ? WV.mode : 0;
    g_worldlv_all = WV.mode == 2;
    if (WV.mode == 0) g_worldlv = 0;   // (LoK worldlv 0: every enemy at its own level; TOTK_SORA_WORLDLV=0 did this before)
    if (WV.story && WV.fix <= 0 && WV.mode > 0) {
#if defined(_WIN32) && !defined(WV_HOST_TEST)
        WV.u32 = (int (*)(int, uint32_t, uint32_t *))(void *)GetProcAddress(GetModuleHandleA(NULL), "sora_totk_gdt_u32");
#endif
        WV.h_glider = wv_mm3("IsGet.Parasail"), WV.h_clear = wv_mm3("Clear");
        for (int i = 0; i < 4; i++) WV.h_vow[i] = wv_mm3(WV_VOW[i]);
        char b[48];
        for (int i = 0; i < WV_SHRINES; i++) snprintf(b, sizeof b, "DungeonState.Dungeon%03d", i), WV.h_shrine[i] = wv_mm3(b);
        LOG("worldlv: world level from TotK's story %s (LoK sl_world_lv: no paraglider 1, else 7 + 7 per sage vow + 1 per 10 shrines, "
            "max 49; mode %d)%s", WV.u32 ? "ON" : "OFF: the exe lacks sora_totk_gdt_u32", WV.mode,
            WV.h_glider == 0x3ab92852u ? "" : " (IsGet.Parasail hash MISMATCH)");
        if (!WV.u32) WV.story = 0;
    } else
        LOG("worldlv: world level %s (TOTK_SORA_WORLDLV_STORY=%d, TOTK_SORA_WORLDLV=%d, mode %d)",
            WV.mode == 0 ? "OFF: each enemy at its own level" : "fixed", WV.story, WV.fix > 0 ? WV.fix : g_worldlv, WV.mode);
    if (WV.fix > 0) g_worldlv = WV.fix;
    if (!WV.tab) { LOG("worldlv: TotK enemy table OFF (TOTK_SORA_ENEMY_TAB=1): every enemy by its life, HP%% 100"); return; }
    if (!kh2data_ensure()) { WV.tab = 0; LOG("worldlv: TotK enemy table OFF: no KH2 level table (%s)", g_kh2d.why); return; }
    // the enmp rows from the same KH2 bake file
    char *kb = wv_slurp(g_kh2d.path, KH2D_MAX), why[160] = "";
    int ne = kb ? wv_enmp_parse(kb, why, sizeof why) : -1;
    free(kb);
    // the table: TOTK_SORA_ENEMIES_FILE, else <exe dir>/sora-data/world/totk_enemies.txt, else the dev copy
    char cand[3][420];
    int nc = 0;
    if ((e = sora_totk_cfg("TOTK_SORA_ENEMIES_FILE")) && *e) snprintf(cand[nc++], sizeof cand[0], "%s", e);
#if defined(_WIN32) && !defined(WV_HOST_TEST)
    char exe[MAX_PATH];
    DWORD k = GetModuleFileNameA(NULL, exe, sizeof exe);
    if (k > 0 && k < sizeof exe) {
        char *s = strrchr(exe, '\\'), *s2 = strrchr(exe, '/');
        if (s2 > s) s = s2;
        if (s) *s = 0, snprintf(cand[nc++], sizeof cand[0], "%s/sora-data/world/totk_enemies.txt", exe);
    }
#endif
    snprintf(cand[nc++], sizeof cand[0], "D:/SoraBotW/data/world/totk_enemies.txt");
    int rows = -1;
    for (int c = 0; c < nc && rows <= 0; c++) {
        char *b = wv_slurp(cand[c], 8l << 20);
        rows = wv_parse(b);
        free(b);
        if (rows > 0) snprintf(WV.path, sizeof WV.path, "%s", cand[c]);
    }
    if (rows <= 0) {
        WV.tab = 0, free(WV.rows), WV.rows = NULL, WV.n = 0;
        LOG("worldlv: TotK enemy table OFF: no totk_enemies.txt (the installer's sora-data/world/totk_enemies.txt; TOTK_SORA_ENEMIES_FILE)");
        return;
    }
    g_sl_tab = wv_credit, g_sl_enemy_lv = wv_enemy_lv;
    LOG("worldlv: TotK enemy table ON: %d rows from %s; KH2 boss rows: %d enmp rows read%s%s", WV.n, WV.path, ne < 0 ? 0 : WV.ne,
        ne < 0 ? " - NONE: " : "", ne < 0 ? why : "");
}
static void wv_tick(bool in_world, double t) {
    if (!in_world) { WV.sweep_i = WV.sweep_n = 0; return; }
    wv_world_tick(t);
}
