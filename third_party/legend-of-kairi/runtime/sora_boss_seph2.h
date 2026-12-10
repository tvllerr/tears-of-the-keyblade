// (s324 seph2) KH2 Final Mix's Sephiroth (obj N_HB630) STAGE 2: KH2's phase picks (btl_hard / rvg_hard / btl_super_hard /
// rvg_super_hard), power_up, the Heartless Angel, Shadow Flare (small + large), Meteor, the fire wall that pulls Sora in
// (atk_faiga_wall), the moves they push (move_run_target / move_run_roll / move_slide_roll / move_hop) and KH2's ground rule for his
// warps. Pure C (included at the end of sora_boss_seph.h): the glue (sora_boss_seph2_glue.h) draws the effects, plays the sounds,
// applies the hits / the pull / the Angel to Link. ONLY for a Sephiroth made while the live key `seph` is 2 (o->sp_stage 2); a stage 1
// Sephiroth (seph 1) never reaches this file's acts.
//
// KH2 FACTS (V = verified): his bdx (D:/KH2Extract/kh2_sixth/original/obj/N_HB630.bdx, decoded: sb/s324/bossrecon/N_HB630.lite.txt,
// line labels below), his mset range / frame triggers (sb/s324/bossrecon/N_HB630.trig.txt), 00battle.bin atkp rows (re-read s324
// seph2), the KH2 FM exe (Ghidra headless, sb/s324/seph2/gh/out): vacuum_create's pull (FUN_1403f9130), obj_start_mpdrive
// (FUN_1403d4a20 -> FUN_1403c20a0), bg_get_random_pos' ground check (FUN_1403f4180 / fallback FUN_1403f3dd0).
// G = GUESS (named on each line). Every pick below is the script's own order of random tests (random_getf < x).
#pragma once


// events of stage 2 for the glue (o->sp_ev2; the glue logs / acts, then clears them)
enum {
    HLS2_ANGEL_FX = 1,      // the Heartless Angel's trigger: effects 20 / 21 / 22 on Sora (V L5513)
    HLS2_ANGEL_HIT = 2,     // 60 frames later: attack 1697 strikes, Sora's HP -> 1, MP -> 0 + MP Charge (V L5513)
    HLS2_POWER = 4,         // power_up starts (V L8919: the gray light 96 / 96 / 96 over 30 frames)
    HLS2_POWER_DONE = 8,    // power_up is over: W68 = 1 (V L9259)
    HLS2_VAC_ON = 16,       // the fire wall's vacuum is made (V L8666)
    HLS2_VAC_OFF = 32,      // ... destroyed (V L8889: 217's trigger, or the act ends, L8912)
    HLS2_METEOR = 64,       // atk_meteor: he is at its cast point W16 (the light 64 / 48 / 80 over 60 frames, V L7202)
    HLS2_METEOR_END = 128,  // ... the rocks are over: he is back at W32
    HLS2_FLARE = 256,       // a Shadow Flare's orbs start (o->fl_n of them)
    HLS2_PICK_FB = 512,     // a warp found no floor in any sector at any radius: KH2's fallback = the floor under Sora (V FUN_1403f3dd0)
    HLS2_PHASE2 = 1024,     // OBJ_DAMAGE's super hard: damage_exec_reaction + power_up (V)
};
enum { HLSH_FREE = 0, HLSH_FLARE, HLSH_ROCK, HLSH_IMPACT, HLSH_PILLAR };
enum { HLFL_HOVER = 1, HLFL_HOME, HLFL_BACK };  // a flare orb: round Sora while its spawner runs, homing at him, sent back at Sephiroth

// ---- bg_get_random_pos' ground check (V FUN_1403f4180, KH2 FM exe): 8 sectors at angles a0 + (k + 1) x pi / 4; each = a vertical ray
// at radius r from 200 cm above to 1200 cm below c's height (V constants -200 / 1200, KH2 y down); floor hit -> a line from c to the
// point at radius r + 20 and 100 cm over that floor (V 20 / 100): clear -> that floor point. 8 fails -> r - 100 (V), again while
// r >= r0; none -> the floor under c itself (V FUN_1403f3dd0, the same ray at c). r starts uniform in [r0, r1] (V re:0x42EAD0 ->
// FUN_1403f3fa0); a0 = G: random (KH2's start sector comes from its global counter, here one random draw).
// g_hl_ground_kh(x, z, y_hint, *y): KH2's ray (200 above .. 1200 below y_hint); g_hl_clear(a, b): nothing between a and b. NULL (host
// tests) = floor everywhere at y_hint / always clear.
static bool (*g_hl_ground_kh)(float x, float z, float y_hint, float *y);
static bool (*g_hl_clear)(const float a[3], const float b[3]);
static bool hl_sp2_floor(float x, float z, float y_hint, float *y) {
    *y = y_hint;
    return !g_hl_ground_kh || g_hl_ground_kh(x, z, y_hint, y);
}
// -> true = a sector point; false = the fallback (out = the floor under c, or c)
static bool hl_sp2_pick(HlObj *o, const float c[3], float r0, float r1, float out[3]) {
    float a0 = hl_rnd(o) * 2 * HL_PI;
    for (float r = hl_range(o, r0, r1); r >= r0 - 0.01f; r -= 100.0f) {
        for (int k = 0; k < 8; k++) {
            float a = a0 + (float)(k + 1) * (HL_PI / 4), y;
            float x = c[0] + sinf(a) * r, z = c[2] + cosf(a) * r;
            if (!hl_sp2_floor(x, z, c[1], &y)) continue;
            float from[3] = {c[0], c[1] + 100.0f, c[2]}, to[3] = {c[0] + sinf(a) * (r + 20.0f), y + 100.0f, c[2] + cosf(a) * (r + 20.0f)};
            if (g_hl_clear && !g_hl_clear(from, to)) continue;
            out[0] = x, out[1] = y, out[2] = z;
            return true;
        }
    }
    float y;
    out[0] = c[0], out[2] = c[2], out[1] = hl_sp2_floor(c[0], c[2], c[1], &y) ? y : c[1];
    o->sp_ev2 |= HLS2_PICK_FB;
    return false;
}

