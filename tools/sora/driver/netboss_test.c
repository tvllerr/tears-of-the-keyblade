// Host test of the co-op bosses' pure parts (s325 tcoopboss): sora_totk_netboss_core.h (NET_BOSS bodies, the target pick,
// the puppet clock / follow, ids) and sora_totk_netboss_rx.h (the receive-loop catch in front of LoK's net_unpack_ex, with
// LoK's own sora_net_proto.h through -I). No game, no socket.
// Build + run: sh tools/sora/driver/netboss_test.sh
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "sora_net_proto.h"
#include "sora_totk_netboss_rx.h"
#undef net_unpack_ex

static int g_fail, g_n;
#define HL_MAX_T 8   // (= sora_totk_heartless.h HL_MAX: the most owned at once; this test does not include the glue)
#define CHECK(c) do { g_n++; if (!(c)) { g_fail++; printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); } } while (0)
#define NEAR(a, b, e) CHECK(fabsf((float)(a) - (float)(b)) <= (e))

static TnbState mk_state(void) {
    TnbState s;
    memset(&s, 0, sizeof s);
    s.id = tnb_id(3, 7), s.kind = 3, s.act = 2, s.level = 33, s.blend_n = 8, s.target = 5, s.cnt = 200;
    s.flags = TNBF_LOOP | TNBF_ANGRY | TNBF_NEWMOT;
    s.slot = 207, s.clock = 12.34f, s.from_slot = -1, s.from_clock = 3.0f, s.alpha = 0.5f;
    s.pos[0] = -12345.5f, s.pos[1] = 250.25f, s.pos[2] = 98765.0f, s.face = 4.0f, s.root_y = -37.4f, s.mspeed = 0.05f;
    s.shock_t = -1, s.lp = 10.0f, s.hp = 900, s.hp_max = 1500;
    return s;
}

static void test_state(void) {
    TnbState s = mk_state(), r;
    uint8_t b[TNB_BODY_MAX + 8];
    CHECK(tnb_pack_state(b, TNB_STATE_LEN - 1, &s) == -1);
    int n = tnb_pack_state(b, sizeof b, &s);
    CHECK(n == TNB_STATE_LEN && b[0] == TNB_STATE);
    CHECK(tnb_body_ok(b, n));
    CHECK(tnb_unpack_state(b, n, &r));
    CHECK(r.id == 0x0307 && r.kind == 3 && r.act == 2 && r.level == 33 && r.blend_n == 8 && r.target == 5 && r.cnt == 200);
    CHECK(r.flags == (TNBF_LOOP | TNBF_ANGRY | TNBF_NEWMOT) && r.slot == 207 && r.from_slot == -1);
    NEAR(r.clock, 12.3f, 0.051f); NEAR(r.from_clock, 3.0f, 0.051f); NEAR(r.alpha, 0.5f, 0.003f);
    CHECK(r.pos[0] == s.pos[0] && r.pos[1] == s.pos[1] && r.pos[2] == s.pos[2]);
    NEAR(r.face, 4.0f, 1e-4f); NEAR(r.root_y, -37.0f, 0.01f); NEAR(r.mspeed, 0.05f, 0.0006f);
    CHECK(r.shock_t < 0 && r.hp == 900 && r.hp_max == 1500); NEAR(r.lp, 10.0f, 0.01f);
    s.shock_t = 4.5f, s.shock_c[0] = 1, s.shock_c[1] = 2, s.shock_c[2] = 3;
    n = tnb_pack_state(b, sizeof b, &s);
    CHECK(tnb_unpack_state(b, n, &r)); NEAR(r.shock_t, 4.5f, 0.051f); CHECK(r.shock_c[2] == 3);
    // refused bodies: a byte short / long, NaN / huge place, HP above max, max 0
    CHECK(!tnb_body_ok(b, n - 1) && !tnb_body_ok(b, n + 1));
    uint8_t c[TNB_BODY_MAX];
    memcpy(c, b, (size_t)n), tnb_wf(c + 22, NAN); CHECK(!tnb_body_ok(c, n));
    memcpy(c, b, (size_t)n), tnb_wf(c + 51, 2e6f); CHECK(!tnb_body_ok(c, n));
    memcpy(c, b, (size_t)n), tnb_w32(c + 34, 1501); CHECK(!tnb_body_ok(c, n));
    memcpy(c, b, (size_t)n), tnb_w32(c + 38, 0), tnb_w32(c + 34, 0); CHECK(!tnb_body_ok(c, n));
    memcpy(c, b, (size_t)n), tnb_w32(c + 34, (uint32_t)-5); CHECK(!tnb_body_ok(c, n));
    // clocks past the u16 range clamp, never wrap
    s.clock = 9999.0f;
    n = tnb_pack_state(b, sizeof b, &s);
    CHECK(tnb_unpack_state(b, n, &r)); NEAR(r.clock, 6553.5f, 0.01f);
}

static void test_hit_notes(void) {
    TnbHit h = {.id = 0x0102, .dmg = 47, .react = 3, .element = 1, .flags = TNBH_FINISH, .src = 1, .atkp = 1234, .hseq = 65535}, r;
    h.from[0] = 1.5f, h.from[1] = -2.5f, h.from[2] = 1000.0f;
    uint8_t b[TNB_BODY_MAX];
    int n = tnb_pack_hit(b, sizeof b, &h);
    CHECK(n == TNB_HIT_LEN && tnb_unpack_hit(b, n, &r));
    CHECK(r.id == 0x0102 && r.dmg == 47 && r.react == 3 && r.element == 1 && r.flags == TNBH_FINISH && r.src == 1 && r.atkp == 1234 && r.hseq == 65535);
    CHECK(r.from[0] == 1.5f && r.from[1] == -2.5f && r.from[2] == 1000.0f);
    TnbHit z = h;
    z.dmg = 0; CHECK(tnb_pack_hit(b, sizeof b, &z) == -1);
    z.dmg = TNB_DMG_MAX + 1; CHECK(tnb_pack_hit(b, sizeof b, &z) == -1);
    n = tnb_pack_hit(b, sizeof b, &h);
    tnb_w32(b + 3, 0); CHECK(!tnb_body_ok(b, n));
    n = tnb_pack_hit(b, sizeof b, &h);
    tnb_wf(b + 15, INFINITY); CHECK(!tnb_body_ok(b, n));
    CHECK(!tnb_unpack_state(b, n, NULL));   // (a HIT is not a STATE)

    TnbNote k = {.op = TNB_KILL, .id = 0x0505, .a = 3, .b = 9}, m;
    k.pos[0] = 10, k.pos[1] = 20, k.pos[2] = 30;
    n = tnb_pack_note(b, sizeof b, &k);
    CHECK(n == TNB_KILL_LEN && tnb_unpack_note(b, n, &m));
    CHECK(m.op == TNB_KILL && m.id == 0x0505 && m.a == 3 && m.b == 9 && m.pos[2] == 30);
    TnbNote g = {.op = TNB_GONE, .id = 0x0506, .a = TNBG_LOAD};
    n = tnb_pack_note(b, sizeof b, &g);
    CHECK(n == TNB_GONE_LEN && tnb_unpack_note(b, n, &m) && m.op == TNB_GONE && m.a == TNBG_LOAD && m.id == 0x0506);
    TnbNote p = {.op = TNB_PASS, .id = 0x0507, .a = 4};
    n = tnb_pack_note(b, sizeof b, &p);
    CHECK(n == TNB_PASS_LEN && tnb_unpack_note(b, n, &m) && m.op == TNB_PASS && m.a == 4);
    TnbNote bad = {.op = TNB_STATE};
    CHECK(tnb_pack_note(b, sizeof b, &bad) == -1);
    bad.op = 9; CHECK(tnb_pack_note(b, sizeof b, &bad) == -1);
    b[0] = 0; CHECK(!tnb_body_ok(b, 4));
    b[0] = 6; CHECK(!tnb_body_ok(b, 4));   // (s327: a ROOM is 29 + 17 n)
    b[0] = 7; CHECK(!tnb_body_ok(b, 4));
}

