// Host test of tools/sora/driver/sora_totk_items.h (the pure part, SORA_IT_HOST) on top of sora_totk_magic.h's command
// menu (SORA_MG_HOST) and sora_totk_abilcmd.h (SORA_AB_HOST, for the d-pad Left chain): LoK's dish -> KH2 item rule
// (ki_pick), the pouch read / the removal on an in-memory Pouch.Food.Content (StockNum - 1; the last one empties the
// entry and moves the later ones up, every member), the rows (one per name, counts, the eaten-here tally), the titles
// (bake names / "Dish A-01" without them), the page's keys (Items slot opens it, A uses, B / Left back, no use at 0
// life, the menu dead after a use), d-pad Left going on to abilcmd's page, and that with the key off the menu is as before.
// Build + run: sh tools/sora/hosttest/test_items.sh
#include <stdio.h>
#include <stdlib.h>

static int g_sfx_n;
static const char *g_sfx_last = "";
#define MG_SFX(name) (g_sfx_n++, g_sfx_last = (name))
#define SORA_MG_HOST
#include "../driver/sora_totk_magic.h"
#define SORA_AB_HOST
#include "../driver/sora_totk_abilcmd.h"
#define SORA_IT_HOST
#include "../driver/sora_totk_items.h"

static int g_fail, g_n;
#define CHECK(c)                                                                     \
    do {                                                                             \
        g_n++;                                                                       \
        if (!(c)) g_fail++, printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #c);      \
    } while (0)

// the tally's process-environment copy: none on the host
static void it_eat_save(void) {}
static void it_eat_load(void) { EAT.loaded = true; }

