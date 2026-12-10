// Sora in TotK (Tears of the Keyblade), s320 kbmile: Sora's Keyblades unlock at TotK milestones (USER DECISION s320, the
// mapping of recon/s320/S320_HELPER_MENUB.md). Included once by sora_totk.c after sora_totk_kb.h (kbt_unlock, KBT) and
// sora_totk_levels.h (TL). Game thread (the driver's update).
//
// With TOTK_SORA_KB=1 (sora_totk_kb.h; KB off = this file does nothing) and TOTK_SORA_KB_MILE (default 1): at the world's
// start (after the save slot's sidecar was read: the owned set and the game flags then come from the same save) and every
// TOTK_SORA_KB_MILE_EVERY s (default 5) of world time outside loads, the game's own progress flags are read (no scans:
// ~280 hash lookups through the exe's sora_totk_gdt_u32, runtime/sora_ability_win.c) and every Keyblade a reached
// milestone gives is unlocked with kbt_unlock (its log line "keyblades: X unlocked (TotK milestone: ...)"), KH2's "Get
// Bonus" sound (sfx "bonus_up", LoK's Keyblade panel SE, GUESS) when sfx.bin has it, and (s320 fixrev, review #9; LoK
// sora_unlock.h ul_kb_panel, g_kbpop 1) KH2's level-up panel with the Keyblade's line ("LV. n  Sora" + "<icon><name>!")
// per Keyblade, through the exe's sora_hud_levelup when lvup.bin has its label (else the log line only, as LoK).
// Unlocks go into the owned mask the levels sidecar saves.
//
// The flags (TotK 1.4.3 GameDataList, names VERIFIED: their murmur3 is in the user's romfs GameData/GameDataList; how
// each was found is in recon/s320/S320_HELPER_KBMILE.md):
//   Step_<challenge>   Enum, the quest's current step; values = murmur3(step name); step names = GameDataList's RawValues
//                      of the flag (the challenge rows of RSDB/Challenge.Product.143)
//   DungeonState.Dungeon000..151        Enum Hidden / Appear / Open / Enter / Clear: the 152 shrines
//   ArrivalPointState.CheckPoint000..   Enum Close / Open: the 120 Lightroots (numbers up to 147 with gaps: the ones the
//                                       table has are counted)
//   IsGet.Weapon_Sword_070 (Bool, the Master Sword), IsGameClear (Bool)
// Which step counts as "reached" is a GUESS per milestone (comments below): the step name lists are the game's own.
//
// Rows = the bake's row order (sorabuild ours/kb/alt_main.txt: row = alt - 1), named only in comments (the DLL holds
// no Keyblade names; the log uses the bake's). Kingdom Key (0) + Star Seeker (1) are owned from the start (sora_kb.h).
//
// Settings (sora_totk_cfg): TOTK_SORA_KB_MILE=0 (off: Keyblades only from the start set / the sidecar / Debug),
// TOTK_SORA_KB_MILE_EVERY=<s>, TOTK_SORA_KB_MILE_STEP=<n> (shrines per "rest" Keyblade, default 13 = USER DECISION s320: all 11 by 143 of 152 shrines),
// TOTK_SORA_KB_MILE_LOG=1 (the reads of each check + proof reads of flags our early saves have set),
// TOTK_SORA_KB_MILE_TEST=<flag> TEST AID: pretend one flag reached (a milestone's flag name, e.g. Step_SageOfWind,
// IsGameClear) or shrines=<n> / lightroots=<n>; the unlock is real (sidecar at the next save commit), logged as a test.
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef SORA_TOTK_NO_KB   // (build_driver.sh: no Keyblade rows in this driver: nothing to unlock)
static void kbm_init(void) {}
static void kbm_tick(double t, unsigned wf) { (void)t, (void)wf; }
static void kbm_rest(void) {}
#else

#ifndef SORA_ABIL_API
#define SORA_ABIL_API   // (the exe's prototypes are not used: bound by name in kbm_init)
#endif
#include "../../../runtime/sora_ability.h"   // (SORA_GDT_BOOL / _INT / _ENUM)

