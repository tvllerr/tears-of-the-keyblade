// Sora in TotK (Tears of the Keyblade), milestone 1: KH2's targets for the puppet driver. Included by sora_totk.c after
// sora_totk_combo.h + sora_totk_hits.h. Ported from Sora in BotW's runtime/sora.c (sw-a41 @ 1b1683e6, same names where
// the function is the same): targets_build (:2869), target_auto (:2935, re:0x3BE4B0), target_surface (:2950,
// re:0x3BDD90), target_lock (:2999, re:0x3BEA30), lock_tick (:3027, re:0x3DD280 + re:0x3DCD70), target_switch (:3056,
// re:0x3BD460), ptya_in_range / ptya_mark_target / ptya_select_t (:3154-3203, re:0x4029F0 / 0x4027F0 / 0x4028D0),
// turn_to_lock (:3260, re:0x3D4B10 -> re:0x3B9F70) and turn_to_lock_once (:3281, frame trigger 21, re:0x40DD70).
// KH2 numbers: the ptya table + turn_to_lock windows are sora_params.h's (sorabake from KH2's 00battle / P_EX100.mset);
// the constants below are sora.c's, each with its KH2 source (03system.bin offset or KH2 FM exe re: address).
//
// What it does (TOTK_SORA_TARGET=1; 0 / unset = no target code runs: exactly the driver before it):
//   - every update: the enemy list (sora_totk_enemies, 20 m) as KH2 targets, and KH2's AUTO target (the lowest
//     (distance + |dy| x 0.4) x angle-weight within 300 cm of the surface, 435 cm above .. 50 cm below)
//   - a swing's press picks its entry the KH2 way (ptya_select_t): Type 2 per enemy (A301 / A303 when the enemy is
//     within 180 cm and off to the side, A333 in the air), Type 1 for the block's target (A302 at 180-300 cm ahead),
//     Type 3 always; so the finisher is A303 or A304 by where the enemy stands
//   - the swing turns Sora's DRAWN facing to the target: frame trigger 21 at frame 0 (A332: a snap) and the
//     turn_to_lock windows of the playing slot (A300 frames 0-12 at 15 deg x 2 per KH frame ...), KH2's rate. The facing
//     is the puppet's own while it differs from Link's (Link's yaw is NOT written: its write is not found);
//     after the swing it holds until Link turns or moves, then turns back to Link's at KH2's TurnSpeed (GUESS: KH2 has no
//     second facing; the hit sweep uses the turned facing, so the blade hits where Sora looks)
//   - TOTK_SORA_LOCK=1: KH2's lock-on (R1 in KH2 = ZL here, the Legend of Kairi controls) + right-stick flick switch.
//     ZL is never blocked: TotK's own lock camera keeps working (no camera write). With the exe's
//     sora_totk_lock_target (TotK's own lock read, s320), Sora's lock FOLLOWS TotK's: locked while TotK's camera is in its
//     lock-on, on the actor TotK's lock-on marker names (TotK's Targeting option decides how ZL behaves: Hold = while
//     held, Switch = a toggle like KH2's R1). A flick moves Sora's lock to the next target KH2's way (TotK's camera stays
//     on its own). Without that export (an older exe) or TOTK_SORA_LOCK_TOTK=0: Sora's own KH2 toggle on the ZL press.
//     While Sora is locked the right stick is Sora's (blocked from TotK's camera) so a flick does not swing the camera.
//   - (s320 lockon) TOTK_SORA_LOCK_TOTK=0: Legend of Kairi's lock-on, as sora.c does it in BotW (user s320: "can we also
//     do lock on the same way legend of kairi does"): ZL is Sora's (blocked from TotK every update while the target code
//     runs, sora.c:2475 `*b &= ~BTN_LOCK`; TotK's pause / Purah Pad stop the player update, so the block lapses there and
//     ZL is TotK's again, as LoK's menupass), so TotK's Z-target camera and marker never come; ZL toggles Sora's own KH2
//     lock (lock_on / lock_off sounds); the KH2 lock-on camera (sora.c lockcam_tick) turns TotK's camera through the
//     right stick x it reads (sora_totk_cam_stick, the exe's pad read, as LoK's pad_tap g_cam_rx: no camera write); the
//     right stick x is Sora's while locked (a flick switches); KH2's yellow AUTO mark / blue-white LOCK icon and the
//     locked enemy's KH2 gauge are drawn by the exe's HUD (sora_hud_target / sora_hud_enemy, hud/lock.bin).
//
// Not here (later items): the lunge / jump-start toward the target (attack_start_t: needs the movement servo), the
// ground entries that jump (ptya id 0: A331 from the ground; dropped from the pick until the servo exists), the KH2
// lock-on camera with TOTK_SORA_LOCK_TOTK=1 (the camera stays TotK's, user s320), the enemy-held-in-the-air reach
// (sora_airhold), the wall entry; LoK's lockbotw (BotW's per-enemy AttClient reach) and lockpt (BotW's attention point
// for the icon): no TotK data for them yet, KH2's 1200 / 1500 cm and LoK's lockpt-0 place (the origin + 1 m) instead.
// (s322 aircombo, TOTK_SORA_AIRCOMBO with the servo: the jump start, the ground entries that jump, the air reach, bigair,
// the body's JumpHeight and LoK's swing turn are LoK's now: sora_totk_aircombo.h + the g_tgt_* hooks below)
//
// Env (read once): TOTK_SORA_TARGET=1, TOTK_SORA_LOCK=1, TOTK_SORA_LOCK_TOTK=0|1 (default 0 since s320 lockon = LoK's; 1 = follow TotK's ZL lock, the s320 target route), TOTK_SORA_TGTLOG=0 (no
// per-event "target" lines), TOTK_SORA_FLICK=0 (KH2's R2 rule: ZR held + flick switches; ZR then blocked while locked).
// (s320 lockon, LoK's live keys with LoK's shipped defaults; only with TOTK_SORA_LOCK_TOTK=0) TOTK_SORA_LOCKCAM=0|1 (1),
// TOTK_SORA_CAMGAIN=<x10> (25: full stick at 1/2.5 rad of yaw error), TOTK_SORA_CAMLEAD=<BotW presents> (4),
// TOTK_SORA_FOLLOW=0|1 (1), TOTK_SORA_FGAIN=<x10> (10), TOTK_SORA_ICONR=<cm> (600: the yellow icon's own search).
//
// Host test: tools/sora/driver/target_test.c (SORA_TGT_HOST: only the pure part below, no game calls).
// (s321 share7) the rules below compile LoK's runtime/sora_target_core.h; differential vs the s320 copy: tgtcore_test.c.
#pragma once
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

// ---- (s321 share7) KH2's target rules = Legend of Kairi's own runtime/sora_target_core.h (sw-a41, through
// -I $SORA_BOTW_SRC/runtime; recon/s321/S321_HELPER_SHARE7.md): the KH2 numbers (03system.bin plyr row 0 / sstm), Target,
// the auto target, surface, R1's search, the switch, the Type 1 / 2 marks, the select with targets, turn_to_lock and
// frame trigger 21. These keep the s320 names. Tears' own (deliberate, the glue below): KH2's LockOnRange 1200 / release
// 1500 for every enemy (no BotW per-type reach: no TotK data), no air reach (no enemy held in the air yet), base Sora's
// KH_JUMP_H (no High Jump), no wall probe, tgt_eligible's rule (no ground entries that jump, the motion baked), the ptya
// table capped at 64 marks. (s322 lokgaps) turn_to_lock's table per body as LoK: tgt_turn_table, TOTK_SORA_TURNFORM.
#include "sora_target_core.h"
#define TGT_PI 3.14159265358979f

