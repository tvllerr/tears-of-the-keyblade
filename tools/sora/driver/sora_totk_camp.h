// Sora in TotK (Tears of the Keyblade), s320 menu slice A3: the driver side of KH2's pause menu ("camp"). Ported by copy
// from Sora in BotW's glue runtime/sora_camp.h (camp_load, camp_vals, camp_pad, camp_frame, camp_abort, camp_pic,
// camp_send); the PAGES are Sora in BotW's pure headers, included UNCHANGED through -I $SORA_BOTW_SRC/runtime with
// -DSORA_NO_COOPDBG (sora_camp_page.h + seq / status / abil / cust / equip / dbg / pic, host-tested there by camp_test.c).
// Plan: D:/SoraBotW/recon/s320/S320_HELPER_MENUPLAN.md (A3). Included once by sora_totk.c after sora_totk_levels.h.
//
// Buttons (as LoK, user rule): + in free play opens KH2's top page over TotK's own pause (TotK still gets that +: its
// pause opens under the menu; the opaque backdrop hides it), + or B closes (the menu injects a + until TotK unpauses),
// A picks, Up / Down (d-pad, left stick) move. "TotK Menu" hands the pause over to TotK's own inventory (it is already
// open under the menu). Top page + Status page work. Equipment / Abilities / Customize open once their slices hook in
// (Customize: s322 cust, sora_totk_cust.h g_tc_cust_vals / g_tc_cust_set); without them they are shown but refused (error
// sound); TOTK_SORA_CAMP_PAGES=1 opens them anyway (test: what they show is LV 1
// Kingdom Key / no abilities / no spells, and a change made there is NOT kept). Debug Menu opens LoK's Debug page with
// only the rows TotK can do today (a hide mask, CP_DB_BE / CP_DB_NSHOWN below): God Mode (Link's life refilled every
// update while he lives: no hit drop yet, a one-hit kill still kills, GUESS-free: sora_totk_link_set_life VERIFIED s319).
//
// Threads: the + is caught in the PLAYER UPDATE (camp_update, game thread, sora_mod_frame) with the world_ok gate (Link
// alive, Sora drawn, no event / load, only free-play HUD screens open). TotK's pause stops the player update, so while
// it is paused the menu runs from sora_mod_present (camp_present, the exe's present thread, menua2: only while no player
// update ran for ~100 ms, under the same busy flag as the player hook, so the two never overlap). The present side only
// reads the snapshot taken by the last update, the pad latch, the screen list (any thread) and the clock: never an
// actor or Link's life. If TotK paused on the very read that saw the + (the update never latched it), the first paused
// present latches it and opens the menu when the last update said world_ok and it ran < 400 ms ago (late edge).
// "Paused" (LoK PAUSE_STATE 2) = TotK's pause screen open (TOTK_SORA_CAMP_PAUSE, default PauseMenuBG_00, KNOWN from the
// s319 hidehud logs) or, on the present side, the player update stopped for > 150 ms.
//
// Exe parts (built in parallel, looked up with GetProcAddress so an exe without them still loads this driver):
//   sora_hud_quads (menua1, runtime/sora_hud_quads.h: struct SoraTkQuad, LoK's quad + corners / wrap, KH2 512 x 416)
//   sora_hud_itempic_ready (menua1, optional: the Equipment page's Keyblade picture)
//   sora_totk_inject (menua2: OR buttons into the next N game pad reads; the close pulses)
// Either of the first and last missing = the menu is off and + stays TotK's (logged once).
//
// Settings (sora_totk_cfg: env, else totk.ini without TOTK_; read once): TOTK_SORA_CAMP=1 (default 1 = ON; 0 = OFF: no + catch,
// no pad latch, no block, exactly the driver before this slice), TOTK_SORA_CAMPSEQ=<path> (default
// D:/SoraBotW/data/hud/camp_seq.bin), TOTK_SORA_CAMP_PAUSE=<layout name>, TOTK_SORA_CAMP_PAGES=1, TOTK_SORA_CAMP_LOG=0
// (no per-row lines), TOTK_SORA_CAMP_CLOSE=plus|b (the injected close button, default plus: whether + closes TotK's
// inventory from its first tab is FIND / lab), TOTK_SORA_CAMP_INJECT_READS=<n> (default 2), TOTK_SORA_CAMP_REPULSE_MS
// (default 500: a second close press only if TotK is still paused that long after the first).
// God Mode is kept over a DLL hot reload in the process env (SORA_TOTK_DBGMENU), not in the save yet (D5: per-slot
// save = slice E, with the levels sidecar).
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// one player update's view (camp_update): Link, the world, the pad as the update latched it, Sora's level row
typedef struct {
    bool in_world;          // Link is in the world (false: the title, a load: the menu closes)
    unsigned wflags;        // sora_totk_world_flags
    bool hud_only;          // the SCREEN bit comes only from free-play HUD screens (sora_totk_hud.h hud_only_screens)
    bool sora_shown;        // Sora is drawn (Link hidden)
    int32_t life, max;      // Link's life (quarter hearts), -1 = not read
    uint64_t held, pressed; // the update's pad latch (sora_totk_combo.h g_pad)
    int32_t ly;             // left stick y, -32767..32767 up +
    int lv;                 // KH2 level (1..99), EXP, EXP that reaches lv + 1, the level row's Str / Mag / Def, AP max
    uint32_t exp, next_exp;
    int str, mag, def, ap_max;
    int mp, mp_max;         // Sora's MP (sora_totk_magic.h MP), mp_max 0 = no magic: 100 / 100 as the HUD shows
    int32_t munny;          // (s320 orbs) the Munny row: TotK's rupees, or LoK's munny counter (sora_totk_orbs.h orb_camp_munny) ...
    bool munny_ok;          // ... false = not read: "--" (as before)
} TcIn;

