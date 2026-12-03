// Sora in TotK (Tears of the Keyblade), s321 outdodge (LOKPLAN C2): KH2's Aerial Dodge, base Sora's and Master Form's,
// on Sora's own KH2 jump (sora_totk_move.h, TOTK_SORA_MOVE). Ported from Legend of Kairi (D:/SoraBotW/src/sw-a41 runtime/
// sora_bdodge.h bd_press / bd_tick, sora_master.h ma_air_dodge, sora_guard.h ad_window / ad_block (adblock 1), sora.c's
// presses (:9726 glidebtn), stam_pay ("dodgestam"), sora_dbgmenu.h row 17; same names, rules and log words). Included once
// by sora_totk.c right after sora_totk_move.h; move_tick calls bd_move_tick in its presses, sora_totk.c calls bd_post after
// moves_post. Game thread only.
//
// KH2 (VERIFIED in LoK, numbers baked here): Jump pressed again while airborne in ACTION_JUMP, nothing else playing = the
// Aerial Dodge (re:0x3CB9F0 as PHH kh2ctl._air_dodge ports it; LoK s89): a jump of fmab AirDodgeHeight from where he is,
// along the stick at AirDodgeSpeed (0 with the stick neutral), motion 202 (A160, slot 810: base Sora's bake has it too,
// 12 frames, loop from 4), ACTION_JUMP entered again at once, Fall at the apex (the servo's APEX_EARLY rule). Once per
// airtime (+0x124 bit 1, armed when the air is entered from a ground ACTION, re:0x3CBD30), growth LV5 always.
// Master Form: level = its fmlv Growth byte (1,1,2,2,3,3,4 by Master LV), the early release = the short hop (+0x120 bit 16).
// Base Sora (LoK s91, KH2 re:0x3E8380 as the user's brief stated it): level = Master's growth - 1 (Master LV1-2 none, LV3-4
// LV1, LV5-6 LV2, LV7 LV3); no short hop. The numbers: fmab.json (params_bake: 03system pref fmab, row = growth level - 1;
// LoK ML_DODGE {145,18} {155,24} {200,30} {300,36} {1700,36} cm / cm per KH frame) and fmlv.json's Growth (DV.growth).
// No KH2 number is compiled in. Master's LV: sora_totk_drive.h ml_lv (TOTK_SORA_DRIVE; off = LV1 = no base dodge).
// LoK's own rules (the user's, not KH2): stamina (LoK s95 dodgestam 250 = 1/4 wheel, dodgeempty 1 = no dodge with the stamina
// out), the Debug row "Aerial Dodge" (Off / LV1-3: base Sora's level is at least that), the block (LoK adblock 1, s288: while
// the dodge plays in the air the exe's hit drop is on from every side, as the roll's i-frames: a dropped hit = the guard's
// spark + clang, the dodge goes on; needs the guard on, TOTK_SORA_GUARD).
// Buttons (LoK sora.c :9726): Jump = PAD_X (the servo's jump; Cross under TOTK_SORA_LAYOUT=1). With the glide on its own
// button (the layout's Square, LoK glidebtn 1, its default) Jump in the air is the dodge at once. With the glide on X too
// (layout off: the guard button is X, LoK glidebtn 0): the press waits TOTK_SORA_BDODGEF KH frames (LoK bdodgef 8, GUESS):
// let go inside = the dodge, still held = the glide (sora_totk_moves.h waits through g_glide_wait_hook).
// Tears differences: the dodge needs the servo (TOTK_SORA_MOVE=1: Link's Cct velocity; without it there is no way to raise
// Link: no dodge, logged once - LOKPLAN "do not ship a motion-only dodge"). LoK adblock 2 (deflect = Link's shield parry
// bits) has no Tears bridge: not ported (question in the s321 report). LoK ad_hold (no stopped-fall landing 500 ms after a
// block) is not needed with the exe's drop (the hit never lands, Link is not held).
// Settings (sora_totk_cfg: env, else totk.ini without TOTK_): TOTK_SORA_BDODGE=0|1 (default BDODGE_DEFAULT = 1 since its s321 lab PASS; 0 = exactly the
// driver before this file: no press read, no row), TOTK_SORA_MDODGE=0 (Master's own off, LoK mdodge), TOTK_SORA_BDODGEF=<KH
// frames>, TOTK_SORA_DODGESTAM=<0..1000> (LoK dodgestam, 0 = free), TOTK_SORA_DODGEEMPTY=0|1, TOTK_SORA_ADBLOCK=0|1.
// TEST AID: TOTK_SORA_ADODGE_TEST=<0..3> = the Debug row's value at start (LoK's live dbmadodge).
#pragma once
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef BDODGE_DEFAULT
#define BDODGE_DEFAULT 1   // (s321 outdodge: ON after its lab PASS, base +145.0 cm / Master +303.6 cm; LoK bdodge 1)
#endif
enum { MOT_AIR_DODGE = 202 };   // A160 (PHH kh2ctl AIR_DODGE); slot 810 in base Sora's and Master's bakes
#define BD_ROW 17               // the Debug Menu's Aerial Dodge row (sora_dbgmenu.h DBM_R_ADODGE)
#define BD_ENV "SORA_TOTK_ADODGE"
#define BD_NROW 5               // fmab rows (growth LV1..5)
static int g_bdodge = BDODGE_DEFAULT, g_bd_tap = 8, g_ma_dodge = 1, g_dodgestam = 250, g_dodgeempty = 1, g_adblock = 1;
static int g_dbm_adodge;        // Debug Menu "Aerial Dodge" 0 Off / LV1-3
typedef struct { float height, speed; } MlDodgeRow;
static struct {
    MlDodgeRow row[BD_NROW];
    int nrow;
    stam_read_fn read;
    stam_pay_fn pay;
    unsigned base_n, master_n, refused, blocks;
} BDX;
static struct {
    bool pend; float frames;     // a press judged tap / hold (LoK BD)
    unsigned upd;                // sora_totk_updates() of the last driven call
    bool track; float z0, peak; const char *who;   // the dodge's measured rise (log)
    bool win_prev; unsigned inv_seen;               // the block window last update, the guard's swallow count seen
} BD;
static struct { bool ready; int prev_act; } MA = {.prev_act = -1};

