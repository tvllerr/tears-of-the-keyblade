// Sora in TotK (Tears of the Keyblade), s323 growth (s322 gap audit rows D1 + D2 + D4): KH2's growth abilities High Jump
// and Quick Run exactly as Legend of Kairi does them, and the Debug Menu rows Tears did not show yet (0 Sora Level, 6 No
// Clip, 15 Infinite MP, 16 High Jump, 18 Gyro Aim, 19 Quick Run). Included once by sora_totk.c after sora_totk_aircombo.h
// (it reads MV / MVP / RO / FM / DV / TL / MP / g_kg_on); sora_totk.c calls growth_init() last in the init chain and
// growth_tick() every world update before abt_tick. Game thread only.
//
// Ported from Legend of Kairi (D:/SoraBotW/src/sw-a41 runtime/; same rules, names and log words):
//   High Jump   sora.c :2674 F_JUMP_H + sora_valor_lv.h vl_jump_h / vl_base_jump_h: base Sora jumps max(JumpHeight,
//               fmab HighJumpHeight[g - 1]) with g = Valor's fmlv Growth - 1, or the Debug row's LV1-3 when higher; Valor
//               Form jumps HighJumpHeight[Valor's Growth - 1] (235 / 310 / 385 / 585 cm at Valor LV1-2 / 3-4 / 5-6 / 7);
//               the other forms and Mickey keep their own JumpHeight. hjanim (sora.c :321-327, :9355-9362, default 1): base
//               Sora's High Jump above the plain jump plays KH2's motion 201 (B003, slot 806, re:0x3B59B0) with its own
//               lift-off frame (frame trigger 0); its apex Fall + its Land are the jump's (sora.c :9513).
//               The servo's arc is sora_totk_move.h's (g_mv_jump_h at the press; aircombo's two LoK F_JUMP_H sites read
//               mv_jump_h() too: the air swing's target select + jump start, LoK sora.c :3058 / :3088).
//   Quick Run   sora_qrun.h (KH2 re:0x3A81F0 / re:0x40DD70 case 0x22 / re:0x3A9830 / re:0x423500 / re:0x423480 as LoK
//               traced them): Square still held at the Dodge Roll's frame 10 = Quick Run along the roll's facing; no
//               roll (not learned, or Wisdom Form: LoK's roll form gate sora.c :9387, added here as g_roll_form_ok) =
//               Square + stick = Quick Run at once. Motion 203 (A150), velocity = dir x AirSlideSpeed, timer AirSlideTime
//               per physics step while Square is held (released = 0 at once, LoK GUESS), x AirSlideBrake per physics step;
//               at 0: motion 204 (A151) + AirSlideStopBrake. AirSlideInvulnerableFrames = the roll's i-frames (RO.inv,
//               the guard's drop, LoK g_rc_inv). It rides the roll (LoK S.special SP_ROLL; Tears RO.on): moves_tick ends
//               it at the motion's end (LoK's special end at S.clock >= frames even in a looping motion: 203 loops, so
//               gw_qr_press counts its frames itself (QR.clk); LV3-4's 40-step timer is cut at 203's 60 KH frames, as LoK),
//               a walk-off, a hurt. Level: Wisdom Form = Wisdom's Growth; base Sora = Wisdom's Growth - 1 or the Debug
//               row's LV1-3; other forms / Mickey none. No stamina (KH2 has none; a roll before the hold paid its own).
//               LoK's LV > 1 effect (id LV + 0x6c) is not ported in LoK either.
//   Debug rows  sora_dbgmenu.h dbm_set / dbm_state rows 0, 6, 15, 16, 18, 19 through sora_totk_camp.h g_tc_row_state /
//               g_tc_row_set (the page's own LoK names, values and help text). 0 Sora Level = LoK SL.devlv: the rules
//               (Str, Mag, Def, spell tier, AP + the level's abilities, Drive max 9, the Status page) act as LV N
//               (sora_totk_levels.h tl_rule_lv; abilities: sora_totk_abil.h abt_dev_level), the real level / EXP /
//               sidecar untouched, Off at a hot reload (LoK). 6 No Clip: shown, every change refused + logged: LoK moves
//               the body by POSITION with no collision (linkpos_move); Tears drives Link's Cct by velocity only and has no
//               collision-off bridge (TOTK_HOOKS_MAP gap; s322 gap audit D4) = no TotK way. 15 Infinite MP = LoK
//               dbm_mp_set_ / dbm_inf_tick_ (a spend costs nothing, sora_totk_magic.h g_mp_inf; MP kept full; Off = the
//               MP from before). 16 High Jump / 19 Quick Run = g_dbm_hjump / g_dbm_qrun (Off / LV1-3, a floor for base
//               Sora). 18 Gyro Aim = g_kg_on (sora_totk_kbgyro.h). Rows 15 / 16 / 18 / 19 + Infinite MP's stash ride a hot
//               reload in the env SORA_TOTK_GROWTH (LoK DBM_ENV); none is saved.
// The numbers: fmab.json (params_bake: 03system pref fmab, row = growth level - 1; = LoK VL_HIGH_JUMP / QR_ROW, checked by
// growth_test.c) and fmlv.json's Growth (DV.growth, sora_totk_drive.h; TOTK_SORA_DRIVE off = no form level: the Debug rows
// only). No KH2 number is compiled in.
// Settings (sora_totk_cfg: env, else totk.ini without TOTK_): TOTK_SORA_HJUMP=0|1 (default HJUMP_DEFAULT), TOTK_SORA_HJANIM=0|1
// (default 1 = LoK hjanim), TOTK_SORA_QRUN=0|1 (default QRUN_DEFAULT), TOTK_SORA_DBGROWS=0|1 (rows 0 / 6 / 15 / 18, default
// DBGROWS_DEFAULT); all three default 1 (s323 live proof, LoK has them on); all 0 = exactly the driver before this file (no hook set, no row). Both moves need the servo
// (TOTK_SORA_MOVE=1); Quick Run also the roll (TOTK_SORA_ROLL).
// TEST AID: TOTK_SORA_DBGROW_TEST="<row>=<val>[@<world s>],..." (rows 0 / 6 / 15 / 16 / 18 / 19) = those Debug rows set once
// each, at that world second (no @: 30 world updates in) (LoK's live dbmlv / dbmclip / dbmmp / dbmhjump / dbmgyro / dbmqrun).
#pragma once
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef HJUMP_DEFAULT
#define HJUMP_DEFAULT 1   // (s323: live proof PASS, LoK has it ON; -DHJUMP_DEFAULT=0 = off)
#endif
#ifndef QRUN_DEFAULT
#define QRUN_DEFAULT 1   // (s323: live proof PASS, LoK has it ON; -DQRUN_DEFAULT=0 = off)
#endif
#ifndef DBGROWS_DEFAULT
#define DBGROWS_DEFAULT 1   // (s323: live proof PASS, LoK has it ON; -DDBGROWS_DEFAULT=0 = off)
#endif
enum { MOT_HIGH_JUMP = 201, MOT_QRUN = 203, MOT_QRUN_END = 204 };   // (LoK sora.c / sora_qrun.h)
#define GR_NROW 5                // fmab rows (growth LV1..5)
#define QR_HOLD_FRAME 10.0f      // A180's frame trigger 0x22 (LoK)
#define GR_ROW_LV 0              // sora_dbgmenu.h DBM_R_LV
#define GR_ROW_CLIP 6            // DBM_R_CLIP
#define GR_ROW_INFMP 15          // DBM_R_INFMP
#define GR_ROW_HJUMP 16          // DBM_R_HJUMP
#define GR_ROW_GYRO 18           // DBM_R_GYRO
#define GR_ROW_QRUN 19           // DBM_R_QRUN

