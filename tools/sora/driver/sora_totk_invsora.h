// Sora in TotK (s321 menus, LOKPLAN B7 / W4): Sora instead of Link in TotK's own inventory. Port of Legend of Kairi's
// sora_invsora.h (D:/SoraBotW/src/sw-a41 runtime, s102 glitch #62 .. s108; recon S102 / S105 / S107): the inventory's Link
// preview is hidden and KH2 Sora is drawn in his place, in KH2's idle motion, turning when the player turns the preview.
// LoK's modes, same numbers (key TOTK_SORA_INVSORA, LoK "set invsora"):
//   0 off (Link shown, as before: the default until the main session's lab round; LoK's default is 3, verified s108)
//   1 the menu Link hidden + Sora drawn in SCREEN mode: Sora's own fixed camera (fovy 30, looking at 85 KH cm), feet at
//     isx / isy (1/10 % of the game picture from the left / top), height iss (% of the picture), facing isface (deg),
//     no scene depth, drawn over TotK's picture except the islayer rectangle (isl0..isl3, 1/1000 of the picture: he seems to
//     stand behind the item's description panel)
//   2 the menu Link hidden only
//   3 LoK's world mode: Sora in the preview's own UI model scene under its camera. TotK's camera of that scene is NOT found
//     yet (FIND: recon/s320 R8; an exe without sora_totk_pouch_camera), so mode 3 does what LoK does when the menu camera
//     does not read sane: screen mode (mode 1) instead, logged once.
// TotK side (VERIFIED in the dev copy, s321 menus): the inventory = the screen Pouch_00 (sora_totk_screens); the preview =
// the actor PouchPlayer (R8), found in the unit pool by name (exe sora_totk_find_actor, runtime/sora_menu_win.c), hidden
// with the game's own "only the model" switch on it and its gear (sora_totk_actor_show) every paused present, shown again
// when the inventory closes (LoK is_restore). The pause stops the player update: this runs from the driver's paused tick
// (sora_mod_present), Sora's screen camera through runtime/sora_draw_win.c sora_draw_screen (+ _mask).
// LoK's isreq (only the plain item pages; s321: = the Pouch_00 screen with its PouchPlayer found) = since s333 tinvsora also
// TotK's own page: Pouch_00 stays open on the System tab, its pane N_InOutSystem_00 fades out there (inv_layout_tick, key
// TOTK_SORA_ISREQ default 1 = LoK's g_is_req 1; 0 = s321's). LoK's isyaw = the PouchPlayer model's yaw change since the inventory opened (LoK: the inventory's own rotate
// yaw IS_PREVIEW_YAW). LoK's isopa (1: also the preview actor's opacity 0) = TotK's model alpha 0 (exe sora_totk_actor_alpha,
// the game's OneShotSetAlpha write): s321 menus FULL shot f1 showed the switch alone leaves the bare body shapes the inventory
// turns on again each frame. Not ported (BotW only): invdump / invcam (research aids), ismask (BotW's unit masks; TotK's
// switch is per model), the memory scan fallback (TotK finds the actor by name), roxmenu (Tears has no Roxas).
// Settings (sora_totk_cfg, read at init): TOTK_SORA_INVSORA, TOTK_SORA_ISX / ISY / ISS / ISFACE / ISYAW / ISLAYER / ISL0..3,
// TOTK_SORA_ISOPA, (s333 tinvsora) TOTK_SORA_ISREQ (default 1), TOTK_SORA_ISLOG (page / panel lines, default 1),
// (s334 tinvsora2) TOTK_SORA_ISLBOX (default 1: the mask = TotK's live panel box when sane; 0 = isl0..3).
// Screen mode draws Sora OVER TotK's whole picture (runtime/sora_draw_win.c draws at present): the islayer rectangle is what
// keeps the description text readable, as in LoK's screen mode. Mode 3's real fix (Sora under TotK's UI) = recon/s333
// S333_HELPER_TINVSORA.md plan (exe).
// Host test: tools/sora/driver/invsora_test.c (SORA_INV_HOST: the pure part only).
#pragma once
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#ifndef INVSORA_DEFAULT
#define INVSORA_DEFAULT 3   // (LoK g_invsora = 3 since s183; s321 lab PASS on tk_dl_para: menu Link hidden, Sora drawn)
#endif

// LoK's placement numbers (sora_invsora.h g_is_*), TotK's own where TotK's inventory differs from BotW's (s321 menus FULL shot
// of Pouch_00: the preview Link stands right of centre)
// (s333 tinvsora) islayer's rectangle = TotK's description panel (was empty: s321's shot had an EMPTY weapons page, so no panel;
// the user s333: Sora drawn over the item description). From TotK's own layout (romfs UI/LayoutArchive/Common blarc,
// blyt/Pouch_00.bflyt): RootPane > N_InOutSystem_00 > N_Info_00 (x +44) > N_State_01 > P_Base_00 (the panel's base: centre
// (534, -314) of the 1920 x 1080 layout, y up, 854 x 266) -> x 1067..1921 px, y 721..987 px of 1920 x 1080 = 556 668 1000 914:
// UNDER Sora's legs (feet at isx 720 isy 860). GUESS until a lab shot (the panel's In animation only switches N_Info_00's
// visibility, Pouch_00_InfoIn FLVI: no move). The driver logs the live P_Base_00 box once per inventory for that check.
// layer: 0 none, 1 LoK (the rectangle whenever Sora is drawn), 2 (default) only while TotK shows the panel (N_Info_00 visible;
// unknown = shown): LoK's panel is always there on the item pages, TotK's hides on an empty page and Sora's legs would be cut.
// (s334 tinvsora2, review334a F1) "shows the panel" = N_Info_00 visible AND its N_State_01 visible with alpha >= 128: TotK's
// Pouch_00_State animation (group G_State_00) fades N_State_01 (the panel's parent) by alpha while N_Info_00 stays visible.
// (s334 tinvsora2, review334a F2) lbox (TOTK_SORA_ISLBOX, default 1): the rectangle = the live P_Base_00 box (inv_box_frac of
// its global matrix) when it reads sane, else l[] (the 16:9 numbers). On a non-16:9 output upstream scales each layout's root
// back to 16:9 (tools/ultrawide_layout.py), so the panel is elsewhere in the picture than l[] says. 0 = l[] always.
typedef struct {
    int x, y, h, face, yaw, layer, l[4], lbox;
} InvPlace;
static const InvPlace INV_PLACE_DEFAULT = {.x = 720, .y = 860, .h = 58, .face = -15, .yaw = 1, .layer = 2, .l = {556, 668, 1000, 914}, .lbox = 1};

