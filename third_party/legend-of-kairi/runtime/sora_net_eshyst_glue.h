// s326 handover: the GLUE half of sora_net_eshyst.h (included by sora_net_esync.h inside NET_ESYNC_GLUE, after NETES).
// Live keys (each `set <key> <v>`, one log line on a change; Tears: TOTK_SORA_NET_SET=<key>=<v>):
//   ownhyst 0|1      the hand-over hysteresis (COOL / ATTACK / margin + dwell keys), default 0 = es_elect exactly as before
//   ownhystm <m>     its margin, default ESH_MARGIN_M (5)      ownhystms <ms>  its dwell, default ESH_DWELL_MS (1000)
//   ownhystcool <ms> its COOL, default ESH_COOL_MS (6000)      ownlag 0|1      the "laggy owner" claim (needs ownhyst), default 0
//   ownhystlog 0|1   per-event lines (a held claim) + one line a minute: owner changes, claims by kind, holds
//   netsmooth 0|1    the puppet smoothing, default 0 = es_target exactly as before
//   netsmoothlog 0|1 the puppet metric every 10 s (counted with netsmooth on or off: the A / B of a lab)
//   eslabdrop <permille> / eslabjit <ms>   LAB ONLY (never in a player's setup): incoming NET_ESYNC packets are dropped with
//                    that chance / held 0..ms (in order: a slow link, never reordered) before es_on_recv sees them. 0 / 0 = as before.
#pragma once

// (s328: ownhyst + netsmooth default ON after the 5b PASS: LoK lab h2r1310 10/10 rules, Tears h1off/h1on; ownlag stays off)
static bool g_net_ownhyst = true, g_net_ownlag, g_net_ownhystlog, g_net_netsmooth = true, g_net_netsmoothlog;
static int g_net_ownhystm = (int)ESH_MARGIN_M, g_net_ownhystms = ESH_DWELL_MS, g_net_ownhystcool = ESH_COOL_MS;
static int g_net_eslabdrop, g_net_eslabjit;

static EshLoss g_esh_loss[NET_MAX_PEERS];
// his SNAP loss as seen here (permille, -1 = not known), for EsPlayer.loss
static int16_t esh_slot_loss(int k, uint64_t now) {
    const NetPeerSlot *sl = &NET.slot[k];
    return (int16_t)esh_loss_step(&g_esh_loss[k], sl->joined_ms, sl->p.last_seq, sl->st.snap - sl->st.stale, now);
}

// the keys into the context (every tick)
static void esh_glue_ctx(EsCtx *c) {
    c->hyst_on = g_net_ownhyst, c->lag_on = g_net_ownlag, c->hlog = g_net_ownhystlog, c->smooth_on = g_net_netsmooth;
    c->hyst_m = (float)g_net_ownhystm, c->hyst_ms = (uint32_t)g_net_ownhystms, c->hyst_cool = g_net_ownhystcool;
}

// ---- the lab knob ----
#define ESL_Q 64
static struct {
    int n;
    struct { uint64_t at; int k; uint8_t pl; int len; uint8_t b[NET_ESYNC_C_PKT]; } q[ESL_Q];
    uint64_t last;
    uint32_t rng, dropped, held, full;
} ESL;
static uint32_t esl_rand(uint64_t now) {
    if (!ESL.rng) ESL.rng = (uint32_t)(now * 2654435761u) | 1u;
    ESL.rng ^= ESL.rng << 13, ESL.rng ^= ESL.rng >> 17, ESL.rng ^= ESL.rng << 5;
    return ESL.rng;
}
// true = the lab took the packet (dropped or held)
static bool esl_intercept(int k, const uint8_t *buf, int n, uint64_t now) {
    if (g_net_eslabdrop <= 0 && g_net_eslabjit <= 0) return false;
    if (g_net_eslabdrop > 0 && (int)(esl_rand(now) % 1000u) < g_net_eslabdrop) { ESL.dropped++; return true; }
    if (g_net_eslabjit <= 0 || n > NET_ESYNC_C_PKT || n < 5) return false;
    if (ESL.n >= ESL_Q) { ESL.full++; return false; }
    uint64_t at = now + esl_rand(now) % (uint32_t)(g_net_eslabjit + 1);
    if (at < ESL.last) at = ESL.last;  // (in order: a slow link, never reordered)
    ESL.last = at;
    ESL.q[ESL.n].at = at, ESL.q[ESL.n].k = k, ESL.q[ESL.n].pl = buf[4], ESL.q[ESL.n].len = n, memcpy(ESL.q[ESL.n].b, buf, (size_t)n), ESL.n++;
    ESL.held++;
    return true;
}
static void net_esync_recv_in(int k, const uint8_t *buf, int n, uint64_t now);
static void esl_deliver(uint64_t now) {
    int i = 0;
    while (i < ESL.n && ESL.q[i].at <= now) {
        int k = ESL.q[i].k;
        if (k >= 0 && k < NET_MAX_PEERS && NET.slot[k].used && NET.slot[k].p.player == ESL.q[i].pl) net_esync_recv_in(k, ESL.q[i].b, ESL.q[i].len, now);
        i++;
    }
    if (i) memmove(ESL.q, ESL.q + i, sizeof ESL.q[0] * (size_t)(ESL.n - i)), ESL.n -= i;
}