static inline void hl_sp2_fx(HlObj *o, int el) {  // obj_effect_start(_bind) of his own PAX element el (the glue starts it)
    if (o->sp_nfx < 12) o->sp_fx[o->sp_nfx++] = el;
}
static int hl_sp2_shot_new(HlObj *o, int kind) {
    for (int k = 0; k < HL_SP_SHOTS; k++)
        if (!o->shot[k].kind) {
            memset(&o->shot[k], 0, sizeof o->shot[k]);
            o->shot[k].kind = (uint8_t)kind, o->shot[k].ph = 1, o->shot_ev |= 1u << k;
            return k;
        }
    return -1;
}
static void hl_sp2_shot_end(HlObj *o, int k) {
    if (k < 0 || k >= HL_SP_SHOTS || !o->shot[k].kind) return;
    o->shot[k].kind = HLSH_FREE, o->shot_ev |= 1u << k;
}
static int hl_sp2_shots_live(const HlObj *o, int kind) {
    int n = 0;
    for (int k = 0; k < HL_SP_SHOTS; k++) n += o->shot[k].kind && (!kind || o->shot[k].kind == kind);
    return n;
}
static void hl_sp2_vac(HlObj *o, bool on) {
    if (o->vac == on) return;
    o->vac = on, o->sp_ev2 |= on ? HLS2_VAC_ON : HLS2_VAC_OFF;
    if (on) memcpy(o->vac_p, o->pos, sizeof o->vac_p);
}

// ---- the fire wall's vacuum on Sora (V FUN_1403f9130, KH2 FM exe): within range 2000 cm, the pull per frame = the flat direction to
// the vacuum x clamp(weight / 100 x power 6, 6, 6) (= 6 cm) x clamp((d - near 250) x rate 0.01, -1, 1) x 1.0: 6 cm a frame toward him
// from 350 cm out, 0 at 250, pushed OUT inside 250 (down to -6). -> the flat move (cm) for this frame into mv[2]; false = no pull
static bool hl_sp2_vac_pull(const HlObj *o, const float feet[3], float mv[2]) {
    mv[0] = mv[1] = 0;
    if (!o->vac) return false;
    float dx = o->vac_p[0] - feet[0], dz = o->vac_p[2] - feet[2], d = sqrtf(dx * dx + dz * dz);
    if (d > 2000.0f || d < 1e-3f) return false;
    float f = (d - 250.0f) * 0.01f;
    f = f > 1 ? 1 : f < -1 ? -1 : f;
    mv[0] = dx / d * 6.0f * f, mv[1] = dz / d * 6.0f * f;
    return true;
}
// (s325 seph2fix, GUESS BotW rule, KH2's arena has no ledge / water) may the pull move Sora along mv? Not when the ground 50 / 100 /
// 150 cm ahead along mv is missing (BotW's ray finds no floor over deep water) or more than 100 cm under his feet. s325 lab s2a:
// with one ray 50 cm ahead and a 250 cm drop the pull took Link to a 170 cm bank, he walked off it into a lake and swam (no driven
// frame: every Heartless stands still and hides until he is out). g_hl_ground_kh NULL (host tests) = flat ground everywhere.
static bool hl_sp2_pull_ground_ok(const float feet[3], const float mv[2]) {
    float l = sqrtf(mv[0] * mv[0] + mv[1] * mv[1]);
    if (l < 1e-3f || !g_hl_ground_kh) return true;
    for (int k = 1; k <= 3; k++) {
        float gy, a = 50.0f * (float)k;
        if (!g_hl_ground_kh(feet[0] + mv[0] / l * a, feet[2] + mv[1] / l * a, feet[1], &gy) || gy < feet[1] - 100.0f) return false;
    }
    return true;
}

