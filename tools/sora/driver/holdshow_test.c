// Host test of tools/sora/driver/sora_totk_holdshow.h (s328 holdshow): the pure part of Legend of Kairi's holdinv show
// (sora.c hold_tick + linkpos.c show_match): the hold signal from TotK's carry verbs, the HOLD_OFF_N latch, the name prefix
// filter, the nearest-items pick and the hand offset for SORA_ATTACH_POS. Build + run: sh tools/sora/driver/holdshow_test.sh
#define HS_HOST 1
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "sora_totk_holdshow.h"

static int g_fail, g_pass;
#define CHECK(c, ...) do { if (c) g_pass++; else { g_fail++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static void test_held(void) {
    CHECK(hs_held(40, 44), "Wait + slot 1 Carry (the pouch hold, s328 holdfix h1) = held");
    CHECK(hs_held(45, 0), "slot 0 PutCarriedObject (the drop, h2) = held");
    CHECK(hs_held(1, 42) && hs_held(1, 46), "PreLift .. Throw in slot 1");
    CHECK(!hs_held(40, 0) && !hs_held(40, -1), "Wait, slot 1 empty / not read = not held");
    CHECK(!hs_held(41, 47) && !hs_held(47, 41), "41 / 47 (ThrowWeapon) are not the carry verbs");
    // (s328 holdshow2) takes only before the release
    CHECK(hs_take_ok(40, 44) && hs_take_ok(1, 44) && hs_take_ok(40, 42) && hs_take_ok(43, 0), "Carry / PreLift / Lift: new items may be taken");
    CHECK(!hs_take_ok(45, 0) && !hs_take_ok(40, 45) && !hs_take_ok(46, 0) && !hs_take_ok(40, 46), "PutCarriedObject / Throw (lab m1 drop: 45 / 0): no new item");
    CHECK(!hs_take_ok(40, 0) && !hs_take_ok(40, -1), "the latch's tail (no verb): no new item");
}

static void test_latch(void) {
    HsLatch l = {0};
    CHECK(hs_latch_step(&l, false, false) == 0 && !l.on, "nothing held: off");
    CHECK(hs_latch_step(&l, true, false) == 1 && l.on, "held: on at once (LoK: the first frame the slot holds it)");
    CHECK(hs_latch_step(&l, true, false) == 0 && l.on, "still held: no change");
    int ev = 0, n = 0;
    while (ev == 0 && n < 50) ev = hs_latch_step(&l, false, false), n++;
    CHECK(ev == 2 && n == HS_OFF_N && !l.on, "let go: off after HS_OFF_N updates (LoK HOLD_OFF_N 10), got %d", n);
    hs_latch_step(&l, true, false);
    for (int i = 0; i < HS_OFF_N - 1; i++) hs_latch_step(&l, false, false);
    CHECK(hs_latch_step(&l, true, false) == 0 && l.on && l.off_n == 0, "held again inside the tail: stays on, the tail starts over");
    CHECK(hs_latch_step(&l, true, true) == 2 && !l.on, "a load / Mickey: off at once");
    CHECK(hs_latch_step(&l, true, true) == 0 && !l.on, "and stays off while it lasts");
}

