// Host test of tools/sora/driver/sora_totk_guard.h's pure part (KH2's Guard rules, LoK's choices), no game.
// Build + run: sh tools/sora/driver/guard_test.sh
#include <stdio.h>
#define SORA_GUARD_HOST
#include "sora_totk_guard.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { g_n++; if (!(c)) { g_fail++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

int main(void) {
    const char *nm = "?";
    // ---- the button: names and bit numbers (sora_input.h HidNpadButton bits); unknown = 0
    CHECK(guard_btn_parse("B", &nm) == 2 && !strcmp(nm, "B"), "B = bit 1");
    CHECK(guard_btn_parse("y", &nm) == 8 && !strcmp(nm, "Y"), "y = bit 3 (case-blind)");
    CHECK(guard_btn_parse("ZL", &nm) == 0x100, "ZL = bit 8");
    CHECK(guard_btn_parse("7", &nm) == 0x80, "7 = R");
    CHECK(guard_btn_parse("Q", &nm) == 0 && guard_btn_parse("0", &nm) == 0 && guard_btn_parse("16", &nm) == 0, "unknown / A by number / stick bits refused");
    // ---- the stick: LoK's Guard needs it neutral
    CHECK(guard_stick_neutral(0, 0) && guard_stick_neutral(7999, -7999), "inside the dead zone");
    CHECK(!guard_stick_neutral(8000, 0) && !guard_stick_neutral(0, -32767), "pushed");
    // ---- KH2's windows: sora_hits.bin slot 692 atkp 161 GFR 6..37, slot 168 atkp 162 GFR 0..40 (read s320)
    const uint16_t g692[][3] = {{6, 37, 161}}, g168[][3] = {{0, 40, 162}};
    CHECK(!guard_window_at(MOT_GUARD, 5.9f, g692, 1), "Guard: closed before GFR 6");
    CHECK(guard_window_at(MOT_GUARD, 6, g692, 1) && guard_window_at(MOT_GUARD, 37, g692, 1), "Guard: open 6..37");
    CHECK(!guard_window_at(MOT_GUARD, 37.5f, g692, 1), "Guard: closed after 37");
    CHECK(guard_window_at(MOT_GUARD_REFLECT, 0, g168, 1) && guard_window_at(MOT_GUARD_REFLECT, 40, g168, 1), "block motion: open 0..40");
    CHECK(!guard_window_at(MOT_GUARD_REFLECT, 41, g168, 1), "block motion: closed after 40");
    const uint16_t atk[][3] = {{6, 37, 1}};
    CHECK(!guard_window_at(MOT_GUARD, 10, atk, 1), "only atkp 161 / 162 rows count");
    CHECK(guard_window_at(MOT_GUARD, 6, NULL, 0) && !guard_window_at(MOT_GUARD, 38, NULL, 0), "no bake row: the fallback 6..37");
    CHECK(guard_window_at(MOT_GUARD_REFLECT, 40, NULL, 0) && !guard_window_at(MOT_GUARD_REFLECT, 41, NULL, 0), "no bake row: block 0..40");
    CHECK(!guard_window_at(151, 10, g692, 1), "another motion (a swing) has no guard window");
    // ---- front: Sora faces +z (face 0); an enemy ahead / beside counts, behind not; no enemy = a shot = front
    CHECK(guard_front_of(true, 0, 2, 0) && guard_front_of(true, 2, 0, 0), "ahead / beside = front");
    CHECK(!guard_front_of(true, 0, -2, 0), "behind");
    CHECK(guard_front_of(false, 0, -2, 0), "no enemy = front");
    CHECK(guard_front_of(true, 2, 0.1f, 1.5707963f) && !guard_front_of(true, -2, 0, 1.5707963f), "facing +x");
    // ---- the drop: the window with a front hit (or the front rule off), or the invulnerable frames with an enemy near
    CHECK(guard_arm(true, true, true, 0, true), "window + front");
    CHECK(!guard_arm(true, false, true, 0, true), "window, hit from behind: lands");
    CHECK(guard_arm(true, false, false, 0, true), "front rule off: every side");
    CHECK(guard_arm(false, false, true, 30, true), "invulnerable frames + enemy near");
    CHECK(!guard_arm(false, true, true, 30, false), "invulnerable frames, no enemy near (lava): lands");
    CHECK(!guard_arm(false, true, true, 0, true), "nothing open");
    // ---- the refund: armed last update, a baseline, same max, not dead
    CHECK(guard_refund_ok(true, 12, 12, 10, 12), "a drop while armed");
    CHECK(!guard_refund_ok(false, 12, 12, 10, 12), "not armed");
    CHECK(!guard_refund_ok(true, -1, 12, 10, 12), "no baseline (after a load)");
    CHECK(!guard_refund_ok(true, 12, 12, 0, 12), "life 0: TotK's death ran, no over-heal");
    CHECK(!guard_refund_ok(true, 12, 12, 14, 16), "a heart container (max changed)");
    CHECK(!guard_refund_ok(true, 12, 12, 13, 12), "a heal is no hit");
    printf("guard_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail != 0;
}
