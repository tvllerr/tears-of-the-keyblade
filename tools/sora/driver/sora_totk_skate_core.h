// Sora in TotK (Tears of the Keyblade), s337 tskate: the PURE rules of Legend of Kairi's skateboard (sw-a41 runtime/sora_skate.h,
// s110 / s118 skate), no game calls, so tools/sora/driver/skate_test.c checks them on the host. The glue (the board's draw, the
// presses, the servo hooks, the sounds, the sidecar) is sora_totk_skate.h. Same names, same numbers, same GUESSes as LoK:
//   skc_ride    LoK skt_ride's steer / push / coast / brake / stall (KH2's physics numbers are NOT in the data: GUESS, LoK's)
//   skc_clock   LoK skt_rider_draw's clock advance of the baked board slot (SKB_SLOTS: frames, loop)
//   skc_pick    LoK skt_rider_draw's choice of the KH2 skate motion (ollie / air / trick / land / push / cruise / lean) + its sound
//   skc_spot    LoK's board spot from a shrine door: door + front x 8 + side x 3, y + 1, yaw = rot + 90 deg (S118_HELPER_SKATE.md)
//   skc_nearest LoK skt_nearest: the board nearest to Link, the active one SKB_HYST nearer (no flicker at a midpoint)
//   skc_fmt / skc_parse  LoK skt_slot_saved / skt_slot_load's "B<count> x y z yaw ..." sidecar text
#pragma once
#include <math.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "sora_params_skate.h"   // LoK's generated SKB_SLOTS {board slot, frames, loop, start} (tools_s110s/skatebake `rider`)

#define SKC_PI 3.14159265f
#define SKC_NEED_ACTORS 14   // LoK SKT_NEED_ACTORS: the exe's draw-actor table must hold this many (Tears: 48)
enum { SM_IDLE = 151, SM_PUSH = 152, SM_CRUISE = 153, SM_OLLIE = 154, SM_AIR = 155, SM_LAND = 156, SM_LEAN_A = 160, SM_LEAN_B = 161 };
static const int SKT_TRICKS[4] = {164, 165, 166, 167};  // 07D 07E 07F 07G; each starts with its own KH2 sound (se334 #21..#24)
// LoK's SCD sound index (se334 of F_TT010.a.us, sfxskate.py): 0 roll loop, 3 ollie, 4 land, 6..9 the 4 tricks
enum { SKS_ROLL = 0, SKS_OLLIE = 3, SKS_LAND = 4, SKS_TRICK0 = 6 };

// ---- LoK's numbers (live keys there, start keys here): cm per KH frame (60 Hz); BotW u / TotK m = KH cm * 0.01
typedef struct {
    float max;    // top speed ("skmax" x10): 24 = ~3 x Roxas' run (8) (s110 user: "make the speed faster")
    float acc;    // push acceleration per KH frame ("skacc" x100)
    float brake;  // stick pushed against the travel ("skbrake" x100)
    float fric;   // coasting: speed *= (1 - fric) per KH frame ("skfric" x10000)
    float turn;   // heading turn, rad per KH frame at a standstill (halved at top speed; x3 below 2 cm/frame) ("skturn" x1000)
    float run;    // the stick speed that counts as a full push (LoK F_RUN; Tears: the body's RunSpeed)
} SkcNum;
#define SKC_MAX 24.0f
#define SKC_ACC 0.35f
#define SKC_BRAKE 0.9f
#define SKC_FRIC 0.008f
#define SKC_TURN 0.07f
#define SKC_REACH 2.2f   // get-on radius, m ("skr" x10)
#define SKC_JUMP 120.0f  // the ollie's height, cm ("skjump"; base jump 185)
#define SKB_HYST 8.0f    // m: another board must be this much nearer before the drawn / rideable one changes

static float skc_wrap(float a) {
    while (a > SKC_PI) a -= 2 * SKC_PI;
    while (a < -SKC_PI) a += 2 * SKC_PI;
    return a;
}

