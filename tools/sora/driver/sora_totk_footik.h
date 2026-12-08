// Sora in TotK (Tears of the Keyblade), s323 feet (gap audit F8): Legend of Kairi's foot IK (sw-a41 runtime/sora.c
// "footik", g_footik 1 since s288: "the uphill knee bends on a slope"). While Sora stands / walks / runs / lands on the
// ground in his own KH2 motion (base Sora, no special move, not in a form or Mickey: LoK's g_fik_now / g_fik_gate), each
// leg's heel and toe get a ray down (FIK_UP above .. FIK_DOWN below his feet, floors only); the higher ground of the two is
// that foot's ground in model cm. The lower foot's offset (< 0) drops the whole body; each leg is lifted by its offset minus
// that drop with a two-bone IK (hip -> knee -> ankle, the knee kept in its animated plane), the foot turned back to its
// animated angle. Offsets / drop are smoothed (tau ms, the body x FIK_DROP_X), a FIK_DEAD cm deadband per foot, the whole
// effect fades in and out over FIK_RAMP s, and while running at footikrun % strength. LoK's numbers, unchanged.
//
// LoK (sw-a41 runtime/sora.c, by name): fik_apply / fik_leg / fik_ground / fik_entry / fik_draw_world / fik_draw_pose,
// the draw macros that route the drive path's sora_draw_pose / sora_draw_world through them while g_fik_now is set, and
// the gate at the drive path's draw block (g_fik_now = g_footik && !IN_GUEST && !g_fmots_on; g_fik_gate = on the ground,
// not in the air, no special). The rig = LoK's RagRig (runtime/sora_retarget_core.h: rgc_mask_init, rgc_rot_subtree,
// rgc_aim_rot, rgc_pos) on the same ragmap file the mimic loads (TOTK_SORA_RAGMAP, data/ragmap/sora.bin).
// Tears:
//   the ray   = runtime/sora_host_win.c sora_totk_raycast_layer through sora_totk_pwade.h pw_cast (VERIFIED s321 rollfix /
//               s322 lokgaps: Link's ground probe query; a hit on TotK's water (material 0x26) is cast again on layer 0x25
//               down to the bed, as LoK's linkpos_raycast saw only the ground layers); an exe without _layer: the plain
//               sora_totk_raycast (water stops it). Game thread only: pose_draw runs in sora_mod_frame.
//   the feet  = sora_totk_link_pos, the point the exe's draw puts the pose's y 0 at (runtime/sora_draw_win.c skin_publish);
//               the turn = the draw's own (x' = c x + s z, z' = -s x + c z: skin_verts / sora_draw_bone_world).
//   the gate  = Link's phase ground (S.ph, from his verb), Sora's motion idle / walk / run / land (LoK: no special = none of
//               the swing / roll / guard / hurt / item motions), no form or Mickey body (g_fm_mots). The mimic draws Link's
//               own pose (LoK's puppet: BotW plants those feet) and never comes here.
//   speed     = an unchanged pose (flat ground, the effect faded out) is drawn through the exe's cached pose call, as
//               before; only a changed pose goes through sora_draw_world (re-skinned every update, ~0.3 ms).
//
// Settings (sora_totk_cfg: env, else totk.ini without "TOTK_"; read once): TOTK_SORA_FOOTIK=0|1 (LoK "footik"; default
// FOOTIK_DEFAULT; 0 = exactly the draw calls before s323, no ray), TOTK_SORA_FOOTIK_LOG=1 (LoK "footiklog": a
// "[footik] ground ..." line every 500 ms while a foot is off the flat), TOTK_SORA_FOOTIK_TAU=<ms> (LoK "footiktau", 120,
// 10..1000), TOTK_SORA_FOOTIK_RUN=<%> (LoK "footikrun", 100).
// Included by sora_totk.c right after the kt_draw_pose macros, before pose_draw (the macros below route its draws).
#pragma once
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include "sora_retarget_core.h"   // (LoK runtime/: RagRig + rgc_*, as sora_totk_mimic.h; includes sora_ragmap.h)
#include "sora_totk_pwade.h"      // (s322: pw_cast, the ray through TotK's water to the bed)

#ifndef FOOTIK_DEFAULT
#define FOOTIK_DEFAULT 1   // (LoK 1; ON after the s323 feet live PASS p1 + cost pair pg0 / pg1: driver 2.09 vs 2.00 ms avg)
#endif
// LoK sora.c's numbers (s288 port, test 2)
#define FIK_DROP_X 1.7f
#define FIK_DEAD 1.5f
#define FIK_UP 45.0f     // cm: highest step a foot is lifted onto
#define FIK_DOWN 40.0f   // cm: lowest ground a foot reaches (the body drops for it)
#define FIK_RAMP 0.15f   // s: fade in after it was off
#define FIK_FLOOR_NY 0.6f
#define FIK_TAU_DEF 120
#define FIK_RUN_DEF 100
#define FIK_POSE_MAX 256  // (sora_totk.c POSE_BUF_BONES)