// ---- the pure rules (no game: growth_test.c runs them against LoK's own code, copied there verbatim)
typedef struct { float time, speed, brake, stop, inv; } GrQrRow;   // fmab AirSlideTime / Speed / Brake / StopBrake / InvulnerableFrames
// LoK vl_base_jump_h: base Sora's jump (hj = fmab HighJumpHeight rows, vg = Valor's Growth, dbm = the Debug row 0..3)
static float gw_base_jump_h(const float *hj, int nhj, int vg, int dbm, float base) {
    int g = vg - 1;
    if (dbm > g) g = dbm > 3 ? 3 : dbm;
    return g > 0 && g <= nhj && hj[g - 1] > base ? hj[g - 1] : base;
}
// LoK vl_jump_h: Valor Form's own (HighJumpHeight at its Growth); no row = the body's (no fmab / no fmlv)
static float gw_valor_jump_h(const float *hj, int nhj, int vg, float body) { return vg >= 1 && vg <= nhj ? hj[vg - 1] : body; }
// LoK qr_lv: 0 = none (wg = Wisdom's Growth)
static int gw_qr_lv(int wg, bool wisdom, bool other_form, int dbm) {
    if (wisdom) return wg;
    if (other_form) return 0;
    int lv = wg - 1;
    if (dbm > lv) lv = dbm > 3 ? 3 : dbm;
    return lv < 0 ? 0 : lv;
}
// LoK qr_tick's dash timer: one physics step a step while Square is held; the release = over at once (GUESS, LoK)
static float gw_qr_timer(float t, bool held, float ratio) { return held ? t - ratio : 0; }
// LoK qr_move: the velocity braked once per physics step, the move = velocity x KH frames (cm)
static void gw_qr_step(float vel[2], float brake, float kh, float ratio, float move[2]) {
    float k = powf(brake, ratio);
    vel[0] *= k, vel[1] *= k;
    move[0] = vel[0] * kh, move[1] = vel[1] * kh;
}
// (LoK dbm_set row clamps) 0 = Sora Level 0..99, 16 / 19 = 0..3, the toggles 0 / 1
static int gw_row_clamp(int row, int val) {
    if (row == GR_ROW_LV) return val < 0 ? 0 : val > 99 ? 99 : val;
    if (row == GR_ROW_HJUMP || row == GR_ROW_QRUN) return val < 0 ? 0 : val > 3 ? 3 : val;
    return val != 0;
}