static bool bd_special(void) { return A.special || RO.on || GU.on || HU.on; }   // (LoK S.special)
static bool bd_in_master(void) { return FM.st == FM_FORM && FM.form == FORM_MASTER; }
// Master's growth level (LoK ml_dodge_lv: fmlv Growth at Master's LV); 0 = no fmlv (TOTK_SORA_DRIVE off)
static int ml_dodge_lv(void) { int lv = ml_lv(); return dv_on() && lv >= 1 && lv <= FL_MAX_LV ? DV.growth[FORM_MASTER][lv] : 0; }
static int bd_lv(void) {   // base Sora's Aerial Dodge level (0 = none)
    int lv = ml_dodge_lv() - 1;
    if (g_dbm_adodge > lv) lv = g_dbm_adodge > 3 ? 3 : g_dbm_adodge;   // (the Debug Menu's Aerial Dodge row, LV1-3)
    return lv < 0 ? 0 : lv > 4 ? 4 : lv;
}
// the glide shares the Jump button (LoK glidebtn 0): the press must be judged tap / hold first
static bool bd_same_btn(void) { return g_glide2_on > 0 && g_guard_btn == PAD_X; }

// (LoK stam_pay "dodgestam") 1/4 wheel at the dodge's start; out = refused (dodgeempty 1)
static bool bd_stam_pay(const char *who) {
    if (g_dodgestam <= 0) return true;
    SoraTotkStamina s;
    if (!BDX.read || !BDX.pay || BDX.read(&s) != 1) { LOG("[sora] dodgestam: %s free (no Link stamina)", who); return true; }
    if (moves_stam_empty(s.cur, s.extra, s.flags) && g_dodgeempty) {
        BDX.refused++;
        LOG("[sora] dodgestam: NO %s, stamina out (%.1f + extra %.1f, flags %#x)", who, s.cur, s.extra, s.flags);
        return false;
    }
    float paid = BDX.pay((float)g_dodgestam, ROLL_WAIT);
    LOG("[sora] dodgestam: %s paid %.0f of %d, stamina was %.1f + extra %.1f", who, paid, g_dodgestam, s.cur, s.extra);
    return true;
}

