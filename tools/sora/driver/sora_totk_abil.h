// Sora in TotK (Tears of the Keyblade), s320 menu slice C (helper menuc): Sora's abilities. Included by sora_totk.c after
// sora_totk_kb.h (and again by sora_totk_camp.h: pragma once). Game thread, and the paused present's menu tick (the two
// never overlap: sora_totk_camp.h).
//
// The rows: NOTHING of KH2 is compiled in. Legend of Kairi's sora_abil.h is included with SORA_AB_RUNTIME (its s320 menuc
// hook): AB_TAB / AB_STORY are empty and this file fills them at start from the installer's bake of the player's own KH2
// (sora-data/abilities/kh2_abilities.json, tools/sora/kh2bake/abil_bake.py: ids, names, AP, kind, 03system record order,
// the ptya stat, the level each Dream Weapon column teaches, the story levels), in the bake's row order (row = the saved mask
// bit = the camp_text key). Legend of Kairi's own logic (ab_learned / ab_sync / ab_toggle / ab_limits / ab_boost ...) runs
// on it unchanged; its named abilities are rows of that table (sora_abil.h AB_ROW_ID_).
//
// What it does with TOTK_SORA_ABIL=1 (default 1 = ON; 0 = OFF: exactly as before, the menu's Abilities row refused):
//   - learned by level (LoK ab_order): the level table column of the Dream Weapon (TOTK_SORA_DREAM 0 sword / 1 shield /
//     2 staff, default 0 = LoK's default), then the story rows of that level (the bake's GUESS levels; Guard / Scan /
//     Aerial Recovery / Dodge Roll at LV 1: LoK g_chestfirst 0, no chests in Tears), then (s320 fixrev, review #6) Auto
//     Valor / Auto Wisdom from form LV 2 (LoK ab_order: the form levels of sora_totk_drive.h with TOTK_SORA_DRIVE=1).
//   - AP = 2 + the level row's AP + TOTK_SORA_APLV (default 1, LoK sl_aplv) x (LV - 1); new ones auto-equip while the AP
//     fits (LoK ab_sync, user s79d: what was turned off stays off).
//   - the Abilities page (sora_totk_camp.h, needs TOTK_SORA_CAMP=1): LoK's page as it is (user s320: exactly LoK's
//     behaviour): the learned list, AP used / max, A = the popup, KH2 layout's Triangle (Switch X) = the instant toggle,
//     every learned row shown and toggled with KH2's own description, also the rows Tears has no effect for yet (LoK has
//     no such line either; the start log names the rows that do something here).
//   - the Debug Menu's "All Abilities" (LoK backend row 4): every row learned + equipped, AP 999; off = the real masks back.
//     Never saved (LoK: the sidecar keeps the real masks).
//   - saved per TotK save slot in the levels sidecar: "ab_on" / "ab_seen" (LoK's mask names) through tl_extra_add; the
//     DLL hot reload keeps them in the process env SORA_TOTK_AB_STATE.
//   - effects (the hooks in sora_totk_combo.h / hits.h / magic.h / levels.h / guard.h / moves.h; NULL = as before):
//       Negative Combo / Finishing Plus -> the combo limits (LoK ab_limits; the held Keyblade's own Combo Plus / Air
//       Combo Plus: sora_totk_kb.h kbt_combo_lim, always, s320 fixrev #8); Combo Master -> a combo goes on without a hit
//       (LoK combo_gate); Combo Boost / Air Combo Boost -> finisher damage (LoK ab_finisher_dmg, x KH2 sstm
//       ComboDamageUp); Fire / Blizzard / Thunder Boost -> + sstm ElementUp % spell damage (s320 fixrev #17: both read
//       from the bake's params/sstm.json, LoK's compiled 10 / 20 only when missing); Experience Boost -> EXP x2 at half life or less (LoK GUESS); the Action abilities whose KH2 attack
//       has its motion + hit windows baked -> that attack in the combo (LoK ptya_ability_ok); Guard: LoK's guardgate
//       (TOTK_SORA_GUARD_GATE, default 0 = always, LoK g_guard_gate 0; 1 = only while Guard is equipped, KH2's rule);
//       the Dodge Roll once learned (LoK roll_learned: LV 1 here, so always).
// Settings (sora_totk_cfg: env, else totk.ini without TOTK_): TOTK_SORA_ABIL=1, TOTK_SORA_ABIL_FILE=<path> (the launcher
// points it at sora-data\abilities\kh2_abilities.json; dev default D:/SoraBotW/data/abilities/kh2_abilities.json),
// TOTK_SORA_GUARD_GATE, TOTK_SORA_APLV, TOTK_SORA_DREAM, TOTK_SORA_ABIL_LOG=1 (a line per boost). A missing / bad file =
// abilities off (one line), never a crash.
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wunused-function"   // (the shared header carries what LoK's other units use)
#include "sora_abil.h"   // (Sora in BotW runtime/, with SORA_AB_RUNTIME: AB_TAB filled below)
#pragma clang diagnostic pop

