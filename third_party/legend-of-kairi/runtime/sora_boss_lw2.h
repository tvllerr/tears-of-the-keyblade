// (s325 lw2) KH2 Final Mix's Lingering Will (obj B_EX420), STAGE 2: his SUPER_HARD (W24 2, under 40 % HP). Pure C, included by
// sora_boss_lw.h (after its helpers, before his OBJ_MAIN). ONLY for a Lingering Will made while the live key `lwsh` is 1 (o->lw.sh, copied
// at his spawn); lwsh 0 (default) = stage 1 exactly (SWORD & KNUCKLE stands in for btl_super_hard / rvg_super_hard / the revenge's
// super-hard pick, as lw1 built it).
//
// Built (V = verified, G = GUESS, named on each line):
//   - btl_super_hard (V L35766), rvg_super_hard (V L37153), the revenge act's super-hard pick (V L38280): every random test in the
//     script's order. The acts they name from the other weapon modes / the options are NOT BUILT yet (stages 2-4 / 6 of lw1's plan):
//     each one is skipped in one frame and logged (G: a not-built act = nothing; the queue goes on as KH2's would).
//   - atk_super_sword (V L26006, act priority 300), the desperation: 214 wind-up, 215 dash, (216 + warp), 217, warp, 218, warp, 219,
//     warp, 220, warp 450 cm over Sora + fall (221 / land 222), warp, 223, warp, 224 (atkp 2003 Power 800), fall. Its warps =
//     bg_get_random_pos_air (V re:0x42EB90 -> FUN_1403f4080 / FUN_1403f44a0, read this session), its chases per motion range (V),
//     OBJ_ATTACK's W200 / W204 / W208 (V L4423..L4518).
//   - atk_knuckle_combo (V L18505): 1 / 2 / 3 combo knuckles (V random_get(100) < 25 / < 75 / else), each ending at 203's trigger 1
//     (frame 112) with a warp to bg_get_random_pos(Sora, 400) (V L18406), then one plain knuckle.
// Not built here: his effects (36 / 37 warp, 84..89 the sword's glow, 96 the floor ring) and sounds (logged by id only), the light
// (V W4500: light_create + color 64 / 64 / 64 over 20 frames = KH2 dims the scene; BotW has no such light here), W272's L28042 (two
// fields set at each slash's trigger: not read), btl_super_hard's W180 == 1 branch (V L35892 needs L4663, not read: W180 only rises in
// the rod acts' end callbacks, so it is unreachable while the rod is not built), the arrow capture's "reserve accept" (V L16764).
//
// KH2 y POINTS DOWN (V this session: obj_hop re:0x3CBEC0 stores the up speed XOR 0x80000000 (DAT_140623eb0 = 0x80000000); and
// bg_get_random_pos_air subtracts its height arg from y (FUN_1403f44a0), so its (450, 450) = 450 cm ABOVE Sora: the drop of 221 + sysjump
// 0 + land motion 222 only works that way). So the script's -100 height = 100 cm BELOW Sora's feet (G: KH2's BG collision then stands
// him on the floor; here: clamped up to the floor found there), and "target_pos y - 100" = 100 cm ABOVE Sora's target part.
#pragma once

static int g_hl_lw_sh = 0;  // the key lwsh (the glue sets it): copied into o->lw.sh at his spawn
static int g_hl_lw_fx = 0;  // (s325 lw3) the key lwfx (the glue sets it): copied into o->lw.fxon at his spawn (his KH2 effects + sounds)
// the BotW glue's rays (sora_heartless.h hl_init); NULL (host tests, Tears until it sets them) = floor everywhere at the hint / always clear
static bool (*g_hl_lw_ground)(float x, float z, float y_hint, float *y);  // KH2's ground ray: 200 cm over y_hint .. 1200 under it
static bool (*g_hl_lw_clear)(const float a[3], const float b[3]);         // nothing between a and b

