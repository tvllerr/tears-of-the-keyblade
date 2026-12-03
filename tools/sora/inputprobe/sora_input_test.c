// Host test of runtime/sora_input_win.c (the pad tap + Link-input block) without the game: the source is included with
// stubs for the clock, the lock, the settings and the log.
// Build + run (from the repo): sh tools/sora/inputprobe/test_input.sh
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "cfg.h"
#include "host.h"
#include "platform/platform.h"

static uint64_t fake_now;
uint64_t plat_now_ns(void) { return fake_now; }
void plat_mutex_lock(PlatMutex *m) { (void)m; }
void plat_mutex_unlock(PlatMutex *m) { (void)m; }
const char *cfg_get(const char *name) { (void)name; return "1"; }
static int logs;
void rt_logf(const char *fmt, ...) {
    va_list a;
    va_start(a, fmt);
    printf("    log: ");
    vprintf(fmt, a);
    va_end(a);
    logs++;
}

#include "../../../runtime/sora_input_win.c"

// (s320 layout) the world as sora_input_layout_field reads it (runtime/sora_world_win.c in the exe)
static int fake_since = -1;
static unsigned fake_flags, flag_reads;
int sora_totk_since_update_ms(void) { return fake_since; }
unsigned sora_totk_world_flags(void) { flag_reads++; return fake_flags; }

static int fails, checks;
#define CHECK(c) do { checks++; if (!(c)) { fails++; printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)

// (s320 layout) runtime/sora_layout.h + sora_input_layout_on / _field. Positions: south, east, west, north.
static uint64_t faces(SoraLayoutLatch *l, int s, int e, int w, int n, int field) {
    uint8_t d[SORA_LAYOUT_FACES] = {(uint8_t)s, (uint8_t)e, (uint8_t)w, (uint8_t)n};
    return sora_layout_face(l, d, field);
}
static void test_layout(void) {
    enum { SA = 1 << B_A, SB = 1 << B_B, SX = 1 << B_X, SY = 1 << B_Y };
    SoraLayoutLatch l = {{0}};
    // FIELD: Cross = X (jump), Circle = Y (attack), Square = B (guard / roll / glide), Triangle = A (talk / pick up)
    CHECK(faces(&l, 1, 0, 0, 0, 1) == SX);
    CHECK(faces(&l, 0, 1, 0, 0, 1) == SY);
    CHECK(faces(&l, 0, 0, 1, 0, 1) == SB);
    CHECK(faces(&l, 0, 0, 0, 1, 1) == SA);
    CHECK(faces(&l, 1, 1, 1, 1, 1) == (SA | SB | SX | SY));
    CHECK(faces(&l, 0, 0, 0, 0, 1) == 0);
    // MENU: by position as KH2 / LoK's BotW menus: Circle = A confirm, Cross = B back, Square = Y, Triangle = X
    CHECK(faces(&l, 0, 1, 0, 0, 0) == SA);
    CHECK(faces(&l, 1, 0, 0, 0, 0) == SB);
    CHECK(faces(&l, 0, 0, 1, 0, 0) == SY);
    CHECK(faces(&l, 0, 0, 0, 1, 0) == SX);
    CHECK(faces(&l, 0, 0, 0, 0, 0) == 0);
    // the latch: Circle pressed in the world stays Y while held into a menu; a new press there is A
    CHECK(faces(&l, 0, 1, 0, 0, 1) == SY);
    CHECK(faces(&l, 0, 1, 0, 0, 0) == SY);
    CHECK(faces(&l, 1, 1, 0, 0, 0) == (SY | SB));   // Cross pressed in the menu: B (back)
    CHECK(faces(&l, 1, 0, 0, 0, 1) == SB);          // ... still B back in the world until released
    CHECK(faces(&l, 0, 0, 0, 0, 1) == 0);
    CHECK(faces(&l, 0, 1, 0, 0, 1) == SY);          // released + pressed again: the world's Y
    CHECK(faces(&l, 0, 0, 0, 0, 1) == 0);
    // the tables are permutations (every face button presses a different Switch button)
    uint64_t fu = 0, mu = 0;
    for (int i = 0; i < SORA_LAYOUT_FACES; i++) fu |= 1ull << k_sora_layout_field[i], mu |= 1ull << k_sora_layout_menu[i];
    CHECK(fu == (SA | SB | SX | SY) && mu == (SA | SB | SX | SY));
    // the MENU table is the Nintendo by-position table of input_map.c (east A, south B, west Y, north X)
    CHECK(k_sora_layout_menu[PAD_EAST - PAD_SOUTH] == B_A && k_sora_layout_menu[PAD_SOUTH - PAD_SOUTH] == B_B);
    // the pick: an update within 250 ms and no world flag = FIELD
    CHECK(sora_layout_field_pick(16, 0) == 1);
    CHECK(sora_layout_field_pick(249, 0) == 1);
    CHECK(sora_layout_field_pick(250, 0) == 0);   // paused (TotK's pause / map stop the player update)
    CHECK(sora_layout_field_pick(-1, 0) == 0);    // no update yet (title)
    CHECK(sora_layout_field_pick(16, 1) == 0);    // an event / a talk
    CHECK(sora_layout_field_pick(16, 2) == 0);    // the load fade
    CHECK(sora_layout_field_pick(16, 4) == 0);    // a menu screen (pause, inventory, map, dialog)
    CHECK(sora_layout_field_pick(16, 8) == 1);    // (an unknown higher bit is not a menu)
    // the exe glue (cfg_get stub: "1" for every name = TOTK_SORA_LAYOUT=1, TOTK_SORA_LAYOUT_LOG=1)
    int logs0 = logs;
    CHECK(sora_input_layout_on() == 1 && sora_input_layout_on() == 1 && logs == logs0 + 1);   // one line
    fake_now = 5000000000ull, fake_since = 20, fake_flags = 0, flag_reads = 0;
    CHECK(sora_input_layout_field() == 1 && flag_reads == 1);
    fake_flags = 4;
    fake_now += 10000000ull;   // 10 ms: cached
    CHECK(sora_input_layout_field() == 1 && flag_reads == 1);
    fake_now += 25000000ull;   // 35 ms: read again
    CHECK(sora_input_layout_field() == 0 && flag_reads == 2);
    fake_now += 40000000ull, fake_since = 400;   // paused: no screen scan at all
    CHECK(sora_input_layout_field() == 0 && flag_reads == 2);
    fake_now += 40000000ull, fake_since = 16, fake_flags = 0;
    CHECK(sora_input_layout_field() == 1);
    // input.c's call: the pick + the latch + the per-press log line
    uint8_t f[SORA_LAYOUT_FACES] = {1, 0, 0, 0};
    logs0 = logs;
    CHECK(sora_input_layout_face(f) == SX && logs == logs0 + 1);   // Cross in the world: jump, one line
    CHECK(sora_input_layout_face(f) == SX && logs == logs0 + 1);   // held: no new line
    f[0] = 0;
    CHECK(sora_input_layout_face(f) == 0);
    fake_now += 40000000ull, fake_since = 400;   // TotK paused
    f[1] = 1;
    CHECK(sora_input_layout_face(f) == SA);      // Circle in the pause = A (confirm)
    f[1] = 0;
    sora_input_layout_face(f);
}

