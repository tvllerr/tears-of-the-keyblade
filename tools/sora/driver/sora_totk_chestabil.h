// Sora in TotK (Tears of the Keyblade), s320 chestabil (LOKPLAN W2 step 1): TotK's treasure chests teach Sora KH2 support
// abilities, ported from Legend of Kairi's runtime/sora_chestabil.h (sw-a41; recon S102 / S105-S107) as it is. Included once
// by sora_totk.c after sora_totk_abil.h (it uses ABT / abt_sync / abt_changed, the levels sidecar hook tl_extra_add, the
// LEVEL UP panel g_tl_lvup_fn). Game thread only.
//
// Counting (LoK: every chest the save has opened counts, also the ones opened before the mod; a chest is never counted
// twice; nothing needs the "item got" moment): the chests are read from TotK's own game data. Every field chest (TBox_*)
// has its instance Hash as a Bool64bitKey entry of GameDataList (recon/s320 R7: 1406 of 1406; GUESS: 1 = opened). The
// list of those hashes is NOT compiled in: the installer reads it from the player's own romfs (tools/sora/installer/
// chests.py -> sora-data/world/totk_chests.txt, "TKCH 1"), the launcher points TOTK_SORA_CHESTS_FILE at it; else
// <exe dir>/sora-data/world/totk_chests.txt, else the dev copy D:/SoraBotW/data/world/totk_chests.txt. The 166 shrine
// chests are not in Bool64bitKey (LOKPLAN Q10). (s324 chests2, gapaudit K1) They are GameData Struct "IsTreasureBoxOpen"
// (murmur3 0xce0c4dfe, 222 members: the 166 shrine chests + 55 TBox_Dungeon_* chests outside the shrines + 1 more): member =
// murmur3 of the chest's instance Hash in decimal, its value = the Bool "IsTreasureBoxOpen.<decimal Hash>" (murmur3 of that
// name: VERIFIED for 166 of 166 against GameDataList.Product.140; the Bool's ResetType 80 = the field chests' Bool64bitKey
// one). LoK counts its shrine chests too (CDungeon_TBox_*). TOTK_SORA_CHESTSHRINE=1 (default 1 = LoK, since the s324 live
// PASS): a list row counts as open when its Bool64bitKey OR that Bool is set, and the list's "SmallDungeon" rows (chests.py
// since s324) are kept; 0 = exactly as before (SmallDungeon rows left out, Bool64bitKey only). Bool 1 = opened: the saves
// agree (tk_dl_para / _rito / _towers, all past the Great Sky Island: exactly In-isa Shrine's small-key chest; tk_dl_100: 106
// shrine chests; the early Sky Island saves: none). The 11 TBox_Dungeon_* field chests open in tk_dl_100 have their Bool set
// but NOT their Bool64bitKey (live: 429 -> 546 = +106 +11), so the Bool is those chests' real store too.
// The read: the exe's sora_totk_gdt_b64 (runtime/sora_ability_win.c, a read-only binary search of GameDataMgr's sorted
// Bool64bitKey array, the getter main+0x2ab6d34's own walk). LoK's sweep pace: CH_PER_UPDATE keys an update, one full
// sweep, then CH_EVERY world seconds of rest.
//
// Rewards (LoK, unchanged): reward k comes at CA_T[k - 1] chests (LoK sora_chestabil_core.h) opened (1, 3, 6, 10, 15, ...), and with chestfirst one
// more at 2 chests (1, 2, 3, 6, 10, ...). Each reward = the next pool ability Sora does not know yet: Guard first (chestfirst),
// then LoK's CA_FIRST order (Second Chance, Once More, Leaf Bracer, Magic Lock-On, Draw, Jackpot, Item Boost, Damage
// Control, Defender, Drive Converter), then the other support rows (kind 0) in table order. Tears names them by ROW of the
// installer's ability bake (sora_totk_abil.h: no KH2 id compiled in; LoK's AB_TAB rows 19 20 10 11 12 13 17 22 18 21 =
// KH2 items 415 416 402 403 405 406 411 542 414 540). Given rewards = the chest mask's popcount; the chest mask is saved in
// the save slot's levels sidecar ("chest_mask", LoK's sidecar name) and is learned after the level ones (LoK ab_order:
// sora_totk_abil.h's g_abt_chest_mask hook). Rewards are given only after a whole sweep that started after the slot's
// sidecar was read (LoK UL.synced: a load never gives abilities for the last world's chests). The first 4 of a sweep get
// KH2's panel ("LV. n Sora" + "<icon><name>!", the exe's sora_hud_levelup) + LoK's "bonus_up" SE, the rest the log.
// chestfirst (LoK sora_abil.h g_chestfirst 1, user s110): chest #1 = Guard; without a chest the story teaches Guard at
// LV 10 (CHESTFIRST_LV); the Dodge Roll is learned once TotK's paraglider is (LoK IsGet_PlayerStole2 -> Tears
// IsGet.Parasail, recon/s320 R11, g_ab_glider). It switches on at the first sweep that read the chests (no list / an old
// exe = never: Guard and the roll stay at LV 1 as before, the abilities line says why).
//
// Effects (LoK chestfx, default 1): Second Chance / Once More with KH2's rules, clamped in the exe (runtime/sora_hit_win.c
// survive_clamp, LoK's linkpos.c survive_clamp) before TotK takes Link's life: every player update this arms the mask of
// the equipped ones (sora_totk_survive_set), and logs each save the exe reports (sora_totk_survive_count). The other chest
// abilities are only learnable (as LoK: the Abilities page lists them).
//
// Settings (sora_totk_cfg: env, else totk.ini without TOTK_): TOTK_SORA_CHESTABIL=1 (default 1 since s321, LoK's default 1; 0 = exactly as before: no reads, Guard / Dodge Roll at LV 1, no clamp),
// TOTK_SORA_CHESTSHRINE=0 (s324, default 1: 0 = the shrine chests do not count, as before s324),
// TOTK_SORA_CHESTFX=0 (no Second Chance / Once More), TOTK_SORA_CHESTFIRST=0 (LoK's "set chestfirst 0": chest #1 =
// Second Chance, Guard + the roll at LV 1), TOTK_SORA_CHESTLOG=1 (a line every sweep), TOTK_SORA_CHESTFAKE=<n> (test aid:
// pretend n chests are open; LoK chestfake), TOTK_SORA_CHESTS_FILE=<path> (0 = no list = no chests).
// Needs TOTK_SORA_ABIL=1 and TOTK_SORA_LEVELS (the sidecar); either off = chest abilities off (one line).
// Not ported (LoK live one-shots, no live file in Tears): chestgive, chestreset.
// (s321 share2) The rules (CA_T, the pool + its order by ROW, the next reward, rewards for a count, Guard's room, the re-deal
// test, the clamp mask) are LoK's own runtime/sora_chestabil_core.h, compiled from SORA_BOTW_SRC through -I (no copy here;
// recon/s321/S321_HELPER_SHARE2.md). chestfirst stays Tears' setting (TOTK_SORA_CHESTFIRST, default 0, user s321), passed in.
// Tears' behaviour unchanged: chestabil_test.c runs this file side by side with the pinned s320 file (chestabil_old_s320.inc).
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h>
#endif

