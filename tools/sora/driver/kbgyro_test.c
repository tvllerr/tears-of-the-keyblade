// Host test of tools/sora/driver/sora_totk_kbgyro.h (LoK's gyro aim for the Keyblade throw) after it started compiling LoK's own
// math (sw-a41 runtime/sora_kbgyro_core.h, s321 share2), no game. DIFFERENTIAL: the pinned pre-share Tears file
// (kbgyro_old_s320.inc, sora-totk e9aecf5) and today's file run side by side on the same random six-axis samples / pad poses /
// sticks / camera / mouse scale / settings; every update the KG state (incl. the carried count fractions), the settings and
// every call out (log text, each mouse add's counts) must match.
// Build + run: sh tools/sora/driver/kbgyro_test.sh [out dir] [scenarios]
#include <math.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#pragma clang diagnostic ignored "-Wunused-function"
#pragma clang diagnostic ignored "-Wunused-parameter"

static int fails, runs;
#define CHECK(c) do { runs++; if (!(c)) { fails++; printf("  FAIL %s:%d %s\n", __FILE__, __LINE__, #c); } } while (0)

static int g_side;
static char g_ev[2][1 << 16];
static size_t g_evn[2];
static void ev(const char *fmt, ...) {
    va_list a;
    va_start(a, fmt);
    size_t room = sizeof g_ev[0] - g_evn[g_side];
    int n = vsnprintf(g_ev[g_side] + g_evn[g_side], room, fmt, a);
    va_end(a);
    if (n > 0) g_evn[g_side] += (size_t)n < room ? (size_t)n : room - 1;
}
#define LOG(...) (ev(__VA_ARGS__), ev("\n"))
static const char *g_cfg[6];
static const char *const CFGN[6] = {"TOTK_SORA_KBGYRO", "TOTK_SORA_KBGYRO_SENS", "TOTK_SORA_KBGYRO_SENSY", "TOTK_SORA_KBGYRO_STICK", "TOTK_SORA_KBGYRO_STICKDZ", "TOTK_SORA_KBGYRO_LOG"};
static const char *sora_totk_cfg(const char *n) { for (int i = 0; i < 6; i++) if (!strcmp(n, CFGN[i])) return g_cfg[i]; return NULL; }
static double g_eye[3], g_tg[3];
static int g_cam_ok = 1;
static int sora_totk_camera(double eye[3], double tg[3], void *x) { memcpy(eye, g_eye, sizeof g_eye), memcpy(tg, g_tg, sizeof g_tg); return g_cam_ok; }
static struct { int32_t rx, ry; } g_pad;
static bool g_pad_ok = true;
#include "sora_kbgyro_core.h"   // (the samples as the exe's reader returns them: LoK's KgState)
static KgState g_st[16];
static int g_nst, g_have[3] = {1, 1, 1};
static float g_deg = 0.08f;
static int six_axis(KgState *out, int max) { int n = g_nst < max ? g_nst : max; if (n > 0) memcpy(out, g_st, sizeof(KgState) * (size_t)n); return g_nst; }
static void mouse_add(int32_t dx, int32_t dy) { ev("mouse %d %d\n", dx, dy); }
static float mouse_deg(void) { return g_deg; }
static void *t_gpa(HMODULE m, const char *n) {
    return !strcmp(n, "sora_totk_six_axis") && g_have[0] ? (void *)six_axis : !strcmp(n, "sora_totk_mouse_add") && g_have[1] ? (void *)mouse_add
         : !strcmp(n, "sora_totk_mouse_deg") && g_have[2] ? (void *)mouse_deg : NULL;
}
#define GetProcAddress t_gpa

// ---------------------------------------------------------------- side 0: the pinned pre-share file, every name renamed
#define KgState O_KgState
#define g_kg_on o_g_kg_on
#define g_kg_sens o_g_kg_sens
#define g_kg_sensy o_g_kg_sensy
#define g_kg_log o_g_kg_log
#define g_kg_stick o_g_kg_stick
#define g_kg_dead o_g_kg_dead
#define KG O_KG
#define kg_cam_yaw o_kg_cam_yaw
#define kg_init o_kg_init
#define kg_tick o_kg_tick
#include "kbgyro_old_s320.inc"
#undef KgState
#undef g_kg_on
#undef g_kg_sens
#undef g_kg_sensy
#undef g_kg_log
#undef g_kg_stick
#undef g_kg_dead
#undef KG
#undef kg_cam_yaw
#undef kg_init
#undef kg_tick
// ---------------------------------------------------------------- side 1: today's file (+ LoK's core)
#define KG_DEFAULT_ON 0   // (s323: the default moved to LoK's 1; the pinned s320 file's 0 is compared here)
#include "sora_totk_kbgyro.h"

static uint32_t g_r = 777;
static uint32_t rr(void) { g_r ^= g_r << 13, g_r ^= g_r >> 17, g_r ^= g_r << 5; return g_r; }
static float rf(float lo, float hi) { return lo + (hi - lo) * (float)(rr() & 0xFFFF) / 65535.0f; }

