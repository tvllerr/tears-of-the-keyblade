// s326 hpscale (user s325, recon/s325/S325_HELPER_MPRESEARCH.md topic 1, ranked #1): optional enemy HP scaling per extra
// player in a co-op room, OFF by default, one slider `hpscale` 0..100 %. The pure half: no game, no NET, no clock (time is
// passed in); host-tested by runtime/test/hpscale_test.c. The glue is sora_net_hpscale.h (LoK + Tears: the same file).
//
// The rule (the shape the user OK'd, s325):
//   max' = max x (1 + HPS_STEP x (n - 1) x pct / 100), damage unchanged. HPS_STEP 0.5 = +50 % enemy HP per extra player at 100 %.
//   n   = players within HPS_RADIUS_M (GUESS, 60 m) of the enemy (us included, never a player on another map / down), counted by
//         the enemy's OWNER (the esync owner, sora_net_esync.h) when it DECIDES the enemy: once, the first time it owns it in a
//         room with a friend AND a player is within HPS_RADIUS_M of it (s326 lab: deciding at load, 100+ m away, made nearly
//         every enemy a 1-player one for good). Never decided again: walking away changes nothing (no HP bar jumps).
//   pct = the ROOM's value: the lowest `hpscale` of every copy in the room (each copy says its own in its NET_ESHP hello). A copy
//         that never says one (an old build without this file, or hpscale 0: it sends nothing) counts as 0 after HPS_WAIT_MS =
//         no scaling for anyone. So an old peer in the room = no scaling, and one player at 0 = no scaling.
//   The decision is a RECORD {hid, base, max, n, pct}: base = the enemy's life when decided, max = the scaled life. The owner
//   sends its records (NET_ESHP, a new packet type: an old build drops it as a bad packet and changes nothing) every
//   HPS_SEND_MS; every copy that has the enemy loaded adds the record's EXTRA (max - base) to its own copy's life once (so a
//   copy that already took shared hits, EDMG deltas, keeps exactly the owner's life). A record from a player who is not the
//   enemy's owner here is ignored (the owner's record wins: a startup double decision settles on the owner's).
//   BotW has no max life per enemy (only +0x848): "max" here = the life the decision scaled. Tears has a max holder: the
//   glue writes only the life (see sora_totk_nethps.h).
// What Sora's KH2 damage formula reads as an enemy's max life must stay the unscaled one (it scales its damage by max life:
// sora_levels.h sl_kh_apply): hps_life_base() gives the life minus the extra this copy added.
#pragma once
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <math.h>
#include "sora_net_proto.h"

#define HPS_STEP 0.5f         // the user's shape: +50 % per extra player at 100 %
#define HPS_RADIUS_M 60.0f    // GUESS (user s325 brief: "~60 m"): players this near the enemy at the decision count
#define HPS_PCT_MAX 100
#define HPS_MAX 64            // records kept (an enemy that leaves the table is decided again only if its record was evicted;
                              //  (s336 hpskeep) never the record of an enemy loaded here while another is left: hps_here)
#define HPS_PEERS 8
#define HPS_SEND_MS 1000      // the owner's records + our hello, once a second
#define HPS_PEER_MS 5000      // a hello older than this = that peer is not heard
#define HPS_WAIT_MS 5000      // a peer in the room not heard this long counts as pct 0 (old build / hpscale 0)
#define HPS_APPLY_MS 250      // the local copies' lives are checked this often (and at once after a record changed)
#define HPS_MAX_LIFE 1000000  // (a sane cap: no BotW / TotK enemy has more)

// ---- the wire: NET_ESHP (sora_net_proto.h: type 21, size check in net_unpack_ex). hdr + u8 sender's hpscale + u8 count +
// count x 16 B {u32 hid, u32 base, u32 max, u8 n, u8 pct, u16 flags (0)}. count 0 = a hello only.
typedef struct { uint32_t hid; int32_t base, max; uint8_t n, pct; uint16_t flags; } HpsWire;

