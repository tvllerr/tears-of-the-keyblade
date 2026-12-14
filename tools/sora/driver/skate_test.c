// Host test of tools/sora/driver/sora_totk_skate_core.h (s337 tskate: Legend of Kairi's skateboard rules in Tears), no game.
// Build + run: sh tools/sora/driver/skate_test.sh
#include <stdio.h>
#include "sora_totk_skate_core.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { g_n++; if (!(c)) { g_fail++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)
static bool near(float a, float b, float e) { return fabsf(a - b) <= e; }
static const SkcNum N = {SKC_MAX, SKC_ACC, SKC_BRAKE, SKC_FRIC, SKC_TURN, 8.0f};   // (run 8 = KH2 Sora's RunSpeed, prty)

int main(void) {
    // ---- the spot rule against LoK's own table (runtime/sora_skate.h SKB_HOME, S118_HELPER_SKATE.md)
    {
        float out[4], ja[4] = {-446.7f, 179.0f, 1990.2f, -1.5708f}, keh[4] = {-1436.3f, 336.6f, 1991.0f, 1.8599f};
        skc_spot(ja, out);
        CHECK(near(out[0], -454.7f, 0.05f) && near(out[1], 180.0f, 0.01f) && near(out[2], 1987.2f, 0.05f), "Ja Baij spot %.2f %.2f %.2f (LoK -454.7 180.0 1987.2)", out[0], out[1], out[2]);
        CHECK(near(skc_wrap(out[3] - 0.0f), 0.0f, 0.001f), "Ja Baij yaw %.4f (LoK 0.0000)", out[3]);
        skc_spot(keh, out);
        CHECK(near(out[0], -1427.8f, 0.05f) && near(out[1], 337.6f, 0.01f) && near(out[2], 1991.6f, 0.05f), "Keh Namut spot %.2f %.2f %.2f (LoK -1427.8 337.6 1991.6)", out[0], out[1], out[2]);
        CHECK(near(out[3], 3.4307f, 0.001f), "Keh Namut yaw %.4f (LoK 3.4307)", out[3]);
        float owa[4] = {0, 0, 0, 3.1416f};
        skc_spot(owa, out);
        CHECK(near(out[3], 4.7124f, 0.001f), "yaw stays in LoK's 0 .. 2 pi: %.4f (LoK Owa Daim 4.7124)", out[3]);
    }
    // ---- riding: push from rest, top speed, coast, brake, turn, stall
    {
        SkcRide r = {0};
        float fwd[2] = {0, 1};
        skc_ride(&r, &N, fwd, 8.0f, 1.0f, false, 0);
        CHECK(near(r.speed, SKC_ACC, 1e-4f), "one KH frame of a full push from rest: speed %.3f = acc %.2f", r.speed, SKC_ACC);
        CHECK(near(r.v[0], 0, 1e-4f) && near(r.v[1], r.speed, 1e-4f), "velocity along heading 0 (+z)");
        float dist = 0;   // (the actual = the board's own speed: nothing stops it)
        int f;
        for (f = 0; f < 600 && dist < 1000.0f; f++) skc_ride(&r, &N, fwd, 8.0f, 1.0f, false, r.speed), dist += r.speed;
        CHECK(f > 60 && f < 140, "10 m (1000 cm) from rest with a full push in %d KH frames (%.2f s)", f, f / 60.0f);
        for (f = 0; f < 600; f++) skc_ride(&r, &N, fwd, 8.0f, 1.0f, false, r.speed);
        CHECK(near(r.speed, SKC_MAX, SKC_ACC + 0.01f), "a full push tops out at max %.1f: %.2f", SKC_MAX, r.speed);
        SkcRide h = r;
        for (f = 0; f < 600; f++) skc_ride(&h, &N, fwd, 4.0f, 1.0f, false, h.speed);
        CHECK(near(h.speed, 0.55f * SKC_MAX, 0.3f), "a half push (walk) settles at 55 %%: %.2f", h.speed);
        float sp0 = r.speed;
        skc_ride(&r, &N, fwd, 0, 1.0f, false, r.speed);
        CHECK(near(r.speed, sp0 * (1 - SKC_FRIC), 1e-3f), "no stick = coast (1 - fric): %.3f", r.speed);
        float back[2] = {0, -1};
        sp0 = r.speed;
        skc_ride(&r, &N, back, 8.0f, 1.0f, false, r.speed);
        CHECK(near(r.speed, sp0 - SKC_BRAKE, 1e-3f), "stick against the travel = brake: %.3f -> %.3f", sp0, r.speed);
        CHECK(near(fabsf(r.heading), N.turn * (1 - 0.5f * sp0 / SKC_MAX), 1e-4f), "turning at speed %.1f: the turn rate x (1 - speed / 2 max) (%.4f)", sp0, r.heading);
        SkcRide a = r;
        float sa = a.speed;
        skc_ride(&a, &N, fwd, 8.0f, 1.0f, true, a.speed);
        CHECK(near(a.speed, sa, 1e-5f), "in the air no push / brake / coast: %.3f", a.speed);
        SkcRide s = r;
        s.speed = 10, s.v[1] = 10;
        for (int k = 0; k < 3; k++) skc_ride(&s, &N, fwd, 8.0f, 1.0f, false, 1.0f);
        CHECK(s.stall == 3 && s.speed < 6.0f, "a wall (body moved under half the board's speed 3 times) halves the speed: stall %d speed %.2f", s.stall, s.speed);
        SkcRide z = {0};
        float left[2] = {-1, 0};
        skc_ride(&z, &N, left, 8.0f, 1.0f, false, 0);
        CHECK(near(z.heading, -SKC_TURN * 3, 1e-4f), "a standstill turns 3x: %.4f", z.heading);
        CHECK(near(z.turn, z.heading, 1e-5f), "turn = this frame's heading change");
    }
    // ---- the rider's motion
    {
        SkcAnim a;
        memset(&a, 0, sizeof a);
        skc_start(&a);
        CHECK(skc_pick(&a, false, 0, 0, 1, false) == -1 && a.rs == SM_IDLE, "standing: idle 151");
        skc_pick(&a, false, 3.0f, 0, 1, false);
        CHECK(a.rs == SM_PUSH, "moving off a standstill: the push-off 152 (%d)", a.rs);
        for (int k = 0; k < 60; k++) skc_pick(&a, false, 3.0f, 0, 1, false);
        CHECK(a.rs == SM_CRUISE, "push done -> cruise 153 (%d)", a.rs);
        for (int k = 0; k < 40; k++) skc_pick(&a, false, 10.0f, 0.05f, 1, false);   // (3 rad/s)
        CHECK(a.rs == SM_LEAN_A, "a real right turn: lean 160 (%d)", a.rs);
        for (int k = 0; k < 80; k++) skc_pick(&a, false, 10.0f, 0, 1, false);
        CHECK(a.rs == SM_CRUISE, "straight again: cruise (%d)", a.rs);
        CHECK(skc_pick(&a, true, 10.0f, 0, 1, false) == SKS_OLLIE && a.rs == SM_OLLIE, "take-off: the ollie 154 + its sound");
        a.trick_req = true;
        CHECK(skc_pick(&a, true, 10.0f, 0, 1, false) == -1 && !skc_is_trick(a.rs), "a trick press at the ollie's start is dropped (LoK: after clock 18)");
        for (int k = 0; k < 20; k++) skc_pick(&a, true, 10.0f, 0, 1, false);
        a.trick_req = true;
        int s = skc_pick(&a, true, 10.0f, 0, 1, false);
        CHECK(s == SKS_TRICK0 && a.rs == SKT_TRICKS[0], "Square in the air: trick 164 + sound 6 (%d, %d)", s, a.rs);
        for (int k = 0; k < 80; k++) skc_pick(&a, true, 10.0f, 0, 1, false);
        CHECK(a.rs == SM_AIR, "the trick done: the air loop 155 (%d)", a.rs);
        CHECK(skc_pick(&a, false, 10.0f, 0, 1, false) == SKS_LAND && a.rs == SM_LAND, "touch-down: the landing 156 + its sound");
        a.trick_req = true;
        for (int k = 0; k < 20; k++) skc_pick(&a, true, 10.0f, 0, 1, false);
        a.trick_req = true;
        skc_pick(&a, true, 10.0f, 0, 1, false);
        CHECK(a.rs == SKT_TRICKS[1], "the next trick in turn: 165 (%d)", a.rs);
        // the clock: a loop wraps to its loop frame, a one-shot holds its end
        SkcAnim c = {.rs = SM_OLLIE};
        for (int k = 0; k < 40; k++) skc_clock(&c, 1);
        CHECK(c.rdone && c.rc >= 18 && c.rc < 32, "the ollie (32 frames, loop 18) wraps into 18..32: %.1f", c.rc);
        SkcAnim l = {.rs = SM_LAND};
        for (int k = 0; k < 60; k++) skc_clock(&l, 1);
        CHECK(l.rdone && near(l.rc, 48, 1e-3f), "the landing (48, no loop) holds its end: %.1f", l.rc);
    }
    // ---- the nearest board (hysteresis)
    {
        float b0[3] = {0, 0, 0}, b1[3] = {100, 0, 0}, d;
        const float *pos[2] = {b0, b1};
        float p[3] = {52, 0, 0};
        CHECK(skc_nearest(pos, 2, 0, p, SKB_HYST, &d) == 0 && near(d, 52, 1e-3f), "past the midpoint but within the hysteresis: the active board stays");
        float q[3] = {55, 0, 0};
        CHECK(skc_nearest(pos, 2, 0, q, SKB_HYST, &d) == 1 && near(d, 45, 1e-3f), "8 m nearer: the other board");
    }
    // ---- the sidecar text
    {
        float bd[4][4] = {{275.5f, 1565.0f, 911.0f, 1.3f}, {1, 2, 3, 4}, {-5, 6, -7, 0.5f}, {8, 9, 10, 6.2f}}, rd[4][4];
        char b[400];
        int n = skc_fmt(b, sizeof b, (const float (*)[4])bd, 4);
        CHECK(n > 0 && b[0] == 'B' && b[1] == '4' && b[n - 1] == '\n', "B4 text: %s", b);
        CHECK(skc_parse(b, rd, 4) == 4 && near(rd[0][0], 275.5f, 1e-3f) && near(rd[3][3], 6.2f, 1e-3f) && near(rd[2][2], -7, 1e-3f), "round trip");
        CHECK(skc_parse("B4 1 2 3 4 5 6 nan 8", rd, 4) == 1, "a NaN ends the list (LoK review: no NaN / inf from a sidecar)");
        CHECK(skc_parse("B2 1 2 3", rd, 4) == 0, "a short board = none of it");
        CHECK(skc_parse("1 2 3 4", rd, 4) == 0 && skc_parse(NULL, rd, 4) == 0 && skc_parse("B", rd, 4) == 0, "not a B text = none");
        CHECK(skc_parse("B9 1 2 3 4 5 6 7 8", rd, 1) == 1, "no more than room");
        float big[1][4] = {{1e38f, 1e38f, 1e38f, 1e38f}};
        char s[40];
        CHECK(skc_fmt(s, sizeof s, (const float (*)[4])big, 1) == -1, "a huge number does not run past the buffer");
    }
    printf("skate_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