// ---- Shadow Flare (V L5749 (count, time): small = (3, 120) L5736, large = (10, 420) L7189). Motion 206 (blend 8); its trigger 1
// (206 frame trigger 9 @25) starts the spawner thread (V L5879): one orb every 2 frames (V L6050(2)), the first at a random angle, the
// next turned 2 pi / count; an orb's place = Sora + roty(angle) of (0, 0..150 up, 200..300 ahead) (V random_range(-150, 0) /
// (200, 300), KH2 y down). An orb (V L6201): attack 1170 r50, effect 2; it follows its place round Sora (V L6523: its speed + 0.3 a
// frame up to 30 when farther than 300, else x 0.95 down to 1, never past the place) while the spawner runs; once the last orb is
// made (V L6040: s72 = 0) every orb homes (V L6961): 20 cm a frame, vector_homing 0.5236 rad (30 deg) a frame at Sora, for 300
// frames (V L6065(300)), then it fades (V L6932(8)). Its hit ends it. Sent back (V L6686 attack_is_reflect -> L6740): it flies flat
// at Sephiroth 20 cm a frame for 300 frames with attack 1636 r50 (G: on him). The time arg (120 / 420) = only how long the spawner
// thread lives after (V L873(s64)): nothing else reads it (G reading).
static void hl_sp2_flare_start(HlObj *o, int n) {
    o->fl_n = o->fl_left = n, o->fl_t = 2, o->fl_ang = hl_rnd(o) * 2 * HL_PI;
    o->sp_ev2 |= HLS2_FLARE;
}
static void hl_sp2_home(float d[3], const float v[3], float max_ang) {  // vector_homing (G: turn d toward v by at most max_ang)
    float l = sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
    if (l < 1e-3f) return;
    float c = (d[0] * v[0] + d[1] * v[1] + d[2] * v[2]) / l;
    c = c > 1 ? 1 : c < -1 ? -1 : c;
    float ang = acosf(c);
    if (ang <= max_ang) { for (int j = 0; j < 3; j++) d[j] = v[j] / l; return; }
    float u = max_ang / ang;
    for (int j = 0; j < 3; j++) d[j] += (v[j] / l - d[j]) * u;
    float n = sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
    if (n > 1e-4f) for (int j = 0; j < 3; j++) d[j] /= n;
}
static void hl_sp2_flare_frame(HlObj *o, const float tgt[3]) {
    if (o->fl_left > 0 && (o->fl_t -= 1) <= 0) {
        int k = hl_sp2_shot_new(o, HLSH_FLARE);
        if (k >= 0) {
            HlShot *s = &o->shot[k];
            float r = hl_range(o, 200.0f, 300.0f);
            s->off[0] = sinf(o->fl_ang) * r, s->off[1] = hl_range(o, 0.0f, 150.0f), s->off[2] = cosf(o->fl_ang) * r;
            for (int j = 0; j < 3; j++) s->p[j] = tgt[j] + s->off[j];
            s->ph = HLFL_HOVER, s->sp = 0, s->flare = 1;
        }
        o->fl_ang += 2 * HL_PI / (float)(o->fl_n > 0 ? o->fl_n : 1);
        o->fl_left--, o->fl_t = 2;
        if (o->fl_left == 0)  // (V L6040: the spawner is done: its orbs home)
            for (int q = 0; q < HL_SP_SHOTS; q++) {
                HlShot *s = &o->shot[q];
                if (s->kind != HLSH_FLARE || s->ph != HLFL_HOVER) continue;
                float aim[3] = {tgt[0] - s->p[0], tgt[1] + 100.0f - s->p[1], tgt[2] - s->p[2]}, l = sqrtf(aim[0] * aim[0] + aim[1] * aim[1] + aim[2] * aim[2]);
                for (int j = 0; j < 3; j++) s->d[j] = l > 1e-3f ? aim[j] / l : (j == 2);
                s->ph = HLFL_HOME, s->t = 300, o->shot_ev |= 1u << q;
            }
    }
}

// ---- atk_meteor's rocks (V L7515: 60 rocks, one every 10 frames; L7588 one rock): start = his place + his facing x 100 + a random
// flat offset 300..1000 cm (V L632(300, 1000), G: any angle), 1000..1500 cm over the ground under him (V obj_step_pos - random_range
// (1000, 1500); G: Sora's floor stands in for the ground under the aloft Sephiroth). Aim: with chance p (V s64, from 0.1) Sora's own
// feet (p back to 0.1), else a point 300..700 cm from Sora toward the start (flat) (p + 0.1). A rock (V L7893): effect 33, attack 1635
// r100; speed 30 cm a frame + 1 a frame up to 80 (V L8075(180, 30, 1, 80): G reading of the struct), its scale 0 -> 1 by 0.1 a frame
// (G: V L8102(0, 0.1, 1)), 180 frames at most; when it meets the ground (V attack_is_hit_bg; G: the floor height at its aim point,
// read once) -> effect 34 + attack 1637 r250 h250 for 60 frames there (V L8170).
static void hl_sp2_rock_new(HlObj *o, const float tgt[3]) {
    int k = hl_sp2_shot_new(o, HLSH_ROCK);
    if (k < 0) return;
    HlShot *s = &o->shot[k];
    float a = hl_rnd(o) * 2 * HL_PI, r = hl_range(o, 300.0f, 1000.0f);
    s->p[0] = o->pos[0] + sinf(o->face) * 100.0f + sinf(a) * r;
    s->p[2] = o->pos[2] + cosf(o->face) * 100.0f + cosf(a) * r;
    s->p[1] = tgt[1] + hl_range(o, 1000.0f, 1500.0f);
    float aim[3];
    if (hl_rnd(o) < o->mt_p) {
        memcpy(aim, tgt, sizeof aim);
        o->mt_p = 0.1f;
    } else {
        float dx = s->p[0] - tgt[0], dz = s->p[2] - tgt[2], l = sqrtf(dx * dx + dz * dz), m = hl_range(o, 300.0f, 700.0f);
        if (l < 1e-3f) dx = 0, dz = 1, l = 1;
        aim[0] = tgt[0] + dx / l * m, aim[2] = tgt[2] + dz / l * m, aim[1] = tgt[1];
        o->mt_p += 0.1f;
    }
    float gy;
    s->gy = hl_sp2_floor(aim[0], aim[2], aim[1], &gy) ? gy : aim[1];
    aim[1] = s->gy;
    float v[3] = {aim[0] - s->p[0], aim[1] - s->p[1], aim[2] - s->p[2]}, l = sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
    for (int j = 0; j < 3; j++) s->d[j] = l > 1e-3f ? v[j] / l : (j == 1 ? -1.0f : 0.0f);
    s->sp = 30.0f, s->scale = 0, s->t = 180;
}
static void hl_sp2_meteor_frame(HlObj *o, const float tgt[3]) {
    if (o->mt_left > 0 && (o->mt_t -= 1) <= 0) {
        hl_sp2_rock_new(o, tgt);
        o->mt_left--, o->mt_t = 10;
    }
}