// ---- (s333 tinvsora) TotK's own Pouch_00 layout, read only (LoK isreq + islayer): which page shows + whether the panel shows.
// Pouch_00 stays open on the System tab: its InSystem animation (Pouch_00_InSystem.bflan) fades N_InOutSystem_00 (FLVC: the
// hearts, the description panel, the player status) and shows Pa_SystemController_00, so the open screen list alone cannot
// tell the System tab (the user s333: Sora over the Settings page). LoK isreq draws only on the plain item pages (BotW's
// inventory mode word 0); TotK's = N_InOutSystem_00 visible with alpha >= 128 (GUESS: the direction of the fade, lab check).
// Offsets: the exe's runtime/menu_cursor.c (upstream; eui::ScreenMgr::sInstance main+0x3acf960, eui::Screen, nn::ui2d::Layout
// and Pane, the same reads as menu_cursor.c pane_find / layout_name) and runtime/sora_world_win.c screens_scan (VERIFIED live
// s318-s333 for the screen list). Reads go through a callback (the driver: the exe's sora_totk_mem_read, readable check per read).
typedef int (*InvRdFn)(uint64_t, void *, uint32_t);
#define INV_MAIN 0x7000000000ull       // MOD_MAIN_BASE (generated/v143/layout.h; as sora_totk_light.h LT_MAIN)
#define INV_MAIN_SIZE 0x3adf000ull     // main's image in 1.4.3 (menu_cursor.c MAIN_SIZE)
#define INV_SCREEN_MGR 0x3acf960ull    // [main + X] = eui::ScreenMgr (menu_cursor.c SCREEN_MGR_V143)
enum { INV_SM_COUNT = 0x8, INV_SM_SCREENS = 0x10, INV_SCR_LAYOUT = 0x28, INV_SCR_STATE = 0x16e, INV_SCR_OPENED = 2,
       INV_LYT_ROOT = 0x18, INV_LYT_SIZE = 0x28, INV_LYT_NAME = 0x30, INV_PANE_PARENT = 0x18, INV_PANE_CHILDREN = 0x20,
       INV_PANE_LINK = 0x8, INV_PANE_SIZE = 0x50, INV_PANE_FLAG = 0x58, INV_PANE_ALPHA = 0x59, INV_PANE_BASE = 0x5b,
       INV_PANE_MTX = 0x70, INV_PANE_NAME = 0xb0, INV_PANE_NAME_MAX = 24 };
