// Sora in TotK (s321 menus, LOKPLAN B7): the exe bridge for Sora in TotK's own inventory (Legend of Kairi's sora_invsora.h,
// D:/SoraBotW/src/sw-a41 runtime) and for the Purah Pad on his hip (LoK sora_slatehip.h). The driver
// (tools/sora/driver/sora_totk_invsora.h, sora_totk_padhip.h) looks every call up by name: an older exe = no menu Sora, no Pad
// (logged once by the driver).
//
// TotK 1.4.3 facts (main+X = 0x7000000000 + X):
//   - The inventory's Link is the actor PouchPlayer (Pack/Actor/PouchPlayer.pack.zs, Player's ModelInfo + EquipmentUserParam,
//     ShooterParam ChangeToUIModelScene: drawn in a UI model scene; recon D:/SoraBotW/recon/s320/S320_HELPER_RECON2.md R8).
//   - The Purah Pad on Link's hip is the actor Accessory_SupportDevice (model Item_PurahPadDemo, bone Pod_C; R9). s321 menus
//     run d1 (tk_dl_para): Link's EquipmentUser slots hold NO gear actor there, so the Pad is found by name, like PouchPlayer.
//   - Actors are found in the BaseProcUnit pool (main+0x3ad6db8, 0x60 B a unit: +0x40 the actor, +0x48 its id, -1 = free),
//     as runtime/sora_world_win.c sora_totk_enemies; name [actor+0x218], id actor+0x10, state actor+0x24 (7..11 going away).
//   - An actor's model: MC = [[actor+0x228]+0x280] (+0x9c the "only the model" visible switch, +0xac |= 0x100000 re-apply:
//     sora_host_win.c model_only_visible); its world matrix M+0x1f8, M = [[[actor+0x228]+8]+0x28] (sora_attach.h).
// Safety: every guest read goes through mem_guest_readable (no blind scan: the pool walk reads only the pool's own units);
// an (actor, id) pair is checked again (id, name, state) before every use. These calls may run on the game thread (the
// player update) or on the present's paused tick (the world stands still then; sora_host_win.c's busy flag keeps the
// driver on one thread at a time).
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <windows.h>

#include "host.h"
#include "layout.h"
#include "sora_host.h"

#define SORA_API __declspec(dllexport)

#define MN_POOL_BASE 0x3ad6db8ull    // u64: the BaseProcUnit pool (sora_world_win.c UNIT_POOL_BASE)
#define MN_POOL_COUNT 0x3ad6db0ull   // u32: its unit count
enum { MN_UNIT = 0x60, MN_PROC = 0x40, MN_UID = 0x48, MN_ID = 0x10, MN_STATE = 0x24, MN_NAME = 0x218, MN_COMPS = 0x228 };

static int ok(uint64_t a, uint64_t n) { return a >= 0x10000 && a < (1ull << 47) && mem_guest_readable(a, n); }
static uint64_t q(uint64_t a) { return ok(a, 8) ? *(volatile const uint64_t *)(uintptr_t)a : 0; }
static uint32_t d(uint64_t a) { return ok(a, 4) ? *(volatile const uint32_t *)(uintptr_t)a : 0; }

static int name_is(uint64_t actor, const char *name) {
    uint64_t s = q(actor + MN_NAME);
    size_t n = strlen(name);
    if (!n || n > 63 || !ok(s, n + 1)) return 0;
    return !memcmp((const void *)(uintptr_t)s, name, n) && ((const char *)(uintptr_t)s)[n] == 0;
}
// an (actor, id) pair still names a live actor of that name (not going away)
static int actor_alive(uint64_t actor, uint32_t id, const char *name) {
    if (!ok(actor, 0x2c0) || d(actor + MN_ID) != id) return 0;
    if (d(actor + MN_STATE) - 7u < 5u) return 0;
    return !name || name_is(actor, name);
}