static float tgt_wrap(float a) { return tgc_wrap(a); }
static const Target *target_of(const Target *t, int n, uint64_t actor) { return tgc_of(t, n, actor); }
static float tgc_reach(const Target *e, bool release) { (void)e; return release ? KH_LOCK_RELEASE : KH_LOCK_RANGE; }   // (the core's host API: KH2's for all)
// (s322 aircombo, sora_totk_aircombo.h with TOTK_SORA_AIRCOMBO=1; 0 / KH_JUMP_H / NULL = exactly as before) LoK's air reach
// (sora.c g_air_reach 100: a target held in the air by the air hold reaches that much farther, auto target + the ground ->
// air entries), the form's jump height for PTYA_JUMP_HIGH (LoK F_JUMP_H), the air-held test per enemy (LoK t->air,
// ah_find), LoK's g_big_air shell (s88) and the ground entries that jump (LoK: no such rule; they need the servo)
static float g_tgt_air_reach, g_tgt_jump_h = KH_JUMP_H;
static int g_tgt_bigair;
static bool (*g_tgt_air_of)(uint64_t actor, uint32_t id);
static bool (*g_tgt_jump_entries)(void);
static void (*g_tgt_swing_turn)(float *face, float kh);   // (LoK g_swing_turn: no target turn this update -> toward the wish)
static const Target *target_auto(const Target *t, int n, float face, float range) { return tgc_auto(t, n, face, range, g_tgt_air_reach); }
static float target_surface(const Target *e) { return tgc_surface(e); }
static const Target *target_lock(const Target *t, int n) { return tgc_lock(t, n); }
static const Target *target_switch(const Target *t, int n, const Target *cur, float sign) { return tgc_switch(t, n, cur, sign); }

// re:0x4028D0 with targets (sora.c ptya_select_t without the wall probe, the air reach or High Jump): Type 2 per enemy,
// Type 1 the block's target (lock, or NULL), Type 3 always; the pick (a repeat of `motion` -> its Sub) + the Id 5 / 9
// default. dir = the facing, or the line to the block's target. Eligibility = tgc_eligible (the glue's tgt_eligible).
#define TGT_PTYA_MAX 64
static const KhPtya *ptya_select_t(int n_ptya, const KhPtya *tab, uint32_t bits, bool air, const Target *t, int n,
                                   const Target *lock, float face, int motion) {
    bool marks[TGT_PTYA_MAX];
    if (n_ptya > TGT_PTYA_MAX) n_ptya = TGT_PTYA_MAX;
    return tgc_select(tab, n_ptya, marks, t, n, lock, face, false, motion, bits, air, g_tgt_air_reach, g_tgt_jump_h);
}

// ---- turn_to_lock (range 28; re:0x3D4B10 -> re:0x3B9F70) with the body's windows, and frame trigger 21
// (s322 lokgaps) LoK sora.c turn_to_lock picks the table of the body that plays (IN_MICKEY ? mickey_turn_lock : IN_ROXAS ?
// roxas : IN_ANTI ? anti : IN_FINAL ? final : IN_LIMIT ? limit : IN_MASTER ? master : IN_WISDOM ? wisdom : g_fmots_on ?
// valor : kh_turn_lock). Tears: TOTK_SORA_TURNFORM (TGT_TURNFORM_DEF) = that pick through g_tgt_turn_pick (form.h fm_turn_pick:
// the form's body_<form>.json "turn_lock" rows, the bake of the same P_EX100 range-28 params LoK compiled into
// sora_params_<form>.h; mickey.h chains Mickey's body_mickey.json rows first; Tears has no Roxas). NULL / no rows / key 0 =
// base Sora's kh_turn_lock for every body, exactly the s321 call.
#ifndef TGT_TURNFORM_DEF
#define TGT_TURNFORM_DEF 1   // (s322 lokgaps: ON after the live PASS tf1: Valor's 15 rows in Valor, base Sora's 37 outside)
#endif
static int g_tgt_turnform = TGT_TURNFORM_DEF;
static const KhTurnLock *(*g_tgt_turn_pick)(size_t *n, const char **who);
static const KhTurnLock *tgt_turn_table(size_t *n) {
    static const char *said;
    const char *who = "base Sora";
    const KhTurnLock *t = g_tgt_turnform && g_tgt_turn_pick ? g_tgt_turn_pick(n, &who) : NULL;
    if (!t || !*n) t = kh_turn_lock, *n = sizeof kh_turn_lock / sizeof *kh_turn_lock, who = "base Sora";
#ifdef SORA_TGT_HOST
    (void)said;
#else
    if (g_tgt_turnform && who != said) said = who, LOG("target: turn_to_lock windows = %s's (%d rows, LoK's per-body table)", who, (int)*n);
#endif
    return t;
}
static bool turn_window_deg(int slot, float clock, int *deg) {
    size_t n;
    const KhTurnLock *t = tgt_turn_table(&n);
    return tgc_window_deg(t, n, slot, clock, deg);
}
static bool turn_to_lock(float *face, uint32_t bits, int slot, float clock, float kh, const Target *lock) {
    size_t n;
    const KhTurnLock *t = tgt_turn_table(&n);
    return tgc_turn_to_lock(face, bits, t, n, slot, clock, kh, lock);
}
static bool turn_to_lock_once(float *face, const uint8_t *ft, int nft, const Target *lock) { return tgc_turn_once(face, ft, nft, lock); }

// ---- the puppet's own facing (TotK only, GUESS: KH2 has one facing). Sora's drawn facing is Link's yaw, except from a
// target swing's start: then it is Sora's own (turned by the windows). After the swing it holds while Link stands and
// keeps the yaw he had at the swing's start; once Link turns or moves it steps back to Link's at KH2's TurnSpeed
// (prty KH_TURN rad / KH frame) and Link's yaw is followed again when it gets there.
typedef struct {
    bool own;
    float face;      // Sora's own facing while own
    float link_at;   // Link's yaw when own began
} TgtFace;
#define TGT_LINK_TURNED 0.05f   // rad: Link's yaw moved (GUESS: his yaw at rest wobbles less, s318 read)
// face_in = Link's yaw this update; returns the facing to draw. swinging = a swing plays; moving = Link moves.
static float tgt_face_tick(TgtFace *f, float face_in, bool swinging, bool moving, float kh) {
    if (!f->own) return face_in;
    if (swinging || (!moving && fabsf(tgt_wrap(face_in - f->link_at)) < TGT_LINK_TURNED)) return f->face;
    float d = tgt_wrap(face_in - f->face), rate = KH_TURN * kh;
    if (fabsf(d) <= rate) { f->own = false; return face_in; }
    f->face = tgt_wrap(f->face + (d > 0 ? rate : -rate));
    return f->face;
}
static void tgt_face_take(TgtFace *f, float face_now, float link_yaw) {
    if (!f->own) f->face = face_now, f->link_at = link_yaw;
    else f->link_at = link_yaw;
    f->own = true;
}

// ---- the lock block (KH2 actor+0x6B0-ish: target, AutoLockonTime hold, locked)
typedef struct {
    uint64_t actor;   // the block's target (0 none): AUTO, or the lock with `locked`
    uint32_t id;
    float timer;
    bool locked;
} TgtLock;