// ---- s327 tcoopboss2: ROOM (the chandelier + orbs), the puppet's orbs, the 3+ player take-over, the samples' type
static TnbRoom mk_room(int n) {
    TnbRoom r;
    memset(&r, 0, sizeof r);
    r.id = tnb_id(3, 7), r.flags = TNBR_ROOM | TNBR_CHAND, r.ch_act = 3, r.ph = 7, r.ch_slot = 152, r.ch_clock = 33.3f, r.ch_y = -420.4f;
    r.ch_face = 1.25f, r.center[0] = -5000.5f, r.center[1] = 120.0f, r.center[2] = 77777.0f, r.room_yaw = 5.5f, r.n = (uint8_t)n;
    for (int j = 0; j < n; j++) {
        r.orb[j].k = (uint8_t)(11 - j), r.orb[j].ph = (uint8_t)(1 + j % 4);
        r.orb[j].p[0] = 100.0f * j, r.orb[j].p[1] = -3.5f, r.orb[j].p[2] = 1e5f;
        r.orb[j].d[0] = 0.6f, r.orb[j].d[1] = -0.8f, r.orb[j].d[2] = 0;
    }
    return r;
}
static void test_room(void) {
    uint8_t b[TNB_BODY_MAX + 8];
    CHECK(TNB_BODY_MAX == 233 && TNB_BODY_MAX < 256);   // (s328 tbatch: a batch record's length is one byte)
    for (int n = 0; n <= TNB_ORBS; n++) {
        TnbRoom r = mk_room(n), q;
        int len = tnb_pack_room(b, sizeof b, &r);
        CHECK(len == TNB_ROOM_LEN0 + n * TNB_ORB_LEN && b[0] == TNB_ROOM && tnb_body_ok(b, len));
        CHECK(tnb_unpack_room(b, len, &q));
        CHECK(q.id == r.id && q.flags == r.flags && q.ch_act == 3 && q.ph == 7 && q.ch_slot == 152 && q.n == n);
        NEAR(q.ch_clock, 33.3f, 0.051f); NEAR(q.ch_y, -420.0f, 0.01f); NEAR(q.ch_face, 1.25f, 1e-4f); NEAR(q.room_yaw, 5.5f, 1e-4f);
        CHECK(q.center[0] == r.center[0] && q.center[2] == r.center[2]);
        for (int j = 0; j < n; j++) {
            CHECK(q.orb[j].k == r.orb[j].k && q.orb[j].ph == r.orb[j].ph && q.orb[j].p[0] == r.orb[j].p[0] && q.orb[j].p[2] == 1e5f);
            NEAR(q.orb[j].d[0], 0.6f, 0.005f); NEAR(q.orb[j].d[1], -0.8f, 0.005f);
        }
        CHECK(!tnb_body_ok(b, len - 1) && !tnb_body_ok(b, len + 1));   // (the count says the length)
        CHECK(!tnb_unpack_state(b, len, &(TnbState){0}) && !tnb_unpack_note(b, len, &(TnbNote){0}));
    }
    TnbRoom r = mk_room(3);
    int len = tnb_pack_room(b, sizeof b, &r);
    uint8_t c[TNB_BODY_MAX];
    memcpy(c, b, (size_t)len), c[28] = 4; CHECK(!tnb_body_ok(c, len));                      // (count vs length)
    memcpy(c, b, (size_t)len), c[TNB_ROOM_LEN0 + TNB_ORB_LEN] = c[TNB_ROOM_LEN0]; CHECK(!tnb_body_ok(c, len));   // (an orb twice)
    memcpy(c, b, (size_t)len), c[TNB_ROOM_LEN0] = TNB_ORBS; CHECK(!tnb_body_ok(c, len));    // (index past the orbs)
    memcpy(c, b, (size_t)len), c[TNB_ROOM_LEN0 + 1] = 0; CHECK(!tnb_body_ok(c, len));       // (phase 0 is "not listed")
    memcpy(c, b, (size_t)len), c[TNB_ROOM_LEN0 + 1] = 5; CHECK(!tnb_body_ok(c, len));
    memcpy(c, b, (size_t)len), tnb_wf(c + TNB_ROOM_LEN0 + 2 * TNB_ORB_LEN + 6, NAN); CHECK(!tnb_body_ok(c, len));
    memcpy(c, b, (size_t)len), tnb_wf(c + 18, 5e6f); CHECK(!tnb_body_ok(c, len));             // (the centre)
    memcpy(c, b, (size_t)len), c[4] = TNB_CH_MAX + 1; CHECK(!tnb_body_ok(c, len));
    CHECK(tnb_pack_room(b, TNB_ROOM_LEN0 + 3 * TNB_ORB_LEN - 1, &r) == -1);   // (no room)
    r.n = TNB_ORBS + 1; CHECK(tnb_pack_room(b, sizeof b, &r) == -1);
    r = mk_room(1), r.orb[0].ph = 0; CHECK(tnb_pack_room(b, sizeof b, &r) == -1);
    TnbNote bad = {.op = TNB_ROOM}; CHECK(tnb_pack_note(b, sizeof b, &bad) == -1);
    // the flight direction clamps to the byte
    r = mk_room(1), r.orb[0].d[0] = 3.0f, r.orb[0].d[1] = -3.0f;
    len = tnb_pack_room(b, sizeof b, &r);
    TnbRoom q;
    CHECK(tnb_unpack_room(b, len, &q)); NEAR(q.orb[0].d[0], 1.0f, 1e-6f); NEAR(q.orb[0].d[1], -1.0f, 1e-6f);
}
static void test_orbs(void) {
    bool sp = false;
    // the owner's orb runs its course here: puddle -> charge -> rise -> fly -> off
    CHECK(tnb_orb_merge(TNB_ORB_PUDDLE, 0, 0, &sp) == TNB_ORB_PUDDLE && !sp);
    CHECK(tnb_orb_merge(TNB_ORB_CHARGE, TNB_ORB_PUDDLE, TNB_ORB_PUDDLE, &sp) == TNB_ORB_CHARGE && !sp);
    CHECK(tnb_orb_merge(TNB_ORB_RISE, TNB_ORB_CHARGE, TNB_ORB_CHARGE, &sp) == TNB_ORB_RISE);
    CHECK(tnb_orb_merge(TNB_ORB_FLY, TNB_ORB_RISE, TNB_ORB_RISE, &sp) == TNB_ORB_FLY);
    CHECK(tnb_orb_merge(TNB_ORB_OFF, TNB_ORB_FLY, TNB_ORB_FLY, &sp) == TNB_ORB_OFF && !sp);
    // it hit OUR Sora (the glue's hit ended it here): off here while the owner's still flies, back for his next orb in that slot
    sp = false;
    CHECK(tnb_orb_merge(TNB_ORB_FLY, TNB_ORB_OFF, TNB_ORB_FLY, &sp) == TNB_ORB_OFF && sp);
    CHECK(tnb_orb_merge(TNB_ORB_FLY, TNB_ORB_OFF, TNB_ORB_OFF, &sp) == TNB_ORB_OFF && sp);
    CHECK(tnb_orb_merge(TNB_ORB_PUDDLE, TNB_ORB_OFF, TNB_ORB_OFF, &sp) == TNB_ORB_PUDDLE && !sp);
    sp = false;
    CHECK(tnb_orb_merge(TNB_ORB_CHARGE, TNB_ORB_OFF, TNB_ORB_CHARGE, &sp) == TNB_ORB_OFF && sp);   // (hit during its charge)
    CHECK(tnb_orb_merge(TNB_ORB_OFF, TNB_ORB_OFF, TNB_ORB_OFF, &sp) == TNB_ORB_OFF && !sp);      // (his went off too: free again)
    // first seen past its charge (a late puppet / a lost sample): its charge for one update (the effect starts), then its phase
    sp = false;
    CHECK(tnb_orb_merge(TNB_ORB_FLY, TNB_ORB_OFF, TNB_ORB_OFF, &sp) == TNB_ORB_CHARGE && !sp);
    CHECK(tnb_orb_merge(TNB_ORB_FLY, TNB_ORB_CHARGE, TNB_ORB_CHARGE, &sp) == TNB_ORB_FLY && !sp);
    CHECK(tnb_orb_merge(TNB_ORB_RISE, TNB_ORB_PUDDLE, TNB_ORB_PUDDLE, &sp) == TNB_ORB_CHARGE);
    // where it is between samples: rise 25 cm / frame, fly 15 cm / frame along d, at most TNB_ORB_AHEAD frames
    TnbOrb o = {.k = 0, .ph = TNB_ORB_RISE, .p = {10, 20, 30}, .d = {0, 1, 0}};
    float at[3];
    tnb_orb_at(&o, 2, at); CHECK(at[0] == 10 && at[2] == 30); NEAR(at[1], 70, 1e-4f);
    o.ph = TNB_ORB_FLY, o.d[0] = 0.6f, o.d[1] = 0, o.d[2] = -0.8f;
    tnb_orb_at(&o, 3, at); NEAR(at[0], 10 + 27, 1e-4f); NEAR(at[1], 20, 1e-4f); NEAR(at[2], 30 - 36, 1e-4f);
    tnb_orb_at(&o, 100, at); NEAR(at[0], 10 + 0.6f * 15 * TNB_ORB_AHEAD, 1e-3f);   // (held past 2 samples)
    tnb_orb_at(&o, -5, at); CHECK(at[0] == 10 && at[2] == 30);
    o.ph = TNB_ORB_CHARGE;
    tnb_orb_at(&o, 4, at); CHECK(at[0] == 10 && at[1] == 20 && at[2] == 30);
}
// 3+ players: the owner left; who takes it, who stays a puppet
static void test_take(void) {
    uint8_t ids[4] = {1, 2, 5, 9};   // (live friends seen from each copy; 1 = the owner who left)
    CHECK(tnb_take_rank(2, 1, ids, 4) == 0);   // (2: the smallest left = first)
    CHECK(tnb_take_rank(5, 1, ids, 4) == 1 && tnb_take_rank(9, 1, ids, 4) == 2);
    CHECK(tnb_take_rank(2, 2, ids, 4) == 1);   // (the one who left never counts; here he is 2 and 1 is still live)
    CHECK(tnb_take_rank(3, 1, NULL, 0) == 0);  // (two players: as slice 1)
    CHECK(tnb_take_wait_ms(0) == 1000 && tnb_take_wait_ms(1) == 2500 && tnb_take_wait_ms(2) == 4000);
    CHECK(tnb_take_wait_ms(-3) == 1000 && tnb_take_wait_ms(99) == 1000 + 30 * TNB_TAKE_STEP_MS);
    // a 3-copy run in steps of 50 ms: A (1) spawned and left at t=0; B (3) and C (2) hold puppets; STATE takes 60 ms
    uint8_t live_b[1] = {2}, live_c[1] = {3};
    uint32_t wait_b = tnb_take_wait_ms(tnb_take_rank(3, 1, live_b, 1)), wait_c = tnb_take_wait_ms(tnb_take_rank(2, 1, live_c, 1));
    CHECK(wait_c == 1000 && wait_b == 2500);
    int owners = 0, b_owner = 0, c_owner = 0;
    uint32_t c_took = 0, b_heard = 0;
    for (uint32_t t = 0; t <= 6000; t += 50) {
        if (!c_owner && t > wait_c) c_owner = 1, c_took = t;
        if (c_owner && !b_heard && t >= c_took + 60) b_heard = t;           // (C's first STATE reached B: its owner = C, no turn)
        if (!b_owner && !b_heard && t > wait_b) b_owner = 1;
    }
    owners = b_owner + c_owner;
    CHECK(owners == 1 && c_owner && !b_owner);
    // C had no puppet (key off / not loaded): B takes it one step later
    b_owner = 0;
    for (uint32_t t = 0; t <= 6000 && !b_owner; t += 50) if (t > wait_b) b_owner = 1;
    CHECK(b_owner);
    // two owners anyway (a lost STATE): the spawner always keeps it, else the smaller id
    CHECK(!tnb_taker_yields(1, 2, tnb_id(1, 4)));   // (I spawned it)
    CHECK(tnb_taker_yields(3, 1, tnb_id(1, 4)));    // (its spawner is back: his)
    CHECK(tnb_taker_yields(3, 2, tnb_id(1, 4)) && !tnb_taker_yields(2, 3, tnb_id(1, 4)));   // (takers: the smaller id)
    CHECK(tnb_taker_yields(9, 5, tnb_id(7, 1)) && !tnb_taker_yields(5, 9, tnb_id(7, 1)));
    // late / repeated samples
    CHECK(tnb_cnt_newer(5, 4) && !tnb_cnt_newer(4, 4) && !tnb_cnt_newer(3, 4) && tnb_cnt_newer(0, 255) && tnb_cnt_newer(100, 0) && !tnb_cnt_newer(200, 50));
}

