// Sora in TotK, s321 s2: Genie's summon Limits, one per Drive-Form version (542 Sonic -> 543 Rave, 544 Strike -> 545 Judgment, 546
// Arcana -> 547 Bash, 548 Infinity -> 549 Impact), his aura and his version menu (cmd 605 / 535..538), a port of Legend of Kairi
// (sw-a41) runtime/sora_summon_gl.h. Included from sora_totk_sumlimit.h.
// KH2 truth (LoK's notes, recon/S139_HELPER_GENIELIM.md; Genie's object script P_AL010 bdx, the KH2 FM exe): the stage-1 command plays
// Sora's capture N + Genie's N + 1; the follow-up is offered in slot 1 (the reaction / Triangle slot) from the end of mset range 45
// (f96 / 140 / 174 / 320) for the cmd's Time frames; the Limit ends when Time <= 0 or the follow-up ran, and always waits for Sora's
// capture to end. Strike / Judgment shoot (bdx emitters, periods 8 / 14), Bash spawns orbs (period 12). The version menu: page 2's slot
// 2 while Genie is out = one row per OWNED form (the current one stays), the pick = sm_genie_change (S1's sora_totk_summon_pp.h).
// From the bake (Q-C): cmd 542 / 544 / 546 / 548 Cost / Time, every atkp row (988 996 999 1555 1478 1373 1629 1631) Power /
// EnemyReaction / KnockbackStrength1 / 2 / Interval. In code: the window / emitter FRAMES (sora_totk_sumlimit.h GLV, host-checked), the
// f26 frames, the bdx emitter periods / radii, LoK's GUESSes (the hit volume round Genie, the projectile speed 30 cm / f + homing + 90 f
// life + spawn 150 cm up + 70 cm side spread, the last-20-f hover ease).
// Tears: Sora's root travel = Link's velocity this update (sl_vel_add, LoK gl_move through sora.c's ground step); his hover = the call
// actor lifted (gl_yoff_cm through S1's g_sml.yoff_cm).
#pragma once

#define GL_NPROJ 24
#define GL_NHIT 64

typedef struct { bool on; float p[3]; uint64_t tgt; int fx, atkp; float rad, life; uint32_t fxg; } GlProj;
typedef struct { uint64_t actor; int win; float at; } GlHit;
static struct {
    int log;
    int st;                 // 0 off, 1 a stage plays
    int req, cmd_req;
    int stage, ver;
    float time, gauge_spent;
    float org[3], face, ybase, sy, ylast;
    float rprev[3];
    float timer[3];
    GlProj pj[GL_NPROJ];
    GlHit hit[GL_NHIT];
    int nhit;
    int aura, aura_ver;
    unsigned aura_at;
    uint32_t aura_g;
    int n_hits, n_proj;
    bool shown;
} GL = {.aura = -1};
#define GLOG(...) do { if (GL.log) LOG(__VA_ARGS__); } while (0)

static int gl_st(void) { return GL.st; }
static const GlVer *gl_ver(void) { int v = GL.st ? GL.ver : SMX.ver; return &GLV[(v >= 1 && v <= 4 ? v : 1) - 1]; }
static const GlStage *gl_stage(void) { return &gl_ver()->st[GL.stage == 2 ? 1 : 0]; }
static float gl_frames(int slot, bool sora, float dflt) {
    const Mot *m = sora ? sm_cmot(slot) : sm_mot(slot);
    return m && m->frames ? (float)m->frames : dflt;
}
static void gl_rot(const float r[3], float out[3], float face, float k) {   // entity root (x left, y up, z ahead) -> world
    float fx = sinf(face), fz = cosf(face);
    out[0] = (r[2] * fx + r[0] * fz) * k, out[1] = r[1] * k, out[2] = (r[2] * fz - r[0] * fx) * k;
}

