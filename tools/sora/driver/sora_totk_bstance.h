// Sora in TotK (Tears of the Keyblade), s321 bstance: Legend of Kairi's battle stance (bstance / g_bs_on), ported EXACTLY
// from Sora in BotW (D:/SoraBotW/src/sw-a41/runtime/sora.c). Included by sora_totk.c after sora_totk_kbtog.h (it uses the
// motion layer, the blend, HU / A / GU / RO, MI and enemy_body).
//
// What LoK does (sw-a41 sora.c, the lines named here):
//   (s259 bstance, :577-582) KH2's battle stance: while a fight is on, idle / walk / run take the BATTLE variants (slot
//     id * 4 + 0, then 1: base Sora 0 / 4 / 8) and the field ones (3, 2) only as the fallback (mot_st :656-659, the order
//     {0, 1, 3, 2}). The Drive Forms have battle slots only, so nothing changes for them. Only the body Sora plays with
//     uses it; the menus and the hand pose keep mot_of (field). Default 1 since s260 (the user verified it, "worked great").
//   bs_tick (:7573-7618; the call :9648, every driving frame, after the kbtoggle press and before this frame's idle / walk /
//     run pick): a fight = a live enemy within BS_RANGE_CM of Sora (sqrt(hd^2 + dy^2), dy at the enemy's centre), or a
//     hit on Sora (S.special == SP_DAMAGE). With kbfield on (LoK's default, and always on in Tears) the range is
//     g_bs_kbf_cm 3400 cm (s288 port, user 34 m; "kbfieldcm"). He relaxes g_bs_hold (3 s, GUESS: the user's "a few seconds
//     after") after the last such frame: the hold counts KH frames (60 a second) down by the frame's KH time. At a switch on
//     the ground (idle / walk / run, no special) the pose drawn last is frozen as the from-pose and the other variant
//     blends in over KH_LOOP_BLEND, walk / run keeping the cycle's phase; in a swing / the air nothing changes until the
//     next idle / walk / run. bsnoanimal (:641-654, default 1): Animal_* (except Animal_Wolf_* / Animal_Bear_*) is no fight.
//   kb_hid (:10052): the Keyblade is never hidden while the battle stance is on (kbfield && !g_bs_on && ...). The kbdrawfx
//     flash fires on that flip too (LoK: "kbfield / kbtoggle / the battle stance").
//   Log (LoK's words): "bstance: battle ON|off (enemy in range | Sora was hit | hold over | key off, nearest enemy N cm of
//     n, range R, hold H s), motion m -> the other variant, blended | kept (next idle / walk / run takes the variant)",
//     then "bstance: slot s at clock c" on a switch.
//
// Tears (this file):
//   the enemies = sora_totk_enemies (the exe's list: names "Enemy_*" only, so bsnoanimal never meets an Animal_* there;
//     the rule is kept for an exact port), alive = Tears' targets_build rule (life != 0; -1 = no Life component, kept),
//     the centre = the feet + half the body height (hits.h enemy_body, as Tears' targets_build).
//   a hit on Sora = KH2's hurt reaction plays (HU.on, sora_totk_hurt.h: Tears' SP_DAMAGE).
//   "a special" = a swing / hurt / guard / roll / the climb's held pose (A.special, HU.on, GU.on, RO.on, S.hold: the
//     motion owners of pick_motion).
//   "driving" = the free-play block (Sora drawn, no event / load, KH2's menu closed) and Sora's own motion drawn (no
//     mimic: MI.cls == MC_NONE; LoK's puppet path never ticks bs_tick). Elsewhere the state and its hold stand still.
//
// Settings (sora_totk_cfg: env, else totk.ini without "TOTK_"; LoK's live keys as env read at start):
//   TOTK_SORA_BSTANCE=0|1 (default BSTANCE_DEFAULT 1 = LoK g_bstance; 0 = always the field variants, exactly the driver
//     before this file), TOTK_SORA_BSTANCE_CM=<cm> (3400 = LoK kbfieldcm, kbfield being on), TOTK_SORA_BSTANCE_HOLD=<tenths
//     of a second> (30 = LoK bstancehold), TOTK_SORA_BSTANCE_LOG=0|1 (1 = LoK bstancelog), TOTK_SORA_BS_NOANIMAL=0|1 (1).
//
// Host test: tools/sora/driver/bstance_test.c (SORA_BSTANCE_HOST: the pure part only, no game calls).
#pragma once
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#ifndef BSTANCE_DEFAULT
#define BSTANCE_DEFAULT 1           // (LoK sora.c:617 g_bstance = 1; default since s260, the user verified it)
#endif
#define BS_KBF_CM 3400.0f           // (LoK sora.c:637 g_bs_kbf_cm: the range with kbfield on, user 34 m)
#define BS_HOLD_S 3.0f              // (LoK sora.c:636 g_bs_hold, GUESS 3 s)
#define BS_KH_FPS 60.0f             // (LoK KH_FPS)

