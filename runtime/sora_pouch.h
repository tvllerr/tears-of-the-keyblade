// Sora in TotK (s320 items): checked guest-memory access + the GameDataMgr pointer for the driver's Items page (cooked
// dishes as KH2 potions, tools/sora/driver/sora_totk_items.h). The driver does the GameData table walk itself (so a
// layout fix is a driver hot reload, not an exe relink); these calls only add what a DLL cannot do on its own:
// mem_guest_readable (runtime/host.h) and main's base. TotK 1.4.3 only (every call returns 0 on other game versions).
// Game-thread calls (the driver calls them from the player update, runtime/sora_host_win.c sora_player_hook).
#pragma once
#include <stdint.h>

#ifndef SORA_POUCH_API
#define SORA_POUCH_API __declspec(dllexport)   // in totk.dll.a for the driver DLL
#endif

// [[main+0x395dff0]] = GameDataMgr (runtime/sora_ability_win.c GDM_PTR, VERIFIED s320 abilcmd), 0 = not readable
SORA_POUCH_API uint64_t sora_totk_gdm(void);
// copy n (1..4096) guest bytes at a into out: 1 = done (every byte readable: mem_guest_readable), 0 = nothing copied
SORA_POUCH_API int sora_totk_mem_read(uint64_t a, void *out, uint32_t n);
// write n (1..256) bytes into guest memory at a: 1 = done. Refused (0): not readable, or inside main's image (code /
// constant data). Meant for GameData values only (the driver's dish removal); no other check.
SORA_POUCH_API int sora_totk_mem_write(uint64_t a, const void *in, uint32_t n);
