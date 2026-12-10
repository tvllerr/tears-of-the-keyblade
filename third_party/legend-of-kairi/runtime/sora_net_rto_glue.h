// sora_net_rto_glue.h (s328 netpump): the live key of sora_net_rto.h. Included by sora_net_udp.h after its tables (needs NRel,
// LOG). `set netrto 1` = each ack feeds its window's round trip (nrel_rtt_ack) and the resends wait rto (200..1500 ms) instead of
// the fixed 200 ms (default 1 since s328 netflip); `set netrto 0` = every window's rto cleared: exactly the old fixed 200 ms. With netrellog 1 one
// "[net] rto" line when a window's rto moves by 100 ms or more.
#pragma once

static bool g_net_rto = true;  // (s328 netpump) live "set netrto 0|1", default 1 since the s328 netflip lab (0 = the fixed 200 ms)

// sora_net_udp.h, an ack frame came (before nrel_tx_ack)
static void nrto_on_ack(NRel *r, uint32_t for_sess, uint16_t ack, uint64_t sack, uint64_t now, bool log) {
    if (!g_net_rto || !r) return;
    uint32_t was = r->rto.rto;
    int ms = nrel_rtt_ack(r, for_sess, ack, sack, now);
    if (log && ms >= 0 && (r->rto.rto > was + 99 || was > r->rto.rto + 99))
        LOG("[net] rto %u -> %u ms (sample %d ms, srtt %u, rttvar %u, %u samples)\n", was ? was : NREL_RESEND_MS, r->rto.rto, ms, r->rto.srtt, r->rto.rttvar, r->rto.n);
}
static bool nrto_live_set(const char *key, int v, NRel *rel, int n) {
    if (strcmp(key, "netrto")) return false;
    if (g_net_rto == (v != 0)) return true;
    g_net_rto = v != 0;
    for (int i = 0; i < n; i++) memset(&rel[i].rto, 0, sizeof rel[i].rto);  // (on or off: start from the fixed 200 ms)
    LOG("[net] resend timeout %s\n", g_net_rto ? "from the round trip (set netrto 1: srtt + 4 rttvar, 200..1500 ms)" : "fixed 200 ms (set netrto 0)");
    return true;
}