// (s332 tnopause, co-op "menus don't pause", sora_totk_netnopause.h) g_camp_np_tick: camp_present runs from a player update
// whose body the paused tick replaced (the world runs behind TotK's menu): no late edge then (review332d S1: the update count
// moves, so "once per pause" would be every tick). g_camp_np_held: the pad's held buttons camp_present read this tick (the
// pouch rule's buttons under the camp's handover). camp_np_pad_owner: LoK's NP_PAD_CAMP 0 / NP_PAD_BOTW 1 / NP_PAD_HANDOVER 2.
static bool g_camp_np_tick;
static uint64_t g_camp_np_held;
#ifdef SORA_TOTK_NO_CAMP   // (build_driver.sh: the Sora in BotW tree has no s320 camp hooks) no menu, + stays TotK's
__attribute__((unused)) static int camp_np_pad_owner(void) { return 1; }
static bool camp_on(void) { return false; }
static bool camp_busy(void) { return false; }
static void camp_init(void) { LOG("camp: not in this driver (built against a Sora in BotW tree without the s320 camp hooks)"); }
static void camp_update(const TcIn *in) { (void)in; }
static void camp_present(void) {}
static void camp_unload(void) {}
static void camp_in_levels(TcIn *in) { (void)in; }
static bool camp_needs_vals(const TcIn *in) { (void)in; return false; }
#else

// ---- the TotK names for LoK's two shared hooks (sw-a41 b320-menulabel): the hand-over row and the Debug rows shown
#define CP_ROW_MENU_TEXT "TotK Menu"
#define CP_ROW_MENU_HELP "Open the TotK menu."
static int tc_db_be_(int shown);   // shown Debug row -> backend row, hidden rows skipped (below, after CP_DB_ORD)
static int tc_db_nshown_(void);
#define CP_DB_BE(i) tc_db_be_(i)
#define CP_DB_NSHOWN tc_db_nshown_()
#ifndef SORA_NO_COOPDBG   // (s325 tcoop06, co-op build only: build_driver.sh drops -DSORA_NO_COOPDBG when LoK's tree has the hook)
static int tc_db_nbase_(void);   // the Debug page's own rows shown = the SHOWN row of the first Co-op Tests row (R1's jump, the title)
#define CP_DB_COOP_ROW tc_db_nbase_()
#endif
#ifndef TC_HOST_TEST
// the exe's calls not declared by sora_totk.c yet (runtime/sora_world.h, its dllexport side renamed away there)
__declspec(dllimport) int sora_totk_since_update_ms(void);
__declspec(dllimport) int sora_totk_link_set_life(int32_t life);
#endif
// (a Sora in BotW tree from before the s320 hooks defines CP_DB_BE again: a build error, not a menu with every Debug row)
#pragma clang diagnostic push
#pragma clang diagnostic error "-Wmacro-redefined"
#pragma clang diagnostic ignored "-Wunused-function"   // (the shared headers carry what LoK's other units use)
static bool (*g_tc_drive_on)(void);   // (s320 drive, sora_totk_form.h fm_dbg_on: TOTK_SORA_DRIVE on and its params read)
// (s320 menub, sw-a41 b320-menub hook; s320 drive2, review #10) the Equipment page's Valor row (Valor's left-hand Keyblade,
// LoK sora_camp_equip.h: always, Valor is always unlocked) while the Drive Forms are on (Valor is open from the start in
// Tears, USER s320 Q1); TOTK_SORA_DRIVE=0 = no forms, no row, as before
#define CP_EQ_VALOR_ROW (g_tc_drive_on && g_tc_drive_on())
// (s321 gear, sw-a41 b321-gear hook; USER s320 Q7 ruling) the Equipment picker's game-weapons tab (LoK "BotW Weapons")
#define CP_EQ_BW_TAB "TotK Weapons"
#define CP_EQ_GAME "TotK"   // (s321 gear: the Equipment help lines, "Armor worn in TotK.")
#include "sora_camp_page.h"   // (Sora in BotW runtime/, unchanged)
#pragma clang diagnostic pop
#include "sora_camp_pic.h"
#include "sora_totk_kb.h"     // (s320 menub: the Keyblades the Equipment page / Status / Debug row read and set)
#include "sora_totk_abil.h"   // (s320 menuc: the abilities the Abilities page / Status AP / Debug row read and set)
// (s321 gear, sora_totk_gear.h sets these with TOTK_SORA_GEAR=1; NULL = the page as before) Link's TotK gear on the
// Equipment page: on = the page opens without TOTK_SORA_KB; vals = the Armor / Shield rows, the TotK Weapons tab, the Def
// parts (LoK camp_vals); out = the page's weapon / shield / armour picks (true = taken: cleared from out)
static bool (*g_tc_gear_on)(void);
static void (*g_tc_gear_vals)(CpVals *v);
static bool (*g_tc_gear_out)(CpOut *out);
// (s322 cust, sora_totk_cust.h sets these with TOTK_SORA_CUST=1 and magic on; NULL = Customize refused as before) KH2's
// Customize page (LoK camp_vals' v->sc / sp_hide, camp_frame's sc_set block): vals = the 4 shortcuts + the spells the
// picker lists; set = the page's pick (LoK sc_set: 1 changed, 0 same, -1 refused), kept in the levels sidecar
static void (*g_tc_cust_vals)(CpVals *v);
static int (*g_tc_cust_set)(int slot, int spell, const char *why);
#if SORA_COOPDBG
// (s325 tcoop06, plan row M1) LoK's Debug page "Co-op Tests" rows (sw-a41 sora_dbgcoop.h; the pure rows + texts: its
// sora_dbgcoop_core.h through the page). Tears shows the STATUS rows only (Room, Friends, Ping, Packet loss, Same release,
// Encrypted): LoK's toggles are BotW Magnesis / horse / lift keys and its actions BotW warps (no Tears answer: hidden).
// The co-op driver's sora_totk_netdbg.h sets these (NULL = no co-op rows). vals = LoK dbc_menu_vals, set = dbc_menu_set (i =
// DBC_ROWS index; returns what is in force), tick = dbc_menu_tick (an open Debug page: the status rows read again twice a second)
static void (*g_tc_dbc_vals)(CpVals *v);
static int (*g_tc_dbc_set)(int i, int val, const char *why);
static void (*g_tc_dbc_tick)(CampPage *pg, CpVals *v);
#endif

// the exe's quad (menua1 runtime/sora_hud_quads.h struct SoraTkQuad; LoK's SoraHudQuad is the page headers' type)
typedef struct {
    float x, y, w, h;
    float u0, v0, u1, v1;
    uint32_t rgba;
    uint16_t tex;
    uint8_t blend;
    uint8_t flags;   // bit0 solid, bit1 wrap (wrap[] l r t b, texels), bit2 corners (cx / cy / cu / cv / ccol used)
    float wrap[4];
    float cx[4], cy[4], cu[4], cv[4];   // TL TR BL BR
    uint32_t ccol[4];
} TcQuad;
_Static_assert(sizeof(TcQuad) == 136, "TcQuad = struct SoraTkQuad");
#define TC_Q_SOLID 1u
#define TC_Q_WRAP 2u
#define TC_Q_CORNERS 4u

