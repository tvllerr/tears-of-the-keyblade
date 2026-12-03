// sora_limit_core.h (s321 share4): Limit Form's Limit commands, their flights (Strike Raid's Keyblade, Infinity's shots; the
// base-form Keyblade throw flies the same way) and the Limit effects' frame triggers: the PURE rules, shared by Legend of Kairi
// (runtime/sora_limit.h + sora_limfx.h + sora_kbthrow.h = BotW's glue) and Tears of the Keyblade (tools/sora/driver/
// sora_totk_limit.h + sora_totk_kbthrow.h, through -I). Plan: recon/s321/S321_HELPER_SHARE.md section B.
// No LOG, no live keys, no clock, no game calls, no globals but const tables: state comes in by pointer, settings and KH2's
// powers / MP costs as values (Tears reads them from the installer's cmd.json / atkp.json, LoK compiles them in its glue).
// Host API (each game defines it before use):
//   static bool lmc_has_motion(int motion);   // the motion is in the bake (LoK / Tears: mot_of(motion) != NULL)
// The facts and GUESSES are written at sora_limit.h's head (KH2 FM data, projectiles_kh2 THROW_* / INFINITY_*, vector_homing
// re:0x3B7200); every number here is LoK's, unchanged.
#pragma once
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#ifndef LM_N
#define LM_N 4
#endif
#define LM_LABEL_TOP 23       // cmd label "Limit" (LoK cmd_s89_limit.bin) + the rows 24..27
#define LM_TARGET_R 1000.0f   // cm: a Limit's target when nothing is locked (GUESS; INFINITY_SEARCH 1000 in the script)
#define LM_SHOTS 32           // flights at once
#define LMC_HITS 16           // enemies one flight remembers per leg

typedef struct { int16_t motion; uint8_t need, act; } LmStep;  // need: 0 auto, 1 a press, 2 a press + the finisher
enum { LMA_NONE, LMA_RAID, LMA_JUDGMENT, LMA_SHOTS };
typedef struct { const char *name; int cmd, label; int n; LmStep st[8]; } LmCmd;  // (the MP cost: each game's own, LoK LM_COST)
static const LmCmd LM_CMDS[LM_N] = {
    {"Sonic Rave", 698, 24, 5, {{211, 0, 0}, {212, 1, 0}, {212, 1, 0}, {212, 1, 0}, {213, 2, 0}}},
    {"Last Arcanum", 701, 26, 7, {{221, 0, 0}, {222, 1, 0}, {223, 1, 0}, {224, 1, 0}, {225, 1, 0}, {226, 1, 0}, {227, 2, 0}}},
    {"Strike Raid", 704, 25, 7, {{231, 0, 0}, {232, 0, LMA_RAID}, {234, 0, 0}, {232, 1, LMA_RAID}, {234, 0, 0},
                                 {233, 2, LMA_JUDGMENT}, {234, 0, 0}}},
    {"Infinity", 683, 27, 7, {{241, 0, 0}, {242, 1, 0}, {243, 1, 0}, {244, 1, 0}, {245, 1, 0}, {246, 1, 0}, {247, 2, LMA_SHOTS}}},
};
enum { LMC_ATKP_RAID = 1866, LMC_ATKP_JUDGMENT = 1867, LMC_ATKP_SHOT = 1862 };  // the flights' atkp rows (their Power: the game's)

// one flight (KH cm / KH frames; world units for positions, to_u = the world units of one KH cm)
typedef struct {
    bool on, back;
    int kind, atkp, power, pct, nhit, fx;
    float t, life, speed, turn, r, spin, pos[3], dir[3];
    uint64_t target, hit[LMC_HITS];
    uint32_t target_id;  // (Tears: the target's id next to its actor; LoK 0)
    bool base;           // (LoK s261 kbthrow) base Sora's own blade
    int out;             // KH frames out before it turns back (0 = 24)
    uint8_t du_legs;     // (LoK s289 kbthrow) the duel opponent was hit on the way out (1) / back (2)
} LmShot;

static bool lmc_has_motion(int motion);