// re:0x3DD280 + re:0x3DCD70, the AUTO half (sora.c lock_tick without R1): a gone target is dropped; while the hold
// runs the target is kept, else the auto search runs again (a better part replaces it). in_window = a swing's
// turn_to_lock window ran last update (fills the hold). Returns true when the target changed.
static bool lock_auto_tick(TgtLock *L, const Target *t, int n, float kh, bool in_window, float face) {
    const Target *cur = L->actor ? target_of(t, n, L->actor) : NULL;
    uint64_t was = L->actor;
    if (!cur) L->actor = 0, L->timer = 0;
    if (L->locked && (!cur || target_surface(cur) > KH_LOCK_RELEASE)) L->locked = false, L->actor = 0, L->timer = 0, cur = NULL;
    if (L->locked) return false;   // (a lock released here falls through to the auto search, as sora.c lock_tick)
    if (in_window && cur) L->timer = KH_AUTO_TIME;
    if (cur && L->timer > 0) { L->timer -= kh; return false; }
    const Target *p = target_auto(t, n, face, KH_AUTO_RANGE);
    L->actor = p ? p->actor : 0, L->id = p ? p->id : 0;
    if (!p) L->timer = 0;
    return L->actor != was;
}
// R1 (ZL here, Sora's own toggle): locked -> release; else the AUTO target, or with none the nearest part
static const Target *lock_press(TgtLock *L, const Target *t, int n) {
    if (L->locked) { L->locked = false, L->actor = 0, L->timer = 0; return NULL; }
    const Target *cur = L->actor ? target_of(t, n, L->actor) : NULL, *p = cur ? cur : target_lock(t, n);
    if (p) L->actor = p->actor, L->id = p->id, L->locked = true, L->timer = 0;
    return p;
}
// right-stick flick (KH2 L5): -1 left, 1 right on the edge from below 0.3 to past 0.6 (sora.c lockcam_tick)
static int tgt_flick(int *state, float rx, float ry) {
    int f = fabsf(rx) > 0.6f && fabsf(rx) > fabsf(ry) ? (rx > 0 ? 1 : -1) : fabsf(rx) < 0.3f ? 0 : *state;
    int edge = f && f != *state ? f : 0;
    *state = f;
    return edge;
}

// ---- (s320 lockon) KH2's lock-on camera (sora.c cam_classify + lockcam_tick, re:0x176C70 -> re:0x176EC0), pure part.
// A world point (metres) -> KH2's screen-rect flags (re:0x176710, PS2 rect x 32..480 / 512, y 8..408 / 416): 1 above,
// 2 below, 4 left, 8 right, 0x10 behind the camera. The camera = TotK's look-at (sora_totk_camera: eye, target, fovy;
// up +y); aspect 16:9 (GUESS: sora.c's default, TotK's own projection is not read).
static int cam_classify_la(const double eye[3], const double tg[3], float fovy, float aspect, const float w[3]) {
    double f[3] = {tg[0] - eye[0], tg[1] - eye[1], tg[2] - eye[2]}, fl = sqrt(f[0] * f[0] + f[1] * f[1] + f[2] * f[2]);
    if (!(fl > 1e-6) || !(fovy > 0.01f && fovy < 3.0f)) return -1;
    for (int i = 0; i < 3; i++) f[i] /= fl;
    double r[3] = {-f[2], 0, f[0]}, rl = sqrt(r[0] * r[0] + r[2] * r[2]);   // right = fwd x up(0,1,0): BotW's (-fz, fx)
    if (!(rl > 1e-6)) return -1;
    r[0] /= rl, r[2] /= rl;
    double u[3] = {r[1] * f[2] - r[2] * f[1], r[2] * f[0] - r[0] * f[2], r[0] * f[1] - r[1] * f[0]};   // up = right x fwd
    double v[3] = {w[0] - eye[0], w[1] - eye[1], w[2] - eye[2]};
    double ex = v[0] * r[0] + v[1] * r[1] + v[2] * r[2], ey = v[0] * u[0] + v[1] * u[1] + v[2] * u[2],
           ez = v[0] * f[0] + v[1] * f[1] + v[2] * f[2];
    if (ez < 0.05) return 0x10;
    double t = 1.0 / tan(fovy * 0.5), nx = t / aspect * ex / ez, ny = -t * ey / ez;   // (ndc, y down)
    int out = 0;
    if (nx < 32.0 / 256 - 1) out |= 4;
    if (nx > 480.0 / 256 - 1) out |= 8;
    if (ny < 8.0 / 208 - 1) out |= 1;
    if (ny > 408.0 / 208 - 1) out |= 2;
    return out;
}

// sora.c's live numbers (g_cam_gain 2.5, g_cam_lead 4, g_follow 1, g_follow_gain 1.0, g_follow_dead 3 deg)
typedef struct { float gain, lead, fgain, fdead_deg; bool follow; } TgtCamParams;
typedef struct { bool on, prev_ok; float want, yaw_prev; } TgtCam;
// One update of sora.c lockcam_tick's camera half (the flick / cancel are the caller's): u1 / u2 = cam_classify of the
// target point / Sora's chest, yaw = the camera's atan2(fx, fz), tyaw = atan2 of Sora -> the target, rx = the player's
// right stick x (-1..1), eat_rx = Sora eats it, dt = seconds since the last update. sora.c's lead counts BotW presents:
// taken here as 1/30 s each (GUESS: BotW's 30 fps; TotK's update runs faster, so the turn rate is per second x 1/30).
// Returns the stick x to add (-1..1; +x = sora.c's sign: it turns atan2(fx, fz) down); *ev = 1 a swing started, 2 done.
static float lockcam_step(TgtCam *c, const TgtCamParams *P, int u1, int u2, float yaw, float tyaw, float rx, bool eat_rx,
                          float dt, int *ev) {
    *ev = 0;
    if (u1 > 0 || u2 > 0) {
        int u = u1 > 0 ? u1 : u2;
        float off = u & 4 ? 0.3490658f : u & 8 ? -0.3490658f : 0;   // (left: 20 deg past it, re:0x5B22EC; left = a larger atan2)
        if (!c->on) *ev = 1;
        c->want = tgt_wrap(tyaw + off), c->on = true;
    }
    float rate = c->prev_ok && dt > 0 ? tgt_wrap(yaw - c->yaw_prev) / dt / 30.0f : 0;   // (rad per 1/30 s)
    c->yaw_prev = yaw, c->prev_ok = true;
    float err = c->on ? tgt_wrap(c->want - yaw - rate * P->lead) : 0;
    if (c->on && fabsf(err) < 2 * TGT_PI / 180 && fabsf(rate) < 1 * TGT_PI / 180) c->on = false, err = 0, *ev = 2;
    if (!c->on && P->follow && (eat_rx || fabsf(rx) <= 0.2f)) {   // the follow (s47): on screen, gently toward the target
        float fe = tgt_wrap(tyaw - yaw - rate * P->lead);
        if (fabsf(fe) > P->fdead_deg * TGT_PI / 180) err = fe * P->fgain / P->gain;
    }
    float a = -err * P->gain;
    return a > 1 ? 1 : a < -1 ? -1 : a;
}

// (s324 t013c lockpt, pure) LoK's lockpt_icon test (sora.c :2779): TotK's lock-on point a[] is used for the icon only
// when it is a real point (no NaN: TotK's own getter refuses NaN) within TGT_LOCKPT_MAX_M of the enemy's feet
// (LoK LOCKPT_MAX_U 30); otherwise the old placement (the origin + 1 m).
#define TGT_LOCKPT_MAX_M 30.0f
static bool tgt_lockpt_ok(const float a[3], const float feet[3]) {
    if (a[0] != a[0] || a[1] != a[1] || a[2] != a[2]) return false;
    float dx = a[0] - feet[0], dy = a[1] - feet[1], dz = a[2] - feet[2];
    return dx * dx + dy * dy + dz * dz <= TGT_LOCKPT_MAX_M * TGT_LOCKPT_MAX_M;
}

#ifndef SORA_TGT_HOST
// =================================================================== the driver glue (game calls)
// (sora_world.h's sora_totk_lock_target prototype is the exe's side: looked up by name below, never linked)
typedef int (*TgtLockFn)(uint64_t *actor, uint32_t *id, unsigned *flags);