// LoK quad -> the exe's: exact (corners, per-corner colour, LoK's wrap region); the rect fields hold the bounding box
static void tc_quad_from_lok(TcQuad *d, const SoraHudQuad *s) {
    memset(d, 0, sizeof *d);
    float x0 = s->x[0], x1 = s->x[0], y0 = s->y[0], y1 = s->y[0];
    for (int k = 0; k < 4; k++) {
        d->cx[k] = s->x[k], d->cy[k] = s->y[k], d->cu[k] = s->u[k], d->cv[k] = s->v[k], d->ccol[k] = s->col[k];
        x0 = s->x[k] < x0 ? s->x[k] : x0, x1 = s->x[k] > x1 ? s->x[k] : x1;
        y0 = s->y[k] < y0 ? s->y[k] : y0, y1 = s->y[k] > y1 ? s->y[k] : y1;
        d->wrap[k] = s->wrap[k];
    }
    d->x = x0, d->y = y0, d->w = x1 - x0, d->h = y1 - y0;
    d->u0 = s->u[0], d->v0 = s->v[0], d->u1 = s->u[3], d->v1 = s->v[3], d->rgba = s->col[0];
    d->tex = s->tex, d->blend = s->blend;
    d->flags = TC_Q_CORNERS | (s->tex == 2 ? TC_Q_SOLID : 0) | (s->wrap[0] != s->wrap[1] || s->wrap[2] != s->wrap[3] ? TC_Q_WRAP : 0);
}

// ---- what the game gives the menu (the real driver binds these in camp_init; the host test sets its fakes)
static struct {
    void (*quads)(const TcQuad *q, int n);   // exe sora_hud_quads
    int (*itempic_ready)(void);              // exe sora_hud_itempic_ready (may be NULL)
    void (*inject)(uint64_t mask, int reads);   // exe sora_totk_inject
    int (*screens)(char *out, int n);
    void (*block)(uint64_t mask);
    int (*pad)(SoraTotkPad *out);
    int (*since_update_ms)(void);
    unsigned (*updates)(void);
    int (*set_life)(int32_t life);
    int (*sfx)(const char *name, float gain);
    double (*now_ms)(void);
} TCX;


#define TC_ALL_BTNS 0xFFFFFFull   // buttons 0-15 + both sticks' direction bits (sora_input.h)
#define TC_QUADS 2048
// backend Debug rows TotK can do (sora_dbgmenu.h numbers): 5 God Mode, (s320 menub) 1 Unlock Keyblades while TOTK_SORA_KB=1,
// (s320 drive) 2 Drive Forms / 12 Infinite Drive / 13 Drive Form while TOTK_SORA_DRIVE=1 (sora_totk_form.h fills the hooks),
// (s320 menuc) 4 All Abilities while TOTK_SORA_ABIL=1
static int (*g_tc_drive_state)(int be);
static int (*g_tc_drive_set)(int be, int val, const char *why);
static int (*g_tc_drive_max)(void);   // (the Status page's Drive: max bars, LoK dg_max)
#define TC_DRIVE_ROWS ((1u << 2) | (1u << 12) | (1u << 13))
// (s321 outdodge) a Debug row owned by a later header (sora_totk_outfit.h: 8 Outfit; sora_totk_bdodge.h: 17 Aerial Dodge):
// its value / its set; shown while both are set (NULL = hidden, as before)
static int (*g_tc_row_state[CP_DB_BASE_ROWS])(void);
static int (*g_tc_row_set[CP_DB_BASE_ROWS])(int val, const char *why);
static uint32_t (*g_tc_party_have)(void);   // (s321 p1, sora_totk_party.h) who the Party 1 / 2 rows offer (LoK party_have_mask)
static unsigned tc_row_hooks(void) {
    unsigned m = 0;
    for (int i = 0; i < CP_DB_BASE_ROWS && i < 32; i++) m |= g_tc_row_state[i] && g_tc_row_set[i] ? 1u << i : 0u;
    return m;
}
#ifdef CP_DB_R_COST   // (s328 costmeter) LoK's read-only "Mod Cost" row (sora_totk_cost.h fills it); a LoK tree without it: not shown
#define TC_DB_COST_ROW (1u << CP_DB_R_COST)
#else
#define TC_DB_COST_ROW 0u
#endif
#define TC_DB_SHOW ((1u << 5) | (kbt_on() ? 1u << 1 : 0u) | (abt_on() ? 1u << 4 : 0u) | (g_tc_drive_on && g_tc_drive_on() ? TC_DRIVE_ROWS : 0u) | tc_row_hooks() | TC_DB_COST_ROW)
#define TC_ENV "SORA_TOTK_DBGMENU"
static struct {
    int on, pages, log, inject_reads, repulse_ms;
    uint64_t close_btn;
    char pause_name[48], seq_path[400];
    bool inited, bound, loaded, ok;   // ok = camp_seq.bin + the exe's quads + inject
    uint8_t *buf;
    CampSeq seq;
    CampPage page;
    CpVals v;
    bool drew, blocking, pulse_prev;
    double t_prev, acc, last_inject;
    int run_bad;                  // updates in a row that saw the world running in a state that needs TotK paused
    unsigned upd_seen;            // (present side) sora_totk_updates() at the last closed-state latch
    // the last update's snapshot (the present side reads only these)
    bool snap_ok;
    TcIn snap;
    // counters (summary)
    unsigned opens, late_opens, refused, closes, handovers, aborts, pulses, god_refills;
    const char *refuse_why;
} TC = {.on = 1, .log = 1, .inject_reads = 2, .repulse_ms = 500, .close_btn = CP_BTN_PLUS, .pause_name = "PauseMenuBG_00"};
static TcQuad g_tc_q[TC_QUADS];
static SoraHudQuad g_tc_lok[TC_QUADS];
static int g_tc_god;   // Debug Menu: God Mode
#ifndef TC_GOD_WAITS
#define TC_GOD_WAITS(life, max) false   // (s325 tcoop05b: God Mode's refill waits in a co-op duel, LoK duelgod, sora_totk_netfx.h; single player: never)
#endif