// (s321 m1, sora_totk_mickey.h mk_surv_or: Mickey's mask 4 ORed into the clamp, LoK ca_survive | mk_survive_mask; NULL = none)
static int (*g_ca_surv_or)(void);
#ifdef SORA_TOTK_NO_ABIL   // (build_driver.sh against a Sora in BotW tree without the menuc hook: no abilities, so no chests)
static void cht_init(void) { LOG("[chestabil] not in this driver (no abilities: built without the s320 menuc hook)"); }
static void cht_tick(double t, unsigned wf) { (void)t, (void)wf; }
static void cht_rest(void) {}
static void cht_unload(void) {}
#else
#include "sora_chestabil_core.h"   // (s321 share2: LoK's rules, sw-a41 runtime/)

#define CH_ENV "SORA_TOTK_CA_STATE"
#define CH_DEV_FILE "D:/SoraBotW/data/world/totk_chests.txt"
#define CH_MAX 8192            // chests in the list (TotK 1.4.3: 1406)
#define CH_PER_UPDATE CA_PER_FRAME   // keys read an update (LoK's, 32)
#define CH_EVERY CA_EVERY            // world s between sweeps (LoK's, 3)
#define CH_PARASAIL 0x3ab92852u   // murmur3("IsGet.Parasail"), Bool (recon/s320 R11: TotK's paraglider)
#define CH_AREAS 8
#define CH_SHRINE_AREA "SmallDungeon"   // (s324 chests2) chests.py's area of the shrine chests (Banc/SmallDungeon)
#define CH_OPEN_STRUCT "IsTreasureBoxOpen"   // (s324 chests2) GameData Struct 0xce0c4dfe; Bool "IsTreasureBoxOpen.<decimal Hash>"

