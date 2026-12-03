// Host test of tools/sora/driver/sora_totk_abilcmd.h (the pure part, SORA_AB_HOST) on top of sora_totk_magic.h's command
// menu (SORA_MG_HOST): the rows from the unlock flags, the Items slot / d-pad Left opening the page (LoK sk_open /
// slateleft), the page's keys and the pick (LoK sk_menu_tick), the start (choice taken -> one L tap, LoK slaterune), the
// use watch and the busy flag that rests the menu (verb_busy), and that with the key off the menu is exactly magic's.
// Build + run: sh tools/sora/hosttest/test_abilcmd.sh
#include <stdio.h>
#include <stdlib.h>

static int g_sfx_n;
static const char *g_sfx_last = "";
#define MG_SFX(name) (g_sfx_n++, g_sfx_last = (name))
#define SORA_MG_HOST
#include "../driver/sora_totk_magic.h"
#define SORA_AB_HOST
#include "../driver/sora_totk_abilcmd.h"

static int g_fail, g_n;
#define CHECK(c)                                                                     \
    do {                                                                             \
        g_n++;                                                                       \
        if (!(c)) g_fail++, printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #c);      \
    } while (0)

#define BIT(t) (1u << (t))
#define ALL6 (BIT(1) | BIT(2) | BIT(3) | BIT(4) | BIT(5) | BIT(6))

static int g_items_mode = 1;   // (s320 items) TOTK_SORA_ABILCMD_ITEMS for reset(); the old page tests run with 1
static void reset(int on, uint32_t unlocked) {
    MP.mp = 100, MP.mp_max = 100, MP.charge = 0, MP.charge_total = 0;
    M.cursor = 0, M.sub = -1, M.sub_cursor = 0, M.shortcut = false, M.dead = 0;
    g_mg_l = 1;
    memset(&ACP, 0, sizeof ACP);
    g_ac_on = on, g_ac_force = 0, g_ac_items = g_items_mode, g_ac_left = 1, g_ac_wait = 20, g_ac_start = 45, g_ac_v61 = 1;
    g_mg_items_open = on ? ac_items_open : NULL, g_mg_sub_tick = on ? ac_sub_tick : NULL;
    ACP.n = ac_rows_from(unlocked, ALL6, false, ACP.rows);
}
static int step(uint64_t press, uint64_t *left) {
    uint64_t p = press;
    int r = menu_tick(&p, press, 1.0f);
    if (left) *left = p;
    return r;
}
static SoraTotkAbility st_of(int cur, uint32_t use, int v1) {
    SoraTotkAbility s;
    memset(&s, 0, sizeof s);
    s.size = sizeof s, s.current = cur, s.requested = cur, s.in_use = use;
    for (int i = 0; i < 5; i++) s.verb[i] = 40;
    s.verb[1] = v1;
    return s;
}

static void test_rows(void) {
    int rows[AC_N];
    // the Sky Island start: Ultrahand only
    CHECK(ac_rows_from(BIT(1), ALL6, false, rows) == 1 && rows[0] == 0);
    // Ultrahand + Recall + Camera, in the wheel's order
    CHECK(ac_rows_from(BIT(1) | BIT(4) | BIT(6), ALL6, false, rows) == 3 && rows[0] == 0 && rows[1] == 3 && rows[2] == 5);
    // a flag GameData lacks: shown (logged by the glue); FORCE: all
    CHECK(ac_rows_from(0, ALL6 & ~BIT(3), false, rows) == 1 && rows[0] == 2);
    CHECK(ac_rows_from(0, ALL6, true, rows) == 6);
    CHECK(ac_rows_from(0, ALL6, false, rows) == 0);
    for (int i = 0; i < AC_N; i++) CHECK(AC_ROWS[i].type == i + 1);   // (the glue names a pick by AC_ROWS[type - 1])
}