// ---- the Debug page's hide mask (shown row s = the s-th LoK row in CP_DB_ORD whose backend row TotK can do)
#if SORA_COOPDBG
static int tc_db_nbase_(void) {   // (s325 tcoop06) the Debug page's own rows shown (tc_db_nshown_ without the co-op rows)
    int n = 0;
    for (int i = 0; i < CP_DB_BASE_ROWS; i++) n += (TC_DB_SHOW >> CP_DB_ORD[i]) & 1;
    return n;
}
// (s325 tcoop06) the Co-op Tests rows Tears shows: LoK's status rows (DBC_K_STATUS), in DBC_ROWS order, after the Debug page's
// own shown rows (LoK: backend row = shown row; here shown nbase + k = the k-th shown row). None without the driver's hooks.
// (s327 hpscale2) + LoK's "Enemy HP scaling" list row (key hpscale: Tears has LoK's enemy HP scaling through sora_totk_nethps.h;
// a LoK tree without that row = the status rows only, as before)
// (s328 twarp) + LoK's "Warp to Friend" row while the co-op driver's warp key is on (TOTK_SORA_NET_WARP, default 1 since s334,
// sets g_tc_dbc_warp, sora_totk_netwarp.h); 0 = hidden, as before
static bool g_tc_dbc_warp;
static bool tc_dbc_row_on_(int i) {
    const DbcRow *r = &DBC_ROWS[i];
    return r->kind == DBC_K_STATUS || (r->kind == DBC_K_LIST && r->key && !strcmp(r->key, "hpscale")) || (r->kind == DBC_K_FRIEND && g_tc_dbc_warp);
}
static int tc_dbc_nshown_(void) {
    int n = 0;
    for (int i = 0; g_tc_dbc_vals && g_tc_dbc_set && i < DBC_N; i++) n += tc_dbc_row_on_(i);
    return n;
}
#endif
static int tc_db_nshown_(void) {
    int n = 0;
    for (int i = 0; i < CP_DB_BASE_ROWS; i++) n += (TC_DB_SHOW >> CP_DB_ORD[i]) & 1;
#if SORA_COOPDBG
    n += tc_dbc_nshown_();   // (s325 tcoop06)
#endif
    return n;
}
static int tc_db_be_(int shown) {
    for (int i = 0, k = 0; i < CP_DB_BASE_ROWS; i++)
        if ((TC_DB_SHOW >> CP_DB_ORD[i]) & 1 && k++ == shown) return CP_DB_ORD[i];
#if SORA_COOPDBG
    for (int i = 0, k = tc_db_nbase_(); g_tc_dbc_vals && g_tc_dbc_set && i < DBC_N; i++)
        if (tc_dbc_row_on_(i) && k++ == shown) return CP_DB_BASE_ROWS + i;   // (s327 hpscale2: + the hpscale row)
#endif
    return 5;   // (never: the page keeps shown < CP_DB_NSHOWN)
}
// LoK dbm_state / dbm_set for the rows TotK has (0 / refused for the rest: hidden anyway)
static int tc_dbm_state(int be) {
    if (be >= 0 && be < CP_DB_BASE_ROWS && g_tc_row_state[be] && g_tc_row_set[be]) return g_tc_row_state[be]();   // (s321 outdodge)
    if ((TC_DRIVE_ROWS >> be & 1) && g_tc_drive_state && g_tc_drive_on && g_tc_drive_on()) return g_tc_drive_state(be);
    return be == 5 ? g_tc_god : be == 1 ? kbt_all() : be == 4 ? abt_all() : 0;
}
static void tc_env_save(void) {
#ifdef _WIN32
    SetEnvironmentVariableA(TC_ENV, g_tc_god ? "god=1" : "god=0");
#endif
}
static int tc_dbm_set(int be, int val, const char *why) {
    if (be == 1 && kbt_on()) return kbt_set_all(val, why);   // (s320 menub: Unlock Keyblades, sora_totk_kb.h)
    if (be == 4 && abt_on()) return abt_set_all(val, why);   // (s320 menuc: All Abilities, sora_totk_abil.h)
    if (be >= 0 && be < CP_DB_BASE_ROWS && g_tc_row_state[be] && g_tc_row_set[be]) return g_tc_row_set[be](val, why);   // (s321 outdodge)
    if (be >= 0 && be < 32 && (TC_DRIVE_ROWS >> be & 1) && g_tc_drive_set && g_tc_drive_on && g_tc_drive_on()) return g_tc_drive_set(be, val, why);
    if (be != 5) { LOG("camp: Debug row %d refused (not in Tears of the Keyblade)", be); return tc_dbm_state(be); }
    g_tc_god = val != 0;
    tc_env_save();
    LOG("dbgmenu: God Mode %s (%s): Link's life refilled every update while he lives (no hit drop yet)", g_tc_god ? "ON" : "OFF", why);
    return g_tc_god;
}

// ---- open / values / send
static void tc_load(void) {
    TC.loaded = true;
    if (!TCX.quads) { LOG("camp: sora_hud_quads not in this exe: + stays TotK's"); return; }
    if (!TCX.inject) { LOG("camp: sora_totk_inject not in this exe (no paused tick / close press): + stays TotK's"); return; }
    FILE *f = fopen(TC.seq_path, "rb");
    if (!f) { LOG("camp: %s missing: + stays TotK's", TC.seq_path); return; }
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    TC.buf = n > 0 ? malloc((size_t)n) : NULL;
    bool ok = TC.buf && fread(TC.buf, 1, (size_t)n, f) == (size_t)n && cs_load(&TC.seq, TC.buf, (size_t)n);
    fclose(f);
    if (!ok) { free(TC.buf), TC.buf = NULL; LOG("camp: %s bad: + stays TotK's", TC.seq_path); return; }
    TC.ok = true;
    LOG("camp: %s loaded (%ld bytes); pause = screen %s; close press %s x %d reads; pages %s", TC.seq_path, n, TC.pause_name,
        TC.close_btn == CP_BTN_PLUS ? "+" : "B", TC.inject_reads, TC.pages ? "all open (test)" : "Status + Debug (the rest refused)");
    if (!TC.pages && (kbt_on() || abt_on())) LOG("camp: also open: %s%s", kbt_on() ? "Equipment (TOTK_SORA_KB) " : "", abt_on() ? "Abilities (TOTK_SORA_ABIL)" : "");   // (s320 menuc)
}

