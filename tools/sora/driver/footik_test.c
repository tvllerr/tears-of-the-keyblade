// Host test of tools/sora/driver/sora_totk_footik.h's pure part (LoK's foot IK, sw-a41 runtime/sora.c fik_apply /
// fik_leg, s323 feet gap audit F8), no game. Needs the KH2 skeleton numbers: D:/SoraBotW/data/ragmap/sora.bin
// (FOOTIK_RAGMAP=<path> elsewhere). The pose: Sora's bind positions with identity axes; the ground: a test function per
// side (left / right of the heels' middle), in model cm as fik_ground_game gives it.
// Build + run: sh tools/sora/driver/footik_test.sh
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define SORA_FOOTIK_HOST
#include "sora_totk_footik.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { g_n++; if (!(c)) { g_fail++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

typedef struct { float mid_x, g_left_side, g_right_side; bool hit; int calls; float lx; } Gr;
static bool ground(void *ctx, const float m[3], float *gy) {
    Gr *g = ctx;
    g->calls++;
    if (!g->hit) return false;
    *gy = (m[0] - g->mid_x) * g->lx >= 0 ? g->g_left_side : g->g_right_side;
    return true;
}
static float g_bind[SORA_RAG_BONES * 12];
static float dist(const float *a, const float *b) {
    float d[3] = {a[0] - b[0], a[1] - b[1], a[2] - b[2]};
    return sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
}
// n solves 16.7 ms apart on a fresh copy of the bind pose each time (as each frame's sampled pose); the last pose kept in out
static bool run(FikState *st, RagRig *rg, Gr *g, bool gate, bool running, int run_pct, int n, double *now, float *out) {
    bool ch = false;
    for (int i = 0; i < n; i++) {
        memcpy(out, g_bind, sizeof g_bind);
        *now += 16.7;
        ch = fik_solve(st, out, SORA_RAG_BONES, rg, gate, running, FIK_TAU_DEF, run_pct, *now, ground, g);
    }
    return ch;
}
static FikState fresh(void) { FikState s = {.e = {-2, -2, -2, -2, -2, -2}}; return s; }