static void test_off(void) {
    uint64_t left;
    reset(0, ALL6);
    // key off: Items greyed as in magic (error sound, A eaten), d-pad Left does nothing, no page
    CHECK(step(MG_DOWN, NULL) == -1 && step(MG_DOWN, NULL) == -1 && M.cursor == 2);
    g_sfx_n = 0;
    CHECK(step(MG_A, &left) == -1 && M.sub == -1 && !(left & MG_A) && g_sfx_n == 1 && !strcmp(g_sfx_last, "error"));
    g_sfx_n = 0;
    CHECK(step(MG_LEFT, NULL) == -1 && M.sub == -1 && M.cursor == 2 && g_sfx_n == 0);
    CHECK(ac_top_state() == 5);
}

static void test_page(void) {
    uint64_t left;
    reset(1, BIT(1) | BIT(2) | BIT(4));   // Ultrahand, Fuse, Recall
    CHECK(ac_top_state() == 0);
    // cursor on Attack: A stays TotK's
    CHECK(step(MG_A, &left) == -1 && (left & MG_A) && M.sub == -1);
    // Items + A: the page (A eaten), first row
    step(MG_DOWN, NULL), step(MG_DOWN, NULL);
    CHECK(step(MG_A, &left) == -1 && M.sub == AC_SUB && M.sub_cursor == 0 && !(left & MG_A));
    // Up wraps to the last row (Recall), Down back to the first
    CHECK(step(MG_UP, NULL) == -1 && M.sub_cursor == 2);
    CHECK(step(MG_DOWN, NULL) == -1 && M.sub_cursor == 0);
    // B: back to the Items row (eaten)
    CHECK(step(MG_B, &left) == -1 && M.sub == -1 && M.cursor == AC_TOP_SLOT && !(left & MG_B));
    // Right opens it too; A on Fuse picks: the menu closes on Attack, the pick is Fuse's type
    CHECK(step(MG_RIGHT, NULL) == -1 && M.sub == AC_SUB);
    step(MG_DOWN, NULL);
    CHECK(step(MG_A, &left) == -1 && ACP.pick == SORA_AB_FUSE && M.sub == -1 && M.cursor == 0 && !(left & MG_A));
    // the block while the page is open: d-pad, A, B (magic menu_block)
    reset(1, BIT(1));
    step(MG_LEFT, NULL);
    CHECK(M.sub == AC_SUB && ACP.via_left && ACP.ret == 0);
    uint64_t b = menu_block(0);
    CHECK((b & MG_DPAD) == MG_DPAD && (b & MG_A) && (b & MG_B));
    // d-pad Left on Magic opens it, Left closes back to Magic (LoK slateleft)
    reset(1, BIT(1));
    step(MG_DOWN, NULL);
    CHECK(step(MG_LEFT, NULL) == -1 && M.sub == AC_SUB && ACP.ret == 1);
    CHECK(step(MG_LEFT, NULL) == -1 && M.sub == -1 && M.cursor == 1);
    // TOTK_SORA_ABILCMD_LEFT=0: Left does nothing
    reset(1, BIT(1));
    g_ac_left = 0;
    CHECK(step(MG_LEFT, NULL) == -1 && M.sub == -1);
    // nothing unlocked: Items greyed (error), no page
    reset(1, 0);
    step(MG_DOWN, NULL), step(MG_DOWN, NULL);
    g_sfx_n = 0;
    CHECK(step(MG_A, NULL) == -1 && M.sub == -1 && !strcmp(g_sfx_last, "error") && ac_top_state() == 5);
    // an ability busy: greyed too; a pick on an open page refused
    reset(1, BIT(1));
    step(MG_RIGHT, NULL);
    ACP.blocked = true;
    g_sfx_n = 0;
    CHECK(step(MG_A, NULL) == -1 && ACP.pick == 0 && !strcmp(g_sfx_last, "error"));
    CHECK(ac_top_state() == 5);
    // the Magic page is untouched (sub 1)
    reset(1, BIT(1));
    step(MG_DOWN, NULL);
    CHECK(step(MG_A, NULL) == -1 && M.sub == 1);
    CHECK(step(MG_A, NULL) == SPELL_FIRE);
}

