// Sora in TotK (Tears of the Keyblade), s320 drive: KH2's Drive Forms Valor + Wisdom (s321 forms2: + Limit, Master, Final),
// and the unlock gate of all five,
// ported from Legend of Kairi (D:/SoraBotW/src/sw-a41 runtime/sora_form.h, sora_unlock.h, sora_dbgmenu.h's Drive rows,
// sora.c's Drive menu / Wisdom shot; same names, same rules, same log words where the brief asks for none). Included
// once by sora_totk.c right after sora_totk_drive.h (the gauge + form levels). Game thread only.
//
// Drive (LoK sora_form.h): the command menu's Drive slot (TOTK_SORA_MAGIC=1: the menu) -> the Drive page (one row per
// unlocked form, greyed below its cmd Cost in bars, in the air, or for a form not built in Tears) -> A: the cost spent (a
// full gauge loses its partial bar, re:0x3C2780) -> base Sora's CHANGEFORM (motion 52, slot 210; the pad dead) -> at 40
// KH frames into it (LoK's GUESS "return 40"): full life (Link's max, sora_totk_link_set_life) + full MP, the form's
// body (its draw actor + motion bake laid over base Sora's, same KH2 slot numbers), its swing table + combo limits
// (body_<form>.json), its entry (motion 53, slot 215) -> the form gauge: (form LV - 1 + 3) bars x sstm DriveTime KH frames,
// -1 per KH frame in battle, x sstm DriveTimeRelax outside -> at 0, or the Revert command (A on the Drive slot in a form):
// base Sora back. A load = revert at once. (s320 drive2, LoK fm_other) Not driven (an event, Sora not drawn, Link's own
// state: mimic's climb / swim / ride / down verbs): a CHANGEFORM reverts; a form keeps its body (mimic draws it in Link's
// pose, both blades hidden) and its gauge holds. Link at 0 life: the form rides mimic's dying pose (LoK fmdie 1), then
// reverts (its end / the Game Over screen / the load).
// Valor: two blades (forms/valor_hits_r / _l.bin, each its own windows, one hit per (swing, window, enemy)), no Magic (cmd
// 2 DisableForm bit 1, from cmd.json), +1 Valor EXP per hit, Combo Plus at LV4 / LV6 (fmlv Ability). Wisdom: no blade
// hits; each Shoot motion frame trigger (kind 1, element 25..43) fires one bullet from the Keyblade tip (LoK s73 wshot:
// speed 20 +2 per KH frame up to 80, homes on the lock-on target by <= 0.031416 rad per frame while > 100 cm away, fades
// after 24 frames over 8; damage = Sora's Magic in KH2's formula with atkp 859's Power (SubId 0 / 768 / 1280 by the
// element, from atkp.json) x 40 % (LoK s74 user tuning)); +1 Wisdom EXP per kill in Wisdom.
// Battle (the form gauge's rate): a live enemy within 15 m of Link, or Link hit in the last 10 s (LoK pc_battle, PHH's
// stand-in for KH2's enemy awareness; GUESS for TotK's enemies).
// Unlock (USER s320 Q1): Valor + Wisdom from the start; Limit after 1 Regional Phenomena temple, Master after 2, Final
// after 4 (the Spirit Temple, IsGet.Obj_SageSoul_Zonau 0xc419ce3a, is NOT counted); Anti = any form (never a row). The
// temples = TotK's sage-soul GameData bools (Wind Rito / Fire Goron / Water Zora / Lightning Gerudo), read through the
// exe's sora_totk_gdt_u32 every 5 s (as sora_totk_kbmile.h).
// (s321 forms2, LoK sora_form.h / sora_limit.h / sora_master.h / sora_ffx.h) Limit: one blade (forms/limit_hits.bin), no
// Magic (cmd 2 DisableForm bit 3): the Magic slot is "Limit" with its four commands (sora_totk_limit.h), +1 Limit EXP per
// finishing move. Master: two blades (master_hits_r / _l.bin), Air Combo Plus at LV4 / LV6 (fmlv Ability 163, LoK
// ml_air_plus), D334's body windows (slot 736, atkp 1100 / 1101: Power / Interval / Kind from atkp.json; the shape =
// LoK's GUESS cylinder MA_BODY_R / _H), its attack fx master_fx_20..32 at his feet (frame trigger 1), +1 Master EXP per
// Drive orb of a kill. Final: two floating blades (the exe draws both Keyblades on Final's body, sora_totk_kb.h), LoK's
// default s91 / s92 bakes (final_motion_s91 / final_pose_s91, final_hits_r / _l_s92 = + the atkp Interval re-hits, the
// sphere radius and E303's body windows; each falls back to the older file), its swing fx final_fx_20..64 (frame trigger
// 1, FFX_EL's bones), +1 Final EXP per kill. Every form's entry set (LoK FX_ENTER_M / _L / _F) and its own swing SEs at
// slot + 10000 x (form + 1) when sfx.bin has formse_v1 (LoK sfx_slot; Limit's K4xx slots >= 844 stay raw).
// Keyblades (s320 drive2, LoK kb_send / sora_camp_equip.h / kbreach): every form body draws the main Keyblade + its 2nd
// blade (Valor: the Equipment page's Valor row), a pick in a form at once (sora_totk_kb.h kbt_tick); Valor's left-hand
// windows hit with that Keyblade's own reach vs Star Seeker's (the left-hand bake). Infinite Drive (Debug row 12) never
// reaches the save (sora_totk_drive.h g_dv_side_drive / _loaded); the three Drive rows ride a hot reload (SORA_TOTK_FMDBG).
// Not here: the party absorb + the party's battle flag (hooks g_fm_absorb / g_fm_party_battle for the party job: NULL
// now), the swap blend (s324 mickey2: sora_totk_fmswap.h, TOTK_SORA_FMBLEND; 0 = the cut), the Drive dim (LoK default off: user s71), Master's Aerial Dodge (job C2), Final's
// Glide / Limit's own roll / no roll in Valor (sora_totk_moves.h), the forms' own ribbons (s321 polish: sora_totk_ribbon.h,
// LoK blade_hits_one + sora_ffx.h windows at slot + 10000 x (form + 1) + fairfx).
// Each form's own speeds (body_<form>.json): sora_totk_move.h (TOTK_SORA_MOVE).
//
// Settings: TOTK_SORA_DRIVE=1 (sora_totk_drive.h; off = nothing here), TOTK_SORA_FORMS_DIR=<dir> (the launcher's
// sora-data\forms; dev default D:/SoraBotW/data/forms), TOTK_SORA_FORMS_LOG=0 (fewer lines).
// TEST AIDS: TOTK_SORA_FORM_TEST=1..5 (Valor | Wisdom | Limit | Master | Final: the real Drive once Sora stands free on the ground: paid when the
// gauge holds the cost, free after 60 s of world time without it), TOTK_SORA_FMTIME=<KH frames> (the form gauge at entry
// instead of its bars: a short form for a run). Debug Menu rows (the + menu): 2 Drive Forms (every form unlocked), 12
// Infinite Drive, 13 Drive Form (Off / Valor .. Anti; s321 anti: Anti while TOTK_SORA_ANTI is on: free, no roll, LoK).
// (s321 anti) Anti Form = sora_totk_anti.h (the roll on a Drive, the points, its rules); TOTK_SORA_FORM_TEST=6 = Anti.
// (s320 drive2) TEST AIDS: TOTK_SORA_FORM_KBTEST=<row> | v<row> (2 s into a form: KB_TAB row <row> picked for the main
// hand | Valor's slot as the Equipment page does, a swap when the other slot holds it), TOTK_SORA_INFDRIVE_TEST=1 (the
// Debug row Infinite Drive ON 3 s into the world: with QUICKSAVE / QUICKLOAD, what the save gets).
#pragma once
__declspec(dllimport) int sora_totk_link_set_life(int32_t life);
__declspec(dllimport) int sora_draw_actor_load(const char *model_path, const char *pose_path);
__declspec(dllimport) void sora_draw_set_body(int id);

#define SP_DRIVE 4           // A.special: CHANGEFORM / a form's entry plays (combo SP_ATTACK 1, magic SP_MAGIC 2, items SP_ITEM 3)
#define MOT_CHANGEFORM 52    // A120 (base Sora slot 210)
#define MOT_FORM_ENTRY 53    // A121 (Valor / Wisdom slot 215)
#define FM_SWAP_AT 40.0f     // KH frames into CHANGEFORM (LoK GUESS: the motion's "return 40")
#define FM_SUB 3             // M.sub: the Drive page (magic 1, abilcmd 2, items 4)
#define FM_FORMS_DEF "D:/SoraBotW/data/forms"
#define FM_BATTLE_M 15.0f    // (LoK PC_BATTLE_CM 1500 cm)
#define FM_HIT_HOLD_S 10.0   // (LoK PC_BATTLE_HIT_HOLD 300 presents ~ 10 s)
#define FM_GATE_EVERY 5.0
#define FM_TEST_WAIT 60.0
#define FM_MAXMOT 128
#define FM_NB (FORM_ANTI + 1)    // (s321 forms2) the forms with a body: Valor .. Final (s321 anti: + Anti, TOTK_SORA_ANTI)
#define SP_LIMIT 6               // (s321 forms2) A.special: a Limit command's step plays (sora_totk_limit.h; kbthrow 5)
int sora_sfx_hit(int atkp_row, float gain, const float pos[3]);   // (sora_totk_sfx.c = BotW's sora_sfx.c)
#ifndef DU_CMD_REFUSED
#define DU_CMD_REFUSED(what) false   // (s325 tcoop05b: the co-op duel refuses Drive / Limits / summons, sora_totk_netfx.h; single player: never)
#endif

typedef struct { const char *name, *file; int label; bool no_menu, built; } FmForm;
// (LoK FM_FORMS; label = the HUD's cmd.bin label of its Drive page row; no_magic comes from cmd.json, below)
static const FmForm FM_FORMS[FM_NFORMS] = {
    [FORM_VALOR] = {"Valor", "valor", 8, false, true},
    [FORM_WISDOM] = {"Wisdom", "wisdom", 10, false, true},
    [FORM_LIMIT] = {"Limit", "limit", 11, false, true},     // (s321 forms2)
    [FORM_MASTER] = {"Master", "master", 12, false, true},
    [FORM_FINAL] = {"Final", "final", 13, false, true},
    [FORM_ANTI] = {"Anti", "anti", 14, true, false},
};
// the Regional Phenomena temples (USER s320 Q1; hashes = murmur3 of the names, checked against km_mm3 at start)
static const struct { const char *temple, *flag; uint32_t hash; } FM_TEMPLES[4] = {
    {"Wind", "IsGet.Obj_SageSoul_Rito", 0x3d8e285bu},
    {"Fire", "IsGet.Obj_SageSoul_Goron", 0x0695f2c9u},
    {"Water", "IsGet.Obj_SageSoul_Zora", 0xe39184a3u},
    {"Lightning", "IsGet.Obj_SageSoul_Gerudo", 0x9a01509du},
};
static const int FM_TEMPLES_NEED[FM_NFORMS] = {0, 0, 1, 2, 4, 0};

enum { FM_BASE, FM_CHANGE, FM_FORM };
static struct {
    bool on, loaded, log;
    int st, form;                  // FM_*, the form driven / being driven
    float clock, t, total;         // KH frames into CHANGEFORM; the form gauge
    int actor[FM_NB];              // Valor .. Anti draw actors (-1 = not loaded)
    Mot mots[FM_NB][FM_MAXMOT];
    int nmots[FM_NB];
    HitSlot hits[FM_NB][2][64];    // each form's right / left blade (Wisdom none, Limit one)
    int nhits[FM_NB][2];
    bool no_magic[FM_NFORMS];      // cmd 2 (Magic) DisableForm bit form + 1
    char dir[600];
    int pending;                   // a Drive page A (-1 none), run after the combo
    bool revert_cmd;
    const char *rev_why;
    // the gate
    int (*u32)(int, uint32_t, uint32_t *);
    int temples, temple_bits, fake;   // fake >= 0: the Debug row's count
    bool gate_read, gate_said;
    double gate_next;
    // battle
    bool battle;
    double hit_at;
    int32_t life_prev;
    // test aids
    int test;
    bool test_done;
    double test_t0;
    float fmtime;
    // Debug rows
    int inf, want, wait;
    bool ours;
    int dg_prev;
    const char *want_why;
    // sounds / fx
    int se_sphere;
    // (s320 drive2) Link's own state (LoK "not driven"), the dying pose's grace, test aids
    bool away;
    int die_wait;
    int kbtest;              // TOTK_SORA_FORM_KBTEST: KB_TAB row + 1 for the main hand (< 0: -(row + 1) for Valor's slot); 0 off
    bool kbtest_done, inftest, inftest_done;
    double form_t0, inf_t0;  // world s Sora entered the form (the KBTEST aid waits 2 s); the first driven update (INFDRIVE_TEST)
} FM = {.actor = {-1, -1, -1, -1, -1, -1}, .pending = -1, .fake = -1, .life_prev = -1, .log = true, .se_sphere = -1};
// (s320 drive2) hooks for the party job (none in Tears yet: NULL = as now). LoK fm_absorb: the form's member leaves the
// field at the entry and comes back at the revert (Valor Goofy, Wisdom Donald); LoK's battle = the party's battle flag
// (P.on && P.combat && P.battle): >= 0 = that, -1 / NULL = the stand-in below (a live enemy within 15 m / Link hit in 10 s)
static void (*g_fm_absorb)(int form, bool absorbed);
static int (*g_fm_party_battle)(void);

