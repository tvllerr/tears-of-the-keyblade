// s326 hpscale: enemy HP scaling per extra player in a co-op room, the GLUE (the rules: sora_hpscale_core.h). Included by
// sora_net.h right after sora_net_esync.h (needs NET, NETES, es_find / es_pidx / es_dead / es_pname, net_dests, net_send_all, LOG).
// Legend of Kairi and Tears of the Keyblade both compile this file (Tears through LoK's sora_net.h).
//   live `set hpscale <0..100>` (default 0 = exactly today: nothing sent, nothing decided, received records ignored, no life
//   written), `set hpscalelog 0|1` (default 1: one line per decision / record change / life write; they only happen with
//   hpscale > 0). Start env SAVAGEWIND_SORA_HPSCALE=<pct> (Tears: TOTK_SORA_HPSCALE, the env shim's name) = `set hpscale` at
//   the first tick; a live `set hpscale` later still wins.
//   Needs the enemy sync (`esync 1`: the owner decides); without it nothing is decided (logged in `net diag`).
// The game side is two calls (NETHPS.io), set by the game's own file: LoK sora_hpscale_lok.h (linkpos_enemies + the map
// HashId + actor +0x848), Tears tools/sora/driver/sora_totk_nethps.h (the TE rows + the exe's sora_totk_enemy_life_write).
//   list(hid, actor, life, max) -> n: the enemies loaded here with a HashId (hid 0 = spawned: never scaled), their life now
//   set(hid, actor, cur, v)     -> 1: actor's life was cur and is v now (0 = not written: it changed under us / not loaded)
// For other code (s326 brief: bosses in co-op, tcoopboss, may use the same slider later): net_hpscale_boss_max(base, pos)
// = the scaled max HP for a boss at pos with the room's pct and the players near it NOW (base when off / alone / waiting).
#pragma once
#include "sora_hpscale_core.h"
#include "sora_net_quiet.h"  // (s328 netquiet)

typedef struct {
    int (*list)(uint32_t *hid, uint64_t *actor, int32_t *life, int max);
    int (*set)(uint32_t hid, uint64_t actor, int32_t cur, int32_t v);
} HpsIo;

static int g_hpscale;            // live "set hpscale <0..100>" (s326 brief: compiled default 0 = today's behaviour exactly)
static bool g_hpscalelog = true; // live "set hpscalelog 0|1"
static struct {
    HpsIo io;
    bool env_done, said_noio, said_noesync, said_wait;
    uint64_t next_send, next_apply;
    bool dirty;                  // a record changed: apply at once
    uint16_t seq;
    int room_pct, room_who;      // last room pct worked out (-1 = waiting), who made it 0
    // (s328 netquiet) what each record slot (HPS.r[i]) went out as last: hid / base / max, and that it was ours then; the slots'
    // joined_ms + 1 as last seen; the next all-records safety refresh
    struct { uint32_t hid; int32_t base, max; bool own; } q[HPS_MAX];
    uint64_t q_joined[NET_MAX_PEERS], q_full_at;
    uint32_t q_hello, q_full, q_recs;  // (counts: hello-only packets, all-records rounds, changed records sent)
} NETHPS = {.room_pct = -1, .room_who = -1};

// the game's file sets the two calls (LoK: a constructor in sora_hpscale_lok.h; Tears: sora_totk_nethps.h at its init)
static void net_hpscale_io(int (*list)(uint32_t *, uint64_t *, int32_t *, int), int (*set)(uint32_t, uint64_t, int32_t, int32_t)) {
    NETHPS.io.list = list, NETHPS.io.set = set;
}

static int net_hpscale_peer_ids(uint8_t *ids) {
    int n = 0;
    for (int k = 0; k < NET_MAX_PEERS && !g_net_loop; k++) {
        const NetPeerSlot *sl = &NET.slot[k];
        if (sl->used && sl->p.st == PEER_LIVE) ids[n++] = sl->p.player;
    }
    return n;
}