static bool inv_ptr_ok(uint64_t a) { return a >= 0x10000 && a < (1ull << 47); }
static uint64_t inv_rq(InvRdFn rd, uint64_t a) {
    uint64_t v = 0;
    return inv_ptr_ok(a) && rd(a, &v, 8) == 1 ? v : 0;
}
static bool inv_game_obj(InvRdFn rd, uint64_t p) {
    if (!inv_ptr_ok(p) || (p & 7)) return false;
    uint64_t vt = inv_rq(rd, p);
    return vt >= INV_MAIN && vt < INV_MAIN + INV_MAIN_SIZE;
}
// the string at s equals name (reads strlen(name) + 1 bytes)
static bool inv_str_is(InvRdFn rd, uint64_t s, const char *name) {
    char b[64];
    size_t n = strlen(name) + 1;
    if (n > sizeof b || !inv_ptr_ok(s) || rd(s, b, (uint32_t)n) != 1) return false;
    return !memcmp(b, name, n);
}
// the layout of the OPENED screen whose layout is called name (0 = none); *root = its root pane
static uint64_t inv_screen_layout(InvRdFn rd, const char *name, uint64_t *root) {
    uint64_t sm = inv_rq(rd, INV_MAIN + INV_SCREEN_MGR);
    if (!inv_game_obj(rd, sm)) return 0;
    uint32_t cnt = 0;
    if (rd(sm + INV_SM_COUNT, &cnt, 4) != 1 || (int32_t)cnt <= 0 || cnt > 1024) return 0;
    uint64_t arr = inv_rq(rd, sm + INV_SM_SCREENS);
    for (uint32_t i = 0; arr && i < cnt; i++) {
        uint64_t scr = inv_rq(rd, arr + 8ull * i);
        uint8_t st = 0;
        if (!inv_game_obj(rd, scr) || rd(scr + INV_SCR_STATE, &st, 1) != 1 || st != INV_SCR_OPENED) continue;
        uint64_t lyt = inv_rq(rd, scr + INV_SCR_LAYOUT);
        if (!lyt || !inv_str_is(rd, inv_rq(rd, lyt + INV_LYT_NAME), name)) continue;
        if (root) *root = inv_rq(rd, lyt + INV_LYT_ROOT);
        return lyt;
    }
    return 0;
}
static bool inv_pane_named(InvRdFn rd, uint64_t pane, const char *name) {
    char nm[INV_PANE_NAME_MAX + 1];
    if (!inv_ptr_ok(pane) || rd(pane + INV_PANE_NAME, nm, INV_PANE_NAME_MAX) != 1) return false;
    nm[INV_PANE_NAME_MAX] = 0;
    return !strcmp(nm, name);
}
// a DIRECT child of pane called name (0 = none): the intrusive child list (links at child + 8, head at pane + 0x20), as
// menu_cursor.c pane_find, one level only (the panes looked for are direct children: no walk through the item list's parts)
static uint64_t inv_pane_child(InvRdFn rd, uint64_t pane, const char *name) {
    if (!inv_ptr_ok(pane)) return 0;
    uint64_t head = pane + INV_PANE_CHILDREN, link = inv_rq(rd, head);
    for (int n = 0; link && link != head && n < 64; link = inv_rq(rd, link), n++) {
        uint64_t child = link - INV_PANE_LINK;
        if (inv_rq(rd, child + INV_PANE_PARENT) != pane) return 0;
        if (inv_pane_named(rd, child, name)) return child;
    }
    return 0;
}
// the pane's flag byte (bit 0 visible) and alpha, checking its name first (a cached pane still the same one)
static bool inv_pane_state(InvRdFn rd, uint64_t pane, const char *name, uint8_t *flag, uint8_t *alpha) {
    uint8_t fa[2];
    if (!inv_pane_named(rd, pane, name) || rd(pane + INV_PANE_FLAG, fa, 2) != 1) return false;
    *flag = fa[0], *alpha = fa[1];
    return true;
}
// LoK isreq's page: 1 the item pages, 0 not (the System tab), -1 unknown (the pane not found: draw as before)
static int inv_page_items(bool have, uint8_t flag, uint8_t alpha) {
    if (!have) return -1;
    return (flag & 1) && alpha >= 128;
}
// (s334 tinvsora2 F1) islayer 2's "TotK shows its description panel": 1 yes, 0 no, -1 unknown (N_Info_00 not read). have_st
// false (N_State_01 not found / not read) = N_Info_00 alone (s333's rule).
static int inv_panel_info(bool have_info, uint8_t fi, bool have_st, uint8_t fs, uint8_t as) {
    if (!have_info) return -1;
    if (!(fi & 1)) return 0;
    return !have_st || ((fs & 1) && as >= 128);
}
// (s334 tinvsora2 F2) a live panel box (1/1000 of the picture) sane enough for the mask: every edge within 1 % of the picture
// (rounding: TotK's own panel reads 1001 at its right edge), at least 1 % wide and high; out = it clamped to 0..1000
static bool inv_box_sane(const int b[4], int out[4]) {
    for (int i = 0; i < 4; i++)
        if (b[i] < -10 || b[i] > 1010) return false;
    if (b[2] - b[0] < 10 || b[3] - b[1] < 10) return false;
    for (int i = 0; i < 4; i++) out[i] = b[i] < 0 ? 0 : b[i] > 1000 ? 1000 : b[i];
    return true;
}
// islayer: the mask rectangle now? info: 1 TotK shows its description panel, 0 not, -1 unknown. box = the sane live panel box
// (NULL = none): used when lbox, else l[]. out = the rectangle (1/1000 of the picture).
// With the box its bottom stays at least l[3] (s334 tinvsora2 lab W, 1920x1200: the panel moved up to 651..873 but Sora's own
// screen placement, inv_screen_cam, is in 16:9 terms, so his shoe sole showed under the panel's new bottom edge; at 16:9 both
// bottoms are 914 = no change). The mask clips only Sora, nothing of TotK's picture.
static bool inv_mask_rect(const InvPlace *pl, int info, const int *box, int out[4]) {
    memcpy(out, pl->lbox && box ? box : pl->l, 4 * sizeof(int));
    if (pl->lbox && box && out[3] < pl->l[3]) out[3] = pl->l[3];
    if (!pl->layer || !(out[2] > out[0] && out[3] > out[1])) return false;
    return pl->layer == 1 || info != 0;
}
// (s334 tinvsora2 F3) the Pouch_00 layout reads only when a key needs them: isreq (the page), islayer 2 (the panel), a
// layer with the live box, the TEST AID (the page). ISREQ 0 + ISLAYER 0 = no read at all (s321's exact path).
static bool inv_layout_needed(const InvPlace *pl, int req, int tt_n) {
    return req || pl->layer == 2 || (pl->layer && pl->lbox) || tt_n > 0;
}
// a pane's box (menu_cursor.c pane_box: global matrix 3x4 at +0x70, size, base origin) -> 1/1000 of an lw x lh layout drawn
// over the whole picture (centre origin, y up): out x0 y0 x1 y1 (for the log: the lab compares it with the l[] rectangle)
static void inv_box_frac(const float size[2], const float m[12], uint8_t base, float lw, float lh, int out[4]) {
    float hw = fabsf(size[0] * m[0]) * 0.5f, hh = fabsf(size[1] * m[5]) * 0.5f, cx = m[3], cy = m[7];
    uint8_t bh = base & 3, bv = base >> 2 & 3;
    if (bh == 1) cx += hw; else if (bh == 2) cx -= hw;
    if (bv == 1) cy -= hh; else if (bv == 2) cy += hh;
    if (!(lw > 1 && lh > 1)) lw = 1920, lh = 1080;
    out[0] = (int)lroundf((cx - hw + lw / 2) / lw * 1000), out[2] = (int)lroundf((cx + hw + lw / 2) / lw * 1000);
    out[1] = (int)lroundf((lh / 2 - (cy + hh)) / lh * 1000), out[3] = (int)lroundf((lh / 2 - (cy - hh)) / lh * 1000);
}
// the first Pouch_NN name in the open screens (LoK: the inventory screen) into out
static bool inv_pouch_name(const char *screens, char *out, size_t cap) {
    for (const char *p = screens; p && *p;) {
        while (*p == ' ') p++;
        const char *e = p;
        while (*e && *e != ' ') e++;
        if (!strncmp(p, "Pouch_", 6) && (size_t)(e - p) < cap) { memcpy(out, p, (size_t)(e - p)), out[e - p] = 0; return true; }
        p = e;
    }
    return false;
}