// (s328 lwsh, Tears of the Keyblade) SORA_HL_HOST_TABLES (sora_heartless_core.h): the mset trigger frames this stage tests are KH2
// DATA-FILE numbers, so Tears fills them from its bake of the player's own KH2 (KH2FREE, as lw1's HL_LW_F_* and lw4's HL_LW4_F_*):
// V B_EX420.mset (re-read s328, kh2_fifth/original/obj): frame trigger 9 ("trigger 1") on 203 @112, 214 @188, 216 @15, 217 @248,
// 218 @332, 219 @24, 220 @18, 223 @102, 224 @86; range triggers 16 / 17 / 18 ("range 1 / 2 / 3") on 217 t16 46..70 / t17 86..94 /
// t18 120..150, 218 t16 0..214, 219 t16 16..24, 220 t16 4..18, 224 t17 24..48; HL_LW2_TURN = every range trigger 22 on 214..224
// (below). 217's landed windows (W200 / W204 / W208) are his own atkp 1994 / 2017 / 2016 / 1999 / 2018 window rows (HL_LW_WIN 17 /
// 18 / 21 / 22 / 23, + 1: the landed test runs to f1 + 1, as lw1's jab); atk_knuckle_combo's ranges are lw1's HL_LW_F_KN* (the same
// 203 t16 / t17 / t18). Undefined (LoK): the literals, the same code as before.
#define HL_LW2_NF 23  // (the host table's count: HL_LW2_F_KC_T1 .. HL_LW2_F_224_T1 below, in this order)
#ifdef SORA_HL_HOST_TABLES
static float g_hl_lw2_f[HL_LW2_NF];
#define HL_LW2_F_KC_T1 g_hl_lw2_f[0]
#define HL_LW2_F_214_T1 g_hl_lw2_f[1]
#define HL_LW2_F_216_T1 g_hl_lw2_f[2]
#define HL_LW2_F_217_R1_0 g_hl_lw2_f[3]
#define HL_LW2_F_217_R1_1 g_hl_lw2_f[4]
#define HL_LW2_F_217_R2_0 g_hl_lw2_f[5]
#define HL_LW2_F_217_R2_1 g_hl_lw2_f[6]
#define HL_LW2_F_217_R3_0 g_hl_lw2_f[7]
#define HL_LW2_F_217_R3_1 g_hl_lw2_f[8]
#define HL_LW2_F_217_T1 g_hl_lw2_f[9]
#define HL_LW2_F_218_R1_0 g_hl_lw2_f[10]
#define HL_LW2_F_218_R1_1 g_hl_lw2_f[11]
#define HL_LW2_F_218_T1 g_hl_lw2_f[12]
#define HL_LW2_F_219_R1_0 g_hl_lw2_f[13]
#define HL_LW2_F_219_R1_1 g_hl_lw2_f[14]
#define HL_LW2_F_219_T1 g_hl_lw2_f[15]
#define HL_LW2_F_220_R1_0 g_hl_lw2_f[16]
#define HL_LW2_F_220_R1_1 g_hl_lw2_f[17]
#define HL_LW2_F_220_T1 g_hl_lw2_f[18]
#define HL_LW2_F_223_T1 g_hl_lw2_f[19]
#define HL_LW2_F_224_R2_0 g_hl_lw2_f[20]
#define HL_LW2_F_224_R2_1 g_hl_lw2_f[21]
#define HL_LW2_F_224_T1 g_hl_lw2_f[22]
#define HL_LW2_W200_A 17  // (HL_LW_WIN rows: 217 18..30 atkp 1994, 35..45 2017, 74..84 2016, 92..106 1999, 107..120 2018)
#define HL_LW2_W200_B 18
#define HL_LW2_W204 21
#define HL_LW2_W208_A 22
#define HL_LW2_W208_B 23
#define HL_LW2_F_W200_A0 ((float)HL_LW_WIN[HL_LW2_W200_A].f0)
#define HL_LW2_F_W200_A1 ((float)HL_LW_WIN[HL_LW2_W200_A].f1 + 1.0f)
#define HL_LW2_F_W200_B0 ((float)HL_LW_WIN[HL_LW2_W200_B].f0)
#define HL_LW2_F_W200_B1 ((float)HL_LW_WIN[HL_LW2_W200_B].f1 + 1.0f)
#define HL_LW2_F_W204_0 ((float)HL_LW_WIN[HL_LW2_W204].f0)
#define HL_LW2_F_W204_1 ((float)HL_LW_WIN[HL_LW2_W204].f1 + 1.0f)
#define HL_LW2_F_W208_A0 ((float)HL_LW_WIN[HL_LW2_W208_A].f0)
#define HL_LW2_F_W208_A1 ((float)HL_LW_WIN[HL_LW2_W208_A].f1 + 1.0f)
#define HL_LW2_F_W208_B0 ((float)HL_LW_WIN[HL_LW2_W208_B].f0)
#define HL_LW2_F_W208_B1 ((float)HL_LW_WIN[HL_LW2_W208_B].f1 + 1.0f)
#else
#define HL_LW2_F_KC_T1 112
#define HL_LW2_F_214_T1 188
#define HL_LW2_F_216_T1 15
#define HL_LW2_F_217_R1_0 46
#define HL_LW2_F_217_R1_1 70
#define HL_LW2_F_217_R2_0 86
#define HL_LW2_F_217_R2_1 94
#define HL_LW2_F_217_R3_0 120
#define HL_LW2_F_217_R3_1 150
#define HL_LW2_F_217_T1 248
#define HL_LW2_F_218_R1_0 0
#define HL_LW2_F_218_R1_1 214
#define HL_LW2_F_218_T1 332
#define HL_LW2_F_219_R1_0 16
#define HL_LW2_F_219_R1_1 24
#define HL_LW2_F_219_T1 24
#define HL_LW2_F_220_R1_0 4
#define HL_LW2_F_220_R1_1 18
#define HL_LW2_F_220_T1 18
#define HL_LW2_F_223_T1 102
#define HL_LW2_F_224_R2_0 24
#define HL_LW2_F_224_R2_1 48
#define HL_LW2_F_224_T1 86
#define HL_LW2_F_W200_A0 18
#define HL_LW2_F_W200_A1 31
#define HL_LW2_F_W200_B0 35
#define HL_LW2_F_W200_B1 46
#define HL_LW2_F_W204_0 74
#define HL_LW2_F_W204_1 85
#define HL_LW2_F_W208_A0 92
#define HL_LW2_F_W208_A1 107
#define HL_LW2_F_W208_B0 107
#define HL_LW2_F_W208_B1 121
#endif

enum {  // o->lw.ev2 (the glue logs + clears them)
    HLW2_SS = 1, HLW2_WARP_OUT = 2, HLW2_WARP_IN = 4, HLW2_FX = 8, HLW2_NB = 16, HLW2_KC = 32, HLW2_LEVEL = 64, HLW2_SS_END = 128,
    HLW2_LAND = 256, HLW2_RESERVE = 512, HLW2_REACH = 1024, HLW2_FALL_TO = 2048,
};
// atk_super_sword's steps (= its motions 214..224 in order; 221 = the fall, 222 = its land motion)
enum { HLSS_NONE = 0, HLSS_214, HLSS_215, HLSS_216, HLSS_217, HLSS_218, HLSS_219, HLSS_220, HLSS_221, HLSS_222, HLSS_223, HLSS_224 };
static inline int hl_lw2_ss_slot(int step) { return step >= HLSS_214 && step <= HLSS_224 ? 213 + step : -1; }
static inline bool hl_lw2_nb(int act) { return act >= HLA_LW_NB_ROD_ATK && act <= HLA_LW_NB_RUSH_AIR; }
static inline bool hl_lw2_is_air(const HlObj *o) { return o->air || o->aloft; }  // V obj_is_air (G: flying counts)

