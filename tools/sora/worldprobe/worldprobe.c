// Sora in TotK s319 world API test driver (helper "worldapi"): game/sora_mod.dll that checks the world API of
// runtime/sora_world_win.c (sora_world.h) live in the prologue cave save, using only that API (plus sora_totk_log for
// the log and sora_totk_world_s for the schedule). Never moves Link. Schedule, world seconds:
//   every update   flag changes (sora_totk_world_flags + sora_totk_screens), gaps > 250 ms (sora_totk_update_gap_ms)
//   3.0            enemies near Link: the list (nearest first) and how many within 200 m
//   3.5            Keese A: sora_totk_damage(A, 1); Keese B: sora_totk_set_life(B, 0); both watched until refused
//   4.0 .. 4.6     Link's life: read, set 100 (max - 4 below 10 hearts), read back, set back to the start value, read back
//   3.5 .. 5.5     the nearest enemy with life > 1 (D, Sky Island save): damage 1, set_life lower and higher, heal
//   10.0           calls on A and B again (gone: every call refused), Keese C still listed with its life
// A host thread polls sora_totk_world_flags + sora_totk_since_update_ms every 100 ms (the "any thread" calls), so the
// Purah Pad shows while the player update stands still.
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <windows.h>

typedef struct SoraTotkEnemy {
    uint64_t actor;
    uint32_t id;
    int32_t state;
    float pos[3];
    float dist;
    int32_t life, max_life;
    char name[48];
} SoraTotkEnemy;

__declspec(dllimport) int sora_totk_enemies(SoraTotkEnemy *out, int max, float radius);
__declspec(dllimport) int sora_totk_enemy_life(uint64_t actor, uint32_t id, int32_t *life, int32_t *max);
__declspec(dllimport) int sora_totk_damage(uint64_t actor, uint32_t id, int32_t amount);
__declspec(dllimport) int sora_totk_set_life(uint64_t actor, uint32_t id, int32_t life);
__declspec(dllimport) int sora_totk_link_life(int32_t *life, int32_t *max);
__declspec(dllimport) int sora_totk_link_set_life(int32_t life);
__declspec(dllimport) unsigned sora_totk_world_flags(void);
__declspec(dllimport) int sora_totk_screens(char *out, int n);
__declspec(dllimport) int sora_totk_since_update_ms(void);
__declspec(dllimport) int sora_totk_update_gap_ms(void);
__declspec(dllimport) void sora_totk_log(const char *msg);
__declspec(dllimport) double sora_totk_world_s(void);

static void logf_(const char *fmt, ...) {
    char b[1200];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(b, sizeof b, fmt, ap);
    va_end(ap);
    sora_totk_log(b);
}
#define L(...) logf_("worldprobe: " __VA_ARGS__)

static const char *flag_text(unsigned f, char *b) {
    snprintf(b, 64, "%u (%s%s%s%s)", f, f & 1 ? "event " : "", f & 2 ? "loading " : "", f & 4 ? "screen " : "",
             f ? "" : "free play");
    return b;
}

// ---- the any-thread poll
static volatile LONG g_stop;
static HANDLE g_thread;
static DWORD WINAPI poll_thread(void *arg) {
    (void)arg;
    unsigned last = ~0u;
    int stalled = 0;
    while (!g_stop) {
        unsigned f = sora_totk_world_flags();
        int ms = sora_totk_since_update_ms();
        if (f != last || (ms > 500) != stalled) {
            char b[64], scr[600];
            sora_totk_screens(scr, sizeof scr);
            L("thread: flags %s, %d ms since the player update, screens: %s", flag_text(f, b), ms, scr);
            last = f, stalled = ms > 500;
        }
        Sleep(100);
    }
    return 0;
}

static SoraTotkEnemy A, B, C, D;
static int have_a, have_b, have_c, have_d, a_gone, b_gone;
static unsigned calls;

