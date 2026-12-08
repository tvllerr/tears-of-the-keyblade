// Host test of tools/sora/driver/sora_totk_magic.h (the pure part, SORA_MG_HOST): KH2's MP + MP Charge, the entry
// states, the command menu with Legend of Kairi's controls (top page, Magic page, L shortcut page), the buttons it
// blocks from Link, the spell shapes / Fire's waves / the cast frame / tiers / Cure's heal. With argv[1] = KH2's
// 03system.bin, also checks the four spells' MP costs and MpChargeTime against the game file.
// Build + run: sh tools/sora/hosttest/test_magic.sh
#include <stdio.h>
#include <stdlib.h>

static int g_sfx_n;
static const char *g_sfx_last = "";
#define MG_SFX(name) (g_sfx_n++, g_sfx_last = (name))
#define SORA_MG_HOST
#include "../driver/sora_totk_magic.h"

static int g_fail, g_n;
#define CHECK(c)                                                                     \
    do {                                                                             \
        g_n++;                                                                       \
        if (!(c)) g_fail++, printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #c);      \
    } while (0)

static void reset(void) {
    MP.mp = 100, MP.mp_max = 100, MP.charge = 0, MP.charge_total = 0;
    M.cursor = 0, M.sub = -1, M.sub_cursor = 0, M.shortcut = false, M.dead = 0;
    g_mg_l = 1, g_sp_force = 0, g_sp_lv2 = 25, g_sp_lv3 = 50;
}
// one update of the menu: press = this update's presses, held = buttons down; returns the spell (or -1)
static int step(uint64_t press, uint64_t held, uint64_t *left) {
    uint64_t p = press;
    int r = menu_tick(&p, held | press, 1.0f);
    if (left) *left = p;
    return r;
}

static void test_mp(void) {
    reset();
    CHECK(mp_change(-12) == 0 && MP.mp == 88);
    CHECK(mp_change(-88) == 0 && MP.mp == 0 && !mp_charging());   // exactly 0: no charge (re:0x3D3CF0)
    CHECK(spell_state(SPELL_FIRE) == 5 && !magic_ok());           // MP 0: greyed
    reset();
    MP.mp = 10;
    CHECK(spell_state(SPELL_FIRE) == 2 && magic_ok());   // below the cost: orange, still castable
    CHECK(mp_change(-12) == 1 && mp_charging() && MP.mp == 0 && MP.charge == 3000);
    CHECK(spell_state(SPELL_BLIZZARD) == 5);
    CHECK(mp_tick(2999) == 0 && mp_charging());
    CHECK(mp_tick(1) == 1 && !mp_charging() && MP.mp == 100);
    reset();
    mp_change(-1000);
    CHECK(mp_charging());
    mp_change(100);   // during the charge a gain shortens it x12
    CHECK(MP.charge == 3000 - 1200);
    mp_change(200);
    CHECK(!mp_charging() && MP.mp == 100);
    reset();
    MP.mp = 37;   // Cure: all MP and one more -> the charge starts
    CHECK(mp_cost_delta(SPELL_CURE) == -38 && mp_change(mp_cost_delta(SPELL_CURE)) == 1 && mp_charging());
    reset();
    MP.mp = 37.5f;
    CHECK(mp_cost_delta(SPELL_CURE) == -39);
    CHECK(mp_cost_delta(SPELL_THUNDER) == -18 && mp_cost_delta(SPELL_BLIZZARD) == -15);
    reset();
    CHECK(mp_change(+50) == 0 && MP.mp == 100);   // capped
}