// ---- the aura: gn_fx_(ver-1) bound on Genie, restarted after a version change (bdx L4104)
static void gl_aura_kill(void) {
    if (smt_own(&GL.aura, GL.aura_g) && SM.fx_kill) SM.fx_kill(GL.aura);
    GL.aura = -1;
}
static void gl_aura_tick(void) {
    if (!SMD()->genie || SM.st != SM_ACTIVE || SM.hidden || SMX.pend) { if (SM.st != SM_ACTIVE || SMX.pend) gl_aura_kill(); return; }
    int v = SMX.ver >= 1 && SMX.ver <= 4 ? SMX.ver : 1;
    float at[3] = {SM.pos[0], SM.floor_s + SM.yoff * SM.u, SM.pos[2]};
    if (GL.aura_ver == v && smt_own(&GL.aura, GL.aura_g)) { if (SM.fx_move) SM.fx_move(GL.aura, at, SM.face); return; }
    gl_aura_kill();
    unsigned now = sora_totk_updates();
    if (GL.aura_at && now - GL.aura_at < 90) return;   // (a short element is not respawned every update)
    GL.aura_at = now ? now : 1;
    char nm[16];
    snprintf(nm, sizeof nm, "gn_fx_%d", v - 1);
    GL.aura = smt_spawn(nm, at, SM.face, &GL.aura_g), GL.aura_ver = v;
    if (GL.aura >= 0) GLOG("[summon] gl aura %s on (%s Genie)", nm, SMX_VER_NAME[v - 1]);
}

// Genie's melee windows: every enemy within reach of him, one hit per Interval (0 = once per window); the row = atkp.json
static void gl_windows(const GlStage *G, SoraTotkEnemy *en, int n, const float gp[3], float c) {
    for (int w = 0; w < G->nwin; w++) {
        const SlW *W = &G->w[w];
        if (c < W->a || c > W->b) continue;
        const SlRow *R = sl_row(W->atkp);
        int intv = R ? R->intv : 0;
        for (int k = 0; k < n; k++) {
            if (en[k].life <= 0) continue;
            float d = hypotf(en[k].pos[0] - gp[0], en[k].pos[2] - gp[2]) / SM.u, dy = fabsf(en[k].pos[1] - SM.floor_s) / SM.u;
            if (d > G->reach || dy > G->dy) continue;
            int hi = -1;
            for (int h = 0; h < GL.nhit; h++) if (GL.hit[h].actor == en[k].actor && GL.hit[h].win == w) hi = h;
            if (hi >= 0) {
                if (intv <= 0 || c - GL.hit[hi].at < (float)intv) continue;
                GL.hit[hi].at = c;
            } else {
                if (GL.nhit >= GL_NHIT) continue;
                GL.hit[GL.nhit++] = (GlHit){en[k].actor, w, c};
            }
            if (slm_hit_row(&en[k], W->atkp, gp, "genie window", 0x7fff) >= 0) GL.n_hits++;
        }
    }
}
static void gl_proj_spawn(const GlStage *G, int e, const SoraTotkEnemy *en, int n, const float gp[3]) {
    GlProj *P = NULL;
    for (int i = 0; i < GL_NPROJ; i++) if (!GL.pj[i].on) { P = &GL.pj[i]; break; }
    if (!P) return;
    memset(P, 0, sizeof *P);
    float fx = sinf(GL.face), fz = cosf(GL.face), side = (e - (G->ne - 1) * 0.5f) * 70.0f;   // (LoK GUESS: the emitters spread sideways)
    P->on = true, P->p[0] = gp[0] + (fz * side) * SM.u, P->p[1] = SM.floor_s + 150.0f * SM.u, P->p[2] = gp[2] + (-fx * side) * SM.u;
    float bd = SM_LEASH_CM;
    for (int k = 0; k < n; k++) {
        if (en[k].life <= 0) continue;
        float d = sm_dist_cm(en[k].pos, gp);
        if (d < bd) bd = d, P->tgt = en[k].actor;
    }
    P->atkp = G->e_atkp, P->rad = G->e_rad, P->life = 90.0f;
    P->fx = smt_spawn("gn_fx_17", P->p, GL.face, &P->fxg);
    GL.n_proj++;
}
static void gl_proj_end(GlProj *P) {
    P->on = false;
    if (smt_own(&P->fx, P->fxg)) sl_fadeout(P->fx, 8.0f);
    P->fx = -1;
}
static void gl_proj_tick(SoraTotkEnemy *en, int n, float kh) {
    for (int i = 0; i < GL_NPROJ; i++) {
        GlProj *P = &GL.pj[i];
        if (!P->on) continue;
        P->life -= kh;
        SoraTotkEnemy *T = NULL;
        for (int k = 0; k < n; k++) if (en[k].actor == P->tgt && en[k].life > 0) T = &en[k];
        float dir[3] = {sinf(GL.face), 0, cosf(GL.face)};
        if (T) {
            float g[3] = {T->pos[0] - P->p[0], T->pos[1] + 0.9f - P->p[1], T->pos[2] - P->p[2]}, l = sqrtf(g[0] * g[0] + g[1] * g[1] + g[2] * g[2]);
            if (l > 1e-4f) dir[0] = g[0] / l, dir[1] = g[1] / l, dir[2] = g[2] / l;
        }
        float step = 30.0f * kh * SM.u;
        for (int c = 0; c < 3; c++) P->p[c] += dir[c] * step;
        if (smt_own(&P->fx, P->fxg) && SM.fx_move) SM.fx_move(P->fx, P->p, atan2f(dir[0], dir[2]));
        if (T) {
            float dx = T->pos[0] - P->p[0], dy = T->pos[1] + 0.9f - P->p[1], dz = T->pos[2] - P->p[2];
            if (sqrtf(dx * dx + dy * dy + dz * dz) / SM.u <= P->rad + 40.0f) {
                if (slm_hit_row(T, P->atkp, P->p, "genie projectile", 0x7fff) >= 0) GL.n_hits++;
                gl_proj_end(P);
                continue;
            }
        }
        if (P->life <= 0) gl_proj_end(P);
    }
}
static void gl_proj_clear(void) { for (int i = 0; i < GL_NPROJ; i++) if (GL.pj[i].on) gl_proj_end(&GL.pj[i]); }