static void hl_lw2_fx(HlObj *o, int el) {  // an effect his script starts (PAX element): logged only (G: not drawn, not baked yet)
    if (o->lw.nfx < 8) o->lw.fx[o->lw.nfx++] = el;
    o->lw.ev2 |= HLW2_FX;
}
static void hl_lw2_fx_kill(HlObj *o, int el) {  // (s325 lw3) an effect his script ends (V effect_loop_end_kill; the glue fades it)
    if (o->lw.nfxk < 8) o->lw.fxk[o->lw.nfxk++] = el;
    o->lw.ev2 |= HLW2_FX;
}
// a trigger at frame f this frame (V obj_motion_check_trigger: the motion's frame trigger 9 = "trigger 1" here; clock steps by 1)
static inline bool hl_lw2_trig(const HlObj *o, float f) { return o->clock >= f && o->clock - 1.0f < f; }
static inline bool hl_lw2_rng(const HlObj *o, float f0, float f1) { return o->clock >= f0 && o->clock <= f1; }  // V obj_motion_check_range
// obj_set_movement(dir, speed): along dir normalised, speed cm a frame (V: L16927 moves to a point in ONE frame with (p - pos,
// |p - pos| / frametime), so the engine normalises dir)
static void hl_lw2_move(HlObj *o, const float d[3], float sp) {
    float l = sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
    if (l < 1e-3f) return;
    o->pos[0] += d[0] / l * sp, o->pos[1] += d[1] / l * sp, o->pos[2] += d[2] / l * sp;
    if (o->aloft) hl_lw_floor_clamp(o);
}
static void hl_lw2_fwd(HlObj *o, float sp) { float d[3] = {sinf(o->face), 0, cosf(o->face)}; hl_lw2_move(o, d, sp); }  // (obj_dir: G flat)

// ---- KH2's random place round c (V, KH2 FM exe): the radius r = r0 + rand x (r1 - r0) (r0 = r1 in every call here), the start angle
// a0 = (S[n] + rand) x pi/4 with n KH2's own counter mod 8 (V re:0x3F4080: S = (n << 1 | n >> 2 & 1) mod 8 = 0 2 4 6 1 3 5 7; KH2's
// counter is one global, here one per object: o->wp_sec), then 8 sectors a0 + k pi/4 (k = 1..8), r - 100 after 8 (V), while r >= r0.
static const int HL_LW2_SEC[8] = {0, 2, 4, 6, 1, 3, 5, 7};
#define HL_LW2_LIFT 50.0f  // G: the air pick's line test lifted 50 cm (KH2 tests from Sora's feet at their own height with BG mask 2 =
                           // walls, G; BotW's ray would graze the floor there)
// bg_get_random_pos_air(c, r0, r1, h0, h1) (V FUN_1403f44a0): the point c + dir x r with KH2 y = c's y - h (h0 = h1 here); KH2's y
// points down, so h = 450 is 450 cm ABOVE c and h = -100 is 100 cm BELOW it (ours, y up: c's y + h). Accepted when the line from c to
// c + dir x (r + 20), 100 cm over the point, meets nothing (V 20 / 100). No clear sector -> c itself (V: param_1's own pos). Then (G)
// clamped up onto the floor there (KH2's BG collision). -> false = the fallback
static bool hl_lw2_pick_air(HlObj *o, const float c[3], float r0, float r1, float h, float out[3], float *floor_y) {
    float a0 = ((float)HL_LW2_SEC[o->wp_sec & 7] + hl_rnd(o)) * (HL_PI / 4), r = hl_range(o, r0, r1);
    o->wp_sec = (o->wp_sec + 1) & 7;
    bool ok = false;
    for (; r >= r0 - 0.01f && !ok; r -= 100.0f)
        for (int k = 1; k <= 8; k++) {
            float a = a0 + (float)k * (HL_PI / 4), s = sinf(a), cs = cosf(a);
            float p[3] = {c[0] + s * r, c[1] + h, c[2] + cs * r};
            float from[3] = {c[0], c[1] + HL_LW2_LIFT, c[2]}, to[3] = {c[0] + s * (r + 20.0f), p[1] + 100.0f + HL_LW2_LIFT, c[2] + cs * (r + 20.0f)};
            if (g_hl_lw_clear && !g_hl_lw_clear(from, to)) continue;
            memcpy(out, p, 3 * sizeof(float));
            ok = true;
            break;
        }
    if (!ok) memcpy(out, c, 3 * sizeof(float));
    float fy = c[1];
    *floor_y = c[1];
    if (!g_hl_lw_ground || g_hl_lw_ground(out[0], out[2], c[1], &fy)) {
        *floor_y = fy;
        if (out[1] < fy) out[1] = fy;  // (G: KH2's BG collision keeps him on the floor)
    }
    return ok;
}
// bg_get_random_pos(c, r0, r1) (V FUN_1403f4180): the same sectors; each = KH2's ground ray at radius r (200 over .. 1200 under c's
// height, V); a floor -> the line from c to the point at r + 20, 100 cm over that floor (V) meets nothing -> that floor point. None -> the
// floor under c (V FUN_1403f3dd0). (G: the line's start lifted 100 cm, as seph2's hl_sp2_pick)
static bool hl_lw2_pick_ground(HlObj *o, const float c[3], float r0, float r1, float out[3]) {
    float a0 = ((float)HL_LW2_SEC[o->wp_sec & 7] + hl_rnd(o)) * (HL_PI / 4), r = hl_range(o, r0, r1);
    o->wp_sec = (o->wp_sec + 1) & 7;
    for (; r >= r0 - 0.01f; r -= 100.0f)
        for (int k = 1; k <= 8; k++) {
            float a = a0 + (float)k * (HL_PI / 4), s = sinf(a), cs = cosf(a), y = c[1];
            float x = c[0] + s * r, z = c[2] + cs * r;
            if (g_hl_lw_ground && !g_hl_lw_ground(x, z, c[1], &y)) continue;
            float from[3] = {c[0], c[1] + 100.0f, c[2]}, to[3] = {c[0] + s * (r + 20.0f), y + 100.0f, c[2] + cs * (r + 20.0f)};
            if (g_hl_lw_clear && !g_hl_lw_clear(from, to)) continue;
            out[0] = x, out[1] = y, out[2] = z;
            return true;
        }
    float y = c[1];
    out[0] = c[0], out[2] = c[2], out[1] = (!g_hl_lw_ground || g_hl_lw_ground(c[0], c[2], c[1], &y)) ? y : c[1];
    return false;
}

