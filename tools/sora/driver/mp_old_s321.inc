// PINNED ORACLE (s321 share3), never edit: the pre-share Tears MP + tier rules of sora-totk eaf8e57
// tools/sora/driver/sora_totk_magic.h, copied verbatim: :109-145 (MP, g_mp_charge_time, mp_charging, mp_change, mp_tick,
// mp_cost_delta, g_mg_no_magic, spell_state, magic_ok) and :234-242 (the tier settings + rows, spell_tier_of). mp_test.c includes this with
// these names renamed, next to today's sora_totk_magic.h (which compiles LoK's runtime/sora_mp_core.h since s321 share3).
// ---- MP (sora.c MP: KH2 base 100; charge > 0 = MP Charge)
static struct { float mp, mp_max, charge, charge_total; } MP = {100, 100, 0, 0};
static float g_mp_charge_time = 3000;   // prty MpChargeTime, KH frames (03system.bin@0x17CFC, VERIFIED s320)
static bool mp_charging(void) { return MP.charge_total > 0; }
// re:0x3D3CF0: below 0 -> MP Charge (exactly 0 left: no charge). Returns 1 when the charge started.
static int mp_change(int delta) {
    if (mp_charging()) {
        if (delta > 0) MP.charge -= (float)delta * 12.0f;   // (MpToMpDrive 12)
        if (MP.charge <= 0) MP.charge_total = 0, MP.mp = MP.mp_max;
        return 0;
    }
    float v = MP.mp + (float)delta;
    if (v < 0) {
        MP.mp = 0, MP.charge = MP.charge_total = g_mp_charge_time;
        return 1;
    }
    MP.mp = v > MP.mp_max ? MP.mp_max : v;
    return 0;
}
// re:0x3C0DE0: at 0 the charge ends with full MP. Returns 1 when it ended.
static int mp_tick(float kh) {
    if (mp_charging() && (MP.charge -= kh) <= 0) {
        MP.charge_total = 0, MP.mp = MP.mp_max;
        return 1;
    }
    return 0;
}
// the cost a cast takes (sora.c: Cure = all MP and one more, so the charge starts)
static int mp_cost_delta(int sp) { return KH_SPELLS[sp].cost >= 255 ? -(int)ceilf(MP.mp) - 1 : -KH_SPELLS[sp].cost; }
// KH2 entry state (re:0x401D60): 0 usable, 2 usable below its Cost, 5 greyed
static bool (*g_mg_no_magic)(void);   // (s320 drive, sora_totk_form.h: a form without Magic / the Drive's change; NULL = never)
static int spell_state(int sp) {
    if (mp_charging() || MP.mp <= 0 || sp < 0 || sp >= NSPELL || (g_mg_no_magic && g_mg_no_magic())) return 5;
    int cost = KH_SPELLS[sp].cost;
    return cost < 255 && MP.mp < cost ? 2 : 0;
}
static bool magic_ok(void) { return !mp_charging() && MP.mp > 0 && !(g_mg_no_magic && g_mg_no_magic()); }   // re:0x401D60 Execute 2 / re:0x3C1D10 (LoK: + !fm_no_magic)
static int g_sp_lv2 = 25, g_sp_lv3 = 50, g_sp_force = 0;   // (LoK's unlock LVs, GUESS)
static const int SP_FIRE_R[3] = {200, 220, 240}, SP_FIRE_LAST[3] = {150, 150, 175}, SP_FIRE_H[3] = {80, 130, 180};
static const int SP_POW[3] = {250, 300, 375}, SP_THU_R[3] = {170, 240, 340};
static const int SP_BLIZ_SPD[3] = {40, 70, 100}, SP_BLIZ_LIFE[3] = {30, 28, 26}, SP_BLIZ_RAD[3] = {80, 100, 120};
static const int SP_CURE_X2[3] = {2, 3, 4};
static int spell_tier_of(int lv) {
    if (g_sp_force > 0) return g_sp_force > 3 ? 2 : g_sp_force - 1;
    return lv >= g_sp_lv3 ? 2 : lv >= g_sp_lv2 ? 1 : 0;
}
