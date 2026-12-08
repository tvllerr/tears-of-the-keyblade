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
// (s323 env, gap audit J4) the weather + indoor (LoK sora_light.h light_tick: rain / snow / indoor into light_compose, each
// eased over ~1 s) from the exe's sora_totk_world_env (runtime/sora_env_win.c, Tears' answer of LoK's sora_world_env):
// TotK's raw weather type (GUESS: BotW's WeatherType enum, so LoK's own light_weather maps it; TotK's icon table groups it
// exactly so; raw 9 / 10 have no BotW name: their icon Rainy / Snowy as LoK's rain 2 / snow 4) and the stage (2 = indoor:
// GameData Sequence_CurrentBanc a shrine "DungeonNNN" or a temple "LargeDungeon*", user s320 Q8 "shrines + temples").
// The read is shared with the Auto Outfits (lt_env, cold = TotK's Snowy icon: LoK's snow weather), every 0.25 s.
// LoK's BotW sun-pass words (lightsrc 1) and its sun shadow / cast shadow / blob have no TotK part here (Tears has its own
// drop shadow).
//
// Settings (sora_totk_cfg: env, else totk.ini without TOTK_):
//   TOTK_SORA_LIGHT_TOD=1            on (default 1 = ON, LoK g_light; 0 = OFF: the exe gets no block)
//   TOTK_SORA_LIGHT_TOD_STYLE=1..3   LoK lightstyle (1 KH2 soft; the exe uses the direction + hue for every style)
//   TOTK_SORA_LIGHT_TOD_AMT=<pct>    LoK lightamt (70): how much of LoK's hue
//   TOTK_SORA_LIGHT_TOD_FLOOR=<pct>  LoK lightfloor (65), sent as LoK does
//   TOTK_SORA_LIGHT_TOD_YAW=<deg>    LoK lightyaw (0): turns the sun's arc (east / north GUESS)
//   TOTK_SORA_LIGHT_TOD_SAT=<pct>    LoK lightsat (130, LoK's default since s288; 100 = unchanged)
//   TOTK_SORA_LIGHT_TOD_SUNMAX=<pct> LoK lsunmax (105), TOTK_SORA_LIGHT_TOD_WARM=<pct> LoK lwarm (0)
//   TOTK_SORA_LIGHT_TOD_LOG=1        a line every 2 s (else every 20 s)
//   TOTK_SORA_LIGHT_ENV=0|1          (s323 env) TotK's weather + indoor in the block (default LIGHT_ENV_DEFAULT; 0 = rain /
//                                    snow / indoor 0 = the s321 block exactly; the read for the Auto Outfits stays)
//   TOTK_SORA_LIGHT_ENV_LOG=1        an "[light] env" line every 2 s (else on a change + every 20 s)
//   TOTK_SORA_LIGHT_WEATHER=<raw>    TEST AID: this raw weather type (BotW enum: 2 rain, 4 snow ...) instead of TotK's
//   TOTK_SORA_LIGHT_INDOOR=0|1       TEST AID: indoor (1) / outdoor (0) instead of the banc's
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
#ifndef LIGHT_ENV_DEFAULT
#define LIGHT_ENV_DEFAULT 1   // (s323 env: TotK's weather + indoor in the light, LoK's; ON after its live PASS, runs e1-e3)
#endif
#define LT_ENV_EVERY 0.25     // world s between two sora_totk_world_env reads (its weather part is a guest call)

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
// (s323 env) TotK's weather -> LoK's rain / snow targets: raw 0..8 = BotW's WeatherType (GUESS: TotK's icon table groups
// them exactly as BotW names them) through LoK's own light_weather; raw 9 / 10 (no BotW name) by their TotK icon (0 Rainy
// -> LoK rain 2, 4 Snowy -> LoK snow 4, 3 Thunder -> 6, 1 Cloudy -> 1, else dry); raw < 0 = no read = dry (LoK: !ok = 0)
static void lt_weather(int raw, int icon, float *rain, float *snow) {
    static const int ICON_AS_BOTW[5] = {2, 1, 0, 6, 4};   // TotK icon -> the BotW type LoK maps
    int w = raw < 0 ? 0 : raw <= 8 ? raw : icon >= 0 && icon <= 4 ? ICON_AS_BOTW[icon] : 0;
    light_weather(w, rain, snow);
}
// (s323 env) LoK light_tick: in = (ok && stage == 2) ? 1 : 0
static float lt_indoor(int got, float stage) { return (got & 2) && (int)(stage + 0.5f) == 2 ? 1.0f : 0.0f; }
// (LoK light_ease, the ~1 s blend; k = the step of this update)
static float lt_ease(float cur, float tgt, float k) { return tgt > cur ? cur + fminf(k, tgt - cur) : cur - fminf(k, cur - tgt); }
// (s323 env, J5: LoK ofx_auto_pick's cold = BotW snow weather 4 / 5) TotK's Snowy icon (raw 4, 5, 10); TOTK_SORA_OUTFIT_COLD_C
// (no LoK key: LoK's climate id path has no TotK climate) = also below that temperature, cold_c NaN = off
static bool lt_cold(int icon, float temp_c, float cold_c) { return icon == 4 || (isfinite(cold_c) && isfinite(temp_c) && temp_c < cold_c); }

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

