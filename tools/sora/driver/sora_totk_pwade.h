// Sora in TotK (Tears of the Keyblade), s322 lokgaps item 1: Donald + Goofy WADE, as in Legend of Kairi. Included by
// sora_totk_party.h (its world ray callback). The pure part (host test pwade_test.c) needs only stdint.h.
//
// LoK (sw-a41 runtime/linkpos.c linkpos_raycast): BotW's ray helper casts only the static ground layers 8 / 10 / 9 / 2 / 12
// (ground, ground objects, trees); water is none of them, so the party core's floor ray (sora_party.h party_cast /
// party_spawn_spot) goes through a pond's surface to its bed and the members wade (LoK s87c then ghosts the part under
// the water: sora_totk_ghost.h ghost_party_member). Tears' ray (runtime/sora_host_win.c sora_totk_raycast: Link's own
// ground probe query, layer 0x26) stops at the water surface, so they stood ON the water (recon/s321/S321_HELPER_GHOST.md
// section 6: feet y 30.39 vs surface 30.41).
// Tears, same result as LoK: the exe's sora_totk_raycast_layer (s322) gives the hit's material (query +0x48, TotK's
// HitMaterial). A hit on TotK's water material (0x26) is cast again from the same start with PW_DRY_LAYER, a layer of the
// game's own ray calls that passes through water; its hit (the bed) is the answer, or a miss as LoK's over deep water.
// Every other hit (dry land: the first hit is not water) is exactly the s321 hit.
// Measured s322 (lokgaps runs wd2 / wd4, the pool Beneath Hyrule Castle, prologue profile, scripted walk):
//   layer 0x26: the water surface y 30.409, material 0x26 (= Link's Cct water surface 30.41) -> PW_WATER_MAT VERIFIED
//   layers 0x20 / 0x25 / 0x80 / 0x2c: the pool bed (y 30.067 / 29.948 / 29.776 at three spots), material 0x1; layer 0xb: water
//   a cast that STARTS under the surface (2 / 10 / 50 cm) or goes UP from under it still hits the surface: TotK's water is a
//   volume, a step-through-and-cast-again cannot reach the bed (why a second layer, not a second start point)
// Keys (sora_totk_cfg, read once by party_init): TOTK_SORA_PARTY_WADE (PW_DEF; 0 = the water stops the ray, exactly the
// s321 call), TOTK_SORA_PARTY_WADE_LOG=1 (a "[party] wade" line per water hit, rate-limited), TOTK_SORA_PARTY_WADE_PROBE=1
// (TEST AID: the layer table above for the first 3 water hits). An exe without sora_totk_raycast_layer: the old call, one line.
#pragma once
#include <stdint.h>

#ifndef PW_DEF
#define PW_DEF 1   // (s322 lokgaps: LoK's wading, ON after the live PASS wd5: member feet 30.05 under the surface 30.41)
#endif
#define PW_WATER_MAT 0x26u   // TotK's water HitMaterial (VERIFIED s322 wd2 / wd4)
#define PW_LAYER_FIRST (-1)  // the exe's own layer (0x26, Link's ground probe's: the s321 ray)
#define PW_DRY_LAYER 0x25    // through the water (VERIFIED s322 wd4 at the pool). GUESS: which of 0x20 / 0x25 / 0x80 / 0x2c is
                             // closest to 0x26 on dry ground; 0x25 = the layer of Link's own ground probe's second (shape) check

typedef int (*PwRayLayerFn)(const float from[3], const float to[3], float hit[3], float normal[3], uint32_t *mat, int layer);

// One floor / wall cast a -> b as LoK's (no water): 1 = a hit on something that is not water (h / n / *mat set), 0 = none.
// *wet = 1 when the first hit was water (then the dry layer's answer is used), else 0.
static int pw_cast(PwRayLayerFn f, uint32_t water, int dry_layer, const float a[3], const float b[3], float h[3], float n[3],
                   uint32_t *mat, int *wet) {
    uint32_t m = 0;
    *wet = 0;
    if (f(a, b, h, n, &m, PW_LAYER_FIRST) != 1) return 0;
    *mat = m;
    if (m != water) return 1;
    *wet = 1;
    m = 0;
    if (f(a, b, h, n, &m, dry_layer) != 1 || m == water) return 0;   // (deep water / water again: LoK's miss)
    *mat = m;
    return 1;
}
