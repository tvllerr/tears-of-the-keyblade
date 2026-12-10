// sora_net_magfix2.h (s312 magfix2): the glue of netmagletgo / netmagstay / netmagload (why + rules:
// sora_net_magfix2_core.h, from recon/s311/S311_REVIEW_MAGREV.md F2 / N1 / N2). Included by sora_net_objs.h after the cores
// (uses NoOwn, NO_HELD_MS, LOG). Every key 0 = the calls of today, nothing read or written.
#pragma once
#include "sora_net_magfix2_core.h"

static int g_net_mag_letgo;  // live netmagletgo 0|1 (default 0)
static int g_net_mag_stay;   // live netmagstay 0|1 (default 0)
static int g_net_mag_load;   // live netmagload 0|1 (default 0)
static struct { uint32_t letgo, stay, load_ended; } MF2;

// the Magnesis follow's frame of a friend's breakable, right before its "over" end (step 2 = his records stopped NO_HOLD
// frames ago): key 1 = his hold counts NO_HELD_MS from now, so netmaglife's guard outlives our let-go mid-air
static void mf2_last(NoOwn *o, int step, uint64_t now, const char *name, uint32_t h, bool log) {
    uint64_t was = o->his_until;
    o->his_until = mf2_letgo_until(g_net_mag_letgo != 0, step, o->his_until, now, NO_HELD_MS);
    if (o->his_until == was) return;
    MF2.letgo++;
    if (log) LOG("[net] objs: %s %#x: his records stopped mid-carry: let go here; his hold (and netmaglife's guard) lasts %.1f s more (netmagletgo)\n",
                 name, h, (double)(o->his_until - now) / 1000.0);
}
// no_fol_mode's magbrk argument for a friend's Magnesis-held breakable (key 0 = netmagbrk)
static bool mf2_brk(bool magbrk, bool life_on, bool guarded, bool log, const char *name, uint32_t h) {
    bool b = mf2_magbrk(g_net_mag_stay != 0, magbrk, life_on, guarded);
    if (b != magbrk && ++MF2.stay % 300 == 1 && log)  // (the first frame, then every 300th: a full table lasts)
        LOG("[net] objs: %s %#x: held by a friend, but netmaglife does not guard it (table full / write refused): stays put, his rest is put there (netmagstay; %u frames)\n",
            name, h, MF2.stay);
    return b;
}
static bool mf2_key(const char *key, int v) {
    if (!strcmp(key, "netmagletgo")) {
        if (g_net_mag_letgo == (v != 0)) return true;
        g_net_mag_letgo = v != 0;
        LOG("[net] objs: netmagletgo %d (%s)\n", g_net_mag_letgo, g_net_mag_letgo
            ? "a friend's Magnesis breakable let go here because his records stopped stays his (and guarded) 4 s after the let-go"
            : "off: his hold ends 4 s after his last HELD record, as before");
    } else if (!strcmp(key, "netmagstay")) {
        if (g_net_mag_stay == (v != 0)) return true;
        g_net_mag_stay = v != 0;
        LOG("[net] objs: netmagstay %d (%s)\n", g_net_mag_stay, g_net_mag_stay
            ? "with netmaglife on, a friend's Magnesis breakable it cannot guard stays put (no warp); his rest is put there"
            : "off: netmagbrk alone decides the warp, as before");
    } else if (!strcmp(key, "netmagload")) {
        if (g_net_mag_load == (v != 0)) return true;
        g_net_mag_load = v != 0;
        LOG("[net] objs: netmagload %d (%s)\n", g_net_mag_load, g_net_mag_load
            ? "a load ends each netmaglife guard with the alive check (its own life back if it is still there)"
            : "off: a load drops the guards unwritten, as before");
    } else
        return false;
    return true;
}
static void mf2_diag(void) {
    LOG("[net] objs: magfix2 (s312): netmagletgo %d (let-gos kept his %u), netmagstay %d (frames kept put, not guarded %u), netmagload %d (guards ended at a load %u)\n",
        g_net_mag_letgo, MF2.letgo, g_net_mag_stay, MF2.stay, g_net_mag_load, MF2.load_ended);
}
