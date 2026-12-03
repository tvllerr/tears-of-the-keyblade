// Sora in TotK: the pad tap and the block of Link's input, host side (no game address). The TotK form of Sora in
// BotW's linkpos.c link_input_filter + g_link_pad_tap / linkpos_block_link_input: there the driver's callback ran inside
// the game's pad read; here the driver PULLS the pad (sora_totk_pad) and SETS a mask (sora_totk_block), because the
// game's reads (ov_input.c npad_states) and the driver (runtime/sora_host_win.c sora_player_hook, on the game's worker
// threads) run on different threads at different rates. Everything shared sits under `lock`.
//
// Each live game read (sora_input_game_read): the buttons and sticks from input_poll (keys, mouse buttons, gamepad and
// the input script merged, input.c poll_merged; nothing while the host menu or a text entry has the input) are recorded
// as the tap, then the blocked buttons are removed, then (s320) the driver's injected presses are added. No driver
// call = no block, no inject = the game reads exactly what it did.
//   TOTK_SORA_INPUT_LOG=1   log each block change and each press the block kept from the game ([sora-input])
#include <stdint.h>
#include <string.h>

#include "cfg.h"
#include "host.h"
#include "platform/platform.h"
#include "sora_input.h"
#include "sora_layout.h"
#include "sora_world.h"

#define SL_BITS 0x0f0000ull       // left stick directions (input.h B_SL_LEFT..)
#define SR_BITS 0xf00000ull       // right stick directions
#define BUTTON_BITS 0xffffull     // A .. d-pad Down: the bits a block keeps blocked while they stay held

static PlatMutex lock = PLAT_MUTEX_INIT;
static struct {
    uint64_t held, pressed, released, blocked, seq;
    int32_t s[4];
    uint32_t reads;
} tap;                            // the game's reads; pressed / released / reads since the last sora_totk_pad (lock)
static uint64_t g_mask;           // sora_totk_block's mask (lock)
static uint32_t g_mask_reads;     // ... game reads since it was set (lock): it ends after SORA_BLOCK_HOLD_READS
static uint64_t g_sticky;         // buttons blocked while held: kept from the game until released (lock)
static int g_log = -1;            // TOTK_SORA_INPUT_LOG, read once
static int g_first_block = 1;
static uint64_t g_inject;         // (s320) sora_totk_inject's buttons (lock) ...
static int32_t g_inject_reads;    // ... added to this many more game reads (lock)
static int g_first_inject = 1;
// (s320 lockon) LoK's lock-on camera stick: rx eaten and / or added to after the block (sora_totk_cam_stick)
static int g_cam_eat, g_cam_reads;   // (lock)
static int32_t g_cam_add;            // (lock)
static int g_first_cam = 1;
// (s320 seek, TEST AID) the driver's test pad: a left stick and presses merged in FIRST, as if input_poll gave them
static int32_t g_tstick[2], g_tstick_reads, g_tpress_reads;   // (lock)
static uint64_t g_tpress;                                     // (lock)
static int g_first_tpad = 1;

static int log_on(void) {
    if (g_log < 0) {
        const char *e = cfg_get("TOTK_SORA_INPUT_LOG");
        g_log = e && *e == '1';
    }
    return g_log;
}

static uint64_t stick_clear(uint64_t mask, int32_t *lx, int32_t *ly, int32_t *rx, int32_t *ry) {
    if (mask & SL_BITS) *lx = *ly = 0, mask |= SL_BITS;
    if (mask & SR_BITS) *rx = *ry = 0, mask |= SR_BITS;
    return mask;
}

static void stick_dir_bits(uint64_t *b, int32_t x, int32_t y) {   // (input.c stick_bits, the left stick)
    *b &= ~SL_BITS;
    if (x < -16384) *b |= 1ull << 16;
    if (y > 16384) *b |= 1ull << 17;
    if (x > 16384) *b |= 1ull << 18;
    if (y < -16384) *b |= 1ull << 19;
}

