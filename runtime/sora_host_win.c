// Sora in TotK: loads Sora's driver (sora_mod.dll next to totk.exe) and reloads it while the game runs when the file
// changes, so the driver can change without restarting the game. Ported from Sora in BotW's runtime/sora_host.c.
// A new build is copied to sora_mod_live<pid>_<n>.dll (the linker can then replace sora_mod.dll again) and loaded; the
// old copy's sora_mod_unload runs first and the old copy stays loaded. No sora_mod.dll = no Sora, nothing else changes.
//   TOTK_SORA_RELOAD=0   load sora_mod.dll itself, once, never reload
//
// The driver calls back into the game through the SORA_API functions below (totk.dll.a, written by the link).
// It runs on the game thread, once per player update: the set sora's site in the player update (main+0x2b0390,
// recomp/patches-v143.txt) calls sora_player_hook through patch page +0xf40. The camera pose comes from freecam.c's
// site (set freecam, TOTK_FREECAM_PATCH=1), which calls sora_cam_tap for each camera component it updates.
// (s320) While a menu stops the player update, the present calls the driver's optional sora_mod_present instead
// (sora_host_present, runtime/sora_present.h), never at the same time as sora_mod_frame (one busy flag).
#include <math.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

#include "cfg.h"
#include "dispatch.h"
#include "fs.h"
#include "host.h"
#include "layout.h"
#include "sora_attach.h"
#include "sora_draw.h"
#include "sora_ebody.h"
#include "sora_host.h"
#include "sora_input.h"
#include "sora_pause.h"
#include "sora_present.h"
#include "sora_world.h"

#if __has_include("patches.h")
#include "patches.h"
#endif

#define SORA_API __declspec(dllexport)
#define RELOAD_CHECK 15

#define HOST_SORA_PLAYER (RT_PATCH_PAGE + 0xf40)

// ---- what the hooks saw (game thread)
static uint64_t g_state, g_actor;   // the player update's x19 (player state) and x21 ([state + 0x18], the Player actor)
static unsigned g_updates;          // player updates since the start
static struct { double eye[3], target[3]; float fovy; unsigned seen; } g_cam;   // seen: g_updates at the last tap

static int readable(uint64_t a, uint64_t n) { return a && mem_guest_readable(a, n); }
void sora_attach_frame(void);   // sora_attach_win.c
static uint64_t ptr_at(uint64_t a) { return readable(a, 8) ? *(const uint64_t *)(uintptr_t)a : 0; }

// Camera component fields (freecam.c): eye +0xe8 and target +0x110 (doubles), vertical view angle +0x13c (float). A
// 1.4.3 frame updates three components; two carry the player camera's pose, the third rests at eye (0, 0, 10).
void sora_cam_tap(uint64_t cam) {
    if (!readable(cam + 0xe8, 0x140 - 0xe8)) return;
    const double *eye = (const double *)(uintptr_t)(cam + 0xe8), *target = (const double *)(uintptr_t)(cam + 0x110);
    if (eye[0] == 0 && eye[1] == 0 && eye[2] == 10) return;
    for (int i = 0; i < 3; i++) g_cam.eye[i] = eye[i], g_cam.target[i] = target[i];
    g_cam.fovy = *(const float *)(uintptr_t)(cam + 0x13c);
    sora_cam_pose(cam, g_cam.eye, g_cam.target, &g_cam.fovy);   // (s321 e1) the driver's override, when written to this one
    g_cam.seen = g_updates ? g_updates : 1;
}

// ---- the bridge the driver links against
// The Player actor's position (+0x2b4), from the hook's actor once it ran, else the scene walk of frame_rate.c.
SORA_API int sora_totk_link_pos(float xyz[3]) {
    if (g_actor && readable(g_actor + 0x2b4, 12)) {
        memcpy(xyz, (const void *)(uintptr_t)(g_actor + 0x2b4), 12);
        return 1;
    }
    return frame_step_player_pos(xyz);
}
// The player update's state struct and Player actor (0 before the first update).
SORA_API int sora_totk_player(uint64_t *state, uint64_t *actor) {
    if (state) *state = g_state;
    if (actor) *actor = g_actor;
    return g_actor != 0;
}
SORA_API unsigned sora_totk_updates(void) { return g_updates; }
// The action verb the player update reads (main+0x2b0394..0x2b03b4): actor +0x228 -> +0x158 -> +0x1f0 -> +0x28, or
// +0x4c when that is 0x11c. -1 when the chain is not there.
SORA_API int sora_totk_verb(void) {
    uint64_t as = ptr_at(ptr_at(ptr_at(g_actor + 0x228) + 0x158) + 0x1f0);
    if (!readable(as + 0x28, 0x28)) return -1;
    uint32_t v = *(const uint32_t *)(uintptr_t)(as + 0x28);
    return (int)(v == 0x11c ? *(const uint32_t *)(uintptr_t)(as + 0x4c) : v);
}
// The player camera's pose from the last camera update; 0 when none was seen (set freecam off) or none since the
// last player update but one.
SORA_API int sora_totk_camera(double eye[3], double target[3], float *fovy) {
    if (!g_cam.seen || g_updates - g_cam.seen > 1) return 0;
    for (int i = 0; i < 3; i++) eye[i] = g_cam.eye[i], target[i] = g_cam.target[i];
    if (fovy) *fovy = g_cam.fovy;
    return 1;
}
SORA_API double sora_totk_world_s(void) {
    int64_t us = frame_step_world_us();
    return us < 0 ? -1.0 : (double)us / 1e6;
}
SORA_API void sora_totk_log(const char *msg) { rt_logf("[sora] %s\n", msg); }
// Link's own facing (s318, main+0x2b05c8): the Player actor's rotation, row-major 3x3 at +0x2c0, forward = column 2
// (m02 +0x2c8, m22 +0x2e0): *yaw = atan2f(m02, m22) (rad, direction (sin, cos) in world x, z). 0 (yaw untouched) before
// the first update, when the matrix is not readable or when forward is (nearly) vertical.
SORA_API int sora_totk_link_face(float *yaw) {
    if (!g_actor || !readable(g_actor + 0x2c0, 0x24)) return 0;
    const float *m = (const float *)(uintptr_t)(g_actor + 0x2c0);
    if (!(m[2] * m[2] + m[8] * m[8] > 0.25f)) return 0;
    if (yaw) *yaw = atan2f(m[2], m[8]);
    return 1;
}