// (s320 fixrev #9; LoK ul_kb_panel) one Keyblade unlocked by a milestone: KH2's panel with its item line
static void (*g_kbm_panel_fn)(const TlLevelUp *u);   // (kbm_init: the exe's sora_hud_levelup; NULL = log only)
static unsigned g_kbm_panels;
static void kbm_panel(int row) {
    if (row < 0 || row >= g_kb_n) return;
    int id = (int)KB_TAB[row].id;
    if (!g_kbm_panel_fn) { LOG("keyblades: Keyblade panel: sora_hud_levelup not in this exe"); return; }
    if (!tl_lvup_has_label(TL_LVUP_ABILITY(id))) { LOG("keyblades: Keyblade panel: no label for item %d in lvup.bin: log line only", id); return; }
    TlLevelUp u = {.level = TL.lv < 1 ? 1 : TL.lv > 99 ? 99 : TL.lv, .n_lines = 1, .line = {TL_LVUP_ABILITY(id)}, .name = TL_LVUP_NAME_SORA};
    g_kbm_panel_fn(&u), g_kbm_panels++;
    LOG("keyblades: Keyblade panel for %s (item %d)", KB_TAB[row].name, id);
}

// murmur3 x86_32, seed 0 (the game's GameData key hash: IsGet.Obj_UltraHand = 0x8816dc32, runtime/sora_ability_win.c)
static uint32_t km_mm3(const char *s) {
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
    h ^= (uint32_t)len;
    h ^= h >> 16, h *= 0x85ebca6bu, h ^= h >> 13, h *= 0xc2b2ae35u, h ^= h >> 16;
    return h;
}

enum { KM_STEP, KM_SHRINES, KM_LIGHTROOTS, KM_ALL_SHRINES, KM_ALL_LIGHTROOTS };
#define KM_TAIL 9
typedef struct {
    const char *what;            // the log's words
    int kind;
    const char *flag;            // KM_STEP: the Step_ Enum; else NULL
    const char *tail[KM_TAIL];   // KM_STEP: the steps that count as reached (the step named first and every later one)
    const char *or_bool;         // a Bool that counts too (NULL: none)
    int n;                       // KM_LIGHTROOTS: at least n Open
    int8_t rows[2];              // the Keyblades (-1: none)
} KmMile;

// the user's mapping (s320). GUESS = which step counts; every name is the game's own.
static const KmMile KM_MILES[] = {
    // Main quest after Great Sky Island: "Find Princess Zelda" (LookingForZelda) follows the dive from the island
    {"left the Great Sky Island", KM_STEP, "Step_MainChallenge",
     {"LookingForZelda", "GoToDeepHole", "DefeatMonsterArmy", "DefeatGanon1", "DefeatGanon2", "DefeatBlackDragon", "CatchZelda", "Complete"},
     NULL, 0, {2, 3}},   // Oathkeeper, Oblivion
    // the four Regional Phenomena: the boss is down once the quest asks to touch the secret stone (Lightning: its own
    // DungeonBossDead step); one Keyblade each, in S320_HELPER_MENUB.md's order Wind, Fire, Water, Lightning
    {"Wind Temple boss (Colgera)", KM_STEP, "Step_SageOfWind", {"TouchSecretStone", "Finish", "Complete"}, NULL, 0, {5, -1}},       // Hero's Crest
    {"Fire Temple boss (Marbled Gohma)", KM_STEP, "Step_SageOfFire", {"TouchSecretStone", "Finale", "Complete"}, NULL, 0, {7, -1}}, // Follow the Wind
    {"Water Temple boss (Mucktorok)", KM_STEP, "Step_SageOfZora", {"TouchSecretStone", "Finish", "Complete"}, NULL, 0, {8, -1}},    // Circle of Life
    {"Lightning Temple boss (Queen Gibdo)", KM_STEP, "Step_SageOfGerudo", {"DungeonBossDead", "DungeonEnd", "Complete"}, NULL, 0, {11, -1}}, // Rumbling Rose
    {"Spirit Temple boss", KM_STEP, "Step_SageOfSoul", {"Dungeon_DefeatedBoss", "Complete"}, NULL, 0, {12, -1}},                    // Guardian Soul
    {"Master Sword", KM_STEP, "Step_GetMasterSword", {"Complete"}, "IsGet.Weapon_Sword_070", 0, {24, -1}},                          // Sealing Blade
    {"the Depths: first Lightroot", KM_LIGHTROOTS, NULL, {NULL}, NULL, 1, {25, -1}},                                                 // Guardian Core
    {"all Geoglyphs (The Dragon's Tears)", KM_STEP, "Step_MemoryOfTheDragon", {"Complete"}, NULL, 0, {26, -1}},                     // Silent Princess
    // Ganondorf: the main quest past his second form (DefeatBlackDragon = the dragon after him), or the game's clear flag
    {"Ganondorf", KM_STEP, "Step_MainChallenge", {"DefeatBlackDragon", "CatchZelda", "Complete"}, "IsGameClear", 0, {27, 22}},     // Calamity's Gaze, Two Become One
    {"every shrine", KM_ALL_SHRINES, NULL, {NULL}, NULL, 0, {21, -1}},                                                               // Ultima Weapon
    {"every Lightroot", KM_ALL_LIGHTROOTS, NULL, {NULL}, NULL, 0, {20, -1}},                                                         // Fenrir
    {"Master Kohga (Yiga in the Depths)", KM_STEP, "Step_MinusYiga", {"Complete"}, NULL, 0, {23, -1}},                              // Winner's Proof
    // (s324 bustertears, Legend of Kairi s324 buster sora_unlock.h: 40 shrines, user s324) Buster Sword: row 28 exists only with
    // TOTK_SORA_KBBUSTER=1 (sora_totk_kb.h; off = no row 28 = this line unlocks nothing)
    {"40 shrines", KM_SHRINES, NULL, {NULL}, NULL, 40, {28, -1}},                                                                   // Buster Sword
};
#define KM_N ((int)(sizeof KM_MILES / sizeof KM_MILES[0]))
#define KM_SHRINE_N 152
#define KM_ROOT_MAX 200   // ArrivalPointState.CheckPoint000..199 tried; the table has 120 of them (up to 147)
#define KM_MIN_ALL 100    // "every shrine / Lightroot" needs at least this many found (a half-read table never counts)

