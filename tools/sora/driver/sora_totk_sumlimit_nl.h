// Sora in TotK, s321 s2: Peter Pan's summon Limit "Never Land" (KH2 cmd 468; 470 The Flying Boy / 471 Tiny Fairy / 479 Journey's End /
// 482 Stop), a port of Legend of Kairi (sw-a41) runtime/sora_summon_nl.h. Included from sora_totk_sumlimit.h.
// KH2 truth (LoK's notes, recon/S139_HELPER_NEVERLAND.md; Peter's object script P_EX330 bdx): 468 = Peter attached to Sora, Sora 253 +
// Peter 211 loop, se 595042 (no intro); 470 / 471 = Sora 255 + Peter 212 (470 = hit group 4: atkp 1225 / 860, 471 = group 2: 1573 /
// 855); 479 = se 595043, Sora 256 + Peter 213, then the Limit ends; 482 = Stop. Slots set every frame: slot 1 <- 470, slot 0 <- 471,
// slot 2 <- 482; after 8 moves slots 1 and 0 carry 479. Sora 255 re-opens the commands from f40; the Limit clock is paused in Sora 255
// f0..32 (mset range 45). Hover: the offset Peter - target shrinks x0.95 / f while >= 200 cm, turns 0.01745 rad / f, height 150 + 0.1 / f
// up to 300; the pull attack 1574 (radius 300); no target = a random point 400..800 cm away. Hits: 1573 -> prize 128, 1225 -> prize 127.
// From the bake (Q-C): cmd 468 Cost / Time, every atkp row's Power / EnemyReaction / KnockbackStrength1 / 2 (1225, 860, 1573, 855, 1227,
// 1733, 1574). In code: the window FRAMES (sora_totk_sumlimit.h NL_W_*, host-checked against the motion bake) and the bdx numbers above.
// Tears: Sora's flight = Link's velocity this update (sl_vel_add -> sora_totk_set_velocity after move.h, so TotK's walls / ledges stop
// it, LoK nl_move through sora.c's ground step); the lift is drawn on Sora's call actor only (LoK nl_call_adj): Link stays on the ground.
// (The S2 plan's "set_velocity_y" is NOT used: LoK never lifts the body.) LoK GUESSes kept: take-off 5 cm / f, hit reach 350 cm, the
// drops HP small x1 / munny small x2, the wander numbers, the orbit's turn direction.
#pragma once

#define NL_PAUSE_END 32.0f
#define NL_MOVES_FOR_END 8
#define NL_ORBIT_MIN_CM 200.0f
#define NL_SHRINK 0.95f
#define NL_ORBIT_RAD 0.01745299994945526f
#define NL_H0 150.0f
#define NL_H_STEP 0.1f
#define NL_H_MAX 300.0f
#define NL_TAKEOFF_CM_F 5.0f
#define NL_PULL_R_CM 300.0f
#define NL_PULL_H_CM 350.0f
#define NL_HIT_R_CM 350.0f
#define NL_HIT_DY_CM 600.0f
#define NL_SPEED_CM 35.0f
#define NL_WANDER_CM 6.0f
#define NL_WANDER_FRAMES 150.0f
#define NL_GRP_470 4
#define NL_SORA_IDLE 253
#define NL_SORA_MOVE 255
#define NL_SORA_END 256

static struct {
    int log;
    int st;                 // 0 off, 2 the Limit (no intro)
    int req, cmd_req;
    float time, gauge_spent;
    int cur, uses;
    bool done;
    float u[3];             // the flying unit (world)
    float lift, hover, face;
    float start[3], wander[3], wander_t;
    bool has_wander;
    uint64_t tgt;
    uint64_t pulled[16];
    int npulled;
    float root_y;
    int n_hits, n_moves;
} NL;
#define NLOG(...) do { if (NL.log) LOG(__VA_ARGS__); } while (0)