static void test_pick_clock(void) {
    float boss[3] = {0, 0, 0}, f[3][3] = {{500, 0, 0}, {0, 900, 200}, {-300, 0, 0}};
    bool ok[3] = {true, true, true};
    CHECK(tnb_pick(boss, (const float (*)[3])f, ok, 3) == 1);   // (flat distance: the height does not count)
    ok[1] = false; CHECK(tnb_pick(boss, (const float (*)[3])f, ok, 3) == 2);
    ok[2] = false; CHECK(tnb_pick(boss, (const float (*)[3])f, ok, 3) == 0);
    ok[0] = false; CHECK(tnb_pick(boss, (const float (*)[3])f, ok, 3) == -1);
    ok[0] = true, f[0][0] = NAN; CHECK(tnb_pick(boss, (const float (*)[3])f, ok, 3) == -1);
    NEAR(tnb_clock(10, 5, 60, false, 0), 15, 1e-5f);
    NEAR(tnb_clock(58, 5, 60, false, 0), 60, 1e-5f);          // (a one-shot holds its end)
    NEAR(tnb_clock(58, 5, 60, true, 0), 3, 1e-4f);            // (a loop wraps)
    NEAR(tnb_clock(58, 5, 60, true, 20), 23, 1e-4f);          // (... to its loop start)
    NEAR(tnb_clock(10, -3, 60, true, 0), 10, 1e-5f);          // (never back)
    NEAR(tnb_clock(10, 100, 0, true, 0), 110, 1e-5f);         // (frames not known: no limit)
    NEAR(tnb_yaw_lerp(6.0f, 0.2f, 0.5f), 6.0f + 0.2416f, 1e-3f);   // (the short way round)
    float p[3] = {0, 0, 0}, t[3] = {100, 0, 0};
    tnb_follow(p, t); NEAR(p[0], 35, 1e-4f);
    float q[3] = {0, 0, 0}, u[3] = {0, 0, 400};
    tnb_follow(q, u); CHECK(q[2] == 400);                    // (past TNB_SNAP_CM: a jump)
    CHECK(tnb_id(2, 0) == 0x0201 && tnb_id(2, 9) == 0x0209);
    CHECK(tnb_keep_mine(0x0201, 0x0301) && !tnb_keep_mine(0x0301, 0x0201));
}

