// s327 rejoin (user s327: "Co-op rejoin": a friend who drops or crashes rejoins the same room and gets the room's state back).
// NEW + GUESS: Legend of Kairi had no catch-up for the LIFE of enemies that are hurt but alive (recon/s327/S327_HELPER_REJOIN.md).
// What LoK already gives a (re)joining copy, unchanged and not touched here: the kill list (sora_net_kills.h: asked on a join and
// after a save load), the room clock (sora_clock.h: a guest adopts the room's hour), the loot list, the world flags, the enemy
// sync samples (20 Hz, so a puppet comes back by itself), hpscale's records (re-sent every second). What was missing: an enemy
// that a friend hurt while we were away comes back at FULL life here (the game reloads it), and the hits we missed are gone
// (NET_EDMG carries deltas; ours never came while we were away / our pending map was reset by our save load).
//
// The pure half (no game, no NET, no clock: time is passed in); host-tested by runtime/test/rejoin_test.c. The glue is
// sora_net_rejoin.h (LoK + Tears: the same file, Tears through LoK's sora_net.h).
//
// The rule:
//   ASK   a copy asks each peer for a snapshot (a new packet type NET_ELIFE = 24, op ASK, with a nonce) right when its own
//         enemy state starts over: after its save load (the same moment LoK's exe pending map + kill list are reset,
//         sora_net_kills.h net_kills_on_load), and for a peer (player id) not asked yet since that load (a join, a rejoin
//         at the title before the load, a late joiner). A blip (the same player id back in a new slot) is not asked again:
//         its pending hits are still here, and the snapshot would count them twice. (s336 rjblip: `set rejoinblip 1` asks
//         him again all the same once his slot was freed; default 0, sora_net_rejoin.h net_rejoin_slot_free.)
//   ROWS  the answer (op ROWS, the ask's nonce, one packet, at most RJ_ANSWER_MAX rows): the answerer's loaded enemies with a
//         map id that are hurt but alive (0 < life < max) and that it OWNS (esync on: the owner's word; esync off / nobody owns
//         it: its own view). Row = {hid, life, max}. The answer is the state at the moment the ask arrived.
//   APPLY the asker keeps each row for RJ_ROW_TTL_MS and applies it ONCE to that enemy when it is loaded here as a DELTA:
//         life here -= (max - life)  (the damage the answerer had seen; clamped at 1: a kill comes through the kill list /
//         NET_EDMG, never from here). A delta, not "life := theirs", because hits after the snapshot still reach us as NET_EDMG
//         deltas (or wait in the pending map until the enemy loads here) and the two add up in either order.
//         Only to an enemy that came in here AFTER our ask (first seen after it: a save load / rejoin reloads every enemy) or
//         that is untouched here (life >= its max here). One we already had and hurt here = its hits reached the room: kept.
//         When the answer's max is above ours (hpscale's extra not added here yet), wait for it up to RJ_MAX_WAIT_MS (GUESS).
//   Old peer (no NET_ELIFE): net_unpack_ex refuses type 24 (counted in NET.st.bad, nothing else). Key off: nothing is asked,
//         answered or written; a received ask / rows is counted and dropped.
#pragma once
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include "sora_net_proto.h"

#define RJ_ROWS_MAX 64         // rows kept (from every answer of this ask round together)
#define RJ_ANSWER_MAX 32       // rows in one answer (one packet: 7 + 4 + 32 x 12 = 395 B)
#define RJ_SEEN_MAX 128        // loaded enemies remembered (first seen) here
#define RJ_ROW_TTL_MS 180000   // GUESS: a row not applied by then is dropped (the enemy may have reloaded at full on its owner)
#define RJ_MAX_WAIT_MS 5000    // GUESS: how long a row waits for our max to reach the answer's (hpscale's extra)
#define RJ_SEEN_FORGET_MS 60000  // a remembered enemy not listed this long is forgotten (it comes back as new)
#define RJ_SCAN_MS 250         // the loaded enemies are looked at this often (in the world)
#define RJ_REASK_MS 3000       // GUESS: an ask with no answer is sent again this often ...
#define RJ_ASK_TRIES 4         // ... this many times in all (an old peer never answers: then given up, logged)
#define RJ_LIFE_MAX 1000000    // (a sane cap: no BotW / TotK enemy has more)
#define RJ_ENT 12              // wire row: u32 hid, i32 life, i32 max