int main(void) {
    const char *path = getenv("FOOTIK_RAGMAP"), *why = "";
    if (!path) path = "D:/SoraBotW/data/ragmap/sora.bin";
    RagRig rg = {.map = sora_ragmap, .nmap = SORA_RAGMAP_N, .parent = sora_rag_parent, .nbones = SORA_RAG_BONES,
                 .nbody = SORA_RAG_SORA_BONES, .kb_parent = SORA_RAG_KB_PARENT, .head_mesh = 140};
    rg.ok = sora_ragmap_load(path, SORA_RAG_BONES, sora_rag_parent, sora_rag_bind_pos, sora_ragmap, SORA_RAGMAP_N, &why) != 0;
    CHECK(rg.ok, "ragmap %s: %s", path, why);
    if (!rg.ok) { printf("footik_test: %d checks, %d failed (no ragmap: the rest skipped)\n", g_n, g_fail); return 1; }
    for (int k = 0; k < SORA_RAG_BONES; k++) {
        float *m = g_bind + k * 12;
        memset(m, 0, 12 * sizeof(float));
        m[0] = m[4] = m[8] = 1;
        memcpy(m + 9, sora_rag_bind_pos[k], 3 * sizeof(float));
    }
    static float pose[SORA_RAG_BONES * 12];
    const float *hl = rgc_pos(g_bind, SORA_J_HEEL_L), *hr = rgc_pos(g_bind, SORA_J_HEEL_R);
    Gr g = {.mid_x = (hl[0] + hr[0]) / 2, .lx = hl[0] > hr[0] ? 1.0f : -1.0f, .hit = true};
    CHECK(fabsf(hl[0] - hr[0]) > 5, "the heels are apart in x (%.1f / %.1f)", hl[0], hr[0]);
    double now = 1000;

    // flat ground: the plain pose, no change
    FikState st = fresh();
    CHECK(!run(&st, &rg, &g, true, false, 100, 60, &now, pose), "flat ground: no change");
    CHECK(memcmp(pose, g_bind, sizeof g_bind) == 0, "flat ground: pose untouched");
    CHECK(st.e[0] >= 0 && st.e[5] >= 0, "the rig's thigh / shin / foot entries found");

    // a 20 cm step under the left foot: the left ankle lifts ~20 cm, the body stays, the leg lengths stay
    st = fresh(), g.g_left_side = 20, g.g_right_side = 0;
    CHECK(run(&st, &rg, &g, true, false, 100, 120, &now, pose), "step: changed");
    float dyl = rgc_pos(pose, SORA_J_ANKLE_L)[1] - rgc_pos(g_bind, SORA_J_ANKLE_L)[1];
    float dyr = rgc_pos(pose, SORA_J_ANKLE_R)[1] - rgc_pos(g_bind, SORA_J_ANKLE_R)[1];
    CHECK(fabsf(dyl - 20) < 1.5f, "step: left ankle up %.2f cm (want 20)", dyl);
    CHECK(fabsf(dyr) < 0.05f, "step: right ankle stays (%.2f)", dyr);
    CHECK(fabsf(st.dy) < 0.05f, "step: no body drop (%.2f)", st.dy);
    CHECK(fabsf(dist(rgc_pos(pose, SORA_J_HIP_L), rgc_pos(pose, SORA_J_KNEE_L)) - dist(rgc_pos(g_bind, SORA_J_HIP_L), rgc_pos(g_bind, SORA_J_KNEE_L))) < 0.01f,
          "step: thigh length kept");
    CHECK(fabsf(dist(rgc_pos(pose, SORA_J_KNEE_L), rgc_pos(pose, SORA_J_ANKLE_L)) - dist(rgc_pos(g_bind, SORA_J_KNEE_L), rgc_pos(g_bind, SORA_J_ANKLE_L))) < 0.01f,
          "step: shin length kept");
    CHECK(fabsf(dist(rgc_pos(pose, SORA_J_ANKLE_L), rgc_pos(pose, SORA_J_TOE_L)) - dist(rgc_pos(g_bind, SORA_J_ANKLE_L), rgc_pos(g_bind, SORA_J_TOE_L))) < 0.01f,
          "step: foot length kept");
    CHECK(fabsf(rgc_pos(pose, SORA_J_HIP_L)[1] - rgc_pos(g_bind, SORA_J_HIP_L)[1]) < 0.01f, "step: hip stays");

    // the first frame after a gap: half way at most (smoothing from the animation, LoK tau)
    st = fresh();
    run(&st, &rg, &g, true, false, 100, 1, &now, pose);
    CHECK(st.up[0] < 1, "first frame after a gap: weight 0 -> no jump (lift %.2f)", st.up[0]);
    run(&st, &rg, &g, true, false, 100, 5, &now, pose);
    CHECK(st.up[0] > 0.3f && st.up[0] < 20, "after 5 frames: on the way (%.2f)", st.up[0]);

    // a 20 cm dip under both feet: the body drops ~20, no leg lift
    st = fresh(), g.g_left_side = g.g_right_side = -20;
    run(&st, &rg, &g, true, false, 100, 200, &now, pose);
    CHECK(fabsf(st.dy + 20) < 1, "dip: body drop %.2f (want -20)", st.dy);
    CHECK(st.up[0] < 0.3f && st.up[1] < 0.3f, "dip: no lift (%.2f %.2f)", st.up[0], st.up[1]);
    CHECK(fabsf(rgc_pos(pose, 0)[1] - (rgc_pos(g_bind, 0)[1] + st.dy)) < 0.01f, "dip: every bone moved by the drop");

    // a slope: left -10, right +10 -> body -10, right leg lifted 20
    st = fresh(), g.g_left_side = -10, g.g_right_side = 10;
    run(&st, &rg, &g, true, false, 100, 200, &now, pose);
    CHECK(fabsf(st.dy + 10) < 1 && fabsf(st.up[1] - 20) < 1.5f && st.up[0] < 0.3f, "slope: body %.2f, lift L %.2f R %.2f", st.dy, st.up[0], st.up[1]);

    // limits: 100 cm up = FIK_UP, 100 down = -FIK_DOWN
    st = fresh(), g.g_left_side = 100, g.g_right_side = 0;
    run(&st, &rg, &g, true, false, 100, 200, &now, pose);
    CHECK(fabsf(st.up[0] - FIK_UP) < 1.5f, "high step: lift capped at %.0f (%.2f)", FIK_UP, st.up[0]);
    st = fresh(), g.g_left_side = g.g_right_side = -100;
    run(&st, &rg, &g, true, false, 100, 300, &now, pose);
    CHECK(fabsf(st.dy + FIK_DOWN) < 1.5f, "deep drop: body capped at -%.0f (%.2f)", FIK_DOWN, st.dy);

    // deadband: 1 cm bumps are not followed
    st = fresh(), g.g_left_side = 1.0f, g.g_right_side = -1.0f;
    CHECK(!run(&st, &rg, &g, true, false, 100, 60, &now, pose) && st.want[0] == 0 && st.want[1] == 0, "1 cm bumps: inside the dead band");

    // no floor under the feet: as flat
    st = fresh(), g.hit = false;
    CHECK(!run(&st, &rg, &g, true, false, 100, 60, &now, pose), "no floor: no change");
    g.hit = true;

    // the gate: off = fade out over FIK_RAMP, then no rays at all
    st = fresh(), g.g_left_side = 20, g.g_right_side = 0;
    run(&st, &rg, &g, true, false, 100, 120, &now, pose);
    run(&st, &rg, &g, false, false, 100, 3, &now, pose);
    CHECK(st.w > 0 && st.w < 1, "gate off: fading (%.2f)", st.w);
    run(&st, &rg, &g, false, false, 100, 20, &now, pose);
    g.calls = 0;
    CHECK(!run(&st, &rg, &g, false, false, 100, 5, &now, pose) && g.calls == 0, "gate off after the fade: plain pose, no rays (%d)", g.calls);

    // running: footikrun 0 = no IK while running, 100 = full
    st = fresh();
    run(&st, &rg, &g, true, true, 0, 60, &now, pose);
    CHECK(st.w == 0 && st.up[0] < 0.3f, "run 0%%: weight 0");
    st = fresh();
    run(&st, &rg, &g, true, true, 100, 120, &now, pose);
    CHECK(fabsf(st.up[0] - 20) < 1.5f, "run 100%%: full (%.2f)", st.up[0]);

    // a gap of > 250 ms restarts from the animation
    now += 1000;
    run(&st, &rg, &g, true, false, 100, 1, &now, pose);
    CHECK(st.w == 0, "after a 1 s gap: restart (weight %.2f)", st.w);

    // a wrong bone count / a rig that did not load: nothing
    st = fresh();
    memcpy(pose, g_bind, sizeof g_bind);
    CHECK(!fik_solve(&st, pose, 252, &rg, true, false, 120, 100, now, ground, &g), "a Form's 252 bones: no IK");
    RagRig bad = rg;
    bad.ok = false;
    CHECK(!fik_solve(&st, pose, SORA_RAG_BONES, &bad, true, false, 120, 100, now, ground, &g), "no ragmap: no IK");

    // fik_world_xz: sora_totk.c's turn x' = c x + s z, z' = -s x + c z, then * scale
    float feet[3] = {10, 5, -3}, wx, wz, m1[3] = {100, 0, 0};
    fik_world_xz(m1, feet, 0, 0.01f, &wx, &wz);
    CHECK(fabsf(wx - 11) < 1e-5f && fabsf(wz + 3) < 1e-5f, "face 0: +x (%.4f %.4f)", wx, wz);
    fik_world_xz(m1, feet, 1.5707963f, 0.01f, &wx, &wz);
    CHECK(fabsf(wx - 10) < 1e-5f && fabsf(wz + 4) < 1e-5f, "face 90 deg: model +x -> world -z (%.4f %.4f)", wx, wz);
    CHECK(FOOTIK_DEFAULT == 0 || FOOTIK_DEFAULT == 1, "default 0 or 1");
    printf("footik_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