// LoK camp_vals, from the update's snapshot only (no game call: it may run on the present thread)
static void tc_vals(CpVals *v, const TcIn *s) {
    memset(v, 0, sizeof *v);
    g_cp_solo = 2;   // Sora alone (no party in TotK): one member row, his own name
    v->munny = s->munny_ok ? s->munny : -1, v->time_s = -1;   // (s320 orbs: the rupees, LoK camp_vals; FIND: TotK's play time) "--"
    int lv = s->lv < 1 ? 1 : s->lv > 99 ? 99 : s->lv;
    v->hp[0] = s->life < 0 ? 0 : s->life, v->hp_max[0] = s->max < 0 ? 0 : s->max;   // (quarter hearts, as the HUD shows them)
    if (s->mp_max > 0) v->mp[0] = s->mp < 0 ? 0 : s->mp, v->mp_max[0] = s->mp_max;   // (magic on: its MP)
    else v->mp[0] = 100, v->mp_max[0] = 100;   // (magic off: the HUD's MP 100 / 100, KH2's base)
    for (int i = 0; i < 3; i++) v->lv[i] = lv;
    // (D1 / s320 menub) the equipped + owned Keyblades (TOTK_SORA_KB off: Kingdom Key in the hand, Star Seeker in Valor's
    // hidden slot, those two owned, LoK's default) and the hand's Str / Mag (off: the Kingdom Key's, as the hits)
    kbt_vals(v->kb, &v->kb_own);
    int kstr = kbt_key_str(), kmag = kbt_key_mag();
    v->st[0] = (CpStat){lv, (int)s->exp, cp_next_left(lv, s->exp, s->next_exp), v->hp[0], v->hp_max[0], v->mp[0], v->mp_max[0],
                        0, s->ap_max, g_tc_drive_max ? g_tc_drive_max() : -1 /* (s320 drive: max bars; off = "--") */, -1 /* no bonus levels yet */, s->str + kstr, s->mag + kmag, s->def, {0, 0, 0, 0}};
    v->eq_base_str = s->str, v->eq_base_mag = s->mag;
    v->ab_n = 0, v->ab_ap_max = s->ap_max;   // (TOTK_SORA_ABIL off: no abilities)
    if (abt_on()) {   // (s320 menuc, LoK camp_vals) the learned list, the equipped mask, AP used / max (Status and the page)
        v->ab_n = abt_list(v->ab_id, (int)(sizeof v->ab_id / sizeof v->ab_id[0]));
        v->ab_on = abt_mask(), v->ab_ap_max = abt_ap_max();
        v->st[0].ap_used = ab_used(v->ab_on), v->st[0].ap_max = v->ab_ap_max;
    }
    for (int i = 0; i < CUST_SLOTS; i++) v->sc[i] = CUST_EMPTY;   // (no magic yet: slice D)
    v->sp_hide = (1 << CUST_NSPELL) - 1;
    if (g_tc_cust_vals) g_tc_cust_vals(v);   // (s322 cust: Sora's shortcuts, LoK camp_vals)
    v->db_real_lv = lv;
    for (int r = 0; r < CP_DB_BASE_ROWS; r++) v->db_v[r] = tc_dbm_state(r);
#if SORA_COOPDBG
    if (g_tc_dbc_vals) g_tc_dbc_vals(v);   // (s325 tcoop06: LoK camp_vals' dbc_menu_vals, rows CP_DB_BASE_ROWS..)
#endif
    if (g_tc_party_have) v->db_party_have = g_tc_party_have(), v->db_party_none = 1;   // (s321 p1, LoK camp_vals: + "None" last)
    v->sh_cur = -1;
    if (g_tc_gear_vals) g_tc_gear_vals(v);   // (s321 gear: the Armor / Shield rows, the TotK Weapons tab, Def + armour + shield)
    LOG("camp: values: LV %d EXP %u (next %u) HP %d/%d Str %d Mag %d Def %d AP %d/%d, abilities %d", lv, s->exp, s->next_exp,
        v->hp[0], v->hp_max[0], v->st[0].str, v->st[0].mag, v->st[0].def, v->st[0].ap_used, v->st[0].ap_max, v->ab_n);
}

// LoK camp_pic: the Equipment page's Keyblade picture (only with TOTK_SORA_CAMP_PAGES=1; no BotW item pictures)
static void tc_pic(CsOut *o) {
    int kb, a;
    float r[4];
    if (!o || o->n >= o->cap || !TCX.itempic_ready || !cp_eq_pic(&TC.page, &kb, r) || (a = cp_eq_pic_alpha(&TC.page)) <= 0 || !TCX.itempic_ready()) return;
    if (cp_pic_quad(&o->q[o->n], kb, r[0], r[1], r[2], r[3], (uint8_t)(a > 255 ? 255 : a))) o->n++;
}
static void tc_send(int n) {
    if (n > 0) {
        for (int i = 0; i < n; i++) tc_quad_from_lok(&g_tc_q[i], &g_tc_lok[i]);
        TCX.quads(g_tc_q, n), TC.drew = true;
    } else if (TC.drew) TCX.quads(NULL, 0), TC.drew = false;
}
static void tc_block(uint64_t mask) {
    if (!mask && !TC.blocking) return;
    TCX.block(mask);
    TC.blocking = mask != 0;
}
static void tc_abort(const char *why) {
    if (TC.page.state != CP_CLOSED) {
        char scr[300] = "";
        if (TCX.screens) TCX.screens(scr, sizeof scr);
        LOG("camp: abort %s (screens: %s)", why, scr);
        TC.aborts++;
    }
    TC.page.state = CP_CLOSED;
    if (TC.drew && TCX.quads) TCX.quads(NULL, 0);
    TC.drew = false;
    if (TC.blocking && TCX.block) TCX.block(0);
    TC.blocking = false, TC.pulse_prev = false, TC.run_bad = 0;
}