static const char *gl_gate(void) {
    if (!SMD()->genie) return "this summon has no version Limit";
    if (SL.loaded < 0) return "the bake was not read (cmd.json / atkp.json / sstm.json)";
    if (SM.st != SM_ACTIVE) return "Genie is not out and ready";
    if (GL.st) return "a Genie Limit is already running";
    if (SM.hold || SM.call_on || SM.hidden) return "Sora is in the call / hidden";
    if (SMX.pend || SM.atk) return "Genie is changing his form";
    if (!(SM.t > 0)) return "the summon gauge is empty (bdx L4296: the Limit is offered while the summon's Drive time > 0)";
    if (!SL.ground) return "Sora is not free on the ground";
    if (sl_plimit()) return "a party Limit is running";
    return NULL;
}
static bool gl_can(void) { sl_load(); return gl_gate() == NULL; }
static void gl_request(void) { GL.req = 1; }
static bool gl_menu(void) { return SL.on && SM.on && SMD()->genie && sm_out(); }   // page 2's slot 2 = his version menu (cmd 605)
static bool sm_fps_busy(void);
static int gl_switch_state(void) { return SM.st == SM_ACTIVE && !SM.hold && !SM.call_on && !SMX.pend && !SM.atk && !GL.st && !sm_fps_busy() ? 0 : 5; }
static bool gl_switch(int v) { return sm_genie_change(v); }

static bool gl_cmd2_ok(void) { return GL.st == 1 && GL.stage == 1 && GL.time > 0 && SM.cclock >= gl_ver()->f26; }
static bool gl_cmd_ok(int cmd) {
    if (cmd >= 535 && cmd <= 538) return gl_switch_state() == 0;
    return GL.st == 1 && gl_cmd2_ok() && cmd == gl_ver()->cmd2;
}

