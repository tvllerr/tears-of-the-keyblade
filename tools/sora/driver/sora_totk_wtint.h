// Sora in TotK (Tears of the Keyblade), s323 feet (gap audit F10): Legend of Kairi's fast-travel glow (sw-a41 runtime/sora.c
// s54 "wtint", g_wtint 1): while TotK dissolves Link for a warp, Sora gets the same ramp as a light-blue tint (the exe's
// sora_draw_tint, LoK's colour 35 / 75 / 100 %), and is not drawn at all once the value reaches wthide (98 %), as LoK's
// puppet ("gone": BotW's Link fully dissolved at 1). Link stays hidden while Sora is gone (LoK hide_link went on).
//
// LoK (sw-a41 runtime/sora.c, by name): warp_tint (sora_draw_tint by GetProcAddress), link_warp_value (BotW actor +0x4f4,
// set by the event action Demo_PlayerWarpEffectSet: warp-out 0 -> 1, arrival 1 -> 0; 0 = none, -1 = junk), the 0x1 puppet
// block (warp_tint(wv), gone = wv * 100 >= g_wt_hide; warp_tint(0) every other frame), the "[sora] warp value" probe line
// per 0.05 step. LoK's timer fallback (wtsrc 0, ev_kind) is for an unreadable value: Tears reads it, so it is not ported.
// Tears (VERIFIED static s323 feet, TotK 1.4.3 main, recon/s323/S323_HELPER_FEET.md section F10):
//   AI node OneShotEventTriggerPlayerSetModelWarpEffect (name main+0x2c27f31, vtable main+0x37eb6e0, execute
//   main+0x252e5a8; params FadeFrame (float) + WarpEffectSetType) = TotK's Demo_PlayerWarpEffectSet: it calls
//   main+0x1bd031c(pc = [[actor+0x228]+0x3a8], the player component = sora_totk_player's state), which stores
//   pc+0x11f0 = type, +0x11e0 = +0x11e4 = +0x11ec = FadeFrame, +0x11e8 = -1.0. Link's per-frame code (main+0x4c8bf0 /
//   main+0x4c9300, a switch on the type) turns it into v = 1 - pc[+0x11e0] / pc[+0x11ec] (one type: warp-out, 0 -> 1) or
//   pc[+0x11e0] / pc[+0x11ec] (the other: arrival, 1 -> 0), clamped 0..1, hands it to the model component's setter
//   main+0x1b87ac0 (MC+0x50 = v, MC+0xac |= 0x20000000; MC = [[actor+0x228]+0x280], the hide's model component) and counts
//   pc+0x11e0 down (main+0x1b0834). So MC+0x50 = TotK's warp value, LoK's actor +0x4f4.
//   Read through the exe's sora_totk_mem_read (mem_guest_readable), 3 reads an update. LoK used it only in Link state 0x1
//   (an event): here only while TotK's event flag is set (sora_totk_world_flags bit 0); else the tint is 0.
// Settings (sora_totk_cfg, read once): TOTK_SORA_WTINT=0|1 (LoK "wtint", default WTINT_DEFAULT; 0 = no read, no call:
// exactly the driver before s323), TOTK_SORA_WTR / _WTG / _WTB=<x100> (LoK wtr / wtg / wtb: 35 / 75 / 100),
// TOTK_SORA_WTHIDE=<x100> (LoK wthide 98; > 100 = never gone), TOTK_SORA_WTINT_LOG=0 (no "[wtint] warp value" lines).
// Included by sora_totk.c after the frame's draws are declared (sora_totk_party.h); game thread only.
#pragma once
#include <math.h>
#include <stdbool.h>
#include <stdint.h>

#ifndef WTINT_DEFAULT
#define WTINT_DEFAULT 1   // (LoK 1; ON after the s323 feet live PASS m2 / m3 / m4: the ramp both ways, gone, the tint)
#endif
#define WT_MC 0x280       // [actor+0x228] + 0x280 = the model component (sora_host_win.c hide: MC)
#define WT_MC_VALUE 0x50  // MC + 0x50 = the warp value (main+0x1b87ac0)
#define WT_PC 0x3a8       // [actor+0x228] + 0x3a8 = the player component (main+0x255f3d4)
#define WT_PC_LEFT 0x11e0 // pc + 0x11e0 frames left, +0x11ec FadeFrame, +0x11f0 WarpEffectSetType (main+0x1bd031c)
#define WT_HOLD_UPDATES 30   // (sora_totk.c NODRAW_SHOW)

// ---- the pure part (wtint_test.c)
// the value as LoK's link_warp_value: 0..1, else -1 (junk / none)
static float wt_value_ok(float v) { return v >= 0 && v <= 1 ? v : -1; }
// the tint amount this update + gone: LoK's 0x1 block (event = TotK's event flag); off / no event / junk = 0, not gone
static float wt_amount(bool on, bool event, float v, int hide_x100, bool *gone) {
    *gone = false;
    if (!on || !event || v < 0) return 0;
    *gone = v * 100 >= (float)hide_x100;
    return v;
}

#ifndef SORA_WTINT_HOST
typedef int (*WtReadFn)(uint64_t a, void *out, uint32_t n);
static struct {
    bool init, on, log, gone;
    int rgb[3], hide, hold;   // hold: updates Link stays hidden after a gone stretch (the drawn-frame count lags one present)
    WtReadFn rd;
    void (*tint)(float, float, float, float);
    float last_v, last_amt;
    unsigned reads_bad, gones;
} WT = {.last_v = -2};

