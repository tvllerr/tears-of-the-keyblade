// Sora in TotK (Tears of the Keyblade), s321 s1: the summon rows' own parts, a port of Legend of Kairi (sw-a41)
// runtime/sora_summon_pp.h (Genie's version, Peter Pan's Tinker Bell intro + his attack pick) and sora_summon_tink.h (Tinker
// Bell's light: it orbits Sora and heals 5 quarter hearts every 300 KH frames while Peter Pan is out). Included from
// sora_totk_summon.h (needs SM, SMD(), sm_feet, sm_frames, sm_play, sm_cues, S, the fx / sfx calls).
// KH2 facts (LoK's notes, recon/S138_HELPER_PPGENIE.md + S139_HELPER_TINK.md; P_EX330 / P_EX340 bdx, KH2 FM exe):
//   * Peter's act "appear" attaches him to Sora, plays his 231, Sora's A800 (252) and spawns Tinker Bell (her 231, 330 f,
//     attached to Sora; obj_leave at its end). Her "reraise" (reviving a KO'd Sora) is not built (LoK neither).
//   * then Peter's thread: the light ex330.7 (pp_fx_7) orbits Sora, and every 300 frames (the first at once) obj_add_hp(Sora, 5)
//     + ex330.5 (pp_fx_5) on Sora; until the summon ends (summon_is_tink_exist). Orbit: two angles A / B (+= speed x frametime);
//     idle speeds 4 deg / frame, R 40, H 16; for 72 frames after a heal 10 / 6 deg, R / H blend to 30 / 24 and back.
//   * Genie: one mesh with 4 version groups (alt 1 Valor .. 4 Final, sora_draw_actor_blade(actor, 0, v)); the cast picks a
//     RANDOM owned form (KH2 FUN_1403de460); the version commands 535-538 play his 90A (241) and swap at f20 (LoK GUESS).
//   * Peter's battle act: 203 (attack_small) in reach, 201 (attack_blow) when Sora's finisher hit that target (LoK: within 45
//     updates, GUESS window); 202 (the lunge) not used.
// Tears: the heal = sora_totk_link_set_life (quarter hearts, as Tears' Cure / items); "owned version" = form.h fm_unlocked
// (the Regional Phenomena temples, LoK's beasts); fx handles kept with sora_fx_serial (LoK g_fx_gen / smt_own).
#pragma once

#define SMX_TINK_IN 231   // her 80A (330 f)
static struct {
    int ach;              // Tinker Bell's draw actor (P_EX340)
    Mot ch[8];
    int nch;
    int stage;            // 0 = not drawn, 1 = her 231 (the intro)
    float clock, origin[3], face;
    int ver, force, pend; // Genie: the version on screen 1..4, the forced next one (TOTK_SORA_SGVER), a running 90A's target
} SMX;
static const char *const SMX_VER_NAME[4] = {"Valor", "Wisdom", "Master", "Final"};
static const int SMX_VER_CMD[4] = {535, 536, 537, 538};       // KH2 cmd ids (03system cmd)
static const int SMX_VER_FORM[4] = {FORM_VALOR, FORM_WISDOM, FORM_MASTER, FORM_FINAL};
static const int SMX_VER_LIMIT_LABEL[4] = {68, 70, 72, 27};   // cmd.bin labels of the version's first Limit (job S2)

