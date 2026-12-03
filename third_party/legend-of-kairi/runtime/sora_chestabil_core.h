// sora_chestabil_core.h (s321 share2): the pure rules of "treasure chests teach Sora KH2 support abilities" (sora_chestabil.h,
// s102 b16-chestabil, s103 review, s104 chestfx, s110 chestfirst), shared with Tears of the Keyblade: its
// tools/sora/driver/sora_totk_chestabil.h compiles this file through -I (recon/s321/S321_HELPER_SHARE.md design B,
// S321_HELPER_SHARE2.md). sora_chestabil.h = BotW's glue (the flag-name sweep, live keys, CA.mask, popups, the exe clamp, logs).
// Needs sora_abil.h (AB_TAB, AB_N, AB_CAP, AB_GUARD, abm_t, ab_bit, ab_on, ab_used, ab_idx): included below.
// No LOG, no live keys, no clock, no globals but const tables: chestfirst comes in as `first`, the masks / AP as values.
//
// Reward rule: reward k (k = 1, 2, ...) comes at CA_T[k - 1] chests opened (1, 3, 6, 10, 15, ...); with chestfirst (s110) one
// more at 2 chests (1, 2, 3, 6, 10, ...). Each reward = the next pool ability Sora does not know yet: Guard first
// (chestfirst), then CA_FIRST_ROWS, then the other support rows (kind 0) in table order.
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include "sora_abil.h"

static const uint16_t CA_T[] = {1, 3, 6, 10, 15, 21, 28, 36, 45, 55, 70, 85, 100, 120, 140, 160, 180, 200, 230, 260, 300, 350, 400, 450, 500};
#define CA_NT ((int)(sizeof CA_T / sizeof CA_T[0]))
#define CA_PER_FRAME 32   // chest flags read a frame / an update
#define CA_EVERY 3.0f     // game s between sweeps
// (was LoK's CA_FIRST ids 415, 416, 402, 403, 405, 406, 411, 542, 414, 540) the same abilities as ROWS of sora_abil.h's table:
// Second Chance, Once More, Leaf Bracer, Magic Lock-On, Draw, Jackpot, Item Boost, Damage Control, Defender, Drive Converter.
// Rows, so Tears' bake (same row order, no KH2 number compiled in) reads them too; in BotW AB_TAB[row].id = the old ids.
static const uint8_t CA_FIRST_ROWS[] = {19, 20, 10, 11, 12, 13, 17, 22, 18, 21};
#define CA_ROW_SECOND_CHANCE 19   // KH2 item 415
#define CA_ROW_ONCE_MORE 20       // KH2 item 416
#define CA_ROW_GUARD 25           // KH2 item 82 (sora_abil.h AB_GUARD)

// the pool in reward order (first = chestfirst: Guard leads); returns its length (<= AB_CAP)
static int cac_pool(uint16_t out[AB_CAP], bool first) {
    int n = 0;
    if (first && AB_N > CA_ROW_GUARD) out[n++] = (uint16_t)AB_GUARD;   // (s110: chest #1 Guard, then #2 Second Chance, #3 Once More, ...)
    for (size_t i = 0; i < sizeof CA_FIRST_ROWS / sizeof *CA_FIRST_ROWS; i++)
        if (CA_FIRST_ROWS[i] < AB_N) out[n++] = AB_TAB[CA_FIRST_ROWS[i]].id;
    for (int i = 0; i < AB_N && n < AB_CAP; i++) {   // then the other support rows (kind 0), AB_TAB order
        int id = AB_TAB[i].id;
        if (AB_TAB[i].kind != 0) continue;
        bool dup = false;
        for (int k = 0; k < n; k++) dup |= out[k] == id;
        if (!dup) out[n++] = (uint16_t)id;
    }
    return n;
}
// the next pool id not in have (have = the learned mask | the chest mask); 0 = the pool is empty
static int cac_next(abm_t have, bool first) {
    uint16_t pool[AB_CAP];
    int np = cac_pool(pool, first);
    for (int i = 0; i < np; i++)
        if (ab_bit(pool[i]) && !(have & ab_bit(pool[i]))) return pool[i];
    return 0;
}
static int cac_popcount(abm_t m) { int n = 0; for (; m; m &= m - 1) n++; return n; }
// rewards a chest count earns (s110 chestfirst: one more at 2 chests)
static int cac_rewards_for(int chests, bool first) {
    int k = 0;
    while (k < CA_NT && chests >= CA_T[k]) k++;
    return k + (first && chests >= 2);
}
// the chest reward id was just learned (the glue synced the masks): equip it. (s110 live log: a new game's Guard came "NOT
// equipped (AP short)") Guard is Roxas' only defence: with chestfirst, make room by turning off other equipped support
// abilities from the end of the table; then id goes on while the AP fits (a row "seen" before stays off under ab_sync).
// Returns the rows turned off for Guard (the glue logs each, highest row first = the order they went off).
static abm_t cac_equip(abm_t *on, int id, bool first, int ap_max) {
    abm_t off = 0;
    if (id == AB_GUARD && first && !ab_on(*on, id))
        for (int i = AB_N - 1; i >= 0 && ab_used(*on) + AB_TAB[ab_idx(id)].ap > ap_max; i--)
            if ((*on >> i & 1) && AB_TAB[i].id != AB_GUARD && AB_TAB[i].ap > 0) *on &= ~((abm_t)1 << i), off |= (abm_t)1 << i;
    if (!ab_on(*on, id) && ab_used(*on) + AB_TAB[ab_idx(id)].ap <= ap_max) *on |= ab_bit(id);
    return off;
}
// (s110 chestfirst) a save whose chest rewards were dealt in the old order (Guard not known): deal them again once
static bool cac_redeal(bool first, abm_t chest_mask, bool guard_known, int want) { return first && chest_mask && !guard_known && want >= 1; }
// (s104 chestfx) the exe clamp's mask of the equipped ones: 1 = Second Chance, 2 = Once More (KH2 rules in the exe)
static int cac_fx_mask(abm_t on) {
    if (AB_N <= CA_ROW_ONCE_MORE) return 0;
    return (ab_on(on, AB_TAB[CA_ROW_SECOND_CHANCE].id) ? 1 : 0) | (ab_on(on, AB_TAB[CA_ROW_ONCE_MORE].id) ? 2 : 0);
}