static void wtint_init(void) {
    WT.init = true;
    const char *e = sora_totk_cfg("TOTK_SORA_WTINT");
    WT.on = e && *e ? atoi(e) != 0 : WTINT_DEFAULT;
    static const char *const K[3] = {"TOTK_SORA_WTR", "TOTK_SORA_WTG", "TOTK_SORA_WTB"};
    static const int D[3] = {35, 75, 100};   // (LoK g_wt_rgb)
    for (int i = 0; i < 3; i++) WT.rgb[i] = (e = sora_totk_cfg(K[i])) && *e ? atoi(e) : D[i];
    WT.hide = (e = sora_totk_cfg("TOTK_SORA_WTHIDE")) && *e ? atoi(e) : 98;
    WT.log = !((e = sora_totk_cfg("TOTK_SORA_WTINT_LOG")) && *e && atoi(e) == 0);
    if (!WT.on) { LOG("[wtint] off (TOTK_SORA_WTINT 0; LoK wtint 1): no warp glow on Sora"); return; }
    HMODULE exe = GetModuleHandleA(NULL);
    WT.rd = (WtReadFn)(void *)GetProcAddress(exe, "sora_totk_mem_read");
    WT.tint = (void (*)(float, float, float, float))(void *)GetProcAddress(exe, "sora_draw_tint");
    if (!WT.rd || !WT.tint) WT.on = false;
    LOG("[wtint] warp glow %s: TotK's warp value (Link's model component +0x50) as a tint %d/%d/%d %%, gone at %d %% (LoK wtint 1)%s%s",
        WT.on ? "on" : "OFF", WT.rgb[0], WT.rgb[1], WT.rgb[2], WT.hide, WT.rd ? "" : "; no sora_totk_mem_read in this exe",
        WT.tint ? "" : "; no sora_draw_tint in this exe");
}
static uint64_t wt_q(uint64_t a) {
    uint64_t v = 0;
    return a && WT.rd(a, &v, 8) == 1 ? v : 0;
}
// Link's warp value now (LoK link_warp_value): 0..1, -1 = no Link / junk
static float wt_link_value(uint64_t *pc_out) {
    uint64_t st = 0, actor = 0;
    *pc_out = 0;
    if (sora_totk_player(&st, &actor) != 1 || !actor) return -1;
    uint64_t comps = wt_q(actor + 0x228), mc = wt_q(comps + WT_MC);
    float v = -1;
    if (!mc || WT.rd(mc + WT_MC_VALUE, &v, 4) != 1) return -1;
    *pc_out = wt_q(comps + WT_PC);
    float ok = wt_value_ok(v);
    if (ok < 0 && !WT.reads_bad++) LOG("[wtint] Link's warp value read gave junk (%g): no glow", v);
    return ok;
}
// per update after the frame's draws (sora_totk.c): the tint, and Sora off once gone (LoK's 0x1 puppet block)
static void wtint_tick(unsigned wflags) {
    if (!WT.init) wtint_init();
    bool was = WT.gone;
    WT.gone = false;
    if (WT.hold > 0) WT.hold--;
    if (!WT.on) return;   // (off: no read, no call)
    uint64_t pc = 0;
    float v = wt_link_value(&pc);
    if (WT.log && (fabsf(v - WT.last_v) >= 0.05f || (v == 0) != (WT.last_v == 0) || (v < 0) != (WT.last_v < 0))) {
        float left = 0, fade = 0;
        uint32_t type = 0;
        if (pc) WT.rd(pc + WT_PC_LEFT, &left, 4), WT.rd(pc + WT_PC_LEFT + 0xc, &fade, 4), WT.rd(pc + WT_PC_LEFT + 0x10, &type, 4);
        char scr[160];
        sora_totk_screens(scr, sizeof scr);
        LOG("[wtint] warp value %.3f (event %d; player comp: %.1f of %.1f frames left, type %u) at world %.2f s, screens: %s", v,
            (int)(wflags & 1), left, fade, type, sora_totk_world_s(), scr);
        WT.last_v = v;
    }
    bool gone;
    float amt = wt_amount(true, (wflags & 1) != 0, v, WT.hide, &gone);
    if (amt != WT.last_amt || amt > 0) WT.tint(WT.rgb[0] / 100.0f, WT.rgb[1] / 100.0f, WT.rgb[2] / 100.0f, amt);   // (LoK: every frame; here on change too)
    WT.last_amt = amt;
    // gone stays through TotK's load (world flags bit 1): the player component resets to 0 there (m3: "back" at world
    // 20.65 s under LoadingFade_00 for 0.23 s, then gone again at the arrival's 1.0), so Sora never shows on the load
    if (!gone && was && (wflags & 2)) gone = true;
    if (gone) {
        if (!was) WT.gones++, LOG("[wtint] Sora gone (warp value %.3f >= %d %%): not drawn, Link stays hidden", v, WT.hide);
        sora_draw_off();
        WT.hold = WT_HOLD_UPDATES;
    } else if (was)
        LOG("[wtint] Sora back (warp value %.3f) at world %.2f s", v, sora_totk_world_s());
    WT.gone = gone;
}
// (LoK: hide_link went on while gone) + WT_HOLD_UPDATES after it, so sora_totk.c's "not drawn for 30 updates" never shows Link
// in the update before Sora's next drawn frame (s323 m2: one update of Link at world 22.73 s, warp value 0.95)
static bool wt_hold_link(void) { return WT.gone || WT.hold > 0; }
static void wtint_rest(void) {
    if (WT.on && WT.last_amt != 0 && WT.tint) WT.tint(WT.rgb[0] / 100.0f, WT.rgb[1] / 100.0f, WT.rgb[2] / 100.0f, 0);
    WT.last_amt = 0;   // (gone / hold stay: the load itself has no Link to show)
}
#endif