// the receive-loop catch: NET_BOSS goes into the queue (with the sender's address), every other packet is LoK's
static void test_rx(void) {
    uint8_t pk[NET_HDR + TNB_BODY_MAX];
    TnbState s = mk_state();
    int h = net_hdr(pk, TNB_NET_BOSS, 4, 77);
    int n = h + tnb_pack_state(pk + h, TNB_BODY_MAX, &s);
    int type = -1, npa = 9;
    uint8_t player = 0;
    uint16_t seq = 0;
    NetSnap snap;
    char name[NET_NAME_MAX + 1];
    NetAddr pa[NET_HELLO_PEERS];
    uint32_t ip = 0x0100007f;
    uint16_t port = 7851;
    memset(&TNBQ, 0, sizeof TNBQ);
#define net_unpack_ex(in, len, type, player, seq, snap, name, pa, npa) tnb_unpack_ex(ip, port, in, len, type, player, seq, snap, name, pa, npa)
    CHECK(!net_unpack_ex(pk, n, &type, &player, &seq, &snap, name, pa, &npa));   // (LoK's loop: "bad", goes on)
    CHECK(TNBQ.count == 1 && TNBQ.taken == 1 && TNBQ.unbad == 1 && npa == 0);
    CHECK(TNBQ.q[0].ip == ip && TNBQ.q[0].port == 7851 && TNBQ.q[0].player == 4 && TNBQ.q[0].n == TNB_STATE_LEN);
    CHECK(!memcmp(TNBQ.q[0].b, pk + h, TNB_STATE_LEN));
    tnb_w32(pk + h + 34, 2000);   // (HP > max: refused, not queued)
    CHECK(!net_unpack_ex(pk, n, &type, &player, &seq, &snap, name, pa, &npa) && TNBQ.count == 1 && TNBQ.refused == 1);
    // a HELLO still reaches LoK's own unpack
    int m = net_pack_hello(6, 5, "Kai", pk, (int)sizeof pk);
    CHECK(m > 0);
    CHECK(net_unpack_ex(pk, m, &type, &player, &seq, &snap, name, pa, &npa));
    CHECK(type == NET_HELLO && player == 6 && !strcmp(name, "Kai") && TNBQ.count == 1);
    // (s327) the samples' type 23 is ours too (a ROOM with 12 orbs = the biggest body)
    TnbRoom rr = mk_room(TNB_ORBS);
    h = net_hdr(pk, TNB_NET_BOSSST, 4, 79);
    n = h + tnb_pack_room(pk + h, TNB_BODY_MAX, &rr);
    CHECK(n == NET_HDR + TNB_BODY_MAX && !net_unpack_ex(pk, n, &type, &player, &seq, &snap, name, pa, &npa) && TNBQ.count == 2 && TNBQ.taken == 2);
    CHECK(TNBQ.q[1].n == TNB_BODY_MAX && !memcmp(TNBQ.q[1].b, pk + h, TNB_BODY_MAX));
    TNBQ.count = 1, TNBQ.taken = 1, TNBQ.unbad = 1;
    // an unknown type stays LoK's "bad" (and is not ours)
    net_hdr(pk, 24, 6, 1);
    CHECK(!net_unpack_ex(pk, NET_HDR + 4, &type, &player, &seq, &snap, name, pa, &npa) && TNBQ.count == 1 && TNBQ.taken == 1);
    // a full queue drops (and leaves the bad count alone)
    h = net_hdr(pk, TNB_NET_BOSS, 4, 78);
    n = h + tnb_pack_state(pk + h, TNB_BODY_MAX, &s);
    for (int i = 1; i < TNBQ_N; i++) CHECK(!net_unpack_ex(pk, n, &type, &player, &seq, &snap, name, pa, &npa));
    CHECK(TNBQ.count == TNBQ_N && TNBQ.unbad == TNBQ_N);
    CHECK(!net_unpack_ex(pk, n, &type, &player, &seq, &snap, name, pa, &npa) && TNBQ.full == 1 && TNBQ.unbad == TNBQ_N);
#undef net_unpack_ex
    // an older copy (LoK's own unpack): our packet is just "bad"
    CHECK(!net_unpack_ex(pk, n, &type, &player, &seq, &snap, name, pa, &npa));
}