static void test_menu(void) {
    uint64_t left;
    reset();
    // cursor on Attack: A is TotK's (not eaten), no spell
    CHECK(step(MG_A, 0, &left) == -1 && (left & MG_A));
    // DOWN -> Magic, A opens the Magic page (eaten)
    g_sfx_n = 0;
    CHECK(step(MG_DOWN, 0, NULL) == -1 && M.cursor == 1 && g_sfx_n == 1);
    CHECK(step(MG_A, 0, &left) == -1 && M.sub == 1 && M.sub_cursor == 0 && !(left & MG_A));
    // A on Fire: the cast (page stays open until cast_start's menu_executed)
    CHECK(step(MG_A, 0, &left) == SPELL_FIRE && !(left & MG_A));
    menu_executed();
    CHECK(M.sub == -1 && M.cursor == 0 && M.dead == 8);
    // the menu is dead 8 frames after a cast: the shortcut refuses
    CHECK(step(0, MG_L, NULL) == -1 && M.shortcut);
    CHECK(step(MG_X, MG_L, NULL) == -1);   // (dead: dropped, no error sound needed)
    for (int i = 0; i < 8; i++) step(0, 0, NULL);
    CHECK(M.dead <= 0 && !M.shortcut);
    // RIGHT opens too; UP / DOWN wrap on the Magic page; LEFT closes, cursor back to Attack
    step(MG_UP, 0, NULL);
    CHECK(M.cursor == 3);   // Attack -> Drive (wrap)
    step(MG_UP, 0, NULL), step(MG_UP, 0, NULL);
    CHECK(M.cursor == 1);
    step(MG_RIGHT, 0, NULL);
    CHECK(M.sub == 1);
    step(MG_UP, 0, NULL);
    CHECK(M.sub_cursor == SPELL_CURE);
    step(MG_DOWN, 0, NULL), step(MG_DOWN, 0, NULL);
    CHECK(M.sub_cursor == SPELL_BLIZZARD);
    CHECK(step(MG_A, 0, NULL) == SPELL_BLIZZARD);
    CHECK(step(MG_LEFT, 0, NULL) == -1 && M.sub == -1 && M.cursor == 0);
    // B closes (eaten)
    step(MG_DOWN, 0, NULL), step(MG_A, 0, NULL);
    CHECK(M.sub == 1);
    CHECK(step(MG_B, 0, &left) == -1 && M.sub == -1 && !(left & MG_B) && !strcmp(g_sfx_last, "cancel"));
    // Items / Drive: A = error sound, eaten, nothing opens
    reset();
    step(MG_DOWN, 0, NULL), step(MG_DOWN, 0, NULL);
    CHECK(M.cursor == 2);
    CHECK(step(MG_A, 0, &left) == -1 && M.sub == -1 && !(left & MG_A) && !strcmp(g_sfx_last, "error"));
    // Magic with no MP (charging): does not open
    reset();
    mp_change(-1000);
    step(MG_DOWN, 0, NULL);
    CHECK(step(MG_A, 0, NULL) == -1 && M.sub == -1 && !strcmp(g_sfx_last, "error"));
    // the page open when the charge starts: A on a spell = error, no cast
    reset();
    step(MG_DOWN, 0, NULL), step(MG_A, 0, NULL);
    mp_change(-1000);
    CHECK(step(MG_A, 0, NULL) == -1 && !strcmp(g_sfx_last, "error"));
    // below the cost (state 2) still casts (KH2: usable, the spend starts the charge)
    reset();
    MP.mp = 5;
    step(MG_DOWN, 0, NULL), step(MG_A, 0, NULL), step(MG_DOWN, 0, NULL), step(MG_DOWN, 0, NULL);
    CHECK(step(MG_A, 0, NULL) == SPELL_THUNDER);
}

static void test_shortcut(void) {
    uint64_t left;
    reset();
    // L + X / Y / B / A = Fire / Blizzard / Thunder / Cure (KH2 Triangle / Square / Cross / Circle)
    CHECK(step(MG_X, MG_L, &left) == SPELL_FIRE && !(left & MG_FACE) && M.shortcut);
    CHECK(step(MG_Y, MG_L, &left) == SPELL_BLIZZARD && !(left & MG_Y));
    CHECK(step(MG_B, MG_L, NULL) == SPELL_THUNDER);
    CHECK(step(MG_A, MG_L, NULL) == SPELL_CURE);
    // released: the top page again, face buttons pass
    CHECK(step(MG_Y, 0, &left) == -1 && !M.shortcut && (left & MG_Y));
    // charging: shortcuts greyed (error, eaten)
    mp_change(-1000);
    CHECK(step(MG_X, MG_L, &left) == -1 && !(left & MG_X) && !strcmp(g_sfx_last, "error"));
    // an empty slot
    reset();
    g_mg_sc[1] = -1;
    CHECK(step(MG_Y, MG_L, NULL) == -1 && !strcmp(g_sfx_last, "error"));
    g_mg_sc[1] = SPELL_BLIZZARD;
    // TOTK_SORA_MAGIC_L=0: L is TotK's, no shortcut page
    reset();
    g_mg_l = 0;
    CHECK(step(MG_X, MG_L, &left) == -1 && !M.shortcut && (left & MG_X));
}