typedef int (*ChB64Fn)(uint64_t key, int *v);
typedef int (*ChU32Fn)(int type, uint32_t hash, uint32_t *v);
static struct {
    int on, fx, first, log, fake;     // keys (fake < 0 = the real count)
    int shrine;                       // (s324 chests2) TOTK_SORA_CHESTSHRINE: the IsTreasureBoxOpen Bools count too
    // the list
    uint64_t *hash;
    uint8_t *area;
    uint32_t *bh;                     // (s324 chests2, shrine on) per row: murmur3("IsTreasureBoxOpen.<decimal Hash>"); NULL = off
    int n_skip;                       // (s324 chests2, shrine off) SmallDungeon rows left out
    int n, n_area;
    char area_name[CH_AREAS][16];
    int area_n[CH_AREAS];
    char path[400];
    // the sweep
    int i, open, found, last_open, last_found, last_want;
    int open1, last_open1;            // (CHESTLOG) the list index of the sweep's first open chest (-1 = none)
    double next;
    bool have;                        // a whole sweep done since the last (re)start
    bool synced;                      // a whole sweep done after the slot's sidecar was read (LoK UL.synced)
    bool loaded;                      // the sidecar was read (or the hot reload kept the state)
    bool first_on;                    // chestfirst switched on (the first sweep that read the chests)
    unsigned sweeps;
    // the chest abilities (LoK CA.mask: bit = row)
    abm_t mask;
    // the exe
    ChB64Fn b64;
    ChU32Fn u32;
    void (*surv_set)(int mask);
    int (*surv_count)(int *what);
    int surv_seen;
    unsigned given, popups, none_said;
} CH = {.on = 1, .fx = 1, .first = 0, .fake = -1, .shrine = 1};   // (user s321: ON, roll at LV 1 = LoK's "chestfirst 0"; s324 chests2: shrine chests ON after the live PASS, LoK)