#ifdef SORA_TOTK_NO_ABIL   // (build_driver.sh: a Sora in BotW tree without the s320 menuc hook) no abilities, as before
static bool abt_on(void) { return false; }
static int abt_all(void) { return 0; }
static int abt_set_all(int val, const char *why) { (void)val, (void)why; return 0; }
static int abt_menu_set(abm_t on, int id) { (void)on, (void)id; return -1; }
static abm_t abt_mask(void) { return 0; }
static int abt_list(uint16_t *ids, int cap) { (void)ids, (void)cap; return 0; }
static int abt_ap_max(void) { return 0; }
static void abt_init(void) { LOG("abilities: not in this driver (built against a Sora in BotW tree without the s320 menuc hook)"); }
static void abt_tick(void) {}
static void abt_unload(void) {}
static void abt_dev_level(int was, int now, const char *why) { (void)was, (void)now, (void)why; }   // (s323 growth)
#else

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wunused-function"
#include "sora_totk_kh2data.h"   // (kd_* JSON walkers, TL_LV; LOG + sora_totk_cfg first)
#include "sora_totk_params.h"    // (s320 fixrev #17: pj_sstm, KH2's sstm ComboDamageUp / ElementUp)
#pragma clang diagnostic pop
#ifndef SORA_AB_RUNTIME
#error "sora_totk_abil.h: build with -DSORA_AB_RUNTIME (Legend of Kairi's sora_abil.h hook, build_driver.sh) or -DSORA_TOTK_NO_ABIL"
#endif

#define ABT_ENV "SORA_TOTK_AB_STATE"
#define ABT_DEFAULT "D:/SoraBotW/data/abilities/kh2_abilities.json"
#define ABT_MAX_FILE (128u << 10)   // (the real bake is ~8 KB)
#define ABT_MIN_ROWS 51             // the rows sora_abil.h names (AB_ROW_ID_ up to 50)
static struct {
    int on, gate, aplv, dream, log;
    int state;                        // the file: 0 not read, 1 read, -1 missing / bad
    char path[600], why[200];
    char names[AB_CAP][32];
    uint8_t lvup[AB_CAP][3];          // the level each Dream Weapon column teaches the row (0 = never)
    uint16_t ptya[AB_CAP];            // the row's stat id (the ptya Ability field), 0 = none
    abm_t m_on, m_seen;               // equipped / seen (LoK AB.on / AB.seen); under All Abilities the debug layer
    abm_t a_on, a_seen;               // the real masks under All Abilities
    abm_t dev_on, dev_seen;           // (s323 growth, LoK AB.dev_*) the real masks while the Debug Sora Level is on
    int dev;                          // (s323 growth) the Debug Sora Level is on (LoK SL.devlv > 0)
    int all;                          // Debug "All Abilities"
    abm_t works;                      // rows with an effect in Tears (logged once; the page shows every row as LoK)
    bool works_done, kept;
    long long key;                    // the learn key last synced (-1 = sync now)
    int combo_up, elem_up;            // (s320 fixrev #17) KH2 sstm ComboDamageUp / ElementUp (%), read at init
    unsigned gen;                     // bumped by a load / the Debug row: the next tick syncs
    uint16_t order[AB_CAP];           // learned ids in learn order
    int n;
    unsigned syncs, toggles, refused, loads, boosts;
} ABT = {.on = 1, .aplv = 1, .key = -1, .combo_up = 10, .elem_up = AB_ELEMENT_UP};

