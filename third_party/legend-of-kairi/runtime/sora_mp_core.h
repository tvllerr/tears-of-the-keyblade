// sora_mp_core.h (s321 share3): the pure rules of Sora's KH2 MP and spell tiers (sora.c MP / mp_change / mp_tick /
// spell_state / spell_tier, s87c tiers), shared with Tears of the Keyblade: its tools/sora/driver/sora_totk_magic.h compiles
// this file through -I (recon/s321/S321_HELPER_SHARE.md design B, S321_HELPER_SHARE3.md). sora.c = BotW's glue (the Debug
// Menu's Infinite MP, the log lines, the owned spells, the forms' no-Magic rule, live keys).
// No LOG, no live keys, no clock, no globals but const tables: the MP state comes in by pointer, the charge time, Sora's LV and
// the tier settings come in.
// KH2 facts (VERIFIED, KH2 FM exe + 03system.bin / 00battle.bin, re-read in Tears s320): MP Charge (re:0x3D3CF0 / re:0x3C0DE0),
// MpToMpDrive 12, Cost 255 = all MP, the entry states (re:0x401D60); the tier rows (00battle atkp, s87c). GUESS: the tier LVs
// (passed in: LoK's 25 / 50) and the shapes' radii / speeds (PHH spells_kh2.py numbers, marked in sora.c).
#pragma once
#include <math.h>
#include <stdbool.h>
#include <stdint.h>

typedef struct { float mp, mp_max, charge, charge_total; } MpState;  // KH2 base MP 100; charge_total > 0 = MP Charge

static bool mpc_charging(const MpState *m) { return m->charge_total > 0; }
// no MP to use (KH2 greys the Magic rows, re:0x401D60): charging, or MP at / below 0
static bool mpc_empty(const MpState *m) { return mpc_charging(m) || m->mp <= 0; }
// re:0x3D3CF0: MP +delta; below 0 -> MP Charge for charge_time KH frames (exactly 0 left: no charge). While charging a gain
// shortens the charge (MpToMpDrive 12 KH frames per MP) and ends it at 0 with full MP. Returns 1 when the charge started.
static int mpc_change(MpState *m, int delta, float charge_time) {
    if (mpc_charging(m)) {
        if (delta > 0) m->charge -= (float)delta * 12.0f;  // (MpToMpDrive 12)
        if (m->charge <= 0) m->charge_total = 0, m->mp = m->mp_max;
        return 0;
    }
    float v = m->mp + (float)delta;
    if (v < 0) {
        m->mp = 0, m->charge = m->charge_total = charge_time;
        return 1;
    }
    m->mp = v > m->mp_max ? m->mp_max : v;
    return 0;
}
// re:0x3C0DE0: kh KH frames of MP Charge; at 0 the charge ends with full MP. Returns 1 when it ended.
static int mpc_tick(MpState *m, float kh) {
    if (mpc_charging(m) && (m->charge -= kh) <= 0) {
        m->charge_total = 0, m->mp = m->mp_max;
        return 1;
    }
    return 0;
}
// the MP a cast of Cost cost takes (Cost 255 = all MP and one more, so the charge starts)
static int mpc_cost_delta(const MpState *m, int cost) { return cost >= 255 ? -(int)ceilf(m->mp) - 1 : -cost; }
// KH2 entry state of a spell the caller found usable (not mpc_empty + its own rules): 0 usable, 2 usable below its Cost
// (re:0x401D60; 5 greyed is the caller's)
static int mpc_cost_state(const MpState *m, int cost) { return cost < 255 && m->mp < cost ? 2 : 0; }

// (s87c spell tiers) Fire -> Fira -> Firaga by Sora's LV: 0 / 1 / 2 = KH2 Lv1 / Lv2 / Lv3. force 1..3 = that tier (more = 3),
// else lv >= lv3 -> 2, lv >= lv2 -> 1.
static int mpc_spell_tier(int lv, int lv2, int lv3, int force) {
    if (force > 0) return force > 3 ? 2 : force - 1;
    return lv >= lv3 ? 2 : lv >= lv2 ? 1 : 0;
}
// the tiers' rows (s87c, VERIFIED 00battle.bin atkp: sub = level << 9): Fire's ring (r GUESS PHH) and its last hit's Power,
// Blizzard + Thunder Power, Thunder's burst r (GUESS PHH), Blizzard's shard speed cm a frame / life frames (GUESS PHH), Cure x2
// (1 x / 1.5 x / 2 x, APPROX)
static const int SP_FIRE_R[3] = {200, 220, 240}, SP_FIRE_LAST[3] = {150, 150, 175};
static const int SP_POW[3] = {250, 300, 375}, SP_THU_R[3] = {170, 240, 340};
static const int SP_BLIZ_SPD[3] = {40, 70, 100}, SP_BLIZ_LIFE[3] = {30, 28, 26}, SP_CURE_X2[3] = {2, 3, 4};