#define PAD_ZL (1ull << 8)
#define PAD_ZR (1ull << 9)
#define PAD_RSTICK (0xfull << 20)
#define TGT_MAX 32
#define TGT_RADIUS_M 20.0f   // the enemy list's radius: KH2's LockOnRange (12 m of surface) + room (GUESS)

static int g_tgt_on = 1, g_tgt_lockon = 1, g_tgt_follow = 0, g_tgt_log = 1, g_tgt_flick_on = 1;  // target + lock default ON since s320 (main-session check PASS); (s320 lockon) follow 0 = LoK's lock-on by default (lab lk1-lk3 + fl1 PASS)
static TgtLockFn g_tgt_lockfn;
static Target g_tg[TGT_MAX];
static int g_ntg;
static TgtLock g_tl;
static TgtFace g_tf;
static int g_tgt_flick_state, g_tgt_swing_seen;
static bool g_tgt_window;          // a turn_to_lock window ran last update
static unsigned g_tgt_totk_fl = ~0u;   // (log) TotK's lock flags as last seen
// (s331 tfps fix 1) TOTK_SORA_TGT_TOTKLOG_EVERY=N (N > 1): the log-only read of TotK's own lock in tgt_pre (LoK's route) runs
// every Nth update only; unset / 0 / 1 = every update, as before. A flag that flips on and off inside N updates is then never
// logged (the "TotK's own lock flags" line is left out of the key off / on compare). g_tgt_totklog_use = in force this update
// (sora_totk.c sets it from sora_totk_perf.h's A/B windows; 1 = every update).
static int g_tgt_totklog_every = 1, g_tgt_totklog_use = 1;
static unsigned g_tgt_totklog_tick, g_tgt_totklog_reads;   // updates through the site with N > 1; reads made (the [tperf] line)
static uint64_t g_tgt_totk_actor;
static float g_tgt_face_before;     // (log) the facing at the swing's start
static unsigned g_tgt_picks, g_tgt_turns;   // (summary) swings that had a target, swings turned
// (s320 lockon) LoK's route (TOTK_SORA_LOCK_TOTK=0): the exe's camera stick + HUD calls (looked up by name: an older
// exe lacks them), sora.c's lockcam numbers, the max life per target slot (sora_totk_enemies' max_life)
int sora_sfx_event(const char *name, float gain);   // (sora_totk_sfx.c = BotW's sora_sfx.c)
typedef void (*TgtCamStickFn)(int eat_rx, int32_t add_rx, int reads);
typedef void (*TgtHudTargetFn)(int kind, const float world[3]);
typedef void (*TgtHudEnemyFn)(float life, float life_max);
static TgtCamStickFn g_tgt_camfn;
static TgtHudTargetFn g_tgt_hudtgt;
static TgtHudEnemyFn g_tgt_hudenemy;
// (s322 magic2, sora_totk_magic2.h: Scan, LoK pab_gauge_max; NULL = as before) the locked enemy's gauge max, 0 = hidden
static int32_t (*g_tgt_gauge_hook)(uint64_t actor, uint32_t id, int32_t lmax);
// (s324 dttears: sora_totk_heartless.h with TOTK_SORA_BOSS=1, LoK sora.c hl_boss_gauge: a KH2 boss out = its HP bars on the enemy
// gauge, locked on or not; NULL / false = the locked enemy's, as before)
static bool (*g_tgt_boss_gauge)(float out[2]);
static int g_tgt_lockcam = 1;
// (s324 t013c lockpt) LoK's lockpt (sora.c :2766, default 1 there since s288): the lock-on icon at the enemy's own
// attention point instead of the origin + 1 m. TotK's lock-on marker (UIAttentionLockOnScreen, main+0x2136efc) projects
// FUN main+0x2ac008(comp, 2, &p) with comp = [[actor+0x228]+0xe0] (main+0x1952678): kind 2 = the vec3 at comp+0x2c,
// refused when NaN (then the marker uses actor+0x2b4) (VERIFIED static, Ghidra TotK 1.4.3; recon/s324/S324_HELPER_T013C.md).
// TOTK_SORA_LOCKPT=0|1 (default TGT_LOCKPT_DEFAULT): 1 = the icon at that point (TotK's marker point, no CursorOffsetY:
// TotK's marker adds none in code), 0 = exactly the old placement. Read with sora_totk_mem_read (an older exe: old place).
#ifndef TGT_LOCKPT_DEFAULT
#define TGT_LOCKPT_DEFAULT 1   // (s328: ON, the user verified the lock-on icon in his s327 play-test; s324 t013c had it OFF)
#endif
static int g_tgt_lockpt = TGT_LOCKPT_DEFAULT;
static int (*g_tgt_rd)(uint64_t a, void *out, uint32_t n);
static float g_tgt_iconr = 600;   // sora.c g_icon_range (s47 user: the icon showed only up close at 300)
static TgtCamParams g_tgt_cp = {2.5f, 4, 1.0f, 3, true};
static TgtCam g_tgt_lc;
static bool g_tgt_eat_rx, g_tgt_cam_sent;
static int32_t g_tgt_cam_rx;
static int32_t g_tg_max[TGT_MAX];
static float g_tgt_feet[3];
static double g_tgt_last_t;
static unsigned g_tgt_cam_logs;   // (log) camera samples logged (the rx sign check)
#define TGT_LOK (g_tgt_lockon && !g_tgt_follow)   // LoK's route

static const KhPtya *tgt_select(uint32_t bits, bool air);
static uint64_t tgt_block(void);
static const char *tgt_name(uint64_t actor) {
    static SoraTotkEnemy es[TGT_MAX];
    static int nes;
    static unsigned at;
    if (at != sora_totk_updates()) at = sora_totk_updates(), nes = sora_totk_enemies(es, TGT_MAX, TGT_RADIUS_M);
    for (int i = 0; i < nes; i++)
        if (es[i].actor == actor) return es[i].name;
    return "?";
}

