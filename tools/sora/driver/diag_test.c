// Host test of tools/sora/driver/sora_totk_diag.h's pure part (the Tears message) + LoK's sora_diag_core.h as Tears feeds it
// (the "Sora can't be drawn" notice), no game. Build + run: sh tools/sora/driver/diag_test.sh [out dir]
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define SORA_DG_HOST
#include "sora_totk_diag.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { g_n++; if (!(c)) { g_fail++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static float fixed_w(void *ud, const char *s, int len) { (void)ud, (void)s; return 6.0f * (float)len; }   // ~ the sys font at 0.5

int main(void) {
    CHECK(DIAG_DEFAULT == 1, "TOTK_SORA_DIAG default 1 after the s323 live PASS (LoK: always on)");
    char msg[320];
    dg_message("D0 drawing is switched off (TOTK_SORA_DRAW=0)", msg, sizeof msg);
    printf("%s\n", msg);
    CHECK(!strncmp(msg, "Tears of the Keyblade: ", 23), "Tears' name, not Legend of Kairi's");
    CHECK(strstr(msg, "(D0 drawing is switched off (TOTK_SORA_DRAW=0))") != NULL, "the reason in brackets");
    CHECK(strstr(msg, "logs/totk.log") && strstr(msg, "github.com/tvllerr/tears-of-the-keyblade/issues"), "Tears' log + the issues page");
    CHECK(!strstr(msg, "Legend of Kairi") && !strstr(msg, "send"), "no LoK name, no 'send to <person>'");
    CHECK(strstr(msg, "logs/totk.log or the bug report zip") != NULL, "(s324 polish L1) LoK's 'or the bug report zip': Make bug report.bat exists now");
    char longr[400];
    for (size_t i = 0; i < sizeof longr - 1; i++) longr[i] = i % 7 == 6 ? ' ' : 'x';   // (words: an unbroken run is LoK's one-word line)
    longr[sizeof longr - 1] = 0;
    dg_message(longr, msg, sizeof msg);
    CHECK(strstr(msg, "issues.") != NULL, "a long reason is cut at 150: the page still fits (%zu chars)", strlen(msg));
    // LoK's wrap at 490 virtual px: the longest real message fits the 8 lines dg_compose takes
    int st[8], ln[8];
    int nl = dgc_wrap(msg, DG_MAX_W, fixed_w, NULL, st, ln, 8);
    CHECK(nl > 0 && nl <= 8, "the longest message wraps to %d line(s)", nl);
    for (int i = 0; i < nl; i++) CHECK(fixed_w(NULL, msg + st[i], ln[i]) <= DG_MAX_W, "line %d fits 490 px", i);
    // LoK's core as Tears feeds it: posed + playing, the exe's drawn count stuck = DG_NODRAW after 5 s (D0 run)
    DgCore c;
    memset(&c, 0, sizeof c);
    int k = DG_OK;
    uint64_t t = 1000;
    for (; t <= 1000 + 5000; t += 33) k = dgc_tick(&c, t, true, true, false, 7);
    CHECK(k == DG_OK, "5 s posed without a draw: not yet");
    for (; t <= 1000 + 5300; t += 33) k = dgc_tick(&c, t, true, true, false, 7);
    CHECK(k == DG_NODRAW, "past 5 s: NODRAW");
    k = dgc_tick(&c, t, true, true, false, 8);
    CHECK(k == DG_OK, "a drawn frame: gone");
    // Game Over (life 0 = not playing, Tears passes posed && playing): never a notice
    memset(&c, 0, sizeof c);
    for (t = 1000; t <= 40000; t += 33) k = dgc_tick(&c, t, false, false, false, 7);
    CHECK(k == DG_OK, "40 s of Game Over: no notice");
    printf("%s: %d checks, %d failed\n", g_fail ? "FAIL" : "PASS", g_n, g_fail);
    return g_fail ? 1 : 0;
}