// the live keys (sora_net.h net_live_set asks here). true = ours
static bool es_hyst_live_set(const char *key, int v) {
    bool *b = !strcmp(key, "ownhyst") ? &g_net_ownhyst : !strcmp(key, "ownlag") ? &g_net_ownlag : !strcmp(key, "ownhystlog") ? &g_net_ownhystlog
            : !strcmp(key, "netsmooth") ? &g_net_netsmooth : !strcmp(key, "netsmoothlog") ? &g_net_netsmoothlog : NULL;
    if (b) {
        if (*b == (v != 0)) return true;
        *b = v != 0;
        if (b == &g_net_ownhyst)
            LOG("[esync] ownhyst %s\n", *b ? "on: a \"closer\" hand-over also waits out a recent owner change (ownhystcool) and the enemy's attack"
                                          : "off: hand-overs as before (5 m closer for 1 s)");
        else if (b == &g_net_ownlag) LOG("[esync] ownlag %s\n", *b ? "on (with ownhyst, 3+ players): a laggy owner's enemies go to the nearest friend with a good link" : "off");
        else if (b == &g_net_netsmooth)
            LOG("[esync] netsmooth %s\n", *b ? "on: puppets on a smoothed clock, 8 samples, short extrapolation (150 ms) then hold" : "off: puppets as before (3 samples, hold)");
        else LOG("[esync] %s %s\n", key, *b ? "on" : "off");
        return true;
    }
    int *iv = NULL, lo = 0, hi = 0;
    if (!strcmp(key, "ownhystm")) iv = &g_net_ownhystm, lo = (int)ESH_M_MIN, hi = (int)ESH_M_MAX;
    else if (!strcmp(key, "ownhystms")) iv = &g_net_ownhystms, lo = ESH_MS_MIN, hi = ESH_MS_MAX;
    else if (!strcmp(key, "ownhystcool")) iv = &g_net_ownhystcool, lo = 0, hi = ESH_COOL_MAX;
    else if (!strcmp(key, "eslabdrop")) iv = &g_net_eslabdrop, lo = 0, hi = 1000;
    else if (!strcmp(key, "eslabjit")) iv = &g_net_eslabjit, lo = 0, hi = 2000;
    if (!iv) return false;
    int x = v < lo ? lo : v > hi ? hi : v;
    if (*iv == x) return true;
    *iv = x;
    LOG("[esync] %s %d%s%s\n", key, x, x != v ? " (clamped)" : "", iv == &g_net_eslabdrop || iv == &g_net_eslabjit ? " (LAB: incoming enemy samples dropped / held)" : "");
    if (iv == &g_net_eslabjit && !x) ESL.n = 0;
    return true;
}

// the minute line (ownhystlog) and the 10 s metric line (netsmoothlog)
static void esh_glue_lines(EsCtx *c, uint64_t now) {
    static uint64_t next_h, next_s;
    static EsStats l;
    if (g_net_ownhystlog && now >= next_h) {
        if (next_h)
            LOG("[esync] hand-over 60 s (ownhyst %s, margin %d m, dwell %d ms, cool %d ms, ownlag %s): owner changes %u (claims: closer %u, laggy %u, pinned %u, "
                "stale %u, hit %u; yields %u); held: cool %u, attack %u, own link %u; closer held by the owner's hits %u\n",
                g_net_ownhyst ? "on" : "off", g_net_ownhystm, g_net_ownhystms, g_net_ownhystcool, g_net_ownlag ? "on" : "off", c->st.handovers - l.handovers,
                c->st.hy_closer - l.hy_closer, c->st.hy_lag - l.hy_lag, c->st.hy_pin - l.hy_pin, c->st.stale - l.stale, c->st.hit_claims - l.hit_claims,
                c->st.claim_yield - l.claim_yield, c->st.hy_cool - l.hy_cool, c->st.hy_atk - l.hy_atk, c->st.hy_mylink - l.hy_mylink, c->st.closer_blocked - l.closer_blocked);
        next_h = now + 60000, l = c->st;
    }
    if (g_net_netsmoothlog && now >= next_s) {
        const EsSmoothSt *m = &c->sm_st;
        if (next_s && m->frames)
            LOG("[esync] smooth 10 s (netsmooth %s): puppet frames %u (interp %u, extrap %u, hold %u, before %u), speed change mean %.2f max %.1f m/s, "
                "stalls %u, jumps %u; lab dropped %u held %u\n", g_net_netsmooth ? "on" : "off", m->frames, m->mode[ESS_M_INTERP], m->mode[ESS_M_EXTRAP],
                m->mode[ESS_M_HOLD], m->mode[ESS_M_BEFORE], m->dv_n ? m->dv_sum / m->dv_n : 0.0, (double)m->dv_max, m->stalls, m->jumps, ESL.dropped, ESL.held);
        memset(&c->sm_st, 0, sizeof c->sm_st);
        next_s = now + 10000;
    }
}
