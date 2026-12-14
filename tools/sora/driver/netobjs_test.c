// Host test of tools/sora/driver/sora_totk_netobjs_core.h (s336 tobjs: shared broken world objects, the pure parts) with LoK's own
// broken list + wire (sw-a41 runtime/sora_net_objs_core.h, sora_net_proto.h) as the co-op driver uses them. No game, no net.
// Build + run: sh tools/sora/driver/netobjs_test.sh
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "sora_totk_netobjs_core.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { g_n++; if (!(c)) { g_fail++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static NoWorld W;        // (the room's list: LoK's NOB.world)
static TobWatchList WL;  // (the watched objects)

// a made-up object: Hash, place
#define CRATE_H 0x072df14dcbd94549ull   // (a real-looking u64: folds to 0xccf4b404, S324 TCOOP03's Construct example)
static const float LINK[3] = {100.0f, 10.0f, 200.0f};

// one scan of tob_frame's: the object listed (or not) at now; -> 1 = a friend's break applied here this scan
static int scan(uint64_t now, bool listed, uint64_t full, const float pos[3], int32_t life) {
    for (int i = 0; i < WL.n; i++) WL.w[i].seen_now = false;
    if (!listed) return 0;
    TobWatch *e = tob_see(&WL, 0x7000, 5, full, 'b', pos, life, "Kibako_Test", LINK, now);
    if (!e || !e->h || life <= 0) return 0;
    return tob_due(e, &W, now) >= 0;
}

static void test_basics(void) {
    CHECK(tob_on_from(NULL) == TOB_DEFAULT && tob_on_from("") == TOB_DEFAULT && TOB_DEFAULT == 1, "default ON since the s336 lab PASS");
    CHECK(tob_on_from("1") == 1 && tob_on_from("0") == 0 && tob_on_from("yes") == 1, "0|1 rule");
    CHECK(tob_fold(0) == 0, "no Hash: none");
    CHECK(tob_fold(CRATE_H) == 0xccf4b404u, "lo ^ hi (te_fold): %#x", tob_fold(CRATE_H));
    CHECK(tob_fold(0x1234567812345678ull) == 1, "a fold of 0 is 1");
    CHECK(tob_fold(0xffffffffffffffffull) == 0, "all-ones (a spawned trunk, s336 lab r1): none, never told");
    CHECK(tob_wire_kind('b') == NOK_BREAK && tob_wire_kind('k') == NOK_BREAK && tob_wire_kind('t') == NOK_TREE, "shared kinds");
    CHECK(!tob_wire_kind('x') && !tob_wire_kind('s') && !tob_wire_kind(0), "barrels / switches never shared");
}

// LoK's wire carries Tears' values as they are (metres, a folded id, a fall)
static void test_wire(void) {
    NwEnt w = {.h = tob_fold(CRATE_H), .kind = NOK_TREE, .pos = {-4123.5f, -812.25f, 3001.0f}};
    no_dir_enc(3.0f, -4.0f, w.dir);
    NetObjEv e = {.op = NOE_BREAK, .kind = w.kind, .h = w.h, .pos = {w.pos[0], w.pos[1], w.pos[2]}, .dir = {w.dir[0], w.dir[1]}}, r;
    uint8_t b[NET_OBJEV_LEN];
    int n = net_pack_objev(2, 77, &e, b, (int)sizeof b);
    uint8_t pl = 0;
    uint16_t sq = 0;
    CHECK(n == NET_OBJEV_LEN && net_unpack_objev(b, n, &pl, &sq, &r), "packs + unpacks");
    CHECK(r.h == 0xccf4b404u && r.kind == NOK_TREE && r.op == NOE_BREAK && pl == 2 && sq == 77, "id / kind / op");
    CHECK(r.pos[0] == -4123.5f && r.pos[1] == -812.25f && r.pos[2] == 3001.0f, "a Depths place");
    CHECK(r.dir[0] == 76 && r.dir[1] == -102, "fall %d %d", r.dir[0], r.dir[1]);
    NetObjEv bad = e;
    bad.kind = 3;
    CHECK(net_pack_objev(2, 1, &bad, b, (int)sizeof b) < 0, "a kind LoK does not know is refused (barrels never go)");
}

