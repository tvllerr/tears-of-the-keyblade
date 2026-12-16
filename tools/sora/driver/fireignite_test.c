// Host test of tools/sora/driver/sora_totk_fireignite_core.h (s337 tfire: LoK's fire-world reach rule for Sora's Fire on TotK's
// fire objects) + sora_totk_netfire_core.h's tnf_gate_ign (a friend's wave with the ignite key; key 0 = tnf_gate). No game.
// Build + run: sh tools/sora/driver/fireignite_test.sh
#include <stdio.h>
#include <string.h>
#include "sora_totk_fireignite_core.h"
#include "sora_totk_netfire_core.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { g_n++; if (!(c)) { g_fail++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

// LoK sora.c fire_world_body's own test, verbatim (r = g_fire_obj_r): "skip" when true
static bool lok_skip(const float o[3], const float c[3], float r) {
    float dx = o[0] - c[0], dz = o[2] - c[2], dy = o[1] - c[1];
    return dx * dx + dz * dz > r * r || dy < -1.5f || dy > 3.0f;
}

int main(void) {
    // key rule
    CHECK(fi_on_from(NULL) == FI_DEFAULT, "unset = default");
    CHECK(fi_on_from("") == FI_DEFAULT, "empty = default");
    CHECK(fi_on_from("0") == 0 && fi_on_from("1") == 1 && fi_on_from("2") == 1, "0 off, else on");
    CHECK(FI_DEFAULT == 0 || FI_DEFAULT == 1, "default is 0|1");
    CHECK(FI_DEFAULT == 1, "TOTK_SORA_FIRE_IGNITE default 1 (s342 flip)");
    // LoK's numbers
    CHECK(FI_OBJ_R == 2.6f && FI_DY_LO == -1.5f && FI_DY_HI == 3.0f && FI_LIST_R == 20.0f, "LoK g_fire_obj_r 2.6, dy -1.5..3, FIRE_DIST 20");
    // reach: edges
    float c0[3] = {0, 0, 0};   // (edges at the origin: exact floats)
    float o1[3] = {2.6f, 0, 0}, o2[3] = {2.61f, 0, 0}, o3[3] = {0, -1.5f, 0}, o4[3] = {0, -1.51f, 0};
    float o5[3] = {0, 3, 0}, o6[3] = {0, 3.01f, 0}, o7[3] = {1.8f, 0.5f, 1.8f}, o8[3] = {1.9f, 0, 1.9f};
    CHECK(fi_in_reach(o1, c0), "2.6 m flat = in (LoK > r^2 skips)");
    CHECK(!fi_in_reach(o2, c0), "2.61 m = out");
    CHECK(fi_in_reach(o3, c0) && !fi_in_reach(o4, c0), "1.5 m below in, 1.51 out");
    CHECK(fi_in_reach(o5, c0) && !fi_in_reach(o6, c0), "3 m above in, 3.01 out");
    CHECK(fi_in_reach(o7, c0) && !fi_in_reach(o8, c0), "diagonal 2.55 in, 2.69 out");
    // reach == !LoK skip over a grid (the same rule), away from the origin
    float c[3] = {10, 5, -3};
    int diff = 0, tot = 0;
    for (float x = -4; x <= 4; x += 0.13f)
        for (float y = -3; y <= 5; y += 0.11f)
            for (float z = -4; z <= 4; z += 0.17f) {
                float o[3] = {c[0] + x, c[1] + y, c[2] + z};
                tot++, diff += fi_in_reach(o, c) == lok_skip(o, c, 2.6f);
            }
    CHECK(diff == 0, "reach = LoK fire_world_body over %d points: %d differ", tot, diff);
    // list reach (3D, LoK link_dist <= FIRE_DIST)
    float lp[3] = {0, 0, 0}, l1[3] = {12, 0, 16}, l2[3] = {12, 0.2f, 16};
    CHECK(fi_in_list(l1, lp) && !fi_in_list(l2, lp), "20 m in, 20.0+ out (3D)");
    // counts: LoK FW.ignite(...) <= 0 = skipped
    CHECK(fi_asked(1) && fi_asked(2) && !fi_asked(0) && !fi_asked(-1), "1 / 2 asked, 0 / -1 not");
    // (s339 tfire3b) lit only from the read-back: burning (1) yes; not burning (0), gone / unreadable (-1) no. The ignite's own
    // rc 1 is never "lit" by itself (s339 r2: rc 1 on a FireWoodDie that read NOT burning 0.5 s later)
    CHECK(fi_lit(1) && !fi_lit(0) && !fi_lit(-1) && !fi_lit(2), "lit = read back burning only");
    {   // a wave on the r2 FireWoodDie: asked 1, read back 0 -> counted lit 0; the r3 bundle: asked 1, read back 1 -> lit 1
        int rcs[2] = {1, 1}, backs[2] = {0, 1}, asked = 0, lit = 0;
        for (int i = 0; i < 2; i++) asked += fi_asked(rcs[i]), lit += fi_lit(backs[i]);
        CHECK(asked == 2 && lit == 1, "r2 + r3: asked %d (want 2), lit %d (want 1)", asked, lit);
    }
    // (s339 tfire3b) the state gate: only a readable state 4 (running) gets the request; 0..3 building, 5 asleep, 6 paused
    // (the s339 sky torch + G-6 stand), anything else, or an unreadable state = no call
    for (uint32_t st = 0; st <= 12; st++) {
        CHECK(fi_state_ok(true, st) == (st == 4), "state %u readable -> %s", st, st == 4 ? "call" : "skip");
        CHECK(!fi_state_ok(false, st), "state %u unreadable -> skip", st);
    }
    CHECK(!fi_state_ok(true, 0xffffffffu) && !fi_state_ok(true, 0x104u), "junk states skip");
    // tnf_gate_ign: key off = tnf_gate exactly, all 16 inputs
    for (int m = 0; m < 16; m++) {
        bool brk = m & 1, drv = m & 2, ld = m & 4, wr = m & 8, db = true;
        int g = tnf_gate_ign(false, brk, drv, ld, wr, &db);
        CHECK(g == tnf_gate(brk, drv, ld, wr) && db == (g == 0), "key off = tnf_gate, inputs %d", m);
    }
    // key on: no world = -1 (nothing lit); else 0, breakables only when they could run
    for (int m = 0; m < 16; m++) {
        bool brk = m & 1, drv = m & 2, ld = m & 4, wr = m & 8, db = true;
        int g = tnf_gate_ign(true, brk, drv, ld, wr, &db);
        bool world = drv && !ld;
        CHECK(g == (world ? 0 : -1), "key on: answer by the world only, inputs %d -> %d", m, g);
        CHECK(db == (world && brk && wr), "key on: breakables when they can run, inputs %d", m);
        if (world && brk && wr) CHECK(tnf_gate(brk, drv, ld, wr) == 0, "key on + breakables = the old go-on, inputs %d", m);
    }
    printf("fireignite_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
