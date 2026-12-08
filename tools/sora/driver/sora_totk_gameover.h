// Sora in TotK (Tears of the Keyblade), s323 screens (gap audit H1, user s322 Q3 "KH2 Game Over screen = PORT"): KH2's
// Game Over. Port of Legend of Kairi's s59 KH2 Game Over (D:/SoraBotW/src/sw-a41 runtime/sora.c gameover_screen /
// gameover_ready / gameover_off / gameover_tick / gameover_draw, recon/S59_HELPER_GAMEOVER.md; s60 user: Sora floats small
// in the gap under the GAME OVER logo, the game's own Continue / Quit menu shown and usable).
// What LoK does and Tears does the same (same numbers, LoK's live keys = Tears' start keys, read once):
//   - while the game's Game Over screen is up and Link is dead (life 0): KH2's Game Over float - Sora on his back, KH2's own
//     motion (GAMEOVER.mset set 252 'AK10', Sora's sub-motion: 150 frames at 30 fps, a seamless loop; the bake
//     gameover_pose.bin of LoK's gobake, 301 poses = 60 Hz ticks 0..300, the last = the first), Keyblade hidden (LoK
//     keyblade_hide), drawn in SCREEN mode (runtime/sora_draw_win.c sora_draw_screen: the driver's own camera, no scene
//     depth / drop shadow) on a sphere around his centre: distance godist 900 cm, elevation goel 8 deg, yaw goyaw 0 (+
//     gospin deg/s), fovy gofov 30, the camera moved up its own up axis so his centre sits gosy 55 % down the picture (in
//     TotK's picture: between the GAME OVER logo at ~43 % and Continue at ~65 %, recon/s321/S321_M1_gameover.png), fading
//     in from black over gofade 800 ms (the body's tint, LoK GOV.tint). gohold > 0 = LoK's old timed screen (KH2's float
//     for that long, then the game's screen alone); 0 (default) = until the screen goes.
//   - every other drawn actor off (the party, a summon): LoK's not-driving branch (sora_draw_off before gameover_draw).
//   - off when the screen goes (Continue starts the load), Link is back, the key is 0, or the driver unloads; the tint
//     and TotK's camera come back. An exe without sora_draw_screen / sora_draw_actor_world, no pose file, or a bake whose
//     bone count is not KH2 Sora's 240: the game's Game Over screen alone (one line), as LoK.
// TotK side: the Game Over screen = TotK's GameOver_00 (VERIFIED live s321 m1: "world flags 1 -> 5 (event screen) ...
// GameOver_00" 8.6 s after Link's life 0; TOTK_HOOKS_MAP s7). The player update keeps running under it (same run: the
// world-flags line came from sora_mod_frame), so the driver's frame returns right after this (LoK's not-driving branch:
// no motion pick, no mimic of Link's dead pose, no HUD). The paused tick (sora_mod_present) re-draws it too, in case the
// update stops while the screen waits for a press (GUESS: not seen).
// Not ported (no effect at LoK's defaults): goy0 (LoK 100 = no black under the logo; Tears' screen mode has no clear
// rectangle) and goblock (LoK 0 = A goes to the game's menu at once). LoK's SCREEN_GAMEOVER 0x30 = BotW's screen id.
// Settings (sora_totk_cfg: env, else totk.ini without TOTK_; read once at the first update):
//   TOTK_SORA_KH2GO=0|1       the feature (GO_DEFAULT; LoK kh2go 1)
//   TOTK_SORA_GOHOLD=<ms> _GOFADE=<ms> _GODIST=<cm> _GOEL=<deg> _GOYAW=<deg> _GOSPIN=<deg/s> _GOFOV=<deg> _GOSY=<%>
//   TOTK_SORA_GOKB=1 (Keyblade shown, idle grip)  TOTK_SORA_GOLOG=0 (no lines)
//   TOTK_SORA_GO_POSE=<path>  the bake (else <exe dir>/sora-data/gameover_pose.bin, then the dev copy
//                             D:/SoraBotW/data/gameover_pose.bin; tools/sora/kh2bake TEARS_LOK "gameover")
// Exe parts (GetProcAddress: an older exe still loads this driver): sora_draw_screen, sora_draw_actor_world,
// sora_draw_actor_tint, sora_draw_actor_off, sora_draw_actor_capacity, sora_draw_actor_bone_count.
// Host test: tools/sora/driver/gameover_test.c (-DSORA_GO_HOST: the pure part only).
#pragma once
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef GO_DEFAULT
#define GO_DEFAULT 1   // (s323 screens: flipped ON after the live PASS, sb/s323/screens/runs/go1..go5 + shots; LoK kh2go 1)
#endif
#define GO_BONES 240        // LoK SORA_RAG_BONES (Sora 228 + Keyblade 12)
#define GO_SORA_BONES 228   // LoK SORA_RAG_SORA_BONES
#define GO_KB_PARENT 178    // LoK SORA_RAG_KB_PARENT (the right palm)

