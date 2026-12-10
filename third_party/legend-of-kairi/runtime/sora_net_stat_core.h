// sora_net_stat_core.h (s328 netcost): the pure half of `set netstat 1` (sora_net_stat.h is the glue). Counters for what
// Legend of Kairi co-op sends and takes, per message type and per peer, and the time the net pump takes per frame; one
// summary line per window (5 s in the game). No NET, no game, no clock: the host test (runtime/test/netstat_test.c) drives it.
//
// What is counted (the glue decides WHERE; see sora_net_stat.h):
//  - out, per inner packet type (NET_HELLO .. NET_ELIFE, sora_net_proto.h): pk = datagrams of that type sent, by = the inner
//    packet's bytes, wire = the UDP payload (the frame: our frame head + AEAD tag around the inner packet). A reliable resend
//    is counted on its own row (rs[]), never in tx[]. Reliable acks = NST_ACK, handshake / cookie frames = NST_HS.
//  - in, per type: rx[] = the inner packets net_recv_all took (pk, by), plus the wire bytes of the frames that carried them
//    (rxw[]: every transport frame that opened, resent copies included). Datagrams that never opened (handshakes, cookies,
//    junk, refused) = the read total minus the typed ones: shown as "other".
//  - per peer (slot 0..NET_MAX_PEERS-1, NST_PEERS-1 = an address with no slot): wire out / in (pk, bytes).
//  - the IP + UDP heads are not in `wire`: the line adds NST_IPUDP (28) per datagram where it says "+ip".
//    (Ethernet / Wi-Fi framing and Tailscale's WireGuard head are on top of that: not counted.)
#pragma once
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define NST_TYPES 32       // inner types 1..25 today; 0 = not known
#define NST_BUNDLE 28      // (neon s328-2) bundled unreliable UDP frame (NUF_B / NUF_W)
#define NST_ACK 29         // reliable acks (frame A)
#define NST_HS 30          // handshake / cookie / anything sent outside nudp_send (frames H, Y, C)
#define NST_PEERS_MAX 8    // (the glue uses NET_MAX_PEERS + 1)
#define NST_IPUDP 28       // IPv4 20 + UDP 8 bytes per datagram
#define NST_WIN_MS 5000

typedef struct { uint32_t pk; uint64_t by, wire; } NstCnt;
typedef struct {
    NstCnt tx[NST_TYPES], rs[NST_TYPES], rx[NST_TYPES], rxw[NST_TYPES];
    NstCnt ptx[NST_PEERS_MAX], prx[NST_PEERS_MAX];
    uint32_t rd_pk; uint64_t rd_by;     // every datagram read off the socket (opened or not)
    uint32_t frames; uint64_t pump_ns; uint32_t pump_max_ns;  // net pump time per frame (sum / max)
    uint64_t recv_ns;                   // of which in net_recv_all
} NstWin;

static int nst_ti(int t) { return t >= 0 && t < NST_TYPES ? t : 0; }
static int nst_pi(int k, int npeers) { return k >= 0 && k < npeers - 1 ? k : npeers - 1; }

static const char *nst_name(int t) {
    static const char *n[NST_TYPES] = {"?", "HELLO", "SNAP", "BYE", "EDMG", "ESYNC", "FIRE", "AREA", "REACT", "KILLS", "WARP",
                                       "DUEL", "GEAR", "LOOT", "WORLD", "SHOTS", "RUNES", "OBJS", "OBJEV", "STORY", "RTIME", "ESHP",
                                       "T22", "T23", "ELIFE", "ESYNCC", "T26", "T27", "BUNDLE", "ACK", "HS", "T31"};
    return n[nst_ti(t)];
}

// one datagram out: type t (NST_ACK / NST_HS / an inner type), resend?, peer index k (-1 = no slot), inner bytes, frame bytes
static void nst_tx(NstWin *w, int npeers, int t, int resend, int k, int inner, int wire) {
    NstCnt *c = resend ? &w->rs[nst_ti(t)] : &w->tx[nst_ti(t)];
    c->pk++, c->by += (uint64_t)(inner > 0 ? inner : 0), c->wire += (uint64_t)(wire > 0 ? wire : 0);
    NstCnt *p = &w->ptx[nst_pi(k, npeers)];
    p->pk++, p->by += (uint64_t)(inner > 0 ? inner : 0), p->wire += (uint64_t)(wire > 0 ? wire : 0);
}
// one datagram read off the socket (any kind)
static void nst_rd(NstWin *w, int wire) { w->rd_pk++, w->rd_by += (uint64_t)(wire > 0 ? wire : 0); }
// one transport frame opened: type t (NST_ACK or the inner type), from peer k, frame bytes
static void nst_rxw(NstWin *w, int npeers, int t, int k, int wire) {
    NstCnt *c = &w->rxw[nst_ti(t)];
    c->pk++, c->wire += (uint64_t)(wire > 0 ? wire : 0);
    NstCnt *p = &w->prx[nst_pi(k, npeers)];
    p->pk++, p->wire += (uint64_t)(wire > 0 ? wire : 0);
}
// one inner packet taken by net_recv_all: type t, inner bytes
static void nst_rx(NstWin *w, int t, int inner) {
    NstCnt *c = &w->rx[nst_ti(t)];
    c->pk++, c->by += (uint64_t)(inner > 0 ? inner : 0);
}
static void nst_pump(NstWin *w, uint64_t ns, uint64_t recv_ns) {
    w->frames++, w->pump_ns += ns, w->recv_ns += recv_ns;
    if (ns > w->pump_max_ns) w->pump_max_ns = ns > 0xFFFFFFFFu ? 0xFFFFFFFFu : (uint32_t)ns;
}