static struct {
    int on, log, every, step;
    uint32_t (*u32)(int, uint32_t, uint32_t *);   // exe sora_totk_gdt_u32 (NULL: an exe without it: off)
    // TEST AID (TOTK_SORA_KB_MILE_TEST)
    char test[64];
    uint32_t test_hash;
    int test_shrines, test_roots;
    // the flag tables
    uint32_t step_h[KM_N], tail_h[KM_N][KM_TAIL], or_h[KM_N];
    uint32_t shrine_h[KM_SHRINE_N], root_h[KM_ROOT_MAX];
    uint8_t shrine_ok[KM_SHRINE_N], root_ok[KM_ROOT_MAX];   // 1 = the table has it (resolved at the first good check)
    int resolved, n_shrine, n_root;
    uint32_t h_clear, h_open, st_h[5];
    // the schedule
    double next, last_t, first_t;
    unsigned loads_seen;
    bool armed, said_wait;
    const char *why;   // the next check's reason (world start / a load)
    unsigned checks, unlocks, fails;
    int8_t rest[KB_CAP];   // the rows no milestone names, in row order (the shrine steps')
    int n_rest;
} KM = {.every = 5, .step = 13, .next = -1, .first_t = -1, .test_shrines = -1, .test_roots = -1};
#define KM_WAIT_S 20.0

static const char *const KM_ST[5] = {"Hidden", "Appear", "Open", "Enter", "Clear"};   // DungeonState's values