// ---- a warp (V L15068 out: effect 36, sysobj_fadeout 6, obj flags 3 / 1 / 5 set (G: no hits, no lock-on = nocoll); V L15147 in:
// effect 37, fadein 6, the flags reset; L16412 faces target_pos first). wait_end = L14720 (wait for the motion's end) before the pick;
// wait = L1748's frames after that (8 in the desperation, 14 in the knuckle combo)
static void hl_lw2_warp_out(HlObj *o, int next, int kind, float r, float h, bool wait_end, float wait) {
    HlLwVars *w = &o->lw;
    o->nocoll = true, o->fade = -1, o->fade_n = 6;
    hl_lw2_fx(o, 36);
    w->warp = wait_end ? 1 : 2, w->warp_next = next, w->warp_kind = kind, w->warp_r = r, w->warp_h = h, w->warp_wait = wait;
    w->ev2 |= HLW2_WARP_OUT;
}
static void hl_lw2_warp_in(HlObj *o, const float tgt[3], bool air_after) {
    HlLwVars *w = &o->lw;
    float p[3], fy = tgt[1];
    if (w->warp_kind == 0) {
        w->warp_fb = !hl_lw2_pick_air(o, tgt, w->warp_r, w->warp_r, w->warp_h, p, &fy);
        memcpy(o->pos, p, sizeof o->pos);
        o->floor_y = fy;  // (this tick's frames stand on that floor; G: no HLE_WARP for an air warp, the glue's ray finds it in 3 presents)
    } else {
        w->warp_fb = !hl_lw2_pick_ground(o, tgt, w->warp_r, w->warp_r, p);  // (V: c = Sora's obj_step_pos, G: his feet)
        memcpy(o->pos, p, sizeof o->pos);
        o->floor_y = p[1], o->ev |= HLE_WARP;
    }
    memcpy(w->warp_at, o->pos, sizeof w->warp_at);
    o->aloft = air_after, o->air = false, o->vy = o->vf = 0, o->dive = false, o->wish_on = false;
    float tp[3] = {tgt[0], tgt[1] + HL_LW_TGT_PART, tgt[2]};
    o->face = hl_yaw_to(o->pos, tp);
    o->fade = 1, o->fade_n = 6, o->nocoll = false;
    hl_lw2_fx(o, 37);
    w->warp = 0, w->ev2 |= HLW2_WARP_IN;
}
// a warp cut off (its act replaced, e.g. a lab line or the dead act): he shows again (G)
static void hl_lw2_warp_cancel(HlObj *o) {
    HlLwVars *w = &o->lw;
    if (w->warp) o->fade = 1, o->fade_n = 6, o->nocoll = false, w->warp = 0;
    if (w->ss) w->ss = 0, w->ev2 |= HLW2_SS_END;
}

// ---- atk_super_sword (V L26006)
static void hl_lw2_ss_step(HlObj *o, const HlMotIf *mi, int step) {
    HlLwVars *w = &o->lw;
    w->ss = step, w->ev2 |= HLW2_SS;
    int slot = hl_lw2_ss_slot(step);
    switch (step) {
    case HLSS_215:  // V L26127: s48 60 (speed), s52 60 (frames), s56 400 (reach); 215 loops (V bake: 40 frames, loop from 0)
        hl_lw_up(o);  // (V: 215..224 have range trigger 3 = NO_GRAVITY over the whole motion)
        w->ss_t = 60.0f, w->ss_reach = 1;
        hl_motion(o, mi, slot, 8.0f, true);
        return;
    case HLSS_216: hl_motion(o, mi, slot, 0, false); return;  // V: blend 0
    case HLSS_221:  // V L27333: obj_reset_pos 450 over Sora, 221 (blend 0), obj_sysjump(0) (G: a fall from rest), land motion 222
        o->aloft = false, o->air = true, o->vy = o->vf = 0, w->ss_t = 300.0f;  // (G: 300-frame safety if no floor stops him)
        hl_motion(o, mi, slot, 0, true);  // (V bake: 12 frames, loop from 4)
        return;
    case HLSS_222: hl_motion(o, mi, slot, 0, false); w->ev2 |= HLW2_LAND; return;  // (V set_land_motion 222; G blend 0)
    default:
        if (step == HLSS_219 || step == HLSS_220 || step == HLSS_224) w->ss_home = 1;  // V s68 = 1 at L26905 / L27119 / L27576
        if (step >= HLSS_217) hl_lw_up(o);
        hl_motion(o, mi, slot, 8.0f, false);
        if (step != HLSS_214) o->ev |= HLE_ATK;
        return;
    }
}
// the warp's frames; at its end the next step's motion starts. -> 0 (the act runs on)
static int hl_lw2_ss_warp(HlObj *o, const HlMotIf *mi, const float tgt[3]) {
    HlLwVars *w = &o->lw;
    if (w->warp == 1) {  // V L14720: the motion plays to its end (root moves him, unseen)
        if (!o->ended) return 0;
        w->warp = 2;
    }
    if (w->warp_wait > 0) { w->warp_wait -= 1; return 0; }  // V L1748
    hl_lw2_warp_in(o, tgt, w->warp_next != HLSS_221);
    hl_lw2_ss_step(o, mi, w->warp_next);
    return 0;
}
// TURN_TO_TARGET (V: mset range trigger 22) frames of the desperation's motions (G: the engine's turn speed, HL_TURN, as Dark Thorn's)
// (s328 lwsh: HL_TAB / HLD = SORA_HL_HOST_TABLES: 0 in Tears until its bake fills them, in (slot, f0) order; LoK: the same const table)
typedef struct { int16_t slot, f0, f1; } HlLw2Turn;
HL_TAB HlLw2Turn HL_LW2_TURN[] = {HLD(214, 0, 12),  HLD(214, 180, 186), HLD(217, 0, 12),  HLD(217, 32, 35),  HLD(217, 46, 50),  HLD(217, 58, 62),
                                  HLD(217, 90, 92), HLD(217, 128, 134), HLD(217, 144, 146), HLD(217, 172, 188), HLD(217, 244, HL_END),
                                  HLD(218, 0, 22),  HLD(218, 262, 276), HLD(219, 0, 16),  HLD(220, 0, 4),    HLD(221, 0, 4),   HLD(223, 0, 100),
                                  HLD(224, 0, 24)};
