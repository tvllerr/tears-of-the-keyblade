// Sora in TotK (s323 env, gap audit J4 + J5): TotK's world state for the driver's light and Auto Outfits, the Tears
// answer of Legend of Kairi's exe export sora_world_env (D:/SoraBotW/src/sw-a41 runtime/sora_draw.c: BotW's time of day,
// stage type (2 = Indoor), weather byte, climate). TotK 1.4.3 only; exported into totk.dll.a, the driver looks it up by
// name (GetProcAddress: an older exe lacks it, the driver then keeps today's look).
//
//   int sora_totk_world_env(float *out, int nout, char *banc, int nbanc)
//     out[0] time of day 0..360 (LoK's scale = TotK's second of the day / 240; -1 = not read)
//     out[1] stage: 1 = a field banc, 2 = indoor (a shrine "DungeonNNN" or a temple "LargeDungeon*": GUESS on what LoK's
//            BotW "Indoor" stage type covers, user s320 Q8 "shrines + temples"), 0 = no banc read
//     out[2] TotK's raw weather type (the world-time object's vt+0x188; 0..10, -1 = not read). GUESS: the same enum as
//            BotW's WeatherType (0 Bluesky, 1 Cloudy, 2 Rain, 3 HeavyRain, 4 Snow, 5 HeavySnow, 6 ThunderStorm,
//            7 ThunderRain, 8 BlueskyRain): TotK's own icon table below groups it exactly so
//     out[3] Link's temperature in C (NaN = not read / invalid)
//     out[4] TotK's weather icon 0 Rainy 1 Cloudy 2 Sunny 3 Thunder 4 Snowy (-1 = not read)
//     banc   the GameData String64 Sequence_CurrentBanc ("MainField", "Dungeon060", ...; "" = not read), may be NULL
//   -> bits of what was read: 1 time, 2 banc, 4 weather, 8 temperature. Every part is a checked memory read (any thread);
//      only a weather getter other than the one seen live is a guest call (game thread only, else no weather).
//
// Where each part comes from (TotK 1.4.3, base 0x7000000000; Ghidra project D:/SoraBotW/sb/s318/totk/ghidra, capstone
// adis.py; recon D:/SoraBotW/recon/s320/S320_HELPER_RECON2.md R5, report D:/SoraBotW/recon/s323/S323_HELPER_ENV.md):
//   time         [main+0x3a83968] (world manager) +0x98 = the time object, its float +0x28 = the second of the day
//                (tools/sora/driver/sora_totk_light.h, VERIFIED live s321).
//   weather      AI node HoldWmCheckCurrentIconWeather's calc main+0x1f29dcc: t = [wm + 0xd0], raw = t->vt[0x188](t),
//                icon = main+0xcdf5a0(raw) = the u32 table main+0x2d174b0 for raw 1..10, else 2 (Sunny). VERIFIED static;
//                the getter = main+0x21c55f0 (VERIFIED live s323), read below without a call (weather_read).
//   temperature  AI node QueryGetTemperature's calc main+0x2665d68: [[actor + 0x228] + 0x518] + 0x14c, float C, NaN =
//                invalid (the node then answers -273.15). VERIFIED static (RECON2 R5).
//   banc         GameData String64 getter main+0x5ff61c (gdm, char **out, hash): the static table of GameDataMgr
//                [[main+0x395dff0]]: count u32 +0x610, entries [+0x618] (0x108 B each, char* +0x68, capacity s32 +0x70),
//                key/index map [+0x620] of size u32 +0x62c (u32 hash, u32 index pairs, linear probe from hash % size).
//                Hash = murmur3 of "Sequence_CurrentBanc" = 0x1d6189da (its caller main+0x72ca88 compares the value with
//                "MainField"). VERIFIED static; the value while in a shrine / temple: GUESS (never seen live).
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include <windows.h>

#include "dispatch.h"
#include "host.h"
#include "layout.h"
#include "sora_host.h"

#define SORA_API __declspec(dllexport)
#define LOG(...) rt_logf(__VA_ARGS__)

