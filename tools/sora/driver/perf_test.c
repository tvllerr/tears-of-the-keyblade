// Host test of tools/sora/driver/sora_totk_perf.h (s331 tfps: the fps plan's fixes 2 + 3 + the A/B windows), no game.
// A stub world of enemies in pool order; the stub sora_totk_enemies is runtime/sora_world_win.c's walk (the same insertion
// sort on dist * dist, the same d2 <= r2 test), so a key-ON answer is compared with what the live walk would have answered
// at the same moment (DIFFERENTIAL), call by call, over random updates: random callers (max 1..64, radius 0 / 1..40 m),
// damage between calls, deaths (life 0, still listed), despawns of enemies with a Life component (live walk: gone; memo:
// dropped by rule b). Plus: key off = every call is the live walk with the caller's own arguments; outside the frame / another
// thread / max > 64 / Link moved = the live walk; one walk per update with the key; the world-flags memo; the A/B windows.
// Build + run: sh tools/sora/driver/perf_test.sh [out dir]
#include <math.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// ---- what sora_totk.c gives the header
typedef unsigned long DWORD;
typedef union { long long QuadPart; } LARGE_INTEGER;
static DWORD g_tid = 7;
static DWORD GetCurrentThreadId(void) { return g_tid; }
static long InterlockedIncrement(volatile long *p) { return ++*p; }
static long long g_qpc;
static int QueryPerformanceFrequency(LARGE_INTEGER *f) { f->QuadPart = 1000000; return 1; }
static int QueryPerformanceCounter(LARGE_INTEGER *c) { c->QuadPart = (g_qpc += 9000); return 1; }   // (9 ms an update)
typedef struct {
    uint64_t actor;
    uint32_t id;
    int32_t state;
    float pos[3];
    float dist;
    int32_t life, max_life;
    char name[48];
} SoraTotkEnemy;
static char g_logs[64][600];
static int g_nlog;
static void LOG(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(g_logs[g_nlog % 64], sizeof g_logs[0], fmt, ap);
    va_end(ap);
    g_nlog++;
}
static const char *g_cfg[8][2];
static const char *sora_totk_cfg(const char *name) {
    for (int i = 0; i < 8 && g_cfg[i][0]; i++)
        if (!strcmp(g_cfg[i][0], name)) return g_cfg[i][1];
    return NULL;
}
static double sora_totk_world_s(void) { return 1.0; }
static uint64_t g_drawn;
static int sora_draw_diag(char *why, int cap, uint64_t *d) { (void)why, (void)cap; if (d) *d = g_drawn; return 0; }

// ---- the stub world (pool order = array order)
typedef struct { bool alive, has_life; uint64_t actor; uint32_t id; float pos[3]; int32_t life, max; char name[48]; } En;
#define NEN 160
static En W[NEN];
static int g_nw;
static float g_lp[3];
static int g_walks, g_last_max;
static float g_last_r;
static unsigned g_wf_live, g_scans;
static int sora_totk_link_pos(float p[3]) { memcpy(p, g_lp, 12); return 1; }
// runtime/sora_world_win.c sora_totk_enemies, the same steps on the stub pool
static int sora_totk_enemies(SoraTotkEnemy *out, int max, float radius) {
    g_walks++, g_last_max = max, g_last_r = radius;
    float lp[3];
    if (!out || max <= 0 || !sora_totk_link_pos(lp)) return 0;
    float r2 = radius > 0 ? radius * radius : 3.4e38f;
    int got = 0;
    for (int i = 0; i < g_nw; i++) {
        En *w = &W[i];
        if (!w->alive) continue;
        const float *p = w->pos;
        float dx = p[0] - lp[0], dy = p[1] - lp[1], dz = p[2] - lp[2], d2 = dx * dx + dy * dy + dz * dz;
        if (!(d2 <= r2)) continue;
        int at = got;
        while (at > 0 && out[at - 1].dist * out[at - 1].dist > d2) at--;
        if (at >= max) continue;
        int last = got < max ? got : max - 1;
        memmove(&out[at + 1], &out[at], (size_t)(last - at) * sizeof *out);
        if (got < max) got++;
        SoraTotkEnemy *e = &out[at];
        memset(e, 0, sizeof *e);
        e->actor = w->actor, e->id = w->id, e->state = 4;
        memcpy(e->pos, p, 12);
        e->dist = sqrtf(d2);
        e->life = e->max_life = -1;
        if (w->has_life) e->life = w->life, e->max_life = w->max;
        snprintf(e->name, sizeof e->name, "%s", w->name);
    }
    return got;
}
static int sora_totk_enemy_life(uint64_t actor, uint32_t id, int32_t *life, int32_t *mx) {
    for (int i = 0; i < g_nw; i++)
        if (W[i].actor == actor && W[i].id == id) {
            if (!W[i].alive || !W[i].has_life) return -1;
            if (life) *life = W[i].life;
            if (mx) *mx = W[i].max;
            return 1;
        }
    return -1;
}
static unsigned sora_totk_world_flags(void) { return g_scans++, g_wf_live; }

