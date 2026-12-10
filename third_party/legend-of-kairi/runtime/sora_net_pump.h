// sora_net_pump.h (s328 netpump): the glue of `set netstat 2` (netstat 1 = sora_net_stat.h's line only, as before; 2 = that
// line + this one). The pure half is sora_net_pump_core.h (host test runtime/test/netpump_test.c). Included at
// the end of sora_net_stat.h (needs g_netstat, nst_ns, LOG; also where sora_net_udp.h alone includes it).
//   live: set netstat 2 = one "[netpump] win ..." line every 5 s (per SECTION of net_frame: avg / max us; the pump's CPU share)
//         + one "[netpump] spike ..." line for a frame whose pump took >= NPT_SPIKE_US (4 ms; 6 lines per window at most).
// Where it times: sora_net.h net_frame calls npt_begin first and npt_end last; npt_mark(NPT_x) after each section (net_frame and
// net_tick). A mark outside a frame (net_tick from net_sora_off) does nothing. With netstat 0 / 1: npt_begin returns at once,
// every npt_mark is one compare.
// CPU share (GUESS until the lab shows ~100 % on quiet frames): Windows = the thread's QueryThreadCycleTime over the TSC
// (__builtin_ia32_rdtsc) of the same span (both count the invariant TSC on this PC's CPU); Linux = CLOCK_THREAD_CPUTIME_ID over
// the QueryPerformanceCounter shim (both ns). A spike with a low share = the game thread did not run (pre-empted by the other
// copies / the GPU driver, or waiting in a blocking call) for most of it; a high share = real work in that section.
#pragma once
#include "sora_net_pump_core.h"
#ifndef _WIN32
#include <time.h>
#endif

static struct {
    NptWin w;
    uint64_t since;            // window start (ms; 0 = not started)
    int64_t t0, t_last;        // QPC at the frame's start / the last mark (0 = no frame being timed)
    uint64_t c0, k0;           // thread CPU + wall at the frame's start (cycles on Windows, ns on Linux)
    uint64_t cur[NPT_N];       // this frame's ticks per section
} NPTG;

static inline void npt_cpu_now(uint64_t *cpu, uint64_t *wall) {
#ifdef _WIN32
    ULONG64 c = 0;
    QueryThreadCycleTime(GetCurrentThread(), &c);
    *cpu = (uint64_t)c, *wall = (uint64_t)__builtin_ia32_rdtsc();
#else
    struct timespec ts;
    clock_gettime(CLOCK_THREAD_CPUTIME_ID, &ts);
    *cpu = (uint64_t)ts.tv_sec * 1000000000u + (uint64_t)ts.tv_nsec, *wall = sw_mono_ns();
#endif
}
static inline void npt_begin(void) {
    if (g_netstat < 2) { NPTG.t_last = 0; return; }
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    memset(NPTG.cur, 0, sizeof NPTG.cur);
    npt_cpu_now(&NPTG.c0, &NPTG.k0);
    NPTG.t0 = NPTG.t_last = t.QuadPart ? t.QuadPart : 1;
}
static inline void npt_mark(int s) {
    if (!NPTG.t_last) return;
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    if (s >= 0 && s < NPT_N && t.QuadPart > NPTG.t_last) NPTG.cur[s] += (uint64_t)(t.QuadPart - NPTG.t_last);
    NPTG.t_last = t.QuadPart;
}
static void npt_end(uint64_t now) {
    if (!NPTG.t_last) return;
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    uint64_t c1, k1;
    npt_cpu_now(&c1, &k1);
    int pm = npt_cpu_pm(c1 - NPTG.c0, k1 - NPTG.k0);
    uint64_t ns[NPT_N];
    for (int s = 0; s < NPT_N; s++) ns[s] = nst_ns((int64_t)NPTG.cur[s]);
    uint64_t wall = nst_ns(t.QuadPart - NPTG.t0);
    NPTG.t_last = 0;
    static char line[1024];
    if (npt_frame(&NPTG.w, ns, wall, pm, NPT_SPIKE_US)) {
        npt_format_spike(ns, wall, pm, line, (int)sizeof line);
        LOG("[netpump] %s\n", line);
    }
    if (!NPTG.since || now < NPTG.since) { NPTG.since = now ? now : 1; return; }
    if (now < NPTG.since + NST_WIN_MS) return;
    npt_format(&NPTG.w, (uint32_t)(now - NPTG.since), line, (int)sizeof line);
    LOG("[netpump] %s\n", line);
    memset(&NPTG.w, 0, sizeof NPTG.w);
    NPTG.since = now;
}
static void npt_reset(void) { memset(&NPTG, 0, sizeof NPTG); }