static void kbm_init(void) {
    const char *e;
    KM.on = 1;
    if ((e = sora_totk_cfg("TOTK_SORA_KB_MILE")) && *e) KM.on = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_KB_MILE_LOG")) && *e) KM.log = *e == '1';
    if ((e = sora_totk_cfg("TOTK_SORA_KB_MILE_EVERY")) && *e) KM.every = atoi(e) < 1 ? 1 : atoi(e) > 600 ? 600 : atoi(e);
    if ((e = sora_totk_cfg("TOTK_SORA_KB_MILE_STEP")) && *e) KM.step = atoi(e) < 1 ? 1 : atoi(e) > KM_SHRINE_N ? KM_SHRINE_N : atoi(e);
    if ((e = sora_totk_cfg("TOTK_SORA_KB_MILE_TEST")) && *e) {
        snprintf(KM.test, sizeof KM.test, "%s", e);
        if (!strncmp(e, "shrines=", 8)) KM.test_shrines = atoi(e + 8);
        else if (!strncmp(e, "lightroots=", 11)) KM.test_roots = atoi(e + 11);
        else KM.test_hash = km_mm3(e);
    }
    if (!kbt_on()) return;   // (sora_totk_kb.h logged why; KB off = nothing here)
    if (!KM.on) { LOG("keyblades: milestones OFF (TOTK_SORA_KB_MILE=0): the start set, the sidecar and the Debug row only"); return; }
#if !defined(KBM_HOST_TEST)
    KM.u32 = (uint32_t (*)(int, uint32_t, uint32_t *))(void *)GetProcAddress(GetModuleHandleA(NULL), "sora_totk_gdt_u32");
    g_kbm_panel_fn = (void (*)(const TlLevelUp *))(void *)GetProcAddress(GetModuleHandleA(NULL), "sora_hud_levelup");   // (s320 fixrev #9)
#endif
    if (!KM.u32) {
        KM.on = 0;
        LOG("keyblades: milestones OFF: the exe lacks sora_totk_gdt_u32 (an older totk.exe)");
        return;
    }
    for (int i = 0; i < KM_N; i++) {
        KM.step_h[i] = KM_MILES[i].flag ? km_mm3(KM_MILES[i].flag) : 0;
        KM.or_h[i] = KM_MILES[i].or_bool ? km_mm3(KM_MILES[i].or_bool) : 0;
        for (int k = 0; k < KM_TAIL; k++) KM.tail_h[i][k] = KM_MILES[i].tail[k] ? km_mm3(KM_MILES[i].tail[k]) : 0;
    }
    char b[64];
    for (int i = 0; i < KM_SHRINE_N; i++) snprintf(b, sizeof b, "DungeonState.Dungeon%03d", i), KM.shrine_h[i] = km_mm3(b);
    for (int i = 0; i < KM_ROOT_MAX; i++) snprintf(b, sizeof b, "ArrivalPointState.CheckPoint%03d", i), KM.root_h[i] = km_mm3(b);
    KM.h_clear = km_mm3("Clear"), KM.h_open = km_mm3("Open");
    for (int s = 0; s < 5; s++) KM.st_h[s] = km_mm3(KM_ST[s]);
    // the rest (every TOTK_SORA_KB_MILE_STEP shrines the next one): rows 2.. that no milestone names, in row order
    uint64_t named = 3;   // (rows 0 + 1: owned from the start)
    for (int i = 0; i < KM_N; i++)
        for (int r = 0; r < 2; r++)
            if (KM_MILES[i].rows[r] >= 0) named |= 1ull << KM_MILES[i].rows[r];
    KM.n_rest = 0;
    for (int r = 0; r < g_kb_n && r < KB_CAP; r++)
        if (!(named >> r & 1)) KM.rest[KM.n_rest++] = (int8_t)r;
    LOG("keyblades: milestones ON: %d TotK milestones + 1 Keyblade per %d shrines (%d rows: %d reachable with %d shrines), check "
        "every %d s of world time%s%s", KM_N, KM.step, KM.n_rest, KM_SHRINE_N / KM.step < KM.n_rest ? KM_SHRINE_N / KM.step : KM.n_rest,
        KM_SHRINE_N, KM.every, KM.test[0] ? "; TEST AID TOTK_SORA_KB_MILE_TEST=" : "", KM.test);
}

static int km_read(int type, uint32_t h, uint32_t *v) { return h && KM.u32 && KM.u32(type, h, v); }
static const char *km_step_name(int i, uint32_t v, char *b, size_t n) {   // a Step_ value's name, when it is one we know
    if (v == km_mm3("NotReady")) return "NotReady";
    if (v == km_mm3("Ready")) return "Ready";
    for (int j = 0; j < KM_N; j++)   // (any milestone on the same flag: Step_MainChallenge has two)
        for (int k = 0; KM.step_h[j] == KM.step_h[i] && k < KM_TAIL; k++)
            if (KM_MILES[j].tail[k] && v == KM.tail_h[j][k]) return KM_MILES[j].tail[k];
    snprintf(b, n, "0x%08x", v);
    return b;
}