#include "sora_totk_perf.h"
#undef sora_totk_enemies
#undef sora_totk_world_flags

static int g_fail, g_n;
#define CHECK(c, ...) do { g_n++; if (!(c)) { g_fail++; if (g_fail < 30) { printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } } while (0)

static uint32_t g_rng = 12345;
static uint32_t rnd(void) { g_rng = g_rng * 1103515245u + 12345u; return g_rng >> 8; }
static float frand(float lo, float hi) { return lo + (hi - lo) * (float)(rnd() % 100000) / 100000.0f; }

static void world_new(int n) {
    g_nw = n;
    for (int i = 0; i < n; i++) {
        En *w = &W[i];
        memset(w, 0, sizeof *w);
        w->alive = true, w->has_life = rnd() % 8 != 0;
        w->actor = 0x10000000ull + 0x1000ull * (uint64_t)i, w->id = 100 + (uint32_t)i;
        // (some exact ties: the same distance from Link at different spots)
        float d = rnd() % 5 == 0 ? (float)(1 + rnd() % 20) : frand(0.5f, 60);
        float a = frand(0, 6.2831f);
        w->pos[0] = g_lp[0] + d * cosf(a), w->pos[2] = g_lp[2] + d * sinf(a), w->pos[1] = g_lp[1] + (rnd() % 3 == 0 ? frand(-3, 3) : 0);
        if (rnd() % 7 == 0) w->pos[0] = g_lp[0] + d, w->pos[1] = g_lp[1], w->pos[2] = g_lp[2];   // (exact tie on the x axis)
        w->max = 10 + (int32_t)(rnd() % 100), w->life = w->max;
        snprintf(w->name, sizeof w->name, "Enemy_%s_%d", i % 3 ? "Bokoblin" : "Keese", i);
    }
}
static bool same(const SoraTotkEnemy *a, int na, const SoraTotkEnemy *b, int nb) {
    if (na != nb) return false;
    for (int i = 0; i < na; i++)
        if (memcmp(&a[i], &b[i], sizeof a[i])) return false;
    return true;
}
static void set_keys(const char *enemy, const char *wflags, const char *ab) {
    memset(g_cfg, 0, sizeof g_cfg);
    int k = 0;
    if (enemy) g_cfg[k][0] = "TOTK_SORA_ENEMY_MEMO", g_cfg[k++][1] = enemy;
    if (wflags) g_cfg[k][0] = "TOTK_SORA_WFLAGS_MEMO", g_cfg[k++][1] = wflags;
    if (ab) g_cfg[k][0] = "TOTK_SORA_PERF_AB", g_cfg[k++][1] = ab;
    memset(&TP, 0, sizeof TP);
}