// LoK play(MOT_AIR_DODGE) + arc(height) + hvel + enter_jump: the dodge's motion from frame 0 and a new jump arc from here
static void bd_jump(const MlDodgeRow *r, const float sdir[2], float sspeed, float z_up, const char *who) {
    float w = sspeed > 0 ? r->speed : 0;
    int from = S.motion;
    guard_play(MOT_AIR_DODGE);   // (sora.c play(): a cut to frame 0)
    S.ph = PH_JUMP;              // (pick_motion: no Jump restart over it; the servo's apex Fall ends it, LoK :9870)
    if (S.mot) {
        int sl = g_sfx_slot ? g_sfx_slot(S.mot->slot) : S.mot->slot;
        int n = g_kbfx_motion ? g_kbfx_motion(sl, -1, 0, NULL) : sora_sfx_motion(sl, -1, 0, NULL);   // (LoK play(): frame 0's triggers; s321 kbfx: kbsw_motion)
        if (n > 0) g_sfx_n += (unsigned)n;
    }
    motion_log(from, who, V.hs);
    mv_arc(r->height);
    MV.hvel[0] = sdir[0] * w, MV.hvel[1] = sdir[1] * w;
    mv_enter_jump(z_up, true);
    MV.fall_motion = false;
    BD.track = true, BD.z0 = z_up, BD.peak = z_up, BD.who = who;
}

