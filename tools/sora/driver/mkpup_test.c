// Host test of the s324 mickey2 puppet (gap audit I1): Mickey's rig (LoK runtime/sora_ragmap_mickey.h + data/ragmap/mickey.bin)
// under LoK's retarget math (sora_retarget_core.h), the pelvis height scale and the end rule of sora_totk_mickey.h's pure part.
// Needs D:/SoraBotW/data/ragmap/sora.bin + mickey.bin (LoK's installer bakes them from the player's KH2 files; read only;
// MKPUP_RAGMAP_DIR=<dir> to point elsewhere). Build + run: sh tools/sora/driver/mkpup_test.sh
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#pragma clang diagnostic ignored "-Wunused-function"   // (the headers' other pure helpers)

#define POSE_BUF_BONES 256
#include "sora_retarget_core.h"   // (LoK runtime/; includes sora_ragmap.h)
#include "sora_ragmap_mickey.h"   // (LoK runtime/, unchanged)
#define MK_HOST_TEST
#include "sora_totk_mickey.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { g_n++; if (!(c)) { g_fail++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static RagRig g_rig = {.map = sora_ragmap_mickey, .nmap = MICKEY_RAGMAP_N, .parent = mk_rag_parent, .nbones = MICKEY_RAG_BONES,
                       .nbody = MICKEY_RAG_BODY_BONES, .kb_parent = MICKEY_RAG_KB_PARENT, .head_mesh = MICKEY_J_HEAD_MESH,
                       .root = MICKEY_J_ROOT, .head = MICKEY_J_HEAD, .bind = mk_rag_bind_pos};
static float g_bind[MICKEY_RAG_BONES * 12];
static void xf(const float p[3], float yaw, float pitch, const float t[3], float o[3]) {
    float y = p[1] * cosf(pitch) - p[2] * sinf(pitch), z = p[1] * sinf(pitch) + p[2] * cosf(pitch), x = p[0];
    o[0] = x * cosf(yaw) + z * sinf(yaw) + t[0], o[1] = y + t[1], o[2] = -x * sinf(yaw) + z * cosf(yaw) + t[2];
}
// Link's joints = Mickey's own bind joints moved by xf (as mimic_test.c's fake_link on Sora's rig)
static void fake_link(float (*L)[3], float hu[3], float hl[3], float yaw, float pitch, const float t[3]) {
    memset(L, 0, sizeof(float) * 3 * 121);
    for (int i = 0; i < MICKEY_RAGMAP_N; i++) {
        const SoraRagBone *m = &sora_ragmap_mickey[i];
        xf(rgc_pos(g_bind, m->sora), yaw, pitch, t, L[m->link]);
        xf(rgc_pos(g_bind, m->sora_to), yaw, pitch, t, L[m->link_to]);
        if (m->link_l >= 0) xf(rgc_pos(g_bind, m->sora_l), yaw, pitch, t, L[m->link_l]), xf(rgc_pos(g_bind, m->sora_r), yaw, pitch, t, L[m->link_r]);
    }
    xf(rgc_pos(g_bind, MICKEY_J_SPINE_3), yaw, pitch, t, L[LINK_J_SPINE_2]);
    float z[3] = {0, 0, 0}, ux[3] = {1, 0, 0}, uz[3] = {0, 0, 1};
    xf(ux, yaw, pitch, z, hu), xf(uz, yaw, pitch, z, hl);
}
static float seg_err(const float *pose, const float (*L)[3]) {
    float worst = 0;
    for (int i = 0; i < MICKEY_RAGMAP_N; i++) {
        const SoraRagBone *m = &sora_ragmap_mickey[i];
        if (m->role != SORA_RAG_LIMB) continue;
        float a[3], b[3];
        for (int j = 0; j < 3; j++) a[j] = rgc_pos(pose, m->sora_to)[j] - rgc_pos(pose, m->sora)[j], b[j] = L[m->link_to][j] - L[m->link][j];
        if (!rgc_norm(a) || !rgc_norm(b)) continue;
        float e = acosf(fminf(1, rgc_dot(a, b))) * 57.2958f;
        if (e > worst) worst = e;
    }
    return worst;
}

