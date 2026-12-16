// Sora in TotK (Tears of the Keyblade), s337 tfire (J9 gap #6): the pure parts of sora_totk_fireignite.h (no game), host-tested
// by fireignite_test.c. Legend of Kairi's rule (D:/SoraBotW/src/sw-a41 runtime/sora.c fire_world_body, g_fire_obj_r).
#pragma once
#include <stdbool.h>
#include <stdint.h>

// TOTK_SORA_FIRE_IGNITE's compiled default: 1 since s342 (tfire3c 4 lab rounds PASS + TFIRE3 5b) = Sora's Fire lights campfires /
// pots / torches (LoK fire world); TOTK_SORA_FIRE_IGNITE=0 = nothing lit (the driver before). An exe without sora_totk_ignite = off.
#ifndef FI_DEFAULT
#define FI_DEFAULT 1
#endif
#define FI_OBJ_R 2.6f     // m: LoK g_fire_obj_r (live "set firer"), the fire objects' reach from the caster's feet (horizontal)
#define FI_DY_LO -1.5f    // m: LoK fire_world_body skips an object more than 1.5 m below the feet ...
#define FI_DY_HI 3.0f     // ... or more than 3 m above them
#define FI_LIST_R 20.0f   // m: LoK linkpos.c FIRE_DIST, the fire-object list's reach from Link

// the start-time key: unset / empty = FI_DEFAULT, "0..." = off, anything else = on (the drivers' usual 0|1 rule)
static inline int fi_on_from(const char *e) { return e && *e ? *e != '0' : FI_DEFAULT; }

// LoK fire_world_body's test for one fire object o against the caster's feet c (it skips dx^2+dz^2 > r^2, dy < -1.5, dy > 3)
static inline bool fi_in_reach(const float o[3], const float c[3]) {
    float dx = o[0] - c[0], dz = o[2] - c[2], dy = o[1] - c[1];
    return !(dx * dx + dz * dz > FI_OBJ_R * FI_OBJ_R || dy < FI_DY_LO || dy > FI_DY_HI);
}
// LoK linkpos.c fire_note: the list keeps objects within FIRE_DIST of Link (3D distance, link_dist)
static inline bool fi_in_list(const float o[3], const float link[3]) {
    float dx = o[0] - link[0], dy = o[1] - link[1], dz = o[2] - link[2];
    return dx * dx + dy * dy + dz * dz <= FI_LIST_R * FI_LIST_R;
}
// (s339 tfire3b) the ignite is called only on an actor that runs: BaseProc state (actor +0x24, TOTK_HOOKS_MAP) == 4. A paused
// (6) / asleep (5) / still-building (0..3) actor's chemical is not updated, so TotK's request byte would stay set until the game
// runs it again (s339 lab: +0x86 = 02 for the whole run on two paused static torches) and could light it then, long after the
// cast (GUESS risk). read = the state could be read; unreadable = no call.
#define FI_PROC_RUN 4u
static inline bool fi_state_ok(bool read, uint32_t st) { return read && st == FI_PROC_RUN; }
// sora_totk_ignite's 1 / 2 = the request was set ("asked"; LoK's FW.ignite(...) <= 0 = skipped). NOT "lit": its 1 (TotK's
// burning query true in the same frame) also came on a FireWoodDie that never burned (s339 tfire3 r2)
static inline bool fi_asked(int rc) { return rc > 0; }
// (s339 tfire3b) "lit" is counted only from the read-back FI_CHECK_S later: sora_totk_chem_state(which 1) == 1 (burning)
static inline bool fi_lit(int readback) { return readback == 1; }