static void test_block(void) {
    reset();
    CHECK(menu_block(0) == (MG_DPAD | MG_L));                // top page on Attack: d-pad + L only (A stays TotK's)
    M.cursor = 1;
    CHECK(menu_block(0) == (MG_DPAD | MG_L | MG_A));         // cursor off Attack: A too
    M.sub = 1;
    CHECK(menu_block(0) == (MG_DPAD | MG_L | MG_A | MG_B));  // the Magic page: A + B
    M.sub = -1, M.cursor = 0;
    CHECK(menu_block(MG_L) == (MG_DPAD | MG_L | MG_FACE));   // L held: the four face buttons
    g_mg_l = 0;
    CHECK(menu_block(MG_L) == MG_DPAD);                      // L off: L and the face buttons stay TotK's
}

static void test_spells(void) {
    // Fire's waves at 0 / 18 / 36
    CHECK(fire_wave(0, 0) == 0 && fire_wave(1, 17.9f) == -1 && fire_wave(1, 18) == 1 && fire_wave(2, 36) == 2 && fire_wave(3, 44) == -1);
    int next = 0, waves = 0, at[3] = {-1, -1, -1};
    float t = 0;
    for (int u = 0; u < 40; u++) {   // updates of 0 (a hitch), 1.7 and 2.3 KH frames: each wave once, on time
        float kh = u % 5 == 0 ? 0 : u % 2 ? 1.7f : 2.3f;
        int w = fire_wave(next, t);
        if (w >= 0) at[w] = (int)t, next = w + 1, waves++;
        t += kh;
    }
    CHECK(waves == 3 && at[0] == 0 && at[1] >= 18 && at[1] < 21 && at[2] >= 36 && at[2] < 39);
    // shapes (cm)
    CHECK(fire_in(150, 0, 100, 0) && !fire_in(150, 0, 150, 0) && !fire_in(0, -81, 0, 0) && fire_in(0, 159, 0, 0) && !fire_in(0, 161, 0, 0));
    CHECK(fire_in(0, 0, 219, 1) && !fire_in(0, 0, 221, 1));
    CHECK(bliz_in(79, 0, 0, 0) && !bliz_in(81, 0, 0, 0) && bliz_in(0, 159, 0, 0) && !bliz_in(0, 161, 0, 0));
    CHECK(thunder_in(169, 0, 0, 0) && !thunder_in(171, 0, 0, 0) && thunder_in(0, 300, 0, 0) && !thunder_in(0, 341, 0, 0));
    // tiers by LV (LoK 25 / 50), forced tiers
    reset();
    CHECK(spell_tier_of(1) == 0 && spell_tier_of(24) == 0 && spell_tier_of(25) == 1 && spell_tier_of(50) == 2 && spell_tier_of(99) == 2);
    g_sp_force = 3;
    CHECK(spell_tier_of(1) == 2);
    g_sp_force = 0;
    // Cure: 8 quarter hearts x 1 / 1.5 / 2
    CHECK(cure_quarters(8, 0) == 8 && cure_quarters(8, 1) == 12 && cure_quarters(8, 2) == 16 && cure_quarters(1, 0) == 1);
    // labels 4..7
    CHECK(spell_label(SPELL_FIRE) == 4 && spell_label(SPELL_CURE) == 7);
    // the cast frame: trigger 17 whose p1 is the motion; else the first 17; else 0
    uint8_t ft[3 * 8] = {0};
    uint16_t f;
    int16_t p1;
    f = 5, p1 = 1, memcpy(ft, &f, 2), ft[2] = 21, memcpy(ft + 4, &p1, 2);
    f = 12, p1 = 99, memcpy(ft + 8, &f, 2), ft[10] = 17, memcpy(ft + 12, &p1, 2);
    f = 22, p1 = 56, memcpy(ft + 16, &f, 2), ft[18] = 17, memcpy(ft + 20, &p1, 2);
    CHECK(cast_frame_of(ft, 3, 56) == 22);
    CHECK(cast_frame_of(ft, 3, 57) == 12);
    CHECK(cast_frame_of(ft, 1, 56) == 0 && cast_frame_of(NULL, 0, 56) == 0);
    // KH_SPELLS rows (03system.bin cmd / cost; motions = LoK's)
    CHECK(KH_SPELLS[SPELL_FIRE].cost == 12 && KH_SPELLS[SPELL_BLIZZARD].cost == 15 && KH_SPELLS[SPELL_THUNDER].cost == 18 && KH_SPELLS[SPELL_CURE].cost == 255);
    CHECK(KH_SPELLS[SPELL_FIRE].motion == 56 && KH_SPELLS[SPELL_CURE].finish == -1 && KH_SPELLS[SPELL_THUNDER].air_motion == 64);
}