// ---- (s323 env) TotK's world env: the exe's sora_totk_world_env (runtime/sora_env_win.c), read at most every LT_ENV_EVERY
// world s (its weather part is a guest call), shared by the light and the Auto Outfits (sora_totk_outfit.h g_of_cold_now)
typedef int (*LtEnvFn)(float *, int, char *, int);
static double g_lt_t_env = -1;   // the world clock of the last light_tick (the outfit's read uses it)
static struct {
    LtEnvFn fn;
    int on, log, test_w, test_in;   // TOTK_SORA_LIGHT_ENV, _ENV_LOG, TEST AIDs (-1 = none)
    double at, last_t;              // world s of the last read / of the last light update
    int got, n;                     // what the last read had (bits 1 time, 2 banc, 4 weather, 8 temperature), reads
    float e[5];                     // time 0..360, stage, raw weather, temperature C, icon
    char banc[64];
    float rain, snow, indoor;       // LoK's eased values
    bool eased, said;
    double log_at;
    int log_raw, log_stage;
    char log_banc[64];
} LE = {.test_w = -1, .test_in = -1, .at = -1e9, .last_t = -1, .log_raw = -2, .log_stage = -2};
static void lt_env_read(double t) {
    if (!LE.fn || t < 0 || (t - LE.at < LT_ENV_EVERY && t >= LE.at)) return;   // (t < 0: no world clock yet, a load: no read)
    LE.at = t, LE.n++;
    LE.got = LE.fn(LE.e, 5, LE.banc, (int)sizeof LE.banc);
    // (s323 e1 / e2, tk_dl_rito: the first update after a load read raw 2 (rain) with no temperature yet, the next one 0.25 s
    // later raw 0 = TotK's own sky) the weather counts only once Link's temperature reads (his actor is in the world)
    if (!(LE.got & 8)) LE.got &= ~4;
    if (LE.test_w >= 0) LE.e[2] = (float)LE.test_w, LE.e[4] = -1, LE.got |= 4;
    if (LE.test_in >= 0) LE.e[1] = LE.test_in ? 2.0f : 1.0f, LE.got |= 2;
    int raw = LE.got & 4 ? (int)(LE.e[2] + 0.5f) : -1, stage = LE.got & 2 ? (int)(LE.e[1] + 0.5f) : 0;
    bool change = raw != LE.log_raw || stage != LE.log_stage || strcmp(LE.banc, LE.log_banc);
    if (change || t - LE.log_at >= (LE.log ? 2.0 : 20.0)) {
        LE.log_at = t, LE.log_raw = raw, LE.log_stage = stage;
        snprintf(LE.log_banc, sizeof LE.log_banc, "%s", LE.banc);
        LOG("[light] env: got %#x, banc \"%s\" stage %d (%s), weather raw %d icon %d%s, temperature %.1f C, time %.1f (hour %.2f) at world %.2f s",
            LE.got, LE.banc, stage, stage == 2 ? "indoor" : stage == 1 ? "field" : "none", raw, LE.got & 4 ? (int)LE.e[4] : -1,
            LE.test_w >= 0 ? " (TEST AID)" : "", LE.e[3], LE.e[0], LE.e[0] / 15.0f, t);
    }
}
// (Auto Outfits) cold now: -1 = no weather read yet, else 0 / 1 (TotK's Snowy icon, or below TOTK_SORA_OUTFIT_COLD_C)
static int lt_cold_now(void) {
    lt_env_read(g_lt_t_env);
    if (!(LE.got & 4)) return -1;
    int icon = LE.test_w >= 0 ? (LE.test_w == 4 || LE.test_w == 5 || LE.test_w == 10 ? 4 : 2) : (int)LE.e[4];
    return lt_cold(icon, LE.got & 8 ? LE.e[3] : NAN, g_of_cold_c) ? 1 : 0;
}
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
    // (s323 env) TotK's weather + indoor (the read also serves the Auto Outfits' cold, light on or off)
    LE.fn = (LtEnvFn)(void *)GetProcAddress(exe, "sora_totk_world_env");
    LE.on = lt_int("TOTK_SORA_LIGHT_ENV", LIGHT_ENV_DEFAULT) != 0, LE.log = lt_int("TOTK_SORA_LIGHT_ENV_LOG", 0) != 0;
    if ((e = sora_totk_cfg("TOTK_SORA_LIGHT_WEATHER")) && *e) LE.test_w = atoi(e) < 0 ? -1 : atoi(e);
    if ((e = sora_totk_cfg("TOTK_SORA_LIGHT_INDOOR")) && *e) LE.test_in = atoi(e) != 0;
    g_of_cold_now = lt_cold_now;
    LOG("[light] env: sora_totk_world_env %s; weather + indoor in the light %s (TOTK_SORA_LIGHT_ENV)%s%s",
        LE.fn ? "found" : "NOT in this exe (no weather / indoor: the s321 block, no cold for the Auto Outfits)",
        LE.on ? "ON" : "off", LE.test_w >= 0 ? ", TEST AID TOTK_SORA_LIGHT_WEATHER" : "", LE.test_in >= 0 ? ", TEST AID TOTK_SORA_LIGHT_INDOOR" : "");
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
    g_lt_t = t, g_lt_t_env = t;
    if (!LT.on || !LT.draw) return;
    const char *src;
    float hour = lt_hour_src(t, &src);
    // (s323 env) LoK light_tick: rain / snow / indoor targets from the world env, eased ~1 s (LoK 1/60 per 60 fps frame;
    // here by the world clock); the first update with them: no blend from stale values. Off: 0, 0, 0 (the s321 block).
    float rt = 0, st = 0, in = 0;
    if (LE.on) {
        lt_env_read(t);
        lt_weather(LE.got & 4 ? (int)(LE.e[2] + 0.5f) : -1, LE.got & 4 ? (int)LE.e[4] : -1, &rt, &st);
        in = lt_indoor(LE.got, LE.e[1]);
        float k = LE.last_t >= 0 && t > LE.last_t ? (float)(t - LE.last_t) : 0.0f;
        if (!LE.eased) LE.rain = rt, LE.snow = st, LE.indoor = in, LE.eased = true;
        else LE.rain = lt_ease(LE.rain, rt, k), LE.snow = lt_ease(LE.snow, st, k), LE.indoor = lt_ease(LE.indoor, in, k);
    }
    LE.last_t = t;
    float p[16];
    lt_block(hour, (float)LT.yaw, LE.on ? LE.rain : 0, LE.on ? LE.snow : 0, LE.on ? LE.indoor : 0, LT.style, LT.amt, LT.floor_, LT.sunmax,
             LT.warm, LT.sat, p);
    LT.draw(p, 16), LT.sent++;
    int every = LT.log ? 60 : 600;
    if (LT.frame++ % every == 0)
        LOG("[light] %s hour %.2f (%s): sun dir %.2f %.2f %.2f rgb %.2f %.2f %.2f amb top %.2f %.2f %.2f style %d amount %.2f floor %.2f sat %+.2f"
            " rain %.2f snow %.2f indoor %.2f%s",
            LT.frame == 1 ? "ON" : "on", hour, src, p[0], p[1], p[2], p[4], p[5], p[6], p[8], p[9], p[10], LT.style, p[7], p[11], p[15],
            LE.rain, LE.snow, LE.indoor, LE.on ? "" : " (env off)");
}
static void light_unload(void) {
    if (LT.draw) { float z[16] = {0}; LT.draw(z, 16); }   // (LoK: off = style 0 once)
    if (LT.on) LOG("[light] unload: %u blocks sent", LT.sent);
}
#endif   // SORA_LIGHT_HOST