#ifndef GROWTH_HOST
#define GR_ENV "SORA_TOTK_GROWTH"
static int g_hjump = HJUMP_DEFAULT, g_hjanim = 1, g_qrun = QRUN_DEFAULT, g_dbgrows = DBGROWS_DEFAULT;
static int g_dbm_hjump, g_dbm_qrun, g_dbm_imp;   // Debug rows 16 / 19 (Off / LV1-3), 15 (Infinite MP)
static struct {
    float hj[GR_NROW]; int nhj;
    GrQrRow qr[GR_NROW]; int nqr;
    float mp_prev, mpc_prev, mpt_prev;   // (LoK DM.mp_prev / mpc_prev / mpt_prev) MP before Infinite MP went on
    char test[160]; unsigned test_upd, test_done;   // TOTK_SORA_DBGROW_TEST, world updates seen, entries fired
    bool hj_now;                         // this jump is a High Jump (motion 201)
    unsigned hjumps, hjanims, qruns, qr_holds, qr_now, imp_refills, clip_refused;
    uint64_t (*prev_extra)(void);
} GRX;
static struct {
    int ph;          // 0 off, 1 the dash (A150), 2 the brake-out (A151)
    int lv;
    float t, vel[2], brake, dist;
    float clk;       // KH frames in this motion (LoK's special end: S.clock >= frames even for a looping motion)
} QR;

static int gw_form_growth(int f, int lv) { return dv_on() && lv >= 1 && lv <= FL_MAX_LV ? DV.growth[f][lv] : 0; }
static int gw_valor_growth(void) { return gw_form_growth(FORM_VALOR, vl_lv()); }
static int gw_wisdom_growth(void) { return gw_form_growth(FORM_WISDOM, wl_lv()); }
static bool gw_guest(void) { return g_mv_body_hook && g_mv_body_hook(); }   // (LoK IN_GUEST / IN_MICKEY: Mickey's own body)
static void gw_env_save(void);

// ---- High Jump (g_mv_jump_h: LoK F_JUMP_H)
static float gw_jump_h(float body_h) {
    if (gw_guest()) return body_h;
    if (FM.st == FM_FORM) return FM.form == FORM_VALOR ? gw_valor_jump_h(GRX.hj, GRX.nhj, gw_valor_growth(), body_h) : body_h;
    if (fm_in_form()) return body_h;
    return gw_base_jump_h(GRX.hj, GRX.nhj, gw_valor_growth(), g_dbm_hjump, body_h);
}
// the jump press (g_mv_jump_press: LoK hjanim, sora.c :9355): base Sora's High Jump above the plain jump = motion 201
static void gw_jump_press(float *takeoff) {
    GRX.hj_now = false;
    if (!g_hjanim || fm_in_form() || gw_guest()) return;
    const Mot *m = mot_of(MOT_HIGH_JUMP);
    float h = gw_base_jump_h(GRX.hj, GRX.nhj, gw_valor_growth(), g_dbm_hjump, MVP.base.jump_h);
    if (!(h > MVP.base.jump_h) || !m) return;
    *takeoff = kt_frame_trigger(m->ft, m->nft, 0, g_jump_trigger);   // (its own lift-off frame: GFR 4, as A003's)
    GRX.hj_now = true, GRX.hjanims++;
    if (GRX.hjanims <= 3) LOG("[sora] high jump: motion %d (KH2 re:0x3B59B0), %.0f cm, takeoff at %.0f", MOT_HIGH_JUMP, h, *takeoff);
}
// sora_totk.c pick_motion: KH2's jump motion for this jump (MOT_JUMP unless the servo's jump in force is a High Jump)
static int gw_jump_motion(void) { return GRX.hj_now && move_drives() && (MV.takeoff > 0 || MV.act == MV_JUMP) ? MOT_HIGH_JUMP : MOT_JUMP; }

