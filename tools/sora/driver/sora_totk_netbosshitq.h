// Sora in TotK (Tears of the Keyblade), s334 tbosshitq: the glue of sora_totk_netbosshitq_core.h (why + LoK's rule there).
// Included by sora_totk_netboss.h right before nb_frame (it uses NB, HL, nb_apply_hits, nb_lg, g_tnop_body_off).
// nb_frame (the net step after the update, the game thread: sora_mod_frame -> tnet_frame) calls nbq_frame after its ownership
// pass and BEFORE nb_send_states, so this tick's STATE already carries the HP the friend's hits left.
#pragma once
#include "sora_totk_netbosshitq_core.h"

static struct {
    bool key, was_off;
    uint32_t applied, drains, menus;   // hits applied behind our menu / net steps that applied some / menus that had some
    uint32_t menu_applied;             // this menu's
} NBQ;

static void nbq_init(void) {
    const char *e = sora_totk_cfg("TOTK_SORA_NETBOSS_MENUHITS");
    NBQ.key = e && *e ? atoi(e) != 0 : TNB_MENUHITS_DEFAULT;
    LOG("[netboss] friend hits behind our menu (TOTK_SORA_NETBOSS_MENUHITS) %s", NBQ.key
        ? "ON: with the world running behind our menu (netnopause) they land on the net step and the boss keeps fighting (LoK: the enemies run behind the menu)"
        : "off: they wait for the Heartless tick (the 9th on is dropped while our menu is up), the boss stands behind our menu");
}

static void nbq_frame(bool paused) {
    if (!NBQ.key || paused) return;   // (key off: nothing read, nothing applied: exactly as before; TotK paused: the world stops, as LoK's)
    bool off = g_tnop_body_off;
    if (!off && NBQ.was_off && NBQ.menu_applied && (NB.log || NH.log))
        LOG("[netboss] our menu closed: %u friend hit(s) landed behind it (all so far %u in %u net steps, %u menus)", NBQ.menu_applied,
            NBQ.applied, NBQ.drains, NBQ.menus);
    if (!off) { NBQ.was_off = false, NBQ.menu_applied = 0; return; }
    if (!NBQ.was_off) NBQ.was_off = true, NBQ.menu_applied = 0;
    for (int i = 0; i < HL_MAX; i++) {
        NbObj *n = &NB.o[i];
        TnbqIn in = {.key = NBQ.key, .on = NB.on || NH.on, .net_on = NET.on, .paused = paused, .body_off = g_tnop_body_off,
                     .owner = n->role == NBR_OWNER, .used = HL.o[i].used, .nhq = n->nhq,
                     .loading = NET.loading};   // (s334 tbossbrain, review334m B3: never on a load)
        if (!tnbq_drain_now(&in)) continue;
        int q = n->nhq;
        if (!NBQ.menu_applied) NBQ.menus++;
        nb_apply_hits(i);   // (the owner's own path: hl_take_hit_ex = the reaction, shared HP, the kill + its pay; same thread as heartless_late)
        NBQ.applied += (uint32_t)q, NBQ.menu_applied += (uint32_t)q, NBQ.drains++;
        if (nb_lg(n)) LOG("[netboss] behind our menu: %d friend hit(s) on %s #%d taken on the net step (HP %d / %d)", q, hl_kind(&HL.o[i])->name, i,
            HL.o[i].hp, HL.o[i].hp_max);
    }
}