static void tgt_init(void) {
    const char *e;
    if ((e = getenv("TOTK_SORA_TARGET")) && *e) g_tgt_on = *e != '0';
    if ((e = getenv("TOTK_SORA_LOCK")) && *e) g_tgt_lockon = *e != '0';
    if ((e = getenv("TOTK_SORA_LOCK_TOTK")) && *e) g_tgt_follow = *e != '0';
    if ((e = getenv("TOTK_SORA_TGTLOG")) && *e) g_tgt_log = *e != '0';
    if ((e = getenv("TOTK_SORA_FLICK")) && *e) g_tgt_flick_on = *e != '0';
    if ((e = getenv("TOTK_SORA_LOCKCAM")) && *e) g_tgt_lockcam = *e != '0';
    if ((e = getenv("TOTK_SORA_CAMGAIN")) && *e) g_tgt_cp.gain = strtof(e, NULL) / 10;
    if ((e = getenv("TOTK_SORA_CAMLEAD")) && *e) g_tgt_cp.lead = strtof(e, NULL);
    if ((e = getenv("TOTK_SORA_FOLLOW")) && *e) g_tgt_cp.follow = *e != '0';
    if ((e = getenv("TOTK_SORA_FGAIN")) && *e) g_tgt_cp.fgain = strtof(e, NULL) / 10;
    if ((e = getenv("TOTK_SORA_ICONR")) && *e) g_tgt_iconr = strtof(e, NULL);
    if ((e = getenv("TOTK_SORA_TURNFORM")) && *e) g_tgt_turnform = *e != '0';   // (s322 lokgaps: LoK's per-body turn_to_lock table)
    if ((e = getenv("TOTK_SORA_LOCKPT")) && *e) g_tgt_lockpt = *e != '0';   // (s324 t013c: LoK's lockpt, TotK's marker point)
    if ((e = getenv("TOTK_SORA_TGT_TOTKLOG_EVERY")) && *e) g_tgt_totklog_every = atoi(e) > 1 ? atoi(e) : 1;   // (s331 tfps fix 1)
    g_tgt_totklog_use = g_tgt_totklog_every;
    if (!(g_tgt_cp.gain > 0)) g_tgt_cp.gain = 2.5f;
    if (!g_tgt_on) return;
    if (!g_combo_on) { LOG("target: off (the combo is off)"); g_tgt_on = 0; return; }
    g_ptya_select = tgt_select, g_combo_block_extra = tgt_block;
    // (an older exe has no sora_totk_lock_target: looked up by name, so this DLL still loads there)
    g_tgt_lockfn = (TgtLockFn)(void *)GetProcAddress(GetModuleHandleA(NULL), "sora_totk_lock_target");
    if (TGT_LOK) {   // (s320 lockon) LoK's route: the exe's camera stick and lock-on HUD
        HMODULE exe = GetModuleHandleA(NULL);
        g_tgt_camfn = (TgtCamStickFn)(void *)GetProcAddress(exe, "sora_totk_cam_stick");
        g_tgt_hudtgt = (TgtHudTargetFn)(void *)GetProcAddress(exe, "sora_hud_target");
        g_tgt_hudenemy = (TgtHudEnemyFn)(void *)GetProcAddress(exe, "sora_hud_enemy");
        LOG("target: Legend of Kairi's lock-on (TOTK_SORA_LOCK_TOTK=0): ZL is Sora's (blocked from TotK); lock camera %s (gain %.2f, lead %.1f, follow %d fgain %.2f dead %.0f deg)%s; icon %s (search %.0f cm), enemy gauge %s",
            !g_tgt_lockcam ? "off" : g_tgt_camfn ? "ON" : "off (this exe has no sora_totk_cam_stick)", g_tgt_cp.gain, g_tgt_cp.lead, g_tgt_cp.follow,
            g_tgt_cp.fgain, g_tgt_cp.fdead_deg, g_tgt_camfn ? ", right stick x eaten while locked" : ", right stick blocked while locked",
            g_tgt_hudtgt ? "ON" : "off (no sora_hud_target in this exe)", g_tgt_iconr, g_tgt_hudenemy ? "ON" : "off (no sora_hud_enemy in this exe)");
    }
    zlb_init(TGT_LOK);   // (s320 zlback: ZL to TotK during Link's abilities / shield moves, sora_totk_zlback.h)
    if (TGT_LOK) {   // (s324 t013c lockpt) one line at the start: where the icon goes
        g_tgt_rd = (int (*)(uint64_t, void *, uint32_t))(void *)GetProcAddress(GetModuleHandleA(NULL), "sora_totk_mem_read");
        LOG("target: lockpt %d (TOTK_SORA_LOCKPT): %s", g_tgt_lockpt, !g_tgt_lockpt ? "the icon at the enemy's origin + 1 m (as before)"
            : g_tgt_rd ? "the icon at TotK's own lock-on point ([[actor+0x228]+0xe0]+0x2c, Legend of Kairi's lockpt)"
                       : "no sora_totk_mem_read in this exe: the old placement");
    }
    char out[160];
    int n = 0;
    static const int extra[] = {152, 154};   // A301 / A303: the target entries' own motions (Type 2)
    for (int i = 0; i < 2; i++) {
        const Mot *m = mot_of(extra[i]);
        n += snprintf(out + n, sizeof out - (size_t)n, "%sA%d slot %d (%d frames, hit windows %s)", i ? ", " : "", atk_name(extra[i]),
                      m ? m->slot : -1, m ? m->frames : 0, m && hit_slot(m->slot) ? "yes" : "no");
    }
    LOG("target on: KH2 auto target %.0f cm, turn_to_lock windows %d (%s); lock-on %s%s%s; %s", KH_AUTO_RANGE,
        (int)(sizeof kh_turn_lock / sizeof *kh_turn_lock), g_tgt_turnform ? "base Sora's; a form / Mickey uses its own, TOTK_SORA_TURNFORM=1" : "base Sora's for every body, TOTK_SORA_TURNFORM=0",
        g_tgt_lockon ? "ON (ZL, right-stick flick switch" : "off",
        g_tgt_lockon ? (g_tgt_follow && g_tgt_lockfn ? ", follows TotK's own ZL lock)" : !g_tgt_follow ? ", Legend of Kairi's: TOTK_SORA_LOCK_TOTK=0)" : ", Sora's own toggle: this exe cannot read TotK's lock)") : "",
        g_tgt_lockon && !g_tgt_flick_on ? " ZR + flick" : "", out);
}

// combo.h's pick, with targets: an entry counts only when its motion is baked, and no ground entry that jumps (the
// jump start needs the movement servo: a later item)
static bool tgt_eligible(const KhPtya *e, uint32_t bits, bool air) {
    if (!ptya_eligible(e, bits, air)) return false;
    if (!air && e->jump > 0 && !(g_tgt_jump_entries && g_tgt_jump_entries())) return false;   // (s322 aircombo: LoK picks them)
    return mot_of(e->motion) != NULL;
}
static bool tgc_eligible(const KhPtya *e, uint32_t bits, bool air) { return tgt_eligible(e, bits, air); }   // (sora_target_core.h's host API)
static const KhPtya *tgt_select(uint32_t bits, bool air) {
    const Target *lock = g_tl.actor ? target_of(g_tg, g_ntg, g_tl.actor) : NULL;
    const KhPtya *e = ptya_select_t(NPTYA, PTYA, bits, air, g_tg, g_ntg, lock, S.face, S.motion);
    if (lock) g_tgt_picks++;
    if (g_tgt_log && e)
        LOG("target: swing pick ptya id %d type %d -> A%d (%s), %d target(s), block target %s %llx (%.0f cm surface, %.0f cm ahead, dy %.0f)",
            e->id, e->type, atk_name(e->motion), e->type == PTYA_ALWAYS ? "always" : e->type == PTYA_LOCK ? "the block's target" : e->type == PTYA_ENEMY ? "an enemy's range" : "default",
            g_ntg, lock ? tgt_name(lock->actor) : "none", (unsigned long long)(lock ? lock->actor : 0), lock ? target_surface(lock) : 0,
            lock ? lock->hd : 0, lock ? lock->dy : 0);
    return e;
}

// the enemy list as KH2 targets: TotK metres -> KH2 cm; the part = the body cylinder (hits.h enemy_body: the
// default 0.5 x 1.6 m, BotW's table by name), its centre half the height above the enemy's feet
// (s324 hltears, sora_totk_heartless.h with TOTK_SORA_HEARTLESS=1; NULL = as before) LoK hl_targets: more targets after the
// TotK enemies (out / their gauge max mx, at most max); returns how many
static int (*g_tgt_extra)(const float p[3], Target *out, int32_t *mx, int max);
static int targets_build(const float p[3]) {
    SoraTotkEnemy es[TGT_MAX];
    int n = sora_totk_enemies(es, TGT_MAX, TGT_RADIUS_M), m = 0;
    for (int i = 0; i < n && m < TGT_MAX; i++) {
        if (es[i].life == 0) continue;   // (re:0x3BA260 targetable: alive; -1 = no Life component, kept)
        float br = g_hit_r, bh = g_hit_h;
        enemy_body(es[i].name, &br, &bh);
        Target *t = &g_tg[m++];
        t->actor = es[i].actor, t->id = es[i].id, t->life = es[i].life;
        t->d[0] = (es[i].pos[0] - p[0]) * 100, t->d[1] = (es[i].pos[2] - p[2]) * 100;
        t->dy = -((es[i].pos[1] + bh * 0.5f) - p[1]) * 100;
        t->hd = sqrtf(t->d[0] * t->d[0] + t->d[1] * t->d[1]);
        t->radius = br * 100, t->height = bh * 50;
        t->big = false, t->air = g_tgt_air_of && g_tgt_air_of(es[i].actor, es[i].id);   // (s322 aircombo: LoK t->air = held by the air hold)
        if (g_tgt_bigair) {
            // (s322 aircombo) LoK sora.c targets_build g_big_air (s88 Guardian air combos): a big body is aimed at its
            // SURFACE at Sora's own height (Sora's part 70 cm up, clamped to the body), so an air swing's jump start stops at
            // the shell; medium bodies (< 1 m) only when that height is off their middle by > 0.3 m. Tears: the middle =
            // its own per-enemy centre (bh / 2; LoK the default g_hit_h / 2)
            float sy = p[1] + KH_SORA_PART_H * 0.01f, y0 = es[i].pos[1], y1 = es[i].pos[1] + bh;
            float ay = sy < y0 ? y0 : sy > y1 ? y1 : sy;
            bool med = br < 1.0f, gap = fabsf(ay - (es[i].pos[1] + bh * 0.5f)) > 0.3f;
            if (br > g_hit_r && (!med || gap)) t->dy = -(ay - p[1]) * 100, t->height = g_hit_h * 50, t->big = true;
        }
        g_tg_max[m - 1] = es[i].max_life;   // (s320 lockon: the enemy gauge's max)
    }
    if (g_tgt_extra && m < TGT_MAX) m += g_tgt_extra(p, g_tg + m, g_tg_max + m, TGT_MAX - m);   // (s324 hltears: the KH2 Heartless)
    return m;
}