#define HL_LW2_NTURN 18  // (the host table's count, as HL_LW2_TURN above)
_Static_assert(sizeof HL_LW2_TURN / sizeof *HL_LW2_TURN == HL_LW2_NTURN, "HL_LW2_TURN rows");
static int hl_lw2_ss_frame(HlObj *o, const HlMotIf *mi, const float tgt[3]) {
    HlLwVars *w = &o->lw;
    if (w->warp) return hl_lw2_ss_warp(o, mi, tgt);
    float tp[3] = {tgt[0], tgt[1] + HL_LW_TGT_PART, tgt[2]};  // target_pos (Sora's target part)
    float d[3], fl = hl_flat(o->pos, tgt);
    switch (w->ss) {
    case HLSS_214:  // V L26097: until 214's end; its trigger 1 (frame 188) starts the sword's six effects 84..89 (V L27941)
        if (hl_lw2_trig(o, HL_LW2_F_214_T1)) for (int e = 84; e <= 89; e++) hl_lw2_fx(o, e);
        if (o->ended) hl_lw2_ss_step(o, mi, HLSS_215);
        return 0;
    case HLSS_215:  // V L26161: 60 frames at Sora's obj_pos 60 cm a frame; flat within 400 -> reached (s60 0)
        if (w->ss_t > 0) {
            d[0] = tgt[0] - o->pos[0], d[1] = tgt[1] - o->pos[1], d[2] = tgt[2] - o->pos[2];
            hl_lw2_move(o, d, 60.0f);
            if (hl_flat(o->pos, tgt) <= 400.0f) w->ss_reach = 0, w->ss_t = 0, w->ev2 |= HLW2_REACH;
            else { w->ss_t -= 1; return 0; }
        }
        hl_lw2_ss_step(o, mi, w->ss_reach ? HLSS_216 : HLSS_217);  // V L26242: not reached -> 216 + the warp; reached -> 217 here
        return 0;
    case HLSS_216:  // V L26258: 216's trigger 1 (frame 15): out; to air(Sora, 400, 400, -100, -100)
        if (hl_lw2_trig(o, HL_LW2_F_216_T1) || o->ended) hl_lw2_warp_out(o, HLSS_217, 0, 400.0f, -100.0f, true, 0);
        return 0;
    case HLSS_217:  // V L26375: ranges 1 / 2 / 3 chase the aim (target_pos 100 cm up) when W200 / W204 / W208 says his slash landed
        if (hl_lw2_rng(o, HL_LW2_F_217_R1_0, HL_LW2_F_217_R1_1) && w->w200 && fl > 400.0f) {
            d[0] = tp[0] - o->pos[0], d[1] = tp[1] + 100.0f - o->pos[1], d[2] = tp[2] - o->pos[2];
            hl_lw2_move(o, d, 20.0f);
        }
        if (hl_lw2_rng(o, HL_LW2_F_217_R2_0, HL_LW2_F_217_R2_1) && w->w204) {
            d[0] = tp[0] - o->pos[0], d[1] = tp[1] + 100.0f - o->pos[1], d[2] = tp[2] - o->pos[2];
            hl_lw2_move(o, d, 8.0f);
        }
        if (hl_lw2_rng(o, HL_LW2_F_217_R3_0, HL_LW2_F_217_R3_1) && w->w208 && fl > 250.0f) {
            d[0] = tp[0] - o->pos[0], d[1] = tp[1] + 100.0f - o->pos[1], d[2] = tp[2] - o->pos[2];
            hl_lw2_move(o, d, 20.0f);
        }
        if (hl_lw2_trig(o, HL_LW2_F_217_T1) || o->ended) hl_lw2_warp_out(o, HLSS_218, 0, 250.0f, -100.0f, true, 0);
        return 0;
    case HLSS_218:  // V L26747: range 1 (0..214) at target_pos 15 cm a frame: flat nearer than 250 -> no flat part; Sora up to 280
                    // cm higher (KH2 y in (-280, 0)) -> no height part
        if (hl_lw2_rng(o, HL_LW2_F_218_R1_0, HL_LW2_F_218_R1_1)) {
            d[0] = tp[0] - o->pos[0], d[1] = tp[1] - o->pos[1], d[2] = tp[2] - o->pos[2];
            if (fl < 250.0f) d[0] = d[2] = 0;
            if (d[1] > 0 && d[1] < 280.0f) d[1] = 0;
            hl_lw2_move(o, d, 15.0f);
        }
        if (hl_lw2_trig(o, HL_LW2_F_218_T1) || o->ended) hl_lw2_warp_out(o, HLSS_219, 0, 400.0f, -100.0f, true, 0);
        return 0;
    case HLSS_219: case HLSS_220:  // V L26990 / L27204: range 1 homes at target_pos 20 cm a frame until flat within 100, then straight on
        if (hl_lw2_rng(o, w->ss == HLSS_219 ? HL_LW2_F_219_R1_0 : HL_LW2_F_220_R1_0, w->ss == HLSS_219 ? HL_LW2_F_219_R1_1 : HL_LW2_F_220_R1_1)) {
            if (fl < 100.0f) w->ss_home = 0;
            if (w->ss_home) d[0] = tp[0] - o->pos[0], d[1] = tp[1] - o->pos[1], d[2] = tp[2] - o->pos[2], hl_lw2_move(o, d, 20.0f);
            else hl_lw2_fwd(o, 20.0f);
        }
        if (hl_lw2_trig(o, w->ss == HLSS_219 ? HL_LW2_F_219_T1 : HL_LW2_F_220_T1) || o->ended) {
            if (w->ss == HLSS_219) hl_lw2_warp_out(o, HLSS_220, 0, 400.0f, -100.0f, true, 8.0f);  // V L27119: + L1748(8)
            else hl_lw2_warp_out(o, HLSS_221, 0, 20.0f, 450.0f, true, 8.0f);  // V L27333: air(Sora, 20, 20, 450, 450) = 450 cm over him
        }
        return 0;
    case HLSS_221:  // V L27427: wait while in the air (the core's fall)
        w->ss_t -= 1;
        if (o->air && w->ss_t > 0) return 0;
        if (o->air) o->air = false, o->pos[1] = o->floor_y, w->ev2 |= HLW2_FALL_TO;
        hl_lw2_ss_step(o, mi, HLSS_222);
        return 0;
    case HLSS_222:  // V L27436: while no-control (G: the land motion 222 to its end), then out; L14720, L1748(8), air(Sora, 250, -100)
        if (!o->ended) return 0;
        hl_lw2_warp_out(o, HLSS_223, 0, 250.0f, -100.0f, true, 8.0f);
        return 0;
    case HLSS_223:  // V L27538: trigger 1 (frame 102) -> out; to air(Sora, 400, -100)
        if (hl_lw2_trig(o, HL_LW2_F_223_T1) || o->ended) hl_lw2_warp_out(o, HLSS_224, 0, 400.0f, -100.0f, true, 0);
        return 0;
    case HLSS_224:  // V L27656: range 2 (24..48) homes at target_pos (KH2 y: (dy + 25) x 2) 20 cm a frame until flat within 100;
                    // trigger 1 (frame 86) kills the six sword effects (V L28055); at its end obj_idle + motion 4 (blend 0): he falls
        if (hl_lw2_rng(o, HL_LW2_F_224_R2_0, HL_LW2_F_224_R2_1)) {
            if (fl < 100.0f) w->ss_home = 0;
            if (w->ss_home) {
                d[0] = tp[0] - o->pos[0], d[1] = (tp[1] - o->pos[1] - 25.0f) * 2.0f, d[2] = tp[2] - o->pos[2];
                hl_lw2_move(o, d, 20.0f);
            } else
                hl_lw2_fwd(o, 20.0f);
        }
        if (hl_lw2_trig(o, HL_LW2_F_224_T1)) for (int el = 84; el <= 89; el++) hl_lw2_fx_kill(o, el);  // (s325 lw3: V L28055, its trigger 1)
        if (!o->ended) return 0;
        hl_lw_fall(o, mi, 0);
        w->ss = HLSS_NONE, w->ev2 |= HLW2_SS_END;  // (V the act's end callback L28096: the light fades out over 20, effect 96 killed)
        return 1;
    default: return 1;
    }
}