enum { RJO_ASK = 1, RJO_ROWS = 2 };
typedef struct { uint32_t hid; int32_t life, max; } RjWire;

// ---- the wire: NET_ELIFE (sora_net_proto.h: type 24, size check in net_unpack_ex): hdr + u8 op + u16 nonce + u8 n + n x 12 B
static inline int rj_pack(uint8_t player, uint16_t seq, int op, uint16_t nonce, const RjWire *w, int n, uint8_t *out, int cap) {
    if ((op != RJO_ASK && op != RJO_ROWS) || n < 0 || n > RJ_ANSWER_MAX || (op == RJO_ASK && n) || (n && !w) || !out) return -1;
    int len = NET_HDR + 4 + n * RJ_ENT;
    if (cap < len) return -1;
    net_hdr(out, NET_ELIFE, player, seq);
    uint8_t *p = out + NET_HDR;
    p[0] = (uint8_t)op, net_w16(p + 1, nonce), p[3] = (uint8_t)n;
    p += 4;
    for (int i = 0; i < n; i++, p += RJ_ENT) net_w32(p, w[i].hid), net_w32(p + 4, (uint32_t)w[i].life), net_w32(p + 8, (uint32_t)w[i].max);
    return len;
}
// -> false = not a good NET_ELIFE. *n = the rows that survived (hid 0, life <= 0, max <= life, max > RJ_LIFE_MAX dropped alone)
static inline bool rj_unpack(const uint8_t *in, int len, uint8_t *player, int *op, uint16_t *nonce, RjWire w[RJ_ANSWER_MAX], int *n) {
    if (n) *n = 0;
    if (!in || len < NET_HDR + 4 || in[0] != NET_MAGIC0 || in[1] != NET_MAGIC1 || in[2] != NET_VERSION || in[3] != NET_ELIFE) return false;
    const uint8_t *p = in + NET_HDR;
    int o = p[0], m = p[3];
    if ((o != RJO_ASK && o != RJO_ROWS) || m > RJ_ANSWER_MAX || (o == RJO_ASK && m) || len != NET_HDR + 4 + m * RJ_ENT) return false;
    if (player) *player = in[4];
    if (op) *op = o;
    if (nonce) *nonce = net_r16(p + 1);
    p += 4;
    int k = 0;
    for (int i = 0; i < m; i++, p += RJ_ENT) {
        RjWire e = {net_r32(p), (int32_t)net_r32(p + 4), (int32_t)net_r32(p + 8)};
        if (!e.hid || e.life <= 0 || e.max <= e.life || e.max > RJ_LIFE_MAX) continue;
        if (w) w[k] = e;
        k++;
    }
    if (n) *n = k;
    return true;
}

// ---- the asker's table
typedef struct {
    bool used, done;
    uint32_t hid;
    int32_t life, max;   // the answerer's
    uint8_t from;        // the answerer's player id
    bool from_owner;     // he owned it here when the row came (esync)
    uint64_t at, ask_at, wait_from;  // row came / our ask to him went / first wait for our max
} RjRow;
typedef struct { bool used; uint64_t actor; uint32_t hid; uint64_t first, last; } RjSeen;
typedef struct {
    RjRow r[RJ_ROWS_MAX];
    RjSeen s[RJ_SEEN_MAX];
    struct { uint32_t asks, ask_tx, ask_rx, ans_tx, ans_rows_tx, ans_rx, rows_rx, rows_new, rows_dup, rows_late, rows_full, applied, skipped_hurt,
             waited, expired, clamped, write_fail, bad, off; } st;
} RjTab;

