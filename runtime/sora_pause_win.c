// Sora in TotK (Tears of the Keyblade), s332 tnopause: the exe half of the co-op "menus don't pause" (facts + ops in
// runtime/sora_pause.h). One export, no hook, no patch: nothing here runs until a driver calls it. The driver
// (tools/sora/driver/sora_totk_netnopause.h) decides when; this file only reads / compare-exchanges one count and keeps the
// LEDGER (what of ours is out: a take-back, a put-back) in statics, so a hot-reloaded driver copy still knows it (review332d
// F1.3) and can heal an orphaned put-back with its key 0.
// Checks before any read (review332d S9): 1.4.3, pm 8-aligned + readable, its object's vtable = main+0x39501a0, n 1..64,
// the entries 8-aligned + readable, the hash re-read at the entry right before the compare-exchange, a count above 8 = -1.
// (s334 tnopause3) + HOLD / UNHOLD / HOLDS for TotK's EventDisableController (+ _Camera): the freeze of Link's input behind
// the menu. The op rules live in sora_pause.h (sora_pause_plan / _ledger_after / _view), shared with the host test.
#include <stdatomic.h>
#include <stdint.h>
#include <string.h>

#include "host.h"
#include "layout.h"
#include "sora_pause.h"

#define SORA_API __declspec(dllexport)
#define PM_PTR 0x3add388ull       // [main + X] = the PauseMgr
#define PM_VTABLE 0x39501a0ull    // its object's vtable (at pm - 0x20), VERIFIED live s332 np2
#define PM_MAX_TYPES 64u          // (22 live)

static _Atomic uint32_t g_ledger;   // SORA_PAUSE_TAKEN | SORA_PAUSE_PUT_OUT | SORA_PAUSE_HELD_CTRL | SORA_PAUSE_HELD_CAM
static _Atomic int g_first;         // the first call that touched the PauseMgr was logged

static int rd(uint64_t a, uint64_t n) { return a && mem_guest_readable(a, n); }

// the entries as read now into ents (n of them), *raw_stopped = PauseMgr +0x30 / +0x38 != 0; returns their array's guest
// address (0 = no PauseMgr / a check failed)
static uint64_t pm_read(SoraPauseEnt *ents, uint32_t *n_out, uint32_t *raw_stopped) {
    *n_out = 0, *raw_stopped = 0;
    if (rt_game_version != 143 || !rd(MOD_MAIN_BASE + PM_PTR, 8)) return 0;
    uint64_t pm = *(volatile uint64_t *)(uintptr_t)(MOD_MAIN_BASE + PM_PTR);
    if ((pm & 7) || !rd(pm - 0x20, 0x60)) return 0;
    if (*(volatile uint64_t *)(uintptr_t)(pm - 0x20) != MOD_MAIN_BASE + PM_VTABLE) return 0;
    uint32_t n = *(volatile uint32_t *)(uintptr_t)pm;
    uint64_t arr = *(volatile uint64_t *)(uintptr_t)(pm + 8);
    if (!n || n > PM_MAX_TYPES || (arr & 7) || !rd(arr, (uint64_t)n * 0x20)) return 0;
    *raw_stopped = *(volatile uint64_t *)(uintptr_t)(pm + 0x30) != 0 || *(volatile uint32_t *)(uintptr_t)(pm + 0x38) != 0;
    for (uint32_t i = 0; i < n; i++) {
        uint64_t e = arr + (uint64_t)i * 0x20;
        ents[i].hash = *(volatile uint32_t *)(uintptr_t)(e + 8);
        for (int k = 0; k < 3; k++) ents[i].mask[k] = *(volatile uint32_t *)(uintptr_t)(e + 0xc + 4 * k);
        ents[i].count = *(volatile uint32_t *)(uintptr_t)(e + 0x1c);
    }
    *n_out = n;
    return arr;
}
static int pm_find(const SoraPauseEnt *ents, uint32_t n, uint32_t hash) {
    for (uint32_t i = 0; i < n; i++)
        if (ents[i].hash == hash) return (int)i;
    return -1;
}

SORA_API int sora_totk_pause(uint32_t hash, int op, SoraTotkPause *out) {
    SoraTotkPause o = {.count = -1};
    if (op == SORA_PAUSE_LEDGER || op == SORA_PAUSE_SETTLE) {
        if (op == SORA_PAUSE_SETTLE) atomic_fetch_and(&g_ledger, ~SORA_PAUSE_TAKEN);
        o.ledger = atomic_load(&g_ledger);
        if (out) *out = o;
        return 1;
    }
    if (op < SORA_PAUSE_READ || op > SORA_PAUSE_HOLDS) return -1;
    if (!atomic_exchange(&g_first, 1)) rt_logf("[sora-pause] first call (op %d, type %08x): the co-op nopause touches TotK's PauseMgr\n", op, hash);
    SoraPauseEnt ents[PM_MAX_TYPES];
    uint32_t n = 0, raw = 0;
    uint64_t arr = pm_read(ents, &n, &raw);
    int r = -1;
    if (arr && op == SORA_PAUSE_HOLDS) {   // (s334: the lab's watch line, raw counts; nothing changes)
        int a = pm_find(ents, n, SORA_PAUSE_EDC), b = pm_find(ents, n, SORA_PAUSE_EDCC);
        o.count = a >= 0 ? (int32_t)ents[a].count : -1, o.others = b >= 0 ? (int32_t)ents[b].count : -1;
        o.ledger = atomic_load(&g_ledger);
        if (out) *out = o;
        return a >= 0 && b >= 0 ? 1 : -1;
    }
    int i = arr ? pm_find(ents, n, hash) : -1;
    uint32_t led = atomic_load(&g_ledger);
    if (i >= 0) {
        uint64_t e = arr + (uint64_t)i * 0x20;
        _Atomic uint32_t *cnt = (_Atomic uint32_t *)(uintptr_t)(e + 0x1c);
        uint32_t c = atomic_load(cnt), want, to;
        if (c <= SORA_PAUSE_COUNT_MAX && *(volatile uint32_t *)(uintptr_t)(e + 8) == hash) {
            int p = sora_pause_plan(hash, op, c, led, &want, &to);
            if (p == 1) {
                uint32_t exp = want;
                if (*(volatile uint32_t *)(uintptr_t)(e + 8) != hash) r = -1;   // (re-read right before the CAS)
                else if (atomic_compare_exchange_strong(cnt, &exp, to)) c = to, r = 1;
                else r = 0, c = exp;
            } else r = p == 2 ? 1 : p;
            led = sora_pause_ledger_after(hash, op, r, c, led);
            atomic_store(&g_ledger, led);
            ents[i].count = c;
            o.count = (int32_t)c;
        }
    }
    if (arr) sora_pause_view(ents, n, hash, led, raw, &o.others, &o.stopped);
    o.ledger = atomic_load(&g_ledger);
    if (out) *out = o;
    return r;
}

// (s334 tnopause4, review334l F1 option b) after a driver's unload: what it left held goes back, whatever DLL comes next.
// Nothing (one ledger read, no guest memory, no line) unless a HELD bit is on.
void sora_pause_unload_release(void) {
    int ops = 0;
    uint32_t left = sora_pause_release_holds(sora_totk_pause, 8, &ops);
    if (ops) rt_logf("[sora-pause] the driver's unload left Link's controller held: %s by the exe (%d UNHOLD call(s), ledger bits left %u)\n",
                     left ? "NOT released" : "released", ops, left);
}