// ---- Tinker Bell's light + heal (LoK sora_summon_tink.h)
#define TK_HEAL_Q 5          // obj_add_hp(Sora, 5): quarter hearts
#define TK_HEAL_PERIOD 300.0f
static struct {
    bool on;
    int fx, heal, log;
    float a, b, timer;
    int h, hh;
    uint32_t g, gh;          // sora_fx_serial at the spawn (a reused slot is not ours)
    float logt;
    int heals;
    uint32_t (*serial)(int);
} TK = {.fx = 1, .heal = 1, .h = -1, .hh = -1};
static bool smt_own(int *h, uint32_t g) {
    if (*h >= 0 && (!SM.fx_alive || !SM.fx_alive(*h) || (TK.serial && TK.serial(*h) != g))) *h = -1;
    return *h >= 0;
}
static int smt_spawn(const char *name, const float pos[3], float yaw, uint32_t *g) {
    int h = sora_fx_event(name, pos, yaw, SM.u);
    *g = h >= 0 && TK.serial ? TK.serial(h) : 0;
    return h;
}
static void smt_hide(void) {
    if (smt_own(&TK.h, TK.g) && SM.fx_kill) SM.fx_kill(TK.h);
    if (smt_own(&TK.hh, TK.gh) && SM.fx_kill) SM.fx_kill(TK.hh);
    TK.h = TK.hh = -1;
}
static void smt_stop(const char *why) {
    if (!TK.on) return;
    smt_hide();
    TK.on = false;
    LOG("[summon] tink stop (%s): the light is gone after %d heal(s)", why, TK.heals);
}
static void smt_start(void) {
    TK.on = true, TK.a = TK.b = 0, TK.timer = 0, TK.logt = 0, TK.heals = 0, TK.h = TK.hh = -1;
    LOG("[summon] tink start: Peter's entry is over, the light orbits Sora (heal %d quarter hearts every %.0f frames, first one now; light %s, heal %s)",
        TK_HEAL_Q, TK_HEAL_PERIOD, TK.fx ? "on" : "off (TOTK_SORA_TINKFX=0)", TK.heal ? "on" : "off (TOTK_SORA_TINKHEAL=0)");
}
static void smt_heal(const float feet[3]) {
    int32_t life = -1, mx = -1;
    int before = sora_totk_link_life(&life, &mx) == 1 ? life : -1, after = before;
    if (TK.heal && before > 0 && mx > 0 && SM.set_life) {
        int want = before + TK_HEAL_Q > mx ? mx : before + TK_HEAL_Q;
        if (SM.set_life(want) >= 0) after = want;
    }
    TK.heals++;
    LOG("[summon] tink heal #%d: Sora %d -> %d quarter hearts (+%d asked%s)", TK.heals, before, after, TK_HEAL_Q,
        !TK.heal ? ", TOTK_SORA_TINKHEAL=0: not applied" : before <= 0 ? ", Sora is down: not applied" : !SM.set_life ? ", no sora_totk_link_set_life" : "");
    if (!TK.fx) return;
    if (smt_own(&TK.hh, TK.gh) && SM.fx_kill) SM.fx_kill(TK.hh);
    TK.hh = smt_spawn("pp_fx_5", feet, S.face, &TK.gh);
    int se = sora_sfx_id("pp_se34");
    if (TK.hh >= 0 && se >= 0) sora_sfx_play_at(se, 1.0f, feet);
}
static float smt_wrap(float a) {
    const float pi = 3.14159265f;
    while (a > pi) a -= 2 * pi;
    while (a < -pi) a += 2 * pi;
    return a;
}
static void smt_tick(float kh) {
    if (!SMD()->tink || SM.st == SM_OFF || kh <= 0) return;
    if (!TK.on) {
        if (SM.st == SM_DISMISS || !SM.placed) return;
        bool entry_over = SM.slot != SMS_ENTRY || SM.clock >= sm_frames(SMS_ENTRY, 330.0f) - 0.01f;
        if (!entry_over) return;
        smt_start();
    }
    float feet[3];
    if (!sm_feet(feet)) return;
    TK.timer -= kh;
    if (TK.timer <= 0) smt_heal(feet), TK.timer = TK_HEAL_PERIOD;
    float sa = 0.06981300f, sb = 0.06981300f, R = 40.0f, H = 16.0f, u = TK.timer - 228.0f;
    if (u > 0) {
        float s = fabsf(u - 36.0f) / 36.0f;
        sa = 0.17453299f, sb = 0.10471999f;
        R = 40.0f * s + 30.0f * (1.0f - s), H = 16.0f * s + 24.0f * (1.0f - s);
    }
    TK.a = smt_wrap(TK.a + sa * kh), TK.b = smt_wrap(TK.b + sb * kh);
    float pos[3] = {feet[0] - R * sinf(TK.a) * SM.u, feet[1] + (140.0f - H * cosf(TK.b)) * SM.u, feet[2] + R * cosf(TK.a) * SM.u};
    float yaw = 1.57079633f - TK.a;
    if (smt_own(&TK.hh, TK.gh) && SM.fx_move) SM.fx_move(TK.hh, feet, S.face);
    if (!TK.fx) { if (TK.h >= 0) smt_hide(); return; }
    if (!smt_own(&TK.h, TK.g)) {
        TK.h = smt_spawn("pp_fx_7", pos, yaw, &TK.g);
        if (TK.h >= 0) LOG("[summon] tink: light spawned (handle %d) at %.2f %.2f %.2f", TK.h, pos[0], pos[1], pos[2]);
    } else if (SM.fx_move) SM.fx_move(TK.h, pos, yaw);
    if (TK.log) {
        TK.logt += kh;
        if (TK.logt >= 60.0f) TK.logt = 0, LOG("[summon] tink orbit: A %.2f B %.2f R %.1f H %.1f timer %.0f at %.2f %.2f %.2f", TK.a, TK.b, R, H, TK.timer, pos[0], pos[1], pos[2]);
    }
}

