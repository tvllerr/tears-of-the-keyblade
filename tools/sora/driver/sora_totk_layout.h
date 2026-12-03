// Sora in TotK (Tears of the Keyblade), s320 layout: the driver's side of KH2's face buttons (TOTK_SORA_LAYOUT=1, the
// same start-time setting the exe reads: runtime/sora_input_win.c sora_input_layout_on). Included by sora_totk.c after LOG.
// The exe remaps the gamepad's face buttons by position BEFORE the game and this driver read them (runtime/sora_layout.h),
// so the driver keeps reading TotK's Switch names. In the world (the FIELD table):
//   Cross  (south) = X = TotK's jump (Link's jump, also with Sora's roll on)
//   Circle (east)  = Y = TotK's attack = Sora's combo (sora_totk_combo.h PAD_Y: unchanged)
//   Square (west)  = B = Sora's guard / Dodge Roll / Glide (sora_totk_guard.h g_guard_btn default B with the layout on;
//                        TotK's B (sprint / cancel / let go) where Sora cannot use it)
//   Triangle (north) = A = TotK's talk / pick up / interact (KH2's reaction command)
// Menus, talks, events (the MENU table, by position as KH2 / LoK): Circle = A confirm, Cross = B back. KH2's pause menu
// (sora_totk_camp.h) runs while TotK is paused, so it reads A / B there as LoK does: unchanged.
// KH2's command menu + shortcuts (sora_totk_magic.h) run in the world: their LoK names (A = Circle, B = Cross,
// X = Triangle, Y = Square) become Y / X / A / B with the layout on (mg_face_layout).
// Off (default) = every file exactly as before.
#pragma once
#include <stdbool.h>

#define KH2_LAYOUT_GAP_MS 250   // = runtime/sora_layout.h SORA_LAYOUT_UPDATE_MS: longer = the exe mapped presses by the MENU table
#define KH2_LAYOUT_FACE_BITS 0xfull   // Switch A B X Y

static int g_kh2_layout = -1;   // TOTK_SORA_LAYOUT, read once
static int (*g_kh2_gap_ms)(void);   // exe sora_totk_update_gap_ms (looked up: an older exe has none)
static unsigned g_kh2_menu_drops;
static bool kh2_layout(void) {
    if (g_kh2_layout < 0) {
        const char *e = sora_totk_cfg("TOTK_SORA_LAYOUT");
        g_kh2_layout = !(e && *e == '0');   // default ON since s320
        g_kh2_gap_ms = (int (*)(void))(void *)GetProcAddress(GetModuleHandleA(NULL), "sora_totk_update_gap_ms");
        LOG("layout: %s", g_kh2_layout ? "KH2 (TOTK_SORA_LAYOUT=1): Cross jump, Circle attack (Y), Square guard / roll / glide (B), "
                                         "Triangle talk / pick up (A); menus Circle confirm, Cross back"
                                       : "TotK's (TOTK_SORA_LAYOUT=0): attack Y, guard / roll / glide on TOTK_SORA_GUARD_BTN (X)");
    }
    return g_kh2_layout > 0;
}

// The first update after TotK stood still (its pause, map, inventory: the exe's MENU table, where Cross = B = back) drops
// the face buttons' presses of that wait: they were the menu's. Seen in run L1 (s320): the Cross that closed TotK's pause
// reached the next update as a B press and started Sora's Guard. Held buttons stay held (a press is an edge). KH2's
// pause menu reads its presses on the present side (sora_totk_camp.h camp_present), not here. Layout off: nothing.
static void kh2_layout_pad(uint64_t *pressed) {
    if (!kh2_layout() || !g_kh2_gap_ms || !(*pressed & KH2_LAYOUT_FACE_BITS)) return;
    int gap = g_kh2_gap_ms();
    if (gap <= KH2_LAYOUT_GAP_MS) return;
    if (!g_kh2_menu_drops++ || g_kh2_menu_drops % 50 == 0)
        LOG("layout: face press %#llx after the world stood still %d ms: the menu's, not Sora's (#%u)",
            (unsigned long long)(*pressed & KH2_LAYOUT_FACE_BITS), gap, g_kh2_menu_drops);
    *pressed &= ~KH2_LAYOUT_FACE_BITS;
}
