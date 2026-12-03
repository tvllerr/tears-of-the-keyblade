// Sora in TotK (s320 items): runtime/sora_pouch.h. Guest reads / writes through mem_guest_readable only (the
// runtime/sora_world_win.c rule: no VirtualQuery, no blind scan).
#include <stdint.h>
#include <string.h>

#include "host.h"
#include "layout.h"
#include "sora_pouch.h"

#define GDM_PTR 0x395dff0ull   // (runtime/sora_ability_win.c: main+0x1c94780 / main+0xb6bcfc pass [[main+X]] to main+0x4561c)

static int ok(uint64_t a, uint64_t n) { return a >= 0x10000 && a < (1ull << 47) && n && mem_guest_readable(a, n); }

SORA_POUCH_API uint64_t sora_totk_gdm(void) {
    if (rt_game_version != 143) return 0;
    uint64_t p = MOD_MAIN_BASE + GDM_PTR;
    if (!ok(p, 8)) return 0;
    uint64_t a = *(volatile const uint64_t *)(uintptr_t)p;
    if (!ok(a, 8)) return 0;
    uint64_t g = *(volatile const uint64_t *)(uintptr_t)a;
    return ok(g, 0x40) ? g : 0;
}

SORA_POUCH_API int sora_totk_mem_read(uint64_t a, void *out, uint32_t n) {
    if (rt_game_version != 143 || !out || !n || n > 4096 || !ok(a, n)) return 0;
    memcpy(out, (const void *)(uintptr_t)a, n);
    return 1;
}

SORA_POUCH_API int sora_totk_mem_write(uint64_t a, const void *in, uint32_t n) {
    if (rt_game_version != 143 || !in || !n || n > 256 || !ok(a, n)) return 0;
    if (a + n > MOD_MAIN_BASE && a < MOD_MAIN_BASE + MOD_MAIN_SIZE) return 0;   // (never main's code / constants)
    memcpy((void *)(uintptr_t)a, in, n);
    return 1;
}
