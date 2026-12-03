// Sora in TotK (Tears of the Keyblade), s321 light: Sora's body light follows TotK's time of day, ported from Legend of
// Kairi (D:/SoraBotW/src/sw-a41 runtime/sora_light.h, s121 a1 "KH2 soft" + s124d sun cap / warmth + lightsat). Included
// once by sora_totk.c after LOG. Game thread (the driver's update).
//
// LoK: from the hour (0..24) a sun direction (east -> south -> west arc, peak 60 deg at noon; a moon from the west at
// night) and a sun colour (keyframes: dim blue night, orange dawn, warm white day, red-orange dusk), an ambient top /
// bottom from it, rain greys + dims it, snow cools it, indoor = a fixed neutral light; the 16-float block goes to the
// exe's sora_draw_light every frame (L0 sun dir + style, L1 sun rgb + amount, L2 ambient top + floor, L3 ambient bottom +
// saturation). light_compose / light_sun_dir / light_sun_rgb are LoK's own functions, compiled from that tree
// (runtime/sora_light.h with LIGHT_TEST_ONLY: its pure part only, no copy here).
// Tears (exe runtime/sora_draw_win.c, s321 light): his light stays the picture around him (the probe: brightness, so day /
// night / caves stay TotK's own); with this block the KEY light comes from LoK's sun direction (world) and the key /
// ambient take LoK's sun / ambient hue (luminance 1, mixed in by LoK's amount), then LoK's saturation. Off = today's look.
//
// TotK's time (VERIFIED: sloppinheimer/totk-pc-recomp docs/coop/facts/engine.md 11.1, MIT, "measured 2026-11-04"; checked
// again live here, see the s321 report): the world manager [main+0x3a83968], its +0x98 = the time object, +0x28 = the
// second of the day (float 0..86400); hour = it / 3600. Read with the exe's sora_totk_mem_read (readable check, no scan).
// Not ported yet (no TotK read; LoK's inputs stay 0, logged once): the weather (rain / snow: TotK's weather at an actor is
// a function call, engine.md 11.2) and indoor (shrines + temples, user s320 Q8: R5 FIND). LoK's BotW sun-pass words
// (lightsrc 1) and its sun shadow / cast shadow / blob have no TotK part here (Tears has its own drop shadow).
//
// Settings (sora_totk_cfg: env, else totk.ini without TOTK_):
//   TOTK_SORA_LIGHT_TOD=1            on (default 0 = OFF: the exe gets no block, today's look exactly)
//   TOTK_SORA_LIGHT_TOD_STYLE=1..3   LoK lightstyle (1 KH2 soft; the exe uses the direction + hue for every style)
//   TOTK_SORA_LIGHT_TOD_AMT=<pct>    LoK lightamt (70): how much of LoK's hue
//   TOTK_SORA_LIGHT_TOD_FLOOR=<pct>  LoK lightfloor (65), sent as LoK does
//   TOTK_SORA_LIGHT_TOD_YAW=<deg>    LoK lightyaw (0): turns the sun's arc (east / north GUESS)
//   TOTK_SORA_LIGHT_TOD_SAT=<pct>    LoK lightsat (130, LoK's default since s288; 100 = unchanged)
//   TOTK_SORA_LIGHT_TOD_SUNMAX=<pct> LoK lsunmax (105), TOTK_SORA_LIGHT_TOD_WARM=<pct> LoK lwarm (0)
//   TOTK_SORA_LIGHT_TOD_LOG=1        a line every 2 s (else every 20 s)
//   TOTK_SORA_LIGHT_HOUR=<h>[,<h>...] TEST AID (LoK lighthour): the hour used instead of TotK's; a list = the next one
//                                    every TOTK_SORA_LIGHT_HOUR_EVERY world seconds (default 6) from the first world
// Log tag "[light]".
#pragma once
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#pragma push_macro("PI")
#undef PI   // (sora_totk.c's PI macro: LoK's light_sun_dir has a local PI)
#define LIGHT_TEST_ONLY
#include "sora_light.h"   // (Legend of Kairi's runtime/sora_light.h: light_compose and its helpers, pure)
#undef LIGHT_TEST_ONLY
#pragma pop_macro("PI")

#define LT_WM_PTR 0x3a83968ull   // [main + X] = the world manager (engine.md 11.1)
#define LT_WM_TIME 0x98u         // world manager + X = the time object
#define LT_TIME_SEC 0x28u        // time object + X = float, second of the day (0..86400)
#define LT_MAIN 0x7000000000ull  // MOD_MAIN_BASE (generated/v143/layout.h)
#define LT_HOURS 8