static bool fm_in_form(void) { return FM.st != FM_BASE; }
static bool fm_in_wisdom(void) { return FM.st == FM_FORM && FM.form == FORM_WISDOM; }
static bool fm_in_valor(void) { return FM.st == FM_FORM && FM.form == FORM_VALOR; }
static int fm_temples(void) { return FM.fake >= 0 ? FM.fake : FM.temples; }
// (LoK sora_unlock.h ul_form_unlocked) Anti = any form unlocked (Valor always is)
static bool fm_unlocked(int f) { return f >= 0 && f < FM_NFORMS && fm_temples() >= FM_TEMPLES_NEED[f]; }
static bool anti_on(void);   // (s321 anti, sora_totk_anti.h: TOTK_SORA_ANTI + its bake numbers read)
// (s321 anti) Anti is built in Tears while TOTK_SORA_ANTI is on (off = "not built", exactly as before)
static bool fm_built(int f) { return f >= 0 && f < FM_NFORMS && (FM_FORMS[f].built || (f == FORM_ANTI && anti_on())); }
static bool fm_ready(int f) {
    return f >= 0 && f < FM_NB && fm_built(f) && DV.body[f].ok && FM.actor[f] > 0 && FM.nmots[f] > 0 && fm_unlocked(f);
}
// (s321 forms2; LoK fm_form_bars / the five lv functions) a form's level
static int fm_form_lv(int f) {
    return f == FORM_VALOR ? vl_lv() : f == FORM_WISDOM ? wl_lv() : f == FORM_LIMIT ? ll_lv() : f == FORM_MASTER ? ml_lv() : f == FORM_FINAL ? ff_lv() : 1;
}
static float anti_gauge_bars(void);   // (s321 anti: AntiFormDriveCount - 2 + 3 = 6 bars)
static float fm_form_bars(int f) {   // (LoK fm_form_bars; re:0x3C17C0: (LV - 1 + 3) bars)
    return f == FORM_VALOR ? vl_gauge_bars() : f == FORM_LIMIT ? ll_gauge_bars() : f == FORM_MASTER ? ml_gauge_bars()
         : f == FORM_FINAL ? ff_gauge_bars() : f == FORM_ANTI ? anti_gauge_bars() : wl_gauge_bars();
}
static int fm_rows(int rf[FM_NFORMS]) {   // the Drive page rows: the unlocked menu forms (>= 1)
    int n = 0;
    for (int f = 0; f < FM_NFORMS; f++)
        if (!FM_FORMS[f].no_menu && fm_unlocked(f)) rf[n++] = f;
    if (!n) rf[n++] = 0;
    return n;
}
static bool g_fm_air;   // (LoK ACT_AIR: Link's phase is not the ground)
static int fm_state(int f) {   // KH2 entry state: 0 usable, 5 greyed
    if (f < 0 || f >= FM_NFORMS) return 5;
    return !fm_in_form() && fm_ready(f) && DG.bars >= DV.cost[f] && !g_fm_air ? 0 : 5;
}
static bool fm_no_magic(void) { return fm_in_form() && (FM.st == FM_CHANGE || FM.no_magic[FM.form]); }
static bool anti_revert_ok(void);   // (s321 anti, LoK: KH2 greys Anti's Revert in battle, re:0x3F36C0)
static int fm_top_state(void) {
    if (FM.st == FM_FORM) return FM.form == FORM_ANTI && !anti_revert_ok() ? 5 : 0;   // (Revert)
    bool any = false;
    for (int f = 0; f < FM_NFORMS; f++) any |= fm_ready(f);
    return FM.st == FM_BASE && any ? 0 : 5;
}
static bool fm_gauge(int *bars, int *fill, int *max) {   // the form gauge on the Drive plate; false = not in a form
    if (FM.st != FM_FORM) return false;
    float t = FM.t < 0 ? 0 : FM.t, dt = DV.drive_time;
    *max = (int)(FM.total / dt + 0.5f);
    *bars = (int)(t / dt);
    *fill = (int)((t - (float)*bars * dt) * 100 / dt);
    if (*bars >= *max) *bars = *max, *fill = 100;
    return true;
}
static bool dbm_form_hold(void) { return FM.inf || (FM.want && FM.ours && FM.st == FM_FORM && FM.form == FM.want - 1); }

// ---- the swing table + limits (LoK PTYA / F_COMBO_* per form)
static void fm_tables(int f) {
    if (f < 0 || f >= FM_NB || !DV.body[f].ok) {
        g_ptya = kh_ptya, g_nptya = (int)(sizeof kh_ptya / sizeof *kh_ptya) < PTYA_MAX ? (int)(sizeof kh_ptya / sizeof *kh_ptya) : PTYA_MAX;
        g_combo_ground = KH_COMBO_GROUND, g_combo_air = KH_COMBO_AIR, g_combo_fin = KH_COMBO_FINISHERS;
        return;
    }
    const DvBody *b = &DV.body[f];
    g_ptya = b->ptya, g_nptya = b->n < PTYA_MAX ? b->n : PTYA_MAX;
    g_combo_ground = b->combo_ground + (f == FORM_VALOR ? vl_combo_plus() : 0);   // (LoK VALOR_COMBO_GROUND + vl_combo_plus)
    g_combo_air = b->combo_air + (f == FORM_MASTER ? ml_air_plus() : 0), g_combo_fin = b->combo_fin;   // (LoK MASTER_COMBO_AIR + ml_air_plus)
}
// combo.h hit_windows: a form's blades (LoK hit_slot_form + blade_hits: blade 0 in a swing or a Limit command, the 2nd
// blade of Valor / Master / Final in a swing; Wisdom none: its shots hit) / base Sora (-1)
static int fm_hit_blades(int slot, const HitSlot *hs[2]) {
    if (FM.st != FM_FORM || !g_fm_mots) return -1;
    int f = FM.form;
    if (f == FORM_WISDOM || f >= FM_NB || (A.special != SP_ATTACK && A.special != SP_LIMIT)) return 0;
    int nb = f == FORM_LIMIT || A.special != SP_ATTACK ? 1 : 2;
    for (int b = 0; b < nb; b++)
        for (int i = 0; i < FM.nhits[f][b]; i++)
            if (FM.hits[f][b][i].slot == slot) { hs[b] = &FM.hits[f][b][i]; break; }
    return nb;
}
static void fm_on_blade_hit(int atkp) {   // (LoK sora.c blade hit: vl_hit in Valor, then dg_hit)
    if (fm_in_valor()) vl_hit();
    dg_hit(atkp);
}
static void fm_on_kill(int pct, int flags) {   // (LoK sl_kill: the orbs carry the kill's Drive points when they dropped)
    if (!orb_kill_took()) dg_kill(pct, flags);
    wl_kill(flags);
    if (FM.st == FM_FORM && FM.form == FORM_MASTER) ml_kill(pct, flags);   // (s321 forms2, LoK ml_kill / fl_kill)
    if (FM.st == FM_FORM && FM.form == FORM_FINAL) ff_kill(flags);
}
// (s321 forms2, LoK sfx_slot) a form's motions play the triggers of the FORM's own mset, packed in sfx.bin at slot + 10000 x
// (form + 1) when it has the marker formse_v1; Limit's own K4xx slots (>= 844) stay raw (LoK s91); else the raw slot
static int fm_sfx_slot(int slot) {
    static int pack = -1;
    if (FM.st != FM_FORM || !g_fm_mots) return slot;
    if (pack <= 0) pack = sora_sfx_id("formse_v1") >= 0;   // (sfx.bin loads on a worker: asked again until it answers)
    if (!pack || (FM.form == FORM_LIMIT && slot >= 844)) return slot;
    return slot + 10000 * (FM.form + 1);
}
static bool fm_swing_veto(void) { return FM.st == FM_CHANGE; }

// ---- KH2's Drive effects + sounds (LoK s70 / s73 / s87c: each element on its KH2 bone, moved there every update)
typedef struct { const char *name; int bone; } FmFxDef;
static const FmFxDef FX_CHANGE[] = {{"drive_sphere", -1}, {"drive_glow_2", 67}, {"drive_glow_3", 2}, {"drive_glow_4", 170},
    {"drive_glow_5", 78}, {"drive_glow_6", 177}, {"drive_glow_7", 85}, {"drive_glow_8", 40}, {"drive_glow_9", 11},
    {"drive_glow_10", 41}, {"drive_glow_11", 12}, {"drive_glow_12", 44}, {"drive_glow_13", 15}};
static const FmFxDef FX_ENTER[] = {{"valor_enter_0", -1}, {"valor_enter_1", 67}, {"valor_enter_2", 2}, {"valor_enter_3", 170},
    {"valor_enter_4", 78}, {"valor_enter_5", 177}, {"valor_enter_6", 85}, {"valor_enter_7", 40}, {"valor_enter_8", 11},
    {"valor_enter_9", 41}, {"valor_enter_10", 12}, {"valor_enter_11", 44}, {"valor_enter_12", 15}, {"valor_enter_100", 67},
    {"valor_enter_101", 67}, {"valor_enter_102", 67}};
static const FmFxDef FX_ENTER_W[] = {{"wisdom_enter_0", -1}, {"wisdom_enter_1", 67}, {"wisdom_enter_2", 2},
    {"wisdom_enter_3", 170}, {"wisdom_enter_4", 78}, {"wisdom_enter_5", 177}, {"wisdom_enter_6", 85}, {"wisdom_enter_7", 11},
    {"wisdom_enter_8", 40}, {"wisdom_enter_9", 41}, {"wisdom_enter_10", 12}, {"wisdom_enter_11", 44}, {"wisdom_enter_12", 15},
    {"wisdom_enter_100", -1}, {"wisdom_enter_101", 67}, {"wisdom_enter_102", 67}};
// (s321 forms2, LoK s89 / s92) Master's / Limit's / Final's entry (slot 215 triggers = <form>.0..12 + 100..102, the
// recording's bones; 0x4005 / 0x4006 = the Keyblade hands 178 / 86: LoK GUESS)
static const FmFxDef FX_ENTER_M[] = {{"master_enter_0", -1}, {"master_enter_1", 67}, {"master_enter_2", 2},
    {"master_enter_3", 170}, {"master_enter_4", 78}, {"master_enter_5", 177}, {"master_enter_6", 85}, {"master_enter_7", 40},
    {"master_enter_8", 11}, {"master_enter_9", 41}, {"master_enter_10", 12}, {"master_enter_11", 44}, {"master_enter_12", 15},
    {"master_enter_100", 178}, {"master_enter_101", 85}, {"master_enter_102", 86}};
static const FmFxDef FX_ENTER_L[] = {{"limit_enter_0", -1}, {"limit_enter_1", 67}, {"limit_enter_2", 2},
    {"limit_enter_3", 170}, {"limit_enter_4", 78}, {"limit_enter_5", 177}, {"limit_enter_6", 85},
    {"limit_enter_7", 11}, {"limit_enter_8", 40}, {"limit_enter_9", 41}, {"limit_enter_10", 12},
    {"limit_enter_11", 44}, {"limit_enter_12", 15}, {"limit_enter_100", -1}, {"limit_enter_101", 67},
    {"limit_enter_102", 67}};
