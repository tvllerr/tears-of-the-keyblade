// Host test of tools/sora/driver/sora_totk_netloot_core.h (s337 tloot: shared co-op loot, the pure parts) with Legend of Kairi's
// own loot core + wire (sw-a41 runtime/sora_net_loot.h without its glue, sora_net_proto.h) fed the way the co-op driver feeds
// them (Tears' names, places, folded Hashes, pool ids). No game, no net. Build + run: sh tools/sora/driver/netloot_test.sh
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "sora_totk_netloot_core.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { g_n++; if (!(c)) { g_fail++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static const float LINK[3] = {410.15f, 1639.11f, 1370.36f};   // (s336 probe lp6: Link on tk_enemy_1201)
static const float BODY[3] = {389.70f, 1640.86f, 1330.61f};   // (where the Soldier Construct's parts fell, lp6)

static void test_basics(void) {
    CHECK(tlt_on_from(NULL) == TLT_DEFAULT && tlt_on_from("") == TLT_DEFAULT, "unset = the compiled default");
    CHECK(TLT_DEFAULT == 0 || TLT_DEFAULT == 1, "a 0|1 default");
    CHECK(tlt_on_from("1") == 1 && tlt_on_from("0") == 0 && tlt_on_from("yes") == 1, "0|1 rule");
    CHECK(tlt_fold(0) == 0 && tlt_fold(~0ull) == 0, "no Hash / a spawned actor's all-ones: none (s336 lp2)");
    CHECK(tlt_fold(0x8b350f5d116175baull) == 0x9a547ae7u, "lp6's Item_Mushroom_P folds as the probe logged: %#x", tlt_fold(0x8b350f5d116175baull));
    CHECK(tlt_fold(0x65452309a2d8a71aull) == 0xc79d8413u, "lp6's placed Weapon_Sword_167");
    CHECK(tlt_fold(0x1234567812345678ull) == 1, "a fold of 0 is 1");
    // LoK's names, as Tears' actors are named (s336 probe)
    CHECK(lt_is_loot("Item_Enemy_130") && lt_is_loot("Weapon_Sword_167") && lt_is_loot("Item_Mushroom_P") && lt_is_loot("Item_Fruit_A"), "loot names");
    CHECK(!lt_is_loot("Obj_TreeSkyBroadleaf_A_L") && !lt_is_loot("Animal_Insect_H") && !lt_is_loot("Armor_Default_Upper"), "not loot");
    CHECK(lt_drop_class("Item_Enemy_166", false) && !lt_drop_class("Weapon_Sword_167", false) && lt_drop_class("Weapon_Sword_167", true),
          "plainly an enemy's: its parts always, a weapon only when it held it");
    CHECK(!lt_drop_class("Item_Fruit_A", false) && !lt_drop_class("Item_Mushroom_P", false), "a fruit near a death is not its drop");
    const float gear[3] = {410.35f, 1640.59f, 1370.30f};   // (lp6: Link's Weapon_Sword_070_Broken, 1.5 m from his feet, on his back)
    CHECK(lt_at_link(gear, LINK), "Link's own gear is in LoK's at-Link box (the pouch rule keeps such items his)");
}

// (review337b F2) weapons are left out: nothing is "held by it" in Tears, so a weapon is never an enemy's drop
static void test_no_weapons(void) {
    CHECK(!lt_drop_class("Weapon_Sword_167", false) && !lt_drop_class("Weapon_Shield_001", false) && !lt_drop_class("Weapon_Bow_001", false),
          "a weapon near a death is never its drop without a read of what it held (Tears passes held = false)");
    static LtDeath D[LT_DEATHS];
    memset(D, 0, sizeof D);
    int d = lt_death_start(D, LT_DEATHS, BODY, 0x1587ull, 0x5150u, LTD_REMOTE, 1000);
    CHECK(D[d].nheld == 0 && !lt_death_is_held(&D[d], 525), "a death watch holds no weapon");
}

