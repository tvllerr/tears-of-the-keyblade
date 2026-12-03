// Host test of tools/sora/driver/sora_totk_moves.h's pure part (the Dodge Roll's stamina gate, the glide's open tap
// and KH2's glide motion pick), no game. Build + run: sh tools/sora/driver/moves_test.sh
#include <stdio.h>
#define SORA_MOVES_HOST
#include "sora_totk_moves.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { g_n++; if (!(c)) { g_fail++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

int main(void) {
    // ---- TotK's stamina out: the exhausted bit (kept until full), or green + yellow both empty
    CHECK(!moves_stam_empty(1000, 0, 0), "full wheel");
    CHECK(!moves_stam_empty(0, 50, 0), "green empty, yellow left");
    CHECK(moves_stam_empty(0, 0, 0), "both empty");
    CHECK(moves_stam_empty(400, 0, 1), "exhausted bit: still out while it refills");
    CHECK(!moves_stam_empty(400, 0, 2), "bit 1 (delta positive) is not exhausted");
    // ---- the roll's gate (LoK stam_pay + dodgeempty 1): refused only when the stamina is out
    CHECK(moves_roll_pay_ok(125, true, 125, 0, 0), "exactly the cost");
    CHECK(moves_roll_pay_ok(125, true, 10, 0, 0), "less than the cost: pays what is there (LoK)");
    CHECK(!moves_roll_pay_ok(125, true, 0, 0, 0), "empty: no roll");
    CHECK(!moves_roll_pay_ok(125, true, 600, 0, 1), "exhausted: no roll");
    CHECK(moves_roll_pay_ok(0, true, 0, 0, 1), "cost 0 = free, always");
    CHECK(moves_roll_pay_ok(125, false, 0, 0, 1), "no stamina read (older exe): free");
    // ---- the glide's open tap: X held in the air while sinking, once per hold, not when already open
    CHECK(moves_glide_open_now(true, true, true, false, false), "held, sinking");
    CHECK(!moves_glide_open_now(true, true, false, false, false), "still rising (before the apex)");
    CHECK(!moves_glide_open_now(true, false, true, false, false), "not held");
    CHECK(!moves_glide_open_now(true, true, true, true, false), "already tried in this hold");
    CHECK(!moves_glide_open_now(true, true, true, false, true), "already open");
    CHECK(!moves_glide_open_now(false, true, true, false, false), "on the ground");
    // ---- the stick in the world (camera forward +z): up = forward, right = (-fz, fx) of forward = -x here
    float dx, dz;
    moves_stick_world(0, 32767, 0, 1, &dx, &dz);
    CHECK(fabsf(dx) < 1e-4f && fabsf(dz - 1) < 1e-4f, "up = the camera's forward (%.3f %.3f)", dx, dz);
    moves_stick_world(32767, 0, 0, 1, &dx, &dz);
    CHECK(fabsf(dx + 1) < 1e-4f && fabsf(dz) < 1e-4f, "right = (-fz, fx) = -x (%.3f %.3f)", dx, dz);
    moves_stick_world(0, 32767, 3, 4, &dx, &dz);
    CHECK(fabsf(dx - 0.6f) < 1e-4f && fabsf(dz - 0.8f) < 1e-4f, "forward normalized (%.3f %.3f)", dx, dz);
    // ---- KH2's glide motion (LoK glide_draw): facing +z (face 0)
    CHECK(moves_glide_pick(4, 0, 0, 0) == MOT_GLIDE_HOVER, "from Fall, no stick: hover");
    CHECK(moves_glide_pick(MOT_GLIDE_HOVER, 0, 0, 0) == MOT_GLIDE_HOVER, "hover stays hover");
    CHECK(moves_glide_pick(205, 0, 0, 0) == 205, "glide with the stick let go stays glide (LoK: hover only from hover)");
    CHECK(moves_glide_pick(4, 0, 1, 0) == 205, "stick ahead: glide");
    CHECK(moves_glide_pick(205, 0.1f, 1, 0) == 205, "within acos 0.98 (~11 deg): glide");
    CHECK(moves_glide_pick(205, 1, 0, 0) == MOT_GLIDE_LEFT, "stick +x of facing +z: left = (fz, -fx) side");
    CHECK(moves_glide_pick(205, -1, 0, 0) == MOT_GLIDE_RIGHT, "stick -x: right");
    CHECK(moves_glide_pick(205, 0, -1, 0) == MOT_GLIDE_RIGHT || moves_glide_pick(205, 0, -1, 0) == MOT_GLIDE_LEFT, "behind: a bank");
    CHECK(moves_glide_pick(MOT_GLIDE_LEFT, 0, 1, 0) == 205, "back ahead: glide again");
    // ---- (s320 move2) the glide's default follows LoK's (ON) with TOTK_SORA_MOVE=1
    CHECK(moves_glide_default("0") == GLIDE_DEFAULT, "MOVE=0: GLIDE_DEFAULT");
    CHECK(moves_glide_default(NULL) == (GLIDE_DEFAULT || SORA_MOVE_DEFAULT) && moves_glide_default("") == (GLIDE_DEFAULT || SORA_MOVE_DEFAULT),
          "no MOVE key: follows SORA_MOVE_DEFAULT (s321: ON)");
    CHECK(moves_glide_default("1") == 1, "MOVE on: the glide on (LoK g_glide_on = 1)");
    printf("moves_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail != 0;
}