static inline int hps_pack(uint8_t player, uint16_t seq, int my_pct, const HpsWire *e, int n, uint8_t *out, int cap) {
    if (n < 0 || n > NET_ESHP_MAX || (n && !e) || !out) return -1;
    int len = NET_HDR + 2 + n * NET_ESHP_ENT;
    if (cap < len) return -1;
    net_hdr(out, NET_ESHP, player, seq);
    out[NET_HDR] = (uint8_t)(my_pct < 0 ? 0 : my_pct > HPS_PCT_MAX ? HPS_PCT_MAX : my_pct), out[NET_HDR + 1] = (uint8_t)n;
    uint8_t *p = out + NET_HDR + 2;
    for (int i = 0; i < n; i++, p += NET_ESHP_ENT) {
        net_w32(p, e[i].hid), net_w32(p + 4, (uint32_t)e[i].base), net_w32(p + 8, (uint32_t)e[i].max);
        p[12] = e[i].n, p[13] = e[i].pct, net_w16(p + 14, e[i].flags);
    }
    return len;
}
// -> false = not a good NET_ESHP. *ne = the entries that survived (hid 0, base < 1, max < base, max > base x 3 (the most four
// players at 100 % give: x2.5), pct > 100 or n 0 are dropped alone)
static inline bool hps_unpack(const uint8_t *in, int len, uint8_t *player, int *pct, HpsWire e[NET_ESHP_MAX], int *ne) {
    if (ne) *ne = 0;
    if (!in || len < NET_HDR + 2 || in[0] != NET_MAGIC0 || in[1] != NET_MAGIC1 || in[2] != NET_VERSION || in[3] != NET_ESHP) return false;
    int n = in[NET_HDR + 1];
    if (n > NET_ESHP_MAX || len != NET_HDR + 2 + n * NET_ESHP_ENT || in[NET_HDR] > HPS_PCT_MAX) return false;
    if (player) *player = in[4];
    if (pct) *pct = in[NET_HDR];
    const uint8_t *p = in + NET_HDR + 2;
    int k = 0;
    for (int i = 0; i < n; i++, p += NET_ESHP_ENT) {
        HpsWire w = {net_r32(p), (int32_t)net_r32(p + 4), (int32_t)net_r32(p + 8), p[12], p[13], net_r16(p + 14)};
        if (!w.hid || w.base < 1 || w.base > HPS_MAX_LIFE || w.max < w.base || (int64_t)w.max > 3 * (int64_t)w.base || w.pct > HPS_PCT_MAX || !w.n) continue;
        if (e) e[k] = w;
        k++;
    }
    if (ne) *ne = k;
    return true;
}

// ---- the formula
static inline float hps_mult(int pct, int n) {
    if (pct <= 0 || n <= 1) return 1.0f;
    if (pct > HPS_PCT_MAX) pct = HPS_PCT_MAX;
    return 1.0f + HPS_STEP * (float)(n - 1) * (float)pct / 100.0f;
}
// base x hps_mult, rounded to the nearest life point, never below base (base < 1: as is)
static inline int32_t hps_scaled(int32_t base, int pct, int n) {
    if (base < 1) return base;
    double v = (double)base * (double)hps_mult(pct, n);
    if (v > HPS_MAX_LIFE) v = HPS_MAX_LIFE;
    int32_t s = (int32_t)(v + 0.5);
    return s < base ? base : s;
}
// players within r of pos: pos[i] (xyz), away[i] = on another map / down (never counted); NaN positions never count
static inline int hps_count_near(const float (*pos)[3], const uint8_t *away, int np, const float at[3], float r) {
    int n = 0;
    for (int i = 0; i < np; i++) {
        if (away && away[i]) continue;
        float dx = pos[i][0] - at[0], dy = pos[i][1] - at[1], dz = pos[i][2] - at[2], d = sqrtf(dx * dx + dy * dy + dz * dz);
        if (d <= r) n++;
    }
    return n;
}

// ---- the table
typedef struct {
    bool used;
    uint32_t hid;
    int32_t base, max;     // the decision (max == base: decided, no scaling)
    uint8_t n, pct, from;  // players counted, the room's pct, who decided / sent it (player id)
    uint64_t at;           // when decided / last heard (LRU)
    bool here;             // (s336 hpskeep) this copy: its enemy was in the game's list at the last look (hps_here)
    uint64_t actor;        // this copy: the actor the extra was added to (0 = none yet)
    int32_t applied;       //   the extra added to it
    int32_t last;          //   its life after our write / as last seen (a rise = a new actor: BotW reloads it full)
} HpsRec;
typedef struct { bool used; uint8_t id, pct; uint64_t heard, seen; } HpsPeer;  // heard = last hello (0 never), seen = first in the room
typedef struct {
    HpsRec r[HPS_MAX];
    HpsPeer p[HPS_PEERS];
    struct { uint32_t decided, scaled, unscaled, waits, rx_rec, rx_new, rx_same, rx_notowner, rx_bad, rx_off, rx_hello, tx_pkt, tx_rec,
             applies, apply_fail, reloads, evicted; } st;
} HpsTab;
static HpsTab HPS;  // (one DLL = one copy; host tests reset it)