// A4: a friend's break told twice (his BREAK + a TOLD re-tell) is applied once while it breaks; LoK's enforce tries again only
// if it still stands after 1 s
static void test_told_twice(void) {
    nw_clear(&W), memset(&WL, 0, sizeof WL);
    const float at[3] = {101.0f, 10.0f, 201.0f};
    NwEnt w = {.h = tob_fold(CRATE_H), .kind = NOK_BREAK, .pos = {101.2f, 10.0f, 201.1f}};
    CHECK(nw_add(&W, &w, 1000) == 1, "his BREAK: on the list");
    CHECK(nw_add(&W, &w, 1100) == 0 && W.n == 1, "the re-tell: already on it");
    int applied = scan(1000, true, CRATE_H, at, 40);
    applied += scan(1250, true, CRATE_H, at, 40);   // (the queued hit lands next update: still listed, life not yet 0)
    applied += scan(1500, true, CRATE_H, at, 0);    // (life 0: breaking)
    applied += scan(1750, false, CRATE_H, at, 0);   // (gone)
    applied += scan(5000, false, CRATE_H, at, 0);
    CHECK(applied == 1, "told twice, applied once: %d", applied);
    // one that still stands: LoK's enforce = again after 1 s
    memset(&WL, 0, sizeof WL);
    int k = 0;
    for (uint64_t t = 10000; t < 12100; t += 250) k += scan(t, true, CRATE_H, at, 40);
    CHECK(k == 3, "still standing: tried at 0, 1 and 2 s (LoK NO_ENFORCE_MS): %d", k);
}

// A4: an object that loads later (Link far, then near) is broken then
static void test_loads_later(void) {
    nw_clear(&W), memset(&WL, 0, sizeof WL);
    const float at[3] = {500.0f, 30.0f, -40.0f};
    NwEnt w = {.h = tob_fold(CRATE_H), .kind = NOK_BREAK, .pos = {500.0f, 30.0f, -40.0f}};
    nw_add(&W, &w, 1000);
    int applied = 0;
    for (uint64_t t = 1000; t < 60000; t += 250) applied += scan(t, false, CRATE_H, at, 40);
    CHECK(applied == 0, "not loaded: nothing");
    applied += scan(60000, true, CRATE_H, at, 40);
    CHECK(applied == 1, "listed at last: broken then");
    // the same id elsewhere (another object here of that id, 20 m off): left alone
    memset(&WL, 0, sizeof WL);
    const float far[3] = {520.0f, 30.0f, -40.0f};
    TobWatch *e = tob_see(&WL, 0x7100, 9, CRATE_H, 'b', far, 40, "Kibako_Test", LINK, 70000);
    CHECK(tob_due(e, &W, 70000) == -2, "his place 20 m off: not it");
    CHECK(tob_due(e, &W, 70100) == -1, "and not asked again within 1 s");
    // a spawned object (Hash 0): never on the list
    TobWatch *s = tob_see(&WL, 0x7200, 1, 0, 'k', at, 12, "Obj_Trunk", LINK, 70000);
    CHECK(s && s->h == 0 && tob_due(s, &W, 70000) == -1, "Hash 0: local only");
}

// A3: our break (LoK no_broke + Tears' tree wait / trunk geometry)
static void test_our_break(void) {
    CHECK(no_broke(false, false, 3.0f, 1.0f, false), "a crate gone 3 m away, Link still: ours");
    CHECK(!no_broke(false, false, 20.0f, 1.0f, false) && !no_broke(false, false, 3.0f, 12.0f, false) && !no_broke(true, false, 3.0f, 1.0f, false),
          "far / Link travelled / loading: not ours");
    CHECK(!no_broke(false, true, 3.0f, 1.0f, false) && no_broke(false, true, 3.0f, 1.0f, true), "a tree needs its trunk");
    float foot[3] = {0, 0, 0}, ax[3] = {1, 0, 0}, fall[2] = {0, 0};
    float log1[3] = {4.0f, 0.6f, 0.3f};
    CHECK(tob_trunk_at_foot(foot, log1, ax, true, fall) && fall[0] == 4.0f && fall[1] == 0.3f, "the log beside its stump, fall +x");
    float log2[3] = {4.0f, 0.6f, 5.0f};
    CHECK(!tob_trunk_at_foot(foot, log2, ax, true, fall), "a log 5 m off the foot's line: another tree's");
    float up[3] = {0, 1, 0}, log3[3] = {-3.0f, 0.5f, 0.0f};
    CHECK(!tob_trunk_at_foot(foot, log3, up, true, fall), "a standing log 3 m away: not at its foot");
    CHECK(tob_trunk_at_foot(foot, log3, ax, false, fall) && fall[0] == -3.0f, "axis not read: within 8 m");
    TobWatch t = {.kind = 't'}, b = {.kind = 'b'};
    CHECK(tob_judge_now(&b, false, 5000) == 1, "a crate: judged at once");
    CHECK(tob_judge_now(&t, false, 5000) == 0 && tob_judge_now(&t, false, 6000) == 0 && tob_judge_now(&t, false, 6500) == 1,
          "a tree with no trunk yet: waits 1.5 s");
    TobWatch t2 = {.kind = 't'};
    CHECK(tob_judge_now(&t2, true, 5000) == 1, "a tree with its trunk: at once");
}