// The nth (0 = first) live actor named <name> in the unit pool: 1 + *actor / *id, else 0. Up to ~3000 units are read;
// a driver caches the pair and checks it with sora_totk_actor_ok, calling this again only when that fails.
SORA_API int sora_totk_find_actor(const char *name, int nth, uint64_t *actor, uint32_t *id) {
    if (!name || !*name) return 0;
    uint64_t base = q(MOD_MAIN_BASE + MN_POOL_BASE);
    uint32_t n = d(MOD_MAIN_BASE + MN_POOL_COUNT);
    if (!base || !n || n > 100000 || !ok(base, (uint64_t)n * MN_UNIT)) return 0;
    for (uint32_t i = 0; i < n; i++) {
        uint64_t u = base + (uint64_t)i * MN_UNIT;
        int32_t uid = *(volatile const int32_t *)(uintptr_t)(u + MN_UID);
        uint64_t a = *(volatile const uint64_t *)(uintptr_t)(u + MN_PROC);
        if (uid == -1 || !a || !actor_alive(a, (uint32_t)uid, name)) continue;
        if (nth-- > 0) continue;
        if (actor) *actor = a;
        if (id) *id = (uint32_t)uid;
        return 1;
    }
    return 0;
}
SORA_API int sora_totk_actor_ok(uint64_t actor, uint32_t id) { return actor_alive(actor, id, NULL); }

// The model's world matrix (M+0x1f8, row-major 3x4, column 3 = its place in metres) as the game wrote it last (or the
// attach bridge, for an actor in a live slot: sora_totk_attach_game has the game's own then). 1 = read.
SORA_API int sora_totk_actor_mtx(uint64_t actor, uint32_t id, float out[12]) {
    if (!actor_alive(actor, id, NULL) || !out) return 0;
    uint64_t m = q(q(q(actor + MN_COMPS) + 8) + 0x28);
    if (!ok(m + 0x1f8, 0x30)) return 0;
    memcpy(out, (const void *)(uintptr_t)(m + 0x1f8), 48);
    for (int i = 0; i < 12; i++)
        if (!(out[i] == out[i]) || out[i] > 1e7f || out[i] < -1e7f) return 0;
    return 1;
}

