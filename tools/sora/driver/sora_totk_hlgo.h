// Sora in TotK (Tears of the Keyblade), s328 hlgo: the KH2 Heartless and bosses go at TotK's Game Over -> Continue, as Legend of
// Kairi's go at BotW's. The pure part (host test: tools/sora/driver/hlgo_test.c); the glue is heartless_gameover in
// sora_totk_heartless.h, called once an update from sora_totk.c sora_mod_frame right before gameover_frame.
//
// What LoK does (D:/SoraBotW/src/sw-a41, read s328):
//   - runtime/sora_heartless.h hl_frame (every driver frame, called from sora.c sora_mod_frame after du_frame):
//     "if (g_loading) { hl_remove_all("a load"); return; }" - every Heartless and every boss (Dark Thorn, Sephiroth, Lingering
//     Will: all live in HL.o) goes, their effects / orbs / shots with them (hl_fx_drop). There is no Game Over rule of its own.
//   - BotW's Continue IS a load: sora.c load_latch sets g_loading while BotW's load card (screen 0x55) is up, and the card comes
//     right after the Game Over screen 0x30 goes (LoK lab log sb/s264/trial/room/logs/pc_f1.log 85354-85380: "Game Over screen
//     0x30 gone", then driver frames with "loading 1", then "back after the Game Over"). So in LoK the Heartless never outlive a
//     Continue. While the Game Over screen is up they stay (LoK lab log sb/s324/bgtest/runs/lwlockm/game.log 1907-2081: the Will
//     still out, not driven: hl_late is not reached while Link is dead).
// TotK's Continue is not a load (the user's log sb/s327/playtears/userbundle_1216.log ~3750-3800, tclhole's finding): GameOver_00
// goes, a paused tick reads progress.sav, then ~6 s of "after the screen" updates and free play, world flags 1 -> 0 with no load
// flag, so the driver's load branch (heartless_rest = LoK's "a load") never runs and the Soldiers kept fighting after Continue.
// Tears' equivalent of LoK's load after Continue = the GameOver_* screen gone after it was seen up: they go there.
// Key TOTK_SORA_HLGO (default HL_GO_DEFAULT = 1 after the lab PASS, sb/s328/hlgo/runs/go1.log): 0 = exactly before (nothing read, nothing removed).
#pragma once
#include <stdbool.h>

typedef struct {
    bool armed;   // TotK's GameOver_* screen was seen up with a Heartless / boss out
} HlGoEdge;

// one world update. on = the key, any = a Heartless / boss is out, open = TotK's GameOver_* screen is up now.
// true = the Continue (or Quit) edge: the screen was up and is gone now -> remove them (once).
static bool hlgo_edge(HlGoEdge *g, bool on, bool any, bool open) {
    if (!on || !any) { g->armed = false; return false; }
    if (open) { g->armed = true; return false; }
    if (!g->armed) return false;
    g->armed = false;
    return true;
}