static void gl_stage_begin(int stage, const float feet[3], const SoraTotkEnemy *en, int n) {
    const GlVer *V = &GLV[GL.ver - 1];
    const GlStage *G = &V->st[stage - 1];
    GL.stage = stage, GL.nhit = 0, GL.rprev[0] = GL.rprev[1] = GL.rprev[2] = 0;
    GL.timer[0] = GL.timer[1] = GL.timer[2] = 0;
    memcpy(GL.org, feet, sizeof GL.org);
    GL.ybase = stage == 2 ? GL.ylast : 0;
    // face the lock-on target, else the nearest enemy in reach, else Sora's facing (LoK GUESS)
    float face = S.face;
    uint64_t tg = 0, lk = g_tl.locked ? g_tl.actor : 0;
    if (lk) for (int k = 0; k < n; k++) if (en[k].actor == lk && en[k].life > 0) tg = lk;
    float bd = SM_LEASH_CM;
    for (int k = 0; k < n && !tg; k++) if (en[k].life > 0) { float d = sm_dist_cm(en[k].pos, feet); if (d < bd) bd = d, tg = en[k].actor; }
    for (int k = 0; k < n; k++) if (en[k].actor == tg) face = atan2f(en[k].pos[0] - feet[0], en[k].pos[2] - feet[2]);
    GL.face = S.face = SM.face = face;
    SM.hold = SM.call_on = true, SM.cslot = G->sora_slot, SM.cclock = 0;
    sm_hold_start();
    SM.pos[0] = feet[0], SM.pos[2] = feet[2], SM.floor_s = SM.ray_y = feet[1], SM.ray_ok = false, SM.yoff = 0;
    SM.atk = false, SM.nhit = 0, SM.win = -1;
    sm_play(G->sora_slot + 1);
    SM.blend = -1, SM.clock = 0;
    sm_fx_clear();
    gl_aura_kill();
    gl_proj_clear();
    sm_cues_slot(SMC_SUMMON, SM.slot, -1, 0, SM.pos);
    sm_cues_slot(SMC_SORA, SM.cslot, -1, 0, feet);
    LOG("[summon] gl STAGE %d (%s): Sora %d + Genie %d (%.0f f), face %.2f, hover base %.0f cm, target %llx", stage, stage == 1 ? V->name1 : V->name2, G->sora_slot,
        G->sora_slot + 1, gl_frames(G->sora_slot, true, 100), face, GL.ybase, (unsigned long long)tg);
}
static void gl_start(const float feet[3], const SoraTotkEnemy *en, int n) {
    GL.ver = SMX.ver >= 1 && SMX.ver <= 4 ? SMX.ver : 1;
    const GlVer *V = &GLV[GL.ver - 1];
    float before;
    sl_pay(V->cmd1, &before);
    GL.gauge_spent = before - SM.t;
    GL.st = 1, GL.time = (float)sl_time(V->cmd1), GL.cmd_req = 0, GL.n_hits = GL.n_proj = 0, GL.ylast = 0;
    if (g_tl.locked) LOG("target: lock-on released (Genie Limit)"), sora_sfx_event("lock_off", 1);   // (LoK lock_release)
    memset(&g_tl, 0, sizeof g_tl);
    LOG("[summon] gl START %s (cmd %d): gauge %.0f -> %.0f frames (cost %d x %.0f, spent %.0f), follow-up %s (cmd %d, group %d) from stage frame %.0f for %.0f f",
        V->name1, V->cmd1, before, SM.t, sl_cost(V->cmd1), SU.add_rate, GL.gauge_spent, V->name2, V->cmd2, 535 + GL.ver - 1, V->f26, GL.time);
    gl_stage_begin(1, feet, en, n);
}
static void gl_end(const char *why, const float feet[3]) {
    LOG("[summon] gl END (%s) stage %d: %d hit(s), %d shot(s), gauge now %.0f", why, GL.stage, GL.n_hits, GL.n_proj, SM.t);
    gl_proj_clear();
    GL.st = 0, GL.stage = 0, GL.sy = 0;
    SM.hold = SM.call_on = false;
    sm_hold_end();
    if (SM.acall > 0 && SM.off) SM.off(SM.acall);
    sm_fx_clear();
    float gp[3] = {SM.pos[0], 0, SM.pos[2]};
    SM.slot = -1, SM.atk = false;
    if (hypotf(gp[0] - feet[0], gp[2] - feet[2]) / SM.u < 700.0f) {   // he stays where his motion ended, else beside Sora
        SM.floor_s = SM.ray_y = feet[1], SM.placed = true, SM.ray_ok = false, SM.yoff = 0;
        sm_play(SMS_IDLE);
    } else {
        sm_place_beside(feet, "Genie Limit ended");
        sm_play(SMS_IDLE);
    }
    SM.blend = -1, SM.band = SM_PBAND_STAND, SM.pause = 30;
}
static void gl_abort(const char *why) {
    if (GL.st) LOG("[summon] gl abort/end (%s)", why);
    gl_proj_clear();
    GL.st = 0, GL.req = 0, GL.cmd_req = 0, GL.stage = 0, GL.sy = 0;
}
// Sora's call-actor clock (sm_tick) + his root travel (the hover now, the horizontal step through Link's velocity)
static void gl_call_clock(float kh) {
    const GlStage *G = gl_stage();
    float fr = gl_frames(SM.cslot, true, 100.0f), now = SM.cclock + kh, f[3];
    if (sm_feet(f)) sm_cues_slot(SMC_SORA, SM.cslot, SM.cclock, now > fr ? fr : now, f);
    SM.cclock = now > fr ? fr : now;
    if (GL.st == 1 && GL.stage == 1 && SM.cclock >= GLV[GL.ver - 1].f26) GL.time -= kh;   // range 45 (limit timer paused) ended; Time runs
    float r[3], d[3];
    sm_mot_root(sm_cmot(G->sora_slot), SM.cclock, r);
    float dr[3] = {r[0] - GL.rprev[0], r[1] - GL.rprev[1], r[2] - GL.rprev[2]};
    gl_rot(dr, d, GL.face, 1.0f);   // cm
    sl_vel_add(d[0], d[2]);
    memcpy(GL.rprev, r, sizeof GL.rprev);
    float y = GL.ybase + r[1];
    if (y < 0) y = 0;
    float left = fr - SM.cclock;   // (LoK GUESS) the last 20 f of the last stage ease the hover back to the ground
    GL.sy = y, GL.ylast = y;
    if (left < 20.0f && (GL.stage == 2 || GL.time <= 0)) GL.sy = y * (left / 20.0f);
}
static float gl_yoff_cm(void) { return GL.st ? GL.sy : 0; }