static const FmFxDef FX_ENTER_F[] = {{"final_enter_0", -1}, {"final_enter_1", 67}, {"final_enter_2", 2},
    {"final_enter_3", 170}, {"final_enter_4", 78}, {"final_enter_5", 177}, {"final_enter_6", 85},
    {"final_enter_7", 40}, {"final_enter_8", 11}, {"final_enter_9", 41}, {"final_enter_10", 12},
    {"final_enter_11", 44}, {"final_enter_12", 15}, {"final_enter_100", -1}, {"final_enter_101", 178},
    {"final_enter_102", 86}};
// (s321 anti, LoK s92 b6-formfx FX_ENTER_A: anti.0..12 + 100..102, the recording's bones)
static const FmFxDef FX_ENTER_A[] = {{"anti_enter_0", -1}, {"anti_enter_1", 67}, {"anti_enter_2", 2},
    {"anti_enter_3", 170}, {"anti_enter_4", 78}, {"anti_enter_5", 177}, {"anti_enter_6", 85}, {"anti_enter_7", 40},
    {"anti_enter_8", 11}, {"anti_enter_9", 41}, {"anti_enter_10", 12}, {"anti_enter_11", 44}, {"anti_enter_12", 15},
    {"anti_enter_100", -1}, {"anti_enter_101", 67}, {"anti_enter_102", 67}};
static const FmFxDef FX_REVERT[] = {{"drive_revert_15", 67}, {"drive_revert_16", 67}, {"drive_revert_17", 2},
    {"drive_revert_18", 170}, {"drive_revert_19", 78}, {"drive_revert_20", 177}, {"drive_revert_21", 85},
    {"drive_revert_22", 40}, {"drive_revert_23", 11}, {"drive_revert_24", 41}, {"drive_revert_25", 12},
    {"drive_revert_26", 44}, {"drive_revert_27", 15}};
enum { FXS_CHANGE = 1, FXS_ENTER, FXS_REVERT };
#define FX_LIVE_N 48
static struct { int h, bone, set; } g_fmfx[FX_LIVE_N];
static int g_nfmfx, g_fmfx_pending;
static float g_fmfx_pose[POSE_BUF_BONES * 12];
#define FM_SE_VOL 0.6f   // (LoK s89b user: drive SEs "slightly loud", fmsevol 60)
static int fm_se(const char *name, const char *what) {
    int h = sora_sfx_event(name, FM_SE_VOL);
    if (FM.log) LOG("[form] %s SE '%s' -> %d%s", what, name, h, h < 0 ? " (not in sfx.bin?)" : "");
    return h;
}
static void fm_fx_end(int set, float fade) {   // set 0 = all
    for (int i = 0; i < g_nfmfx; i++)
        if (g_fmfx[i].h >= 0 && (!set || g_fmfx[i].set == set)) {
            if (fade > 0) dv_fx_fadeout(g_fmfx[i].h, fade);
            else dv_fx_kill(g_fmfx[i].h);
            g_fmfx[i].set = 0;
        }
}
static void fm_fx_bone_world(int bone, bool pose_ok, const float feet[3], float face, float out[3]) {
    int nb = sora_draw_bone_count();
    if (bone < 0 || !pose_ok || bone >= nb) { memcpy(out, feet, 12); return; }
    const float *q = g_fmfx_pose + bone * 12 + 9;
    float s = sinf(face), c = cosf(face);
    out[0] = feet[0] + (c * q[0] + s * q[2]) * KH_SCALE, out[1] = feet[1] + q[1] * KH_SCALE, out[2] = feet[2] + (-s * q[0] + c * q[2]) * KH_SCALE;
}
static void fm_fx_tick(const float feet[3], float face) {
    bool any = g_fmfx_pending != 0;
    for (int i = 0; i < g_nfmfx && !any; i++) any = g_fmfx[i].h >= 0;
    if (!any) { g_nfmfx = 0; return; }
    int nb = sora_draw_bone_count();
    bool pose_ok = S.mot && nb > 0 && nb <= POSE_BUF_BONES && sora_draw_slot_pose(S.mot->slot, S.clock, g_fmfx_pose);
    if (g_fmfx_pending) {
        int set = g_fmfx_pending;
        g_fmfx_pending = 0;
        int fo = FM.form;
        const FmFxDef *ent = fo == FORM_WISDOM ? FX_ENTER_W : fo == FORM_MASTER ? FX_ENTER_M : fo == FORM_LIMIT ? FX_ENTER_L
                           : fo == FORM_FINAL ? FX_ENTER_F : fo == FORM_ANTI ? FX_ENTER_A : FX_ENTER;   // (s321 anti)
        int nent = fo == FORM_WISDOM ? (int)(sizeof FX_ENTER_W / sizeof *FX_ENTER_W) : fo == FORM_MASTER ? (int)(sizeof FX_ENTER_M / sizeof *FX_ENTER_M)
                 : fo == FORM_LIMIT ? (int)(sizeof FX_ENTER_L / sizeof *FX_ENTER_L) : fo == FORM_FINAL ? (int)(sizeof FX_ENTER_F / sizeof *FX_ENTER_F)
                 : fo == FORM_ANTI ? (int)(sizeof FX_ENTER_A / sizeof *FX_ENTER_A) : (int)(sizeof FX_ENTER / sizeof *FX_ENTER);
        const FmFxDef *d = set == FXS_CHANGE ? FX_CHANGE : set == FXS_ENTER ? ent : FX_REVERT;
        int n = set == FXS_CHANGE ? (int)(sizeof FX_CHANGE / sizeof *FX_CHANGE) : set == FXS_ENTER ? nent : (int)(sizeof FX_REVERT / sizeof *FX_REVERT);
        int ok = 0;
        for (int k = 0; k < n; k++) {
            int j = 0;
            while (j < g_nfmfx && g_fmfx[j].h >= 0) j++;
            if (j >= FX_LIVE_N) break;
            float p[3];
            fm_fx_bone_world(d[k].bone, pose_ok, feet, face, p);
            int h = sora_fx_event(d[k].name, p, face, KH_SCALE);
            if (h < 0) continue;
            g_fmfx[j].h = h, g_fmfx[j].bone = d[k].bone, g_fmfx[j].set = set, ok++;
            if (j == g_nfmfx) g_nfmfx++;
        }
        LOG("[form] fx set %d: %d of %d elements spawned (pose %s)%s", set, ok, n, pose_ok ? "ok" : "none",
            ok ? "" : " (fx.bin without the Drive rows?)");
    }
    if (FM.st == FM_FORM && S.motion != MOT_FORM_ENTRY) fm_fx_end(FXS_ENTER, 15);   // (LoK GUESS: the entry loops end with A121)
    for (int i = 0; i < g_nfmfx; i++) {
        if (g_fmfx[i].h < 0) continue;
        if (!dv_fx_alive(g_fmfx[i].h)) { g_fmfx[i].h = -1; continue; }
        float p[3];
        fm_fx_bone_world(g_fmfx[i].bone, pose_ok, feet, face, p);
        dv_fx_move(g_fmfx[i].h, p, face);
    }
}

// ---- (s321 forms2) a form's swing fx at its motions' frame triggers (id 1, the element as param): Master's master_fx_20..32
// at his feet (LoK sora_master.h ma_fx_tick: no SE, faded when the swing ends), Final's final_fx_20..64 on FFX_EL's bones
// + their SE (LoK sora_ffx.h ffx_tick, the s93 fx.bin rows; faded when cut short / out of Final)
typedef struct { int16_t el, bone; } FmTrigEl;
static const FmTrigEl FFX_EL[] = {   // (LoK: 0x4000 root = -1, 0x4005 right Keyblade hand = 178, 0x4006 left = 86)
    {20, -1}, {21, -1}, {22, -1}, {23, -1}, {24, -1}, {25, 67}, {26, 177}, {27, 85}, {28, -1}, {29, 67}, {30, -1}, {31, -1},
    {32, -1}, {33, -1}, {34, -1}, {35, -1}, {36, -1}, {37, -1}, {38, -1}, {39, -1}, {40, -1}, {41, 0}, {42, -1}, {43, -1},
    {44, -1}, {45, -1}, {46, -1}, {47, -1}, {48, -1}, {49, -1}, {50, -1}, {51, -1}, {52, 178}, {53, 86}, {54, 178}, {55, 86},
    {56, 178}, {57, 86}, {58, -1}, {59, -1}, {60, -1}, {61, -1}, {62, -1}, {63, -1}, {64, -1}};
#define FT_N 24
typedef struct {
    const char *tag, *prefix;
    int form, h[FT_N], bone[FT_N], slot, swing, logged;
    float clock, frames;
    bool act, init, said_fx, se, end_drop;   // se: play the element's SE too; end_drop: fade at the swing's end (Master)
} FmTrig;
static FmTrig g_ftm = {"master", "master_fx_", FORM_MASTER, .slot = -1, .swing = -1, .se = false, .end_drop = true};
static FmTrig g_ftf = {"final", "final_fx_", FORM_FINAL, .slot = -1, .swing = -1, .se = true, .end_drop = false};
static float g_ft_pose[POSE_BUF_BONES * 12];
static void ft_drop(FmTrig *T, const char *why) {
    int n = 0;
    for (int i = 0; i < FT_N; i++)
        if (T->h[i] >= 0) { if (dv_fx_alive(T->h[i])) dv_fx_fadeout(T->h[i], 8), n++; T->h[i] = -1; }
    if (n) LOG("[%s] attack fx: %d faded (%s)", T->tag, n, why);
}
static void ft_bone_pos(int bone, bool pose_ok, const float feet[3], float out[3]) {
    int nb = sora_draw_bone_count();
    if (bone < 0 || !pose_ok || bone >= nb) { memcpy(out, feet, 12); return; }
    const float *q = g_ft_pose + bone * 12 + 9;
    float s = sinf(S.face), c = cosf(S.face);
    out[0] = feet[0] + (c * q[0] + s * q[2]) * KH_SCALE, out[1] = feet[1] + q[1] * KH_SCALE, out[2] = feet[2] + (-s * q[0] + c * q[2]) * KH_SCALE;
}
static void ft_tick(FmTrig *T, const float feet[3]) {
    if (!T->init) {
        T->init = true;
        for (int i = 0; i < FT_N; i++) T->h[i] = -1;
    }
    bool in = FM.st == FM_FORM && FM.form == T->form;
    bool act = in && A.special == SP_ATTACK && S.mot && S.mot->slot != 215;
    if (!in || (T->end_drop && !act)) {
        bool any = false;
        for (int i = 0; i < FT_N; i++) any |= T->h[i] >= 0;
        if (any) ft_drop(T, !in ? "out of the form" : "the swing ended / was cut");
        if (!in) { T->act = false, T->slot = -1; return; }
    }
    bool pose_ok = act && sora_draw_bone_count() <= POSE_BUF_BONES && sora_draw_slot_pose(S.mot->slot, S.clock, g_ft_pose);
    for (int i = 0; i < FT_N; i++) {
        if (T->h[i] < 0) continue;
        if (!dv_fx_alive(T->h[i])) { T->h[i] = -1; continue; }
        float p[3];
        ft_bone_pos(T->bone[i], pose_ok, feet, p);
        dv_fx_move(T->h[i], p, S.face);
    }
    if (!act) {
        if (T->act && T->clock + 2 < T->frames) ft_drop(T, "the move was cut short");
        T->act = false;
        return;
    }
    float from = T->clock;
    if (!T->act || T->slot != S.mot->slot || T->swing != A.swing || S.clock < T->clock) from = -1, T->logged = 0;   // (a new swing: its frame-0 triggers too)
    T->act = true, T->slot = S.mot->slot, T->swing = A.swing, T->clock = S.clock, T->frames = (float)S.mot->frames;
    for (int k = 0; S.mot->ft && k < S.mot->nft; k++) {
        const uint8_t *t = S.mot->ft + k * 8;
        uint16_t f;
        int16_t p1;
        memcpy(&f, t, 2), memcpy(&p1, t + 4, 2);
        if (t[2] != 1 || (float)f <= from || (float)f > S.clock) continue;
        int bone = -1;
        if (T->form == FORM_MASTER) {
            if (p1 < 20 || p1 > 32) continue;   // (LoK: master.20 .. .32, all root-bound)
        } else {
            int e = -1;
            for (size_t m = 0; m < sizeof FFX_EL / sizeof *FFX_EL; m++)
                if (FFX_EL[m].el == p1) { e = (int)m; break; }
            if (e < 0) continue;
            bone = FFX_EL[e].bone;
        }
        char nm[32];
        snprintf(nm, sizeof nm, "%s%d", T->prefix, p1);
        float p[3];
        ft_bone_pos(bone, pose_ok, feet, p);
        int h = sora_fx_event(nm, p, S.face, KH_SCALE), j = 0;
        if (h < 0 && !T->said_fx) T->said_fx = true, LOG("[%s] fx %s not in fx.bin", T->tag, nm);
        if (h >= 0) {
            while (j < FT_N && T->h[j] >= 0) j++;
            if (j < FT_N) T->h[j] = h, T->bone[j] = bone;
        }
        int v = T->se && sora_sfx_id(nm) >= 0 ? sora_sfx_event(nm, 1.0f) : -1;
        if ((h >= 0 || v >= 0) && T->logged++ < 8)
            LOG("[%s] fx: %s slot %d @%d bone %d -> fx %d, SE %d", T->tag, nm, S.mot->slot, (int)f, bone, h, v);
    }
}