// TotK's own lock (sora_totk_lock_target), followed: locked while TotK's camera locks on; the target = TotK's marker
// actor (a flick-switched target is kept while TotK stays locked on the same actor)
static void lock_follow_totk(void) {
    uint64_t a = 0;
    uint32_t id = 0;
    unsigned fl = 0;
    g_tgt_lockfn(&a, &id, &fl);
    bool cam = (fl & SORA_LOCK_CAMERA) != 0, was_cam = g_tgt_totk_fl != ~0u && (g_tgt_totk_fl & SORA_LOCK_CAMERA);
    if (fl != g_tgt_totk_fl || a != g_tgt_totk_actor) {
        char scr[240];
        sora_totk_screens(scr, sizeof scr);
        LOG("target: TotK lock flags %u -> %u (%s%s%s), marker actor %s %llx id %u, world %.2f s, screens: %s", g_tgt_totk_fl == ~0u ? 0 : g_tgt_totk_fl, fl,
            cam ? "camera locked " : "", fl & SORA_LOCK_SCREEN ? "marker shown " : "", fl & SORA_LOCK_LINK ? "linked" : "",
            a ? tgt_name(a) : "none", (unsigned long long)a, a ? id : 0, sora_totk_world_s(), scr);
    }
    bool newly = a && a != g_tgt_totk_actor;
    g_tgt_totk_fl = fl, g_tgt_totk_actor = a;
    const Target *ta = a ? target_of(g_tg, g_ntg, a) : NULL;
    if (cam && ta && (!g_tl.locked || newly)) {   // TotK's marker names the actor: Sora locks the same one
        g_tl.actor = ta->actor, g_tl.id = ta->id, g_tl.locked = true, g_tl.timer = 0;
        LOG("target: lock-on %s %llx (%.0f cm surface): TotK's ZL lock, its marker's actor", tgt_name(ta->actor), (unsigned long long)ta->actor, target_surface(ta));
    } else if (cam && !was_cam && !g_tl.locked) {   // TotK locked but its actor is not read: KH2's own R1 pick (auto / nearest)
        const Target *p = lock_press(&g_tl, g_tg, g_ntg);
        if (p) LOG("target: lock-on %s %llx (%.0f cm surface): TotK's ZL lock, KH2's own pick (TotK's marker actor not read)", tgt_name(p->actor),
                   (unsigned long long)p->actor, target_surface(p));
        else LOG("target: TotK locked on, but no enemy within %.0f cm for Sora", KH_LOCK_RANGE);
    } else if (!cam && g_tl.locked) {
        g_tl.locked = false, g_tl.actor = 0, g_tl.timer = 0;
        LOG("target: lock-on released (TotK's camera left its lock-on)");
    }
}

static void lock_switch(float rx, float ry) {
    const Target *lk = g_tl.locked ? target_of(g_tg, g_ntg, g_tl.actor) : NULL;
    int f = tgt_flick(&g_tgt_flick_state, rx, ry);
    if (!lk || !f || (!g_tgt_flick_on && !(g_pad.held & PAD_ZR))) return;
    const Target *nx = target_switch(g_tg, g_ntg, lk, f > 0 ? -1.0f : 1.0f);
    if (nx) {
        LOG("target: lock-on switch %s -> %s %llx (%.0f cm surface)", f > 0 ? "right" : "left", tgt_name(nx->actor),
            (unsigned long long)nx->actor, target_surface(nx));
        g_tl.actor = nx->actor, g_tl.id = nx->id;
    } else
        LOG("target: lock-on switch %s: no other target (%d in the list)", f > 0 ? "right" : "left", g_ntg);
}