// (s327 hlcoop) the common Heartless's ops 7..11 (sora_totk_nethl_core.h): the boss bodies + 6, the receive catch, an older
// driver's refusal, the kill pay rule (LoK shared EXP), the puppet's shockwave re-open
static void test_hl(void) {
    uint8_t b[TNB_BODY_MAX], t[TNB_BODY_MAX];
    TnbState s = mk_state(), r;
    int n = tnb_pack_state(b, sizeof b, &s);
    CHECK(tnh_mark(b, n) == TNB_STATE_LEN && b[0] == TNH_STATE && tnh_is_hl(b[0]));
    CHECK(!tnb_body_ok(b, n));                 // (an older driver's catch: op 7 refused, no line = the friend sees nothing there)
    CHECK(tnh_body_ok(b, n));
    CHECK(!tnb_unpack_state(b, n, &r));        // (the boss reader never takes a Heartless body as is)
    CHECK(tnh_to_boss(b, n, t, (int)sizeof t) == n && t[0] == TNB_STATE && tnb_unpack_state(t, n, &r));
    CHECK(r.id == s.id && r.kind == s.kind && r.hp == 900 && r.hp_max == 1500 && r.cnt == 200 && r.pos[2] == s.pos[2]);
    CHECK(tnh_to_boss(b, n, t, n - 1) == -1);  // (no room)
    tnb_w32(b + 34, 2000);                     // (HP > max: the boss's check refuses it too)
    CHECK(!tnh_body_ok(b, n));
    TnbHit h = {.id = 0x0203, .dmg = 12, .react = 1, .atkp = 5, .hseq = 9};
    n = tnb_pack_hit(b, sizeof b, &h);
    CHECK(tnh_mark(b, n) == TNB_HIT_LEN && b[0] == TNH_HIT && tnh_body_ok(b, n) && !tnb_body_ok(b, n));
    TnbHit hr;
    CHECK(tnh_to_boss(b, n, t, (int)sizeof t) == n && tnb_unpack_hit(t, n, &hr) && hr.dmg == 12 && hr.id == 0x0203 && hr.hseq == 9);
    int ops[3] = {TNB_KILL, TNB_GONE, TNB_PASS}, hops[3] = {TNH_KILL, TNH_GONE, TNH_PASS};
    for (int k = 0; k < 3; k++) {
        TnbNote m = {.op = (uint8_t)ops[k], .id = 0x0405, .a = 2, .b = 3, .pos = {1, 2, 3}}, mr;
        n = tnb_pack_note(b, sizeof b, &m);
        CHECK(tnh_mark(b, n) == n && b[0] == hops[k] && tnh_body_ok(b, n) && !tnb_body_ok(b, n));
        CHECK(tnh_to_boss(b, n, t, (int)sizeof t) == n && tnb_unpack_note(t, n, &mr) && mr.op == ops[k] && mr.id == 0x0405 && mr.a == 2);
    }
    // ROOM (op 6) has no Heartless form; 13 is nobody's (s328: 12 = BATCH); a short body / bad length refused
    TnbRoom rr = mk_room(2);
    n = tnb_pack_room(b, sizeof b, &rr);
    CHECK(tnh_mark(b, n) == -1 && b[0] == TNB_ROOM);
    b[0] = TNB_ROOM + TNH_OP0;
    CHECK(!tnh_is_hl(b[0]) && !tnh_body_ok(b, n));
    b[0] = TNH_GONE;
    CHECK(!tnh_body_ok(b, TNB_GONE_LEN + 1) && !tnh_body_ok(b, 0) && !tnh_body_ok(NULL, 4) && tnh_mark(NULL, 4) == -1);
    // the receive catch queues a Heartless op on either type
    {
        uint8_t pk[NET_HDR + TNB_BODY_MAX];
        int type = -1, npa = 9;
        uint8_t player = 0;
        uint16_t seq = 0;
        NetSnap snap;
        char name[NET_NAME_MAX + 1];
        NetAddr pa[NET_HELLO_PEERS];
        uint32_t ip = 0x0100007f;
        uint16_t port = 7851;
        memset(&TNBQ, 0, sizeof TNBQ);
        s = mk_state();
        int hh = net_hdr(pk, TNB_NET_BOSSST, 2, 5);
        int m = tnb_pack_state(pk + hh, TNB_BODY_MAX, &s);
        tnh_mark(pk + hh, m);
        CHECK(!tnb_unpack_ex(ip, port, pk, hh + m, &type, &player, &seq, &snap, name, pa, &npa) && TNBQ.count == 1 && TNBQ.q[0].b[0] == TNH_STATE);
        hh = net_hdr(pk, TNB_NET_BOSS, 2, 6);
        m = tnb_pack_hit(pk + hh, TNB_BODY_MAX, &h);
        tnh_mark(pk + hh, m);
        CHECK(!tnb_unpack_ex(ip, port, pk, hh + m, &type, &player, &seq, &snap, name, pa, &npa) && TNBQ.count == 2 && TNBQ.q[1].b[0] == TNH_HIT);
        pk[hh] = 13;   // (op 13: nobody's, refused, not queued; s328: 12 = BATCH)
        CHECK(!tnb_unpack_ex(ip, port, pk, hh + m, &type, &player, &seq, &snap, name, pa, &npa) && TNBQ.count == 2 && TNBQ.refused == 1);
        memset(&TNBQ, 0, sizeof TNBQ);
    }
    // the kill pay rule (LoK sharexp: d <= r from the killer's feet, up, both places known, same map)
    TnhPayIn p;
    memset(&p, 0, sizeof p);
    float d = 7;
    p.mine = true, p.dead = true;
    CHECK(tnh_pay_rule(&p, &d) == TNHP_MINE && d == -1);   // (our own kill: always, even down)
    p.mine = false;
    CHECK(tnh_pay_rule(&p, &d) == TNHP_NO_SHAREXP);
    p.sharexp = true;
    CHECK(tnh_pay_rule(&p, &d) == TNHP_NO_DEAD);
    p.dead = false;
    CHECK(tnh_pay_rule(&p, &d) == TNHP_NO_POS);
    p.have_me = true;
    CHECK(tnh_pay_rule(&p, &d) == TNHP_NO_HIS);
    p.have_his = true, p.hidden = true;
    CHECK(tnh_pay_rule(&p, &d) == TNHP_NO_MAP);
    p.hidden = false, p.r = 50, p.me[0] = 100, p.his[0] = 130, p.his[1] = 40;
    CHECK(tnh_pay_rule(&p, &d) == TNHP_NEAR); NEAR(d, 50.0f, 0.001f);
    p.his[1] = 40.01f;
    CHECK(tnh_pay_rule(&p, &d) == TNHP_NO_FAR && d > 50);
    p.his[2] = NAN;
    CHECK(tnh_pay_rule(&p, &d) == TNHP_NO_FAR);
    p.his[2] = INFINITY;
    CHECK(tnh_pay_rule(&p, NULL) == TNHP_NO_FAR);
    CHECK(strcmp(tnh_pay_why(TNHP_NEAR), "?") && strcmp(tnh_pay_why(TNHP_NO_FAR), "?") && !strcmp(tnh_pay_why(0), "?"));
    // the puppet's shockwave: a new wave (none before / younger than the last) re-opens its hit here
    CHECK(tnh_shock_new(-1, 0) && tnh_shock_new(-1, 3.5f) && !tnh_shock_new(-1, -1) && !tnh_shock_new(2, -1));
    CHECK(!tnh_shock_new(2.0f, 4.5f) && !tnh_shock_new(4.5f, 4.5f) && tnh_shock_new(9.0f, 1.0f) && !tnh_shock_new(4.5f, 4.48f));
}