// ---- Quick Run (LoK sora_qrun.h)
static int qr_lv(void) {   // 0 = none
    if (!g_qrun || gw_guest()) return 0;
    return gw_qr_lv(gw_wisdom_growth(), fm_in_wisdom(), fm_in_form() && !fm_in_wisdom(), g_dbm_qrun);
}
static bool gw_qr_motion_ok(int m) { return QR.ph && (m == MOT_QRUN || m == MOT_QRUN_END); }   // (g_roll_motion_ok)
static bool gw_roll_form_ok(void) { return !fm_in_form() || (FM.st == FM_FORM && FM.form == FORM_LIMIT); }   // (LoK :9387, g_roll_form_ok)
static bool gw_roll_here(void) {   // (LoK qr_tick: !fm_in_form() && roll_learned() && mot_of(MOT_ROLL))
    return !fm_in_form() && g_roll_on > 0 && (!g_roll_ab_hook || g_roll_ab_hook()) && mot_of(MOT_ROLL);
}
static bool gw_is_free(void) {   // (LoK is_free: no special, or its free frames)
    return !GU.on && !HU.on && !RO.on && (!A.special || (mot_bits(S.mot, S.clock) & RB_FREE));
}
static void qr_start(float dx, float dz, int lv, const char *why, const float p[3]) {
    if (lv > GRX.nqr) { LOG("[qrun] LV%d: no fmab row (fmab.json has %d)", lv, GRX.nqr); return; }
    if (!mot_of(MOT_QRUN)) { LOG("[qrun] motion %d not in the bake: no Quick Run", MOT_QRUN); return; }
    const GrQrRow *r = &GRX.qr[lv - 1];
    float n = hypotf(dx, dz);
    if (n < 1e-4f) dx = sinf(MV.face), dz = cosf(MV.face), n = 1;
    dx /= n, dz /= n;
    MV.face = S.face = atan2f(dx, dz);
    if (!RO.on) {   // (at once, no roll: the roll's state carries it, LoK S.special = SP_ROLL)
        if (A.special) A.special = SP_NONE, A.after = false, A.d74 = A.d75 = 0, A.hit = false;   // (a swing's free frames)
        RO.on = true, RO.after = false, RO.at = sora_totk_world_s();
        sora_totk_link_pos(RO.p0);
    }
    int from = S.motion;
    guard_play(MOT_QRUN);   // (LoK play(): a cut to frame 0)
    if (S.mot) {
        int k = sora_sfx_motion(S.mot->slot, -1, 0, NULL);   // (LoK play(): frame 0's triggers)
        if (k > 0) g_sfx_n += (unsigned)k;
    }
    motion_log(from, why, V.hs);
    QR.ph = 1, QR.lv = lv, QR.dist = 0, QR.t = r->time, QR.brake = r->brake, QR.clk = 0;
    QR.vel[0] = dx * r->speed, QR.vel[1] = dz * r->speed;
    if (r->inv > RO.inv) RO.inv = r->inv;   // (the exe drops hits while it runs: the roll's i-frames, LoK g_rc_inv)
    GRX.qruns++;
    LOG("[qrun] QUICK RUN LV%d (%s): %.0f cm/frame, up to %.0f steps, %.0f invulnerable frames, face %.1f at %.3f %.3f %.3f", lv, why,
        r->speed, QR.t, r->inv, MV.face * 180 / PI, p[0], p[1], p[2]);
}
// sora_totk_move.h step 3 (g_mv_qr_press), after the presses: the roll -> Quick Run hold, Quick Run at once, the dash's timer
static void gw_qr_press(const float dir[2], float sspeed, float ratio, const float p[3]) {
    bool held = g_pad_ok && (g_pad.held & g_guard_btn), press = g_pad_ok && (g_pad.pressed & g_guard_btn);
    if (QR.ph && (!RO.on || (S.motion != MOT_QRUN && S.motion != MOT_QRUN_END))) {
        LOG("[qrun] cut off (motion %d%s) after %.0f cm", S.motion, RO.on ? "" : ", the roll's state ended", QR.dist);
        QR.ph = 0;
    }
    // LoK sora.c step 2: a special ends at S.clock >= frames, also in a looping motion (203 loops: Tears' clock_tick wraps
    // its clock, so the roll's own end check never fires there); LV3-4's 40-step timer is cut at 203's 60 KH frames
    if (QR.ph && S.mot && (QR.clk += ratio * 2) >= S.mot->frames) {
        LOG("[qrun] motion %d ended (%.0f KH frames) after %.0f cm", S.motion, QR.clk, QR.dist);
        QR.ph = 0;
        roll_end("its end", true);
        return;
    }
    if (QR.ph == 1) {
        QR.t = gw_qr_timer(QR.t, held, ratio);
        if (QR.t <= 0) {
            QR.ph = 2, QR.brake = GRX.qr[QR.lv - 1].stop, QR.clk = 0;
            int from = S.motion;
            guard_play(MOT_QRUN_END);
            motion_log(from, "Quick Run brake out", V.hs);
            LOG("[qrun] %s after %.0f cm: brake out (motion %d)", held ? "time up" : "Square released", QR.dist, MOT_QRUN_END);
        }
        return;
    }
    if (QR.ph) return;
    int lv = qr_lv();
    if (lv < 1 || MV.act != MV_IDLE || MV.takeoff > 0 || MV.air_frames) return;
    if (RO.on && S.motion == MOT_ROLL && g_mv_clock_old < QR_HOLD_FRAME && S.clock >= QR_HOLD_FRAME && held) {
        GRX.qr_holds++;
        qr_start(sinf(MV.face), cosf(MV.face), lv, "Square held through the roll", p);
        return;
    }
    // no Dodge Roll (not learned, or Wisdom Form: no roll there): Square with the stick = Quick Run at once (KH2's order)
    if (!gw_roll_here() && press && sspeed > 0 && gw_is_free()) {
        GRX.qr_now++;
        qr_start(dir[0], dir[1], lv, fm_in_wisdom() ? "press, Wisdom Form" : "press, no Dodge Roll learned", p);
    }
}
// sora_totk_move.h step 5 (g_mv_qr_move): the dash's braked velocity replaces the ground move (LoK qr_move)
static void gw_qr_move(float move[2], float kh, float ratio) {
    if (!QR.ph) return;
    gw_qr_step(QR.vel, QR.brake, kh, ratio, move);
    MV.vel[0] = QR.vel[0], MV.vel[1] = QR.vel[1];   // (a walk-off mid-dash carries it)
    QR.dist += hypotf(move[0], move[1]);
}
// Square is Sora's on the ground while Quick Run can start at once (moves.h blocks it only while a roll could start)
static uint64_t gw_block_extra(void) {
    uint64_t m = GRX.prev_extra ? GRX.prev_extra() : 0;
    if (g_qrun && MV.drove && MV.act == MV_IDLE && !gw_roll_here() && qr_lv() >= 1) m |= g_guard_btn;
    return m;
}

