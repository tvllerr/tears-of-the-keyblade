// (s321 share5) PINNED pre-share Tears mimic retarget code: sora-totk 3de9236 tools/sora/driver/sora_totk_mimic.h lines
// 63-272 (MimicRig .. mimic_blend) and mimic_retarget's retarget lines 465-470 (wrapped as a function: MI = *mi), copied
// byte for byte by sb/s321/share5/tears/mkpins_t.py. The oracle of tools/sora/driver/retarget_test.c: NEVER edit.
typedef struct {
    const SoraRagBone *map;
    int nmap;
    const int16_t *parent;
    int nbones, nbody, kb_parent, head_mesh;
    uint8_t mask[SORA_RAGMAP_N][SORA_RAG_BONES];   // each map entry's subtree (the bone and its descendants)
    bool ready;
    bool ok;   // data/ragmap/sora.bin loaded
} MimicRig;
static MimicRig g_mrig = {.map = sora_ragmap, .nmap = SORA_RAGMAP_N, .parent = sora_rag_parent, .nbones = SORA_RAG_BONES,
                          .nbody = SORA_RAG_SORA_BONES, .kb_parent = SORA_RAG_KB_PARENT, .head_mesh = 140};
// (LoK SORA_J_HEAD_MESH 140: "138's axes lean 0.16 rad with the neck; 139 straightens them: 140 = bind x up, y fwd, z left")

static void mimic_mask_init(MimicRig *rg) {   // (LoK rmask_init)
    if (rg->ready) return;
    rg->ready = true;
    for (int i = 0; i < rg->nmap; i++)
        for (int k = 0; k < rg->nbones; k++)
            for (int a = k; a >= 0; a = rg->parent[a])
                if (a == rg->map[i].sora) { rg->mask[i][k] = 1; break; }
}
static const float *mpos(const float *pose, int b) { return pose + b * 12 + 9; }   // (LoK rpos: row 3 = the position)

