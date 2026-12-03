// Host test of tools/sora/driver/sora_totk_aircombo.h (s322 aircombo: LoK attack_start_t's jump start, sw-a41
// runtime/sora.c:3065-3112) and of the air combo's height curve through sora_totk_movek.h's arc, against KH2's own
// numbers (recon/S32_HELPER_K_AIRCOMBAT.md 1.3 / 1.4: h 21 / 17 cm, apex 10.1 / 9.1 KH frames, the per-frame table, the
// three-swing combo from a standing jump peaking 206 / 194 / 191 cm). No game. Build + run: sh tools/sora/driver/aircombo_test.sh
// Numbers: sora_params.h (sorabake: 00battle ptya set 1, KH_G 0.40816 re:0x5CE184, KH_JUMP_H 185, KH_FALL_MAX 16).
#include <stdio.h>
#include <stdint.h>
#include "sora_params.h"
#pragma clang diagnostic ignored "-Wunused-function"   // (the shared headers: only the arc + the jump start are tested here)
#include "sora_totk_movek.h"
#define KH_SORA_PART_H 70.0f
#define KH_SORA_PART_R 55.0f
#define ACB_HOST_TEST
#include "sora_totk_aircombo.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { g_n++; if (!(c)) { g_fail++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)
#define NEAR(a, b, e) (fabsf((a) - (b)) <= (e))

static const KhPtya *by_id(int id, uint32_t flag_has) {
    for (size_t i = 0; i < sizeof kh_ptya / sizeof *kh_ptya; i++)
        if (kh_ptya[i].id == id && (kh_ptya[i].flag & flag_has) == flag_has) return &kh_ptya[i];
    return NULL;
}

// the servo's arc as sora_totk_move.h runs it: per update kh KH frames, dz = arc_at(air) - z capped at FallMax x kh
typedef struct { float base, jh, apex, air, z; } Arc;
static void arc_start(Arc *a, float z, float h) { a->base = z, a->jh = h, a->apex = mvk_apex(h, KH_G), a->air = 0, a->z = z; }
static void arc_step(Arc *a, float kh) {
    a->air += kh;
    float dz = mvk_arc_at(a->base, a->jh, a->apex, KH_G, a->air) - a->z;
    if (dz < -kh * KH_FALL_MAX) dz = -kh * KH_FALL_MAX;
    a->z += dz;
}