#define WM_PTR 0x3a83968ull       // [main + X] = the world manager
#define WM_TIME 0x98u             // world manager + X = the time object (second of the day at +0x28)
#define WM_WEATHER 0xd0u          // world manager + X = the object HoldWmCheckCurrentIconWeather asks (vt+0x188)
#define WT_SEC 0x28u
#define WEATHER_VT_SLOT 0x188u
#define ICON_TABLE 0x2d174b0ull   // main+0xcdf5a0's table: icon of raw weather 1..10 (else 2 Sunny)
#define GDM_PTR 0x395dff0ull      // [[main + X]] = GameDataMgr
#define BANC_HASH 0x1d6189dau     // murmur3("Sequence_CurrentBanc")
enum { GS_COUNT = 0x610, GS_ENTRIES = 0x618, GS_MAP = 0x620, GS_MAP_N = 0x62c, GS_STRIDE = 0x108, GS_STR = 0x68, GS_CAP = 0x70 };
enum { ACT_COMPS = 0x228, COMP_TEMP = 0x518, TEMP_C = 0x14c };

static int ok(uint64_t a, uint64_t n) { return a >= 0x10000 && a < (1ull << 47) && mem_guest_readable(a, n); }
static uint64_t q(uint64_t a) { return ok(a, 8) ? *(volatile const uint64_t *)(uintptr_t)a : 0; }
static uint32_t d(uint64_t a) { return ok(a, 4) ? *(volatile const uint32_t *)(uintptr_t)a : 0; }
static int in_main(uint64_t v) { return v >= MOD_MAIN_BASE && v < MOD_MAIN_BASE + MOD_MAIN_SIZE; }
static int game_object(uint64_t p, uint64_t n) { return !(p & 7) && ok(p, n) && in_main(q(p)); }

// main+0xcdf5a0: raw 1..10 -> the table, else Sunny
static int icon_of(int raw) {
    if (raw < 1 || raw > 10) return 2;
    return (int)d(MOD_MAIN_BASE + ICON_TABLE + 4ull * (uint64_t)(raw - 1));
}

// TotK's raw weather (the guest call t->vt[0x188](t) on this thread's Cpu, registers saved and put back as
// sora_world_win.c sora_totk_set_life does); -1 = not now (no Cpu: not the game thread; no world manager; the target is
// not a lifted function)
// The getter seen live (s323 e1, tk_dl_rito): vt+0x188 = main+0x21c55f0, a plain read: of its three weather states
// [t+0x250] when the float t+0xf8 > 0.5, else [t+0x240] when t+0xf4 > 0.5, else [t+0x248], that state's vt+0x20 when it is
// the default main+0x232be4 = its u32 +0x44 (else a call). Done here as memory reads (any thread, no call); any other
// getter / state vtable = the guest call below (game thread only).
#define WEATHER_GETTER 0x21c55f0ull
#define WSTATE_DEFAULT 0x232be4ull
static int weather_read(uint64_t t, uint64_t fn) {
    if (fn != MOD_MAIN_BASE + WEATHER_GETTER || !ok(t + 0xf4, 8) || !ok(t + 0x240, 0x18)) return -2;
    float a = *(volatile const float *)(uintptr_t)(t + 0xf8), b = *(volatile const float *)(uintptr_t)(t + 0xf4);
    uint64_t st = q(t + (a > 0.5f ? 0x250u : b > 0.5f ? 0x240u : 0x248u));
    if (!game_object(st, 0x48) || q(q(st) + 0x20) != MOD_MAIN_BASE + WSTATE_DEFAULT) return -2;
    return (int)d(st + 0x44);
}
static uint8_t g_env_cpu_save[sizeof(Cpu)];
static unsigned g_env_reads, g_env_calls;
static int weather_raw(uint64_t wm) {
    uint64_t t = q(wm + WM_WEATHER);
    if (!game_object(t, 8)) return -1;
    uint64_t fn = q(q(t) + WEATHER_VT_SLOT);
    static uint64_t said_fn;
    if (fn != said_fn) said_fn = fn, LOG("[sora-env] weather object %#llx, vt+0x188 = main+%#llx%s\n", (unsigned long long)t,
                                         (unsigned long long)(fn - MOD_MAIN_BASE), fn == MOD_MAIN_BASE + WEATHER_GETTER ? " (read as memory)"
                                         : in_main(fn) && rt_dispatch_lookup(fn) ? " (a guest call)" : " (NOT callable)");
    int r0 = weather_read(t, fn);
    if (r0 >= 0) {
        if (!g_env_reads++) LOG("[sora-env] weather: raw %d read as memory (the getter main+0x21c55f0's path)\n", r0);
        return r0 <= 64 ? r0 : -1;
    }
    Cpu *c = kern_cpu();
    if (!c || !in_main(fn) || !rt_dispatch_lookup(fn)) return -1;
    if (!g_env_calls++) LOG("[sora-env] weather: through the guest call (getter main+%#llx)\n", (unsigned long long)(fn - MOD_MAIN_BASE));
    memcpy(g_env_cpu_save, c, sizeof(Cpu));
    uint64_t s = (c->sp - 0x400) & ~15ull;
    if (!ok(s - 0x100, 0x200)) return -1;
    c->sp = s - 0x100;
    uint64_t r = rt_call(c, fn, 1, t);
    memcpy(c, g_env_cpu_save, sizeof(Cpu));
    return (int)(uint32_t)r <= 64 ? (int)(uint32_t)r : -1;   // (a sane enum value only)
}