// ---- the Debug rows (sora_totk_camp.h g_tc_row_state / g_tc_row_set; LoK dbm_state / dbm_set)
static int gw_hj_state(void) { return g_dbm_hjump; }
static int gw_hj_set(int val, const char *why) {
    val = gw_row_clamp(GR_ROW_HJUMP, val);
    if (val == g_dbm_hjump) return val;
    g_dbm_hjump = val;
    gw_env_save();
    LOG("[dbgmenu] high jump: %s %d (%s): base Sora jumps %.0f cm now (Valor LV%d)", val ? "debug LV" : "OFF, KH2's rule", val, why,
        gw_base_jump_h(GRX.hj, GRX.nhj, gw_valor_growth(), g_dbm_hjump, MVP.base.jump_h), vl_lv());
    return val;
}
static int gw_qr_state(void) { return g_dbm_qrun; }
static int gw_qr_set(int val, const char *why) {
    val = gw_row_clamp(GR_ROW_QRUN, val);
    if (val == g_dbm_qrun) return val;
    g_dbm_qrun = val;
    gw_env_save();
    LOG("[dbgmenu] quick run: %s %d (%s): base Sora's Quick Run LV%d now (Wisdom LV%d%s)", val ? "debug LV" : "OFF, KH2's rule", val, why,
        qr_lv(), wl_lv(), g_qrun ? "" : "; the qrun option is OFF");
    return val;
}
static int gw_gyro_state(void) { return g_kg_on; }
static int gw_gyro_set(int val, const char *why) {
    val = gw_row_clamp(GR_ROW_GYRO, val);
    if (val == g_kg_on) return val;
    g_kg_on = val;
    gw_env_save();
    LOG("[dbgmenu] gyro aim: %s (%s)", val ? "ON, the gyro aims the Keyblade throw" : "OFF, the right stick only", why);
    return val;
}
static int gw_clip_state(void) { return 0; }
static int gw_clip_set(int val, const char *why) {
    if (val) {
        GRX.clip_refused++;
        LOG("[dbgmenu] no clip: refused (%s): no TotK way yet (LoK moves the body by position with no collision; Tears drives Link's "
            "Cct by velocity only and has no collision-off bridge)", why);
    }
    return 0;
}
static bool gw_inf_mp(void) { return g_dbm_imp != 0; }   // (sora_totk_magic.h g_mp_inf, LoK dbm_inf_mp)
static int gw_mp_state(void) { return g_dbm_imp; }
static int gw_mp_set(int val, const char *why) {   // (LoK dbm_mp_set_)
    val = gw_row_clamp(GR_ROW_INFMP, val);
    if (val == g_dbm_imp) return val;
    if (val) {
        GRX.mp_prev = MP.mp, GRX.mpc_prev = MP.charge, GRX.mpt_prev = MP.charge_total, g_dbm_imp = 1;
        LOG("[dbgmenu] infinite mp: ON (%s): MP spends cost nothing, no MP Charge, MP kept full; MP before = %.0f%s", why, GRX.mp_prev,
            GRX.mpt_prev > 0 ? " (MP Charge running)" : "");
    } else {
        g_dbm_imp = 0;
        MP.mp = GRX.mp_prev > MP.mp_max ? MP.mp_max : GRX.mp_prev, MP.charge = GRX.mpc_prev, MP.charge_total = GRX.mpt_prev;
        LOG("[dbgmenu] infinite mp: OFF (%s): MP back to %.0f%s", why, MP.mp, MP.charge_total > 0 ? " (the MP Charge from before goes on)" : "");
    }
    gw_env_save();
    return val;
}
static int gw_lv_state(void) { return g_tl_devlv; }
static int gw_lv_set(int val, const char *why) {   // (LoK dbm_set row 0 + sl_live_set "devlv")
    val = gw_row_clamp(GR_ROW_LV, val);
    if (val == g_tl_devlv) return val;
    int was = g_tl_devlv;
    g_tl_devlv = val;
    abt_dev_level(was, val, why);
    const TlLevel *s = &TL_LV[tl_rule_lv() - 1];
    LOG("[dbgmenu] level: %s -> test LV %d (real LV %d EXP %u untouched) (%s): Str %d Mag %d Def %d, AP %d, spell tier %d, Drive max %d",
        val ? "ON" : "OFF", val, TL.lv, TL.exp, why, s->str, s->mag, s->def, abt_ap_max(), spell_tier() + 1, dg_max());
    return val;
}

