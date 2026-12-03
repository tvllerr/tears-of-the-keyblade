// Sora in TotK (Tears of the Keyblade), s322 cust: two Legend of Kairi parts that were missing in Tears (gap audit G1 + B2,
// D:/SoraBotW/recon/s322/S322_HELPER_GAPAUDIT.md). Included once by sora_totk.c after sora_totk_camp.h (it uses the
// combo's hooks, magic's g_mg_sc / mp_charging, the abilities' ABT / ab_on, the levels sidecar hook tl_extra_add, the
// hits' g_hit_str_hook and the menu's g_tc_cust_* hooks). Game thread only, except cust_vals (the menu's values, either
// thread: it only copies SC). Ported from LoK (D:/SoraBotW/src/sw-a41, same names where they exist):
//
// 1. KH2's Customize page (LoK sora_levels.h SC + sc_set / sc_log / sc_load, sora_camp.h camp_vals v->sc / sp_hide and
//    camp_frame's sc_set block; the page itself is LoK's sora_camp_cust.h + sora_camp_page.h, compiled unchanged).
//    Sora's 4 command-menu shortcuts (L + Triangle / Square / Cross / Circle = slots 0..3, LoK SC.sc) are what magic's
//    shortcut page casts (sora_totk_magic.h g_mg_sc) and shows on the HUD. Default {Fire, Blizzard, Thunder, Cure}
//    (cust_default, = magic's g_mg_sc default before this file). Saved per TotK save slot in the levels sidecar
//    ("shortcuts": cust_pack, LoK's key; a slot without it = the default) and over the DLL hot reload in the process env
//    SORA_TOTK_SC (LoK SL_SC_ENV). The picker lists the spells Sora has (LoK camp_vals: !mg_owned(sp) = hidden; Tears'
//    spell_owned, s322 magic2: Magnet after 2 Regional Phenomena temples, Reflect after 3).
// 2. Berserk Charge (LoK sora.c:2644 g_berserk / berserk_on; item 395 = ability row 5, game text "Increases strength by
//    2 during MP Charge and enables combos to continue endlessly. The combo finishing move becomes unavailable."
//    VERIFIED in LoK). On while: abilities on (LoK g_comboabil), base Sora's swing table (LoK PTYA == kh_ptya: not in a
//    form / Mickey), Berserk Charge equipped and MP Charge running. Then, as LoK: the ground + air combo limits = 99
//    (ab_combo_lim, chained over the abilities' g_combo_lim_hook), no finisher entry (cbc_no_finisher through combo.h's
//    g_combo_no_fin_hook; also no magic finisher, magic.h cast_start), Str + 2 on Sora's blade hits (LoK sl_str_bonus,
//    chained over g_hit_str_hook) and no Type 0 ability (sora_totk_t0.h reads berserk_on, LoK t0_square / t0_override).
//
// Settings (sora_totk_cfg: env, else totk.ini without TOTK_): TOTK_SORA_CUST=0|1 (default CUST_DEFAULT; 0 = exactly the
// driver before this file: Customize refused, the shortcuts fixed at Fire / Blizzard / Thunder / Cure, nothing saved),
// TOTK_SORA_BERSERK=0|1 (default BERSERK_DEFAULT = LoK's g_berserk 1; 0 = no hook installed), TOTK_SORA_BERSERK_LOG=0
// (no ON / OFF lines; the unload summary stays).
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef CUST_DEFAULT
#define CUST_DEFAULT 1
#endif
#ifndef BERSERK_DEFAULT
#define BERSERK_DEFAULT 1   // (LoK sora.c g_berserk = 1)
#endif
#define CUST_ENV "SORA_TOTK_SC"
#define BK_ROW 5            // Berserk Charge's ability row (kh2_abilities.json row 5, item 395)
#define BK_STR 2            // LoK sl_str_bonus: berserk_on() ? 2 : 0 (the game text's 2)

