// Host test of tools/sora/driver/sora_totk_ready.h's pure part (s328 readystate): TotK's open screens -> the READY
// state's title / dead / cutscene / menu, through LoK's runtime/sora_ready_core.h pick. No game.
// Build + run: sh tools/sora/driver/ready_test.sh
#include <stdbool.h>
#include <stdio.h>
#define SORA_READY_HOST
#include "sora_totk_ready.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { g_n++; if (!(c)) { g_fail++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static int state(const char *scr, const char *pre_menu, const char **w, char *menu) {
    RdyIn in = {.menu = pre_menu};
    trdy_screens_in(&in, scr, menu, 64);
    return rdy_pick(&in, w);
}

int main(void) {
    const char *w;
    char m[64];
    // free play (the s318-s320 HUD screens): in control, no menu name
    CHECK(state("BalloonMessage_00 EnemyInfo_00 PlayerStatus3D_00 PlayerStatus_00 AppMap_00 SaveLoadIcon_00", NULL, &w, m) == RDY_IN_CONTROL && !m[0], "HUD screens = in control");
    CHECK(state("", NULL, &w, m) == RDY_IN_CONTROL, "no screen");
    CHECK(state(NULL, NULL, &w, m) == RDY_IN_CONTROL, "NULL list");
    // the title (boot + its menu background), wins over another menu in the list
    CHECK(state("Title_00 TitleMenuBG_00", NULL, &w, m) == RDY_TITLE, "title");
    CHECK(state("SystemLoadList_00 Title_00", NULL, &w, m) == RDY_TITLE, "title after a System screen");
    // the pause menu: named after the first deny-listed one
    CHECK(state("PlayerStatus_00 PauseMenuBG_00 PauseMenuOverlay_00", NULL, &w, m) == RDY_MENU && !strcmp(w, "PauseMenuBG_00"), "pause: %s", w);
    CHECK(state("Pouch_00 BoxCursor_00", NULL, &w, m) == RDY_MENU && !strcmp(w, "Pouch_00"), "inventory");
    CHECK(state("AppMenuOverlay_00 AppMap_00 AppMenuBG_00", NULL, &w, m) == RDY_MENU && !strcmp(w, "AppMenuBG_00"), "Purah Pad map: %s", w);
    CHECK(state("MessageDialog_00", NULL, &w, m) == RDY_MENU && !strcmp(w, "MessageDialog_00"), "system dialog");
    // KH2's menu set by the caller first: kept
    CHECK(state("PauseMenuBG_00", "kh2", &w, m) == RDY_MENU && !strcmp(w, "kh2"), "kh2 first: %s", w);
    // Game Over: dead, also with its own menu screens
    CHECK(state("GameOver_00", NULL, &w, m) == RDY_DEAD, "game over");
    CHECK(state("MessageDialog_00 GameOver_00", NULL, &w, m) == RDY_DEAD, "game over + dialog");
    // the event fade: a cutscene, but a real menu over it wins
    CHECK(state("EventFade_00", NULL, &w, m) == RDY_CUTSCENE, "event fade");
    CHECK(state("EventFade_00 SystemSaveLoad_00", NULL, &w, m) == RDY_MENU && !strcmp(w, "SystemSaveLoad_00"), "menu over the fade");
    // extra spaces, a name longer than the buffer (skipped), a short out buffer
    CHECK(state("  PauseMenuBG_00   ", NULL, &w, m) == RDY_MENU && !strcmp(w, "PauseMenuBG_00"), "spaces");
    CHECK(state("PauseMenuXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXX_00", NULL, &w, m) == RDY_IN_CONTROL, "too long = skipped");
    {
        RdyIn in = {0};
        char small[8];
        trdy_screens_in(&in, "PauseMenuBG_00", small, sizeof small);
        CHECK(!in.menu && !small[0], "a name that does not fit the caller's buffer: no menu");
    }
    // (s330 T1) a cut list (text fills the buffer) + the screen bit, no state from the names: menu ?; a whole list or a named
    // state: unchanged
    {
        char cut[32];
        memset(cut, 'x', sizeof cut);
        memcpy(cut, "HudA_00 HudB_00 Pause", 21);
        cut[sizeof cut - 1] = 0;   // (31 chars: screens_scan's cut leaves cap - 1)
        RdyIn in = {0};
        trdy_screens_in(&in, cut, m, sizeof m);
        trdy_screen_bit_in(&in, true, cut, sizeof cut);
        CHECK(rdy_pick(&in, &w) == RDY_MENU && !strcmp(w, "?"), "cut + bit: %s", w);
        RdyIn nb = {0};
        trdy_screen_bit_in(&nb, false, cut, sizeof cut);
        CHECK(rdy_pick(&nb, &w) == RDY_IN_CONTROL, "cut, no bit");
        RdyIn whole = {0};
        trdy_screen_bit_in(&whole, true, "HudA_00", 32);
        CHECK(rdy_pick(&whole, &w) == RDY_IN_CONTROL, "whole list + bit (a race between the reads): unchanged");
        char cutp[32] = "PauseMenuBG_00 HudA_00 HudB_00x";   // (31 chars)
        RdyIn pm = {0};
        trdy_screens_in(&pm, cutp, m, sizeof m);
        trdy_screen_bit_in(&pm, true, cutp, sizeof cutp);
        CHECK(rdy_pick(&pm, &w) == RDY_MENU && !strcmp(w, "PauseMenuBG_00"), "named menu before the cut kept: %s", w);
        char cutt[32] = "Title_00 HudA_00 HudB_00 HudC_0";
        RdyIn ti = {0};
        trdy_screens_in(&ti, cutt, m, sizeof m);
        trdy_screen_bit_in(&ti, true, cutt, sizeof cutt);
        CHECK(rdy_pick(&ti, &w) == RDY_TITLE, "title before the cut kept");
        CHECK(strlen(cutp) == 31 && strlen(cutt) == 31, "test strings");
    }
    // the ready state file name for run_game.py's log
    char p[256];
    CHECK(rdy_path_from_log("\\\\?\\D:\\SoraTotK\\game\\logs\\fight_x.log", p, sizeof p) && !strcmp(p, "D:\\SoraTotK\\game\\logs\\fight_x.ready.txt"), "path %s", p);
    printf("ready_test: %d/%d passed\n", g_n - g_fail, g_n);
    return g_fail != 0;
}
