// Sora in TotK, s321 s2: Stitch's summon Limit "Ohana!" (KH2 cmd 519; the pane's commands 525 Shoot / 526 Ukulele / 527 Blast), a
// port of Legend of Kairi (sw-a41) runtime/sora_summon_ohana.h. Included from sora_totk_sumlimit.h. PARKED as LoK: Stitch is never in
// the Summon list (TOTK_SORA_SOWNST=1 reaches him, LoK sownst), so this runs only with that TEST AID.
// KH2 truth (LoK's notes, recon/S138_HELPER_OHANA.md): exe dispatch FUN_1401c7bf0: 525 -> Stitch 201 + Sora 257 then 254, 526 -> 205 +
// 255 (area attack atkp 1210), 527 -> 242 + 256 (atkp 1210); the shots = atkp 883 hit-scans (Stitch's shot windows); start_limit: Stitch
// idle + Sora 254 (the standby loop). Intro = Stitch 241 + Sora 253 (140 f), se 598#50 near its end; the end: se 598#51. Sora 254
// accepts the commands from f0, 257 from f30, 255 / 256 never (mset range 26). Blast always plays out, even past Time 0.
// From the bake (Q-C): cmd 519 Cost / Time, atkp 1210 EnemyReaction / KnockbackStrength1 / Interval (the area stagger), atkp 883 = the
// shot windows (S1's SM_DEF Stitch rows: Power / ER from atkp.json). LoK GUESSes kept: Stitch 150 cm to Sora's left, the area reach
// 1500 cm, the intro's 241 travel cancelled (ohcomp 1).
#pragma once

#define OH_AREA_REACH_CM 1500.0f   // LoK GUESS: the exe hits every target on screen; here everything within the party leash
#define OH_LEFT_CM 150.0f          // LoK GUESS: where Stitch stands
#define OH_SORA_IDLE 254
#define OH_SORA_SHOOT 257
#define OH_SORA_UKE 255
#define OH_SORA_BLAST 256

static struct {
    int log, comp;
    int st;                 // 0 off, 1 intro (Stitch 241 + Sora 253), 2 the Limit (commands)
    int req, cmd_req;
    float time, ic, gauge_spent;
    int cur;                // the running command (0 = standby)
    float area_t;
    bool blast_called;
    uint64_t tgt;
    int n_shoot, n_uke, n_blast, n_hits;
} OH = {.comp = 1};
#define OLOG(...) do { if (OH.log) LOG(__VA_ARGS__); } while (0)

static int oh_st(void) { return OH.st; }
static float oh_sora_frames(int slot, float dflt) { const Mot *m = sm_cmot(slot); return m && m->frames ? (float)m->frames : dflt; }
static int oh_sora_slot_of(int cmd) { return cmd == 525 ? OH_SORA_SHOOT : cmd == 526 ? OH_SORA_UKE : OH_SORA_BLAST; }
static int oh_stitch_slot_of(int cmd) { return cmd == 525 ? 201 : cmd == 526 ? 205 : 242; }

// bone 0 of slot at clk minus the idle's first frame, as a world offset: Stitch's 241 travels ~6 m in the pose (LoK VERIFIED), cancelled
static bool oh_pose_off(int slot, float clk, float face, float w[3]) {
    w[0] = w[1] = w[2] = 0;
    static float a[SM_MAXB * 12], b[SM_MAXB * 12];
    int nb = SM.bones && SM.ach > 0 ? SM.bones(SM.ach) : 0;
    if (nb <= 0 || nb > SM_MAXB || !SM.slot_pose) return false;
    if (!(SM.slot_pose(SM.ach, slot, clk, a) && SM.slot_pose(SM.ach, SMS_IDLE, 0, b))) return false;
    float sh[3], fx = sinf(face), fz = cosf(face);
    for (int k = 0; k < 3; k++) sh[k] = a[9 + k] - b[9 + k];
    w[0] = (sh[2] * fx + sh[0] * fz) * SM.u, w[1] = sh[1] * SM.u, w[2] = (sh[2] * fz - sh[0] * fx) * SM.u;
    return true;
}
static void oh_anchor(const float feet[3]) {
    float fx = sinf(S.face), fz = cosf(S.face);
    SM.pos[0] = feet[0] + fz * OH_LEFT_CM * SM.u, SM.pos[1] = feet[1], SM.pos[2] = feet[2] - fx * OH_LEFT_CM * SM.u;
    SM.floor_s = SM.ray_y = feet[1], SM.ray_ok = false, SM.yoff = 0;
}
// KH2 (re:0x1C96C0): Sora's lock-on target when valid, else the first of the list. Here: the lock target, else the nearest within the leash
static uint64_t oh_pick_target(const SoraTotkEnemy *en, int n, const float feet[3]) {
    uint64_t lk = g_tl.locked ? g_tl.actor : 0;
    if (lk) for (int k = 0; k < n; k++) if (en[k].actor == lk && en[k].life > 0) return lk;
    uint64_t best = 0;
    float bd = SM_LEASH_CM;
    for (int k = 0; k < n; k++) {
        if (en[k].life <= 0) continue;
        float d = sm_dist_cm(en[k].pos, feet);
        if (d < bd) bd = d, best = en[k].actor;
    }
    return best;
}