// ---- the chest list (TKCH 1: '#' lines, then "<16 hex> <area>" per line)
static int ch_area_idx(const char *s, size_t n) {
    if (n >= sizeof CH.area_name[0]) n = sizeof CH.area_name[0] - 1;
    for (int k = 0; k < CH.n_area; k++)
        if (strlen(CH.area_name[k]) == n && !memcmp(CH.area_name[k], s, n)) return k;
    if (CH.n_area >= CH_AREAS) return CH_AREAS - 1;
    memcpy(CH.area_name[CH.n_area], s, n), CH.area_name[CH.n_area][n] = 0;
    return CH.n_area++;
}
static void ch_list_free(void) {
    free(CH.hash), free(CH.area), free(CH.bh);
    CH.hash = NULL, CH.area = NULL, CH.bh = NULL, CH.n = CH.n_area = CH.n_skip = 0;
    memset(CH.area_n, 0, sizeof CH.area_n);
}
// (s324 chests2) murmur3_32, seed 0 (GameData's name hash; = sora_totk_kbmile.h km_mm3, kept here so the host test needs no kbmile)
static uint32_t ch_mm3(const char *s) {
    const uint8_t *p = (const uint8_t *)s;
    size_t n = strlen(s);
    uint32_t h = 0, k;
    size_t i = 0;
    for (; i + 4 <= n; i += 4) {
        k = (uint32_t)p[i] | (uint32_t)p[i + 1] << 8 | (uint32_t)p[i + 2] << 16 | (uint32_t)p[i + 3] << 24;
        k *= 0xcc9e2d51u, k = k << 15 | k >> 17, k *= 0x1b873593u;
        h ^= k, h = h << 13 | h >> 19, h = h * 5 + 0xe6546b64u;
    }
    k = 0;
    size_t r = n & 3;
    if (r == 3) k ^= (uint32_t)p[i + 2] << 16;
    if (r >= 2) k ^= (uint32_t)p[i + 1] << 8;
    if (r >= 1) k ^= p[i], k *= 0xcc9e2d51u, k = k << 15 | k >> 17, k *= 0x1b873593u, h ^= k;
    h ^= (uint32_t)n;
    h ^= h >> 16, h *= 0x85ebca6bu, h ^= h >> 13, h *= 0xc2b2ae35u, h ^= h >> 16;
    return h;
}
static int ch_shrine_rows(void) {   // the list's SmallDungeon rows
    for (int k = 0; k < CH.n_area; k++)
        if (!strcmp(CH.area_name[k], CH_SHRINE_AREA)) return CH.area_n[k];
    return 0;
}
static uint32_t ch_open_bool(uint64_t hash) {   // the Bool "IsTreasureBoxOpen.<decimal Hash>" of one chest
    char s[48];
    snprintf(s, sizeof s, CH_OPEN_STRUCT ".%llu", (unsigned long long)hash);
    return ch_mm3(s);
}
// -> the count (0 = none), -1 = not a TKCH 1 file / a bad line
static int ch_list_parse(const char *b) {
    ch_list_free();
    if (strncmp(b, "# TKCH 1", 8)) return -1;
    CH.hash = (uint64_t *)malloc(sizeof(uint64_t) * CH_MAX), CH.area = (uint8_t *)malloc(CH_MAX);
    if (CH.shrine) CH.bh = (uint32_t *)malloc(sizeof(uint32_t) * CH_MAX);
    if (!CH.hash || !CH.area || (CH.shrine && !CH.bh)) { ch_list_free(); return -1; }
    for (const char *p = b; *p;) {
        const char *e = p + strcspn(p, "\r\n");
        if (*p != '#' && e > p) {
            char *x;
            uint64_t h = strtoull(p, &x, 16);
            if (x != p + 16 || (*x != '\t' && *x != ' ') || !h || CH.n >= CH_MAX) { ch_list_free(); return -1; }
            while (*x == '\t' || *x == ' ') x++;
            size_t an = (size_t)(e - x);
            if (!CH.shrine && an == sizeof CH_SHRINE_AREA - 1 && !memcmp(x, CH_SHRINE_AREA, an)) {   // (s324: key off = as before)
                CH.n_skip++;
            } else {
                int a = ch_area_idx(x, an);
                if (CH.bh) CH.bh[CH.n] = ch_open_bool(h);
                CH.hash[CH.n] = h, CH.area[CH.n] = (uint8_t)a, CH.area_n[a]++, CH.n++;
            }
        }
        p = e;
        while (*p == '\r' || *p == '\n') p++;
    }
    return CH.n;
}
static void ch_list_load(void) {
    char cand[3][400];
    int nc = 0;
    const char *e = sora_totk_cfg("TOTK_SORA_CHESTS_FILE");
    if (e && !strcmp(e, "0")) { snprintf(CH.path, sizeof CH.path, "none (TOTK_SORA_CHESTS_FILE=0)"); return; }
    if (e && *e) snprintf(cand[nc++], sizeof cand[0], "%s", e);
#ifdef _WIN32
    char exe[MAX_PATH];
    DWORD k = GetModuleFileNameA(NULL, exe, sizeof exe);
    if (k > 0 && k < sizeof exe) {
        char *s = strrchr(exe, '\\'), *s2 = strrchr(exe, '/');
        if (s2 > s) s = s2;
        if (s) *s = 0, snprintf(cand[nc++], sizeof cand[0], "%s/sora-data/world/totk_chests.txt", exe);
    }
#endif
    snprintf(cand[nc++], sizeof cand[0], "%s", CH_DEV_FILE);
    for (int c = 0; c < nc; c++) {
        FILE *f = fopen(cand[c], "rb");
        if (!f) continue;
        char *buf = (char *)malloc(512 * 1024);
        size_t n = buf ? fread(buf, 1, 512 * 1024 - 1, f) : 0;
        fclose(f);
        int got = -1;
        if (buf) buf[n] = 0, got = ch_list_parse(buf);
        free(buf);
        if (got > 0) { snprintf(CH.path, sizeof CH.path, "%s", cand[c]); return; }
        LOG("[chestabil] %s: %s", cand[c], got < 0 ? "not a chest list (TKCH 1)" : "no chests in it");
    }
    snprintf(CH.path, sizeof CH.path, "no chest list (%s%s)", e && *e ? e : "TOTK_SORA_CHESTS_FILE unset", e && *e ? " missing" : "");
}