static int nl_st(void) { return NL.st; }
static int nl_slot_cmd(int slot) {
    bool fin = NL.uses >= NL_MOVES_FOR_END;
    return slot == 1 ? (fin ? 479 : 470) : slot == 0 ? (fin ? 479 : 471) : 482;
}
static int nl_label(int cmd) { return cmd == 470 ? 60 : cmd == 471 ? 61 : cmd == 479 ? 62 : 63; }   // cmd.bin labels
static float nl_sora_frames(int slot, float dflt) { const Mot *m = sm_cmot(slot); return m && m->frames ? (float)m->frames : dflt; }

static const char *nl_gate(void) {
    if (!SMD()->neverland) return "this summon has no Never Land Limit";
    if (SL.loaded < 0) return "the bake was not read (cmd.json / atkp.json / sstm.json)";
    if (SM.st != SM_ACTIVE) return "Peter Pan is not out and ready";
    if (NL.st) return "Never Land is already running";
    if (SM.hold || SM.call_on || SM.hidden) return "Sora is in the call / hidden";
    if (!(SM.t > 0)) return "the summon gauge is empty (KH2: the Limit is offered while the gauge > 0)";
    if (!SL.ground) return "Sora is not free on the ground";
    if (sl_plimit()) return "a party Limit is running";
    return NULL;
}
static bool nl_can(void) { sl_load(); return nl_gate() == NULL; }
static void nl_request(void) { NL.req = 1; }