// ---- the rows' own actors (LoK smx_*)
static bool smx_ready(int d) { return !SM_DEF[d].tink || SMX.ach > 0; }
static bool smx_actors(int d) {   // after the row's own two: Tinker Bell's body, Genie's default version
    const SmDef *D = &SM_DEF[d];
    if (D->genie && SM.blade && SM.ach_d[d] > 0) SM.blade(SM.ach_d[d], 0, SMX.ver ? SMX.ver : 1);
    if (!D->tink || smx_ready(d)) return true;
    char m[700], p[700];
    if (!SMX.nch) {
        snprintf(m, sizeof m, "%s/tink_motion.bin", SM.dir);
        SMX.nch = mot_file_load(m, SMX.ch, 8);
        if (SMX.nch < 0) SMX.nch = 0;
    }
    snprintf(m, sizeof m, "%s/tink_model.bin", SM.dir), snprintf(p, sizeof p, "%s/tink_pose.bin", SM.dir);
    SMX.ach = SM.load(m, p);
    if (SMX.ach > 0 && SM.shape) SM.shape(SMX.ach, 0.12f, 0, 0, 0);
    LOG("[summon] draw actor: Tinker Bell %d%s", SMX.ach, SMX.ach > 0 ? "" : " (tink_model / tink_pose.bin missing: no Peter Pan)");
    return smx_ready(d);
}
static void smx_env(char *b, size_t n) {
    if (SMX.ach <= 0) return;
    char t[16];
    snprintf(t, sizeof t, ",%d", SMX.ach);
    strncat(b, t, n - strlen(b) - 1);
}
static void smx_body_off(void) { if (SM.off && SMX.ach > 0) SM.off(SMX.ach); }
static void smx_off(void) { smx_body_off(), smt_hide(); }
static void smx_reset(void) { SMX.stage = 0, SMX.pend = 0, smt_stop("summon over"); }