// ---- (s320 move) Legend of Kairi's KH2 velocity servo, TotK side (LoK: sw-a41 runtime/linkpos.c linkpos_set_velocity /
// linkpos_set_velocity_y / linkpos_set_link_yaw). Link moves with a character controller (Cct), not a free body
// (D:/SoraBotW/recon/s320/S320_HELPER_RECON2.md R3): cct = [[[[[actor + 0x228] + 0x50] + 0x20] + 0x10] + 8]. Its move
// request is a block at [cct + 0x20]: +0x1a8 the unit direction, +0x1c0 the speed m/s (+0x1c4 a scale, 1 on foot), set
// by cct->vt[0x70] (main+0xb16308: vt[0x48] direction + vt[0x68] speed) and by Link's own player code, which rewrites
// it AFTER the player hook in the same update (s320 probe t2: 4.80 at the hook's end, 0.00 at the next Cct call).
// The physics step reads it in main+0x560ab0 (the Cct's per-step velocity, an indirect call: dispatchable): cct =
// [[x3 + 0x58] + 8]. So the servo reroutes that function: on Link's cct, while the driver keeps a request on (renewed
// every update), the request block gets our velocity just before the step reads it (the last word, whatever Link's
// code wrote), then the step runs. No request ever = no reroute = exactly today's game. Requests lapse after
// MOVE_HOLD_UPDATES updates without a renewal (a driver that stopped gives Link back his own physics).
#define MOVE_HOLD_UPDATES 2
#define MOVE_STEP_FN 0x560ab0ull   // main+: the Cct velocity step (1.4.3)
static struct {
    float v[3];          // the request (m/s, world x y z)
    int on, on_y;        // x / z, y requested
    unsigned at;         // g_updates when renewed
    uint64_t cct, fn;    // Link's cct; the step function rerouted (0: not yet)
    GuestFn orig;        // its lifted function
    float buf[4];        // the velocity written (m/s)
    atomic_uint calls, calls_link, replaced;   // step calls since the start: all, Link's cct, with our request
    float game_v[3];     // Link's own request (direction * speed) at the last step (log)
    unsigned mode;       // the step mode at Link's last step (0 ground, 1 air, 2+ other)
    unsigned leveled;    // ground steps whose slope share was scaled to the level speed (log)
    float yaw; int yaw_on; unsigned yaw_at;
    unsigned yaw_kept, yaw_lost; float yaw_last; int yaw_wrote;
    float want_y;        // the rise this step's velocity hook wrote (m/s; NaN = none), for the apply module
    unsigned y_fix; float y_seen, y_want;   // apply-module steps whose rise was cut on the way, and the last cut (log)
    GuestFn face_orig;   // the Cct's apply module (MOVE_FACE_FN), rerouted at the first yaw request
    atomic_uint face_steps;   // Link's steps given our turn rate (log)
    float face_dt, face_w;    // the step's dt and the last turn rate written (rad/s, log)
    float slope_cos;     // (s321 rollfix) cos of the slope max (sora_totk_set_slope_max); 0 = off (TotK's own ground share)
    unsigned steep;      // ground steps whose rising face was steeper than the max (log)
    float rise_cap;      // (s321 rollfix) the rise a steep face may give (m/s) while the floor ahead is walkable; < 0 = none
    unsigned edges;      // steep-face steps taken as a step / slope edge at the capped rise (log)
} g_mv;
static uint64_t link_cct(void) {
    uint64_t h = ptr_at(ptr_at(ptr_at(ptr_at(g_actor + 0x228) + 0x50) + 0x20) + 0x10);
    uint64_t c = ptr_at(h + 8);
    return c && readable(c, 8) && ptr_at(c) ? c : 0;
}
static int mv_req_live(void) { return g_mv.on && g_updates - g_mv.at <= MOVE_HOLD_UPDATES; }
static void mv_write_rq(uint64_t cct, const float *v);
static void cct_step_hook(Cpu *c) {
    atomic_fetch_add_explicit(&g_mv.calls, 1, memory_order_relaxed);
    uint64_t cct = ptr_at(ptr_at(c->x[3] + 0x58) + 8);
    if (cct && cct == g_mv.cct) {
        atomic_fetch_add_explicit(&g_mv.calls_link, 1, memory_order_relaxed);
        g_mv.want_y = NAN;   // (set again below for a rise this step)
        uint64_t rq = ptr_at(cct + 0x20);
        if (readable(rq + 0x1a8, 0x1c)) {
            const float *d = (const float *)(uintptr_t)(rq + 0x1a8), sp = *(const float *)(uintptr_t)(rq + 0x1c0);
            g_mv.game_v[0] = d[0] * sp, g_mv.game_v[1] = d[1] * sp, g_mv.game_v[2] = d[2] * sp;
        }
        // The step's mode (x0 + 0x50: 0 = on the ground, vt main+0x36cf080: out += the request, projected on the
        // ground; 1 = in the air, vt main+0x392b588: out += the last body velocity + gravity (ctx +0x1c = -29 m/s^2)
        // * dt, the request unused; 2 = other: never driven). s320 probe t5.
        uint32_t mode = readable(c->x[0] + 0x50, 4) ? *(const uint32_t *)(uintptr_t)(c->x[0] + 0x50) : 9;
        g_mv.mode = mode;
        if (mv_req_live() && mode <= 1) {
            // (the request is level: a y in it would be projected on the floor as a horizontal push, s320 run m2;
            // a y request is the output override below)
            g_mv.buf[0] = g_mv.v[0], g_mv.buf[1] = 0, g_mv.buf[2] = g_mv.v[2];
            mv_write_rq(cct, g_mv.buf);   // (ground: the step itself follows the slope with it)
            atomic_fetch_add_explicit(&g_mv.replaced, 1, memory_order_relaxed);
            uint64_t out = c->x[2];
            if (!readable(out, 12)) { __attribute__((musttail)) return g_mv.orig(c); }
            float o0[3];
            memcpy(o0, (const void *)(uintptr_t)out, 12);
            g_mv.orig(c);
            // the step's own share replaced by ours: air = x / z (+ y when asked); ground with a y request = y (a takeoff)
            float *o = (float *)(uintptr_t)out;
            if (mode == 1) o[0] = o0[0] + g_mv.v[0], o[2] = o0[2] + g_mv.v[2];
            if (mode == 0) {
                // KH2's level speed on a slope (LoK slope_follow: the asked speed is horizontal, the floor adds the
                // rise): TotK's ground step gives the speed ALONG the floor, so its share is scaled back up to the
                // asked horizontal speed, only when that share is our request (its length = the asked speed) and
                // at most x2 (60 degrees; TotK's own steep-slope limit stays)
                float d[3] = {o[0] - o0[0], o[1] - o0[1], o[2] - o0[2]}, dh = hypotf(d[0], d[2]);
                float vh = hypotf(g_mv.v[0], g_mv.v[2]), dl = sqrtf(dh * dh + d[1] * d[1]);
                // (s321 rollfix) LoK's slope max (slope_follow: the floor adds a rise only while it is walkable, n.y >=
                // cos 40 deg; steeper rock stays the game's: BotW's character controller stops the level push there
                // like a wall). TotK's ground step instead carries the push up whatever face it stands against (s320
                // r3: the roll ran up a 58 deg rock at 19 m/s and left it 5 m up). While the driver sets a slope max:
                // the face's normal from our level push v and the step's share d (d = v projected on the face, its
                // length kept: n is along v - d (v.d) / |d|^2, outward), and a rising face steeper than the max gets
                // no rise and no push into it (the share along it stays): Sora stops at it, as at a wall.
                // Unless the driver's floor ray ahead found a walkable floor (sora_totk_set_rise_cap): then the face
                // is the edge of a step or of a walkable slope (LoK: steps stay the game's step-up, a walkable slope
                // gives slope_follow's rise): the level push goes on and the rise is at most that cap.
                if (g_mv.slope_cos > 0 && vh > 0.05f && d[1] > 0.02f * vh && fabsf(dl - vh) < 0.05f * vh) {
                    float vd = g_mv.v[0] * d[0] + g_mv.v[2] * d[2], dd = dl * dl;
                    float n[3] = {-(g_mv.v[0] - d[0] * vd / dd), d[1] * vd / dd, -(g_mv.v[2] - d[2] * vd / dd)};
                    float nl = sqrtf(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]), nh = hypotf(n[0], n[2]);
                    if (nl > 1e-4f && nh > 1e-4f && n[1] / nl < g_mv.slope_cos && g_mv.rise_cap >= 0) {
                        float k = dh > 1e-4f && vh / dh < 2.0f ? vh / dh : 2.0f, r = d[1] * k < g_mv.rise_cap ? d[1] * k : g_mv.rise_cap;
                        if (g_mv.edges++ < 12 || g_mv.edges % 300 == 0)
                            rt_logf("[sora-move] steep face at a walkable floor: n.y %.2f (%.0f deg): rise %.2f m/s capped to %.2f, level push %.2f m/s kept (#%u)\n",
                                    n[1] / nl, acosf(n[1] / nl) * 57.29578f, d[1] * k, r, vh, g_mv.edges);
                        o[0] = o0[0] + g_mv.v[0], o[1] = o0[1] + r, o[2] = o0[2] + g_mv.v[2];
                        dh = 0;   // (no level-speed scaling below)
                    } else if (nl > 1e-4f && nh > 1e-4f && n[1] / nl < g_mv.slope_cos) {
                        float hx = n[0] / nh, hz = n[2] / nh, into = g_mv.v[0] * hx + g_mv.v[2] * hz, w[2] = {g_mv.v[0], g_mv.v[2]};
                        if (into < 0) w[0] -= into * hx, w[1] -= into * hz;
                        if (g_mv.steep++ < 12 || g_mv.steep % 300 == 0)
                            rt_logf("[sora-move] steep face: n.y %.2f (%.0f deg, max %.0f): rise %.2f m/s and %.2f m/s into it removed, %.2f m/s along it kept (#%u)\n",
                                    n[1] / nl, acosf(n[1] / nl) * 57.29578f, acosf(g_mv.slope_cos) * 57.29578f, d[1], -into, hypotf(w[0], w[1]), g_mv.steep);
                        o[0] = o0[0] + w[0], o[1] = o0[1], o[2] = o0[2] + w[1];
                        dh = 0;   // (no level-speed scaling below)
                    }
                }
                if (vh > 0.05f && dh > 0.05f && fabsf(dl - vh) < 0.05f * vh && dh < vh * 0.999f) {
                    float k = vh / dh > 2.0f ? 2.0f : vh / dh;
                    o[0] = o0[0] + d[0] * k, o[1] = o0[1] + d[1] * k, o[2] = o0[2] + d[2] * k;
                    g_mv.leveled++;
                }
            }
            if (g_mv.on_y) o[1] = o0[1] + g_mv.v[1];
            g_mv.want_y = g_mv.on_y && g_mv.v[1] > 0 ? o[1] : NAN;   // (a rise: cct_face_hook checks it reached the apply module)
            return;
        }
    }
    if (cct && cct != g_mv.cct && sora_ebody_step(c, cct, g_mv.orig)) return;   // (s321 airhold: a lifted enemy's Cct, sora_ebody_win.c)
    __attribute__((musttail)) return g_mv.orig(c);
}
// the reroute, once, on the game thread
static int mv_hook_once(void) {
    if (g_mv.orig) return 1;
    static int failed;
    if (failed) return 0;
    uint64_t fn = MOD_MAIN_BASE + MOVE_STEP_FN;
    GuestFn f = rt_dispatch_lookup(fn);
    if (!f) { failed = 1; rt_logf("[sora-move] no Cct velocity step at main+%#llx: no servo\n", MOVE_STEP_FN); return 0; }
    g_mv.orig = f, g_mv.fn = fn, g_mv.cct = link_cct(), g_mv.want_y = NAN;
    if (!rt_dispatch_reroute(fn, cct_step_hook)) {
        g_mv.orig = NULL, failed = 1;
        rt_logf("[sora-move] cannot reroute the Cct velocity step main+%#llx: no servo\n", MOVE_STEP_FN);
        return 0;
    }
    rt_logf("[sora-move] Cct velocity servo on: step main+%#llx, cct %#llx vt main+%#llx\n", MOVE_STEP_FN,
            (unsigned long long)g_mv.cct, (unsigned long long)(ptr_at(g_mv.cct) - MOD_MAIN_BASE));
    return 1;
}
int sora_host_cct_hook(void) { return mv_hook_once(); }   // (s321 airhold: sora_ebody_win.c's enemy lifts use the same reroute)
// Link's horizontal velocity (vx, vz m/s, world) from the next physics step on, while renewed every update; on 0 = the
// game's own. Game thread (sora_mod_frame).
SORA_API void sora_totk_set_velocity(int on, float vx, float vz) {
    if (on && !mv_hook_once()) on = 0;
    g_mv.on = on, g_mv.v[0] = vx, g_mv.v[2] = vz, g_mv.at = g_updates;
    if (!on) g_mv.on_y = 0;
}
// the vertical velocity too (m/s, on top of sora_totk_set_velocity, which must be on); off = the game's gravity / ground
SORA_API void sora_totk_set_velocity_y(int on, float vy) { g_mv.on_y = on, g_mv.v[1] = vy; }
// (s321 rollfix) the ground step's slope max for our push (degrees, 0 < deg < 90; else off = the step's own share as
// before): a rising face steeper than this stops the push like a wall (cct_step_hook). Kept until changed.
SORA_API void sora_totk_set_slope_max(float deg) {
    float c = deg > 0 && deg < 90 ? cosf(deg / 57.29578f) : 0;
    if (c != g_mv.slope_cos) rt_logf("[sora-move] ground step slope max %.0f deg (0 = off: the step's own share)\n", c > 0 ? deg : 0.0f);
    g_mv.slope_cos = c;
}
// (s321 rollfix) what the floor ahead allows a steep face's rise this update (m/s; < 0 = no walkable floor ahead: the
// slope max stops the push). The driver's floor ray (LoK slope_follow's) sets it every update; kept until changed.
SORA_API void sora_totk_set_rise_cap(float cap) { g_mv.rise_cap = cap; }
// Link's Cct velocity as the game's getter returns it (vt[0x118]); 0 when there is no cct. Game thread.
static uint8_t g_mv_cpu_save[sizeof(Cpu)];
SORA_API int sora_totk_link_vel(float v[3]) {
    uint64_t cct = link_cct(), vt = cct ? ptr_at(cct) : 0, fn = vt ? ptr_at(vt + 0x118) : 0;
    Cpu *c = kern_cpu();
    if (!fn || !c || !rt_dispatch_lookup(fn)) return 0;
    memcpy(g_mv_cpu_save, c, sizeof(Cpu));
    c->sp = ((c->sp - 0x400) & ~15ull) - 0x100;
    uint64_t r = rt_call(c, fn, 1, cct);
    memcpy(c, g_mv_cpu_save, sizeof(Cpu));
    if (!readable(r, 12)) return 0;
    memcpy(v, (const void *)(uintptr_t)r, 12);
    return 1;
}
// ---- (s321 rollfix) the world ray cast, LoK's linkpos_raycast (sw-a41 runtime/linkpos.c: users there slope_follow,
// the walk-off guard's walkoff_floor, the floor ray, the ledge hold). TotK's own: Link's ground probe main+0x1cfaeb0
// (from his feet + 1.65 m to 6 m below them) builds a query on its stack and calls the ray wrapper main+0x2b6900
// (from, to, query, filter, layer 0x26, 0); the filter comes from main+0xb694d0 (x0 = Link's Cct body [cct + 0x18],
// x8 = the 8-byte filter out: u32 + bool). Results (S320_HELPER_RECON2.md R1; the probe reads +0x24 at main+0x1cfb03c):
// query +0x20 hit (u8), +0x24 the hit point, +0x30 the normal. The query is the probe's, field for field
// (main+0x1cfaec8..0x1cfaf84), built on the guest stack below the caller's frame, as sora_totk_link_vel's call does.
// Game thread only (the driver frame). Never called = nothing changes. -1 = no ray here (no Link / no cpu).
#define RAY_FN 0x2b6900ull           // main+: bool ray(from, to, query, filter, layer, 0)
#define RAY_FILTER_FN 0xb694d0ull    // main+: filter(body) -> [x8]
#define RAY_QUERY_VT 0x361da20ull    // main+: the query's vtable (adrp 0x361d000 + 0xa10 + 0x10)
#define RAY_QUERY_SUB 0x39294a0ull   // main+: query +0x128 (adrp 0x3929000 + 0x490 + 0x10)
#define RAY_LAYER 0x26               // Link's ground probe's layer
static uint8_t g_ray_cpu_save[sizeof(Cpu)];
static unsigned g_ray_calls, g_ray_hits;
// (s322 lokgaps) sora_totk_raycast_layer: the same cast with another layer argument (layer < 0 = RAY_LAYER, Link's ground
// probe's) + the hit's material, the query's u32 at +0x48 (S320_HELPER_RECON2.md R1: the AI node
// QueryPhysicsRayCastDistanceToGround hands it out as HitMaterial; 0 without a hit). The ray wrapper's callers pass the
// layers 0x20 / 0x25 / 0x26 / 0x80 / 0xb / 0x2c (the lifted calls of main+0x2b6900); measured s322 (lokgaps wd4, the pool
// Beneath Hyrule Castle): 0x26 and 0xb stop on the water surface (material 0x26), 0x20 / 0x25 / 0x80 / 0x2c go through it to
// the pool bed. The party's floor ray uses it to wade as LoK's (linkpos_raycast: ground layers only, no water).
static int ray_cast_q(const float from[3], const float to[3], float hit[3], float normal[3], uint32_t *mat, int layer);
SORA_API int sora_totk_raycast(const float from[3], const float to[3], float hit[3], float normal[3]) {
    return ray_cast_q(from, to, hit, normal, NULL, -1);
}
SORA_API int sora_totk_raycast_layer(const float from[3], const float to[3], float hit[3], float normal[3], uint32_t *mat, int layer) {
    if (mat) *mat = 0;
    if (layer >= 0 && layer != 0x20 && layer != 0x25 && layer != 0x26 && layer != 0x80 && layer != 0xb && layer != 0x2c) return -1;   // (only the game's own)
    return ray_cast_q(from, to, hit, normal, mat, layer);
}
static int ray_cast_q(const float from[3], const float to[3], float hit[3], float normal[3], uint32_t *mat, int layer) {
    uint64_t cct = link_cct(), body = cct ? ptr_at(cct + 0x18) : 0;
    uint64_t fn = MOD_MAIN_BASE + RAY_FN, ff = MOD_MAIN_BASE + RAY_FILTER_FN;
    Cpu *c = kern_cpu();
    if (!body || !c || !from || !to || !rt_dispatch_lookup(fn) || !rt_dispatch_lookup(ff)) return -1;
    uint64_t buf = (c->sp - 0x800) & ~15ull;   // query 0x180, from +0x180, to +0x190, filter +0x1a0
    if (!readable(buf - 0x200, 0x3c0)) return -1;
    memcpy(g_ray_cpu_save, c, sizeof(Cpu));
    uint8_t *q = (uint8_t *)(uintptr_t)buf;
    memset(q, 0, 0x1c0);
    *(uint64_t *)(q + 0x0) = MOD_MAIN_BASE + RAY_QUERY_VT;
    *(float *)(q + 0x3c) = -1.0f;
    *(uint64_t *)(q + 0x60) = buf + 0x128;
    *(uint32_t *)(q + 0x90) = 1;
    *(uint32_t *)(q + 0x114) = 1;
    *(uint64_t *)(q + 0x128) = MOD_MAIN_BASE + RAY_QUERY_SUB;
    *(uint64_t *)(q + 0x130) = 0x11;
    *(uint64_t *)(q + 0x138) = 0xffffffffull;
    *(uint64_t *)(q + 0x140) = ~0ull;
    *(uint64_t *)(q + 0x150) = 1;
    memcpy(q + 0x180, from, 12), memcpy(q + 0x190, to, 12);
    c->sp = buf - 0x200;
    c->x[8] = buf + 0x1a0;
    rt_call(c, ff, 1, body);
    uint64_t r = rt_call(c, fn, 6, buf + 0x180, buf + 0x190, buf, buf + 0x1a0, (uint64_t)(layer < 0 ? RAY_LAYER : layer), (uint64_t)0);
    memcpy(c, g_ray_cpu_save, sizeof(Cpu));
    int got = (r & 1) && q[0x20];
    if (got) {
        if (hit) memcpy(hit, q + 0x24, 12);
        if (normal) memcpy(normal, q + 0x30, 12);
        if (mat) memcpy(mat, q + 0x48, 4);
    }
    if (!g_ray_calls++) rt_logf("[sora-move] world ray cast on: main+%#llx layer %#x (first cast: %s)\n", RAY_FN, RAY_LAYER, got ? "hit" : "no hit");
    g_ray_hits += got;
    return got;
}
// counters for the driver's log: Cct step calls (all / Link's / with our request), Link's own last request (m/s)
// the Cct step mode at Link's last physics step: 0 on the ground, 1 in the air, 2+ other (climb / swim / ...: never
// driven), -1 before the servo's first request (the step is not watched then)
SORA_API int sora_totk_cct_mode(void) { return g_mv.orig ? (int)g_mv.mode : -1; }
SORA_API void sora_totk_vel_stats(unsigned out[3], float game_v[3]) {
    if (out) out[0] = atomic_load(&g_mv.calls), out[1] = atomic_load(&g_mv.calls_link), out[2] = atomic_load(&g_mv.replaced);
    if (game_v) memcpy(game_v, g_mv.game_v, 12);
}
// ---- (s320 move2) Link's facing through his physics body. TotK rebuilds the actor's rotation (+0x2c0) every update
// from physics (s320 move2 probes w1-w13): the actor sync main+0x257310 copies the Cct body's pose [cct + 0x18] + 0x98,
// which the physics job (main+0x1cba0, inlined) copies from the Havok body; the solver (main+0x11cecc0 /
// main+0x1262960) turns that body by its motion's angular velocity, and the only writer of that angular velocity is
// the Cct's last step module, main+0x614084 (vt+0x48 of Link's 16th Cct module; its x2 block: +0 linear, +0xc the
// angular velocity "next_angular_velocity", world rad/s; it queues both on the body's pending block, flag 0x100, and
// main+0x182410 hands them to hknp at main+0x11c8f90). Link's own turn (the Cct face module main+0x2991c84: toward
// the request direction +0x1a8, clamped) is one of the modules before it. So the bridge reroutes main+0x614084: on
// Link's cct, while a yaw is asked (renewed every update), the angular velocity becomes the one that turns the body
// from its pose at this step to the asked yaw in exactly this step: (yaw - now) / dt (dt = the step context + 0x44,
// written by module 0 main+0x23e56c), y only. The solver then turns him, the pose copy + the actor sync carry it,
// and nothing rebuilds it back. No yaw request ever = no reroute.
#define MOVE_FACE_FN 0x614084ull   // main+: the Cct's apply module (1.4.3)
static void cct_face_hook(Cpu *c) {
    uint64_t cct = ptr_at(ptr_at(c->x[3] + 0x58) + 8);
    float wy = g_mv.want_y;
    if (cct && cct == g_mv.cct && wy == wy) {
        // (s320 move2, the jump's first update: the rise cct_step_hook wrote, cut by a ground module between it and
        // this one, is put back: the take-off rises the arc's full first step, as KH2's)
        g_mv.want_y = NAN;
        float *o = readable(c->x[2], 12) ? (float *)(uintptr_t)c->x[2] : NULL;
        if (o && o[1] < wy - 1e-3f) g_mv.y_seen = o[1], g_mv.y_want = wy, g_mv.y_fix++, o[1] = wy;
    }
    if (cct && cct == g_mv.cct && g_mv.yaw_on && g_updates - g_mv.yaw_at <= MOVE_HOLD_UPDATES) {
        uint64_t bd = ptr_at(cct + 0x18), out = c->x[2];
        float dt = readable(c->x[3] + 0x44, 4) ? *(const float *)(uintptr_t)(c->x[3] + 0x44) : 0;
        if (bd && readable(bd + 0x98, 0x30) && readable(out, 0x18) && dt > 1e-4f && dt < 0.25f) {
            const float *b = (const float *)(uintptr_t)(bd + 0x98);   // 3x4 rows of 4: row 0 = (cos, 0, sin) at yaw
            if (b[2] * b[2] + b[10] * b[10] > 0.25f) {
                float now = atan2f(b[2], b[10]), d = remainderf(g_mv.yaw - now, 6.2831853f);
                float *o = (float *)(uintptr_t)out;
                o[3] = 0, o[4] = d / dt, o[5] = 0;
                g_mv.face_dt = dt, g_mv.face_w = o[4];
                atomic_fetch_add_explicit(&g_mv.face_steps, 1, memory_order_relaxed);
            }
        }
    }
    if (cct && cct != g_mv.cct) sora_ebody_face(c, cct);   // (s324 tcoop03d: a co-op puppet's facing, sora_ebody_win.c)
    __attribute__((musttail)) return g_mv.face_orig(c);
}
static int mv_face_hook_once(void) {
    if (g_mv.face_orig) return 1;
    static int failed;
    if (failed) return 0;
    uint64_t fn = MOD_MAIN_BASE + MOVE_FACE_FN;
    GuestFn f = rt_dispatch_lookup(fn);
    g_mv.face_orig = f, g_mv.want_y = NAN;
    if (!f || !rt_dispatch_reroute(fn, cct_face_hook)) {
        g_mv.face_orig = NULL, failed = 1;
        rt_logf("[sora-move] cannot reroute the Cct apply module main+%#llx: no face bridge\n", MOVE_FACE_FN);
        return 0;
    }
    g_mv.cct = link_cct();
    rt_logf("[sora-move] Link face bridge on: Cct apply module main+%#llx, cct %#llx\n", MOVE_FACE_FN, (unsigned long long)g_mv.cct);
    return 1;
}
int sora_host_face_hook(void) { return mv_face_hook_once(); }   // (s324 tcoop03d: sora_ebody_win.c's enemy facing uses it)
// Link's facing = yaw (rad, direction (sin, cos) in world x, z, as sora_totk_link_face reads it): his physics body is
// turned to it at the next step (the bridge above) and the actor's rotation is written after the driver's frame too
// (for the rest of this update); renewed every update (LoK: linkpos_set_link_yaw, applied once a frame).
SORA_API void sora_totk_set_link_yaw(float yaw) {
    if (yaw == yaw && !mv_face_hook_once()) { g_mv.yaw_on = 0; return; }
    g_mv.yaw = yaw, g_mv.yaw_on = yaw == yaw, g_mv.yaw_at = g_updates;
}
// The Cct's move request as its vt+0x70 (main+0xb16308) writes it, in memory: [cct + 0x20] = the request block, +0x1a8
// the unit direction (vt+0x48 main+0xb163c0), +0x1c0 the speed m/s (vt+0x68 main+0xb1638c), +0x18 |= 2 when either
// changed, +0x2f4 |= 1 (direction given). v = g_mv.buf (m/s).
static void mv_write_rq(uint64_t cct, const float *v) {
    uint64_t rq = ptr_at(cct + 0x20);
    if (!rq || !readable(rq + 0x18, 0x2e0)) return;
    float *d = (float *)(uintptr_t)(rq + 0x1a8), *sp = (float *)(uintptr_t)(rq + 0x1c0);
    uint32_t *fl = (uint32_t *)(uintptr_t)(rq + 0x18), *dg = (uint32_t *)(uintptr_t)(rq + 0x2f4);
    float len = sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
    int changed = 0;
    if (len > 1.1920929e-7f) {
        for (int i = 0; i < 3; i++) changed |= fabsf(d[i] - v[i] / len) > 1.1920929e-7f, d[i] = v[i] / len;
        *dg |= 1;
    } else len = 0;
    changed |= fabsf(*sp - len) > 1.1920929e-7f;
    *sp = len;
    if (changed) *fl |= 2;
}
// after the driver's frame (sora_player_hook): the velocity once more (the last word before the physics step) + the yaw
static void move_apply(void) {
    if (!g_mv.orig && !g_mv.yaw_on) return;   // (never asked: nothing, not even a read)
    if (g_mv.orig || g_mv.face_orig) g_mv.cct = link_cct();   // (Link's cct for the step hooks; it changes with a reload)
    float *m = g_actor && readable(g_actor + 0x2c0, 0x24) ? (float *)(uintptr_t)(g_actor + 0x2c0) : NULL;
    static unsigned y_logged;
    if (g_mv.y_fix != y_logged && y_logged < 8)
        rt_logf("[sora-move] rise put back at the apply module: %.3f of %.3f m/s (#%u)\n", g_mv.y_seen, g_mv.y_want, g_mv.y_fix), y_logged = g_mv.y_fix;
    if (m && g_mv.yaw_wrote) {   // did our last write survive the game's update? (log: lost high = the game rebuilds it)
        float d = remainderf(atan2f(m[2], m[8]) - g_mv.yaw_last, 6.2831853f);
        if (fabsf(d) < 0.01f) g_mv.yaw_kept++;
        else g_mv.yaw_lost++;
        unsigned n = g_mv.yaw_kept + g_mv.yaw_lost;
        if (n == 300 || n % 3600 == 0) rt_logf("[sora-move] link face: our yaw kept %u / lost %u updates (bridge steps %u, dt %.4f, "
                                               "last %.2f rad/s); level-speed slope steps %u, steep faces %u (at a walkable floor %u); ray casts %u, %u hits\n", g_mv.yaw_kept, g_mv.yaw_lost,
                                               atomic_load(&g_mv.face_steps), g_mv.face_dt, g_mv.face_w, g_mv.leveled, g_mv.steep, g_mv.edges, g_ray_calls, g_ray_hits);
    }
    g_mv.yaw_wrote = 0;
    if (m && g_mv.yaw_on && g_updates - g_mv.yaw_at <= 1 && m[4] > 0.9f) {
        // the actor's rotation (+0x2c0, 3x3), for the rest of this update; the next physics step turns the body to
        // the same yaw (cct_face_hook), and the actor sync then copies that. (The body's own pose is NOT written:
        // the bridge reads it as "now"; s320 move2.)
        float s = sinf(g_mv.yaw), co = cosf(g_mv.yaw);
        m[0] = co, m[1] = 0, m[2] = s, m[3] = 0, m[4] = 1, m[5] = 0, m[6] = -s, m[7] = 0, m[8] = co;
        g_mv.yaw_wrote = 1, g_mv.yaw_last = g_mv.yaw;
    }
}
// A setting for the driver, as the exe reads its own (cfg.c cfg_get): the environment, else the totk.ini key (the name
// without TOTK_), else NULL. getenv in the driver would miss the totk.ini keys.
SORA_API const char *sora_totk_cfg(const char *name) { return name ? cfg_get(name) : NULL; }
// (s320 levels) The save slots for Sora's KH2 level sidecar (tools/sora/driver/sora_totk_levels.h): loaded = the slot
// folder (slot_00 ...) whose progress.sav the game read last and *loads how many such reads (fs_save_reads); saved =
// the folder the last save commit wrote and *saves the commits that changed a file (fs_save_commits); profile = the
// profile directory. Any pointer may be NULL. Any thread. The driver looks it up by name (an older exe has none).
SORA_API void sora_totk_save_slots(char *loaded, int lcap, unsigned *loads, char *saved, int scap, unsigned *saves,
                                   char *profile, int pcap) {
    char s[64];
    uint32_t n = fs_save_reads(s, sizeof s);
    if (loads) *loads = n;
    if (loaded && lcap > 0) snprintf(loaded, (size_t)lcap, "%s", s);
    n = fs_save_commits(s, sizeof s);
    if (saves) *saves = n;
    if (saved && scap > 0) snprintf(saved, (size_t)scap, "%s", s);
    if (profile && pcap > 0) snprintf(profile, (size_t)pcap, "%s", fs_profile_dir());
}