// ---- an in-memory Pouch.Food.Content
static char P_name[IT_POUCH][64], P_mat[IT_POUCH * IT_MATS][64];
static int32_t P_int[IM_N][IT_POUCH];
static int P_writes, P_refuse_at = -1;
static bool h_geti(int m, int i, int32_t *v) { if (i < 0 || i >= IT_POUCH || m == IM_NAME || m == IM_MAT) return false; *v = P_int[m][i]; return true; }
static bool h_seti(int m, int i, int32_t v) {
    if (i < 0 || i >= IT_POUCH || m == IM_NAME || m == IM_MAT || P_writes++ == P_refuse_at) return false;
    P_int[m][i] = v;
    return true;
}
static bool h_gets(int m, int i, char out[64]) {
    if (m == IM_NAME && i >= 0 && i < IT_POUCH) { memcpy(out, P_name[i], 64); return true; }
    if (m == IM_MAT && i >= 0 && i < IT_POUCH * IT_MATS) { memcpy(out, P_mat[i], 64); return true; }
    return false;
}
static bool h_sets(int m, int i, const char *s) {
    if (P_writes++ == P_refuse_at) return false;
    char *d = m == IM_NAME && i >= 0 && i < IT_POUCH ? P_name[i] : m == IM_MAT && i >= 0 && i < IT_POUCH * IT_MATS ? P_mat[i] : NULL;
    if (!d) return false;
    memset(d, 0, 64), snprintf(d, 64, "%s", s);
    return true;
}
static ItIO IO = {h_geti, h_seti, h_gets, h_sets, true};
static void p_clear(void) {
    memset(P_name, 0, sizeof P_name), memset(P_mat, 0, sizeof P_mat);
    for (int m = 0; m < IM_N; m++)
        for (int i = 0; i < IT_POUCH; i++) P_int[m][i] = m == IM_ETYPE ? (int32_t)IT_NONE_TYPE : -1;
    P_writes = 0, P_refuse_at = -1;
}
static void p_set(int i, const char *nm, int stock, int life, uint32_t type, int lvl) {
    snprintf(P_name[i], 64, "%s", nm);
    P_int[IM_STOCK][i] = stock, P_int[IM_LIFE][i] = life, P_int[IM_PRICE][i] = 10 * (i + 1), P_int[IM_ETYPE][i] = (int32_t)type;
    P_int[IM_ELEVEL][i] = lvl, P_int[IM_ETIME][i] = type == IT_NONE_TYPE ? -1 : 100 + i;
    for (int k = 0; k < IT_MATS; k++) snprintf(P_mat[i * IT_MATS + k], 64, "Mat_%d_%d", i, k);
}
#define FX 0xa9384c6cu   // an effect (AttackUp's live value)
// the it_sky save copy's six dishes (recon/s320: the same values)
static void p_sky(void) {
    p_clear();
    p_set(0, "Item_Cook_A_01", 3, 8, IT_NONE_TYPE, -1);
    p_set(1, "Item_Cook_B_01", 1, 20, IT_NONE_TYPE, -1);
    p_set(2, "Item_Cook_D_01", 1, 36, IT_NONE_TYPE, -1);
    p_set(3, "Item_Cook_C_17_StaminaRecover", 1, 0, 0xe9a30056u, 2);
    p_set(4, "Item_Cook_A_02", 2, 12, FX, 1);
    p_set(5, "Item_Cook_E_01", 1, 80, IT_NONE_TYPE, -1);
}
static ItSlot SL[IT_POUCH];
static void scan(void) { it_build(SL, it_read(&IO, SL, IT_POUCH)); }
static int g_life = 12;
static int life_fn(void) { return g_life; }
static void names(bool on) {
    static const char *const N[KI_N] = {"", "Potion", "Hi-Potion", "Mega-Potion", "Ether", "Mega-Ether", "Elixir", "Megalixir", "Drive Recovery", "High Drive Recovery"};
    for (int i = 0; i < KI_N; i++) snprintf(g_ki_name[i], sizeof g_ki_name[i], "%s", on ? N[i] : "");
}
static void reset(int items_on, int ab_on, int ab_items) {
    MP.mp = 100, MP.mp_max = 100, MP.charge = 0, MP.charge_total = 0;
    M.cursor = 0, M.sub = -1, M.sub_cursor = 0, M.shortcut = false, M.dead = 0;
    memset(&ACP, 0, sizeof ACP);
    g_ac_on = ab_on, g_ac_force = 0, g_ac_items = ab_items, g_ac_left = 1;
    ACP.n = ac_rows_from(1u << 1, 0x7e, false, ACP.rows);
    g_mg_items_open = ab_on ? ac_items_open : NULL, g_mg_sub_tick = ab_on ? ac_sub_tick : NULL;
    g_it_on = items_on, g_kh2item = 1, g_it_log = 0, g_life = 12, g_it_life = life_fn;
    memset(&IT, 0, sizeof IT), IT.pending = -1;
    memset(&EAT, 0, sizeof EAT);
    if (items_on) {   // (items_init's chain)
        g_it_prev_open = g_mg_items_open, g_it_prev_sub = g_mg_sub_tick;
        g_mg_items_open = it_items_open, g_mg_sub_tick = it_sub_tick;
    }
    names(true);
    p_sky();
    scan();
}
static int step(uint64_t press, uint64_t *left) {
    uint64_t p = press;
    int r = menu_tick(&p, press, 1.0f);
    if (left) *left = p;
    return r;
}

static void test_pick(void) {
    // (s320 fixrev #11) LoK's Item Boost (pab_item_amt): x pct, rounded up (LoK s296: Roasted Bass 6 -> 9 at 150 %)
    CHECK(it_boost_amt(true, true, 150, 6) == 9 && it_boost_amt(true, true, 150, 5) == 8 && it_boost_amt(true, true, 170, 5) == 9);
    CHECK(it_boost_amt(true, false, 150, 6) == 6 && it_boost_amt(false, true, 150, 6) == 6 && it_boost_amt(true, true, 150, 0) == 0);
    // (s320 fixrev #2) the Drive Recovery items carry LoK's Drive amounts (+1 bar / full)
    CHECK(KI[KI_DRIVE].drive == 100 && KI[KI_HIDRIVE].drive == -1 && KI[KI_POTION].drive == 0);
    CHECK(ki_pick(-1, false, -1) == KI_POTION && ki_pick(8, false, -1) == KI_POTION);
    CHECK(ki_pick(9, false, -1) == KI_HIPOTION && ki_pick(20, false, -1) == KI_HIPOTION);
    CHECK(ki_pick(21, false, -1) == KI_MEGAPOTION && ki_pick(39, false, -1) == KI_MEGAPOTION);
    CHECK(ki_pick(40, false, -1) == KI_ELIXIR && ki_pick(99, false, -1) == KI_ELIXIR && ki_pick(100, false, -1) == KI_MEGALIXIR);
    CHECK(ki_pick(0, true, 1) == KI_ETHER && ki_pick(0, true, 2) == KI_MEGAETHER && ki_pick(-1, true, 3) == KI_MEGAETHER);
    CHECK(ki_pick(12, true, 1) == KI_DRIVE && ki_pick(12, true, 2) == KI_HIDRIVE);
    CHECK(KI[KI_ETHER].mp_pct == 25 && KI[KI_HIPOTION].hp_pct == 50 && KI[KI_HIDRIVE].drive == -1);   // (LoK's GUESS table)
}