// (review337b F1) our duplicate of a friend's kill's drop goes only when his drop (same enemy, same name) is made here
static void test_copy_here(void) {
    static LtList L;
    memset(&L, 0, sizeof L);
    uint32_t src = tlt_fold(0x072df14dcbd94549ull), ctr = 9;
    NetLootAdd w;
    memset(&w, 0, sizeof w);
    w.gid = lt_gid_next(1, &ctr), w.src = src, w.kind = NLK_DROP;   // (player 1's drop; we are player 2)
    snprintf(w.name, sizeof w.name, "Item_Enemy_130");
    CHECK(!tlt_copy_here(&L, src, "Item_Enemy_130", 2), "no ADD from the killer yet (slow / paused / full / lost): ours stays");
    int at = -1;
    lt_add(&L, &w, 1000, &at);
    CHECK(L.e[at].state == LTE_WAIT && !tlt_copy_here(&L, src, "Item_Enemy_130", 2), "his ADD here but the copy not made: ours stays");
    L.e[at].state = LTE_ASKED;
    CHECK(!tlt_copy_here(&L, src, "Item_Enemy_130", 2), "asked for, not made: ours stays");
    L.e[at].state = LTE_GONE;
    CHECK(!tlt_copy_here(&L, src, "Item_Enemy_130", 2), "the game could not make it: ours stays (no loss)");
    L.e[at].state = LTE_HERE;
    CHECK(tlt_copy_here(&L, src, "Item_Enemy_130", 2), "his copy is here: ours is the duplicate, removed");
    CHECK(!tlt_copy_here(&L, src, "Item_Enemy_166", 2), "another name of that kill: not this one's copy");
    CHECK(!tlt_copy_here(&L, src ^ 1, "Item_Enemy_130", 2), "the same name of another enemy: not this one's copy");
    CHECK(!tlt_copy_here(&L, src, "Item_Enemy_130", 1), "our own entry is never a friend's copy");
    CHECK(!tlt_copy_here(&L, 0, "Item_Enemy_130", 2) && !tlt_copy_here(&L, src, NULL, 2), "no enemy id / no name: nothing");
    L.e[at].w.kind = NLK_FELL;
    CHECK(!tlt_copy_here(&L, src, "Item_Enemy_130", 2), "only an enemy drop counts");
}

// (review337b F5) the pouch rule's item is JUDGED: no death watch takes it (LTS_OLD would, from the next look on)
static void test_pouch(void) {
    static LtSeen S[LT_SEEN];
    memset(S, 0, sizeof S);
    const float at_feet[3] = {LINK[0] + 0.3f, LINK[1], LINK[2]};
    int k = tlt_seen_pouch(S, LT_SEEN, 777, at_feet, 5000, 5000);
    CHECK(k >= 0 && S[k].id == 777 && S[k].st == LTS_JUDGED, "the pouch item is JUDGED");
    CHECK(lt_seen_find(S, LT_SEEN, 777) == k, "and found again next look");
    static LtDeath D[LT_DEATHS];
    memset(D, 0, sizeof D);
    lt_death_start(D, LT_DEATHS, LINK, 0x99ull, 0x7777u, LTD_REMOTE, 4000);
    CHECK(lt_death_match(D, LT_DEATHS, at_feet, 777, 5000, 5150) >= 0, "(why: LoK's match alone would take it as the friend's kill's drop)");
}

// (review337b F6) the one pending create: said once at 15 s, given up at 20 s (when the exe can cancel); the entry is asked again
static void test_ask(void) {
    CHECK(tlt_ask_due(1000, 1000 + 5000, true, false) == TLT_ASK_WAIT, "5 s: wait");
    CHECK(tlt_ask_due(1000, 1000 + TLT_ASK_WAIT_MS + 1, true, false) == TLT_ASK_SAY, "15 s: said once");
    CHECK(tlt_ask_due(1000, 1000 + TLT_ASK_WAIT_MS + 1, true, true) == TLT_ASK_WAIT, "said already: wait");
    CHECK(tlt_ask_due(1000, 1000 + TLT_ASK_GIVEUP_MS + 1, true, true) == TLT_ASK_GIVEUP, "20 s: given up");
    CHECK(tlt_ask_due(1000, 1000 + TLT_ASK_GIVEUP_MS + 1, false, true) == TLT_ASK_WAIT, "an exe with no cancel: the old wait");
    CHECK(tlt_ask_due(5000, 1000, true, false) == TLT_ASK_WAIT, "a clock behind the ask: wait");
    LtEnt e;
    memset(&e, 0, sizeof e);
    e.state = LTE_ASKED;
    tlt_ent_retry(&e, 100);
    CHECK(e.state == LTE_WAIT && e.tries == 1 && e.retry_at == 1100, "given up: asked again in 1 s");
    for (int i = 1; i < LT_MAKE_TRIES; i++) tlt_ent_retry(&e, 100);
    CHECK(e.state == LTE_GONE && e.tries == LT_MAKE_TRIES, "after LoK's tries: gone here (made again when Link comes back near)");
}