int main(void) {
    // ---- the end rule (pre-s324: any mimic state ended Mickey mode; with his rig the rescue goes on, LoK)
    CHECK(mk_mimic_ends(true, false) && !mk_mimic_ends(true, true) && !mk_mimic_ends(false, false) && !mk_mimic_ends(false, true), "end rule");
    // ---- the pelvis scale (LoK rag_retarget s118)
    CHECK(fabsf(mk_pup_ysc(40, 100, -1, 100, false) - 0.4f) < 1e-6f, "auto = root ratio");
    CHECK(fabsf(mk_pup_ysc(40, 100, -1, 100, true) - 1.0f) < 1e-6f, "swimming = mkswim 100");
    CHECK(fabsf(mk_pup_ysc(40, 100, -1, 80, true) - 0.8f) < 1e-6f, "mkswim 80");
    CHECK(fabsf(mk_pup_ysc(40, 100, 55, 100, true) - 0.55f) < 1e-6f && fabsf(mk_pup_ysc(40, 100, 55, 100, false) - 0.55f) < 1e-6f, "mkysc wins");
    CHECK(fabsf(mk_pup_ysc(40, 0, -1, 100, false) - 1.0f) < 1e-6f, "Sora's root unknown: 1");
    // ---- the real rig data
    const char *dir = getenv("MKPUP_RAGMAP_DIR"), *why = "";
    if (!dir) dir = "D:/SoraBotW/data/ragmap";
    char ps[400], pm[400];
    snprintf(ps, sizeof ps, "%s/sora.bin", dir), snprintf(pm, sizeof pm, "%s/mickey.bin", dir);
    bool sok = sora_ragmap_load(ps, SORA_RAG_BONES, sora_rag_parent, sora_rag_bind_pos, sora_ragmap, SORA_RAGMAP_N, &why) != 0;
    CHECK(sok, "%s: %s", ps, why);
    g_rig.ok = sora_ragmap_load(pm, MICKEY_RAG_BONES, mk_rag_parent, mk_rag_bind_pos, sora_ragmap_mickey, MICKEY_RAGMAP_N, &why) != 0;
    CHECK(g_rig.ok, "%s: %s", pm, why);
    if (!sok || !g_rig.ok) { printf("mkpup_test: %d checks, %d failed (no ragmap: the rest skipped)\n", g_n, g_fail); return 1; }
    float ysc = mk_pup_ysc(mk_rag_bind_pos[MICKEY_J_ROOT][1], sora_rag_bind_pos[SORA_J_ROOT][1], -1, 100, false);
    CHECK(ysc > 0.3f && ysc < 0.5f, "auto pelvis scale %.3f (LoK s118: ~0.39)", ysc);
    for (int k = 0; k < MICKEY_RAG_BONES; k++) {
        float *m = g_bind + k * 12;
        memset(m, 0, 12 * sizeof(float));
        m[0] = m[4] = m[8] = 1;
        memcpy(m + 9, mk_rag_bind_pos[k], 3 * sizeof(float));
    }
    static float pose[MICKEY_RAG_BONES * 12];
    static float L[121][3];
    float hu[3], hl[3], err, turn, t0[3] = {0, 0, 0};
    // 1. Link = Mickey's own bind, ysc 1: nothing moves
    fake_link(L, hu, hl, 0, 0, t0);
    memcpy(pose, g_bind, sizeof pose);
    rgc_retarget(&g_rig, (const float (*)[3])L, hu, hl, pose, MICKEY_RAG_BONES, false, 1, true, &err, &turn);
    float dmax = 0;
    for (int i = 0; i < MICKEY_RAG_BONES * 12; i++) dmax = fmaxf(dmax, fabsf(pose[i] - g_bind[i]));
    CHECK(dmax < 1e-2f, "identity retarget on Mickey's rig moved the pose by %.4f", dmax);
    // 2. turned 70 deg, leaning 25, moved: limbs follow; root on Skl_Root with the pelvis HEIGHT x ysc (x / z Link's)
    float t1[3] = {12, -30, 40};
    fake_link(L, hu, hl, 70 / 57.2958f, 25 / 57.2958f, t1);
    memcpy(pose, g_bind, sizeof pose);
    rgc_retarget(&g_rig, (const float (*)[3])L, hu, hl, pose, MICKEY_RAG_BONES, false, ysc, true, &err, &turn);
    float e2 = seg_err(pose, (const float (*)[3])L);
    CHECK(e2 < 1.0f, "turned + leaning: worst limb %.2f deg", e2);
    const float *r0 = rgc_pos(pose, MICKEY_J_ROOT);
    CHECK(fabsf(r0[0] - L[LINK_J_SKL_ROOT][0]) < 0.5f && fabsf(r0[2] - L[LINK_J_SKL_ROOT][2]) < 0.5f, "root x / z on Skl_Root");
    CHECK(fabsf(r0[1] - L[LINK_J_SKL_ROOT][1] * ysc) < 0.5f, "root height = Link's x %.2f (%.2f vs %.2f)", ysc, r0[1], L[LINK_J_SKL_ROOT][1] * ysc);
    // 3. the Keyblade (bones 198..209) shrunk onto the right palm (bone 169)
    rgc_kb_hide(pose, &g_rig);
    const float *kb = pose + MICKEY_RAG_BODY_BONES * 12, *palm = rgc_pos(pose, MICKEY_RAG_KB_PARENT);
    const float *kl = pose + (MICKEY_RAG_BONES - 1) * 12;
    CHECK(kb[0] == 0 && kb[4] == 0 && kb[9] == palm[0] && kb[11] == palm[2] && kl[8] == 0 && kl[10] == palm[1], "Keyblade bones 198..209 on the palm");
    CHECK(pose[(MICKEY_RAG_BODY_BONES - 1) * 12 + 0] != 0 || pose[(MICKEY_RAG_BODY_BONES - 1) * 12 + 1] != 0 || pose[(MICKEY_RAG_BODY_BONES - 1) * 12 + 2] != 0,
          "body bone 197 kept");
    printf("mkpup_test: %d checks, %d failed (pelvis x%.3f, identity %.4f, turned %.2f deg)\n", g_n, g_fail, ysc, dmax, e2);
    return g_fail != 0;
}