// ---- the shots, every frame (after the acts)
static void hl_sp2_shots_frame(HlObj *o, const float tgt[3]) {
    float aim[3] = {tgt[0], tgt[1] + 100.0f, tgt[2]};  // (G: target_pos = his body, ~1 m over his feet, as Dark Thorn's orbs)
    for (int k = 0; k < HL_SP_SHOTS; k++) {
        HlShot *s = &o->shot[k];
        if (!s->kind) continue;
        if (s->cool > 0) s->cool -= 1;
        switch (s->kind) {
        case HLSH_FLARE:
            if (s->ph == HLFL_HOVER) {  // V L6479 / L6523
                float g[3] = {tgt[0] + s->off[0], tgt[1] + s->off[1], tgt[2] + s->off[2]};
                float v[3] = {g[0] - s->p[0], g[1] - s->p[1], g[2] - s->p[2]}, l = sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
                if (l <= 0) s->sp = 0;
                else if (l < 300.0f) s->sp = s->sp * 0.95f < 1.0f ? s->sp * 0.95f : 1.0f;  // (V L6610: the smaller of x 0.95 and 1)
                else s->sp = s->sp + 0.3f > 30.0f ? 30.0f : s->sp + 0.3f;
                if (l < s->sp) s->sp = l;  // (V L6588: never past its place)
                if (l > 1e-3f) for (int j = 0; j < 3; j++) s->p[j] += v[j] / l * s->sp;
                break;
            }
            if (s->ph == HLFL_HOME) {
                float v[3] = {aim[0] - s->p[0], aim[1] - s->p[1], aim[2] - s->p[2]};
                hl_sp2_home(s->d, v, 0.523599f);
            }
            for (int j = 0; j < 3; j++) s->p[j] += s->d[j] * 20.0f;
            if ((s->t -= 1) <= 0) hl_sp2_shot_end(o, k);
            break;
        case HLSH_ROCK:
            s->sp = s->sp + 1.0f > 80.0f ? 80.0f : s->sp + 1.0f;
            s->scale = s->scale + 0.1f > 1.0f ? 1.0f : s->scale + 0.1f;
            for (int j = 0; j < 3; j++) s->p[j] += s->d[j] * s->sp;
            if (s->p[1] <= s->gy) {  // the ground: the impact there
                float at[3] = {s->p[0], s->gy, s->p[2]};
                hl_sp2_shot_end(o, k);
                int q = hl_sp2_shot_new(o, HLSH_IMPACT);
                if (q >= 0) memcpy(o->shot[q].p, at, sizeof at), o->shot[q].t = 60;
            } else if ((s->t -= 1) <= 0)
                hl_sp2_shot_end(o, k);
            break;
        case HLSH_IMPACT: case HLSH_PILLAR:
            if ((s->t -= 1) <= 0) hl_sp2_shot_end(o, k);
            break;
        default: hl_sp2_shot_end(o, k); break;
        }
    }
}
// does shot k reach Sora's body part now (feet, part_h, part_r)? A flare orb / a rock = a sphere (r50 / r100, V); an impact = a
// cylinder r250 h250 from the ground up (V attack_set_radius(250, 250); G: h = its height over the point); a pillar = attack_set_line
// from the point to 800 cm over it, radius 300 (V; G: a cylinder round that line). Interval: a pillar re-hits every 60 frames (V atkp
// 1182 Interval 60); the others once.
static bool hl_sp2_shot_hits(const HlObj *o, int k, const float feet[3], float part_h, float part_r) {
    if (k < 0 || k >= HL_SP_SHOTS) return false;
    const HlShot *s = &o->shot[k];
    if (!s->kind || s->hit || s->cool > 0) return false;
    float py = feet[1] + part_h, dx = s->p[0] - feet[0], dz = s->p[2] - feet[2], fl = sqrtf(dx * dx + dz * dz);
    switch (s->kind) {
    case HLSH_FLARE: return s->ph != HLFL_BACK && hl_sph_hits(s->p, 50.0f, feet, part_h, part_r);
    case HLSH_ROCK: return hl_sph_hits(s->p, 100.0f, feet, part_h, part_r);
    case HLSH_IMPACT: return fl <= 250.0f + part_r && py >= s->p[1] - part_r && py <= s->p[1] + 250.0f + part_r;
    case HLSH_PILLAR: return fl <= 300.0f + part_r && py >= s->p[1] - part_r && py <= s->p[1] + 800.0f + part_r;
    default: return false;
    }
}
// it hit Sora (or was blocked): a flare orb / rock ends on it (V attack_is_hit -> the orb's loop ends; G: a rock goes on, one hit);
// a pillar waits its Interval; an impact hits once
static void hl_sp2_shot_landed(HlObj *o, int k) {
    if (k < 0 || k >= HL_SP_SHOTS || !o->shot[k].kind) return;
    HlShot *s = &o->shot[k];
    if (s->kind == HLSH_FLARE) hl_sp2_shot_end(o, k);
    else if (s->kind == HLSH_PILLAR) s->cool = 60;
    else s->hit = 1;
}
// Sora sent flare orb k back (V L6740): flat at him, 20 cm a frame, 300 frames, attack 1636
static void hl_sp2_flare_back(HlObj *o, int k) {
    if (k < 0 || k >= HL_SP_SHOTS || o->shot[k].kind != HLSH_FLARE) return;
    HlShot *s = &o->shot[k];
    float dx = o->pos[0] - s->p[0], dz = o->pos[2] - s->p[2], l = sqrtf(dx * dx + dz * dz);
    s->d[0] = l > 1e-3f ? dx / l : 0, s->d[1] = 0, s->d[2] = l > 1e-3f ? dz / l : 1;
    s->ph = HLFL_BACK, s->t = 300, s->hit = 0, o->shot_ev |= 1u << k;
}
// a sent-back orb reaches him (G: r50 against his OBJ radius, flat, within his height)
static bool hl_sp2_back_hits(const HlObj *o, int k) {
    if (k < 0 || k >= HL_SP_SHOTS) return false;
    const HlShot *s = &o->shot[k];
    if (s->kind != HLSH_FLARE || s->ph != HLFL_BACK) return false;
    const HlKind *kk = hl_kind(o);
    float dx = s->p[0] - o->pos[0], dz = s->p[2] - o->pos[2];
    return dx * dx + dz * dz <= (50.0f + kk->body_r) * (50.0f + kk->body_r) && s->p[1] >= o->pos[1] - 50.0f && s->p[1] <= o->pos[1] + kk->body_h + 50.0f;
}

