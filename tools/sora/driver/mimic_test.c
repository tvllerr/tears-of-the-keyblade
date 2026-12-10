// Host test of tools/sora/driver/sora_totk_mimic.h's pure part (LoK's retarget math, the world -> model step, the sane
// check, the blend, the verb classes), no game. Needs the KH2 skeleton numbers: D:/SoraBotW/data/ragmap/sora.bin
// (built by LoK's installer from the player's own KH2 files; MIMIC_RAGMAP=<path> to point elsewhere).
// Build + run: sh tools/sora/driver/mimic_test.sh
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define POSE_BUF_BONES 256
// (copies of sora_totk.c's helpers the header's game-side stand-ins use; the retarget math is LoK's sora_retarget_core.h)
static float v3dot(const float *a, const float *b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
static bool v3norm(float *a) {
    float l = sqrtf(v3dot(a, a));
    if (!(l > 1e-6f)) return false;
    a[0] /= l, a[1] /= l, a[2] /= l;
    return true;
}
#define SORA_MIMIC_HOST
#include "sora_totk_mimic.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { g_n++; if (!(c)) { g_fail++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static float g_bind[SORA_RAG_BONES * 12];
// a rigid transform: p' = rot_y(yaw) * rot_x(pitch) * p + t (column vectors)
static void xf(const float p[3], float yaw, float pitch, const float t[3], float o[3]) {
    float y = p[1] * cosf(pitch) - p[2] * sinf(pitch), z = p[1] * sinf(pitch) + p[2] * cosf(pitch), x = p[0];
    o[0] = x * cosf(yaw) + z * sinf(yaw) + t[0], o[1] = y + t[1], o[2] = -x * sinf(yaw) + z * cosf(yaw) + t[2];
}
// Link's joints = Sora's own bind joints moved by xf: every map entry's Link joint sits where its Sora joint is
static void fake_link(float (*L)[3], float hu[3], float hl[3], float yaw, float pitch, const float t[3]) {
    memset(L, 0, sizeof(float) * 3 * MIMIC_J_N);
    for (int i = 0; i < SORA_RAGMAP_N; i++) {
        const SoraRagBone *m = &sora_ragmap[i];
        xf(rgc_pos(g_bind, m->sora), yaw, pitch, t, L[m->link]);
        xf(rgc_pos(g_bind, m->sora_to), yaw, pitch, t, L[m->link_to]);
        if (m->link_l >= 0) xf(rgc_pos(g_bind, m->sora_l), yaw, pitch, t, L[m->link_l]), xf(rgc_pos(g_bind, m->sora_r), yaw, pitch, t, L[m->link_r]);
    }
    xf(rgc_pos(g_bind, SORA_J_SPINE_3), yaw, pitch, t, L[LINK_J_SPINE_2]);
    float z[3] = {0, 0, 0}, ux[3] = {1, 0, 0}, uz[3] = {0, 0, 1};   // (bind 140: x up, z left in the test's bind = identity axes)
    xf(ux, yaw, pitch, z, hu), xf(uz, yaw, pitch, z, hl);
}
static float seg_err(const float *pose, const float (*L)[3]) {   // worst angle (deg) between Sora's and Link's limb segments
    float worst = 0;
    for (int i = 0; i < SORA_RAGMAP_N; i++) {
        const SoraRagBone *m = &sora_ragmap[i];
        if (m->role != SORA_RAG_LIMB) continue;
        float a[3], b[3];
        for (int j = 0; j < 3; j++) a[j] = rgc_pos(pose, m->sora_to)[j] - rgc_pos(pose, m->sora)[j], b[j] = L[m->link_to][j] - L[m->link][j];
        if (!v3norm(a) || !v3norm(b)) continue;
        float e = acosf(fminf(1, v3dot(a, b))) * 57.2958f;
        if (e > worst) worst = e;
    }
    return worst;
}

int main(void) {
    const char *path = getenv("MIMIC_RAGMAP");
    const char *why = "";
    if (!path) path = "D:/SoraBotW/data/ragmap/sora.bin";
    g_mrig.ok = sora_ragmap_load(path, SORA_RAG_BONES, sora_rag_parent, sora_rag_bind_pos, sora_ragmap, SORA_RAGMAP_N, &why) != 0;
    CHECK(g_mrig.ok, "ragmap %s: %s", path, why);
    if (!g_mrig.ok) { printf("mimic_test: %d checks, %d failed (no ragmap: the rest skipped)\n", g_n, g_fail); return 1; }
    // the base pose: Sora's bind positions with identity axes (a valid pose for the math)
    for (int k = 0; k < SORA_RAG_BONES; k++) {
        float *m = g_bind + k * 12;
        memset(m, 0, 12 * sizeof(float));
        m[0] = m[4] = m[8] = 1;
        memcpy(m + 9, sora_rag_bind_pos[k], 3 * sizeof(float));
    }
    static float pose[SORA_RAG_BONES * 12];
    static float L[MIMIC_J_N][3];
    float hu[3], hl[3], err, turn, t0[3] = {0, 0, 0};
    // 1. Link = Sora's own bind: nothing moves
    fake_link(L, hu, hl, 0, 0, t0);
    memcpy(pose, g_bind, sizeof pose);
    rgc_retarget(&g_mrig, (const float (*)[3])L, hu, hl, pose, SORA_RAG_BONES, false, 1, true, &err, &turn);
    float dmax = 0;
    for (int i = 0; i < SORA_RAG_BONES * 12; i++) dmax = fmaxf(dmax, fabsf(pose[i] - g_bind[i]));
    CHECK(dmax < 1e-2f, "identity retarget moved the pose by %.4f", dmax);
    CHECK(err * 57.2958f < 0.5f && turn * 57.2958f < 0.5f, "identity: err %.2f turn %.2f deg", err * 57.2958f, turn * 57.2958f);
    // 2. Link turned 70 deg, leaning 25 deg forward, moved: every limb follows, root on Skl_Root, head turned along
    float t1[3] = {12, -30, 40};
    fake_link(L, hu, hl, 70 / 57.2958f, 25 / 57.2958f, t1);
    memcpy(pose, g_bind, sizeof pose);
    rgc_retarget(&g_mrig, (const float (*)[3])L, hu, hl, pose, SORA_RAG_BONES, false, 1, true, &err, &turn);
    float e2 = seg_err(pose, (const float (*)[3])L);
    CHECK(e2 < 1.0f, "turned + leaning: worst limb %.2f deg", e2);
    const float *r0 = rgc_pos(pose, SORA_J_ROOT);
    float dr = sqrtf((r0[0] - L[LINK_J_SKL_ROOT][0]) * (r0[0] - L[LINK_J_SKL_ROOT][0]) + (r0[1] - L[LINK_J_SKL_ROOT][1]) * (r0[1] - L[LINK_J_SKL_ROOT][1]) +
                     (r0[2] - L[LINK_J_SKL_ROOT][2]) * (r0[2] - L[LINK_J_SKL_ROOT][2]));
    CHECK(dr < 0.5f, "Sora's root on Link's Skl_Root: %.2f cm off", dr);
    // 3. a bent elbow (Link's left forearm swung 90 deg): Sora's forearm follows, the upper arm stays
    fake_link(L, hu, hl, 0, 0, t0);
    {
        float *el = L[LINK_J_ARM_2_L], *wr = L[LINK_J_WRIST_L], *fi = L[LINK_J_FINGER_C_1_L];
        float d[3] = {wr[0] - el[0], wr[1] - el[1], wr[2] - el[2]}, len = sqrtf(v3dot(d, d)), f[3] = {fi[0] - wr[0], fi[1] - wr[1], fi[2] - wr[2]};
        wr[0] = el[0], wr[1] = el[1], wr[2] = el[2] + len;   // forearm now straight forward (+z)
        fi[0] = wr[0] + f[0] * 0, fi[1] = wr[1], fi[2] = wr[2] + sqrtf(v3dot(f, f));
    }
    memcpy(pose, g_bind, sizeof pose);
    rgc_retarget(&g_mrig, (const float (*)[3])L, hu, hl, pose, SORA_RAG_BONES, false, 1, true, &err, &turn);
    float e3 = seg_err(pose, (const float (*)[3])L);
    CHECK(e3 < 1.0f, "bent elbow: worst limb %.2f deg", e3);
    float fw[3];
    for (int j = 0; j < 3; j++) fw[j] = rgc_pos(pose, SORA_J_WRIST_L)[j] - rgc_pos(pose, SORA_J_ELBOW_L)[j];
    v3norm(fw);
    CHECK(fw[2] > 0.99f, "Sora's left forearm points forward (z %.3f)", fw[2]);
    // 4. the Keyblade hidden at the right palm
    mimic_keyblade_hide(pose, &g_mrig);
    const float *kb = pose + SORA_RAG_SORA_BONES * 12, *palm = rgc_pos(pose, SORA_RAG_KB_PARENT);
    CHECK(kb[0] == 0 && kb[4] == 0 && kb[9] == palm[0] && kb[11] == palm[2], "Keyblade bone 228 shrunk onto the palm");
    // 5. world -> model and back (sora_draw_win.c skin_verts: o = (c x + s z, y, -s x + c z) * scale + feet)
    {
        static float lb[130 * 16];
        int idx[MIMIC_J_N];
        for (int j = 0; j < MIMIC_J_N; j++) idx[j] = -1;
        idx[LINK_J_HEAD] = 5, idx[LINK_J_SKL_ROOT] = 1;
        float feet[3] = {390, 1650, 1410}, face = 2.1f, sc = 0.01f, q[3] = {20, 95, -13}, c = cosf(face), s = sinf(face);
        memset(lb, 0, sizeof lb);
        float *t = lb + 1 * 16 + 12;
        t[0] = (c * q[0] + s * q[2]) * sc + feet[0], t[1] = q[1] * sc + feet[1], t[2] = (-s * q[0] + c * q[2]) * sc + feet[2];
        float *h = lb + 5 * 16;   // head x axis = world up, z axis = world +x
        h[1] = 1, h[8] = 1;
        float ofs[3] = {0, 0, 0};
        mimic_link_model(lb, idx, feet, face, sc, ofs, L, 5, hu, hl);
        CHECK(fabsf(L[LINK_J_SKL_ROOT][0] - q[0]) < 1e-2f && fabsf(L[LINK_J_SKL_ROOT][1] - q[1]) < 1e-2f && fabsf(L[LINK_J_SKL_ROOT][2] - q[2]) < 1e-2f,
              "world -> model inverts the draw: %.3f %.3f %.3f", L[LINK_J_SKL_ROOT][0], L[LINK_J_SKL_ROOT][1], L[LINK_J_SKL_ROOT][2]);
        CHECK(fabsf(hu[1] - 1) < 1e-5f && fabsf(hl[0] - c) < 1e-5f && fabsf(hl[2] - s) < 1e-5f, "head axes turned into model space");
        // the sane check
        float mx;
        for (int b = 0; b < 130; b++) lb[b * 16 + 12] = feet[0], lb[b * 16 + 13] = feet[1] + 0.01f * b, lb[b * 16 + 14] = feet[2];
        CHECK(mimic_bones_sane(lb, 130, feet, &mx) && mx > 1.2f, "a 1.3 m tall cloud is sane (%.2f)", mx);
        lb[7 * 16 + 13] = feet[1] + 4;
        CHECK(!mimic_bones_sane(lb, 130, feet, &mx), "a bone 4 m away is not");
        lb[7 * 16 + 13] = NAN;
        CHECK(!mimic_bones_sane(lb, 130, feet, &mx) && isinf(mx), "a NaN bone is not");
        for (int b = 0; b < 130; b++) lb[b * 16 + 13] = feet[1];
        CHECK(!mimic_bones_sane(lb, 130, feet, &mx), "all bones on one point are not");
        // a missing finger base: the forearm line 8 cm on
        idx[LINK_J_FINGER_C_1_L] = -1;
        L[LINK_J_ARM_2_L][0] = 0, L[LINK_J_ARM_2_L][1] = 100, L[LINK_J_ARM_2_L][2] = 0;
        L[LINK_J_WRIST_L][0] = 0, L[LINK_J_WRIST_L][1] = 80, L[LINK_J_WRIST_L][2] = 0;
        mimic_fill_missing(L, idx);
        CHECK(fabsf(L[LINK_J_FINGER_C_1_L][1] - 72) < 1e-3f, "missing finger base = 8 cm past the wrist (%.2f)", L[LINK_J_FINGER_C_1_L][1]);
    }
    // 6. the blend: ends exact, the middle keeps row lengths and stays orthogonal
    {
        float a[12] = {2, 0, 0, 0, 2, 0, 0, 0, 2, 1, 2, 3}, b[12] = {0, 2, 0, -2, 0, 0, 0, 0, 2, 5, 6, 7}, o[12];
        mimic_blend(a, b, 0, 1, o);
        CHECK(fabsf(o[0] - 2) < 1e-5f && fabsf(o[9] - 1) < 1e-5f, "blend 0 = from");
        mimic_blend(a, b, 1, 1, o);
        CHECK(fabsf(o[1] - 2) < 1e-5f && fabsf(o[11] - 7) < 1e-5f, "blend 1 = to");
        mimic_blend(a, b, 0.5f, 1, o);
        CHECK(fabsf(sqrtf(v3dot(o, o)) - 2) < 1e-4f && fabsf(v3dot(o, o + 3)) < 1e-4f && fabsf(o[10] - 4) < 1e-5f,
              "blend 0.5: row length %.4f, x.y %.5f", sqrtf(v3dot(o, o)), v3dot(o, o + 3));
    }
    // 7. verb classes (main+0x36370b8 names)
    CHECK(mimic_verb_class(70) == MC_CLIMB && mimic_verb_class(69) == MC_CLIMB, "Climb / DashUp = climb");
    CHECK(mimic_verb_class(97) == MC_SWIM, "Swim = swim");
    CHECK(mimic_verb_class(188) == MC_DOWN && mimic_verb_class(159) == MC_DOWN && mimic_verb_class(103) == MC_DOWN, "Down / Die / GetUp = down");
    CHECK(mimic_verb_class(24) == MC_RIDE && mimic_verb_class(30) == MC_RIDE, "Ride / Surf = ride");
    CHECK(mimic_verb_class(61) == MC_POWER, "UseSpecialPower = power");
    CHECK(mimic_verb_class(12) == MC_OTHER && mimic_verb_class(214) == MC_OTHER, "Crouch / Sit = other");
    CHECK(mimic_verb_class(5) == MC_DIVE && mimic_verb_class(19) == MC_DIVE && mimic_verb_class(20) == MC_DIVE, "Glide / AirDive / GuideDive = dive (s321 skydive: only with R1 held, mimic_want)");
    CHECK(mimic_class_mask("climb,dive") == ((1u << MC_CLIMB) | (1u << MC_DIVE)) && !strcmp(MC_NAME[MC_DIVE], "dive"), "dive in the class list");
    static const int own[] = {0, 1, 2, 3, 4, 13, 15, 32, 33, 40, 57, 58, 94, 95, 124, 151, 152, 129};
    for (int i = 0; i < (int)(sizeof own / sizeof *own); i++)
        CHECK(mimic_verb_class(own[i]) == MC_NONE, "verb %d stays Sora's own", own[i]);
    CHECK(mimic_class_mask("climb,event") == ((1u << MC_CLIMB) | (1u << MC_EVENT)), "class list");
    CHECK(mimic_class_mask("swimx,ride") == (1u << MC_RIDE), "unknown names ignored");
    // (s328 fix328e, review328e L2) a knockdown = LoK's ragdoll: the Keyblade kept (local draw + wire); every other class = LoK's puppet
    CHECK(MIMIC_DOWNKB_DEFAULT == 1 && g_mimic_downkb == 1 && mimic_kb_kept(MC_DOWN, 1, false) && !mimic_kb_kept(MC_DOWN, 0, false), "down keeps the Keyblade (key 0 = hidden, as before)");
    CHECK(!mimic_kb_kept(MC_DOWN, 1, true) && !g_mimic_wpn_busy, "down with Link's weapon in use: the old empty hand (review328f T1)");
    for (int c = MC_NONE; c < MC_N; c++)
        if (c != MC_DOWN) CHECK(!mimic_kb_kept(c, 1, false), "class %s hides the Keyblade (LoK puppet)", MC_NAME[c]);
    // 8. (s328 holdfix) TotK's hold in AS slot 1: s328 selftest m6 "verbs 40 44 ..." (slot 0 Wait, slot 1 Carry)
    CHECK(mimic_slot_verb(40, 44, true) == 44 && mimic_verb_class(mimic_slot_verb(40, 44, true)) == MC_OTHER, "Wait + slot-1 Carry = other (key on)");
    CHECK(mimic_slot_verb(1, 44, true) == 44 && mimic_slot_verb(33, 42, true) == 42 && mimic_slot_verb(13, 46, true) == 46,
          "Walk / Fall / Jump + slot-1 PreLift .. Throw = the slot-1 verb");
    CHECK(mimic_slot_verb(40, 44, false) == 40 && mimic_slot_verb(1, 43, false) == 1, "key off = slot 0, exactly as before");
    CHECK(mimic_slot_verb(70, 44, true) == 70 && mimic_slot_verb(97, 44, true) == 97 && mimic_slot_verb(188, 44, true) == 188,
          "slot 0 with its own class (climb / swim / down) wins over the hold");
    static const int notheld[] = {-1, 0, 41, 47, 49, 61, 55};   // (none, None, GetAngry, ThrowWeapon, Put, UseSpecialPower, PickUp)
    for (int i = 0; i < (int)(sizeof notheld / sizeof *notheld); i++)
        CHECK(mimic_slot_verb(40, notheld[i], true) == 40, "slot-1 verb %d is no hold: slot 0", notheld[i]);
    {   // (s320 drive2; LoK rag_follow_bone / keyblade2_hide) a form's 2nd blade bones ride bone 86 rigidly, then shrink to its palm
        static float pose[252 * 12];
        float *h = pose + MIMIC_KB2_PARENT * 12, old[12];
        memset(pose, 0, sizeof pose);
        h[0] = 1, h[4] = 1, h[8] = 1, h[9] = 10, h[10] = 20, h[11] = 30;   // the hand: identity at (10, 20, 30)
        float *k = pose + 245 * 12;
        k[0] = 1, k[4] = 1, k[8] = 1, k[9] = 10, k[10] = 25, k[11] = 30;   // a blade bone 5 above the hand
        memcpy(old, h, sizeof old);
        memset(h, 0, 12 * sizeof(float));
        h[1] = 1, h[3] = -1, h[8] = 1;   // the hand turned 90 deg about z, moved to the origin
        rgc_follow_bone(pose, old, MIMIC_KB2_PARENT, 240, 252);
        // the blade bone's offset (0, 5, 0) in the hand's frame -> the new hand's y row (-1, 0, 0) * 5
        CHECK(fabsf(k[9] + 5) < 1e-4f && fabsf(k[10]) < 1e-4f && fabsf(k[11]) < 1e-4f, "2nd blade bone follows the hand (%.3f %.3f %.3f)", k[9], k[10], k[11]);
        CHECK(fabsf(k[1] - 1) < 1e-4f && fabsf(k[3] + 1) < 1e-4f && fabsf(k[8] - 1) < 1e-4f, "... and turns with it");
        mimic_keyblade2_hide(pose, 240, 252);
        CHECK(k[0] == 0 && k[4] == 0 && k[8] == 0 && k[9] == h[9] && k[10] == h[10], "2nd blade hidden at the palm");
    }
    printf("mimic_test: %d checks, %d failed (identity %.4f, turned %.2f deg, root %.2f cm, bent %.2f deg)\n", g_n, g_fail, dmax, e2, dr, e3);
    return g_fail != 0;
}