static inline HpsRec *hps_find(HpsTab *t, uint32_t hid) {
    for (int i = 0; i < HPS_MAX; i++) if (t->r[i].used && t->r[i].hid == hid) return &t->r[i];
    return NULL;
}
static inline HpsRec *hps_get(HpsTab *t, uint32_t hid, uint64_t now) {
    HpsRec *f = hps_find(t, hid);
    if (f) return f;
    for (int i = 0; i < HPS_MAX && !f; i++) if (!t->r[i].used) f = &t->r[i];
    if (!f) {  // full: the oldest goes
        // (s336 hpskeep, review J2 #3) ... the oldest of the enemies NOT loaded here. One that is loaded has the extra in its
        // life: without its record the owner decided it again from that life (the extra twice, on every copy), and a copy that
        // got the record anew added the extra again to a hurt one. Every record loaded here (64 listed at once): the oldest
        for (int i = 0; i < HPS_MAX; i++) if (!t->r[i].here && (!f || t->r[i].at < f->at)) f = &t->r[i];
        if (!f) for (int i = 0; i < HPS_MAX; i++) if (!f || t->r[i].at < f->at) f = &t->r[i];
        t->st.evicted++;
    }
    memset(f, 0, sizeof *f);
    f->used = true, f->hid = hid, f->at = now;
    return f;
}
// (s336 hpskeep, review J2 #3) the glue's look at the game's list (hid[0..n), 0 = spawned: no record): the records of the enemies
// loaded here now are marked, every other one is not (unloaded / dead and gone: its record is the LRU's again). hps_get never
// throws a marked one out while an unmarked one is left
static inline void hps_here(HpsTab *t, const uint32_t *hid, int n) {
    for (int i = 0; i < HPS_MAX; i++) {
        int j = 0;
        while (j < n && hid[j] != t->r[i].hid) j++;
        t->r[i].here = t->r[i].used && j < n;
    }
}
// what Sora's damage formula should read as this enemy's life: its life minus the extra this copy added (never below 1 while
// alive). An actor we never added to (or hpscale off: nothing added) = life as is.
static inline int32_t hps_life_base(const HpsTab *t, uint64_t actor, int32_t life) {
    if (!actor || life <= 0) return life;
    for (int i = 0; i < HPS_MAX; i++)
        if (t->r[i].used && t->r[i].actor == actor && t->r[i].applied > 0) return life - t->r[i].applied < 1 ? 1 : life - t->r[i].applied;
    return life;
}

// ---- peers: a hello (their pct) / still in the room
static inline HpsPeer *hps_peer(HpsTab *t, uint8_t id, uint64_t now) {
    HpsPeer *f = NULL;
    for (int i = 0; i < HPS_PEERS; i++) if (t->p[i].used && t->p[i].id == id) return &t->p[i];
    for (int i = 0; i < HPS_PEERS && !f; i++) if (!t->p[i].used) f = &t->p[i];
    if (!f) for (int i = 0; i < HPS_PEERS; i++) if (!f || t->p[i].seen < f->seen) f = &t->p[i];
    memset(f, 0, sizeof *f);
    f->used = true, f->id = id, f->seen = now ? now : 1;
    return f;
}
static inline void hps_peer_hello(HpsTab *t, uint8_t id, int pct, uint64_t now) {
    HpsPeer *p = hps_peer(t, id, now);
    p->pct = (uint8_t)(pct < 0 ? 0 : pct > HPS_PCT_MAX ? HPS_PCT_MAX : pct), p->heard = now ? now : 1;
}
// the room's pct now: the lowest of mine and every peer in ids[0..n) (the live peers). A peer heard within HPS_PEER_MS gives its
// pct; one never / not lately heard gives 0 once it has been in the room HPS_WAIT_MS, else the answer is "wait" (-1).
// *who = the player id that made it 0 (-1 none).
static inline int hps_room_pct(HpsTab *t, int my_pct, const uint8_t *ids, int n, uint64_t now, int *who) {
    int pct = my_pct < 0 ? 0 : my_pct > HPS_PCT_MAX ? HPS_PCT_MAX : my_pct;
    bool wait = false;
    if (who) *who = -1;
    for (int j = 0; j < HPS_PEERS; j++) {  // (a peer that left is forgotten: back in the room = heard again first)
        int i = 0;
        while (i < n && ids[i] != t->p[j].id) i++;
        if (t->p[j].used && i == n) t->p[j].used = false;
    }
    for (int i = 0; i < n; i++) {
        HpsPeer *p = hps_peer(t, ids[i], now);
        bool heard = p->heard && now - p->heard <= HPS_PEER_MS;
        int v = heard ? p->pct : -1;
        if (v < 0) {
            if (now - p->seen < HPS_WAIT_MS) { wait = true; continue; }
            v = 0;
        }
        if (v < pct) { pct = v; if (who && !v) *who = ids[i]; }
    }
    return wait && pct > 0 ? -1 : pct;
}