// the 16-float block (pure: light_test.c): LoK light_tick's math after the world read, without the BotW sun words
static void lt_block(float hour, float yaw, float rain, float snow, float indoor, int style, int amt, int floor_, int sunmax,
                     int warm, int sat, float p[16]) {
    light_compose(hour, yaw, rain, snow, indoor, style, amt / 100.0f, floor_ / 100.0f, p);
    float mx = fmaxf(p[4], fmaxf(p[5], p[6])), cap = sunmax / 100.0f;   // (LoK s124d: sun cap, the floor compensates)
    if (cap > 0 && mx > cap) {
        float k = cap / mx;
        p[4] *= k, p[5] *= k, p[6] *= k, p[11] /= k;
    }
    float w = warm / 100.0f;
    p[4] *= 1 + w, p[6] *= 1 - w;
    p[15] = (float)(sat - 100) / 100.0f;   // (LoK lightsat: the shader's saturation change; 0 = unchanged)
}
// TotK's second of the day -> hour (NaN / out of range = -1)
static float lt_hour_of(float sec) { return sec >= 0.0f && sec <= 86400.5f ? fmodf(sec, 86400.0f) / 3600.0f : -1.0f; }

#ifndef SORA_LIGHT_HOST
static struct {
    int on, style, amt, floor_, yaw, sat, sunmax, warm, log;
    float hours[LT_HOURS];
    int nhours;
    double every, t0;
    bool have_t0, said_time, said_bad, said_off;
    float last_hour;              // the last good hour of TotK's clock (-1 none)
    int frame;
    void (*draw)(const float *, int);
    int (*rd)(uint64_t, void *, uint32_t);
    unsigned sent, reads_bad;
} LT = {.on = 1, .style = 1,   // (s321: ON = LoK g_light 1, hours verified live)
         .amt = 70, .floor_ = 65, .sat = 130, .sunmax = 105, .every = 6, .last_hour = -1};

