// Host test of runtime/sora_input_win.c's s320 test pad (sora_totk_test_stick / sora_totk_test_press; + sora_totk_cam_stick, s320 lockon) next to the
// tap, the block and sora_totk_inject: the file is compiled in here with stubs for the lock, the log and cfg_get.
// Build + run: sh tools/sora/hosttest/test_testpad.sh
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "cfg.h"
#include "host.h"
#include "platform/platform.h"
void plat_mutex_lock(PlatMutex *m) { (void)m; }
void plat_mutex_unlock(PlatMutex *m) { (void)m; }
static int g_lines;
static char g_last[300];
void rt_logf(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(g_last, sizeof g_last, fmt, ap);
    va_end(ap);
    g_lines++;
}
const char *cfg_get(const char *name) { (void)name; return NULL; }
// (s320 layout merge) sora_input_win.c's layout pick needs these; never reached by this test's reads
uint64_t plat_now_ns(void) { return 0; }
__declspec(dllexport) int sora_totk_since_update_ms(void) { return -1; }
__declspec(dllexport) unsigned sora_totk_world_flags(void) { return 0; }

#include "../../../runtime/sora_input_win.c"

static int g_fail, g_n;
#define CHECK(c, ...) do { g_n++; if (!(c)) { g_fail++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

typedef struct { uint64_t b; int32_t lx, ly, rx, ry; } Rd;
static Rd rd(uint64_t b, int32_t lx, int32_t ly) {   // one game read of a pad that gives b / lx ly
    Rd r = {b, lx, ly, 100, -100};
    sora_input_game_read(&r.b, &r.lx, &r.ly, &r.rx, &r.ry);
    return r;
}

