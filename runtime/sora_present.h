// Sora in TotK: the paused tick (s320 menu slice A2). TotK's pause menu, inventory and Purah Pad stop the player update,
// so Sora's driver (sora_mod_frame, runtime/sora_host_win.c sora_player_hook) does not run while they are open
// (S319_HELPER_ENEMY (e)). KH2's pause menu over TotK's pause needs a driver tick there: the present calls the driver's
// OPTIONAL export sora_mod_present while the world stands still. Windows only for now (the driver DLL is).
//
// DRIVER SIDE (sora_mod.dll exports it; optional):
//     __declspec(dllexport) void sora_mod_present(void);
// - Looked up with GetProcAddress next to sora_mod_frame when sora_mod.dll loads, and again on each hot reload (a
//   driver without it: never called, exactly as before s320).
// - Called from the present (runtime/gfx_present.c present_image, before the frame is recorded, next to
//   sora_tkhud_tick), once per presented game frame (frame generation's generated picture is skipped), and ONLY while
//   no player update began for more than SORA_PRESENT_IDLE_MS (sora_totk_since_update_ms; never before the first
//   update). So: TotK's pause / inventory / Purah Pad / map, and also loads, events that stop the player update, and a
//   long hitch. The driver checks sora_totk_world_flags / sora_totk_screens itself. MEASURED s320 (pauseprobe): one
//   player update runs before the title screen, so the tick also runs on the title screen, the load menu and the load
//   (13 s, screens Title_00 / SystemLoadList_00 / LoadingFade_00); in TotK's pause it starts ~100 ms after the update
//   stopped and runs at the present rate (uncapped run: ~230 calls/s), on one present thread.
// - NEVER at the same time as sora_mod_frame: both run under one busy flag. A player update that starts while
//   sora_mod_present runs waits for it (up to ~100 ms, then skips the driver for that update and logs it once), so a
//   present tick must be short (well under a millisecond: no waits, no file reads per call).
// - On the present thread, NOT a game thread: call only the any-thread bridge there: sora_totk_pad, sora_totk_block,
//   sora_totk_inject (runtime/sora_input.h), sora_totk_world_flags, sora_totk_screens, sora_totk_since_update_ms
//   (runtime/sora_world.h), sora_totk_cfg, sora_totk_log, sora_totk_world_s, and the HUD / quad exports. No actor,
//   enemy or life calls (the actors may change under a present-thread read): take snapshots in sora_mod_frame.
// - sora_totk_pad's "since the last call" window is shared with sora_mod_frame (they never overlap): call it once per
//   tick in either.
// - The pad block (sora_totk_block) lapses after SORA_BLOCK_HOLD_READS game reads: renew it from this tick while paused.
//
// Logs ([sora-host]): which driver has the export at load / reload, the first paused tick of each pause (world still for
// N ms) and, at the next player update, how many paused ticks ran.
#pragma once

#define SORA_PRESENT_EXPORT "sora_mod_present"
#define SORA_PRESENT_IDLE_MS 100   // no player update for longer than this = the world stands still

typedef void (*SoraModPresentFn)(void);

#ifdef _WIN32
// HOST SIDE: runtime/gfx_present.c calls this once per presented game frame (sora_host_win.c). Without a driver, or a
// driver without sora_mod_present, it returns at once.
void sora_host_present(void);
#endif