// ---- pure part (host-tested)
// the open screens (sora_totk_screens: names, space separated) hold TotK's inventory (Pouch_NN)
static bool inv_pouch_open(const char *screens) {
    for (const char *p = screens; p && *p;) {
        while (*p == ' ') p++;
        if (!strncmp(p, "Pouch_", 6)) return true;
        while (*p && *p != ' ') p++;
    }
    return false;
}
// LoK mw_clock (sora_camp_walk.h): KH frames since the start -> the motion's clock, looping from its loop frame
static float inv_clock(double kh, float frames, float loop) {
    if (frames < 2) return 0;
    if (kh < frames) return (float)kh;
    float l = loop > 0 && loop < frames - 1 ? loop : 0;
    return l + (float)fmod(kh - l, (double)(frames - l));
}
// LoK's screen mode (sora_invsora.h is_screen_mode): Sora's camera at (0, ty, dist) looking at (0, ty, 0) down -z, fovy 30;
// his feet at (X, ty + Y, 0) where X / Y put them at x / y (1/1000 of the picture) for a 16:9 picture, iss = his 165 KH cm in
// % of the picture height. Metres (KH cm x 0.01). TotK's draw takes the camera as eye / target / fovy.
static void inv_screen_cam(const InvPlace *pl, double eye[3], double target[3], float *fovy, float feet[3]) {
    const float s = 0.01f, fov = 30 * 3.14159265f / 180, hcm = 165.0f, ty = 85.0f;
    const float frac = (float)(pl->h < 10 ? 10 : pl->h > 150 ? 150 : pl->h) / 100;
    const float half_h = hcm / frac * 0.5f, half_w = half_h * (16.0f / 9.0f), dist = half_h / tanf(fov / 2);
    eye[0] = 0, eye[1] = ty * s, eye[2] = dist * s;
    target[0] = 0, target[1] = ty * s, target[2] = 0;
    *fovy = fov;
    float X = ((float)pl->x / 1000 - 0.5f) * 2 * half_w, Y = (0.5f - (float)pl->y / 1000) * 2 * half_h;
    feet[0] = X * s, feet[1] = (ty + Y) * s, feet[2] = 0;
}
// LoK: yaw = isface + isyaw x (the preview's turn since the menu opened), degrees -> rad (the draw's face)
static float inv_face(const InvPlace *pl, bool have, float yaw0_deg, float yaw_deg) {
    float y = (float)pl->face;
    if (pl->yaw && have) y += (float)pl->yaw * remainderf(yaw_deg - yaw0_deg, 360.0f);
    return y * 3.14159265f / 180;
}
// a model matrix's yaw (row-major 3x4: forward = column 2, (m02, m22)), degrees; false = not upright enough
static bool inv_mtx_yaw(const float m[12], float *deg) {
    if (!(m[2] * m[2] + m[10] * m[10] > 1e-6f)) return false;
    *deg = atan2f(m[2], m[10]) * 180 / 3.14159265f;
    return true;
}

#ifndef SORA_INV_HOST
// ---- the driver part (needs sora_totk.c: LOG, g_mots / mot_find, sora_totk_cfg, the draw imports)
typedef int (*InvFindFn)(const char *, int, uint64_t *, uint32_t *);
typedef int (*InvOkFn)(uint64_t, uint32_t);
typedef int (*InvShowFn)(uint64_t, uint32_t, int);
typedef int (*InvMtxFn)(uint64_t, uint32_t, float *);
typedef void (*InvScrFn)(int, const double *, const double *, float);
typedef void (*InvMaskFn)(float, float, float, float);
typedef int (*InvAlphaFn)(uint64_t, uint32_t, float, float *);
typedef int (*InvMcFn)(uint64_t, uint32_t, unsigned *, unsigned *, float *);
static struct {
    int mode;
    InvPlace pl;
    bool bound, have_exe, cam_warned;
    InvFindFn find;
    InvOkFn alive;
    InvShowFn show;
    InvMtxFn mtx;
    InvScrFn screen;
    InvMaskFn mask;
    InvAlphaFn alpha;
    InvMcFn mc;
    int opa;            // LoK isopa (default 1)
    float opa0;         // the preview's own alpha before (restored at the close)
    bool opa_saved, rb_logged;
    bool open, hidden, scr_on, passed, drew_logged, yaw0_ok;
    uint64_t actor, t0, next_find, drawn0;
    uint32_t id;
    int models;
    float yaw0;
    unsigned opens, finds, passes;
    // (s333 tinvsora) LoK isreq + islayer on TotK's own Pouch_00 layout
    int req, islog;                   // TOTK_SORA_ISREQ (LoK isreq, default 1), TOTK_SORA_ISLOG (page / panel lines, default 1)
    InvRdFn rd;                       // exe sora_totk_mem_read (every exe since s320 items)
    char pouch[16];                   // the open Pouch_NN
    uint64_t p_sys, p_info, next_lfind;
    unsigned lfinds, loglines;
    int page, info;                   // inv_page_items / inv_panel_info (-1 unknown)
    bool box_said;
    // (s334 tinvsora2) F1 N_State_01 + F2 the live P_Base_00 box (re-read every 250 ms; box_ok = sane, used by the mask)
    uint64_t p_st, p_base, next_box;
    float lsz[2];                     // the layout's size (1920 x 1080)
    int box[4], box_src;              // box_src: -1 not said yet, 0 l[], 1 the live box (the log line on a change)
    bool box_ok, lneed;
    // (s333 tinvsora, TEST AID only, never for players) TOTK_SORA_TEST_INVTABS=<n>: scripted presses cannot reach a paused
    // menu (the world clock stops), so the driver taps R (sora_totk_inject) until the System tab, holds 3 s, taps L back to
    // the item pages, holds 3 s, then + (the pause closes, the run's --seconds can end). <= n taps each way. 0 = no call.
    void (*inject)(uint64_t, int);
    int tt_n, tt_phase, tt_taps;
    uint64_t tt_next;
} IV = {.mode = INVSORA_DEFAULT, .opa = 1, .req = 1, .islog = 1, .page = -1, .info = -1, .box_src = -1};

