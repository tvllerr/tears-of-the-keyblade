// Sora in TotK (Tears of the Keyblade), s328 twarp (co-op plan row J3, report D:/SoraBotW/recon/s328/S328_HELPER_TWARP.md):
// "warp to a friend with the game's OWN fast travel" = Legend of Kairi's sora_warp.h (sw-a41 runtime, s269 warpcore: BotW's
// Travel Medallion slot + the map's own warp call) for TotK. Exported into totk.dll.a; the co-op driver looks it up by name
// (tools/sora/driver/sora_totk_netwarp.h: an older exe has no export and the warp says "NEEDS EXE RELINK").
//
// TotK 1.4.3 (main = MOD_MAIN_BASE), read with Ghidra headless on a copy of the s318 project (D:/SoraBotW/sb/s328/twarp/ghidra,
// out/w1..w4.c) + capstone (sb/s318/totk/ghidra/adis.py). VERIFIED static unless marked:
//   WarpMgr (class name string main+0x2cecdcd, registered with its factory main+0xd15e08 in the scene-component table
//     main+0xc1d9b0, 600 bytes, ctor main+0xd15e54 writes the vtable main+0x36d8f38). Found by the map the same way:
//     main+0x89f9b0([[main+0x395dc70]], 0x20) = [[gm+0x1e8]+0x58][0x20] (count [gm+0x1e8]+0x50; gm = [main+0x3add238], the
//     scene holder TOTK_HOOKS_MAP row 37 reads), then its vt[0] cast with the type main+0xc1e574 (map main+0x215b664..0x215b69c).
//     Here: the same memory reads + the vtable compare (no call).
//   main+0x1fd1470 (WarpMgr, const float pos[3], const float rot[3]) = TotK's fast travel to a SPOT: clears the start-pos
//     name (WarpMgr+0x40), then main+0x1fd147c stores pos at +0x24 / rot at +0x30, picks the warp event's name (+0x168 or
//     +0x208 by GameData Bool 0x77ef83cc; main+0xc8432c places the companion sages), builds the event's parameters
//     StartPos / StartRot / StartPosName / NextBanc = "MainField" (main+0x1fd19d0 writes the literal) and asks the EventMgr
//     main+0xcac4cc([[main+0x395dff8]], params). The map's Travel calls exactly this (main+0x215bebc: x1 = icon+0xb4 pos,
//     x2 = icon+0xc0 rot), so does a named warp point (main+0x1fd1700, the placement's "Trans" / "Rot"). The event =
//     WarpInfoTable DefaultWarpInEvent = DmF_SY_WarpIn (romfs Event/EventFlow: WarpOut dissolve, EventReserveBancChange
//     NextBanc / NextPosition / NextStartRot, arrival).
//   The EventMgr's own accept: main+0xcac4cc returns 0 at once while [ev+0xa8] bit 11 is set, and on a taken request sets
//     bit 14 (0x4000) of [ev+0xa8]. main+0x1fd147c drops that return, so the export reads the bit before / after.
//   rot: the placement's "Rot" (3 floats). Radians, Y = yaw: GUESS (TotK's banc rotations are radians; only the arrival's
//     facing depends on it).
// The map also sets GameData MapData.IsWarpRequested = 1 (struct MapData 0xa642eddc, member 0xc1cb149) and
// Map_IsNeedRefreshGuide (0xa5e4bac6) after the call (main+0x215be50..): its own close path. Not done here (no map open).
//
// Safety: game thread only (kern_cpu() = that thread's Cpu, else -1 "not now"); the WarpMgr must be the game object with
// its vtable; the Cpu is saved and put back around the call with sp lowered 0x400 below the live one (sora_equip_win.c's
// way); pos / rot go in that gap (guest memory = host memory). main+0x1fd147c keeps a ~0x1b70-byte frame below that: the
// export checks that 0x4000 bytes under the new sp are guest stack first, else -1 + one log line (s330 review T1).
// Start-time switch: none. The driver's key (TOTK_SORA_NET_WARP, default 0) decides whether this is ever called.
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <windows.h>

#include "host.h"
#include "layout.h"
#include "sora_host.h"
#include "sora_world.h"

#define SORA_API __declspec(dllexport)

#define WP_SCENE_HOLDER 0x3add238ull   // [main + X] = gm (the map's [[main+0x395dc70]])
#define WP_GM_SCENE 0x1e8              // [gm + 0x1e8] = the scene: +0x50 count (u32), +0x58 component array
#define WP_COMP_WARPMGR 0x20           // the map's main+0x89f9b0(gm, 0x20)
#define WP_VTABLE 0x36d8f38ull         // WarpMgr's vtable (ctor main+0xd15e54)
#define WP_WARP_TO 0x1fd1470ull        // (WarpMgr, pos, rot)
#define WP_EVENT_MGR 0x395dff8ull      // [[main + X]] = the EventMgr
#define WP_EV_FLAGS 0xa8               // u32: bit 11 = refuses requests now, bit 14 = a request was taken