// ---- the threads that outlive their act (every frame, from hl_sp_frame1)
static void hl_sp2_frame1(HlObj *o, const float tgt[3]) {
    if (o->sp_stage < 2) return;
    if (o->ag_t > 0 && (o->ag_t -= 1) <= 0) o->ag_t = -1, o->sp_ev2 |= HLS2_ANGEL_HIT;  // (V L5513: wait 60, then the strike)
    if (o->vac && o->act != HLA_SP_FAIGA) hl_sp2_vac(o, false);  // (V L8912: the act's end callback destroys it)
    hl_sp2_flare_frame(o, tgt);
    hl_sp2_meteor_frame(o, tgt);
    hl_sp2_shots_frame(o, tgt);
}

// ---- the acts. -> true = one of stage 2's acts (entered)
static bool hl_sp2_enter(HlObj *o, const HlMotIf *mi, const float tgt[3]) {
    const HlKind *k = hl_kind(o);
    float d = o->tgt_d;
    switch (o->act) {
    case HLA_BTL_HARD:  // V L11280
        if (o->sp_w16 == -1) { o->sp_w16++; hl_act_start(o, mi, tgt, HLA_SP_FLARE_L); return true; }
        if (o->sp_w16 >= 3) {
            o->sp_w16 = 0;
            hl_act_start(o, mi, tgt, HLA_SP_ANGEL);
            hl_act_push(o, HLA_SP_SPLIT);
            return true;
        }
        o->sp_w16++;
        if (d < k->atk_r) {
            if (o->sp_w60 >= 3) {
                o->sp_w60 = 0;
                hl_act_start(o, mi, tgt, HLA_SP_WARP);
                hl_act_push(o, HLA_SP_FLARE_L), hl_act_push(o, HLA_IDLE), hl_act_push(o, HLA_IDLE);
                if (hl_rnd(o) < 0.4f) hl_act_push(o, HLA_SP_RUN_TARGET);
                hl_act_push(o, HLA_SP_SPIN);
            } else {
                hl_act_start(o, mi, tgt, hl_rnd(o) < 0.8f ? HLA_SP_SPIN : HLA_SP_FAIGA);
                hl_act_push(o, HLA_SP_HOP);
            }
        } else if (d < k->short_r) {
            if (hl_rnd(o) < 0.3f) {
                hl_act_start(o, mi, tgt, HLA_SP_SPIN);
                hl_act_push(o, HLA_SP_WARP);
            } else if (hl_rnd(o) < 0.4f) {
                o->sp_w60++;
                hl_act_start(o, mi, tgt, HLA_SP_FLARE_S);
                hl_act_push(o, HLA_IDLE), hl_act_push(o, HLA_SP_SPLIT);
            } else
                hl_act_start(o, mi, tgt, HLA_SP_UPPER);
            hl_act_push(o, HLA_SP_RUN_TARGET);
        } else if (hl_rnd(o) < 0.4f) {
            if (hl_rnd(o) < 0.6f) hl_act_start(o, mi, tgt, HLA_SP_SPLIT);
            else hl_act_start(o, mi, tgt, HLA_SP_UPPER), hl_act_push(o, HLA_SP_RUN_TARGET);
        } else if (o->sp_w60 >= 3) {
            o->sp_w60 = 0;
            hl_act_start(o, mi, tgt, HLA_SP_FLARE_L);
            hl_act_push(o, HLA_IDLE), hl_act_push(o, HLA_IDLE), hl_act_push(o, HLA_IDLE), hl_act_push(o, HLA_SP_SPLIT);
        } else {
            o->sp_w60++;
            hl_act_start(o, mi, tgt, HLA_SP_FLARE_S);
            if (hl_rnd(o) < 0.7f) hl_act_push(o, HLA_SP_RUN_TARGET);
            else hl_act_push(o, HLA_SP_RUN_ROLL), hl_act_push(o, HLA_SP_HOP);
        }
        return true;
    case HLA_SP_RVG_HARD:  // V L11700
        if (d < k->atk_r) {
            if (hl_rnd(o) < 0.7f) hl_act_start(o, mi, tgt, HLA_SP_FAIGA), hl_act_push(o, HLA_SP_WARP);
            else hl_act_start(o, mi, tgt, HLA_SP_UPPER);
        } else if (d < k->short_r) {
            if (hl_rnd(o) < 0.7f) hl_act_start(o, mi, tgt, HLA_SP_SPIN), hl_act_push(o, HLA_SP_WARP);
            else hl_act_start(o, mi, tgt, HLA_SP_UPPER);
        } else if (o->sp_w60 >= 3) {
            o->sp_w60 = 0;
            hl_act_start(o, mi, tgt, HLA_SP_FLARE_L);
        } else {
            o->sp_w60++;
            hl_act_start(o, mi, tgt, HLA_SP_FLARE_S);
        }
        return true;
    case HLA_SP_BTL_SUPER:  // V L11829
        if (o->sp_w68 == 0) { hl_act_start(o, mi, tgt, HLA_SP_POWER); return true; }
        if (o->sp_w16 == -1) { o->sp_w16++; hl_act_start(o, mi, tgt, HLA_SP_FLARE_L); return true; }
        if (o->sp_w16 == 3) {
            o->sp_w16++;
            hl_act_start(o, mi, tgt, HLA_SP_ANGEL);
            hl_act_push(o, HLA_SP_SPLIT);
            return true;
        }
        if (o->sp_w16 >= 5) { o->sp_w16 = 0; hl_act_start(o, mi, tgt, HLA_SP_METEOR); return true; }
        o->sp_w16++;
        if (d < k->atk_r) {
            if (hl_rnd(o) < 0.6f) hl_act_start(o, mi, tgt, HLA_SP_SPIN);
            else hl_act_start(o, mi, tgt, HLA_SP_FLARE_S), hl_act_push(o, HLA_SP_FAIGA);
            hl_act_push(o, HLA_SP_WARP);
        } else if (d < k->short_r) {
            if (hl_rnd(o) < 0.4f) {
                hl_act_start(o, mi, tgt, HLA_SP_FAIGA);
                hl_act_push(o, HLA_SP_WARP);
            } else if (hl_rnd(o) < 0.4f) {
                hl_act_start(o, mi, tgt, HLA_SP_FLARE_S);
                hl_act_push(o, HLA_SP_FLARE_S), hl_act_push(o, HLA_SP_FLARE_L), hl_act_push(o, HLA_IDLE), hl_act_push(o, HLA_SP_SPIN),
                    hl_act_push(o, HLA_SP_WARP);
            } else {
                hl_act_start(o, mi, tgt, HLA_SP_RUN_ROLL);
                if (hl_rnd(o) < 0.6f) hl_act_push(o, HLA_SP_SPIN), hl_act_push(o, HLA_SP_WARP);
                else hl_act_push(o, HLA_SP_UPPER);
            }
        } else if (hl_rnd(o) < 0.3f) {
            hl_act_start(o, mi, tgt, HLA_SP_SPLIT);
            hl_act_push(o, HLA_SP_SPLIT);
        } else if (hl_rnd(o) < 0.4f) {
            hl_act_start(o, mi, tgt, HLA_SP_FLARE_S);
            hl_act_push(o, HLA_IDLE), hl_act_push(o, HLA_SP_UPPER), hl_act_push(o, HLA_SP_WARP);
        } else
            hl_act_start(o, mi, tgt, HLA_SP_SLIDE_ROLL);
        return true;
    case HLA_SP_RVG_SUPER:  // V L12204
        if (o->sp_w68 == 0) { hl_act_start(o, mi, tgt, HLA_SP_POWER); return true; }
        if (d < k->atk_r) {
            if (hl_rnd(o) < 0.7f) hl_act_start(o, mi, tgt, HLA_SP_FAIGA), hl_act_push(o, HLA_SP_WARP);
            else hl_act_start(o, mi, tgt, HLA_SP_UPPER);
        } else if (d < k->short_r) {
            if (hl_rnd(o) < 0.4f) hl_act_start(o, mi, tgt, HLA_SP_FAIGA);
            else if (hl_rnd(o) < 0.6f) hl_act_start(o, mi, tgt, HLA_SP_SPIN);
            else hl_act_start(o, mi, tgt, HLA_SP_UPPER);
        } else if (hl_rnd(o) < 0.4f) {
            hl_act_start(o, mi, tgt, HLA_SP_SPIN);
            hl_act_push(o, HLA_SP_WARP);
        } else if (hl_rnd(o) < 0.5f) {
            if (o->sp_w60 >= 3) o->sp_w60 = 0, hl_act_start(o, mi, tgt, HLA_SP_FLARE_L);
            else o->sp_w60++, hl_act_start(o, mi, tgt, HLA_SP_FLARE_S);
        } else
            hl_act_start(o, mi, tgt, HLA_SP_SLIDE_ROLL);
        return true;
    case HLA_SP_POWER:  // V L8919: idle, motion 4 (blend 8), warp out; point = bg_get_random_pos(Sora, W48 400, W52 x 2 1800), y 0 (G:
        // its ground); the gray light; motion 231 (blend 8), warp in there
        hl_motion(o, mi, HLM_FALL, (float)k->blend, true);
        hl_sp_warp_out(o);
        o->ph = 0, o->sp_ev2 |= HLS2_POWER;
        return true;
    case HLA_SP_ANGEL:  // V L5323: warp out; point = bg_get_random_pos(Sora, 1000, 1500); motion 205 there, warp in
        hl_sp_warp_out(o);
        o->ph = 0;
        return true;
    case HLA_SP_FLARE_S: case HLA_SP_FLARE_L:  // V L5749: motion 206 (blend 8); trigger 1 -> the spawner
        hl_motion(o, mi, 206, (float)k->blend, false);
        o->ph = 0, o->ev |= HLE_ATK;
        return true;
    case HLA_SP_METEOR:  // V L7202: s32 = 720; obj_set_pos(W16) (between a warp out / in, V L3875 / L4003); light; motion 208
        hl_sp_warp_out(o);
        o->ph = 0, o->mt_left = 0, o->mt_p = 0, o->sp_mv_set = false;
        return true;
    case HLA_SP_FAIGA:  // V L8421: motion 207 until its loop
        hl_motion(o, mi, 207, 0, true);  // (loops from 36, V mset)
        o->ph = 0, o->fw_t = 300, o->fw_s = 20, o->ev |= HLE_ATK;
        return true;
    case HLA_SP_RUN_TARGET:  // V L9988 -> L9340: run (motion 2) at him for random 60..90 frames (G: stops nearer than W48 400, as the walk)
        hl_mover(o, hl_range(o, 60.0f, 90.0f), 0, k->atk_r, 0, HLM_RUN);
        return true;
    case HLA_SP_RUN_ROLL:  // V L10015 -> L9781: run (motion 2) round him, 90 deg off his direction (V vector_roty(+-1.5708)), random
        // 60..90 frames (G: the mover's +-90 deg stands in for its turning 500 cm goal point)
        hl_mover(o, hl_range(o, 60.0f, 90.0f), 90.0f, 0, 0, HLM_RUN);
        return true;
    case HLA_SP_SLIDE_ROLL:  // V L10147: s4 = 20; 161 round him (L10251: 60..90 frames), then 162 forward at s4, - 2 a frame, to its end
        // (G order: the decode lists the 162 change first; 162 = the slide with attack 1221 on 0..20, V mset)
        hl_mover(o, hl_range(o, 60.0f, 90.0f), 90.0f, 0, 0, 161);
        o->ph = 0, o->sp_mv = 20.0f;
        return true;
    case HLA_SP_HOP:  // V L10442: obj_hop (300 up, motion 3, blend 8), wish dir at him +-20 deg; in the air forward 30 cm a frame; land -> 0
        o->air = true, o->vy = sqrtf(2.0f * 0.40816f * 300.0f), o->vf = 30.0f;  // (G: 300 = the hop's height, Sora's KH2 gravity)
        hl_motion(o, mi, HLM_JUMP, (float)k->blend, false);
        o->wish = hl_wrap(hl_yaw_to(o->pos, tgt) + hl_range(o, -20.0f, 20.0f) * HL_PI / 180.0f), o->wish_on = true, o->wish_track = false;
        return true;
    default: return false;
    }
}