// ---- the owner's decision (base = the enemy's life now, > 0)
static inline HpsRec *hps_decide(HpsTab *t, uint32_t hid, int32_t base, int pct, int n, uint8_t me, uint64_t now) {
    if (!hid || base < 1) return NULL;
    HpsRec *r = hps_get(t, hid, now);
    r->base = base, r->max = hps_scaled(base, pct, n), r->n = (uint8_t)(n < 0 ? 0 : n > 255 ? 255 : n), r->pct = (uint8_t)pct, r->from = me, r->at = now;
    r->here = true;  // (s336 hpskeep: the owner decides an enemy it has loaded; the glue's next look says so again)
    t->st.decided++;
    if (r->max > r->base) t->st.scaled++;
    else t->st.unscaled++;
    return r;
}
// a record from player `from` (owner_ok = he owns that enemy here, or nobody does yet). -> 0 ignored, 1 same as ours, 2 new / changed
static inline int hps_on_rec(HpsTab *t, uint8_t from, const HpsWire *w, bool owner_ok, uint64_t now) {
    t->st.rx_rec++;
    if (!owner_ok) { t->st.rx_notowner++; return 0; }
    HpsRec *r = hps_find(t, w->hid);
    if (r && r->base == w->base && r->max == w->max) { r->at = now, r->from = from; t->st.rx_same++; return 1; }
    if (!r) r = hps_get(t, w->hid, now);
    r->base = w->base, r->max = w->max, r->n = w->n, r->pct = w->pct, r->from = from, r->at = now;
    t->st.rx_new++;
    return 2;
}
// this copy's life for the enemy (actor, life now): the life it should have (-1 = leave it). Then hps_applied() after a write.
//   a new actor (not the one we added to, or its life rose since: BotW reloads an enemy at full life) -> life + extra, at most max
//     (a life already above base is left: it has the extra, e.g. a DLL hot reload lost our notes)
//   the same actor and the record's extra changed (the owner's record replaced ours) -> life + (extra - added), at least 1
static inline int32_t hps_target(const HpsRec *r, uint64_t actor, int32_t life, bool *fresh) {
    if (fresh) *fresh = false;
    if (!r || !actor || life <= 0) return -1;
    int32_t extra = r->max - r->base;
    bool f = r->actor != actor || life > r->last;
    if (fresh) *fresh = f;
    if (f) {
        if (extra <= 0 || life > r->base) return -1;
        int64_t v = (int64_t)life + extra;
        return (int32_t)(v > r->max ? r->max : v);
    }
    if (r->applied == extra) return -1;
    int64_t v = (int64_t)life + extra - r->applied;
    return (int32_t)(v < 1 ? 1 : v > HPS_MAX_LIFE ? HPS_MAX_LIFE : v);
}
// note what this copy's actor has now: wrote = our write went in (life = what we wrote), else life = as read (no write needed)
static inline void hps_applied(HpsRec *r, uint64_t actor, int32_t life, bool fresh, bool wrote) {
    if (!r) return;
    int32_t extra = r->max - r->base;
    if (wrote) r->actor = actor, r->applied = extra, r->last = life;
    else if (fresh) r->actor = actor, r->applied = life > r->base && extra > 0 ? extra : 0, r->last = life;  // (nothing to add / already in)
    else r->last = life;
}