static const char *oh_gate(void) {
    if (!SMD()->ohana) return "this summon has no Ohana! Limit";
    if (SL.loaded < 0) return "the bake was not read (cmd.json / atkp.json / sstm.json)";
    if (SM.st != SM_ACTIVE) return "Stitch is not out and ready";
    if (OH.st) return "Ohana! is already running";
    if (SM.hold || SM.call_on || SM.hidden) return "Sora is in the call / hidden";
    if (!(SM.t > 0)) return "the summon gauge is empty (KH2: the Limit is offered while the gauge > 0)";
    if (!SL.ground) return "Sora is not free on the ground";
    if (sl_plimit()) return "a party Limit is running";
    return NULL;
}
static bool oh_can(void) { sl_load(); return oh_gate() == NULL; }
static void oh_request(void) { OH.req = 1; }

static bool oh_cmd_ok(int cmd) {
    if (OH.st != 2 || OH.time <= 0 || OH.blast_called || cmd < 525 || cmd > 527) return false;
    if (OH.cur == 0) return true;
    return OH.cur == 525 && SM.cslot == OH_SORA_SHOOT && SM.cclock >= 30.0f;   // (mset range 26: 257 from f30)
}
static void oh_abort(const char *why) {
    if (OH.st) LOG("[summon] ohana abort/end (%s)", why);
    OH.st = 0, OH.req = 0, OH.cmd_req = 0, OH.cur = 0, OH.blast_called = false;
}

static void oh_cmd_run(int cmd, const float feet[3], const SoraTotkEnemy *en, int n) {
    if (!oh_cmd_ok(cmd)) { OLOG("[summon] ohana cmd %d refused (%s)", cmd, OH.st != 2 ? "not in Ohana!" : OH.blast_called ? "Blast is running" : OH.time <= 0 ? "time over" : "a command is running"); return; }
    OH.cur = cmd, OH.area_t = 0;
    OH.tgt = oh_pick_target(en, n, feet);
    int k = -1;
    for (int i = 0; i < n; i++) if (en[i].actor == OH.tgt) k = i;
    if (cmd != 526 && k >= 0) SM.face = atan2f(en[k].pos[0] - SM.pos[0], en[k].pos[2] - SM.pos[2]);   // (LoK GUESS: aims at the target)
    else SM.face = S.face;
    sm_play(oh_stitch_slot_of(cmd));
    SM.blend = -1, SM.clock = 0, SM.win = -1, SM.nhit = 0, SM.atk_i = cmd == 527 ? 3 : 0, SM.tgt = OH.tgt;
    SM.cslot = oh_sora_slot_of(cmd), SM.cclock = 0;
    if (cmd == 525) OH.n_shoot++;
    else if (cmd == 526) OH.n_uke++;
    else OH.n_blast++, OH.blast_called = true;
    sm_cues_slot(SMC_SUMMON, SM.slot, -1, 0, SM.pos);
    sm_cues_slot(SMC_SORA, SM.cslot, -1, 0, feet);
    LOG("[summon] ohana CMD %d (%s): Stitch %d + Sora %d, target %llx, Limit time left %.0f f", cmd, cmd == 525 ? "Shoot" : cmd == 526 ? "Ukulele" : "Blast",
        SM.slot, SM.cslot, (unsigned long long)OH.tgt, OH.time);
}
// atkp 1210 (Power 0: the reaction alone): every enemy in reach, at the start of the move and then every Interval frames
static void oh_area(SoraTotkEnemy *en, int n, const float feet[3]) {
    int hit = 0;
    for (int k = 0; k < n; k++) {
        if (en[k].life <= 0 || sm_dist_cm(en[k].pos, feet) > OH_AREA_REACH_CM) continue;
        if (slm_hit_row(&en[k], 1210, feet, "ohana", 0x7fff) >= 0) hit++;
    }
    OLOG("[summon] ohana area attack (atkp 1210, ER %d): %d enemy(ies) staggered", sl_row(1210) ? sl_row(1210)->react : -1, hit);
}
static void oh_call_clock(float kh) {
    float fr = oh_sora_frames(SM.cslot, SM.cslot == OH_SORA_IDLE ? 300.0f : 100.0f), now = SM.cclock + kh, f[3];
    if (sm_feet(f)) sm_cues_slot(SMC_SORA, SM.cslot, SM.cclock, now > fr ? fr : now, f);
    SM.cclock = now;
    if (SM.cslot == OH_SORA_IDLE) { if (SM.cclock >= fr) SM.cclock = fmodf(SM.cclock, fr); }
    else if (SM.cclock > fr) SM.cclock = fr;
}

