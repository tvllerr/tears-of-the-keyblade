// Host test of tools/sora/driver/sora_totk_bow.h (s323 bow): the pure part of Legend of Kairi's bow mode latch (sora.c
// bowmimic), the weapon throw's state machine (wthrow), the Triangle jump masks (bowjump / btjump), the attach offset that
// carries LoK's hand delta (SORA_ATTACH_POS, the inverse of runtime/sora_attach_win.c's turn) and the torch-in-hand rule
// (bowtorch, BT_MISS). Build + run: sh tools/sora/driver/bow_test.sh
#define BW_HOST 1
#include <math.h>
#include <stdio.h>
#include "sora_totk_bow.h"

static int g_fail, g_pass;
#define CHECK(c, ...) do { if (c) g_pass++; else { g_fail++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static void test_latch(void) {
    BwLatch b = {0};
    CHECK(bw_latch_step(&b, true, false, false, 1.0, BW_TAIL) == 0 && b.until == 0, "no start when it may not start (LoK: st not ground / air)");
    CHECK(bw_latch_step(&b, true, true, false, 1.0, BW_TAIL) == 1 && fabs(b.until - 1.7) < 1e-9, "ZR held on the ground = on, tail 0.7 s");
    CHECK(bw_latch_step(&b, true, false, false, 2.0, BW_TAIL) == 0 && fabs(b.until - 2.7) < 1e-9, "held on: kept even where it may not start");
    CHECK(bw_latch_step(&b, false, true, false, 2.5, BW_TAIL) == 0 && b.until != 0, "let go: the tail runs");
    CHECK(bw_latch_step(&b, false, true, false, 2.7, BW_TAIL) == 2 && b.until == 0, "the tail ends it");
    bw_latch_step(&b, true, true, false, 3.0, BW_TAIL);
    CHECK(bw_latch_step(&b, true, true, true, 3.1, BW_TAIL) == 2 && b.until == 0, "swimming / death / load end it at once");
    CHECK(bw_latch_step(&b, true, true, true, 3.2, BW_TAIL) == 0 && b.until == 0, "and keep it off while they last");
}

static ThrIn thr_in(double now, bool r, bool tri) {
    ThrIn in = {.key = true, .r = r, .tri = tri, .need_tri = true, .can_start = true, .now = now, .tail = 0.5};
    return in;
}
static void test_throw(void) {
    ThrSm m = {0};
    const char *why;
    ThrIn in = thr_in(1.0, true, false);
    CHECK(thr_step(&m, &in, &why) == THR_NONE, "R alone: no throw mode (wthrowtri 1)");
    in.need_tri = false;
    CHECK(thr_step(&m, &in, &why) == THR_ON, "R alone with wthrowtri 0: on");
    m = (ThrSm){0};
    in = thr_in(1.0, true, true);
    in.can_start = false;
    CHECK(thr_step(&m, &in, &why) == THR_NONE, "not free (swing / no weapon in hand): no throw mode");
    in.can_start = true, in.menu = true;
    CHECK(thr_step(&m, &in, &why) == THR_NONE, "not in a menu");
    in.menu = false;
    CHECK(thr_step(&m, &in, &why) == THR_ON && m.t0 == 1.0, "R + Triangle: on");
    in = thr_in(5.0, true, false);
    CHECK(thr_step(&m, &in, &why) == THR_NONE && fabs(m.until - 5.5) < 1e-9, "held 4 s: still on (ready as long as he likes)");
    in = thr_in(5.1, false, false);
    CHECK(thr_step(&m, &in, &why) == THR_REL && m.rel_at == 5.1, "R let go: release noted");
    in = thr_in(5.3, false, false);
    in.seen = true;
    CHECK(thr_step(&m, &in, &why) == THR_SAW && m.saw && fabs(m.until - 5.45) < 1e-9, "the throw seen: a 0.15 s bridge");
    in = thr_in(5.5, false, false);
    CHECK(thr_step(&m, &in, &why) == THR_OFF && why && !strcmp(why, "thrown") && m.until == 0, "then off: thrown");
    // no throw after the release: the tail ends it
    m = (ThrSm){0};
    in = thr_in(1.0, true, true);
    thr_step(&m, &in, &why);
    in = thr_in(1.2, true, true);   // (held until 1.2: the tail runs from the last held update)
    thr_step(&m, &in, &why);
    in = thr_in(1.25, false, false);
    thr_step(&m, &in, &why);
    in = thr_in(1.6, false, false);
    CHECK(thr_step(&m, &in, &why) == THR_NONE, "inside the tail: still on");
    in = thr_in(1.75, false, false);
    CHECK(thr_step(&m, &in, &why) == THR_OFF && !strcmp(why, "no throw seen (put away)"), "tail over with no throw");
    // a menu holds the clock; an off reason ends it at once; the key off too
    m = (ThrSm){0};
    in = thr_in(1.0, true, true);
    thr_step(&m, &in, &why);
    in = thr_in(3.0, false, false);
    in.menu = true;
    CHECK(thr_step(&m, &in, &why) == THR_NONE && fabs(m.until - 3.5) < 1e-9, "a menu over it: the clock waits");
    in = thr_in(3.1, true, false);
    in.off_why = "load";
    CHECK(thr_step(&m, &in, &why) == THR_OFF && !strcmp(why, "load"), "a load ends it at once");
    m = (ThrSm){0};
    in = thr_in(1.0, true, true);
    thr_step(&m, &in, &why);
    in.key = false;
    CHECK(thr_step(&m, &in, &why) == THR_OFF && !strcmp(why, "wthrow 0"), "the key off ends it");
}