// LoK's numbers (sora.c:2132 g_go_*)
typedef struct {
    int on, hold, fade, dist, el, yaw, spin, fov, sy, kb, log;
} GoCfg;
static const GoCfg GO_CFG_LOK = {.on = 1, .hold = 0, .fade = 800, .dist = 900, .el = 8, .yaw = 0, .spin = 0, .fov = 30, .sy = 55,
                                 .kb = 0, .log = 1};

// ---- pure part (host-tested)
// the open screens (sora_totk_screens: names, space separated) hold TotK's Game Over (GameOver_NN)
static bool go_screen_open(const char *screens) {
    for (const char *p = screens; p && *p;) {
        while (*p == ' ') p++;
        if (!strncmp(p, "GameOver_", 9)) return true;
        while (*p && *p != ' ') p++;
    }
    return false;
}
// LoK gameover_ready's reader: 'SKRP' {magic, ?, dirs >= 1, bones == GO_BONES}, dir 0 {u16 slot, u16 poses, u32 off}, then
// poses x bones x 12 floats at off. -> poses (>= 2), *out malloc'd; 0 = not a pose bake for this body.
static int go_pose_parse(const uint8_t *b, size_t n, float **out) {
    *out = NULL;
    uint32_t h[4];
    if (!b || n < 24) return 0;
    memcpy(h, b, 16);
    if (h[0] != 0x50524B53u || h[2] < 1 || h[3] != GO_BONES) return 0;
    uint16_t slot, poses;
    uint32_t off;
    memcpy(&slot, b + 16, 2), memcpy(&poses, b + 18, 2), memcpy(&off, b + 20, 4);
    (void)slot;
    size_t nf = (size_t)poses * GO_BONES * 12;
    if (poses < 2 || off > n || n - off < nf * sizeof(float)) return 0;
    float *p = (float *)malloc(nf * sizeof(float));
    if (!p) return 0;
    memcpy(p, b + off, nf * sizeof(float));
    *out = p;
    return poses;
}
// his centre at pose 0: the Sora bones' bounding box (model space, KH cm), LoK GOV.c
static void go_centre(const float *pose, float c[3]) {
    float lo[3] = {1e9f, 1e9f, 1e9f}, hi[3] = {-1e9f, -1e9f, -1e9f};
    for (int b = 0; b < GO_SORA_BONES; b++)
        for (int j = 0; j < 3; j++) {
            float v = pose[b * 12 + 9 + j];
            lo[j] = v < lo[j] ? v : lo[j], hi[j] = v > hi[j] ? v : hi[j];
        }
    for (int j = 0; j < 3; j++) c[j] = (lo[j] + hi[j]) / 2;
}
// LoK gameover_draw's pose: 60 Hz ticks of the wall clock, pose n-1 = pose 0, blended between the two poses around it
static float go_tick(uint64_t ms, int n) { return n < 2 ? 0 : fmodf((float)ms * 0.06f, (float)(n - 1)); }
static void go_bones_at(const float *pose, int n, float tick, float *out) {
    int i = (int)tick;
    if (i > n - 2) i = n - 2;
    if (i < 0) i = 0;
    float u = tick - (float)i;
    const float *a = pose + (size_t)i * GO_BONES * 12, *b = a + GO_BONES * 12;
    for (int k = 0; k < GO_BONES * 12; k++) out[k] = a[k] + (b[k] - a[k]) * u;
}
// LoK keyblade_hide (sora_retarget_core.h rgc_hide_bones on the Keyblade bones): every Keyblade bone collapsed onto the
// palm's position with zero axes (drawn as nothing)
static void go_kb_hide(float *bones) {
    const float *pm = bones + GO_KB_PARENT * 12;
    for (int b = GO_SORA_BONES; b < GO_BONES; b++) {
        float *m = bones + b * 12;
        for (int k = 0; k < 9; k++) m[k] = 0;
        m[9] = pm[9], m[10] = pm[10], m[11] = pm[11];
    }
}
// LoK gameover_draw's camera as TotK's screen mode takes it (eye / target / fovy, metres): Sora at the origin (feet 0, face
// 0, model = KH cm x s), the camera on a sphere around his centre tg (yaw from his +z side, elevation up), moved up its own
// up axis by sh so his centre sits sy % down the picture. LoK's view looks along -back from cam, so target = cam - back x dist.
static void go_camera(const GoCfg *c, const float centre_cm[3], float s, uint64_t ms, double eye[3], double target[3], float *fovy) {
    const float D2R = 3.14159265f / 180;
    float el = (float)c->el, yaw = ((float)c->yaw + (float)c->spin * (float)ms / 1000.0f) * D2R;
    el = (el > 80 ? 80 : el < -80 ? -80 : el) * D2R;
    float fov = (float)(c->fov > 5 && c->fov < 120 ? c->fov : 30) * D2R, dist = (float)c->dist * 0.01f;
    float tg[3] = {centre_cm[0] * s, centre_cm[1] * s, centre_cm[2] * s};
    float bk[3] = {sinf(yaw) * cosf(el), sinf(el), cosf(yaw) * cosf(el)};   // (target -> camera = the view's back axis)
    float rt[3] = {bk[2], 0, -bk[0]};                                     // (world up x back)
    float rl = sqrtf(rt[0] * rt[0] + rt[2] * rt[2]);
    rt[0] /= rl, rt[2] /= rl;
    float up[3] = {bk[1] * rt[2] - bk[2] * rt[1], bk[2] * rt[0] - bk[0] * rt[2], bk[0] * rt[1] - bk[1] * rt[0]};   // (back x right)
    float sh = ((float)c->sy / 100.0f - 0.5f) * 2 * dist * tanf(fov / 2);   // (up the camera's up: he sits lower)
    for (int j = 0; j < 3; j++) {
        eye[j] = tg[j] + bk[j] * dist + up[j] * sh;
        target[j] = tg[j] + up[j] * sh;
    }
    *fovy = fov;
}
// LoK gameover_draw's fade: the dark tint's amount, 1 at the start -> 0 after fade ms
static float go_fade(int fade, uint64_t ms) { return fade > 0 && ms < (uint64_t)fade ? 1 - (float)ms / (float)fade : 0; }