static void list_enemies(const char *why) {
    SoraTotkEnemy e[16];
    LARGE_INTEGER t0, t1, fq;
    QueryPerformanceCounter(&t0);
    int n = sora_totk_enemies(e, 16, 0);
    QueryPerformanceCounter(&t1);
    QueryPerformanceFrequency(&fq);
    SoraTotkEnemy within[16];
    int n200 = sora_totk_enemies(within, 16, 200.f), n100 = sora_totk_enemies(within, 16, 100.f);
    L("enemies (%s): %d listed (any distance), %d within 200 m, %d within 100 m, call %.0f us", why, n, n200, n100,
      (double)(t1.QuadPart - t0.QuadPart) * 1e6 / fq.QuadPart);
    for (int i = 0; i < n; i++)
        L("  %d %-24s actor 0x%llx id 0x%x state %d life %d/%d dist %.1f m pos %.1f %.1f %.1f", i, e[i].name,
          (unsigned long long)e[i].actor, e[i].id, e[i].state, e[i].life, e[i].max_life, e[i].dist, e[i].pos[0],
          e[i].pos[1], e[i].pos[2]);
    if (!have_a) {
        int k = 0;
        for (int i = 0; i < n; i++) {
            if (strncmp(e[i].name, "Enemy_Keese", 11)) continue;
            if (k == 0) A = e[i], have_a = 1;
            else if (k == 1) B = e[i], have_b = 1;
            else if (k == 2) C = e[i], have_c = 1;
            k++;
        }
    }
    for (int i = 0; i < n && !have_d; i++)
        if (e[i].max_life > 1) D = e[i], have_d = 1;
}

// an enemy with more than 1 life (Sky Island save, tk_sky_1201): damage 1, set lower and higher by the message, heal
// back with a negative damage
static void life_gt1(double ws) {
    static int st;
    static double t0;
    static int32_t l0 = -9, m0 = -9;
    if (!have_d || st > 4) return;
    int32_t l = -9, m = -9;
    if (st == 0 && ws >= 3.5) {
        st = 1, t0 = ws;
        sora_totk_enemy_life(D.actor, D.id, &l0, &m0);
        int r = sora_totk_damage(D.actor, D.id, 1);
        sora_totk_enemy_life(D.actor, D.id, &l, &m);
        L("D %s 0x%llx id 0x%x: life %d/%d, damage(D, 1) returned %d, enemy_life now %d/%d (world %.2f s)", D.name,
          (unsigned long long)D.actor, D.id, l0, m0, r, l, m, ws);
    } else if (st == 1 && ws >= t0 + 0.4) {
        st = 2, t0 = ws;
        sora_totk_enemy_life(D.actor, D.id, &l, &m);
        int r = sora_totk_set_life(D.actor, D.id, l0 - 5);
        L("D 0.4 s later: life %d/%d (kept); set_life(D, %d) LOWER returned %d (world %.2f s)", l, m, l0 - 5, r, ws);
    } else if (st == 2 && ws >= t0 + 0.4) {
        st = 3, t0 = ws;
        sora_totk_enemy_life(D.actor, D.id, &l, &m);
        int r = sora_totk_set_life(D.actor, D.id, l0);
        L("D after the lower set: life %d/%d; set_life(D, %d) HIGHER returned %d (world %.2f s)", l, m, l0, r, ws);
    } else if (st == 3 && ws >= t0 + 0.4) {
        st = 4, t0 = ws;
        sora_totk_enemy_life(D.actor, D.id, &l, &m);
        int r = l < l0 ? sora_totk_damage(D.actor, D.id, l - l0) : l;
        L("D after the higher set: life %d/%d; heal by damage(D, %d) returned %d (world %.2f s)", l, m, l - l0, r, ws);
    } else if (st == 4 && ws >= t0 + 0.4) {
        st = 5;
        int r = sora_totk_enemy_life(D.actor, D.id, &l, &m);
        L("D at the end: enemy_life %d life %d/%d, start %d (world %.2f s)", r, l, m, l0, ws);
    }
}

static void watch(const char *who, SoraTotkEnemy *e, int *gone, double ws) {
    int32_t l = -9, m = -9;
    int r = sora_totk_enemy_life(e->actor, e->id, &l, &m);
    if (r < 0 && !*gone) {
        *gone = 1;
        L("%s: enemy_life refused (-1) from world %.2f s: the actor left the pool or is dying", who, ws);
    } else if (r >= 0 && calls % 15 == 0)
        L("%s: enemy_life %d -> life %d/%d (world %.2f s)", who, r, l, m, ws);
}