// the scaled max for a boss at pos, players near it now and the room's pct (base when hpscale is off, alone, or still waiting for
// a friend's hello). For the boss code (tcoopboss); nothing in this file calls it.
static int net_hpscale_boss_max(int base, const float pos[3]) {
    if (g_hpscale <= 0 || !NET.on || base < 1 || !pos) return base;
    uint8_t ids[NET_MAX_PEERS];
    int np = net_hpscale_peer_ids(ids);
    if (!np) return base;
    int pct = hps_room_pct(&HPS, g_hpscale, ids, np, GetTickCount64(), NULL);
    if (pct <= 0) return base;
    float pp[ES_PLAYERS][3];
    uint8_t aw[ES_PLAYERS];
    int n = 0;
    for (int i = 0; i < NETES.c.np && i < ES_PLAYERS; i++) memcpy(pp[n], NETES.c.pl[i].pos, sizeof pp[n]), aw[n] = NETES.c.pl[i].away, n++;
    int nn = n ? hps_count_near(pp, aw, n, pos, HPS_RADIUS_M) : 1;
    return hps_scaled(base, pct, nn < 1 ? 1 : nn);
}

// our hello (our hpscale) + the records of the enemies we own now, NET_ESHP_MAX a packet (no record: the hello alone)
static void net_hpscale_send(void) {
    HpsWire w[HPS_MAX];
    int n = 0;
    NetAddr d[NET_DESTS_MAX];
    int nd = g_net_loop ? 0 : net_dests(d, false);
    if (!nd) return;
    for (int i = 0; i < HPS_MAX; i++) {
        const HpsRec *r = &HPS.r[i];
        const EsEnt *e = r->used ? es_find(&NETES.c, r->hid) : NULL;
        if (e && e->owner == NETES.c.me) w[n++] = (HpsWire){r->hid, r->base, r->max, r->n, r->pct, 0};  // (only the owner's word goes out)
    }
    for (int i = 0; i == 0 || i < n; i += NET_ESHP_MAX) {
        int k = n - i < NET_ESHP_MAX ? n - i : NET_ESHP_MAX;
        uint8_t b[NET_HDR + 2 + NET_ESHP_MAX * NET_ESHP_ENT];
        int len = hps_pack(NET.me, ++NETHPS.seq, g_hpscale, w + i, k, b, (int)sizeof b);
        if (len <= 0) { NET.st.err++; return; }
        net_send_all(d, nd, b, len);
        HPS.st.tx_pkt++, HPS.st.tx_rec += (uint32_t)k;
    }
}

// (s328 netquiet, a reliable path) our hello every NQ_HPS_HELLO_MS (an old receiver's HPS_PEER_MS is 5 s); a record only when it
// is new / changed / ours anew, all of them when a friend joins and every NQ_SAFE_MS. Why it was every 1 s (s326 hpscale): the
// hello is the "still here with this pct" signal (kept, 3 s) and the records were simply resent with it (the reliable layer
// delivers them; a joiner gets them all at his join).
static void net_hpscale_tick_quiet(uint64_t now) {
    bool full = false;
    uint64_t jn[NET_MAX_PEERS];  // (kept as seen only once a packet went out: a join while nobody is reachable is not lost)
    for (int k = 0; k < NET_MAX_PEERS; k++) {
        jn[k] = NET.slot[k].used ? NET.slot[k].joined_ms + 1 : 0;  // (+1: a slot joined at ms 0 is still "a slot")
        full = full || (jn[k] && jn[k] != NETHPS.q_joined[k]);
    }
    if (now >= NETHPS.q_full_at) full = true;
    HpsWire w[HPS_MAX];
    int n = 0, idx[HPS_MAX];
    for (int i = 0; i < HPS_MAX; i++) {
        const HpsRec *r = &HPS.r[i];
        const EsEnt *e = r->used ? es_find(&NETES.c, r->hid) : NULL;
        bool own = e && e->owner == NETES.c.me;
        if (!own) { NETHPS.q[i].own = false; continue; }
        bool same = NETHPS.q[i].own && NETHPS.q[i].hid == r->hid && NETHPS.q[i].base == r->base && NETHPS.q[i].max == r->max;
        if (full || !same) idx[n] = i, w[n++] = (HpsWire){r->hid, r->base, r->max, r->n, r->pct, 0};
    }
    if (!n && now < NETHPS.next_send) return;
    NetAddr d[NET_DESTS_MAX];
    int nd = g_net_loop ? 0 : net_dests(d, false);
    if (!nd) return;  // (as net_hpscale_send: nobody to tell; a join seen now still sends all of them once somebody is here)
    for (int i = 0; i == 0 || i < n; i += NET_ESHP_MAX) {
        int k = n - i < NET_ESHP_MAX ? n - i : NET_ESHP_MAX;
        uint8_t b[NET_HDR + 2 + NET_ESHP_MAX * NET_ESHP_ENT];
        int len = hps_pack(NET.me, ++NETHPS.seq, g_hpscale, w + i, k, b, (int)sizeof b);
        if (len <= 0) { NET.st.err++; return; }
        net_send_all(d, nd, b, len);
        HPS.st.tx_pkt++, HPS.st.tx_rec += (uint32_t)k;
    }
    for (int j = 0; j < n; j++) {
        int i = idx[j];
        NETHPS.q[i].hid = HPS.r[i].hid, NETHPS.q[i].base = HPS.r[i].base, NETHPS.q[i].max = HPS.r[i].max, NETHPS.q[i].own = true;
    }
    if (!n) NETHPS.q_hello++;
    else if (full) NETHPS.q_full++;
    else NETHPS.q_recs += (uint32_t)n;
    if (full) NETHPS.q_full_at = now + NQ_SAFE_MS;
    memcpy(NETHPS.q_joined, jn, sizeof jn);
    NETHPS.next_send = now + NQ_HPS_HELLO_MS;  // (every packet carries the hello)
}