static void test_names(void) {
    const char *L = HS_NAMES_DEFAULT;
    CHECK(hs_name_ok(L, "Item_Fruit_A"), "Apple (Item_Fruit_A)");
    CHECK(hs_name_ok(L, "Item_Mushroom_E") && hs_name_ok(L, "Item_Ore_A"), "mushrooms, ore");
    CHECK(hs_name_ok(L, "Animal_Insect_A"), "insects (LoK Animal_Insect_)");
    CHECK(!hs_name_ok(L, "Weapon_Sword_002") && !hs_name_ok(L, "Player") && !hs_name_ok(L, "Animal_Insect"), "gear, Link, a shorter name: no");
    CHECK(!hs_name_ok(L, "Obj_Item_Fruit_A"), "a prefix, not a part (LoK show_match: strncmp)");
    // (s328 holdshow2) TotK's materials outside Item_ / Animal_Insect_ (RSDB PouchActorInfo, PouchCategory Material: all 41)
    static const char *odd[] = {"Animal_Fish_A", "Animal_Fish_AC", "BeeHome", "BeeHome_Bundle_A", "BombFruit", "BombFruit_Bundle_D",
                                "ConfusionFruit", "ConfusionFruit_Static", "ElectricalFruit", "FireFruit", "FldObj_Pinecone_A_01", "IceFruit",
                                "LightBall_Large", "LightBall_Large_NoReaction", "LightBall_Small_Pile_A_02", "LightFruit", "Obj_FireWoodBundle",
                                "SmokeFruit", "SmokeFuit_Static", "WaterFruit"};
    int nodd = 0;
    for (unsigned i = 0; i < sizeof odd / sizeof odd[0]; i++) nodd += hs_name_ok(L, odd[i]);
    CHECK(nodd == (int)(sizeof odd / sizeof odd[0]), "TotK's other material names (lab m2: LightBall_Small, Pinecone, FireWoodBundle held + hidden): %d of %d",
          nodd, (int)(sizeof odd / sizeof odd[0]));
    CHECK(!hs_name_ok(L, "Obj_FireWood") && !hs_name_ok(L, "Obj_SageSoulPlus_Rito") && !hs_name_ok(L, "Weapon_Bow_001") &&
          !hs_name_ok(L, "Accessory_SupportDevice") && !hs_name_ok(L, "Armor_999_Head"),
          "not a material: a shorter name, a key item, Link's gear / Purah Pad / armour (lab names near Link)");
    CHECK(strlen(L) < HS_NAMES_CAP, "the default list fits g_hs_names (%d of %d)", (int)strlen(L), HS_NAMES_CAP);
    CHECK(hs_name_ok("CarryBox;Item_;Animal_Insect_", "CarryBox"), "LoK's own list: CarryBox");
    CHECK(!hs_name_ok("", "Item_Fruit_A") && !hs_name_ok(";;", "Item_Fruit_A") && !hs_name_ok(NULL, "x") && !hs_name_ok(L, NULL), "empty lists / parts match nothing");
    CHECK(hs_name_ok(";Item_", "Item_Fruit_A") && hs_name_ok("Foo;", "Foo_Bar"), "empty parts skipped");
}

static void test_pick(void) {
    float d[] = {2.5f, 0.4f, -1, 3.2f, 0.9f, 0.1f, 1.5f};
    int out[3], n = hs_pick(d, 7, HS_NEAR, 3, out);
    CHECK(n == 3 && out[0] == 5 && out[1] == 1 && out[2] == 4, "the 3 nearest within 3 m, nearest first: %d %d %d %d", n, out[0], out[1], out[2]);
    float e[] = {3.5f, -1, 2.9f};
    n = hs_pick(e, 3, HS_NEAR, 3, out);
    CHECK(n == 1 && out[0] == 2, "past HS_NEAR / not a candidate: skipped");
    float f[] = {1, 1, 1, 1};
    n = hs_pick(f, 4, HS_NEAR, 3, out);
    CHECK(n == 3 && out[0] == 0 && out[1] == 1 && out[2] == 2, "ties: pool order kept");
    CHECK(hs_pick(f, 0, HS_NEAR, 3, out) == 0, "none");
    float g[] = {NAN, 0.5f};
    n = hs_pick(g, 2, HS_NEAR, 3, out);
    CHECK(n == 1 && out[0] == 1, "a NaN distance is no candidate");
}

