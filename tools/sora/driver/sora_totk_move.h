// Sora in TotK (Tears of the Keyblade), s320 move: Legend of Kairi's KH2 movement (sw-a41 runtime/sora.c section 5.2,
// sora_mod_frame_body steps 0-6, the "KH2 velocity servo") on Link's body. Included once by sora_totk.c after the
// form / kbthrow headers. Key TOTK_SORA_MOVE (default SORA_MOVE_DEFAULT 1 since s321): off = no servo request ever = the exe never reroutes the
// physics step = exactly the puppet of before (no call of this file but the TEST AID probe, itself off by default).
//
// What it does (LoK, same rules and order):
//   gate   drive only while Link stands / walks / runs / jumps / falls in free play (Tears' swing_ok verbs, the Cct
//          step's ground / air mode) and nothing of his own owns him (a hurt reaction, a menu, an event, a
//          load, Sora not drawn, a glide try waiting for TotK's paraglider); else the body goes back to TotK (no
//          request: the request lapses in 2 updates)
//   stick  kh_axis + the round dead zone (STICK_DZ), two speeds (RunSpeed from RUN_STICK of the push, else WalkSpeed),
//          camera relative (the camera heading from sora_totk_camera, as the seek aid), instant speed + direction on
//          the ground (Wisdom / Final: prty Acceleration / Brake momentum, LoK s72 / s89 GUESS shape)
//   face   TurnSpeed per KH frame toward the stick (LoK step 4), the driver's own facing (Sora is drawn with it;
//          Link's yaw is asked for too: sora_totk_set_link_yaw turns his physics body to it every step, s320 move2)
//   root   (s320 move2, LoK step 2 + 5) a swing / the roll / the guard: the stick's move stops until their free frames
//          and the motion's baked root move (sora_motion.bin root) carries him, entity frame -> world by the facing; the
//          roll faces the stick at the press
//   jump   X (the KH2 layout's Cross) on the ground: JumpHeight arc (apex = sqrt(2h / G)), A003's frame trigger
//          before the lift-off (no move then), the arc base + jh sin(sin(f pi/2) pi/2) up, G t^2 / 2 down, FALL_MAX cap,
//          the short hop on an early release, the ceiling stop, Fall APEX_EARLY frames before the apex, air control
//          AIR_KEEP / AIR_BRAKE per PHYS_STEP, the landing = a stopped fall (LoK LAND_GOT / LAND_MIN_REQ)
//   walk-off  the ground under him dropped by more than WALKOFF_DROP + 1.2 x the move two updates running: a fall
//          (arc of height 0) with the last move capped at WALKOFF_MAX
//   climb try  pushing into something that stops him (a third of the move, CLIMB_PUSH KH frames): Link gets the pad
//          for CLIMB_TRY (TotK climbs what he walks into, the puppet draws the climb), CLIMB_COOL before the next
//   out    cm per KH frame -> m/s (1 TotK unit = 1 m); the left stick + X blocked from Link while driving
// KH2 numbers: bake2's params (TOTK_SORA_PARAMS_DIR, body_sora.json "defines", body_<form>.json for a form). A missing
// value = LoK's compiled one (sora_params.h), LOGGED as a fallback. LoK's own rules (not KH2 numbers): LAND_GOT 0.5,
// LAND_MIN_REQ 0.5 cm, WALKOFF_DROP 3 cm, the short hop's arc G * 0.5 * 5^2, the climb try's 12 / 24 / 90 presents.
// (s337 tskate) the skate: sora_totk_skate.h through the g_mv_skate_* hooks below. Not ported: the root yaw = a draw matter (s323 wall: sora_totk_kbspan.h rootyaw_at).
// (s323 wall) the Keyblade repel's push = g_mv_push below (sora_totk_repel.h).
// (s323 growth) High Jump levels + Quick Run: sora_totk_growth.h (the g_mv_jump_* / g_mv_qr_* hooks below). (s321 kh2glide) KH2's own glide: sora_totk_kh2glide.h (TOTK_SORA_KH2GLIDE; 0 = moves.h opens TotK's paraglider).
// (s321 outdodge) the Aerial Dodge: sora_totk_bdodge.h (bd_move_tick in the presses, step 3).
// (s321 rollfix) ported since: the floor rays of the walk-off guard + the ledge hold (and its root stop, LoK
// S.edge_swing), the wall (wall_tick) + the air's wall stay, slope_follow's slope max (the exe's ground step), the
// roll / swing / guard going on over an edge until the walk-off ends them (key TOTK_SORA_MOVE_EDGE, below).
#pragma once
#include "sora_totk_movek.h"   // (the pure math: stick, turn, arc, air control, tests; host test move_test.c)
// (s321 outdodge) KH2's Aerial Dodge in the presses, LoK sora_bdodge.h / sora_master.h (sora_totk_bdodge.h, included next)
static void bd_move_tick(const float dir[2], float sspeed, float z_up, const float p[3], float kh);
static void bd_rest(void);

// (s322 lokgaps) LoK sm_fps_view: the camera the stick walks by while FPS Mode's first-person view is live (sora_totk_sumlimit_fps.h
// fp_view sets it with TOTK_SORA_FPSVIEW=1); NULL / false = TotK's camera, as before
static bool (*g_mv_view)(float cf[2]);
// ---- the exe's servo bridge (runtime/sora_host_win.c; looked up by name: an older exe has none = no servo, logged)
typedef void (*MvSetVelFn)(int on, float vx, float vz);
typedef void (*MvSetVelYFn)(int on, float vy);
typedef int (*MvGetVelFn)(float v[3]);
typedef void (*MvStatsFn)(unsigned out[3], float game_v[3]);
typedef void (*MvSetYawFn)(float yaw);
typedef int (*MvModeFn)(void);
typedef int (*MvRayFn)(const float from[3], const float to[3], float hit[3], float normal[3]);
typedef void (*MvSlopeFn)(float max_deg);
typedef void (*MvRiseFn)(float cap);
static struct {
    MvSetVelFn set_vel;
    MvSetVelYFn set_vel_y;
    MvGetVelFn get_vel;
    MvStatsFn stats;
    MvSetYawFn set_yaw;
    MvModeFn mode;
    MvRayFn ray;        // (s321 rollfix) the world ray cast, LoK linkpos_raycast; NULL = an older exe (no floor rays)
    MvSlopeFn slope;    // (s321 rollfix) the ground step's slope max (LoK slope_follow's); NULL = an older exe
    MvRiseFn rise;      // (s321 rollfix) a steep face's rise cap from the floor ray ahead; NULL = an older exe
    bool bridge;
} MX;

static void mx_bind(void) {
    HMODULE exe = GetModuleHandleA(NULL);
    MX.set_vel = (MvSetVelFn)(void *)GetProcAddress(exe, "sora_totk_set_velocity");
    MX.set_vel_y = (MvSetVelYFn)(void *)GetProcAddress(exe, "sora_totk_set_velocity_y");
    MX.get_vel = (MvGetVelFn)(void *)GetProcAddress(exe, "sora_totk_link_vel");
    MX.stats = (MvStatsFn)(void *)GetProcAddress(exe, "sora_totk_vel_stats");
    MX.set_yaw = (MvSetYawFn)(void *)GetProcAddress(exe, "sora_totk_set_link_yaw");
    MX.mode = (MvModeFn)(void *)GetProcAddress(exe, "sora_totk_cct_mode");
    MX.ray = (MvRayFn)(void *)GetProcAddress(exe, "sora_totk_raycast");
    MX.slope = (MvSlopeFn)(void *)GetProcAddress(exe, "sora_totk_set_slope_max");
    MX.rise = (MvRiseFn)(void *)GetProcAddress(exe, "sora_totk_set_rise_cap");
    MX.bridge = MX.set_vel && MX.set_vel_y && MX.get_vel && MX.stats && MX.set_yaw && MX.mode;
}