// one check: the counts, every milestone, the unlocks. 1 = the GameData tables were read.
static int kbm_check(const char *why) {
    char b[80];
    uint32_t v;
    // shrines + Lightroots (resolve once which names the tables have: 152 + 120 on 1.4.3)
    if (!KM.resolved) {
        KM.n_shrine = KM.n_root = 0;
        for (int i = 0; i < KM_SHRINE_N; i++) KM.n_shrine += KM.shrine_ok[i] = (uint8_t)km_read(SORA_GDT_ENUM, KM.shrine_h[i], &v);
        for (int i = 0; i < KM_ROOT_MAX; i++) KM.n_root += KM.root_ok[i] = (uint8_t)km_read(SORA_GDT_ENUM, KM.root_h[i], &v);
        if (!KM.n_shrine && !KM.n_root) {
            if (!KM.fails++) LOG("keyblades: milestones: GameData not readable yet (%s): next check later", why);
            return 0;
        }
        KM.resolved = 1;
        LOG("keyblades: milestones: GameData found %d shrine flags (DungeonState.*), %d Lightroot flags (ArrivalPointState.*)",
            KM.n_shrine, KM.n_root);
    }
    int st[5] = {0}, clear = 0, open = 0;
    for (int i = 0; i < KM_SHRINE_N; i++) {
        if (!KM.shrine_ok[i] || !km_read(SORA_GDT_ENUM, KM.shrine_h[i], &v)) continue;
        for (int s = 0; s < 5; s++) st[s] += v == KM.st_h[s];
        clear += v == KM.h_clear;
    }
    for (int i = 0; i < KM_ROOT_MAX; i++)
        if (KM.root_ok[i] && km_read(SORA_GDT_ENUM, KM.root_h[i], &v)) open += v == KM.h_open;
    int clear_real = clear, open_real = open;
    if (KM.test_shrines >= 0) clear = KM.test_shrines;
    if (KM.test_roots >= 0) open = KM.test_roots;
    KM.checks++;
    char line[700];
    int ln = snprintf(line, sizeof line, "shrines Clear %d of %d (Hidden %d Appear %d Open %d Enter %d), Lightroots Open %d of %d",
                      clear_real, KM.n_shrine, st[0], st[1], st[2], st[3], open_real, KM.n_root);
    int before = KM.unlocks;
    for (int i = 0; i < KM_N; i++) {
        const KmMile *m = &KM_MILES[i];
        bool reached = false, test = false;
        char what[200];
        if (m->kind == KM_STEP) {
            uint32_t sv = 0, bv = 0;
            int got = km_read(SORA_GDT_ENUM, KM.step_h[i], &sv), gotb = km_read(SORA_GDT_BOOL, KM.or_h[i], &bv);
            for (int k = 0; got && k < KM_TAIL; k++) reached |= KM.tail_h[i][k] && sv == KM.tail_h[i][k];
            reached |= gotb && bv;
            if (KM.test_hash && (KM.test_hash == KM.step_h[i] || KM.test_hash == KM.or_h[i])) reached = test = true;
            snprintf(what, sizeof what, "%s = %s%s%s%s", m->flag, got ? km_step_name(i, sv, b, sizeof b) : "NOT FOUND",
                     m->or_bool ? ", " : "", m->or_bool ? m->or_bool : "", m->or_bool ? (gotb ? (bv ? " = 1" : " = 0") : " NOT FOUND") : "");
            bool dup = false;   // (the check line names each flag once)
            for (int j = 0; j < i; j++) dup |= KM.step_h[j] == KM.step_h[i];
            if (!dup && ln < (int)sizeof line - 1)
                ln += snprintf(line + ln, sizeof line - ln, "; %s %s", m->flag + 5, got ? km_step_name(i, sv, b, sizeof b) : "?");
        } else if (m->kind == KM_SHRINES) {   // (s324: at least n shrines Clear, the same count as the 1-per-step rest)
            reached = clear >= m->n, test = reached && clear_real < m->n;
            snprintf(what, sizeof what, "shrines Clear %d (>= %d)", clear, m->n);
        } else if (m->kind == KM_LIGHTROOTS) {
            reached = open >= m->n, test = reached && open_real < m->n;
            snprintf(what, sizeof what, "Lightroots Open %d (>= %d)", open, m->n);
        } else if (m->kind == KM_ALL_SHRINES) {
            reached = KM.n_shrine >= KM_MIN_ALL && clear >= KM.n_shrine, test = reached && clear_real < KM.n_shrine;
            snprintf(what, sizeof what, "shrines Clear %d of %d", clear, KM.n_shrine);
        } else {
            reached = KM.n_root >= KM_MIN_ALL && open >= KM.n_root, test = reached && open_real < KM.n_root;
            snprintf(what, sizeof what, "Lightroots Open %d of %d", open, KM.n_root);
        }
        for (int r = 0; reached && r < 2; r++) {
            if (m->rows[r] < 0 || m->rows[r] >= g_kb_n) continue;
            char w[300];
            snprintf(w, sizeof w, "%sTotK milestone: %s, %s", test ? "TEST AID " : "", m->what, what);
            if (kbt_unlock(m->rows[r], w) > 0) KM.unlocks++, kbm_panel(m->rows[r]);
        }
    }
    // every KM.step shrines: the next of the rest
    int nstep = clear / KM.step;
    for (int s = 0; s < nstep && s < KM.n_rest; s++) {
        char w[200];
        snprintf(w, sizeof w, "%sTotK milestone: %d shrines (Clear %d)", KM.test_shrines >= 0 ? "TEST AID " : "", (s + 1) * KM.step, clear);
        if (kbt_unlock(KM.rest[s], w) > 0) KM.unlocks++, kbm_panel(KM.rest[s]);
    }
    int got = KM.unlocks - before;
    int se = -1;
#ifndef KBM_HOST_TEST
    if (got && sora_sfx_id("bonus_up") >= 0) se = sora_sfx_event("bonus_up", 1.0f);   // (LoK's Keyblade panel SE, GUESS; the panels: kbm_panel)
#endif
    if (KM.log || KM.checks == 1 || got)
        LOG("keyblades: milestones check %u (%s): %s; %d unlocked now%s, owned 0x%x", KM.checks, why, line, got,
            got ? (se >= 0 ? " (SE bonus_up)" : " (no SE: sfx.bin lacks bonus_up)") : "", kb_own_fix(KBT.own, KBT.kb));
    if (KM.log) {   // proof reads: flags our early saves have set / not set (tk_sky_1201: 1, -1, 0)
        uint32_t a = 0, h = 0, u = 0;
        int ga = km_read(SORA_GDT_BOOL, km_mm3("Opening_SwordGlow"), &a), gh = km_read(SORA_GDT_INT, km_mm3("OutsideOwnedHorseIndex"), &h),
            gu = km_read(SORA_GDT_BOOL, km_mm3("IsGet.Obj_UltraHand"), &u);
        LOG("keyblades: milestones proof reads: Bool Opening_SwordGlow %s%d, Int OutsideOwnedHorseIndex %s%d, Bool IsGet.Obj_UltraHand %s%d",
            ga ? "" : "NOT FOUND ", (int)a, gh ? "" : "NOT FOUND ", (int)(int32_t)h, gu ? "" : "NOT FOUND ", (int)u);
    }
    return 1;
}

