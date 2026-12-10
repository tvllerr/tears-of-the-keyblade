// s326 handover (research recon/s325/S325_HELPER_MPRESEARCH.md #2 + #4): the owner hand-over hysteresis and the puppet lag
// smoothing of sora_net_esync.h. CORE only (pure C, time passed in, host-tested by runtime/test/eshyst_test.c); included by
// sora_net_esync.h after its types. The glue half (live keys, the lab packet knob, the log lines) is sora_net_eshyst_glue.h.
//
// ownhyst (live `set ownhyst 1`, default 0 = es_elect exactly as before). Already there before s326 (es_elect): the nearest
// player owns; another one takes it as "closer" only when ES_HANDOVER_M (5 m) closer for ES_HANDOVER_MS (1 s) in a row, by the
// s180 two-phase claim; the owner's own hits keep "closer" claims off (eshit HELD); a gone owner (BYE / slot freed) is claimed at
// once by the nearest other player, a silent one after ES_STALE_MS. ownhyst adds, for the "closer" claim only:
//   margin / dwell as live keys (ownhystm / ownhystms; defaults = today's 5 m / 1 s),
//   COOL: no "closer" claim within ESH_COOL_MS of the enemy's last owner change (any reason): one enemy between two players
//         cannot ping-pong faster than COOL + dwell,
//   ATTACK: no "closer" claim while the owner's newest samples say its attack sensor is on (NESF_SENSOR, bit 0 of the
//         sample's flags: LoK's exe sets it while an attack sensor is on; Tears sets it while the owner's verb is an attack verb,
//         ownhyst on only) or was within ESH_ATK_MS; the dwell starts after,
//   LAG (`set ownlag 1`, needs ownhyst): with 3+ players, the owner's SNAPs reach us with loss >= ESH_LAG_BAD permille while
//         another friend's reach us with <= ESH_LAG_GOOD (so it is HIS link, not ours), we are the nearest player but him and
//         not farther than him + the margin: we claim it as "laggy owner" after the dwell (COOL and ATTACK hold too). A player
//         whose every friend looks bad (his own link) makes no "closer" claim while ownlag is on (3+ players). No per-peer RTT
//         exists in the net core (the room clock measures the leader only): loss is the measure (GUESS: a fair stand-in).
//   PIN (hook, no key: EsCtx.owner_pin, NULL = none): owner_pin(hid) -> a player id that must own it (bosses later, tcoopboss),
//         -1 = the normal rules. The pinned player claims it at once; nobody else makes closer / laggy / hit claims of it while
//         that owner is fresh; a pinned player not in the list (or away) = the normal rules.
// netsmooth (live `set netsmooth 1`, default 0 = es_target exactly as before: 3 samples by arrival time, render ES_INTERP_MS
// behind, hold past the newest):
//   ESS_SMN samples kept, stamped on a SMOOTHED clock (ess_ts: the sender's 50 ms cadence, pulled ESS_TS_GAIN toward each
//   arrival) so network jitter does not shake the puppet; render ESS_INTERP_MS (2 samples) behind; past the newest sample
//   go on along the last velocity for at most ESS_EXTRAP_MS, then hold there. Never extrapolated: a sample pair moving up /
//   down faster than ESS_VY_MAX (flyers, jumps, falls) and an enemy the no_extrap hook names (Tears: flyers / rollers by name).
// The puppet metric (always counted, logged only with `set netsmoothlog 1`): per puppet frame the target's speed change
// |dv| (m/s), stalls (it stopped while it was moving), jumps (> ESS_JUMP_M in one frame) and the target mode (interp /
// extrap / hold / before the oldest sample).
#pragma once
#include <math.h>
_Static_assert(sizeof(((EsEnt *)0)->sm) / sizeof(((EsEnt *)0)->sm[0]) == 8, "EsEnt.sm = ESS_SMN");

#define ESH_MARGIN_M 5.0f   // GUESS (= ES_HANDOVER_M): ownhystm default
#define ESH_DWELL_MS 1000   // GUESS (= ES_HANDOVER_MS): ownhystms default
#define ESH_COOL_MS 6000    // GUESS: ownhystcool default (today's ES_RECLAIM_MS 3 s ban + the dwell already space hand-overs ~4-6 s)
#define ESH_ATK_MS 800      // GUESS: an attack's recovery after its sensor went off
#define ESH_LAG_BAD 200     // GUESS: permille of his SNAPs lost on the way to us = a laggy owner
#define ESH_LAG_GOOD 50     // GUESS: a friend whose loss is this low = our own link is fine
#define ESH_LOSS_WIN_MS 5000
#define ESH_M_MIN 1.0f
#define ESH_M_MAX 30.0f
#define ESH_MS_MIN 100
#define ESH_MS_MAX 10000
#define ESH_COOL_MAX 60000