static void test_pos(void) {
    float off[8], game[3] = {10.1f, 2.0f, 5.0f}, lb[3] = {10.0f, 1.8f, 5.2f};
    CHECK(hs_pos_off(game, lb, 0, off), "a small delta: POS");
    CHECK(fabsf(off[5] - 0.1f) < 1e-5f && fabsf(off[6] - 0.2f) < 1e-5f && fabsf(off[7] + 0.2f) < 1e-5f && off[4] == 1, "face 0: the world delta as is");
    // the bridge's turn (runtime/sora_attach_win.c, POS): world = bone + (cs*o5 + sn*o7, o6, -sn*o5 + cs*o7) -> back to the delta
    float fc = 1.1f, sn = sinf(fc), cs = cosf(fc);
    CHECK(hs_pos_off(game, lb, fc, off), "turned");
    float w0 = cs * off[5] + sn * off[7], w2 = -sn * off[5] + cs * off[7];
    CHECK(fabsf(w0 - 0.1f) < 1e-5f && fabsf(w2 + 0.2f) < 1e-5f, "the bridge's turn gives the delta back: %.4f %.4f", w0, w2);
    float a3[3] = {1, 2, 3}, b3[3] = {4, 6, 3};
    CHECK(fabsf(hs_dist3(a3, b3) - 5) < 1e-5f, "distance");
    float far[3] = {10.0f, 2.5f, 5.2f};
    CHECK(!hs_pos_off(far, lb, 0, off) && off[5] == 0 && off[4] == 1, "a delta past %.1f m (bad bone): TotK's own place", HS_DELTA_CAP);
}

// review328c L5: a refused attach lowers the cap only for a still-valid actor on exe slot 8 / 9 (an 8-slot exe)
static void test_cap(void) {
    CHECK(HS_SLOT0 + 3 == 8 && HS_SLOT0 + 4 == 9, "slot indices 3 / 4 = exe slots 8 / 9");
    CHECK(hs_cap_refused(3, HS_NSLOT, true) == 3, "slot 8 refused, actor still valid: an 8-slot exe, cap 3");
    CHECK(hs_cap_refused(3, HS_NSLOT, false) == HS_NSLOT, "slot 8 refused, actor went away: cap unchanged (just skip it)");
    CHECK(hs_cap_refused(4, HS_NSLOT, true) == 4, "slot 9 refused, valid: cap 4");
    CHECK(hs_cap_refused(4, HS_NSLOT, false) == HS_NSLOT, "slot 9 refused, gone: cap unchanged");
    CHECK(hs_cap_refused(4, 3, true) == 3, "already capped below it: unchanged");
    CHECK(hs_cap_refused(2, HS_NSLOT, true) == HS_NSLOT && hs_cap_refused(0, HS_NSLOT, true) == HS_NSLOT, "slots 5 .. 7 refused: no cap change");
    // a run: slot 9's actor goes away mid-update (refused, gone), later a real refusal of slot 8 with a live actor
    int cap = HS_NSLOT;
    cap = hs_cap_refused(4, cap, false);
    CHECK(cap == HS_NSLOT, "a gone actor on slot 9 keeps all 5 slots (a 12-slot exe)");
    cap = hs_cap_refused(3, cap, true);
    CHECK(cap == 3, "then a real refusal on slot 8: cap 3");
}

