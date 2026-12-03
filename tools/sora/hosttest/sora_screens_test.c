// Host test of runtime/sora_world_screens.h (s320 rev3 F2): the deny list that sets SORA_WORLD_SCREEN. Every screen
// set the dev copy's logs showed (s318-s320) must keep its verified meaning; an unknown screen must count as free play.
// Built + run by tools/sora/hosttest/test_host.sh.
#include <stdio.h>

#include "sora_world_screens.h"

static int g_fail, g_pass;
#define CHECK(c, ...) do { if (c) g_pass++; else { g_fail++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

int main(void) {
    // free play (the prologue's 9 verified HUD screens, the autosave icon that hid the HUD in the s320 levels runs, the
    // lock-on name), and screens nobody has seen yet (the open world's minimap / gauges: names made up here)
    static const char *const play[] = {"BalloonMessage_00", "AttentionLockOn_00", "AttentionBalloon_00", "DoCommand_00",
                                       "EnemyInfo_00", "PlayerStatus3D_00", "Location_00", "CtrlGuide_00", "PlayerStatus_00",
                                       "SaveLoadIcon_00", "Name_00", "MiniMap_00", "AppMap_00", "EnvironmentInfo_00", "AppMenuOverlay_00", "Sensor_00", "Temperature_00", "", NULL};
    for (int i = 0; play[i]; i++) CHECK(!sora_screen_is_menu(play[i]), "%s must count as free play", play[i]);
    CHECK(!sora_screen_is_menu(NULL), "NULL");
    // menus + system screens seen live (title, load list, save, pause, inventory, cursor, event fade, game over, dialog, map)
    static const char *const menu[] = {"Title_00", "TitleMenuBG_00", "SystemSaveLoad_00", "SystemLoadList_00", "PauseMenuBG_00",
                                       "PauseMenuOverlay_00", "Pouch_00", "BoxCursor_00", "EventFade_00", "GameOver_00",
                                       "MessageDialog_00", "AppMenuBG_00", NULL};
    for (int i = 0; menu[i]; i++) CHECK(sora_screen_is_menu(menu[i]), "%s must hide the HUD", menu[i]);
    printf("sora_screens_test: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail != 0;
}
