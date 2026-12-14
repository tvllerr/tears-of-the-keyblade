// Sora in TotK (Tears of the Keyblade), s328 twarp: the pure parts of the warp to a friend (sora_totk_netwarp.h), host-tested
// by tools/sora/driver/netwarp_test.c. Legend of Kairi's sora_warp_core.h (sw-a41, through -I: wa_step, the WarpRun wr_step,
// wn_alpha) stays as it is; what differs in Tears lives here:
//   spot   TotK's world is bigger than BotW's WarpDLC_DestPos range (wsp_pos_ok x +-5000, y -100..1800, z +-4000): the sky
//          islands sit far above 1800 and the Depths below -100. TotK has no PlayerSavePos read in Tears: the friend's
//          "safe spot" = his feet at his last update on the ground (twp_safe_step). The arrival faces the friend's own
//          facing (TotK's spot warp takes a rotation, no Medallion-degree quirk: LoK's WSP_DEG_ADD -180 is not used).
//   gate   LoK reads the map's own gate (WarpProhibition, event, transition, paused). Tears reads TotK's map ban test since
//          s334 (twb_read: the GameSafetyMgr bit = LoK's WarpProhibition) and refuses what it can see (no exe export / WarpMgr, the EventMgr refusing, an event, a load, a menu screen,
//          Link dead) and, Tears' own safety rule, before the paraglider (the prologue + the Great Sky Island: a warp there
//          broke the opening event in s319).
#pragma once
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// TOTK_SORA_NET_WARP's compiled default (s334 tcoopflip4: ON = LoK's own default, sora_net_warp.h g_warp_net = true, after the
// two-copy warp labs passed: s331 r3 + m1 (with the key) and s334 w1 (defaults only, through the Co-op Tests row's own set).
// TOTK_SORA_NET_WARP=0 = the driver before s328 (no hooks: a friend's ASK gets LoK's no-hook answer, no note, no row).
#ifndef TWP_DEFAULT
#define TWP_DEFAULT 1
#endif
// the start-time key: unset / empty = TWP_DEFAULT, "0..." = off, anything else = on (the drivers' usual 0|1 rule, = tfk_on_from)
static inline int twp_on_from(const char *e) { return e && *e ? *e != '0' : TWP_DEFAULT; }

// TotK's map in metres: x -6000..6000, z -5000..5000 (the map's 12 x 10 km); y from the Depths' floor to the highest sky
// island. GUESS bounds with a margin (sky islands seen up to ~2700 m, the Depths down to ~-1500 m).
#define TWP_X 6500.0f
#define TWP_Z 5500.0f
#define TWP_Y_LO (-2500.0f)
#define TWP_Y_HI 4500.0f
static inline bool twp_pos_ok(const float p[3]) {
    return p && isfinite(p[0]) && isfinite(p[1]) && isfinite(p[2]) && fabsf(p[0]) <= TWP_X && fabsf(p[2]) <= TWP_Z && p[1] >= TWP_Y_LO &&
           p[1] <= TWP_Y_HI && !(p[0] == 0 && p[1] == 0 && p[2] == 0);
}
// LoK wsp_choose (flags NWF_*: 1 ground, 2 save ok, 4 MainField) with the TotK range and no -180
enum { TWP_NONE = 0, TWP_LIVE = 1, TWP_SAFE = 2 };
static const char *const TWP_NAME[3] = {"none", "his feet (on the ground)", "his last spot on the ground"};
static inline int twp_choose(uint8_t flags, const float live[3], float live_deg, const float save[3], float save_deg, float pos[3], float *deg) {
    if (!(flags & 4)) return TWP_NONE;
    if ((flags & 1) && twp_pos_ok(live)) {
        memcpy(pos, live, 12), *deg = live_deg;
        return TWP_LIVE;
    }
    if ((flags & 2) && twp_pos_ok(save)) {
        memcpy(pos, save, 12), *deg = save_deg;
        return TWP_SAFE;
    }
    return TWP_NONE;
}
// degrees -> radians for the export, normalised to [-pi, pi)
static inline float twp_rad(float deg) {
    if (!isfinite(deg)) return 0;
    double r = fmod((double)deg + 180.0, 360.0);
    if (r < 0) r += 360.0;
    return (float)((r - 180.0) * 3.14159265358979323846 / 180.0);
}
// the friend side's safe spot: his feet at every update on the ground (kept while in the air / swimming / climbing).
// (s334 review334i W1) only while the area is "MainField" (NET.area, the answer's NWF_MAINFIELD test): LoK's saved spot is the
// game's own MainField save position; a shrine / temple scene has its own coordinates, so any other area (or "" = not known)
// forgets the spot and the next MainField ground update starts a new one. A load (TotK's world flag bit 2: his fast travel)
// forgets it too: the spot he left is never his new one (LoK's game save position moves with the travel; GUESS for BotW's
// timing, the rule only refuses more). keep = "MainField and not in a load"; twp_tick calls this every player update (and twp_present forgets the spot in a load).
static inline void twp_safe_step(bool ground, bool keep, const float feet[3], float face_deg, float safe[3], float *safe_deg, bool *have) {
    if (!keep) { *have = false; return; }
    if (!ground || !twp_pos_ok(feet)) return;
    memcpy(safe, feet, 12), *safe_deg = face_deg, *have = true;
}
// (s334 review334i W1) the answer's NWF_SAVE: never during a load (LoK warp_spot_fill, sw-a41 runtime/sora_warp.h `!g_loading`,
// its s271 review M2): a friend mid fast travel is refused, never sent to the spot he is leaving
static inline bool twp_save_give(bool have_safe, bool loading) { return have_safe && !loading; }
// (s334 review334i W3) the Co-op Tests page's Warp to Friend row: the key on AND this totk.exe exports sora_totk_warp_to
// (an old exe: hidden, every pick would end in a log line only)
static inline bool twp_row_on(int key_on, bool export_ok) { return key_on && export_ok; }

