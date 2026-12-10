// sora_net_chestpush.h (s311 chestpush): the glue of netrecbudget / netmagjump / netmagsink (why + rules:
// sora_net_chestpush_core.h). Included by sora_net_objs.h right before no_moves_follow (uses NOB, NoTrk, no_body_to, no_warp,
// no_wake, no_mtx). Every key 0 = the calls of today, nothing read.
#pragma once
#include "sora_net_chestpush_core.h"

static int g_net_rec_budget;                            // live netrecbudget 0|1 (default 0)
static int g_net_mag_jump;                              // live netmagjump 0|1 (default 0)
static int g_net_mag_sink, g_net_mag_sink_cm = NCP_SINK_CM_DEF;  // live netmagsink 0|1 (default 0), netmagsinkcm <cm>
typedef bool (*NcpRayFn)(const float from[3], const float to[3], float hit[3], float normal[3]);
static struct {
    bool ray_bound; NcpRayFn ray;
    NcpSink sk;
    uint64_t lift_log_at;
    struct { uint32_t rec_saved, rec_refused, jump_warp, jump_step, jump_body, rays, ray_hits, lifts, capped, skipped; float lift_max; } st;
} NCPS;

// the rx check of one record (sora_net_objs.h net_objs_recv): key 0 = no_rec_take, as before
static bool ncp_take(NoTrk *t, uint64_t now, const float *ours, const float m[12], bool *stream) {
    if (!g_net_rec_budget) return no_rec_take(&t->rxn, now, ours, m, stream);
    NoRxNear old = t->rxn;
    bool was = no_rec_take(&old, now, ours, m, NULL);  // (what today's rule says: the lab's numbers only)
    bool ok = ncp_rec_take(true, &t->rxn, &t->rxb, now, ours, m, stream);
    if (ok && !was) NCPS.st.rec_saved++;
    if (!ok) NCPS.st.rec_refused++;
    return ok;
}

// one frame of a friend's Magnesis-held NON-breakable (he holds it, or let go < NO_HELD_MS ago) through its body:
// key 0 = objs_body_to to his place, as before. -> nothing (the follow goes on as today)
static void ncp_drive(NoTrk *t, uint64_t body, const float *cur_m, const float *L, uint64_t now) {
    bool held = now < t->o.his_until;
    if (!g_net_mag_jump || !held) { no_body_to(body, t->o.his_m, false); return; }
    float hp[3] = {t->o.his_m[3], t->o.his_m[7], t->o.his_m[11]}, cp[3] = {0, 0, 0}, gap = NAN;
    if (cur_m) cp[0] = cur_m[3], cp[1] = cur_m[7], cp[2] = cur_m[11], gap = no_d3(cp, hp);
    float jm = nmg_jump_m(g_net_mag_body_cm);
    bool nearby = ncp_near(L, cur_m ? cp : NULL, hp);
    int how = ncp_jump_pick(true, NCP_BODY, gap, jm, nearby);
    if (how == NCP_WARP) {
        bool own = false;
        if (no_warp(t->actor, t->o.his_m, &own)) {
            NCPS.st.jump_warp++, t->fol_jumps++, t->o.quiet_until = now + NO_QUIET_MS;
            if (t->fol_jumps == 1 && g_net_objs_log)
                LOG("[net] objs: %s %#x: netmagjump: %.2f m from his place in one frame, far from our Link: one warp (over %.2f m; more: the follow's end line)\n",
                    t->name, t->h, (double)gap, (double)jm);
            return;
        }
        how = NCP_BODY;  // (the warp refused: today's call)
    }
    if (how == NCP_STEP) {
        float to[12];
        ncp_step_to(cur_m, t->o.his_m, jm, to);
        if (no_body_to(body, to, false)) NCPS.st.jump_step++, t->fol_body++;
        if (g_magslam_log && NCPS.st.jump_step == 1)
            LOG("[net] objs: %s %#x: netmagjump: %.2f m from his place near our Link: driven %.2f m toward it this frame, no warp into us\n",
                t->name, t->h, (double)gap, (double)jm);
        return;
    }
    if (no_body_to(body, t->o.his_m, false)) NCPS.st.jump_body++;
}

// a breakable's jump (nmg_pick NMG_JUMP: netmagbody 1 + guarded, gap over netmagbodycm): -> true = done here through its body
// (near our Link: a capped step, no warp into him); false = the warp, as before (key 0, or far from our Link)
static bool ncp_brk_jump(NoTrk *t, const float *cur_m, const float *L, float gap, uint64_t now) {
    if (!g_net_mag_jump) return false;
    float hp[3] = {t->o.his_m[3], t->o.his_m[7], t->o.his_m[11]}, cp[3] = {0, 0, 0};
    if (cur_m) cp[0] = cur_m[3], cp[1] = cur_m[7], cp[2] = cur_m[11];
    float jm = nmg_jump_m(g_net_mag_body_cm);
    int how = ncp_jump_pick(true, NCP_WARP, gap, jm, ncp_near(L, cur_m ? cp : NULL, hp));
    if (how == NCP_WARP) return false;
    float to[12];
    if (how == NCP_STEP && cur_m) ncp_step_to(cur_m, t->o.his_m, jm, to);
    else memcpy(to, t->o.his_m, sizeof to);
    if (!no_wake(t->actor, "Magnesis body")) return true;  // (asleep and refused: nothing this frame, as the body path)
    uint64_t body = no_rd64(t->actor + 0x190);
    if (body && no_has_body(t->actor) && no_body_to(body, to, false)) NCPS.st.jump_step++, t->fol_body++, t->o.quiet_until = now + NO_QUIET_MS;
    if (g_magslam_log && NCPS.st.jump_step == 1)
        LOG("[net] objs: %s %#x: netmagjump: a breakable %.2f m from his place near our Link: driven %.2f m toward it, no warp into us\n",
            t->name, t->h, (double)gap, (double)jm);
    return true;
}