static void test_read_rows(void) {
    reset(1, 0, 0);
    CHECK(it_read(&IO, SL, IT_POUCH) == 6 && SL[3].type == 0xe9a30056u && SL[3].level == 2 && SL[0].stock == 3);
    CHECK(IT.n == 6 && IT.e[0].count == 3 && IT.e[0].nh == 3 && IT.e[0].at[2] == 0 && IT.e[5].hp[0] == 80);
    int want[6] = {KI_POTION, KI_HIPOTION, KI_MEGAPOTION, KI_MEGAETHER, KI_DRIVE, KI_ELIXIR};
    for (int r = 0; r < 6; r++) CHECK(it_row_ki(r) == want[r]);
    // two entries of one name (different heals): one row, units in pouch order with their entry
    p_set(6, "Item_Cook_A_01", 2, 12, IT_NONE_TYPE, -1);
    scan();
    CHECK(IT.n == 6 && IT.e[0].count == 5 && IT.e[0].nh == 5 && IT.e[0].hp[2] == 8 && IT.e[0].hp[3] == 12 && IT.e[0].at[3] == 6);
    // a gap (empty name) ends the pouch (TotK keeps it packed); a bad stock counts 1
    P_name[2][0] = 0, P_int[IM_STOCK][1] = 0;
    scan();
    CHECK(IT.n == 2 && IT.e[1].count == 1);
    CHECK(it_top_state() == 0);
    p_clear(), scan();
    CHECK(IT.n == 0 && it_top_state() == 5);
}

static void test_take(void) {
    p_sky();
    // StockNum - 1
    CHECK(it_take(&IO, 0, 6) == 1 && P_int[IM_STOCK][0] == 2 && !strcmp(P_name[0], "Item_Cook_A_01"));
    // the last one: the entry goes, the later entries move up (every member), the old last entry is emptied
    CHECK(it_take(&IO, 1, 6) == 2);
    CHECK(!strcmp(P_name[1], "Item_Cook_D_01") && P_int[IM_LIFE][1] == 36 && P_int[IM_PRICE][1] == 30 && !strcmp(P_mat[1 * IT_MATS + 4], "Mat_2_4"));
    CHECK(!strcmp(P_name[2], "Item_Cook_C_17_StaminaRecover") && P_int[IM_ETYPE][2] == (int32_t)0xe9a30056u && P_int[IM_ELEVEL][2] == 2 && P_int[IM_ETIME][2] == 103);
    CHECK(!strcmp(P_name[4], "Item_Cook_E_01") && P_int[IM_STOCK][4] == 1);
    CHECK(!P_name[5][0] && P_int[IM_STOCK][5] == -1 && P_int[IM_LIFE][5] == -1 && P_int[IM_ETYPE][5] == (int32_t)IT_NONE_TYPE && !P_mat[5 * IT_MATS][0]);
    CHECK(it_read(&IO, SL, IT_POUCH) == 5);
    // the last entry itself
    CHECK(it_take(&IO, 4, 5) == 2 && !P_name[4][0] && it_read(&IO, SL, IT_POUCH) == 4);
    // a full pouch (120): the last entry is emptied
    p_clear();
    for (int i = 0; i < IT_POUCH; i++) p_set(i, i == 0 ? "Item_Cook_X_00" : "Item_Cook_B_02", 1, 4, IT_NONE_TYPE, -1);
    CHECK(it_take(&IO, 0, IT_POUCH) == 2 && !P_name[IT_POUCH - 1][0] && !strcmp(P_name[0], "Item_Cook_B_02") && it_read(&IO, SL, IT_POUCH) == IT_POUCH - 1);
    // not every member bound: only a stack can lose one; out of range / refused writes = nothing (0)
    p_sky();
    IO.full = false;
    CHECK(it_take(&IO, 1, 6) == 0 && !strcmp(P_name[1], "Item_Cook_B_01"));
    CHECK(it_take(&IO, 0, 6) == 1);
    IO.full = true;
    CHECK(it_take(&IO, 6, 6) == 0 && it_take(&IO, -1, 6) == 0);
    p_sky(), P_refuse_at = 0;
    CHECK(it_take(&IO, 0, 6) == 0 && P_int[IM_STOCK][0] == 3);
    P_refuse_at = -1;
}

