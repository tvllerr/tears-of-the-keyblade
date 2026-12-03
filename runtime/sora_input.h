// Sora in TotK: the pad tap and the block of Link's input (runtime/sora_input_win.c), the driver DLL's view of the pad.
// Windows only for now (the driver DLL is), like sora_host.h.
#pragma once

#include <stdint.h>

// What the driver reads with sora_totk_pad: the player's pad as the game's reads saw it BEFORE the block. Buttons are
// input_poll's HidNpadButton bits (input.h: A 0, B 1, X 2, Y 3, L-stick click 4, R-stick click 5, L 6, R 7, ZL 8, ZR 9,
// Plus 10, Minus 11, d-pad Left 12 Up 13 Right 14 Down 15, left stick directions 16-19, right stick 20-23); keyboard,
// mouse buttons, gamepad and TOTK_INPUT_SCRIPT are merged into them by input.c. Sticks -32767..32767, up +y.
typedef struct SoraTotkPad {
    uint32_t size;       // the caller sets sizeof(SoraTotkPad); a smaller (older) struct gets only its own fields
    uint32_t reads;      // game pad reads since the driver's last sora_totk_pad call (0: the game read no pad meanwhile)
    uint64_t held;       // buttons down in the newest read
    uint64_t pressed;    // buttons that went down in any read since the last call (a tap shorter than a frame counts)
    uint64_t released;   // buttons that went up in any read since the last call
    int32_t lx, ly, rx, ry;   // the sticks of the newest read
    uint64_t blocked;    // the buttons the newest read kept from the game (sora_totk_block + the held-on part)
    uint64_t seq;        // game pad reads since the start
} SoraTotkPad;

// ov_input.c npad_states, after input_poll, for each live read the game makes: records the tap, then removes the
// blocked buttons (and zeroes a stick whose direction bits are blocked). Any thread.
void sora_input_game_read(uint64_t *buttons, int32_t *lx, int32_t *ly, int32_t *rx, int32_t *ry);