static inline void rj_clear(RjTab *t) { memset(t->r, 0, sizeof t->r), memset(t->s, 0, sizeof t->s); }
static inline RjRow *rj_find(RjTab *t, uint32_t hid) {
    for (int i = 0; i < RJ_ROWS_MAX; i++) if (t->r[i].used && t->r[i].hid == hid) return &t->r[i];
    return NULL;
}
// a row of an answer to our ask (ask_at = when that ask went). -> 0 dropped (full / one already applied), 1 kept as it was (the first
// answer wins, unless this one is from the enemy's owner and the kept one was not), 2 new / replaced
static inline int rj_on_row(RjTab *t, uint8_t from, bool from_owner, const RjWire *w, uint64_t ask_at, uint64_t now) {
    t->st.rows_rx++;
    RjRow *r = rj_find(t, w->hid);
    if (r && r->done) { t->st.rows_late++; return 0; }
    if (r && !(from_owner && !r->from_owner)) { t->st.rows_dup++; return 1; }
    if (!r)
        for (int i = 0; i < RJ_ROWS_MAX && !r; i++) if (!t->r[i].used) r = &t->r[i];
    if (!r) { t->st.rows_full++; return 0; }
    memset(r, 0, sizeof *r);
    r->used = true, r->hid = w->hid, r->life = w->life, r->max = w->max, r->from = from, r->from_owner = from_owner, r->at = now, r->ask_at = ask_at;
    t->st.rows_new++;
    return 2;
}
// an enemy listed here now -> when we first saw that actor (a new actor = now)
static inline uint64_t rj_seen(RjTab *t, uint64_t actor, uint32_t hid, uint64_t now) {
    RjSeen *f = NULL, *old = NULL;
    for (int i = 0; i < RJ_SEEN_MAX; i++) {
        RjSeen *s = &t->s[i];
        if (s->used && now - s->last > RJ_SEEN_FORGET_MS) s->used = false;  // (not listed for a minute: gone here)
        if (s->used && s->actor == actor && s->hid == hid) { s->last = now; return s->first; }
        if (!s->used && !f) f = s;
        if (s->used && (!old || s->last < old->last)) old = s;
    }
    if (!f) f = old;
    f->used = true, f->actor = actor, f->hid = hid, f->first = f->last = now;
    return now;
}

enum { RJA_NONE, RJA_SET, RJA_WAIT, RJA_SKIP, RJA_EXPIRED };
// one loaded enemy with a row: life / max here now, first = when we first saw this actor. -> RJA_SET (*v = the life to write),
// RJA_WAIT (our max is below the answer's: hpscale's extra not added here yet), RJA_SKIP (we had it before the ask and hurt it
// here, or nothing to take), RJA_EXPIRED (too old), RJA_NONE (no row / done / dead here)
static inline int rj_plan(RjRow *r, int32_t life, int32_t max_here, uint64_t first, uint64_t now, int32_t *v) {
    if (!r || !r->used || r->done || life <= 0) return RJA_NONE;
    if (now - r->at > RJ_ROW_TTL_MS) return RJA_EXPIRED;
    bool fresh = first >= r->ask_at, untouched = max_here > 0 && life >= max_here;
    if (!fresh && !untouched) return RJA_SKIP;
    if (max_here > 0 && max_here < r->max) {
        if (!r->wait_from) r->wait_from = now ? now : 1;
        if (now - r->wait_from < RJ_MAX_WAIT_MS) return RJA_WAIT;
    }
    int32_t d = r->max - r->life;
    if (d <= 0) return RJA_SKIP;
    int64_t t = (int64_t)life - d;
    *v = (int32_t)(t < 1 ? 1 : t);
    return *v < life ? RJA_SET : RJA_SKIP;
}