void sora_input_game_read(uint64_t *buttons, int32_t *lx, int32_t *ly, int32_t *rx, int32_t *ry) {
    uint64_t expired = 0;
    plat_mutex_lock(&lock);
    // (s320 seek, TEST AID) the test pad first: the tap, the block and the inject below take it as the player's own.
    // Never called = nothing changes here (both counts stay 0).
    if (g_tstick_reads > 0) {
        *lx = g_tstick[0], *ly = g_tstick[1];
        stick_dir_bits(buttons, *lx, *ly);
        if (!--g_tstick_reads) g_tstick[0] = g_tstick[1] = 0;
    }
    if (g_tpress_reads > 0) {
        *buttons |= g_tpress;
        if (!--g_tpress_reads) g_tpress = 0;
    }
    uint64_t b = *buttons;
    uint64_t down = b & ~tap.held;
    tap.pressed |= down;
    tap.released |= tap.held & ~b;
    tap.held = b;
    tap.s[0] = *lx, tap.s[1] = *ly, tap.s[2] = *rx, tap.s[3] = *ry;
    tap.reads++;
    uint64_t seq = ++tap.seq;
    if (g_mask && ++g_mask_reads > SORA_BLOCK_HOLD_READS) expired = g_mask, g_mask = 0;
    g_sticky &= b;   // a released button is the game's again
    uint64_t block = g_mask | g_sticky;
    g_sticky |= block & b & BUTTON_BITS;
    uint64_t kept = block & down & BUTTON_BITS;
    block = stick_clear(block, lx, ly, rx, ry);
    *buttons = b & ~block;
    tap.blocked = block & b;
    if (g_cam_reads > 0) {   // (s320 lockon) LoK pad_tap: eat rx, then + the lock camera's rx; bits 20 / 22 follow x
        int64_t s = (int64_t)(g_cam_eat ? 0 : *rx) + g_cam_add;
        *rx = (int32_t)(s < -32767 ? -32767 : s > 32767 ? 32767 : s);
        *buttons &= ~((1ull << 20) | (1ull << 22));
        if (*rx < -16384) *buttons |= 1ull << 20;
        if (*rx > 16384) *buttons |= 1ull << 22;
        if (!--g_cam_reads) g_cam_eat = 0, g_cam_add = 0;
    }
    uint64_t injected = 0;   // (s320) the driver's presses, after the block (a blocked button can still be injected)
    if (g_inject_reads > 0) {
        injected = g_inject;
        *buttons |= injected;
        if (!--g_inject_reads) g_inject = 0;
    }
    int inject_left = g_inject_reads;
    uint64_t mask_now = g_mask, sticky_now = g_sticky;
    plat_mutex_unlock(&lock);
    if (injected && log_on())
        rt_logf("[sora-input] read %llu: injected %#llx (%d more reads)\n", (unsigned long long)seq,
                (unsigned long long)injected, inject_left);
    if (expired)
        rt_logf("[sora-input] block %#llx ended: not renewed for %d game reads (driver stopped, or no player update)\n",
                (unsigned long long)expired, SORA_BLOCK_HOLD_READS);
    if (kept && log_on())
        rt_logf("[sora-input] read %llu: kept press %#llx from the game (block %#llx, held-on %#llx)\n",
                (unsigned long long)seq, (unsigned long long)kept, (unsigned long long)mask_now,
                (unsigned long long)sticky_now);
}

__declspec(dllexport) int sora_totk_pad(SoraTotkPad *out) {
    if (!out) return 0;
    uint32_t size = out->size;
    SoraTotkPad p;
    memset(&p, 0, sizeof p);
    plat_mutex_lock(&lock);
    p.reads = tap.reads;
    p.held = tap.held;
    p.pressed = tap.pressed;
    p.released = tap.released;
    p.lx = tap.s[0], p.ly = tap.s[1], p.rx = tap.s[2], p.ry = tap.s[3];
    p.blocked = tap.blocked;
    p.seq = tap.seq;
    tap.pressed = tap.released = 0;
    tap.reads = 0;
    plat_mutex_unlock(&lock);
    if (!size || size > sizeof p) size = sizeof p;   // (size 0: a caller that did not set it gets the whole struct)
    p.size = size;
    memcpy(out, &p, size);
    return p.seq != 0;
}