// LoK PAUSE_STATE: 2 = TotK paused (its pause screen open; on the present side also: the player update stopped)
static uint32_t tc_pause_state(bool present_side) {
    char scr[600];
    if (TCX.screens && TCX.screens(scr, sizeof scr) > 0) {
        size_t l = strlen(TC.pause_name);
        for (const char *p = scr; (p = strstr(p, TC.pause_name)); p += l)
            if ((p == scr || p[-1] == ' ') && (p[l] == 0 || p[l] == ' ')) return 2;
    }
    if (present_side && TCX.since_update_ms && TCX.since_update_ms() > 150) return 2;
    return 0;
}

// the world_ok gate (LoK camp_frame: running world, Link alive, no event): + opens the menu only in free play
static const char *tc_world_why(const TcIn *in) {
    if (!in->in_world) return "no world";
    if (in->life <= 0) return "Link not alive";
    if (!in->sora_shown) return "Sora not drawn";
    if (in->wflags & 1) return "event";
    if (in->wflags & 2) return "loading";
    if ((in->wflags & 4) && !in->hud_only) return "a screen is open";
    return NULL;
}

static void tc_request(const char *how) {
    cp_request(&TC.page, 0, true);   // (judged at the + edge, as LoK: TotK's pause is that same +)
    if (TC.page.state == CP_CLOSED) return;
    tc_vals(&TC.v, &TC.snap);
    TC.opens++, TC.run_bad = 0, TC.pulse_prev = false;
    LOG("camp: + in free play (%s): KH2 menu opening over TotK's pause", how);
}

// one tick of the menu (LoK camp_frame after its request part), either thread
static void tc_tick(uint32_t pause, uint64_t press, uint64_t held, float stick_y) {
    int st0 = TC.page.state, row0 = TC.page.row, page0 = TC.page.page;
    TC.page.held_btn = held;
    bool refuse = false;   // (A on a row whose slice is not here yet: the error sound, the page stays)
    if (!TC.pages && st0 == CP_OPEN && page0 == 0 && TC.page.layout_l2 == 1 && (press & CP_BTN_A) && !(press & (CP_BTN_B | CP_BTN_PLUS)) &&
        ((row0 == CP_ROW_EQUIP && !kbt_on() && !(g_tc_gear_on && g_tc_gear_on())) || (row0 == CP_ROW_ABIL && !abt_on()) || (row0 == CP_ROW_CUST && !g_tc_cust_set)))   // (s320 menub / menuc: Equipment with TOTK_SORA_KB=1, Abilities with TOTK_SORA_ABIL=1)
        press &= ~CP_BTN_A, refuse = true;
    {   // (LoK s249) time based: this tick = how many 60 Hz steps
        double now = TCX.now_ms();
        if (st0 == CP_WAIT_PAUSE && TC.page.timer == 0) TC.acc = 0.5, g_cp_steps = 1;
        else {
            TC.acc += (now - TC.t_prev) * 0.06;
            int st = (int)TC.acc;
            if (st > 4) st = 4, TC.acc = 0.5;
            else TC.acc -= st;
            g_cp_steps = st < 0 ? 0 : st;
        }
        TC.t_prev = now;
    }
    CsOut o = {.q = g_tc_lok, .n = 0, .cap = TC_QUADS};
    CpOut out;
#if SORA_COOPDBG
    if (TC.page.state == CP_OPEN && g_tc_dbc_tick) g_tc_dbc_tick(&TC.page, &TC.v);   // (s325 tcoop06: LoK camp_frame, before cp_tick)
#endif
    cp_tick(&TC.page, &TC.seq, &o, pause, press, stick_y, &TC.v, &out);
    if (refuse) out.se = CP_SE_ERROR, out.log = row0 == CP_ROW_EQUIP ? "Equipment: not in Tears of the Keyblade yet"
                                               : row0 == CP_ROW_ABIL ? "Abilities: not in Tears of the Keyblade yet" : "Customize: not in Tears of the Keyblade yet";
    if (g_tc_gear_out) g_tc_gear_out(&out);   // (s321 gear: before the kb_set block, which clears wpn_set)
    if (out.kb_set && kbt_on()) {   // (s320 menub, LoK camp_frame's kb_set block) the pick, then Status Str / Mag from it
        if ((out.kb_swap ? kbt_swap_v(out.kb_slot, out.kb_id, "camp") : kbt_set_v(out.kb_slot, out.kb_id, "camp")) >= 0) tc_vals(&TC.v, &TC.snap);
        else out.se = CP_SE_ERROR;
        out.kb_set = 0, out.wpn_set = 0;
    }
    if (out.ab_set && abt_on()) {   // (s320 menuc, LoK camp_frame's ab_set block) the page's mask, checked again; refused = back
        if (abt_menu_set(out.ab_on, out.ab_id) < 0) out.se = CP_SE_ERROR, TC.page.ab_on = abt_mask();
        tc_vals(&TC.v, &TC.snap);
        out.ab_set = 0;
    }
    if (out.sc_set && g_tc_cust_set) {   // (s322 cust, LoK camp_frame's sc_set block) the shortcut, then the page's copy from it
        if (g_tc_cust_set(out.sc_slot, out.sc_spell, "camp") < 0) out.se = CP_SE_ERROR;
        tc_vals(&TC.v, &TC.snap);
        memcpy(TC.page.sc, TC.v.sc, sizeof TC.page.sc);
        LOG("camp: shortcut %d -> %s", out.sc_slot, cust_str(out.sc_spell));
        out.sc_set = 0;
    }
    if (out.ab_set || out.sc_set || out.kb_set || out.wpn_set || out.sh_set || out.ar_set)   // (TOTK_SORA_CAMP_PAGES=1 test only)
        LOG("camp: %s change NOT kept (no %s in Tears of the Keyblade yet)", out.ab_set ? "ability" : out.sc_set ? "shortcut" : "equipment",
            out.ab_set ? "abilities" : out.sc_set ? "magic" : "Keyblades");
#if SORA_COOPDBG
    if (out.db_set && out.db_set - 1 >= CP_DB_BASE_ROWS) {   // (s325 tcoop06, LoK camp_frame) a Co-op Tests row: its own handler, nothing saved
        int row = out.db_set - 1, got = g_tc_dbc_set ? g_tc_dbc_set(row - CP_DB_BASE_ROWS, out.db_val, "camp Co-op Tests") : -1;
        memcpy(TC.v.db_v + CP_DB_BASE_ROWS, TC.page.db_v + CP_DB_BASE_ROWS, sizeof(int) * DBC_N);
        if (g_tc_dbc_vals) g_tc_dbc_vals(&TC.v);   // (the status rows / names read again too)
        memcpy(TC.page.db_v + CP_DB_BASE_ROWS, TC.v.db_v + CP_DB_BASE_ROWS, sizeof(int) * DBC_N);
        memcpy(TC.page.db_fname, TC.v.db_fname, sizeof TC.page.db_fname);
        TC.page.db_rebuild = 1;
        if (got != out.db_val) out.se = CP_SE_ERROR;
        out.db_set = 0;
    }
#endif
    if (out.db_set) {   // (LoK: apply, then show what is really in force)
        int row = out.db_set - 1, got = tc_dbm_set(row, out.db_val, "camp Debug Menu");
        if (row >= 0 && row < CP_DB_ROWS) TC.page.db_v[row] = TC.v.db_v[row] = got;
        TC.page.db_rebuild = 1;
        if (got != out.db_val) out.se = CP_SE_ERROR;
        if (row == 1 || row == 4) {   // (s320 menub / menuc) Unlock Keyblades / All Abilities: the lists now (LoK re-reads them on leaving)
            int dv[CP_DB_ROWS];
            memcpy(dv, TC.v.db_v, sizeof dv);
            tc_vals(&TC.v, &TC.snap);
            memcpy(TC.v.db_v, dv, sizeof dv);
        }
    }
    static const char *const SE[] = {NULL, "submenu", "cursor", "decide", "cancel", "error"};
    if (out.se > CP_SE_NONE && out.se <= CP_SE_ERROR && TCX.sfx) TCX.sfx(SE[out.se], 1);
    if (TC.log) {
        if (out.log) LOG("camp: %s", out.log);
        if (out.log_row >= 0) LOG("camp: row %d", out.log_row);
        if (out.se == CP_SE_DECIDE || out.se == CP_SE_ERROR) LOG("camp: decide %d (page %d)", row0, page0);
    }
    if (out.draw) tc_pic(&o);
    tc_send(out.draw ? o.n : 0);
    // the pad: TotK sees nothing while the menu eats it but the + its pause needs (the opening + while it is held; the
    // close button through the pulses); a button blocked while held stays blocked until let go (sora_input.h)
    if (out.eat) tc_block(TC_ALL_BTNS & ~(out.pass_plus ? CP_BTN_PLUS : 0) & ~(TC.page.state == CP_PULSE ? TC.close_btn : 0));
    else tc_block(0);
    if (TC.page.state == CP_PULSE && st0 != CP_PULSE) TC.last_inject = -1e9;   // (a new close: its first pulse goes)
    if (TC.page.state == CP_PULSE && out.pulse_plus && !TC.pulse_prev) {
        double now = TCX.now_ms();
        if (now - TC.last_inject >= TC.repulse_ms) {   // (one press, then again only if TotK stays paused that long)
            TCX.inject(TC.close_btn, TC.inject_reads);
            TC.last_inject = now, TC.pulses++;
            LOG("camp: close press %s injected (%d reads)", TC.close_btn == CP_BTN_PLUS ? "+" : "B", TC.inject_reads);
        }
    }
    TC.pulse_prev = TC.page.state == CP_PULSE && out.pulse_plus;
    if (TC.page.state == CP_HANDOVER && st0 != CP_HANDOVER) TC.handovers++, LOG("camp: handover: TotK's own inventory (already open under the menu)");
    if (TC.page.state == CP_CLOSED && st0 != CP_CLOSED) {
        if (st0 == CP_PULSE) TC.closes++;
        if (out.log && !strncmp(out.log, "abort", 5)) {
            char scr[300] = "";
            if (TCX.screens) TCX.screens(scr, sizeof scr);
            LOG("camp: %s: screens open: %s", out.log, scr);
            TC.aborts++;
        }
        tc_block(0);
        TC.run_bad = 0, TC.pulse_prev = false;
    }
}