// (s320 items) the default: the page is d-pad Left's only (LoK slateleft); the Items slot is not this page's (greyed by
// magic: error sound, A eaten, as with the key off), d-pad Left still opens it from any row
static void test_left_only(void) {
    uint64_t left;
    g_items_mode = 0;
    reset(1, BIT(1) | BIT(2));
    step(MG_DOWN, NULL), step(MG_DOWN, NULL);
    CHECK(M.cursor == AC_TOP_SLOT);
    g_sfx_n = 0;
    CHECK(step(MG_A, &left) == -1 && M.sub == -1 && !(left & MG_A) && !strcmp(g_sfx_last, "error"));
    CHECK(step(MG_RIGHT, NULL) == -1 && M.sub == -1);
    CHECK(step(MG_LEFT, NULL) == -1 && M.sub == AC_SUB && ACP.via_left && ACP.ret == AC_TOP_SLOT);
    CHECK(step(MG_B, &left) == -1 && M.sub == -1 && M.cursor == AC_TOP_SLOT);
    reset(1, BIT(1));
    CHECK(step(MG_LEFT, NULL) == -1 && M.sub == AC_SUB && ACP.ret == 0);
    g_items_mode = 1;
}

static void test_start(void) {
    AcRun r;
    const char *ev;
    memset(&r, 0, sizeof r);
    g_ac_wait = 20, g_ac_start = 45, g_ac_v61 = 1;
    SoraTotkAbility s = st_of(0, 0, 40);
    // idle, nothing in use: not busy
    CHECK(ac_step(&r, &s, true, &ev) == 0 && r.phase == AC_IDLE && !ac_busy(&r, &s, true));
    // a pick: wait until the current field has it, then one tap
    ac_start(&r, SORA_AB_ULTRAHAND);
    CHECK(ac_step(&r, &s, true, &ev) == 0 && r.phase == AC_WAIT && !ac_busy(&r, &s, true));
    s = st_of(SORA_AB_ULTRAHAND, 0, 40);
    CHECK(ac_step(&r, &s, true, &ev) == 1 && r.phase == AC_TAPPED && r.taps == 1 && ev && r.timeouts == 0);
    // after the tap: busy at once (A / d-pad / L are TotK's), in use once the game says so
    CHECK(ac_busy(&r, &s, true));
    s = st_of(SORA_AB_ULTRAHAND, BIT(1), 61);
    CHECK(ac_step(&r, &s, true, &ev) == 0 && r.phase == AC_USE && r.starts == 1);
    for (int i = 0; i < 100; i++) ac_step(&r, &s, true, &ev);
    CHECK(r.phase == AC_USE && ac_busy(&r, &s, true));
    // let go: busy until AC_END_QUIET quiet updates
    s = st_of(SORA_AB_ULTRAHAND, 0, 40);
    for (int i = 0; i < AC_END_QUIET - 1; i++) ac_step(&r, &s, true, &ev);
    CHECK(r.phase == AC_USE && ac_busy(&r, &s, true));
    ac_step(&r, &s, true, &ev);
    CHECK(r.phase == AC_IDLE && r.ends == 1 && !ac_busy(&r, &s, true));
    // the choice never taken: the tap after g_ac_wait updates anyway (counted)
    memset(&r, 0, sizeof r);
    s = st_of(SORA_AB_ULTRAHAND, 0, 40);
    ac_start(&r, SORA_AB_RECALL);
    int taps = 0, k = 0;
    for (; k < 30 && !taps; k++) taps += ac_step(&r, &s, true, &ev);
    CHECK(taps == 1 && k == 20 && r.timeouts == 1);
    // no use after the tap: idle again after g_ac_start updates (not busy any more)
    for (int i = 0; i < 44; i++) ac_step(&r, &s, true, &ev);
    CHECK(r.phase == AC_TAPPED);
    ac_step(&r, &s, true, &ev);
    CHECK(r.phase == AC_IDLE && r.nostart == 1 && !ac_busy(&r, &s, true));
    // the player's own use (TotK's wheel): busy too
    s = st_of(SORA_AB_ULTRAHAND, BIT(1), 40);
    CHECK(ac_busy(&r, &s, true));
    ac_step(&r, &s, true, &ev);
    CHECK(r.phase == AC_USE);
    // TOTK_SORA_ABILCMD_V61=0: slot 1's verb 61 alone is not "in use"
    g_ac_v61 = 0;
    s = st_of(SORA_AB_ULTRAHAND, 0, 61);
    CHECK(!ac_in_use(&s, true));
    g_ac_v61 = 1;
    CHECK(ac_in_use(&s, true));
    // no read: never in use
    CHECK(!ac_in_use(&s, false));
}