// ---- riding (LoK skt_ride, the body's part stays the caller's): heading, speed, the per-frame turn, the velocity
typedef struct {
    float heading, speed, turn;  // travel heading (rad), cm per KH frame along it, heading change per KH frame
    float v[2];                  // the board's velocity, cm per KH frame (world x, z)
    int stall;                   // ground updates in a row the body moved under half the board's speed (a wall / a rock)
} SkcRide;
// sdir / sspeed = the stick's direction + speed (0 = none); actual = the body's real move per KH frame since the last update (cm)
static void skc_ride(SkcRide *r, const SkcNum *n, const float sdir[2], float sspeed, float kh, bool air, float actual) {
    float vl = hypotf(r->v[0], r->v[1]);
    r->stall = !air && vl > 2.0f && actual < 0.5f * vl ? r->stall + 1 : 0;
    if (r->stall >= 3) r->speed *= powf(0.5f, kh), r->stall = 3;
    float max = n->max;
    float want = sspeed > 0 ? atan2f(sdir[0], sdir[1]) : r->heading, dh = skc_wrap(want - r->heading);
    float sp = r->speed, h0 = r->heading;
    float rate = n->turn * (1.0f - 0.5f * (sp > max ? 1.0f : sp / max)) * (sp < 2.0f ? 3.0f : 1.0f) * (air ? 0.3f : 1.0f);
    if (sspeed > 0) {
        float step = rate * kh;
        r->heading = skc_wrap(r->heading + (dh > step ? step : dh < -step ? -step : dh));
    }
    r->turn = skc_wrap(r->heading - h0) / (kh > 0.01f ? kh : 1.0f);
    if (!air) {
        if (sspeed > 0) {
            float cap = sspeed >= n->run ? max : 0.55f * max, al = cosf(dh);  // (a half push = a cruise at 55 %)
            if (al < -0.3f) sp -= n->brake * kh;
            else if (sp < cap) sp += n->acc * kh * (al > 0.5f ? 1.0f : 0.5f);
            else sp -= n->brake * 0.25f * kh;
        } else sp *= powf(1.0f - n->fric, kh);
    }
    r->speed = sp < 0 ? 0 : sp > max * 1.2f ? max * 1.2f : sp;
    r->v[0] = sinf(r->heading) * r->speed, r->v[1] = cosf(r->heading) * r->speed;
}

// ---- the rider's motion (LoK skt_rider_draw's choice part)
typedef struct {
    int rs;        // the playing board slot
    float rc;      // its clock, 60 Hz frames
    bool rdone;    // played to its end once (a loop too)
    bool was_air, trick_req;
    int tn;        // the trick cycle
    float lean_f;  // the smoothed turn rate (rad / s) the lean reads (LoK: a static in skt_rider_draw)
} SkcAnim;
static bool skc_slot_info(int slot, int *frames, int *loop) {
    for (unsigned i = 0; i < sizeof SKB_SLOTS / sizeof SKB_SLOTS[0]; i++)
        if (SKB_SLOTS[i].slot == slot) return *frames = SKB_SLOTS[i].frames, *loop = SKB_SLOTS[i].loop, true;
    return false;
}
static void skc_play_slot(SkcAnim *a, int slot) { if (a->rs != slot) a->rs = slot, a->rc = 0, a->rdone = false; }
static bool skc_is_trick(int slot) { for (int i = 0; i < 4; i++) if (SKT_TRICKS[i] == slot) return true; return false; }
static void skc_start(SkcAnim *a) { a->rs = SM_IDLE, a->rc = 0, a->rdone = false, a->was_air = false, a->trick_req = false; }
// the clock (60 Hz frames; kh = the KH frames of this step)
static void skc_clock(SkcAnim *a, float kh) {
    int frames = 1, loop = -1;
    if (!skc_slot_info(a->rs, &frames, &loop)) return;
    a->rc += kh;
    if (a->rc >= (float)frames) {
        // (LoK s110 review: rdone = "played to its end once", a loop too: the push-off 152 loops (ret 0) and stayed on forever)
        if (loop >= 0 && frames > loop) a->rc = (float)loop + fmodf(a->rc - (float)frames, (float)(frames - loop)), a->rdone = true;
        else a->rc = (float)frames, a->rdone = true;
    }
}
// air = in the arc or the ollie's wind-up; speed cm / KH frame; turn = SkcRide.turn; flip = LoK "skflip" (lean motions swapped).
// Returns the SCD sound to play this update (SKS_*, -1 none).
static int skc_pick(SkcAnim *a, bool air, float speed, float turn, float kh, bool flip) {
    int snd = -1;
    skc_clock(a, kh);
    bool trick = skc_is_trick(a->rs);
    if (air) {
        if (!a->was_air && a->rs != SM_OLLIE) skc_play_slot(a, SM_OLLIE), snd = SKS_OLLIE;  // (the pop; KH2's board triggers se334 #18 here)
        if (a->trick_req && !trick && (a->rs == SM_AIR || (a->rs == SM_OLLIE && a->rc > 18.0f))) {
            int t = a->tn++ & 3;
            skc_play_slot(a, SKT_TRICKS[t]), snd = SKS_TRICK0 + t;  // (se334 #21..#24 = SCD sounds 6..9, the flip tricks' own)
            trick = true;
        }
        if (!trick && a->rs != SM_AIR && !(a->rs == SM_OLLIE && !a->rdone)) skc_play_slot(a, SM_AIR);
        if (trick && a->rdone) skc_play_slot(a, SM_AIR);
    } else {
        if (a->was_air) skc_play_slot(a, SM_LAND), snd = SKS_LAND;  // (se334 #19: the landing)
        else if (a->rs == SM_LAND || a->rs == SM_PUSH) {
            if (a->rdone) skc_play_slot(a, speed > 1.0f ? SM_CRUISE : SM_IDLE);
        } else if (speed < 0.4f) skc_play_slot(a, SM_IDLE);
        else {
            // (LoK s110, user: "the animation will lean left to right very often") smoothed (~0.25 s), a lean needs a real turn
            // (1.0 rad/s) to start and holds >= 0.4 s, it ends below 0.35 rad/s, and the other side only comes through the cruise
            float lean = turn * 60.0f, k = 1.0f - powf(0.5f, kh / 9.0f);  // rad / s; half-life 9 KH frames
            a->lean_f += (lean - a->lean_f) * k;
            bool leaning = a->rs == SM_LEAN_A || a->rs == SM_LEAN_B, held = a->rdone || a->rc >= 24.0f;
            int lean_r = flip ? SM_LEAN_B : SM_LEAN_A, lean_l = flip ? SM_LEAN_A : SM_LEAN_B;
            if (a->rs == SM_IDLE) skc_play_slot(a, SM_PUSH), a->lean_f = 0;  // (pushing off from a standstill)
            else if (leaning) { if (held && (fabsf(a->lean_f) < 0.35f || speed <= 2.0f)) skc_play_slot(a, SM_CRUISE); }
            else if (a->lean_f > 1.0f && speed > 2.0f) skc_play_slot(a, lean_r);
            else if (a->lean_f < -1.0f && speed > 2.0f) skc_play_slot(a, lean_l);
            else if (a->rs != SM_CRUISE) skc_play_slot(a, SM_CRUISE);
        }
    }
    a->trick_req = false, a->was_air = air;
    return snd;
}