// the costs + MpChargeTime from KH2's own 03system.bin (re-checks the s320 numbers; skipped without the file)
static void test_game_file(const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) { printf("(no %s: game file check skipped)\n", path); return; }
    static uint8_t b[0x20000];
    size_t n = fread(b, 1, sizeof b, f);
    fclose(f);
    if (n < 0x17D00) { printf("(%s too short)\n", path); g_fail++; return; }
    // (s324 fixups) the four s320 rows only: NSPELL grew to 6 with s322 magic2 (Magnet / Reflect), whose rows here were
    // zero (Fire at offset 0 = 2 FAILs); their 03system.bin offsets are not pinned yet
    static const struct { int sp; unsigned at; } row[] = {{SPELL_FIRE, 0x9C4}, {SPELL_BLIZZARD, 0xA24}, {SPELL_THUNDER, 0x9F4}, {SPELL_CURE, 0xA54}};
    for (int i = 0; i < (int)(sizeof row / sizeof row[0]); i++) {
        uint16_t id, cost;
        memcpy(&id, b + row[i].at, 2), memcpy(&cost, b + row[i].at + 0x1C, 2);
        printf("03system.bin cmd @%#x: id %#x cost %u (%s: cmd %#x cost %d)\n", row[i].at, id, cost, KH_SPELLS[row[i].sp].name,
               KH_SPELLS[row[i].sp].cmd, KH_SPELLS[row[i].sp].cost);
        CHECK(id == KH_SPELLS[row[i].sp].cmd && cost == KH_SPELLS[row[i].sp].cost);
    }
    float ct;
    memcpy(&ct, b + 0x17CFC, 4);
    printf("03system.bin MpChargeTime @0x17CFC: %.1f\n", ct);
    CHECK(ct == 3000.0f && g_mp_charge_time == ct);
}

// (s320 layout) TOTK_SORA_LAYOUT=1: the exe's FIELD table (runtime/sora_layout.h) puts Circle on Y, Cross on X,
// Triangle on A, Square on B; the menu reads KH2's buttons there (the Switch bits named literally here)
static void test_layout(void) {
    const uint64_t SW_A = 1ull << 0, SW_B = 1ull << 1, SW_X = 1ull << 2, SW_Y = 1ull << 3;
    uint64_t left;
    mg_face_layout(true);
    CHECK(MG_A == SW_Y && MG_B == SW_X && MG_X == SW_A && MG_Y == SW_B && MG_FACE == (SW_A | SW_B | SW_X | SW_Y));
    reset();
    // L + Triangle / Square / Cross / Circle = Fire / Blizzard / Thunder / Cure, by position as KH2
    CHECK(step(SW_A, MG_L, &left) == SPELL_FIRE && !(left & 0xf));
    CHECK(step(SW_B, MG_L, NULL) == SPELL_BLIZZARD);
    CHECK(step(SW_X, MG_L, NULL) == SPELL_THUNDER);
    CHECK(step(SW_Y, MG_L, NULL) == SPELL_CURE);
    reset();
    // cursor on Attack: Circle (Y) stays the combo's swing, not eaten
    CHECK(step(SW_Y, 0, &left) == -1 && (left & SW_Y));
    // d-pad down to Magic, Circle opens it (eaten: no swing), Circle again casts Fire
    step(MG_DOWN, 0, NULL);
    CHECK(step(SW_Y, 0, &left) == -1 && M.sub == 1 && !(left & SW_Y));
    // Cross = back while the page is open (eaten: no jump), and blocked from Link before the press
    CHECK((menu_block(0) & SW_X) && !(menu_block(0) & SW_B));
    CHECK(step(SW_X, 0, &left) == -1 && M.sub == -1 && !(left & SW_X));
    // Triangle (A) passes to TotK on the top page (talk / pick up)
    CHECK(step(SW_A, 0, &left) == -1 && (left & SW_A));
    mg_face_layout(false);
    CHECK(MG_A == SW_A && MG_B == SW_B && MG_X == SW_X && MG_Y == SW_Y);
}

int main(int argc, char **argv) {
    test_mp();
    test_menu();
    test_shortcut();
    test_layout();
    test_block();
    test_spells();
    if (argc > 1) test_game_file(argv[1]);
    printf("magic host test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