static bool nl_cmd_ok(int cmd) {
    if (NL.st != 2 || NL.done || NL.time <= 0) return false;
    if (cmd == 482) return NL.cur != 479;
    if (cmd == 479) return NL.uses >= NL_MOVES_FOR_END && NL.cur != 479;
    if (cmd != 470 && cmd != 471) return false;
    if (NL.uses >= NL_MOVES_FOR_END) return false;
    if (NL.cur == 0) return true;
    return (NL.cur == 470 || NL.cur == 471) && SM.cslot == NL_SORA_MOVE && SM.cclock >= 40.0f;   // (mset: 255 re-opens group 468 from f40)
}
static void nl_abort(const char *why) {
    if (NL.st) LOG("[summon] nl abort/end (%s)", why);
    NL.st = 0, NL.req = 0, NL.cmd_req = 0, NL.cur = 0, NL.done = false;
}
static void nl_windows(int cmd, const SlW **w, int *n) {
    if (cmd == 479) *w = NL_W_END, *n = (int)(sizeof NL_W_END / sizeof NL_W_END[0]);
    else if ((cmd == 470 ? NL_GRP_470 : 6 - NL_GRP_470) == 4) *w = NL_W_G4, *n = (int)(sizeof NL_W_G4 / sizeof NL_W_G4[0]);
    else *w = NL_W_G2, *n = (int)(sizeof NL_W_G2 / sizeof NL_W_G2[0]);
}
static void nl_drop(int atkp, const float at[3]) {   // bdx 9170: 1573 -> prize 128 (LoK GUESS munny small x2), 1225 -> prize 127 (HP small x1)
    if (atkp != 1573 && atkp != 1225) return;
    if (!ORB.on) return;
    if (atkp == 1225) orb_spawn(ORB_HP, 0, 0, at);
    else if (ORB.munny_mode == 1)
        for (int i = 0; i < 2; i++) orb_spawn(ORB_MUNNY, 0, 5 + rand() % 5, at);
}
static void nl_cmd_run(int cmd, const float feet[3]) {
    if (!nl_cmd_ok(cmd)) { NLOG("[summon] nl cmd %d refused (%s)", cmd, NL.st != 2 ? "not in Never Land" : NL.time <= 0 ? "time over" : "not offered now"); return; }
    if (cmd == 482) { NL.done = true; LOG("[summon] nl CMD 482 Stop"); return; }
    NL.cur = cmd, SM.win = -1, SM.nhit = 0;
    int pslot = cmd == 479 ? 213 : 212;
    sm_play(pslot);
    SM.blend = -1, SM.clock = 0;
    SM.cslot = cmd == 479 ? NL_SORA_END : NL_SORA_MOVE, SM.cclock = 0;
    NL.root_y = 0;
    if (cmd != 479) NL.uses++, NL.n_moves++;
    else {
        int se = sora_sfx_id("pp_se43");   // obj_play_se 595043 (bdx 2338)
        if (se >= 0) sora_sfx_play_at(se, 1.0f, feet);
        NL.done = false;
    }
    sm_cues_slot(SMC_SUMMON, pslot, -1, 0, SM.pos);
    sm_cues_slot(SMC_SORA, SM.cslot, -1, 0, feet);
    LOG("[summon] nl CMD %d (%s): Peter %d + Sora %d, hit group %d, uses %d/%d, Limit time left %.1f", cmd, cmd == 470 ? "The Flying Boy" : cmd == 471 ? "Tiny Fairy" : "Journey's End",
        pslot, SM.cslot, cmd == 479 ? 3 : (cmd == 470 ? NL_GRP_470 : 6 - NL_GRP_470), NL.uses, NL_MOVES_FOR_END, NL.time);
}
// each window hits every enemy near Peter once (the Interval re-hits are separate windows)
static void nl_hit_window(SoraTotkEnemy *en, int n) {
    if (!NL.cur) return;
    const SlW *W;
    int nw;
    nl_windows(NL.cur, &W, &nw);
    float c = SM.clock;
    int wi = -1;
    for (int w = 0; w < nw; w++) if (c >= W[w].a && c <= W[w].b) { wi = w; break; }
    if (wi < 0) return;
    if (wi != SM.win) SM.win = wi, SM.nhit = 0;
    for (int k = 0; k < n; k++) {
        if (en[k].life <= 0) continue;
        int had = 0;
        for (int h = 0; h < SM.nhit; h++) had += SM.hit[h] == en[k].actor;
        if (had) continue;
        float d = sm_dist_cm(en[k].pos, SM.pos), dy = fabsf(en[k].pos[1] - SM.pos[1]) / SM.u;
        if (d > NL_HIT_R_CM || dy > NL_HIT_DY_CM) continue;
        if (SM.nhit >= 16) return;
        SM.hit[SM.nhit++] = en[k].actor;
        float at[3] = {en[k].pos[0], en[k].pos[1] + 0.9f, en[k].pos[2]};
        int dmg = slm_hit_row(&en[k], W[wi].atkp, SM.pos, "never land", 0);
        if (dmg < 0) continue;
        nl_drop(W[wi].atkp, at);
        NL.n_hits++;
        NLOG("[summon] nl hit cmd %d f%.0f window %d atkp %d: damage %d", NL.cur, c, wi, W[wi].atkp, dmg);
    }
}
// attack 1574 (Power 0: the reaction alone, radius 300): every enemy within it is pulled once, toward Peter (LoK GUESS: the mirror point)
static void nl_pull(SoraTotkEnemy *en, int n) {
    for (int k = 0; k < n; k++) {
        if (en[k].life <= 0) continue;
        bool had = false;
        for (int i = 0; i < NL.npulled; i++) had |= NL.pulled[i] == en[k].actor;
        if (had) continue;
        float d = sm_dist_cm(en[k].pos, SM.pos), dy = fabsf(en[k].pos[1] - SM.pos[1]) / SM.u;
        if (d > NL_PULL_R_CM || dy > NL_PULL_H_CM) continue;
        if (NL.npulled < 16) NL.pulled[NL.npulled++] = en[k].actor;
        float from[3] = {2 * en[k].pos[0] - SM.pos[0], en[k].pos[1], 2 * en[k].pos[2] - SM.pos[2]};
        slm_hit_row(&en[k], 1574, from, "never land pull", 0);
        NLOG("[summon] nl pull (atkp 1574) on %s %llx at %.0f cm", en[k].name, (unsigned long long)en[k].actor, d);
    }
}
static void nl_call_clock(float kh) {
    float fr = nl_sora_frames(SM.cslot, SM.cslot == NL_SORA_IDLE ? 60.0f : 76.0f), now = SM.cclock + kh, f[3];
    if (sm_feet(f)) sm_cues_slot(SMC_SORA, SM.cslot, SM.cclock, now > fr ? fr : now, f);
    SM.cclock = now;
    if (SM.cslot == NL_SORA_IDLE) { if (SM.cclock >= fr) SM.cclock = fmodf(SM.cclock, fr); }
    else if (SM.cclock > fr) SM.cclock = fr;
}
// the call draw: Sora hangs below Peter, lifted above Link's feet; no shadow (bdx 782 status_hide_shadow)
static bool nl_call_adj(float feet[3], float *face) {
    if (!NL.st) return false;
    feet[1] += (NL.lift + NL.root_y) * SM.u;
    *face = NL.face;
    return true;
}