static int ok(uint64_t a, uint64_t n) { return a >= 0x10000 && a < (1ull << 47) && mem_guest_readable(a, n); }
static uint64_t q(uint64_t a) { return ok(a, 8) ? *(volatile const uint64_t *)(uintptr_t)a : 0; }
static uint32_t d32(uint64_t a) { return ok(a, 4) ? *(volatile const uint32_t *)(uintptr_t)a : 0; }

static uint64_t warp_mgr(void) {
    uint64_t gm = q(MOD_MAIN_BASE + WP_SCENE_HOLDER), sc = gm ? q(gm + WP_GM_SCENE) : 0;
    if (!sc || d32(sc + 0x50) <= WP_COMP_WARPMGR) return 0;
    uint64_t arr = q(sc + 0x58), wm = arr ? q(arr + 8 * WP_COMP_WARPMGR) : 0;
    return wm && !(wm & 7) && ok(wm, 0x258) && q(wm) == MOD_MAIN_BASE + WP_VTABLE ? wm : 0;
}
static uint64_t event_mgr(void) {
    uint64_t ev = q(q(MOD_MAIN_BASE + WP_EVENT_MGR));
    return ev && ok(ev + WP_EV_FLAGS, 4) ? ev : 0;
}

// 1 = present (the WarpMgr + EventMgr found now, the EventMgr not refusing), 0 = not now, -3 = another game version.
// Any thread (reads only).
SORA_API int sora_totk_warp_ready(void) {
    if (rt_game_version != 143) return -3;
    uint64_t ev = event_mgr();
    return warp_mgr() && ev && !((d32(ev + WP_EV_FLAGS) >> 11) & 1);
}

static uint8_t g_wp_save[sizeof(Cpu)];   // game thread only
static unsigned g_wp_n, g_wp_nostack;   // (g_wp_nostack: refusals for want of stack in a row, s330 review T1)

// TotK's fast travel to pos (MainField, metres) facing yaw (radians, GUESS sense). 1 = asked and the EventMgr took it,
// 2 = asked (the "taken" bit was already set before: not known), 0 = asked and the EventMgr refused, -1 = not the game
// thread / no stack, -2 = no WarpMgr / EventMgr now or it refuses requests (nothing called), -3 = another version / bad numbers.
SORA_API int sora_totk_warp_to(const float pos[3], float yaw) {
    if (rt_game_version != 143 || !pos || !isfinite(pos[0]) || !isfinite(pos[1]) || !isfinite(pos[2]) || !isfinite(yaw)) return -3;
    Cpu *c = kern_cpu();
    if (!c) return -1;
    uint64_t wm = warp_mgr(), ev = event_mgr();
    if (!wm || !ev) return -2;
    uint32_t f0 = d32(ev + WP_EV_FLAGS);
    if ((f0 >> 11) & 1) return -2;
    uint64_t s = (c->sp - 0x400) & ~15ull;
    // (s330 review T1) the callee's real frame: main+0x1fd147c keeps 0x1b70 bytes (w1.c auStack_1b60[6480]) and its EventMgr
    // request comes on top, so 0x4000 bytes under the new sp must be guest stack (else an access violation / silent damage).
    // -1 = the driver asks again next update (TWP_RETRY_UPDATES): one log line per run of refusals.
    if (!ok(s - 0x4000, 0x4000) || !ok(s + 0x200, 0x20)) {
        if (!g_wp_nostack++)
            rt_logf("[sora-warp] refused: less than 0x4000 bytes of guest stack under sp %llx (main+0x1fd147c needs ~0x1b70 + its callees)\n",
                    (unsigned long long)c->sp);
        return -1;
    }
    g_wp_nostack = 0;
    memcpy(g_wp_save, c, sizeof(Cpu));
    float *gp = (float *)(uintptr_t)(s + 0x200), *gr = (float *)(uintptr_t)(s + 0x210);   // (in the 0x400 gap above the new sp)
    gp[0] = pos[0], gp[1] = pos[1], gp[2] = pos[2], gp[3] = 0;
    gr[0] = 0, gr[1] = yaw, gr[2] = 0, gr[3] = 0;
    c->sp = s;
    rt_call(c, MOD_MAIN_BASE + WP_WARP_TO, 3, wm, s + 0x200, s + 0x210);
    memcpy(c, g_wp_save, sizeof(Cpu));
    uint32_t f1 = d32(ev + WP_EV_FLAGS);
    int r = (f0 >> 14) & 1 ? 2 : (f1 >> 14) & 1 ? 1 : 0;
    g_wp_n++;
    rt_logf("[sora-warp] #%u: TotK's fast travel (main+0x1fd1470) to %.2f %.2f %.2f yaw %.2f: %s (EventMgr flags %08x -> %08x, WarpMgr %llx)\n",
            g_wp_n, pos[0], pos[1], pos[2], yaw, r == 1 ? "the EventMgr took it" : r == 2 ? "asked (taken bit was already set)" : "the EventMgr REFUSED it",
            f0, f1, (unsigned long long)wm);
    return r;
}