#ifndef SORA_GO_HOST
// =====================================================================================================================
// The game glue
static struct {
    GoCfg c;
    bool init, on, done;   // done: this Game Over's KH2 screen is over (or not possible): TotK's alone until it goes
    bool screen;           // GameOver_00 open (last look)
    bool dead;             // Link's life 0 at the last world update (the present path cannot read it)
    bool after;            // (s323 live go3) the float ended with the screen (Continue): no Sora until free play again
    uint64_t after_t0;
    uint64_t t0;           // GetTickCount64 at the start
    float *pose;           // poses x GO_BONES x 12 (the bake's rows, KH cm)
    int n;                 // poses
    float c3[3];           // his centre at pose 0
    int tried;
    unsigned shows;
    uint64_t said;
    char path[400];
    void (*scr)(int, const double *, const double *, float);
    void (*world)(int, const float *, const float *, float, float);
    void (*tint)(int, float, float, float, float);
    void (*off)(int);
    int (*cap)(void);
    int (*nb)(int);
    float bones[GO_BONES * 12];
} GOV;

static void go_init(void) {
    if (GOV.init) return;
    GOV.init = true;
    GOV.c = GO_CFG_LOK, GOV.c.on = GO_DEFAULT;
    const char *e;
#define GO_KEY(name, field, lo, hi) if ((e = sora_totk_cfg(name)) && *e) { int v_ = atoi(e); GOV.c.field = v_ < (lo) ? (lo) : v_ > (hi) ? (hi) : v_; }
    GO_KEY("TOTK_SORA_KH2GO", on, 0, 1);
    GO_KEY("TOTK_SORA_GOHOLD", hold, 0, 600000);
    GO_KEY("TOTK_SORA_GOFADE", fade, 0, 10000);
    GO_KEY("TOTK_SORA_GODIST", dist, 50, 10000);
    GO_KEY("TOTK_SORA_GOEL", el, -80, 80);
    GO_KEY("TOTK_SORA_GOYAW", yaw, -360, 360);
    GO_KEY("TOTK_SORA_GOSPIN", spin, -720, 720);
    GO_KEY("TOTK_SORA_GOFOV", fov, 5, 120);
    GO_KEY("TOTK_SORA_GOSY", sy, 0, 100);
    GO_KEY("TOTK_SORA_GOKB", kb, 0, 1);
    GO_KEY("TOTK_SORA_GOLOG", log, 0, 1);
#undef GO_KEY
    LOG("[gameover] %s (TOTK_SORA_KH2GO, LoK kh2go 1): hold %d ms, fade %d ms, camera %d cm el %d yaw %d spin %d fov %d, centre %d %% down, Keyblade %s",
        GOV.c.on ? "ON: KH2's Game Over float under TotK's GAME OVER logo" : "off", GOV.c.hold, GOV.c.fade, GOV.c.dist, GOV.c.el, GOV.c.yaw,
        GOV.c.spin, GOV.c.fov, GOV.c.sy, GOV.c.kb ? "shown" : "hidden");
}