// A6: LoK's late-joiner re-tell (nw_rotate) walks the list; nothing in Tears' part clears it but the room's end (LoK: a Blood
// Moon keeps it, so a respawned object is broken again: the s336 finding)
static void test_retell(void) {
    nw_clear(&W);
    for (uint32_t i = 1; i <= 3; i++) {
        NwEnt w = {.h = i * 7919u, .kind = NOK_BREAK, .pos = {(float)i, 0, 0}};
        CHECK(nw_add(&W, &w, 1000 + i) == 1, "added");
    }
    CHECK(!nw_rotate(&W, 1003 + 4000), "not within 3 x 1.5 s of the last break");
    const NwEnt *r1 = nw_rotate(&W, 1003 + 4500), *r2 = nw_rotate(&W, 1003 + 6000), *r3 = nw_rotate(&W, 1003 + 7500), *r4 = nw_rotate(&W, 1003 + 9000);
    CHECK(r1 && r2 && r3 && r4 && r1->h != r2->h && r2->h != r3->h && r4->h == r1->h, "one entry each 1.5 s, in turn");
    // a respawned object on the list (same id, same place) is due again: broken again (LoK's rule kept)
    memset(&WL, 0, sizeof WL);
    const float at[3] = {1.0f, 0, 0};
    TobWatch *e = tob_see(&WL, 0x7300, 2, 7919u, 'b', at, 40, "Kibako_Test", LINK, 50000);
    CHECK(e && e->h == 7919u && tob_due(e, &W, 50000) == 0, "respawned: broken again (finding)");
}

// review336n O1: a save reload / Continue at the same spot tells nothing (LoK forgets its near list on a load and keys it by
// HashId). Mirrors tob_scan's gone pass: not listed now, not the same id listed again, judged by no_broke (dead, Link close).
static int gone_told(uint64_t now) {
    int told = 0;
    for (int i = 0; i < WL.n; i++) {
        TobWatch *e = &WL.w[i];
        if (e->seen_now) continue;
        if (tob_seen_again(&WL, e)) { WL.w[i--] = WL.w[--WL.n]; continue; }
        if (e->h && tob_judge_now(e, false, now) && no_broke(false, false, tob_d3(LINK, e->pos), tob_d3(LINK, e->link_at), false)) told++;
        WL.w[i--] = WL.w[--WL.n];
    }
    return told;
}
static void see_all(uint64_t base, uint64_t now) {   // (a crate + a pot + ore 2-6 m from Link, as actors base+1..3)
    static const uint64_t H[3] = {CRATE_H, 0x1111222233334444ull, 0x5555666677778888ull};
    for (int i = 0; i < WL.n; i++) WL.w[i].seen_now = false;
    for (int k = 0; k < 3; k++) {
        float at[3] = {LINK[0] + 2.0f * (k + 1), LINK[1], LINK[2]};
        tob_see(&WL, base + k + 1, (uint32_t)(base + k), H[k], 'b', at, 10, "Kibako_Test", LINK, now);
    }
}
static void test_reload(void) {
    memset(&WL, 0, sizeof WL);
    see_all(0x7000, 1000);
    WL.n = 0;   // (tob_light on the load: forgotten)
    see_all(0x9000, 9000);
    CHECK(WL.n == 3 && gone_told(9250) == 0, "save reload at the same spot, load seen: nothing told");
    memset(&WL, 0, sizeof WL);
    see_all(0x7000, 1000);
    see_all(0x9000, 9000);   // (the load was missed: old actors gone, the same Hashes as new actors)
    CHECK(WL.n == 6 && gone_told(9250) == 0 && WL.n == 3, "load missed: the same ids listed again: old entries dropped, nothing told");
    memset(&WL, 0, sizeof WL);
    see_all(0x7000, 1000);
    for (int i = 0; i < WL.n; i++) WL.w[i].seen_now = false;
    CHECK(gone_told(1250) == 3, "control: really gone beside Link = told (our break)");
    memset(&WL, 0, sizeof WL);
    const float at[3] = {LINK[0] + 1, LINK[1], LINK[2]};
    TobWatch *e = tob_see(&WL, 0x7400, 3, CRATE_H, 'b', at, 10, "Kibako_Test", LINK, 1000);
    e->enforce_ms = 5000;
    e = tob_see(&WL, 0x7400, 3, 0x1111222233334444ull, 'b', at, 10, "Kibako_Test", LINK, 2000);
    CHECK(WL.n == 1 && e->full == 0x1111222233334444ull && e->h == tob_fold(0x1111222233334444ull) && !e->enforce_ms,
          "a reused (actor, id) with another Hash: a new object (Hash read each scan)");
    TobWatch z1 = {.h = 0, .seen_now = false}, z2 = {.h = 0, .seen_now = true};
    TobWatchList Z = {0};
    Z.w[0] = z1, Z.w[1] = z2, Z.n = 2;
    CHECK(!tob_seen_again(&Z, &Z.w[0]), "no Hash: never 'the same object'");
}

int main(void) {
    test_basics();
    test_wire();
    test_told_twice();
    test_loads_later();
    test_our_break();
    test_retell();
    test_reload();
    printf("netobjs_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail != 0;
}
