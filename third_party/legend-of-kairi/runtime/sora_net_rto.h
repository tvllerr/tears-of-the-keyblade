// sora_net_rto.h (s328 netpump): the reliable layer's resend timeout from the measured round trip (RFC 6298's SRTT / RTTVAR in
// ms), live key `set netrto 0|1` (default 1 since s328 netflip; 0 = every resend after NREL_RESEND_MS, 200 ms, as before).
// Why: on the UDP path a reliable packet goes out in the sender's net tick; the receiver reads it in ITS next tick and acks it at
// the end of that tick (sora_net_udp.h nudp_pump); the sender reads the ack in its next tick. So the round trip is ~one frame of
// each copy + the wire: at 30 fps ~70 ms, but at 7-14 fps (party on, loads, a slow PC) 150-600 ms, past the fixed 200 ms, and
// the packet is resent although nothing was lost (s328 netcost: 64 of 592 sends resent on localhost, all in 7-19 fps windows).
// With the key on: every ack that frees a packet sent ONCE (Karn's rule: a resent one says nothing) gives one sample = now - its
// first send (the newest such packet of that ack); rto = srtt + 4 * rttvar, never below NRTO_MIN_MS (= today's 200 ms: a fast
// link resends exactly as soon as before) nor above NRTO_MAX_MS. Give-up (NREL_GIVEUP_MS, 10 s) is unchanged.
// Pure: the numbers only (sora_net_rel.h keeps one NRto per reliable window, nrel_rtt_ack feeds it; host test netrto_test.c).
#pragma once
#include <stdint.h>

#define NRTO_MIN_MS 200   // (= NREL_RESEND_MS: never resends sooner than before)
#define NRTO_MAX_MS 1500  // (a lost packet on a 7 fps link waits at most this long; give-up stays 10 s)
#define NRTO_SAMPLE_MAX 5000  // (a sample longer than this = a stall / load: not taken)

typedef struct { uint32_t srtt, rttvar, rto, n; } NRto;  // rto 0 = no sample yet / key off: the caller's default

// one round-trip sample (ms)
static inline void nrto_sample(NRto *t, uint32_t r) {
    if (r > NRTO_SAMPLE_MAX) return;
    if (!t->n) t->srtt = r, t->rttvar = r / 2;
    else {
        uint32_t d = t->srtt > r ? t->srtt - r : r - t->srtt;
        t->rttvar = (3 * t->rttvar + d + 2) / 4;   // beta 1/4 (rounded)
        t->srtt = (7 * t->srtt + r + 4) / 8;       // alpha 1/8 (rounded)
    }
    t->n++;
    uint32_t rto = t->srtt + 4 * t->rttvar;
    t->rto = rto < NRTO_MIN_MS ? NRTO_MIN_MS : rto > NRTO_MAX_MS ? NRTO_MAX_MS : rto;
}
// the resend timeout to use (dflt while there is no sample)
static inline uint32_t nrto_ms(const NRto *t, uint32_t dflt) { return t->rto ? t->rto : dflt; }