enum { A = 1, X = 4, Y = 8, SL_UP = 1 << 17 };

// one game read: what the player holds in, what the game sees out
static uint64_t game(uint64_t b, int32_t ly, int32_t *ly_out) {
    int32_t lx = 0, rx = 0, ry = 0;
    sora_input_game_read(&b, &lx, &ly, &rx, &ry);
    if (ly_out) *ly_out = ly;
    return b;
}

int main(void) {
    SoraTotkPad p = {.size = sizeof p};
    fake_now = 1000000000ull;
    CHECK(sora_totk_pad(&p) == 0 && p.seq == 0);   // no read yet

    // no block: the game sees everything; edges across two reads in one frame
    CHECK(game(Y, 0, NULL) == Y);
    CHECK(game(0, 0, NULL) == 0);
    p.size = sizeof p;
    CHECK(sora_totk_pad(&p) == 1);
    CHECK(p.reads == 2 && p.held == 0 && p.pressed == Y && p.released == Y && p.seq == 2);
    p.size = sizeof p;
    sora_totk_pad(&p);
    CHECK(p.reads == 0 && p.pressed == 0 && p.released == 0);   // the window starts over

    // block Y: the game does not see Y, the tap does; X still goes through
    sora_totk_block(Y);
    CHECK(game(Y | X, 0, NULL) == X);
    p.size = sizeof p;
    sora_totk_pad(&p);
    CHECK(p.held == (Y | X) && p.pressed == (Y | X) && p.blocked == Y);

    // the block ends while Y is still held: the game keeps not seeing it until it is released
    sora_totk_block(0);
    CHECK(game(Y, 0, NULL) == 0);
    CHECK(game(Y, 0, NULL) == 0);
    CHECK(game(0, 0, NULL) == 0);
    CHECK(game(Y, 0, NULL) == Y);   // a new press after the release is the game's
    CHECK(game(0, 0, NULL) == 0);

    // a stick direction bit blocks the whole stick
    int32_t ly = 0;
    sora_totk_block(SL_UP);
    CHECK(game(SL_UP, 30000, &ly) == 0 && ly == 0);
    p.size = sizeof p;
    sora_totk_pad(&p);
    CHECK(p.ly == 30000 && (p.held & SL_UP));   // the tap still sees it
    sora_totk_block(0);
    CHECK(game(SL_UP, 30000, &ly) == SL_UP && ly == 30000);   // sticks are not held on

    // the block expires after SORA_BLOCK_HOLD_READS game reads without a renewal (a count, not wall time)
    sora_totk_block(Y);
    fake_now += 5000000000ull;   // a 5 s hitch without reads: still blocked
    CHECK(game(Y, 0, NULL) == 0);
    CHECK(game(0, 0, NULL) == 0);
    for (int i = 3; i <= SORA_BLOCK_HOLD_READS; i++) CHECK(game(0, 0, NULL) == 0);
    CHECK(game(Y, 0, NULL) == Y);   // read SORA_BLOCK_HOLD_READS + 1: the block ended (a menu press goes through)
    CHECK(game(0, 0, NULL) == 0);
    sora_totk_block(Y);              // read SORA_BLOCK_HOLD_READS is still blocked
    for (int i = 1; i < SORA_BLOCK_HOLD_READS; i++) CHECK(game(0, 0, NULL) == 0);
    CHECK(game(Y, 0, NULL) == 0);
    CHECK(game(0, 0, NULL) == 0);
    // a renewal every 2 reads (the driver, one player update = ~2 reads) keeps it on indefinitely
    for (int i = 0; i < 40; i++) {
        if (!(i & 1)) sora_totk_block(Y);
        CHECK(game(i % 4 == 0 ? Y : 0, 0, NULL) == 0);
    }
    sora_totk_block(0);
    game(0, 0, NULL);

    // (s320) inject: + (bit 10) into the next 3 reads, after the block; the tap does not see it
    enum { PLUS = 1 << 10, B = 2 };
    p.size = sizeof p;
    sora_totk_pad(&p);
    sora_totk_inject(PLUS, 3);
    CHECK(game(0, 0, NULL) == PLUS);
    CHECK(game(0, 0, NULL) == PLUS);
    CHECK(game(X, 0, NULL) == (PLUS | X));
    CHECK(game(0, 0, NULL) == 0);    // released after 3 reads
    p.size = sizeof p;
    sora_totk_pad(&p);
    CHECK(p.reads == 4 && p.pressed == X && !(p.held & PLUS));
    // through a full block (buttons + sticks): the injected button reaches the game, the player's do not
    sora_totk_block(0xffffff);
    sora_totk_inject(B, 2);
    int32_t ly2 = 0;
    CHECK(game(A | SL_UP, 20000, &ly2) == B && ly2 == 0);
    CHECK(game(A, 0, NULL) == B);
    CHECK(game(A, 0, NULL) == 0);
    // a blocked + held by the player, then injected: the game sees it only for the injected reads
    CHECK(game(PLUS, 0, NULL) == 0);
    sora_totk_inject(PLUS, 1);
    CHECK(game(PLUS, 0, NULL) == PLUS);
    CHECK(game(PLUS, 0, NULL) == 0);
    sora_totk_block(0);
    CHECK(game(PLUS, 0, NULL) == 0);   // still held-on after the block ends (sticky), as before s320
    CHECK(game(0, 0, NULL) == 0);
    p.size = sizeof p;
    sora_totk_pad(&p);
    // a new call replaces a pending one; mask 0 / reads <= 0 cancel; stick bits are dropped; reads clamped
    sora_totk_inject(PLUS, 5);
    sora_totk_inject(B, 1);
    CHECK(game(0, 0, NULL) == B);
    CHECK(game(0, 0, NULL) == 0);
    sora_totk_inject(PLUS, 5);
    sora_totk_inject(PLUS, 0);
    CHECK(game(0, 0, NULL) == 0);
    sora_totk_inject(PLUS, 5);
    sora_totk_inject(0, 5);
    CHECK(game(0, 0, NULL) == 0);
    sora_totk_inject(SL_UP | A, 1);
    int32_t ly3 = 0;
    CHECK(game(0, 0, &ly3) == A && ly3 == 0);
    sora_totk_inject(A, 1000000);
    for (int i = 0; i < SORA_INJECT_MAX_READS; i++)
        if (game(0, 0, NULL) != A) { CHECK(!"clamped inject ended early"); break; }
    CHECK(game(0, 0, NULL) == 0);
    p.size = sizeof p;
    sora_totk_pad(&p);
    CHECK(p.pressed == 0);   // none of the injected presses is the player's

    // an older (smaller) struct gets only its own fields
    struct { uint32_t size, reads; uint64_t held; uint64_t guard; } small = {.size = 16, .guard = 0x5555};
    game(A, 0, NULL);
    sora_totk_pad((SoraTotkPad *)&small);
    CHECK(small.held == A && small.guard == 0x5555 && small.size == 16);

    test_layout();
    printf("sora_input_test: %d of %d checks passed (%d log lines)\n", checks - fails, checks, logs);
    return fails != 0;
}