static int g_bad;
static void same_state(int sc, int fr, const char *what) {
#define F(x) (O_KG.x == KG.x)
    bool ok = F(tried) && F(was) && F(warned) && F(last) && F(yaw) && F(pitch) && F(cam0) && F(fx) && F(fy) && F(frames) && F(sends) && F(samples) &&
              F(was_stick) && o_g_kg_on == g_kg_on && o_g_kg_sens == g_kg_sens && o_g_kg_sensy == g_kg_sensy && o_g_kg_log == g_kg_log &&
              o_g_kg_stick == g_kg_stick && o_g_kg_dead == g_kg_dead && g_evn[0] == g_evn[1] && !memcmp(g_ev[0], g_ev[1], g_evn[0]);
#undef F
    runs++;
    if (!ok) {
        fails++;
        if (++g_bad <= 3)
            printf("  FAIL differential: scenario %d update %d (%s): yaw %.9g / %.9g fx %.9g / %.9g\n--- old:\n%.*s--- new:\n%.*s", sc, fr, what, O_KG.yaw,
                   KG.yaw, (double)O_KG.fx, (double)KG.fx, (int)g_evn[0], g_ev[0], (int)g_evn[1], g_ev[1]);
    }
    g_evn[0] = g_evn[1] = 0;
}

static void pose(KgState *s, float a, float p, float r) {   // yaw a, pitch p, roll r (not orthonormal for all r: fine for a differential)
    float ca = cosf(a), sa = sinf(a), cp = cosf(p), sp = sinf(p), cr = cosf(r), sr = sinf(r);
    float X[3] = {ca * cr, sa * cr, sr}, Y[3] = {-sa * cp, ca * cp, sp}, Z[3];
    Z[0] = X[1] * Y[2] - X[2] * Y[1], Z[1] = X[2] * Y[0] - X[0] * Y[2], Z[2] = X[0] * Y[1] - X[1] * Y[0];
    memcpy(s->dir[0], X, sizeof X), memcpy(s->dir[1], Y, sizeof Y), memcpy(s->dir[2], Z, sizeof Z);
}

int main(int argc, char **argv) {
    int scenarios = argc > 1 ? atoi(argv[1]) : 300, aims = 0, adds = 0, sticks = 0;
    static const char *const V[] = {NULL, "", "0", "1", "100", "-100", "250", "37", "-1500", "90", "5"};
    int64_t smp = 5000;
    for (int sc = 0; sc < scenarios; sc++) {
        for (int i = 0; i < 6; i++) g_cfg[i] = rr() % 3 ? NULL : V[rr() % 11];
        if (rr() % 4) g_cfg[0] = "1";   // (mostly on: Tears' default is 0)
        for (int i = 0; i < 3; i++) g_have[i] = rr() % 15 != 0;
        g_deg = rr() % 10 == 0 ? 0.0f : 0.08f * rf(0.2f, 4.0f);
        g_side = 0, o_kg_init();
        g_side = 1, kg_init();
        same_state(sc, -1, "init");
        float a = rf(-3, 3), p = rf(-1.2f, 1.2f), r = rf(-0.5f, 0.5f), wa = 0, wp = 0, wr = 0;
        bool aim = false;
        for (int fr = 0; fr < 500; fr++) {
            if (rr() % 30 == 0) aim = !aim;
            if (rr() % 20 == 0) wa = rf(-1.5f, 1.5f), wp = rf(-1, 1), wr = rf(-0.5f, 0.5f);
            if (rr() % 25 == 0) g_pad.rx = (int32_t)(rr() % 65535) - 32767, g_pad.ry = rr() % 3 ? 0 : (int32_t)(rr() % 65535) - 32767;
            if (rr() % 9 == 0) g_pad.rx = g_pad.ry = 0;
            if (rr() % 15 == 0) {   // the dead zone's edge (25 %: 8191 in, 8192 out)
                static const int32_t E[] = {8191, 8192, -8191, -8192, 8190, -8193};
                if (rr() & 1) g_pad.rx = E[rr() % 6], g_pad.ry = 0;
                else g_pad.ry = E[rr() % 6], g_pad.rx = 0;
            }
            if (rr() % 50 == 0) g_pad_ok = rr() % 4 != 0, g_cam_ok = rr() % 4 != 0;
            float cy = rf(-3.14f, 3.14f);
            g_eye[0] = rf(-100, 100), g_eye[1] = 50, g_eye[2] = rf(-100, 100), g_tg[0] = g_eye[0] + sinf(cy), g_tg[1] = 50, g_tg[2] = g_eye[2] + cosf(cy);
            int nnew = (int)(rr() % 7);
            g_nst = rr() % 40 == 0 ? (int)(rr() % 2) - 1 : 6 + (int)(rr() % 10);
            for (int i = nnew - 1; i >= 0; i--) {
                KgState *s = &g_st[i];
                a += wa * 0.005f, p += wp * 0.005f, r += wr * 0.005f;
                pose(s, a, p, r);
                s->gyro[0] = wp / 6.2831853f + rf(-0.002f, 0.002f), s->gyro[1] = wr / 6.2831853f, s->gyro[2] = wa / 6.2831853f;
                s->delta_time = rr() % 50 == 0 ? 0 : 5000000 + (int64_t)(rr() % 2000) - 1000, s->sampling_number = ++smp;
            }
            for (int i = nnew; i < 16; i++) g_st[i] = g_st[i > 0 ? i - 1 : 0], g_st[i].sampling_number = smp - i;
            g_side = 0, o_kg_tick(aim);
            g_side = 1, kg_tick(aim);
            aims += aim;
            for (const char *s = g_ev[1]; (s = strstr(s, "mouse ")); s++) adds++;
            sticks += strstr(g_ev[1], "right stick pushed") != NULL;
            same_state(sc, fr, "tick");
        }
    }
    printf("  differential: %d scenarios x 500 updates, %d aimed, %d mouse adds, %d stick takeovers, %d update mismatches\n", scenarios, aims, adds, sticks, g_bad);
    CHECK(aims > scenarios * 100 && adds > scenarios * 20 && sticks > 0);
    printf("kbgyro_test: %d/%d passed\n", runs - fails, runs);
    return fails ? 1 : 0;
}