#define ESS_SMN 8           // samples kept with netsmooth (400 ms at 20 Hz)
#define ESS_INTERP_MS 100   // (= ES_INTERP_MS: two samples at 20 Hz, the research's buffer)
#define ESS_EXTRAP_MS 150   // GUESS (research: <= ~150 ms)
#define ESS_VY_MAX 1.5f     // GUESS m/s
#define ESS_TS_GAIN 0.1f
#define ESS_TS_RESET_MS 250
#define ESS_GAP_MS 1000     // arrivals further apart than this start the smoothed clock over
#define ESS_JUMP_M 0.5f     // metric: a target step longer than this in one frame
#define ESS_MOVE_MPS 0.5f   // metric: "was moving"

enum { ESS_M_NONE = 0, ESS_M_INTERP, ESS_M_EXTRAP, ESS_M_HOLD, ESS_M_BEFORE };
enum { ESH_B_NONE = 0, ESH_B_COOL, ESH_B_ATK, ESH_B_MYLINK };

// ---- loss of one friend's SNAPs (the glue keeps one per slot; = sora_dbgcoop_core.h dbc_loss_step's estimate) ----
typedef struct { bool have; uint16_t seq0; uint32_t fresh0; uint64_t t0, join; int last; } EshLoss;
static inline int esh_loss_step(EshLoss *L, uint64_t join, uint16_t seq, uint32_t fresh, uint64_t now) {
    if (!L->have || L->join != join) {
        L->have = true, L->join = join, L->seq0 = seq, L->fresh0 = fresh, L->t0 = now, L->last = -1;
        return -1;
    }
    if (now - L->t0 < ESH_LOSS_WIN_MS) return L->last;
    uint32_t sent = (uint16_t)(seq - L->seq0), got = fresh - L->fresh0;
    if (sent > ESH_LOSS_WIN_MS / 10u || sent < 20) L->last = -1;   // (his copy restarted / loading or gone)
    else L->last = got >= sent ? 0 : (int)((sent - got) * 1000u / sent);
    L->seq0 = seq, L->fresh0 = fresh, L->t0 = now;
    return L->last;
}

static inline float esh_margin(const EsCtx *c) { return c->hyst_m > 0 ? c->hyst_m : ESH_MARGIN_M; }
static inline uint32_t esh_dwell(const EsCtx *c) { return c->hyst_ms ? c->hyst_ms : ESH_DWELL_MS; }
static inline uint32_t esh_cool(const EsCtx *c) { return c->hyst_cool >= 0 ? (uint32_t)c->hyst_cool : ESH_COOL_MS; }

// our own link looks bad: 2+ friends known and every one of them over ESH_LAG_BAD (ownlag only)
static inline bool esh_my_link_bad(const EsCtx *c) {
    int known = 0, bad = 0;
    for (int i = 0; i < c->np; i++) {
        if (c->pl[i].id == c->me || c->pl[i].loss < 0) continue;
        known++, bad += c->pl[i].loss >= ESH_LAG_BAD;
    }
    return known >= 2 && bad == known;
}
// a "laggy owner" claim may start (ownlag): see the head of this file. cur = the owner's index in pl, m = the margin
static inline bool esh_lag_ok(const EsCtx *c, const EsEnt *e, int cur, float m) {
    if (c->np < 3 || cur < 0 || c->pl[cur].loss < ESH_LAG_BAD) return false;
    bool good = false;
    for (int i = 0; i < c->np; i++)
        if (i != cur && c->pl[i].id != c->me && c->pl[i].loss >= 0 && c->pl[i].loss <= ESH_LAG_GOOD) good = true;
    if (!good) return false;
    int n = es_nearest(c, e->pos, c->pl[cur].id);
    if (n < 0 || c->pl[n].id != c->me) return false;
    float dcur = c->pl[cur].away ? INFINITY : es_dist(c->pl[cur].pos, e->pos);
    return es_dist(c->pl[n].pos, e->pos) <= dcur + m;
}
// why a closer / laggy claim must wait now (ESH_B_*), ownhyst on
static inline int esh_block(const EsCtx *c, const EsEnt *e, uint64_t now) {
    if (e->own_ms && es_age(now, e->own_ms) < esh_cool(c)) return ESH_B_COOL;
    if (e->atk_ms && es_age(now, e->atk_ms) < ESH_ATK_MS) return ESH_B_ATK;
    return ESH_B_NONE;
}