// ---- TEST AID (LoK SAVAGEWIND_LINK_VEL): TOTK_SORA_MOVE_PROBE=<from>-<to>:<vx>,<vz>[,<vy>][;...] world seconds, m/s;
// TOTK_SORA_MOVE_PROBE_YAW=<deg> (yaw asked while a window runs). A line per update while a window runs + 1 s after.
#define MP_MAX 8
static struct { int n; double from[MP_MAX], to[MP_MAX]; float v[MP_MAX][3]; int has_y[MP_MAX]; float yaw; bool yaw_on; } MPR;
static void mprobe_init(void) {
    const char *e = sora_totk_cfg("TOTK_SORA_MOVE_PROBE");
    while (e && *e && MPR.n < MP_MAX) {
        double a, b;
        float vx, vz, vy;
        int k = 0;
        if (sscanf(e, "%lf-%lf:%f,%f%n", &a, &b, &vx, &vz, &k) < 4) break;
        int i = MPR.n++;
        MPR.from[i] = a, MPR.to[i] = b, MPR.v[i][0] = vx, MPR.v[i][2] = vz, MPR.has_y[i] = 0;
        e += k;
        if (*e == ',' && sscanf(e + 1, "%f%n", &vy, &k) >= 1) MPR.v[i][1] = vy, MPR.has_y[i] = 1, e += 1 + k;
        while (*e && *e != ';') e++;
        if (*e == ';') e++;
    }
    e = sora_totk_cfg("TOTK_SORA_MOVE_PROBE_YAW");
    if (e && *e) MPR.yaw = (float)atof(e) * PI / 180, MPR.yaw_on = true;
    if (MPR.n) LOG("[move] TEST AID probe: %d velocity windows%s", MPR.n, MPR.yaw_on ? " + a yaw" : "");
}
static void mprobe_tick(const float p[3], double t, float kh) {
    if (!MPR.n || !MX.bridge) return;
    static float lp[3];
    static double lt = -1, last_end = -1;
    int w = -1;
    for (int i = 0; i < MPR.n; i++)
        if (t >= MPR.from[i] && t < MPR.to[i]) w = i;
    if (w >= 0) {
        MX.set_vel(1, MPR.v[w][0], MPR.v[w][2]);
        MX.set_vel_y(MPR.has_y[w], MPR.v[w][1]);
        if (MPR.yaw_on) MX.set_yaw(MPR.yaw);
        last_end = MPR.to[w];
    } else if (last_end >= 0) MX.set_vel(0, 0, 0);
    if ((w >= 0 || (last_end >= 0 && t < last_end + 1.0)) && lt >= 0 && t > lt) {
        double dt = t - lt;
        float vx = (float)((p[0] - lp[0]) / dt), vy = (float)((p[1] - lp[1]) / dt), vz = (float)((p[2] - lp[2]) / dt), gv[3] = {0}, cv[3] = {0}, yaw = 0;
        unsigned st[3] = {0};
        MX.stats(st, gv);
        int hv = MX.get_vel(cv);
        sora_totk_link_face(&yaw);
        LOG("[move] probe w%d t %.3f dt %.4f kh %.2f pos %.3f %.3f %.3f meas v %.2f %.2f %.2f (h %.2f) cct v%s %.2f %.2f %.2f calls %u link %u repl %u game v %.2f %.2f %.2f yaw %.1f verb %d mode %d",
            w, t, dt, kh, p[0], p[1], p[2], vx, vy, vz, hypotf(vx, vz), hv ? "" : "(none)", cv[0], cv[1], cv[2], st[0], st[1], st[2],
            gv[0], gv[1], gv[2], yaw * 180 / PI, sora_totk_verb(), MX.mode());
    }
    memcpy(lp, p, sizeof lp), lt = t;
}

// ---- the KH2 numbers (bake2 params; LoK's compiled value = a logged fallback)
typedef struct { float walk, run, jump_h, turn, accel, brake; } MvBody;
static struct {
    float g, fall_max, ceil_stop, air_keep, air_brake, phys_step, apex_early, hop_min, walkoff_max, stick_dz, run_stick;
    MvBody base, form[FM_NFORMS];
    bool form_ok[FM_NFORMS];
    int fallbacks;
} MVP;
// "defines": {..., "<key>": <number>, ...} of <dir>/<file> -> *out; false = missing (out untouched)
static bool mv_define(const char *txt, const char *key, float *out) {
    const char *d = txt ? strstr(txt, "\"defines\"") : NULL;
    if (!d) return false;
    char k[48];
    snprintf(k, sizeof k, "\"%s\"", key);
    const char *a = strstr(d, k), *end = strchr(d, '}');
    if (!a || (end && a > end)) return false;
    a = strchr(a + strlen(k), ':');
    if (!a) return false;
    char *e;
    double v = strtod(a + 1, &e);
    if (e == a + 1 || v != v) return false;
    *out = (float)v;
    return true;
}
static void mv_num(const char *txt, const char *file, const char *key, float *out, float lok) {
    if (mv_define(txt, key, out)) return;
    *out = lok, MVP.fallbacks++;
    LOG("[move] FALLBACK: %s has no defines.%s: LoK's %g", file, key, lok);
}
static void mv_params(void) {
    const char *dir = sora_totk_cfg("TOTK_SORA_PARAMS_DIR");
    if (!dir || !*dir) dir = "D:/SoraBotW/data/params";
    char why[200] = "";
    char *b = pj_read(dir, "body_sora.json", why, sizeof why);
    if (!b) LOG("[move] FALLBACK: %s: every KH2 number is LoK's", why);
    mv_num(b, "body_sora.json", "WALK", &MVP.base.walk, KH_WALK);
    mv_num(b, "body_sora.json", "RUN", &MVP.base.run, KH_RUN);
    mv_num(b, "body_sora.json", "JUMP_H", &MVP.base.jump_h, KH_JUMP_H);
    mv_num(b, "body_sora.json", "TURN", &MVP.base.turn, KH_TURN);
    mv_num(b, "body_sora.json", "G", &MVP.g, KH_G);
    mv_num(b, "body_sora.json", "FALL_MAX", &MVP.fall_max, KH_FALL_MAX);
    mv_num(b, "body_sora.json", "CEILING_STOP", &MVP.ceil_stop, KH_CEILING_STOP);
    mv_num(b, "body_sora.json", "AIR_KEEP", &MVP.air_keep, KH_AIR_KEEP);
    mv_num(b, "body_sora.json", "AIR_BRAKE", &MVP.air_brake, KH_AIR_BRAKE);
    mv_num(b, "body_sora.json", "PHYS_STEP", &MVP.phys_step, KH_PHYS_STEP);
    mv_num(b, "body_sora.json", "APEX_EARLY", &MVP.apex_early, KH_APEX_EARLY);
    mv_num(b, "body_sora.json", "HOP_MIN", &MVP.hop_min, KH_HOP_MIN);
    mv_num(b, "body_sora.json", "WALKOFF_MAX", &MVP.walkoff_max, KH_WALKOFF_MAX);
    mv_num(b, "body_sora.json", "STICK_DZ", &MVP.stick_dz, KH_STICK_DZ);
    mv_num(b, "body_sora.json", "RUN_STICK", &MVP.run_stick, KH_RUN_STICK);
    MVP.base.accel = MVP.base.brake = 0;   // (base Sora: instant, prty row 0 Acceleration / Brake 0)
    free(b);
    for (int f = 0; f < FM_NFORMS; f++) {   // (a form's own prty row: body_<form>.json; none = the form moves as base Sora)
        char name[64];
        snprintf(name, sizeof name, "body_%s.json", FM_FORMS[f].file);
        char *t = pj_read(dir, name, why, sizeof why);
        MvBody *m = &MVP.form[f];
        *m = MVP.base;
        if (!t) continue;
        MVP.form_ok[f] = mv_define(t, "RUN", &m->run) && mv_define(t, "WALK", &m->walk);
        mv_define(t, "JUMP_H", &m->jump_h), mv_define(t, "TURN", &m->turn);
        mv_define(t, "ACCEL", &m->accel), mv_define(t, "BRAKE", &m->brake);
        free(t);
    }
    LOG("[move] KH2 numbers from %s (%d LoK fallbacks): walk %.1f run %.1f cm/f, jump %.0f cm, turn %.4f rad/f, G %.5f, fall max %.0f, "
        "air keep %.2f brake %.2f per %.0f f, apex early %.0f, hop min %.0f, walk-off max %.0f, stick dz %.0f run %.2f; Valor run %.0f "
        "jump %.0f, Wisdom run %.0f accel %.2f brake %.2f%s",
        dir, MVP.fallbacks, MVP.base.walk, MVP.base.run, MVP.base.jump_h, MVP.base.turn, MVP.g, MVP.fall_max, MVP.air_keep, MVP.air_brake,
        MVP.phys_step, MVP.apex_early, MVP.hop_min, MVP.walkoff_max, MVP.stick_dz, MVP.run_stick, MVP.form[FORM_VALOR].run,
        MVP.form[FORM_VALOR].jump_h, MVP.form[FORM_WISDOM].run, MVP.form[FORM_WISDOM].accel, MVP.form[FORM_WISDOM].brake,
        MVP.form_ok[FORM_WISDOM] ? "" : " (no form bodies: forms move as base Sora)");
}
// the body in force: a Drive Form's own row while one is on (FM_FORM), else base Sora's
static const MvBody *(*g_mv_body_hook)(void);   // (s321 m1, sora_totk_mickey.h mk_mv_body: Mickey's body_mickey.json row while he is out; NULL = none)
static const MvBody *mv_body(void) {
    if (g_mv_body_hook && g_mv_body_hook()) return g_mv_body_hook();
    return FM.st == FM_FORM && FM.form >= 0 && FM.form < FM_NFORMS ? &MVP.form[FM.form] : &MVP.base;
}

// ---- LoK's own rules (not KH2 numbers; the landing / walk-off ones are in sora_totk_movek.h)
#define MV_CLIMB_PUSH 12          // presents (60 a second) of a stopped push -> the climb try
#define MV_CLIMB_TRY 24           // presents Link has the pad
#define MV_CLIMB_COOL 90          // presents before the next try