// ---- the Limit page (KH2 menu states: 0 ok, 2 "can't afford", 5 greyed; KH2's entry rule re:0x401D60 for spells, for Limits a GUESS)
static int lmc_top_state(bool in_limit, bool charging, float mp) { return in_limit && !charging && mp > 0 ? 0 : 5; }
static int lmc_row_state(int i, bool in_limit, bool charging, float mp, bool running, int cost) {  // cost < 0 = unknown (greyed)
    if (i < 0 || i >= LM_N || !in_limit || charging || mp <= 0 || running || cost < 0) return 5;
    return mp < cost ? 2 : 0;
}

// ---- the chain
enum { LMC_NEXT, LMC_DONE, LMC_CANCEL };
// the step that just ended -> the next one (*nx; a step that needs a press uses the queued one up), the end, or canceled (a
// follow-up with nothing queued: KH2 "Execute the attacks quickly, or the limit will be canceled!"). A motion missing from the
// bake is skipped. autof = the whole chain without presses (LoK live lmauto).
static int lmc_next(const LmCmd *c, int step, bool *queued, bool autof, int *nx) {
    int n = step + 1;
    while (n < c->n && !lmc_has_motion(c->st[n].motion)) n++;
    if (n >= c->n) return LMC_DONE;
    if (c->st[n].need && !*queued && !autof) return LMC_CANCEL;
    if (c->st[n].need) *queued = false;
    *nx = n;
    return LMC_NEXT;
}

// ---- the flights' start
// a motion's first frame of frame trigger <id> (8-byte rows: u16 frame, u8 id), else dflt (LoK sora.c mot_frame_trigger)
static float lmc_frame_trigger(const uint8_t *ft, int nft, int id, float dflt) {
    for (int i = 0; ft && i < nft; i++) {
        uint16_t fr;
        memcpy(&fr, ft + i * 8, 2);
        if (ft[i * 8 + 2] == id) return fr;
    }
    return dflt;
}
// the step's flight starts at: Raid / Judgment = frame trigger 9 (the release; default 8 / 27), the shots = trigger 7 (default 2)
static float lmc_spawn_at(int act, const uint8_t *ft, int nft) {
    return act == LMA_SHOTS ? lmc_frame_trigger(ft, nft, 7, 2) : lmc_frame_trigger(ft, nft, 9, act == LMA_JUDGMENT ? 27 : 8);
}
static LmShot *lmc_new(LmShot *pool, int n) {  // a free flight, zeroed (fx -1); NULL = all busy
    for (int i = 0; i < n; i++)
        if (!pool[i].on) { memset(&pool[i], 0, sizeof pool[i]); pool[i].fx = -1; return &pool[i]; }
    return NULL;
}
// Strike Raid's Keyblade (projectiles_kh2 THROW_*: speed 30 / frame, homing 0.087266 rad / frame; the Raid's hit radius 160
// (attack_set_radius); life 90): from the tip along his facing. act = LMA_RAID / LMA_JUDGMENT (atkp 1866 / 1867)
static void lmc_raid(LmShot *o, int act, int power, int pct, uint64_t target, const float tip[3], float face) {
    bool j = act == LMA_JUDGMENT;
    o->on = true, o->kind = act, o->atkp = j ? LMC_ATKP_JUDGMENT : LMC_ATKP_RAID, o->power = power, o->pct = pct;
    o->speed = 30, o->turn = 0.087266f, o->r = 160, o->life = 90, o->target = target;
    memcpy(o->pos, tip, sizeof o->pos);
    o->dir[0] = sinf(face), o->dir[1] = 0, o->dir[2] = cosf(face);
}
// Infinity's shot k of n (projectiles_kh2 INFINITY_*): first out in a ring in the plane across his facing (INFINITY_UP turned
// by 2 pi k / n), speed 16, homing 0.087266, life 150 + life_rand (the caller's rand() % 31), hit radius 80, atkp 1862
static void lmc_shot(LmShot *o, int k, int n, int power, int pct, int life_rand, const float tip[3], float face) {
    float fx = sinf(face), fz = cosf(face);
    float a = 6.283185f * (float)k / (float)n, up = cosf(a), side = sinf(a);
    o->on = true, o->kind = LMA_SHOTS, o->atkp = LMC_ATKP_SHOT, o->power = power, o->pct = pct;
    o->speed = 16, o->turn = 0.087266f, o->r = 80, o->life = 150 + (float)life_rand;
    memcpy(o->pos, tip, sizeof o->pos);
    o->dir[0] = fz * side, o->dir[1] = up, o->dir[2] = -fx * side;
}
// an enemy the shots may home on: alive, within LM_TARGET_R (dx, dz = KH cm from his feet)
static bool lmc_shot_cand(int32_t life, float dx, float dz) { return life > 0 && dx * dx + dz * dz < LM_TARGET_R * LM_TARGET_R; }
// shot k's target: -1 = the Limit's own target (the first 3, when it has one), else index k % nt of the candidates, -2 = none
static int lmc_shot_pick(int k, bool have_target, int nt) { return k < 3 && have_target ? -1 : nt ? k % nt : -2; }