// ---- (s321 forms2, LoK sora_master.h ma_body_hits) Master's D334 (motion 184, slot 736) body windows: no Keyblade windows,
// two windows on the BODY: frames 20..210 atkp 1100 (Interval: it hits the same enemy again every Interval KH frames) and
// 210..218 atkp 1101 (one hit). Power / Interval / Kind from atkp.json (KH2's numbers never compiled in). The shape is in
// the model's collision list (NOT read): LoK's GUESS = a cylinder MA_BODY_R around him, MA_BODY_H up / down from his middle.
typedef struct { uint16_t slot, start, end, atkp; } MaBodyWin;
static const MaBodyWin MA_BODY[2] = {{736, 20, 210, 1100}, {736, 210, 218, 1101}};
#define MA_BODY_R 250.0f   // cm around his middle, horizontal (LoK GUESS: collision 3 not read)
#define MA_BODY_H 200.0f   // cm up / down from his middle (LoK GUESS)
static int g_ma_pow[2] = {-1, -1}, g_ma_int[2], g_ma_kind[2];
static struct { int swing, n; uint64_t actor[32]; uint32_t id[32]; uint8_t win[32]; float next[32]; } MB = {.swing = -1};
static unsigned g_ma_hits;
static int ma_body_hits(float clock_old, const float feet[3]) {
    if (FM.st != FM_FORM || FM.form != FORM_MASTER || A.special != SP_ATTACK || !S.mot || g_ma_pow[0] < 0) return 0;
    if (S.mot->slot != MA_BODY[0].slot) return 0;
    if (MB.swing != A.swing) MB.swing = A.swing, MB.n = 0;
    float mid = feet[1] + 90 * KH_SCALE;
    SoraTotkEnemy es[32];
    int n = -1, hits = 0;
    for (int k = 0; k < 2; k++) {
        const MaBodyWin *w = &MA_BODY[k];
        if (S.clock < w->start || clock_old > w->end) continue;
        if (n < 0) n = sora_totk_enemies(es, 32, 12.0f);
        for (int i = 0; i < n; i++) {
            SoraTotkEnemy *e = &es[i];
            if (e->life <= 0) continue;
            float br, bh;
            enemy_body(e->name, &br, &bh);
            float hx = e->pos[0] - feet[0], hz = e->pos[2] - feet[2], hd = sqrtf(hx * hx + hz * hz);
            float dy = e->pos[1] + bh * 0.5f - mid;
            if (hd - br > MA_BODY_R * KH_SCALE || fabsf(dy) > MA_BODY_H * KH_SCALE + bh * 0.5f) continue;
            int j = 0;
            while (j < MB.n && !(MB.actor[j] == e->actor && MB.id[j] == e->id && MB.win[j] == k)) j++;
            if (j < MB.n && (!g_ma_int[k] || S.clock < MB.next[j])) continue;
            if (j == MB.n) {
                if (MB.n >= 32) continue;
                MB.actor[j] = e->actor, MB.id[j] = e->id, MB.win[j] = (uint8_t)k, MB.n++;
            }
            MB.next[j] = S.clock + (float)g_ma_int[k];
            char why[200];
            int dmg = sl_hit(e, g_ma_pow[k], why, (int)sizeof why);
            if (g_hit_dmg_hook) dmg = g_hit_dmg_hook(g_ma_kind[k], dmg);   // (LoK ab_finisher_dmg)
            bool last = !g_ma_int[k];   // (LoK: the burst flings; the spin's ticks are plain hits: GUESS)
            int react = last ? 11 : 5, kb1 = 0x7fff, kb2 = 0, hk = last ? g_ma_kind[k] : 0;   // (s321 airhold: LoK sora_master.h's row)
            if (g_ah_pre) hk = g_ah_pre(e, hk, w->atkp, &react, &kb1, &kb2);
            int before = e->life, after = totk_flinch_damage(e, dmg, hx, hz, hk);
            if (after < 0) { g_hits_refused++; LOG("[master] BODY HIT %s id %u refused by the world API", e->name, e->id); continue; }
            e->life = after;
            if (g_ah_post) g_ah_post(e, feet, react, kb1, kb2, "master");   // (s321 airhold: LoK ah_hit)
            g_hits_n++, g_ma_hits++, hits++;
            float at[3] = {e->pos[0], e->pos[1] + bh * 0.5f, e->pos[2]};
            sora_fx_event(last ? "hit_finish" : "hit", at, S.face, KH_SCALE);
            sora_sfx_hit(w->atkp, 1.0f, e->pos);
            LOG("[master] BODY HIT %s id %u: life %d -> %d (damage %d) slot %d frames %d..%d atkp %d power %d interval %d at clock %.1f, "
                "%.0f cm from him; %s", e->name, e->id, before, after, dmg, w->slot, w->start, w->end, w->atkp, g_ma_pow[k], g_ma_int[k],
                S.clock, hd / KH_SCALE, why);
            if (after == 0) {
                g_kills_n++;
                LOG("KILL %s id %u by Master's body window (kills %u)", e->name, e->id, g_kills_n);
                kill_watch(e);
            }
            if (g_on_blade_hit) g_on_blade_hit(w->atkp);   // (LoK dg_hit)
            tl_on_hit(e, after);
            if (after == 0) on_kill_hit(e);
            float dir[3] = {hd > 1e-4f ? hx / hd : sinf(S.face), 0, hd > 1e-4f ? hz / hd : cosf(S.face)};
            totk_on_hit(e->actor, e->id, dmg, dir, last ? g_ma_kind[k] : 0, w->atkp);
        }
    }
    if (hits) A.hit = true;   // (LoK S.hit: the combo's "connected")
    return hits;
}

#include "sora_totk_limit.h"   // (s321 forms2: Limit Form's commands, LoK sora_limit.h + sora_limfx.h)

// (s321 anti) battle now (LoK anti_battle = the party's battle flag; Tears: g_fm_party_battle, else the stand-in the form
// gauge uses: Link hit in the last 10 s or a live enemy within 15 m); one enemy walk per update at most
static bool fm_battle_now(double t) {
    static unsigned at = ~0u;
    static bool b;
    unsigned up = sora_totk_updates();
    if (up == at) return b;
    at = up;
    int pb = g_fm_party_battle ? g_fm_party_battle() : -1;
    b = pb >= 0 ? pb != 0 : t - FM.hit_at < FM_HIT_HOLD_S && FM.hit_at > 0;
    if (pb < 0 && !b) {
        SoraTotkEnemy en[8];
        int n = sora_totk_enemies(en, 8, FM_BATTLE_M);
        for (int i = 0; i < n && !b; i++) b = en[i].life > 0 && en[i].dist <= FM_BATTLE_M;
    }
    return b;
}
#include "sora_totk_anti.h"    // (s321 anti: KH2's Anti Form, LoK sora_anti.h; TOTK_SORA_ANTI)

#include "sora_totk_fmswap.h"   // (s324 mickey2, gap audit D3: LoK's swap blend fm_swap_draw; TOTK_SORA_FMBLEND, 0 = the cut)