// ---- hide Link + his gear (step 5; s318 helper research, D:/SoraBotW/sb/s318/totk/hide/REPORT.md)
// The game's own "only the model" switch (AI node OneShotSetOnlyModelVisible, setter main+0x1b87b50) on Link's model
// component and on the model component of each gear actor of his EquipmentUser. The actor itself stays "visible"
// (actor +0x444 untouched), so AI, physics, camera and the gear's attach to his bones go on (an actor flag or alpha 0
// would make the gear sync main+0x31f548 stop following him).
//   actor: comps = [actor + 0x228]; model component MC = [comps + 0x280]; MC + 0x9c u8 visible; MC + 0xac |= 0x100000
//   = re-apply (the model calc main+0x306e54 sets/clears bit 0 of every shape of the model, then clears the bit).
//   gear: EU = [comps + 0x230]; slot s 0..7 handle EU + 0x20 + s * 0x18 {+8 entry, +0x10 id}; actor [entry + 0x40] when
//   [entry + 0x48] == id; actor +0x24 state (7..11 = going away: skipped).
// Written every update while on (the game's setter only re-applies on a change, and an event may show him again); one
// show pass when it goes off.
//   TOTK_SORA_HIDE=0   never hide Link (debug: Link + Sora both drawn)
static int g_hide_want, g_hide_on, g_hide_cfg = -1;
static unsigned g_hide_updates, g_hide_models;
static uint64_t g_hide_mc;          // Link's MC as hidden last (read back one update later)
static uint64_t g_hide_gear[8], g_hide_actor;   // the gear actors hidden last update, and whose they were
static uint64_t g_hide_entry[8];    // ... and each one's handle entry + id (s319 rev2 F4: checked before the un-hide)
static int32_t g_hide_id[8];

