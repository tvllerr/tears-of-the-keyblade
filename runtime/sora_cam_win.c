// Sora in TotK (s321 e1): the driver's camera write, Legend of Kairi's linkpos_camera_set / _override_state (Sora in BotW
// runtime/linkpos.c; FPS Mode's first person, sora_summon_fps.h) on TotK's camera. runtime/sora_cam.h has the calls.
//
// The write goes through upstream's free camera site (freecam.c, set freecam, main+0x6286d4), which runs for every camera
// component update before the pose copy. freecam_hook calls sora_cam_apply first; while the driver's override is on,
// it writes the component's one-shot eye (+0x180) and target (+0x198) overrides (doubles; the update takes them for that
// update and clears them, main+0x628fdc / main+0x629004), the up offset (+0x200, three floats) that makes the view's up
// the world's +Y, exactly as the free camera does, and, when the driver gives one, the vertical view angle (+0x13c,
// float). The game's own eye and target are not touched: when the override ends, the game camera takes the next update.
// What changed besides the one-shot fields (the up offset, the view angle) is put back at that component's first
// update after the end (the view angle only while it still holds ours: GUESS whether the game rewrites +0x13c every
// update is not checked).
//
// Components: as freecam.c and sora_cam_tap, every component away from the default pose (eye (0, 0, 10) towards the
// origin) is written (a 1.4.3 frame updates three; two carry the player camera). sora_cam_tap reports the override's
// pose for a written component, so Sora's body, his effects and the HUD use the camera the frame is drawn with.
// While the free camera is on (TOTK_FREECAM_PAD / _KEY) the override yields: it puts back what it changed and waits.
//
//   TOTK_SORA_CAMSET=0 (default) | 1   0: sora_totk_camera_set is ignored (one line), sora_cam_apply returns at once
//   TOTK_SORA_CAMSET_TEST=<on_s>,<off_s>   (test aid, needs CAMSET=1) TotK's world clock: from on_s to off_s the exe
//       itself sets the camera 6 m above and 4 m behind Link (his facing), looking at his feet
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cfg.h"
#include "host.h"
#include "input.h"
#include "platform/platform.h"
#include "sora_cam.h"
#include "sora_host.h"

#define LOG(...) rt_logf(__VA_ARGS__)
#define CAM_STALE_NS 250000000ull   // the driver's renewals (LoK: 20 presents)
#define CAM_LOST_NS 500000000ull    // a listed component not updated this long was freed (a load)
#define CAM_MAX 8

enum { OFF_EYE = 0xe8, OFF_TARGET = 0x110, OFF_UP = 0x128, OFF_FOVY = 0x13c, OFF_EYE_OV = 0x180, OFF_TARGET_OV = 0x198,
       OFF_UP_OFFSET = 0x200, SPAN = OFF_UP_OFFSET + 12 - OFF_EYE };

__declspec(dllexport) double sora_totk_world_s(void);   // sora_host_win.c
__declspec(dllexport) int sora_totk_link_face(float *yaw);

static PlatMutex g_lock = PLAT_MUTEX_INIT;
static struct {   // under g_lock: the driver's request
    int on;
    double eye[3], target[3];
    float fovy;
    uint64_t at;   // plat_now_ns of the last on call
} g_req;
// game thread (the camera update)
static struct {
    int on;                  // the override as the hook last applied it
    int state;               // sora_totk_camera_override_state
    unsigned writes;         // component writes since on (log)
    uint64_t last_cam;       // the component written in the current hook call (sora_cam_pose), 0 none
    double eye[3], target[3];
    float fovy;
    int n;
    struct { uint64_t cam, seen; float up_offset[3], fovy_was, fovy_ours; int fov_set, pending; } c[CAM_MAX];
} S;

static int camset_on(void) {
    static volatile int v = -1;
    if (v < 0) {
        const char *e = cfg_get("TOTK_SORA_CAMSET");
        v = e && *e == '1';
        if (v) LOG("[sora-cam] TOTK_SORA_CAMSET=1: the driver may set the camera (sora_totk_camera_set)\n");
    }
    return v;
}

// the request's view, refused when it cannot make a view with the world's +Y up (NaN, eye = target, straight down / up)
static int view_ok(const double eye[3], const double target[3]) {
    double d[3] = {target[0] - eye[0], target[1] - eye[1], target[2] - eye[2]};
    for (int k = 0; k < 3; k++)
        if (!isfinite(eye[k]) || !isfinite(target[k])) return 0;
    double len = sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]), h = sqrt(d[0] * d[0] + d[2] * d[2]);
    return len > 1e-3 && h > len * 0.02;
}