static void test_place(void) {
    NetLootAdd a;
    memset(&a, 0, sizeof a);
    a.pos[0] = 1, a.pos[1] = 2, a.pos[2] = 3;
    float p[3], y = tlt_place(&a, p);
    CHECK(p[0] == 1 && fabsf(p[1] - 2.2f) < 1e-5f && p[2] == 3 && y == 0, "no rotation on the wire (Tears sends none): upright 0.2 m above, yaw 0");
    float m[12] = {0, 0, 1, 0, 0, 1, 0, 0, -1, 0, 0, 0};   // (row 0 = (cos 90, 0, sin 90): yaw 90 degrees)
    lt_rot_pack(m, a.rot);
    y = tlt_place(&a, p);
    CHECK(fabsf(y - 1.5707963f) < 1e-3f && fabsf(p[1] - 2.02f) < 1e-5f, "a rotation's yaw (%f), 0.02 m above", y);
    int16_t skew[9] = {32767, 32767, 0, 0, 0, 0, 0, 0, 0};
    memcpy(a.rot, skew, sizeof skew);
    y = tlt_place(&a, p);
    CHECK(y == 0 && fabsf(p[1] - 2.2f) < 1e-5f, "a skewed one is no rotation (LoK lt_rot_fix)");
}

static void test_shadow(void) {
    static TltShadow S;
    static LtList L;
    memset(&S, 0, sizeof S), memset(&L, 0, sizeof L);
    uint64_t a = 0;
    uint32_t id = 0;
    tlt_sh_set(&S, 0x01000001u, 0x15e94fdc0ull, 1011);
    CHECK(tlt_sh_get(&S, 0x01000001u, &a, &id) && a == 0x15e94fdc0ull && id == 1011, "kept by gid");
    tlt_sh_set(&S, 0x01000001u, 0x2000, 7);
    CHECK(S.n == 1 && tlt_sh_get(&S, 0x01000001u, &a, &id) && a == 0x2000 && id == 7, "set again = moved, not doubled");
    CHECK(!tlt_sh_get(&S, 0x01000002u, &a, &id) && !tlt_sh_get(&S, 0, &a, &id), "unknown gid / gid 0");
    tlt_sh_set(&S, 0, 1, 1);
    CHECK(S.n == 1, "gid 0 never kept");
    NetLootAdd w;
    memset(&w, 0, sizeof w);
    w.gid = 0x01000002u, w.kind = NLK_DROP;
    snprintf(w.name, sizeof w.name, "Item_Enemy_130");
    int at = -1;
    CHECK(lt_add(&L, &w, 1000, &at) == LTR_NEW, "on LoK's list");
    tlt_sh_set(&S, 0x01000002u, 0x3000, 9);
    tlt_sh_prune(&S, &L);
    CHECK(S.n == 1 && tlt_sh_get(&S, 0x01000002u, &a, &id), "prune keeps what the list has, drops the rest");
    lt_take(&L, 0x01000002u, NULL);
    tlt_sh_prune(&S, &L);
    CHECK(S.n == 0, "taken off the list = off the shadow");
    for (int i = 0; i < TLT_SH_N + 5; i++) tlt_sh_set(&S, 0x02000000u + (uint32_t)i + 1, 0x4000, (uint32_t)i);
    CHECK(S.n == TLT_SH_N, "full: never past its size (%d)", S.n);
}

