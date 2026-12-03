// sora_levels_core.h (s321 share3): the pure rules of Sora's KH2 levels (sora_levels.h: s54 levels, s88 expcurve), shared
// with Tears of the Keyblade: its tools/sora/driver/sora_totk_hits.h + sora_totk_levels.h compile this file through -I
// (recon/s321/S321_HELPER_SHARE.md design B, S321_HELPER_SHARE3.md). sora_levels.h = BotW's glue (the tables, the credit
// list, the exe's died queue, the sidecars, live keys, logs).
// No LOG, no live keys, no clock, no globals: the expcurve, Sora's LV, the clock times and the window come in.
// Host API (each game defines it before its first call): slc_lv_exp(i) = the total EXP that reaches level i + 1 (i = 0..98),
// KH2's lvup rows (VERIFIED, 00battle.bin via kh2_sora_levels.json): BotW SL_LV[i].exp (compiled), Tears TL_LV[i].exp (the
// installer's bake of the player's own KH2).
#pragma once
#include <math.h>
#include <stdbool.h>
#include <stdint.h>

static uint32_t slc_lv_exp(int i);

// the kill credit window, seconds (S54 sec 3.3): an enemy Sora hit pays when its life reaches 0 within this long of his last
// hit (both games' default; a live key / setting each)
#define SLC_WIN 10

static uint32_t slc_exp_max(void) { return slc_lv_exp(98); }
// the level of a total: the highest row whose EXP it reaches
static int slc_level_of(uint32_t exp) {
    int l = 1;
    while (l < 99 && exp >= slc_lv_exp(l)) l++;
    return l;
}
static uint32_t slc_next(int lv) { return lv < 99 ? slc_lv_exp(lv) : slc_lv_exp(98); }  // (EXP that reaches lv + 1)
// (s88 expcurve) an enemy's EXP e at Sora's LV lv: 0 = e as it is (bit for bit, no rounding path) | 1 flat x2 | 2 level gap
// (enemy KH level kh vs lv, x1.6, 40..400 %) | 3 LV bands (x0.7 < LV 10, x1 < 20, x2 < 30, x3 from 30; the user's pick, BotW
// s88). GUESS numbers (recon/S88_HELPER_EXP.md). 64-bit, no wrap; a non-zero e never rounds to 0.
static uint32_t slc_curve_exp(uint32_t e, int kh, int lv, int curve) {
    if (!curve) return e;
    int pct = 100;
    if (curve == 1) pct = 200;
    else if (curve == 2) { pct = (100 + 8 * (kh - lv)) * 16 / 10; pct = pct < 40 ? 40 : pct > 400 ? 400 : pct; }
    else if (curve == 3) pct = lv < 10 ? 70 : lv < 20 ? 100 : lv < 30 ? 200 : 300;
    uint64_t r = ((uint64_t)e * (uint64_t)pct + 50) / 100;
    if (r > 0xffffffffu) r = 0xffffffffu;
    return e && !r ? 1 : (uint32_t)r;
}
// an enemy's KH level by its life, for names not in a table (the S54 tool's rank < 2 rule: 1 + 7.2 ln(life), 1..60; GUESS)
static int slc_life_level(int32_t life) {
    int l = (int)lroundf(1.0f + 7.2f * logf((float)(life > 1 ? life : 1)));
    return l < 1 ? 1 : l > 60 ? 60 : l;
}
// the credit window: ago = seconds since Sora's last hit (inclusive: exactly win s still pays). A float clock passes its
// float difference and (float)win: promoted exactly, the same answer as the float compare. Neither game's clock is NaN
// (BotW: the ratio clamp in sl_tick; Tears: whole microseconds).
static bool slc_in_window(double ago, double win) { return ago <= win; }