// ---- the pure rules (no game: bstance_test.c)
typedef struct {
    bool on;       // LoK g_bs_on: a fight is on (or its hold still runs); always false with the key off
    float left;    // LoK g_bs_left: KH frames of the hold left
    bool hit;      // (the last tick's reason, for the log)
} BsState;

// LoK sora.c:656 mot_st: the battle variant order for idle / walk / run
static const int *bsg_var(void) {
    static const int var[] = {0, 1, 3, 2};
    return var;
}
// LoK bs_animal_skip's name rule (sora.c:645-654): Animal_* is no fight, except Animal_Wolf_* / Animal_Bear_*
static bool bsg_animal(const char *nm, bool noanimal) {
    if (!noanimal || !nm || strncmp(nm, "Animal_", 7)) return false;
    return strncmp(nm + 7, "Wolf_", 5) && strncmp(nm + 7, "Bear_", 5);
}
// LoK bs_tick's distance (sora.c:7577-7582): sqrt(hd^2 + dy^2) of one target
static float bsg_dist(float hd, float dy) { return sqrtf(hd * hd + dy * dy); }
// LoK bs_tick's state part (sora.c:7576-7591). nd = the nearest enemy (cm, < 0 none), hit = Sora's hurt reaction plays,
// kh = this frame's KH frames. Returns true when g_bs_on changed (b->on = the new state).
static bool bsg_tick(BsState *b, bool key, float nd, float range_cm, bool hit, float hold_s, float kh) {
    bool fight = false;
    b->hit = false;
    if (key) {
        b->hit = hit;
        fight = hit || (nd >= 0 && nd < range_cm);
    }
    if (fight) b->left = hold_s * BS_KH_FPS;
    else if (b->left > 0) b->left -= kh;
    bool on = key && (fight || b->left > 0);
    if (on == b->on) return false;
    b->on = on;
    if (!on) b->left = 0;
    return true;
}
// LoK bs_tick's switch phase (sora.c:7598-7611): the walk / run cycle's phase -> the clock in the new motion
// (lo = the loop start when the motion loops past it, else 0). idle (or a motion without frames) = 0.
static float bsg_phase(int frames, int loop, int flags, float clock) {
    if (frames <= 0) return 0;
    bool lp = (flags & 1) && frames > loop;
    float lo = lp ? (float)loop : 0, ph = (clock - lo) / ((float)frames - lo);
    return ph < 0 ? 0 : ph > 1 ? 1 : ph;
}
static float bsg_clock(int frames, int loop, int flags, float ph) {
    if (frames <= 0) return 0;
    bool lp = (flags & 1) && frames > loop;
    float lo = lp ? (float)loop : 0;
    return lo * (ph > 0) + ph * ((float)frames - lo);
}

#ifndef SORA_BSTANCE_HOST
// =====================================================================================================================
// The game glue (sora_totk.c: bstance_init in the init list after kbtog_init, bstance_tick in the free-play block after
// kbtog_post, bstance_on in mot_st + the weapon line)
static int g_bs_key = BSTANCE_DEFAULT, g_bs_log = 1, g_bs_noanimal = 1;
static float g_bs_cm = BS_KBF_CM, g_bs_hold = BS_HOLD_S;
static BsState g_bs;
static unsigned g_bs_switches;

