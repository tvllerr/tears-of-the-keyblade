// s327 rejoin: the life of hurt enemies for a copy that (re)joins a room or loads a save in one, the GLUE (the rules:
// sora_rejoin_core.h). Included by sora_net.h right after sora_net_kills.h (needs NET, NETES / es_find, net_send_to, LOG; the
// kill list's net_kills_on_load calls net_rejoin_on_load at the reset of a save load). LoK and Tears both compile this file
// (Tears through LoK's sora_net.h). NEW + GUESS (LoK had no answer for it).
//   live `set rejoin 0|1` (default 0 = exactly today: nothing asked, answered or written; a received NET_ELIFE is counted and
//   dropped), `set rejoinlog 0|1` (default 1: a line per ask / answer / applied row; they only happen with rejoin 1).
//   (s336 rjblip, review J2 #9) `set rejoinblip 0|1` (default 0 = exactly as before: a blip is not asked again): 1 = a friend
//   whose slot here was freed (his BYE, 10 s quiet, our net off) is asked again when he is back, the same player id or not.
//   Only the asker needs it (every copy with rejoin 1 answers). GUESS, and the s327 risk stays: net_rejoin_slot_free.
//   Start env SAVAGEWIND_SORA_REJOIN=1 (Tears: TOTK_SORA_REJOIN, the env shim's name, or TOTK_SORA_NET_SET=rejoin=1) = `set
//   rejoin 1` at the first tick; a live `set rejoin` later still wins. Both copies need it (the answerer answers only with it on).
// The game side is two calls (NETRJ.io), set by the game's own file: LoK sora_rejoin_lok.h (linkpos_enemies, actor +0x848, the
// levels table's life), Tears tools/sora/driver/sora_totk_netrejoin.h (the TE rows + sora_totk_enemy_life_write).
//   list(hid, actor, life, max, n) -> count: the enemies loaded here with a map id (hid 0 = spawned: never), life now, max here
//   set(hid, actor, cur, v)         -> 1: actor's life was cur and is v now (never a hit: no reaction; Tears keeps it out of
//                                      its NET_EDMG capture). 0 = not written (it changed under us / not loaded)
#pragma once
#include "sora_rejoin_core.h"

typedef struct {
    int (*list)(uint32_t *hid, uint64_t *actor, int32_t *life, int32_t *max, int n);
    int (*set)(uint32_t hid, uint64_t actor, int32_t cur, int32_t v);
} RjIo;

static int g_rejoin = 1;          // live "set rejoin 0|1" (s328: default 1 after the 5b PASS: Tears r2 life 15 -> 10 = A's, r0 shows the old 15; s327 had 0)
static bool g_rejoinlog = true;   // live "set rejoinlog 0|1"
static bool g_rejoinblip;         // (s336 rjblip, review J2 #9) live "set rejoinblip 0|1": 1 = a friend back after his slot was freed is asked again
static RjTab RJ;
static struct {
    RjIo io;
    bool env_done, said_noio, want_all;
    uint8_t asked[32];            // player ids asked since our last save load (bits): a blip (the same id back) is not asked again
                                  //   (s336 rjblip: with rejoinblip 1 a freed slot takes its player's bit out, net_rejoin_slot_free)
    struct { uint64_t joined; uint16_t nonce; uint64_t ask_at, next; uint8_t tries; bool answered, gave_up; } k[NET_MAX_PEERS];
    uint16_t seq, nctr;
    uint64_t next_scan;
    uint32_t round;               // save loads seen (log)
} NETRJ;

static void net_rejoin_io(int (*list)(uint32_t *, uint64_t *, int32_t *, int32_t *, int), int (*set)(uint32_t, uint64_t, int32_t, int32_t)) {
    NETRJ.io.list = list, NETRJ.io.set = set;
}
static bool rj_asked(uint8_t p) { return NETRJ.asked[p >> 3] & (1u << (p & 7)); }
// (s336 rjblip, review J2 #9) sora_net.h net_slot_free: player p's slot here goes (his BYE, 10 s quiet, our net off). With
// rejoinblip 1 he is asked again when he is back: what he hit meanwhile never came here (NET_EDMG carries deltas, and they were
// sent to nobody / not to us), and before this nothing asked for it until our next save load. GUESS + the s327 risk (why the
// default stays 0): his EARLIER hits that still wait in the exe's pending map are in his answer too, so an enemy that loads
// here after the ask gets them twice (never below 1). The lab decides.
static void net_rejoin_slot_free(uint8_t p) {
    if (g_rejoinblip) NETRJ.asked[p >> 3] &= (uint8_t)~(1u << (p & 7));
}

