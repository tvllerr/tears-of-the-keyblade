// Sora in TotK (Tears of the Keyblade), s334 tbosshitq: the pure rule of "a friend's hits on our co-op boss land while the
// world runs behind our menu" (sora_totk_netbosshitq.h is the glue). Host-tested by netbosshitq_test.c. No game, no socket.
//
// Why: the owner applies a friend's queued HITs (sora_totk_netboss.h nb_tick_hook -> nb_apply_hits) only from the Heartless
// tick (sora_totk.c sora_mod_frame_body -> heartless_late). With co-op "menus don't pause" (sora_totk_netnopause.h) the world
// runs behind the owner's menu but sora_mod_frame runs the paused tick instead of the body (g_tnop_body_off), so that tick
// never comes: the 8-slot queue (NB_HITQ) fills and the rest of the friend's hits are dropped (s334 tnopause3 f3s4: 15 lost
// in a 32 s KH2 camp).
// LoK (sw-a41 runtime/sora_nopause.h, s289): behind the menu "the world runs: enemies, physics" in a room with a friend, and a
// friend's hit on an enemy goes to the exe's damage queue (sora_net_edmg.h net_edmg_recv -> linkpos_edmg_apply), which the
// enemy's own update applies: it lands while the owner sits in a menu. LoK has no co-op Heartless (sora_heartless.h removes
// them while a friend is connected), so this is LoK's enemy rule on the Tears boss: the hits land on the net step (the same
// game-thread update, sora_mod_frame -> tnet_frame -> nb_frame), with the boss's own reaction, shared HP and kill.
// (s334 tbossbrain) the boss's brain now runs behind the owner's menu too (sora_totk_netbossbrain.h, the same key).
//
// Key TOTK_SORA_NETBOSS_MENUHITS (read once; compiled default TNB_MENUHITS_DEFAULT = 1 since s336 bb: after-merge lab r1 PASS
// on t336-bb; 0 = exactly as before, the hits wait in the queue for the body's tick and the 9th on is dropped). Only acts
// while netnopause is 1 (the owner's menu does not pause the world).
#pragma once
#include <stdbool.h>

#ifndef TNB_MENUHITS_DEFAULT
#define TNB_MENUHITS_DEFAULT 1
#endif

typedef struct {
    bool key;        // TOTK_SORA_NETBOSS_MENUHITS
    bool on;         // NB.on || NH.on (the co-op bosses / Heartless)
    bool net_on;     // NET.on
    bool paused;     // nb_frame's paused tick (TotK paused: the world stops, LoK's enemies too): never
    bool body_off;   // g_tnop_body_off: this update's body was replaced by the paused tick (the world runs behind our menu)
    bool owner;      // the object is ours (NBR_OWNER)
    bool used;       // its Heartless object is live (HlObj.used)
    int nhq;         // friend hits waiting
    bool loading;    // (s334 tbossbrain, review334m B3) NET.loading: a load is about to remove the Heartless: never
} TnbqIn;

// true = apply this object's waiting friend hits now, on the net step
static inline bool tnbq_drain_now(const TnbqIn *in) {
    return in->key && in->on && in->net_on && !in->paused && in->body_off && in->owner && in->used && in->nhq > 0 && !in->loading;
}
