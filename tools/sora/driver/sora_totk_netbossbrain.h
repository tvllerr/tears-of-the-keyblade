// Sora in TotK (Tears of the Keyblade), s334 tbossbrain: the co-op glue of "the boss keeps fighting behind our menu"
// (pure rules + LoK's answer: sora_totk_netbossbrain_core.h; the pay queue, the blow floor and the body's top:
// sora_totk_heartless.h). Plan sb/s334/tbossbrain/PLAN.md, review recon/s334/S334_REVIEW_334N.md.
// Included by sora_totk_netboss.h right after sora_totk_netbosshitq.h (it uses NBQ.key, NB, NH, NET, g_tnop_body_off).
//
// hlb_behind_tick: called from sora_mod_frame's body-off branch (sora_totk.c, the comma chain after paused_tick), the same
// game thread + busy flag as heartless_late in the body. Never from sora_mod_present (TotK really paused: the boss stops too).
// It runs heartless_late on its own clock with g_hl_behind set: the owner's brain (friend hits each tick + the target), a
// friend's puppet on us when WE sit in a menu, the attacks (the floor rule), the orbs / room / shockwave, the draw
// (TOTK_SORA_NETBOSS_MENUDRAW). Skipped behind the menu: the Debug-menu spawn, the repel, the ballroom capture's servo + blow.
// Key: TOTK_SORA_NETBOSS_MENUHITS (read once in nbq_init; default 0 = nothing here runs, no hook set: exactly as before).
// Lab knob TOTK_SORA_NETBOSS_MENUDRAW (start, default 1; only with MENUHITS 1): 0 = behind the menu the boss and its
//   chandelier are hidden (hl_hide / hl_room_off when the menu stretch draws them), drawn again at the first body tick.
//   It does NOT cover the boss's effects (fx started behind the menu still show) nor its SE.
#pragma once
#include "sora_totk_netbossbrain_core.h"

static struct {
    double last_t;      // the brain's own world time (hlb_kh); < 0 = a new stretch
    uint32_t upd;       // g_tnet_upd of the last behind tick (a gap = a new stretch)
    uint32_t ticks, stretches;
} HBB = {.last_t = -1};

static bool hlb_pay_waits_now(void) { return hlb_pay_waits(NBQ.key, g_tnop_body_off); }

static void hlb_init(void) {   // (from nbq_init, after NBQ.key)
    const char *e = sora_totk_cfg("TOTK_SORA_NETBOSS_MENUDRAW");
    g_hl_menu_draw = !(e && *e) || atoi(e) != 0;
    if (!NBQ.key) return;   // (key 0: no hook, g_hl_behind never set)
    g_hl_pay_waits = hlb_pay_waits_now;
    LOG("[bossbrain] the boss keeps fighting behind our menu (TOTK_SORA_NETBOSS_MENUHITS 1): its brain on its own clock, blows on a player in "
        "his menu never take the last quarter heart, a kill's Get Bonus / EXP wait for the close; drawn behind the menu: %s (TOTK_SORA_NETBOSS_MENUDRAW)",
        g_hl_menu_draw ? "yes" : "no (hidden)");
}

static void hlb_behind_tick(void) {
    if (!NBQ.key) return;   // (key 0: one bool, nothing read)
    float p[3];
    double t = sora_totk_world_s();
    bool world = sora_totk_link_pos(p) && t >= 0;
    unsigned wf = world ? sora_totk_world_flags() : 0;
    if (!world || (wf & SORA_WORLD_LOADING)) hl_payq_drop(!world ? "no world behind the menu" : "a load behind the menu");   // (review334n 1)
    HlbGateIn g = {.key = NBQ.key, .on = NB.on || NH.on, .net_on = NET.on, .body_off = g_tnop_body_off, .world = world,
                   .loading = (wf & SORA_WORLD_LOADING) != 0};
    if (!hlb_behind_on(&g)) { HBB.last_t = -1; return; }
    if (HBB.upd + 1 != g_tnet_upd || !HBB.ticks) {
        HBB.last_t = -1, HBB.stretches++;
        if (NB.log || NH.log || g_hl_log)
            LOG("[bossbrain] behind our menu: the boss's brain runs (stretch %u, %d out, world %.2f s)", HBB.stretches, hl_count(), t);
    }
    HBB.upd = g_tnet_upd;
    float kh = hlb_kh(t, &HBB.last_t, KH_FPS);
    g_hl_behind = true;
    heartless_late(kh, p, wf, t);
    g_hl_behind = false;
    HBB.ticks++;
}