// the owner's decision for the enemies we own and have loaded here (once each, in a room with a friend)
static void net_hpscale_decide(uint64_t now, const uint32_t *lh, const int32_t *ll, int nl) {
    EsCtx *c = &NETES.c;
    uint8_t ids[NET_MAX_PEERS];
    int np = net_hpscale_peer_ids(ids);
    if (!np) return;  // (alone: an enemy is decided when a friend is in the room)
    int who = -1, pct = hps_room_pct(&HPS, g_hpscale, ids, np, now, &who);
    if (pct != NETHPS.room_pct || who != NETHPS.room_who) {
        char b[16];
        if (g_hpscalelog && pct < 0) LOG("[hpscale] room: waiting for every friend's hpscale (none heard after %d s = an old build or hpscale 0: no scaling)\n", HPS_WAIT_MS / 1000);
        else if (g_hpscalelog)
            LOG("[hpscale] room pct %d (mine %d, %d friend%s)%s%s%s\n", pct, g_hpscale, np, np == 1 ? "" : "s", pct ? "" : ": no scaling", who >= 0 ? ", because of " : "",
                who >= 0 ? es_pname(c, who, b) : "");
        NETHPS.room_pct = pct, NETHPS.room_who = who;
    }
    if (pct < 0) { HPS.st.waits++; return; }
    // a friend still loading (no SNAP yet, or NF_LOADING) is not in the player list yet: his n would be missing. Wait for him
    // (the enemies keep today's life meanwhile; a fight already going gets the extra when he arrives)
    for (int k = 0; k < NET_MAX_PEERS && !g_net_loop; k++) {
        const NetPeerSlot *sl = &NET.slot[k];
        if (sl->used && sl->p.st == PEER_LIVE && (sl->p.n <= 0 || (sl->p.ring[sl->p.n - 1].flags & NF_LOADING))) {
            HPS.st.waits++;
            if (!NETHPS.said_wait && g_hpscalelog) NETHPS.said_wait = true, LOG("[hpscale] waiting: a friend is still loading\n");
            return;
        }
    }
    NETHPS.said_wait = false;
    float pp[ES_PLAYERS][3];
    uint8_t aw[ES_PLAYERS];
    int npl = c->np < ES_PLAYERS ? c->np : ES_PLAYERS;
    for (int i = 0; i < npl; i++) memcpy(pp[i], c->pl[i].pos, sizeof pp[i]), aw[i] = c->pl[i].away;
    for (int i = 0; i < ES_MAX; i++) {
        EsEnt *e = &c->e[i];
        if (!e->used || !e->local || e->owner != c->me || !e->have_pos || es_dead(c, e, now) || hps_find(&HPS, e->hid)) continue;
        int j = 0;
        while (j < nl && lh[j] != e->hid) j++;
        if (j == nl || ll[j] <= 0) continue;  // (not in the game's list / dead: next tick)
        int n = hps_count_near(pp, aw, npl, e->pos, HPS_RADIUS_M);
        if (n < 1) continue;  // (s326 lab: nobody within 60 m yet: decided when the first player comes near, not when it loads
                              //  100+ m away, where it would be a 1-player enemy for good)
        HpsRec *r = hps_decide(&HPS, e->hid, ll[j], pct, n, c->me, now);
        if (!r) continue;
        NETHPS.dirty = true;
        if (g_hpscalelog)
            LOG("[hpscale] hid=%08x decided here (owner): %d player%s within %.0f m, room pct %d -> max HP %d -> %d (x%.2f)%s\n", e->hid, n, n == 1 ? "" : "s",
                (double)HPS_RADIUS_M, pct, r->base, r->max, (double)hps_mult(pct, n), r->max > r->base ? "" : " (no scaling)");
    }
}