static void oh_start(const float feet[3]) {
    float before, cost = sl_pay(519, &before);
    OH.gauge_spent = before - SM.t;
    OH.st = 1, OH.ic = 0, OH.time = (float)sl_time(519), OH.cur = 0, OH.blast_called = false, OH.cmd_req = 0;
    OH.n_shoot = OH.n_uke = OH.n_blast = OH.n_hits = 0;
    SM.hold = SM.call_on = true, SM.cslot = SMS_CALL_END, SM.cclock = 0;
    SM.atk = false;
    sm_hold_start();
    oh_anchor(feet);
    SM.face = S.face;
    sm_fx_clear();
    sm_play(241);
    SM.clock = 0, SM.blend = -1;
    sm_cues_slot(SMC_SUMMON, 241, -1, 0, SM.pos);
    LOG("[summon] ohana START: gauge %.0f -> %.0f frames (cost %d x %.0f = %.0f, spent %.0f), Limit time %.0f f, intro Stitch 241 + Sora 253 (%.0f f), "
        "TotK's camera (LoK GUESS: KH2's intro camera shot is not rebuilt)", before, SM.t, sl_cost(519), SU.add_rate, cost, OH.gauge_spent, OH.time, sm_frames(241, 140.0f));
}
static void oh_end(const char *why, const float feet[3]) {
    LOG("[summon] ohana END (%s): %.0f of %d Limit frames left, %d Shoot, %d Ukulele, %d Blast, %d hits, gauge now %.0f", why, OH.time, sl_time(519), OH.n_shoot,
        OH.n_uke, OH.n_blast, OH.n_hits, SM.t);
    int se = sora_sfx_id("st_se51");   // the script's end sound (bank 598 #51)
    if (se >= 0) sora_sfx_play_at(se, 1.0f, feet);
    OH.st = 0, OH.cur = 0, OH.blast_called = false;
    SM.hold = SM.call_on = false;
    sm_hold_end();
    if (SM.acall > 0 && SM.off) SM.off(SM.acall);
    sm_fx_clear();
    SM.slot = -1, SM.atk = false;
    sm_place_beside(feet, "Ohana! ended");
    sm_play(SMS_IDLE);
    SM.band = SM_PBAND_STAND, SM.pause = 30;
}

