// Host test of tools/sora/driver/sora_totk_mimic.h's retarget after it started compiling LoK's own (sw-a41
// runtime/sora_retarget_core.h, s321 share5; the verb classes, joint names, head-axes check and blends are untouched), no
// game. Needs the KH2 skeleton numbers: D:/SoraBotW/data/ragmap/sora.bin (MIMIC_RAGMAP=<path> elsewhere). Two parts:
//  1. DIFFERENTIAL: the pinned pre-share code (retarget_old_s321.inc, sora-totk 3de9236, names renamed) and today's side by
//     side on random inputs: mimic_retarget's retarget lines (Link's joints incl. the 3 cm pelvis edge, half turns, zero
//     limbs, NaN; random base poses incl. a Form's 252 bones; head step on / off) -> the pose, hu / hl, err, turn (memcmp);
//     mimic_bones_sane on sane / far / NaN / one-point clouds; mimic_link_model (TotK joint indices incl. -1, a Head bone or
//     none, Tears' ofs with ofs[1] = 0) -> L (bits; +0 / -0 of a zero counted apart: LoK drops ofs[1], see below), hu / hl;
//     mimic_blend incl. out = a (chestanim) and out = b;
//  2. the glue check: today's sora_totk_mimic.h (read in at compile time with #embed) still holds the mirrored lines.
// The one deliberate difference: Tears' old mimic_link_model added ofs[1] (always 0 in Tears) to each joint's height;
// LoK's (now shared) does not: dy + 0 differs from dy only for dy = -0 (Link's bone height exactly -0 over feet at +0).
// Build + run: sh tools/sora/driver/retarget_test.sh [out dir] [scenarios]
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#pragma clang diagnostic ignored "-Wunused-function"
#pragma clang diagnostic ignored "-Wunused-parameter"
#pragma clang diagnostic ignored "-Wc23-extensions"

static int fails, runs;
#define CHECK(c) do { runs++; if (!(c)) { fails++; printf("  FAIL %s:%d %s\n", __FILE__, __LINE__, #c); } } while (0)

