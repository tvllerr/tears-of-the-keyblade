// Sora in TotK (Tears of the Keyblade), s320 layout: KH2's face buttons on the gamepad, by position as KH2 on a PS2 pad
// and as Legend of Kairi (Sora in BotW, sw-a41 runtime/sora.c: "bottom B = jump (KH2 Cross), right A = attack (Circle),
// left Y = dodge roll / guard (Square), top X = reaction (Triangle)"). USER DECISION s320: "Full KH2 / LoK layout:
// Cross jump, Circle attack, Square guard/roll/glide, Triangle talk/pick up (KH2's reaction). TotK's other buttons move
// to fit, like Legend of Kairi."
//
// Pure tables + rules (no Win32, no game): runtime/input.c poll_merged applies them to the gamepad's four face buttons
// (and an input script's SOUTH / EAST / WEST / NORTH lines) when TOTK_SORA_LAYOUT=1 (runtime/sora_input_win.c
// sora_input_layout_on). The game AND Sora's driver then read the same Switch buttons, so the driver keeps reading TotK's
// names (sora_totk_pad): Y = the combo, B = the guard / roll / glide (tools/sora/driver/sora_totk_layout.h).
// Host test: tools/sora/inputprobe/sora_layout_test.c.
//
// Two tables, picked per press (sora_input_layout_field):
//   FIELD (the player update runs, no event / load / menu screen): Cross (south) = X = TotK's jump, Circle (east) = Y =
//         TotK's attack = Sora's combo, Square (west) = B = Sora's guard / Dodge Roll / Glide (the driver blocks it from
//         TotK while Sora could use it; elsewhere, e.g. climbing or swimming, it is TotK's B: let go, sprint, cancel),
//         Triangle (north) = A = TotK's talk / pick up / interact (KH2's reaction command).
//   MENU  (TotK paused / map / inventory, the title, an event or a talk, KH2's pause menu): by position as KH2 and as
//         LoK's BotW menus (Nintendo by position): Circle (east) = A = confirm, Cross (south) = B = back, Square (west) = Y,
//         Triangle (north) = X.
// A face button keeps the Switch button it pressed until it is released (the latch), so a menu that opens or closes
// mid-press never turns a held button into a fresh press of another one.
#pragma once
#include <stdint.h>

#include "input_map.h"

enum { SORA_LAYOUT_FACES = 4 };   // PAD_SOUTH, PAD_EAST, PAD_WEST, PAD_NORTH (input_map.h), index = pad - PAD_SOUTH
_Static_assert(PAD_EAST == PAD_SOUTH + 1 && PAD_WEST == PAD_SOUTH + 2 && PAD_NORTH == PAD_SOUTH + 3, "face order");

static const uint8_t k_sora_layout_field[SORA_LAYOUT_FACES] = {B_X, B_Y, B_B, B_A};
static const uint8_t k_sora_layout_menu[SORA_LAYOUT_FACES] = {B_B, B_A, B_Y, B_X};

// The world counts as "field" while the player update ran within this many ms (TotK's pause, map and inventory stop it,
// s320 pauseprobe: ~110 ms after the press) and no world flag is set (runtime/sora_world.h: 1 event, 2 loading, 4 menu
// screen). A hitch longer than this maps a NEW press by the menu table (a held one keeps its latch).
#define SORA_LAYOUT_UPDATE_MS 250

typedef struct { uint8_t bit[SORA_LAYOUT_FACES]; } SoraLayoutLatch;   // 1 + the Switch bit a held face presses, 0 up

// down[i] != 0 for the face buttons held (south, east, west, north); field = 1 for the FIELD table. Returns the Switch
// button bits the face buttons press now.
static inline uint64_t sora_layout_face(SoraLayoutLatch *l, const uint8_t down[SORA_LAYOUT_FACES], int field) {
    uint64_t b = 0;
    for (int i = 0; i < SORA_LAYOUT_FACES; i++) {
        if (!down[i]) { l->bit[i] = 0; continue; }
        if (!l->bit[i]) l->bit[i] = (uint8_t)(1 + (field ? k_sora_layout_field[i] : k_sora_layout_menu[i]));
        b |= 1ull << (l->bit[i] - 1);
    }
    return b;
}

// since_update_ms: ms since the latest player update began (-1 before the first); world_flags: sora_totk_world_flags
static inline int sora_layout_field_pick(int since_update_ms, unsigned world_flags) {
    return since_update_ms >= 0 && since_update_ms < SORA_LAYOUT_UPDATE_MS && !(world_flags & 7u);
}