// (LoK bd_press) at the Jump press in the air: true = tap-or-hold is judged
static bool bd_press(void) {
    int lv = bd_lv();
    if (!g_bdodge || fm_in_form() || lv < 1 || !MA.ready) return false;
    BD.pend = true, BD.frames = 0;
    return true;
}
// (LoK bd_tick) every driven update: decides a pending press
static void bd_tick(uint64_t held, float kh, const float sdir[2], float sspeed, float z_up, const float p[3]) {
    if (!BD.pend) return;
    if (MV.act != MV_JUMP || bd_special() || fm_in_form()) { BD.pend = false; return; }   // (something else took over)
    if ((held & PAD_X) && bd_same_btn()) {
        if ((BD.frames += kh) < (float)g_bd_tap) return;
        BD.pend = false;   // a hold: the Glide (sora_totk_moves.h opens TotK's paraglider when he sinks)
        LOG("[sora] B held %.1f KH frames in the air: Glide (not a tap, bdodgef %d)", BD.frames, g_bd_tap);
        return;
    }
    BD.pend = false;   // released inside the window (or the glide is on its own button): a tap = Aerial Dodge
    int lv = bd_lv();
    if (lv < 1) return;
    if (!mot_of(MOT_AIR_DODGE)) { LOG("[sora] base Aerial Dodge: motion %d not in the bake", MOT_AIR_DODGE); return; }
    if (lv > BDX.nrow) { LOG("[sora] base Aerial Dodge LV%d: no fmab row (fmab.json has %d)", lv, BDX.nrow); return; }
    if (!bd_stam_pay("base Aerial Dodge")) return;
    const MlDodgeRow *r = &BDX.row[lv - 1];
    bd_jump(r, sdir, sspeed, z_up, "base Aerial Dodge");
    MV.jump_held = MV.jump_released = false;   // (the press is already judged: no early-release short hop on the dodge)
    MA.ready = false;   // (one per airtime)
    BDX.base_n++;
    LOG("[sora] BASE AERIAL DODGE LV%d (Master growth %d - 1%s): +%.0f cm, %.0f cm/frame, tapped after %.1f KH frames at %.3f %.3f %.3f",
        lv, ml_dodge_lv(), g_dbm_adodge >= lv && ml_dodge_lv() - 1 < lv ? ", Debug row" : "", r->height, sspeed > 0 ? r->speed : 0,
        BD.frames, p[0], p[1], p[2]);
}
// (LoK ma_air_dodge) every driven update, after the presses: the airtime's ready flag, Master's own dodge
static void ma_air_dodge(uint64_t press, const float sdir[2], float sspeed, float z_up, const float p[3]) {
    bool air = MV.act != MV_IDLE;   // (LoK ACT_AIR: the jump + s321 kh2glide's hover / glide)
    if (air && MA.prev_act >= 0 && MA.prev_act == MV_IDLE) MA.ready = true;   // (into the air from a ground ACTION)
    if (!air) MA.ready = false;
    MA.prev_act = MV.act;
    if (!bd_in_master() || !g_ma_dodge || !(press & PAD_X) || !air || bd_special() || MV.takeoff > 0) return;
    int lv = ml_dodge_lv();
    if (lv < 1 || lv > 5 || !(lv > 4 || MA.ready)) {
        LOG("[master] Aerial Dodge: not again in this jump (LV%d)", lv);
        return;
    }
    if (!mot_of(MOT_AIR_DODGE)) { LOG("[master] Aerial Dodge: motion %d not in the bake", MOT_AIR_DODGE); return; }
    if (lv > BDX.nrow) { LOG("[master] Aerial Dodge LV%d: no fmab row (fmab.json has %d)", lv, BDX.nrow); return; }
    if (!bd_stam_pay("Master Aerial Dodge")) return;   // (out = no dodge, MA.ready kept)
    const MlDodgeRow *r = &BDX.row[lv - 1];
    bd_jump(r, sdir, sspeed, z_up, "Master Aerial Dodge");
    MV.jump_held = true, MV.jump_released = false;   // (+0x120 bit 16: an early release = the short hop)
    MA.ready = false;
    BDX.master_n++;
    LOG("[master] AERIAL DODGE LV%d: +%.0f cm, %.0f cm/frame at %.3f %.3f %.3f (slot %d)", lv, r->height, sspeed > 0 ? r->speed : 0,
        p[0], p[1], p[2], S.mot ? S.mot->slot : -1);
}

// sora_totk_move.h move_tick, step 3 (presses), every driven update (LoK sora.c :9726-9733): dir = the stick's world
// direction, sspeed its speed (cm per KH frame, 0 = neutral), z_up = Link's height (cm)
static void bd_move_tick(const float dir[2], float sspeed, float z_up, const float p[3], float kh) {
    if (g_bdodge <= 0) return;
    unsigned u = sora_totk_updates();
    if (u - BD.upd > 1) MA.prev_act = -1, BD.pend = false;   // (not driven in between: this airtime is not one Sora entered)
    BD.upd = u;
    uint64_t press = g_pad_ok ? g_pad.pressed : 0, held = g_pad_ok ? g_pad.held : 0;
    if ((press & PAD_X) && MV.act == MV_JUMP && MV.takeoff <= 0 && !bd_special()) bd_press();
    bd_tick(held, kh, dir, sspeed, z_up, p);
    ma_air_dodge(press, dir, sspeed, z_up, p);
    if (BD.track) {   // (log: Link's measured rise of the dodge, from his body's height)
        if (z_up > BD.peak) BD.peak = z_up;
        if (MV.act != MV_JUMP || MV.fall_motion) {
            LOG("[sora] Aerial Dodge rise (%s): Link +%.1f cm (from %.1f to %.1f cm), %s", BD.who, BD.peak - BD.z0, BD.z0, BD.peak,
                MV.act != MV_JUMP ? "landed" : "apex Fall");
            BD.track = false;
        }
    }
}
// sora_totk_move.h move_off: the servo let go (no dodge pending across it)
static void bd_rest(void) { BD.pend = false, BD.track = false, MA.prev_act = -1, MA.ready = false; }