__declspec(dllexport) void sora_totk_camera_set(int on, const double eye[3], const double target[3], float fovy) {
    if (!camset_on()) {
        static int said;
        if (on && !said) said = 1, LOG("[sora-cam] sora_totk_camera_set ignored: TOTK_SORA_CAMSET is not 1 (the game's camera stays)\n");
        return;
    }
    if (on && (!eye || !target || !view_ok(eye, target))) {
        static int said;
        if (!said) said = 1, LOG("[sora-cam] sora_totk_camera_set: a view with no level up (eye = target, straight down / up, or NaN): off\n");
        on = 0;
    }
    plat_mutex_lock(&g_lock);
    g_req.on = on;
    if (on) {
        for (int k = 0; k < 3; k++) g_req.eye[k] = eye[k], g_req.target[k] = target[k];
        g_req.fovy = fovy > 0.01f && fovy < 3.0f ? fovy : 0;
        g_req.at = plat_now_ns();
    }
    plat_mutex_unlock(&g_lock);
}

__declspec(dllexport) int sora_totk_camera_override_state(void) { return __atomic_load_n(&S.state, __ATOMIC_RELAXED); }

// (test aid) TOTK_SORA_CAMSET_TEST=<on_s>,<off_s>: the exe's own request from Link's position and facing
static void cam_test(void) {
    static int parsed, active;
    static double t_on, t_off;
    if (!parsed) {
        parsed = 1;
        const char *e = cfg_get("TOTK_SORA_CAMSET_TEST");
        if (e && *e && sscanf(e, "%lf,%lf", &t_on, &t_off) == 2 && t_off > t_on) {
            parsed = 2;
            LOG("[sora-cam] TEST: TOTK_SORA_CAMSET_TEST: world %.1f s .. %.1f s: the camera 6 m above and 4 m behind Link\n", t_on, t_off);
        } else if (e && *e) LOG("[sora-cam] TEST: TOTK_SORA_CAMSET_TEST=%s not understood (<on_s>,<off_s>): off\n", e);
    }
    if (parsed != 2) return;
    double t = sora_totk_world_s();
    if (t < 0) return;
    if (t >= t_on && t < t_off) {
        float p[3], yaw = 0;
        if (!sora_totk_link_pos(p)) return;
        sora_totk_link_face(&yaw);
        double fx = sin(yaw), fz = cos(yaw);
        double target[3] = {p[0], p[1] + 1.0, p[2]}, eye[3] = {p[0] - fx * 4.0, p[1] + 6.0, p[2] - fz * 4.0};
        if (!active) active = 1, LOG("[sora-cam] TEST: on at world %.2f s (Link %.2f %.2f %.2f, facing %.2f rad)\n", t, p[0], p[1], p[2], yaw);
        sora_totk_camera_set(1, eye, target, 0);
    } else if (active && t >= t_off) {
        active = 0;
        LOG("[sora-cam] TEST: off at world %.2f s\n", t);
        sora_totk_camera_set(0, NULL, NULL, 0);
    }
}

static int listed(uint64_t cam) {
    for (int i = 0; i < S.n; i++)
        if (S.c[i].cam == cam) return i;
    return -1;
}
static void unlist(int i) { S.c[i] = S.c[--S.n]; }

// put back what the override changed in a listed component (up offset; the view angle while it still holds ours)
static void restore(int i) {
    uint64_t cam = S.c[i].cam;
    if (mem_guest_readable(cam + OFF_EYE, SPAN)) {
        memcpy((void *)(uintptr_t)(cam + OFF_UP_OFFSET), S.c[i].up_offset, sizeof S.c[i].up_offset);
        float *fv = (float *)(uintptr_t)(cam + OFF_FOVY);
        if (S.c[i].fov_set && *fv == S.c[i].fovy_ours) *fv = S.c[i].fovy_was;
    }
    unlist(i);
}

