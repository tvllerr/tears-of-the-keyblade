// Sora in TotK (Tears of the Keyblade), co-op fire sync (s332 tfirefar): the pure parts of sora_totk_netfire.h (no game, no net),
// host-tested by netfire_test.c.
#pragma once
#include <stdbool.h>

// TOTK_SORA_NET_FIRE's compiled default (s334 tcoopflip3: ON after the s332 two-copy rounds r2 / r3 F1 + F2 PASS and s334's
// defaults-only round; user s333: a friend's Fire breaking crates here is fine, keep it as built). TOTK_SORA_NET_FIRE=0 = the
// driver before (nothing sent, a received wave answers as the stage-1 stub).
#ifndef TNF_DEFAULT
#define TNF_DEFAULT 1
#endif
// the start-time key: unset / empty = TNF_DEFAULT, "0..." = off, anything else = on (the drivers' usual 0|1 rule)
static inline int tnf_on_from(const char *e) { return e && *e ? *e != '0' : TNF_DEFAULT; }

// LoK sora.c fire_world_remote's clamps (neon #14 Part 2): a received radius / height to [0.05, 10] m (NaN = the low end)
static inline float tnf_clamp(float v) { return !(v >= 0.05f) ? 0.05f : v > 10.0f ? 10.0f : v; }
// LoK fire_world_remote's answer before any object is touched: 0 = go on, -1 = no world here (title / loading / menu / paused /
// fire off here), -2 = no fire functions (Tears: no world-object table / lists: sora_totk_world.h not ready)
static inline int tnf_gate(bool brk_on, bool driven, bool loading, bool wo_ready) {
    if (!brk_on || !driven || loading) return -1;
    if (!wo_ready) return -2;
    return 0;
}
// which world objects a friend's Fire touches here: the breakables that burn ('b', TotK's Fire rate by LoK's burn words), never an
// explosive barrel ('x': LoK's remote fire never runs bb_spell; its blast here would hurt the enemies near it a second time,
// on top of his own barrel's blast that shared HP already brings), never a tree / trunk / switch (the blade's only)
static inline bool tnf_kind_ok(char kind) { return kind == 'b'; }
// (s337 tfire) the gate with Sora's fire ignite (TOTK_SORA_FIRE_IGNITE, sora_totk_fireignite.h): LoK's remote wave lights the fire
// objects in reach on this game too. ign_on false = tnf_gate exactly (*do_brk = the old "go on"). ign_on true: no world here
// (not driven / loading) = -1; else 0, the fire objects lit, and the breakables part only when it can run (*do_brk).
static inline int tnf_gate_ign(bool ign_on, bool brk_on, bool driven, bool loading, bool wo_ready, bool *do_brk) {
    if (!ign_on) {
        int g = tnf_gate(brk_on, driven, loading, wo_ready);
        *do_brk = g == 0;
        return g;
    }
    *do_brk = false;
    if (!driven || loading) return -1;
    *do_brk = brk_on && wo_ready;
    return 0;
}