// LoK gameover_ready: the exe calls + the bake, once (a hot reload reads them again)
static bool go_ready(void) {
    if (GOV.tried) return GOV.pose && GOV.scr && GOV.world;
    GOV.tried = 1;
    HMODULE exe = GetModuleHandleA(NULL);
    GOV.scr = (void (*)(int, const double *, const double *, float))(void *)GetProcAddress(exe, "sora_draw_screen");
    GOV.world = (void (*)(int, const float *, const float *, float, float))(void *)GetProcAddress(exe, "sora_draw_actor_world");
    GOV.tint = (void (*)(int, float, float, float, float))(void *)GetProcAddress(exe, "sora_draw_actor_tint");
    GOV.off = (void (*)(int))(void *)GetProcAddress(exe, "sora_draw_actor_off");
    GOV.cap = (int (*)(void))(void *)GetProcAddress(exe, "sora_draw_actor_capacity");
    GOV.nb = (int (*)(int))(void *)GetProcAddress(exe, "sora_draw_actor_bone_count");
    char cand[3][400];
    int nc = 0;
    const char *e = sora_totk_cfg("TOTK_SORA_GO_POSE");
    if (e && *e) snprintf(cand[nc++], sizeof cand[0], "%s", e);
    char exep[MAX_PATH];
    DWORD k = GetModuleFileNameA(NULL, exep, sizeof exep);
    if (k > 0 && k < sizeof exep) {
        char *s = strrchr(exep, '\\'), *s2 = strrchr(exep, '/');
        if (s2 > s) s = s2;
        if (s) *s = 0, snprintf(cand[nc++], sizeof cand[0], "%s/sora-data/gameover_pose.bin", exep);
    }
    snprintf(cand[nc++], sizeof cand[0], "D:/SoraBotW/data/gameover_pose.bin");
    const char *why = "no file";
    for (int i = 0; i < nc && !GOV.pose; i++) {
        FILE *f = fopen(cand[i], "rb");
        if (!f) continue;
        fseek(f, 0, SEEK_END);
        long n = ftell(f);
        fseek(f, 0, SEEK_SET);
        uint8_t *b = n > 0 ? (uint8_t *)malloc((size_t)n) : NULL;
        if (b && fread(b, 1, (size_t)n, f) == (size_t)n) GOV.n = go_pose_parse(b, (size_t)n, &GOV.pose);
        fclose(f);
        free(b);
        snprintf(GOV.path, sizeof GOV.path, "%s", cand[i]);
        if (!GOV.pose) why = "not a 240-bone pose bake";
    }
    int nb = GOV.nb ? GOV.nb(0) : -1;
    if (GOV.pose && nb >= 0 && nb != GO_BONES) free(GOV.pose), GOV.pose = NULL, why = "Sora's bake has another bone count";
    if (GOV.pose) go_centre(GOV.pose, GOV.c3);
    LOG("[gameover] KH2 Game Over: sora_draw_screen %s, sora_draw_actor_world %s, pose %s%s%s (%d poses; centre %.1f %.1f %.1f cm; body %d bones)%s",
        GOV.scr ? "found" : "NOT in this exe", GOV.world ? "found" : "missing", GOV.pose ? GOV.path : why, !GOV.pose && *GOV.path ? ": " : "",
        !GOV.pose ? GOV.path : "", GOV.n, GOV.c3[0], GOV.c3[1], GOV.c3[2], nb, GOV.pose && GOV.scr && GOV.world ? "" : ": TotK's Game Over screen alone");
    return GOV.pose && GOV.scr && GOV.world;
}