// ---- the two entry points
static void camp_init(void) {
    if (TC.inited) return;
    TC.inited = true;
    const char *e;
    if ((e = sora_totk_cfg("TOTK_SORA_CAMP")) && *e) TC.on = *e == '1';
#ifdef SORA_BOTW_COMMIT
    LOG("KH2 menu pages from Sora in BotW %s (SORA_BOTW_SRC at build)", SORA_BOTW_COMMIT);
#endif
    if (!TC.on) { LOG("camp OFF (TOTK_SORA_CAMP=1 = KH2's pause menu on +)"); return; }
    if ((e = sora_totk_cfg("TOTK_SORA_CAMP_PAGES")) && *e) TC.pages = *e == '1';
    if ((e = sora_totk_cfg("TOTK_SORA_CAMP_LOG")) && *e) TC.log = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_CAMP_PAUSE")) && *e) snprintf(TC.pause_name, sizeof TC.pause_name, "%s", e);
    if ((e = sora_totk_cfg("TOTK_SORA_CAMP_CLOSE")) && *e) TC.close_btn = (*e == 'b' || *e == 'B') ? CP_BTN_B : CP_BTN_PLUS;
    if ((e = sora_totk_cfg("TOTK_SORA_CAMP_INJECT_READS")) && *e) TC.inject_reads = atoi(e) < 1 ? 1 : atoi(e) > 16 ? 16 : atoi(e);
    if ((e = sora_totk_cfg("TOTK_SORA_CAMP_REPULSE_MS")) && *e) TC.repulse_ms = atoi(e) < 100 ? 100 : atoi(e);
    e = sora_totk_cfg("TOTK_SORA_CAMPSEQ");
    snprintf(TC.seq_path, sizeof TC.seq_path, "%s", e && *e ? e : "D:/SoraBotW/data/hud/camp_seq.bin");
    // the stock BotW-only parts of the pages off: no BotW weapon / armor / shield rows or pictures, built-in help text
    g_eqtabs = g_eqarmor = g_eqshield = g_botwpic = 0, g_dbgtext = 0;
#ifdef _WIN32
    char env[32];
    DWORD n = GetEnvironmentVariableA(TC_ENV, env, sizeof env);
    if (n > 0 && n < sizeof env && strstr(env, "god=1")) g_tc_god = 1, LOG("dbgmenu: God Mode ON (kept over the hot reload)");
#endif
#ifndef TC_HOST_TEST
    HMODULE exe = GetModuleHandleA(NULL);
    TCX.quads = (void (*)(const TcQuad *, int))(void *)GetProcAddress(exe, "sora_hud_quads");
    TCX.itempic_ready = (int (*)(void))(void *)GetProcAddress(exe, "sora_hud_itempic_ready");
    TCX.inject = (void (*)(uint64_t, int))(void *)GetProcAddress(exe, "sora_totk_inject");
    TCX.screens = sora_totk_screens, TCX.block = sora_totk_block, TCX.pad = sora_totk_pad;
    TCX.since_update_ms = sora_totk_since_update_ms, TCX.updates = sora_totk_updates, TCX.set_life = sora_totk_link_set_life;
    TCX.sfx = sora_sfx_event, TCX.now_ms = qpc_ms;
    LOG("camp ON: exe sora_hud_quads %s, sora_totk_inject %s, sora_hud_itempic_ready %s", TCX.quads ? "found" : "MISSING",
        TCX.inject ? "found" : "MISSING", TCX.itempic_ready ? "found" : "missing (no Keyblade pictures)");
#endif
    TC.bound = true;
}
static bool camp_on(void) { return TC.on && TC.bound; }
static bool camp_busy(void) { return camp_on() && TC.page.state != CP_CLOSED; }
__attribute__((unused)) static int camp_np_pad_owner(void) { return !camp_on() || TC.page.state == CP_CLOSED ? 1 : TC.page.state == CP_HANDOVER ? 2 : 0; }
// (s320 fixrev, review #20) the update's snapshot needs the page values (the Munny row's game read): the menu is open, or
// this update's + may open it (camp_update takes the snapshot the paused present then draws from)
static bool camp_needs_vals(const TcIn *in) { return camp_busy() || (in && (in->pressed & CP_BTN_PLUS)); }