// ---- (s320 lockon) LoK's route: the lock-on camera (sora.c lockcam_tick), the icon + the enemy gauge (sora.c :9650)
static void tgt_cam_send(bool eat, int32_t add) {
    if (!g_tgt_camfn) return;
    if (eat || add) g_tgt_camfn(eat, add, SORA_BLOCK_HOLD_READS), g_tgt_cam_sent = true;   // (renewed every update, lapses by itself)
    else if (g_tgt_cam_sent) g_tgt_camfn(0, 0, 0), g_tgt_cam_sent = false;
}
static void tgt_lockcam(const float p[3], float dt) {
    const Target *lk = g_tl.locked ? target_of(g_tg, g_ntg, g_tl.actor) : NULL;
    float rx = g_pad_ok ? g_pad.rx / 32767.0f : 0;
    // (R2 held: the stick is the switch, not a camera turn) - the flick itself is lock_switch's, before this
    g_tgt_eat_rx = lk && (g_tgt_flick_on || (g_pad_ok && (g_pad.held & PAD_ZR)));
    g_tgt_cam_rx = 0;
    if (!lk) { g_tgt_lc.on = g_tgt_lc.prev_ok = false; return; }
    if (!g_tgt_eat_rx && fabsf(rx) > 0.2f) g_tgt_lc.on = false;   // (his own camera turn: KH2 sets the wanted yaw to it)
    double eye[3], tg[3];
    float fov = 0;
    if (!g_tgt_lockcam || !g_tgt_camfn || !sora_totk_camera(eye, tg, &fov)) { g_tgt_lc.on = g_tgt_lc.prev_ok = false; return; }
    float tw[3] = {p[0] + lk->d[0] * 0.01f, p[1] - lk->dy * 0.01f, p[2] + lk->d[1] * 0.01f};
    float chest[3] = {p[0], p[1] + 1.0f, p[2]};   // (Sora's chest: 100 cm above the feet, sora.c)
    int u1 = cam_classify_la(eye, tg, fov, 16.0f / 9, tw), u2 = cam_classify_la(eye, tg, fov, 16.0f / 9, chest);
    if (u1 < 0) { g_tgt_lc.on = g_tgt_lc.prev_ok = false; return; }
    float yaw = (float)atan2(tg[0] - eye[0], tg[2] - eye[2]), tyaw = atan2f(lk->d[0], lk->d[1]), yaw_was = g_tgt_lc.yaw_prev;
    bool had = g_tgt_lc.prev_ok;
    int ev = 0;
    float a = lockcam_step(&g_tgt_lc, &g_tgt_cp, u1, u2, yaw, tyaw, rx, g_tgt_eat_rx, dt, &ev);
    g_tgt_cam_rx = (int32_t)lroundf(a * 32767);
    if (ev == 1) LOG("target: lock camera swing (target 0x%x, chest 0x%x): yaw %.0f -> %.0f deg, stick x %+.2f", u1, u2, yaw * 180 / TGT_PI,
                     g_tgt_lc.want * 180 / TGT_PI, a);
    if (ev == 2) LOG("target: lock camera swing done (yaw %.0f deg, target at %.0f deg)", yaw * 180 / TGT_PI, tyaw * 180 / TGT_PI);
    // (the rx sign check, TotK's camera vs sora.c's "+rx turns atan2(fx, fz) down": a few samples while the stick is added)
    static int32_t last_rx;
    if (had && last_rx && g_tgt_cam_logs < 12 && sora_totk_updates() % 8 == 0) {
        g_tgt_cam_logs++;
        LOG("target: lock camera sample: stick x %+.2f last update, yaw %.2f -> %.2f deg (%+.3f deg), want %.1f deg, %s", last_rx / 32767.0f,
            yaw_was * 180 / TGT_PI, yaw * 180 / TGT_PI, tgt_wrap(yaw - yaw_was) * 180 / TGT_PI, (g_tgt_lc.on ? g_tgt_lc.want : tyaw) * 180 / TGT_PI,
            g_tgt_lc.on ? "swinging" : "following");
    }
    last_rx = g_tgt_cam_rx;
}
// (s324 t013c lockpt) feet[] = the old placement's point (origin + 1 m): replaced by TotK's lock-on point when tgt_lockpt_ok
static void tgt_lockpt(uint64_t actor, float io[3]) {
    uint64_t comps = 0, comp = 0;
    float a[3], feet[3] = {io[0], io[1] - 1.0f, io[2]};
    if (!g_tgt_rd(actor + 0x228, &comps, 8) || !comps || !g_tgt_rd(comps + 0xe0, &comp, 8) || !comp || !g_tgt_rd(comp + 0x2c, a, 12))
        return;
    if (!tgt_lockpt_ok(a, feet)) return;
    static uint64_t last_actor;
    static double last_t;
    double now = sora_totk_world_s();
    if (g_tgt_log && (actor != last_actor || now - last_t > 2.0))   // (LoK's: one line per new target, then every 2 s)
    {
        last_actor = actor, last_t = now;
        float org[3] = {0, 0, 0};   // (the log only: the actor's own position actor+0x2b4, TotK's marker fallback)
        bool og = g_tgt_rd(actor + 0x2b4, org, 12);
        if (!og) org[0] = feet[0], org[1] = feet[1], org[2] = feet[2];
        LOG("target: lockpt %llx (%s): TotK's lock-on point %+.2f %+.2f %+.2f m from the actor's position%s (the old icon: +1.00 m up)",
            (unsigned long long)actor, tgt_name(actor), a[0] - org[0], a[1] - org[1], a[2] - org[2], og ? "" : " (estimated)");
    }
    io[0] = a[0], io[1] = a[1], io[2] = a[2];
}
static void tgt_hud_feed(const float p[3], float link_face) {
    const Target *lk = g_tl.actor ? target_of(g_tg, g_ntg, g_tl.actor) : NULL;
    // (s65) no aim target within 300: the icon alone may still show one out to g_icon_range (yellow, not aimed at)
    if (!lk && g_tgt_iconr > KH_AUTO_RANGE) lk = target_auto(g_tg, g_ntg, g_tf.own ? g_tf.face : link_face, g_tgt_iconr);
    float lc[3] = {0, 0, 0};   // the enemy's origin (its centre minus half the hit height) + 1 m (sora.c, lockpt 0)
    if (lk) lc[0] = p[0] + lk->d[0] * 0.01f, lc[1] = p[1] - (lk->dy + lk->height) * 0.01f + 1.0f, lc[2] = p[2] + lk->d[1] * 0.01f;
    if (lk && g_tgt_lockpt && g_tgt_rd) tgt_lockpt(lk->actor, lc);   // (s324 t013c: LoK's lockpt; 0 = the line above alone)
    int kind = !lk ? 0 : g_tl.locked && lk->actor == g_tl.actor ? 2 : 1;
    if (g_tgt_hudtgt) g_tgt_hudtgt(kind, lc);
    static int said_kind;
    static uint64_t said_actor;
    if ((kind != said_kind || (lk && lk->actor != said_actor)) && g_tgt_log)
        LOG("target: icon %s on %s %llx at %.2f %.2f %.2f", kind == 2 ? "LOCK" : kind == 1 ? "AUTO" : "none", lk ? tgt_name(lk->actor) : "-",
            (unsigned long long)(lk ? lk->actor : 0), lc[0], lc[1], lc[2]);
    said_kind = kind, said_actor = lk ? lk->actor : 0;
    // L5: the locked enemy's KH2 gauge: TotK's own max life (sora_totk_enemies), else the highest seen (sora.c's way)
    static struct { uint64_t actor; int32_t max; } seen[32];
    static int seen_next;
    int32_t lmax = 0;
    if (lk && g_tl.locked && lk->actor == g_tl.actor) {
        int i = 0;
        while (i < 32 && seen[i].actor != lk->actor) i++;
        if (i == 32) i = seen_next, seen_next = (seen_next + 1) % 32, seen[i].actor = lk->actor, seen[i].max = 0;
        if (lk->life > seen[i].max) seen[i].max = lk->life;
        int32_t gm = g_tg_max[lk - g_tg];
        lmax = gm > 0 ? gm : seen[i].max;
        if (g_tgt_gauge_hook) lmax = g_tgt_gauge_hook(lk->actor, lk->id, lmax);   // (s322 magic2: LoK scangate)
    }
    float hb[2];
    if (g_tgt_hudenemy && g_tgt_boss_gauge && g_tgt_boss_gauge(hb)) g_tgt_hudenemy(hb[0], hb[1]);   // (s324 dttears, LoK boss1)
    else if (g_tgt_hudenemy) g_tgt_hudenemy(lmax > 0 ? (float)lk->life : 0, (float)lmax);
}