__declspec(dllexport) void sora_mod_frame(void) {
    calls++;
    double ws = sora_totk_world_s();
    if (calls == 1) {
        L("loaded (update gap %d ms)", sora_totk_update_gap_ms());
        g_stop = 0;
        g_thread = CreateThread(NULL, 0, poll_thread, NULL, 0, NULL);
    }
    static unsigned last = ~0u;
    unsigned f = sora_totk_world_flags();
    if (f != last) {
        char b[64], scr[600];
        int n = sora_totk_screens(scr, sizeof scr);
        L("flags %s at world %.2f s; %d screens open: %s", flag_text(f, b), ws, n, scr);
        last = f;
    }
    int gap = sora_totk_update_gap_ms();
    if (gap > 250) L("gap: the world stood still %d ms before this update (world %.2f s)", gap, ws);
    static int life_last = -999;
    int32_t ll = -1, lm = -1;
    int lr = sora_totk_link_life(&ll, &lm);
    if (ll != life_last) L("link_life %d: %d / %d quarter hearts (world %.2f s)", lr, ll, lm, ws), life_last = ll;

    static int step;
    if (step == 0 && ws >= 3.0) step = 1, list_enemies("3 s");
    if (step == 1 && ws >= 3.5) {
        step = 2;
        if (have_a) {
            int32_t l = -9, m = -9;
            sora_totk_enemy_life(A.actor, A.id, &l, &m);
            int r = sora_totk_damage(A.actor, A.id, 1);
            L("damage(A %s 0x%llx id 0x%x, 1): life %d/%d -> returned %d (world %.2f s)", A.name,
              (unsigned long long)A.actor, A.id, l, m, r, ws);
        } else L("no Keese A");
        if (have_b) {
            int32_t l = -9, m = -9;
            sora_totk_enemy_life(B.actor, B.id, &l, &m);
            int r = sora_totk_set_life(B.actor, B.id, 0);
            int32_t l2 = -9;
            sora_totk_enemy_life(B.actor, B.id, &l2, NULL);
            L("set_life(B %s 0x%llx id 0x%x, 0): life %d/%d -> returned %d, life right after %d (world %.2f s)", B.name,
              (unsigned long long)B.actor, B.id, l, m, r, l2, ws);
        } else L("no Keese B");
        // refusals: a wrong id and a null actor
        L("refusal checks: damage(A, wrong id) %d, enemy_life(0, 0) %d, set_life(A, wrong id) %d",
          have_a ? sora_totk_damage(A.actor, A.id ^ 0x5a5a, 1) : -2, sora_totk_enemy_life(0, 0, NULL, NULL),
          have_a ? sora_totk_set_life(A.actor, A.id ^ 0x5a5a, 0) : -2);
    }
    if (step >= 2 && ws < 12.0) {
        if (have_a) watch("A", &A, &a_gone, ws);
        if (have_b) watch("B", &B, &b_gone, ws);
    }
    if (step >= 2) life_gt1(ws);
    static int32_t start_life = -1;
    if (step == 2 && ws >= 4.0) {
        step = 3;
        sora_totk_link_life(&start_life, NULL);
        int32_t mx = -1;
        sora_totk_link_life(NULL, &mx);
        int want = mx >= 40 ? 100 : mx - 4;
        int r = sora_totk_link_set_life(want);
        L("link_set_life(%d) from %d returned %d (world %.2f s)", want, start_life, r, ws);
    }
    if (step == 3 && ws >= 4.3) {
        step = 4;
        int32_t l = -1, m = -1;
        sora_totk_link_life(&l, &m);
        L("link_life 0.3 s after the set: %d / %d (world %.2f s)", l, m, ws);
    }
    if (step == 4 && ws >= 4.6) {
        step = 5;
        int r = sora_totk_link_set_life(start_life);
        L("link_set_life(%d) back returned %d (world %.2f s)", start_life, r, ws);
    }
    if (step == 5 && ws >= 10.0) {
        step = 6;
        list_enemies("10 s");
        int32_t l = -9, m = -9;
        int rc = have_c ? sora_totk_enemy_life(C.actor, C.id, &l, &m) : -2;
        L("after: A enemy_life %d damage %d set_life %d; B enemy_life %d damage %d; C enemy_life %d (life %d/%d)",
          have_a ? sora_totk_enemy_life(A.actor, A.id, NULL, NULL) : -2, have_a ? sora_totk_damage(A.actor, A.id, 1) : -2,
          have_a ? sora_totk_set_life(A.actor, A.id, 0) : -2, have_b ? sora_totk_enemy_life(B.actor, B.id, NULL, NULL) : -2,
          have_b ? sora_totk_damage(B.actor, B.id, 1) : -2, rc, l, m);
    }
}

__declspec(dllexport) void sora_mod_unload(void) {
    g_stop = 1;
    if (g_thread) WaitForSingleObject(g_thread, 2000), CloseHandle(g_thread), g_thread = NULL;
    L("unloaded");
}