// ---- atk_knuckle_combo (V L18505 + L18181 with combo 1)
static void hl_lw2_kc_knuckle(HlObj *o, const HlMotIf *mi) {  // V L18181: W192 = W196 = 0, 203 (blend 8)
    o->lw.w192 = o->lw.w196 = 0;
    hl_motion(o, mi, 203, 8.0f, false);
    o->ev |= HLE_ATK;
}
static int hl_lw2_kc_frame(HlObj *o, const HlMotIf *mi, const float tgt[3]) {
    HlLwVars *w = &o->lw;
    const HlKind *k = hl_kind(o);
    if (w->warp) {  // V L18423: out, L1748(14), bg_get_random_pos(Sora, 400, 400), there in one frame (L16927), face him, motion 0, in
        if (w->warp_wait > 0) { w->warp_wait -= 1; return 0; }
        hl_lw2_warp_in(o, tgt, false);
        hl_motion(o, mi, HLM_IDLE, 0, true);
        hl_lw2_kc_knuckle(o, mi);  // (V: the loop's next L18181 starts 203 at once)
        return 0;
    }
    // atk_knuckle's ranges (V L18181, the same lines as sora_boss_lw.h's atk_knuckle)
    float d = o->tgt_d;
    if (o->clock <= HL_LW_F_KN1_1 && d < k->atk_r && d > 300.0f) hl_lw_fwd(o, 20.0f);                       // (s328 lwsh: lw1's
    if (o->clock >= HL_LW_F_KN2_0 && o->clock <= HL_LW_F_KN2_1 && w->w192 && d > 200.0f) hl_lw_fwd(o, 40.0f);  // HL_LW_F_KN*, the same
    if (o->clock >= HL_LW_F_KN3_0 && o->clock <= HL_LW_F_KN3_1 && w->w192 && d > 500.0f) hl_lw_fwd(o, 20.0f);  // 203 t16 / t17 / t18)
    if (!w->kc_plain) {  // combo 1: leaves at trigger 1 (203 frame 112) or the end; still on 203 -> the warp
        if (!(hl_lw2_trig(o, HL_LW2_F_KC_T1) || o->ended || o->slot != 203)) return 0;
        if (--w->kc_n <= 0) w->kc_plain = 1;
        if (o->slot == 203) hl_lw2_warp_out(o, -1, 1, 400.0f, 0, false, 14.0f);
        else hl_lw2_kc_knuckle(o, mi);
        return 0;
    }
    if (!o->ended) return 0;
    hl_motion(o, mi, HLM_IDLE, 8.0f, true);  // (G as atk_knuckle: KH2 leaves 203's last frame for the next act)
    return 1;
}