// every copy: the records' extra into this copy's lives
static void net_hpscale_apply(const uint32_t *lh, const uint64_t *la, const int32_t *ll, int nl) {
    for (int j = 0; j < nl; j++) {
        HpsRec *r = lh[j] ? hps_find(&HPS, lh[j]) : NULL;
        if (!r) continue;
        bool fresh = false;
        int32_t t = hps_target(r, la[j], ll[j], &fresh);
        if (t < 0 || t == ll[j]) { if (ll[j] > 0) hps_applied(r, la[j], ll[j], fresh, false); continue; }
        int ok = NETHPS.io.set(lh[j], la[j], ll[j], t);
        if (ok != 1) { HPS.st.apply_fail++; continue; }  // (its life changed under us: next look)
        HPS.st.applies++;
        if (fresh && r->actor && r->actor != la[j]) HPS.st.reloads++;
        hps_applied(r, la[j], t, fresh, true);
        if (g_hpscalelog) {
            char b[16];
            LOG("[hpscale] hid=%08x life here %d -> %d (max HP %d, base %d, decided by %s: %d players, pct %d)\n", lh[j], ll[j], t, r->max, r->base,
                r->from == NETES.c.me ? "us" : es_pname(&NETES.c, r->from, b), r->n, r->pct);
        }
    }
}

// every net tick, after net_esync_tick (link_pos NULL = no world)
static void net_hpscale_tick(const float link_pos[3], uint64_t now) {
    if (!NETHPS.env_done) {
        NETHPS.env_done = true;
        const char *e = getenv("SAVAGEWIND_SORA_HPSCALE");
        if (e && *e) {
            int v = atoi(e);
            g_hpscale = v < 0 ? 0 : v > HPS_PCT_MAX ? HPS_PCT_MAX : v;
            LOG("[hpscale] %d %% from the start env (SAVAGEWIND_SORA_HPSCALE)\n", g_hpscale);
        }
    }
    if (g_hpscale <= 0 || !NET.on) return;
    if (!NETHPS.io.list || !NETHPS.io.set) {
        if (!NETHPS.said_noio) NETHPS.said_noio = true, LOG("[hpscale] this build has no enemy life calls: hpscale does nothing\n");
        return;
    }
    if (!g_net_esync || !NETES.active) {
        if (!NETHPS.said_noesync) NETHPS.said_noesync = true, LOG("[hpscale] enemy sync is off (set esync 1): no enemy is decided\n");
        return;
    }
    NETHPS.said_noesync = false;
    if (g_netquiet && net_rel_path()) net_hpscale_tick_quiet(now);  // (s328 netquiet; 0 = as before)
    else if (now >= NETHPS.next_send) {  // (also while loading: the hello says we are here with our pct)
        NETHPS.next_send = now + HPS_SEND_MS;
        net_hpscale_send();
    }
    if (!link_pos || NET.loading || (!NETHPS.dirty && now < NETHPS.next_apply)) return;
    NETHPS.next_apply = now + HPS_APPLY_MS;
    NETHPS.dirty = false;
    static uint32_t lh[64];
    static uint64_t la[64];
    static int32_t ll[64];
    int nl = NETHPS.io.list(lh, la, ll, 64);
    if (nl < 0) nl = 0;
    if (nl > 64) nl = 64;
    hps_here(&HPS, lh, nl);  // (s336 hpskeep, review J2 #3: an enemy loaded here keeps its record; before the decisions' hps_get)
    net_hpscale_decide(now, lh, ll, nl);
    net_hpscale_apply(lh, la, ll, nl);
}