// ================================================================== the pure part (host test: footik_test.c)
// the ground under model point m (KH cm, the pose's space) -> its height in model cm; false = no floor in range
typedef bool (*FikGroundFn)(void *ctx, const float m[3], float *gy);
typedef struct {
    float off[2], drop, w, held[2];   // LoK fik_apply's statics
    double last_ms, log_ms;
    int e[6];                         // the rig's map entries thigh / shin / foot L, R (-2 = not looked up yet)
    float want[2], up[2], dy;         // the last solve (log / test)
} FikState;

static int fik_entry(const RagRig *rg, int bone) {
    for (int i = 0; i < rg->nmap; i++) if (rg->map[i].sora == bone) return i;
    return -1;
}
static void fik_m3mul(const float A[3][3], const float B[3][3], float O[3][3]) {
    for (int i = 0; i < 3; i++)
        for (int j = 0; j < 3; j++) O[i][j] = A[i][0] * B[0][j] + A[i][1] * B[1][j] + A[i][2] * B[2][j];
}
// LoK fik_leg: lift the ankle of the leg (hip, knee, ankle bones; thigh / shin / foot map entries) by `up` cm
static void fik_leg(float *pose, const RagRig *rg, int hip, int knee, int ankle, int e_th, int e_sh, int e_ft, float up) {
    float H[3], K[3], A[3], T[3];
    memcpy(H, rgc_pos(pose, hip), 12), memcpy(K, rgc_pos(pose, knee), 12), memcpy(A, rgc_pos(pose, ankle), 12);
    T[0] = A[0], T[1] = A[1] + up, T[2] = A[2];
    float hk[3] = {K[0] - H[0], K[1] - H[1], K[2] - H[2]}, ka[3] = {A[0] - K[0], A[1] - K[1], A[2] - K[2]};
    float la = sqrtf(rgc_dot(hk, hk)), lb = sqrtf(rgc_dot(ka, ka));
    float d[3] = {T[0] - H[0], T[1] - H[1], T[2] - H[2]}, lc = sqrtf(rgc_dot(d, d));
    if (la < 1 || lb < 1 || lc < 1e-3f) return;
    float lo = fabsf(la - lb) + 0.5f, hi = la + lb - 0.5f;
    lc = lc < lo ? lo : lc > hi ? hi : lc;
    rgc_norm(d);
    float pole[3] = {hk[0] - rgc_dot(hk, d) * d[0], hk[1] - rgc_dot(hk, d) * d[1], hk[2] - rgc_dot(hk, d) * d[2]};
    if (!rgc_norm(pole)) pole[0] = 0, pole[1] = 0, pole[2] = 1;  // (a straight leg: the knee bends forward, model +z)
    float ca = (la * la + lc * lc - lb * lb) / (2 * la * lc);
    ca = ca > 1 ? 1 : ca < -1 ? -1 : ca;
    float sa = sqrtf(1 - ca * ca), K2[3];
    for (int j = 0; j < 3; j++) K2[j] = H[j] + d[j] * la * ca + pole[j] * la * sa;
    float u0[3] = {hk[0], hk[1], hk[2]}, u1[3] = {K2[0] - H[0], K2[1] - H[1], K2[2] - H[2]}, R1[3][3], R2[3][3];
    if (!rgc_norm(u0) || !rgc_norm(u1)) return;
    rgc_aim_rot(u0, u1, R1);
    rgc_rot_subtree(pose, rg->mask[e_th], R1, H, rg->nbones);
    const float *A1 = rgc_pos(pose, ankle), *K1 = rgc_pos(pose, knee);
    float v0[3] = {A1[0] - K1[0], A1[1] - K1[1], A1[2] - K1[2]}, v1[3] = {T[0] - K1[0], T[1] - K1[1], T[2] - K1[2]}, kp[3];
    memcpy(kp, K1, 12);
    if (!rgc_norm(v0) || !rgc_norm(v1)) return;
    rgc_aim_rot(v0, v1, R2);
    rgc_rot_subtree(pose, rg->mask[e_sh], R2, kp, rg->nbones);
    float R12[3][3], Ri[3][3], ap[3];  // (the foot back to its animated angle: the inverse = the transpose)
    fik_m3mul(R1, R2, R12);
    for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) Ri[i][j] = R12[j][i];
    memcpy(ap, rgc_pos(pose, ankle), 12);
    rgc_rot_subtree(pose, rg->mask[e_ft], Ri, ap, rg->nbones);
}
// LoK fik_apply after its rig / Link checks: gate = on the ground, no special (the weight's target); running = the run
// motion (footikrun applies); now = ms. Returns true when the pose was changed (body dropped or a leg lifted).
static bool fik_solve(FikState *st, float *pose, int nb, RagRig *rg, bool gate, bool running, int tau_ms, int run_pct,
                      double now, FikGroundFn ground, void *ctx) {
    st->want[0] = st->want[1] = st->up[0] = st->up[1] = st->dy = 0;
    if (!rg->ok || nb != rg->nbones || nb <= 0) return false;
    rgc_mask_init(rg);
    if (st->e[0] == -2) {
        const int bones[6] = {SORA_J_HIP_L, SORA_J_KNEE_L, SORA_J_ANKLE_L, SORA_J_HIP_R, SORA_J_KNEE_R, SORA_J_ANKLE_R};
        for (int i = 0; i < 6; i++) st->e[i] = fik_entry(rg, bones[i]);
    }
    for (int i = 0; i < 6; i++) if (st->e[i] < 0) return false;
    float dt = st->last_ms > 0 && now - st->last_ms < 250 ? (float)(now - st->last_ms) / 1000.0f : 0;
    if (dt == 0) st->off[0] = st->off[1] = st->drop = st->held[0] = st->held[1] = 0, st->w = 0;  // (after a gap: start from the animation)
    st->last_ms = now;
    float tau = (float)(tau_ms < 10 ? 10 : tau_ms) / 1000.0f;
    float k = dt > 0 ? 1.0f - expf(-dt / tau) : 1.0f, kd = dt > 0 ? 1.0f - expf(-dt / (tau * FIK_DROP_X)) : 1.0f;
    float wt = !gate ? 0 : running ? (float)run_pct / 100.0f : 1.0f;
    wt = wt < 0 ? 0 : wt > 1 ? 1 : wt;
    float step = dt / FIK_RAMP;  // (toward wt, no overshoot)
    st->w = wt > st->w ? (st->w + step > wt ? wt : st->w + step) : (st->w - step < wt ? wt : st->w - step);
    if (st->w <= 0 && !gate) return false;  // (faded out: the plain pose, no rays)
    const int heel[2] = {SORA_J_HEEL_L, SORA_J_HEEL_R}, toe[2] = {SORA_J_TOE_L, SORA_J_TOE_R};
    for (int l = 0; l < 2; l++) {  // (the higher ground of the heel / toe: a foot half over a step stands on it)
        float g1 = 0, g2 = 0;
        bool h1 = ground(ctx, rgc_pos(pose, heel[l]), &g1), h2 = ground(ctx, rgc_pos(pose, toe[l]), &g2);
        float g = h1 && h2 ? (g1 > g2 ? g1 : g2) : h1 ? g1 : h2 ? g2 : 0;
        g = g > FIK_UP ? FIK_UP : g < -FIK_DOWN ? -FIK_DOWN : g;
        if (fabsf(g - st->held[l]) > FIK_DEAD) st->held[l] = g;  // (deadband: a slope's small bumps are not followed)
        st->want[l] = st->held[l];
        st->off[l] += (st->want[l] - st->off[l]) * k;
    }
    float dwant = st->off[0] < st->off[1] ? st->off[0] : st->off[1];
    dwant = dwant < 0 ? dwant : 0;
    st->drop += (dwant - st->drop) * kd;
    float dy = st->drop * st->w;
    bool changed = false;
    if (fabsf(dy) > 0.05f) {
        for (int b = 0; b < nb; b++) pose[b * 12 + 10] += dy;
        changed = true;
    }
    float up[2] = {(st->off[0] - st->drop) * st->w, (st->off[1] - st->drop) * st->w};
    if (up[0] > 0.3f) fik_leg(pose, rg, SORA_J_HIP_L, SORA_J_KNEE_L, SORA_J_ANKLE_L, st->e[0], st->e[1], st->e[2], up[0]), changed = true;
    if (up[1] > 0.3f) fik_leg(pose, rg, SORA_J_HIP_R, SORA_J_KNEE_R, SORA_J_ANKLE_R, st->e[3], st->e[4], st->e[5], up[1]), changed = true;
    st->up[0] = up[0], st->up[1] = up[1], st->dy = dy;
    return changed;
}
// LoK fik_ground's maths: model point m (cm) at feet / face / scale -> the world column above it
static void fik_world_xz(const float m[3], const float feet[3], float face, float scale, float *wx, float *wz) {
    float sn = sinf(face), c = cosf(face);
    *wx = feet[0] + (c * m[0] + sn * m[2]) * scale, *wz = feet[2] + (-sn * m[0] + c * m[2]) * scale;
}