void sora_cam_apply(uint64_t cam) {
    S.last_cam = 0;
    if (!camset_on()) return;
    cam_test();
    uint64_t now = plat_now_ns();
    plat_mutex_lock(&g_lock);
    int on = g_req.on && now - g_req.at <= CAM_STALE_NS;
    int lapsed = g_req.on && !on;
    if (lapsed) g_req.on = 0;
    if (on) memcpy(S.eye, g_req.eye, sizeof S.eye), memcpy(S.target, g_req.target, sizeof S.target), S.fovy = g_req.fovy;
    plat_mutex_unlock(&g_lock);
    int fc = freecam_state() != FREECAM_OFF;
    if (on && fc) {
        static int said;
        if (!said) said = 1, LOG("[sora-cam] the free camera is on: the override waits (the free camera's view)\n");
        on = 0;
    }
    if (on != S.on) {
        if (on) LOG("[sora-cam] override on: eye %.2f %.2f %.2f target %.2f %.2f %.2f fovy %.3f%s\n", S.eye[0], S.eye[1], S.eye[2], S.target[0],
                    S.target[1], S.target[2], S.fovy, S.fovy > 0 ? "" : " (the game's)");
        else LOG("[sora-cam] override off (%s; %u component writes)\n", lapsed ? "lapsed: the driver stopped calling" : fc ? "the free camera" : "the driver",
                 S.writes);
        S.on = on, S.writes = 0;
        __atomic_store_n(&S.state, on ? 1 : 0, __ATOMIC_RELAXED);
    }
    int i = listed(cam);
    if (!S.on) {
        if (i >= 0) restore(i);
        for (int k = S.n - 1; k >= 0; k--)
            if (now - S.c[k].seen > CAM_LOST_NS) unlist(k);   // (freed by a load while it waited)
        return;
    }
    if (!mem_guest_readable(cam + OFF_EYE, SPAN)) return;
    const double *eye = (const double *)(uintptr_t)(cam + OFF_EYE), *tg = (const double *)(uintptr_t)(cam + OFF_TARGET);
    if (eye[0] == 0 && eye[1] == 0 && eye[2] == 10 && tg[0] == 0 && tg[1] == 0 && tg[2] == 0) return;   // the resting one
    if (i < 0) {
        if (S.n == CAM_MAX) {   // (full after several loads: the one unseen longest was freed)
            int old = 0;
            for (int k = 1; k < S.n; k++)
                if (S.c[k].seen < S.c[old].seen) old = k;
            unlist(old);
        }
        i = S.n++;
        memset(&S.c[i], 0, sizeof S.c[i]);
        S.c[i].cam = cam;
        memcpy(S.c[i].up_offset, (const void *)(uintptr_t)(cam + OFF_UP_OFFSET), sizeof S.c[i].up_offset);
        LOG("[sora-cam] writing camera component %#llx\n", (unsigned long long)cam);
    }
    // the last write taken? (the update clears the one-shot eye after it used it)
    if (S.c[i].pending) {
        const double *ov = (const double *)(uintptr_t)(cam + OFF_EYE_OV);
        if (ov[0] == 0 && ov[1] == 0 && ov[2] == 0 && __atomic_load_n(&S.state, __ATOMIC_RELAXED) != 2) {
            __atomic_store_n(&S.state, 2, __ATOMIC_RELAXED);
            LOG("[sora-cam] override taken by the camera update (component %#llx)\n", (unsigned long long)cam);
        }
    }
    S.c[i].seen = now;
    double e[3] = {S.eye[0], S.eye[1], S.eye[2]};
    if (e[0] == 0 && e[1] == 0 && e[2] == 0) e[1] = 1e-6;   // (all zero = no override for the game)
    memcpy((void *)(uintptr_t)(cam + OFF_EYE_OV), e, sizeof e);
    memcpy((void *)(uintptr_t)(cam + OFF_TARGET_OV), S.target, sizeof S.target);
    float up[3], off[3];   // up + offset = +Y (freecam.c drive)
    memcpy(up, (const void *)(uintptr_t)(cam + OFF_UP), sizeof up);
    off[0] = -up[0], off[1] = 1.0f - up[1], off[2] = -up[2];
    if (off[0] == 0 && off[1] == 0 && off[2] == 0) off[1] = 1e-6f;
    memcpy((void *)(uintptr_t)(cam + OFF_UP_OFFSET), off, sizeof off);
    if (S.fovy > 0) {
        float *fv = (float *)(uintptr_t)(cam + OFF_FOVY);
        if (!S.c[i].fov_set) S.c[i].fov_set = 1, S.c[i].fovy_was = *fv;
        *fv = S.c[i].fovy_ours = S.fovy;
    }
    S.c[i].pending = 1;
    S.writes++;
    S.last_cam = cam;
}

int sora_cam_pose(uint64_t cam, double eye[3], double target[3], float *fovy) {
    if (!cam || cam != S.last_cam) return 0;
    for (int k = 0; k < 3; k++) eye[k] = S.eye[k], target[k] = S.target[k];
    if (fovy && S.fovy > 0) *fovy = S.fovy;
    return 1;
}