// ---- revert / drive / enter (LoK fm_revert / fm_drive / fm_enter)
static int (*g_fm_body_pick)(int f);   // (s321 outdodge, sora_totk_outfit.h ofx_body_pick, LoK ofx_actor_base / ofx_actor_form: the outfit's body; NULL / <= 0 = the normal one)
static void fm_body(int f) {   // f < 0 = base Sora
    int id = f < 0 ? 0 : FM.actor[f];
    if (g_fm_body_pick) { int o = g_fm_body_pick(f); if (o > 0) id = o; }
    sora_draw_set_body(id);
    g_fm_body = id, g_fm_mots = f < 0 ? NULL : FM.mots[f], g_fm_nmots = f < 0 ? 0 : FM.nmots[f];
    g_gblend = -1, g_glast_ok = false;   // (no pose_draw blend across two skeletons; s324 mickey2: LoK's swap blend = sora_totk_fmswap.h)
    fm_tables(f);
}
// (s322 lokgaps) LoK sora.c turn_to_lock: IN_<form> (g_fmots_on && g_fform == form) -> that form's table, Valor's otherwise
// with the form motions on. Tears: the form whose motions are the drawn body's (g_fm_mots; Mickey's are his own, mickey.h
// picks first), its body_<form>.json rows; NULL = base Sora's (sora_totk_target.h tgt_turn_table)
static const KhTurnLock *fm_turn_pick(size_t *n, const char **who) {
    for (int f = 0; g_fm_mots && f < FM_NB; f++)
        if (g_fm_mots == FM.mots[f] && DV.body[f].ok && DV.body[f].tl.n > 0) {
            *n = (size_t)DV.body[f].tl.n, *who = FM_FORMS[f].name;
            return DV.body[f].tl.r;
        }
    return NULL;
}
static void fm_revert(const char *why) {
    if (FM.st == FM_BASE) return;
    bool was_form = FM.st == FM_FORM, hard = !strcmp(why, "dead / loading");
    if (was_form && FM.form == FORM_LIMIT) limit_rest(why);   // (s321 forms2, LoK lm_abort: a Limit + its flights end)
    if (was_form && FM.form == FORM_MASTER) LOG("[master] DRIVE OUT (%s): Master LV%d EXP %u", why, ml_lv(), ML.exp);
    FM.st = FM_BASE, FM.rev_why = why, FM.away = false;
    fmswap_stop();   // (s324 mickey2, LoK fm_revert: g_fsw_t = -1)
    fm_body(-1);
    if (g_fm_absorb) g_fm_absorb(FM.form, false);
    fm_fx_end(0, 10);
    if (was_form && !hard) g_fmfx_pending = FXS_REVERT, fm_se("drive_revert", "revert");
    FM.se_sphere = -1;
    if (A.special == SP_DRIVE || (was_form && A.special && !A.air)) A.special = SP_NONE, S.motion = -1;
    S.mot = S.motion >= 0 ? mot_st(S.motion) : NULL;
    LOG("[form] reverted from %s (%s), %.0f KH frames were left; Drive %d bars + %d", FM_FORMS[FM.form].name, why, FM.t, DG.bars, DG.fill);
}
// the Drive command (the Drive page's A / a test aid / the Debug row: free_cost). True = CHANGEFORM started.
static bool fm_drive(int f, bool free_cost, const char *how) {
    if (f < 0 || f >= FM_NFORMS) return false;
    if (!free_cost && fm_state(f) != 0) {
        sora_sfx_event("error", 1.0f);
        LOG("[form] %s Form greyed (%s): bars %d of %d, air %d, %s", FM_FORMS[f].name, how, DG.bars, DV.cost[f], g_fm_air,
            !fm_built(f) ? "not built in Tears yet" : !fm_unlocked(f) ? "locked" : fm_ready(f) ? "ready" : "its body / motions are not loaded");
        return false;
    }
    if (!fm_ready(f) || fm_in_form()) {
        LOG("[form] %s Form refused (%s): %s", FM_FORMS[f].name, how, fm_in_form() ? "already in a form" : !fm_built(f) ? "not built in Tears yet"
            : !fm_unlocked(f) ? "locked" : "its body / motions are not loaded");
        return false;
    }
    f = anti_choice(f, free_cost);   // (s321 anti, LoK: KH2's form_choice re:0x421D60 - the Anti points + roll; may give Anti)
    FM.form = f;
    if (!free_cost) {
        int b0 = DG.bars;
        bool f0 = dg_full();
        if (f0) DG.fill = 0;   // (re:0x3C2780: the partial bar of a full gauge is lost)
        DG.bars -= DV.cost[f];
        if (DG.bars < 0) DG.bars = 0, DG.fill = 0;   // (LoK s89: Anti's Cost 9 > the bars: the whole gauge, GUESS on KH2's clamp)
        char why[48];
        snprintf(why, sizeof why, "drive %s", FM_FORMS[f].name);
        dg_changed(b0, f0, why);
    }
    FM.st = FM_CHANGE, FM.clock = 0;
    const Mot *m = mot_of(MOT_CHANGEFORM);
    if (m) {
        S.motion = MOT_CHANGEFORM, S.clock = 0, S.mot = m, S.hold = false, g_gblend = -1;
        A.special = SP_DRIVE, A.air = false, A.after = false, A.swing++, A.win_said = 0;
        sfx_motion(-1, 0);   // (its frame-0 trigger: KH2's voice vtbl 8, LoK s88 "once")
    }
    FM.se_sphere = fm_se("drive_sphere", "change");
    g_fmfx_pending = FXS_CHANGE;
    menu_executed();   // (M.dead 8, the page closed, cursor 0)
    LOG("[form] DRIVE %s (%s%s): CHANGEFORM motion %d slot %d, swap at %.0f KH frames", FM_FORMS[f].name, how,
        free_cost ? ", free" : "", MOT_CHANGEFORM, m ? m->slot : -1, FM_SWAP_AT);
    return true;
}
static void fm_enter(void) {
    int f = FM.form;
    FM.st = FM_FORM;
    float bars = fm_form_bars(f);   // (s321 forms2: every form's (LV - 1 + 3) bars)
    FM.total = FM.t = FM.fmtime > 0 ? FM.fmtime : bars * DV.drive_time;
    int32_t life = -1, mx = -1, set = -9;
    if (sora_totk_link_life(&life, &mx) == 1 && mx > 0 && life > 0) set = sora_totk_link_set_life(mx);   // (full: KH2 re:0x3C17C0; applied at the next update)
    MP.charge = MP.charge_total = 0, MP.mp = MP.mp_max;
    fmswap_start(FM.log);   // (s324 mickey2, LoK fm_enter: base Sora's pose sampled BEFORE the body changes; TOTK_SORA_FMBLEND 0 = nothing)
    fm_body(f);
    fmswap_body(g_fm_body);
    if (g_fm_absorb) g_fm_absorb(f, true);
    FM.form_t0 = sora_totk_world_s();
    S.mot = S.motion >= 0 ? mot_st(S.motion) : NULL;
    fm_fx_end(FXS_CHANGE, 8);
    g_fmfx_pending = FXS_ENTER;
    fm_se("wisdom_enter", "entry");   // (LoK s87c: valor.0 / wisdom.0 = se999#1, the same sound)
    if (f == FORM_ANTI) fm_se("anti_enter_100", "entry 2");   // (s321 anti, LoK s92: anti.100's SE)
    const Mot *m = mot_of(MOT_FORM_ENTRY);
    if (m) {
        S.motion = MOT_FORM_ENTRY, S.clock = 0, S.mot = m, S.hold = false;
        A.special = SP_DRIVE, A.air = false, A.after = false, A.swing++, A.win_said = 0;
        sfx_motion(-1, 0);
    } else if (A.special == SP_DRIVE) A.special = SP_NONE, S.motion = -1;
    LOG("[form] %s: entered (body actor %d): life %d -> %d (set %d), MP %.0f, gauge %.0f KH frames (%.0f bars%s), entry slot %d", FM_FORMS[f].name,
        FM.actor[f], life, mx, set, MP.mp, FM.t, bars, FM.fmtime > 0 ? ", TEST AID TOTK_SORA_FMTIME" : "", m ? m->slot : -1);
    const Mot *lm[6];
    for (int i = 0; i < 6; i++) lm[i] = mot_of(i);
    LOG("[form] %s LV%d: combo ground %d air %d finishers %d, ptya %d rows; loco slots idle %d walk %d run %d jump %d fall %d land %d",
        FM_FORMS[f].name, fm_form_lv(f), F_COMBO_GROUND, F_COMBO_AIR, F_COMBO_FINISHERS, NPTYA,
        lm[0] ? lm[0]->slot : -1, lm[1] ? lm[1]->slot : -1, lm[2] ? lm[2]->slot : -1, lm[3] ? lm[3]->slot : -1,
        lm[4] ? lm[4]->slot : -1, lm[5] ? lm[5]->slot : -1);
    if (f == FORM_MASTER)   // (LoK s89 lines)
        LOG("[master] DRIVE IN: Master LV%d (EXP %u), %.0f bars, combo air %d (Air Combo Plus +%d), body windows %s", ml_lv(), ML.exp, bars,
            F_COMBO_AIR, ml_air_plus(), g_ma_pow[0] >= 0 ? "on" : "OFF (atkp 1100 / 1101 not read)");
    if (f == FORM_FINAL) LOG("[final] in: LV%d (EXP %u), gauge %.0f bars, combo %d/%d", ff_lv(), FF.exp, bars, F_COMBO_GROUND, F_COMBO_AIR);
    if (f == FORM_ANTI) anti_on_enter();   // (s321 anti, LoK s89: the no-heal / damage watch starts from this life)
    if (f == FORM_LIMIT) LOG("[limit] in: LV%d (EXP %u), gauge %.0f bars, MP %.0f, Limit commands %s", ll_lv(), LL.exp, bars, MP.mp, g_lm_ok ? "on" : "OFF");
}

// ---- Wisdom's Shoot (LoK sora.c s73 WisShot / wshot_spawn / wshot_tick)
typedef struct { bool on; float t, speed, pos[3], dir[3]; uint64_t target; uint32_t target_id; int power, sub, fx; } WisShot;
static WisShot g_wshot[16];
static int g_wshot_dmg = 40;   // (LoK s74 user: "shots hit too hard") % of the KH2 power
static int g_wpow[3] = {-1, -1, -1};   // atkp 859 Power at SubId 0 / 768 / 1280 (atkp.json)
static unsigned g_wshots, g_whits;
static void wshot_spawn(int element, const float tip[3], float face, uint64_t target, uint32_t tid) {
    WisShot *o = NULL;
    for (int i = 0; i < 16 && !o; i++) if (!g_wshot[i].on) o = &g_wshot[i];
    if (!o) {   // (full: the oldest gives way)
        o = &g_wshot[0];
        for (int i = 1; i < 16; i++) if (g_wshot[i].t > o->t) o = &g_wshot[i];
        dv_fx_kill(o->fx);
    }
    memset(o, 0, sizeof *o);
    o->on = true, o->speed = 20, o->target = target, o->target_id = tid;
    o->sub = element == 40 ? 5 : (element == 27 || element == 32 || element == 35 || element == 43) ? 3 : 0;
    o->power = g_wpow[o->sub == 5 ? 2 : o->sub == 3 ? 1 : 0];
    memcpy(o->pos, tip, sizeof o->pos);
    o->dir[0] = sinf(face), o->dir[1] = 0, o->dir[2] = cosf(face);
    char nm[32];
    snprintf(nm, sizeof nm, "wisdom_shot_%d", element);
    sora_fx_event(nm, tip, face, KH_SCALE);
    o->fx = sora_fx_event("wisdom_bullet", tip, face, KH_SCALE);
    sora_sfx_event("wisdom_shot", 1.0f);
    g_wshots++;
    if (FM.log) LOG("[wisdom] shot element %d (atkp 859 sub %d, power %d) at %.2f %.2f %.2f, target %llx", element, o->sub, o->power, tip[0],
                    tip[1], tip[2], (unsigned long long)target);
}
static void wshot_tick(float kh) {
    SoraTotkEnemy en[32];
    int n = -1;
    for (int si = 0; si < 16; si++) {
        WisShot *o = &g_wshot[si];
        if (!o->on) continue;
        if (n < 0) n = sora_totk_enemies(en, 32, 30.0f);
        bool fading = o->t >= 24;
        o->t += kh;
        int ti = -1;
        for (int i = 0; i < n && o->target; i++) if (en[i].actor == o->target && en[i].id == o->target_id && en[i].life > 0) ti = i;
        if (ti >= 0 && !fading) {   // (vector_homing re:0x3B7200: turn by <= 0.031416 rad per frame while > 100 cm away)
            float aim[3] = {en[ti].pos[0] - o->pos[0], en[ti].pos[1] + 90 * KH_SCALE - o->pos[1], en[ti].pos[2] - o->pos[2]};
            float d = sqrtf(aim[0] * aim[0] + aim[1] * aim[1] + aim[2] * aim[2]);
            if (d > 100 * KH_SCALE) {
                for (int c = 0; c < 3; c++) aim[c] /= d;
                float dot = o->dir[0] * aim[0] + o->dir[1] * aim[1] + o->dir[2] * aim[2];
                float ang = acosf(dot > 1 ? 1 : dot < -1 ? -1 : dot), lim = 0.031416f * kh;
                if (ang <= lim) memcpy(o->dir, aim, sizeof o->dir);
                else if (ang > 1e-5f) {
                    float u = lim / ang, sa = sinf(ang), a = sinf((1 - u) * ang) / sa, b = sinf(u * ang) / sa, l = 0;
                    for (int c = 0; c < 3; c++) o->dir[c] = a * o->dir[c] + b * aim[c], l += o->dir[c] * o->dir[c];
                    l = sqrtf(l);
                    for (int c = 0; c < 3; c++) o->dir[c] /= l;
                }
            } else o->target = 0;   // (within 100: straight from here)
        }
        o->speed = fminf(80, o->speed + 2 * kh);
        for (int c = 0; c < 3; c++) o->pos[c] += o->dir[c] * o->speed * kh * KH_SCALE;
        dv_fx_move(o->fx, o->pos, atan2f(o->dir[0], o->dir[2]));
        float r = 100 * KH_SCALE;   // (LoK: r 50 + 50 cm, -50..220 cm up from the enemy's feet: GUESS volume)
        for (int i = 0; i < n && o->on && !fading; i++) {
            SoraTotkEnemy *e = &en[i];
            float dx = e->pos[0] - o->pos[0], dz = e->pos[2] - o->pos[2], dy = o->pos[1] - e->pos[1];
            if (e->life <= 0 || dx * dx + dz * dz > r * r || dy < -50 * KH_SCALE || dy > 220 * KH_SCALE) continue;
            int pw = (int)lroundf((float)o->power * (float)g_wshot_dmg / 100.0f);
            SlCredit *c = sl_credit(e);
            char why[200] = "no max life: 1";
            int dmg = c->max_life < 1 ? 1 : sl_kh_apply(c, mg_mag() + kbt_key_mag(), pw < 1 ? 1 : pw, why, (int)sizeof why);
            int react = 3, kb1 = 0x7fff, kb2 = 0, hk = hr_on() && o->sub == 5 ? 1 : 0;   // (s321 airhold: LoK's 859 row = a plain hit, react 3; s322 hitreact: LoK's sub 5 = a finisher's f54)
            if (g_ah_pre) hk = g_ah_pre(e, hk, 859, &react, &kb1, &kb2);
            int before = e->life, after = totk_flinch_damage(e, dmg, dx, dz, hk);   // (LoK: 859 = a plain hit, react 3)
            o->on = false, dv_fx_kill(o->fx);   // (its first hit ends it)
            if (after < 0) { g_hits_refused++; LOG("[wisdom] HIT %s id %u refused by the world API (gone this update)", e->name, e->id); break; }
            e->life = after;
            if (g_ah_post) g_ah_post(e, o->pos, react, kb1, kb2, "wisdom");   // (s321 airhold: LoK ah_hit)
            g_whits++;
            const char *burst = o->sub == 5 ? "wisdom_end_21" : "wisdom_end_22";   // (LoK GUESS: which .21..24 is the hit)
            sora_fx_event(burst, o->pos, 0, KH_SCALE);
            if (sora_sfx_id(burst) >= 0) sora_sfx_event(burst, 1.0f);
            LOG("[wisdom] HIT %s id %u: life %d -> %d (damage %d) by a shot (atkp 859 sub %d, power %d x %d%%); Mag: %s", e->name, e->id,
                before, after, dmg, o->sub, o->power, g_wshot_dmg, why);
            if (after == 0) {
                g_kills_n++;
                LOG("KILL %s id %u by Wisdom's shot (kills %u)", e->name, e->id, g_kills_n);
                kill_watch(e);
            }
            dg_hit(859);   // (LoK: 859 is not in DG_DRAIN: logged once, no Drive; in a form the gauge takes none anyway)
            A.hit = true;  // (LoK s87c g_wcombo: a bullet hit = the combo's "connected")
            tl_on_hit(e, after);
            if (after == 0) on_kill_hit(e);
        }
        if (o->on && !fading && o->t >= 24) dv_fx_fadeout(o->fx, 8);
        if (o->on && o->t >= 32) o->on = false, dv_fx_kill(o->fx);
    }
}
// the Shoot triggers of the playing Wisdom swing crossed this update (LoK s73; s89b wramp 0 = vanilla: no ramp)
static void wshot_triggers(float clock_old, const float feet[3]) {
    if (!fm_in_wisdom() || A.special != SP_ATTACK || !S.mot || !S.mot->ft) return;
    for (int i = 0; i < S.mot->nft; i++) {
        uint16_t fr;
        int16_t el;
        memcpy(&fr, S.mot->ft + i * 8, 2), memcpy(&el, S.mot->ft + i * 8 + 4, 2);
        if (S.mot->ft[i * 8 + 2] != 1 || el < 25 || el > 43) continue;
        if (!(clock_old < fr && S.clock >= fr)) continue;
        float tp[3];
        cast_tip(feet, tp);
        wshot_spawn(el, tp, S.face, g_tl.actor, g_tl.id);   // (LoK: the target in force, locked or KH2's auto target)
    }
}