// before combo_tick: the list, the lock block, Sora's facing (link_face = Link's yaw this update; returns the facing)
static float tgt_pre(const float p[3], float kh, float link_face, bool moving) {
    if (!g_tgt_on) return link_face;
    g_ntg = targets_build(p);
    uint64_t was = g_tl.actor;
    bool was_locked = g_tl.locked;
    if (g_tgt_lockon) {
        float rx = g_pad_ok ? g_pad.rx / 32767.0f : 0, ry = g_pad_ok ? g_pad.ry / 32767.0f : 0;
        if (g_tgt_follow && g_tgt_lockfn) lock_follow_totk();
        else if (g_pad_ok && (g_pad.pressed & PAD_ZL) && !g_zlb.press_totk) {   // (s320 zlback: a ZL press made while ZL was TotK's is not Sora's)
            const Target *p2 = lock_press(&g_tl, g_tg, g_ntg);
            if (was_locked) LOG("target: lock-on released (ZL)");
            else if (p2) LOG("target: lock-on %s %llx (%.0f cm surface): ZL, Sora's own", tgt_name(p2->actor), (unsigned long long)p2->actor, target_surface(p2));
            else LOG("target: lock-on: nothing within %.0f cm", KH_LOCK_RANGE);
            if (TGT_LOK && was_locked) sora_sfx_event("lock_off", 1);   // (s320 lockon: sora.c lock_tick / lock_release, SE 7 / 8)
            else if (TGT_LOK && p2) sora_sfx_event("lock_on", 1);
        }
        lock_switch(rx, ry);
    }
    bool locked_before_auto = g_tl.locked;
    bool tchanged = lock_auto_tick(&g_tl, g_tg, g_ntg, kh, g_tgt_window, link_face);
    if (TGT_LOK && locked_before_auto && !g_tl.locked) sora_sfx_event("lock_off", 1);   // (target gone / out of range: sora.c lock_release)
    if (TGT_LOK) {   // (s320 lockon) the camera, the right stick x, the icon + gauge
        if (g_tgt_lockfn && (g_tgt_totklog_use <= 1 || g_tgt_totklog_tick++ % (unsigned)g_tgt_totklog_use == 0)) {   // (log only: TotK's own lock must stay off, ZL is Sora's; s331 tfps fix 1: every Nth update with the key)
            g_tgt_totklog_reads++;
            uint64_t ta = 0;
            uint32_t tid = 0;
            unsigned tfl = 0;
            g_tgt_lockfn(&ta, &tid, &tfl);
            if (tfl != g_tgt_totk_fl)
                LOG("target: TotK's own lock flags %u -> %u (%s%s%s) with Sora's ZL route, world %.2f s", g_tgt_totk_fl == ~0u ? 0 : g_tgt_totk_fl, tfl,
                    tfl & SORA_LOCK_CAMERA ? "camera locked " : "", tfl & SORA_LOCK_SCREEN ? "marker shown " : "", tfl & SORA_LOCK_LINK ? "linked" : "",
                    sora_totk_world_s());
            g_tgt_totk_fl = tfl;
        }
        double now = sora_totk_world_s();
        float dt = g_tgt_last_t > 0 && now > g_tgt_last_t ? (float)(now - g_tgt_last_t) : kh / 60.0f;
        g_tgt_last_t = now;
        memcpy(g_tgt_feet, p, sizeof g_tgt_feet);
        tgt_lockcam(p, dt);
        tgt_cam_send(g_tgt_camfn && g_tgt_eat_rx, g_tgt_cam_rx);
        tgt_hud_feed(p, link_face);
    }
    if (tchanged && g_tgt_log) {
        const Target *c = g_tl.actor ? target_of(g_tg, g_ntg, g_tl.actor) : NULL;
        if (locked_before_auto && !g_tl.locked) LOG("target: lock-on released (target gone / past %.0f cm)", KH_LOCK_RELEASE);   // (s320 lockon: not after a ZL release)
        if (c) LOG("target: auto target %s %llx (%.0f cm, dy %.0f, %.0f deg off Sora's facing), world %.2f s", tgt_name(c->actor),
                   (unsigned long long)c->actor, c->hd, c->dy, fabsf(tgt_wrap(atan2f(c->d[0], c->d[1]) - (g_tf.own ? g_tf.face : link_face))) * 180 / TGT_PI,
                   sora_totk_world_s());
        else if (was) LOG("target: no auto target (%d in the list), world %.2f s", g_ntg, sora_totk_world_s());
    }
    return tgt_face_tick(&g_tf, link_face, A.special != SP_NONE, moving, kh);
}

// after combo_tick: a new swing takes the facing (+ frame trigger 21), the playing swing's turn_to_lock window turns it.
// Returns the facing to draw.
static float tgt_post(float face, float link_face, float kh) {
    if (!g_tgt_on) return face;
    const Target *lock = g_tl.actor ? target_of(g_tg, g_ntg, g_tl.actor) : NULL;
    if (A.special && A.swing != g_tgt_swing_seen) {
        g_tgt_swing_seen = A.swing;
        tgt_face_take(&g_tf, face, link_face);
        g_tgt_face_before = g_tf.face;
        if (lock && S.mot && turn_to_lock_once(&g_tf.face, S.mot->ft, S.mot->nft, lock) && g_tgt_log)
            LOG("target: A%d frame trigger 21 snap: face %.2f -> %.2f", atk_name(S.motion), g_tgt_face_before, g_tf.face);
    }
    g_tgt_window = false;
    if (A.special && S.mot) {
        uint32_t bits = mot_bits(S.mot, S.clock);
        float f0 = g_tf.face;
        g_tgt_window = turn_to_lock(&g_tf.face, bits, S.mot->slot, S.clock, kh, lock);
        if (!g_tgt_window && g_tgt_swing_turn) g_tgt_swing_turn(&g_tf.face, kh);   // (s322 aircombo: LoK g_swing_turn)
        static int said_swing;
        if (g_tgt_window && said_swing != A.swing && g_tgt_log) {
            said_swing = A.swing, g_tgt_turns++;
            LOG("target: A%d turns to %s %llx: face %.2f -> %.2f (target at %.2f, %.0f cm), clock %.1f", atk_name(S.motion),
                tgt_name(lock->actor), (unsigned long long)lock->actor, f0, g_tf.face, atan2f(lock->d[0], lock->d[1]), lock->hd, S.clock);
        }
        static int said_end;
        int deg = 0;
        bool in = turn_window_deg(S.mot->slot, S.clock, &deg);
        if (!in && said_swing == A.swing && said_end != A.swing && g_tgt_log && lock) {
            said_end = A.swing;
            LOG("target: A%d window over at clock %.1f: face %.2f (swing start %.2f), target at %.2f, off by %.1f deg", atk_name(S.motion), S.clock,
                g_tf.face, g_tgt_face_before, atan2f(lock->d[0], lock->d[1]), fabsf(tgt_wrap(atan2f(lock->d[0], lock->d[1]) - g_tf.face)) * 180 / TGT_PI);
        }
        return g_tf.face;
    }
    return face;
}

// the right stick is Sora's while he is locked (a flick switches, TotK's camera does not swing); ZR with flick off
// (s320 lockon) LoK's route: ZL always (sora.c:2475: never TotK's while Sora is on; the block rests with the combo, and
// TotK's pause stops the player update so the block lapses there); the right stick x is eaten by sora_totk_cam_stick
// instead of the whole stick blocked (ry stays TotK's, as LoK's pad_tap), unless this exe lacks it
// (s320 zlback, user's decision) except while Link uses an ability / does a shield move: ZL is TotK's then and Sora's
// lock lets go (zlb_tick runs here: once per update, after combo_tick's pad read)
static uint64_t tgt_block(void) {
    if (!g_tgt_on || !g_tgt_lockon) return 0;
    uint64_t m = TGT_LOK ? PAD_ZL : 0;
    bool release = false;
    if (TGT_LOK && zlb_tick(&release)) {
        m = 0;
        if (release && g_tl.locked) {
            g_tl.locked = false, g_tl.actor = 0, g_tl.timer = 0;
            sora_sfx_event("lock_off", 1);   // (as the other releases: sora.c lock_release)
            LOG("target: lock-on released (ZL to TotK: %s)", g_zlb.why);
        }
    }
    if (!g_tl.locked) return m;
    if (!(TGT_LOK && g_tgt_camfn)) m |= PAD_RSTICK;
    return g_tgt_flick_on ? m : m | PAD_ZR;
}
// a rest (event, load, not drawn): no lock, Sora's facing = Link's
static void tgt_rest(void) {
    if (!g_tgt_on) return;
    zlb_rest();   // (s320 zlback: no block in a rest, the gate starts over)
    if (g_tl.locked) LOG("target: lock-on released (combo resting)");
    memset(&g_tl, 0, sizeof g_tl), g_tf.own = false, g_tgt_window = false;
    if (TGT_LOK) {   // (s320 lockon) the camera stick back, no icon / gauge
        tgt_cam_send(false, 0);
        g_tgt_lc.on = g_tgt_lc.prev_ok = false, g_tgt_eat_rx = false, g_tgt_cam_rx = 0, g_tgt_last_t = 0;
        static const float z[3] = {0, 0, 0};
        if (g_tgt_hudtgt) g_tgt_hudtgt(0, z);
        if (g_tgt_hudenemy) g_tgt_hudenemy(0, 0);
    }
}
#endif
