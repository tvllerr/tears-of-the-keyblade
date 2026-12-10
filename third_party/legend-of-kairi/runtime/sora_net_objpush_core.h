// sora_net_objpush_core.h (s328 objmover): "objpush", a LAB-ONLY test aid that keeps one nearby map object moving, the pure
// part (host test runtime/test/objpush_test.c). The game half is sora_net_objpush.h.
// Why (S328_HELPER_OBJSFLUSH.md 6-7): the OBJS / netbundle labs need a long, steady NET_OBJS stream from one copy, and there
// was no repeatable way to move a map object without OS input: 32 gotos onto the camp barrel moved it in short bursts, then
// it broke. objpush drives the object round a small circle on the ground with BotW's own RigidBody::setLinearVelocity (the
// call the game's ragdolls and airhold make; sora_sites.h rb_set_linear_velocity): every frame its horizontal velocity is the
// circle's tangent at the set speed plus a pull back onto the circle; its vertical velocity is left as the body had it (the
// last frame's measured fall), so gravity, the ground and anything it hits still act. No warp, no teleport of our Link, no
// save / flag / life write. netobjs sees an ordinary moving object (its 20 Hz sample) and sends it: that is the stream.
// Key 0 (the default) = nothing: no actor read, no call; "objpush ..." lines are answered with one line. Dev live file only.
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#define NOP_MAX_S 600          // at most 10 min of pushing per command (a lab round is < 11 min)
#define NOP_REACH_M 10.0f      // the object is picked within this of our Link
#define NOP_V_DEF 150          // cm/s along the circle (objpushv; GUESS: a calm roll, nothing breaks at it)
#define NOP_V_MIN 20
#define NOP_V_MAX 600
#define NOP_R_DEF 100          // cm, the circle's radius (objpushr)
#define NOP_R_MIN 30
#define NOP_R_MAX 400
#define NOP_PULL 2.0f          // 1/s: how hard it is pulled back onto its point of the circle
#define NOP_VXZ_CAP 2.5f       // horizontal command at most this x the set speed
#define NOP_VY_UP 0.5f         // m/s: the kept vertical velocity is capped upward (a bounce never launches it)
#define NOP_VY_DOWN -20.0f
#define NOP_NAME 48

// "objpush <seconds> [<hashid hex> | <actor name>]" (a live line; "set objpush <seconds>" = the nearest one)
enum { NOP_BAD = 0, NOP_OK };
typedef struct {
    int secs;                  // 0 = stop
    uint32_t h;                // 0 = not by HashId
    char name[NOP_NAME];       // "" = any pushable kind
} NopCmd;

static inline const char *nop_skip(const char *s) { while (*s == ' ' || *s == '\t') s++; return s; }
static inline bool nop_end(const char *s) { s = nop_skip(s); return !*s || *s == '\r' || *s == '\n'; }
static inline bool nop_is_hex_word(const char *a, int n) {
    if (n >= 2 && a[0] == '0' && (a[1] == 'x' || a[1] == 'X')) a += 2, n -= 2;
    if (n < 1 || n > 8) return false;
    for (int i = 0; i < n; i++) {
        char ch = a[i];
        if (!((ch >= '0' && ch <= '9') || (ch >= 'a' && ch <= 'f') || (ch >= 'A' && ch <= 'F'))) return false;
    }
    return true;
}
// -> NOP_OK (c filled) or NOP_BAD (not ours / malformed)
static inline int nop_parse(const char *ln, NopCmd *c) {
    memset(c, 0, sizeof *c);
    if (strncmp(ln, "objpush ", 8)) return NOP_BAD;
    const char *a = nop_skip(ln + 8);
    char *e;
    long s = strtol(a, &e, 10);
    if (e == a || s < 0 || s > NOP_MAX_S) return NOP_BAD;
    c->secs = (int)s;
    a = nop_skip(e);
    if (nop_end(a)) return NOP_OK;
    int n = 0;
    while (a[n] && a[n] != ' ' && a[n] != '\t' && a[n] != '\r' && a[n] != '\n') n++;
    if (!nop_end(a + n) || n >= NOP_NAME) return NOP_BAD;
    // a word of 1-8 hex digits (0x optional) = a HashId; a name has '_' or other letters (every BotW object name does)
    if (nop_is_hex_word(a, n)) {
        unsigned long h = strtoul(a, &e, 16);
        if (e != a + n || !h || h > 0xFFFFFFFEul) return NOP_BAD;
        c->h = (uint32_t)h;
        return NOP_OK;
    }
    memcpy(c->name, a, (size_t)n), c->name[n] = 0;
    return NOP_OK;
}
static inline int nop_clamp(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }

// one push run: the circle (centre c, radius r, the angle it started at), the speed, the time
typedef struct {
    bool on;
    uint32_t h, id;
    uint64_t actor, unit;
    float c[3], r, v, ang0;
    uint64_t t0, until;
    float last[3]; uint64_t last_ms; bool last_ok;  // the last frame's place (the measured velocity)
    float sec_p[3]; uint64_t sec_ms; bool sec_ok;   // the per-second line's start place
    float path;                                     // metres moved (frame to frame) since the last per-second line
    float cmd_v;                                    // the last horizontal command, m/s
    uint32_t frames, calls, fails, secs_moving, secs_logged;
    float sum_speed, max_speed;
} NopRun;

// begin at place p (the object's): the circle passes through p, its centre r metres along -x, so it starts at angle 0
static inline void nop_begin(NopRun *s, uint32_t h, uint64_t actor, uint64_t unit, uint32_t id, const float p[3], float r_m,
                             float v_mps, int secs, uint64_t now) {
    memset(s, 0, sizeof *s);
    s->on = true, s->h = h, s->actor = actor, s->unit = unit, s->id = id;
    s->r = r_m, s->v = v_mps, s->ang0 = 0;
    s->c[0] = p[0] - r_m, s->c[1] = p[1], s->c[2] = p[2];
    s->t0 = now, s->until = now + (uint64_t)secs * 1000u;
    memcpy(s->sec_p, p, sizeof s->sec_p), s->sec_ms = now, s->sec_ok = true;
}
// the circle's point and tangent (x, z) at time now
static inline void nop_point(const NopRun *s, uint64_t now, float P[2], float T[2]) {
    float t = (float)(now - s->t0) / 1000.0f, w = s->r > 0 ? s->v / s->r : 0, a = s->ang0 + w * t;
    P[0] = s->c[0] + s->r * cosf(a), P[1] = s->c[2] + s->r * sinf(a);
    T[0] = -sinf(a), T[1] = cosf(a);
}
// the velocity to write this frame for the object at p (now). Vertical: the last frame's measured one (capped), 0 on the
// first frame / after a gap > 0.5 s. -> v (m/s, world x y z). Also keeps the measured place for the next frame.
static inline void nop_vel(NopRun *s, const float p[3], uint64_t now, float v[3]) {
    float P[2], T[2];
    nop_point(s, now, P, T);
    float vx = s->v * T[0] + NOP_PULL * (P[0] - p[0]), vz = s->v * T[1] + NOP_PULL * (P[1] - p[2]);
    float m = sqrtf(vx * vx + vz * vz), cap = NOP_VXZ_CAP * s->v;
    if (m > cap) vx *= cap / m, vz *= cap / m, m = cap;
    float vy = 0;
    if (s->last_ok && now > s->last_ms && now - s->last_ms <= 500) {
        vy = (p[1] - s->last[1]) / ((float)(now - s->last_ms) / 1000.0f);
        if (!(vy <= NOP_VY_UP)) vy = isfinite(vy) && vy > 0 ? NOP_VY_UP : 0;
        if (vy < NOP_VY_DOWN) vy = NOP_VY_DOWN;
        float dx = p[0] - s->last[0], dy = p[1] - s->last[1], dz = p[2] - s->last[2];
        s->path += sqrtf(dx * dx + dy * dy + dz * dz);
    }
    v[0] = vx, v[1] = vy, v[2] = vz;
    s->cmd_v = m;
    memcpy(s->last, p, sizeof s->last), s->last_ms = now, s->last_ok = true;
}
// how far p is off its point of the circle now (x, z), m
static inline float nop_off(const NopRun *s, const float p[3], uint64_t now) {
    float P[2], T[2];
    nop_point(s, now, P, T);
    return sqrtf((P[0] - p[0]) * (P[0] - p[0]) + (P[1] - p[2]) * (P[1] - p[2]));
}
// once a second: -> true + *speed (m/s over that second: the path moved frame to frame), *chord (straight-line m/s); restarts at p
static inline bool nop_second(NopRun *s, const float p[3], uint64_t now, float *speed, float *chord) {
    if (!s->sec_ok) { memcpy(s->sec_p, p, sizeof s->sec_p), s->sec_ms = now, s->sec_ok = true, s->path = 0; return false; }
    if (now - s->sec_ms < 1000) return false;
    float dx = p[0] - s->sec_p[0], dy = p[1] - s->sec_p[1], dz = p[2] - s->sec_p[2], dt = (float)(now - s->sec_ms) / 1000.0f;
    *speed = s->path / dt, *chord = sqrtf(dx * dx + dy * dy + dz * dz) / dt;
    memcpy(s->sec_p, p, sizeof s->sec_p), s->sec_ms = now, s->path = 0;
    s->secs_logged++, s->sum_speed += *speed;
    if (*speed > s->max_speed) s->max_speed = *speed;
    if (*speed >= 0.3f) s->secs_moving++;
    return true;
}
static inline bool nop_over(const NopRun *s, uint64_t now) { return s->on && now >= s->until; }