// LoK's death rules with Tears' inputs: A's kill = A keeps its drops; B (a friend's NET_EDMG kill peeked) removes its own
static void test_death_rules(void) {
    uint32_t hid = tlt_fold(0x072df14dcbd94549ull);
    uint64_t now = 100000;
    CHECK(lt_death_kind(hid, now, 0, 1, true, (int64_t)now - 300) == LTD_OWN, "A: its own fresh kill on the kill list = ours");
    CHECK(lt_death_kind(hid, now, 0, 0, false, 0) == LTD_OWN, "A: nobody's kill known = ours");
    CHECK(lt_death_kind(hid, now, now - 800, 2, true, (int64_t)now - 800) == LTD_REMOTE, "B: the friend's EDMG kill 0.8 s ago = his");
    CHECK(lt_death_kind(hid, now, 0, 1, true, (int64_t)now - 60000) == LTD_OLD, "our kill a minute ago seen dying again = a reload's re-kill");
    CHECK(lt_death_kind(0, now, now, 2, true, (int64_t)now) == LTD_OWN, "a spawned enemy (no Hash) lives in one game only: its drops are that game's");
    CHECK(lt_remote_keeps(true, false, false) && !lt_remote_keeps(true, true, false) && lt_remote_keeps(false, false, false),
          "a friend whose game does not share leaves ours ours");
    static LtDeath D[LT_DEATHS];
    memset(D, 0, sizeof D);
    int d = lt_death_start(D, LT_DEATHS, BODY, 0x158754250ull, hid, LTD_REMOTE, now);
    lt_death_before(&D[d], 401);        // (Link's gear lay near it before: Armor / Weapon_Sword_070_Broken)
    lt_death_held_add(&D[d], 525);      // (LoK's rule for a read weapon; Tears adds none since review337b F2)
    const float part[3] = {BODY[0] + 0.01f, BODY[1], BODY[2]}, far[3] = {BODY[0] + 9.0f, BODY[1], BODY[2]};
    CHECK(lt_death_match(D, LT_DEATHS, part, 1004, now + 3200, now + 3200) == d, "Item_Enemy_130 at +3.2 s at the body (lp6): its drop");
    CHECK(lt_death_match(D, LT_DEATHS, far, 1005, now + 3200, now + 3200) < 0, "9 m away: not near the death");
    CHECK(lt_death_match(D, LT_DEATHS, part, 401, 0, now + 500) < 0, "what lay there before: never its drop");
    CHECK(lt_death_match(D, LT_DEATHS, part, 525, now - 5000, now + 100) == d, "what it held: its, even though seen before the death");
    CHECK(lt_death_match(D, LT_DEATHS, part, 1006, now + 3200, now + LT_DEATH_MS + 1) < 0, "the watch ends after 10 s");
    CHECK(lt_catch_rule(true, false, false, now, now) == LTC_REMOVE, "a fresh friend's kill: ours are duplicates");
}