static void gw_env_save(void) {
#ifdef _WIN32
    char b[160];
    bool any = g_dbm_hjump || g_dbm_qrun || g_dbm_imp || g_kg_on != KG_DEFAULT_ON;
    snprintf(b, sizeof b, "v1 hj=%d qr=%d imp=%d mpp=%.0f mpc=%.1f mpt=%.1f gy=%d", g_dbm_hjump, g_dbm_qrun, g_dbm_imp, GRX.mp_prev, GRX.mpc_prev,
             GRX.mpt_prev, g_kg_on);
    SetEnvironmentVariableA(GR_ENV, any ? b : NULL);
#endif
}
static void gw_env_load(void) {
#ifdef _WIN32
    char b[160];
    int hj, qr, imp, gy;
    float mpp, mpc, mpt;
    DWORD n = GetEnvironmentVariableA(GR_ENV, b, sizeof b);
    if (!n || n >= sizeof b || sscanf(b, "v1 hj=%d qr=%d imp=%d mpp=%f mpc=%f mpt=%f gy=%d", &hj, &qr, &imp, &mpp, &mpc, &mpt, &gy) != 7) return;
    g_dbm_hjump = gw_row_clamp(GR_ROW_HJUMP, hj), g_dbm_qrun = gw_row_clamp(GR_ROW_QRUN, qr);
    if (g_dbgrows) g_dbm_imp = imp != 0, GRX.mp_prev = mpp, GRX.mpc_prev = mpc, GRX.mpt_prev = mpt, g_kg_on = gy != 0;
    LOG("[dbgmenu] hot reload: high jump %d, quick run %d, infinite mp %d, gyro aim %d", g_dbm_hjump, g_dbm_qrun, g_dbm_imp, g_kg_on);
#endif
}

