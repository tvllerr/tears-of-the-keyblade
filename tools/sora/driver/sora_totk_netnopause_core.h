// Sora in TotK (Tears of the Keyblade), s332 tnopause: the pure parts of "menus don't pause" in co-op (sora_totk_netnopause.h,
// plan recon/s332/S332_HELPER_TNOPAUSE_PLAN.md, review S332_REVIEW_332D.md), host-tested by tools/sora/driver/netnopause_test.c.
// Legend of Kairi's sora_nopause.h core (sw-a41, through -I with NP_HOST: np_decide, np_owed, np_midnight, np_pad_newly ...)
// stays as it is; what differs in Tears lives here:
//   How TotK stops the world for a menu (VERIFIED live s332 npprobe 1-3, static main+0x9a8a7c / main+0x10a9184; facts in
//   runtime/sora_pause.h): one refcounted request in the engine's PauseMgr. TotK's pause menu (+), its map (-) and its d-pad
//   quick menus are ONE type, 0xba597383. Taking its count 1 -> 0 lets the world run behind the open menu; 0 -> 1 stops it
//   again; the menu's own release never goes below 0, so a close while the count is ours (0) leaves 0.
//   LoK's UI pause state (sora_sites pause_state: 2 menu / map, 4 quick menus, 0x200 a load, other values = other UI pauses)
//   is rebuilt from that (tnop_ps) so LoK's np_decide / np_owed decide unchanged.
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#define TNOP_PM_MENU 0xba597383u   // TotK's pause menu (+), its map (-) and its d-pad quick menus: ONE type, VERIFIED live s332 np1-np3
#define TNOP_HEAL_MS 500u          // (review332d F1b) a put-back of ours with no menu for this long = an orphan: taken away again

// which allow-listed screen of the menu type is up (s332 np3, VERIFIED live). The pause menu (PauseMenuBG_00 + Pouch_00) and
// the map (PauseMenuBG_00 + AppMenuBG_00) = LoK's 2; the d-pad quick menus (ShortCut_00 / ShortCutBG_00, NO world flag 4) =
// LoK's 4. Any other holder of the type (review332d F2: two request sites take the hash from data) = NONE: it never starts.
enum { TNOP_SCR_NONE, TNOP_SCR_MENU, TNOP_SCR_QUICK };
static inline int tnop_scr_kind(const char *screens) {
    if (!screens || !*screens) return TNOP_SCR_NONE;
    if (strstr(screens, "PauseMenuBG_")) return TNOP_SCR_MENU;
    if (strstr(screens, "ShortCut")) return TNOP_SCR_QUICK;   // (ShortCut_00 first, then ShortCutBG_00: np3)
    return TNOP_SCR_NONE;
}

#define TNOP_PS_OTHER 0x40u   // any non-menu value (LoK np_menu_ps false, np_owed 0: never starts, a stop waits)
// LoK's UI pause state from TotK's. In this order (review332d F1a + F2):
//   a load (world flag 2) = 0x200 (LoK's load bit wins, as there);
//   another type has a count (the close's 0x90ddf88b, the open's 0xb584333e, a dialog ...) = OTHER: no start, and a stop owed
//     waits for it to go, so a put-back never lands in the close's window (release(menu) then request(close), back to back);
//   the menu type counts, or our take-back is out, with an allow-listed screen up = 2 / 4 from the screen;
//   the menu type counts with no allow-listed screen = OTHER (an unknown holder: never starts);
//   our take-back is out, no allow-listed screen, but world flag 4 (a menu screen of any kind) still up = OTHER (review333b
//     D4c: a tab / sub-screen change of the menu that drops PauseMenuBG_ for a while must not read as "the menu went": kept,
//     not settled; it can never start a take, D3);
//   our take-back is out and no screen = 0 (the menu went: its release found our 0; settled);
//   nothing = 0 (playing).
static inline uint32_t tnop_ps(bool menu_count, bool taken, int scr, bool other_count, bool loading, bool flag4) {
    if (loading) return 0x200u;
    if (other_count) return TNOP_PS_OTHER;
    if ((menu_count || taken) && scr != TNOP_SCR_NONE) return scr == TNOP_SCR_QUICK ? 4u : 2u;
    if (menu_count) return TNOP_PS_OTHER;
    if (taken && flag4) return TNOP_PS_OTHER;
    return 0;
}

// (review332d F1b) the heal of an orphaned put-back: put_out = a put-back of ours is still out (the exe's ledger: cleared by
// any read of 0); count = the type's count now; menu_screen = an allow-listed screen is up; flag4 = world flag 4 (a menu
// screen of any kind). Loading does NOT hold it (a load under a stuck pause may hang: GUESS). *since = the ms the conditions
// first held (0 = not holding). true = take one count away now (the caller keeps put_out and retries if that fails).
static inline bool tnop_heal_due(bool put_out, int count, bool menu_screen, bool flag4, uint64_t now, uint64_t *since) {
    if (!put_out || count < 1 || menu_screen || flag4) { *since = 0; return false; }
    if (!*since) { *since = now ? now : 1; return false; }
    return now - *since >= TNOP_HEAL_MS;
}