static bool smx_ver_owned(int v) { return v >= 1 && v <= 4 && fm_unlocked(SMX_VER_FORM[v - 1]); }
static void smx_set_ver(int v) {
    SMX.ver = v;
    if (SM.blade && SM.ach > 0) SM.blade(SM.ach, 0, v);
}
// the version command (535-538; job S2's Genie menu calls it): his 90A (241, 70 f), the parts swap at f20 (LoK GUESS)
__attribute__((unused)) static bool sm_genie_change(int v) {
    const SmDef *D = SMD();
    if (!D->genie || SM.st != SM_ACTIVE || SM.hold || SM.call_on) { LOG("[summon] Genie version change refused: Genie is not out and idle"); return false; }
    if (!smx_ver_owned(v)) { LOG("[summon] Genie version %d (%s Genie, cmd %d) refused: that Drive Form is not owned", v, SMX_VER_NAME[v - 1], SMX_VER_CMD[v - 1]); return false; }
    if (v == SMX.ver || SMX.pend || SM.atk) return false;
    SMX.pend = v;
    SM.atk_i = 0, SM.atk = true, SM.nhit = 0, SM.win = -1, SM.idle_t = 0;
    sm_play(241);
    sm_cues(SMC_SUMMON, sm_mot(241), -1, 0, SM.pos);
    LOG("[summon] Genie: %s Genie (cmd %d): 90A plays, the parts swap at f20", SMX_VER_NAME[v - 1], SMX_VER_CMD[v - 1]);
    return true;
}
static void smx_atk_tick(float c0, float c1) {
    if (!SMD()->genie || SM.slot != 241 || !SMX.pend) return;
    if (c0 < 20.0f && c1 >= 20.0f) smx_set_ver(SMX.pend), LOG("[summon] Genie: now %s", SMX_VER_NAME[SMX.ver - 1]);
    if (c1 >= sm_frames(241, 70.0f) - 0.01f) {
        if (SMX.ver != SMX.pend) smx_set_ver(SMX.pend);
        SMX.pend = 0;
    }
}
static int smx_limit_label(void) {
    const SmDef *D = SMD();
    if (D->genie) return SMX_VER_LIMIT_LABEL[(SMX.ver >= 1 && SMX.ver <= 4 ? SMX.ver : 1) - 1];
    return D->limit_label;
}
static void smx_cast(int d, const float feet[3]) {
    const SmDef *D = &SM_DEF[d];
    smx_reset();
    if (D->genie) {
        int own[4], n = 0;
        for (int v = 1; v <= 4; v++)
            if (smx_ver_owned(v)) own[n++] = v;
        int v = SMX.force >= 1 && SMX.force <= 4 ? SMX.force : n > 0 ? own[rand() % n] : 1;
        smx_set_ver(v);
        LOG("[summon] Genie: %s Genie (cmd %d) appears (%s; %d owned form(s): KH2 FUN_1403de460 picks one at random) version %d",
            SMX_VER_NAME[v - 1], SMX_VER_CMD[v - 1], SMX.force ? "TOTK_SORA_SGVER forced" : "random", n, v);
    }
    if (D->tink && SMX.ach > 0) {
        SMX.stage = 1, SMX.clock = 0, SMX.face = S.face;
        memcpy(SMX.origin, feet, sizeof SMX.origin);
        LOG("[summon] Tinker Bell flies in with Peter (her 231, attached to Sora)");
    }
}
static void smx_dismiss(void) {
    smt_stop("dismissed");
    if (!SMD()->tink || SMX.stage == 0) return;
    SMX.stage = 0;
    smx_off();
    LOG("[summon] Tinker Bell goes with the dismiss");
}
static void smx_late(float kh) {
    smt_tick(kh);
    if (!SMD()->tink || SMX.stage == 0 || SMX.ach <= 0 || !SM.pose) return;
    float f[3];
    if (sm_feet(f)) memcpy(SMX.origin, f, sizeof f), SMX.face = S.face;
    const Mot *m = mot_find(SMX.ch, SMX.nch, SMX_TINK_IN);
    float fr = m && m->frames ? (float)m->frames : 330.0f;
    SMX.clock += kh;
    if (SMX.clock >= fr) {
        SMX.stage = 0;
        smx_body_off();
        LOG("[summon] Tinker Bell leaves (end of her 231)");
        return;
    }
    if (SM.shadow) SM.shadow(SMX.ach, SMX.origin[1], 1.0f);
    SM.pose(SMX.ach, SMX_TINK_IN, SMX.clock, SMX.origin, SMX.face, SM.u);
}
// Peter Pan's pick (LoK smx_pick_atk): 201 on a target Sora's finisher hit within 45 updates, else 203; others: combo % natk
static int smx_pick_atk(uint64_t tgt) {
    const SmDef *D = SMD();
    if (!D->tink || D->natk < 3) return D->natk > 0 ? SM.combo % D->natk : 0;
    bool fin = tgt && tgt == g_sm_fin_actor && sora_totk_updates() - g_sm_fin_at <= 45;
    return fin ? 0 : 2;
}