static int model_only_visible(uint64_t actor, int visible) {
    uint64_t mc = ptr_at(ptr_at(actor + 0x228) + 0x280);
    if (!readable(mc + 0x9c, 0x14)) return 0;
    *(volatile uint8_t *)(uintptr_t)(mc + 0x9c) = visible ? 1 : 0;
    __atomic_fetch_or((uint32_t *)(uintptr_t)(mc + 0xac), 0x100000u, __ATOMIC_RELAXED);
    return 1;
}

// (s321 gear2) A gear actor's model component copies its "only the model" switch (+0x9c) from its owner's (Link's) every
// model calc while its MC +0x108 bit 11 is set (main+0x306e54, the MC calc the gear attach calls: bit n of +0x108 = take
// property n from the parent; bit 11 = +0x9c, re-applied with +0xac |= 0x100000). Both Weapon_Sword_002 and Weapon_Shield_003
// have it (s319 hide log "inherit bit11 1"), so a gear actor shown while Link is hidden (sora_attach.h SORA_ATTACH_SHOW) was
// hidden again by the next calc (s321 gear2 FULL shot: no sword anywhere). While shown that way its bit 11 is cleared; it is
// set again when it is not (the same update) or when it leaves Link's slots. Only bits this code cleared are set again.
static uint64_t g_noinh[8];
static void gear_inherit(uint64_t actor, int inherit) {
    uint64_t mc = ptr_at(ptr_at(actor + 0x228) + 0x280);
    int k = -1;
    for (int i = 0; i < 8; i++) if (g_noinh[i] == actor) k = i;
    if (!readable(mc + 0x108, 2)) return;
    volatile uint16_t *f = (volatile uint16_t *)(uintptr_t)(mc + 0x108);
    if (!inherit && k < 0 && (*f & 0x800)) {
        for (int i = 0; i < 8 && k < 0; i++) if (!g_noinh[i]) k = i;
        if (k < 0) return;
        g_noinh[k] = actor, *f = (uint16_t)(*f & ~0x800);
        rt_logf("[sora-hide] gear %llx: its model no longer takes Link's hidden switch (MC+0x108 bit 11 cleared)\n", (unsigned long long)actor);
    } else if (inherit && k >= 0) {
        g_noinh[k] = 0, *f = (uint16_t)(*f | 0x800);
        rt_logf("[sora-hide] gear %llx: takes Link's hidden switch again (bit 11 set back)\n", (unsigned long long)actor);
    }
}

