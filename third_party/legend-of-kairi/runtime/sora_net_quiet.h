// sora_net_quiet.h (s328 netquiet + esynctier, Neon's research recon/s328/NEON_S328_1.md sections 3 Rank #1 / #3, 4 items 1-5, 7):
// two live keys that make the room quieter, both default 0 = exactly today's traffic (same calls, same bytes), and WIRE-COMPATIBLE
// either way (no NET_VER / NET_UDP_VERSION change: an old or key-0 copy plays with a key-1 copy in both directions).
//   netquiet 0|1   stop periodic resends of unchanged state on a path with reliable delivery (net_rel_path(): a Melty room, or a
//                  UDP room with netrel): NST_MEMBER (sora_net_udp.h), NOE_TOLD (sora_net_objs.h), AREA / GEAR refresh (sora_net_area.h,
//                  sora_net_gear.h), ESHP (sora_net_hpscale.h); plus RUNES (sora_net_shots.h, any path): a standing Cryonis pillar is
//                  sent at the slow rate. Each keeps a safety refresh where an old receiver's timer needs one (numbers below).
//   esynctier 0|1|2  per owned enemy a send interval from the distance to the nearest friend and stillness (sora_net_esync.h
//                  es_tier_*); the receiver side widens its "owner gone" timers for an enemy whose owner sends slowly; on Melty no
//                  ESYNC / OBJS goes out while nobody else is in the room (SHOTS / RUNES already skip then: net_shots_anyone).
//                  1 = slow heartbeat ES_TIER_SLOW1_MS (400 ms); 2 = ES_TIER_SLOW2_MS (1000 ms, the brief's number; never the
//                  default). (fix328e, review328e M1) Both only while EVERY copy in the room advertises NF_CAP_ESTIER (esynctier
//                  >= 1 there): with an old / key-0 copy in the room no enemy goes slower than ES_TIER_MID_MS (200 ms), as that
//                  copy takes a still enemy over after 1 s of quiet (400 ms heartbeats at 7-14 fps + one lost = past 1 s).
// Included by sora_net_udp.h / sora_net_udp_off.h (so rel_test and every sora_net.h user get the keys); pure, no NET.
#pragma once
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#define NETQUIET_H 1

static int g_netquiet = 1;   // live "set netquiet 0|1" (s328: default 1 since the s328 netflip lab; 0 = the old traffic)
static int g_esynctier = 1;  // live "set esynctier 0|1|2" (s328: default 1 since the s328 netflip lab, safe with any copy; 2 needs every copy on >= 1: never the default; 0 = every enemy 20 Hz)

// AREA / GEAR on a reliable path: on a change, on a join, and this often. NOT the brief's 30 s: the receiver forgets a peer's area /
// gear after NET_AREA_FORGET / NET_GEAR_FORGET (5) of ITS OWN periods, 5 x 2 s = 10 s on a UDP room for an old / key-0 copy; at 10 s
// (Melty's period, Neon's item 3) his area would flicker to "not known" (= shown on the wrong map). 8 s leaves 2 s for resends.
// (fix328e, review328e M2) with netrto 1 one resend waits up to NRTO_MAX_MS (1.5 s): the period is also kept under the forget time
// less two resends at the room's longest current rto (g_nq_rto_ms, set by sora_net_udp.h nudp_pump) less NQ_LATE_MS: 8 s at the
// 200 ms floor, 6 s at 1.5 s.
#define NQ_REFRESH_MS 8000
#define NQ_FORGET_N 5        // (= NET_AREA_FORGET = NET_GEAR_FORGET: a receiver forgets after 5 of ITS periods; netgear_test checks)
#define NQ_LATE_MS 1000      // GUESS: the send tick + the one-way trip + his frame (7 fps: ~150 + 50 + 150 ms) + room to spare
#define NQ_RTO_DFLT 200      // (= NREL_RESEND_MS: no rto learnt yet / netrto 0)
static uint32_t g_nq_rto_ms;  // (fix328e M2) the longest resend timeout of the room's reliable windows now; 0 = not known (NQ_RTO_DFLT)
// NST_MEMBER (UDP room): on a join; then NQ_MEMBER_EARLY more at the old 3 s spacing (one that reaches him before he has a slot for
// us is dropped as "from nobody we know", sora_net.h: the reliable layer has acked it already); then every NQ_SAFE_MS.
#define NQ_MEMBER_EARLY 4
#define NQ_SAFE_MS 30000
// (s328 nqfix M1) NOE_TOLD: a new friend's pass starts once his slot here is this old (the same no-slot-yet race as MEMBER; GUESS:
// his slot of us follows ours within a HELLO round or two); a safety pass NQ_SAFE_MS after each pass ends
#define NQ_TOLD_SETTLE_MS 3000
// ESHP: the hello (our pct, no records) this often: an old receiver counts a friend not heard for HPS_PEER_MS (5 s) as pct 0
// (= no scaling for the enemies it decides then). Records: on a change / a new owner / a join, all of them every NQ_SAFE_MS.
#define NQ_HPS_HELLO_MS 3000
// RUNES: a Cryonis pillar "moved" = more / fewer pillars, or one moved this far / turned this much since the last packet
#define NQ_ICE_M 0.01f
#define NQ_ICE_Q 0.002f

