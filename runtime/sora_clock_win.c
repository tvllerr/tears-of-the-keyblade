// Sora in TotK (Tears of the Keyblade), s325 helper tcoop06, co-op plan row L1 (the room clock): TotK's time of day for
// Legend of Kairi's room clock (D:/SoraBotW/src/sw-a41 runtime/sora_clock.h, compiled AS-IS into the co-op driver through
// its net core). LoK binds two exe exports of BotW's (runtime/services/test_warp.c): test_warp_hour (the hour, and whether
// it is held) and test_warp_hold_hour (hold the game's clock at an hour; < 0 releases). These are Tears' answers; the co-op
// driver (tools/sora/driver/sora_totk_netclock.h) hands them to LoK's binding. Report D:/SoraBotW/recon/s325/S325_HELPER_TCOOP06.md.
//
//   float sora_totk_clock_hour(int *held)   the hour 0..24 (the held one while held, LoK's rule), -1 = no time object yet
//   float sora_totk_clock_now(void)         the game's own hour 0..24 (what it shows: LoK's sora_world_env hour), -1 = none
//   void  sora_totk_clock_hold(float hour)  hold at that hour; < 0 = release
//   int   sora_totk_clock_stats(unsigned out[4])   requests made, requests deferred to a game thread, refused, last |off| s
//
// TotK 1.4.3 (main+X = 0x7000000000 + X):
//   time object  t = [[main+0x3a83968] + 0x98] (the world manager's), float [t+0x28] = the second of the day 0..86400
//                (VERIFIED live s321 light; sora_env_win.c / sora_totk_light.h read it), [t+0x48] = the last second asked for
//                (sloppinheimer/totk-pc-recomp docs/coop/facts/engine.md 11.1, MIT: facts only).
//   the request  main+0x21cd794(world manager, s0 = second of the day): `ldr x0, [x0, #0x98]; mov w2, #-1; mov w1, #1;
//                b main+0xb6bff8`, which stores s0 at [t+0x48], -1 at [t+0x4c], sets the request bits in [t+8] and builds the
//                world's change (0xd30 bytes of stack). VERIFIED static (capstone, this job): the AI node that sets the time
//                (calc at main+0x248f1ac: s0 = hour * 3600 + minute * 60, then `b main+0x21cd794`) is its only caller.
//                The game applies it later (engine.md: one request moved a game from 6:43 to 9:55, measured there).
// HOLD, Tears' way (GUESS, no LoK twin): BotW stops TimeMgr's clock (its speed at +0xc4 = 0) and writes WM_Time each hold.
//   TotK's clock speed field is not known, so a Tears hold is a SOFT hold: the wanted second goes through the game's own
//   request only when the game's clock is more than HOLD_TOL_S off it; in between the game's own clock runs on (the same
//   rate as the leader's: TotK's day = 24 real minutes, GUESS = BotW's). sora_totk_clock_hour answers the held hour while
//   held (LoK test_warp_hour's rule), so LoK's guest core re-holds as the room's clock moves; its drift check (CK.env:
//   sora_totk_clock_now) catches a game clock that ran off meanwhile (a paused leader: rate 0).
// Threads: the request is a guest call (kern_cpu(): a game thread). A hold from a thread without a guest Cpu (the paused
// present) is kept and made at the next hour / hold call from a game thread.
#include <math.h>
#include <stdint.h>
#include <string.h>
#include <windows.h>

#include "dispatch.h"
#include "host.h"
#include "layout.h"

#define SORA_API __declspec(dllexport)
#define CK_WM_PTR 0x3a83968ull     // [main + X] = the world manager
#define CK_WM_TIME 0x98u           // world manager + X = the time object
#define CK_T_SEC 0x28u             // time object + X = float, the second of the day
#define CK_FN_REQ 0x21cd794ull     // main + X: (world manager, s0 = second) asks the game for that time
#define CK_DAY_S 86400.0f
#define HOLD_TOL_S 90.0f           // (GUESS) the game's clock this far off the held second = ask again (1.5 game minutes;
                                   // LoK's guest steps every game minute, CLOCK_STEP_H, its drift check at 2, CLOCK_DRIFT_H)

static SRWLOCK g_ck_lock = SRWLOCK_INIT;
static float g_held = -1;          // the held hour (0..24), -1 = not held
static int g_pend;                 // a request waits for a game thread
static float g_pend_s;
static unsigned g_st[4];           // requests made, deferred, refused, last |off| in seconds