static void es_assign(EsCtx *c, EsEnt *e, int idx, const char *why, uint64_t now);
static void es_claim(EsCtx *c, EsEnt *e, const char *why, uint64_t now);
static bool es_banned(const EsEnt *e, uint64_t now);
// a claim held by ownhyst: counted once per block, one line with ownhystlog
static inline void esh_note_block(EsCtx *c, EsEnt *e, int b, uint64_t now) {
    if (e->hyst_blk == b) return;
    e->hyst_blk = (uint8_t)b;
    if (b == ESH_B_COOL) c->st.hy_cool++;
    else if (b == ESH_B_ATK) c->st.hy_atk++;
    else c->st.hy_mylink++;
    char b1[16];
    if (c->hlog)
        ES_LOG("[esync] hid=%08x hand-over to me held (%s): owner %s\n", e->hid,
               b == ESH_B_COOL ? "it changed owner lately" : b == ESH_B_ATK ? "it is mid-attack" : "my own link looks bad", es_pname(c, e->owner, b1));
    (void)now;
}
// PIN hook step (es_elect, owner_pin set): true = decided here (es_elect stops), false = the normal rules
static inline bool esh_pin_step(EsCtx *c, EsEnt *e, uint64_t now) {
    int pin = c->owner_pin(e->hid), pi = pin >= 0 ? es_pidx(c, pin) : -1;
    if (pi < 0 || c->pl[pi].away) return false;           // (not pinned / the pinned player is not here: as before)
    bool fresh = e->owner >= 0 && es_pidx(c, e->owner) >= 0 && es_age(now, e->alive_ms) <= es_stale_ms(c, e);  // (s328 esynctier: a lax owner waits longer; 0 = ES_STALE_MS)
    e->cand = -1;
    if (pin == c->me) {
        if (e->owner == c->me) return true;
        if (!e->local || es_banned(e, now)) return e->owner >= 0;  // (we could not send it: wait)
        c->st.hy_pin++;
        if (e->owner < 0) es_assign(c, e, pi, " (pinned)", now);
        else es_claim(c, e, " (pinned: claim)", now);
        return true;
    }
    if (e->owner < 0) { es_assign(c, e, pi, " (pinned)", now); return true; }
    return e->owner == c->me || fresh;                     // (his to take: nobody else claims; a silent owner = the stale rules)
}