static void go_off(const char *why) {
    if (!strcmp(why, "unload")) free(GOV.pose), GOV.pose = NULL, GOV.tried = 0;
    if (!GOV.on) return;
    GOV.on = false;
    if (!strcmp(why, "screen gone")) GOV.after = true, GOV.after_t0 = GetTickCount64();
    if (GOV.scr) GOV.scr(0, NULL, NULL, 0);
    if (GOV.tint) GOV.tint(0, 0, 0, 0, 0);
    if (GOV.off) GOV.off(0);
    if (GOV.c.log) LOG("[gameover] KH2 Game Over off after %llu ms (%s): TotK's screen / camera again",
                      (unsigned long long)(GetTickCount64() - GOV.t0), why);
}

// LoK gameover_draw: this tick's float pose with the screen camera
static void go_draw(void) {
    if (!GOV.on || !GOV.pose) return;
    uint64_t ms = GetTickCount64() - GOV.t0;
    float tick = go_tick(ms, GOV.n);
    go_bones_at(GOV.pose, GOV.n, tick, GOV.bones);
    if (!GOV.c.kb) go_kb_hide(GOV.bones);
    double eye[3], tg[3];
    float fovy;
    go_camera(&GOV.c, GOV.c3, KH_SCALE, ms, eye, tg, &fovy);
    GOV.scr(1, eye, tg, fovy);
    if (GOV.tint) GOV.tint(0, 0, 0, 0, go_fade(GOV.c.fade, ms));   // (the fade in: dark tint, KH2's screen comes up from black)
    const float feet[3] = {0, 0, 0};
    GOV.world(0, GOV.bones, feet, 0, KH_SCALE);
    if (GOV.c.log && ms - GOV.said >= 2000) GOV.said = ms, LOG("[gameover] KH2 Game Over: %llu ms, tick %.1f, camera %.2f %.2f %.2f -> %.2f %.2f %.2f",
                                                          (unsigned long long)ms, tick, eye[0], eye[1], eye[2], tg[0], tg[1], tg[2]);
    if (ms < GOV.said) GOV.said = 0;
}