static void nl_start(const float feet[3]) {
    float before, cost = sl_pay(468, &before);
    NL.gauge_spent = before - SM.t;
    NL.st = 2, NL.time = (float)sl_time(468), NL.cur = 0, NL.uses = 0, NL.done = false, NL.cmd_req = 0;
    NL.n_hits = NL.n_moves = 0, NL.npulled = 0, NL.tgt = 0, NL.has_wander = false, NL.wander_t = 0;
    memcpy(NL.u, feet, sizeof NL.u), memcpy(NL.start, feet, sizeof NL.start);
    NL.lift = 0, NL.hover = NL_H0, NL.face = S.face, NL.root_y = 0;
    SM.hold = SM.call_on = true, SM.cslot = NL_SORA_IDLE, SM.cclock = 0;
    SM.atk = false;
    sm_hold_start();
    SM.pos[0] = feet[0], SM.pos[1] = feet[1], SM.pos[2] = feet[2], SM.face = S.face, SM.placed = true;
    sm_fx_clear();
    sm_play(211);
    SM.blend = -1, SM.clock = 0, SM.win = -1, SM.nhit = 0;
    int se = sora_sfx_id("pp_se42");   // obj_play_se 595042 (bdx 773)
    if (se >= 0) sora_sfx_play_at(se, 1.0f, feet);
    LOG("[summon] nl START: gauge %.0f -> %.0f frames (cost %d x %.0f = %.0f, spent %.0f), Limit time %.0f f (paused in Sora 255 f0..32), Sora 253 + Peter 211, "
        "TotK's camera (LoK GUESS: KH2's camera events are not rebuilt)%s", before, SM.t, sl_cost(468), SU.add_rate, cost, NL.gauge_spent, NL.time,
        SL.setvel ? "" : "; the exe has NO sora_totk_set_velocity: Sora does not travel");
}
static void nl_end(const char *why, const float feet[3]) {
    LOG("[summon] nl END (%s): %.1f of %d time left, %d moves, %d hits, gauge now %.0f", why, NL.time < 0 ? 0.0f : NL.time, sl_time(468), NL.n_moves, NL.n_hits, SM.t);
    NL.st = 0, NL.cur = 0, NL.done = false, NL.lift = 0, NL.root_y = 0;
    SM.hold = SM.call_on = false;
    sm_hold_end();
    if (SM.acall > 0 && SM.off) SM.off(SM.acall);
    sm_fx_clear();
    SM.slot = -1, SM.atk = false;
    sm_place_beside(feet, "Never Land ended");
    sm_play(SMS_IDLE);
    SM.band = SM_PBAND_STAND, SM.pause = 30;
}