// the refresh period of AREA / GEAR: today's (key 0, or no reliable path) or NQ_REFRESH_MS when that is longer
static inline uint64_t nq_refresh_ms(uint64_t today_ms, bool rel) {
    if (!(g_netquiet && rel && today_ms < NQ_REFRESH_MS)) return today_ms;
    uint64_t rto = g_nq_rto_ms ? g_nq_rto_ms : NQ_RTO_DFLT, forget = NQ_FORGET_N * today_ms, r = NQ_REFRESH_MS;  // (fix328e M2)
    uint64_t lim = forget > 2 * rto + NQ_LATE_MS ? forget - 2 * rto - NQ_LATE_MS : 0;
    if (r > lim) r = lim;
    return r > today_ms ? r : today_ms;
}
// (s328 nqfix L3) the same after a join, with *early resends at today's period first (set to NQ_MEMBER_EARLY on a join: the join
// send can meet the no-slot-yet race of NST_MEMBER; one that is lost then waited 8 s). Key 0 / no reliable path: today_ms as before
static inline uint64_t nq_refresh_early_ms(uint64_t today_ms, bool rel, uint8_t *early) {
    if (g_netquiet && rel && *early) { (*early)--; return today_ms; }
    return nq_refresh_ms(today_ms, rel);
}

// NST_MEMBER to one slot due now? joined = the slot is new since the last one (its joined_ms changed); *early = the early resends
// left; last = when it went last. today_ms = NUDP_MEMBER_MS. Key 0 / no reliable path: today's rule (a join, or every today_ms).
static inline bool nq_member_due(bool joined, uint8_t *early, uint64_t last, uint64_t now, uint64_t today_ms, bool rel) {
    if (!g_netquiet || !rel) return joined || now >= last + today_ms;
    if (joined) { *early = NQ_MEMBER_EARLY; return true; }
    if (*early && now >= last + today_ms) { (*early)--; return true; }
    return now >= last + NQ_SAFE_MS;
}

// RUNES: did his Cryonis pillars change since the packet sent last (b)?
static inline bool nq_ice_changed(uint8_t na, const float (*pa)[7], uint8_t nb, const float (*pb)[7]) {
    if (na != nb) return true;
    for (int i = 0; i < na; i++) {
        float dx = pa[i][0] - pb[i][0], dy = pa[i][1] - pb[i][1], dz = pa[i][2] - pb[i][2];
        if (!(dx * dx + dy * dy + dz * dz <= NQ_ICE_M * NQ_ICE_M)) return true;
        for (int k = 3; k < 7; k++) if (!(pa[i][k] - pb[i][k] <= NQ_ICE_Q && pb[i][k] - pa[i][k] <= NQ_ICE_Q)) return true;
    }
    return false;
}

// live keys: true = ours (one line when a value changes: a live rewrite re-applies every line)
static bool nq_live_set(const char *key, int v) {
    if (!strcmp(key, "netquiet")) {
        int n = v != 0;
        if (g_netquiet == n) return true;
        g_netquiet = n;
        LOG("[net] netquiet %s\n", n ? "on: member / area / gear / broken-list / hpscale messages on a change or a join (+ a slow safety refresh) "
                                       "where delivery is reliable; a standing Cryonis pillar at the slow rate"
                                     : "off: every periodic resend as before");
        return true;
    }
    if (!strcmp(key, "esynctier")) {
        int n = v < 0 ? 0 : v > 2 ? 2 : v;
        if (g_esynctier == n) return true;
        g_esynctier = n;
        LOG("[esync] esynctier %d%s\n", n, n == 2 ? ": far / still enemies 1 s apart (every copy must run esynctier 1 or 2)"
                                          : n == 1 ? ": far / still enemies 400 ms apart (safe with any copy), 35-80 m moving 200 ms, near / fighting 20 Hz"
                                                   : ": every owned enemy 20 Hz as before");
        return true;
    }
    return false;
}