// LoK gameover_tick (on / off) + the start: every other actor off (LoK's not-driving branch: sora_draw_off)
static void go_step(bool want, const char *why_not) {
    if (!GOV.screen || !GOV.dead) GOV.done = false;
    if (want && !GOV.on && !GOV.done) {
        if (!go_ready()) { GOV.done = true; return; }
        sora_draw_off();   // (the party, a summon, the world pose: LoK's not-driving branch)
        int cap = GOV.cap ? GOV.cap() : 0;
        for (int i = 1; i < cap && GOV.off; i++) GOV.off(i);
        GOV.on = true, GOV.t0 = GetTickCount64(), GOV.said = 0, GOV.shows++;
        if (GOV.c.log) LOG("[gameover] KH2 Game Over on (#%u): Sora floats for %d ms (0 = until the screen goes), the game's menu has the pad",
                          GOV.shows, GOV.c.hold);
    }
    if (!GOV.on) return;
    if (!want) go_off(why_not);
    else if (GOV.c.hold > 0 && GetTickCount64() - GOV.t0 >= (uint64_t)GOV.c.hold) GOV.done = true, go_off("hold over");
}

// every world update, first (sora_mod_frame): true = KH2's Game Over owns the draw this update (the frame returns)
static bool gameover_frame(void) {
    go_init();
    if (!GOV.c.on && !GOV.on) return false;
    unsigned wf = sora_totk_world_flags();
    char scr[512] = "";
    bool open = (wf & SORA_WORLD_SCREEN) && sora_totk_screens(scr, sizeof scr) > 0 && go_screen_open(scr);
    if (open != GOV.screen && GOV.c.log) LOG("[gameover] TotK's GameOver screen %s (screens: %s)", open ? "up" : "gone", open ? scr : "-");
    GOV.screen = open;
    int32_t life = -1, mx = -1;
    GOV.dead = open && sora_totk_link_life(&life, &mx) == 1 && life <= 0;
    go_step(GOV.c.on && GOV.dead && GOV.screen && !(wf & SORA_WORLD_LOADING),
            !GOV.c.on ? "TOTK_SORA_KH2GO 0" : !GOV.screen ? "screen gone" : !GOV.dead ? "Link back" : "a load");
    // (s323 live go3) Continue: TotK's GameOver screen goes, then its Battle Tip loading page shows while the world still
    // updates with Link's old position: the world pose stood over that page. Sora stays off until free play again (no
    // event / load / screen flag), 60 s at most (a guard; INVENTED: LoK's BotW load has no such page).
    if (GOV.after && (!(wf & 7) || open || GetTickCount64() - GOV.after_t0 > 60000)) {
        GOV.after = false;
        if (GOV.c.log) LOG("[gameover] after the screen: Sora drawn again (%s, %llu ms)", !(wf & 7) ? "free play" : open ? "Game Over again" : "60 s guard",
                          (unsigned long long)(GetTickCount64() - GOV.after_t0));
    }
    if (GOV.after) {   // (no Link / no world: the frame's own load branch runs, its rests too)
        float lp[3];
        if (!sora_totk_link_pos(lp) || sora_totk_world_s() < 0) return false;
        sora_draw_off();
        return true;
    }
    if (!GOV.on) return false;
    go_draw();
    return true;
}
// the paused tick (sora_mod_present): the screen read again (any thread), the float drawn on
static void gameover_present(void) {
    if (!GOV.on) return;
    char scr[512] = "";
    GOV.screen = sora_totk_screens(scr, sizeof scr) > 0 && go_screen_open(scr);
    go_step(GOV.c.on && GOV.dead && GOV.screen, !GOV.screen ? "screen gone" : "Link back");
    go_draw();
}
static void gameover_rest(void) { go_off("no world"); }   // (a load / no Link: the next Game Over starts fresh; GOV.after stays: the load after Continue)
static void gameover_unload(void) {
    go_off("unload");
    if (GOV.shows) LOG("[gameover] unload: %u KH2 Game Over screen(s)", GOV.shows);
}
#endif   // SORA_GO_HOST
