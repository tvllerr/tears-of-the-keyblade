// Host test of tools/sora/driver/sora_totk_netnote_core.h (s328 twarp: LoK's net note line on the Tears HUD), no game.
// Build + run: sh tools/sora/driver/netnote_test.sh
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "sora_warp_core.h"   // (LoK: wn_alpha)
#include "sora_totk_netnote_core.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { g_n++; if (!(c)) { g_fail++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

int main(void) {
    char b[112];
    // the text: LoK's lines unchanged, the 10 s hint names totk.exe
    tnn_text(b, sizeof b, "Kairi joined the room");
    CHECK(!strcmp(b, "Kairi joined the room"), "joined: as it came (%s)", b);
    tnn_text(b, sizeof b, "Riku left the room");
    CHECK(!strcmp(b, "Riku left the room"), "left: as it came");
    tnn_text(b, sizeof b, "No answer from Riku: check Tailscale is on and the firewall allowed Savage Wind");
    CHECK(!strcmp(b, "No answer from Riku: check Tailscale is on and the firewall allowed totk.exe"), "hint: totk.exe (%s)", b);
    tnn_text(b, sizeof b, "allowed Savage Wind is here twice? allowed Savage Wind!");
    CHECK(!strcmp(b, "allowed Savage Wind is here twice? allowed Savage Wind!"), "only a line that ENDS with it changes");
    tnn_text(b, sizeof b, NULL);
    CHECK(b[0] == 0, "NULL = empty");
    char s[8];
    tnn_text(s, sizeof s, "Kairi joined the room");
    CHECK(strlen(s) == 7, "cut to the buffer");
    // a name with the LoK words in it (a player may call himself so): only the end counts
    tnn_text(b, sizeof b, "allowed Savage Wind joined the room");
    CHECK(!strcmp(b, "allowed Savage Wind joined the room"), "a name is never changed");
    // the alpha: LoK wn_alpha over the world-update age
    CHECK(tnn_alpha(0) == 1.0f, "new note: full");
    CHECK(tnn_alpha(WN_SHOW_MS - WN_FADE_MS - 1) == 1.0f, "before the fade: full");
    float mid = tnn_alpha(WN_SHOW_MS - WN_FADE_MS / 2);
    CHECK(mid > 0.45f && mid < 0.55f, "half way through the fade: ~0.5 (%f)", mid);
    CHECK(tnn_alpha(WN_SHOW_MS - 1) > 0, "last ms: still shown");
    CHECK(tnn_alpha(WN_SHOW_MS) == 0 && tnn_alpha(WN_SHOW_MS + 5000) == 0, "after 4 s: gone");
    CHECK(WN_SHOW_MS == 4000 && WN_FADE_MS == 600, "LoK's 4 s / 0.6 s");
    // the age step: a pause / a hitch counts at most 100 ms
    CHECK(tnn_dt(0, 5000) == 0, "first update: 0");
    CHECK(tnn_dt(5000, 5016) == 16, "one 60 fps update: 16 ms");
    CHECK(tnn_dt(5000, 65000) == TNN_DT_MAX, "a minute in the pause menu: 100 ms");
    CHECK(tnn_dt(5000, 4000) == 0, "clock step back: 0");
    // a 4 s note over 60 fps updates with a 30 s pause in the middle: still shown for ~4 s of play
    uint64_t age = 0, last = 0, t = 1000;
    int shown = 0;
    for (int i = 0; i < 400; i++, t += 16) {
        if (i == 100) t += 30000;   // (the pause: no world update for 30 s)
        age += tnn_dt(last, t), last = t;
        shown += tnn_alpha(age) > 0;
    }
    CHECK(shown >= 240 && shown <= 252, "shown ~4 s of world updates across the pause (%d updates)", shown);
    printf("netnote_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail != 0;
}