// TEST AID TOTK_SORA_DBGROW_TEST: "<row>=<val>[@<world s>],..." through the rows' own setters (LoK's live dbm* keys); no @ = 30
// world updates in. Each entry fires once, in free play.
static void gw_test_tick(unsigned wf) {
    if (!GRX.test[0] || (wf & 3)) return;
    GRX.test_upd++;
    double now = sora_totk_world_s();
    const char *e = GRX.test;
    for (int i = 0; *e && i < 16; i++) {
        int row, val, k = 0;
        double at = -1;
        if (sscanf(e, "%d=%d%n", &row, &val, &k) < 2) break;
        e += k;
        if (*e == '@' && sscanf(e + 1, "%lf%n", &at, &k) == 1) e += 1 + k;
        while (*e == ',' || *e == ' ') e++;
        if (GRX.test_done >> i & 1) continue;
        if (at >= 0 ? now < at : GRX.test_upd < 30) continue;
        GRX.test_done |= 1u << i;
        char why[64];
        snprintf(why, sizeof why, "TEST AID TOTK_SORA_DBGROW_TEST at world %.2f s", now);
#ifndef SORA_TOTK_NO_CAMP
        if (row >= 0 && row < CP_DB_BASE_ROWS && g_tc_row_set[row]) g_tc_row_set[row](val, why);
        else LOG("[dbgmenu] TEST AID: row %d is not on in this driver", row);
#endif
    }
}

// every world update (sora_totk.c, before abt_tick): LoK dbm_world_tick's Infinite MP refill; the TEST AID
static void growth_tick(unsigned wf) {
    gw_test_tick(wf);
    if (g_dbm_imp && g_mg_on && (MP.mp < MP.mp_max || MP.charge > 0 || MP.charge_total > 0)) {   // (LoK dbm_inf_tick_: silent)
        MP.mp = MP.mp_max, MP.charge = MP.charge_total = 0;
        GRX.imp_refills++;
    }
}

static void growth_init(void) {
    const char *e;
    if ((e = sora_totk_cfg("TOTK_SORA_HJUMP")) && *e) g_hjump = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_HJANIM")) && *e) g_hjanim = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_QRUN")) && *e) g_qrun = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_DBGROWS")) && *e) g_dbgrows = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_DBGROW_TEST")) && *e) snprintf(GRX.test, sizeof GRX.test, "%s", e);
    if (!g_hjump && !g_qrun && !g_dbgrows) {
        LOG("[growth] off (TOTK_SORA_HJUMP=1 High Jump, TOTK_SORA_QRUN=1 Quick Run, TOTK_SORA_DBGROWS=1 the Debug rows 0 / 6 / 15 / 18, LoK's)");
        return;
    }
    if ((g_hjump || g_qrun) && !g_move_on) {
        LOG("[growth] High Jump / Quick Run off: they need Sora's KH2 movement (TOTK_SORA_MOVE=1: the servo moves Link)");
        g_hjump = g_qrun = 0;
    }
    if (g_qrun && g_roll_on <= 0) { LOG("[qrun] off: it rides the Dodge Roll (TOTK_SORA_ROLL=1)"); g_qrun = 0; }
    // fmab HighJumpHeight + AirSlide* (params_bake, row = growth level - 1)
    PjTab t;
    char why[240] = "";
    if ((g_hjump || g_qrun) && pj_load_table(DV.dir, "fmab.json", &t, why, sizeof why)) {
        int ch = pj_col(&t, "HighJumpHeight"), c[5] = {pj_col(&t, "AirSlideTime"), pj_col(&t, "AirSlideSpeed"), pj_col(&t, "AirSlideBrake"),
                                                         pj_col(&t, "AirSlideStopBrake"), pj_col(&t, "AirSlideInvulnerableFrames")};
        for (int r = 0; ch >= 0 && r < t.nrow && r < GR_NROW; r++) {
            double h = pj_at(&t, r, ch);
            if (isnan(h)) break;
            GRX.hj[r] = (float)h, GRX.nhj = r + 1;
        }
        bool cols = c[0] >= 0 && c[1] >= 0 && c[2] >= 0 && c[3] >= 0 && c[4] >= 0;
        for (int r = 0; cols && r < t.nrow && r < GR_NROW; r++) {
            double v[5];
            for (int k = 0; k < 5; k++) v[k] = pj_at(&t, r, c[k]);
            if (isnan(v[0]) || isnan(v[1]) || isnan(v[2]) || isnan(v[3]) || isnan(v[4])) break;
            GRX.qr[r] = (GrQrRow){(float)v[0], (float)v[1], (float)v[2], (float)v[3], (float)v[4]}, GRX.nqr = r + 1;
        }
        pj_free(&t);
    }
    if (g_hjump && !GRX.nhj) { LOG("[sora] High Jump OFF: %s/fmab.json HighJumpHeight not read (%s; TOTK_SORA_PARAMS_DIR)", DV.dir, *why ? why : "column missing"); g_hjump = 0; }
    if (g_qrun && !GRX.nqr) { LOG("[qrun] OFF: %s/fmab.json AirSlide* not read (%s; TOTK_SORA_PARAMS_DIR)", DV.dir, *why ? why : "columns missing"); g_qrun = 0; }
    gw_env_load();
    if (g_hjump) {
        g_mv_jump_h = gw_jump_h, g_mv_jump_press = gw_jump_press;
        const Mot *m = mot_of(MOT_HIGH_JUMP);
        LOG("[sora] High Jump ON (LoK F_JUMP_H): base = max(%.0f, HighJumpHeight[Valor growth - 1]) (Valor LV%d growth %d -> %.0f cm now%s), Valor Form "
            "= HighJumpHeight[growth - 1] (%.0f cm now); fmab %.0f / %.0f / %.0f / %.0f; hjanim %d (motion %d slot %d)", MVP.base.jump_h, vl_lv(),
            gw_valor_growth(), gw_jump_h(MVP.base.jump_h), dv_on() ? "" : ", TOTK_SORA_DRIVE off: Debug row only",
            gw_valor_jump_h(GRX.hj, GRX.nhj, gw_valor_growth(), MVP.form[FORM_VALOR].jump_h), GRX.hj[0], GRX.hj[1], GRX.hj[2], GRX.hj[3], g_hjanim,
            MOT_HIGH_JUMP, m ? m->slot : -1);
    }
    if (g_qrun) {
        g_mv_qr_press = gw_qr_press, g_mv_qr_move = gw_qr_move, g_roll_motion_ok = gw_qr_motion_ok, g_roll_form_ok = gw_roll_form_ok;
        GRX.prev_extra = g_combo_block_extra, g_combo_block_extra = gw_block_extra;
        char rows[240];
        int k = 0;
        for (int i = 0; i < GRX.nqr && k < (int)sizeof rows - 40; i++)
            k += snprintf(rows + k, sizeof rows - (size_t)k, "%s%.0f/%.0f/%.2f/%.2f/%.0f", i ? " " : "", GRX.qr[i].time, GRX.qr[i].speed, GRX.qr[i].brake,
                          GRX.qr[i].stop, GRX.qr[i].inv);
        const Mot *a = mot_of(MOT_QRUN), *b = mot_of(MOT_QRUN_END);
        LOG("[qrun] Quick Run ON (LoK sora_qrun.h): %s held through the roll's frame %.0f, or at once with no roll (Wisdom Form); base LV = Wisdom growth - 1 "
            "(Wisdom LV%d growth %d -> LV%d now); fmab time/speed/brake/stop/inv %s; motions %d slot %d (%d frames), %d slot %d (%d frames); "
            "the roll's form gate on (LoK: no Dodge Roll in a form but Limit)", g_guard_btn_name, QR_HOLD_FRAME, wl_lv(), gw_wisdom_growth(), qr_lv(), rows,
            MOT_QRUN, a ? a->slot : -1, a ? a->frames : 0, MOT_QRUN_END, b ? b->slot : -1, b ? b->frames : 0);
    }
    if (g_dbgrows) g_mp_inf = gw_inf_mp;