enum { MV_IDLE, MV_JUMP };
static int g_move_on, g_move_log;
static float g_jump_trigger = 4;   // LoK g_jump_trigger: A003's frame trigger 0 ("jump"), from the bake when it loads
static struct {
    bool drive, drove;   // driving this update / last update
    int act;             // MV_IDLE (ground) / MV_JUMP (the arc: jump, short hop, fall, walk-off)
    float face;          // rad (sin, cos) on world x, z
    float vel[2], hvel[2];   // cm per KH frame (x, z)
    float takeoff;       // KH frames before the lift-off (A003's trigger), > 0 = the wind-up
    float air, apex, jh, base, peak, base0;   // KH frames in the arc, its apex frame, height, base (cm), the peak
    float req, prev_z;   // last y request (cm per step) and the height it was asked at
    bool req_set, ceiling, jump_held, jump_released, fall_motion;
    float ground_z, ground_move;   // height on the last ground update, its horizontal move (cm)
    int air_frames;      // updates of a dropping ground (walk-off)
    float speed;         // the ground speed asked (cm per KH frame, 0 = none) for the motion pick
    int push;            // presents of a stopped push (climb try)
    double climb_until, cool_until;   // world seconds: Link has the pad until; no try before
    float last_p[2];
    const char *off_why; double off_since;   // why the body is TotK's (log on change)
    unsigned jumps, lands, hops, walkoffs, ceils, tries;
    float root[3];       // (s320 move2) this update's root move of a swing / the roll / the guard (cm, entity frame)
    float root_cm;       // ... its length, as LoK S.root_cm (log)
    unsigned roll_seen;  // g_roll_n at the last roll start seen (the roll's facing)
    float roll_cm;       // root cm driven in the roll in force (log)
    int gap;             // (s321 review F8) hitch updates (no KH time) in a row while driving
    bool ng;             // (s322 aircombo) last air tick ran in a state_no_gravity range (LoK S.ng: the air casts)
    float wish;          // (s322 aircombo) LoK S.wish: the stick's heading at the last free update (the swing turns to it)
    unsigned ceil_skips; // (s322 aircombo) ceiling stops skipped in an air swing / cast (LoK airceil 1, log)
} MV;
// (s322 aircombo, sora_totk_aircombo.h TOTK_SORA_AIRCOMBO; 0 / NULL = exactly as before) LoK's air combo rules in the ACTION
// tick: state_no_gravity (LoK S.ng), airceil 1 (a ceiling does not end an air swing / cast's arc), the swing's turn to the
// wish (LoK g_swing_turn, only while the target code is off: else sora_totk_target.h tgt_post), and the landing's cut of an
// air swing (g_mv_land_hook, LoK section 1)
static int g_mv_ac;
static bool g_mv_free_pre = true;   // (LoK is_free before this update's presses: sora_totk_aircombo.h acb_act sets it)
static void (*g_mv_land_hook)(const float p[3]);
// (s323 growth, sora_totk_growth.h; every one NULL = exactly as before) KH2's growth abilities on the servo:
//   g_mv_jump_h   LoK F_JUMP_H's High Jump (TOTK_SORA_HJUMP): the jump height in force from the body's JUMP_H
//   g_mv_jump_press  LoK hjanim at the jump press: High Jump's motion 201 and its own take-off frame (*takeoff)
//   g_mv_qr_press / g_mv_qr_move  LoK sora_qrun.h qr_tick (after the presses) / qr_move (the ACT_IDLE move, after the root
//                 move) (TOTK_SORA_QRUN); clock_old = this update's motion clock before clock_tick (move_root keeps it)
static float (*g_mv_jump_h)(float body_h);
static void (*g_mv_jump_press)(float *takeoff);
static void (*g_mv_qr_press)(const float dir[2], float sspeed, float ratio, const float p[3]);
static void (*g_mv_qr_move)(float move[2], float kh, float ratio);
static float g_mv_clock_old;
// (s337 tskate, sora_totk_skate.h: LoK's skateboard in sora.c's movement; NULL / not riding = exactly as before)
//   g_mv_skate_ride  LoK "if (SKT.riding) skt_ride(...); speed = 0": the board steers + pushes, sets the facing; true = riding
//   g_mv_skate_jump  LoK arc(SKT.riding ? g_skt_jump : F_JUMP_H): the ollie's height (cm), < 0 = not riding
//   g_mv_skate_move  LoK skt_move after the ACTION physics: the board's velocity / the get-off slide; true = move changed
//   g_mv_skating     LoK "!SKT.riding" in the climb try
static bool (*g_mv_skate_ride)(const float dir[2], float sspeed, float kh, const float p[3], bool glide, float *face);
static float (*g_mv_skate_jump)(void);
static bool (*g_mv_skate_move)(float move[2], float kh, bool idle_free);
static bool (*g_mv_skating)(void);
static float mv_jump_h(void) { float h = mv_body()->jump_h; return g_mv_jump_h ? g_mv_jump_h(h) : h; }

static void mv_arc(float h) { MV.air = 0, MV.jh = h, MV.apex = mvk_apex(h, MVP.g), MV.ceiling = false, MV.req_set = false; }
static void mv_enter_jump(float z_up, bool set_vel) {
    MV.act = MV_JUMP, MV.base = z_up, MV.peak = z_up, MV.base0 = z_up;
    if (set_vel) MV.vel[0] = MV.hvel[0], MV.vel[1] = MV.hvel[1];
}
static void mv_fall_start(float h, float z_up) {   // a jump arc of height h from here, horizontal velocity kept
    bool was_air = MV.act == MV_JUMP;
    float peak = MV.peak, base0 = MV.base0;
    mv_arc(h);
    mv_enter_jump(z_up, false);
    MV.jump_held = MV.jump_released = false;
    if (was_air) MV.peak = peak, MV.base0 = base0;
}
static float mv_arc_at(float air) { return mvk_arc_at(MV.base, MV.jh, MV.apex, MVP.g, air); }

// ---- (s321 rollfix, user s321: "dodge rolling off a ledge or into a wall doesnt work well") LoK's ledges and walls for
// the servo's moves, sw-a41 runtime/sora.c: section 1's wall_tick (:1419), the walk-off guard and the ledge hold
// (:9515-9572, walkoff_floor :6229, ledgeslope), section 5's air wall stay (:10030) and the ledge hold's safe spots
// (:9969); slope_follow's slope max (:6164) is the exe's ground step rule (runtime/sora_host_win.c cct_step_hook).
//   - a ground special (the roll, a swing, the guard) is NOT ended when Link's verb leaves the ground (moves.h /
//     combo.h / guard.h ask move_keeps_special): LoK's walk-off ends it (S.special = SP_NONE), and over a small drop
//     he lands with it still playing, as in LoK
//   - walk-off guard (LoK g_wo_guard 1): while swinging or with a live enemy within 4 m, a drop with a floor ray hit
//     within 50 cm under the feet is no walk-off: he stays on the ground, put down on it by at most FallMax a KH frame
//   - ledge hold: a swing in its range 29 frames (RB_NO_FALL_OFF: the finishers A303 / A304) that would walk off is
//     put back where he stood 3 ground updates ago and its root move stops until the next swing (not on a slope:
//     a floor in reach = the guard above)
//   - the wall (W): Sora's own ground step that moved under 35 % of what was asked 3 updates running, no enemy in the
//     way; in the air his push into that wall is dropped while he stays within 0.3 m of it (the "wall stay")
//   - the climb try (LoK !S.special) waits for the roll / guard to end, as for a swing
// The position moves (put back, put down) go through the servo as one update's velocity (LoK linkpos_move: a write
// of the body; Tears moves Link's Cct by velocity only). Key TOTK_SORA_MOVE_EDGE (default 1 with MOVE; 0 = s320's
// rules exactly: no ray, no slope max, a special ends when Link leaves the ground); TOTK_SORA_MOVE_EDGE_LOG=1 more lines.
static int g_move_edge = 1, g_edge_log, g_raymap, g_holdtest;   // (g_holdtest: TEST AID, below)
// (s324 fixups) LoK's hurt hold, sw-a41 sora.c :9257 + :9690 + :9271 + :8858: while KH2's reaction owns Sora (SP_DAMAGE, not in
// its free frames) Link's pad stays blocked (linkpos_block_link_input stays on in LINK_GROUND / LINK_AIR), "press = 0", and only
// the velocity is let go (drive_off: the game's hit push moves him); in the free frames the servo drives again and the stick or
// Jump ends the reaction (blend_to_idle: "S.special && is_free && (speed > 0 || press & (BTN_JUMP | BTN_ROLL))"; the roll:
// sora_totk_moves.h already). Key TOTK_SORA_HURT_HOLD=0|1 (default MV_HURTHOLD_DEFAULT); 0 = the s320 rule exactly: a reaction
// hands the body AND the stick + X back to TotK (Cross in a flinch = TotK's jump). Key 1 holds the pad through Link's own TotK hit
// verbs too while Sora's reaction plays ("Link hurt"; GUESS: LoK's block stays on through BotW's hit reaction because it keeps
// his ground / air state bits, linkpos.c state_of; measured here: without it the update after his hit verb gave Cross to TotK).
#ifndef MV_HURTHOLD_DEFAULT
#define MV_HURTHOLD_DEFAULT 1   // (s324 fixups: ON after the live PASS, hh1b / hh1c: 0 jumps out of a flinch vs 3 / 4 with 0)
#endif
static int g_mv_hurthold = MV_HURTHOLD_DEFAULT;
static bool g_mv_hurt_blk;   // this update: a reaction's non-free frames hold Link's stick + X (key 1 only)
static unsigned g_mv_hurt_blk_n, g_mv_hurt_eaten, g_mv_hurt_blends;   // updates held / Cross presses kept from TotK / blend_to_idle ends
#define MV_WO_FLOOR_M 0.5f     // LoK g_wo_floor_cm 50: a floor this far under the feet = a slope, not an edge
#define MV_RAY_WALL_NY 0.5f    // LoK g_ray_wall_ny: a hit with n.y under this is a wall, not a floor
#define MV_SLOPE_MAX 40.0f     // LoK g_slope_max (slope_follow): the floor adds a rise up to this, steeper is a wall
#define MV_WALL_N 3            // LoK WALL_N: blocked ground steps in a row = a wall
#define MV_WALL_RATIO 0.35f    // LoK g_wall_ratio: blocked = moved under this part of the step
#define MV_WALL_STAY 0.3f      // LoK g_wall_stay (u; 1 TotK unit = 1 m)
#define MV_ENEMY_R 4.0f        // LoK nearest_enemy's radius (SAVAGEWIND_SORA_TARGET_R 4)
static struct { float dir[2], pos[3], cmd[2]; int n; bool on; } MW;   // LoK W
static struct {
    float safe[3][3]; int nsafe;   // LoK S.safe / S.nsafe: the last 3 ground spots, oldest first
    int edge_swing; bool edge_on;  // LoK S.edge_swing: the swing (A.swing) a ledge hold stopped
    float nudge[3]; bool nudge_on; // this update's position move (m), added to the velocity out
    unsigned holds, guards, walls; // (log)
    unsigned steep_ahead;          // updates whose ray ahead found steep rock / no floor (log)
} ME;
static bool mv_floor_ray(const float p[3], float *fy) {   // LoK walkoff_floor: a floor (not a wall) within reach, its y
    if (!MX.ray) return false;
    float a[3] = {p[0], p[1] + 0.3f, p[2]}, b[3] = {p[0], p[1] - MV_WO_FLOOR_M, p[2]}, h[3] = {0}, n[3] = {0};
    if (MX.ray(a, b, h, n) != 1 || n[1] < MV_RAY_WALL_NY) return false;
    *fy = h[1];
    return true;
}
static bool mv_enemy_near(const float p[3], float r, float out[3]) {   // LoK nearest_enemy: alive, within r, |dy| < 3
    SoraTotkEnemy e[4];
    int n = sora_totk_enemies(e, 4, r);
    for (int i = 0; i < n; i++)
        if (e[i].life != 0 && fabsf(e[i].pos[1] - p[1]) < 3) {
            if (out) memcpy(out, e[i].pos, sizeof e[i].pos);
            return true;
        }
    return false;
}
// LoK wall_tick: last update's commanded ground step (MW.cmd, cm) against what the body did (moved_cm)
static void mv_wall_tick(const float p[3], float moved_cm, bool grounded) {
    float c = hypotf(MW.cmd[0], MW.cmd[1]), cmd[2] = {MW.cmd[0], MW.cmd[1]};
    MW.cmd[0] = MW.cmd[1] = 0;   // (section 5 sets it again on a grounded step: no stale step after the air)
    if (MW.on && hypotf(p[0] - MW.pos[0], p[2] - MW.pos[2]) > MV_WALL_STAY) MW.on = false, LOG("[move] wall: left it");
    if (!grounded || c < 1.0f) { MW.n = 0; return; }   // (under 1 cm commanded: nothing to judge)
    float d[2] = {cmd[0] / c, cmd[1] / c}, e[3];
    bool enemy = false;   // (an enemy's body stops him too: that is not a wall)
    if (moved_cm < c * MV_WALL_RATIO && mv_enemy_near(p, 1.5f, e)) {
        float ex = e[0] - p[0], ez = e[2] - p[2], ed = hypotf(ex, ez);
        enemy = ed < 1e-3f || (ex * d[0] + ez * d[1]) / ed > 0.5f;
    }
    if (moved_cm < c * MV_WALL_RATIO && !enemy) {
        if (++MW.n >= MV_WALL_N) {
            if (!MW.on) ME.walls++, LOG("[move] wall at %.3f %.3f %.3f dir %.2f %.2f (moved %.1f of %.1f cm)%s", p[0], p[1], p[2], d[0], d[1], moved_cm, c,
                                     RO.on ? " in the roll" : A.special ? " in a swing" : "");
            MW.on = true, MW.dir[0] = d[0], MW.dir[1] = d[1], MW.pos[0] = p[0], MW.pos[1] = p[1], MW.pos[2] = p[2];
        }
    } else {
        MW.n = 0;
        if (MW.on && moved_cm >= c * 0.7f && d[0] * MW.dir[0] + d[1] * MW.dir[1] > 0.5f) MW.on = false, LOG("[move] wall: gone");
    }
}