static void test_titles(void) {
    char t[64];
    reset(1, 0, 0);
    it_title(0, t, sizeof t);
    CHECK(!strcmp(t, "Potion  x3"));
    it_title(1, t, sizeof t);
    CHECK(!strcmp(t, "Hi-Potion"));
    it_title(3, t, sizeof t);
    CHECK(!strcmp(t, "Mega-Ether"));
    it_title(4, t, sizeof t);
    CHECK(!strcmp(t, "Drive Recovery  x2"));
    // a second row of the same item keeps the dish id
    p_set(6, "Item_Cook_A_03", 1, 4, IT_NONE_TYPE, -1);
    scan();
    it_title(0, t, sizeof t);
    CHECK(!strcmp(t, "Potion (A-01) x3"));
    it_title(6, t, sizeof t);
    CHECK(!strcmp(t, "Potion (A-03)"));
    // no bake file: LoK's dish rows
    names(false);
    it_title(0, t, sizeof t);
    CHECK(!strcmp(t, "Dish A-01  x3"));
    it_title(3, t, sizeof t);
    CHECK(!strcmp(t, "Dish C-17-StaminaRecover"));   // (LoK: up to 20 characters of the id)
    // TOTK_SORA_ITEMS_KH2=0: dish rows too
    names(true), g_kh2item = 0;
    it_title(1, t, sizeof t);
    CHECK(!strcmp(t, "Dish B-01"));
    g_kh2item = 1;
}