// sora_totk_moves.h glide: wait while a Jump press in the air may still be a dodge (LoK glidebtn 0: bd_press first)
static bool bd_glide_wait(void) {
    if (g_bdodge <= 0 || !bd_same_btn()) return false;
    if (BD.pend) return true;
    return g_pad_ok && (g_pad.pressed & PAD_X) && MV.drove && MV.act == MV_JUMP && MV.takeoff <= 0 && !bd_special() && !fm_in_form() &&
           bd_lv() >= 1 && MA.ready;
}

// (LoK adblock 1, sora_guard.h ad_window / ad_block) after moves_post: while the dodge plays in the air the exe's drop is on
// from every side; a hit it dropped = the guard's spark + clang, the dodge goes on
static void bd_post(void) {
    if (g_bdodge <= 0) return;
    bool w = g_adblock && g_guard_on > 0 && S.motion == MOT_AIR_DODGE && MV.drove && MV.act == MV_JUMP && !A.special;
    if (g_guard_inv_n != BD.inv_seen) {
        if (w || BD.win_prev) {
            float p[3] = {0, 0, 0};
            sora_totk_link_pos(p);
            float c[3] = {p[0] + sinf(S.face) * 0.5f, p[1] + 0.9f, p[2] + cosf(S.face) * 0.5f};
            int fx = sora_fx_event(g_kbfx_spark_name ? g_kbfx_spark_name("hit_guard") : "hit_guard", c, S.face, KH_SCALE);   // (the guard's spark, w_ex010.3; s321 kbfx: LoK kbfx_name)
            static int se = -2;
            if (se == -2) se = sora_sfx_id("wall_hit");   // (the guard's clang, GUESS as guard_block)
            if (se >= 0) sora_sfx_play(se, 1.0f);
            BDX.blocks++;
            LOG("[sora] AERIAL DODGE blocked a hit at %.3f %.3f %.3f: the dodge goes on (spark %d)", p[0], p[1], p[2], fx);
        }
        BD.inv_seen = g_guard_inv_n;
    }
    BD.win_prev = w;
    if (!w) return;
    GU.armed = true;   // (the refund's reason in guard_hit_tick when the exe does not drop)
    if (GU.set) GU.set(1);
}

static void bd_env_save(void) {
#ifdef _WIN32
    char b[32];
    snprintf(b, sizeof b, "ad=%d", g_dbm_adodge);
    SetEnvironmentVariableA(BD_ENV, g_dbm_adodge ? b : NULL);
#endif
}
// the Debug Menu row (sora_totk_camp.h g_tc_row_state / _set, LoK dbm_set DBM_R_ADODGE)
static int bd_row_state(void) { return g_dbm_adodge; }
static int bd_row_set(int val, const char *why) {
    val = val < 0 ? 0 : val > 3 ? 3 : val;
    if (val == g_dbm_adodge) return val;
    g_dbm_adodge = val;
    bd_env_save();
    LOG("[dbgmenu] aerial dodge: %s %d (%s): base Sora's Aerial Dodge LV%d now (Master LV%d)", val ? "debug LV" : "OFF, KH2's rule", val, why,
        bd_lv(), ml_lv());
    return val;
}