// ---- gate ----
// (s334 twarpban, review334i W2) TWG_PROHIBITED = LoK's WG_PROHIBITED (sw-a41 sora_warp_core.h: the map's own WarpProhibition
// test): TotK's map asks main+0x215e54c before it offers Travel; 0 = only Cancel + "You can't travel from here."
// (LayoutMsg/AppMap_00 Text_Warp). Added last so the older values keep their numbers (log text only, never on the wire).
enum { TWG_OK = 0, TWG_NO_EXPORT, TWG_NOT_READY, TWG_EVENT, TWG_LOADING, TWG_SCREEN, TWG_LIFE_UNKNOWN, TWG_DEAD, TWG_PROLOGUE, TWG_PROHIBITED, TWG_N };
static const char *const TWG_WHY[TWG_N] = {
    "allowed", "this totk.exe has no sora_totk_warp_to (NEEDS EXE RELINK with s328 twarp)",
    "TotK's WarpMgr / EventMgr not there or not taking requests now", "an event is running", "a load is up",
    "a menu / system screen is open", "Link's life not readable", "Link is dead",
    "no paraglider yet (the prologue / Great Sky Island: Tears never warps there)",
    "TotK forbids travel here (a GameSafety section is on: the map's main+0x215e54c says \"You can't travel from here\")"};
typedef struct {
    bool export_ok, ready, event, loading, screen;
    bool life_ok;
    int life;
    bool para_ok, para;   // IsGet.Parasail read / its value (not read = refused: the prologue rule needs it)
    bool ban;             // (s334) twb_read's answer: the map would refuse travel now (not readable = false, as the map)
} TwgIn;
static inline int twg_gate(const TwgIn *g) {
    if (!g || !g->export_ok) return TWG_NO_EXPORT;
    if (g->ban) return TWG_PROHIBITED;   // (LoK order: sites, cpu, ui, PROHIBITED, event ...)
    if (g->event) return TWG_EVENT;
    if (g->loading) return TWG_LOADING;
    if (g->screen) return TWG_SCREEN;
    if (!g->ready) return TWG_NOT_READY;
    if (!g->life_ok) return TWG_LIFE_UNKNOWN;
    if (g->life <= 0) return TWG_DEAD;
    if (!g->para_ok || !g->para) return TWG_PROLOGUE;
    return TWG_OK;
}