__declspec(dllexport) void sora_totk_block(uint64_t mask) {
    uint64_t was;
    plat_mutex_lock(&lock);
    was = g_mask;
    g_mask = mask;
    g_mask_reads = 0;
    int first = mask && g_first_block;
    if (first) g_first_block = 0;
    plat_mutex_unlock(&lock);
    if (first) rt_logf("[sora-input] the driver blocks %#llx from the game (first block)\n", (unsigned long long)mask);
    else if (mask != was && log_on())
        rt_logf("[sora-input] block %#llx -> %#llx\n", (unsigned long long)was, (unsigned long long)mask);
}

// ---- (s320 layout) KH2's face buttons: the switch + the FIELD / MENU pick (the tables: runtime/sora_layout.h)
static volatile int32_t g_layout = -1, g_layout_log;

int sora_input_layout_on(void) {
    int32_t on = g_layout;
    if (on >= 0) return on;
    const char *e = cfg_get("TOTK_SORA_LAYOUT"), *l = cfg_get("TOTK_SORA_LAYOUT_LOG");
    on = !(e && *e == '0');   // default ON since s320 (user picked the KH2 / LoK layout; helper runs f1 e1 e2 PASS)
    g_layout_log = l && *l == '1';
    if (plat_cas32(&g_layout, on, -1) == -1)
        rt_logf(on ? "[sora-input] layout KH2 (TOTK_SORA_LAYOUT=1): gamepad face buttons by position. In the world: "
                     "Cross (south) = X jump, Circle (east) = Y attack, Square (west) = B (Sora's guard / roll / glide; "
                     "TotK's B where Sora cannot), Triangle (north) = A talk / pick up. Menus, talks, events: Circle = A "
                     "confirm, Cross = B back, Square = Y, Triangle = X. Keys unchanged.\n"
                   : "[sora-input] layout off (TOTK_SORA_LAYOUT=0): face buttons as TOTK_PAD_LAYOUT maps them\n");
    return g_layout;
}

int sora_input_layout_field(void) {
    static volatile int32_t field = -1;
    static volatile uint64_t at;
    uint64_t now = plat_now_ms();
    int32_t f = field;
    if (f >= 0 && now - at < SORA_LAYOUT_RECHECK_MS) return f;
    int since = sora_totk_since_update_ms();
    // (the screen scan only while the player update runs: a paused world is the MENU table anyway)
    unsigned wf = since >= 0 && since < SORA_LAYOUT_UPDATE_MS ? sora_totk_world_flags() : 0;
    int32_t nf = sora_layout_field_pick(since, wf);
    at = now;
    if (plat_xchg32(&field, nf) != nf && g_layout_log)
        rt_logf("[sora-input] layout table %s (player update %d ms ago, world flags %u)\n", nf ? "FIELD" : "MENU", since, wf);
    return nf;
}

uint64_t sora_input_layout_face(const uint8_t face[SORA_LAYOUT_FACES]) {
    static SoraLayoutLatch latch;
    static const char *const pos[SORA_LAYOUT_FACES] = {"CROSS (south)", "CIRCLE (east)", "SQUARE (west)", "TRIANGLE (north)"};
    static const char *const btn[4] = {"A", "B", "X", "Y"};
    int any = face[0] || face[1] || face[2] || face[3];
    int field = any ? sora_input_layout_field() : 0;   // (a press needs the table; a release does not)
    SoraLayoutLatch was = latch;
    uint64_t b = sora_layout_face(&latch, face, field);
    if (g_layout_log)
        for (int i = 0; i < SORA_LAYOUT_FACES; i++)
            if (!was.bit[i] && latch.bit[i])
                rt_logf("[sora-input] layout: %s -> %s (%s)\n", pos[i], latch.bit[i] <= 4 ? btn[latch.bit[i] - 1] : "?",
                        field ? "FIELD" : "MENU");
    return b;
}