// ---- the hot reload keeps the state (as ABT / TL)
static void ch_env_save(void) {
#ifdef _WIN32
    char b[160];
    snprintf(b, sizeof b, "v1 mask=%llu synced=%d loaded=%d first=%d glider=%d", (unsigned long long)CH.mask, CH.synced, CH.loaded,
             CH.first_on, g_ab_glider);
    SetEnvironmentVariableA(CH_ENV, b);
#endif
}
static bool ch_env_load(void) {
#ifdef _WIN32
    char b[160];
    unsigned long long m;
    int s, l, f, g;
    DWORD n = GetEnvironmentVariableA(CH_ENV, b, sizeof b);
    if (!n || n >= sizeof b || sscanf(b, "v1 mask=%llu synced=%d loaded=%d first=%d glider=%d", &m, &s, &l, &f, &g) != 5) return false;
    CH.mask = (abm_t)m, CH.synced = s != 0, CH.loaded = l != 0, CH.first_on = f != 0, g_ab_glider = g != 0;
    if (CH.first_on) g_chestfirst = 1;
    return true;
#else
    return false;
#endif
}

// ---- the pool (LoK ca_next: sora_chestabil_core.h cac_next)
static int ch_next(void) {   // the next pool id not learned yet and not given by a chest yet (0 = the pool is empty)
    return cac_next(ab_mask(ABT.order, ABT.n) | CH.mask, g_chestfirst);
}
static abm_t ch_mask_hook(void) { return CH.on ? CH.mask : 0; }   // (sora_totk_abil.h abt_order: after the level ones)

static void ch_popup(int id) {   // (LoK ca_popup: KH2's LEVEL UP panel with the ability's line + "bonus_up")
    if (!g_tl_lvup_fn) { LOG("[chestabil] popup: sora_hud_levelup not in this exe: log line only"); return; }
    if (!tl_lvup_has_label(TL_LVUP_ABILITY(id))) { LOG("[chestabil] popup: no label for %s in lvup.bin: log line only", abt_name(id)); return; }
    TlLevelUp u = {.level = TL.lv < 1 ? 1 : TL.lv > 99 ? 99 : TL.lv, .n_lines = 1, .line = {TL_LVUP_ABILITY(id)}, .name = TL_LVUP_NAME_SORA};
    g_tl_lvup_fn(&u);
    CH.popups++;
    int se = -1;
#ifndef CHT_HOST_TEST
    if (sora_sfx_id("bonus_up") >= 0) se = sora_sfx_event("bonus_up", 1.0f);
#endif
    LOG("[chestabil] popup shown for %s (SE %d)", abt_name(id), se);
}