// ---- the bake file -> AB_TAB (+ names, lvup, ptya), AB_STORY, the Keyblade ability ids
static bool abt_jstr(const char *obj, const char *key, char *out, size_t cap) {   // a short ASCII string member
    const char *v = kd_member(obj, key);
    size_t n = 0;
    if (!v || *v != '"') return false;
    for (v++; *v && *v != '"'; v++) {
        char c = *v;
        if (c == '\\') {
            c = *++v;
            if (c != '"' && c != '\\' && c != '/') return false;   // (abil_bake writes ASCII names: no \u)
        }
        if ((unsigned char)c < 0x20 || n + 1 >= cap) return false;
        out[n++] = c;
    }
    out[n] = 0;
    return *v == '"' && n > 0;
}
static const char *abt_jint(const char *p, long lo, long hi, long *out) {   // a number at p -> after it, NULL = bad
    char *e;
    p = kd_ws(p);
    long n = strtol(p, &e, 10);
    if (e == p || *e == '.' || n < lo || n > hi) return NULL;
    *out = n;
    return kd_ws(e);
}
static int abt_key_of(int row) { return row < 25 ? 100 + 2 * row : 500 + 2 * (row - 25); }   // (cp_ab_key_)
static bool abt_row(const char *r, int i, char *why, size_t n) {
    long row, key, id, ap, kind, rec, pt, st, l[3];
    if (i >= AB_CAP) { snprintf(why, n, "more than %d rows", AB_CAP); return false; }
    if (!kd_int(r, "row", 0, AB_CAP - 1, &row) || row != i || !kd_int(r, "key", 0, 9999, &key) || key != abt_key_of(i)) {
        snprintf(why, n, "row %d: row / key not %d / %d", i, i, abt_key_of(i));
        return false;
    }
    if (!kd_int(r, "id", 1, 0xffff, &id) || !kd_int(r, "ap", 0, 99, &ap) || !kd_int(r, "kind", 0, 255, &kind) ||
        !kd_int(r, "rec", 0, 9999, &rec) || !kd_int(r, "ptya", 0, 0xffff, &pt) || !kd_int(r, "story", 0, 99, &st)) {
        snprintf(why, n, "row %d: id / ap / kind / rec / ptya / story missing or out of range", i);
        return false;
    }
    if (!abt_jstr(r, "name", ABT.names[i], sizeof ABT.names[i])) { snprintf(why, n, "row %d: no name", i); return false; }
    const char *p = kd_member(r, "lvup");
    if (!p || *p != '[' || !(p = abt_jint(p + 1, 0, 99, &l[0])) || *p != ',' || !(p = abt_jint(p + 1, 0, 99, &l[1])) ||
        *p != ',' || !(p = abt_jint(p + 1, 0, 99, &l[2])) || *p != ']') { snprintf(why, n, "row %d: bad lvup", i); return false; }
    for (int j = 0; j < i; j++)
        if (AB_TAB[j].id == id) { snprintf(why, n, "row %d: id %ld twice", i, id); return false; }
    AB_TAB[i] = (AbDef){(uint16_t)id, (uint8_t)ap, (uint8_t)kind, (uint16_t)rec};
    for (int c = 0; c < 3; c++) ABT.lvup[i][c] = (uint8_t)l[c];
    ABT.ptya[i] = (uint16_t)pt;
    return true;
}
static bool abt_kb_row(const char *r, int i, char *why, size_t n) {
    long key, id;
    if (i >= 8 || !kd_int(r, "key", 610, 617, &key) || key != 610 + i || !kd_int(r, "id", 1, 0xffff, &id)) {
        snprintf(why, n, "kb_abilities row %d: key not %d / no id", i, 610 + i);
        return false;
    }
    g_cp_eq_ab_id[i] = (int)id;
    return true;
}
static void abt_clear(void) {
    memset(AB_TAB, 0, sizeof AB_TAB), memset(AB_STORY, 0, sizeof AB_STORY), memset(g_cp_eq_ab_id, 0, sizeof g_cp_eq_ab_id);
    g_ab_n = g_ab_story_n = 0;
}
static int abt_parse(const char *b, char *why, size_t wn) {
    long v;
    const char *meta = kd_member(b, "_meta"), *rows = kd_member(b, "abilities"), *story = kd_member(b, "learn_story"),
               *kb = kd_member(b, "kb_abilities");
    abt_clear();
    if (!meta || !kd_int(meta, "v", 1, 1, &v)) { snprintf(why, wn, "not a v1 ability bake (_meta.v)"); return 0; }
    if (!rows || !story || !kb) { snprintf(why, wn, "no abilities / learn_story / kb_abilities"); return 0; }
    int n = kd_rows(rows, abt_row, why, wn);
    if (n < ABT_MIN_ROWS) {
        if (n >= 0) snprintf(why, wn, "%d rows (need %d)", n, ABT_MIN_ROWS);
        abt_clear();
        return 0;
    }
    g_ab_n = n;
    if (kd_rows(kb, abt_kb_row, why, wn) != 8) {
        if (!*why) snprintf(why, wn, "kb_abilities: not 8 rows");
        abt_clear();
        return 0;
    }
    // learn_story: [[row, lv], ...] in learn order (start items, ours, then the bons levels)
    const char *p = story;
    if (*p != '[') { snprintf(why, wn, "bad learn_story"); abt_clear(); return 0; }
    p = kd_ws(p + 1);
    int k = 0;
    while (*p == '[') {
        long row, lv;
        if (k >= AB_CAP || !(p = abt_jint(p + 1, 0, n - 1, &row)) || *p != ',' || !(p = abt_jint(p + 1, 1, 99, &lv)) || *p != ']') {
            snprintf(why, wn, "learn_story entry %d bad", k);
            abt_clear();
            return 0;
        }
        AB_STORY[k++] = (AbStory){AB_TAB[row].id, (uint8_t)lv};
        p = kd_ws(p + 1);
        if (*p == ',') p = kd_ws(p + 1);
    }
    if (*p != ']') { snprintf(why, wn, "learn_story not closed"); abt_clear(); return 0; }
    g_ab_story_n = k;
    return 1;
}
static int abt_load(const char *path) {
    snprintf(ABT.path, sizeof ABT.path, "%s", path);
    ABT.why[0] = 0;
    FILE *f = fopen(path, "rb");
    if (!f) { snprintf(ABT.why, sizeof ABT.why, "no file"); abt_clear(); return ABT.state = -1, 0; }
    char *b = NULL;
    long sz = fseek(f, 0, SEEK_END) == 0 ? ftell(f) : -1;
    int ok = 0;
    if (sz > 0 && (unsigned long)sz <= ABT_MAX_FILE && fseek(f, 0, SEEK_SET) == 0 && (b = (char *)malloc((size_t)sz + 1)) &&
        fread(b, 1, (size_t)sz, f) == (size_t)sz) {
        b[sz] = 0;
        ok = abt_parse(b, ABT.why, sizeof ABT.why);
    } else {
        snprintf(ABT.why, sizeof ABT.why, sz <= 0 ? "empty / unreadable" : (unsigned long)sz > ABT_MAX_FILE ? "too big" : "read failed");
        abt_clear();
    }
    free(b);
    fclose(f);
    return ABT.state = ok ? 1 : -1, ok;
}