int main(void) {
    SoraTotkEnemy got[TPM_MAX + 8], want[TPM_MAX + 8];
    // 0. (s332) no key = fix 3 ON by default (the counter line stays off)
    set_keys(NULL, NULL, NULL);
    world_new(40);
    tperf_begin();
    tperf_end(0);
    CHECK(TP.keys == TPF_ENEMY, "no key: the enemy memo is on by default (keys %u)", TP.keys);
    // 1. key off (=0): every call in the frame is the live walk with the caller's own arguments, the answer untouched
    set_keys("0", NULL, NULL);
    world_new(120);
    tperf_begin();
    for (int c = 0; c < 6; c++) {
        int mx = 1 + (int)(rnd() % 64);
        float r = c & 1 ? 0 : frand(1, 40);
        int w0 = g_walks;
        int n = tperf_enemies(got, mx, r);
        CHECK(g_walks == w0 + 1 && g_last_max == mx && g_last_r == r, "key off: call %d is one live walk with max %d radius %g", c, mx, r);
        int m = sora_totk_enemies(want, mx, r);
        CHECK(same(got, n, want, m), "key off: the live answer");
    }
    tperf_end(0);
    CHECK(TP.keys == 0 && TP.on == 0, "key 0: nothing in force");

    // 2. differential: key ON vs the live walk at the same moment, random updates
    set_keys("1", NULL, NULL);
    int calls = 0, walks = 0, diffs = 0, shorts = 0, dropped = 0, kept_nolife = 0;
    for (int u = 0; u < 4000; u++) {
        if (u % 50 == 0) world_new(20 + (int)(rnd() % 140));
        tperf_begin();
        int w0 = g_walks, ncall = (int)(rnd() % 7);
        for (int c = 0; c < ncall; c++) {
            // between calls: damage, a death (life 0, still listed), a despawn of an enemy WITH a Life component
            int k = (int)(rnd() % (unsigned)g_nw);
            switch (rnd() % 6) {
            case 0: if (W[k].has_life && W[k].life > 0) W[k].life -= 1 + (int32_t)(rnd() % 5); if (W[k].life < 0) W[k].life = 0; break;
            case 1: if (W[k].has_life) W[k].life = 0; break;
            case 2: if (W[k].has_life && rnd() % 3 == 0) W[k].alive = false, dropped++; break;
            default: break;
            }
            int mx = 1 + (int)(rnd() % 64);
            float r = rnd() % 4 == 0 ? 0 : frand(1, 40);
            int n = tperf_enemies(got, mx, r);
            int lw = g_walks;
            int m = sora_totk_enemies(want, mx, r);
            g_walks = lw;   // (the reference walk is not the driver's)
            calls++;
            // (a Life enemy among the memo's 64 gone since the walk: rule b drops it, and the live walk would list the 65th
            // nearest in its place: the memo answer is then the live answer's first n entries, only when the memo was full)
            if (n < m && TP.en_n == TPM_MAX && same(got, n, want, n)) shorts++;
            else if (!same(got, n, want, m)) diffs++;
        }
        walks += g_walks - w0;
        CHECK(g_walks - w0 == (ncall ? 1 : 0), "update %d: %d caller(s), %d walk(s) (rule c: lazy, one per update)", u, ncall, g_walks - w0);
        tperf_end(0);
        // a respawn so the pool does not run dry
        for (int i = 0; i < g_nw; i++) if (!W[i].alive && rnd() % 4 == 0) W[i].alive = true, W[i].life = W[i].max, W[i].id += 1000;
    }
    CHECK(diffs == 0, "key ON = the live walk at the same moment: %d of %d calls differ", diffs, calls);
    printf("differential: %d calls in 4000 updates, %d walks, %d despawns; %d differ, %d shorter by a despawn in a full 64 memo (expected)\n",
           calls, walks, dropped, diffs, shorts);

    // 3. rule b by hand: a Life enemy gone since the walk is dropped; an enemy WITHOUT a Life component stays (as today)
    set_keys("1", NULL, NULL);
    world_new(3);
    for (int i = 0; i < 3; i++) W[i].pos[0] = g_lp[0] + 1 + (float)i, W[i].pos[1] = g_lp[1], W[i].pos[2] = g_lp[2];
    W[0].has_life = true, W[1].has_life = false, W[2].has_life = true;
    tperf_begin();
    int n = tperf_enemies(got, 8, 0);
    CHECK(n == 3, "3 listed (%d)", n);
    W[0].alive = false, W[1].alive = false, W[2].life = 0;
    n = tperf_enemies(got, 8, 0);
    CHECK(n == 2 && got[0].actor == W[1].actor && got[0].life == -1 && got[1].actor == W[2].actor && got[1].life == 0,
          "rule b: the gone Life enemy dropped, the no-Life one kept with -1, the dead one listed with life 0 (%d)", n);
    kept_nolife = n;
    tperf_end(0);
    // 4. outside the frame / another thread / max > 64 / Link moved = the live walk
    set_keys("1", NULL, NULL);
    world_new(80);
    tperf_begin();
    tperf_enemies(got, 8, 10);
    int w0 = g_walks;
    tperf_enemies(got, 8, 10);
    CHECK(g_walks == w0, "second call in the update: no walk");
    g_tid = 9;
    tperf_enemies(got, 8, 10);
    CHECK(g_walks == w0 + 1 && g_last_max == 8 && TP.out_en == 1, "another thread: the live walk with its own arguments, counted outside");
    g_tid = 7;
    tperf_enemies(got, 65, 10);
    CHECK(g_walks == w0 + 2 && g_last_max == 65, "max 65: the live walk");
    g_lp[0] += 0.5f;
    n = tperf_enemies(got, 8, 10);
    int m = sora_totk_enemies(want, 8, 10);
    CHECK(g_walks == w0 + 4 && g_last_max == 8 && same(got, n, want, m), "Link moved: a new memo walk (max 64), the live answer");
    CHECK(TP.en_n <= TPM_MAX, "the memo holds at most %d", TPM_MAX);
    tperf_end(0);
    tperf_enemies(got, 8, 10);
    CHECK(g_last_max == 8 && TP.out_en == 2, "after tperf_end (the paused present): the live walk");

    // 5. fix 2: one scan per update inside the frame; outside / other thread / key off = live
    set_keys(NULL, "1", NULL);
    tperf_begin();
    g_scans = 0, g_wf_live = 2;
    unsigned a = tperf_world_flags(), b = tperf_world_flags(), c3 = tperf_world_flags();
    CHECK(g_scans == 1 && a == 2 && b == 2 && c3 == 2, "wflags memo: 3 calls, %u scan(s)", g_scans);
    g_wf_live = 4;
    CHECK(tperf_world_flags() == 2 && g_scans == 1, "a screen opened mid-update is seen next update (LoK's granularity)");
    g_tid = 9;
    CHECK(tperf_world_flags() == 4 && g_scans == 2, "another thread: the live scan");
    g_tid = 7;
    tperf_end(0);
    CHECK(tperf_world_flags() == 4 && g_scans == 3, "outside the frame (paused present): the live scan");
    tperf_begin();
    CHECK(tperf_world_flags() == 4 && g_scans == 4, "next update: a new scan");
    tperf_end(0);
    set_keys(NULL, NULL, NULL);
    tperf_begin();
    g_scans = 0;
    tperf_world_flags(), tperf_world_flags();
    CHECK(g_scans == 2, "key off: every call scans (%u)", g_scans);
    tperf_end(0);

    // 6. A/B windows: the set keys in force in odd windows only; one line per window; the A-A case (no key) labels only
    set_keys("1", "1", "60");
    g_nlog = 0;
    int on_frames = 0;
    for (int f = 1; f <= 240; f++) {
        tperf_begin();
        bool on = tperf_fix_on(TPF_ENEMY) && tperf_fix_on(TPF_WFLAGS);
        bool want_on = ((f - 1) / 60) & 1;
        if (on != want_on) { CHECK(false, "frame %d: keys %s, want %s", f, on ? "on" : "off", want_on ? "on" : "off"); break; }
        on_frames += on;
        tperf_ms(1.0);
        tperf_end(0);
    }
    CHECK(on_frames == 120 && g_nlog == 1 + 4, "A/B: 120 of 240 frames in force, 4 window lines + the key line (%d lines)", g_nlog);
    CHECK(strstr(g_logs[1], "A/B window 0 (A: keys off)") && strstr(g_logs[2], "A/B window 1 (B: keys ON)") && strstr(g_logs[2], "driver 1.000 ms avg over 60"),
          "window lines: %s", g_logs[2]);
    set_keys("1", NULL, "10");
    CHECK(TP.ab == 0, "(reset)");
    tperf_begin();
    CHECK(TP.ab == 60, "A/B below 60 updates = 60");
    tperf_end(0);
    // the counter line every 900 updates (TOTK_SORA_PERFLOG=1)
    memset(g_cfg, 0, sizeof g_cfg);
    g_cfg[0][0] = "TOTK_SORA_PERFLOG", g_cfg[0][1] = "1";
    memset(&TP, 0, sizeof TP);
    g_nlog = 0;
    for (int f = 1; f <= 1800; f++) {
        tperf_begin();
        tperf_world_flags(), tperf_world_flags();
        tperf_enemies(got, 8, 10);
        tperf_end((unsigned)f);
    }
    CHECK(g_nlog == 3 && strstr(g_logs[1], "per update enemies 1.00 calls 1.00 walks, world flags 2.00 calls 2.00 scans, TotK lock reads 1.000"),
          "counter line: %s", g_logs[1]);
    (void)kept_nolife;
    printf("perf_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
