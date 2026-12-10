// sora_net_pump_core.h (s328 netpump): the pure half of `set netstat 2` (sora_net_pump.h is the glue). Where the net pump
// (sora_net.h net_frame) spends its time: one timer per SECTION of net_frame / net_tick (the glue marks the end of each),
// summed per 5 s window (avg / max per section + the whole pump's wall time and the share of it the game thread really ran on a
// CPU), and a SPIKE line for any single frame whose pump took NPT_SPIKE_US or more: the sections of that frame, biggest first.
// No NET, no game, no clock: the host test (runtime/test/netpump_test.c) drives it.
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

// the sections in the order net_frame runs them (each = the time since the previous mark)
enum {
    NPT_INIT,     // net_init_from_env + the esynclog diag + the parked check
    NPT_MELTY,    // net_melty_pump (a Melty room only)
    NPT_NOPAUSE,  // np_frame (the world behind our menu)
    NPT_AREA,     // net_tick: net_area_tick + net_gear_tick + net_shots_tick (our sends that go before the receive)
    NPT_RECV,     // net_recv_all (every packet in: SNAP -> peer, events, objs / loot / esync ... receivers)
    NPT_PEERS,    // the peer loop (timeouts), learned targets, HELLOs + dns
    NPT_SNAP,     // net_send_snap (our SNAP built + sent)
    NPT_FX,       // net_fire_pump + net_edmg_pump + net_react_pump
    NPT_KILLS,    // net_kills_tick
    NPT_LOOT,     // net_loot_tick
    NPT_WORLD,    // net_world_tick
    NPT_ESYNC,    // esa_tick + esp_tick + net_esync_tick (enemy sync: owner sends, puppets applied)
    NPT_HPSCALE,  // net_hpscale_tick
    NPT_REJOIN,   // net_rejoin_tick
    NPT_UDP,      // nudp_pump (resends, acks, handshakes, the room)
    NPT_NRN,      // nrn_tick
    NPT_NOAUTO,   // net_noauto_frame
    NPT_OBJS,     // net_objs_frame (bump + map objects): what its sub-sections below leave
    NPT_OBJ_BRK,  //   no_breaks_scan (breakables / trees near, every NO_SCAN_MS)
    NPT_OBJ_ACT,  //   no_actors_scan (the walk of all actors, every NO_ACT_MS)
    NPT_OBJ_MOVE, //   follows / puts / magslam / sink / movers / horse
    NPT_OBJ_SEND, //   no_send_tick (every NO_SAMPLE_MS)
    NPT_CLOCK,    // net_flip_frame + net_clock_frame (room story + clock)
    NPT_N
};
#define NPT_SPIKE_US 4000      // a frame's pump this long or longer = one spike line (a 30 fps frame is 33 ms)
#define NPT_SPIKE_LINES 6      // spike lines per window at most (the rest only counted)

static const char *npt_name(int s) {
    static const char *n[NPT_N] = {"init", "melty", "nopause", "area", "recv", "peers", "snap", "fx", "kills", "loot", "world",
                                   "esync", "hpscale", "rejoin", "udp", "nrn", "noauto", "objs", "o.brk", "o.act", "o.move", "o.send", "clock"};
    return s >= 0 && s < NPT_N ? n[s] : "?";
}

typedef struct {
    uint32_t frames;
    uint64_t sum[NPT_N]; uint32_t max[NPT_N];   // ns per section
    uint64_t wall; uint32_t wall_max;           // ns, the whole pump (first mark to the last)
    uint64_t cpu_wall; uint64_t cpu;             // the frames whose CPU share is known: their wall (ns) + CPU (ns-equivalent)
    uint32_t spikes, spike_lines;               // frames >= NPT_SPIKE_US; spike lines written this window
    uint32_t spike_lowcpu;                       // spikes the thread ran under half of on a CPU (pre-empted / waiting)
} NptWin;

static inline uint32_t npt_u32(uint64_t v) { return v > 0xFFFFFFFFu ? 0xFFFFFFFFu : (uint32_t)v; }