// ---- the state
static bool abt_on(void) { return ABT.on && g_ab_n >= ABT_MIN_ROWS; }
static int abt_all(void) { return abt_on() && ABT.all; }
#ifdef ABT_NO_LEVELS   // (host tests without sora_totk_levels.h: the level + its AP set by the test)
static int g_abt_test_lv = 1, g_abt_test_ap = 0;
static int abt_lv(void) { return g_abt_test_lv < 1 ? 1 : g_abt_test_lv > 99 ? 99 : g_abt_test_lv; }
static int abt_lv_ap(int lv) { (void)lv; return g_abt_test_ap; }
#else
static int abt_lv(void) { int l = TL.on ? tl_rule_lv() : 1; return l < 1 ? 1 : l > 99 ? 99 : l; }
static int abt_lv_ap(int lv) { return TL_LV[lv - 1].ap; }
#endif
// (LoK ab_ap_max) 2 + the level row's AP + aplv x (LV - 1); 999 under All Abilities
static int abt_ap_max(void) {
    if (abt_all()) return 999;
    int l = abt_lv();
    return 2 + abt_lv_ap(l) + ABT.aplv * (l - 1);
}
// (s320 fixrev, review #6) a Drive Form's level (sora_totk_drive.h sets it with TOTK_SORA_DRIVE=1: Valor / Wisdom's KH2 form
// level, LoK vl_lv / wl_lv); NULL = no Drive (no form autos, as before)
static int (*g_abt_form_lv)(int form);
static int abt_form_lv(int form) { return g_abt_form_lv ? g_abt_form_lv(form) : 0; }
static abm_t (*g_abt_chest_mask)(void);   // (s320 chestabil: the chest abilities' rows; NULL = none)
static int (*g_abt_boss_ids)(uint16_t *ids, int max);   // (s324 dttears: a beaten KH2 boss's Get Bonus abilities, sora_totk_heartless.h; NULL = none)
// (LoK ab_order) the learned ids in learn order: every row under All Abilities
static int abt_order(uint16_t order[AB_CAP]) {
    if (ABT.all) {
        for (int i = 0; i < AB_N; i++) order[i] = AB_TAB[i].id;
        return AB_N;
    }
    uint16_t lvab[99];
    memset(lvab, 0, sizeof lvab);
    for (int r = 0; r < AB_N; r++) {
        int l = ABT.lvup[r][ABT.dream];
        if (l >= 1 && l <= 99) lvab[l - 1] = AB_TAB[r].id;
    }
    // (s320 fixrev, review #6; LoK ab_order passes sl_lv, vl_lv .. fl_lv) Auto Valor / Auto Wisdom from form LV 2. Tears
    // builds Valor + Wisdom only: Limit / Master / Final have no level (0 = no Auto Limit / Master / Final)
    int n = ab_learned(lvab, abt_lv(), abt_form_lv(0), abt_form_lv(1), abt_form_lv(2), abt_form_lv(3), abt_form_lv(4), order);
    // (s320 chestabil; LoK ab_order) the abilities TotK's chests gave, after the level ones (sora_totk_chestabil.h; NULL /
    // 0 = none, as before)
    abm_t cm = g_abt_chest_mask ? g_abt_chest_mask() : 0, have = ab_mask(order, n);
    for (int i = 0; cm && i < AB_N && n < AB_CAP; i++)
        if ((cm >> i & 1) && !(have >> i & 1)) order[n++] = AB_TAB[i].id;
    if (g_abt_boss_ids) {   // (s324 dttears; LoK ab_order s324 boss2: the beaten KH2 bosses' Get Bonus abilities, after the chest ones; none = as before)
        uint16_t bab[8];
        int nb = g_abt_boss_ids(bab, 8);
        for (int j = 0; j < nb && n < AB_CAP; j++)
            if (ab_idx(bab[j]) >= 0 && !(ab_mask(order, n) & ab_bit(bab[j]))) order[n++] = bab[j];
    }
    return n;
}
static abm_t abt_mask(void) { return ABT.m_on; }
// (s320 fixrev #9; LoK sl_lvup_hud's SL_LV[lv - 1].ab[sl_dream()]) the KH2 item id level lv teaches in the Dream Weapon's column
__attribute__((unused)) static int abt_lv_ability(int lv) {
    for (int r = 0; r < AB_N; r++)
        if (ABT.lvup[r][ABT.dream] == lv) return AB_TAB[r].id;
    return 0;
}
static int abt_list(uint16_t *ids, int cap) {   // the menu's learned list (learn order)
    int n = ABT.n < cap ? ABT.n : cap;
    memcpy(ids, ABT.order, (size_t)n * sizeof *ids);
    return n;
}
static const char *abt_name(int id) { int i = ab_idx(id); return i < 0 ? "?" : ABT.names[i]; }
static void abt_log(const char *why) {
    char b[1200];
    size_t k = 0;
    b[0] = 0;
    for (int i = 0; i < ABT.n && k + 40 < sizeof b; i++)
        k += (size_t)snprintf(b + k, sizeof b - k, "%s%s%s", i ? ", " : "", ab_on(ABT.m_on, ABT.order[i]) ? "" : "-", abt_name(ABT.order[i]));
    LOG("abilities (%s): LV %d, AP %d/%d, %d learned%s: %s", why, abt_lv(), ab_used(ABT.m_on), abt_ap_max(), ABT.n,
        ABT.all ? " (Debug: All Abilities)" : "", ABT.n ? b : "none");
}
// (LoK ab_real_on / ab_real_seen: s323 growth, the Debug Sora Level's stash first)
static abm_t abt_real_on(void) { return ABT.dev ? ABT.dev_on : ABT.all ? ABT.a_on : ABT.m_on; }
static abm_t abt_real_seen(void) { return ABT.dev ? ABT.dev_seen : ABT.all ? ABT.a_seen : ABT.m_seen; }
static void abt_env_save(void) {
#ifdef _WIN32
    char b[200];
    abm_t on = ABT.m_on, seen = ABT.m_seen, aon = ABT.a_on, aseen = ABT.a_seen;
    if (ABT.dev) {   // (s323 growth, LoK: a hot reload resets the test level to Off: the env keeps the real masks under it)
        if (ABT.all) on = seen = 0, aon = ABT.dev_on, aseen = ABT.dev_seen;
        else on = ABT.dev_on, seen = ABT.dev_seen;
    }
    snprintf(b, sizeof b, "v1 on=%llu seen=%llu all=%d aon=%llu aseen=%llu", (unsigned long long)on, (unsigned long long)seen,
             ABT.all, (unsigned long long)aon, (unsigned long long)aseen);
    SetEnvironmentVariableA(ABT_ENV, b);
#endif
}
static bool abt_env_load(void) {
#ifdef _WIN32
    char b[200];
    unsigned long long o, s, ao, as;
    int a;
    DWORD n = GetEnvironmentVariableA(ABT_ENV, b, sizeof b);
    if (!n || n >= sizeof b || sscanf(b, "v1 on=%llu seen=%llu all=%d aon=%llu aseen=%llu", &o, &s, &a, &ao, &as) != 5) return false;
    ABT.m_on = (abm_t)o, ABT.m_seen = (abm_t)s, ABT.all = a != 0, ABT.a_on = (abm_t)ao, ABT.a_seen = (abm_t)as;
    return true;
#else
    return false;
#endif
}
static void abt_changed(void) {   // (a toggle / a learn: the hot-reload env; the sidecar follows the next save commit)
    abt_env_save();
#ifndef ABT_NO_LEVELS
    if (TL.on && !ABT.all) tl_persist_change();
#endif
}
// learn + auto-equip for the level in force (LoK ab_tick's sync); why = log text
static void abt_sync(const char *why) {
    ABT.n = abt_order(ABT.order);
    bool ch = ab_sync(&ABT.m_on, &ABT.m_seen, ABT.order, ABT.n, abt_ap_max());
    ABT.syncs++;
    abt_log(why);
#ifndef ABT_HOST_TEST
    LOG("abilities: combo limits now ground %d air %d finishers %d, Combo Master %s (KH2 base %d / %d / %d)", F_COMBO_GROUND, F_COMBO_AIR,
        F_COMBO_FINISHERS, ab_on(ABT.m_on, AB_COMBO_MASTER) ? "equipped" : "off", KH_COMBO_GROUND, KH_COMBO_AIR, KH_COMBO_FINISHERS);
#endif
    if (ch) abt_changed();
}
// the menu's change (sora_totk_camp.h out.ab_set): the page's new mask, checked again here -> 1 kept, -1 refused
static int abt_menu_set(abm_t on, int id) {
    if (!abt_on()) return -1;
    abm_t learned = ab_mask(ABT.order, ABT.n);
    if ((on & ~learned) || ab_used(on) > abt_ap_max()) {
        ABT.refused++;
        LOG("abilities: menu change refused (%s: not learned or AP short)", abt_name(id));
        return -1;
    }
    ABT.m_on = on, ABT.toggles++;
    LOG("abilities: %s %s (camp), AP %d/%d", abt_name(id), ab_on(on, id) ? "ON" : "OFF", ab_used(on), abt_ap_max());
#ifndef ABT_HOST_TEST
    LOG("abilities: combo limits now ground %d air %d finishers %d", F_COMBO_GROUND, F_COMBO_AIR, F_COMBO_FINISHERS);
#endif
    abt_changed();
    return 1;
}
// the Debug Menu row "All Abilities" (LoK dbm row 4: AB.a_* = the masks under it; on = every row learned + equipped)
static int abt_set_all(int val, const char *why) {
    if (!abt_on()) return 0;
    val = val != 0;
    if (val == ABT.all) return ABT.all;
    if (val) ABT.a_on = ABT.m_on, ABT.a_seen = ABT.m_seen, ABT.m_on = ABT.m_seen = 0, ABT.all = 1;
    else ABT.m_on = ABT.a_on, ABT.m_seen = ABT.a_seen, ABT.all = 0;
    ABT.gen++;
    LOG("dbgmenu: All Abilities %s (%s)", ABT.all ? "ON" : "OFF", why);
    abt_sync(ABT.all ? "Debug: All Abilities" : "Debug: the real ones back");
    ABT.key = -1;
    abt_env_save();
    return ABT.all;
}