// ---- the boards' places
// LoK's spot from a shrine door (x y z rot; front = (sin r, cos r), side = (-cos r, sin r)): door + front x 8 + side x 3, y + 1 (the
// shrine platform; the floor ray stands it on the real ground), yaw = rot + 90 deg = the long axis along the wall. (LoK Ja Baij:
// door (-446.7 179.0 1990.2) rot -1.5708 -> (-454.7 180.0 1987.2) yaw 0.0000.)
static void skc_spot(const float door[4], float out[4]) {
    float r = door[3], f[2] = {sinf(r), cosf(r)}, s[2] = {-cosf(r), sinf(r)};
    out[0] = door[0] + f[0] * 8.0f + s[0] * 3.0f, out[1] = door[1] + 1.0f, out[2] = door[2] + f[1] * 8.0f + s[1] * 3.0f;
    float y = skc_wrap(r + SKC_PI / 2);
    out[3] = y < 0 ? y + 2 * SKC_PI : y;   // (LoK's table: 0 .. 2 pi, e.g. Owa Daim rot 3.1416 -> 4.7124)
}
// the board nearest to p (pos[i] = board i's place; the active board cur counts hyst nearer); *dist = the real distance to it
static int skc_nearest(const float *const pos[], int n, int cur, const float p[3], float hyst, float *dist) {
    int best = cur;
    float bd = 1e30f;
    for (int i = 0; i < n; i++) {
        float d = hypotf(p[0] - pos[i][0], p[2] - pos[i][2]) - (i == cur ? hyst : 0.0f);
        if (d < bd) bd = d, best = i;
    }
    if (dist) *dist = hypotf(p[0] - pos[best][0], p[2] - pos[best][2]);
    return best;
}

// ---- the sidecar text (LoK s118: "B<count>" + " x y z yaw" per board, in board order). Returns the length, -1 = too long.
// (LoK review: every piece is checked: a huge number must not run past b[])
static int skc_fmt(char *b, size_t cap, const float (*bd)[4], int nb) {
    int n = snprintf(b, cap, "B%d", nb);
    if (n < 0 || (size_t)n >= cap) return -1;
    for (int i = 0; i <= nb && n > 0; i++) {
        int k = i < nb ? snprintf(b + n, cap - (size_t)n, " %.3f %.3f %.3f %.4f", bd[i][0], bd[i][1], bd[i][2], bd[i][3]) : snprintf(b + n, cap - (size_t)n, "\n");
        n = k < 0 || (size_t)k >= cap - (size_t)n ? -1 : n + k;
    }
    return n;
}
#define SKC_SANE(v) (isfinite(v) && fabsf(v) < 1e6f)  // (LoK review: no NaN / inf / absurd numbers from a sidecar)
// "B<count> x y z yaw ..." -> out[0..max-1] (x y z yaw); returns the boards read (a bad number ends the list), 0 = not a B text
static int skc_parse(const char *b, float (*out)[4], int max) {
    if (!b || b[0] != 'B') return 0;
    const char *c = b + 1;
    char *e;
    long cnt = strtol(c, &e, 10);
    if (e == c) return 0;
    c = e;
    int nread = 0;
    for (int i = 0; i < cnt && i < max; i++) {
        float t[4];
        int k;
        for (k = 0; k < 4; k++) {
            t[k] = strtof(c, &e);
            if (e == c || !SKC_SANE(t[k])) return nread;
            c = e;
        }
        memcpy(out[i], t, sizeof t), nread++;
    }
    return nread;
}