// our save was loaded (sora_net_kills.h net_kills_on_load, the moment the exe's pending hits are reset): rows, the asked set and
// the enemies seen go; every peer is asked again at the next tick
static void net_rejoin_on_load(void) {
    rj_clear(&RJ);
    memset(NETRJ.asked, 0, sizeof NETRJ.asked);
    for (int k = 0; k < NET_MAX_PEERS; k++) NETRJ.k[k].nonce = 0, NETRJ.k[k].answered = NETRJ.k[k].gave_up = false;
    NETRJ.round++, NETRJ.want_all = true;
    if (g_rejoin && g_rejoinlog) LOG("[rejoin] our save was loaded (round %u): every friend is asked for the enemies he hurt\n", NETRJ.round);
}

static void rj_send_k(int k, int op, uint16_t nonce, const RjWire *w, int n) {
    uint8_t b[NET_HDR + 4 + RJ_ANSWER_MAX * RJ_ENT];
    int len = rj_pack(NET.me, ++NETRJ.seq, op, nonce, w, n, b, (int)sizeof b);
    if (len <= 0) { NET.st.err++; return; }
    net_send_to(NET.slot[k].ip, NET.slot[k].port, b, len);
}

// every net tick (link_pos NULL = no world / loading): asks for new peers, re-asks, the apply scan
static void net_rejoin_tick(const float link_pos[3], uint64_t now) {
    if (!NETRJ.env_done) {
        NETRJ.env_done = true;
        const char *e = getenv("SAVAGEWIND_SORA_REJOIN");
        if (e && *e) g_rejoin = atoi(e) != 0, LOG("[rejoin] %s from the start env (SAVAGEWIND_SORA_REJOIN)\n", g_rejoin ? "on" : "off");
    }
    if (!g_rejoin || !NET.on || g_net_loop) return;
    for (int k = 0; k < NET_MAX_PEERS; k++) {
        NetPeerSlot *sl = &NET.slot[k];
        uint64_t j = sl->used ? sl->joined_ms + 1 : 0;
        if (j != NETRJ.k[k].joined) {  // (a new peer in this slot: his old ask state goes)
            NETRJ.k[k].joined = j, NETRJ.k[k].nonce = 0, NETRJ.k[k].answered = NETRJ.k[k].gave_up = false;
        }
        if (!j || sl->p.st != PEER_LIVE) continue;
        uint8_t p = sl->p.player;
        if (!NETRJ.k[k].nonce && !rj_asked(p)) {
            NETRJ.asked[p >> 3] |= (uint8_t)(1u << (p & 7));
            NETRJ.k[k].nonce = (uint16_t)(++NETRJ.nctr ? NETRJ.nctr : ++NETRJ.nctr);
            NETRJ.k[k].ask_at = now, NETRJ.k[k].next = now, NETRJ.k[k].tries = 0;
            RJ.st.asks++;
            if (g_rejoinlog)
                LOG("[rejoin] asking %s for the enemies he hurt (%s, ask %u)\n", sl->p.name, NETRJ.want_all ? "our save was loaded" : "he is new in the room",
                    NETRJ.k[k].nonce);
        }
        if (NETRJ.k[k].nonce && !NETRJ.k[k].answered && !NETRJ.k[k].gave_up && now >= NETRJ.k[k].next) {
            if (NETRJ.k[k].tries >= RJ_ASK_TRIES) {
                NETRJ.k[k].gave_up = true;
                if (g_rejoinlog) LOG("[rejoin] %s never answered (an older build, or rejoin 0 there): his hurt enemies stay at full life here\n", sl->p.name);
                continue;
            }
            rj_send_k(k, RJO_ASK, NETRJ.k[k].nonce, NULL, 0);
            NETRJ.k[k].tries++, NETRJ.k[k].next = now + RJ_REASK_MS;
            RJ.st.ask_tx++;
        }
    }
    NETRJ.want_all = false;
    if (!link_pos || NET.loading || now < NETRJ.next_scan) return;
    NETRJ.next_scan = now + RJ_SCAN_MS;
    if (!NETRJ.io.list || !NETRJ.io.set) {
        if (!NETRJ.said_noio) NETRJ.said_noio = true, LOG("[rejoin] this build has no enemy life calls: rejoin answers and writes nothing\n");
        return;
    }
    static uint32_t lh[64];
    static uint64_t la[64];
    static int32_t ll[64], lm[64];
    int nl = NETRJ.io.list(lh, la, ll, lm, 64);
    if (nl < 0) nl = 0;
    if (nl > 64) nl = 64;
    for (int i = 0; i < nl; i++) {
        uint64_t first = rj_seen(&RJ, la[i], lh[i], now);  // (every scan: "seen before our ask" needs the enemies of before)
        RjRow *r = rj_find(&RJ, lh[i]);
        if (!r || r->done) continue;
        int32_t v = 0;
        int a = rj_plan(r, ll[i], lm[i], first, now, &v);
        if (a == RJA_WAIT) {
            if (r->wait_from == now) {
                RJ.st.waited++;
                if (g_rejoinlog) LOG("[rejoin] hid=%08x waits: max HP here %d, his %d (hpscale's extra not added here yet)\n", lh[i], lm[i], r->max);
            }
        } else if (a == RJA_EXPIRED) {
            RJ.st.expired++, r->used = false;
        } else if (a == RJA_SKIP) {
            r->done = true, RJ.st.skipped_hurt++;
            if (g_rejoinlog) LOG("[rejoin] hid=%08x kept at life %d here (we had it before the ask and it was hurt here: its hits went round the room)\n", lh[i], ll[i]);
        } else if (a == RJA_SET) {
            if (NETRJ.io.set(lh[i], la[i], ll[i], v) != 1) { RJ.st.write_fail++; continue; }  // (its life changed under us: next scan)
            r->done = true, RJ.st.applied++;
            int32_t d = r->max - r->life;
            if (ll[i] - d < 1) RJ.st.clamped++;
            if (g_rejoinlog) {
                char b[16];
                LOG("[rejoin] hid=%08x life here %d -> %d (max here %d): %s had it at %d of %d, the %d damage we missed\n", lh[i], ll[i], v, lm[i],
                    es_pname(&NETES.c, r->from, b), r->life, r->max, d);
            }
        }
    }
}