int main(void) {
    SoraTotkPad p;
    // ---- never called: the reads are untouched
    Rd r = rd(0x8, 1000, -2000);
    CHECK(r.b == 0x8 && r.lx == 1000 && r.ly == -2000 && r.rx == 100 && r.ry == -100, "no test pad: the read as the pad gave it");
    // ---- the stick replaces the pad's left stick for N reads, with its direction bits; the right stick stays
    sora_totk_test_stick(-30000, 20000, 2);
    CHECK(g_lines == 1 && strstr(g_last, "first test pad call"), "one line on the first call (%s)", g_last);
    r = rd(1ull << 18, 500, 0);   // (the pad says stick right a bit: replaced)
    CHECK(r.lx == -30000 && r.ly == 20000 && r.rx == 100, "stick replaced (%d %d)", r.lx, r.ly);
    CHECK((r.b & 0xf0000) == ((1ull << 16) | (1ull << 17)), "direction bits = left + up (%#llx)", (unsigned long long)r.b);
    p.size = sizeof p;
    sora_totk_pad(&p);
    CHECK(p.lx == -30000 && p.ly == 20000 && (p.held & (1ull << 16)), "the tap sees the test stick as the player's");
    r = rd(0, 0, 0);
    CHECK(r.lx == -30000, "second read still the test stick");
    r = rd(0, 7, 8);
    CHECK(r.lx == 7 && r.ly == 8 && !(r.b & 0xf0000), "after 2 reads: the pad's own again (%d %d)", r.lx, r.ly);
    // ---- the block zeroes a test stick like a real one (Sora's swing lock)
    sora_totk_test_stick(0, 32767, 4);
    sora_totk_block(0xfull << 16);
    r = rd(0, 0, 0);
    CHECK(r.lx == 0 && r.ly == 0 && !(r.b & 0xf0000), "blocked: zero stick for the game");
    sora_totk_pad(&p);
    CHECK(p.ly == 32767 && (p.blocked & (1ull << 17)), "the tap still saw it (ly %d, blocked %#llx)", p.ly, (unsigned long long)p.blocked);
    sora_totk_block(0);
    r = rd(0, 0, 0);
    CHECK(r.ly == 32767, "unblocked: the test stick reaches the game");
    sora_totk_test_stick(0, 0, 0);
    r = rd(0, 3, 4);
    CHECK(r.lx == 3 && r.ly == 4, "reads 0 cancels at once");
    // ---- a press: in the tap as a press edge, kept from Link by a block, still the game's through sora_totk_inject
    sora_totk_pad(&p);
    sora_totk_test_press(1ull << 3, 2);
    r = rd(0, 0, 0);
    CHECK(r.b == (1ull << 3), "press: Y reaches the game unblocked");
    sora_totk_pad(&p);
    CHECK((p.pressed & (1ull << 3)) && (p.held & (1ull << 3)), "press: the tap has the Y edge (Sora's combo takes it)");
    rd(0, 0, 0);
    r = rd(0, 0, 0);
    CHECK(r.b == 0, "press: over after 2 reads");
    sora_totk_pad(&p);
    CHECK(p.released & (1ull << 3), "press: released in the tap");
    sora_totk_block(1ull << 3);
    sora_totk_test_press(1ull << 3, 2);
    r = rd(0, 0, 0);
    sora_totk_pad(&p);
    CHECK(r.b == 0 && (p.pressed & (1ull << 3)), "press while Y is blocked: Sora's (tap) but not Link's");
    sora_totk_block(0);
    rd(0, 0, 0), rd(0, 0, 0);
    // ---- stick bits only from the press call are dropped; reads clamp
    sora_totk_test_press(0xf0008, 1);
    r = rd(0, 0, 0);
    CHECK(r.b == 0x8, "press keeps only buttons 0-15 (%#llx)", (unsigned long long)r.b);
    sora_totk_test_stick(40000, -40000, 100000);
    CHECK(g_tstick[0] == 32767 && g_tstick[1] == -32767 && g_tstick_reads == SORA_INJECT_MAX_READS, "clamped");
    sora_totk_test_stick(0, 0, 0);
    // ---- (s320 lockon) the lock camera stick: rx eaten / added after the block, bits 20 / 22 follow, the tap untouched
    Rd q = {0, 0, 0, 20000, 500};
    sora_totk_cam_stick(1, -30000, 2);
    sora_input_game_read(&q.b, &q.lx, &q.ly, &q.rx, &q.ry);
    CHECK(q.rx == -30000 && q.ry == 500 && (q.b & (1ull << 20)) && !(q.b & (1ull << 22)), "cam: eaten + -30000, ry kept, left bit (rx %d b %#llx)",
          q.rx, (unsigned long long)q.b);
    sora_totk_pad(&p);
    CHECK(p.rx == 20000, "cam: the tap keeps the player's real stick (flick read) (%d)", p.rx);
    sora_totk_cam_stick(0, 20000, 1);
    q = (Rd){1ull << 20, 0, 0, 20000, 0};
    sora_input_game_read(&q.b, &q.lx, &q.ly, &q.rx, &q.ry);
    CHECK(q.rx == 32767 && (q.b & (1ull << 22)) && !(q.b & (1ull << 20)), "cam: added + clamped, right bit (rx %d)", q.rx);
    q = (Rd){0, 0, 0, 1234, 0};
    sora_input_game_read(&q.b, &q.lx, &q.ly, &q.rx, &q.ry);
    CHECK(q.rx == 1234, "cam: over after its reads (%d)", q.rx);
    sora_totk_cam_stick(1, 0, 4);
    sora_totk_cam_stick(0, 0, 4);
    q = (Rd){0, 0, 0, 1234, 0};
    sora_input_game_read(&q.b, &q.lx, &q.ly, &q.rx, &q.ry);
    CHECK(q.rx == 1234, "cam: eat 0 + add 0 cancels (%d)", q.rx);
    sora_totk_block(0xfull << 20);
    sora_totk_cam_stick(0, 16000, 1);
    q = (Rd){0, 0, 0, 30000, 30000};
    sora_input_game_read(&q.b, &q.lx, &q.ly, &q.rx, &q.ry);
    CHECK(q.rx == 16000 && q.ry == 0, "cam: after a right-stick block, only the added x (rx %d ry %d)", q.rx, q.ry);
    sora_totk_block(0);
    printf("sora_testpad_test: %d/%d passed\n", g_n - g_fail, g_n);
    return g_fail != 0;
}