// (s321 menus) An attach slot with SORA_ATTACH_SHOW whose actor is in none of Link's EquipmentUser slots: the Purah Pad on his
// hip (Accessory_SupportDevice; s321 menus run d1, tk_dl_para: his slots held no gear actor at all, so the Pad is an actor of
// its own, found by name). Its model copies Link's hidden switch the same way (MC+0x108 bit 11, gear_inherit): while the
// slot is live and Link hidden, the bit is cleared and its model shown; when the slot lets go (or Link is shown) the bit is
// set back (only a bit this code cleared, only while the pair still names the actor: id at +0x10, not going away), and
// the next model calc copies Link's switch again. Never asked = nothing.
static struct { uint64_t a; uint32_t id; int cleared; } g_xshow[SORA_ATTACH_SLOTS];
static void xshow_back(int k, int link_hidden) {
    uint64_t a = g_xshow[k].a, mc = ptr_at(ptr_at(a + 0x228) + 0x280);
    int alive = readable(a + 0x10, 0x18) && *(const uint32_t *)(uintptr_t)(a + 0x10) == g_xshow[k].id &&
                *(const uint32_t *)(uintptr_t)(a + 0x24) - 7u >= 5u;
    if (alive && readable(mc + 0x108, 2)) {
        if (g_xshow[k].cleared) *(volatile uint16_t *)(uintptr_t)(mc + 0x108) |= 0x800;
        model_only_visible(a, !link_hidden);
    }
    rt_logf("[sora-hide] extra %llx: let go, %s\n", (unsigned long long)a, alive ? "takes Link's switch again" : "gone (not touched)");
    g_xshow[k].a = 0;
}
static void show_extra(int on, const uint64_t gear[8]) {
    uint64_t al[SORA_ATTACH_SLOTS];
    uint32_t il[SORA_ATTACH_SLOTS];
    int n = on ? sora_attach_show_list(al, il) : 0;
    for (int i = 0; i < n; i++) {
        int in_eu = 0, k = -1;
        for (int s = 0; s < 8; s++) in_eu |= gear[s] == al[i];
        if (in_eu) continue;
        for (int j = 0; j < SORA_ATTACH_SLOTS; j++) if (g_xshow[j].a == al[i] && g_xshow[j].id == il[i]) k = j;
        uint64_t mc = ptr_at(ptr_at(al[i] + 0x228) + 0x280);
        if (!readable(mc + 0x9c, 0x70)) continue;
        volatile uint16_t *f = (volatile uint16_t *)(uintptr_t)(mc + 0x108);
        if (k < 0) {
            for (int j = 0; j < SORA_ATTACH_SLOTS && k < 0; j++) if (!g_xshow[j].a) k = j;
            if (k < 0) continue;
            g_xshow[k].a = al[i], g_xshow[k].id = il[i], g_xshow[k].cleared = (*f & 0x800) != 0;
            rt_logf("[sora-hide] extra %llx id %u (not one of Link's gear slots): shown while Link is hidden (MC+0x9c %u, inherit bit11 %d)\n",
                    (unsigned long long)al[i], il[i], *(const uint8_t *)(uintptr_t)(mc + 0x9c), g_xshow[k].cleared);
        }
        if (*f & 0x800) *f = (uint16_t)(*f & ~0x800), g_xshow[k].cleared = 1;
        model_only_visible(al[i], 1);
    }
    for (int k = 0; k < SORA_ATTACH_SLOTS; k++) {
        if (!g_xshow[k].a) continue;
        int still = 0;
        for (int i = 0; i < n; i++) still |= al[i] == g_xshow[k].a && il[i] == g_xshow[k].id;
        if (!still) xshow_back(k, on);
    }
}