static uint64_t nst_sum_wire(const NstCnt *c, int n, uint32_t *pk) {
    uint64_t b = 0;
    uint32_t p = 0;
    for (int i = 0; i < n; i++) b += c[i].wire, p += c[i].pk;
    if (pk) *pk = p;
    return b;
}

// the window as ONE line into o (no "[netstat]" prefix, no newline): ms = the window's length. Rates are per second.
//   win 5.0 s | out 41.2 pk/s 9.31 kB/s (+ip 10.46) | in 40.8 pk/s 9.20 kB/s (+ip 10.34) other 0.0 pk/s | pump 300 fr avg 52 us
//   max 410 us recv avg 20 us | tx SNAP 20.0/s 4.12 kB/s 178 B, ... | rs EDMG 0.4/s 0.05 kB/s | rx SNAP 20.0/s 4.10 kB/s 176 B, ...
//   | peer1 out 40.0/s 9.1 kB/s in 40.0/s 9.0 kB/s, ...
// (kB = 1000 bytes; a type's "B" = its mean inner packet size; "+ip" = with the 28-byte IP + UDP heads)
static int nst_format(const NstWin *w, int npeers, uint32_t ms, char *o, int cap) {
    if (!o || cap < 2) return 0;
    double s = ms ? ms / 1000.0 : 1.0;
    int n = 0;
#define NST_P(...) do { if (n < cap) { int _r = snprintf(o + n, (size_t)(cap - n), __VA_ARGS__); if (_r > 0) n += _r; } } while (0)
    uint32_t tpk, rspk, rxpk;
    uint64_t tb = nst_sum_wire(w->tx, NST_TYPES, &tpk) + nst_sum_wire(w->rs, NST_TYPES, &rspk);
    uint64_t rb = nst_sum_wire(w->rxw, NST_TYPES, &rxpk);
    uint32_t outpk = tpk + rspk;
    uint32_t oth = w->rd_pk > rxpk ? w->rd_pk - rxpk : 0;
    uint64_t othb = w->rd_by > rb ? w->rd_by - rb : 0;
    NST_P("win %.1f s | out %.1f pk/s %.2f kB/s (+ip %.2f) | in %.1f pk/s %.2f kB/s (+ip %.2f) other %.1f pk/s %.2f kB/s", s,
          outpk / s, tb / s / 1000.0, (tb + (uint64_t)outpk * NST_IPUDP) / s / 1000.0,
          w->rd_pk / s, w->rd_by / s / 1000.0, (w->rd_by + (uint64_t)w->rd_pk * NST_IPUDP) / s / 1000.0, oth / s, othb / s / 1000.0);
    NST_P(" | pump %u fr avg %.0f us max %.0f us recv avg %.0f us", w->frames, w->frames ? w->pump_ns / 1000.0 / w->frames : 0.0,
          w->pump_max_ns / 1000.0, w->frames ? w->recv_ns / 1000.0 / w->frames : 0.0);
    const NstCnt *rows[3] = {w->tx, w->rs, w->rx};
    const char *lab[3] = {"tx", "rs", "rx"};
    for (int r = 0; r < 3; r++) {
        int first = 1;
        for (int t = 0; t < NST_TYPES; t++) {
            const NstCnt *c = &rows[r][t];
            if (!c->pk) continue;
            uint64_t b = r == 2 ? w->rxw[t].wire : c->wire;  // (rx: the wire bytes of the frames that carried that type)
            uint32_t bp = r == 2 ? w->rxw[t].pk : c->pk;
            NST_P("%s%s%s%s %.1f/s %.2f kB/s %llu B", first ? " | " : ", ", first ? lab[r] : "", first ? " " : "", nst_name(t), c->pk / s,
                  b / s / 1000.0, (unsigned long long)(c->pk ? c->by / c->pk : 0));
            if (r == 2 && bp != c->pk) NST_P(" (frames %.1f/s)", bp / s);
            first = 0;
        }
        if (r == 2 && w->rxw[NST_ACK].pk) NST_P("%s ACK %.1f/s %.2f kB/s", first ? " | rx" : ",", w->rxw[NST_ACK].pk / s, w->rxw[NST_ACK].wire / s / 1000.0);
    }
    int first = 1;
    for (int k = 0; k < npeers && k < NST_PEERS_MAX; k++) {
        const NstCnt *a = &w->ptx[k], *b = &w->prx[k];
        if (!a->pk && !b->pk) continue;
        if (k == npeers - 1) NST_P("%sno-slot out %.1f/s %.2f kB/s in %.1f/s %.2f kB/s", first ? " | " : ", ", a->pk / s, a->wire / s / 1000.0, b->pk / s, b->wire / s / 1000.0);
        else NST_P("%speer%d out %.1f/s %.2f kB/s in %.1f/s %.2f kB/s", first ? " | " : ", ", k + 1, a->pk / s, a->wire / s / 1000.0, b->pk / s, b->wire / s / 1000.0);
        first = 0;
    }
#undef NST_P
    if (n >= cap) n = cap - 1;
    return n;
}
