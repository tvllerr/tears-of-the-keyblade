// sora_totk_cost.h: (s328 costmeter) the MOD COST METER in Tears of the Keyblade: Legend of Kairi's sora_cost_core.h (the
// numbers, the "[cost]" line, the Debug page's "Mod Cost" row) fed from this driver's update + the exe's running totals
// (runtime/sora_draw.h sora_totk_cost_read, looked up by name: an exe without it = the driver's own buckets only, "present"
// not measured, said once). Included by sora_totk.c after qpc_ms.
//   draw  = the exe's skin publish + KH2 effects tick on the update's thread (its delta over this update) + the present's mod
//           passes since the last update (the exe's present thread: body, effects, HUD, save picture, KH2 menu)
//   net   = the co-op build's tnet_frame (0 in the single-player driver)
//   logic = the rest of sora_mod_frame (Sora's tick, mimic / retarget, HUD feed, menus, abilities ...)
//   frame = update to update (= the frame: TotK's player update runs once a present with the realtime step)
//   gpu   = the exe's GPU timestamps around the present's mod passes, only with TOTK_SORA_COSTGPU=1 (default 0)
// TOTK_SORA_COSTLOG=1 (env, else totk.ini; default 0): one "[cost] ..." line a second. The Debug page row always has the last
// window (the paused menu stops the update, so it is the last second of play before the menu opened).
#pragma once
#if !__has_include("sora_cost_core.h")   // (a Legend of Kairi tree from before s328 costmeter: no meter, the update as before)
static struct { void (*read)(uint64_t out[5]); } TCO;
static inline void tcost_begin(void) {}
static inline void tcost_net(double ms) { (void)ms; }
static inline void tcost_end(void) {}
#else
#include "sora_cost_core.h"   // (Legend of Kairi runtime/, on the -I list)

static struct {
    bool init;
    int log;
    void (*read)(uint64_t out[5]);   // the exe's sora_totk_cost_read (NULL: an older exe)
    uint64_t ex[5];                  // its totals at the last update
    double last;                     // the last update's start (ms), < 0 = none
    double t0, net;                  // this update's start (ms), the net step's ms
    uint64_t game0;                  // the exe's game-thread total at this update's start
    CostMeter m;
} TCO = {.last = -1, .m = {.t0 = -1}};

static void tcost_begin(void) {
    if (!TCO.init) {
        TCO.init = true;
        g_cost_shown = &TCO.m.snap;   // (the Debug page's Mod Cost row)
        const char *e = sora_totk_cfg("TOTK_SORA_COSTLOG");
        TCO.log = e && *e && atoi(e) != 0;
        TCO.read = (void (*)(uint64_t *))(void *)GetProcAddress(GetModuleHandleA(NULL), "sora_totk_cost_read");
        if (TCO.read) TCO.read(TCO.ex);
        LOG("[cost] mod cost meter: costlog %d (TOTK_SORA_COSTLOG), exe totals %s", TCO.log,
            TCO.read ? "found (draw = game thread + present)" : "NOT in this exe (draw = nothing; logic = the whole update)");
    }
    TCO.t0 = qpc_ms(), TCO.net = 0;
    TCO.game0 = TCO.ex[0];
    if (TCO.read) {
        uint64_t x[5];
        TCO.read(x);
        TCO.game0 = x[0];
    }
}
static inline void tcost_net(double ms) { TCO.net += ms; }   // (the co-op build only)
static void tcost_end(void) {
    double t1 = qpc_ms(), total = t1 - TCO.t0;
    double frame = TCO.last >= 0 ? TCO.t0 - TCO.last : 0;
    TCO.last = TCO.t0;
    double game = 0, present = -1, gpu = -1;
    if (TCO.read) {
        uint64_t x[5];
        TCO.read(x);
        game = (double)(x[0] - TCO.game0) / 1e6;
        // (a paused stretch (frame > 250 ms): the KH2 menu's presents ran without updates: not this update's cost)
        present = frame > 0 && frame < 250 ? (double)(x[1] - TCO.ex[1]) / 1e6 : 0;
        if (x[4] > TCO.ex[4]) gpu = (double)(x[3] - TCO.ex[3]) / 1e6 / (double)(x[4] - TCO.ex[4]);
        memcpy(TCO.ex, x, sizeof x);
    }
    double logic = total - game - TCO.net;
    if (!cost_frame(&TCO.m, TCO.t0 / 1000.0, frame, game, logic, TCO.net, present, gpu)) return;
    if (TCO.log) {
        char line[220];
        cost_line(&TCO.m.snap, line, sizeof line);
        LOG("%s", line);
    }
}
#endif