// the flight (bdx 955-1400): the unit moves; Link follows through his velocity (sl_vel_add)
static void nl_fly(const SoraTotkEnemy *en, int n, const float feet[3], float kh) {
    int ti = -1;
    for (int k = 0; k < n; k++) if (NL.tgt && en[k].actor == NL.tgt && en[k].life > 0) ti = k;
    if (ti < 0) {
        NL.tgt = oh_pick_target(en, n, feet);
        for (int k = 0; k < n; k++) if (NL.tgt && en[k].actor == NL.tgt) ti = k;
    }
    float nu[3] = {NL.u[0], NL.u[1], NL.u[2]};
    if (ti >= 0) {
        const float *T = en[ti].pos;
        float ox = (NL.u[0] - T[0]) / SM.u, oz = (NL.u[2] - T[2]) / SM.u, len = hypotf(ox, oz);
        if (len < 1.0f) ox = NL_ORBIT_MIN_CM, oz = 0, len = ox;
        if (len >= NL_ORBIT_MIN_CM) { float s = powf(NL_SHRINK, kh); ox *= s, oz *= s; }
        float a = NL_ORBIT_RAD * kh, cs = cosf(a), sn = sinf(a), rx = ox * cs + oz * sn, rz = -ox * sn + oz * cs;   // (LoK GUESS: the turn direction)
        nu[0] = T[0] + rx * SM.u, nu[2] = T[2] + rz * SM.u;
        NL.face = sm_wrap(NL.face + sm_clampf(sm_wrap(atan2f(T[0] - nu[0], T[2] - nu[2]) - NL.face), -SM_TURN * kh, SM_TURN * kh));
        NL.has_wander = false;
    } else {
        NL.wander_t -= kh;
        if (!NL.has_wander || NL.wander_t <= 0) {   // trap_bg_get_random_pos(Peter, 400, 800), LoK GUESS: round the cast spot
            float ang = (float)(rand() % 6283) / 1000.0f, r = 400.0f + (float)(rand() % 400);
            NL.wander[0] = NL.start[0] + sinf(ang) * r * SM.u, NL.wander[2] = NL.start[2] + cosf(ang) * r * SM.u;
            NL.has_wander = true, NL.wander_t = NL_WANDER_FRAMES;
        }
        float dx = NL.wander[0] - NL.u[0], dz = NL.wander[2] - NL.u[2], d = hypotf(dx, dz);
        float mv = fminf(d, NL_WANDER_CM * kh * SM.u);
        if (d > 1e-5f) nu[0] += dx / d * mv, nu[2] += dz / d * mv, NL.face = sm_wrap(NL.face + sm_clampf(sm_wrap(atan2f(dx, dz) - NL.face), -SM_TURN * kh, SM_TURN * kh));
    }
    float dx = nu[0] - NL.u[0], dz = nu[2] - NL.u[2], d = hypotf(dx, dz), cap = NL_SPEED_CM * kh * SM.u;
    if (d > cap) dx *= cap / d, dz *= cap / d;
    NL.u[0] += dx, NL.u[2] += dz;
    sl_vel_add(dx / SM.u, dz / SM.u);
    if (NL.lift < NL.hover) NL.lift = fminf(NL.hover, NL.lift + NL_TAKEOFF_CM_F * kh);
    else { NL.hover = fminf(NL_H_MAX, NL.hover + NL_H_STEP * kh); NL.lift = NL.hover; }
}