#include "sora_totk_skydive.h"   // (s321 skydive: the user's hold-R1 dive, TOTK_SORA_SKYDIVE; 0 = F4's "Link's dive")
#include "sora_totk_kh2glide.h"  // (s321 kh2glide: LoK's KH2 glide on the servo, TOTK_SORA_KH2GLIDE; 0 = TotK's paraglider)

static bool move_drives(void) { return g_move_on && MV.drove; }
// (s321 rollfix) a ground special goes on while Link's verb is in the air: LoK's walk-off (or a landing) decides
static bool move_keeps_special(void) { return g_move_on && g_move_edge && MV.drove && MV.act == MV_IDLE; }
// (s320 move2) LoK step 2 (sw-a41 runtime/sora.c sora_mod_frame_body, mot_root): a special's root move over this
// update's clock advance (old, new] (sora_totk_movek.h mvk_root_at); LoK: S.special && S.mot->root (not in a Quick Run
// dash / at a ledge edge: neither exists in Tears). Tears' specials: the swing (A.special), the roll (RO.on), the guard
// (GU.on, LoK SP_GUARD). Called by sora_totk.c right after clock_tick, before this update's presses change the motion.
static bool mv_special(void) { return A.special || RO.on || GU.on; }
// (s321 l1, sora_totk_plimit.h: LoK pl_move in the special root block) a party Limit's script move + the stick's steer of the spin;
// face = MV.face. NULL = nothing (key off)
static void (*g_mv_special_move)(float move[2], float kh, const float dir[2], float mag, float *face);
static bool (*g_mv_push)(float move[2], float kh, float face);   // (s323 wall, sora_totk_repel.h: LoK R.push; NULL = nothing)
// (s325 sephtears, sora_totk_seph.h: KH2 Sephiroth's fire wall pull, LoK linkpos_move) cm per KH frame added to this update's move
// (world x, z); NULL = nothing (TOTK_SORA_SEPH 0)
static bool (*g_mv_add)(float add[2]);
static void move_root(float clock_old) {
    MV.root[0] = MV.root[1] = MV.root[2] = 0;
    g_mv_clock_old = clock_old;   // (s323 growth: Quick Run's hold at the roll's frame 10, LoK qr_tick's clock_old)
    if (!g_move_on || !MV.drove || !mv_special() || !S.mot || !S.mot->root || S.clock < clock_old) return;
    if (ME.edge_on && A.special && A.swing == ME.edge_swing) return;   // (s321 rollfix, LoK S.edge_swing: held at a ledge)
    float a[3], b[3];
    mvk_root_at(S.mot->root, S.mot->frames, clock_old, a), mvk_root_at(S.mot->root, S.mot->frames, S.clock, b);
    for (int c = 0; c < 3; c++) MV.root[c] = b[c] - a[c];
}
// the driver's facing while it drives (sora_totk.c reads Link's, then this): Sora is drawn with it
static void move_face(float *face) {
    if (g_move_on && MV.drove) *face = MV.face;
}
// the motion pick (sora_totk.c pick_motion): the phase + speed of Sora's own ACTION while driving
static void move_pick(int *ph, float *speed) {
    if (!g_move_on || !MV.drove) return;
    if (MV.act == MV_IDLE) *ph = MV.takeoff > 0 ? PH_JUMP : PH_GROUND, *speed = MV.takeoff > 0 ? 0 : MV.speed;
    else if (kh2g_act(MV.act)) *ph = PH_GLIDE, *speed = 0;   // (s321 kh2glide: KH2's hover / glide, kh2g_motion)
    else *ph = MV.fall_motion ? PH_FALL : PH_JUMP, *speed = 0;
}
// the block of Link's left stick + X while Sora drives (chained into the combo's block); the climb try gives them back
static uint64_t (*g_move_prev_extra)(void);
static uint64_t move_block_extra(void) {
    uint64_t m = g_move_prev_extra ? g_move_prev_extra() : 0;
    if (g_move_on && (MV.drove || g_mv_hurt_blk)) m |= PAD_LSTICK | PAD_X;   // (s324 fixups: + LoK's hurt hold, TOTK_SORA_HURT_HOLD)
    if (kh2g_on() && MV.drove && MV.act != MV_IDLE) m |= g_guard_btn;   // (s321 kh2glide: the held glide button is Sora's in the air, LoK)
    if (SKD.air) m &= ~KT_R;   // (s321 skydive: R1 in the air = TotK's dive button, not kbthrow's; key 0 = never)
    return m;
}

static void move_off(const char *why, double t) {
    if (MV.drove && MX.bridge) MX.set_vel(0, 0, 0), MX.set_yaw(NAN);   // (s321 review F6: no last yaw in Link's own state)
    if (MV.drove || (why && MV.off_why != why)) {
        if (g_move_log || MV.drove) LOG("[move] body back to TotK (%s) at world %.2f s", why ? why : "-", t);
        MV.off_why = why, MV.off_since = t;
    }
    kh2g_rest();   // (s321 kh2glide: no glide across it)
    MV.drive = MV.drove = false;
    bd_rest();   // (s321 outdodge: no dodge pending across it)
    MV.act = MV_IDLE, MV.takeoff = 0, MV.req_set = false, MV.air_frames = 0, MV.fall_motion = false;
    MV.vel[0] = MV.vel[1] = 0, MV.speed = 0, MV.push = 0;
    MW.on = false, MW.n = 0, ME.nsafe = 0, ME.edge_on = false, ME.nudge_on = false;   // (s321 rollfix)
}

static void move_rest(double t) {   // (no world: a load, the title)
    g_mv_hurt_blk = false;   // (s324 fixups)
    if (g_move_on && MV.drove) move_off("no world", t);
    SKD.dive = SKD.air = g_mimic_dive = false;   // (s321 skydive)
}

