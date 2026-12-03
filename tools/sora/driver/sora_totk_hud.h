// Sora in TotK, step 10: the driver's feed of KH2's HUD (runtime/sora_hud_win.c, sora_hud_set / sora_hud_menu through
// totk.dll.a). Included once by sora_totk.c; hud_tick runs every driver update while Sora is posed (the HUD goes by
// itself 250 ms after the last update: the Purah Pad, the pause menu).
//   TOTK_SORA_HUD_FEED=real (default, s319 hits)  HP = Link's life from the world API (sora_totk_link_life: TotK's
//                                        quarter hearts, passed as they are, as BotW's sora.c hud_update does with BotW's
//                                        life: hp = life, hp_max = max life, the straight bar = 2 HUD units per quarter
//                                        heart, 120 -> 240); hidden (SORA_HUD_HIDE) while sora_totk_world_flags() & 7
//                                        (event, loading, a menu screen: sora_world_screens.h) or when Link is gone;
//                                        MP 100 / 100 (GUESS: KH2 Sora's starting MP, no MP in TotK yet), menu on Attack
//   TOTK_SORA_HUD_FEED=fixed            test: HP 12 / 12 (TotK's 3 starting hearts in quarters), MP 100 / 100
//   TOTK_SORA_HUD_FEED=anim             test: a 10 s loop on the world clock: full (0-2 s), a hit every 0.5 s (2-6 s,
//                                        HP 40 -> 8, MP 100 -> 0), low HP (6-8 s: KH2's red flash), healed + MP Charge
//   TOTK_SORA_HUD_FEED=0                no HUD from the driver
#pragma once
#include <math.h>
#include <stdlib.h>
#include <string.h>

__declspec(dllimport) void sora_hud_set(float hp, float hp_max, float mp, float mp_max, unsigned flags);
__declspec(dllimport) void sora_hud_menu(int cursor);
#define HUD_GAUGE 1u   // = SORA_HUD_GAUGE (runtime/sora_hud.h)
#define HUD_MENU 2u    // = SORA_HUD_MENU
#define HUD_HIDE 4u    // = SORA_HUD_HIDE (menus, events, loads: nothing drawn, values kept)

static int g_hud_feed = -1;   // -1 not read, 0 off, 1 fixed, 2 anim, 3 real
static int32_t g_hud_life = -1, g_hud_max = -1;   // (log) Link's life as last fed
static unsigned g_hud_hid = ~0u;                   // (log) the hide state as last fed

// (s320 rev3 F2) SORA_WORLD_SCREEN now comes from ONE deny list in the exe (runtime/sora_world_screens.h: menus, title,
// save / load, event fade ...); every other screen (combat markers, prompts, the autosave icon, the open world's unknown
// ones) is free play, so the driver trusts the bit (its s319 allow-list copy hud_only_screens is gone).

// (s320 magic, sora_totk_magic.h, defined after this file) Sora's MP + the menu cursor + its pages; false (magic off) =
// leaves mp / cursor as they are (100 / 100, Attack)
static bool magic_hud(float *mp, float *mp_max, int *cursor);
// (s320 drive, sora_totk_form.h) the Drive gauge plate + the Drive / Revert slot label, sent while the HUD shows; NULL = none
static void (*g_hud_drive)(void);
// (s321 m1, sora_totk_mickey.h mk_hud_guest: Mickey's HP / MP + face + pane while he is out, LoK mk_hud; NULL = none)
static void (*g_hud_guest)(float *hp, float *hp_max, float *mp, float *mp_max);
static void hud_tick(double t, unsigned wflags) {
    if (g_hud_feed < 0) {
        const char *e = sora_totk_cfg("TOTK_SORA_HUD_FEED");   // (the environment, else totk.ini sora_hud_feed)
        g_hud_feed = e && !strcmp(e, "0") ? 0 : e && !strcmp(e, "anim") ? 2 : e && !strcmp(e, "fixed") ? 1 : 3;
        LOG("hud feed: %s", g_hud_feed == 0 ? "off" : g_hud_feed == 2 ? "anim (test loop, 10 s)" : g_hud_feed == 1 ? "fixed (HP 12/12, MP 100/100)"
            : "real (Link's life, hidden in events / loads / menus; MP 100/100 GUESS)");
    }
    if (!g_hud_feed) return;
    float hp = 12, hpm = 12, mp = 100, mpm = 100;
    unsigned flags = HUD_GAUGE | HUD_MENU;
    if (g_hud_feed == 3) {
        int32_t life = 0, mx = 0;
        bool link = sora_totk_link_life(&life, &mx) == 1 && mx > 0;
        if (link) hp = (float)life, hpm = (float)mx;
        unsigned hid = !link ? 8u : wflags & 7;
        if (hid) flags |= HUD_HIDE;
        if (link && (life != g_hud_life || mx != g_hud_max))
            LOG("hud: Link's life %d -> %d / %d (quarter hearts) at world %.2f s", g_hud_life, life, mx, t), g_hud_life = life, g_hud_max = mx;
        if (hid != g_hud_hid) {
            char scr[200] = "";
            if (hid == SORA_WORLD_SCREEN) sora_totk_screens(scr, sizeof scr);
            LOG("hud: %s at world %.2f s%s%s", hid ? (hid & 8 ? "hidden (no Link)" : hid & 1 ? "hidden (event)" : hid & 2 ? "hidden (loading)" : "hidden (screen)")
                : "shown", t, *scr ? ", screens: " : "", scr);
            g_hud_hid = hid;
        }
    } else if (g_hud_feed == 2) {
        double ph = fmod(t < 0 ? 0 : t, 10.0);
        hpm = 40;
        if (ph < 2) hp = 40, mp = 100;
        else if (ph < 6) {
            int k = 1 + (int)((ph - 2) / 0.5);   // 1..8 hits
            hp = 40 - 4.0f * (float)k, mp = 100 - 12.5f * (float)k;
        } else if (ph < 8) hp = 8, mp = 0;
        else hp = 40, mp = -(float)((ph - 8) / 2.0) * 100.0f;   // (< 0: KH2's MP Charge, -mp = the charge so far)
    }
    int cursor = 0;   // Attack
    if (g_hud_feed == 3) magic_hud(&mp, &mpm, &cursor);
    sora_hud_menu(cursor);
    if (g_hud_guest && g_hud_feed == 3) g_hud_guest(&hp, &hpm, &mp, &mpm);   // (s321 m1: Mickey)
    sora_hud_set(hp, hpm, mp, mpm, flags);
    if (g_hud_drive && !(flags & HUD_HIDE)) g_hud_drive();
}