// ---- the menu (magic.h hooks, LoK sora.c menu_tick's Drive slot + page, magic_hud's Drive rows)
static void (*g_fm_prev_sub)(uint64_t *press);
static void (*g_fm_prev_page)(SoraHudPage *pg);
static bool fm_drive_open(uint64_t *press) {
    if (!FM.on || fm_top_state() != 0) return false;   // (greyed: magic's error sound)
    if (fm_in_form()) {   // (Revert: A only; KH2 has no Revert page)
        if (!(*press & MG_A) || FM.st != FM_FORM) return false;
        *press &= ~MG_A;
        if (M.dead <= 0) FM.revert_cmd = true;
        return true;
    }
    M.sub = FM_SUB, M.sub_cursor = 0, *press &= ~MG_A, MG_SFX("submenu");
    LOG("[form] menu: Drive open (%d bars + %d)", DG.bars, DG.fill);
    return true;
}
static void fm_sub_tick(uint64_t *press) {
    if (M.sub != FM_SUB) { if (g_fm_prev_sub) g_fm_prev_sub(press); else M.sub = -1; return; }
    int rf[FM_NFORMS], nr = fm_rows(rf);
    if (M.sub_cursor >= nr) M.sub_cursor = 0;
    if (*press & MG_UP) M.sub_cursor = (M.sub_cursor + nr - 1) % nr, MG_SFX("cursor");
    if (*press & MG_DOWN) M.sub_cursor = (M.sub_cursor + 1) % nr, MG_SFX("cursor");
    if (*press & (MG_B | MG_LEFT)) {
        *press &= ~MG_B;
        M.sub = -1, M.cursor = 3;
        MG_SFX("cancel"), LOG("[form] menu: Drive closed");
    } else if (*press & MG_A) {
        *press &= ~MG_A;
        if (M.dead <= 0) FM.pending = rf[M.sub_cursor];   // (run after the combo, fm_drive: the greyed check + its error SE)
    }
}
static void fm_page(SoraHudPage *pg) {
    if (g_fm_prev_page) g_fm_prev_page(pg);
    if (!FM.on) return;
    pg->top_state[3] = (uint8_t)fm_top_state();
    if (M.sub == FM_SUB) {
        int rf[FM_NFORMS];
        pg->sub = 2, pg->n_sub = fm_rows(rf), pg->sub_cursor = M.sub_cursor;   // (sub 2 = the Drive page look, no title)
        for (int i = 0; i < pg->n_sub; i++) pg->sub_label[i] = (uint8_t)FM_FORMS[rf[i]].label, pg->sub_state[i] = (uint8_t)fm_state(rf[i]);
    }
}
static void fm_hud(void) {   // (hud.h, with sora_hud_set) the gauge plate + the Drive / Revert label
    dg_hud();
    if (DVX.menu_top) DVX.menu_top(3, FM.st == FM_FORM ? 9 : 3);   // (LoK fm_hud_menu: label 9 Revert / 3 Drive)
    if (DVX.menu_top && g_lm_ok) DVX.menu_top(1, lm_top_label());   // (s321 forms2, LoK: Magic -> "Limit" in Limit Form)
}

// ---- the unlock gate (LoK sora_unlock.h; temples = TotK's sage souls)
static void fm_gate_tick(double t) {
    if (!FM.u32 || t < FM.gate_next) return;
    FM.gate_next = t + FM_GATE_EVERY;
    int n = 0, bits = 0, ok = 0;
    for (int i = 0; i < 4; i++) {
        uint32_t v = 0;
        if (!FM.u32(SORA_GDT_BOOL, FM_TEMPLES[i].hash, &v)) continue;
        ok++;
        if (v) n++, bits |= 1 << i;
    }
    if (!ok) {
        if (!FM.gate_said) LOG("[form] unlock: the temple flags are not readable yet (GameData): Limit / Master / Final stay locked");
        FM.gate_said = true;
        return;
    }
    if (FM.gate_read && n == FM.temples && bits == FM.temple_bits) { anti_gate(n); return; }
    int was[FM_NFORMS];
    for (int f = 0; f < FM_NFORMS; f++) was[f] = fm_unlocked(f);
    FM.temples = n, FM.temple_bits = bits;
    anti_gate(n);   // (s321 anti, LoK ul_new_forms: a real new form learned = Anti points 0)
    char tl[64] = "";
    for (int i = 0, k = 0; i < 4; i++)
        if (bits >> i & 1) k += snprintf(tl + k, sizeof tl - (size_t)k, "%s%s", k ? " " : "", FM_TEMPLES[i].temple);
    LOG("[form] unlock: %d Regional Phenomena temple(s) done (%s; %d of 4 flags read)%s", n, *tl ? tl : "none", ok,
        FM.fake >= 0 ? " (Debug Menu Drive Forms ON: all forms open meanwhile)" : "");
    for (int f = 0; f < FM_NFORMS; f++)
        if (!FM.gate_read || was[f] != fm_unlocked(f))
            LOG("[sora] unlock: Drive Form %s %s (needs %d temple(s)%s)", FM_FORMS[f].name, fm_unlocked(f) ? "unlocked" : "locked",
                FM_TEMPLES_NEED[f], fm_built(f) ? "" : "; not built in Tears: never a row");
    FM.gate_read = true;
}

// ---- the Debug Menu's Drive rows (LoK sora_dbgmenu.h rows 2 / 12 / 13)
// (s320 drive2; LoK dbm_persist / dbm_init " id=1 ip=%d" / " fo=%d" / fm) the three rows ride a DLL hot reload in the
// process env (a new copy starts in base Sora: the Drive Form row drives it again); none on = the variable removed
#define FM_DBG_ENV "SORA_TOTK_FMDBG"
static void fm_dbg_env(void) {
#ifdef _WIN32
    if (FM.fake < 0 && !FM.inf && !FM.want) { SetEnvironmentVariableA(FM_DBG_ENV, NULL); return; }
    char b[96];
    snprintf(b, sizeof b, "v1 fk=%d id=%d ip=%d fo=%d", FM.fake, FM.inf, FM.dg_prev, FM.want);
    SetEnvironmentVariableA(FM_DBG_ENV, b);
#endif
}
static void fm_dbg_env_load(void) {
#ifdef _WIN32
    char b[96];
    int fk, in, ip, fo;
    DWORD n = GetEnvironmentVariableA(FM_DBG_ENV, b, sizeof b);
    if (!n || n >= sizeof b || sscanf(b, "v1 fk=%d id=%d ip=%d fo=%d", &fk, &in, &ip, &fo) != 4) return;
    FM.fake = fk >= 0 ? 4 : -1, FM.inf = in != 0, FM.dg_prev = ip < 0 ? 0 : ip;
    FM.want = fo > 0 && fo <= FM_NFORMS && fm_built(fo - 1) ? fo : 0;
    LOG("[dbgmenu] hot reload: Drive Forms %s, Infinite Drive %s (gauge before %d bars + %d), Drive Form %s (driven again)",
        FM.fake >= 0 ? "ON" : "off", FM.inf ? "ON" : "off", FM.dg_prev / 100, FM.dg_prev % 100, FM.want ? FM_FORMS[FM.want - 1].name : "Off");
#endif
}
// (s320 drive2, review #5; LoK sora_dbgmenu.h :28 / :836) the save's "drive" under Infinite Drive = the gauge from before it
// went on (LoK dbm_suspend); a load under it = that slot's gauge is the new "before" (LoK dbm_resume; the refill is back
// the next update, fm_dbg_tick). sora_totk_drive.h's sidecar hooks.
static int fm_side_drive(void) {
    if (!FM.inf) return dg_points();
    LOG("[dbgmenu] infinite drive: the save gets the gauge from before it went ON: %d bars + %d (the live gauge %d bars + %d is not saved)",
        FM.dg_prev / 100, FM.dg_prev % 100, DG.bars, DG.fill);
    return FM.dg_prev;
}
static void fm_side_loaded(const char *why) {
    if (!FM.inf) return;
    FM.dg_prev = dg_points();
    LOG("[dbgmenu] infinite drive: load done (%s): gauge before = %d bars + %d, kept full again from the next update", why,
        FM.dg_prev / 100, FM.dg_prev % 100);
    fm_dbg_env();
}
static bool fm_dbg_on(void) { return FM.on; }
static int fm_dbg_state(int be) { return be == 2 ? FM.fake >= 0 : be == 12 ? FM.inf : be == 13 ? FM.want : 0; }
static int fm_dbg_set(int be, int val, const char *why) {
    if (be == 2) {
        FM.fake = val ? 4 : -1;
        LOG("[dbgmenu] Drive Forms %s (%s): %s", val ? "ON" : "OFF", why, val ? "every form unlocked (4 temples)" : "the temples' own count again");
    } else if (be == 12) {
        if (val && !FM.inf) FM.dg_prev = dg_points();
        else if (!val && FM.inf) dg_load_points(FM.dg_prev, "Debug Menu Infinite Drive off: the gauge from before");
        FM.inf = val != 0;
        LOG("[dbgmenu] Infinite Drive %s (%s)%s%d bars + %d", FM.inf ? "ON" : "OFF", why, FM.inf ? ": gauge kept full; a save writes the gauge from before = " : ": gauge ",
            FM.inf ? FM.dg_prev / 100 : DG.bars, FM.inf ? FM.dg_prev % 100 : DG.fill);
    } else if (be == 13) {
        int f = val - 1;
        if (val < 0 || val > FM_NFORMS || (val && !fm_built(f))) {
            LOG("[dbgmenu] Drive Form %d refused (%s): %s", val, why, val > 0 && val <= FM_NFORMS ? "not built in Tears yet" : "no such form");
            return FM.want;
        }
        FM.want = val, FM.wait = 0;
        LOG("[dbgmenu] Drive Form %s (%s)", val ? FM_FORMS[f].name : "Off", why);
    }
    fm_dbg_env();
    return fm_dbg_state(be);
}
static int fm_dbg_max(void) { return FM.on ? dg_max() : -1; }