// our answer to slot k's ask: our hurt enemies that we own (esync), each {hid, life, max}
static void rj_answer(int k, uint16_t nonce) {
    RjWire w[RJ_ANSWER_MAX];
    int n = 0, nl = 0;
    static uint32_t lh[64];
    static uint64_t la[64];
    static int32_t ll[64], lm[64];
    if (NETRJ.io.list) nl = NETRJ.io.list(lh, la, ll, lm, 64);
    if (nl > 64) nl = 64;
    bool es = g_net_esync && NETES.active;
    for (int i = 0; i < nl && n < RJ_ANSWER_MAX; i++) {
        if (!lh[i] || ll[i] <= 0 || lm[i] <= ll[i] || lm[i] > RJ_LIFE_MAX) continue;
        const EsEnt *e = es ? es_find(&NETES.c, lh[i]) : NULL;
        // (another player owns it: his word. s328 review L1: not the ASKER himself; his fresh claim may land before his ask, and
        // the receiver's rj_plan applies a row only to an enemy fresh since the ask / untouched there)
        if (e && e->owner >= 0 && e->owner != NETES.c.me && e->owner != (int)NET.slot[k].p.player) continue;
        w[n++] = (RjWire){lh[i], ll[i], lm[i]};
    }
    rj_send_k(k, RJO_ROWS, nonce, w, n);
    RJ.st.ans_tx++, RJ.st.ans_rows_tx += (uint32_t)n;
    if (g_rejoinlog) {
        char t[200];
        int o = 0;
        for (int i = 0; i < n && i < 6 && o < (int)sizeof t - 40; i++) o += snprintf(t + o, sizeof t - (size_t)o, "%s%08x %d/%d", i ? ", " : "", w[i].hid, w[i].life, w[i].max);
        if (!n) snprintf(t, sizeof t, "none");
        LOG("[rejoin] %s asks for the enemies we hurt (ask %u): %d sent (%s%s)%s\n", NET.slot[k].p.name, nonce, n, t, n > 6 ? ", ..." : "",
            NETRJ.io.list ? "" : " (this build has no enemy life calls)");
    }
}

