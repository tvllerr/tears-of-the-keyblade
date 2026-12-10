// Host test of tools/sora/driver/sora_totk_hlgo.h (s328 hlgo): the edge that removes the KH2 Heartless / bosses at TotK's Game Over ->
// Continue, Tears' stand-in for LoK's load after BotW's Continue (LoK sora_heartless.h hl_frame "a load"). Update sequences shaped like
// the user's log (sb/s327/playtears/userbundle_1216.log ~3750-3800): free play, GameOver_00 up ~5.6 s, gone (Continue), ~6 s "after the
// screen", free play. The edge fires once, on the first update with the screen gone; never with the key 0 or nobody out.
// Build + run: sh tools/sora/driver/hlgo_test.sh [out dir]
#include <stdbool.h>
#include <stdio.h>
#include "sora_totk_hlgo.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { g_n++; if (!(c)) { g_fail++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

// n updates with the same inputs -> how many fired, and at which update the first did (-1 none)
static int run(HlGoEdge *g, int n, bool on, bool any, bool open, int *first) {
    int fired = 0;
    if (first) *first = -1;
    for (int i = 0; i < n; i++)
        if (hlgo_edge(g, on, any, open)) { if (!fired && first) *first = i; fired++; }
    return fired;
}

int main(void) {
    HlGoEdge g = {0};
    int first;
    // free play: nothing
    CHECK(run(&g, 500, true, true, false, NULL) == 0 && !g.armed, "free play with Heartless out: never fires");
    // the user's sequence: screen up (330 updates), gone (360 updates "after the screen"), free play
    CHECK(run(&g, 330, true, true, true, NULL) == 0 && g.armed, "GameOver_00 up with Heartless out: armed, nothing removed while it is up (LoK: they stay under the screen)");
    CHECK(run(&g, 360, true, true, false, &first) == 1 && first == 0, "Continue: fires once, on the first update with the screen gone");
    CHECK(!g.armed && run(&g, 500, true, false, false, NULL) == 0, "after it: none out, nothing more");
    // the key 0: never (exactly as before)
    g.armed = false;
    CHECK(run(&g, 330, false, true, true, NULL) == 0 && !g.armed && run(&g, 360, false, true, false, NULL) == 0, "TOTK_SORA_HLGO 0: never fires, never arms");
    // nobody out when the screen came: nothing to remove, not armed
    CHECK(run(&g, 330, true, false, true, NULL) == 0 && !g.armed, "no Heartless out under the screen: not armed");
    CHECK(run(&g, 10, true, true, false, NULL) == 0, "one spawned after the screen went (free play): not removed");
    // they all died / left while the screen was up (none out): disarmed, no late removal of a new one
    run(&g, 100, true, true, true, NULL);
    run(&g, 5, true, false, true, NULL);
    CHECK(!g.armed && run(&g, 10, true, true, false, NULL) == 0, "the last one gone under the screen: disarmed, a later spawn stays");
    // the key turned off under the screen (a DLL reload: statics reset, same thing): disarmed
    run(&g, 100, true, true, true, NULL);
    CHECK(run(&g, 1, false, true, true, NULL) == 0 && !g.armed && run(&g, 10, true, true, false, NULL) == 0, "key 0 under the screen: disarmed");
    // two Game Overs in a row: fires once each
    int f1 = run(&g, 50, true, true, true, NULL) + run(&g, 50, true, true, false, NULL);
    int f2 = run(&g, 50, true, true, true, NULL) + run(&g, 50, true, true, false, NULL);
    CHECK(f1 == 1 && f2 == 1, "two Game Overs: once each (%d, %d)", f1, f2);
    // a single update of the screen is enough (a short Game Over seen once by the update)
    CHECK(run(&g, 1, true, true, true, NULL) == 0 && run(&g, 1, true, true, false, NULL) == 1, "one update with the screen up, then gone: fires");
    printf("hlgo_test: %d checks, %d failed: %s\n", g_n, g_fail, g_fail ? "FAIL" : "PASS");
    return g_fail != 0;
}