static void move_init(void) {
    mx_bind();
    mprobe_init();
    if (MPR.n && !MX.bridge) LOG("[move] probe: NO servo bridge in this exe");
    const char *e = sora_totk_cfg("TOTK_SORA_MOVE");
    g_move_on = e && *e ? *e == '1' : SORA_MOVE_DEFAULT;   // (user s321: "works" -> default ON)
    if ((e = sora_totk_cfg("TOTK_SORA_MOVE_LOG")) && *e) g_move_log = atoi(e);
    if ((e = sora_totk_cfg("TOTK_SORA_MOVE_EDGE")) && *e) g_move_edge = atoi(e) != 0;
    if ((e = sora_totk_cfg("TOTK_SORA_MOVE_EDGE_LOG")) && *e) g_edge_log = atoi(e);
    if ((e = sora_totk_cfg("TOTK_SORA_MOVE_RAYMAP")) && *e) g_raymap = atoi(e);
    if ((e = sora_totk_cfg("TOTK_SORA_MOVE_HOLDTEST")) && *e) g_holdtest = atoi(e);   // TEST AID: every swing holds its ledge
    if ((e = sora_totk_cfg("TOTK_SORA_HURT_HOLD")) && *e) g_mv_hurthold = atoi(e) != 0;
    if (!g_move_on) return;
    if (!MX.bridge) { LOG("[move] OFF: this exe has no Cct velocity servo (sora_totk_set_velocity / sora_totk_cct_mode)"); g_move_on = 0; return; }
    if (!g_combo_on) { LOG("[move] OFF: the combo is off (no pad tap)"); g_move_on = 0; return; }
    mv_params();
    const Mot *j = mot_of(MOT_JUMP);
    g_jump_trigger = j ? kt_frame_trigger(j->ft, j->nft, 0, 4) : 4;
    g_move_prev_extra = g_combo_block_extra, g_combo_block_extra = move_block_extra;
    MV.face = 0, MV.off_why = "start";
    LOG("[move] ON: LoK's KH2 movement through Link's Cct (jump trigger %.0f KH frames%s), log %d", g_jump_trigger, j ? "" : ", no A003: LoK's 4", g_move_log);
    if (g_move_edge && MX.slope && MX.rise) MX.rise(-1), MX.slope(MV_SLOPE_MAX);
    sky_init();   // (s321 skydive)
    kh2g_init();    // (s321 kh2glide)
    LOG("[move] edges (s321, LoK): %s; floor rays %s, ground slope max %s", g_move_edge ? "on (walk-off guard, ledge hold, wall, specials over an edge)" : "OFF (TOTK_SORA_MOVE_EDGE=0: s320's rules)",
        MX.ray ? "yes" : "NO (old exe: no walk-off guard / ledge hold)", g_move_edge && MX.slope ? "40 deg" : "none (the step's own share)");
    LOG("[move] hurt hold (s324, TOTK_SORA_HURT_HOLD=%d): %s", g_mv_hurthold, g_mv_hurthold
        ? "on (LoK: a reaction keeps Link's stick + X blocked and lets go of the velocity only; its free frames drive, stick / Jump end it)"
        : "OFF (s320: a reaction gives the stick + X back to TotK)");
}

// TEST AID (s321 rollfix): TOTK_SORA_MOVE_RAYMAP=<n>: once, 45 driving updates in, the floor around Link on a (2n+1)^2
// grid of 1 m (cm above / below his feet, ray from +4 m to -10 m; "--" = no floor) and 16 wall rays at 0.9 m (6 m).
static void mv_raymap(const float p[3]) {
    if (!MX.ray || g_raymap <= 0) return;
    int n = g_raymap > 12 ? 12 : g_raymap;
    LOG("[move] raymap around %.3f %.3f %.3f (rows z, columns x, 1 m; cm vs his feet; n.y < 0.7 marked *)", p[0], p[1], p[2]);
    for (int j = -n; j <= n; j++) {
        char row[512];
        int k = snprintf(row, sizeof row, "z %+3d:", j);
        for (int i = -n; i <= n && k < (int)sizeof row - 10; i++) {
            float a[3] = {p[0] + i, p[1] + 4, p[2] + j}, b[3] = {p[0] + i, p[1] - 10, p[2] + j}, h[3] = {0}, nn[3] = {0};
            int r = MX.ray(a, b, h, nn);
            k += r == 1 ? snprintf(row + k, sizeof row - k, " %5.0f%s", (h[1] - p[1]) * 100, nn[1] < 0.7f ? "*" : " ")
                        : snprintf(row + k, sizeof row - k, "    -- ");
        }
        LOG("[move] raymap %s", row);
    }
    for (int i = 0; i < 16; i++) {
        float ang = i * 2 * PI / 16, a[3] = {p[0], p[1] + 0.9f, p[2]}, b[3] = {a[0] + sinf(ang) * 6, a[1], a[2] + cosf(ang) * 6}, h[3] = {0}, nn[3] = {0};
        int r = MX.ray(a, b, h, nn);
        if (r == 1) LOG("[move] raymap wall ray %3.0f deg: hit at %.2f m, n %.2f %.2f %.2f", ang * 180 / PI, hypotf(h[0] - p[0], h[2] - p[2]), nn[0], nn[1], nn[2]);
        else LOG("[move] raymap wall ray %3.0f deg: %s", ang * 180 / PI, r < 0 ? "NO RAY" : "nothing within 6 m");
    }
}