// give the next pool ability (a chest reward); its id (0 = none left)
static int ch_award(const char *why, bool popup) {
    int id = ch_next();
    if (!id) return 0;
    CH.mask |= ab_bit(id);
    abt_sync("chest");   // (learn + auto-equip now, LoK ab_tick: the Abilities page and the log agree)
    if (!ABT.all) {   // (LoK s110: Guard makes room with chestfirst, then the reward goes on while the AP fits: cac_equip)
        abm_t off = cac_equip(&ABT.m_on, id, g_chestfirst, abt_ap_max());
        for (int i = AB_N - 1; off && i >= 0; i--)
            if (off >> i & 1) LOG("[chestabil] Guard needs the AP: %s turned off", abt_name(AB_TAB[i].id));
    }
    abt_changed();
    ch_env_save();
    CH.given++;
    LOG("[chestabil] %s: Sora learned %s%s; AP %d/%d", why, abt_name(id), ab_on(ABT.m_on, id) ? ", equipped" : ", NOT equipped (AP short)",
        ab_used(ABT.m_on), abt_ap_max());
    if (popup) ch_popup(id);
    return id;
}

// ---- the levels sidecar ("chest_mask"; the real mask, as LoK)
static void ch_sc_out(FILE *f) { fprintf(f, ",\"chest_mask\":%llu", (unsigned long long)CH.mask); }
static void ch_sc_in(const char *json, int found, const char *why) {
    const char *m = found ? strstr(json, "\"chest_mask\":") : NULL;
    abm_t rows = AB_N >= 64 ? ~(abm_t)0 : ((abm_t)1 << AB_N) - 1;
    CH.mask = m ? (abm_t)strtoull(m + 13, NULL, 10) & rows : 0;
    CH.loaded = true, CH.synced = false;
    CH.i = CH.open = CH.found = 0, CH.next = 0, CH.have = false;   // (a whole sweep of THIS save's flags before any reward)
    ABT.gen++, ABT.key = -1;
    ch_env_save();
    LOG("[chestabil] %s: chest abilities %#llx (%d given)%s", why, (unsigned long long)CH.mask, cac_popcount(CH.mask),
        m ? "" : " (no chest_mask key: none yet)");
}

// ---- Second Chance / Once More (LoK ca_survive): the exe's clamp, armed every update
static void ch_survive(void) {
    if (!CH.surv_set) return;
    int mask = 0;
    if (CH.fx && abt_on()) mask = cac_fx_mask(ABT.m_on);   // (LoK's: Second Chance 1, Once More 2; none below row 21)
    if (g_ca_surv_or) mask |= g_ca_surv_or();   // (s321 m1: Mickey's rescue, LoK mk_survive_mask)
    CH.surv_set(mask);
    if (CH.surv_count) {
        int what = 0, n = CH.surv_count(&what);
        if (n != CH.surv_seen) {
            CH.surv_seen = n;
            LOG("[chestabil] %s saved Sora (%d so far)", what == 2 ? "Once More" : what == 3 ? "the any-fatal-hit clamp" : "Second Chance", n);
        }
    }
}

// ---- entry points
static void cht_init(void) {
    const char *e;
    if ((e = sora_totk_cfg("TOTK_SORA_CHESTABIL")) && *e) CH.on = *e == '1';
    if ((e = sora_totk_cfg("TOTK_SORA_CHESTFX")) && *e) CH.fx = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_CHESTFIRST")) && *e) CH.first = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_CHESTLOG")) && *e) CH.log = *e == '1';
    if ((e = sora_totk_cfg("TOTK_SORA_CHESTFAKE")) && *e) CH.fake = atoi(e) < 0 ? -1 : atoi(e);
    if ((e = sora_totk_cfg("TOTK_SORA_CHESTSHRINE")) && *e) CH.shrine = *e == '1';
    if (!CH.on) { LOG("[chestabil] off (TOTK_SORA_CHESTABIL=1 = TotK's chests teach KH2 abilities, LoK sora_chestabil.h)"); return; }
    if (!abt_on() || !TL.on) {
        LOG("[chestabil] OFF: needs TOTK_SORA_ABIL=1 and TOTK_SORA_LEVELS (abilities %s, levels %s)", abt_on() ? "on" : "off", TL.on ? "on" : "off");
        CH.on = 0;
        return;
    }
#ifndef CHT_HOST_TEST
    HMODULE m = GetModuleHandleA(NULL);
    CH.b64 = (ChB64Fn)(void *)GetProcAddress(m, "sora_totk_gdt_b64");
    CH.u32 = (ChU32Fn)(void *)GetProcAddress(m, "sora_totk_gdt_u32");
    CH.surv_set = (void (*)(int))(void *)GetProcAddress(m, "sora_totk_survive_set");
    CH.surv_count = (int (*)(int *))(void *)GetProcAddress(m, "sora_totk_survive_count");