#define POSE_BUF_BONES 256
// (copies of sora_totk.c's helpers: the old pinned code and the header's game-side stand-ins use them)
static float v3dot(const float *a, const float *b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
static void v3cross(const float *a, const float *b, float *o) {
    o[0] = a[1] * b[2] - a[2] * b[1], o[1] = a[2] * b[0] - a[0] * b[2], o[2] = a[0] * b[1] - a[1] * b[0];
}
static bool v3norm(float *a) {
    float l = sqrtf(v3dot(a, a));
    if (!(l > 1e-6f)) return false;
    a[0] /= l, a[1] /= l, a[2] /= l;
    return true;
}
static void ortho_rows(float *m, const float len[3]) {
    float *x = m, *y = m + 3, *z = m + 6, lx = len[0], ly = len[1], lz = len[2];
    if (!v3norm(x)) return;
    float d = v3dot(y, x);
    y[0] -= d * x[0], y[1] -= d * x[1], y[2] -= d * x[2];
    if (!v3norm(y)) return;
    float n[3];
    v3cross(x, y, n);
    if (v3dot(n, z) < 0) n[0] = -n[0], n[1] = -n[1], n[2] = -n[2];  // (keep the bake's handedness)
    for (int j = 0; j < 3; j++) x[j] *= lx, y[j] *= ly, z[j] = n[j] * lz;
}
#define SORA_MIMIC_HOST
#include "sora_totk_mimic.h"   // today's, as it is
typedef struct { bool head_on; float err, turn; } MiS;   // (mimic_retarget's MI fields these lines use)

// ---------------------------------------------------------------- the pinned old code, renamed
#define MimicRig O_MimicRig
#define g_mrig o_g_mrig
#define mimic_mask_init o_mimic_mask_init
#define mpos o_mpos
#define mimic_rot_subtree o_mimic_rot_subtree
#define mimic_aim_rot o_mimic_aim_rot
#define mimic_frame_of o_mimic_frame_of
#define mimic_retarget_core o_mimic_retarget_core
#define mimic_keyblade_hide o_mimic_keyblade_hide
#define mimic_follow_bone o_mimic_follow_bone
#define mimic_keyblade2_hide o_mimic_keyblade2_hide
#define mimic_bones_sane o_mimic_bones_sane
#define mimic_link_model o_mimic_link_model
#define mimic_blend o_mimic_blend
#define MI (*mi)
#undef MIMIC_KB2_PARENT
#include "retarget_old_s321.inc"
#undef MimicRig
#undef g_mrig
#undef mimic_mask_init
#undef mpos
#undef mimic_rot_subtree
#undef mimic_aim_rot
#undef mimic_frame_of
#undef mimic_retarget_core
#undef mimic_keyblade_hide
#undef mimic_follow_bone
#undef mimic_keyblade2_hide
#undef mimic_bones_sane
#undef mimic_link_model
#undef mimic_blend

// ---------------------------------------------------------------- today's glue lines (mirrored; checked in part 2)
static const char *g_glue[16];
static int g_nglue;
#define GLUEB(name, ...)                                        \
    __VA_ARGS__                                                 \
    static const char name##_glue[] = #__VA_ARGS__;             \
    static bool name##_r;                                       \
    if (!name##_r) name##_r = true, g_glue[g_nglue++] = name##_glue;
static void mimic_retarget_tail_new(float *g_mpose, float (*L)[3], float hu[3], float hl[3], int nb, bool form, MiS *mi) {
    RagRig *rg = &g_mrig;   // (s324 mickey2: Sora's rig + ysc 1 when no guest rig is picked = the lines below as before)
    float ysc = 1.0f;
    int cls = MC_CLIMB;   // (s328 fix328e L2: every class but down hides the Keyblade as the pinned code did; down = LoK's ragdoll, mimic_test)
GLUEB(g_ret,
    rgc_retarget(rg, (const float (*)[3])L, hu, hl, g_mpose, nb, form, ysc, MI.head_on, &MI.err, &MI.turn);   // (LoK rag_retarget_core, form: the blade on 86; s324 mickey2: a guest's rig + ysc)
    if (!mimic_kb_kept(cls, g_mimic_downkb, g_mimic_wpn_busy)) {   // (s328 fix328e L2: a knockdown = LoK's ragdoll keeps both blades; else LoK's puppet)
        mimic_keyblade_hide(g_mpose, rg);
        if (form) mimic_keyblade2_hide(g_mpose, SORA_RAG_BONES, nb);   // (LoK keyblade2_hide)
    }
)
}
static const char *const GLUE_LINES[] = {
    "#include \"sora_retarget_core.h\"", "typedef RagRig MimicRig;", "#define MIMIC_KB2_PARENT RGC_KB2_PARENT",
};
static const char MIMIC_H[] = {
#embed "sora_totk_mimic.h"
    , 0};

// ---------------------------------------------------------------- random inputs
#define PI 3.14159265f
static uint64_t g_rng = 0x5321777;
static uint32_t rr(void) { g_rng ^= g_rng << 13, g_rng ^= g_rng >> 7, g_rng ^= g_rng << 17; return (uint32_t)(g_rng >> 16); }
static float fr(float lo, float hi) { return lo + (hi - lo) * (float)(rr() % 1000001) / 1000000.0f; }
static float special(float v) {   // now and then an awkward value: 0, -0, tiny, NaN, inf
    switch (rr() % 400) {
    case 0: return 0;
    case 1: return -0.0f;
    case 2: return 1e-9f;
    case 3: return NAN;
    case 4: return INFINITY;
    default: return v;
    }
}
static void rnd_rot(float R[9], float sc) {
    float a = fr(-PI, PI), b = fr(-PI, PI), c = fr(-PI, PI);
    float ca = cosf(a), sa = sinf(a), cb = cosf(b), sb = sinf(b), cc = cosf(c), sc2 = sinf(c);
    float M[9] = {cb * cc, cb * sc2, -sb, sa * sb * cc - ca * sc2, sa * sb * sc2 + ca * cc, sa * cb, ca * sb * cc + sa * sc2, ca * sb * sc2 - sa * cc, ca * cb};
    for (int i = 0; i < 9; i++) M[i] *= sc * fr(0.8f, 1.2f);
    memcpy(R, M, sizeof M);
}
static void rnd_pose(float *pose, int nb, int mode) {
    for (int k = 0; k < nb; k++) {
        float *m = pose + k * 12;
        if (mode == 0) memset(m, 0, 9 * sizeof(float)), m[0] = m[4] = m[8] = 1;
        else rnd_rot(m, 1);
        const float *bp = sora_rag_bind_pos[k % SORA_RAG_BONES];
        for (int j = 0; j < 3; j++) m[9 + j] = bp[j] + (mode == 2 ? fr(-15, 15) : 0);
        if (rr() % 200 == 0) m[rr() % 12] = special(m[0]);
    }
}
static void rnd_link(float (*L)[3], float hu[3], float hl[3]) {
    float yaw = fr(-PI, PI), pitch = fr(-1.2f, 1.2f), t[3] = {fr(-50, 50), fr(-80, 40), fr(-50, 50)}, noise = rr() % 3 ? fr(0, 25) : 0;
    for (int j = 0; j < MIMIC_J_N; j++) L[j][0] = fr(-100, 100), L[j][1] = fr(0, 180), L[j][2] = fr(-100, 100);
    for (int i = 0; i < SORA_RAGMAP_N; i++) {
        const SoraRagBone *m = &sora_ragmap[i];
        const int js[4] = {m->sora, m->sora_to, m->sora_l, m->sora_r}, lj[4] = {m->link, m->link_to, m->link_l, m->link_r};
        for (int q = 0; q < 4; q++) {
            if (lj[q] < 0 || js[q] < 0) continue;
            const float *p = sora_rag_bind_pos[js[q]];
            float y = p[1] * cosf(pitch) - p[2] * sinf(pitch), z = p[1] * sinf(pitch) + p[2] * cosf(pitch), x = p[0];
            L[lj[q]][0] = x * cosf(yaw) + z * sinf(yaw) + t[0] + fr(-noise, noise);
            L[lj[q]][1] = y + t[1] + fr(-noise, noise);
            L[lj[q]][2] = -x * sinf(yaw) + z * cosf(yaw) + t[2] + fr(-noise, noise);
        }
    }
    int odd = (int)(rr() % 10);
    if (odd == 0) memcpy(L[LINK_J_SPINE_1], L[LINK_J_SKL_ROOT], sizeof L[0]);
    if (odd == 1) {   // a limb exactly back along Sora's (aim_rot's half turn)
        const SoraRagBone *m = &sora_ragmap[rr() % SORA_RAGMAP_N];
        for (int j = 0; j < 3; j++) L[m->link_to][j] = L[m->link][j] - (sora_rag_bind_pos[m->sora_to][j] - sora_rag_bind_pos[m->sora][j]);
    }
    if (odd == 2) { const SoraRagBone *m = &sora_ragmap[rr() % SORA_RAGMAP_N]; memcpy(L[m->link_to], L[m->link], sizeof L[0]); }
    if (odd == 3) L[rr() % MIMIC_J_N][rr() % 3] = special(NAN);
    for (int i = 0; odd == 4 && i < SORA_RAGMAP_N; i++)   // (Spine_1 about 3 cm from Skl_Root: the pelvis rule's edge)
        if (sora_ragmap[i].role == SORA_RAG_PELVIS) {
            float d[3] = {fr(-1, 1), fr(-1, 1), fr(-1, 1)}, l = fr(2.6f, 3.2f);
            v3norm(d);
            for (int j = 0; j < 3; j++) L[sora_ragmap[i].link_to][j] = L[sora_ragmap[i].link][j] + d[j] * l;
        }
    for (int j = 0; j < 3; j++) hu[j] = fr(-2, 2), hl[j] = fr(-2, 2);
    if (rr() % 15 == 0) hu[0] = hu[1] = hu[2] = 0;
    if (rr() % 15 == 0) memcpy(hl, hu, 12);
}

// ---------------------------------------------------------------- part 1
static int g_bad;
static void cmp(bool ok, int sc, const char *what) {
    runs++;
    if (!ok) { fails++; if (g_bad++ < 10) printf("  FAIL differential: scenario %d: %s differs\n", sc, what); }
}
static bool same_f(float a, float b, long *zsign) {   // bits, but +0 / -0 counted apart
    uint32_t x, y;
    memcpy(&x, &a, 4), memcpy(&y, &b, 4);
    if (x == y) return true;
    if (a == 0 && b == 0) { (*zsign)++; return true; }
    return false;
}
static void differential(int scenarios) {
    static float p0[POSE_BUF_BONES * 12], p1[POSE_BUF_BONES * 12], L[MIMIC_J_N][3], L0[MIMIC_J_N][3], L1[MIMIC_J_N][3];
    static float lb[140 * 16];
    long rets = 0, forms = 0, heads = 0, sane = 0, insane = 0, models = 0, nohead = 0, zsign = 0, blends = 0, alias = 0;
    for (int sc = 0; sc < scenarios; sc++) {
        for (int rep = 0; rep < 4; rep++) {   // the retarget lines
            bool form = rr() % 3 == 0;
            int nb = form ? 252 : SORA_RAG_BONES;
            float hu[3], hl[3], hu0[3], hl0[3], hu1[3], hl1[3];
            rnd_link(L, hu, hl);
            rnd_pose(p0, nb, (int)(rr() % 3));
            memcpy(p1, p0, sizeof p0), memcpy(hu0, hu, 12), memcpy(hu1, hu, 12), memcpy(hl0, hl, 12), memcpy(hl1, hl, 12);
            MiS m0 = {rr() % 4 != 0, -1, -1}, m1 = m0;
            mimic_retarget_tail_s321(p0, L, hu0, hl0, nb, form, &m0);
            mimic_retarget_tail_new(p1, L, hu1, hl1, nb, form, &m1);
            cmp(!memcmp(p0, p1, sizeof(float) * 12 * (size_t)nb), sc, "the pose");
            cmp(!memcmp(hu0, hu1, 12) && !memcmp(hl0, hl1, 12), sc, "the head axes");
            cmp(!memcmp(&m0.err, &m1.err, 4) && !memcmp(&m0.turn, &m1.turn, 4), sc, "err / turn");
            rets++, forms += form, heads += m0.head_on;
        }
        for (int rep = 0; rep < 4; rep++) {   // the sane test
            int n = 100 + (int)(rr() % 40);
            float feet[3] = {fr(-500, 500), fr(-50, 300), fr(-500, 500)}, top = rr() % 3 ? fr(0.5f, 2.5f) : fr(0.1f, 6);
            for (int b = 0; b < n; b++)
                for (int j = 0; j < 3; j++) lb[b * 16 + 12 + j] = feet[j] + fr(-top, top) * (j == 1 ? 1 : 0.4f);
            int odd = (int)(rr() % 6);
            if (odd == 0) lb[(rr() % (uint32_t)n) * 16 + 12 + rr() % 3] = rr() % 2 ? NAN : INFINITY;
            if (odd == 1) for (int b = 0; b < n; b++) memcpy(lb + b * 16 + 12, feet, 12);
            if (odd == 2) {   // the 3 m / 0.3 m edges
                for (int b = 0; b < n; b++) memcpy(lb + b * 16 + 12, feet, 12);
                lb[(rr() % (uint32_t)n) * 16 + 13] = feet[1] + (rr() % 2 ? fr(2.98f, 3.02f) : fr(0.29f, 0.31f));
            }
            float d0 = -1, d1 = -2;
            bool s0 = o_mimic_bones_sane(lb, n, feet, &d0), s1 = mimic_bones_sane(lb, n, feet, &d1);
            cmp(s0 == s1 && !memcmp(&d0, &d1, 4), sc, "the sane test");
            sane += s0, insane += !s0;
        }
        for (int rep = 0; rep < 4; rep++) {   // Link's joints into model space
            int n = 130, idx[MIMIC_J_N];
            for (int b = 0; b < n * 16; b++) lb[b] = fr(-3, 3);
            float feet[3] = {fr(-500, 500), fr(-50, 300), fr(-500, 500)};
            for (int b = 0; b < n; b++)
                for (int j = 0; j < 3; j++) lb[b * 16 + 12 + j] = feet[j] + fr(-1.5f, 1.5f) + (j == 1 ? 0.9f : 0);
            for (int j = 0; j < MIMIC_J_N; j++) idx[j] = rr() % 6 ? (int)(rr() % (uint32_t)n) : -1;
            if (rr() % 3 == 0) {   // a bone exactly level with the feet (+0 - +0, and -0 - +0 = the zero sign case)
                int b = idx[rr() % MIMIC_J_N];
                if (b >= 0) feet[1] = 0, lb[b * 16 + 13] = rr() % 2 ? -0.0f : 0.0f;
            }
            if (rr() % 30 == 0) lb[(rr() % (uint32_t)n) * 16 + 12 + rr() % 3] = special(NAN);
            float face = fr(-PI, PI), scale = rr() % 4 ? 0.01f : fr(0.005f, 0.02f), ofs[3] = {0, 0, 0};
            if (rr() % 2) ofs[0] = fr(-80, 80), ofs[2] = fr(-80, 80);   // (Tears' ragofs: x / z only)
            int head = rr() % 5 ? (int)(rr() % (uint32_t)n) : -1;
            float hu0[3] = {9, 9, 9}, hl0[3] = {9, 9, 9}, hu1[3] = {8, 8, 8}, hl1[3] = {8, 8, 8};
            memset(L0, 0x55, sizeof L0), memset(L1, 0x55, sizeof L1);
            o_mimic_link_model(lb, idx, feet, face, scale, ofs, L0, head, hu0, hl0);
            mimic_link_model(lb, idx, feet, face, scale, ofs, L1, head, hu1, hl1);
            bool ok = true;
            for (int j = 0; j < MIMIC_J_N; j++)
                for (int k = 0; k < 3; k++) ok = same_f(L0[j][k], L1[j][k], &zsign) && ok;
            cmp(ok && !memcmp(hu0, hu1, 12) && !memcmp(hl0, hl1, 12), sc, "Link's joints in model space");
            models++, nohead += head < 0;
        }
        for (int rep = 0; rep < 3; rep++) {   // the blend (chestanim: out = a; the get-up: out = a third buffer)
            int nb = 1 + (int)(rr() % 20);
            static float a0[20 * 12], b0[20 * 12], a1[20 * 12], b1[20 * 12], o0[20 * 12], o1[20 * 12];
            rnd_pose(a0, nb, 1 + (int)(rr() % 2)), rnd_pose(b0, nb, 1 + (int)(rr() % 2));
            if (rr() % 10 == 0) memset(a0 + 12 * (rr() % (uint32_t)nb), 0, 36);   // (a flat bone: ortho_rows gives up)
            memcpy(a1, a0, sizeof a0), memcpy(b1, b0, sizeof b0);
            float w = rr() % 5 ? fr(0, 1) : (float)(rr() % 2);
            int mode = (int)(rr() % 3);
            float *out0 = mode == 0 ? o0 : mode == 1 ? a0 : b0, *out1 = mode == 0 ? o1 : mode == 1 ? a1 : b1;
            o_mimic_blend(a0, b0, w, nb, out0);
            mimic_blend(a1, b1, w, nb, out1);
            cmp(!memcmp(out0, out1, sizeof(float) * 12 * (size_t)nb) && !memcmp(a0, a1, sizeof a0) && !memcmp(b0, b1, sizeof b0), sc, "the blend");
            blends++, alias += mode != 0;
        }
    }
    printf("  differential: %d scenarios: %ld retargets (%ld with a Form's blade, %ld with the head step), %ld sane / %ld not, %ld joint conversions "
           "(%ld without a Head bone; %ld joint heights +0 vs -0), %ld blends (%ld in place); %d mismatches\n",
           scenarios, rets, forms, heads, sane, insane, models, nohead, zsign, blends, alias, g_bad);
    CHECK(forms > scenarios / 2 && sane > scenarios / 2 && insane > scenarios / 2 && alias > scenarios);
}

// ---------------------------------------------------------------- part 2
static size_t norm(const char *s, char *o, size_t cap) {   // comments -> a space, white space folded (strings kept)
    size_t n = 0;
    bool sp = false;
    for (const char *p = s; *p && n + 2 < cap;) {
        if (*p == '"' || *p == '\'') {
            char q = *p;
            if (sp && n) o[n++] = ' ';
            sp = false;
            o[n++] = *p++;
            while (*p && *p != q && n + 2 < cap) { if (*p == '\\' && p[1]) o[n++] = *p++; o[n++] = *p++; }
            if (*p) o[n++] = *p++;
            continue;
        }
        if (p[0] == '/' && p[1] == '/') { while (*p && *p != '\n') p++; sp = true; continue; }
        if (p[0] == '/' && p[1] == '*') { p += 2; while (*p && !(p[0] == '*' && p[1] == '/')) p++; if (*p) p += 2; sp = true; continue; }
        if (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r') { sp = true, p++; continue; }
        if (sp && n) o[n++] = ' ';
        sp = false;
        o[n++] = *p++;
    }
    o[n] = 0;
    return n;
}
static void glue_check(void) {
    static char src[sizeof MIMIC_H + 16], g[4096];
    norm(MIMIC_H, src, sizeof src);
    int miss = 0;
    for (int i = 0; i < g_nglue; i++) {
        norm(g_glue[i], g, sizeof g);
        if (!strstr(src, g)) miss++, printf("  FAIL glue: sora_totk_mimic.h no longer has: %.300s\n", g);
    }
    for (size_t i = 0; i < sizeof GLUE_LINES / sizeof *GLUE_LINES; i++)
        if (!strstr(MIMIC_H, GLUE_LINES[i])) miss++, printf("  FAIL glue: sora_totk_mimic.h no longer has: %s\n", GLUE_LINES[i]);
    runs++, fails += miss != 0 || g_nglue != 1;
    int all = g_nglue + (int)(sizeof GLUE_LINES / sizeof *GLUE_LINES);
    printf("  glue: %d of %d glue blocks / lines found in today's sora_totk_mimic.h\n", all - miss, all);
}

int main(int argc, char **argv) {
    const char *path = getenv("MIMIC_RAGMAP") ? getenv("MIMIC_RAGMAP") : "D:/SoraBotW/data/ragmap/sora.bin", *why = "";
    g_mrig.ok = o_g_mrig.ok = sora_ragmap_load(path, SORA_RAG_BONES, sora_rag_parent, sora_rag_bind_pos, sora_ragmap, SORA_RAGMAP_N, &why) != 0;
    if (!g_mrig.ok) { printf("retarget_test: no ragmap %s (%s): nothing to compare\nretarget_test: 0/1 passed\n", path, why); return 1; }
    differential(argc > 1 ? atoi(argv[1]) : 600);
    glue_check();
    printf("retarget_test: %d/%d passed\n", runs - fails, runs);
    return fails ? 1 : 0;
}