// meteor's room points (V init: W16 = (-750, -600, 2250), W32 = (-150, 0, 350), KH2 room coordinates, y down). G: LoK has no room:
// W32 = his spawn point, W16 = W32 + (W16 - W32) = 600 cm left, 600 up, 1900 ahead in the frame whose +z points from his spawn point
// away from Sora at his spawn (his "room_yaw")
static void hl_sp2_meteor_points(HlObj *o) {
    memcpy(o->mt_w32, o->center, sizeof o->mt_w32);
    float sn = sinf(o->room_yaw), c = cosf(o->room_yaw), lx = -600.0f, lz = 1900.0f;
    o->mt_w16[0] = o->center[0] + c * lx + sn * lz, o->mt_w16[1] = o->center[1] + 600.0f, o->mt_w16[2] = o->center[2] - sn * lx + c * lz;
}

// -> 1 over, 0 runs, -1 not one of stage 2's
static int hl_sp2_frame(HlObj *o, const HlMotIf *mi, const float tgt[3]) {
    const HlKind *k = hl_kind(o);
    switch (o->act) {
    case HLA_BTL_HARD: case HLA_SP_RVG_HARD: case HLA_SP_BTL_SUPER: case HLA_SP_RVG_SUPER: return 1;
    case HLA_SP_POWER:
        if (o->ph == 0) {
            if (!hl_sp_warp_wait(o)) return 0;
            float p[3];
            hl_sp2_pick(o, tgt, k->atk_r, k->short_r * 2, p);
            memcpy(o->pos, p, sizeof o->pos);
            o->floor_y = p[1], o->ev |= HLE_WARP, o->aloft = false, o->air = false, o->vy = o->vf = 0;
            o->face = hl_yaw_to(o->pos, tgt);
            hl_motion(o, mi, 231, (float)k->blend, false);
            o->fade = 1, o->fade_n = 4, o->nocoll = false, o->wp_ph = 2, o->sp_ev |= HLS_WARP_IN;
            o->ph = 1;
            return 0;
        }
        if (o->ph == 1) {
            if (o->clock >= HL_SP_M(POW_T, 160)) { for (int e = 23; e <= 32; e++) hl_sp2_fx(o, e); o->ph = 2; }  // (V 231 trigger 9 @160 -> L9110)
            return 0;
        }
        if (!o->ended) return 0;
        hl_motion(o, mi, HLM_IDLE, 0, true);
        o->sp_w68 = 1, o->sp_ev2 |= HLS2_POWER_DONE;  // (V L9259, its end callback)
        return 1;
    case HLA_SP_ANGEL:
        if (o->ph == 0) {
            if (!hl_sp_warp_wait(o)) return 0;
            float p[3];
            hl_sp2_pick(o, tgt, 1000.0f, 1500.0f, p);
            memcpy(o->pos, p, sizeof o->pos);
            o->floor_y = p[1], o->ev |= HLE_WARP, o->aloft = false, o->air = false, o->vy = o->vf = 0;
            o->face = hl_yaw_to(o->pos, tgt);
            hl_motion(o, mi, 205, 0, false);
            o->fade = 1, o->fade_n = 4, o->nocoll = false, o->wp_ph = 2, o->sp_ev |= HLS_WARP_IN, o->ev |= HLE_ATK;
            o->ph = 1;
            return 0;
        }
        if (o->ph == 1) {
            if (o->clock >= HL_SP_M(ANG_R0, 8) && o->clock <= HL_SP_M(ANG_R1, 53)) o->aloft = true, o->pos[1] += 5.0f;  // (V range 1 = 8..53: toward his ground + 700 up at 5)
            if (o->clock >= HL_SP_M(ANG_T, 190)) {  // (V 205 trigger 9 @190 -> the thread L5513)
                o->sp_fx_sora = true;
                hl_sp2_fx(o, 20), hl_sp2_fx(o, 21), hl_sp2_fx(o, 22);
                o->sp_ev2 |= HLS2_ANGEL_FX, o->ag_t = 60;
                o->ph = 2;
            }
            return 0;
        }
        if (!o->ended) return 0;
        hl_motion(o, mi, HLM_FALL, 0, true);  // (V L5486: motion 4; G: he falls to the floor)
        o->aloft = false, o->air = o->pos[1] > o->floor_y, o->vy = o->vf = 0;
        return 1;
    case HLA_SP_FLARE_S: case HLA_SP_FLARE_L:
        if (o->ph == 0 && o->clock >= HL_SP_M(FLARE_T, 25)) { hl_sp2_flare_start(o, o->act == HLA_SP_FLARE_L ? 10 : 3); o->ph = 1; }  // (V 206 trigger 9 @25)
        if (!o->ended) return 0;
        hl_motion(o, mi, HLM_IDLE, 0, true);
        return 1;
    case HLA_SP_METEOR:
        switch (o->ph) {
        case 0:  // out -> W16 (aloft), in; motion 208; effect 35 bound (V L7422)
            if (!hl_sp_warp_wait(o)) return 0;
            hl_sp2_meteor_points(o);
            memcpy(o->pos, o->mt_w16, sizeof o->pos);
            o->aloft = true, o->air = false, o->vy = o->vf = 0, o->ev |= HLE_WARP;
            o->face = hl_yaw_to(o->pos, o->mt_w32);
            hl_motion(o, mi, 208, 0, true);  // (loops from 108, V mset)
            o->fade = 1, o->fade_n = 4, o->nocoll = false, o->wp_ph = 2, o->sp_ev |= HLS_WARP_IN, o->sp_ev2 |= HLS2_METEOR, o->ev |= HLE_ATK;
            hl_sp2_fx(o, 35);
            o->timer = 720, o->ph = 1;
            return 0;
        case 1:  // until 208's loop (108), facing W32; trigger 1 (208 trigger 9 @104): effect 36 + the rocks (V L8311 / L7470)
            o->face = hl_yaw_to(o->pos, o->mt_w32);
            if (o->clock >= HL_SP_M(MET_T, 104) && !o->sp_mv_set) {
                o->sp_mv_set = true;
                hl_sp2_fx(o, 36);
                o->mt_left = 60, o->mt_t = 10, o->mt_p = 0.1f;  // (V L7515: 60 rocks; s64 = 0.1, V L7503)
            }
            if (o->clock < HL_SP_LOOP(mi, 208, 108) && !o->ended) return 0;
            o->ph = 2;
            return 0;
        case 2:  // 720 frames in the loop, facing W32 (V L7328)
            o->face = hl_yaw_to(o->pos, o->mt_w32);
            if ((o->timer -= 1) > 0) return 0;
            memcpy(o->pos, o->mt_w32, sizeof o->pos);  // (V L7374: 218, obj_set_pos(W32), 0, its end, warp out + in; G: 218 to its end)
            o->aloft = false, o->ev |= HLE_WARP;
            hl_motion(o, mi, 218, 0, false);
            o->sp_ev2 |= HLS2_METEOR_END;
            o->ph = 3;
            return 0;
        case 3:
            if (!o->ended) return 0;
            hl_motion(o, mi, HLM_IDLE, 0, true);
            hl_sp_warp_out(o);
            o->ph = 4;
            return 0;
        case 4:  // (V L4003 with no L3938: he comes back where he is)
            if (!hl_sp_warp_wait(o)) return 0;
            o->fade = 1, o->fade_n = 4, o->nocoll = false, o->wp_ph = 2, o->wp_t = 4, o->sp_ev |= HLS_WARP_IN;
            o->ph = 5;
            return 0;
        default: return hl_sp_warp_wait(o);
        }
    case HLA_SP_FAIGA:
        if (o->ph == 0) {  // (V L8445: until 207's loop, 36)
            if (o->clock < HL_SP_LOOP(mi, 207, 36) && !o->ended) return 0;
            o->ph = 1;
        }
        if (o->ph == 1) {
            hl_sp2_vac(o, true);  // (V L8666: made on the loop's first frame)
            if (o->fw_t > 0) {
                o->fw_s += 1;
                if (o->fw_s >= 20) {  // a pillar (V L8459 / L8731 / L8772): his place + roty(15..345 deg) of (him -> Sora, flat) x 250..500, 5 up
                    o->fw_s = 0;
                    float dx = tgt[0] - o->pos[0], dz = tgt[2] - o->pos[2], l = sqrtf(dx * dx + dz * dz);
                    if (l < 1e-3f) dx = sinf(o->face), dz = cosf(o->face), l = 1;
                    float m = hl_range(o, 250.0f, 500.0f), a = hl_range(o, 15.0f, 345.0f) * HL_PI / 180.0f;
                    float ux = dx / l * m, uz = dz / l * m, sn = sinf(a), c = cosf(a);
                    int q = hl_sp2_shot_new(o, HLSH_PILLAR);
                    if (q >= 0) {
                        HlShot *s = &o->shot[q];
                        s->p[0] = o->pos[0] + c * ux + sn * uz, s->p[2] = o->pos[2] - sn * ux + c * uz, s->p[1] = o->pos[1] + 5.0f;
                        s->t = 90;  // (V attack_set_time(90))
                    }
                }
                o->fw_t -= 1;
                return 0;
            }
            hl_motion(o, mi, 217, 0, false);
            o->ph = 2;
            return 0;
        }
        if (o->ph == 2 && o->clock >= HL_SP_M(FW_OFF_T, 60)) hl_sp2_vac(o, false), o->ph = 3;  // (V 217 trigger 9 @60 -> L8889)
        if (!o->ended) return 0;
        hl_sp2_vac(o, false);
        hl_motion(o, mi, HLM_IDLE, 0, true);
        return 1;
    case HLA_SP_RUN_TARGET: case HLA_SP_RUN_ROLL:
        if (hl_mover_frame(o, mi, tgt)) { hl_motion(o, mi, HLM_IDLE, (float)k->blend, true); return 1; }
        return 0;
    case HLA_SP_SLIDE_ROLL:
        if (o->ph == 0) {
            if (!hl_mover_frame(o, mi, tgt)) return 0;
            hl_motion(o, mi, 162, 0, false);
            o->ev |= HLE_ATK, o->ph = 1;
            return 0;
        }
        if (!o->ended) {
            hl_sp_fwd(o, o->sp_mv);
            o->sp_mv = o->sp_mv > 2.0f ? o->sp_mv - 2.0f : 0;
            return 0;
        }
        hl_motion(o, mi, HLM_IDLE, 0, true);
        return 1;
    case HLA_SP_HOP:
        if (o->air) return 0;
        o->wish_on = false;
        hl_motion(o, mi, HLM_IDLE, 0, true);
        return 1;
    default: return -1;
    }
}

// OBJ_DAMAGE's super hard (V): W16 = W20 = -1, W24 = 2, damage_exec_reaction (G: his super armour shows no flinch: power_up replaces it
// at once), start power_up
static void hl_sp2_super(HlObj *o, const HlMotIf *mi, const float tgt[3]) {
    hl_act_clear(o);
    hl_act_start(o, mi, tgt, HLA_SP_POWER);
    o->sp_ev2 |= HLS2_PHASE2;
}