// ---- (s323 growth) the Debug Menu's Sora Level (LoK sora_dbgmenu.h dbm_set row 0 + sora_levels.h sl_live_set "devlv" +
// dbm_lv_layer_ / dbm_ab_pause_ / dbm_ab_apply_). Layers as LoK: real (dev_* while the test level is on) <- the test level
// (m_*) <- All Abilities (a_* = the layer under it). The test level's level / story rows start unseen, so the next abt_tick's
// sync learns the ones that level has and equips them in learn order while the AP fits (a real level-up's auto-equip);
// chest rows, form autos and the rest keep their real bits. was / now = the test level before / after (0 = Off)
static abm_t abt_lvmask(void) {   // (LoK dbm_lvmask_) the rows any level of this Dream Weapon column or a story level teaches
    abm_t m = 0;
    for (int r = 0; r < AB_N; r++)
        if (ABT.lvup[r][ABT.dream] >= 1) m |= ab_bit(AB_TAB[r].id);
    if (g_abilfix)
        for (int i = 0; i < AB_STORY_N; i++) m |= ab_bit(AB_STORY[i].id);
    return m & ~(g_abt_chest_mask ? g_abt_chest_mask() : 0);
}
__attribute__((unused)) static void abt_dev_level(int was, int now, const char *why) {   // (sora_totk_growth.h gr_lv_set)
    if (!abt_on()) return;
    int under = ABT.all;   // (dbm_ab_pause_: All Abilities' layer under it back in m_*)
    if (under) ABT.m_on = ABT.a_on, ABT.m_seen = ABT.a_seen, ABT.all = 0;
    if (!was && now) ABT.dev_on = ABT.m_on, ABT.dev_seen = ABT.m_seen, ABT.dev = 1;   // (sl_live_set devlv: the stash)
    if (was && !now) ABT.m_on = ABT.dev_on, ABT.m_seen = ABT.dev_seen, ABT.dev = 0;   // (back to the real masks)
    if (now) {   // (dbm_lv_layer_)
        abm_t m = abt_lvmask();
        ABT.m_on &= ~m, ABT.m_seen &= ~m;
    }
    if (under) ABT.a_on = ABT.m_on, ABT.a_seen = ABT.m_seen, ABT.m_on = ABT.m_seen = 0, ABT.all = 1;   // (dbm_ab_apply_)
    ABT.gen++, ABT.key = -1;
    abt_env_save();
    LOG("abilities: %s (%s)%s", now ? "level abilities for the test level: re-derived from the level table" : "the real masks back",
        why, under ? " (All Abilities stays on over it)" : "");
}