// one frame: ns[] per section, wall = the whole pump (ns), cpu_pm = the thread's CPU share of it in permille (-1 = not known).
// -> 1 when this frame is a spike (>= spike_us) and a spike line may be written now (the window has room), else 0.
static int npt_frame(NptWin *w, const uint64_t ns[NPT_N], uint64_t wall, int cpu_pm, uint32_t spike_us) {
    w->frames++;
    for (int s = 0; s < NPT_N; s++) {
        w->sum[s] += ns[s];
        if (ns[s] > w->max[s]) w->max[s] = npt_u32(ns[s]);
    }
    w->wall += wall;
    if (wall > w->wall_max) w->wall_max = npt_u32(wall);
    if (cpu_pm >= 0) w->cpu_wall += wall, w->cpu += wall * (uint64_t)(cpu_pm > 1000 ? 1000 : cpu_pm) / 1000;
    if (wall < (uint64_t)spike_us * 1000) return 0;
    w->spikes++;
    if (cpu_pm >= 0 && cpu_pm < 500) w->spike_lowcpu++;
    if (w->spike_lines >= NPT_SPIKE_LINES) return 0;
    w->spike_lines++;
    return 1;
}

#define NPT_P(...) do { if (n < cap) { int _r = snprintf(o + n, (size_t)(cap - n), __VA_ARGS__); if (_r > 0) n += _r; } } while (0)
// the window as ONE line (no "[netpump]" prefix, no newline): ms = the window's length
//   win 5.0 s | 150 fr, pump avg 140 us max 1100 us, cpu 97 % | spikes 0 (low cpu 0) | us avg/max: recv 14/40, snap 30/90, ...
// (sections that took no time in the window are left out; a section's avg is over all frames of the window)
static int npt_format(const NptWin *w, uint32_t ms, char *o, int cap) {
    if (!o || cap < 2) return 0;
    int n = 0;
    double f = w->frames ? (double)w->frames : 1.0;
    NPT_P("win %.1f s | %u fr, pump avg %.0f us max %.0f us", ms / 1000.0, w->frames, w->wall / 1000.0 / f, w->wall_max / 1000.0);
    if (w->cpu_wall) NPT_P(", cpu %.0f %%", 100.0 * (double)w->cpu / (double)w->cpu_wall);
    else NPT_P(", cpu ?");
    NPT_P(" | spikes %u (low cpu %u) | us avg/max:", w->spikes, w->spike_lowcpu);
    int any = 0;
    for (int s = 0; s < NPT_N; s++) {
        if (!w->sum[s] && !w->max[s]) continue;
        NPT_P("%s %s %.0f/%.0f", any ? "," : "", npt_name(s), w->sum[s] / 1000.0 / f, w->max[s] / 1000.0);
        any = 1;
    }
    if (!any) NPT_P(" -");
    if (n >= cap) n = cap - 1;
    return n;
}
// one spike frame as ONE line: its wall time, CPU share, then every section of 50 us or more, biggest first (at most 6)
//   spike 18120 us (cpu 12 %): recv 17600, snap 300, esync 120
static int npt_format_spike(const uint64_t ns[NPT_N], uint64_t wall, int cpu_pm, char *o, int cap) {
    if (!o || cap < 2) return 0;
    int n = 0;
    NPT_P("spike %.0f us", wall / 1000.0);
    if (cpu_pm >= 0) NPT_P(" (cpu %d %%)", (cpu_pm + 5) / 10);
    else NPT_P(" (cpu ?)");
    NPT_P(":");
    bool used[NPT_N];
    memset(used, 0, sizeof used);
    int shown = 0;
    for (int k = 0; k < 6; k++) {
        int best = -1;
        for (int s = 0; s < NPT_N; s++)
            if (!used[s] && ns[s] >= 50000 && (best < 0 || ns[s] > ns[best])) best = s;
        if (best < 0) break;
        used[best] = true;
        NPT_P("%s %s %.0f", shown ? "," : "", npt_name(best), ns[best] / 1000.0);
        shown++;
    }
    if (!shown) NPT_P(" (no section over 50 us: the time went between the marks)");
    if (n >= cap) n = cap - 1;
    return n;
}
#undef NPT_P

// the CPU share in permille from the thread's CPU cycles and the wall-clock cycles of the same span (-1 = not known)
static inline int npt_cpu_pm(uint64_t thread_cycles, uint64_t wall_cycles) {
    if (!wall_cycles) return -1;
    uint64_t pm = thread_cycles * 1000 / wall_cycles;
    return pm > 1000 ? 1000 : (int)pm;
}