// ---- 1. the shortcuts (LoK SC)
static struct { int on; int sc[CUST_SLOTS]; bool kept; unsigned sets, loads; } SC = {.on = -1, .sc = {0, 1, 2, 3}};
static void sc_log(const char *why) {
    LOG("shortcuts (%s): Triangle %s, Square %s, Cross %s, Circle %s", why, cust_str(SC.sc[0]), cust_str(SC.sc[1]),
        cust_str(SC.sc[2]), cust_str(SC.sc[3]));
}
// magic's shortcut table from SC (a slot Tears has no spell for = empty there)
static void sc_to_magic(void) {
    for (int i = 0; i < CUST_SLOTS; i++) g_mg_sc[i] = SC.sc[i] >= 0 && SC.sc[i] < NSPELL ? SC.sc[i] : -1;
}
static void sc_env_save(void) {
#ifdef _WIN32
    char b[40];
    snprintf(b, sizeof b, "v1 sc=%u", cust_pack(SC.sc));
    SetEnvironmentVariableA(CUST_ENV, b);
#endif
}
static bool sc_env_load(void) {
#ifdef _WIN32
    char b[40];
    unsigned v;
    DWORD n = GetEnvironmentVariableA(CUST_ENV, b, sizeof b);
    if (!n || n >= sizeof b || sscanf(b, "v1 sc=%u", &v) != 1) return false;
    cust_unpack(v, SC.sc);
    return true;
#else
    return false;
#endif
}
// LoK sc_set: slot 0..3 <- spell or CUST_EMPTY -> 1 changed, 0 same, -1 refused (logged); a change = env + sidecar
static int sc_set(int slot, int spell, const char *why) {
    int r = SC.on > 0 && (spell < NSPELL) ? cust_set(SC.sc, slot, spell) : -1;
    if (r < 0) LOG("shortcut %d = %d REFUSED (%s)", slot, spell, why);
    else LOG("shortcut %d = %s (%s%s)", slot, cust_str(spell), why, r ? "" : ", already");
    if (r > 0) {
        SC.sets++;
        sc_to_magic();
        sc_env_save();
        if (TL.on) tl_persist_change();   // (as the Keyblades: profile.json now on an older exe; with save slots the next commit)
    }
    return r;
}
// the menu's values (LoK camp_vals: v->sc = SC.sc; the picker lists the spells Sora has)
static void cust_vals(CpVals *v) {
    memcpy(v->sc, SC.sc, sizeof v->sc);
    v->sp_hide = 0;
    for (int sp = 0; sp < CUST_NSPELL; sp++)
        if (!spell_owned(sp)) v->sp_hide |= 1 << sp;   // (LoK s147: the picker lists owned spells only; s322 magic2: Magnet / Reflect)
}
// the levels sidecar (sora_totk_levels.h tl_extra_add): LoK's "shortcuts" key
static void sc_sc_out(FILE *f) { fprintf(f, ",\"shortcuts\":%u", cust_pack(SC.sc)); }
static void sc_sc_in(const char *json, int found, const char *why) {
    const char *k = found ? strstr(json, "\"shortcuts\":") : NULL;
    int bad = cust_load(k != NULL, k ? (uint32_t)strtoul(k + 12, NULL, 10) : 0, SC.sc);
    SC.loads++;
    sc_to_magic();
    sc_env_save();
    char w[160];
    snprintf(w, sizeof w, "%s: %s%s", why, k ? "sidecar key read" : "no shortcuts key: the default", bad ? " (bad bytes: those slots empty)" : "");
    sc_log(w);
}