// one update (after the free-play block, before pick_motion). p = Link's feet (m), kh = KH frames of world time, v =
// his verb, wf = the world flags, free = the free-play block ran (pad read this update)
static void move_tick(const float p[3], float kh, int v, unsigned wf, bool free, double t) {
    if (!g_move_on) {   // (TEST AID, TOTK_SORA_MOVE_LOG=1 with the key off: Link's own move, read only, for the MOVE=0 / 1 pair)
        static float lp[3];
        static double lt = -1;
        if (g_move_log && lt >= 0 && t > lt)
            LOG("[move] puppet t %.3f kh %.2f meas h %.3f y %.3f face %.1f pos %.3f %.3f %.3f verb %d free %d", t, kh,
                hypotf(p[0] - lp[0], p[2] - lp[2]) / (float)(t - lt), (p[1] - lp[1]) / (float)(t - lt), S.face * 180 / PI, p[0], p[1], p[2], v, free);
        memcpy(lp, p, sizeof lp), lt = t;
        return;
    }
    MV.drive = false;
    g_mv_hurt_blk = false;   // (s324 fixups: set again below while a reaction's non-free frames hold the pad, key 1 only)
    kh2g_nofall(MV.drove && kh2g_act(MV.act) && KH2G.h < NOFALL_H);   // (s321 kh2glide: the glide's touch-down, no fall damage as LoK)
    kh2g_gcl_tick(v, wf, t);   // (s324 polish F12: LoK glideclimb 2's X pulses / grab / paraglider close; key < 2 = nothing)
    int mode = MX.mode();
    bool dive = sky_tick(v, free, p, t);   // (s321 skydive: R1 held in the air; key 0 = never)
    // 0. who owns the body (LoK: the servo drives only LINK_GROUND / LINK_AIR; everything else is Link's)
    const char *why = NULL;
    // (s324 fixups, key 1) LoK SP_DAMAGE outside its free frames: Link's pad stays blocked, also while Link's own TotK hit
    // verb plays under Sora's reaction (LoK: BotW's hit reaction keeps his ground / air state bits = LINK_GROUND / LINK_AIR,
    // the block stays on; without this the update after his hit verb ends gave Cross to TotK = a jump, run hh1a)
    bool hu_hold = g_mv_hurthold && HU.on && !hurt_free(), hu_blk = false;
    if (!free || !g_pad_ok) why = !g_sora_shown ? "Sora not drawn" : (wf & 1) ? "event" : (wf & 2) ? "loading" : "no free play";
    else if (!swing_ok(v)) {
        why = verb_hurt(v) ? "Link hurt" : verb_busy(v) ? "Link busy" : "Link's own state";
        hu_blk = hu_hold && verb_hurt(v);
    }
    // (s321 review F2) ZL given to TotK (the user's hold-ZL shield rule, sora_totk_zlback.h) or a shield verb of Link's:
    // his shield strafe / back-step / surf are TotK's, so the stick + X go back with the body (LoK: Link's own states)
    else if (g_zlb.given || zlb_shield_verb(v)) why = "Link's shield";
    // (s321 review F4) 19 AirDive / 20 GuideDive: TotK's skydive (no such state in BotW / LoK) is Link's own: its speed
    // and its steering are TotK's, not KH2's fall capped at FallMax. (s321 skydive, the user's rule, TOTK_SORA_SKYDIVE=1:
    // the servo drives through them; only R1 held hands the body to TotK's dive, sora_totk_skydive.h)
    else if ((v == 19 || v == 20) && !g_skydive) why = "Link's dive";
    else if (dive) why = g_sky_why;
    else if (mode >= 2) why = "Cct mode other";
    else if (HU.on && !(g_mv_hurthold && hurt_free())) {   // (s324 fixups, key 1: the free frames drive, LoK is_free)
        why = "hurt reaction";
        hu_blk = hu_hold;   // (LoK: drive_off + linkpos_block_link_input stays on + "press = 0": the stick + X stay Sora's)
    }
    // (s320 move2, LoK session 31 glide: "the servo lets go (BotW's own fall), Link gets the pad" while the try's tap
    // waits for the paraglider; TotK opened it = his glide verb, his own state; it opened nothing = the fall goes on here)
    else if (g_glide2_on > 0 && GL2.tried && !GL2.told) why = "glide try";
    else if (t < MV.climb_until) why = "climb try";
    else if (kh <= 0) {
        // (s321 review F8) one hitch update (sora_totk.c: dt > 0.25 s = no KH time) keeps the body and its state: the
        // exe holds the last request MOVE_HOLD_UPDATES (2) updates; a longer gap hands it back
        if (MV.drove && ++MV.gap <= 1) {
            memcpy(MV.last_p, (float[2]){p[0], p[2]}, sizeof MV.last_p);
            return;
        }
        why = "no time";
    }
    MV.gap = 0;
    if (hu_blk) {   // (s324 fixups) the reaction's hold: TotK gets no stick + X (sora_totk_combo.h combo_block, next update)
        g_mv_hurt_blk = true, g_mv_hurt_blk_n++;
        if (g_pad.pressed & PAD_X) {
            g_mv_hurt_eaten++;
            if (g_hurtlog) LOG("[move] hurt hold: Cross in reaction motion %d (clock %.1f) kept from TotK (LoK press = 0), verb %d %s, Cct mode %d, world %.2f s",
                               S.motion, S.clock, v, why, mode, t);
        }
    }
    if (why) {
        if (MV.drove || MV.off_why != why) move_off(why, t);
        memcpy(MV.last_p, (float[2]){p[0], p[2]}, sizeof MV.last_p);
        return;
    }
    if (!MV.drove) {   // (taking the body: from where he stands, facing where he faces)
        MV.face = S.face, MV.act = MV_IDLE, MV.takeoff = 0, MV.req_set = false, MV.ground_z = p[1] * 100;
        MV.vel[0] = MV.vel[1] = 0, MV.air_frames = 0, MV.fall_motion = false;
        if (mode == 1 || verb_phase(v) == PH_FALL || verb_phase(v) == PH_JUMP) {   // (taken in the air: a fall from here)
            mv_fall_start(0, p[1] * 100);
            // (s321 review F8) with the body's own horizontal speed (a failed glide try, a hand-back mid-jump: TotK's
            // fall kept it), at most WALKOFF_MAX as LoK's walk-off carry; not from rest
            float bv[3];
            if (MX.get_vel(bv) == 1) {
                float cx = bv[0] * 100 / MVK_FPS, cz = bv[2] * 100 / MVK_FPS, cv = hypotf(cx, cz);
                if (cv > MVP.walkoff_max) cx *= MVP.walkoff_max / cv, cz *= MVP.walkoff_max / cv;
                MV.vel[0] = cx, MV.vel[1] = cz;
            }
            sky_take(v, p[1] * 100, t);   // (s321 skydive: out of a dive = KH2's fall at FallMax at once; else nothing)
        }
        LOG("[move] Sora drives (%s) at %.3f %.3f %.3f world %.2f s, face %.1f, Cct mode %d, verb %d", MV.off_why ? MV.off_why : "-",
            p[0], p[1], p[2], t, MV.face * 180 / PI, mode, v);
        MV.off_why = NULL;
    } else MV.face = S.face;   // (the target's turn this update, sora_totk_target.h tgt_post, is kept)
    {
        static unsigned driven;
        if (++driven == 45) mv_raymap(p), sky_scan(p);   // (TEST AIDs, off by default)
        if (g_move_edge && driven % 300 == 0)
            LOG("[move] edges: walls %u, walk-offs held %u, ledge holds %u, steep ahead %u updates (of %u driven)", ME.walls, ME.guards, ME.holds, ME.steep_ahead, driven);
        if (g_mv_hurthold && driven % 300 == 0)   // (s324 fixups)
            LOG("[move] hurt hold: %u updates held, %u Cross presses kept from TotK, %u blend_to_idle ends", g_mv_hurt_blk_n, g_mv_hurt_eaten, g_mv_hurt_blends);
    }
    const MvBody *B = mv_body();
    float z_up = p[1] * 100, ratio = kh / MVP.phys_step;

    float shove = hypotf(p[0] - MV.last_p[0], p[2] - MV.last_p[1]) * 100;   // (LoK: the body's own horizontal move this update, cm)
    // the stick (LoK: kh_axis, the round dead zone, two speeds, camera relative)
    double eye[3], tg[3];
    float fov, cf[2] = {sinf(MV.face), cosf(MV.face)}, dir[2], speed;   // (no camera: the stick's up = his facing)
    if (sora_totk_camera(eye, tg, &fov)) {
        float h = (float)atan2(tg[0] - eye[0], tg[2] - eye[2]);
        cf[0] = sinf(h), cf[1] = cosf(h);
    }
    {   // (s322 lokgaps) LoK sora.c step 1: "if (sm_fps_view(cf)) have_cam = true": FPS Mode walks relative to the first-person view
        static bool was;
        bool fv = g_mv_view && g_mv_view(cf);
        if (fv != was) was = fv, LOG("[move] the stick's camera: %s", fv ? "FPS Mode's first-person view (LoK sm_fps_view)" : "TotK's camera");
    }
    float mag = mvk_stick(g_pad.lx, g_pad.ly, MVP.stick_dz, MVP.run_stick, B->walk, B->run, cf[0], cf[1], dir, &speed);
    float sspeed = speed;   // (the stick's own, before a swing / guard holds him)
    // (s324 fixups, key 1) LoK blend_to_idle (sora.c :9271): in a reaction's free frames the stick or Jump ends it, locomotion
    // takes over (the roll ends it in sora_totk_moves.h, a swing in sora_totk_hurt.h); key 0 = hurt_tick's "Link moves" rule only
    if (g_mv_hurthold && HU.on && hurt_free() && (sspeed > 0 || (g_pad_ok && (g_pad.pressed & PAD_X)))) {
        g_mv_hurt_blends++;
        hurt_finish(sspeed > 0 ? "free frames + the stick (LoK blend_to_idle)" : "free frames + Jump (LoK blend_to_idle)");
    }
    // (KH2: no move in a swing / the guard; Tears' g_atk_lock blocks the stick too. s320 move2: the roll and the guard
    // own him until their free frames, LoK "S.special && is_free && speed > 0 -> locomotion takes over": then the stick
    // moves him and moves_tick / guard_tick end them on his speed)
    if (A.special || roll_owns() || guard_owns()) speed = 0;
    bool skating = g_mv_skate_ride && g_mv_skate_ride(dir, sspeed, kh, p, kh2g_act(MV.act), &MV.face);   // (s337 tskate: LoK skt_ride)
    if (skating) speed = 0;
    if (RO.on && g_roll_n != MV.roll_seen) {   // (LoK: "the roll goes where the stick points", at the press)
        MV.roll_seen = g_roll_n, MV.roll_cm = 0;
        if (sspeed > 0) MV.face = atan2f(dir[0], dir[1]);
    }

    // climb try (LoK session 28): a stopped push on the ground gives Link the pad, TotK climbs what he walks into
    {
        float mv = hypotf(p[0] - MV.last_p[0], p[2] - MV.last_p[1]), want = speed * kh * 0.01f;
        bool stopped = MV.act == MV_IDLE && mode == 0 && MV.takeoff <= 0 && !A.special && !MV.air_frames && speed > 0 && mv < want / 3 &&
                       !(g_move_edge && mv_special()) &&   // (s321 rollfix: LoK !S.special, the roll and the guard too)
                       !(g_mv_skating && g_mv_skating());   // (s337 tskate: LoK !SKT.riding: the board's slow start is no push into a wall)
        MV.push = stopped ? MV.push + (int)(kh * 1.0f + 0.5f) : 0;   // (presents at 60 a second = KH frames)
        if (MV.push >= MV_CLIMB_PUSH && t >= MV.cool_until) {
            MV.climb_until = t + MV_CLIMB_TRY / 60.0, MV.cool_until = t + (MV_CLIMB_TRY + MV_CLIMB_COOL) / 60.0, MV.push = 0, MV.tries++;
            LOG("[move] climb try at %.3f %.3f %.3f (moved %.3f of %.3f m): Link gets the pad", p[0], p[1], p[2], mv, want);
        }
        kh2g_climb(p, mv, kh, t);   // (s321 kh2glide: LoK gclimb, a glide into a wall = the climb try)
        MV.last_p[0] = p[0], MV.last_p[1] = p[2];
    }

    // 1. last step's collision results (KH2 resolves them inside its physics, we an update later)
    if (MV.act == MV_JUMP && MV.req_set) {
        float got = z_up - MV.prev_z;
        MV.ceiling = mvk_ceiling(MV.req, got, MVP.ceil_stop);
        bool stopped = mvk_landed(MV.req, got);
        bool grounded = mode == 0 && MV.air > MV.apex && MV.req < 0;   // (TotK's step itself went back to the ground mode)
        if (stopped || grounded) {
            MV.lands++;
            LOG("[move] land at %.3f %.3f %.3f after %.1f KH frames, peak +%.1f cm (%s: got %.1f of %.1f cm), Cct mode %d", p[0], p[1], p[2],
                MV.air, MV.peak - MV.base0, stopped ? "stopped" : "Cct ground", got, MV.req, mode);
            MV.act = MV_IDLE, MV.req_set = false, MV.ground_z = z_up, MV.ground_move = 0, MV.fall_motion = false;
            if (g_mv_land_hook) g_mv_land_hook(p);   // (s322 aircombo: LoK re:0x3B9090 -> Land cuts the air swing)
        }
    }
    kh2g_land_check(p, z_up, t);   // (s321 kh2glide: LoK section 1, the glide's stopped sink = landed)
    ME.nudge_on = false;
    if (g_move_edge) mv_wall_tick(p, shove, MV.act == MV_IDLE && mode == 0 && MV.takeoff <= 0 && !MV.air_frames);   // (LoK order: before the ground_move max)
    if (shove < MV.ground_move) shove = MV.ground_move;
    bool dropping = MV.act == MV_IDLE && MV.takeoff <= 0 && mvk_dropping(MV.ground_z, z_up, shove);
    // (s321 rollfix) LoK: a finisher's range 29 frames keep their floor (re:0x3B9090 skips the walk-off): the ledge hold
    // (TEST AID TOTK_SORA_MOVE_HOLDTEST=1, never for players: every ground swing counts as a finisher's range 29 here,
    // so the hold can be checked without a hit landing; the finishers need a hit to be reached)
    bool hold = g_move_edge && MX.ray && A.special && S.mot && ((mot_bits(S.mot, S.clock) & RB_NO_FALL_OFF) || (g_holdtest && !A.air));
    float fy;
    if (hold && dropping && mv_floor_ray(p, &fy)) {   // (LoK ledgeslope: a slope, not an edge: the walk-off guard takes it)
        static int logged = -1;
        if (logged != A.swing) logged = A.swing, LOG("[move] ledge hold skipped (A%d clock %.1f): floor %.1f cm under the feet, a slope", atk_name(S.motion), S.clock, (p[1] - fy) * 100);
        hold = false;
    }
    if (dropping && hold && ME.nsafe) {   // (LoK: put back where he last stood, the swing's root move stops)
        const float *q = ME.safe[0];
        for (int c = 0; c < 3; c++) ME.nudge[c] = q[c] - p[c];
        ME.nudge_on = true, ME.edge_swing = A.swing, ME.edge_on = true, MV.air_frames = 0, ME.nsafe = 0, ME.holds++;
        MV.root[0] = MV.root[1] = MV.root[2] = 0;
        MV.last_p[0] = q[0], MV.last_p[1] = q[2];
        LOG("[move] ledge hold (A%d clock %.1f): back %.3f m to %.3f %.3f %.3f", atk_name(S.motion), S.clock, hypotf(q[0] - p[0], q[2] - p[2]), q[0], q[1], q[2]);
        z_up = q[1] * 100;   // (this update's ground height: where he is put back)
    } else if (dropping) {
        float e[3];
        bool guard = g_move_edge && MX.ray && (A.special || mv_enemy_near(p, MV_ENEMY_R, e));   // (LoK g_wo_guard 1)
        if (guard && mv_floor_ray(p, &fy)) {   // (LoK s60b: a floor within 50 cm: no walk-off, he stays on the ground)
            static double logged = -9;
            float below = (p[1] - fy) * 100;
            ME.guards++;
            if (t - logged > 0.5 || g_edge_log)
                LOG("[move] walk-off held (%s): floor ray %.1f cm under the feet at %.3f %.3f %.3f%s", A.special ? "swing" : "enemy near", below, p[0], p[1], p[2], below > 2 ? " (snap)" : "");
            logged = t;
            MV.air_frames = 0;
            if (below > 2) {   // (LoK s65 #7: put down on it by at most FallMax a KH frame)
                float dy = (fy + 0.01f - p[1]) * 100, cap = MVP.fall_max * kh;
                if (dy < -cap) dy = -cap;
                ME.nudge[0] = ME.nudge[2] = 0, ME.nudge[1] = dy * 0.01f, ME.nudge_on = true;
                z_up += dy;
            }
        } else if (++MV.air_frames >= 2) {   // walk-off: the last move carries on (at most WALKOFF_MAX), Fall from here
            float vv = sqrtf(MV.vel[0] * MV.vel[0] + MV.vel[1] * MV.vel[1]);
            if (vv > MVP.walkoff_max) MV.vel[0] *= MVP.walkoff_max / vv, MV.vel[1] *= MVP.walkoff_max / vv;
            mv_fall_start(0, z_up);
            MV.fall_motion = true, MV.walkoffs++;
            LOG("[move] walk-off (dropping %.1f cm, Cct mode %d) at %.3f %.3f %.3f%s", MV.ground_z - z_up, mode, p[0], p[1], p[2],
                g_move_edge && (RO.on || A.special || GU.on) ? (RO.on ? ": the roll ends" : A.special ? ": the swing ends" : ": the guard ends") : "");
            if (g_move_edge) {   // (LoK: S.special = SP_NONE, the Fall)
                if (RO.on) roll_end("walk-off", false);
                if (A.special) attack_end("walk-off", PH_FALL);
                if (GU.on) guard_end("walk-off", false);
            }
        }
    } else MV.air_frames = 0;

    // 2. the take-off: A003's frame trigger starts the arc (the motion clock is sora_totk.c's)
    if (MV.takeoff > 0 && (MV.takeoff -= kh) <= 0) mv_enter_jump(z_up, true);
    if (MV.jump_held && !(g_pad.held & PAD_X)) MV.jump_held = false, MV.jump_released = true;

    // 3. presses (KH2's order: jump first)
    if ((g_pad.pressed & PAD_X) && MV.act == MV_IDLE && MV.takeoff <= 0 && !MV.air_frames && !A.special && !GU.on && !roll_owns()) {
        float sk_h = skating && g_mv_skate_jump ? g_mv_skate_jump() : -1;   // (s337 tskate: the ollie's own height, LoK)
        mv_arc(sk_h >= 0 ? sk_h : g_mv_jump_h ? g_mv_jump_h(B->jump_h) : B->jump_h);   // (s323 growth: LoK F_JUMP_H's High Jump; NULL = the body's)
        MV.hvel[0] = dir[0] * speed, MV.hvel[1] = dir[1] * speed;
        MV.takeoff = g_jump_trigger;
        if (g_mv_jump_press && !skating) g_mv_jump_press(&MV.takeoff);   // (s323 growth: LoK hjanim, motion 201's own lift-off frame; s337: not on an ollie, LoK !SKT.riding)
        MV.jump_held = true, MV.jump_released = false, MV.fall_motion = false, MV.jumps++;
        LOG("[move] jump at %.3f %.3f %.3f (speed %.0f cm/f, height %.0f cm, apex %.1f KH frames)", p[0], p[1], p[2], speed, MV.jh, MV.apex);
    }
    bd_move_tick(dir, sspeed, z_up, p, kh);   // (s321 outdodge: Jump again in the air = KH2's Aerial Dodge, TOTK_SORA_BDODGE; off = nothing)
    kh2g_press(p, z_up, sspeed, t);             // (s321 kh2glide: the glide button armed in the jump ACTION, the start past the apex)
    if (g_mv_qr_press) g_mv_qr_press(dir, sspeed, ratio, p);   // (s323 growth: LoK qr_tick after the roll press, TOTK_SORA_QRUN)

    // 4. the ACTION tick
    if (MV.act == MV_JUMP) {
        if (mvk_short_hop(MV.jump_released, MV.air, MV.apex, MVP.hop_min, MVP.apex_early)) {   // the short hop
            float hop_air = MV.air < MVP.hop_min + 2 ? MVP.hop_min + 2 : MV.air, hop_z = mv_arc_at(hop_air);
            LOG("[move] short hop at air %.1f from +%.1f cm (body +%.1f)", MV.air, hop_z - MV.base, z_up - MV.base);
            mv_fall_start(MVP.g * 0.5f * 5.0f * 5.0f, hop_z);
            MV.fall_motion = true, MV.hops++;
        } else if (MV.apex <= MV.air + MVP.apex_early) MV.jump_held = MV.jump_released = false;
        if (MV.ceiling && MVP.hop_min < MV.air && MV.air < MV.apex) {
            if (g_mv_ac && (A.special == SP_ATTACK || A.special == SP_MAGIC)) {   // (s322 aircombo, LoK airceil 1: "ceiling stop ... skipped", logged once per swing)
                static int said = -1;
                if (said != A.swing) said = A.swing, LOG("[move] ceiling stop in an air %s (A%d clock %.1f, air %.1f of apex %.1f): skipped (LoK airceil)",
                                                         A.special == SP_ATTACK ? "swing" : "cast", atk_name(S.motion), S.clock, MV.air, MV.apex);
                MV.ceil_skips++;
            } else {
                LOG("[move] ceiling stop at air %.1f of apex %.1f", MV.air, MV.apex);
                mv_fall_start(0, z_up), MV.fall_motion = true, MV.ceils++;
            }
        }
        if (MV.air >= MV.apex - MVP.apex_early) MV.fall_motion = true;   // (Fall APEX_EARLY KH frames before the apex)
    }
    if (kh2g_on()) kh2g_tick4(p, z_up, sspeed, dir, t, kh);   // (s321 kh2glide: LoK section 4, stamina + hover / glide / banks + the end)
    // the facing: TurnSpeed toward the stick (LoK step 4: prty TurnSpeed per KH frame; the glide's GlideTurnSpeed, re:0x423B90)
    if (sspeed > 0 && !A.special && !roll_owns() && !skating) MV.face = mvk_turn(MV.face, dir[0], dir[1], kh2g_act(MV.act) ? kh2g_row()->turn : B->turn, kh);
    if (g_mv_ac) {   // (s322 aircombo) LoK step 2 / 4: the wish at a free update; a swing with no target turn steps to it
        if (g_mv_free_pre || !A.special) MV.wish = sspeed > 0 ? atan2f(dir[0], dir[1]) : MV.face;
        if (g_tgt_window) MV.wish = MV.face;   // (LoK: turn_to_lock owned the facing this update: wish = face)
        if (g_mv_ac == 1 && !g_tgt_on && A.special == SP_ATTACK && speed <= 0) {   // (with the targets on: sora_totk_target.h tgt_post)
            float st = B->turn * kh, d = mvk_wrap(MV.wish - MV.face);
            MV.face = mvk_wrap(MV.face + (d > st ? st : d < -st ? -st : d));
        }
    }

    // 5. the ACTION physics: horizontal move (cm) and rise
    float move[2], dz = 0;
    if (MV.act == MV_IDLE) {
        float sp = MV.takeoff > 0 ? 0 : speed;   // (A003 frames before the trigger: no move)
        mvk_ground(MV.vel, dir, sp, MV.takeoff <= 0 && !A.special ? B->accel : 0, B->brake, kh);   // (instant; Wisdom / Final: momentum)
        move[0] = MV.vel[0] * kh, move[1] = MV.vel[1] * kh;
        MV.speed = sqrtf(MV.vel[0] * MV.vel[0] + MV.vel[1] * MV.vel[1]);
        MV.root_cm = 0;
        if (mv_special()) {   // (s320 move2, LoK: the root move, entity frame (+z forward, +x left) -> world by the facing)
            mvk_root_world(MV.root, MV.face, move);
            if (g_mv_special_move) g_mv_special_move(move, kh, dir, mag, &MV.face);   // (s321 l1: LoK pl_move)
            MV.vel[0] = move[0] / kh, MV.vel[1] = move[1] / kh;   // (a walk-off mid-roll carries this)
            MV.root_cm = sqrtf(MV.root[0] * MV.root[0] + MV.root[2] * MV.root[2]);
            if (RO.on) MV.roll_cm += MV.root_cm;
        }
        if (g_mv_qr_move) g_mv_qr_move(move, kh, ratio);   // (s323 growth: LoK qr_move, the dash's braked velocity; it sets MV.vel)
        if (g_mv_push && kh > 0 && g_mv_push(move, kh, MV.face)) MV.vel[0] = move[0] / kh, MV.vel[1] = move[1] / kh;   // (s323 wall: LoK the repel push)
        MV.req_set = false, MV.ng = false;
        MV.ground_z = z_up, MV.ground_move = sqrtf(move[0] * move[0] + move[1] * move[1]);
        MW.cmd[0] = move[0], MW.cmd[1] = move[1];   // (s321 rollfix: mv_wall_tick judges it against the body's move next update)
        if (g_move_edge && !dropping && !MV.air_frames) {   // (LoK: where a ledge hold puts him back)
            if (ME.nsafe == 3) memmove(ME.safe[0], ME.safe[1], sizeof ME.safe[0] * 2), ME.nsafe = 2;
            memcpy(ME.safe[ME.nsafe++], p, sizeof ME.safe[0]);
        }
    } else if (kh2g_act(MV.act)) {
        kh2g_physics(p, z_up, ratio, kh, move, &dz, t);   // (s321 kh2glide: LoK section 5, the glide's move and sink)
    } else {
        // (s322 aircombo) LoK s68 range 3 state_no_gravity (the air casts: Fire A371 16-74, Blizzard A370 16-66, Thunder
        // A372 16-58): the arc restarts at this height with no rise and its clock waits, so he hangs; the drift brakes, the
        // stick is ignored. After it the h 0 arc = a fall from there. (None on A330-A333: S32 K 1.4)
        bool ng = g_mv_ac && A.special && S.mot && (mot_bits(S.mot, S.clock) & RB_NO_GRAVITY);
        if (ng && !MV.ng) mv_fall_start(0, z_up), LOG("[move] no gravity from clock %.1f (motion %d)", S.clock, S.motion);
        MV.ng = ng;
        if (!ng) MV.air += kh;
        mvk_air(MV.vel, dir, ng ? 0 : speed, MVP.air_keep, MVP.air_brake, ratio);
        if (g_move_edge && MW.on && hypotf(p[0] - MW.pos[0], p[2] - MW.pos[2]) <= MV_WALL_STAY) {   // (LoK s50: the push into the wall dropped)
            float into = MV.vel[0] * MW.dir[0] + MV.vel[1] * MW.dir[1];
            if (into > 0) MV.vel[0] -= into * MW.dir[0], MV.vel[1] -= into * MW.dir[1];
        }
        move[0] = MV.vel[0] * kh, move[1] = MV.vel[1] * kh;
        dz = mv_arc_at(MV.air) - z_up;
        float fall_cap = sky_fall_cap(kh, t);   // (s321 diveease: FallMax, or the ease out of a dive; EASE 0 = FallMax)
        if (dz < -kh * fall_cap) dz = -kh * fall_cap;
        MV.req = dz, MV.req_set = true, MV.prev_z = z_up;
        if (z_up > MV.peak) MV.peak = z_up;
        MV.speed = 0;
    }
    // (s337 tskate) LoK skt_move: the board's velocity (ground + air) / the get-off slide (ground, no swing) in place of the move
    if (g_mv_skate_move && !kh2g_act(MV.act) && g_mv_skate_move(move, kh, MV.act == MV_IDLE && !mv_special())) {
        MV.vel[0] = move[0] / kh, MV.vel[1] = move[1] / kh;   // (LoK S.vel)
        if (MV.act == MV_IDLE) MV.ground_move = sqrtf(move[0] * move[0] + move[1] * move[1]), MW.cmd[0] = move[0], MW.cmd[1] = move[1];   // (LoK S.ground_move, W.cmd)
    }

    // 6. out: cm per KH frame -> m/s (1 TotK unit = 1 m)
    float vx = mvk_ms(move[0], kh), vz = mvk_ms(move[1], kh), vy = mvk_ms(dz, kh);
    bool vy_on = MV.act != MV_IDLE;   // (the arc, s321 kh2glide: and the glide's sink)
    if (ME.nudge_on && kh > 0) {   // (s321 rollfix: the ledge hold / the put-down, as this update's velocity)
        float dt = kh / MVK_FPS;
        vx += ME.nudge[0] / dt, vz += ME.nudge[2] / dt, vy = (vy_on ? vy : 0) + ME.nudge[1] / dt, vy_on = true;
    }
    if (g_move_edge && MX.ray && MX.slope && MX.rise) {
        // (s321 rollfix) LoK slope_follow's ray (sw-a41 :6157): ahead 0.3 m along the move, +-0.8 m. A walkable floor
        // there (n.y >= cos 40 deg): a face steeper than that under the feet is the edge of a step or of that slope:
        // it may lift him by slope_follow's rise (the level speed up the floor's plane) or up onto the floor ahead
        // by the time he gets there (LoK: steps stay the game's step-up), never more (the exe's ground step x2 sent
        // the roll 5 m up a rock lip, s321 m2b / m2c). No walkable floor ahead: the slope max stops the push there.
        float sp = hypotf(vx, vz), cap = -1;
        if (sp >= 0.05f) {
            float ax = p[0] + vx / sp * 0.3f, az = p[2] + vz / sp * 0.3f, a[3] = {ax, p[1] + 0.8f, az}, b[3] = {ax, p[1] - 0.8f, az},
                  h[3] = {0}, n[3] = {0};
            int r = MX.ray(a, b, h, n);
            if (r == 1 && n[1] >= cosf(MV_SLOPE_MAX / 57.29578f)) {
                float slope = -(n[0] * vx + n[2] * vz) / n[1], step = (h[1] - p[1]) * sp / 0.3f;
                cap = slope > step ? slope : step;
                if (cap < 0) cap = 0;
            } else ME.steep_ahead++;
            if (g_edge_log >= 2)
                LOG("[move] ray ahead t %.3f: %s %.1f cm vs feet, n %.2f %.2f %.2f -> rise cap %.2f m/s", t, r == 1 ? "hit" : "none", (h[1] - p[1]) * 100, n[0], n[1], n[2], cap);
        }
        MX.rise(cap);
    }
    float mv_add[2];
    if (g_mv_add && kh > 0 && g_mv_add(mv_add)) vx += mvk_ms(mv_add[0] * kh, kh), vz += mvk_ms(mv_add[1] * kh, kh);   // (s325 sephtears)
    MX.set_vel(1, vx, vz);
    MX.set_vel_y(vy_on, vy);
    MX.set_yaw(MV.face);
    MV.drive = MV.drove = true;
    if (g_move_log) {
        static float lp[3];
        static double lt = -1;
        float mh = lt >= 0 && t > lt ? hypotf(p[0] - lp[0], p[2] - lp[2]) / (float)(t - lt) : 0, my = lt >= 0 && t > lt ? (p[1] - lp[1]) / (float)(t - lt) : 0;
        float ly = 0;
        sora_totk_link_face(&ly);
        LOG("[move] u t %.3f kh %.2f act %d to %.1f air %.1f/%.1f stick %.2f (raw %d %d) ask v %.3f %.3f %.3f (h %.3f) meas h %.3f y %.3f face %.1f stick dir %.1f link %.1f z %.1f base %.1f req %.2f mode %d verb %d root %.1f%s%s%s",
            t, kh, MV.act, MV.takeoff, MV.air, MV.apex, mag, g_pad.lx, g_pad.ly, vx, vy_on ? vy : 0, vz, hypotf(vx, vz), mh, my, MV.face * 180 / PI,
            sspeed > 0 ? atan2f(dir[0], dir[1]) * 180 / PI : 0, ly * 180 / PI, z_up, MV.base, MV.req, mode, v, MV.root_cm, RO.on ? " roll" : A.special ? " swing" : GU.on ? " guard" : "", MW.on ? " wall" : "", ME.nudge_on ? " nudge" : "");
        memcpy(lp, p, sizeof lp), lt = t;
    }
    S.face = MV.face;
}