#ifndef SORA_FOOTIK_HOST
typedef int (*FikRayFn)(const float from[3], const float to[3], float hit[3], float normal[3]);
static struct {
    bool init, on, log;
    int tau, run;
    RagRig rig;
    FikState st;
    PwRayLayerFn layer;      // sora_totk_raycast_layer (through water to the bed); NULL = an older exe
    FikRayFn ray;            // sora_totk_raycast (water stops it)
    float feet[3], face, scale;   // this draw's
    unsigned draws, solves, changed, rays, hits, wet;
} FIK = {.st = {.e = {-2}}};
static bool g_fik_now;    // (LoK) the frame's own draw is running: its pose calls go through the IK
static bool g_fik_gate;   // (LoK) on the ground, no special: the weight's target

static double fik_ms(void) {
    static LARGE_INTEGER f;
    LARGE_INTEGER n;
    if (!f.QuadPart) QueryPerformanceFrequency(&f);
    QueryPerformanceCounter(&n);
    return (double)n.QuadPart * 1000.0 / (double)f.QuadPart;
}
static int fik_cfg_i(const char *name, int def) {
    const char *e = sora_totk_cfg(name);
    return e && *e ? atoi(e) : def;
}
static void footik_init(void) {
    FIK.init = true;
    FIK.on = fik_cfg_i("TOTK_SORA_FOOTIK", FOOTIK_DEFAULT) != 0;
    FIK.log = fik_cfg_i("TOTK_SORA_FOOTIK_LOG", 0) != 0;
    FIK.tau = fik_cfg_i("TOTK_SORA_FOOTIK_TAU", FIK_TAU_DEF);
    FIK.tau = FIK.tau < 10 ? 10 : FIK.tau > 1000 ? 1000 : FIK.tau;
    FIK.run = fik_cfg_i("TOTK_SORA_FOOTIK_RUN", FIK_RUN_DEF);
    FIK.run = FIK.run < 0 ? 0 : FIK.run > 100 ? 100 : FIK.run;
    if (!FIK.on) { LOG("[footik] footik 0 (TOTK_SORA_FOOTIK; LoK footik 1): Sora's legs as the motion has them"); return; }
    HMODULE exe = GetModuleHandleA(NULL);
    FIK.layer = (PwRayLayerFn)(void *)GetProcAddress(exe, "sora_totk_raycast_layer");
    FIK.ray = (FikRayFn)(void *)GetProcAddress(exe, "sora_totk_raycast");
    FIK.rig = (RagRig){.map = sora_ragmap, .nmap = SORA_RAGMAP_N, .parent = sora_rag_parent, .nbones = SORA_RAG_BONES,
                       .nbody = SORA_RAG_SORA_BONES, .kb_parent = SORA_RAG_KB_PARENT, .head_mesh = 140};
    const char *e = sora_totk_cfg("TOTK_SORA_RAGMAP"), *why = "";
    const char *path = e && *e ? e : "D:/SoraBotW/data/ragmap/sora.bin";   // (the mimic's file + key: the same bytes into the same tables)
    FIK.rig.ok = sora_ragmap_load(path, SORA_RAG_BONES, sora_rag_parent, sora_rag_bind_pos, sora_ragmap, SORA_RAGMAP_N, &why) != 0;
    if (!FIK.ray && !FIK.layer) FIK.on = false;
    LOG("[footik] footik %d (%s; LoK footik 1): smoothing %d ms (body x%.1f), running %d%%, ragmap %s: %s, ray %s%s",
        FIK.on, FIK.on ? "legs follow the ground" : "off", FIK.tau, FIK_DROP_X, FIK.run, path, FIK.rig.ok ? "loaded" : why,
        FIK.layer ? "through water to the bed (sora_totk_raycast_layer)" : FIK.ray ? "sora_totk_raycast (NEEDS EXE RELINK for water: the surface stops it)" : "NONE (no ray export: off)",
        FIK.log ? ", log on" : "");
}
static bool fik_ground_game(void *ctx, const float m[3], float *gy) {
    (void)ctx;
    float wx, wz, sc = FIK.scale;
    fik_world_xz(m, FIK.feet, FIK.face, sc, &wx, &wz);
    float a[3] = {wx, FIK.feet[1] + FIK_UP * sc, wz}, b[3] = {wx, FIK.feet[1] - FIK_DOWN * sc, wz}, h[3], n[3];
    uint32_t mat = 0;
    int wet = 0, hit;
    FIK.rays++;
    if (FIK.layer) hit = pw_cast(FIK.layer, PW_WATER_MAT, PW_DRY_LAYER, a, b, h, n, &mat, &wet) == 1;
    else hit = FIK.ray(a, b, h, n) == 1;
    if (wet) FIK.wet++;
    if (!hit || !(n[1] >= FIK_FLOOR_NY)) return false;
    FIK.hits++;
    *gy = (h[1] - FIK.feet[1]) / sc;
    return true;
}
// the IK on pose (model space, nb bones) at Link's feet; true = changed
static bool fik_apply(float *pose, int nb, float face, float scale) {
    if (!(scale > 0) || !sora_totk_link_pos(FIK.feet)) return false;
    FIK.face = face, FIK.scale = scale, FIK.solves++;
    bool ch = fik_solve(&FIK.st, pose, nb, &FIK.rig, g_fik_gate, S.motion == MOT_RUN, FIK.tau, FIK.run, fik_ms(), fik_ground_game, NULL);
    if (ch) FIK.changed++;
    double now = fik_ms();
    if (FIK.log && now - FIK.st.log_ms > 500 && (fabsf(FIK.st.want[0]) > 1 || fabsf(FIK.st.want[1]) > 1))
        FIK.st.log_ms = now, LOG("[footik] ground L %+.0f R %+.0f cm -> body %+.0f, lift L %.0f R %.0f cm (weight %.2f; rays %u hits %u wet %u)",
                                 FIK.st.want[0], FIK.st.want[1], FIK.st.dy, FIK.st.up[0], FIK.st.up[1], FIK.st.w, FIK.rays, FIK.hits, FIK.wet);
    return ch;
}