// the room's list as two games' copies of it: A's drop -> B's list, B picks it up -> A's TAKE, the tie
static void test_list_and_wire(void) {
    static LtList A, B;
    memset(&A, 0, sizeof A), memset(&B, 0, sizeof B);
    uint32_t ctr = 5;
    NetLootAdd w;
    memset(&w, 0, sizeof w);
    w.gid = lt_gid_next(1, &ctr), w.src = tlt_fold(0x072df14dcbd94549ull), w.kind = NLK_DROP;
    snprintf(w.name, sizeof w.name, "Item_Enemy_130");
    memcpy(w.pos, BODY, sizeof w.pos);
    CHECK(lt_gid_origin(w.gid) == 1 && (w.gid & 0xffffff) == 6, "gid = player 1 + its counter");
    int at = -1;
    CHECK(lt_add(&A, &w, 1000, &at) == LTR_NEW, "A: ours on the list");
    static uint8_t buf[NET_PKT_MAX];
    static NetLootMsg m;
    int n = net_pack_loot_add(1, 7, &w, 1, buf, (int)sizeof buf);
    uint8_t pl = 0;
    uint16_t sq = 0;
    CHECK(n > 0 && net_unpack_loot(buf, n, &pl, &sq, &m) && m.op == NLO_ADD && m.n == 1 && pl == 1 && sq == 7, "the ADD on the wire");
    CHECK(!strcmp(m.add[0].name, "Item_Enemy_130") && m.add[0].gid == w.gid && m.add[0].src == w.src && fabsf(m.add[0].pos[2] - BODY[2]) < 1e-3f,
          "name, gid, its enemy's folded id and the place come through as they are");
    CHECK(lt_add(&B, &m.add[0], 1100, &at) == LTR_NEW && lt_add(&B, &m.add[0], 1200, &at) == LTR_DUP, "B: on its list once");
    CHECK(lt_has_src(&B, w.src) && lt_has_src_below(&B, w.src, 2, 1300), "B (player 2) sees a lower id's drops of that enemy");
    CHECK(lt_tie(2, 1, true) == LTT_RETRACT_OURS && lt_tie(1, 2, true) == LTT_DELAY_THEIRS && lt_tie(2, 1, false) == LTT_NONE, "the tie: the lower id keeps");
    // B picks up its copy: gone with Link within 4 m
    CHECK(lt_pick(false, false, 1.0f, false) == LTP_PICKED && lt_pick(false, false, 50.0f * 50.0f, false) == LTP_GONE && lt_pick(true, false, 1.0f, false) == LTP_THERE,
          "picked = gone near Link; gone far = unloaded; alive = still there");
    CHECK(lt_pick(false, false, 1.0f, true) == LTP_GONE, "gone right after a warp / load: not a pickup");
    CHECK(lt_take(&B, w.gid, NULL) && B.n == 0, "B: off its list (TAKE sent)");
    n = net_pack_loot_take(2, 8, &w.gid, 1, buf, (int)sizeof buf);
    CHECK(n > 0 && net_unpack_loot(buf, n, &pl, &sq, &m) && m.op == NLO_TAKE && m.n == 1 && m.gid[0] == w.gid, "the TAKE on the wire");
    LtEnt e;
    CHECK(lt_take(&A, m.gid[0], &e) && !strcmp(e.w.name, "Item_Enemy_130") && A.n == 0, "A: the real one goes too");
    CHECK(lt_add(&A, &w, 2000, &at) == LTR_TOMB, "a late ADD of a taken gid is dropped");
}

// map items: the folded Hash on the wire, his name must be our actor's
static void test_map(void) {
    static LtMapList M;
    memset(&M, 0, sizeof M);
    uint32_t hid = tlt_fold(0x8b350f5d116175baull);
    NetLootMap mm = {.hid = hid};
    snprintf(mm.name, sizeof mm.name, "Item_Mushroom_P");
    static uint8_t buf[NET_PKT_MAX];
    static NetLootMsg m;
    uint8_t pl = 0;
    uint16_t sq = 0;
    int n = net_pack_loot_map(1, 9, &mm, 1, buf, (int)sizeof buf);
    CHECK(n > 0 && net_unpack_loot(buf, n, &pl, &sq, &m) && m.op == NLO_MAPTAKE && m.map[0].hid == hid && !strcmp(m.map[0].name, "Item_Mushroom_P"), "MAPTAKE on the wire");
    CHECK(lt_map_add(&M, hid, 1, m.map[0].name) == 1 && lt_map_add(&M, hid, 1, m.map[0].name) == 0, "listed once");
    CHECK(lt_map_add(&M, tlt_fold(~0ull), 1, "Item_Enemy_130") == -1, "a spawned item (no Hash) is never a map item");
    int mi = lt_map_find(&M, hid);
    CHECK(lt_map_flag_check(&M, mi, "Item_Mushroom_P") == 1 && lt_map_flag_check(&M, mi, "Item_Mushroom_P") == 0, "our actor of that id has his name: taken out once");
    lt_map_add(&M, 0x1234u, 1, "Item_Fruit_A");
    mi = lt_map_find(&M, 0x1234u);
    CHECK(lt_map_flag_check(&M, mi, "Weapon_Sword_167") == -2 && lt_map_flag_check(&M, mi, "Weapon_Sword_167") == -1, "another name: refused for good");
    CHECK(lt_map_picked(false, false, 2.0f * 2.0f, false) && !lt_map_picked(false, false, 10.0f * 10.0f, false) && !lt_map_picked(true, false, 0, false),
          "a map item gone with Link within 3.5 m = picked up here");
}

int main(void) {
    test_basics();
    test_no_weapons();
    test_copy_here();
    test_pouch();
    test_ask();
    test_place();
    test_shadow();
    test_death_rules();
    test_list_and_wire();
    test_map();
    printf("netloot_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail != 0;
}