// once a frame after the follow (sora_net_objs.h net_objs_frame): our Link pushed under the ground skin near a friend's
// Magnesis object = put back on it. Key 0 = returns at once (nothing read).
static void ncp_sink_frame(const float L[3], uint64_t now) {
    if (!g_net_mag_sink || !L || !NOB.move) return;
    bool nearby = false;
    for (int i = 0; i < NO_TRK_N && !nearby; i++) {
        NoTrk *t = &NOB.tk[i];
        float m[12];
        if (!t->h || t->o.hold <= 0 || now >= t->o.his_until) continue;
        float hp[3] = {t->o.his_m[3], t->o.his_m[7], t->o.his_m[11]}, cp[3];
        bool have = no_mtx(t->actor, m);
        if (have) cp[0] = m[3], cp[1] = m[7], cp[2] = m[11];
        nearby = ncp_near(L, have ? cp : NULL, hp);
    }
    if (!ncp_sink_due(&NCPS.sk, now, nearby)) return;
    if (!NOB.state_word || !NOB.ragdoll || nb_why(NET.downed, NET.dead, NET.loading, NOB.state_word(), NOB.ragdoll(), false) != NBW_OK) {
        NCPS.st.skipped++;
        return;
    }
    if (!NCPS.ray_bound) NCPS.ray_bound = true, NCPS.ray = (NcpRayFn)(void *)GetProcAddress(GetModuleHandleA(NULL), "linkpos_raycast");
    if (!NCPS.ray) return;
    float a[3] = {L[0], L[1] + NCP_RAY_UP, L[2]}, b[3] = {L[0], L[1] - NCP_RAY_DOWN, L[2]}, h[3] = {0, 0, 0}, n[3] = {0, 0, 0};
    bool hit = NCPS.ray(a, b, h, n);
    NCPS.st.rays++, NCPS.st.ray_hits += hit;
    float up = ncp_sink_lift(L, hit, h[1], n[1], g_net_mag_sink_cm);
    if (up <= 0) return;
    NOB.move(0, up, 0);
    NCPS.st.lifts++;
    if (up > NCPS.st.lift_max) NCPS.st.lift_max = up;
    bool last = ncp_sink_lifted(&NCPS.sk, now);
    if (last) NCPS.st.capped++;
    LOG("[net] objs: netmagsink: our Link %.2f m under the ground at %.2f %.2f %.2f near a friend's Magnesis object: put back on it (+%.2f m; lift %d of %d)%s\n",
        (double)(h[1] - L[1]), (double)L[0], (double)L[1], (double)L[2], (double)up, NCPS.sk.lifts, NCP_MAX_LIFTS,
        last ? ": no more lifts until it is gone from near us" : "");
}

static void ncp_diag(void) {
    LOG("[net] objs: (s311 chestpush) netrecbudget %d: records taken that the old time rule refused %u, refused %u; netmagjump %d (cap %d cm): "
        "warps far from our Link %u, capped steps near it %u, plain body frames %u; netmagsink %d (%d cm): rays %u (hits %u), lifts %u (biggest %.2f m), "
        "contacts capped %u, skipped (down / event / ragdoll) %u\n", g_net_rec_budget, NCPS.st.rec_saved, NCPS.st.rec_refused, g_net_mag_jump,
        g_net_mag_body_cm, NCPS.st.jump_warp, NCPS.st.jump_step, NCPS.st.jump_body, g_net_mag_sink, ncp_sink_cm(g_net_mag_sink_cm), NCPS.st.rays,
        NCPS.st.ray_hits, NCPS.st.lifts, (double)NCPS.st.lift_max, NCPS.st.capped, NCPS.st.skipped);
}

// live keys -> true = taken here
static bool ncp_key(const char *key, int v) {
    if (!strcmp(key, "netrecbudget")) {
        if (g_net_rec_budget == (v != 0)) return true;
        g_net_rec_budget = v != 0;
        LOG("[net] objs: netrecbudget %d (%s)\n", g_net_rec_budget, g_net_rec_budget
            ? "a friend's records that come bunched in one frame are taken while their steps fit a 10 m budget (refilled at 200 m/s)"
            : "off: one record of an object a frame, as before (0 ms since the last = 0 m allowed)");
    } else if (!strcmp(key, "netmagjump")) {
        if (g_net_mag_jump == (v != 0)) return true;
        g_net_mag_jump = v != 0;
        LOG("[net] objs: netmagjump %d (%s)\n", g_net_mag_jump, g_net_mag_jump
            ? "a friend's Magnesis object more than netmagbodycm from his place: one warp far from our Link, a capped step through its body near it"
            : "off: a chest / metal object takes any gap through its body, a breakable's jump is a warp (as before)");
    } else if (!strcmp(key, "netmagsink")) {
        if (g_net_mag_sink == (v != 0)) return true;
        g_net_mag_sink = v != 0;
        memset(&NCPS.sk, 0, sizeof NCPS.sk);
        LOG("[net] objs: netmagsink %d (%s)\n", g_net_mag_sink, g_net_mag_sink
            ? "near a friend's Magnesis object, our Link found under the ground (a ground ray from 1 m above his feet) is put back on it"
            : "off: nothing read (as before)");
    } else if (!strcmp(key, "netmagsinkcm")) {
        int nv = ncp_sink_cm(v);
        if (g_net_mag_sink_cm == nv) return true;
        g_net_mag_sink_cm = nv;
        LOG("[net] objs: netmagsinkcm %d: our Link more than %d cm under the ground near a friend's Magnesis object = put back\n", nv, nv);
    } else
        return false;
    return true;
}
