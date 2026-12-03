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
// LoK's isreq (only the plain item pages) = the Pouch_00 screen with its PouchPlayer found (GUESS: TotK has no page word
// read here); LoK's isyaw = the PouchPlayer model's yaw change since the inventory opened (LoK: the inventory's own rotate
// yaw IS_PREVIEW_YAW). LoK's isopa (1: also the preview actor's opacity 0) = TotK's model alpha 0 (exe sora_totk_actor_alpha,
// the game's OneShotSetAlpha write): s321 menus FULL shot f1 showed the switch alone leaves the bare body shapes the inventory
// turns on again each frame. Not ported (BotW only): invdump / invcam (research aids), ismask (BotW's unit masks; TotK's
// switch is per model), the memory scan fallback (TotK finds the actor by name), roxmenu (Tears has no Roxas).
// Settings (sora_totk_cfg, read at init): TOTK_SORA_INVSORA, TOTK_SORA_ISX / ISY / ISS / ISFACE / ISYAW / ISLAYER / ISL0..3,
// TOTK_SORA_ISOPA.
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
// of Pouch_00: the preview Link stands right of centre, the description panel under the item grid on the LEFT)
typedef struct {
    int x, y, h, face, yaw, layer, l[4];
} InvPlace;
static const InvPlace INV_PLACE_DEFAULT = {.x = 720, .y = 860, .h = 58, .face = -15, .yaw = 1, .layer = 1, .l = {0, 0, 0, 0}};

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
} IV = {.mode = INVSORA_DEFAULT, .opa = 1};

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
    LOG("[invsora] invsora %d (0 old = Link shown, 1 hide the menu Link + draw Sora, 2 hide only, 3 LoK's menu-scene mode); "
        "isx %d isy %d iss %d isface %d isyaw %d, islayer %d (%d %d %d %d), isopa %d", IV.mode, IV.pl.x, IV.pl.y, IV.pl.h, IV.pl.face, IV.pl.yaw,
        IV.pl.layer, IV.pl.l[0], IV.pl.l[1], IV.pl.l[2], IV.pl.l[3], IV.opa);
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
    if (IV.mode == 2 || !IV.hidden) {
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
        LOG("[invsora] Sora drawn at feet %.1f %.1f %% of the screen, height %d %%, face %d deg (screen mode: eye %.2f %.2f %.2f fovy 30)",
            IV.pl.x / 10.0, IV.pl.y / 10.0, IV.pl.h, IV.pl.face, eye[0], eye[1], eye[2]);
    }
    IV.screen(1, eye, target, fovy);
    if (IV.pl.layer && IV.pl.l[2] > IV.pl.l[0] && IV.pl.l[3] > IV.pl.l[1])
        IV.mask(IV.pl.l[0] / 1000.0f, IV.pl.l[1] / 1000.0f, IV.pl.l[2] / 1000.0f, IV.pl.l[3] / 1000.0f);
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