// (s328 fix328d, review328d L3 / L4)
static void test_back(void) {
    CHECK(hs_back_show(1, 1), "held pouch item at the take (holdshow2 census: switch 1 inherit 1): on again");
    CHECK(hs_back_show(1, 0), "a visible world item with no parent: on again");
    CHECK(hs_back_show(0, 1), "hidden only by copying hidden Link: on again");
    CHECK(!hs_back_show(0, 0), "hidden by TotK itself (display / event item, NPC prop): left hidden");
    CHECK(hs_back_show(-1, -1) && hs_back_show(0, -1) && hs_back_show(-1, 0), "not read (old exe / failed read): on again, as before");
    CHECK(!hs_back_hold(false, 40, 0) && !hs_back_hold(false, 40, -1), "normal end (latch off, no carry verb): no in-hand skip, as holdshow2");
    CHECK(hs_back_hold(true, 40, 0), "latch on: the in-hand skip");
    CHECK(hs_back_hold(false, 40, 44) && hs_back_hold(false, 45, 0), "busy end (Mickey) with Carry still in a slot: the in-hand skip (L4)");
    HsOrig t[HS_NORIG];
    int ring = 0;
    memset(t, 0, sizeof t);
    CHECK(hs_orig_find(t, 0, 0) < 0, "an empty table finds nothing (not even actor 0)");
    int a = hs_orig_put(t, &ring, 0x1000, 7, 0, 0, NULL, NULL, 0);
    CHECK(a >= 0 && hs_orig_find(t, 0x1000, 7) == a && t[a].vis == 0 && t[a].inh == 0, "stored at the first take");
    CHECK(hs_orig_put(t, &ring, 0x1000, 7, 1, 1, NULL, NULL, 0) == a && t[a].vis == 0, "a retake keeps the first switch (the exe's let-go rewrote it)");
    CHECK(hs_orig_find(t, 0x1000, 8) < 0, "another id at the same address: not it");
    for (int i = 1; i < HS_NORIG; i++) hs_orig_put(t, &ring, 0x1000 + (uint64_t)i * 0x10, 1, 1, 1, NULL, NULL, 0);
    CHECK(hs_orig_find(t, 0x1000, 7) == a, "full table: the first still there");
    int b = hs_orig_put(t, &ring, 0x9000, 3, 1, 0, NULL, NULL, 0);
    CHECK(b >= 0 && hs_orig_find(t, 0x9000, 3) == b && hs_orig_find(t, 0x1000, 7) < 0 && ring == 1, "full: the ring overwrites the oldest");
    t[b].a = 0;
    CHECK(hs_orig_put(t, &ring, 0x9100, 4, 0, 1, NULL, NULL, 0) == b && ring == 1, "a freed entry is used before the ring");
    // (s328 fix328e, review328e L4) a full ring skips the records of items still held / queued
    memset(t, 0, sizeof t), ring = 0;
    for (int i = 0; i < HS_NORIG; i++) hs_orig_put(t, &ring, 0x2000 + (uint64_t)i * 0x10, (uint32_t)i, 0, 1, NULL, NULL, 0);
    uint64_t la[3] = {0x2000, 0x2010, 0x2030};   // (held: the records at 0, 1 and 3)
    uint32_t li[3] = {0, 1, 3};
    int c = hs_orig_put(t, &ring, 0x7000, 9, 1, 1, la, li, 3);
    CHECK(c == 2 && ring == 3 && hs_orig_find(t, 0x2000, 0) == 0 && hs_orig_find(t, 0x2010, 1) == 1, "full: held 0 and 1 skipped, 2 overwritten (got %d, ring %d)", c, ring);
    c = hs_orig_put(t, &ring, 0x7100, 9, 1, 1, la, li, 3);
    CHECK(c == 4 && ring == 5 && hs_orig_find(t, 0x2030, 3) == 3, "then held 3 skipped, 4 overwritten (got %d, ring %d)", c, ring);
    CHECK(hs_orig_put(t, &ring, 0x7000, 9, 0, 0, la, li, 3) == 2 && t[2].vis == 1, "a known one is found, not stored again");
    // a 16-item hold of which every record is live (never with 5 slots + 5 queued): the oldest still goes, no endless loop
    uint64_t all[HS_NORIG];
    uint32_t alli[HS_NORIG];
    for (int i = 0; i < HS_NORIG; i++) all[i] = t[i].a, alli[i] = t[i].id;
    int r0 = ring;
    c = hs_orig_put(t, &ring, 0x7200, 9, 1, 1, all, alli, HS_NORIG);
    CHECK(c == r0 && ring == (r0 + 1) % HS_NORIG, "all live: the ring's own (got %d, ring %d)", c, ring);
    // (s328 fix328e, review328e L3) an item let go in Link's hand while the hold lasts stays queued; once it leaves the hand or
    // the hold is over it is switched on (hs_back_tick)
    CHECK(hs_back_keep(true, 0.1f) && hs_back_keep(true, HS_HAND_NEAR), "busy end, Carry still in a slot, in his hand: kept in the queue");
    CHECK(!hs_back_keep(true, 0.8f) && !hs_back_keep(false, 0.1f), "left his hand (dropped during Mickey) / the hold over: switched on");
    uint64_t q[HS_NSLOT] = {0, 0x50, 0, 0, 0};
    CHECK(hs_back_slot(q, HS_NSLOT, 0x60, 0) == 0 && hs_back_slot(q, HS_NSLOT, 0x50, 1) == 1, "its own entry when free or already it");
    CHECK(hs_back_slot(q, HS_NSLOT, 0x60, 1) == 0, "slot 1 holds a re-queued item: the first free entry");
    uint64_t f[HS_NSLOT] = {1, 2, 3, 4, 5};
    CHECK(hs_back_slot(f, HS_NSLOT, 0x60, 3) == 3 && hs_back_slot(f, HS_NSLOT, 4, 1) == 3, "full: its own entry (oldest lost); a queued one found anywhere");
}