__declspec(dllexport) void sora_totk_inject(uint64_t mask, int reads) {
    mask &= BUTTON_BITS;
    if (reads > SORA_INJECT_MAX_READS) reads = SORA_INJECT_MAX_READS;
    if (!mask || reads <= 0) mask = 0, reads = 0;
    plat_mutex_lock(&lock);
    uint64_t was = g_inject_reads > 0 ? g_inject : 0, seq = tap.seq;
    g_inject = mask;
    g_inject_reads = reads;
    int first = mask && g_first_inject;
    if (first) g_first_inject = 0;
    plat_mutex_unlock(&lock);
    if (first || log_on())
        rt_logf("[sora-input] the driver injects %#llx into the next %d game reads (after read %llu%s%s)\n",
                (unsigned long long)mask, reads, (unsigned long long)seq, was ? ", replaces a pending one" : "",
                first ? ", first inject" : "");
}

// (s320 seek, TEST AID: tools/sora/driver/sora_totk_seek.h, TOTK_SORA_TEST_SEEK) the driver's test pad, see sora_input.h
static void tpad_log(const char *what, long long a, long long b, int reads, int first) {
    rt_logf("[sora-input] test pad: %s %lld %lld for %d game reads%s\n", what, a, b, reads, first ? " (first test pad call)" : "");
}
__declspec(dllexport) void sora_totk_test_stick(int32_t lx, int32_t ly, int reads) {
    if (lx < -32767) lx = -32767;
    if (lx > 32767) lx = 32767;
    if (ly < -32767) ly = -32767;
    if (ly > 32767) ly = 32767;
    if (reads > SORA_INJECT_MAX_READS) reads = SORA_INJECT_MAX_READS;
    if (reads <= 0) lx = ly = 0, reads = 0;
    plat_mutex_lock(&lock);
    int changed = g_tstick[0] != lx || g_tstick[1] != ly || !g_tstick_reads != !reads;   // (renewals of the same push: no line)
    g_tstick[0] = lx, g_tstick[1] = ly, g_tstick_reads = reads;
    int first = reads && g_first_tpad;
    if (first) g_first_tpad = 0;
    plat_mutex_unlock(&lock);
    if (first || (changed && log_on())) tpad_log("left stick", lx, ly, reads, first);
}
__declspec(dllexport) void sora_totk_test_press(uint64_t mask, int reads) {
    mask &= BUTTON_BITS;
    if (reads > SORA_INJECT_MAX_READS) reads = SORA_INJECT_MAX_READS;
    if (!mask || reads <= 0) mask = 0, reads = 0;
    plat_mutex_lock(&lock);
    g_tpress = mask, g_tpress_reads = reads;
    int first = reads && g_first_tpad;
    if (first) g_first_tpad = 0;
    plat_mutex_unlock(&lock);
    if (first || log_on()) tpad_log("press", (long long)mask, 0, reads, first);
}

// (s320 lockon) LoK's lock-on camera stick (tools/sora/driver/sora_totk_target.h lockcam_tick), see sora_input.h
__declspec(dllexport) void sora_totk_cam_stick(int eat_rx, int32_t add_rx, int reads) {
    if (add_rx < -32767) add_rx = -32767;
    if (add_rx > 32767) add_rx = 32767;
    if (reads > SORA_INJECT_MAX_READS) reads = SORA_INJECT_MAX_READS;
    if (reads <= 0 || (!eat_rx && !add_rx)) eat_rx = 0, add_rx = 0, reads = 0;
    plat_mutex_lock(&lock);
    int changed = !g_cam_eat != !eat_rx || g_cam_add != add_rx || !g_cam_reads != !reads;
    g_cam_eat = eat_rx != 0, g_cam_add = add_rx, g_cam_reads = reads;
    int first = reads && g_first_cam;
    if (first) g_first_cam = 0;
    plat_mutex_unlock(&lock);
    if (first || (changed && log_on()))
        rt_logf("[sora-input] lock camera stick: rx %s + %d for %d game reads%s\n", eat_rx ? "eaten" : "kept", (int)add_rx, reads,
                first ? " (first call)" : "");
}