// ---- the levels sidecar fields (sora_totk_levels.h tl_extra_add): the real masks (never the Debug layer, LoK dbg_restore)
static void abt_sc_out(FILE *f) {
    fprintf(f, ",\"ab_on\":%llu,\"ab_seen\":%llu", (unsigned long long)abt_real_on(), (unsigned long long)abt_real_seen());
}
static void abt_sc_in(const char *json, int found, const char *why) {
    const char *o = found ? strstr(json, "\"ab_on\":") : NULL, *s = found ? strstr(json, "\"ab_seen\":") : NULL;
    abm_t on = o ? (abm_t)strtoull(o + 8, NULL, 10) : 0, seen = s ? (abm_t)strtoull(s + 10, NULL, 10) : 0;
    abm_t rows = AB_N >= 64 ? ~(abm_t)0 : ((abm_t)1 << AB_N) - 1;
    on &= rows, seen &= rows;
    if (ABT.dev) {   // (s323 growth, LoK s83b: under the Debug Sora Level the stash = this slot's real masks; the level layer again)
        abm_t m = abt_lvmask();
        ABT.dev_on = on, ABT.dev_seen = seen, on &= ~m, seen &= ~m;
    }
    if (ABT.all) ABT.a_on = on, ABT.a_seen = seen;
    else ABT.m_on = on, ABT.m_seen = seen;
    ABT.loads++, ABT.gen++, ABT.key = -1;
    abt_env_save();
    LOG("abilities: %s: %s (on %#llx seen %#llx); learned + equipped at the next update", why,
        o ? "sidecar keys read" : "no ab_on key: a new game's start (the level's abilities auto-equip)", (unsigned long long)on,
        (unsigned long long)seen);
}

