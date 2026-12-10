// sora_net_objpush.h (s328 objmover): "objpush", a LAB-ONLY test aid: keeps one map object near our Link moving for N seconds
// (why + the pure part: sora_net_objpush_core.h, host test runtime/test/objpush_test.c). Included at the end of sora_net_objs.h
// (NOB, no_*). Runs from net_objs_frame next to magfake: in a room, a driven frame, not loading (inside linkpos_frame: the
// guest call needs it).
//   set objpush <s>            push the nearest pushable map object (netobjs' kinds, no_kind + a body + a HashId) within
//                              NOP_REACH_M of our Link for s seconds (1..600); 0 = stop now. The same value again while it
//                              runs = nothing (a live rewrite does not restart it).
//   objpush <s> [<hashid hex> | <actor name>]   (a live line) the same, that object / the nearest of that name; always (re)starts
//   set objpushv <cm/s> (150)   its speed round the circle;   set objpushr <cm> (100)   the circle's radius
// The push: BotW's RigidBody::setLinearVelocity(actor +0x190 body, &v, FLT_EPSILON) every frame (sora_sites.h
// rb_set_linear_velocity; the call airhold makes on ragdoll bodies), v = the circle's tangent at the set speed + a pull onto
// its point, the body's own vertical velocity kept. Woken through the wake guard first (no_wake). Nothing else is written.
// Lines: "[objpush] ..." (lab only): the start, ONE line a second (HashId, name, speed, place, netobjs' view of it, OBJS
// packets sent that second), the end with totals. EV lines (evlog 1): objpush.start / objpush.end.
#pragma once
#include "sora_net_objpush_core.h"

static int g_obj_push;                                  // live "set objpush <s>" (s328 objmover, default 0: lab only)
static int g_obj_push_v = NOP_V_DEF, g_obj_push_r = NOP_R_DEF;  // live "set objpushv <cm/s>", "set objpushr <cm>"
static struct {
    NopRun s;
    NopCmd pend;
    bool pend_go;
    char name[NOP_NAME];
    uint32_t tx_at_sec;                                 // NOB.st.tx_pkt at the last per-second line
    uint32_t starts, refused, skipped_wake, skipped_body;
} NOP;

