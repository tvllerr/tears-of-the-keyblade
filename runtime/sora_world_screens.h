// Sora in TotK (s320 rev3 F2): which open TotK screen means "not free play" (SORA_WORLD_SCREEN, sora_world.h). THE one
// list: runtime/sora_world_win.c screens_scan reads it; the driver (tools/sora/driver/sora_totk_hud.h) only reads the bit.
//
// The rule is a DENY list: a screen named here (a menu, the title, save / load, game over, a system dialog, the event
// fade) sets the bit; every other screen is free-play HUD. Before s320 it was the other way round (an allow list of the
// 9 prologue HUD screens): any always-open screen not in it hid KH2's HUD for good. Seen live: the autosave icon
// SaveLoadIcon_00 hid it for seconds in the s320 levels runs, and the open world's minimap / gauges were never seen.
// An unknown screen now leaves the HUD shown; the full-screen menus also stop the player update itself (the HUD then
// goes by itself, runtime/sora_hud_win.c), so a missing name here costs at most a gauge over a menu.
//
// Names VERIFIED open in the dev copy's logs (s318-s320, prologue + Sky Island saves): Title_00, TitleMenuBG_00,
// SystemSaveLoad_00, SystemLoadList_00, PauseMenuBG_00, PauseMenuOverlay_00, Pouch_00, BoxCursor_00, EventFade_00,
// GameOver_00, MessageDialog_00, AppMap_00. Matched by prefix (the text before "_NN"), so a sibling of the same family
// (PauseMenu..., System..., Title...) counts too: GUESS that those are menus as well.
// Free-play screens seen (NOT here, so shown): BalloonMessage_00, AttentionLockOn_00, AttentionBalloon_00, DoCommand_00,
// EnemyInfo_00, PlayerStatus3D_00, PlayerStatus_00, Location_00, CtrlGuide_00, SaveLoadIcon_00, Name_00.
// LoadingFade_00 is SORA_WORLD_LOADING (sora_world_win.c), not this list.
// (s322) AppMap_00 is NOT a menu: once Link has the Purah Pad map it is the free-play MINIMAP (open with EnvironmentInfo_00
// all the time; user s322 on the downloaded Lookout Landing save: no KH2 HUD, no command menu, no KH2 menu). The full map
// = AppMenuBG_00 (the Purah Pad menu background; runtime/menu_cursor.c: the map = AppMenuOverlay_00 + AppMap_00 + AppMenuBG_00,
// the Scope has no AppMenuBG_00), so AppMenuBG is on the list instead.
#pragma once
#include <string.h>

static const char *const k_sora_menu_screens[] = {"Title", "System", "PauseMenu", "Pouch", "BoxCursor", "EventFade",
                                                   "GameOver", "MessageDialog", "AppMenuBG"};

// 1 = a layout name of the deny list ("PauseMenuBG_00", "SystemLoadList_00" ...), 0 = free play (or NULL / empty)
static inline int sora_screen_is_menu(const char *name) {
    if (!name || !*name) return 0;
    for (size_t k = 0; k < sizeof k_sora_menu_screens / sizeof *k_sora_menu_screens; k++) {
        size_t l = strlen(k_sora_menu_screens[k]);
        if (!strncmp(name, k_sora_menu_screens[k], l)) return 1;
    }
    return 0;
}