// ---- the brains (V; "r" = one random_getf(1) each in the script's order; r < p = the script's first branch)
static void hl_lw2_l38280(HlObj *o, const HlMotIf *mi, const float tgt[3]) {  // V L38280 (= rvg_super_hard after its W20 test)
    const HlKind *k = hl_kind(o);
    float d = o->tgt_d;
    if (hl_lw2_is_air(o)) {
        if (d < k->atk_r) hl_act_start(o, mi, tgt, HLA_LW_WHIP), hl_act_push(o, HLA_LW_NB_RUSH_AIR);
        else {
            hl_act_start(o, mi, tgt, HLA_LW_SWORD);
            hl_act_push(o, HLA_LW_HS_C), hl_act_push(o, HLA_LW_WHIP), hl_act_push(o, HLA_LW_NB_RUSH_AIR);
        }
    } else if (d < k->short_r)
        hl_act_start(o, mi, tgt, hl_rnd(o) < 0.8f ? HLA_LW_NB_RUSH_AIR : HLA_LW_SUPER_SWORD);
    else
        hl_act_start(o, mi, tgt, HLA_LW_NB_RUSH_AIR);
}
static void hl_lw2_btl_super(HlObj *o, const HlMotIf *mi, const float tgt[3]) {  // V L35774
    const HlKind *k = hl_kind(o);
    HlLwVars *w = &o->lw;
    float d = o->tgt_d;
    if (w->w16 == -1) {  // the first pick of the phase: the desperation (W156 = 1500 = HL_LW_FAR)
        w->w16 = 0, w->w228 = w->w232 = 0;
        hl_act_start(o, mi, tgt, HLA_LW_SUPER_SWORD);
        return;
    }
    if (w->w16 >= 1) {  // V L35820: SUPER_HARD_LEVEL W180 -> a weapon act, then the super sword reserved
        w->w16 = 0, w->ev2 |= HLW2_LEVEL;
        if (w->w180 == 0) hl_act_start(o, mi, tgt, hl_rnd(o) < 0.5f ? HLA_LW_NB_ROD_ATK : HLA_LW_NB_ROD_MAGIC);
        else if (w->w180 >= 2) hl_act_start(o, mi, tgt, d < k->atk_r ? HLA_LW_NB_BOW_FIRE_NW : HLA_LW_NB_BOW_FIRE);
        // (W180 == 1, V L35892: needs L4663, not read; unreachable while the rod acts, the only W180 writers, are not built)
        w->w236 = 1, w->ev2 |= HLW2_RESERVE;  // V L36080 "call reserve"
        hl_act_push(o, HLA_LW_SUPER_SWORD);
        return;
    }
    w->w16++;
    if (d < k->atk_r) {  // V L36097: W+48 = 500
        if (hl_rnd(o) < 0.6f) {
            hl_act_start(o, mi, tgt, HLA_LW_KNUCKLE_C);
            if (hl_rnd(o) < 0.7f) {
                hl_act_push(o, HLA_LW_NB_BOW_FIRE);
                if (hl_rnd(o) < 0.8f) hl_act_push(o, HLA_LW_NB_BAZU_NEAR), hl_act_push(o, HLA_LW_KNUCKLE_C), hl_act_push(o, HLA_LW_IDLE_WAIT);
            }
        } else {
            hl_act_start(o, mi, tgt, HLA_LW_NB_BAZU_SHORT);
            if (hl_rnd(o) < 0.6f) {
                hl_act_push(o, hl_rnd(o) < 0.6f ? HLA_LW_HS2_C : HLA_LW_HS3_C);
                hl_act_push(o, HLA_LW_SWORD);
                if (hl_rnd(o) < 0.6f) {
                    if (hl_rnd(o) < 0.4f) hl_act_push(o, HLA_LW_SWORD);
                    hl_act_push(o, HLA_LW_HS2_C), hl_act_push(o, HLA_LW_SWORD_END);
                } else
                    hl_act_push(o, HLA_LW_HS_C), hl_act_push(o, HLA_LW_WHIP);
                hl_act_push(o, HLA_LW_IDLE_WAIT);
            } else
                hl_act_push(o, HLA_LW_KNUCKLE_C);
        }
    } else if (d < k->short_r) {  // V L36320: W+52 = 1000
        if (hl_rnd(o) < 0.4f) {
            hl_act_start(o, mi, tgt, HLA_LW_HS);
            if (hl_rnd(o) < 0.8f) {
                hl_act_push(o, HLA_LW_SWORD);
                if (hl_rnd(o) < 0.8f) {
                    hl_act_push(o, hl_rnd(o) < 0.6f ? HLA_LW_HS2_C : HLA_LW_HS3_C);
                    hl_act_push(o, HLA_LW_SWORD);
                    if (hl_rnd(o) < 0.8f) {
                        hl_act_push(o, hl_rnd(o) < 0.6f ? HLA_LW_HS2_C : HLA_LW_HS_C);
                        hl_act_push(o, HLA_LW_SWORD), hl_act_push(o, HLA_LW_HS_C), hl_act_push(o, HLA_LW_WHIP), hl_act_push(o, HLA_LW_IDLE_WAIT);
                    } else {  // V L36477
                        hl_act_push(o, HLA_LW_HS_C), hl_act_push(o, HLA_LW_WHIP);
                        if (hl_rnd(o) < 0.6f) {
                            hl_act_push(o, HLA_LW_HS_C);
                            hl_act_push(o, hl_rnd(o) < 0.4f ? HLA_LW_WHIP : HLA_LW_SWORD_END);
                            hl_act_push(o, HLA_LW_IDLE_WAIT);
                        }
                    }
                } else {  // V L36543
                    hl_act_push(o, HLA_LW_HS_C), hl_act_push(o, HLA_LW_WHIP);
                    if (hl_rnd(o) < 0.6f) {
                        hl_act_push(o, HLA_LW_HS_C);
                        hl_act_push(o, hl_rnd(o) < 0.7f ? HLA_LW_WHIP : HLA_LW_SWORD_END);
                        hl_act_push(o, HLA_LW_IDLE_WAIT);
                    }
                }
            } else {  // V L36609
                hl_act_push(o, HLA_LW_WHIP);
                if (hl_rnd(o) < 0.6f) {
                    if (hl_rnd(o) < 0.8f) hl_act_push(o, HLA_LW_NB_BIKE_SHORT);
                    else hl_act_push(o, HLA_LW_NB_BAZU_NEAR), hl_act_push(o, HLA_LW_NB_BOW_FIRE_NW);
                }
            }
        } else if (hl_rnd(o) < 0.6f) {  // V L36663
            hl_act_start(o, mi, tgt, HLA_LW_NB_BAZU_WARP);
            if (hl_rnd(o) < 0.4f) hl_act_push(o, HLA_LW_NB_BAZU_SHORT);
            if (hl_rnd(o) < 0.4f) hl_act_push(o, HLA_MOVE_TARGET), hl_act_push(o, HLA_LW_KNUCKLE_C);
            else {
                hl_act_push(o, hl_rnd(o) < 0.6f ? HLA_LW_HS2_C : HLA_LW_HS3_C);
                if (hl_rnd(o) < 0.6f) hl_act_push(o, HLA_LW_SWORD);
                hl_act_push(o, HLA_LW_SWORD_END);
            }
            if (hl_rnd(o) < 0.6f) {  // V L36779
                hl_act_push(o, HLA_MOVE_TARGET), hl_act_push(o, HLA_LW_NB_BOW_FIRE_NW);
                if (hl_rnd(o) < 0.4f) hl_act_push(o, HLA_MOVE_TARGET), hl_act_push(o, HLA_LW_KNUCKLE_C);
                if (hl_rnd(o) < 0.4f) hl_act_push(o, HLA_LW_JUMP), hl_act_push(o, HLA_LW_NB_BAZU), hl_act_push(o, HLA_LW_IDLE_WAIT);
            }
            if (hl_rnd(o) < 0.4f) {  // V L36863
                hl_act_push(o, HLA_LW_NB_BAZU_WARP);
                hl_act_push(o, hl_rnd(o) < 0.4f ? HLA_LW_HS2_C : HLA_LW_HS3_C);
                hl_act_push(o, hl_rnd(o) < 0.7f ? HLA_LW_SWORD_END : HLA_LW_WHIP);
            }
        } else  // V L36937
            hl_act_start(o, mi, tgt, HLA_MOVE_TARGET), hl_act_push(o, HLA_LW_KNUCKLE_C);
    } else if (d < HL_LW_FAR) {  // V L36951: W156 = 1500
        if (hl_rnd(o) < 0.8f) hl_act_start(o, mi, tgt, HLA_LW_NB_BAZU_WARP);
        hl_act_push(o, HLA_MOVE_TARGET);
        if (hl_rnd(o) < 0.7f) {
            hl_act_push(o, HLA_LW_NB_BIKE_SHORT), hl_act_push(o, HLA_LW_NB_HS_BIKE2), hl_act_push(o, HLA_LW_SWORD);
            hl_act_push(o, HLA_LW_NB_BIKE_SWARP);
        } else
            hl_act_push(o, hl_rnd(o) < 0.7f ? HLA_LW_NB_BIKE_B : HLA_LW_NB_BIKE_A2);
    } else if (hl_rnd(o) < 0.6f) {  // V L37054
        if (hl_rnd(o) < 0.7f) {
            hl_act_start(o, mi, tgt, HLA_LW_HS);
            hl_act_push(o, hl_rnd(o) < 0.7f ? HLA_LW_SWORD_END : HLA_LW_WHIP);
        } else {
            hl_act_start(o, mi, tgt, HLA_LW_NB_OPT_CALL);
            if (hl_rnd(o) < 0.4f) hl_act_push(o, HLA_MOVE_TARGET), hl_act_push(o, HLA_LW_KNUCKLE_C);
        }
    } else  // V L37146
        hl_act_start(o, mi, tgt, HLA_LW_NB_BAZU_WARP);
}