#ifndef SORA_TOTK_NO_CAMP
    if (g_hjump) g_tc_row_state[GR_ROW_HJUMP] = gw_hj_state, g_tc_row_set[GR_ROW_HJUMP] = gw_hj_set;
    if (g_qrun) g_tc_row_state[GR_ROW_QRUN] = gw_qr_state, g_tc_row_set[GR_ROW_QRUN] = gw_qr_set;
    if (g_dbgrows) {
        g_tc_row_state[GR_ROW_CLIP] = gw_clip_state, g_tc_row_set[GR_ROW_CLIP] = gw_clip_set;
        g_tc_row_state[GR_ROW_GYRO] = gw_gyro_state, g_tc_row_set[GR_ROW_GYRO] = gw_gyro_set;
        if (TL.on) g_tc_row_state[GR_ROW_LV] = gw_lv_state, g_tc_row_set[GR_ROW_LV] = gw_lv_set;
        if (g_mg_on) g_tc_row_state[GR_ROW_INFMP] = gw_mp_state, g_tc_row_set[GR_ROW_INFMP] = gw_mp_set;
    }
#endif
    LOG("[growth] ON: High Jump %d, Quick Run %d, Debug rows %d (Sora Level %s, No Clip shown + refused, Infinite MP %s, Gyro Aim %d)%s%s", g_hjump, g_qrun,
        g_dbgrows, TL.on ? "on" : "no levels", g_mg_on ? "on" : "no magic", g_kg_on, GRX.test[0] ? "; TEST AID TOTK_SORA_DBGROW_TEST " : "", GRX.test);
}
#endif   // GROWTH_HOST