static void test_jump(void) {
    uint64_t b, i;
    bw_jump_masks(false, true, true, BW_PAD_A, BW_PAD_A, &b, &i);
    CHECK(!b && !i, "bow mode off: nothing");
    bw_jump_masks(true, false, true, BW_PAD_A, BW_PAD_A, &b, &i);
    CHECK(!b && !i, "bowjump off: Triangle stays TotK's A (LoK tri_pickup)");
    bw_jump_masks(true, true, false, BW_PAD_X, BW_PAD_X, &b, &i);
    CHECK(!b && !i, "layout off: Triangle is TotK's X already");
    bw_jump_masks(true, true, true, 0, BW_PAD_A, &b, &i);
    CHECK(b == BW_PAD_A && !i, "bow mode: A kept from TotK before the press (the RULE)");
    bw_jump_masks(true, true, true, BW_PAD_A, BW_PAD_A, &b, &i);
    CHECK(b == BW_PAD_A && i == BW_PAD_X, "Triangle held: TotK's X (the jump)");
    bw_jump_masks(true, true, true, BW_PAD_A | BW_PAD_R, BW_PAD_A, &b, &i);
    CHECK(!b && !i, "R held: no jump (LoK s251: no hop on Triangle + R1)");
}

// the hook's own POS formula (runtime/sora_attach_win.c sora_attach_hook): out = bone + (c o5 + s o7, o6, -s o5 + c o7)
static void hook_pos(const float bone[3], const float off[8], float face, float out[3]) {
    float s = sinf(face), c = cosf(face);
    out[0] = bone[0] + c * off[5] + s * off[7], out[1] = bone[1] + off[6], out[2] = bone[2] - s * off[5] + c * off[7];
}
static void test_pos(void) {
    float faces[] = {0, 0.7f, -2.4f, 3.1f};
    for (int k = 0; k < 4; k++) {
        float game[3] = {100.3f, 20.1f, -50.2f}, link[3] = {100.1f, 20.25f, -50.0f}, sora[3] = {100.05f, 19.9f, -50.1f}, off[8], out[3];
        CHECK(bw_pos_off(game, link, faces[k], off) && off[4] == 1, "a small delta is used");
        hook_pos(sora, off, faces[k], out);
        float want[3] = {game[0] + sora[0] - link[0], game[1] + sora[1] - link[1], game[2] + sora[2] - link[2]};
        CHECK(fabsf(out[0] - want[0]) < 1e-4f && fabsf(out[1] - want[1]) < 1e-4f && fabsf(out[2] - want[2]) < 1e-4f,
              "face %.1f: drawn at game + Sora's bone - Link's (%.4f %.4f %.4f vs %.4f %.4f %.4f)", faces[k], out[0], out[1], out[2], want[0], want[1], want[2]);
    }
    float game[3] = {0, 0, 0}, link[3] = {0.7f, 0, 0}, off[8];
    CHECK(!bw_pos_off(game, link, 0, off), "a delta over 0.6 m (bad bones) is not used (LoK's cap)");
}

static void test_torch(void) {
    int miss = 0;
    bool h = bw_torch_step(false, &miss, true, true, 0.1f, 0.3f);
    CHECK(h, "seen within 0.3 m: in his hand");
    for (int i = 0; i < BW_BT_MISS; i++) h = bw_torch_step(h, &miss, true, false, -1, 0.3f);
    CHECK(h, "a miss keeps it %d times (LoK's flicker fix)", BW_BT_MISS);
    h = bw_torch_step(h, &miss, true, false, -1, 0.3f);
    CHECK(!h, "a longer miss takes it out");
    h = bw_torch_step(true, &miss, true, true, 0.5f, 0.3f);
    CHECK(!h, "seen away from the hand: out");
    h = bw_torch_step(true, &miss, false, true, 0.1f, 0.3f);
    CHECK(!h && miss == 0, "bow mode off: out");
}

int main(void) {
    test_latch();
    test_throw();
    test_jump();
    test_pos();
    test_torch();
    printf("bow_test: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail != 0;
}