// every player update (game thread). in = NULL: no world (the title, a load)
static void camp_update(const TcIn *in) {
    if (!camp_on()) return;
    if (!in || !in->in_world) {
        TC.snap_ok = false;
        if (TC.page.state != CP_CLOSED) tc_abort("no world");
        return;
    }
    if (!TC.loaded) tc_load();   // (once, here on the game thread at the first world: the paused present needs it ready)
    TC.snap = *in;
    const char *why = tc_world_why(in);
    TC.snap_ok = why == NULL;
    // Debug Menu: God Mode (LoK dbm_god_tick: here the life refill only; Link dead = left alone)
    if (g_tc_god && !TC_GOD_WAITS(in->life, in->max) && in->life > 0 && in->max > 0 && in->life < in->max && !(in->wflags & 2) && TCX.set_life) {
        if (TCX.set_life(in->max) >= 0 && !TC.god_refills++) LOG("dbgmenu: God Mode refilled Link's life %d -> %d (first refill)", in->life, in->max);
    }
    if (TC.page.state == CP_CLOSED) {
        if (!(in->pressed & CP_BTN_PLUS) || !TC.ok) return;
        if (why) {
            if (TC.refuse_why != why) LOG("camp: + left to TotK (%s)", why);
            TC.refuse_why = why, TC.refused++;
            return;
        }
        TC.refuse_why = NULL;
        tc_request("player update");
        if (TC.page.state == CP_CLOSED) return;
    }
    uint32_t pause = tc_pause_state(false);
    int st = TC.page.state;
    // (TotK, no LoK twin) the world runs again under a page that needs TotK paused: its pause closed by itself
    if ((st == CP_OPEN || st == CP_SWITCH || st == CP_CLOSING) && !pause) {
        if (++TC.run_bad >= 5) { tc_abort("the world runs again under the menu"); return; }
    } else TC.run_bad = 0;
    tc_tick(pause, in->pressed, in->held, (float)in->ly / 32767.0f);
}

// while TotK is paused (the exe's present thread, menua2; never at the same time as camp_update)
static void camp_present(void) {
    if (!camp_on() || !TC.ok || !TCX.pad) return;
    SoraTotkPad pad;
    memset(&pad, 0, sizeof pad);
    pad.size = sizeof pad;
    if (TC.page.state == CP_CLOSED) {
        if (g_camp_np_tick) return;   // (s332 tnopause S1: the world runs behind TotK's menu: no late edge, the pad left alone)
        // the late edge: once per pause, the + the last update did not latch (TotK paused on that very read)
        unsigned u = TCX.updates ? TCX.updates() : 0;
        if (u == TC.upd_seen) return;
        TC.upd_seen = u;
        TCX.pad(&pad);
        if (!(pad.pressed & CP_BTN_PLUS) || !TC.snap_ok || !TCX.since_update_ms || TCX.since_update_ms() > 400) return;
        tc_request("paused present, late edge");
        if (TC.page.state == CP_CLOSED) return;
        TC.late_opens++;
    } else TCX.pad(&pad);
    g_camp_np_held = pad.held;   // (s332 tnopause: the pouch rule's buttons under the handover)
    tc_tick(tc_pause_state(true), pad.pressed, pad.held, (float)pad.ly / 32767.0f);
}

static void camp_unload(void) {
    if (!camp_on()) return;
    tc_abort("driver unloaded");
    LOG("camp: opens %u (late %u), + left to TotK %u, closes %u, handovers %u, aborts %u, close presses %u, God refills %u", TC.opens,
        TC.late_opens, TC.refused, TC.closes, TC.handovers, TC.aborts, TC.pulses, TC.god_refills);
}

#ifndef TC_HOST_TEST
// the update's snapshot of Sora's level (sora_totk_levels.h TL; LV 1 while levels are off)
static void camp_in_levels(TcIn *in) {
    in->lv = TL.on ? tl_rule_lv() : 1;   // (s323 growth: LoK camp_vals sl_lv(), the Debug Sora Level)
    if (in->lv < 1 || in->lv > 99) in->lv = 1;
    const TlLevel *s = &TL_LV[in->lv - 1];
    in->exp = TL.on ? TL.exp : 0, in->next_exp = tl_next(in->lv);
    in->str = TL.on ? s->str : SL_SORA_STR, in->mag = s->mag, in->def = s->def, in->ap_max = 2 + s->ap;
}
#endif
#endif   // SORA_TOTK_NO_CAMP