// every driver update while Link is in the world (t = the world clock, wf = sora_totk_world_flags: bit 2 loading)
static void kbm_tick(double t, unsigned wf) {
    if (!KM.on || !kbt_on()) return;
    if (t < KM.last_t - 0.5) KM.armed = false;   // (the clock went back: a load)
    KM.last_t = t;
    if (wf & 2) return;   // (loading: GameData may be the old save's)
    // the owned set must be this save's first (its sidecar is read at the first world / a load: sora_totk_levels.h); levels
    // off or the hot reload's kept state = ready at once
    if (KM.first_t < 0 || t < KM.first_t) KM.first_t = t;
#ifndef KBT_NO_LEVELS
    // (a levels build whose slot read never comes: after KM_WAIT_S s of world time the check runs on the start set)
    bool ready = KBT.kept || !TL.on || KBT.loads > 0 || t - KM.first_t > KM_WAIT_S;
#else
    bool ready = true;
#endif
    if (!ready) {
        if (!KM.said_wait) KM.said_wait = true, LOG("keyblades: milestones wait for the save slot's sidecar (levels) before the first check");
        return;
    }
    const char *why = KM.checks ? "every few s" : "world start";
    if (KBT.loads != KM.loads_seen) KM.loads_seen = KBT.loads, KM.armed = false, why = "a load read the sidecar";
    if (!KM.armed) KM.armed = true, KM.next = t + 1.0, KM.why = KM.checks ? why : "world start";
    if (t < KM.next) return;
    KM.next = t + KM.every;
    kbm_check(KM.why ? KM.why : "every few s");
    KM.why = NULL;
}

static void kbm_rest(void) { KM.armed = false; }   // (no world: the next world checks again 1 s in)
#endif   // SORA_TOTK_NO_KB