int main(void) {
    const KhPtya *a330 = by_id(9, PTYA_AIR), *a331 = by_id(10, PTYA_AIR), *a332 = by_id(8, PTYA_AIR), *up = by_id(0, 0);
    CHECK(a330 && a330->motion == 181 && a331 && a331->motion == 182 && a332 && a332->motion == 183 && up && up->motion == 182,
          "the ptya rows (ids 9 / 10 / 8 air, 0 ground -> air)");
    if (!a330 || !a331 || !a332 || !up) { printf("aircombo_test: %d of %d FAILED\n", g_fail, g_n); return 1; }
    float bd0[3] = {0, 0, 0};
    // ---- 1. no target: h = Jump, the facing x SpeedMax (S32 K 1.3)
    AcbJump j = acb_jump(a330, false, bd0, 0, false, true, 0, KH_JUMP_H, KH_G, 100, false, 0);
    CHECK(j.h == 21 && j.speed == 8 && NEAR(j.dir[0], 0, 1e-5f) && NEAR(j.dir[1], 1, 1e-5f) && NEAR(j.apex, 10.14f, 0.02f),
          "A330 no target: h 21 speed 8 apex 10.1 (%.1f %.1f %.2f)", j.h, j.speed, j.apex);
    j = acb_jump(a331, false, bd0, 0, false, true, 0, KH_JUMP_H, KH_G, 100, false, 0);
    CHECK(j.h == 17 && NEAR(j.apex, 9.13f, 0.02f), "A331 no target: h 17 apex 9.1 (%.1f %.2f)", j.h, j.apex);
    j = acb_jump(a332, false, bd0, 0, false, true, 1.5707963f, KH_JUMP_H, KH_G, 100, false, 0);
    CHECK(j.h == 21 && j.speed == 18 && NEAR(j.dir[0], 1, 1e-5f), "A332 finisher: h 21, SpeedMax 18 along the facing (%.1f %.1f)", j.h, j.speed);
    // ---- 2. the per-frame heights of one swing (S32 K 1.4 table, h 21 from its start; 60 fps updates)
    static const struct { int f; float cm; } T[] = {{2, 9.7f}, {4, 16.6f}, {6, 20.0f}, {8, 20.9f}, {10, 21}, {12, 20.3f}, {14, 18.0f},
                                                   {16, 14.0f}, {18, 8.4f}, {20, 1.2f}, {22, -7.7f}, {24, -18}, {30, -59}, {40, -161}};
    Arc a;
    arc_start(&a, 0, 21);
    int k = 0;
    for (int f = 1; f <= 40; f++) {
        arc_step(&a, 1);
        if (k < (int)(sizeof T / sizeof *T) && T[k].f == f) {
            CHECK(NEAR(a.z, T[k].cm, 0.6f), "A330 frame %d: %+.1f cm (KH2 %+.1f)", f, a.z, T[k].cm);
            k++;
        }
    }
    // the same at 30 fps (kh 2: Tears' usual update) lands on the same frames
    arc_start(&a, 0, 21);
    for (int f = 2; f <= 22; f += 2) arc_step(&a, 2);
    CHECK(NEAR(a.z, -7.7f, 0.6f), "30 fps: frame 22 %+.1f cm (KH2 -7.7)", a.z);
    // ---- 3. the combo from a standing jump: press at the apex (185 cm), the next presses at the first allow_combo frame
    // (A330 f22, A331 f20): peaks 206 / 194 / 191 cm (S32 K 1.4)
    arc_start(&a, 0, KH_JUMP_H);
    float apex0 = a.apex;
    while (a.air + 1 <= apex0) arc_step(&a, 1);   // (the press at the jump's apex frame)
    float p1 = 0, p2 = 0, p3 = 0;
    arc_start(&a, a.z, 21);
    for (int f = 1; f <= 22; f++) arc_step(&a, 1), p1 = a.z > p1 ? a.z : p1;
    arc_start(&a, a.z, 17);
    for (int f = 1; f <= 20; f++) arc_step(&a, 1), p2 = a.z > p2 ? a.z : p2;
    arc_start(&a, a.z, 21);
    int land = -1;
    for (int f = 1; f <= 66; f++) {
        arc_step(&a, 1), p3 = a.z > p3 ? a.z : p3;
        if (land < 0 && a.z <= 0) land = f;
    }
    CHECK(NEAR(p1, 206, 1.5f) && NEAR(p2, 194, 1.5f) && NEAR(p3, 191, 1.5f), "combo peaks %.1f / %.1f / %.1f (KH2 206 / 194 / 191)", p1, p2, p3);
    CHECK(land >= 38 && land <= 44, "the finisher meets the floor at its frame %d (KH2 ~41: lands mid-finisher, after its hit f12..23)", land);
    // ---- 4. with a block target: h = its centre's height above Sora's part (70 cm up), clamped JumpMin..JumpMax;
    // speed = (horizontal - radii + DistAdjust 85) / apex, clamped SpeedMin..SpeedMax
    float bd[3] = {0, -150 + KH_SORA_PART_H, 200};   // centre 150 cm above his feet, 2 m ahead
    j = acb_jump(a330, true, bd, 50 + KH_SORA_PART_R, false, true, 0, KH_JUMP_H, KH_G, 100, false, 50);
    float ap = sqrtf(2 * 71 / KH_G), sp = (200 - 105 + 85) / ap;
    CHECK(j.h == 71 && NEAR(j.speed, sp > 8 ? 8 : sp, 1e-3f), "A330 at a target 150 cm up: h = JumpMax 71 (%.1f), speed %.2f", j.h, j.speed);
    bd[1] = -60 + KH_SORA_PART_H, bd[2] = 80;   // centre 60 cm up (10 below his part), close: h = JumpMin, speed may go back
    j = acb_jump(a330, true, bd, 105, false, true, 0, KH_JUMP_H, KH_G, 100, false, 50);
    CHECK(j.h == 21 && j.speed >= a330->speed_min && j.speed <= a330->speed_max, "a low close target: h = JumpMin 21 (%.1f), speed %.2f in -8..8", j.h, j.speed);
    // ---- 5. the ground -> air entry (id 0 A331, flag JUMP_HIGH): JumpMax 67 + the body's JumpHeight; air reach x (260+100)/260
    bd[0] = 0, bd[1] = -400 + KH_SORA_PART_H, bd[2] = 250;   // centre 4 m up, 2.5 m ahead
    j = acb_jump(up, true, bd, 105, false, false, 0, KH_JUMP_H, KH_G, 100, false, 50);
    CHECK(j.h == 252, "jump-up h 252 (%.1f)", j.h);
    float s_plain = j.speed;
    j = acb_jump(up, true, bd, 105, true, false, 0, KH_JUMP_H, KH_G, 100, false, 50);
    CHECK(j.speed >= s_plain && j.speed <= 8 * (260.0f + 100) / 260 + 1e-3f, "a target held in the air: SpeedMax x 360 / 260 (%.2f vs %.2f)", j.speed, s_plain);
    bd[1] = -500 + KH_SORA_PART_H;   // (5 m up: past both caps)
    j = acb_jump(up, true, bd, 105, false, false, 0, 285, KH_G, 100, false, 50);
    CHECK(j.h == 67 + 285, "a form's JumpHeight 285 (LoK F_JUMP_H): h %.1f", j.h);
    // ---- 6. Mickey: radii = target r + 20, SpeedMax x 1.5 (LoK s110 mkhit)
    bd[0] = 0, bd[1] = 0, bd[2] = 400;
    j = acb_jump(a330, true, bd, 105, false, true, 0, KH_JUMP_H, KH_G, 100, true, 50);
    CHECK(NEAR(j.speed, 12, 1e-3f), "Mickey far: SpeedMax 8 x 1.5 = 12 (%.2f)", j.speed);
    printf("aircombo_test: %d of %d checks passed%s\n", g_n - g_fail, g_n, g_fail ? " (FAILURES above)" : "");
    return g_fail != 0;
}