// ---- the flight, every frame (LoK lm_frame)
static bool lmc_blade(const LmShot *o) { return o->kind == LMA_RAID || o->kind == LMA_JUDGMENT; }
// vector_homing (re:0x3B7200): turn dir (unit) toward aim by at most lim rad (slerp); aim need not be unit
static void lmc_home(float dir[3], const float aim_in[3], float lim) {
    float aim[3] = {aim_in[0], aim_in[1], aim_in[2]};
    float d = sqrtf(aim[0] * aim[0] + aim[1] * aim[1] + aim[2] * aim[2]);
    if (!(d > 1e-4f)) return;
    for (int c = 0; c < 3; c++) aim[c] /= d;
    float dot = dir[0] * aim[0] + dir[1] * aim[1] + dir[2] * aim[2];
    float ang = acosf(dot > 1 ? 1 : dot < -1 ? -1 : dot);
    if (ang <= lim) memcpy(dir, aim, 3 * sizeof(float));
    else if (ang > 1e-5f) {
        float u = lim / ang, sa = sinf(ang), a = sinf((1 - u) * ang) / sa, b = sinf(u * ang) / sa, l = 0;
        for (int c = 0; c < 3; c++) dir[c] = a * dir[c] + b * aim[c], l += dir[c] * dir[c];
        l = sqrtf(l);
        for (int c = 0; c < 3; c++) dir[c] /= l;
    }
}
// the part before the hits: the time, the aim (a blade on its way back: his chest = feet + 100 cm, caught within 60 cm or 60
// frames after its life, GUESS; else the target + 90 cm), the homing (the way back: no limit, GUESS), the move.
// tpos = the target's feet (NULL: no target / not found alive). true = caught (o->on false): the caller kills its fx + logs.
static bool lmc_fly(LmShot *o, float kh, const float feet[3], const float *tpos, float to_u) {
    o->t += kh;
    bool blade = lmc_blade(o);
    float aim[3];
    bool have = false;
    if (blade && o->back) {
        aim[0] = feet[0] - o->pos[0], aim[1] = feet[1] + 100 * to_u - o->pos[1], aim[2] = feet[2] - o->pos[2], have = true;
        float d = sqrtf(aim[0] * aim[0] + aim[1] * aim[1] + aim[2] * aim[2]);
        if (d < 60 * to_u || o->t > o->life + 60) { o->on = false; return true; }
    } else if (tpos)
        aim[0] = tpos[0] - o->pos[0], aim[1] = tpos[1] + 90 * to_u - o->pos[1], aim[2] = tpos[2] - o->pos[2], have = true;
    if (have) lmc_home(o->dir, aim, (blade && o->back) ? 9 : o->turn * kh);
    for (int c = 0; c < 3; c++) o->pos[c] += o->dir[c] * o->speed * kh * to_u;
    return false;
}
// the hit test: an enemy's feet e within the flight's radius (horizontal) and the flight -50..220 cm above them
static bool lmc_touch(const LmShot *o, const float e[3], float to_u) {
    float dx = e[0] - o->pos[0], dz = e[2] - o->pos[2], dy = o->pos[1] - e[1], r = o->r * to_u;
    return !(dx * dx + dz * dz > r * r || dy < -50 * to_u || dy > 220 * to_u);
}
// each enemy once a leg (nhit is cleared when a blade turns back): true = not hit before (now recorded)
static bool lmc_first_hit(LmShot *o, uint64_t actor) {
    int k = 0;
    while (k < o->nhit && o->hit[k] != actor) k++;
    if (k < o->nhit) return false;
    if (o->nhit < LMC_HITS) o->hit[o->nhit++] = actor;
    return true;
}
// after a hit on actor: a shot ends at its hit (true: the caller kills its fx); a blade turns back at its target
static bool lmc_hit_done(LmShot *o, uint64_t actor) {
    if (o->kind == LMA_SHOTS) { o->on = false; return true; }
    if (actor == o->target && !o->back) o->back = true, o->nhit = 0;
    return false;
}
// after the hits: a blade with no target reached turns back after `out` frames (0 = 24, GUESS) and spins (0.6 rad a frame
// about the vertical, GUESS: weapon_at takes a yaw); a shot ends at its life (true: the caller kills its fx)
static bool lmc_tail(LmShot *o, float kh) {
    bool blade = lmc_blade(o);
    if (blade && !o->back && o->t >= (o->out > 0 ? o->out : 24)) o->back = true, o->nhit = 0;
    if (!blade && o->t >= o->life) { o->on = false; return true; }
    if (blade) o->spin += 0.6f * kh;
    return false;
}
static int lmc_power(int power, int pct) {  // a flight's power: KH2 Power x pct %, rounded, >= 1
    int pw = (power * pct + 50) / 100;
    return pw < 1 ? 1 : pw;
}