#ifdef _WIN32
// The driver's calls (exported from totk.exe into totk.dll.a).
// Latches the pad: fills *out and starts the next "since the last call" window, so the driver calls it ONCE per
// sora_mod_frame. 1 once the game has read the pad at least once, else 0 (*out zeroed but for size).
__declspec(dllexport) int sora_totk_pad(SoraTotkPad *out);
// The buttons the game must not see (same bits; 16-19 also zero the left stick, 20-23 the right stick). Holds until the
// next call, at most SORA_BLOCK_HOLD_READS game pad reads after it: the driver renews it every player update (the game
// reads the pad about twice per update, s319), so a driver that stops calling (unloaded, the player update paused by a
// menu or a load while the game still reads the pad) gives the pad back by itself. Counted in reads, not wall time: a
// menu gets its presses back after a few reads, and a long hitch (no reads) cannot let one press through. 0 = block
// nothing.
// A button blocked while held stays blocked until it is released, so a block that ends mid-press never lets the
// game see a fresh press it did not get (Link would swing at the end of Sora's combo).
// RULE: block a button for as long as Sora could use it (the combo blocks Y every update while it is on), never as a
// reaction to a press. The game takes the press in the same read that records it for sora_totk_pad, before the driver
// sees it, so a block set after the press comes too late: Link has already seen it.
__declspec(dllexport) void sora_totk_block(uint64_t mask);
// (s320 menu A2) Presses FOR the game: ORs mask (same bits; only the buttons 0-15 are kept, stick bits are dropped and
// no stick value is changed) into each of the next `reads` live game pad reads, AFTER the block (an injected button
// reaches the game even while it is blocked). The game sees it held for those reads and released after (unless the
// player holds it, unblocked): a press is an edge, so for a fresh press the button must be up in the read before
// (a blocked button is up for the game). Use 4 reads for a tap (s320 run 2: a 1-read + in free play did NOT open the
// pause; 2-3 not tried; the game reads the pad about twice per update, and about once per present while its pause is
// open). A new call REPLACES a pending one (mask 0 or reads <= 0 cancels it); reads is clamped to SORA_INJECT_MAX_READS.
// Not seen by sora_totk_pad (the tap is the player's pad). Any thread:
// sora_mod_frame or sora_mod_present (runtime/sora_present.h). Use: close TotK's pause with + after KH2's pause menu.
// One log line on the first inject; each call and each injected read with TOTK_SORA_INPUT_LOG=1.
// MEASURED s320 (tools/sora/pauseprobe, Sky Island save): + (4 reads) in free play opens TotK's pause (PauseMenuBG_00 +
// Pouch_00 on the first tab; the player update stops ~110 ms later); + or B (4 reads) there closes it (the world runs
// ~15 ms later), also through a full block renewed from sora_mod_present.
// DRIVER: like sora_totk_pad / sora_totk_block, rename this prototype away before including this header and declare it
// __declspec(dllimport) (tools/sora/driver/sora_totk_combo.h, tools/sora/pauseprobe/sora_pauseprobe.c).
__declspec(dllexport) void sora_totk_inject(uint64_t mask, int reads);
// (s320 seek) TEST AID, never for players: the driver's own "player pad" for scripted fight checks
// (tools/sora/driver/sora_totk_seek.h, only with TOTK_SORA_TEST_SEEK=1). Merged FIRST in each of the next `reads` live
// game reads, as if input_poll had given it: sora_totk_test_stick REPLACES the left stick (-32767..32767, up +y; the
// stick's direction bits 16-19 follow it as input.c stick_bits sets them), sora_totk_test_press ORs buttons 0-15 in.
// Then the tap (sora_totk_pad sees them: Sora's combo takes an injected Y), the block (a blocked stick / button is kept
// from Link as the real one is) and sora_totk_inject (after the block) run as before. A new call replaces the pending
// one of its kind; reads <= 0 cancels; reads clamped to SORA_INJECT_MAX_READS. The driver renews the stick every update
// with a few reads, so a driver that stops gives the stick back within a few reads. Never called = no change at all.
// Layout / remaps: these are game button bits AFTER input_poll (input.c's keyboard / pad mapping already happened); a
// remap the driver applies to the tap sees them as the player's buttons. Any thread. One log line on the first call,
// then a line per change with TOTK_SORA_INPUT_LOG=1. DRIVER: look them up with GetProcAddress (an older exe lacks them).
__declspec(dllexport) void sora_totk_test_stick(int32_t lx, int32_t ly, int reads);
__declspec(dllexport) void sora_totk_test_press(uint64_t mask, int reads);
// (s320 lockon) Legend of Kairi's lock-on camera, input side: Sora in BotW's pad_tap (sw-a41 runtime/sora.c) does
// `if (g_eat_rx) *rx = 0;` and then `if (g_cam_rx) *rx = clamp_axis(*rx + g_cam_rx);` on every pad read, so the game's own
// camera turns by a stick it reads (no camera memory write). The same here: for each of the next `reads` live game reads,
// AFTER the block, the right stick x is zeroed when eat_rx, then add_rx is added (clamped to -32767..32767); the right
// stick's left / right direction bits (20 / 22) follow the new x (input.c stick_bits, 16384). ry and every other bit are
// untouched. Not seen by sora_totk_pad (the tap keeps the player's real stick: the driver reads its flick there). A new
// call replaces the pending one; reads <= 0, or eat_rx 0 with add_rx 0, cancels; reads clamped to SORA_INJECT_MAX_READS.
// The driver renews it every update with SORA_BLOCK_HOLD_READS reads, so a stopped driver (unloaded, a menu pausing the
// player update) gives the stick back within a few reads. Never called = no change at all. Any thread. One log line on
// the first call; TOTK_SORA_INPUT_LOG=1 logs each change. DRIVER: GetProcAddress (an older exe lacks it).
__declspec(dllexport) void sora_totk_cam_stick(int eat_rx, int32_t add_rx, int reads);
// (s320 kbthrow) Legend of Kairi's gyro aim for the Keyblade throw (Sora in BotW sora_kbgyro.h: the pad's six-axis states ->
// degrees -> mouse motion into the exe's mouse camera), input side (runtime/input.c; tools/sora/driver/sora_totk_kbgyro.h):
// sora_totk_six_axis(MotionState *out, int max) = up to <max> nn::hid::SixAxisSensorState samples of the gamepad, newest
// first (motion_read of motion_global; starts the sensor thread once; input.h's MotionState, 0x60 bytes; declared in input.c
// only), 0 = none in 200 ms. sora_totk_mouse_add = raw mouse counts for the camera, added exactly as an input script's MOUSE
// line (script_mouse: the direct camera hook or the mouse stick takes them, the cursor captured or not).
// sora_totk_mouse_deg = the camera's degrees a count (0.08 x TOTK_MOUSE_SENS; 0 = the mouse camera is off). Any thread.
// DRIVER: GetProcAddress (an older exe lacks them).
__declspec(dllexport) void sora_totk_mouse_add(int32_t dx, int32_t dy);
__declspec(dllexport) float sora_totk_mouse_deg(void);

// (s320 layout) KH2's face buttons on the gamepad (runtime/sora_layout.h), exe side only (runtime/input.c poll_merged;
// the driver never calls these). TOTK_SORA_LAYOUT=1 (start-time, read once; default 0 = the face buttons exactly as
// today): on. One log line on the first call. TOTK_SORA_LAYOUT_LOG=1 logs each switch between the FIELD and MENU table.
int sora_input_layout_on(void);
// 1 = the FIELD table for a new press, 0 = the MENU table (sora_layout_field_pick over sora_totk_since_update_ms and
// sora_totk_world_flags, read again at most every SORA_LAYOUT_RECHECK_MS). Any thread (input.c: the game's pad read).
int sora_input_layout_field(void);
#define SORA_LAYOUT_RECHECK_MS 30
// face[0..3] = the face buttons held (south, east, west, north: the gamepad's and the input script's); returns the Switch
// buttons they press through KH2's tables, with one latch (sora_layout_face). One caller: input.c poll_merged, under its
// lock. TOTK_SORA_LAYOUT_LOG=1 logs each new face press ("[sora-input] layout: CROSS -> X (FIELD)").
uint64_t sora_input_layout_face(const uint8_t face[4]);
#endif

#define SORA_BLOCK_HOLD_READS 8
#define SORA_INJECT_MAX_READS 600