// ---- 2. Berserk Charge (LoK berserk_on + its four uses)
static int g_bk_on = -1, g_bk_log = 1;
static bool g_bk_was;
static unsigned g_bk_ons, g_bk_str_hits;
static void (*g_bk_prev_lim)(int *g, int *a, int *f);
static int (*g_bk_prev_str)(void);
static bool berserk_on(void) {
    bool on = g_bk_on > 0 && abt_on() && g_ptya == kh_ptya && ab_on(ABT.m_on, AB_ROW_ID_(BK_ROW)) && mp_charging();
    if (on != g_bk_was) {
        g_bk_was = on;
        if (on) g_bk_ons++;
        if (g_bk_log)
            LOG("berserk: Berserk Charge %s (MP Charge %s, equipped %d): %s, world %.2f s", on ? "ON" : "OFF", mp_charging() ? "running" : "over",
                abt_on() && ab_on(ABT.m_on, AB_ROW_ID_(BK_ROW)), on ? "Str +2, endless combo, no finisher (LoK)" : "back to the plain combo", sora_totk_world_s());
    }
    return on;
}
static void bk_lim(int *g, int *a, int *f) {   // (LoK ab_combo_lim: after ab_limits, before the Keyblade's own +1)
    if (g_bk_prev_lim) g_bk_prev_lim(g, a, f);
    if (berserk_on()) *g = *a = 99;   // (endless; the finisher entries are dropped by cbc_no_finisher)
}
static int bk_str(void) {   // (LoK sl_str_bonus = (berserk_on() ? 2 : 0) + Mickey's delta)
    int b = berserk_on() ? BK_STR : 0;
    if (b) g_bk_str_hits++;
    return b + (g_bk_prev_str ? g_bk_prev_str() : 0);
}

// ---- entry points (cust_init after every other init: it chains the abilities' limits hook and Mickey's Str hook)
static void cust_init(void) {
    const char *e;
    SC.on = CUST_DEFAULT;
    if ((e = sora_totk_cfg("TOTK_SORA_CUST")) && *e) SC.on = *e != '0';
    g_bk_on = BERSERK_DEFAULT;
    if ((e = sora_totk_cfg("TOTK_SORA_BERSERK")) && *e) g_bk_on = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_BERSERK_LOG")) && *e) g_bk_log = *e != '0';
    if (SC.on > 0 && !g_mg_on) LOG("customize: off (magic is off: no shortcuts to set)"), SC.on = 0;
    if (SC.on > 0) {
        SC.kept = sc_env_load();
        sc_to_magic();
        tl_extra_add("shortcuts", sc_sc_out, sc_sc_in);
        g_tc_cust_vals = cust_vals, g_tc_cust_set = sc_set;
        LOG("customize ON: KH2's Customize page opens (L + Triangle / Square / Cross / Circle shortcuts), saved in the levels sidecar "
            "(\"shortcuts\")%s; %s", TL.on ? "" : " - levels OFF: NOT saved", SC.kept ? "kept over the hot reload" : "the save's sidecar at the first world");
        sc_log(SC.kept ? "hot reload" : "start");
    } else LOG("customize off (TOTK_SORA_CUST=1 = KH2's Customize page)");
    if (g_bk_on > 0 && abt_on()) {
        g_bk_prev_lim = g_combo_lim_hook, g_combo_lim_hook = bk_lim;
        g_bk_prev_str = g_hit_str_hook, g_hit_str_hook = bk_str;
        g_combo_no_fin_hook = berserk_on;
        LOG("berserk ON: Berserk Charge (ability row %d) during MP Charge = Str +%d, endless combo, no finisher (LoK g_berserk 1)", BK_ROW, BK_STR);
    } else LOG("berserk off (%s)", g_bk_on > 0 ? "the abilities are off" : "TOTK_SORA_BERSERK=0");
}
static void cust_unload(void) {
    if (g_combo_no_fin_hook == berserk_on) g_combo_no_fin_hook = NULL;
    if (SC.on > 0 && (SC.sets || SC.loads)) LOG("customize: %u shortcut change(s), %u sidecar read(s)", SC.sets, SC.loads);
    if (g_bk_ons) LOG("berserk: Berserk Charge was on %u time(s), Str +%d on %u hit(s)", g_bk_ons, BK_STR, g_bk_str_hits);
}