// (LoK sora_invsora.h is_restore / the hide: TotK's switch) the "only the model" switch of <actor>'s model and of each gear
// actor of its EquipmentUser (the PouchPlayer wears Link's gear the same way: R8), as sora_host_win.c hide_link_frame does
// for Link. visible 0 = hidden. Returns the models written (0 = none: bad pair / no model component).
static int mc_visible(uint64_t actor, int visible) {
    uint64_t mc = q(q(actor + MN_COMPS) + 0x280);
    if (!ok(mc + 0x9c, 0x14)) return 0;
    *(volatile uint8_t *)(uintptr_t)(mc + 0x9c) = visible ? 1 : 0;
    __atomic_fetch_or((uint32_t *)(uintptr_t)(mc + 0xac), 0x100000u, __ATOMIC_RELAXED);
    return 1;
}
SORA_API int sora_totk_actor_show(uint64_t actor, uint32_t id, int visible) {
    if (!actor_alive(actor, id, NULL)) return 0;
    int n = mc_visible(actor, visible);
    uint64_t eu = q(q(actor + MN_COMPS) + 0x230);
    if (!ok(eu + 0x20, 8 * 0x18)) return n;
    for (int s = 0; s < 8; s++) {   // (sora_host_win.c link_gear: handle entry +8, id +0x10; actor [entry+0x40] when [entry+0x48] == id)
        uint64_t h = eu + 0x20 + (uint64_t)s * 0x18;
        int32_t gid = *(volatile const int32_t *)(uintptr_t)(h + 0x10);
        uint64_t e = q(h + 8);
        if (gid == -1 || !ok(e + 0x40, 0x10) || *(volatile const int32_t *)(uintptr_t)(e + 0x48) != gid) continue;
        uint64_t g = q(e + 0x40);
        if (!ok(g + 0x24, 4) || d(g + 0x24) - 7u < 5u) continue;
        n += mc_visible(g, visible);
    }
    return n;
}
// (LoK sora_invsora.h isopa: "also the preview actor's opacity") the model's alpha, as the game's OneShotSetAlpha setter
// main+0x1b883a8 writes it (MC+0x5c = alpha, MC+0xac |= 0x20000 when it changed; s318 ghidra out/vis3.c), on <actor> and its
// EquipmentUser gear. s321 menus FULL shot f1: with the visible switch alone the PouchPlayer still showed its bare head,
// torso and one arm (flat lit): the inventory re-enables body shapes each frame (GUESS: its armour preview). The s318 hide
// research avoided alpha 0 for Link because it stops his gear following his bones (main+0x31f548): the menu preview does not
// need that. *old (may be NULL) = the actor's own alpha before (for the restore). Returns the models written.
static int mc_alpha(uint64_t actor, float a, float *old) {
    uint64_t mc = q(q(actor + MN_COMPS) + 0x280);
    if (!ok(mc + 0x5c, 0x54)) return 0;
    volatile float *p = (volatile float *)(uintptr_t)(mc + 0x5c);
    if (old) *old = *p;
    if (*p != a) {
        *p = a;
        __atomic_fetch_or((uint32_t *)(uintptr_t)(mc + 0xac), 0x20000u, __ATOMIC_RELAXED);
    }
    return 1;
}
SORA_API int sora_totk_actor_alpha(uint64_t actor, uint32_t id, float a, float *old) {
    if (!actor_alive(actor, id, NULL) || !(a >= 0 && a <= 1)) return 0;
    int n = mc_alpha(actor, a, old);
    uint64_t eu = q(q(actor + MN_COMPS) + 0x230);
    if (!ok(eu + 0x20, 8 * 0x18)) return n;
    for (int s = 0; s < 8; s++) {
        uint64_t h = eu + 0x20 + (uint64_t)s * 0x18;
        int32_t gid = *(volatile const int32_t *)(uintptr_t)(h + 0x10);
        uint64_t e = q(h + 8);
        if (gid == -1 || !ok(e + 0x40, 0x10) || *(volatile const int32_t *)(uintptr_t)(e + 0x48) != gid) continue;
        uint64_t g = q(e + 0x40);
        if (!ok(g + 0x24, 4) || d(g + 0x24) - 7u < 5u) continue;
        n += mc_alpha(g, a, NULL);
    }
    return n;
}
// The model component's switches for a log: *vis = MC+0x9c, *inherit = MC+0x108 bit 11 (copies the parent model's switch,
// sora_host_win.c gear_inherit). 1 = read.
SORA_API int sora_totk_actor_vis(uint64_t actor, uint32_t id, int *vis, int *inherit) {
    if (!actor_alive(actor, id, NULL)) return 0;
    uint64_t mc = q(q(actor + MN_COMPS) + 0x280);
    if (!ok(mc + 0x5c, 0xc0)) return 0;
    if (vis) *vis = *(volatile const uint8_t *)(uintptr_t)(mc + 0x9c);
    if (inherit) *inherit = (*(volatile const uint16_t *)(uintptr_t)(mc + 0x108) >> 11) & 1;
    return 1;
}
// (research log) MC +0x9c, +0xac (the dirty bits: 20 = visible re-apply, 17 = alpha), +0x5c alpha
SORA_API int sora_totk_actor_mc(uint64_t actor, uint32_t id, unsigned *vis, unsigned *dirty, float *alpha) {
    if (!actor_alive(actor, id, NULL)) return 0;
    uint64_t mc = q(q(actor + MN_COMPS) + 0x280);
    if (!ok(mc + 0x5c, 0xc0)) return 0;
    if (vis) *vis = *(volatile const uint8_t *)(uintptr_t)(mc + 0x9c);
    if (dirty) *dirty = *(volatile const uint32_t *)(uintptr_t)(mc + 0xac);
    if (alpha) *alpha = *(volatile const float *)(uintptr_t)(mc + 0x5c);
    return 1;
}