// every update (sm_fps_late while Peter Pan is out). true = Peter's draw is handled here
static bool nl_late(float kh) {
    float feet[3];
    if (SM.st == SM_OFF) {
        if (NL.st) nl_abort("summon gone");
        if (NL.req) NL.req = 0, LOG("[summon] nl refused: no summon is out");
        return false;
    }
    bool has_feet = sm_feet(feet);
    if (NL.req) {
        NL.req = 0;
        sl_load();
        static float pose_buf[SM_MAXB * 12];
        const char *why = has_feet ? nl_gate() : "no Link position";
        if (!why && !(SM.slot_pose && SM.ach > 0 && SM.acall > 0 && SM.slot_pose(SM.ach, 212, 0, pose_buf) && SM.slot_pose(SM.ach, 213, 0, pose_buf) &&
                      SM.slot_pose(SM.acall, NL_SORA_END, 0, pose_buf)))
            why = "the Never Land pose slots are missing (peterpan 211 / 212 / 213, peterpancall 253 / 255 / 256)";
        if (why) { LOG("[summon] nl refused: %s", why); sora_sfx_event("error", 1.0f); }
        else nl_start(feet);
    }
    if (!NL.st || !has_feet) return false;
    if (!SM.call_on) { nl_end("Sora's call was cut short", feet); return false; }
    static SoraTotkEnemy en[32];
    int n = sora_totk_enemies(en, 32, 40.0f);
    if (n < 0) n = 0;
    M.dead = 8, M.sub = -1;
    if (sm_dist_cm(NL.u, feet) > 150.0f) NL.u[0] = feet[0], NL.u[2] = feet[2];   // the unit follows the real body (a wall stopped it)
    if (!(SM.cslot == NL_SORA_MOVE && SM.cclock < NL_PAUSE_END)) NL.time -= kh;   // (range 45 on Sora 255 f0..32 pauses the Limit clock)
    uint64_t pr = SL.pr;
    if (pr & MG_X) NL.cmd_req = nl_slot_cmd(1);
    else if (pr & MG_Y) NL.cmd_req = nl_slot_cmd(2);
    else if (pr & MG_A) NL.cmd_req = nl_slot_cmd(0);
    if (NL.cmd_req) { int c = NL.cmd_req; NL.cmd_req = 0; nl_cmd_run(c, feet); }
    if (NL.cur != 479) nl_fly(en, n, feet, kh);
    else {   // Journey's End: Sora's 256 root carries the unit ahead
        const Mot *m = sm_cmot(NL_SORA_END);
        float a[3], b[3], c0 = SM.cclock - kh < 0 ? 0 : SM.cclock - kh;
        sm_mot_root(m, c0, a), sm_mot_root(m, SM.cclock, b);
        float fx = sinf(NL.face), fz = cosf(NL.face), dx = ((b[2] - a[2]) * fx + (b[0] - a[0]) * fz) * SM.u, dz = ((b[2] - a[2]) * fz - (b[0] - a[0]) * fx) * SM.u;
        sl_vel_add(dx / SM.u, dz / SM.u);
        NL.u[0] += dx, NL.u[2] += dz;
        NL.root_y = b[1];
    }
    S.face = NL.face;
    float at[3] = {feet[0], feet[1] + (NL.lift + NL.root_y) * SM.u, feet[2]};
    SM.pos[0] = at[0], SM.pos[1] = at[1], SM.pos[2] = at[2], SM.face = NL.face, SM.floor_s = feet[1];
    if (NL.cur != 479) nl_pull(en, n);
    float c0 = SM.clock;
    SM.clock += kh;
    if (NL.cur) {
        float fr = sm_frames(SM.slot, 60.0f);
        if (SM.clock > fr) SM.clock = fr;
        sm_cues_slot(SMC_SUMMON, SM.slot, c0, SM.clock, at);
        nl_hit_window(en, n);
        bool done = SM.clock >= fr && SM.cclock >= nl_sora_frames(SM.cslot, fr);
        if (done && NL.cur == 479) { nl_end("Journey's End over", feet); return false; }
        if (done) {
            NL.cur = 0;
            SM.cslot = NL_SORA_IDLE, SM.cclock = 0;
            sm_play(211);
            SM.blend = -1, SM.clock = 0, SM.win = -1;
        }
    } else {
        float fr = sm_frames(211, 60.0f);
        if (fr > 0 && SM.clock >= fr) SM.clock = fmodf(SM.clock, fr);
    }
    if (NL.done) { nl_end("Stop (482)", feet); return false; }
    if (NL.time <= 0 && NL.cur != 479) { nl_end("Limit time over", feet); return false; }   // (bdx 2862: the end does not wait for a move)
    if (SM.ach > 0 && SM.pose && !SM.hidden) {
        if (SM.shadow) SM.shadow(SM.ach, feet[1], 0.0f);
        SM.pose(SM.ach, SM.slot, SM.clock, at, NL.face, SM.u);
    }
    return true;
}