// ---- s328 tbatch: op 12 BATCH (sora_totk_netbatch_core.h): every owned one's sample record in one packet
// the owner's records of one tick, as nb_send_states makes them: nh Heartless STATEs (op 7), then (dt) a Dark Thorn STATE + its
// ROOM with orbs orbs. recs[j] / lens[j] = each record exactly as it went alone before s328.
static int mk_tick(uint8_t recs[][TNB_BODY_MAX], int *lens, int nh, bool dt, int orbs) {
    int m = 0;
    for (int j = 0; j < nh; j++) {
        TnbState s = mk_state();
        s.id = tnb_id(4, (uint8_t)(j + 1)), s.kind = 1, s.hp = 10 + j, s.hp_max = 40, s.pos[0] = 400.0f + j, s.cnt = (uint8_t)(50 + j);
        lens[m] = tnh_mark(recs[m], tnb_pack_state(recs[m], TNB_BODY_MAX, &s));
        m++;
    }
    if (dt) {
        TnbState s = mk_state();
        s.id = tnb_id(4, 99), s.kind = 3;
        lens[m] = tnb_pack_state(recs[m], TNB_BODY_MAX, &s), m++;
        TnbRoom r = mk_room(orbs);
        r.id = s.id;
        lens[m] = tnb_pack_room(recs[m], TNB_BODY_MAX, &r), m++;
    }
    return m;
}
// the batches of one tick, as nb_sample_out + nb_send_states send them (a full one goes out, a new one starts)
static int mk_batches(uint8_t out[][TNB_PKT_BODY], int *olen, uint8_t recs[][TNB_BODY_MAX], const int *lens, int m) {
    int nb = 0;
    TnbBatch w;
    tnb_batch_begin(&w, out[nb], TNB_PKT_BODY);
    for (int j = 0; j < m; j++) {
        int r = tnb_batch_add(&w, recs[j], lens[j]);
        if (r == 0) { olen[nb] = tnb_batch_end(&w), nb++; tnb_batch_begin(&w, out[nb], TNB_PKT_BODY); r = tnb_batch_add(&w, recs[j], lens[j]); }
        if (r != 1) return -1;
    }
    int bl = tnb_batch_end(&w);
    if (bl > 0) olen[nb++] = bl;
    return nb;
}
// what nb_take is handed, in order: a batch = each record (tnb_batch_next), anything else = itself
static int rx_records(const uint8_t *b, int n, uint8_t got[][TNB_BODY_MAX], int *glen, int g) {
    if (b[0] != TNB_BATCH) { memcpy(got[g], b, (size_t)n), glen[g] = n; return g + 1; }
    int off = 0, rn;
    const uint8_t *r = NULL;
    while ((rn = tnb_batch_next(b, n, &off, &r)) > 0) memcpy(got[g], r, (size_t)rn), glen[g++] = rn;
    return g;
}
static void test_batch(void) {
    static uint8_t recs[32][TNB_BODY_MAX], out[8][TNB_PKT_BODY], got[32][TNB_BODY_MAX];
    int lens[32], olen[8], glen[32];
    CHECK(TNB_PKT_BODY == NET_PKT_MAX - NET_HDR && TNB_BATCH == 12 && !tnb_body_ok((const uint8_t[]){TNB_BATCH, 1, 0}, 3));
    // N records round trip: 3 Soldiers = ONE packet (the h3c case), 8 Heartless + Dark Thorn + its 12-orb ROOM = one packet
    int cases[][3] = {{1, 0, 0}, {3, 0, 0}, {8, 0, 0}, {0, 1, 0}, {0, 1, TNB_ORBS}, {2, 1, 3}, {HL_MAX_T - 1, 1, TNB_ORBS}};   // (HL_MAX places in all: Dark Thorn + 7)
    for (int c = 0; c < (int)(sizeof cases / sizeof cases[0]); c++) {
        int m = mk_tick(recs, lens, cases[c][0], cases[c][1], cases[c][2]);
        int nb = mk_batches(out, olen, recs, lens, m);
        CHECK(nb == 1);
        int want = TNB_BATCH_HEAD;
        for (int j = 0; j < m; j++) want += 1 + lens[j];
        CHECK(olen[0] == want && olen[0] <= TNB_PKT_BODY && tnb_batch_ok(out[0], olen[0]));
        CHECK(out[0][0] == TNB_BATCH && out[0][1] == TNB_BATCH_VER && out[0][2] == m);
        int g = rx_records(out[0], olen[0], got, glen, 0);
        CHECK(g == m);
        for (int j = 0; j < m && j < g; j++) CHECK(glen[j] == lens[j] && !memcmp(got[j], recs[j], (size_t)lens[j]));   // (the same bytes, the same order)
    }
    CHECK(TNB_BATCH_HEAD + HL_MAX_T * (1 + TNB_STATE_LEN) + 1 + TNB_BODY_MAX == 741 && 741 <= TNB_PKT_BODY);   // (the worst tick today: one packet)
    // fields after the trip: a Heartless STATE through its boss form, the ROOM's orbs
    {
        int m = mk_tick(recs, lens, 2, true, 5);
        int nb = mk_batches(out, olen, recs, lens, m);
        int g = rx_records(out[0], olen[0], got, glen, 0);
        CHECK(nb == 1 && g == 4 && got[0][0] == TNH_STATE && got[2][0] == TNB_STATE && got[3][0] == TNB_ROOM);
        uint8_t t[TNB_STATE_LEN];
        TnbState s;
        CHECK(tnh_to_boss(got[1], glen[1], t, (int)sizeof t) == TNB_STATE_LEN && tnb_unpack_state(t, TNB_STATE_LEN, &s));
        CHECK(s.id == tnb_id(4, 2) && s.hp == 11 && s.hp_max == 40 && s.pos[0] == 401.0f && s.cnt == 51 && s.kind == 1);
        TnbState d;
        TnbRoom r;
        CHECK(tnb_unpack_state(got[2], glen[2], &d) && tnb_unpack_room(got[3], glen[3], &r));
        CHECK(d.id == tnb_id(4, 99) && r.id == d.id && r.n == 5 && r.orb[4].k == 7 && r.orb[4].p[0] == 400.0f);   // (ROOM folded right behind its STATE)
    }
    // split at the size limit: 12 STATEs fill one packet (3 + 12 x 63 = 759), the 13th starts a second
    {
        int m = mk_tick(recs, lens, 13, false, 0);
        TnbBatch w;
        tnb_batch_begin(&w, out[0], TNB_PKT_BODY);
        for (int j = 0; j < 12; j++) CHECK(tnb_batch_add(&w, recs[j], lens[j]) == 1);
        CHECK(w.len == 759 && tnb_batch_add(&w, recs[12], lens[12]) == 0 && w.n == 12);   // (does not fit: send this one first)
        int nb = mk_batches(out, olen, recs, lens, m);
        CHECK(nb == 2 && olen[0] == 759 && olen[1] == TNB_BATCH_HEAD + 1 + TNB_STATE_LEN && out[0][2] == 12 && out[1][2] == 1);
        CHECK(tnb_batch_ok(out[0], olen[0]) && tnb_batch_ok(out[1], olen[1]));
        int g = rx_records(out[0], olen[0], got, glen, 0);
        g = rx_records(out[1], olen[1], got, glen, g);
        CHECK(g == 13);
        for (int j = 0; j < 13 && j < g; j++) CHECK(glen[j] == lens[j] && !memcmp(got[j], recs[j], (size_t)lens[j]));
        // 10 STATEs + a full ROOM (234): the ROOM goes into a second packet, still right after its STATE in the order
        m = mk_tick(recs, lens, 9, true, TNB_ORBS);
        nb = mk_batches(out, olen, recs, lens, m);
        CHECK(m == 11 && nb == 2 && out[0][2] == 10 && out[1][2] == 1 && out[1][4] == TNB_ROOM);
        g = rx_records(out[0], olen[0], got, glen, 0);
        g = rx_records(out[1], olen[1], got, glen, g);
        CHECK(g == 11 && glen[10] == TNB_BODY_MAX && !memcmp(got[10], recs[10], TNB_BODY_MAX));
        // the record count limit (16): 17 empty ROOMs (30 bytes each) split by count, not size
        TnbRoom r0 = mk_room(0);
        uint8_t rb[TNB_BODY_MAX];
        int rl = tnb_pack_room(rb, sizeof rb, &r0);
        tnb_batch_begin(&w, out[0], TNB_PKT_BODY);
        for (int j = 0; j < TNB_BATCH_RECS; j++) CHECK(tnb_batch_add(&w, rb, rl) == 1);
        CHECK(tnb_batch_add(&w, rb, rl) == 0 && tnb_batch_end(&w) == TNB_BATCH_HEAD + TNB_BATCH_RECS * (1 + rl) && tnb_batch_ok(out[0], w.len));
        // a small cap (the writer never goes past it); an empty batch that cannot take a record = -1 (it never would fit)
        tnb_batch_begin(&w, out[0], 40);
        CHECK(tnb_batch_add(&w, recs[0], lens[0]) == -1 && tnb_batch_end(&w) == 0);
        tnb_batch_begin(&w, out[0], 100000);
        CHECK(w.cap == TNB_PKT_BODY);
    }
    // only sample records ride in a batch: events stay single on the reliable type
    {
        TnbBatch w;
        uint8_t b[TNB_BODY_MAX];
        tnb_batch_begin(&w, out[0], TNB_PKT_BODY);
        TnbHit h = {.id = 0x0203, .dmg = 12, .react = 1, .atkp = 5, .hseq = 9};
        int n = tnb_pack_hit(b, sizeof b, &h);
        CHECK(tnb_batch_add(&w, b, n) == -1);
        CHECK(tnb_batch_add(&w, b, tnh_mark(b, n)) == -1);
        TnbNote k = {.op = TNB_KILL, .id = 0x0405, .a = 2, .b = 3};
        CHECK(tnb_batch_add(&w, b, tnb_pack_note(b, sizeof b, &k)) == -1);
        TnbState s = mk_state();
        n = tnb_pack_state(b, sizeof b, &s);
        tnb_w32(b + 34, 2000);   // (HP > max: a bad record never goes in)
        CHECK(tnb_batch_add(&w, b, n) == -1 && tnb_batch_add(&w, NULL, n) == -1 && tnb_batch_add(&w, b, 0) == -1);
        CHECK(w.n == 0 && tnb_batch_end(&w) == 0 && tnb_batch_end(NULL) == 0);
    }
    // the receiver's check refuses a whole bad batch (dropped as any bad body)
    {
        int m = mk_tick(recs, lens, 2, true, 2);
        int nb = mk_batches(out, olen, recs, lens, m), n = olen[0];
        uint8_t c[TNB_PKT_BODY + 8];
        CHECK(nb == 1 && tnb_batch_ok(out[0], n));
        memcpy(c, out[0], (size_t)n), c[1] = TNB_BATCH_VER + 1; CHECK(!tnb_batch_ok(c, n));   // (another format version: refused, not misread)
        memcpy(c, out[0], (size_t)n), c[2] = 0; CHECK(!tnb_batch_ok(c, n));
        memcpy(c, out[0], (size_t)n), c[2] = 3; CHECK(!tnb_batch_ok(c, n));                   // (fewer records than bytes)
        memcpy(c, out[0], (size_t)n), c[2] = 5; CHECK(!tnb_batch_ok(c, n));                   // (more than there are)
        memcpy(c, out[0], (size_t)n), c[n] = 0; CHECK(!tnb_batch_ok(c, n + 1) && !tnb_batch_ok(c, n - 1));   // (the length is exact)
        memcpy(c, out[0], (size_t)n), c[3] = TNB_STATE_LEN + 1; CHECK(!tnb_batch_ok(c, n));   // (a record's length off)
        memcpy(c, out[0], (size_t)n), c[3] = 0; CHECK(!tnb_batch_ok(c, n));
        memcpy(c, out[0], (size_t)n), tnb_w32(c + 4 + 34, 2000); CHECK(!tnb_batch_ok(c, n));  // (one bad record = the whole packet)
        memcpy(c, out[0], (size_t)n), tnb_wf(c + 4 + 18, NAN); CHECK(!tnb_batch_ok(c, n));
        memcpy(c, out[0], (size_t)n), c[4] = TNB_HIT; CHECK(!tnb_batch_ok(c, n));             // (an event op inside)
        memcpy(c, out[0], (size_t)n), c[4] = TNB_BATCH; CHECK(!tnb_batch_ok(c, n));           // (no batch in a batch)
        CHECK(!tnb_batch_ok(NULL, n) && !tnb_batch_ok(out[0], 3) && !tnb_batch_ok(out[0], 0));
        // an older driver's catch (ops 1..11 only): refused, no line = the friend sees no Heartless (no misread)
        CHECK(!tnb_body_ok(out[0], n) && !tnh_body_ok(out[0], n));
        // too long for one packet
        static uint8_t big[TNB_PKT_BODY + 64];
        TnbBatch w;
        w.b = big, w.cap = (int)sizeof big, w.len = TNB_BATCH_HEAD, w.n = 0;   // (a writer past the cap, made by hand)
        int mm = mk_tick(recs, lens, 13, false, 0);
        for (int j = 0; j < mm; j++) tnb_batch_add(&w, recs[j], lens[j]);
        CHECK(w.n == 13 && tnb_batch_end(&w) == 822 && !tnb_batch_ok(big, 822));
    }
    // receiver identical to unbatched: the same tick sent both ways through the receive catch, then drained as nb_drain + nb_take
    // do (a batch = its records in order): the same record bytes in the same order; the queue keeps a whole batch (n > 255)
    {
        uint8_t pk[NET_HDR + TNB_PKT_BODY];
        int type = -1, npa = 9;
        uint8_t player = 0;
        uint16_t seq = 0;
        NetSnap snap;
        char name[NET_NAME_MAX + 1];
        NetAddr pa[NET_HELLO_PEERS];
        uint32_t ip = 0x0100007f;
        uint16_t port = 7851;
        static uint8_t a[32][TNB_BODY_MAX], bq[32][TNB_BODY_MAX];
        int alen[32], blen[32];
        int m = mk_tick(recs, lens, HL_MAX_T - 1, true, TNB_ORBS);   // (the worst tick: 741 bytes)
        memset(&TNBQ, 0, sizeof TNBQ);
        for (int j = 0; j < m; j++) {   // before s328 (TOTK_SORA_NETBATCH 0): one packet per record
            int h = net_hdr(pk, TNB_NET_BOSSST, 4, (uint16_t)(10 + j));
            memcpy(pk + h, recs[j], (size_t)lens[j]);
            CHECK(!tnb_unpack_ex(ip, port, pk, h + lens[j], &type, &player, &seq, &snap, name, pa, &npa));
        }
        CHECK(TNBQ.count == m && TNBQ.taken == (uint32_t)m && TNBQ.refused == 0);
        int ga = 0;
        for (int q = 0; q < TNBQ.count; q++) ga = rx_records(TNBQ.q[q].b, TNBQ.q[q].n, a, alen, ga);
        memset(&TNBQ, 0, sizeof TNBQ);
        int nb = mk_batches(out, olen, recs, lens, m);   // s328: one BATCH
        CHECK(nb == 1 && olen[0] > 255);
        int h = net_hdr(pk, TNB_NET_BOSSST, 4, 30);
        memcpy(pk + h, out[0], (size_t)olen[0]);
        CHECK(!tnb_unpack_ex(ip, port, pk, h + olen[0], &type, &player, &seq, &snap, name, pa, &npa));
        CHECK(TNBQ.count == 1 && TNBQ.taken == 1 && TNBQ.unbad == 1 && TNBQ.refused == 0 && TNBQ.q[0].n == olen[0] && TNBQ.q[0].player == 4);
        int gb = rx_records(TNBQ.q[0].b, TNBQ.q[0].n, bq, blen, 0);
        CHECK(ga == m && gb == m);
        for (int j = 0; j < m && j < ga && j < gb; j++) CHECK(alen[j] == blen[j] && !memcmp(a[j], bq[j], (size_t)alen[j]));
        // a bad batch is refused (not queued); a full LoK packet (761-byte body) still fits the queue
        pk[h + 1] = TNB_BATCH_VER + 1;
        CHECK(!tnb_unpack_ex(ip, port, pk, h + olen[0], &type, &player, &seq, &snap, name, pa, &npa) && TNBQ.count == 1 && TNBQ.refused == 1);
        memset(&TNBQ, 0, sizeof TNBQ);
    }
}

int main(void) {
    test_state();
    test_hit_notes();
    test_pick_clock();
    test_room();
    test_orbs();
    test_take();
    test_rx();
    test_hl();
    test_batch();
    printf("netboss_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