// a NET_ESHP packet from slot k (header checked by net_unpack_ex)
static void net_hpscale_recv(int k, const uint8_t *buf, int n, uint64_t now) {
    NetPeerSlot *sl = &NET.slot[k];
    HpsWire w[NET_ESHP_MAX];
    uint8_t pl = 0;
    int pct = 0, ne = 0;
    if (!hps_unpack(buf, n, &pl, &pct, w, &ne)) { HPS.st.rx_bad++; return; }
    if (g_hpscale <= 0) { HPS.st.rx_off++; return; }  // (hpscale 0: as before this file, nothing kept)
    uint8_t from = sl->p.player;
    hps_peer_hello(&HPS, from, pct, now);
    HPS.st.rx_hello++;
    // (s328 nqfix L4) his hello = his records of the enemies he owns here are fresh in our 64-entry LRU (hps_get evicts by `at`):
    // before netquiet he re-sent them all with each 1 s hello; a quiet sender sends them every NQ_SAFE_MS only
    for (int i = 0; g_netquiet && NETES.active && i < HPS_MAX; i++) {
        HpsRec *r = &HPS.r[i];
        const EsEnt *e = r->used && r->from == from ? es_find(&NETES.c, r->hid) : NULL;
        if (e && e->owner == from) r->at = now;
    }
    for (int i = 0; i < ne; i++) {
        const EsEnt *e = NETES.active ? es_find(&NETES.c, w[i].hid) : NULL;
        bool owner_ok = !e || e->owner < 0 || e->owner == from;
        int r = hps_on_rec(&HPS, from, &w[i], owner_ok, now);
        if (r == 2) {
            NETHPS.dirty = true;
            if (g_hpscalelog) {
                char b[16];
                LOG("[hpscale] hid=%08x record from %s (its owner): max HP %d -> %d (%d players, pct %d)\n", w[i].hid, es_pname(&NETES.c, from, b), w[i].base, w[i].max,
                    w[i].n, w[i].pct);
            }
        }
    }
}

// live keys: true = ours
static bool net_hpscale_live_set(const char *key, int v) {
    if (!strcmp(key, "hpscale")) {
        int p = v < 0 ? 0 : v > HPS_PCT_MAX ? HPS_PCT_MAX : v;
        if (g_hpscale == p) return true;
        g_hpscale = p;
        LOG("[hpscale] enemy HP scaling %d %%%s\n", p, p ? ": +" : " (off: nothing sent, decided or written; lives already raised stay)");
        if (p) LOG("[hpscale] = +%d %% enemy max HP per extra player within %.0f m, decided once by the enemy's owner (the room uses its lowest hpscale)\n",
                   (int)lroundf(HPS_STEP * (float)p), (double)HPS_RADIUS_M);
        NETHPS.room_pct = -1, NETHPS.room_who = -1, NETHPS.dirty = true;
        return true;
    }
    if (!strcmp(key, "hpscalelog")) {
        if (g_hpscalelog == (v != 0)) return true;
        g_hpscalelog = v != 0;
        LOG("[hpscale] log %s\n", g_hpscalelog ? "on" : "off");
        return true;
    }
    return false;
}

static void net_hpscale_diag(void) {
    if (!g_hpscale && !HPS.st.decided && !HPS.st.rx_rec && !HPS.st.rx_off) return;  // (never used: no line, as before this file)
    int recs = 0, scaled = 0;
    for (int i = 0; i < HPS_MAX; i++) if (HPS.r[i].used) recs++, scaled += HPS.r[i].max > HPS.r[i].base;
    LOG("[hpscale] %d %% (room %d%s): records %d (%d scaled); decided %u (scaled %u, not %u), waits %u; rx records %u (new %u, same %u, not owner %u), "
        "hellos %u, bad %u, ignored (hpscale 0) %u; tx %u packets / %u records; lives written %u (failed %u, reloaded actors %u), evicted %u\n",
        g_hpscale, NETHPS.room_pct, NETHPS.room_pct < 0 ? ": waiting / not in a room" : "", recs, scaled, HPS.st.decided, HPS.st.scaled, HPS.st.unscaled,
        HPS.st.waits, HPS.st.rx_rec, HPS.st.rx_new, HPS.st.rx_same, HPS.st.rx_notowner, HPS.st.rx_hello, HPS.st.rx_bad, HPS.st.rx_off, HPS.st.tx_pkt,
        HPS.st.tx_rec, HPS.st.applies, HPS.st.apply_fail, HPS.st.reloads, HPS.st.evicted);
}
