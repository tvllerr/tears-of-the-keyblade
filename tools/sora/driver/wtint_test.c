// Host test of tools/sora/driver/sora_totk_wtint.h's pure part (LoK's fast-travel glow rules, sw-a41 runtime/sora.c
// wtint / link_warp_value / the 0x1 puppet block; s323 feet gap audit F10), no game.
// Build + run: sh tools/sora/driver/wtint_test.sh
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#define SORA_WTINT_HOST
#include "sora_totk_wtint.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { g_n++; if (!(c)) { g_fail++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

int main(void) {
    bool gone = true;
    // the value: LoK link_warp_value (0..1, else junk = -1)
    CHECK(wt_value_ok(0) == 0 && wt_value_ok(1) == 1 && wt_value_ok(0.5f) == 0.5f, "0..1 kept");
    CHECK(wt_value_ok(-0.01f) == -1 && wt_value_ok(1.01f) == -1 && wt_value_ok(NAN) == -1, "outside / NaN = junk");
    CHECK(wt_value_ok(-1) == -1, "-1 (BotW's 'none') = junk");
    // the amount: LoK's 0x1 block
    CHECK(wt_amount(true, true, 0.5f, 98, &gone) == 0.5f && !gone, "warp-out half way: tint 0.5, drawn");
    CHECK(wt_amount(true, true, 0.978f, 98, &gone) == 0.978f && !gone, "0.978 (m2 14.83 s): still drawn");
    CHECK(wt_amount(true, true, 0.982f, 98, &gone) == 0.982f && gone, "0.982 (m2): gone at 98 %%");
    CHECK(wt_amount(true, true, 1, 98, &gone) == 1 && gone, "1: gone");
    CHECK(wt_amount(true, true, 1, 101, &gone) == 1 && !gone, "wthide 101: never gone");
    CHECK(wt_amount(true, false, 0.7f, 98, &gone) == 0 && !gone, "no event: no tint (LoK only in Link state 0x1)");
    CHECK(wt_amount(false, true, 0.7f, 98, &gone) == 0 && !gone, "off: no tint");
    CHECK(wt_amount(true, true, -1, 98, &gone) == 0 && !gone, "junk: no tint");
    CHECK(wt_amount(true, true, 0, 98, &gone) == 0 && !gone, "0: no tint");
    CHECK(wt_amount(true, true, 0.95f, 98, &gone) == 0.95f && !gone, "arrival starts 0.95 (m2 22.79 s): drawn, tinted");
    CHECK(WT_MC == 0x280 && WT_MC_VALUE == 0x50 && WT_PC == 0x3a8 && WT_PC_LEFT == 0x11e0, "the s323 offsets");
    CHECK(WTINT_DEFAULT == 0 || WTINT_DEFAULT == 1, "default 0 or 1");
    printf("wtint_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