static void test_menu(void) {
    uint64_t left;
    reset(1, 1, 0);
    // Items + A: the page (A eaten), first row
    step(MG_DOWN, NULL), step(MG_DOWN, NULL);
    CHECK(M.cursor == 2 && step(MG_A, &left) == -1 && M.sub == IT_SUB && IT.cursor == 0 && !(left & MG_A));
    // the block while the page is open (magic menu_block)
    uint64_t b = menu_block(0);
    CHECK((b & MG_DPAD) == MG_DPAD && (b & MG_A) && (b & MG_B));
    // Up wraps to the last row, Down back
    CHECK(step(MG_UP, NULL) == -1 && IT.cursor == 5 && step(MG_DOWN, NULL) == -1 && IT.cursor == 0);
    // B: back to the Items row (eaten)
    CHECK(step(MG_B, &left) == -1 && M.sub == -1 && M.cursor == 2 && !(left & MG_B));
    // Right opens it too; Left closes it (LoK BTN_LEFT)
    CHECK(step(MG_RIGHT, NULL) == -1 && M.sub == IT_SUB && step(MG_LEFT, NULL) == -1 && M.sub == -1 && M.cursor == 2);
    // A on row 1 = a use: pending row 1, the menu executed (closed on Attack, dead 8)
    step(MG_A, NULL), step(MG_DOWN, NULL);
    CHECK(step(MG_A, &left) == -1 && IT.pending == 1 && M.sub == -1 && M.cursor == 0 && M.dead == 8 && !(left & MG_A));
    // the menu dead: a second use refused until the glue started the first
    M.dead = 0, step(MG_DOWN, NULL), step(MG_DOWN, NULL), step(MG_A, NULL);
    g_sfx_n = 0;
    CHECK(step(MG_A, NULL) == -1 && IT.pending == 1 && !strcmp(g_sfx_last, "error"));
    // 0 life: no use
    IT.pending = -1, g_life = 0, g_sfx_n = 0;
    CHECK(step(MG_A, NULL) == -1 && IT.pending == -1 && !strcmp(g_sfx_last, "error"));
    g_life = 12;
    // d-pad Left on the top page: abilcmd's page (the previous hook, LoK slateleft); its B goes back to that row
    reset(1, 1, 0);
    step(MG_DOWN, NULL);
    CHECK(step(MG_LEFT, NULL) == -1 && M.sub == AC_SUB && ACP.via_left && ACP.ret == 1);
    CHECK(step(MG_B, NULL) == -1 && M.sub == -1 && M.cursor == 1);
    // the Magic page is untouched
    step(MG_A, NULL);
    CHECK(M.sub == 1 && step(MG_A, NULL) == SPELL_FIRE);
    // no dishes: Items greyed (error), no page
    reset(1, 1, 0);
    p_clear(), scan();
    step(MG_DOWN, NULL), step(MG_DOWN, NULL);
    g_sfx_n = 0;
    CHECK(step(MG_A, NULL) == -1 && M.sub == -1 && !strcmp(g_sfx_last, "error") && it_top_state() == 5);
    // items off: the Items slot is greyed as before (abilcmd on d-pad Left only), Left still opens abilcmd's page
    reset(0, 1, 0);
    step(MG_DOWN, NULL), step(MG_DOWN, NULL);
    g_sfx_n = 0;
    CHECK(step(MG_A, NULL) == -1 && M.sub == -1 && !strcmp(g_sfx_last, "error") && it_top_state() == 5);
    CHECK(step(MG_LEFT, NULL) == -1 && M.sub == AC_SUB);
    // items off + TOTK_SORA_ABILCMD_ITEMS=1: the Items slot is abilcmd's again (the first s320 entry)
    reset(0, 1, 1);
    step(MG_DOWN, NULL), step(MG_DOWN, NULL);
    CHECK(step(MG_A, NULL) == -1 && M.sub == AC_SUB);
    // items on owns the Items slot even with TOTK_SORA_ABILCMD_ITEMS=1 (LoK meal_owns_items)
    reset(1, 1, 1);
    step(MG_DOWN, NULL), step(MG_DOWN, NULL);
    CHECK(step(MG_A, NULL) == -1 && M.sub == IT_SUB);
    // everything off: magic's menu as before
    reset(0, 0, 0);
    g_mg_items_open = NULL, g_mg_sub_tick = NULL;
    step(MG_DOWN, NULL), step(MG_DOWN, NULL);
    g_sfx_n = 0;
    CHECK(step(MG_A, NULL) == -1 && M.sub == -1 && g_sfx_n == 1 && !strcmp(g_sfx_last, "error"));
    CHECK(step(MG_LEFT, NULL) == -1 && M.sub == -1);
}

// LoK's tally: a use counts at once; the pouch's own drop takes it back off (no double count)
static void test_tally(void) {
    reset(1, 0, 0);
    // a use with the pouch not changed (TOTK_SORA_ITEMS_DEL=0 / refused): the row shows one less, the next unit next
    IT.e[0].used++, IT.e[0].count--;
    int k = it_eat_find(IT.e[0].name, true);
    EAT.e[k].used = IT.e[0].used, EAT.e[k].seen = IT.e[0].seen;
    scan();
    CHECK(IT.e[0].count == 2 && IT.e[0].used == 1 && it_unit(0) == 1);
    // the pouch dropped by one (the removal worked): the tally is back to 0, the count stays right
    P_int[IM_STOCK][0] = 2;
    scan();
    CHECK(IT.e[0].count == 2 && IT.e[0].used == 0 && EAT.e[k].used == 0);
    // every unit of a row used: the row leaves the list
    IT.e[1].used = 1;
    k = it_eat_find(IT.e[1].name, true);
    EAT.e[k].used = 1, EAT.e[k].seen = 1;
    scan();
    CHECK(IT.n == 5 && strcmp(IT.e[1].name, "Item_Cook_B_01"));
}

int main(void) {
    test_pick();
    test_read_rows();
    test_take();
    test_titles();
    test_menu();
    test_tally();
    printf("items host test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