// (s328 fix328e, review328f T2) the 6-item case through hs_let's queue step (hs_back_put, HS_NBACK entries): 5 items in the
// slots (0x100 + k, id 10 + k) + 1 re-queued item (0x900, still in Link's hand) in entry 0
static uint64_t g_bk[HS_NBACK];
static uint32_t g_bi[HS_NBACK];
static int bk_n(uint64_t a) {
    int n = 0;
    for (int i = 0; i < HS_NBACK; i++) n += g_bk[i] == a;
    return n;
}
static void bk_fill(void) {
    memset(g_bk, 0, sizeof g_bk), memset(g_bi, 0, sizeof g_bi);
    g_bk[0] = 0x900, g_bi[0] = 99;
}
static void test_back6(void) {
    CHECK(HS_NBACK >= 2 * HS_NSLOT, "the queue holds 5 let go + 5 re-queued");
    bk_fill();
    int b = hs_back_put(g_bk, g_bi, HS_NBACK, 0x100, 10, 0, false);
    CHECK(b == -1 && bk_n(0x900) == 1 && bk_n(0x100) == 0, "a gone actor in slot 0: not queued, the re-queued item keeps entry 0 (got %d)", b);
    bk_fill();
    b = hs_back_put(g_bk, g_bi, HS_NBACK, 0x102, 12, 2, false);
    CHECK(b == -1 && bk_n(0x900) == 1 && bk_n(0x102) == 0, "refused by the bridge: not queued, nothing else touched");
    bk_fill();
    b = hs_back_put(g_bk, g_bi, HS_NBACK, 0x100, 10, 0, true);
    CHECK(b > 0 && g_bk[b] == 0x100 && g_bi[b] == 10 && bk_n(0x900) == 1, "let go from slot 0 while entry 0 is taken: another entry (%d)", b);
    bk_fill();   // the hold ends (hs_let_all): all 5 slots let go
    for (int k = 0; k < HS_NSLOT; k++) hs_back_put(g_bk, g_bi, HS_NBACK, 0x100 + (uint64_t)k, 10 + (uint32_t)k, k, true);
    int all = bk_n(0x900);
    for (int k = 0; k < HS_NSLOT; k++) all += bk_n(0x100 + (uint64_t)k);
    CHECK(all == 6, "hold end with 5 slots + 1 re-queued: all 6 queued once each (got %d)", all);
    bool ids = g_bi[0] == 99;
    for (int i = 0; i < HS_NBACK; i++)
        if (g_bk[i] >= 0x100 && g_bk[i] < 0x105) ids &= g_bi[i] == 10 + (uint32_t)(g_bk[i] - 0x100);
    CHECK(ids, "every entry keeps its own id");
    // the old 5-entry queue lost one here (review328f T2: the holdshow2 fairy case)
    uint64_t o[HS_NSLOT] = {0x900};
    uint32_t oi[HS_NSLOT] = {99};
    for (int k = 0; k < HS_NSLOT; k++) hs_back_put(o, oi, HS_NSLOT, 0x100 + (uint64_t)k, 10 + (uint32_t)k, k, true);
    int kept = 0;
    for (int k = 0; k < HS_NSLOT; k++) kept += o[k] == 0x900 || (o[k] >= 0x100 && o[k] < 0x105);
    CHECK(kept == 5, "(a 5-entry queue keeps only 5 of the 6: why HS_NBACK is 10; got %d)", kept);
}

int main(void) {
    test_back();
    test_back6();
    test_cap();
    test_held();
    test_latch();
    test_names();
    test_pick();
    test_pos();
    printf("holdshow_test: %d checks, %d failed\n", g_pass + g_fail, g_fail);
    return g_fail != 0;
}
