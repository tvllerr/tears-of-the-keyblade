// sora_retarget_core.h (s321 share5): Legend of Kairi's retarget of Link's pose onto a KH2 rig ("the puppet" / ragdoll /
// mimic), pure math: no LOG, no game reads, no globals. Moved out of sora.c (rmask_init, rot_subtree, aim_rot, frame_of,
// rag_retarget_core, rag_follow_bone, keyblade_hide_rig / keyblade2_hide, link_bones_sane's test, rag_retarget's Link
// joints into model space, ortho_rows + rag_draw's get-up blend; s28-s170, unchanged rules). Shared with Tears of the
// Keyblade (D:/SoraTotK tools/sora/driver/sora_totk_mimic.h compiles this file through -I $SORA_BOTW_SRC/runtime;
// recon/s321/S321_HELPER_SHARE5.md). The game glue (sora.c / Tears' mimic) reads Link's bones, picks the rig and logs.
// Poses: per bone 12 floats = rows x, y, z axes + position (row vectors, as the bake); Link's bones: 16 floats (g3d rows
// of 4: x axis, y axis, z axis, translation at 12..14).
#pragma once
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include "sora_ragmap.h"  // (SoraRagBone, the roles, LINK_J_*)

#define RAG_MASKW 256  // (>= POSE_BUF_BONES)
#define RAG_MAXMAP 24
typedef struct {
    const SoraRagBone *map;
    int nmap;
    const int16_t *parent;
    int nbones, nbody;  // all bones (body + Keyblade), body only
    int kb_parent, head_mesh, root, head, ankle_l, palm_l, palm_r, mid_l, mid_r;
    const float (*bind)[3];  // (s118) bind world positions: the root height gives the pelvis height scale
    uint8_t mask[RAG_MAXMAP][RAG_MASKW];  // each map entry's subtree (the bone and its descendants)
    bool ready;
    bool ok;  // (s182) the KH2 skeleton data (data/ragmap/<char>.bin) loaded; false = this body has no ragdoll / puppet
} RagRig;
#define RGC_KB2_PARENT 86  // (s69) a Drive Form's second blade (bones past base Sora's 240) rides Sora's bone 86 (left palm)