// the exe's calls as they were (sora_draw_pose is kt_draw_pose here, sora_draw_slot_pose kt_slot_pose: sora_totk.c)
static void fik_exe_draw_pose(int slot, float clock, float face, float scale) { sora_draw_pose(slot, clock, face, scale); }
static void fik_exe_draw_world(const float *bones, float face, float scale) { sora_draw_world(bones, face, scale); }
static bool fik_exe_slot_pose(int slot, float clock, float *out) { return sora_draw_slot_pose(slot, clock, out); }
static float g_fik_buf[FIK_POSE_MAX * 12];
// LoK fik_draw_world / fik_draw_pose (off, or not the frame's own draw = the exe's call alone, as before)
static void fik_draw_world(const float *bones, float face, float scale) {
    int nb = g_fik_now && FIK.on ? sora_draw_bone_count() : 0;
    if (nb <= 0 || nb > FIK_POSE_MAX) { fik_exe_draw_world(bones, face, scale); return; }
    if (bones != g_fik_buf) memcpy(g_fik_buf, bones, (size_t)nb * 12 * sizeof(float));
    fik_apply(g_fik_buf, nb, face, scale);
    fik_exe_draw_world(g_fik_buf, face, scale);
}
static void fik_draw_pose(int slot, float clock, float face, float scale) {
    int nb = g_fik_now && FIK.on ? sora_draw_bone_count() : 0;
    if (nb <= 0 || nb > FIK_POSE_MAX || !fik_exe_slot_pose(slot, clock, g_fik_buf)) { fik_exe_draw_pose(slot, clock, face, scale); return; }
    if (fik_apply(g_fik_buf, nb, face, scale)) fik_exe_draw_world(g_fik_buf, face, scale);
    else fik_exe_draw_pose(slot, clock, face, scale);   // (Tears: nothing to change = the exe's cached pose, as before)
}
#undef sora_draw_pose
#define sora_draw_pose(...) fik_draw_pose(__VA_ARGS__)
#define sora_draw_world(...) fik_draw_world(__VA_ARGS__)

// sora_totk.c's frame: Sora's own draw (LoK's drive-path draw block), with the legs on the ground while the gate holds
static void pose_draw(float kh);
static void fik_pose_draw(float kh) {
    if (!FIK.init) footik_init();
    if (!FIK.on) { pose_draw(kh); return; }   // (off: the call alone)
    FIK.draws++;
    g_fik_now = !g_fm_mots;   // (LoK !IN_GUEST && !g_fmots_on: a Drive Form or Mickey has its own body)
    g_fik_gate = S.ph == PH_GROUND && (S.motion == MOT_IDLE || S.motion == MOT_WALK || S.motion == MOT_RUN || S.motion == MOT_LAND);
    pose_draw(kh);
    g_fik_now = false;
}
#endif