// the gear actor of each EquipmentUser slot (0 = none); returns how many were found. entry / ids (may be NULL) get each
// slot's handle entry + id (0 / -1 when none).
static int link_gear(uint64_t actor, uint64_t gear[8], uint64_t *eu_out, uint64_t entry[8], int32_t ids[8]) {
    uint64_t eu = ptr_at(ptr_at(actor + 0x228) + 0x230);
    if (eu_out) *eu_out = eu;
    for (int s = 0; s < 8; s++) {
        gear[s] = 0;
        if (entry) entry[s] = 0;
        if (ids) ids[s] = -1;
    }
    if (!readable(eu + 0x20, 8 * 0x18)) return 0;
    int n = 0;
    for (int s = 0; s < 8; s++) {
        uint64_t h = eu + 0x20 + (uint64_t)s * 0x18;
        int32_t id = *(const int32_t *)(uintptr_t)(h + 0x10);
        uint64_t e = ptr_at(h + 8);
        if (id == -1 || !readable(e + 0x40, 0x10) || *(const int32_t *)(uintptr_t)(e + 0x48) != id) continue;
        uint64_t g = ptr_at(e + 0x40);
        if (!readable(g + 0x24, 4) || *(const uint32_t *)(uintptr_t)(g + 0x24) - 7u < 5u) continue;
        gear[s] = g;
        if (entry) entry[s] = e;
        if (ids) ids[s] = id;
        n++;
    }
    return n;
}