// ---- (s334 twarpban) TotK's own travel ban = main+0x215e54c, read step for step (TotK 1.4.3, Ghidra s334, report
// D:/SoraBotW/recon/s334/S334_HELPER_TWARPBAN.md). The map: comp = main+0x89f9b0([[main+0x395dc70]], 0x2f), cast to
// GameSafetyMgr (type main+0xc1e62c; its vt[0] main+0x536d20 returns the object itself on a match); refused when comp &&
// (u16 [comp+0x58] >> 2) & 1 (main+0x1fa8c9c); no component / another type = allowed. Here: the same scene lookup as
// runtime/sora_warp_win.c warp_mgr() (gm = [main+0x3add238], sc = [gm+0x1e8], count u32 [sc+0x50], array [sc+0x58]) and a
// vtable compare for the cast (ctor main+0xca02c8 writes main+0x36d71f0). Bit 2 is set / cleared only by the GameSafetyMgr
// update main+0xd98a80 when a GameSafety section (RSDB GameSafetySetting: the No-Escape areas = minigames, the Ganondorf
// battles, Sage defenses ...) starts / ends. Live in a section: GUESS (no tester save is inside one).
#define TWB_SCENE_HOLDER 0x3add238ull   // [main + X] = gm
#define TWB_GM_SCENE 0x1e8
#define TWB_COMP 0x2f                   // GameSafetyMgr's index in the scene-component table main+0xc1d9b0
#define TWB_VTABLE 0x36d71f0ull
#define TWB_FLAGS 0x58                  // u16; bit 2 = a GameSafety section is on = no travel
#define TWB_ID 0x5c                     // u32: the section's id (log only)
typedef int (*twb_rd_fn)(uint64_t a, void *out, uint32_t n);   // the exe's sora_totk_mem_read: 1 = copied
enum { TWB_NONE = 0, TWB_READ = 1 };   // NONE = no GameSafetyMgr / not readable (the map: allowed)
static inline int twb_read(twb_rd_fn rd, uint64_t main_base, bool *ban, uint16_t *flags, uint32_t *id) {
    uint64_t gm = 0, sc = 0, arr = 0, gs = 0, vt = 0;
    uint32_t n = 0, sid = 0;
    uint16_t f = 0;
    *ban = false, *flags = 0, *id = 0;
    if (!rd || !rd(main_base + TWB_SCENE_HOLDER, &gm, 8) || !gm || !rd(gm + TWB_GM_SCENE, &sc, 8) || !sc || !rd(sc + 0x50, &n, 4) ||
        n <= TWB_COMP || !rd(sc + 0x58, &arr, 8) || !arr || !rd(arr + 8 * TWB_COMP, &gs, 8) || !gs || (gs & 7) || !rd(gs, &vt, 8) ||
        vt != main_base + TWB_VTABLE || !rd(gs + TWB_FLAGS, &f, 2))
        return TWB_NONE;
    if (rd(gs + TWB_ID, &sid, 4)) *id = sid;
    *flags = f, *ban = (f >> 2) & 1;
    return TWB_READ;
}
// TEST AID TOTK_SORA_TEST_WARPBAN=1: the gate sees a ban (a lab proof of the refusal line; no tester save is in a section).
// Unset / anything but "1" = nothing.
static inline bool twb_test_on(const char *s) { return s && !strcmp(s, "1"); }

// ---- test aid TOTK_SORA_WARP_TEST=<slot>[@<seconds>] / TOTK_SORA_WARP_TO=<x>,<y>,<z>[,<deg>][@<seconds>] ----
// -> true = parsed: slot 1..3 (NET_MAX_PEERS) (or the spot), after secs seconds of world updates (default 20)
static inline bool twp_parse_test(const char *s, int *slot, float *secs) {
    if (!s || !*s) return false;
    int k = 0;
    float t = 20;
    const char *at = strchr(s, '@');
    k = atoi(s);
    if (at) t = (float)atof(at + 1);
    if (k < 1 || k > 3 || !isfinite(t) || t < 0 || t > 600) return false;
    *slot = k, *secs = t;
    return true;
}
static inline bool twp_parse_to(const char *s, float pos[3], float *deg, float *secs) {
    if (!s || !*s) return false;
    float x, y, z, d = 0, t = 20;
    int n = sscanf(s, "%f,%f,%f,%f", &x, &y, &z, &d);
    const char *at = strchr(s, '@');
    if (at) t = (float)atof(at + 1);
    if (n < 3 || !isfinite(t) || t < 0 || t > 600) return false;
    pos[0] = x, pos[1] = y, pos[2] = z, *deg = n >= 4 ? d : 0, *secs = t;
    return twp_pos_ok(pos);
}