// v' = (v - p) R + p for the subtree's positions, r R for its axes (row vectors, as the bake)   (LoK rot_subtree)
static void mimic_rot_subtree(float *pose, const uint8_t *mask, const float R[3][3], const float p[3], int nbones) {
    for (int k = 0; k < nbones; k++) {
        if (!mask[k]) continue;
        for (int r = 0; r < 4; r++) {
            float *v = pose + k * 12 + r * 3, q[3] = {v[0], v[1], v[2]};
            if (r == 3) q[0] -= p[0], q[1] -= p[1], q[2] -= p[2];
            for (int j = 0; j < 3; j++) v[j] = q[0] * R[0][j] + q[1] * R[1][j] + q[2] * R[2][j] + (r == 3 ? p[j] : 0);
        }
    }
}
static void mimic_aim_rot(const float a[3], const float b[3], float R[3][3]) {   // a R = b, unit vectors, shortest arc (LoK aim_rot)
    float k[3], c = v3dot(a, b);
    v3cross(a, b, k);
    if (c < -0.9999f) {   // (opposite: half a turn about any axis normal to a)
        float t[3] = {1, 0, 0};
        if (fabsf(a[0]) > 0.9f) t[0] = 0, t[1] = 1;
        v3cross(a, t, k), v3norm(k);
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
static bool mimic_frame_of(const float up[3], const float left[3], float A[3][3]) {   // rows: up, left (made normal), fwd (LoK frame_of)
    float u[3] = {up[0], up[1], up[2]}, l[3] = {left[0], left[1], left[2]};
    if (!v3norm(u)) return false;
    float d = v3dot(l, u);
    l[0] -= d * u[0], l[1] -= d * u[1], l[2] -= d * u[2];
    if (!v3norm(l)) return false;
    memcpy(A[0], u, sizeof u), memcpy(A[1], l, sizeof l), v3cross(l, u, A[2]);
    return true;
}

// LoK rag_retarget_core (s170 split), Sora's rig only (no Drive Form blade: form = false): Link's joints in model space
// L[121] (LoK's LINK_J_* indices), his Head axes hu / hl (model space; normalised in place), bent onto pose (the base KH2
// pose, in / out). ysc = the pelvis height scale (1 = Sora); head_on = the Head frame step. err / turn = out (log).
static void mimic_retarget_core(MimicRig *rg, const float (*L)[3], float hu[3], float hl[3], float *pose, float ysc,
                                bool head_on, float *err_o, float *turn_o) {
    mimic_mask_init(rg);
    float err = 0, turn = 0;
    for (int i = 0; i < rg->nmap; i++) {
        const SoraRagBone *m = &rg->map[i];
        float p[3], R[3][3];
        memcpy(p, mpos(pose, m->sora), sizeof p);
        int lto = m->link_to;
        if (m->role == SORA_RAG_PELVIS) {   // (Skl_Root and Spine_1 can sit on one point: then Spine_2)
            float d[3] = {L[lto][0] - L[m->link][0], L[lto][1] - L[m->link][1], L[lto][2] - L[m->link][2]};
            if (v3dot(d, d) < 9) lto = LINK_J_SPINE_2;
        }
        float su[3], lu[3];
        for (int j = 0; j < 3; j++) su[j] = mpos(pose, m->sora_to)[j] - p[j], lu[j] = L[lto][j] - L[m->link][j];
        if (m->role == SORA_RAG_PELVIS || m->role == SORA_RAG_CHEST) {
            float sl[3], ll[3], A[3][3], B[3][3];
            for (int j = 0; j < 3; j++)
                sl[j] = mpos(pose, m->sora_l)[j] - mpos(pose, m->sora_r)[j], ll[j] = L[m->link_l][j] - L[m->link_r][j];
            if (!mimic_frame_of(su, sl, A) || !mimic_frame_of(lu, ll, B)) continue;
            for (int a = 0; a < 3; a++)   // R = A^T B
                for (int b = 0; b < 3; b++) R[a][b] = A[0][a] * B[0][b] + A[1][a] * B[1][b] + A[2][a] * B[2][b];
            mimic_rot_subtree(pose, rg->mask[i], R, p, rg->nbones);
            if (m->role == SORA_RAG_PELVIS) {   // and Sora's root onto Link's Skl_Root (height * ysc)
                float t[3] = {L[m->link][0] - p[0], L[m->link][1] * ysc - p[1], L[m->link][2] - p[2]};
                for (int k = 0; k < rg->nbones; k++)
                    for (int j = 0; j < 3; j++) pose[k * 12 + 9 + j] += t[j];
            }
            continue;
        }
        if (m->role == SORA_RAG_HEAD) {   // Link's Head frame onto Sora's 140 (up = row x, left = row z in both)
            if (!head_on) continue;
            float A[3][3], B[3][3];
            const float *sh = pose + rg->head_mesh * 12;
            if (!mimic_frame_of(sh, sh + 6, A) || !mimic_frame_of(hu, hl, B)) continue;
            for (int a = 0; a < 3; a++)
                for (int b = 0; b < 3; b++) R[a][b] = A[0][a] * B[0][b] + A[1][a] * B[1][b] + A[2][a] * B[2][b];
            mimic_rot_subtree(pose, rg->mask[i], R, p, rg->nbones);
            turn = acosf(fmaxf(-1, fminf(1, (R[0][0] + R[1][1] + R[2][2] - 1) / 2)));
            v3norm(hu);
            continue;
        }
        if (!v3norm(su) || !v3norm(lu)) continue;
        mimic_aim_rot(su, lu, R);
        mimic_rot_subtree(pose, rg->mask[i], R, p, rg->nbones);
        float now[3];
        for (int j = 0; j < 3; j++) now[j] = mpos(pose, m->sora_to)[j] - mpos(pose, m->sora)[j];
        if (v3norm(now)) { float e = acosf(fminf(1, v3dot(now, lu))); if (e > err) err = e; }
    }
    if (err_o) *err_o = err;
    if (turn_o) *turn_o = turn;
}

// LoK keyblade_hide_rig: no Keyblade in Link's own states (its bones shrink to a point at the right palm)
static void mimic_keyblade_hide(float *bones, const MimicRig *rg) {
    const float *palm = bones + rg->kb_parent * 12 + 9;
    for (int b = rg->nbody; b < rg->nbones; b++) {
        float *m = bones + b * 12;
        memset(m, 0, 9 * sizeof(float));
        m[9] = palm[0], m[10] = palm[1], m[11] = palm[2];
    }
}

// (s320 drive2; LoK sora.c s69 / s70, RAG_KB2_PARENT, rag_follow_bone, keyblade2_hide) a Drive Form body's bones past
// Sora's 240 (Valor 252: its left blade 240..251 on the left hand, bone 86) ride rigidly on that bone: after the retarget
// moved it from old[] to its new rows, bones lo..hi-1 get the same move (rows = x, y, z axes + position, v' = v R)
#define MIMIC_KB2_PARENT 86
static void mimic_follow_bone(float *pose, const float old[12], int parent, int lo, int hi) {
    const float *a = old, *n = pose + parent * 12;
    float det = a[0] * (a[4] * a[8] - a[5] * a[7]) - a[1] * (a[3] * a[8] - a[5] * a[6]) + a[2] * (a[3] * a[7] - a[4] * a[6]);
    if (fabsf(det) < 1e-12f) return;
    float inv[9] = {(a[4] * a[8] - a[5] * a[7]) / det, (a[2] * a[7] - a[1] * a[8]) / det, (a[1] * a[5] - a[2] * a[4]) / det,
                    (a[5] * a[6] - a[3] * a[8]) / det, (a[0] * a[8] - a[2] * a[6]) / det, (a[2] * a[3] - a[0] * a[5]) / det,
                    (a[3] * a[7] - a[4] * a[6]) / det, (a[1] * a[6] - a[0] * a[7]) / det, (a[0] * a[4] - a[1] * a[3]) / det};
    float D[9];   // old^-1 * new (3x3)
    for (int r = 0; r < 3; r++)
        for (int c = 0; c < 3; c++) D[r * 3 + c] = inv[r * 3] * n[c] + inv[r * 3 + 1] * n[3 + c] + inv[r * 3 + 2] * n[6 + c];
    for (int k = lo; k < hi; k++)
        for (int r = 0; r < 4; r++) {
            float *v = pose + k * 12 + r * 3, q[3] = {v[0], v[1], v[2]};
            if (r == 3) q[0] -= a[9], q[1] -= a[10], q[2] -= a[11];
            for (int j = 0; j < 3; j++) v[j] = q[0] * D[j] + q[1] * D[3 + j] + q[2] * D[6 + j] + (r == 3 ? n[9 + j] : 0);
        }
}
// LoK keyblade2_hide: a form's second blade (bones lo..hi-1) shrinks to a point at bone 86's palm (the puppet in Valor)
static void mimic_keyblade2_hide(float *bones, int lo, int hi) {
    const float *palm = bones + MIMIC_KB2_PARENT * 12 + 9;
    for (int b = lo; b < hi; b++) {
        float *m = bones + b * 12;
        memset(m, 0, 9 * sizeof(float));
        m[9] = palm[0], m[10] = palm[1], m[11] = palm[2];
    }
}

// LoK link_bones_sane: every translation finite and within MIMIC_SANE_M of the feet, not all on one point; *maxd = the
// farthest bone from the feet (m), INFINITY for a non-finite one
static bool mimic_bones_sane(const float *lb, int n, const float feet[3], float *maxd) {
    float top = 0;
    for (int b = 0; b < n; b++) {
        const float *t = lb + b * 16 + 12;
        if (!isfinite(t[0]) || !isfinite(t[1]) || !isfinite(t[2])) { *maxd = INFINITY; return false; }
        float dx = t[0] - feet[0], dy = t[1] - feet[1], dz = t[2] - feet[2], dd = sqrtf(dx * dx + dy * dy + dz * dz);
        if (dd > top) top = dd;
    }
    *maxd = top;
    return top < MIMIC_SANE_M && top > 0.3f;
}

// LoK rag_retarget's first half: Link's joints (world, the 16-float bones of sora_totk_link_bones; idx[j] = TotK's bone
// of LoK joint j, -1 = not used) into Sora's model space the way sora_draw_world places it back (feet, RotY(face), KH cm
// = metres / scale), plus ofs (model space, cm); his Head axes (row 0 = x = up, row 2 = z = left) into hu / hl
static void mimic_link_model(const float *lb, const int *idx, const float feet[3], float face, float scale, const float ofs[3],
                             float (*L)[3], int head, float hu[3], float hl[3]) {
    float s = sinf(face), c = cosf(face);
    for (int j = 0; j < MIMIC_J_N; j++) {
        if (idx[j] < 0) { L[j][0] = L[j][1] = L[j][2] = 0; continue; }
        const float *t = lb + idx[j] * 16 + 12;
        float dx = (t[0] - feet[0]) / scale, dy = (t[1] - feet[1]) / scale, dz = (t[2] - feet[2]) / scale;
        L[j][0] = c * dx - s * dz + ofs[0], L[j][1] = dy + ofs[1], L[j][2] = s * dx + c * dz + ofs[2];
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

// the blend of two poses (LoK rag_draw's get-up blend): rows lerped at w, then made orthogonal again with their lengths
// lerped (s52: not the lerped rows' own lengths); out may be b
static void mimic_blend(const float *a, const float *b, float w, int nb, float *out) {
    for (int k = 0; k < nb; k++) {
        const float *pa = a + k * 12, *pb = b + k * 12;
        float *d = out + k * 12, len[3];
        for (int r = 0; r < 3; r++) {
            float la = sqrtf(v3dot(pa + 3 * r, pa + 3 * r)), lbb = sqrtf(v3dot(pb + 3 * r, pb + 3 * r));
            len[r] = la + (lbb - la) * w;
        }
        for (int j = 0; j < 12; j++) d[j] = pa[j] + (pb[j] - pa[j]) * w;
        ortho_rows(d, len);
    }
}
static void mimic_retarget_tail_s321(float *g_mpose, float (*L)[3], float hu[3], float hl[3], int nb, bool form, MiS *mi) {
    float hand0[12];
    memcpy(hand0, g_mpose + MIMIC_KB2_PARENT * 12, sizeof hand0);
    mimic_retarget_core(&g_mrig, (const float (*)[3])L, hu, hl, g_mpose, 1.0f, MI.head_on, &MI.err, &MI.turn);
    if (form) mimic_follow_bone(g_mpose, hand0, MIMIC_KB2_PARENT, SORA_RAG_BONES, nb);   // (LoK rag_retarget_core form)
    mimic_keyblade_hide(g_mpose, &g_mrig);
    if (form) mimic_keyblade2_hide(g_mpose, SORA_RAG_BONES, nb);   // (LoK keyblade2_hide)
}