#ifndef ABT_HOST_TEST
// ---- the effects (the hooks; installed by abt_init only with TOTK_SORA_ABIL=1)
static void abt_lim_hook(int *g, int *a, int *f) {
    if (!abt_on()) return;
    ab_limits(ABT.m_on, g, a, f);   // (Negative Combo, Finishing Plus; the Keyblade's own: kbt_combo_lim, s320 fixrev #8)
}
static bool abt_master_hook(void) { return abt_on() && ab_on(ABT.m_on, AB_COMBO_MASTER); }
static int abt_ptya_row(int stat) {
    for (int r = 0; r < AB_N && stat; r++)
        if (ABT.ptya[r] == stat) return r;
    return -1;
}
static bool abt_ptya_baked(const KhPtya *e) {   // its motion + hit windows baked (LoK: a swing that never hits stays out)
    const Mot *m = mot_of(e->motion);
    return m && hit_slot(m->slot);
}
static bool abt_ptya_hook(const KhPtya *e) {   // (LoK ptya_ability_ok, base Sora only: Tears has no forms)
    int r = abt_ptya_row(e->ability);
    return abt_on() && r >= 0 && ab_on(ABT.m_on, AB_TAB[r].id) && abt_ptya_baked(e);
}
static int abt_hit_hook(int kind, int dmg) {   // (LoK ab_finisher_dmg) Combo Boost (kind 1) / Air Combo Boost (kind 2)
    int id = kind == 1 ? AB_COMBO_BOOST : kind == 2 ? AB_AIR_COMBO_BOOST : 0;
    if (!abt_on() || !id || !ab_on(ABT.m_on, id)) return dmg;
    int len = kind == 1 ? F_COMBO_GROUND : F_COMBO_AIR, k = len < A.d74 ? len : A.d74;   // (LoK ab_combo_pct: min(length, d74) x ComboDamageUp)
    int pct = k > 0 ? k * ABT.combo_up : 0, d = ab_boost(dmg, pct);
    ABT.boosts++;
    if (ABT.log) LOG("abilities: %s: finisher +%d%% (d74 %d) dmg %d -> %d", abt_name(id), pct, A.d74, dmg, d);
    return d;
}
static int abt_spell_hook(int spell, int dmg) {   // (LoK spell_hit) Fire / Blizzard / Thunder Boost = rows 14..16
    if (!abt_on() || spell < SPELL_FIRE || spell > SPELL_THUNDER || !ab_on(ABT.m_on, AB_ROW_ID_(14 + spell - SPELL_FIRE))) return dmg;
    int d = ab_boost(dmg, ABT.elem_up);
    ABT.boosts++;
    if (ABT.log) LOG("abilities: %s: +%d%% dmg %d -> %d", abt_name(AB_ROW_ID_(14 + spell - SPELL_FIRE)), ABT.elem_up, dmg, d);
    return d;
}
static uint32_t abt_exp_hook(uint32_t e) {   // (LoK sl_gain's ab_exp: x2 at half life or less, GUESS)
    int32_t life = -1, mx = -1;
    if (!abt_on() || sora_totk_link_life(&life, &mx) != 1 || mx <= 0) return e;
    uint32_t b = ab_exp(ABT.m_on, e, life, mx);
    if (b != e) ABT.boosts++, LOG("abilities: Experience Boost: EXP %u -> %u (life %d/%d)", e, b, life, mx);
    return b;
}
static bool abt_guard_hook(void) { return !abt_on() || !ABT.gate || ab_on(ABT.m_on, AB_GUARD); }
static bool abt_roll_hook(void) { return !abt_on() || (ab_mask(ABT.order, ABT.n) & ab_bit(AB_DODGE_ROLL)) != 0; }   // (LoK roll_learned)
// the rows with an effect here (logged: the page shows them all, as LoK): once, at the first tick (the motions are loaded by then)
static abm_t g_abt_row_works;   // (s322 lokgaps) rows other files give an effect (plimit.h: Combination Boost, row 8)
static void abt_works_find(void) {
    // the limits / boosts / Combo Master above; (s322 abilfx, the main session's gap audit) + the rows other files read by id:
    // Draw 12 / Jackpot 13 (orbs.h PAB_DRAW / PAB_JACKPOT), Item Boost 17 (items.h IT_ITEM_BOOST), Second Chance 19 / Once
    // More 20 (chestabil.h cac_fx_mask), Dodge Roll 50 (abt_roll_hook)
    static const int ROWS[] = {0, 1, 3, 4, 9, 12, 13, 14, 15, 16, 17, 19, 20, 49, 50};
    abm_t w = g_abt_row_works;
    for (size_t i = 0; i < sizeof ROWS / sizeof *ROWS; i++) w |= (abm_t)1 << ROWS[i];
    if (ABT.gate) w |= (abm_t)1 << 25;   // Guard (TOTK_SORA_GUARD_GATE=1 only; LoK: always there; the roll: once learned)
    char b[400] = "";
    for (int k = 0; k < NPTYA; k++) {
        int r = abt_ptya_row(PTYA[k].ability);
        if (r >= 0 && !(w >> r & 1) && abt_ptya_baked(&PTYA[k])) {
            w |= (abm_t)1 << r;
            snprintf(b + strlen(b), sizeof b - strlen(b), "%s%s", *b ? ", " : "", ABT.names[r]);
        }
    }
    ABT.works = w, ABT.works_done = true;
    LOG("abilities: %d of %d rows do something in Tears (the rest show + toggle with no effect, as LoK's page); Action attacks "
        "baked: %s", __builtin_popcountll(w), AB_N, *b ? b : "none");
}
#endif