// ---- the hooks sora_boss_lw.h calls when o->lw.sh is 1
// an act starts -> true = handled here
static bool hl_lw2_enter(HlObj *o, const HlMotIf *mi, const float tgt[3]) {
    HlLwVars *w = &o->lw;
    if ((w->warp || w->ss) && o->act != HLA_LW_SUPER_SWORD) hl_lw2_warp_cancel(o);  // (a running warp / desperation was replaced)
    if (hl_lw2_nb(o->act)) { w->nb = o->act, w->ev2 |= HLW2_NB; return true; }
    switch (o->act) {
    case HLA_LW_BTL_SUPER: hl_lw2_btl_super(o, mi, tgt); return true;  // V L35766
    case HLA_LW_RVG_SUPER:  // V L37161: W20 >= 10 -> W20 0, the desperation; else L38280's pick
        if (w->w20 >= 10) { w->w20 = 0; hl_act_start(o, mi, tgt, HLA_LW_SUPER_SWORD); return true; }
        hl_lw2_l38280(o, mi, tgt);
        return true;
    case HLA_DT_REVENGE:  // V L37299 with W24 2: karma limit 200, then L38280
        if (w->w24 != 2) return false;
        hl_lw_karma(o, HL_LW_KARMA);
        hl_lw2_l38280(o, mi, tgt);
        return true;
    case HLA_LW_SUPER_SWORD:  // V L26006: W200 = W204 = W208 = W236 = 0, 214 (blend 8); the light + effect 96's thread (not built)
        if (w->warp) hl_lw2_warp_cancel(o);
        w->w200 = w->w204 = w->w208 = w->w236 = 0, w->ss_home = 1;
        o->mspeed = 0, o->wish_on = false, o->dive = false;
        hl_lw2_fx(o, 96);
        hl_lw2_ss_step(o, mi, HLSS_214);
        o->ev |= HLE_ATK;
        return true;
    case HLA_LW_KNUCKLE_C: {  // V L18505: n = random_get(100): < 25 -> 1, < 75 -> 2, else 3 combo knuckles, then a plain one
        int r = hl_lw_rget(o, 100);
        w->kc_n = r < 25 ? 1 : r < 75 ? 2 : 3, w->kc_plain = 0, w->ev2 |= HLW2_KC;
        o->mspeed = 0, o->wish_on = false;
        hl_lw2_kc_knuckle(o, mi);
        return true;
    }
    default: return false;
    }
}
// an act's frame -> 1 over, 0 runs on, -1 not one of stage 2's
static int hl_lw2_frame(HlObj *o, const HlMotIf *mi, const float tgt[3]) {
    if (hl_lw2_nb(o->act)) return 1;  // (G: a not-built act is over at once)
    if (o->act == HLA_LW_SUPER_SWORD) return hl_lw2_ss_frame(o, mi, tgt);
    if (o->act == HLA_LW_KNUCKLE_C) return hl_lw2_kc_frame(o, mi, tgt);
    return -1;
}
// one KH2 frame's extras (after the core's motion step + root height)
static void hl_lw2_frame1(HlObj *o, const float tgt[3]) {
    if (o->act != HLA_LW_SUPER_SWORD || o->lw.warp) return;
    if (o->slot == 221) o->root_y = 0;  // (G: 221's root falls 798 cm; the sysjump's fall moves him instead, so it is not drawn)
    for (size_t i = 0; i < HL_LW2_NTURN; i++)
        if (HL_LW2_TURN[i].slot == o->slot && o->clock >= HL_LW2_TURN[i].f0 && o->clock <= HL_LW2_TURN[i].f1) {
            hl_turn_at(o, hl_yaw_to(o->pos, tgt), hl_turn_of(o));
            break;
        }
}
// OBJ_ATTACK (V L4423..L4518): 1994 / 2017 landed -> W200, 2016 -> W204, 1999 / 2018 -> W208 (all on 217: its windows by frame)
static void hl_lw2_landed(HlObj *o) {
    if (o->slot != 217) return;
    float c = o->clock;
    if ((c >= HL_LW2_F_W200_A0 && c <= HL_LW2_F_W200_A1) || (c >= HL_LW2_F_W200_B0 && c <= HL_LW2_F_W200_B1)) o->lw.w200 = 1;
    if (c >= HL_LW2_F_W204_0 && c <= HL_LW2_F_W204_1) o->lw.w204 = 1;
    if ((c >= HL_LW2_F_W208_A0 && c <= HL_LW2_F_W208_A1) || (c >= HL_LW2_F_W208_B0 && c <= HL_LW2_F_W208_B1)) o->lw.w208 = 1;
}