static void hide_link_log_gear(uint64_t actor) {
    uint64_t gear[8], eu = 0, mc = ptr_at(ptr_at(actor + 0x228) + 0x280);
    int n = link_gear(actor, gear, &eu, NULL, NULL);
    rt_logf("[sora-hide] Link actor %llx MC %llx EU %llx, %d gear actors\n", (unsigned long long)actor,
            (unsigned long long)mc, (unsigned long long)eu, n);
    for (int s = 0; s < 8; s++) {
        if (!gear[s]) continue;
        uint64_t gmc = ptr_at(ptr_at(gear[s] + 0x228) + 0x280), name = ptr_at(gear[s] + 0x218);
        char nm[48];
        int i = 0;
        for (; i < 47 && readable(name + i, 1); i++) {
            char ch = *(const char *)(uintptr_t)(name + i);
            if (ch < 32 || ch > 126) break;
            nm[i] = ch;
        }
        nm[i] = 0;
        rt_logf("[sora-hide]   slot %d gear %llx state %u name '%s' MC %llx inherit bit11 %d\n", s, (unsigned long long)gear[s],
                *(const uint32_t *)(uintptr_t)(gear[s] + 0x24), nm, (unsigned long long)gmc,
                readable(gmc + 0x108, 2) ? (*(const uint16_t *)(uintptr_t)(gmc + 0x108) >> 11) & 1 : -1);
    }
}

// Once per player update, after the driver ran.
static void hide_link_frame(void) {
    if (g_hide_cfg < 0) {
        const char *e = cfg_get("TOTK_SORA_HIDE");
        g_hide_cfg = !(e && *e == '0');
        if (!g_hide_cfg) rt_logf("[sora-hide] off (TOTK_SORA_HIDE=0): Link stays drawn\n");
    }
    int on = g_hide_want && g_hide_cfg && g_actor;
    if (!on && !g_hide_on) return;
    if (on && g_hide_updates == 1 && readable(g_hide_mc + 0x9c, 0x14))   // (read back: did the model calc take it?)
        rt_logf("[sora-hide] read back: MC+0x9c %u, MC+0xac bit 20 %s\n", *(const uint8_t *)(uintptr_t)(g_hide_mc + 0x9c),
                (*(const uint32_t *)(uintptr_t)(g_hide_mc + 0xac) & 0x100000) ? "still set (not consumed yet)" : "clear (consumed)");
    if (on && !g_hide_on) hide_link_log_gear(g_actor);
    uint64_t gear[8], entry[8];
    int32_t ids[8];
    int models = model_only_visible(g_actor, !on);
    g_hide_mc = ptr_at(ptr_at(g_actor + 0x228) + 0x280);
    link_gear(g_actor, gear, NULL, entry, ids);
    for (int s = 0; s < 8; s++)   // (s321 gear2: a gear actor Sora holds, sora_attach.h SORA_ATTACH_SHOW, stays shown)
        if (gear[s]) {
            int keep = on && sora_attach_shows(gear[s]);
            gear_inherit(gear[s], !keep);
            models += model_only_visible(gear[s], !on || keep);
        }
    // A gear actor hidden last update that is in none of his slots now (a thrown or dropped weapon) gets its model
    // back once, unless it is going away (state 7..11). Only last update's pointers of the same Link actor (a load gives
    // a new actor, and old pointers then may be gone). s319 rev2 F4: the pointer is one update old, so the actor may be
    // freed (its memory reused) by now: write only while its handle entry still names it ([entry + 0x48] == the id seen
    // last update and [entry + 0x40] == the same actor), the same test link_gear makes for a live slot.
    int left = 0, gone = 0;
    for (int i = 0; i < 8 && g_hide_actor == g_actor; i++) {
        uint64_t g = g_hide_gear[i], e = g_hide_entry[i];
        int still = 0;
        for (int s = 0; s < 8 && g; s++) still |= gear[s] == g;
        if (!g || still) continue;
        if (!readable(e + 0x40, 0x10) || *(const int32_t *)(uintptr_t)(e + 0x48) != g_hide_id[i] || ptr_at(e + 0x40) != g) {
            gone++;
            continue;
        }
        if (readable(g + 0x24, 4) && *(const uint32_t *)(uintptr_t)(g + 0x24) - 7u >= 5u) gear_inherit(g, 1), left += model_only_visible(g, 1);
    }
    for (int i = 0; i < 8; i++) {   // (a cleared gear that is gone from his slots and was not set back above: forget it)
        int still = 0;
        for (int s = 0; s < 8 && g_noinh[i]; s++) still |= gear[s] == g_noinh[i];
        if (g_noinh[i] && !still) g_noinh[i] = 0;
    }
    show_extra(on, gear);   // (s321 menus: SHOW slots outside his EquipmentUser slots, the Purah Pad)
    if (left) rt_logf("[sora-hide] %d gear model(s) left Link's slots: shown again\n", left);
    if (gone) rt_logf("[sora-hide] %d gear actor(s) left Link's slots and are gone (handle changed): not touched\n", gone);
    for (int s = 0; s < 8; s++) {
        g_hide_gear[s] = on ? gear[s] : 0;
        g_hide_entry[s] = on ? entry[s] : 0;
        g_hide_id[s] = on ? ids[s] : -1;
    }
    g_hide_actor = g_actor;
    if (on != g_hide_on) rt_logf("[sora-hide] Link %s (%d models)\n", on ? "hidden" : "shown again", models);
    else if (models != (int)g_hide_models) {
        rt_logf("[sora-hide] now %d models (gear changed)\n", models);
        hide_link_log_gear(g_actor);
    }
    g_hide_models = (unsigned)models;
    g_hide_on = on;
    g_hide_updates = on ? g_hide_updates + 1 : 0;
}

// The driver asks: 1 = hide Link + his gear every update, 0 = show them again.
SORA_API void sora_totk_hide_link(int on) { g_hide_want = on != 0; }

// (s321 gear2, sora_attach.h) Link's EquipmentUser slot eu: its live gear actor, id, actor name. Game thread.
SORA_API int sora_totk_link_gear(int eu, uint64_t *actor, uint32_t *id, char *name, int cap) {
    uint64_t gear[8];
    if (eu < 0 || eu > 7 || !g_actor || !link_gear(g_actor, gear, NULL, NULL, NULL) || !gear[eu] || !readable(gear[eu] + 0x10, 4)) return 0;
    if (actor) *actor = gear[eu];
    if (id) *id = *(const uint32_t *)(uintptr_t)(gear[eu] + 0x10);
    if (name && cap > 0) {
        uint64_t s = ptr_at(gear[eu] + 0x218);
        int i = 0;
        for (; i < cap - 1 && readable(s + (uint64_t)i, 1); i++) {
            char ch = *(const char *)(uintptr_t)(s + (uint64_t)i);
            if (ch < 32 || ch > 126) break;
            name[i] = ch;
        }
        name[i] = 0;
    }
    return 1;
}

// ---- the loader
static void (*g_frame)(void), (*g_unload)(void);
static SoraModPresentFn g_present;   // the driver's optional paused tick (sora_present.h); set under the busy flag
static char g_dir[MAX_PATH];
static FILETIME g_time;
static int g_live;
static int g_direct;

static int file_time(const char *path, FILETIME *t) {
    WIN32_FILE_ATTRIBUTE_DATA a;
    if (!GetFileAttributesExA(path, GetFileExInfoStandard, &a)) return 0;
    *t = a.ftLastWriteTime;
    return 1;
}