// ---- init / rest / tick
static void fm_load(void) {   // (the first world frame: the draw side is up then; LoK fm_load_actor)
    if (FM.loaded) return;
    FM.loaded = true;
    for (int f = 0; f < FM_NB; f++) {
        char mp[700], pp[700], tp[700];
        // (s321 forms2, LoK ffps_path default ffps 1: Final's s91 motion + pose bakes, each only when present)
        const char *v = f == FORM_FINAL ? "_s91" : "";
        snprintf(mp, sizeof mp, "%s/%s_model.bin", FM.dir, FM_FORMS[f].file);
        snprintf(pp, sizeof pp, "%s/%s_pose%s.bin", FM.dir, FM_FORMS[f].file, v);
        snprintf(tp, sizeof tp, "%s/%s_motion%s.bin", FM.dir, FM_FORMS[f].file, v);
        if (*v && GetFileAttributesA(pp) == INVALID_FILE_ATTRIBUTES) snprintf(pp, sizeof pp, "%s/%s_pose.bin", FM.dir, FM_FORMS[f].file);
        if (*v && GetFileAttributesA(tp) == INVALID_FILE_ATTRIBUTES) snprintf(tp, sizeof tp, "%s/%s_motion.bin", FM.dir, FM_FORMS[f].file);
        double t0 = qpc_ms();
        if (f == FORM_ANTI && !anti_on()) continue;   // (s321 anti: TOTK_SORA_ANTI off = not loaded, as before)
        if (!DV.body[f].ok) { LOG("[form] %s: no body_%s.json in the params: not loaded (greyed)", FM_FORMS[f].name, FM_FORMS[f].file); continue; }
        bool shared = f == FORM_LIMIT && g_kt_pose_actor > 0;   // (the Keyblade throw's Limit actor = the same two files: one copy)
        FM.actor[f] = shared ? g_kt_pose_actor : sora_draw_actor_load(mp, pp);
        FM.nmots[f] = FM.actor[f] > 0 ? mot_file_load(tp, FM.mots[f], FM_MAXMOT) : 0;
        LOG("[form] %s: body actor %d%s, %d motion slots (%s, %.0f ms)%s", FM_FORMS[f].name, FM.actor[f], shared ? " (the Keyblade throw's)" : "",
            FM.nmots[f], tp, qpc_ms() - t0, FM.actor[f] > 0 && FM.nmots[f] > 0 ? "" : ": NOT READY (greyed)");
    }
    // the blades' hit bakes (LoK g_vhslots / g_lhslots / g_mhslots / g_fhslots; Final: _s92 = + Interval re-hits, else _s91,
    // else the plain one, LoK ffin 1 / ffps 1)
    static const char *const HB[FM_NB][2] = {{"valor_hits_r", "valor_hits_l"}, {NULL, NULL}, {"limit_hits", NULL},
                                            {"master_hits_r", "master_hits_l"}, {"final_hits_r", "final_hits_l"},
                                            {"anti_hits_r", "anti_hits_l"}};   // (s321 anti: KH2's body windows, two tracks)
    for (int f = 0; f < FM_NB; f++)
        for (int b = 0; b < 2; b++) {
            if (!HB[f][b] || (f == FORM_ANTI && !anti_on())) continue;
            char hp[700];
            static const char *const SUF[3] = {"_s92", "_s91", ""};
            for (int k = f == FORM_FINAL ? 0 : 2; k < 3; k++) {
                snprintf(hp, sizeof hp, "%s/%s%s.bin", FM.dir, HB[f][b], SUF[k]);
                if (GetFileAttributesA(hp) != INVALID_FILE_ATTRIBUTES) break;
            }
            FM.nhits[f][b] = hits_load_into(hp, FM.hits[f][b], 64);
        }
}
// (s320 fixrev, review #20; LoK fm_init) a hot reload inside a form: the exe keeps the drawn body and the Revert label.
// The new copy puts both back (LoK: "hot reload: body back to base Sora"), and the old copy does the same at unload.
static void fm_body_reset(const char *why) {
    HMODULE exe = GetModuleHandleA(NULL);
    int (*body)(void) = (int (*)(void))(void *)GetProcAddress(exe, "sora_draw_body");
    void (*set)(int) = (void (*)(int))(void *)GetProcAddress(exe, "sora_draw_set_body");
    void (*top)(int, int) = (void (*)(int, int))(void *)GetProcAddress(exe, "sora_hud_menu_top");
    if (body && set && body() != 0) set(0), LOG("[form] %s: body back to base Sora", why);
    if (top) top(3, 3), top(1, 1);   // (label 3 Drive / 1 Magic, as the exe's default; s321 forms2: Limit's slot 1)
}
static void drive_unload(void) {   // the old copy (sora_mod_unload)
    if (!FM.on) return;
    if (FM.st != FM_BASE) LOG("[form] unload in %s: back to base Sora", FM_FORMS[FM.form].name);
    fm_fx_end(0, 0);
    fm_body_reset("unload");
}
// (s320 fixrev, review #2; LoK ki_apply) a KH2 Drive Recovery item: drive 100 = +1 bar, -1 = the gauge full
static void fm_item_drive(int drive, const char *why) { dg_add(drive < 0 ? dg_max() * 100 : drive, why); }
// (s320 fixrev #8) the form Sora is in, for the Keyblade's own Combo Plus / Air Combo Plus (sora_totk_kb.h kbt_combo_lim)
static int fm_kb_form(void) { return FM.st == FM_FORM ? FM.form : -1; }
// (s320 drive2, review #4 / #10) a form's draw actor for sora_totk_kb.h kbt_tick (LoK kb_send: every form body); -1 = none
static int fm_kb_actor(int f) { return f >= 0 && f < FM_NB ? FM.actor[f] : -1; }
// (s320 fixrev, review #6; LoK ab_order) the form levels for Auto Valor .. Auto Final (sora_totk_abil.h; s321 forms2: all five)
static int fm_abil_form_lv(int form) { return !dv_on() || form < 0 || form >= FM_NB ? 0 : fm_form_lv(form); }
static void drive_init(void) {
    fm_body_reset("hot reload");
    dv_init();
    if (!dv_on()) return;
    const char *e;
    e = sora_totk_cfg("TOTK_SORA_FORMS_DIR");
    snprintf(FM.dir, sizeof FM.dir, "%s", e && *e ? e : FM_FORMS_DEF);
    if ((e = sora_totk_cfg("TOTK_SORA_FORMS_LOG")) && *e) FM.log = *e != '0';
    fmswap_init();   // (s324 mickey2: TOTK_SORA_FMBLEND, one line)
    if ((e = sora_totk_cfg("TOTK_SORA_FORM_TEST")) && *e) FM.test = atoi(e) >= 1 && atoi(e) <= FM_NB ? atoi(e) : 0;   // (s321 forms2: 3 / 4 / 5 too; s321 anti: 6 = Anti, LoK live "form 6")
    if ((e = sora_totk_cfg("TOTK_SORA_FMTIME")) && *e) FM.fmtime = (float)atof(e);
    if ((e = sora_totk_cfg("TOTK_SORA_FORM_KBTEST")) && *e) FM.kbtest = *e == 'v' ? -(atoi(e + 1) + 1) : atoi(e) + 1;   // (s320 drive2 TEST AIDS)
    if ((e = sora_totk_cfg("TOTK_SORA_INFDRIVE_TEST")) && *e) FM.inftest = *e == '1';
    // Magic's DisableForm (cmd 2) + Wisdom's shot power (atkp 859): the params, never compiled in
    PjTab c;
    char why[240] = "";
    bool ok = pj_load_table(DV.dir, "cmd.json", &c, why, sizeof why);
    int ci = ok ? pj_col(&c, "Id") : -1, cd = ok ? pj_col(&c, "DisableForm") : -1, r = ci >= 0 ? pj_find(&c, ci, 2, -1, 0, 0) : -1;
    double df = pj_at(&c, r, cd);
    if (ok) pj_free(&c);
    if (r < 0 || isnan(df)) { LOG("[drive] OFF: cmd.json: the Magic command's DisableForm missing (%s)", why); DV.ok = false; return; }
    for (int f = 0; f < FM_NFORMS; f++) FM.no_magic[f] = ((uint32_t)df >> (f + 1)) & 1;
    static const int WSUB[3] = {0, 768, 1280};
    for (int i = 0; i < 3; i++) g_wpow[i] = dv_atkp(859, WSUB[i], 0, DV.c_power);
    if (g_wpow[0] < 0 || g_wpow[1] < 0 || g_wpow[2] < 0) { LOG("[drive] OFF: atkp.json: Wisdom's shot rows (859 / 0, 768, 1280) missing"); DV.ok = false; return; }
    // (s321 forms2) Master's body windows: atkp 1100 / 1101 Power + Interval + Kind (atkp.json; missing = no body windows, logged)
    {
        int cint = pj_col(&DV.atkp, "Interval"), ckind = pj_col(&DV.atkp, "Kind");
        for (int k = 0; k < 2; k++) {
            g_ma_pow[k] = dv_atkp(MA_BODY[k].atkp, 0, 0, DV.c_power);
            g_ma_int[k] = cint >= 0 ? dv_atkp(MA_BODY[k].atkp, 0, 0, cint) : -1;
            g_ma_kind[k] = ckind >= 0 ? dv_atkp(MA_BODY[k].atkp, 0, 0, ckind) : -1;
        }
        if (g_ma_pow[0] < 0 || g_ma_pow[1] < 0 || g_ma_int[0] < 0 || g_ma_int[1] < 0 || g_ma_kind[0] < 0 || g_ma_kind[1] < 0)
            LOG("[master] body windows OFF: atkp.json rows 1100 / 1101 (Power / Interval / Kind) missing"), g_ma_pow[0] = -1;
    }
    anti_init();   // (s321 anti: TOTK_SORA_ANTI, sstm / fmlv form 6; off = nothing)
    FM.on = true;
    // the hooks (each NULL while the Drive is off = everything exactly as before)
    g_fm_prev_sub = g_mg_sub_tick, g_fm_prev_page = g_mg_page_hook;
    g_mg_sub_tick = fm_sub_tick, g_mg_page_hook = fm_page, g_mg_drive_open = fm_drive_open;
    g_mg_no_magic = fm_no_magic, g_mg_on_dg = dg_hit;
    g_hit_blades = fm_hit_blades, g_on_blade_hit = fm_on_blade_hit, g_on_kill = fm_on_kill, g_swing_veto = fm_swing_veto;
    g_orb_drive_gain = dg_gain;   // (s320 orbs: Drive orbs fill the gauge, LoK sora_orbs.h)
    g_it_drive_add = fm_item_drive;   // (s320 fixrev #2: Drive Recovery dishes, LoK ki_apply)
    g_kbt_form = fm_kb_form;          // (s320 fixrev #8: the 2nd blade's Air Combo Plus, no Combo Plus in a form)
    g_kbt_form_actor = fm_kb_actor;   // (s320 drive2: the Keyblades on every form body, LoK kb_send)
    g_dv_side_drive = fm_side_drive, g_dv_side_loaded = fm_side_loaded;   // (s320 drive2: Infinite Drive never saved)
    fm_dbg_env_load();
#ifndef SORA_TOTK_NO_ABIL
    g_abt_form_lv = fm_abil_form_lv;  // (s320 fixrev #6: Auto Valor / Auto Wisdom)
#endif
    g_hud_drive = fm_hud;
    g_tc_drive_on = fm_dbg_on, g_tc_drive_state = fm_dbg_state, g_tc_drive_set = fm_dbg_set, g_tc_drive_max = fm_dbg_max;
    g_sfx_slot = fm_sfx_slot;   // (s321 forms2, LoK sfx_slot: each form's own swing SEs)
    g_tgt_turn_pick = fm_turn_pick;   // (s322 lokgaps: the form's own turn_to_lock rows with TOTK_SORA_TURNFORM=1, LoK's)
    limit_init();               // (s321 forms2: Limit's commands + its page; chains the pad filter / sub page / page hooks)
    FM.u32 = (int (*)(int, uint32_t, uint32_t *))(void *)GetProcAddress(GetModuleHandleA(NULL), "sora_totk_gdt_u32");
    int bad = 0;
    for (int i = 0; i < 4; i++)
        if (km_mm3(FM_TEMPLES[i].flag) != FM_TEMPLES[i].hash) bad++, LOG("[form] temple flag %s: murmur3 %#x != %#x", FM_TEMPLES[i].flag, km_mm3(FM_TEMPLES[i].flag), FM_TEMPLES[i].hash);
    LOG("[form] Drive Forms ON: Valor, Wisdom, Limit, Master, Final%s (bodies from %s at the first world), no Magic in%s%s%s%s%s%s; Wisdom shot power %d / %d / %d x %d%%; "
        "unlock gate %s (temples: Wind Fire Water Lightning%s); Magic menu %s; Drive Recovery dishes %s%s%s",
        anti_on() ? ", Anti (its roll)" : "", FM.dir, FM.no_magic[0] ? " Valor" : "", FM.no_magic[1] ? " Wisdom" : "", FM.no_magic[2] ? " Limit" : "",
        FM.no_magic[3] ? " Master" : "", FM.no_magic[4] ? " Final" : "", anti_on() && FM.no_magic[5] ? " Anti" : "", g_wpow[0], g_wpow[1], g_wpow[2], g_wshot_dmg,
        FM.u32 ? "on" : "OFF (no sora_totk_gdt_u32 in this exe: Limit / Master / Final stay locked)", bad ? ", HASH MISMATCH" : ", hashes checked",
        g_mg_on ? "on (the Drive slot)" : "OFF (TOTK_SORA_MAGIC=0: no Drive slot, only the test aid / Debug row)",
        g_it_drive_add == fm_item_drive ? "add Drive (+1 bar / full, LoK ki_apply dg_add; s320 fixrev #2)" : "no Drive",
        FM.test ? "; TEST AID TOTK_SORA_FORM_TEST " : "", FM.test ? FM_FORMS[FM.test - 1].name : "");
    if (FM.kbtest || FM.inftest)
        LOG("[form] TEST AIDS: TOTK_SORA_FORM_KBTEST %s%d (2 s into a form: that KB_TAB row picked as the Equipment page does), "
            "TOTK_SORA_INFDRIVE_TEST %d (Debug Infinite Drive ON 3 s into the world)", FM.kbtest < 0 ? "Valor slot row " : FM.kbtest ? "main row " : "off ",
            FM.kbtest < 0 ? -FM.kbtest - 1 : FM.kbtest - 1, FM.inftest);
}
static void drive_rest(void) {   // no world (the title, a load): LoK fm_other(hard)
    if (!FM.on) return;
    fm_revert("dead / loading");
    FM.pending = -1, FM.revert_cmd = false;
    for (int i = 0; i < 16; i++) if (g_wshot[i].on) g_wshot[i].on = false, dv_fx_kill(g_wshot[i].fx);
    limit_rest("rest");
    drive_rest_anti();   // (s321 anti: the next temple read is that save's, not "learning")
}
// LoK dbgmenu: the Drive Form row's state machine (want -> drive free on the next free frame; held while ours)
static void fm_dbg_tick(bool free_now) {
    if (FM.inf && !dg_full()) DG.bars = dg_max(), DG.fill = 100, dg_persist();   // (silent refill, LoK dbm_inf_drive)
    if (!FM.want) {
        if (FM.ours && FM.st != FM_BASE) fm_revert("Debug Menu Form Off");
        FM.ours = false;
        return;
    }
    int f = FM.want - 1;
    if (FM.ours && FM.st == FM_BASE) FM.ours = false;   // (ended by a death / load / Revert: driven again below)
    if (FM.ours && FM.form == f) return;
    if (FM.st == FM_CHANGE) return;
    if (FM.st == FM_FORM) { fm_revert(FM.ours ? "Debug Menu Form: switch" : "Debug Menu Form: replace"), FM.ours = false, FM.wait = 0; return; }
    if (++FM.wait < 10 || !free_now) return;   // (LoK DBM_SWITCH_WAIT; KH2 has no form-to-form Drive)
    g_fm_dbg_drive = true;   // (s321 anti, LoK dbm_form_tick: the row gives exactly the picked form, antiforce kept)
    bool ok = fm_drive(f, true, "Debug Menu Drive Form");
    g_fm_dbg_drive = false;
    if (ok) FM.ours = true;
    else FM.want = 0;
}
// every world update after the combo / magic / guard (sora_totk.c)
static void drive_tick(int verb, unsigned wf, float clock_old, const float feet[3], float kh, double t) {
    if (!FM.on) return;
    fm_load();
    dv_world(t);
    int ph = verb_phase(verb);
    g_fm_air = ph != PH_GROUND;
    fm_gate_tick(t);
    if (FM.st == FM_FORM && FM.form == FORM_VALOR) g_combo_ground = DV.body[FORM_VALOR].combo_ground + vl_combo_plus();   // (a level-up in the form)
    if (FM.st == FM_FORM && FM.form == FORM_MASTER) g_combo_air = DV.body[FORM_MASTER].combo_air + ml_air_plus();   // (s321 forms2, LoK ml_air_plus)
    int32_t life = -1, mx = -1;
    bool have_life = sora_totk_link_life(&life, &mx) == 1;
    if (have_life && FM.life_prev >= 0 && life < FM.life_prev) FM.hit_at = t;
    if (have_life) FM.life_prev = life;
    if (wf & 2) { fm_revert("dead / loading"); return; }
    bool driven = g_sora_shown && !(wf & 1);
    // (s320 drive2; LoK fm_other, sora.c's Link-state branch) Sora not driven: an event / not drawn, or Link's own state
    // (mimic's climb / swim / ride / down verbs: LoK's climb / swim / horse / knockdown), or Link at 0 life. A CHANGEFORM
    // then reverts, a form keeps its body (LoK s70 user; mimic draws it in Link's pose) and its gauge holds; at 0 life the
    // form rides the dying pose (LoK fmdie 1: mimic's down class) and reverts when that ends / the Game Over screen / load
    {
        bool dead = have_life && life <= 0;
        int mc = mimic_verb_class(verb);
        bool link_state = mc == MC_CLIMB || mc == MC_SWIM || mc == MC_RIDE || mc == MC_DOWN;
        FM.die_wait = dead ? FM.die_wait + 1 : 0;
        bool dying = dead && FM.st == FM_FORM && !(wf & 4) && g_mimic > 0 && mc == MC_DOWN && (MI.cls == MC_DOWN || FM.die_wait <= 4);
        int r = dv_away_rule(FM.st == FM_BASE ? 0 : FM.st == FM_CHANGE ? 1 : 2, !driven || link_state || dead, dead && !dying);
        if (r == DVA_REVERT_HARD) fm_revert("dead / loading");   // (LoK fm_other hard: Link at 0 life)
        else if (r == DVA_REVERT_CHANGE) fm_revert(dead ? "dead / loading" : "not driven during the change");
        bool away = r == DVA_HOLD;
        if (FM.st == FM_FORM && away != FM.away && (link_state || dying || FM.away) && FM.log)
            LOG("[form] %s: %s (verb %d %s%s)", FM_FORMS[FM.form].name, away ? "not driven (Link's own state): the form keeps its body, gauge holds"
                : "driven again: the gauge runs", verb, verb_name(verb), dying ? ", the dying pose" : "");
        FM.away = FM.st == FM_FORM && away;
    }
    bool free_now = driven && !(wf & 7) && ph == PH_GROUND && A.special == SP_NONE && !HU.on && !GU.on && !RO.on && swing_ok(verb);
    fm_dbg_tick(free_now);
    if (FM.test && !FM.test_done && driven) {   // TEST AID TOTK_SORA_FORM_TEST
        if (FM.test_t0 <= 0) FM.test_t0 = t;
        int f = FM.test - 1;
        bool paid = DG.bars >= DV.cost[f], late = t - FM.test_t0 >= FM_TEST_WAIT;
        // (a test aid's press is the menu's: also between two swings of a combo, as the seek aid swings without a pause)
        bool test_ok = driven && !(wf & 7) && ph == PH_GROUND && (A.special == SP_NONE || A.special == SP_ATTACK) && !HU.on && !GU.on && !RO.on;
        if (test_ok && t - FM.test_t0 >= 3 && (paid || late)) {
            FM.test_done = true;
            fm_drive(f, !paid, paid ? "TEST AID TOTK_SORA_FORM_TEST, paid" : "TEST AID TOTK_SORA_FORM_TEST, the gauge never reached the cost");
        }
    }
    if (FM.pending >= 0) {   // (the Drive page's A, LoK CMD_FORM)
        int f = FM.pending;
        FM.pending = -1;
        if (driven && !(wf & 7) && !DU_CMD_REFUSED("a Drive Form")) fm_drive(f, false, "Drive command");   // (s325 tcoop05b: LoK du_cast_gate)
    }
    if (FM.revert_cmd) {
        FM.revert_cmd = false;
        if (FM.st == FM_FORM) fm_revert("Revert command"), M.dead = 8, M.cursor = 0;
    }
    if (driven) {
        if (FM.st == FM_CHANGE && (FM.clock += kh) >= FM_SWAP_AT) fm_enter();
        else if (FM.st == FM_FORM && !FM.away) {
            SoraTotkEnemy en[8];
            int n = sora_totk_enemies(en, 8, FM_BATTLE_M);
            int pb = g_fm_party_battle ? g_fm_party_battle() : -1;   // (the party job's hook: LoK's party battle flag)
            bool b = pb >= 0 ? pb != 0 : t - FM.hit_at < FM_HIT_HOLD_S && FM.hit_at > 0;
            for (int i = 0; i < n && !b && pb < 0; i++) b = en[i].life > 0 && en[i].dist <= FM_BATTLE_M;
            static bool said = false;
            if (b != said && FM.log) LOG("[form] battle %s (%d enemies within %.0f m%s)", b ? "ON: the gauge runs at x1" : "off: x DriveTimeRelax", n,
                                         FM_BATTLE_M, FM.hit_at > 0 && t - FM.hit_at < FM_HIT_HOLD_S ? ", Link hit" : "");
            said = b;
            FM.t -= kh * (b ? 1.0f : DV.drive_relax);
            if (dbm_form_hold()) FM.t = FM.total;
            if (FM.t <= 0) fm_revert("form gauge empty");
        }
        wshot_triggers(clock_old, feet);
        ma_body_hits(clock_old, feet);   // (s321 forms2: Master's D334 body windows, LoK after blade_hits)
    }
    if (anti_on()) anti_life_tick();   // (s321 anti, LoK fm_tick: in Anti no heal, damage taken x1.5)
    ft_tick(&g_ftm, feet), ft_tick(&g_ftf, feet);   // (s321 forms2: Master's / Final's swing fx, LoK ma_fx_tick / ffx_tick)
    limit_tick(kh, feet, t, driven);                // (s321 forms2: Limit's flights, fx, test aid; LoK lm_frame)
    // TEST AIDS (s320 drive2): TOTK_SORA_INFDRIVE_TEST = the Debug row 12 ON 3 s into the world; TOTK_SORA_FORM_KBTEST = 2 s
    // into a form, a Keyblade picked as the Equipment page does (a swap when the other slot holds it, LoK g_kbswap)
    if (FM.inftest && !FM.inftest_done && driven) {
        if (FM.inf_t0 <= 0) FM.inf_t0 = t;
        if (t - FM.inf_t0 >= 3) FM.inftest_done = true, fm_dbg_set(12, 1, "TEST AID TOTK_SORA_INFDRIVE_TEST");
    }
    if (FM.kbtest && !FM.kbtest_done && FM.st == FM_FORM && driven && t - FM.form_t0 >= 2) {
        FM.kbtest_done = true;
        int slot = FM.kbtest < 0 ? KB_VALOR : KB_MAIN, row = FM.kbtest < 0 ? -FM.kbtest - 1 : FM.kbtest - 1;
        int kb[KB_SLOTS];
        uint32_t own;
        kbt_vals(kb, &own);
        if (!kbt_on() || row < 0 || row >= KB_N) LOG("[form] TEST AID TOTK_SORA_FORM_KBTEST: no Keyblades (TOTK_SORA_KB) or no row %d", row);
        else {
            int id = KB_TAB[row].id;
            bool swap = kb[slot == KB_MAIN ? KB_VALOR : KB_MAIN] == id;
            LOG("[form] TEST AID TOTK_SORA_FORM_KBTEST in %s: %s -> %s slot%s", FM_FORMS[FM.form].name, KB_TAB[row].name,
                slot == KB_MAIN ? "the main" : "Valor's", swap ? " (the other slot holds it: a swap)" : "");
            if (swap) kbt_swap_v(slot, id, "TEST AID TOTK_SORA_FORM_KBTEST");
            else kbt_set_v(slot, id, "TEST AID TOTK_SORA_FORM_KBTEST");
        }
    }
    wshot_tick(kh);
    static int vl_h = -1, wl_h = -1;   // (LoK vl_show / wl_show: the level-up burst follows him)
    fl_show(&VL, FORM_VALOR, "valor", &vl_h, feet, S.face);
    fl_show(&WL, FORM_WISDOM, "wisdom", &wl_h, feet, S.face);
    static int ll_h = -1, ml_h = -1, ff_h = -1;   // (s321 forms2: LoK ll_show / ml_show / fl_show)
    fl_show(&LL, FORM_LIMIT, "limit", &ll_h, feet, S.face);
    fl_show(&ML, FORM_MASTER, "master", &ml_h, feet, S.face);
    fl_show(&FF, FORM_FINAL, "final", &ff_h, feet, S.face);
    fm_fx_tick(feet, S.face);
}