// ---- entry points
static void abt_init(void) {
    const char *e;
    if ((e = sora_totk_cfg("TOTK_SORA_ABIL")) && *e) ABT.on = *e == '1';
    if ((e = sora_totk_cfg("TOTK_SORA_GUARD_GATE")) && *e) ABT.gate = *e != '0';   // (LoK "set guardgate")
    if ((e = sora_totk_cfg("TOTK_SORA_ABIL_LOG")) && *e) ABT.log = *e == '1';
    if ((e = sora_totk_cfg("TOTK_SORA_APLV")) && *e) ABT.aplv = atoi(e) < 0 ? 0 : atoi(e) > 9 ? 9 : atoi(e);
    if ((e = sora_totk_cfg("TOTK_SORA_DREAM")) && *e) ABT.dream = atoi(e) < 0 || atoi(e) > 2 ? 0 : atoi(e);
    g_chestfirst = 0;   // (Guard / Dodge Roll at their story LV 1; s320 chestabil: TOTK_SORA_CHESTABIL=1 turns LoK's 1 on, sora_totk_chestabil.h)
    if (!ABT.on) {   // (off: nothing read; the menu's Abilities row stays refused)
        LOG("abilities off (TOTK_SORA_ABIL=1 = KH2's abilities + the Abilities page)");
        return;
    }
    e = sora_totk_cfg("TOTK_SORA_ABIL_FILE");
    if (!abt_load(e && *e ? e : ABT_DEFAULT)) {
        LOG("abilities OFF: no ability rows (%s: %s; TOTK_SORA_ABIL_FILE = the installer's sora-data/abilities/kh2_abilities.json)",
            ABT.path, ABT.why);
        ABT.on = 0;
        return;
    }
    ABT.kept = abt_env_load();
    // (s320 fixrev #17) KH2's sstm numbers from the bake (LoK compiled ComboDamageUp 10 / AB_ELEMENT_UP 20 = the fallback)
    ABT.combo_up = (int)(pj_sstm("ComboDamageUp", 10, "Combo Boost / Air Combo Boost") + 0.5);
    ABT.elem_up = (int)(pj_sstm("ElementUp", AB_ELEMENT_UP, "Fire / Blizzard / Thunder Boost") + 0.5);
#ifndef ABT_NO_LEVELS
    tl_extra_add("abilities", abt_sc_out, abt_sc_in);
    g_tl_lv_ability = abt_lv_ability;   // (s320 fixrev #9: the LEVEL UP panel's ability line, LoK SL_LV[lv - 1].ab[dream])
#endif
#ifndef ABT_HOST_TEST
    g_combo_lim_hook = abt_lim_hook, g_combo_master_hook = abt_master_hook, g_ptya_ab_hook = abt_ptya_hook;
    g_hit_dmg_hook = abt_hit_hook, g_spell_dmg_hook = abt_spell_hook, g_tl_exp_hook = abt_exp_hook;
    g_guard_ab_hook = abt_guard_hook, g_roll_ab_hook = abt_roll_hook;
#endif
    LOG("abilities ON: %d rows + %d story rows from %s; Dream Weapon column %d, AP +%d a level, Guard %s; sstm ComboDamageUp %d ElementUp %d; %s", AB_N,
        AB_STORY_N, ABT.path, ABT.dream, ABT.aplv, ABT.gate ? "only while equipped (guardgate 1)" : "always (LoK guardgate 0)", ABT.combo_up, ABT.elem_up,
        ABT.kept ? "state kept over the hot reload" : "state from the save's sidecar at the first world");
}
// every update in the world (after levels_tick): learn + auto-equip when the level / load / Debug layer changed
static void abt_tick(void) {
    if (!abt_on()) return;
#ifndef ABT_HOST_TEST
    if (!ABT.works_done) abt_works_find();
#endif
    // (s320 fixrev #6) the form levels in the key too: a form level-up learns its auto
    int vlv = abt_form_lv(0), wlv = abt_form_lv(1);
    long long key = abt_lv() | ABT.dream << 7 | ABT.all << 9 | (long long)(ABT.gen & 0xffff) << 10 | (long long)(vlv & 0xff) << 26 |
                    (long long)(wlv & 0xff) << 34;
    if (key == ABT.key) return;
    bool first = ABT.key < 0 && !ABT.syncs;
    ABT.key = key;
    abt_sync(first ? (ABT.kept ? "hot reload" : "start") : "level / load");
}
static void abt_unload(void) {
    if (!abt_on()) return;
    abt_env_save();
    LOG("abilities: syncs %u, menu toggles %u, refused %u, sidecar reads %u, boosts %u; AP %d/%d", ABT.syncs, ABT.toggles,
        ABT.refused, ABT.loads, ABT.boosts, ab_used(ABT.m_on), abt_ap_max());
}
#endif   // SORA_TOTK_NO_ABIL