// a NET_ELIFE packet from slot k (header checked by net_unpack_ex)
static void net_rejoin_recv(int k, const uint8_t *buf, int n, uint64_t now) {
    RjWire w[RJ_ANSWER_MAX];
    int op = 0, nw = 0;
    uint16_t nonce = 0;
    if (!rj_unpack(buf, n, NULL, &op, &nonce, w, &nw)) { RJ.st.bad++; return; }
    if (!g_rejoin) { RJ.st.off++; return; }  // (rejoin 0: as before this file, nothing answered or kept)
    NetPeerSlot *sl = &NET.slot[k];
    if (sl->p.st != PEER_LIVE) { RJ.st.bad++; return; }
    if (op == RJO_ASK) { RJ.st.ask_rx++, rj_answer(k, nonce); return; }
    if (!NETRJ.k[k].nonce || nonce != NETRJ.k[k].nonce || NETRJ.k[k].answered) { RJ.st.rows_late++; return; }  // (not our ask / a 2nd answer)
    NETRJ.k[k].answered = true, RJ.st.ans_rx++;
    int nn = 0;
    uint8_t from = sl->p.player;
    bool es = g_net_esync && NETES.active;
    for (int i = 0; i < nw; i++) {
        const EsEnt *e = es ? es_find(&NETES.c, w[i].hid) : NULL;
        nn += rj_on_row(&RJ, from, e && e->owner == from, &w[i], NETRJ.k[k].ask_at, now) == 2;
    }
    if (g_rejoinlog) LOG("[rejoin] %s answered (ask %u, %llu ms): %d hurt enem%s, %d new here; applied once each as it loads here\n", sl->p.name, nonce,
                         (unsigned long long)(now - NETRJ.k[k].ask_at), nw, nw == 1 ? "y" : "ies", nn);
}

// live keys: true = ours
static bool net_rejoin_live_set(const char *key, int v) {
    if (!strcmp(key, "rejoin")) {
        if (g_rejoin == (v != 0)) return true;
        g_rejoin = v != 0;
        LOG("[rejoin] %s\n", g_rejoin ? "on: after our save load / for a friend new in the room we ask for the enemies he hurt, and answer his asks"
                                       : "off (nothing asked, answered or written)");
        // (turned on mid-room: the friends here now are NOT asked: their hits already reached us, some may still wait in the
        //  pending map for an enemy not loaded here, and a snapshot would count them twice. Our next save load asks everyone.)
        for (int k = 0; g_rejoin && k < NET_MAX_PEERS; k++)
            if (NET.slot[k].used && NET.slot[k].p.st == PEER_LIVE) NETRJ.asked[NET.slot[k].p.player >> 3] |= (uint8_t)(1u << (NET.slot[k].p.player & 7));
        return true;
    }
    if (!strcmp(key, "rejoinblip")) {  // (s336 rjblip, review J2 #9)
        if (g_rejoinblip == (v != 0)) return true;
        g_rejoinblip = v != 0;
        LOG("[rejoin] a friend back after a dropout (his slot here was freed) is %s\n", g_rejoinblip ? "asked again (rejoinblip 1)" : "not asked again (as before)");
        return true;
    }
    if (!strcmp(key, "rejoinlog")) {
        if (g_rejoinlog == (v != 0)) return true;
        g_rejoinlog = v != 0;
        LOG("[rejoin] log %s\n", g_rejoinlog ? "on" : "off");
        return true;
    }
    return false;
}

static void net_rejoin_diag(void) {
    if (!g_rejoin && !RJ.st.asks && !RJ.st.ask_rx && !RJ.st.off && !RJ.st.bad) return;  // (never used: no line, as before this file)
    int rows = 0, done = 0;
    for (int i = 0; i < RJ_ROWS_MAX; i++) if (RJ.r[i].used) rows++, done += RJ.r[i].done;
    LOG("[rejoin] %s (round %u): rows %d (%d done); asks %u (tx %u), answers in %u (rows %u: new %u, dup %u, late %u, full %u); asks in %u -> answers %u "
        "(%u rows); applied %u (clamped %u, failed writes %u), kept (hurt here) %u, waited %u, expired %u; bad %u, ignored (rejoin 0) %u\n",
        g_rejoin ? "on" : "off", NETRJ.round, rows, done, RJ.st.asks, RJ.st.ask_tx, RJ.st.ans_rx, RJ.st.rows_rx, RJ.st.rows_new, RJ.st.rows_dup,
        RJ.st.rows_late, RJ.st.rows_full, RJ.st.ask_rx, RJ.st.ans_tx, RJ.st.ans_rows_tx, RJ.st.applied, RJ.st.clamped, RJ.st.write_fail,
        RJ.st.skipped_hurt, RJ.st.waited, RJ.st.expired, RJ.st.bad, RJ.st.off);
}