// every update (sm_fps_late while Genie is out). true = Genie's draw is handled here
static bool gl_late(float kh) {
    float feet[3];
    if (SM.st == SM_OFF) {
        if (GL.st) gl_abort("summon gone");
        if (GL.req) GL.req = 0, LOG("[summon] gl refused: no summon is out");
        gl_aura_kill();
        return false;
    }
    bool has_feet = sm_feet(feet);
    static SoraTotkEnemy en[32];
    int n = -1;
    if (GL.req) {
        GL.req = 0;
        sl_load();
        static float pose_buf[SM_MAXB * 12];
        const char *why = has_feet ? gl_gate() : "no Link position";
        const GlVer *V = &GLV[(SMX.ver >= 1 && SMX.ver <= 4 ? SMX.ver : 1) - 1];
        if (!why && !(SM.slot_pose && SM.ach > 0 && SM.acall > 0 && SM.slot_pose(SM.ach, V->st[0].sora_slot + 1, 0, pose_buf) &&
                      SM.slot_pose(SM.acall, V->st[0].sora_slot, 0, pose_buf) && SM.slot_pose(SM.ach, V->st[1].sora_slot + 1, 0, pose_buf) &&
                      SM.slot_pose(SM.acall, V->st[1].sora_slot, 0, pose_buf)))
            why = "the Limit pose slots are missing (geniecall 253-267 / genie 254-268)";
        if (why) { LOG("[summon] gl refused: %s", why); sora_sfx_event("error", 1.0f); }
        else { n = sora_totk_enemies(en, 32, 40.0f); gl_start(feet, en, n < 0 ? 0 : n); }
    }
    if (!GL.st) { gl_aura_tick(); return false; }
    if (!has_feet) return false;
    if (n < 0) n = sora_totk_enemies(en, 32, 40.0f);
    if (n < 0) n = 0;
    if (!SM.call_on) { gl_end("Sora was hit", feet); return false; }
    M.dead = 8, M.sub = -1;
    if (SL.pr & MG_X) GL.cmd_req = gl_ver()->cmd2;
    if (GL.cmd_req) {
        int c = GL.cmd_req;
        GL.cmd_req = 0;
        if (gl_cmd_ok(c) && c == gl_ver()->cmd2) {
            LOG("[summon] gl CMD %d (%s) accepted at stage-1 frame %.0f (Time left %.0f f)", c, gl_ver()->name2, SM.cclock, GL.time);
            gl_stage_begin(2, feet, en, n);
        } else GLOG("[summon] gl cmd %d refused (%s)", c, GL.stage != 1 ? "stage 2 / not running" : GL.time <= 0 ? "Time over" : "the follow-up window is not open (range 26)");
    }
    const GlStage *G = gl_stage();
    int gslot = G->sora_slot + 1;
    float c0 = SM.clock, fr = gl_frames(gslot, false, 100.0f);
    SM.clock += kh;
    if (SM.clock > fr) SM.clock = fr;
    // Genie's place = the stage origin + his own root (Sora and he end at the same point, LoK VERIFIED)
    float gr[3], gw[3];
    sm_mot_root(sm_mot(gslot), SM.clock, gr);
    gl_rot(gr, gw, GL.face, SM.u);
    SM.pos[0] = GL.org[0] + gw[0], SM.pos[2] = GL.org[2] + gw[2];
    SM.face = GL.face, SM.yoff = 0;
    float gy = GL.ybase + gr[1];
    if (gy < 0) gy = 0;
    float at[3] = {SM.pos[0], SM.floor_s + gy * SM.u, SM.pos[2]};
    sm_cues_slot(SMC_SUMMON, SM.slot, c0, SM.clock, at);
    gl_windows(G, en, n, SM.pos, SM.clock);
    for (int e = 0; e < G->ne; e++) {
        if (SM.clock < G->e_a[e] || SM.clock > G->e_b[e]) continue;
        GL.timer[e] -= kh;
        if (GL.timer[e] <= 0) { GL.timer[e] += G->e_period; if (GL.timer[e] < 0) GL.timer[e] = 0; gl_proj_spawn(G, e, en, n, at); }
    }
    gl_proj_tick(en, n, kh);
    if (SM.clock >= fr && SM.cclock >= gl_frames(SM.cslot, true, fr)) {   // (bdx L3941: the capture is never cut)
        gl_end(GL.stage == 2 ? "stage 2 over" : GL.time <= 0 ? "stage 1 over, no follow-up" : "stage 1 over", feet);
        return false;
    }
    if (SM.ach > 0 && SM.pose && !SM.hidden) {
        if (SM.shadow) SM.shadow(SM.ach, SM.floor_s, 1.0f);
        SM.pose(SM.ach, SM.slot, SM.clock, at, SM.face, SM.u);
    }
    return true;
}
// sl_hud: the follow-up in KH2's Reaction Command slot while its window is open (LoK gl_hud_prompt + rcs_show)
static void gl_hud_prompt(void) {
    if (gl_cmd2_ok()) { sl_rcs_show(gl_ver()->name2); GL.shown = true; }
    else if (GL.shown) { sl_rcs_show(NULL); GL.shown = false; }
}