static int inv_cfg_int(const char *k, int def) {
    const char *e = sora_totk_cfg(k);
    return e && *e ? atoi(e) : def;
}
static void invsora_init(void) {
    IV.mode = inv_cfg_int("TOTK_SORA_INVSORA", INVSORA_DEFAULT);
    IV.mode = IV.mode < 0 ? 0 : IV.mode > 3 ? 3 : IV.mode;
    IV.pl = INV_PLACE_DEFAULT;
    IV.pl.x = inv_cfg_int("TOTK_SORA_ISX", IV.pl.x), IV.pl.y = inv_cfg_int("TOTK_SORA_ISY", IV.pl.y);
    IV.pl.h = inv_cfg_int("TOTK_SORA_ISS", IV.pl.h), IV.pl.face = inv_cfg_int("TOTK_SORA_ISFACE", IV.pl.face);
    IV.pl.yaw = inv_cfg_int("TOTK_SORA_ISYAW", IV.pl.yaw), IV.pl.layer = inv_cfg_int("TOTK_SORA_ISLAYER", IV.pl.layer);
    static const char *const LK[4] = {"TOTK_SORA_ISL0", "TOTK_SORA_ISL1", "TOTK_SORA_ISL2", "TOTK_SORA_ISL3"};
    for (int i = 0; i < 4; i++) IV.pl.l[i] = inv_cfg_int(LK[i], IV.pl.l[i]);
    IV.opa = inv_cfg_int("TOTK_SORA_ISOPA", 1) != 0;
    IV.req = inv_cfg_int("TOTK_SORA_ISREQ", 1) != 0, IV.islog = inv_cfg_int("TOTK_SORA_ISLOG", 1) != 0;   // (s333 tinvsora)
    IV.pl.lbox = inv_cfg_int("TOTK_SORA_ISLBOX", IV.pl.lbox) != 0;   // (s334 tinvsora2 F2)
    IV.tt_n = inv_cfg_int("TOTK_SORA_TEST_INVTABS", 0);
    IV.lneed = inv_layout_needed(&IV.pl, IV.req, IV.tt_n);           // (s334 tinvsora2 F3)
    if (IV.tt_n > 0) LOG("[invsora] TEST AID TOTK_SORA_TEST_INVTABS=%d: R taps to the System tab, L back, then + (lab only)", IV.tt_n);
    LOG("[invsora] invsora %d (0 old = Link shown, 1 hide the menu Link + draw Sora, 2 hide only, 3 LoK's menu-scene mode); "
        "isx %d isy %d iss %d isface %d isyaw %d, islayer %d (%d %d %d %d), isopa %d", IV.mode, IV.pl.x, IV.pl.y, IV.pl.h, IV.pl.face, IV.pl.yaw,
        IV.pl.layer, IV.pl.l[0], IV.pl.l[1], IV.pl.l[2], IV.pl.l[3], IV.opa);
    LOG("[invsora] isreq %d (LoK: Sora only on the item pages, not on TotK's System tab; 0 old = on every Pouch page), islayer %d "
        "(0 none, 1 LoK: always, 2 while TotK shows its description panel), islbox %d (1 the live panel box when sane, 0 the "
        "isl numbers), islog %d; Pouch layout reads %s", IV.req, IV.pl.layer, IV.pl.lbox, IV.islog, IV.lneed ? "on" : "off (s321's path)");
}
static void inv_bind(void) {
    if (IV.bound) return;
    IV.bound = true;
    HMODULE exe = GetModuleHandleA(NULL);
    IV.find = (InvFindFn)(void *)GetProcAddress(exe, "sora_totk_find_actor");
    IV.alive = (InvOkFn)(void *)GetProcAddress(exe, "sora_totk_actor_ok");
    IV.show = (InvShowFn)(void *)GetProcAddress(exe, "sora_totk_actor_show");
    IV.mtx = (InvMtxFn)(void *)GetProcAddress(exe, "sora_totk_actor_mtx");
    IV.screen = (InvScrFn)(void *)GetProcAddress(exe, "sora_draw_screen");
    IV.mask = (InvMaskFn)(void *)GetProcAddress(exe, "sora_draw_screen_mask");
    IV.alpha = (InvAlphaFn)(void *)GetProcAddress(exe, "sora_totk_actor_alpha");
    IV.mc = (InvMcFn)(void *)GetProcAddress(exe, "sora_totk_actor_mc");
    IV.rd = (InvRdFn)(void *)GetProcAddress(exe, "sora_totk_mem_read");
    if (IV.tt_n > 0) IV.inject = (void (*)(uint64_t, int))(void *)GetProcAddress(exe, "sora_totk_inject");   // (TEST AID)   // (s333 tinvsora; NULL = page / panel unknown: as before)
    IV.have_exe = IV.find && IV.alive && IV.show && IV.mtx && IV.screen && IV.mask;
    LOG("[invsora] exe exports sora_totk_find_actor / _actor_ok / _actor_show / _actor_mtx / sora_draw_screen / _mask: %s",
        IV.have_exe ? "found" : "MISSING (the inventory keeps Link: NEEDS EXE RELINK)");
}
// LoK is_off: the screen camera off, the menu Link back (LoK is_restore), Sora's menu pose gone
static void inv_off(const char *why) {
    if (IV.scr_on) {
        IV.scr_on = false;
        if (IV.screen) IV.screen(0, NULL, NULL, 0);
        sora_draw_off();   // (the world update poses Sora again at its next update)
        LOG("[invsora] Sora off (%s)", why);
    }
    if (IV.hidden && IV.show && IV.alive && IV.alive(IV.actor, IV.id)) {
        int n = IV.show(IV.actor, IV.id, 1);
        if (IV.opa_saved && IV.alpha) IV.alpha(IV.actor, IV.id, IV.opa0, NULL);
        LOG("[invsora] inventory closed: menu Link restored (%d model(s); %s)", n, why);
    } else if (IV.hidden) LOG("[invsora] inventory closed: the menu Link is gone with it (%s)", why);
    if (IV.open) LOG("[invsora] inventory over (%s): open %llu ms", why, (unsigned long long)(GetTickCount64() - IV.t0));
    IV.open = IV.hidden = IV.passed = IV.drew_logged = IV.yaw0_ok = IV.opa_saved = IV.rb_logged = false;
    IV.p_sys = IV.p_info = 0, IV.next_lfind = 0, IV.lfinds = 0, IV.loglines = 0, IV.page = IV.info = -1, IV.box_said = false;
    IV.p_st = IV.p_base = 0, IV.next_box = 0, IV.box_ok = false, IV.box_src = -1;   // (s334 tinvsora2)
    IV.actor = 0, IV.id = 0, IV.models = 0;
}
// the idle motion of base Sora's bake (LoK mot_of(MOT_IDLE): field + weapon variant 3 first), in actor 0's pose bake
static const Mot *inv_idle(void) {
    static const int var[] = {3, 2, 0, 1};
    for (int i = 0; i < 4; i++) {
        const Mot *m = mot_find(g_mots, g_nmots, MOT_IDLE * 4 + var[i]);
        if (m && sora_draw_actor_slot_frames(0, m->slot) > 0) return m;
    }
    return NULL;
}
// (s333 tinvsora) one line per page / panel change (TOTK_SORA_ISLOG, at most 24 an inventory)
#define INV_LOG(...) do { if (IV.islog && IV.loglines < 24) IV.loglines++, LOG(__VA_ARGS__); } while (0)
// (s333 tinvsora) TotK's Pouch_00 layout -> IV.page (LoK isreq) and IV.info (islayer 2). The two panes are looked up every
// 250 ms until found (a screen walk + two child lists), then only re-read (name + flag + alpha: 3 reads each) every present.
static void inv_layout_tick(uint64_t now, const char *screens) {
    if (!IV.rd) { IV.page = IV.info = -1; return; }
    uint8_t f = 0, a = 0, fi = 0, ai = 0, fs = 0, as = 0;
    bool hs = IV.p_sys && inv_pane_state(IV.rd, IV.p_sys, "N_InOutSystem_00", &f, &a);
    if (IV.p_sys && !hs) {
        IV.p_sys = IV.p_info = IV.p_st = IV.p_base = 0, IV.box_ok = false;
        INV_LOG("[invsora] Pouch layout panes went away: looking again");
    }
    if (!IV.p_sys && now >= IV.next_lfind) {
        IV.next_lfind = now + 250, IV.lfinds++;
        uint64_t root = 0, lyt = inv_pouch_name(screens, IV.pouch, sizeof IV.pouch) ? inv_screen_layout(IV.rd, IV.pouch, &root) : 0;
        uint64_t ps = lyt ? inv_pane_child(IV.rd, root, "N_InOutSystem_00") : 0;
        if (ps) {
            IV.p_sys = ps, IV.p_info = inv_pane_child(IV.rd, ps, "N_Info_00");
            // (s334 tinvsora2) N_State_01 (F1: its fade) + P_Base_00 (F2: the live box) cached with the others
            IV.p_st = IV.p_info ? inv_pane_child(IV.rd, IV.p_info, "N_State_01") : 0;
            IV.p_base = IV.p_st ? inv_pane_child(IV.rd, IV.p_st, "P_Base_00") : 0;
            if (IV.rd(lyt + INV_LYT_SIZE, IV.lsz, 8) != 1) IV.lsz[0] = IV.lsz[1] = 0;   // (inv_box_frac: 0 = 1920 x 1080)
            IV.next_box = 0;
            hs = inv_pane_state(IV.rd, ps, "N_InOutSystem_00", &f, &a);
            INV_LOG("[invsora] %s layout %llx: N_InOutSystem_00 %llx (flag %#x alpha %u), N_Info_00 %llx, N_State_01 %llx, "
                    "P_Base_00 %llx (%u looks)", IV.pouch, (unsigned long long)lyt, (unsigned long long)ps, f, a,
                    (unsigned long long)IV.p_info, (unsigned long long)IV.p_st, (unsigned long long)IV.p_base, IV.lfinds);
        } else if (IV.lfinds == 8)
            INV_LOG("[invsora] no N_InOutSystem_00 in %s's layout after 2 s (FIND): page unknown, Sora on every page as before", IV.pouch);
    }
    // (s334 tinvsora2 F2) the live description panel box, every 250 ms: the mask's rectangle when sane (islbox 1)
    if (IV.p_base && hs && now >= IV.next_box) {
        IV.next_box = now + 250;
        float sz[2], mt[12];
        uint8_t base = 0;
        int b[4], c[4];
        bool rd_ok = inv_pane_named(IV.rd, IV.p_base, "P_Base_00") && IV.rd(IV.p_base + INV_PANE_SIZE, sz, 8) == 1 &&
                     IV.rd(IV.p_base + INV_PANE_MTX, mt, 48) == 1 && IV.rd(IV.p_base + INV_PANE_BASE, &base, 1) == 1;
        if (rd_ok) inv_box_frac(sz, mt, base, IV.lsz[0], IV.lsz[1], b);
        bool ok = rd_ok && inv_box_sane(b, c);
        if (ok) memcpy(IV.box, c, sizeof c);
        IV.box_ok = ok;
        if (rd_ok && !IV.box_said) {   // the live box once an inventory (the lab compares it with islayer's l[] rectangle)
            IV.box_said = true;
            INV_LOG("[invsora] TotK's description panel P_Base_00 now at %d %d %d %d (1/1000 of the picture; layout %.0fx%.0f, "
                    "size %.0f %.0f, centre %.1f %.1f); islayer rectangle %d %d %d %d", b[0], b[1], b[2], b[3], IV.lsz[0], IV.lsz[1], sz[0],
                    sz[1], mt[3], mt[7], IV.pl.l[0], IV.pl.l[1], IV.pl.l[2], IV.pl.l[3]);
        }
        int src = IV.pl.lbox && ok ? 1 : 0;
        if (src != IV.box_src) {
            IV.box_src = src;
            if (src) INV_LOG("[invsora] islayer rectangle = TotK's live panel box %d %d %d %d (islbox 1; bottom kept >= isl3 %d)", c[0],
                             c[1], c[2], c[3], IV.pl.l[3]);
            else INV_LOG("[invsora] islayer rectangle = isl %d %d %d %d (%s)", IV.pl.l[0], IV.pl.l[1], IV.pl.l[2], IV.pl.l[3],
                         !IV.pl.lbox ? "islbox 0" : rd_ok ? "the live box is not sane" : "the live box not read");
        }
    }
    int page = inv_page_items(hs, f, a);
    // (s334 tinvsora2 F1) the panel shows = N_Info_00 visible + N_State_01 visible with alpha >= 128
    bool hi = IV.p_info && hs && inv_pane_state(IV.rd, IV.p_info, "N_Info_00", &fi, &ai);
    bool hst = hi && IV.p_st && inv_pane_state(IV.rd, IV.p_st, "N_State_01", &fs, &as);
    int info = inv_panel_info(hi, fi, hst, fs, as);
    if (page != IV.page && page >= 0)
        INV_LOG("[invsora] %s: N_InOutSystem_00 flag %#x alpha %u%s", page ? "item pages" : "System tab (TotK shows no menu Link)", f, a,
                page ? (IV.page == 0 ? ": Sora drawn again" : "") : IV.req ? ": Sora not drawn (isreq 1)" : ": Sora still drawn (isreq 0)");
    if (info != IV.info && info >= 0)
        INV_LOG("[invsora] description panel %s (N_Info_00 flag %#x, N_State_01 %s flag %#x alpha %u)%s", info ? "shown" : "hidden", fi,
                hst ? "read" : "not read", fs, as, IV.pl.layer == 2 ? (info ? ": Sora masked under it" : ": no mask") : "");
    IV.page = page, IV.info = info;
}
// (s333 tinvsora TEST AID) TOTK_SORA_TEST_INVTABS: one round a run (button bits: runtime/sora_input.h, L 6, R 7, + 10)
static void inv_test_tabs(uint64_t now) {
    if (IV.tt_n <= 0 || !IV.inject || IV.tt_phase >= 5) return;
    static const char *const PH[] = {"", "R to the System tab", "on the System tab", "L back to the item pages", "on the item pages"};
    if (IV.tt_phase == 0) {
        if (!IV.passed || now - IV.t0 < 3000) return;
        IV.tt_phase = 1, IV.tt_taps = 0, IV.tt_next = now;
        LOG("[invsora] TEST AID: start (%s, page %d, panel %d)", PH[1], IV.page, IV.info);
    }
    if (IV.tt_phase == 1 || IV.tt_phase == 3) {
        int want = IV.tt_phase == 1 ? 0 : 1;
        if (IV.page == want) {
            IV.tt_phase++, IV.tt_next = now + 3000;
            LOG("[invsora] TEST AID: %s after %d tap(s)", PH[IV.tt_phase], IV.tt_taps);
        } else if (now >= IV.tt_next) {
            if (IV.tt_taps >= IV.tt_n) {
                LOG("[invsora] TEST AID: FAIL %s: page still %d after %d taps", PH[IV.tt_phase], IV.page, IV.tt_taps);
                IV.tt_phase = 4, IV.tt_next = now;
            } else IV.inject(1ull << (IV.tt_phase == 1 ? 7 : 6), 4), IV.tt_taps++, IV.tt_next = now + 900;
        }
        return;
    }
    if (now < IV.tt_next) return;
    if (IV.tt_phase == 2) { IV.tt_phase = 3, IV.tt_taps = 0, IV.tt_next = now; return; }
    IV.inject(1ull << 10, 4), IV.tt_phase = 5;
    LOG("[invsora] TEST AID: + (the pause closes): done");
}
// every paused present (sora_mod_present); covered = the KH2 menu is over it (LoK: only frames without the camp)
static void invsora_present(bool covered) {
    if (IV.mode <= 0) { if (IV.open) inv_off("invsora 0"); return; }
    char scr[512];
    if (covered || !sora_totk_screens(scr, sizeof scr) || !inv_pouch_open(scr)) {
        if (IV.open) inv_off(covered ? "the KH2 menu over it" : "Pouch screen closed");
        return;
    }
    inv_bind();
    if (!IV.have_exe) return;
    uint64_t now = GetTickCount64();
    if (!IV.open) {
        IV.open = true, IV.t0 = now, IV.next_find = 0, IV.opens++;
        LOG("[invsora] inventory open (screens: %s), invsora %d", scr, IV.mode);
    }
    // the preview actor: found by name every 250 ms until there, then checked every present (cheap)
    if (IV.actor && !IV.alive(IV.actor, IV.id)) {
        LOG("[invsora] PouchPlayer %llx went away: looking again", (unsigned long long)IV.actor);
        IV.actor = 0, IV.hidden = false, IV.yaw0_ok = false, IV.opa_saved = false;
    }
    if (!IV.actor && now >= IV.next_find) {
        IV.next_find = now + 250, IV.finds++;
        if (IV.find("PouchPlayer", 0, &IV.actor, &IV.id)) {
            float m[12];
            bool mk = IV.mtx(IV.actor, IV.id, m);
            LOG("[invsora] menu Link: PouchPlayer actor %llx id %u found after %llu ms (%u looks); model at %.2f %.2f %.2f%s",
                (unsigned long long)IV.actor, IV.id, (unsigned long long)(now - IV.t0), IV.finds, mk ? m[3] : 0, mk ? m[7] : 0, mk ? m[11] : 0,
                mk ? "" : " (no model matrix)");
        } else if (IV.finds == 8) LOG("[invsora] no PouchPlayer in the unit pool after 2 s of inventory: Link stays (FIND)");
    }
    if (!IV.actor) return;
    // hide (every present: cheap, and the game may show it again) (the read back first: last present's writes, before this one's)
    if (IV.hidden && !IV.rb_logged && now - IV.t0 > 600 && IV.mc) {   // (read back: did its model calc take last present's?)
        unsigned v = 0, dt = 0;
        float a = -1;
        IV.rb_logged = true;
        if (IV.mc(IV.actor, IV.id, &v, &dt, &a))
            LOG("[invsora] read back after %llu ms: MC+0x9c %u, +0xac bit 20 %s, bit 17 %s, alpha %.2f", (unsigned long long)(now - IV.t0), v,
                dt & 0x100000 ? "set (not consumed: written again each present)" : "clear", dt & 0x20000 ? "set" : "clear", a);
    }
    int n = IV.show(IV.actor, IV.id, 0);
    if (n && IV.opa && IV.alpha) {   // (LoK isopa)
        float o = 1;
        if (IV.alpha(IV.actor, IV.id, 0, &o) && !IV.opa_saved) IV.opa0 = o > 0 ? o : 1, IV.opa_saved = true;
    }
    if (n && !IV.hidden) LOG("[invsora] menu Link hidden: %d model(s) (PouchPlayer + its gear), alpha 0 %s", n, IV.opa && IV.alpha ? "too (isopa 1)" : "not (isopa 0)");
    IV.hidden = n > 0, IV.models = n;
    if (IV.lneed) inv_layout_tick(now, scr);   // (s333 tinvsora: LoK isreq / islayer on TotK's own layout)
    else IV.page = IV.info = -1, IV.box_ok = false;   // (s334 tinvsora2 F3: keys 0 = no layout read, s321's path)
    inv_test_tabs(now);          // (TEST AID, key 0 = no call)
    if (IV.mode == 2 || !IV.hidden || (IV.req && IV.page == 0)) {
        if (IV.scr_on) IV.scr_on = false, IV.screen(0, NULL, NULL, 0), sora_draw_off();
        return;
    }
    if (IV.mode == 3 && !IV.cam_warned)   // (LoK: an exe without the menu camera = screen mode instead)
        IV.cam_warned = true, LOG("[invsora] world mode: TotK's menu-scene camera is not in this exe (FIND, sora_totk_pouch_camera): screen mode (invsora 1) instead");
    // screen mode (LoK is_screen_mode)
    const Mot *m = inv_idle();
    if (!m) return;
    double eye[3], target[3];
    float fovy, feet[3];
    inv_screen_cam(&IV.pl, eye, target, &fovy, feet);
    float pm[12], yd = 0;
    bool have = IV.mtx(IV.actor, IV.id, pm) && inv_mtx_yaw(pm, &yd);
    if (have && !IV.yaw0_ok) IV.yaw0 = yd, IV.yaw0_ok = true;
    float face = inv_face(&IV.pl, IV.yaw0_ok && have, IV.yaw0, yd);
    if (!IV.scr_on) {
        sora_draw_off();   // (the world's poses, a form body's too: only the menu Sora below)
        uint64_t d0 = 0;
        sora_draw_diag(NULL, 0, &d0);
        IV.drawn0 = d0;
        if (!IV.drew_logged) {   // (s334 tinvsora2 F4: once per inventory, not at every System-tab round trip)
            IV.drew_logged = true;
            LOG("[invsora] Sora drawn at feet %.1f %.1f %% of the screen, height %d %%, face %d deg (screen mode: eye %.2f %.2f %.2f fovy 30)",
                IV.pl.x / 10.0, IV.pl.y / 10.0, IV.pl.h, IV.pl.face, eye[0], eye[1], eye[2]);
        }
    }
    IV.screen(1, eye, target, fovy);
    int mr[4];   // (s333 tinvsora: islayer 2 = only while TotK shows the panel; s334 tinvsora2 F2: the live box when sane)
    if (inv_mask_rect(&IV.pl, IV.info, IV.box_ok ? IV.box : NULL, mr))
        IV.mask(mr[0] / 1000.0f, mr[1] / 1000.0f, mr[2] / 1000.0f, mr[3] / 1000.0f);
    else IV.mask(0, 0, 0, 0);
    IV.scr_on = true;
    double kh = (double)(now - IV.t0) * 0.06;   // (LoK: KH frames from the menu's open time)
    sora_draw_actor_pose(0, m->slot, inv_clock(kh, (float)m->frames, (float)m->loop), feet, face, 0.01f);
    if (!IV.passed) {   // the proof line once per inventory: Link hidden and a drawn frame since screen mode began
        uint64_t d1 = 0;
        sora_draw_diag(NULL, 0, &d1);
        if (d1 > IV.drawn0 + 2) {
            IV.passed = true, IV.passes++;
            LOG("[invsora] menu Link hidden, Sora drawn (PouchPlayer %llx, %d model(s) hidden, drawn frames %llu -> %llu, idle slot %d)",
                (unsigned long long)IV.actor, IV.models, (unsigned long long)IV.drawn0, (unsigned long long)d1, m->slot);
        }
    }
}
// every world update (sora_mod_frame): the world runs = no inventory
static void invsora_world(void) {
    if (IV.open) inv_off("the world runs again");
}
static void invsora_unload(void) {
    if (IV.open) inv_off("driver unload");
    if (IV.opens) LOG("[invsora] inventories %u, Sora shown in %u", IV.opens, IV.passes);
}
#endif   // SORA_INV_HOST