// GameData String64 by hash (static table only, as the getter's first half): the string into out, 1 = found
static int gdt_str(uint32_t hash, char *out, int n) {
    uint64_t g = q(q(MOD_MAIN_BASE + GDM_PTR));
    if (!g || !ok(g + GS_COUNT, 0x20)) return 0;
    uint64_t map = q(g + GS_MAP), ent = q(g + GS_ENTRIES);
    uint32_t size = d(g + GS_MAP_N), cnt = d(g + GS_COUNT);
    if (!map || !ent || !size || size > (1u << 24) || !cnt) return 0;
    uint32_t start = hash % size, i = start;
    for (int k = 0; k < 4096; k++) {   // (main+0x5ff61c: linear probe, a 0 key ends it, wraps at size)
        uint64_t s = map + 8ull * i;
        if (!ok(s, 8)) return 0;
        uint32_t key = *(volatile const uint32_t *)(uintptr_t)s;
        if (key == hash) {
            uint32_t idx = *(volatile const uint32_t *)(uintptr_t)(s + 4);
            if (idx >= cnt) idx = 0;
            uint64_t e = ent + (uint64_t)idx * GS_STRIDE;
            if (!ok(e + GS_STR, 0x10)) return 0;
            uint64_t str = q(e + GS_STR);
            int32_t cap = (int32_t)d(e + GS_CAP);
            if (!str || cap <= 0 || cap > 256) return 0;
            int j = 0;
            for (; j < n - 1 && j < cap && ok(str + (uint64_t)j, 1); j++) {
                char ch = *(volatile const char *)(uintptr_t)(str + (uint64_t)j);
                if (!ch) break;
                out[j] = ch >= 0x20 && ch <= 0x7e ? ch : '?';
            }
            out[j] = 0;
            return 1;
        }
        if (!key) return 0;
        i = i + 1 < size ? i + 1 : 0;
        if (i == start) return 0;
    }
    return 0;
}

SORA_API int sora_totk_world_env(float *out, int nout, char *banc, int nbanc) {
    float o[5] = {-1.0f, 0.0f, -1.0f, NAN, -1.0f};
    char b[64] = "";
    int got = 0;
    if (rt_game_version == 143) {
        uint64_t wm = q(MOD_MAIN_BASE + WM_PTR);
        uint64_t tm = wm ? q(wm + WM_TIME) : 0;
        if (tm && ok(tm + WT_SEC, 4)) {
            float sec = *(volatile const float *)(uintptr_t)(tm + WT_SEC);
            if (sec >= 0.0f && sec <= 86400.5f) o[0] = fmodf(sec, 86400.0f) / 240.0f, got |= 1;
        }
        if (gdt_str(BANC_HASH, b, (int)sizeof b) && b[0]) {
            bool indoor = !strncmp(b, "Dungeon", 7) || !strncmp(b, "LargeDungeon", 12);
            o[1] = indoor ? 2.0f : 1.0f, got |= 2;
        }
        int raw = wm ? weather_raw(wm) : -1;
        if (raw >= 0) o[2] = (float)raw, o[4] = (float)icon_of(raw), got |= 4;
        uint64_t actor = sora_world_player();
        uint64_t tc = game_object(actor, 0x2c0) ? q(q(actor + ACT_COMPS) + COMP_TEMP) : 0;
        if (tc && ok(tc + TEMP_C, 4)) {
            float tC = *(volatile const float *)(uintptr_t)(tc + TEMP_C);
            if (isfinite(tC) && tC > -273.0f && tC < 1000.0f) o[3] = tC, got |= 8;
        }
    }
    for (int i = 0; out && i < nout && i < 5; i++) out[i] = o[i];
    if (banc && nbanc > 0) {
        size_t l = strlen(b);
        if (l >= (size_t)nbanc) l = (size_t)nbanc - 1;
        memcpy(banc, b, l), banc[l] = 0;
    }
    return got;
}