static void bdodge_init(void) {
    const char *e;
    if ((e = sora_totk_cfg("TOTK_SORA_BDODGE")) && *e) g_bdodge = *e != '0';
    if (g_bdodge <= 0) { LOG("[sora] Aerial Dodge off (TOTK_SORA_BDODGE=1 = LoK's: Jump again in the air, Master Form levels it)"); return; }
    if (!g_move_on) { LOG("[sora] Aerial Dodge off: it needs Sora's KH2 jump (TOTK_SORA_MOVE=1: the servo raises Link)"); g_bdodge = 0; return; }
    if ((e = sora_totk_cfg("TOTK_SORA_MDODGE")) && *e) g_ma_dodge = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_BDODGEF")) && *e) g_bd_tap = atoi(e) < 0 ? 0 : atoi(e) > 60 ? 60 : atoi(e);
    if ((e = sora_totk_cfg("TOTK_SORA_DODGESTAM")) && *e) g_dodgestam = atoi(e) < 0 ? 0 : atoi(e) > 1000 ? 1000 : atoi(e);
    if ((e = sora_totk_cfg("TOTK_SORA_DODGEEMPTY")) && *e) g_dodgeempty = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_ADBLOCK")) && *e) g_adblock = *e != '0';
    // fmab AirDodgeHeight / AirDodgeSpeed (params_bake, row = growth level - 1)
    PjTab t;
    char why[240] = "";
    if (pj_load_table(DV.dir, "fmab.json", &t, why, sizeof why)) {
        int ch = pj_col(&t, "AirDodgeHeight"), cs = pj_col(&t, "AirDodgeSpeed");
        for (int r = 0; ch >= 0 && cs >= 0 && r < t.nrow && r < BD_NROW; r++) {
            double h = pj_at(&t, r, ch), s = pj_at(&t, r, cs);
            if (isnan(h) || isnan(s)) break;
            BDX.row[r] = (MlDodgeRow){(float)h, (float)s}, BDX.nrow = r + 1;
        }
        pj_free(&t);
    }
    if (!BDX.nrow) { LOG("[sora] Aerial Dodge OFF: %s/fmab.json not read (%s; TOTK_SORA_PARAMS_DIR)", DV.dir, *why ? why : "AirDodgeHeight / AirDodgeSpeed missing"); g_bdodge = 0; return; }
    HMODULE exe = GetModuleHandleA(NULL);
    BDX.read = (stam_read_fn)(void *)GetProcAddress(exe, "sora_totk_stamina");
    BDX.pay = (stam_pay_fn)(void *)GetProcAddress(exe, "sora_totk_stamina_pay");
#ifdef _WIN32
    char b[32];
    int v;
    if (GetEnvironmentVariableA(BD_ENV, b, sizeof b) && sscanf(b, "ad=%d", &v) == 1 && v > 0 && v <= 3)
        g_dbm_adodge = v, LOG("[dbgmenu] hot reload: Aerial Dodge debug LV%d", v);
#endif
    if ((e = sora_totk_cfg("TOTK_SORA_ADODGE_TEST")) && *e) bd_row_set(atoi(e), "TEST AID TOTK_SORA_ADODGE_TEST");
    g_glide_wait_hook = bd_glide_wait;
#ifndef SORA_TOTK_NO_CAMP
    g_tc_row_state[BD_ROW] = bd_row_state, g_tc_row_set[BD_ROW] = bd_row_set;
#endif
    char rows[200];
    int k = 0;
    for (int i = 0; i < BDX.nrow; i++) k += snprintf(rows + k, sizeof rows - (size_t)k, "%s%.0f/%.0f", i ? " " : "", BDX.row[i].height, BDX.row[i].speed);
    const Mot *m = mot_of(MOT_AIR_DODGE);
    LOG("[sora] Aerial Dodge ON: Jump again in the air (%s), base LV = Master growth - 1 (Master LV%d growth %d -> LV%d now%s), Master's own %s; "
        "fmab height/speed %s; motion %d slot %d; stamina %d of 1000 (empty %s); block %s; exe stamina %s",
        bd_same_btn() ? "tap; held = the glide" : "at once; the glide is on its own button", ml_lv(), ml_dodge_lv(), bd_lv(),
        dv_on() ? "" : ", TOTK_SORA_DRIVE off: Debug row only", g_ma_dodge ? "on" : "off", rows, MOT_AIR_DODGE, m ? m->slot : -1,
        g_dodgestam, g_dodgeempty ? "refuses" : "free", g_adblock && g_guard_on > 0 ? "on (the guard's drop)" : "off",
        BDX.read && BDX.pay ? "found" : "MISSING (free)");
}
static void bdodge_unload(void) {
    if (g_bdodge <= 0) return;
    LOG("[sora] Aerial Dodge: base %u, Master %u, refused (stamina) %u, blocked hits %u", BDX.base_n, BDX.master_n, BDX.refused, BDX.blocks);
}