#endif
    if (CH.surv_count) CH.surv_seen = CH.surv_count(NULL);
    ch_list_load();
    bool kept = ch_env_load();
    tl_extra_add("chests", ch_sc_out, ch_sc_in);
    g_abt_chest_mask = ch_mask_hook;
    char areas[200] = "";
    for (int k = 0; k < CH.n_area; k++)
        snprintf(areas + strlen(areas), sizeof areas - strlen(areas), "%s%s %d", k ? ", " : "", CH.area_name[k], CH.area_n[k]);
    LOG("[chestabil] ON: %d chests from %s%s%s%s; reader %s; Second Chance / Once More %s; chestfirst %d%s; %s", CH.n, CH.path,
        CH.n_area ? " (" : "", areas, CH.n_area ? ")" : "",
        CH.b64 ? "sora_totk_gdt_b64 (one sweep, then rest)" : "NONE (no sora_totk_gdt_b64 in this exe: no chest is counted)",
        CH.fx ? (CH.surv_set ? "the exe clamp" : "no clamp in this exe (no effect)") : "off (TOTK_SORA_CHESTFX=0)", CH.first,
        CH.fake >= 0 ? ", TEST chestfake" : "", kept ? "state kept over the hot reload" : "state from the save's sidecar");
    if (CH.b64) LOG("[chestabil] sweep pace: %d keys an update, then %.0f world s of rest", CH_PER_UPDATE, CH_EVERY);
    if (CH.shrine)   // (s324 chests2: lines only when the key is on or the list has shrine rows; off + an old list = today's lines)
        LOG("[chestabil] shrine chests ON (TOTK_SORA_CHESTSHRINE=1): a chest counts when its Bool64bitKey or its GameData Bool "
            CH_OPEN_STRUCT ".<Hash> is set (%d " CH_SHRINE_AREA " rows in the list); Bool reader %s", ch_shrine_rows(),
            CH.u32 ? "sora_totk_gdt_u32" : "NONE (no sora_totk_gdt_u32 in this exe: Bool64bitKey only)");
    else if (CH.n_skip)
        LOG("[chestabil] %d " CH_SHRINE_AREA " (shrine) chests in the list left out (TOTK_SORA_CHESTSHRINE=1 counts them, LoK)", CH.n_skip);
}
static void cht_rest(void) { CH.i = CH.open = CH.found = 0; }   // (the world gone: a half sweep is dropped)
// every update in the world, after levels_tick (the sidecar) and before abt_tick; t = world s, wf = sora_totk_world_flags
static void cht_tick(double t, unsigned wf) {
    if (!CH.on) return;
    ch_survive();
    if (wf & 2) return;   // (loading: the flags may be the last world's)
    if (!CH.n || !CH.b64) return;
    if (CH.i == 0 && t < CH.next && CH.next - t <= CH_EVERY + 1) return;   // (a clock gone back = a load: due now)
    for (int k = 0; k < CH_PER_UPDATE && CH.i < CH.n; k++, CH.i++) {
        int v = 0;
        if (CH.i == 0) CH.open1 = -1;
        int got = CH.b64(CH.hash[CH.i], &v);
        if (!v && CH.bh && CH.u32) {   // (s324 chests2, CHESTSHRINE=1: the shrine chests' Bool, also the 55 TBox_Dungeon_* outside)
            uint32_t bv = 0;
            if (CH.u32(0 /* SORA_GDT_BOOL */, CH.bh[CH.i], &bv) == 1) got = 1, v = bv != 0;
        }
        if (got) CH.found++, CH.open += v != 0;
        if (v && CH.open1 < 0) CH.open1 = CH.i;
    }
    if (CH.i < CH.n) return;
    bool ch = !CH.have || CH.open != CH.last_open || CH.found != CH.last_found;
    CH.last_open = CH.open, CH.last_found = CH.found, CH.last_open1 = CH.open1, CH.have = true;
    CH.i = CH.open = CH.found = 0, CH.next = t + CH_EVERY, CH.sweeps++;
    if (!CH.last_found) {
        if (!CH.none_said++) LOG("[chestabil] sweep: none of the %d chests found in GameData (not loaded yet / another game version)", CH.n);
        return;
    }
    // (chestfirst + the paraglider gate of the Dodge Roll: LoK's, once the chests can be read)
    uint32_t pg = 0;
    int glider = CH.u32 ? (CH.u32(0 /* SORA_GDT_BOOL */, CH_PARASAIL, &pg) == 1 ? pg != 0 : g_ab_glider) : 1;
    if (CH.first && !CH.first_on) {
        CH.first_on = true, g_chestfirst = 1, ABT.gen++, ABT.key = -1;
        LOG("[chestabil] chestfirst on (LoK): chest #1 = Guard (else the story's LV %d), the Dodge Roll with TotK's paraglider (%s)", CHESTFIRST_LV,
            CH.u32 ? (glider ? "IsGet.Parasail set" : "IsGet.Parasail not set yet") : "no flag reader in this exe: always");
    }
    if (glider != g_ab_glider) {
        g_ab_glider = glider, ABT.gen++, ABT.key = -1;
        LOG("[chestabil] paraglider %s: the Dodge Roll %s", glider ? "got" : "not got", glider ? "is learned" : "waits for it (chestfirst)");
    }
    // (LoK UL.synced) this whole sweep started after the slot's sidecar was read (ch_sc_in restarts the sweep): THIS save's
    if (CH.loaded && !CH.synced) CH.synced = true, ch_env_save();
    int chests = CH.fake >= 0 ? CH.fake : CH.last_open, want = cac_rewards_for(chests, g_chestfirst), got = cac_popcount(CH.mask);
    bool ok = CH.loaded && CH.synced;
    if (want != CH.last_want) ch = true, CH.last_want = want;   // (a chestfake / chestfirst change logs too)
    if (ch || CH.log) {
        char o1[64] = "";
        if (CH.log && CH.last_open1 >= 0)
            snprintf(o1, sizeof o1, "; first open %016llx %s", (unsigned long long)CH.hash[CH.last_open1], CH.area_name[CH.area[CH.last_open1]]);
        LOG("[chestabil] sweep: %d of %d chests open (%d found)%s: %d reward(s) earned, %d given%s%s", CH.last_open, CH.n, CH.last_found,
            CH.fake >= 0 ? " (chestfake)" : "", want, got, ok ? "" : " (waiting: the save's sidecar is not read yet)", o1);
    }
    if (!ok) return;
    abt_tick();   // (the learn order for this update's chestfirst / paraglider / sidecar first: a no-op when nothing changed)
    {   // (LoK s110) a save whose chest rewards were dealt without Guard first (Guard not known): deal them again once
        bool guard_known = (ab_mask(ABT.order, ABT.n) & ab_bit(AB_GUARD)) != 0;
        if (cac_redeal(g_chestfirst, CH.mask, guard_known, want)) {
            LOG("[chestabil] chestfirst: re-dealing %d chest reward(s) in the new order (Guard, Second Chance, ...)", got);
            CH.mask = 0, got = 0;
            abt_sync("chest re-deal");
        }
    }
    int gave = 0;
    while (got < want) {
        int id = ch_award("chest", gave < 4);   // (a save with many chests: the first 4 popups, the rest in the log)
        if (!id) {
            static int said;
            if (!said++) LOG("[chestabil] the chest pool is empty: %d more reward(s) give nothing", want - got);
            break;
        }
        got++, gave++;
    }
}
static void cht_unload(void) {
    if (!CH.on) return;
    if (CH.surv_set) CH.surv_set(0);
    ch_env_save();
    LOG("[chestabil] sweeps %u, last %d of %d open (%d found), %d chest abilities (%u given this run, %u popups)", CH.sweeps, CH.last_open,
        CH.n, CH.last_found, cac_popcount(CH.mask), CH.given, CH.popups);
    ch_list_free();
}
#endif   // SORA_TOTK_NO_ABIL