// ---- the Limit effects (LoK s91 b5-limfx): the motions' frame trigger 1 (element = param) -> fx + SE "limit_fx_<el>"
static const struct { int16_t el, bone; } LF_EL[] = {  // bone: -1 feet (0x4000 / 0x0), -2 tip (0x4003), >= 0 skeleton bone
    {21, -2}, {22, -2}, {26, -1}, {27, -1}, {28, -1}, {29, -1}, {30, -1}, {31, -1}, {33, 178}, {38, -2}, {39, -1}, {40, -1},
    {41, 0x43}, {42, 0x43}, {43, -1}, {44, -1}, {45, -1}, {47, 0x43}, {48, 0xaa}, {49, 0x4e}, {50, 0x02}, {51, 0xb1}, {52, 0x55},
    {53, 0x28}, {54, 0x0b}, {55, -2}, {56, -2}, {57, -1}, {58, -1}};
#define LF_N 24  // live element fx followed at once
// an element's place for bone >= -1 (the caller puts bone -2 = the Keyblade tip itself): -1, no pose or a bone past the body's
// nb = his feet; else that bone of the playing pose (12 floats a bone, its place at +9; as sora_form.h fm_fx_bone_world)
static void lfc_pos(int bone, bool pose_ok, const float *pose, int nb, float face, const float feet[3], float to_u, float out[3]) {
    if (bone < 0 || !pose_ok || bone >= nb) { memcpy(out, feet, 12); return; }
    const float *q = pose + bone * 12 + 9;
    float s = sinf(face), c = cosf(face);
    out[0] = feet[0] + (c * q[0] + s * q[2]) * to_u, out[1] = feet[1] + q[1] * to_u, out[2] = feet[2] + (-s * q[0] + c * q[2]) * to_u;
}
// a new step (another motion slot / swing, or its clock went back): its frame-0 triggers fire too (scan from -1)
static bool lfc_restart(bool was_act, int slot, int swing, float clock, int cur_slot, int cur_swing, float cur_clock) {
    return !was_act || slot != cur_slot || swing != cur_swing || cur_clock < clock;
}
// the motion's next trigger in (from, clock] that is a Limit element (id 1 with an LF_EL param) or Infinity's charge (K435 =
// slot 984, id 9 -> "limit_charge" at the tip): its fx / SE name, bone and frame; *k = the next row to look at (start 0).
// false = none left.
static bool lfc_next(const uint8_t *ft, int nft, int slot, float from, float clock, int *k, char name[24], int *bone, float *at) {
    for (; ft && *k < nft; (*k)++) {
        const uint8_t *t = ft + *k * 8;
        uint16_t f;
        int16_t p1;
        memcpy(&f, t, 2), memcpy(&p1, t + 4, 2);
        if ((float)f <= from || (float)f > clock) continue;
        if (t[2] == 1) {
            int e = -1;
            for (size_t m = 0; m < sizeof LF_EL / sizeof *LF_EL; m++)
                if (LF_EL[m].el == p1) { e = (int)m; break; }
            if (e < 0) continue;
            snprintf(name, 24, "limit_fx_%d", p1);
            *bone = LF_EL[e].bone, *at = f, (*k)++;
            return true;
        }
        if (t[2] == 9 && slot == 984) {
            snprintf(name, 24, "limit_charge");
            *bone = -2, *at = f, (*k)++;
            return true;
        }
    }
    return false;
}