static void load(const char *src, const FILETIME *t) {
    char live[MAX_PATH + 48];
    snprintf(live, sizeof live, "%ssora_mod_live%lu_%d.dll", g_dir, (unsigned long)GetCurrentProcessId(), g_live++);
    if (g_direct) snprintf(live, sizeof live, "%s", src);
    else if (!CopyFileA(src, live, FALSE)) {
        rt_logf("[sora-host] copying %s failed (%lu)\n", src, GetLastError());
        return;
    }
    HMODULE m = LoadLibraryA(live);
    void (*frame)(void) = m ? (void (*)(void))(void *)GetProcAddress(m, "sora_mod_frame") : NULL;
    if (!frame) {
        // not tried again until the file changes (g_time); the copy is let go and deleted
        DWORD err = GetLastError();
        rt_logf("[sora-host] %s: %s (%lu): not loaded, next try when sora_mod.dll changes\n", live,
                m ? "no sora_mod_frame" : "LoadLibrary failed", err);
        if (m) FreeLibrary(m);
        if (!g_direct) DeleteFileA(live);
        g_time = *t;
        return;
    }
    int had = g_frame != NULL;
    if (had) {
        // the old driver goes: what it may have left on is turned off here too, whatever its unload did (Link shown
        // again by the next update's show pass, Sora not drawn until the new driver poses him, the pad the game's)
        if (g_unload) g_unload();
        sora_pause_unload_release();   // (s334 tnopause4, review334l F1b: Link's controller holds back, for any DLL)
        g_hide_want = 0;
        sora_draw_off();
        sora_totk_block(0);
    }
    g_frame = frame;
    g_unload = (void (*)(void))(void *)GetProcAddress(m, "sora_mod_unload");
    SoraModPresentFn present = (SoraModPresentFn)(void *)GetProcAddress(m, SORA_PRESENT_EXPORT);
    __atomic_store_n(&g_present, present, __ATOMIC_RELEASE);
    g_time = *t;
    rt_logf("[sora-host] %s Sora's driver (%s)%s\n", had ? "reloaded" : "loaded", live,
            present ? ", with the paused tick sora_mod_present" : "");
}

// the copies of processes that no longer run (a copy whose process still runs is never touched)
static void delete_dead_copies(void) {
    char pat[MAX_PATH + 32];
    WIN32_FIND_DATAA fd;
    snprintf(pat, sizeof pat, "%ssora_mod_live*_*.dll", g_dir);
    HANDLE h = FindFirstFileA(pat, &fd);
    if (h == INVALID_HANDLE_VALUE) return;
    do {
        unsigned long pid = 0;
        int idx = 0;
        if (sscanf(fd.cFileName, "sora_mod_live%lu_%d.dll", &pid, &idx) != 2) continue;
        if (pid != (unsigned long)GetCurrentProcessId()) {
            HANDLE ph = OpenProcess(SYNCHRONIZE, FALSE, (DWORD)pid);
            int running = ph && WaitForSingleObject(ph, 0) == WAIT_TIMEOUT;
            if (ph) CloseHandle(ph);
            if (running) continue;
        }
        char old[MAX_PATH + 32];
        snprintf(old, sizeof old, "%s%s", g_dir, fd.cFileName);
        DeleteFileA(old);
    } while (FindNextFileA(h, &fd));
    FindClose(h);
}

static void sora_host_frame(void) {
    static int init, reload = 1;
    static unsigned calls;
    static char path[MAX_PATH + 16];
    if (!init) {
        init = 1;
        const char *e = cfg_get("TOTK_SORA_RELOAD");
        if (e && *e) reload = atoi(e);
        g_direct = !reload;
        DWORD n = GetModuleFileNameA(NULL, g_dir, MAX_PATH);
        while (n && g_dir[n - 1] != '\\' && g_dir[n - 1] != '/') n--;
        g_dir[n] = 0;
        delete_dead_copies();
        snprintf(path, sizeof path, "%ssora_mod.dll", g_dir);
        FILETIME t;
        if (file_time(path, &t)) load(path, &t);
        else rt_logf("[sora-host] no %s: no Sora\n", path);
    }
    if (reload && ++calls % RELOAD_CHECK == 0) {
        FILETIME t;
        if (file_time(path, &t) && CompareFileTime(&t, &g_time)) load(path, &t);
    }
    if (g_frame) g_frame();
}

// ---- the busy flag: the driver runs on one thread at a time (the player update's, or the present's paused tick)
static atomic_flag g_busy = ATOMIC_FLAG_INIT;
static atomic_int g_busy_present;   // 1 while the present's paused tick holds g_busy
static unsigned g_paused_calls;     // paused ticks since the last player update (under g_busy)

// (s320 menu A2) The paused tick (sora_present.h): from the present, once per presented game frame. Calls the driver's
// sora_mod_present only while no player update began for more than SORA_PRESENT_IDLE_MS, under the busy flag; a
// player update holding the flag = the world runs: no tick.
void sora_host_present(void) {
    if (!__atomic_load_n(&g_present, __ATOMIC_ACQUIRE)) return;   // no driver, or a driver without the export
    int ms = sora_totk_since_update_ms();
    if (ms <= SORA_PRESENT_IDLE_MS) return;   // (-1: no player update yet)
    atomic_store(&g_busy_present, 1);   // (first: a player update that finds the flag taken then waits, never skips)
    if (atomic_flag_test_and_set_explicit(&g_busy, memory_order_acquire)) {
        atomic_store(&g_busy_present, 0);
        return;
    }
    SoraModPresentFn p = g_present;   // (again under the flag: a reload swaps it under the flag)
    ms = sora_totk_since_update_ms();
    if (p && ms > SORA_PRESENT_IDLE_MS) {
        if (!g_paused_calls++)
            rt_logf("[sora-host] paused tick: no player update for %d ms, the driver's sora_mod_present runs from the present\n", ms);
        p();
    }
    atomic_store(&g_busy_present, 0);
    atomic_flag_clear_explicit(&g_busy, memory_order_release);
}

// The set sora's site: x21 = [x19 + 0x18] was just loaded (the site's own instruction). Reads x19 and x21, writes no
// register.
// The player update runs on the game's worker threads (s318: three of them, a different one almost every frame), one
// update after another. The busy flag keeps the driver to one thread at a time even if two updates ever overlapped:
// the later one skips the driver and the first overlap is logged. When the present's paused tick holds the flag (the
// world just started again under it), the update waits for it (it is short) instead of skipping the driver.
static void sora_player_hook(Cpu *c) {
    static atomic_uint overlaps, waits_out;
    if (atomic_flag_test_and_set_explicit(&g_busy, memory_order_acquire)) {
        int got = 0;
        if (atomic_load(&g_busy_present)) {
            ULONGLONG until = GetTickCount64() + 100;
            while (!got && GetTickCount64() < until) {
                SwitchToThread();
                got = !atomic_flag_test_and_set_explicit(&g_busy, memory_order_acquire);
            }
            if (!got && !atomic_fetch_add(&waits_out, 1))
                rt_logf("[sora-host] the paused tick held the driver for 100 ms: this player update skipped Sora\n");
        }
        if (!got) {
            if (!atomic_load(&g_busy_present) && !atomic_fetch_add(&overlaps, 1))
                rt_logf("[sora-host] two player updates at once: the later one skipped Sora\n");
            return;
        }
    }
    if (g_paused_calls) {
        rt_logf("[sora-host] paused tick over: %u sora_mod_present calls, the world runs again\n", g_paused_calls);
        g_paused_calls = 0;
    }
    g_state = c->x[19];
    g_actor = c->x[21];
    g_updates++;
    sora_world_note_update(g_actor);
    sora_host_frame();
    move_apply();   // (s320 move: the KH2 velocity + facing the driver asked for, after its frame)
    sora_attach_frame();   // (s321 gear2: attach slots the driver stopped asking for let go, before the hide reads them)
    hide_link_frame();
    atomic_flag_clear_explicit(&g_busy, memory_order_release);
}

__attribute__((constructor)) static void sora_register(void) {
    if (rt_game_version == 143) rt_register_host(HOST_SORA_PLAYER, sora_player_hook);
}