static const char *nop_net_view(uint64_t now) {  // what netobjs makes of our object now
    for (int i = 0; i < NO_TRK_N; i++) {
        const NoTrk *t = &NOB.tk[i];
        if (t->h != NOP.s.h || t->actor != NOP.s.actor) continue;
        if (t->o.hold > 0 || now < t->o.his_until || now < t->o.quiet_until) return "a friend's (followed: not ours to send)";
        return t->o.sending ? "ours, sending" : "tracked, not sending";
    }
    return "not tracked";
}
// one guest call: RigidBody::setLinearVelocity(body, &v, eps) (the game's eps, as airhold / changeWorldState)
static bool nop_set_vel(uint64_t body, const float v[3]) {
    uint64_t fn = NOB.ss ? NOB.ss->rb_set_linear_velocity : 0;
    if (!fn || !NOB.api || !SW_HAS(NOB.api, call) || !NOB.api->in_frame()) return false;
    float g[4] = {v[0], v[1], v[2], 0};
    SwArgs a;
    memset(&a, 0, sizeof a);
    a.x[0] = body, a.x[1] = 0, a.nx = 2, a.x_scratch = 2, a.scratch = 16, a.init = g, a.init_len = sizeof g;  // (x1 = a Vec3f in the scratch)
    a.s[0] = NBE_EPS_BITS, a.nv = 1;
    SwRet r;
    return NOB.api->call(NULL, fn, &a, &r);
}
static void nop_stop(const char *why, uint64_t now) {
    if (!NOP.s.on) return;
    float m[12], p[3] = {NAN, NAN, NAN};
    bool alive = no_alive(NOP.s.actor, NOP.s.unit, NOP.s.id);
    if (alive && no_mtx(NOP.s.actor, m)) {
        p[0] = m[3], p[1] = m[7], p[2] = m[11];
        uint64_t body = no_rd64(NOP.s.actor + 0x190);
        float v[3] = {0, 0, 0};
        if (NOP.s.last_ok && now > NOP.s.last_ms && now - NOP.s.last_ms <= 500) {  // (its fall kept, the push taken away)
            float vy = (p[1] - NOP.s.last[1]) / ((float)(now - NOP.s.last_ms) / 1000.0f);
            v[1] = isfinite(vy) ? (vy > NOP_VY_UP ? NOP_VY_UP : vy < NOP_VY_DOWN ? NOP_VY_DOWN : vy) : 0;
        }
        if (no_has_body(NOP.s.actor)) nop_set_vel(body, v);
    }
    float avg = NOP.s.secs_logged ? NOP.s.sum_speed / (float)NOP.s.secs_logged : 0;
    LOG("[objpush] stop %#x %s (%s) at %.2f %.2f %.2f after %.1f s: %u frames, %u pushes (%u failed), %u of %u seconds moving >= 0.3 m/s, "
        "speed avg %.2f max %.2f m/s\n", NOP.s.h, NOP.name, why, (double)p[0], (double)p[1], (double)p[2], (double)(now - NOP.s.t0) / 1000.0,
        NOP.s.frames, NOP.s.calls, NOP.s.fails, NOP.s.secs_moving, NOP.s.secs_logged, (double)avg, (double)NOP.s.max_speed);
    EV_LOG("objpush.end", "h=%08x why=%s secs=%u moving=%u avg=%.2f max=%.2f pushes=%u", NOP.s.h, why, NOP.s.secs_logged, NOP.s.secs_moving,
           (double)avg, (double)NOP.s.max_speed, NOP.s.calls);
    memset(&NOP.s, 0, sizeof NOP.s);
    g_obj_push = 0;  // (the same "set objpush <s>" starts a new run)
}
// the pick, in the frame (the actors' walk): by HashId, by name, or the nearest pushable one within reach of L
static void nop_pick(const float L[3], uint64_t now) {
    const NopCmd *c = &NOP.pend;
    if (NOP.s.on) nop_stop("a new objpush", now);
    if (!c->secs) return;
    uint64_t fn = NOB.ss ? NOB.ss->rb_set_linear_velocity : 0;
    if (!fn || !SW_HAS(NOB.api, call) || !SW_HAS(NOB.api, actor_name)) {
        NOP.refused++, g_obj_push = 0;
        LOG("[objpush] refused: this exe has no rb_set_linear_velocity row / sw_api call (nothing pushed)\n");
        return;
    }
    uint64_t la = no_link_actor();
    int n = la ? no_all_actors(no_rd64(la + 0x68), g_no_act, NO_MAX_ACTORS) : 0;
    uint64_t best = 0;
    float bd = NOP_REACH_M, bp[3] = {0, 0, 0};
    for (int i = 0; i < n; i++) {
        uint64_t a = g_no_act[i];
        if (a == la || no_rd8(a + 0x64) == 3 || !no_has_body(a)) continue;
        uint32_t h = no_hid(a);
        if (!h || (c->h && h != c->h)) continue;
        const char *an = NOB.api->actor_name(a);
        if (c->name[0] ? (!an || strcmp(an, c->name)) : (!c->h && !no_kind(an))) continue;
        float m[12];
        if (!no_mtx(a, m)) continue;
        float p[3] = {m[3], m[7], m[11]}, d = no_d3(L, p);
        if (!(d <= bd)) continue;
        best = a, bd = d, memcpy(bp, p, sizeof bp);
        if (c->h) break;
    }
    if (!best) {
        NOP.refused++, g_obj_push = 0;
        LOG("[objpush] none found within %.0f m of our Link (%s%s; %d actors looked at)\n", (double)NOP_REACH_M,
            c->h ? "hashid" : c->name[0] ? "name " : "any pushable kind", c->name, n);
        return;
    }
    float r = (float)g_obj_push_r / 100.0f, v = (float)g_obj_push_v / 100.0f;
    nop_begin(&NOP.s, no_hid(best), best, no_rd64(best + 0x68), no_rd32(best + 0x60), bp, r, v, c->secs, now);
    const char *nm = NOB.api->actor_name(best);
    snprintf(NOP.name, sizeof NOP.name, "%s", nm && nm[0] ? nm : "?");
    NOP.tx_at_sec = NOB.st.tx_pkt, NOP.starts++, g_obj_push = c->secs;
    LOG("[objpush] start %#x %s at %.2f %.2f %.2f (%.1f m from our Link%s): round a %.2f m circle at %.2f m/s for %d s (lab only)\n",
        NOP.s.h, NOP.name, (double)bp[0], (double)bp[1], (double)bp[2], (double)bd, no_fragile(best) ? ", a breakable" : "", (double)r,
        (double)v, c->secs);
    EV_LOG("objpush.start", "h=%08x name=%s pos=%.2f,%.2f,%.2f d=%.1f secs=%d v=%.2f r=%.2f", NOP.s.h, NOP.name, (double)bp[0], (double)bp[1],
           (double)bp[2], (double)bd, c->secs, (double)v, (double)r);
}
// every driven frame in a room (net_objs_frame)
static void nop_frame(const float L[3], uint64_t now) {
    if (NOP.pend_go) NOP.pend_go = false, nop_pick(L, now);
    if (!NOP.s.on) return;
    if (!no_alive(NOP.s.actor, NOP.s.unit, NOP.s.id)) { nop_stop("it went", now); return; }
    if (nop_over(&NOP.s, now)) { nop_stop("time over", now); return; }
    float m[12];
    if (!no_mtx(NOP.s.actor, m)) return;
    float p[3] = {m[3], m[7], m[11]};
    NOP.s.frames++;
    if (!no_has_body(NOP.s.actor)) NOP.skipped_body++;
    else if (!no_wake(NOP.s.actor, "objpush")) NOP.skipped_wake++;
    else {
        float v[3];
        nop_vel(&NOP.s, p, now, v);
        if (nop_set_vel(no_rd64(NOP.s.actor + 0x190), v)) NOP.s.calls++;
        else NOP.s.fails++;
    }
    float sp, ch;
    if (nop_second(&NOP.s, p, now, &sp, &ch)) {
        uint32_t tx = NOB.st.tx_pkt - NOP.tx_at_sec;
        NOP.tx_at_sec = NOB.st.tx_pkt;
        LOG("[objpush] %#x %s t=%us: speed %.2f m/s (chord %.2f, cmd %.2f) at %.2f %.2f %.2f, %.2f m off the circle; netobjs: %s, "
            "OBJS pkts sent %u\n", NOP.s.h, NOP.name, NOP.s.secs_logged, (double)sp, (double)ch, (double)NOP.s.cmd_v, (double)p[0],
            (double)p[1], (double)p[2], (double)nop_off(&NOP.s, p, now), nop_net_view(now), tx);
    }
}
// "objpush ..." lines (sora_net.h net_live_line) -> true = ours
static bool nop_live_line(const char *ln) {
    if (strncmp(ln, "objpush ", 8)) return false;
    NopCmd c;
    if (nop_parse(ln, &c) != NOP_OK) {
        LOG("[objpush] bad line \"%.60s\" (objpush <seconds 0..%d> [<hashid hex> | <actor name>])\n", ln, NOP_MAX_S);
        return true;
    }
    NOP.pend = c, NOP.pend_go = true;  // (the walk runs in the frame)
    if (c.h) LOG("[objpush] line: %d s, hashid %#x (picked in the next driven frame in a room)\n", c.secs, c.h);
    else LOG("[objpush] line: %d s, %s (picked in the next driven frame in a room)\n", c.secs, c.name[0] ? c.name : "the nearest pushable one");
    return true;
}
static bool nop_live_set(const char *key, int v) {
    if (NO_KEYIS(key, "objpush")) {
        int s = nop_clamp(v, 0, NOP_MAX_S);
        if (s && s == g_obj_push && (NOP.s.on || NOP.pend_go)) return true;  // (a live rewrite: no restart)
        if (!s && !NOP.s.on && !NOP.pend_go) return true;
        memset(&NOP.pend, 0, sizeof NOP.pend), NOP.pend.secs = s, NOP.pend_go = true, g_obj_push = s;
        LOG("[objpush] objpush %d (%s)\n", s, s ? "LAB: the nearest pushable map object is pushed round a circle (picked in the next driven frame in a room)"
                                               : "stop");
    } else if (NO_KEYIS(key, "objpushv")) {
        int nv = nop_clamp(v, NOP_V_MIN, NOP_V_MAX);
        if (g_obj_push_v == nv) return true;
        g_obj_push_v = nv;
        LOG("[objpush] speed %d cm/s (the next start)\n", nv);
    } else if (NO_KEYIS(key, "objpushr")) {
        int nv = nop_clamp(v, NOP_R_MIN, NOP_R_MAX);
        if (g_obj_push_r == nv) return true;
        g_obj_push_r = nv;
        LOG("[objpush] circle %d cm (the next start)\n", nv);
    } else
        return false;
    return true;
}
