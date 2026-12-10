// Host test of tools/sora/driver/sora_totk_kbtog.h's pure part (LoK's L3 Keyblade toggle + the flash edge), no game.
// Build + run: sh tools/sora/driver/kbtog_test.sh
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define SORA_KBTOG_HOST
#include "sora_totk_kbtog.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { g_n++; if (!(c)) { g_fail++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

// one driver update: pre (block for the next reads), then the press latched from the reads made under LAST update's block
static bool upd(KbTog *k, bool on, bool drives, uint64_t pressed) {
    kbg_pre(k, on, drives);
    return kbg_press(k, on, drives, pressed);
}

int main(void) {
    KbTog k;
    // ---- defaults = LoK's
    CHECK(KBTOG_DEFAULT == 1 && KBDRAWFX_DEFAULT == 1, "defaults = LoK (kbtoggle 1, kbdrawfx 1)");
    CHECK(PAD_L3 == 0x10, "L3 = HidNpadButton bit 4 (LoK BTN_L3 1 << 4)");

    // ---- the variant order (LoK sora.c:657 mot_st)
    const int *v0 = kbg_var(false), *v1 = kbg_var(true);
    CHECK(v0[0] == 2 && v0[1] == 3 && v0[2] == 0 && v0[3] == 1, "put away: field no-weapon 2 first");
    CHECK(v1[0] == 3 && v1[1] == 2 && v1[2] == 0 && v1[3] == 1, "drawn: field + weapon 3 first");

    // ---- the block + press: first update only arms the block, a press there was TotK's
    memset(&k, 0, sizeof k);
    CHECK(!upd(&k, true, true, PAD_L3) && !k.drawn && k.totk_presses == 1, "first update: no block yet, the press was TotK's");
    CHECK(k.blocked, "drives: L3 in the block");
    CHECK(upd(&k, true, true, PAD_L3) && k.drawn && k.toggles == 1, "a press under the block draws the Keyblade");
    CHECK(!upd(&k, true, true, 0) && k.drawn, "no press: unchanged");
    CHECK(upd(&k, true, true, PAD_L3) && !k.drawn && k.toggles == 2, "again: put away");
    CHECK(!upd(&k, true, true, 0x1) && !k.drawn, "other buttons do nothing");

    // ---- Link's own state: L3 goes back to TotK, a press there is TotK's (Link crouches / whatever TotK does)
    CHECK(!upd(&k, true, false, 0) && !k.blocked, "Link's state: no L3 block");
    CHECK(!upd(&k, true, false, PAD_L3) && !k.drawn && k.totk_presses == 2, "Link's state: the press is TotK's");
    CHECK(!upd(&k, true, true, PAD_L3) && !k.drawn && k.totk_presses == 3, "back to Sora: the reads before this update had no block");
    CHECK(upd(&k, true, true, PAD_L3) && k.drawn, "then Sora's again");

    // ---- a rest (event / load / menu / not drawn): no block, drawn kept (LoK: only the key puts it away)
    kbg_rest(&k);
    CHECK(!k.blocked && !k.press_mine && k.drawn, "rest: no block, still drawn");
    CHECK(!upd(&k, true, true, PAD_L3) && k.drawn, "first update after a rest: the press was TotK's");

    // ---- key off: never blocked, never toggles
    memset(&k, 0, sizeof k);
    for (int i = 0; i < 4; i++) CHECK(!upd(&k, false, true, PAD_L3) && !k.blocked && !k.drawn, "key off: L3 TotK's (%d)", i);

    // ---- the Keyblade hidden rule (LoK kb_hid, kbfield on, no battle stance)
    CHECK(kbg_hidden(2, true, false, false), "field idle (slot & 3 == 2): hidden");
    CHECK(kbg_hidden(26, true, false, false), "field walk variant 2 (slot 26): hidden");
    CHECK(!kbg_hidden(2, true, false, true), "L3 drew it: shown in the field idle (no variant 3 idle)");
    CHECK(!kbg_hidden(27, true, false, false), "field + weapon 3: shown");
    CHECK(!kbg_hidden(42, true, true, false) && kbg_hidden(42, true, false, false), "a reaction (variant 2 only) shows it");
    CHECK(!kbg_hidden(2, false, false, false), "no motion: shown (as before)");
    CHECK(!kbg_hidden(0, true, false, false), "battle variant 0 (a swing): shown");

    // ---- the flash edge (LoK kbdfx_tick)
    int last = -1;
    CHECK(kbg_flash_edge(&last, true, true, 1) == 0 && last == 1, "first driven update: no flash, edge armed");
    CHECK(kbg_flash_edge(&last, true, true, 1) == 0, "no flip: no flash");
    CHECK(kbg_flash_edge(&last, false, true, 1) == 1 && last == 0, "shown: draw flash");
    CHECK(kbg_flash_edge(&last, true, true, 1) == 2 && last == 1, "hidden: sheathe flash");
    CHECK(kbg_flash_edge(&last, false, true, 2) == 1, "mode 2: draw flashes");
    CHECK(kbg_flash_edge(&last, true, true, 2) == 0 && last == 1, "mode 2: sheathe does not (edge still moves)");
    CHECK(kbg_flash_edge(&last, false, true, 0) == 0 && last == 0, "mode 0: never");
    CHECK(kbg_flash_edge(&last, true, false, 1) == 0 && last == -1, "Link's state: no flash, edge reset");
    CHECK(kbg_flash_edge(&last, false, true, 1) == 0 && last == 0, "back from Link's state: no flash on the way back");

    {   // (s324 t013c) LoK kbdfx_from_grip's turn
        CHECK(KBDFX_ORIENT_DEFAULT == 1, "the turn is ON (s328: the user verified it; = LoK)");
        float rot[9], up[3] = {0, 2.5f, 0}, flat[3] = {0, 0, 3}, zero[3] = {0, 0, 0};
        CHECK(kbg_orient_rot(up, 0.7f, 0.7f, rot), "a blade straight up turns");
        CHECK(fabsf(rot[0]) < 1e-5f && fabsf(rot[3] - 1) < 1e-5f && fabsf(rot[6]) < 1e-5f, "+Y up: model +x = up (%.3f %.3f %.3f)", rot[0], rot[3], rot[6]);
        CHECK(fabsf(rot[1]) < 1e-5f && fabsf(rot[4]) < 1e-5f && fabsf(rot[7] - 1) < 1e-5f, "near vertical: y = his forward (LoK's reference)");
        CHECK(kbg_orient_rot(flat, 0.3f, 0.3f, rot), "a level blade turns");
        CHECK(fabsf(rot[0]) < 1e-5f && fabsf(rot[3]) < 1e-5f && fabsf(rot[6] - 1) < 1e-5f, "+Y ahead in the pose, draw face = the flash's yaw: model +x = model +z");
        CHECK(fabsf(rot[4] - 1) < 1e-5f, "level: y = world up");
        float d = rot[0] * rot[2] + rot[3] * rot[5] + rot[6] * rot[8], det = rot[0] * (rot[4] * rot[8] - rot[5] * rot[7]) -
                  rot[1] * (rot[3] * rot[8] - rot[5] * rot[6]) + rot[2] * (rot[3] * rot[7] - rot[4] * rot[6]);
        CHECK(fabsf(d) < 1e-5f && fabsf(det - 1) < 1e-4f, "x, y, z square and right-handed (det %.4f)", det);
        CHECK(kbg_orient_rot(flat, 0.3f + 1.5707963f, 0.3f, rot), "a root yaw of 90 deg");
        CHECK(fabsf(rot[0] - 1) < 1e-5f && fabsf(rot[6]) < 1e-5f, "the draw's extra 90 deg (root yaw) shows in the model axis: +z -> +x");
        CHECK(!kbg_orient_rot(zero, 0, 0, rot), "a zero axis = no turn (sora_fx_orient NULL)");
    }

    printf("kbtog_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail != 0;
}