static bool bstance_on(void) { return g_bs.on; }   // (sora_totk.c mot_st, kbtog_weapon_hidden)
static void bstance_init(void) {
    const char *e;
    if ((e = sora_totk_cfg("TOTK_SORA_BSTANCE")) && *e) g_bs_key = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_BSTANCE_CM")) && *e) g_bs_cm = atof(e) > 0 ? (float)atof(e) : BS_KBF_CM;   // (LoK kbfieldcm: v > 0 else 3400)
    if ((e = sora_totk_cfg("TOTK_SORA_BSTANCE_HOLD")) && *e) g_bs_hold = atof(e) >= 0 ? (float)atof(e) / 10 : BS_HOLD_S;   // (LoK bstancehold)
    if ((e = sora_totk_cfg("TOTK_SORA_BSTANCE_LOG")) && *e) g_bs_log = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_BS_NOANIMAL")) && *e) g_bs_noanimal = *e != '0';
    const Mot *f = mot_var(MOT_IDLE, bsg_var());
    if (g_bs_key)
        LOG("bstance on: KH2's battle stance while an enemy is within %.0f cm or Sora is hit, %.1f s hold (battle idle slot %d%s)",
            g_bs_cm, g_bs_hold, f ? f->slot : -1, f && (f->slot & 3) != 0 ? ": no battle variant baked, the field one" : "");
    else LOG("bstance off: always the field stance (TOTK_SORA_BSTANCE=1 = LoK's battle stance)");
}
// the nearest live enemy (cm, -1 none) and how many were listed (LoK bs_tick's loop over targets_build)
static float bs_nearest(const float p[3], int *count) {
    SoraTotkEnemy es[32];
    int n = sora_totk_enemies(es, 32, g_bs_cm / 100.0f + 5.0f), m = 0;   // (radius in metres from Link; the cm test below decides)
    float nd = -1;
    for (int i = 0; i < n; i++) {
        if (es[i].life == 0) continue;   // (Tears' targets_build: alive; -1 = no Life component, kept)
        m++;
        float br = g_hit_r, bh = g_hit_h;
        enemy_body(es[i].name, &br, &bh);
        float dx = (es[i].pos[0] - p[0]) * 100, dz = (es[i].pos[2] - p[2]) * 100, dy = -((es[i].pos[1] + bh * 0.5f) - p[1]) * 100;
        float d = bsg_dist(sqrtf(dx * dx + dz * dz), dy);
        if (nd >= 0 && d >= nd) continue;
        if (d < g_bs_cm && bsg_animal(es[i].name, g_bs_noanimal)) {   // (bsnoanimal; names only looked at in range)
            static uint64_t said[32];   // (LoK: each animal logged once)
            static int ns;
            bool known = false;
            for (int j = 0; j < 32 && !known; j++) known = said[j] == es[i].actor;
            if (!known && g_bs_log) said[ns++ & 31] = es[i].actor, LOG("bsnoanimal: %s is no fight (no battle stance)", es[i].name);
            continue;
        }
        nd = d;
    }
    if (count) *count = m;
    return nd;
}
// LoK bs_tick: one driving update (p = Link's feet, metres; kh = this update's KH frames)
static void bstance_tick(const float p[3], float kh) {
    if (MI.cls != MC_NONE) return;   // (LoK: the puppet path never ticks bs_tick)
    int ntg = 0;
    float nd = g_bs_key ? bs_nearest(p, &ntg) : -1;
    if (!bsg_tick(&g_bs, g_bs_key, nd, g_bs_cm, HU.on, g_bs_hold, kh)) return;
    bool on = g_bs.on, special = A.special || HU.on || GU.on || RO.on || S.hold;
    const Mot *nm = S.mot && !special && S.motion >= MOT_IDLE && S.motion <= MOT_RUN ? mot_st(S.motion) : NULL;
    bool sw = nm && nm != S.mot, blend = false;
    if (sw) {
        // the from-pose: a blend already running keeps its last drawn pose (g_glast), else the pose of the old variant now
        int nb = sora_draw_bone_count();
        if (nb > 0 && nb <= POSE_BUF_BONES &&
            ((g_gblend >= 0 && g_glast_ok) || sora_draw_slot_pose(S.mot->slot, S.clock, g_glast)))
            g_glast_ok = true, blend = true;
        float ph = S.motion != MOT_IDLE ? bsg_phase(S.mot->frames, S.mot->loop, S.mot->flags, S.clock) : 0;
        S.mot = nm, S.clock = bsg_clock(nm->frames, nm->loop, nm->flags, ph);
        if (blend) g_gblend = 0, g_glen = KH_LOOP_BLEND, g_lblend_motion = S.motion;
        g_bs_switches++;
    }
    if (g_bs_log) {
        LOG("bstance: battle %s (%s, nearest enemy %.0f cm of %d, range %.0f, hold %.1f s), motion %d %s, world %.2f s", on ? "ON" : "off",
            !g_bs_key ? "key off" : g_bs.hit ? "Sora was hit" : on ? "enemy in range" : "hold over", nd, ntg, g_bs_cm, g_bs_hold, S.motion,
            !sw ? "kept (next idle / walk / run takes the variant)" : blend ? "-> the other variant, blended" : "-> the other variant, cut",
            sora_totk_world_s());
        if (sw) LOG("bstance: slot %d at clock %.1f", S.mot->slot, S.clock);
    }
}
#endif  // SORA_BSTANCE_HOST