// ---- netsmooth ----
// the smoothed stamp of a sample that arrived at `at` (prev_* = the newest kept sample's; have = there is one)
static inline uint64_t ess_ts(uint64_t prev_ts, uint64_t prev_at, bool have, uint64_t at) {
    if (!have || at < prev_at || at - prev_at > ESS_GAP_MS) return at;
    double d = (double)at - (double)prev_ts;
    int n = (int)floor(d / ES_SEND_MS + 0.5);
    if (n < 1) n = 1;
    double ex = (double)prev_ts + (double)n * ES_SEND_MS;
    double ts = ex + ESS_TS_GAIN * ((double)at - ex);
    if (fabs((double)at - ts) > ESS_TS_RESET_MS || ts < 0) return at;
    return (uint64_t)(ts + 0.5);
}
// keep a sample: cap = 3 (today) or ESS_SMN; ts = its stamp (today: the arrival)
static inline void ess_push(EsEnt *e, const EsState *s, uint64_t now, int cap, uint64_t ts) {
    if (cap > ESS_SMN) cap = ESS_SMN;
    while (e->nsm >= cap) memmove(e->sm, e->sm + 1, sizeof e->sm[0] * (size_t)(e->nsm - 1)), e->nsm--;
    e->sm[e->nsm].at = now, e->sm[e->nsm].ts = ts, e->sm[e->nsm].s = *s, e->nsm++;
    e->pos[0] = s->pos[0], e->pos[1] = s->pos[1], e->pos[2] = s->pos[2], e->have_pos = true;
}
// the mode es_target (today's) is in, for the metric only
static inline int ess_mode_plain(const EsEnt *e, uint64_t now) {
    if (e->nsm <= 0) return ESS_M_NONE;
    uint64_t r = now > ES_INTERP_MS ? now - ES_INTERP_MS : 0;
    int i = -1;
    for (int k = 0; k < e->nsm; k++) if (e->sm[k].at <= r) i = k;
    return i < 0 ? ESS_M_BEFORE : i + 1 < e->nsm ? ESS_M_INTERP : ESS_M_HOLD;
}
// the pose a puppet should have `now` with netsmooth (stamps = ts). can = extrapolation allowed for this enemy (no_extrap hook)
static inline bool ess_target(const EsEnt *e, uint64_t now, bool can, EsState *out, int *mode) {
    *mode = ESS_M_NONE;
    if (e->nsm <= 0) return false;
    uint64_t r = now > ESS_INTERP_MS ? now - ESS_INTERP_MS : 0;
    int i = -1;
    for (int k = 0; k < e->nsm; k++) if (e->sm[k].ts <= r) i = k;
    if (i < 0) { *out = e->sm[0].s, *mode = ESS_M_BEFORE; return true; }
    const EsState *a = &e->sm[i].s;
    *out = *a;
    uint64_t el = r - e->sm[i].ts;
    if (i + 1 < e->nsm) {
        const EsState *b = &e->sm[i + 1].s;
        uint64_t span = e->sm[i + 1].ts - e->sm[i].ts;
        float t = span ? (float)el / (float)span : 1.0f;
        if (t > 1) t = 1;
        for (int k = 0; k < 3; k++) out->pos[k] = a->pos[k] + (b->pos[k] - a->pos[k]) * t;
        double dy = fmod((double)b->yaw - (double)a->yaw, 2.0 * 3.14159265358979);
        if (dy > 3.14159265358979) dy -= 2.0 * 3.14159265358979;
        else if (dy < -3.14159265358979) dy += 2.0 * 3.14159265358979;
        out->yaw = (float)(a->yaw + dy * t);
        *mode = ESS_M_INTERP;
    } else {
        *mode = ESS_M_HOLD;
        if (can && i >= 1) {   // past the newest: along the last velocity, at most ESS_EXTRAP_MS, then hold there
            const EsState *p = &e->sm[i - 1].s;
            uint64_t span = e->sm[i].ts - e->sm[i - 1].ts;
            if (span >= 20 && span <= 4 * ES_SEND_MS) {
                float s = (float)span / 1000.0f, vy = (a->pos[1] - p->pos[1]) / s;
                if (fabsf(vy) <= ESS_VY_MAX) {
                    uint64_t x = el < ESS_EXTRAP_MS ? el : ESS_EXTRAP_MS;
                    float f = (float)x / (float)span;
                    for (int k = 0; k < 3; k++) out->pos[k] = a->pos[k] + (a->pos[k] - p->pos[k]) * f;
                    if (el <= ESS_EXTRAP_MS) *mode = ESS_M_EXTRAP;
                }
            }
        }
        if (el > ES_HOLD_MS) el = ES_HOLD_MS;
    }
    if (a->frame != 0.0f) out->frame = a->frame + (float)el * ES_ANIM_FPS / 1000.0f;
    return true;
}
// the metric, one puppet frame with target p at `now`, mode = ESS_M_*
static inline void ess_metric(EsSmoothSt *st, EsEnt *e, const float p[3], uint64_t now, int mode) {
    if (mode >= ESS_M_INTERP && mode <= ESS_M_BEFORE) st->mode[mode]++;
    st->frames++;
    float dt = e->m_ok ? (float)es_age(now, e->m_at) / 1000.0f : 0;
    if (!e->m_ok || dt <= 0 || dt > 0.25f) {
        memcpy(e->m_p, p, sizeof e->m_p), memset(e->m_v, 0, sizeof e->m_v), e->m_at = now, e->m_ok = true;
        return;
    }
    float v[3], dv = 0, step = 0;
    for (int k = 0; k < 3; k++) {
        float d = p[k] - e->m_p[k];
        v[k] = d / dt, step += d * d;
        dv += (v[k] - e->m_v[k]) * (v[k] - e->m_v[k]);
    }
    dv = sqrtf(dv), step = sqrtf(step);
    float was = sqrtf(e->m_v[0] * e->m_v[0] + e->m_v[1] * e->m_v[1] + e->m_v[2] * e->m_v[2]);
    if (isfinite(dv)) {
        st->dv_sum += dv, st->dv_n++;
        if (dv > st->dv_max) st->dv_max = dv;
    }
    if (step < 1e-4f && was > ESS_MOVE_MPS) st->stalls++;
    if (step > ESS_JUMP_M) st->jumps++;
    memcpy(e->m_p, p, sizeof e->m_p), memcpy(e->m_v, v, sizeof e->m_v), e->m_at = now;
}
