// Host test of runtime/sora_hud_party_math.h (s321 e1): the party plates' state and arc cut, the command menu's row mask
// packing (page 2 = 0xB), the row / title / RC slot y and the RC name's shift, the summon face atlas uv and the party face
// stack rows. Expected values = Legend of Kairi's sora_hud.c (party_draw, menu_draw, pad_draw, rc_draw, orb_draw).
// Build + run: sh tools/sora/driver/hudparty_test.sh
#include <math.h>
#include <stdio.h>

#include "../../../runtime/sora_hud_party_math.h"

static int g_fail, g_pass;
#define CHECK(c, ...) do { if (c) g_pass++; else { g_fail++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)
#define NEAR(a, b) (fabsf((float)(a) - (float)(b)) < 1e-5f)

static void test_party_state(void) {
    CHECK(hpm_party_state(120, 120) == 0, "full = normal");
    CHECK(hpm_party_state(31, 120) == 0, "31/120 = normal (above a quarter)");
    CHECK(hpm_party_state(30, 120) == 1, "30/120 = low (a quarter, integers)");
    CHECK(hpm_party_state(25, 120) == 1, "25/120 = low (the test aid's Goofy)");
    CHECK(hpm_party_state(30.9f, 120) == 1, "30.9 -> 30 in integers = low");
    CHECK(hpm_party_state(0, 120) == 2, "0 = KO");
    CHECK(hpm_party_state(-1, 120) == 2, "below 0 = KO");
    CHECK(hpm_party_state(1, 3) == 0, "max 3: 3 / 4 = 0 in integers, 1 HP = normal");
    CHECK(hpm_party_state(25, 101) == 1, "101 / 4 = 25: 25 = low");
}

static void test_cut(void) {
    CHECK(NEAR(hpm_cut(1), 4), "full = 4 (past pi: nothing cut)");
    CHECK(NEAR(hpm_cut(1.5f), 4), "over full = 4");
    CHECK(NEAR(hpm_cut(0.5f), 3.14159265f / 2), "half = pi / 2");
    CHECK(NEAR(hpm_cut(0), 0), "empty = 0");
}

static void test_rows(void) {
    int pos[4];
    int nv = hpm_rows(0xF, pos);
    CHECK(nv == 4 && pos[0] == 0 && pos[1] == 1 && pos[2] == 2 && pos[3] == 3, "0xF: all 4 in order");
    nv = hpm_rows(0, pos);
    CHECK(nv == 4 && pos[3] == 3, "0 = all 4 (LoK sora_hud_menu_rows)");
    nv = hpm_rows(0xB, pos);
    CHECK(nv == 3 && pos[0] == 0 && pos[1] == 1 && pos[2] == -1 && pos[3] == 2, "0xB (page 2): slot 2 hidden, slot 3 in row 2 (%d %d %d %d)",
          pos[0], pos[1], pos[2], pos[3]);
    nv = hpm_rows(0x1F, pos);
    CHECK(nv == 4, "bits above 0xF ignored");
    nv = hpm_rows(0x8, pos);
    CHECK(nv == 1 && pos[3] == 0 && pos[0] == -1, "one row: slot 3 at the top");
    // y: the top page with 4 rows = the old fixed layout (title 300, rows 322..388)
    CHECK(NEAR(hpm_title_y(4), 300) && NEAR(hpm_row_y(4, 0), 322) && NEAR(hpm_row_y(4, 3), 388), "4 rows = the old layout");
    // 3 rows: the frame's bottom stays (the last row at 388), the title moves 22 down
    CHECK(NEAR(hpm_title_y(3), 322) && NEAR(hpm_row_y(3, 0), 344) && NEAR(hpm_row_y(3, 2), 388), "3 rows: bottom-aligned");
    CHECK(NEAR(hpm_rc_y(4), 289) && NEAR(hpm_rc_y(3), 311), "RC slot above the title");
    CHECK(hpm_rc_drawn(4) == 1 && hpm_rc_drawn(3) == 2 && hpm_rc_drawn(0) == 5 && hpm_rc_drawn(7) == 1 && hpm_rc_drawn(-2) == 5,
          "rc_drawn = 1 + (4 - rows), clamped");
    // the camp layer's shift 22 x (rc_drawn - 1) = the slot's own move
    for (int r = 1; r <= 4; r++)
        CHECK(NEAR(22.0f * (float)(hpm_rc_drawn(r) - 1), hpm_rc_y(r) - hpm_rc_y(4)), "RC name follows the slot at %d rows", r);
}

static void test_uv(void) {
    float uv[4];
    hpm_sface_uv(1, 4, 128, 512, 256, uv);
    CHECK(NEAR(uv[0], 0) && NEAR(uv[1], 0) && NEAR(uv[2], 0.25f) && NEAR(uv[3], 0.5f), "face 1 = the first tile");
    hpm_sface_uv(5, 4, 128, 512, 256, uv);
    CHECK(NEAR(uv[0], 0) && NEAR(uv[1], 0.5f) && NEAR(uv[2], 0.25f) && NEAR(uv[3], 1), "face 5 = row 2, column 1");
    hpm_sface_uv(4, 4, 128, 512, 256, uv);
    CHECK(NEAR(uv[0], 0.75f) && NEAR(uv[2], 1), "face 4 = the last column");
    float v[2];
    hpm_face_v(0, 2, 60, 4, v);
    CHECK(NEAR(v[0], 0) && NEAR(v[1], 60.0f / 128.0f), "face 0 of 2: rows 0..60 of 128");
    hpm_face_v(1, 2, 60, 4, v);
    CHECK(NEAR(v[0], 64.0f / 128.0f) && NEAR(v[1], 124.0f / 128.0f), "face 1 of 2: after the 4 px gap");
}

int main(void) {
    test_party_state();
    test_cut();
    test_rows();
    test_uv();
    printf("hudparty_test: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail != 0;
}
