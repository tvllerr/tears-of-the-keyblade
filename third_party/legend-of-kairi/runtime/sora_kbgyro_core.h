// sora_kbgyro_core.h (s321 share2): the pure math of the gyro aim for the Keyblade throw (sora_kbgyro.h, s263 kbthrowgyro,
// s288 kbthrowstick), shared with Tears of the Keyblade: its tools/sora/driver/sora_totk_kbgyro.h compiles this file through
// -I (recon/s321/S321_HELPER_SHARE.md design B, S321_HELPER_SHARE2.md). sora_kbgyro.h = BotW's glue (the exe's six-axis HLE
// reader, SDL mouse-motion events in pieces, the settings, live keys, logs). NOT KH2: the mod's own (user s262).
// No LOG, no live keys, no clock, no globals: the samples, the last sample used, the sensitivities and the mouse scale come in.
#pragma once
#include <math.h>
#include <stdbool.h>
#include <stdint.h>

typedef struct {  // nn::hid::SixAxisSensorState as BotW's hle/motion.c and Tears' runtime/input.h MotionState fill it
    int64_t delta_time, sampling_number;
    float acc[3], gyro[3], angle[3];  // gyro: turns per second, the controller's axes (X right, Y forward, Z up out of its face)
    float dir[3][3];                  // the controller's X, Y and Z axes in a world whose Z is up
    uint32_t attributes, reserved;
} KgState;
_Static_assert(sizeof(KgState) == 0x60, "nn::hid::SixAxisSensorState");

// The turn the samples newer than *last ask (st[0] = the newest), in degrees on the world's axes: left / right (+ = left) about
// the world's up, up / down (+ = up) about the controller's right axis laid level (so a pad held tilted or rolled a little still
// aims straight); then scaled by sens / sensy percent (negative = the other way). *last = the newest sample. Returns the samples used.
static int kgc_turn(const KgState *st, int n, int64_t *last, int sens, int sensy, double *yaw_out, double *pitch_out) {
    double yaw = 0, pitch = 0;
    int used = 0;
    for (int i = 0; i < n && st[i].sampling_number > *last; i++) {
        const KgState *s = &st[i];
        double dt = s->delta_time > 0 && s->delta_time < 100000000 ? (double)s->delta_time / 1e9 : 0.005, w[3];
        for (int j = 0; j < 3; j++) w[j] = s->gyro[0] * s->dir[0][j] + s->gyro[1] * s->dir[1][j] + s->gyro[2] * s->dir[2][j];
        double hx = s->dir[0][0], hy = s->dir[0][1], hl = sqrt(hx * hx + hy * hy);
        yaw += w[2] * 360.0 * dt;
        pitch += (hl > 0.2 ? (w[0] * hx + w[1] * hy) / hl : s->gyro[0]) * 360.0 * dt;
        used++;
    }
    *last = st[0].sampling_number;
    yaw *= sens / 100.0, pitch *= sensy / 100.0;
    *yaw_out = yaw, *pitch_out = pitch;
    return used;
}
// (s288 kbthrowstick) the right stick is past dead % (raw -32768..32767): that frame is the stick's (no gyro motion)
static bool kgc_stick(int32_t rx, int32_t ry, int dead) {
    int32_t dz = (int32_t)(32767 * dead / 100);
    return rx > dz || rx < -dz || ry > dz || ry < -dz;
}
// degrees -> mouse counts. per = the camera's degrees a count; sy = the vertical mouse scale (1 = as horizontal), inv = the
// game's "invert mouse Y" (taken out again: the gyro is not the mouse). Mouse right = +x, mouse up = -y; the pad turned
// left = +yaw, its front up = +pitch.
static void kgc_counts(double yaw, double pitch, double per, double sy, bool inv, float *dx, float *dy) {
    *dx = (float)(-yaw / per), *dy = (float)(-pitch / (per * sy) * (inv ? -1 : 1));
}
// a heading change in degrees, wrapped to -180..180
static float kgc_wrap(float d) { return d - 360.0f * floorf((d + 180.0f) / 360.0f); }