static int ck_ok(uint64_t a, uint64_t n) { return a >= 0x10000 && a < (1ull << 47) && mem_guest_readable(a, n); }
static uint64_t ck_q(uint64_t a) { return ck_ok(a, 8) ? *(volatile const uint64_t *)(uintptr_t)a : 0; }

// the world manager and its time object's second of the day; 0 = not there (no world, a load)
static int ck_read(uint64_t *wm, float *sec) {
    uint64_t w = ck_q(MOD_MAIN_BASE + CK_WM_PTR), t = w ? ck_q(w + CK_WM_TIME) : 0;
    if (!t || !ck_ok(t + CK_T_SEC, 4)) return 0;
    float s = *(volatile const float *)(uintptr_t)(t + CK_T_SEC);
    if (!(s >= 0.0f && s <= CK_DAY_S + 0.5f)) return 0;
    *wm = w, *sec = s;
    return 1;
}
static float ck_off(float a, float b) {   // |a - b| on the 24 h circle, seconds
    float d = fabsf(fmodf(a - b, CK_DAY_S));
    return d > CK_DAY_S / 2 ? CK_DAY_S - d : d;
}

// the request, on a game thread (caller holds g_ck_lock); 1 = asked
static int ck_request(float s) {
    uint64_t wm;
    float now;
    Cpu *c = kern_cpu();
    if (!c) { g_pend = 1, g_pend_s = s, g_st[1]++; return 0; }
    uint64_t fn = MOD_MAIN_BASE + CK_FN_REQ;
    if (!ck_read(&wm, &now) || !rt_dispatch_lookup(fn)) { g_st[2]++; return 0; }
    static Cpu save;   // (under g_ck_lock)
    memcpy(&save, c, sizeof save);
    uint64_t sp = (c->sp - 0x400) & ~15ull;
    if (!ck_ok(sp - 0x2000, 0x2000)) { g_st[2]++; return 0; }   // (main+0xb6bff8 takes 0xd90 bytes of stack)
    c->sp = sp;
    memset(&c->v[0], 0, sizeof c->v[0]);
    memcpy(&c->v[0], &s, sizeof s);
    rt_call(c, fn, 1, wm);
    memcpy(c, &save, sizeof save);
    g_pend = 0, g_st[0]++, g_st[3] = (unsigned)ck_off(now, s);
    static unsigned said;
    if (said++ < 8 || !(g_st[0] % 100))
        rt_logf("[sora-clock] asked the game for %02d:%02d (it was %02d:%02d, %u requests)\n", (int)(s / 3600) % 24, (int)fmodf(s / 60, 60),
                (int)(now / 3600) % 24, (int)fmodf(now / 60, 60), g_st[0]);
    return 1;
}
static void ck_pending(void) {
    if (g_pend && kern_cpu()) ck_request(g_pend_s);
}

SORA_API float sora_totk_clock_now(void) {
    uint64_t wm;
    float s;
    return ck_read(&wm, &s) ? fmodf(s, CK_DAY_S) / 3600.0f : -1.0f;
}

SORA_API float sora_totk_clock_hour(int *held) {
    AcquireSRWLockExclusive(&g_ck_lock);
    ck_pending();
    float h = g_held;
    ReleaseSRWLockExclusive(&g_ck_lock);
    if (held) *held = h >= 0;
    float now = sora_totk_clock_now();
    if (now < 0) return -1.0f;
    return h >= 0 ? h : now;
}

SORA_API void sora_totk_clock_hold(float hour) {
    AcquireSRWLockExclusive(&g_ck_lock);
    if (!(hour >= 0) || hour > 24.0f) {
        if (g_held >= 0) rt_logf("[sora-clock] hold released at %.2f (the game's clock runs on)\n", g_held);
        g_held = -1, g_pend = 0;
    } else {
        if (hour >= 24.0f) hour = 0;
        if (g_held < 0) rt_logf("[sora-clock] held at %.2f (soft hold: the game's own request when its clock is %.0f s off)\n", hour, HOLD_TOL_S);
        g_held = hour;
        uint64_t wm;
        float now, s = hour * 3600.0f;
        if (ck_read(&wm, &now) && ck_off(now, s) > HOLD_TOL_S) ck_request(s);
        else g_pend = 0;
    }
    ReleaseSRWLockExclusive(&g_ck_lock);
}

SORA_API int sora_totk_clock_stats(unsigned out[4]) {
    if (out) memcpy(out, g_st, sizeof g_st);
    return 1;
}