// every update (sm_fps_late while Stitch is out). true = Stitch's draw is handled here
static bool oh_late(float kh) {
    float feet[3];
    if (SM.st == SM_OFF) {
        if (OH.st) oh_abort("summon gone");
        if (OH.req) OH.req = 0, LOG("[summon] ohana refused: no summon is out");
        return false;
    }
    bool has_feet = sm_feet(feet);
    if (OH.req) {
        OH.req = 0;
        sl_load();
        static float pose_buf[SM_MAXB * 12];
        const char *why = has_feet ? oh_gate() : "no Link position";
        if (!why && !(SM.slot_pose && SM.ach > 0 && SM.acall > 0 && SM.slot_pose(SM.ach, 205, 0, pose_buf) && SM.slot_pose(SM.acall, OH_SORA_UKE, 0, pose_buf)))
            why = "the Ohana! pose slots are missing (stitch 205, stitchcall 254-257)";
        if (why) { LOG("[summon] ohana refused: %s", why); sora_sfx_event("error", 1.0f); }
        else oh_start(feet);
    }
    if (!OH.st || !has_feet) return false;
    static SoraTotkEnemy en[32];
    int n = sora_totk_enemies(en, 32, 40.0f);
    if (n < 0) n = 0;
    bool handled = false;
    float w[3] = {0, 0, 0};
    if (OH.st == 1) {   // the intro
        OH.ic += kh;
        M.dead = 8, M.sub = -1;
        float c0 = SM.clock, fr = sm_frames(241, 140.0f);
        SM.clock = OH.ic > fr ? fr : OH.ic;
        oh_anchor(feet);
        SM.face = S.face;
        sm_cues_slot(SMC_SUMMON, 241, c0, SM.clock, SM.pos);
        if (OH.comp) oh_pose_off(241, SM.clock, SM.face, w);
        if (SM.ach > 0 && SM.pose && !SM.hidden) {
            float at[3] = {SM.pos[0] - w[0], feet[1] - w[1], SM.pos[2] - w[2]};
            if (SM.shadow) SM.shadow(SM.ach, feet[1], 1.0f);
            SM.pose(SM.ach, 241, SM.clock, at, SM.face, SM.u);
        }
        handled = true;
        if (!SM.call_on) {   // Sora's 253 is over (or a hit cut it short: then the Limit does not start)
            if (hurt_owns()) { oh_end("Sora was hit during the intro", feet); return false; }
            int se = sora_sfx_id("st_se50");   // the script's sound before the Limit starts (bank 598 #50)
            if (se >= 0) sora_sfx_play_at(se, 1.0f, feet);
            OH.st = 2;
            SM.hold = SM.call_on = true, SM.cslot = OH_SORA_IDLE, SM.cclock = 0;
            sm_hold_start();
            sm_play(SMS_IDLE);
            SM.blend = -1, SM.clock = 0;
            LOG("[summon] ohana: intro over after %.0f f, Limit running (time %.0f f): decide Shoot, Square Ukulele, Triangle Blast", OH.ic, OH.time);
        }
    }
    if (OH.st == 2) {
        M.dead = 8, M.sub = -1;
        if (!SM.call_on) { oh_end("Sora was hit", feet); return false; }
        OH.time -= kh;
        uint64_t pr = SL.pr;
        if (pr & MG_X) OH.cmd_req = 527;
        else if (pr & MG_Y) OH.cmd_req = 526;
        else if (pr & MG_A) OH.cmd_req = 525;
        if (OH.cmd_req) { int c = OH.cmd_req; OH.cmd_req = 0; oh_cmd_run(c, feet, en, n); }
        oh_anchor(feet);
        if (OH.cur) {
            float c0 = SM.clock, fr = sm_frames(SM.slot, 100.0f);
            SM.clock += kh;
            if (SM.clock > fr) SM.clock = fr;
            sm_cues_slot(SMC_SUMMON, SM.slot, c0, SM.clock, SM.pos);
            if (OH.cur != 526) {
                int h0 = SM.hits;
                sm_hit_window(en, n);
                OH.n_hits += SM.hits - h0;
            }
            const SlRow *A = sl_row(1210);
            if (OH.cur != 525 && A && SM.clock < fr && (OH.area_t -= kh) <= 0) OH.area_t += (float)(A->intv > 0 ? A->intv : 22), oh_area(en, n, feet);
            float sfr = oh_sora_frames(SM.cslot, fr);
            bool done = SM.clock >= fr && SM.cclock >= sfr;
            if (done && OH.cur == 527) { oh_end("Blast over", feet); return false; }
            if (done) {
                OH.cur = 0;
                SM.cslot = OH_SORA_IDLE, SM.cclock = 0;
                sm_play(SMS_IDLE);
                SM.blend = -1, SM.clock = 0, SM.face = S.face;
            }
        } else {
            SM.clock += kh;
            float fr = sm_frames(SMS_IDLE, 170.0f);
            if (fr > 0) SM.clock = fmodf(SM.clock, fr);
            SM.face = S.face;
        }
        if (OH.st == 2 && OH.time <= 0 && OH.cur != 527) { oh_end("Limit time over", feet); return false; }
        if (SM.ach > 0 && SM.pose && !SM.hidden) {
            float at[3] = {SM.pos[0], feet[1], SM.pos[2]};
            if (SM.shadow) SM.shadow(SM.ach, feet[1], 1.0f);
            SM.pose(SM.ach, SM.slot, SM.clock, at, SM.face, SM.u);
        }
        handled = true;
    }
    return handled;
}
