// Host test of tools/sora/driver/sora_totk_movek.h (LoK's KH2 movement math: the stick, TurnSpeed, the jump arc,
// the air control, the landing / ceiling / walk-off tests, the m/s out), no game. Build + run: sh tools/sora/driver/move_test.sh
// Numbers: KH2's base Sora (bake2 body_sora.json: WALK 2, RUN 8, JUMP_H 185, TURN 0.261799, G 0.40816, STICK_DZ 60,
// RUN_STICK 0.8, AIR_KEEP 0.9, AIR_BRAKE 0.95, PHYS_STEP 2, HOP_MIN 6, APEX_EARLY 5).
#include <stdio.h>
#include "sora_totk_movek.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { g_n++; if (!(c)) { g_fail++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)
#define NEAR(a, b, e) (fabsf((a) - (b)) <= (e))

int main(void) {
    const float G = 0.40816f, DZ = 60, RS = 0.8f, WALK = 2, RUN = 8, TURN = 0.261799f;
    float dir[2], sp, m;
    // ---- the stick: dead zone, two speeds, camera relative (camera forward +z)
    m = mvk_stick(0, 0, DZ, RS, WALK, RUN, 0, 1, dir, &sp);
    CHECK(m == 0 && sp == 0, "rest: no move");
    m = mvk_stick(0, 15000, DZ, RS, WALK, RUN, 0, 1, dir, &sp);   // r = 58.4 < 60
    CHECK(m == 0 && sp == 0, "inside the round dead zone (%.3f)", m);
    m = mvk_stick(0, 18000, DZ, RS, WALK, RUN, 0, 1, dir, &sp);   // r = 70.0
    CHECK(sp == WALK && NEAR(m, (70.04f - 60) / 67.5f, 1e-3f), "a small push walks (%.3f %.1f)", m, sp);
    m = mvk_stick(0, 32767, DZ, RS, WALK, RUN, 0, 1, dir, &sp);
    CHECK(sp == RUN && NEAR(m, 1, 1e-4f) && NEAR(dir[0], 0, 1e-4f) && NEAR(dir[1], 1, 1e-4f), "full up: run along the camera");
    m = mvk_stick(23170, 23170, DZ, RS, WALK, RUN, 0, 1, dir, &sp);   // (a round stick's diagonal: LoK s65 runs)
    CHECK(sp == RUN, "the diagonal of a round stick runs (%.3f)", m);
    mvk_stick(32767, 0, DZ, RS, WALK, RUN, 0, 1, dir, &sp);
    CHECK(NEAR(dir[0], -1, 1e-4f) && NEAR(dir[1], 0, 1e-4f), "right = (-fz, fx) of the camera (%.3f %.3f)", dir[0], dir[1]);
    mvk_stick(0, 32767, DZ, RS, WALK, RUN, 1, 0, dir, &sp);
    CHECK(NEAR(dir[0], 1, 1e-4f) && NEAR(dir[1], 0, 1e-4f), "camera along +x: up = +x");
    // ---- the turn: TurnSpeed per KH frame, never past the stick
    float f = mvk_turn(0, 1, 0, TURN, 1);   // want +90 deg
    CHECK(NEAR(f, TURN, 1e-5f), "one frame = TurnSpeed (%.4f)", f);
    f = 0;
    int frames = 0;
    while (!NEAR(f, MVK_PI / 2, 1e-4f) && frames < 20) f = mvk_turn(f, 1, 0, TURN, 1), frames++;
    CHECK(frames == 6, "90 deg in 6 KH frames at 15 deg a frame (%d)", frames);
    f = mvk_turn(0.1f, 0, 1, TURN, 2);
    CHECK(NEAR(f, 0, 1e-5f), "a small turn lands on the stick, no overshoot (%.4f)", f);
    f = mvk_turn(3.0f, 0, -1, TURN, 2);
    CHECK(NEAR(fabsf(f), MVK_PI, 1e-4f), "turns the short way across +-pi (%.4f)", f);
    // ---- the jump arc: apex frame, height, the fall after it
    float apex = mvk_apex(185, G);
    CHECK(NEAR(apex, 30.1f, 0.05f), "apex of 185 cm = 30.1 KH frames (%.2f)", apex);
    CHECK(NEAR(mvk_arc_at(100, 185, apex, G, 0), 100, 1e-3f), "starts at the base");
    CHECK(NEAR(mvk_arc_at(100, 185, apex, G, apex), 285, 1e-3f), "the apex = base + JumpHeight");
    CHECK(NEAR(mvk_arc_at(100, 185, apex, G, apex + 10), 285 - G * 50, 1e-3f), "falls G t^2 / 2 after the apex");
    CHECK(mvk_arc_at(0, 185, apex, G, 8) > 100, "KH2's fast rise: past 100 cm at 8 frames (%.1f)", mvk_arc_at(0, 185, apex, G, 8));
    float hop = G * 0.5f * 5.0f * 5.0f;
    CHECK(NEAR(mvk_apex(hop, G), 5, 1e-3f), "the short hop's arc tops 5 frames later");
    // ---- the short hop window: after HOP_MIN, before apex - APEX_EARLY
    CHECK(!mvk_short_hop(true, 5, apex, 6, 5), "too early (frame 5)");
    CHECK(mvk_short_hop(true, 7, apex, 6, 5), "in the window (frame 7)");
    CHECK(!mvk_short_hop(true, 26, apex, 6, 5), "too late (Fall already)");
    CHECK(!mvk_short_hop(false, 10, apex, 6, 5), "still held");
    // ---- the air control: keep 0.9 / brake 0.95 per 2 KH frames
    float v[2] = {8, 0}, d2[2] = {0, 1};
    mvk_air(v, d2, 0, 0.9f, 0.95f, 1);
    CHECK(NEAR(v[0], 7.6f, 1e-4f) && v[1] == 0, "no stick: brake 0.95 a step (%.3f)", v[0]);
    v[0] = 8, v[1] = 0;
    mvk_air(v, d2, 8, 0.9f, 0.95f, 1);
    CHECK(NEAR(v[0], 7.2f, 1e-4f) && NEAR(v[1], 0.8f, 1e-4f), "stick: 10 %% toward it a step (%.3f %.3f)", v[0], v[1]);
    // ---- the ground: instant (base), momentum (Wisdom 0.85 / 0.97)
    v[0] = v[1] = 0;
    mvk_ground(v, d2, 8, 0, 0, 2);
    CHECK(v[0] == 0 && v[1] == 8, "base Sora: full speed at once");
    v[0] = v[1] = 0;
    mvk_ground(v, d2, 12, 0.85f, 0.97f, 1);
    CHECK(NEAR(v[1], 12 * 0.15f, 1e-4f), "Wisdom: 15 %% of the speed in the first frame (%.3f)", v[1]);
    mvk_ground(v, d2, 0, 0.85f, 0.97f, 1);
    CHECK(NEAR(v[1], 12 * 0.15f * 0.97f, 1e-4f), "Wisdom: brakes 3 %% a frame (%.3f)", v[1]);
    // ---- the step's results: landing, ceiling, walk-off
    CHECK(mvk_landed(-10, -2), "a fall that moved 2 of 10 cm: landed");
    CHECK(!mvk_landed(-10, -8), "moved 8 of 10: still falling");
    CHECK(!mvk_landed(-0.3f, 0), "a tiny request near the apex tells nothing");
    CHECK(mvk_ceiling(10, 4, 0.49f) && !mvk_ceiling(10, 6, 0.49f), "ceiling under 49 %% of the rise");
    CHECK(!mvk_ceiling(-10, 0, 0.49f), "no ceiling while falling");
    CHECK(!mvk_dropping(100, 90, 16), "a slope: 10 cm down over a 16 cm move");
    CHECK(mvk_dropping(100, 70, 16), "an edge: 30 cm down over a 16 cm move");
    CHECK(mvk_dropping(100, 96, 0), "standing: more than 3 cm down");
    // ---- out: cm per KH frame -> m/s
    CHECK(NEAR(mvk_ms(16, 2), 4.8f, 1e-4f), "RunSpeed 8 cm/f = 4.8 m/s");
    CHECK(NEAR(mvk_ms(4, 2), 1.2f, 1e-4f), "WalkSpeed 2 cm/f = 1.2 m/s");
    CHECK(mvk_ms(5, 0) == 0, "no time: no velocity");
    // ---- (s320 move2) a special's root move (LoK mot_root + step 5): frames + 1 rows of x y z yaw, entity frame
    {
        static const float R[] = {0, 0, 0, 0, 0, 0, 10, 0, 2, 0, 30, 0, 2, 0, 30, 0};
        float a[3], b[3], mv[2];
        mvk_root_at(R, 3, 0.5f, a);
        CHECK(NEAR(a[2], 5, 1e-5f) && a[0] == 0, "half a frame in: half its forward (%.2f)", a[2]);
        mvk_root_at(R, 3, 1.5f, a);
        CHECK(NEAR(a[0], 1, 1e-5f) && NEAR(a[2], 20, 1e-5f), "between frames 1 and 2 (%.2f %.2f)", a[0], a[2]);
        mvk_root_at(R, 3, 9, b), mvk_root_at(R, 3, -1, a);
        CHECK(NEAR(b[2], 30, 1e-5f) && a[2] == 0, "clamped to the motion (%.2f, %.2f)", b[2], a[2]);
        mvk_root_at(NULL, 3, 1, a);
        CHECK(a[0] == 0 && a[1] == 0 && a[2] == 0, "no root: no move");
        float f10[3] = {0, 0, 10}, l5[3] = {5, 0, 0};
        mv[0] = mv[1] = 0, mvk_root_world(f10, 0, mv);
        CHECK(NEAR(mv[0], 0, 1e-5f) && NEAR(mv[1], 10, 1e-5f), "forward at face 0 = +z");
        mv[0] = mv[1] = 0, mvk_root_world(f10, MVK_PI / 2, mv);
        CHECK(NEAR(mv[0], 10, 1e-4f) && NEAR(mv[1], 0, 1e-4f), "forward at face 90 = +x");
        mv[0] = 1, mv[1] = 1, mvk_root_world(l5, MVK_PI / 2, mv);
        CHECK(NEAR(mv[0], 1, 1e-4f) && NEAR(mv[1], -4, 1e-4f), "left at face 90 = -z, added to the move (%.2f %.2f)", mv[0], mv[1]);
        // KH2's Dodge Roll (slot 838): 438 cm forward in 25 KH frames
        CHECK(NEAR(mvk_ms(438, 25), 10.512f, 1e-3f), "the roll's root speed 10.5 m/s");
    }
    printf("move_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail != 0;
}