// (s322 abilpick) murmur3_32 seed 0 (GameData's name / value hashes), for the CurrentSpecialPower table
static uint32_t mm3(const char *k) {
    uint32_t h = 0, n = (uint32_t)strlen(k), i = 0;
    for (; i + 4 <= n; i += 4) {
        uint32_t c = (uint32_t)(uint8_t)k[i] | (uint32_t)(uint8_t)k[i + 1] << 8 | (uint32_t)(uint8_t)k[i + 2] << 16 | (uint32_t)(uint8_t)k[i + 3] << 24;
        c *= 0xcc9e2d51u, c = c << 15 | c >> 17, c *= 0x1b873593u;
        h ^= c, h = h << 13 | h >> 19, h = h * 5 + 0xe6546b64u;
    }
    uint32_t c = 0;
    switch (n & 3) {
    case 3: c ^= (uint32_t)(uint8_t)k[i + 2] << 16; /* fallthrough */
    case 2: c ^= (uint32_t)(uint8_t)k[i + 1] << 8; /* fallthrough */
    case 1: c ^= (uint32_t)(uint8_t)k[i]; c *= 0xcc9e2d51u, c = c << 15 | c >> 17, c *= 0x1b873593u, h ^= c;
    }
    h ^= n, h ^= h >> 16, h *= 0x85ebca6bu, h ^= h >> 13, h *= 0xc2b2ae35u, h ^= h >> 16;
    return h;
}
static void test_gamedata(void) {
    static const char *const NAMES[SORA_AB_TYPES] = {"None", "UltraHand", "OneTouchBond", "CeilingClipper", "ReverseRecorder",
                                                     "AutoBuilder", "SheikahCamera", "Map", "Amiibo"};
    CHECK(mm3("PlayerStatus.CurrentSpecialPower") == AC_GD_HASH);
    CHECK(mm3("PlayerStatus.IsForceDisableUseSpecialPower") == 0x7152c6f4u);   // (the hash runtime/sora_ability_win.c uses)
    for (int t = 0; t < SORA_AB_TYPES; t++) CHECK(mm3(NAMES[t]) == AC_GD_VAL[t] && ac_gd_type(AC_GD_VAL[t]) == t);
    CHECK(ac_gd_type(0x12345678u) == -1);
    // the row types are the values' order (Ultrahand row = UltraHand value)
    for (int i = 0; i < AC_N; i++) CHECK(AC_ROWS[i].type >= 1 && AC_ROWS[i].type < SORA_AB_TYPES);
}
// (s322 abilpick TEST AID) TOTK_SORA_ABILCMD_TAPAFTER: no tap before n updates even when the game took the choice; 0 = as before
static void test_tapafter(void) {
    AcRun r;
    const char *ev;
    memset(&r, 0, sizeof r);
    SoraTotkAbility s = st_of(SORA_AB_ULTRAHAND, 0, 0);
    g_ac_tapafter = 5;
    ac_start(&r, SORA_AB_ULTRAHAND);
    int taps = 0, at = -1;
    for (int i = 1; i <= 10 && !taps; i++)
        if (ac_step(&r, &s, true, &ev)) taps++, at = i;
    CHECK(taps == 1 && at == 5 && r.timeouts == 0);
    g_ac_tapafter = 0;
    memset(&r, 0, sizeof r);
    ac_start(&r, SORA_AB_ULTRAHAND);
    CHECK(ac_step(&r, &s, true, &ev) == 1);
}

int main(void) {
    test_rows();
    test_off();
    test_page();
    test_left_only();
    test_start();
    test_gamedata();
    test_tapafter();
    printf("abilcmd host test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
