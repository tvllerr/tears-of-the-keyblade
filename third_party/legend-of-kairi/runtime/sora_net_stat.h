// sora_net_stat.h (s328 netcost): the glue of `set netstat 0|1` (default 0). The counters + the line are
// sora_net_stat_core.h (pure, host test runtime/test/netstat_test.c). Included by sora_net.h right before net_send_to
// (needs NET, NET_MAX_PEERS, LOG; net_slot_at is defined later in sora_net.h; sora_net_udp.h calls the hooks).
//   live: set netstat 1 = one "[netstat] ..." line every 5 s (what went out / came in per message type and per peer, bytes/s,
//         packets/s, the net pump's time per frame: avg / max us); set netstat 0 = no line, nothing counted.
// Where it counts (each hook = one `if (g_netstat)` branch, nothing else while the key is 0):
//   out  sora_net_udp.h nudp_frame_send (every UDP datagram: the frame's bytes; the type from nst_ctx, set just before by
//        nudp_send (inner type), the resend loop (inner type, resend row) and the ack (NST_ACK); anything else = NST_HS);
//        sora_net.h net_send_to / net_send_all in a Melty room (inner bytes = wire: Melty's own framing not known here).
//   in   sora_net_udp.h nudp_recv (every datagram read; every transport frame that opened, by its type),
//        sora_net.h net_recv_all (every inner packet taken, by its type).
//   time sora_net.h net_frame (the whole net pump of the frame) and net_tick's net_recv_all (QueryPerformanceCounter).
#pragma once
#include "sora_net_stat_core.h"

static int net_slot_at(uint32_t ip, uint16_t port);  // (sora_net.h: the used slot of exactly this address, -1 none)

#define NST_NP (NET_MAX_PEERS + 1)
_Static_assert(NST_NP <= NST_PEERS_MAX, "s328 review328b L4: the netstat peer table must hold every slot + the unknown row");
static int g_netstat;  // (s328 netcost) live "set netstat 0|1", default 0 (s328 netpump: 2 = + sora_net_pump.h's line)
static void npt_reset(void);  // (s328 netpump: sora_net_pump.h)
static struct {
    NstWin w;
    uint64_t since;                 // window start (GetTickCount64 ms; 0 = not started)
    int ctx_t, ctx_in, ctx_rs;      // the next frame's type / inner bytes / resend (nudp_frame_send takes + clears them)
    int64_t qpf;                    // QueryPerformanceFrequency
    int64_t recv_ticks;             // this frame's net_recv_all time
} NSTG;

static inline void nst_ctx(int t, int inner, int rs) { NSTG.ctx_t = t, NSTG.ctx_in = inner, NSTG.ctx_rs = rs; }
// one datagram went out (UDP path): the frame's bytes; type from nst_ctx
static void nst_frame_out(uint32_t ip, uint16_t port, int fn) {  // (fn < 0: the send failed, not counted)
    if (fn >= 0) nst_tx(&NSTG.w, NST_NP, NSTG.ctx_t ? NSTG.ctx_t : NST_HS, NSTG.ctx_rs, net_slot_at(ip, port), NSTG.ctx_in, fn);
    NSTG.ctx_t = 0, NSTG.ctx_in = 0, NSTG.ctx_rs = 0;
}
// one packet out in a Melty room (k = slot, -1 = to the whole room)
static void nst_melty_out(int k, const uint8_t *buf, int n) { nst_tx(&NSTG.w, NST_NP, n > 3 ? buf[3] : 0, 0, k, n, n); }
static void nst_dgram_in(int n) { nst_rd(&NSTG.w, n); }
static void nst_frame_in(int t, uint32_t ip, uint16_t port, int n) { nst_rxw(&NSTG.w, NST_NP, t, net_slot_at(ip, port), n); }
// a Melty room packet in: no frame around it (the datagram = the packet)
static void nst_melty_in(int t, int k, int n) { nst_rd(&NSTG.w, n), nst_rxw(&NSTG.w, NST_NP, t, k, n); }
static void nst_packet_in(int t, int n) { nst_rx(&NSTG.w, t, n); }

static inline int64_t nst_t0(void) {  // 0 = the key is off (the frame end does nothing)
    if (!g_netstat) return 0;
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    return t.QuadPart ? t.QuadPart : 1;
}
static inline void nst_recv_done(int64_t t0) {
    if (!t0 || !g_netstat) return;
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    NSTG.recv_ticks += t.QuadPart - t0;
}
static uint64_t nst_ns(int64_t ticks) {
    if (!NSTG.qpf) {
        LARGE_INTEGER f;
        QueryPerformanceFrequency(&f);
        NSTG.qpf = f.QuadPart > 0 ? f.QuadPart : 1;
    }
    return ticks > 0 ? (uint64_t)((double)ticks * 1e9 / (double)NSTG.qpf) : 0;
}
// the end of net_frame: this frame's pump time; every NST_WIN_MS one line, then a new window
static void nst_frame_end(int64_t t0, uint64_t now) {
    if (!t0 || !g_netstat) { NSTG.recv_ticks = 0; return; }
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    nst_pump(&NSTG.w, nst_ns(t.QuadPart - t0), nst_ns(NSTG.recv_ticks));
    NSTG.recv_ticks = 0;
    if (!NSTG.since || now < NSTG.since) { NSTG.since = now ? now : 1; return; }
    if (now < NSTG.since + NST_WIN_MS) return;
    static char line[4096];
    nst_format(&NSTG.w, NST_NP, (uint32_t)(now - NSTG.since), line, (int)sizeof line);
    LOG("[netstat] %s\n", line);
    memset(&NSTG.w, 0, sizeof NSTG.w);
    NSTG.since = now;
}
static bool nst_live_set(const char *key, int v) {
    if (strcmp(key, "netstat")) return false;
    int lv = v <= 0 ? 0 : v >= 2 ? 2 : 1;  // (s328 netpump: 2 = + the [netpump] sections line, sora_net_pump.h)
    if (g_netstat == lv) return true;
    bool was_on = g_netstat != 0;
    g_netstat = lv;
    npt_reset();  // (s328 netpump)
    if (was_on && lv) { LOG("[netstat] level %d%s\n", lv, lv == 2 ? ": + [netpump] (net_frame's sections every 5 s + spike lines)" : ""); return true; }
    memset(&NSTG.w, 0, sizeof NSTG.w);
    NSTG.since = 0, NSTG.ctx_t = NSTG.ctx_in = NSTG.ctx_rs = 0, NSTG.recv_ticks = 0;
    LOG("[netstat] %s%s\n", g_netstat ? "on: one line every 5 s (per message type: tx / rs = resent / rx; per peer; the net pump's time)" : "off",
        lv == 2 ? " + [netpump] (net_frame's sections every 5 s + spike lines)" : "");
    return true;
}
#include "sora_net_pump.h"  // (s328 netpump: `set netstat 2` = + net_frame's time per section; sora_net.h marks them)