static int lt_int(const char *k, int def) { const char *e = sora_totk_cfg(k); return e && *e ? atoi(e) : def; }
static float lt_hour_now(void);
static void light_init(void) {
    const char *e;
    if ((e = sora_totk_cfg("TOTK_SORA_LIGHT_TOD")) && *e) LT.on = *e == '1';
    HMODULE exe = GetModuleHandleA(NULL);
    LT.draw = (void (*)(const float *, int))(void *)GetProcAddress(exe, "sora_draw_light");
    if (LT.draw) { float z[16] = {0}; LT.draw(z, 16); }   // (LoK: after a hot reload the exe may hold the old DLL's block)
    // (the clock + the hour test aid also serve the Auto Outfits, sora_totk_outfit.h, light on or off: LoK's ofx_auto_pick
    // reads the same world env and the light's lighthour override)
    LT.rd = (int (*)(uint64_t, void *, uint32_t))(void *)GetProcAddress(exe, "sora_totk_mem_read");
    if ((e = sora_totk_cfg("TOTK_SORA_LIGHT_HOUR")) && *e) {
        const char *p = e;
        while (*p && LT.nhours < LT_HOURS) {
            char *end;
            float h = strtof(p, &end);
            if (end == p) break;
            LT.hours[LT.nhours++] = light_wrap24(h);
            p = *end == ',' ? end + 1 : end;
        }
    }
    if ((e = sora_totk_cfg("TOTK_SORA_LIGHT_HOUR_EVERY")) && *e) LT.every = atof(e) > 0.5 ? atof(e) : 0.5;
    g_of_hour = lt_hour_now;
    if (!LT.on) { LOG("[light] time of day off (TOTK_SORA_LIGHT_TOD=1 = LoK's sun by TotK's hour in Sora's key light)"); return; }
    LT.style = lt_int("TOTK_SORA_LIGHT_TOD_STYLE", 1), LT.style = LT.style < 1 ? 1 : LT.style > 3 ? 3 : LT.style;
    LT.amt = lt_int("TOTK_SORA_LIGHT_TOD_AMT", 70), LT.floor_ = lt_int("TOTK_SORA_LIGHT_TOD_FLOOR", 65);
    LT.yaw = lt_int("TOTK_SORA_LIGHT_TOD_YAW", 0), LT.sat = lt_int("TOTK_SORA_LIGHT_TOD_SAT", 130);
    LT.sat = LT.sat < 0 ? 0 : LT.sat > 300 ? 300 : LT.sat;
    LT.sunmax = lt_int("TOTK_SORA_LIGHT_TOD_SUNMAX", 105), LT.warm = lt_int("TOTK_SORA_LIGHT_TOD_WARM", 0);
    LT.warm = LT.warm < -50 ? -50 : LT.warm > 50 ? 50 : LT.warm;
    LT.log = lt_int("TOTK_SORA_LIGHT_TOD_LOG", 0) != 0;
    LOG("[light] time of day ON (LoK style %d, amount %d%%, floor %d%%, yaw %d, sat %d%%, sun max %d%%, warm %d%%): sora_draw_light %s, "
        "TotK clock %s%s; weather / indoor: no TotK read yet (0)", LT.style, LT.amt, LT.floor_, LT.yaw, LT.sat, LT.sunmax, LT.warm,
        LT.draw ? "found" : "NOT in this exe (no light: the exe's look stays)", LT.rd ? "via sora_totk_mem_read" : "NOT readable (no sora_totk_mem_read)",
        LT.nhours ? "; TEST AID TOTK_SORA_LIGHT_HOUR" : "");
}
// TotK's second of the day (engine.md 11.1): 1 = read
static int lt_read_sec(float *sec) {
    uint64_t wm = 0, tm = 0;
    if (!LT.rd || LT.rd(LT_MAIN + LT_WM_PTR, &wm, 8) != 1 || !wm) return 0;
    if (LT.rd(wm + LT_WM_TIME, &tm, 8) != 1 || !tm) return 0;
    return LT.rd(tm + LT_TIME_SEC, sec, 4) == 1;
}
// the hour in force (TotK's clock, else the last good one, else noon; the TEST AID list wins), the world clock t of the
// last light_tick; *src = where it came from. Reads TotK's clock (one 3-read chain).
static double g_lt_t = -1;
static float lt_hour_src(double t, const char **src) {
    float sec = -1, h = -1;
    int got = lt_read_sec(&sec);
    if (got) h = lt_hour_of(sec);
    if (h >= 0) {
        LT.last_hour = h;
        if (!LT.said_time) LT.said_time = true, LOG("[light] TotK clock: second of the day %.1f = %02d:%02d at world %.2f s", sec, (int)h, (int)(fmodf(h, 1.0f) * 60), t);
    } else if (!LT.said_bad) {
        LT.said_bad = true, LT.reads_bad++;
        LOG("[light] TotK clock not readable (%s, value %.1f): LoK's last hour / noon", got ? "out of range" : "read failed", sec);
    }
    float hour = LT.last_hour >= 0 ? LT.last_hour : 12.0f;
    *src = LT.last_hour >= 0 ? "TotK" : "noon (no clock)";
    if (LT.nhours && t >= 0) {   // (TEST AID)
        if (!LT.have_t0) LT.have_t0 = true, LT.t0 = t;
        int i = (int)((t - LT.t0) / LT.every);
        if (i < 0) i = 0;
        static int last_i = -1;
        hour = LT.hours[i % LT.nhours], *src = "TEST AID TOTK_SORA_LIGHT_HOUR";
        if (i != last_i) last_i = i, LOG("[light] TEST AID: hour %.2f from world %.2f s (TotK's %.2f)", hour, t, LT.last_hour);
    }
    return hour;
}
// (Auto Outfits) the hour now: < 0 = no clock read yet and no test hour (LoK: no world env = keep what is on)
static float lt_hour_now(void) {
    const char *src;
    float h = lt_hour_src(g_lt_t, &src);
    return LT.last_hour >= 0 || (LT.nhours && g_lt_t >= 0) ? h : -1.0f;
}
// every update while Link is in the world (t = the world clock)
static void light_tick(double t) {
    g_lt_t = t;
    if (!LT.on || !LT.draw) return;
    const char *src;
    float hour = lt_hour_src(t, &src);
    float p[16];
    lt_block(hour, (float)LT.yaw, 0, 0, 0, LT.style, LT.amt, LT.floor_, LT.sunmax, LT.warm, LT.sat, p);
    LT.draw(p, 16), LT.sent++;
    int every = LT.log ? 60 : 600;
    if (LT.frame++ % every == 0)
        LOG("[light] %s hour %.2f (%s): sun dir %.2f %.2f %.2f rgb %.2f %.2f %.2f amb top %.2f %.2f %.2f style %d amount %.2f floor %.2f sat %+.2f",
            LT.frame == 1 ? "ON" : "on", hour, src, p[0], p[1], p[2], p[4], p[5], p[6], p[8], p[9], p[10], LT.style, p[7], p[11], p[15]);
}
static void light_unload(void) {
    if (LT.draw) { float z[16] = {0}; LT.draw(z, 16); }   // (LoK: off = style 0 once)
    if (LT.on) LOG("[light] unload: %u blocks sent", LT.sent);
}
#endif   // SORA_LIGHT_HOST