static float rgc_dot(const float *a, const float *b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
static void rgc_cross(const float *a, const float *b, float *o) {
    o[0] = a[1] * b[2] - a[2] * b[1], o[1] = a[2] * b[0] - a[0] * b[2], o[2] = a[0] * b[1] - a[1] * b[0];
}
static bool rgc_norm(float *a) {
    float l = sqrtf(rgc_dot(a, a));
    if (!(l > 1e-6f)) return false;
    a[0] /= l, a[1] /= l, a[2] /= l;
    return true;
}

static void rgc_mask_init(RagRig *rg) {
    if (rg->ready) return;
    rg->ready = true;
    for (int i = 0; i < rg->nmap; i++)
        for (int k = 0; k < rg->nbones; k++)
            for (int a = k; a >= 0; a = rg->parent[a])
                if (a == rg->map[i].sora) { rg->mask[i][k] = 1; break; }
}
static const float *rgc_pos(const float *pose, int b) { return pose + b * 12 + 9; }  // (row r3 = the bone's position)

// v' = (v - p) R + p for the subtree's positions, r R for its axes (row vectors, as the bake)
static void rgc_rot_subtree(float *pose, const uint8_t *mask, const float R[3][3], const float p[3], int nbones) {
    for (int k = 0; k < nbones; k++) {
        if (!mask[k]) continue;
        for (int r = 0; r < 4; r++) {
            float *v = pose + k * 12 + r * 3, q[3] = {v[0], v[1], v[2]};
            if (r == 3) q[0] -= p[0], q[1] -= p[1], q[2] -= p[2];
            for (int j = 0; j < 3; j++) v[j] = q[0] * R[0][j] + q[1] * R[1][j] + q[2] * R[2][j] + (r == 3 ? p[j] : 0);
        }
    }
}

static void rgc_aim_rot(const float a[3], const float b[3], float R[3][3]) {  // a R = b, unit vectors, shortest arc
    float k[3], c = rgc_dot(a, b);
    rgc_cross(a, b, k);
    if (c < -0.9999f) {  // (opposite: half a turn about any axis normal to a)
        float t[3] = {1, 0, 0};
        if (fabsf(a[0]) > 0.9f) t[0] = 0, t[1] = 1;
        rgc_cross(a, t, k), rgc_norm(k);
        for (int i = 0; i < 3; i++)
            for (int j = 0; j < 3; j++) R[i][j] = 2 * k[i] * k[j] - (i == j);
        return;
    }
    // column form Q = I + [k]x + [k]x^2 / (1 + c) (Q a = b); row form R = Q^T
    float K[3][3] = {{0, -k[2], k[1]}, {k[2], 0, -k[0]}, {-k[1], k[0], 0}}, f = 1 / (1 + c);
    for (int i = 0; i < 3; i++)
        for (int j = 0; j < 3; j++) {
            float k2 = K[i][0] * K[0][j] + K[i][1] * K[1][j] + K[i][2] * K[2][j];
            R[j][i] = (i == j) + K[i][j] + k2 * f;
        }
}

static bool rgc_frame_of(const float up[3], const float left[3], float A[3][3]) {  // rows: up, left (made normal), fwd
    float u[3] = {up[0], up[1], up[2]}, l[3] = {left[0], left[1], left[2]};
    if (!rgc_norm(u)) return false;
    float d = rgc_dot(l, u);
    l[0] -= d * u[0], l[1] -= d * u[1], l[2] -= d * u[2];
    if (!rgc_norm(l)) return false;
    memcpy(A[0], u, sizeof u), memcpy(A[1], l, sizeof l), rgc_cross(l, u, A[2]);
    return true;
}

// Link's bones lb (n, 16 floats each) a real pose? (s54) Every translation finite and within `limit` of his feet, and
// not all on one point; *maxd = the farthest bone from the feet, INFINITY for a non-finite one
static bool rgc_bones_sane(const float *lb, int n, const float feet[3], float limit, float *maxd) {
    float top = 0;
    for (int b = 0; b < n; b++) {
        const float *t = lb + b * 16 + 12;
        if (!isfinite(t[0]) || !isfinite(t[1]) || !isfinite(t[2])) { *maxd = INFINITY; return false; }
        float dx = t[0] - feet[0], dy = t[1] - feet[1], dz = t[2] - feet[2], d = sqrtf(dx * dx + dy * dy + dz * dz);
        if (d > top) top = d;
    }
    *maxd = top;
    return top < limit && top > 0.3f;
}

// rag_retarget's first half: Link's joints (world, lb) into the model space the draw puts back (feet, RotY(face), KH cm
// = world / scale), plus ofs (model space: x / z; the camera's right of "set ragofs"). Joint j = Link's bone idx[j]
// (idx NULL: bone j; -1: not used, 0 0 0). head >= 0: his Head bone's axes (row 0 = x = up, row 2 = z = left) into hu / hl,
// else they stay 0 0 0.
static void rgc_link_model(const float *lb, const int *idx, int nj, const float feet[3], float face, float scale, const float ofs[3],
                           float (*L)[3], int head, float hu[3], float hl[3]) {
    float s = sinf(face), c = cosf(face);
    for (int j = 0; j < nj; j++) {
        int b = idx ? idx[j] : j;
        if (b < 0) { L[j][0] = L[j][1] = L[j][2] = 0; continue; }
        float dx = (lb[b * 16 + 12] - feet[0]) / scale, dy = (lb[b * 16 + 13] - feet[1]) / scale, dz = (lb[b * 16 + 14] - feet[2]) / scale;
        L[j][0] = c * dx - s * dz + ofs[0], L[j][1] = dy, L[j][2] = s * dx + c * dz + ofs[2];
    }
    hu[0] = hu[1] = hu[2] = hl[0] = hl[1] = hl[2] = 0;
    if (head < 0) return;
    const float *h = lb + head * 16;
    for (int r = 0; r < 2; r++) {
        const float *a = h + r * 8;
        float *o = r ? hl : hu;
        o[0] = c * a[0] - s * a[2], o[1] = a[1], o[2] = s * a[0] + c * a[2];
    }
}

// (s69) bones lo..hi-1 ride rigidly on bone `parent`: after the retarget moved it from `old` to its new rows, they get the
// same move (rows = x, y, z axes + position, v' = v R; the inverse by the general 3x3 so a scaled bone works too)
static void rgc_follow_bone(float *pose, const float old[12], int parent, int lo, int hi) {
    const float *a = old, *n = pose + parent * 12;
    float det = a[0] * (a[4] * a[8] - a[5] * a[7]) - a[1] * (a[3] * a[8] - a[5] * a[6]) + a[2] * (a[3] * a[7] - a[4] * a[6]);
    if (fabsf(det) < 1e-12f) return;
    float inv[9] = {(a[4] * a[8] - a[5] * a[7]) / det, (a[2] * a[7] - a[1] * a[8]) / det, (a[1] * a[5] - a[2] * a[4]) / det,
                    (a[5] * a[6] - a[3] * a[8]) / det, (a[0] * a[8] - a[2] * a[6]) / det, (a[2] * a[3] - a[0] * a[5]) / det,
                    (a[3] * a[7] - a[4] * a[6]) / det, (a[1] * a[6] - a[0] * a[7]) / det, (a[0] * a[4] - a[1] * a[3]) / det};
    float D[9];  // old^-1 * new (3x3)
    for (int r = 0; r < 3; r++)
        for (int c = 0; c < 3; c++) D[r * 3 + c] = inv[r * 3] * n[c] + inv[r * 3 + 1] * n[3 + c] + inv[r * 3 + 2] * n[6 + c];
    for (int k = lo; k < hi; k++)
        for (int r = 0; r < 4; r++) {
            float *v = pose + k * 12 + r * 3, q[3] = {v[0], v[1], v[2]};
            if (r == 3) q[0] -= a[9], q[1] -= a[10], q[2] -= a[11];
            for (int j = 0; j < 3; j++) v[j] = q[0] * D[j] + q[1] * D[3 + j] + q[2] * D[6 + j] + (r == 3 ? n[9 + j] : 0);
        }
}

// (s170 bonedraw) the retarget itself: Link's joints in model space L[121] (LINK_J_* indices), his Head axes hu / hl (model
// space; normalised in place), bent onto `pose` (the base KH2 pose of the rig, in / out, nb bones). ysc = the pelvis height
// scale (s118: this body's root height / Sora's); head_on = the Head frame step; form = bones SORA_RAG_BONES..nb-1 (a Drive
// Form's 252: its second blade) follow bone 86. err / turn = out (log): the worst limb's angle left, the head's turn (rad).
static void rgc_retarget(RagRig *rg, const float (*L)[3], float hu[3], float hl[3], float *pose, int nb, bool form, float ysc,
                         bool head_on, float *err_o, float *turn_o) {
    float hand0[12];
    memcpy(hand0, pose + RGC_KB2_PARENT * 12, sizeof hand0);
    rgc_mask_init(rg);
    float err = 0, turn = 0;
    for (int i = 0; i < rg->nmap; i++) {
        const SoraRagBone *m = &rg->map[i];
        float p[3], R[3][3];
        memcpy(p, rgc_pos(pose, m->sora), sizeof p);
        int lto = m->link_to;
        if (m->role == SORA_RAG_PELVIS) {  // (Skl_Root and Spine_1 can sit on one point: then Spine_2)
            float d[3] = {L[lto][0] - L[m->link][0], L[lto][1] - L[m->link][1], L[lto][2] - L[m->link][2]};
            if (rgc_dot(d, d) < 9) lto = LINK_J_SPINE_2;
        }
        float su[3], lu[3];
        for (int j = 0; j < 3; j++) su[j] = rgc_pos(pose, m->sora_to)[j] - p[j], lu[j] = L[lto][j] - L[m->link][j];
        if (m->role == SORA_RAG_PELVIS || m->role == SORA_RAG_CHEST) {
            float sl[3], ll[3], A[3][3], B[3][3];
            for (int j = 0; j < 3; j++)
                sl[j] = rgc_pos(pose, m->sora_l)[j] - rgc_pos(pose, m->sora_r)[j], ll[j] = L[m->link_l][j] - L[m->link_r][j];
            if (!rgc_frame_of(su, sl, A) || !rgc_frame_of(lu, ll, B)) continue;
            for (int a = 0; a < 3; a++)  // R = A^T B
                for (int b = 0; b < 3; b++) R[a][b] = A[0][a] * B[0][b] + A[1][a] * B[1][b] + A[2][a] * B[2][b];
            rgc_rot_subtree(pose, rg->mask[i], R, p, rg->nbones);
            if (m->role == SORA_RAG_PELVIS) {  // and Sora's root onto Link's Skl_Root
                // (s118 mkrig) a shorter body keeps his feet on the ground: Link's pelvis HEIGHT is scaled by ysc; x / z stay Link's
                float t[3] = {L[m->link][0] - p[0], L[m->link][1] * ysc - p[1], L[m->link][2] - p[2]};
                for (int k = 0; k < rg->nbones; k++)
                    for (int j = 0; j < 3; j++) pose[k * 12 + 9 + j] += t[j];
            }
            continue;
        }
        if (m->role == SORA_RAG_HEAD) {  // Link's Head frame onto the rig's head mesh bone (Sora's 140; up = row x, left = row z in both)
            if (!head_on) continue;
            float A[3][3], B[3][3];
            const float *sh = pose + rg->head_mesh * 12;
            if (!rgc_frame_of(sh, sh + 6, A) || !rgc_frame_of(hu, hl, B)) continue;
            for (int a = 0; a < 3; a++)  // R = A^T B, as the frames above
                for (int b = 0; b < 3; b++) R[a][b] = A[0][a] * B[0][b] + A[1][a] * B[1][b] + A[2][a] * B[2][b];
            rgc_rot_subtree(pose, rg->mask[i], R, p, rg->nbones);
            turn = acosf(fmaxf(-1, fminf(1, (R[0][0] + R[1][1] + R[2][2] - 1) / 2)));
            rgc_norm(hu);
            continue;
        }
        if (!rgc_norm(su) || !rgc_norm(lu)) continue;
        rgc_aim_rot(su, lu, R);
        rgc_rot_subtree(pose, rg->mask[i], R, p, rg->nbones);
        float now[3];
        for (int j = 0; j < 3; j++) now[j] = rgc_pos(pose, m->sora_to)[j] - rgc_pos(pose, m->sora)[j];
        if (rgc_norm(now)) { float e = acosf(fminf(1, rgc_dot(now, lu))); if (e > err) err = e; }
    }
    if (form) rgc_follow_bone(pose, hand0, RGC_KB2_PARENT, SORA_RAG_BONES, nb);
    if (err_o) *err_o = err;
    if (turn_o) *turn_o = turn;
}

// no Keyblade in Link's own states: bones lo..hi-1 (only the blade's own vertices hang on them) shrink to a point at
// bone `parent`'s position (the palm), so they draw nothing
static void rgc_hide_bones(float *bones, int parent, int lo, int hi) {
    const float *palm = bones + parent * 12 + 9;
    for (int b = lo; b < hi; b++) {
        float *m = bones + b * 12;
        memset(m, 0, 9 * sizeof(float));
        m[9] = palm[0], m[10] = palm[1], m[11] = palm[2];
    }
}
static void rgc_kb_hide(float *bones, const RagRig *rg) { rgc_hide_bones(bones, rg->kb_parent, rg->nbody, rg->nbones); }

// a blended bone's axes: Gram-Schmidt, the rows rescaled to len[] (s52: NOT the lerped rows' own lengths - two poses
// far apart lerp to short rows, near 0 at 180 deg, and the bone went flat for the blend = the user's "paper Mario" get-up)
static void rgc_ortho_rows(float *m, const float len[3]) {
    float *x = m, *y = m + 3, *z = m + 6, lx = len[0], ly = len[1], lz = len[2];
    if (!rgc_norm(x)) return;
    float d = rgc_dot(y, x);
    y[0] -= d * x[0], y[1] -= d * x[1], y[2] -= d * x[2];
    if (!rgc_norm(y)) return;
    float n[3];
    rgc_cross(x, y, n);
    if (rgc_dot(n, z) < 0) n[0] = -n[0], n[1] = -n[1], n[2] = -n[2];  // (keep the bake's handedness)
    for (int j = 0; j < 3; j++) x[j] *= lx, y[j] *= ly, z[j] = n[j] * lz;
}
// the get-up blend of one bone (rag_draw): the row lengths wanted at weight w into len, then the 12 floats lerped a -> b into d
// (d may be a or b); the caller makes the rows orthogonal again (rgc_ortho_rows) after anything it measures
static void rgc_blend_bone(const float *a, const float *b, float w, float *d, float len[3]) {
    for (int r = 0; r < 3; r++) {
        float la = sqrtf(rgc_dot(a + 3 * r, a + 3 * r)), lb = sqrtf(rgc_dot(b + 3 * r, b + 3 * r));
        len[r] = la + (lb - la) * w;
    }
    for (int j = 0; j < 12; j++) d[j] = a[j] + (b[j] - a[j]) * w;
}
