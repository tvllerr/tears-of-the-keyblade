// Sora in TotK (Tears of the Keyblade), s332 tnopause: TotK's pause requests for the co-op driver's "menus don't pause"
// (Legend of Kairi's sora_nopause.h, ported in tools/sora/driver/sora_totk_netnopause.h). Exe side: runtime/sora_pause_win.c.
// Report D:/SoraBotW/recon/s332/S332_HELPER_TNOPAUSE.md, plan S332_HELPER_TNOPAUSE_PLAN.md, review S332_REVIEW_332D.md.
//
// TotK 1.4.3 (main+X = 0x7000000000 + X), VERIFIED live s332 npprobe 1-3 + static:
//   the engine's PauseMgr  pm = [main+0x3add388] (its object starts at pm-0x20, vtable main+0x39501a0); u32 [pm] = n types,
//                          [pm+8] = the entries, 0x20 B each: +8 u32 type hash (sorted), +0xc..+0x18 the type's "what stops"
//                          mask, +0x1c u32 request count. [pm+0x30..+0x3b] = the OR of the masks of the types with a count
//                          (the stopped systems), recomputed every frame.
//   request main+0x9a8a7c(hash) = count + 1; release main+0x10a9184(hash) = count - 1, never below 0. Both change the count
//                          with ldxr / stxr, which this recompiler runs as a compare-exchange on the value (runtime/cpu.h
//                          EXCL): a host compare-exchange on the count is atomic against them.
//   TotK's pause menu (+), its map (-) and its d-pad quick menus = ONE type, 0xba597383 (count 0 -> 1 while one is up).
//   The menu's count 1 -> 0 = the world runs behind the open menu; 0 -> 1 = stopped again (np2, the menu stays up).
//
// (s334 tnopause3, plan sb/s334/tnopause3/PLAN.md, review S334_REVIEW_334E.md) TotK's own "events take the pad from Link"
// types, VERIFIED static (romfs Pack/Bootup PauseConfig) + live (probe fz1: behind the Pouch with the menu's count taken,
// Link moved 0.00 m for the stick / Y / R / L / ZR / ZL and the camera 0.0 deg with both +1; 7.88 m / 82 deg without):
//   EventDisableController 0xd468c7d1 = Custom_Controller_Player + 9 small systems; EventDisableController_Camera
//   0x5cf23aab = Custom_Controller_Camera + the same 8 (not DragonMgr). Both are subsets of the menu's type (nothing the
//   pause menu does not stop already); neither stops Custom_Controller_UI (the menu keeps its pad).
//   HOLD = one count of ours (+1, the game's request is the same atomic +1), UNHOLD = ours back (-1, never below 0).
// The op rules are the pure inlines below (sora_pause_plan / _ledger_after / _view): the exe and the host test share them.
#pragma once
#include <stdint.h>

#define SORA_PAUSE_MENU 0xba597383u
#define SORA_PAUSE_EDC 0xd468c7d1u    // EventDisableController (Link's controller)
#define SORA_PAUSE_EDCC 0x5cf23aabu   // EventDisableController_Camera (the camera's)
#define SORA_PAUSE_COUNT_MAX 8u       // a count above this = not the counter we know: -1

enum {
    SORA_PAUSE_READ = 0,   // fill *out only (touches the PauseMgr)
    SORA_PAUSE_TAKE = 1,   // the type's count 1 -> 0 (the world runs); the ledger's TAKEN on
    SORA_PAUSE_PUT = 2,    // 0 -> 1 (stopped again); TAKEN off, PUT_OUT on
    SORA_PAUSE_HEAL = 3,   // only while PUT_OUT: count n -> n - 1 (n 1..8): an orphaned put-back taken away; PUT_OUT off
    SORA_PAUSE_LEDGER = 4, // fill out->ledger only: no guest memory, no first-call line (a key-0 driver may call it each tick)
    SORA_PAUSE_SETTLE = 5, // TAKEN off (the menu went while the count was ours: its release found our 0); no guest memory
    // (s334 tnopause3) only for SORA_PAUSE_EDC / _EDCC (-1 for any other hash; TAKE / PUT / HEAL are -1 for these two).
    // An exe before s334 answers -1 to all three without touching anything (its "op > HEAL" check).
    SORA_PAUSE_HOLD = 6,   // our count: n -> n + 1 (n 0..7), the ledger's HELD bit on; with the bit already on: 1, no change
    SORA_PAUSE_UNHOLD = 7, // ours back: only with the HELD bit on, n -> n - 1 (n >= 1); n == 0 (cleared by the game) = bit
                           // off, 1; the bit off already = 1, no change
    SORA_PAUSE_HOLDS = 8,  // read only: out->count = EDC's raw count, out->others = EDCC's (the lab's watch line); hash ignored
};
#define SORA_PAUSE_TAKEN 1u    // ledger: a take-back of ours is out (the count the menu holds is 0 because of us)
#define SORA_PAUSE_PUT_OUT 2u  // ledger: a put-back of ours is out (until a read of the MENU's type sees 0 or a heal takes it)
#define SORA_PAUSE_HELD_CTRL 4u   // ledger: our EDC count is out
#define SORA_PAUSE_HELD_CAM 8u    // ledger: our EDCC count is out
#define SORA_PAUSE_HELD (SORA_PAUSE_HELD_CTRL | SORA_PAUSE_HELD_CAM)

typedef struct SoraTotkPause {
    int32_t count;       // the type's request count (-1 = not read)
    int32_t others;      // how many OTHER types have a count
    uint32_t ledger;     // SORA_PAUSE_TAKEN | SORA_PAUSE_PUT_OUT, kept in the exe: survives a driver hot reload
    uint32_t stopped;    // PauseMgr +0x30 != 0 (something stops the world now)
} SoraTotkPause;

// int sora_totk_pause(uint32_t hash, int op, SoraTotkPause *out)   (exported by totk.exe; the driver looks it up by name)
//   1 = done (READ / LEDGER / SETTLE: read; TAKE / PUT / HEAL: the compare-exchange went through), 0 = not done (the count was
//   not what the op needs; *out has the count read), -1 = no PauseMgr / no such type / not 1.4.3 / a check failed. One caller at a time (the count is a CAS, but the ledger is updated in steps after it: review333b N1).
//   (s334) out->count / ->others / ->stopped describe the ASKED hash: a HOLD / UNHOLD answer is about EDC / EDCC, never the
//   menu's type (the driver takes only the ledger from it, review334e 2).

// ---- the pure op rules (s334 review334e 6: the exe and tools/sora/driver/netnopause_test.c's fake exe run these)
typedef struct SoraPauseEnt {   // one PauseMgr entry as read: +8 hash, +0xc / +0x10 / +0x14 the "what stops" mask, +0x1c count
    uint32_t hash, mask[3], count;
} SoraPauseEnt;

static inline uint32_t sora_pause_held_bit(uint32_t hash) {
    return hash == SORA_PAUSE_EDC ? SORA_PAUSE_HELD_CTRL : hash == SORA_PAUSE_EDCC ? SORA_PAUSE_HELD_CAM : 0u;
}
// the op at count c: 1 = compare-exchange *want -> *to, 2 = done with no exchange (READ, a HOLD already ours, an UNHOLD with
// nothing of ours or a count the game already cleared), 0 = not now (the count is not what the op needs), -1 = refused
static inline int sora_pause_plan(uint32_t hash, int op, uint32_t c, uint32_t ledger, uint32_t *want, uint32_t *to) {
    uint32_t hb = sora_pause_held_bit(hash);
    *want = c, *to = c;
    if (c > SORA_PAUSE_COUNT_MAX) return -1;
    switch (op) {
    case SORA_PAUSE_READ: return 2;
    case SORA_PAUSE_TAKE: if (hb) return -1; if (c != 1) return 0; *want = 1, *to = 0; return 1;
    case SORA_PAUSE_PUT: if (hb) return -1; if (c != 0) return 0; *want = 0, *to = 1; return 1;
    case SORA_PAUSE_HEAL: if (hb) return -1; if (!(ledger & SORA_PAUSE_PUT_OUT) || c == 0) return 0; *to = c - 1; return 1;
    case SORA_PAUSE_HOLD: if (!hb) return -1; if (ledger & hb) return 2; if (c >= SORA_PAUSE_COUNT_MAX) return 0; *to = c + 1; return 1;
    case SORA_PAUSE_UNHOLD: if (!hb) return -1; if (!(ledger & hb) || c == 0) return 2; *to = c - 1; return 1;
    }
    return -1;
}
// the ledger after the op: r = 1 done / 0 not / -1, c = the count as it is now (after our exchange, or the one read)
static inline uint32_t sora_pause_ledger_after(uint32_t hash, int op, int r, uint32_t c, uint32_t ledger) {
    uint32_t hb = sora_pause_held_bit(hash);
    if (r == 1 && op == SORA_PAUSE_TAKE) ledger |= SORA_PAUSE_TAKEN;
    if (r == 1 && op == SORA_PAUSE_PUT) ledger = (ledger & ~SORA_PAUSE_TAKEN) | SORA_PAUSE_PUT_OUT;
    if (r == 1 && op == SORA_PAUSE_HEAL) ledger &= ~SORA_PAUSE_PUT_OUT;
    if (r == 1 && op == SORA_PAUSE_HOLD) ledger |= hb;
    if (r == 1 && op == SORA_PAUSE_UNHOLD) ledger &= ~hb;
    if (c == 0 && hash == SORA_PAUSE_MENU) ledger &= ~SORA_PAUSE_PUT_OUT;   // (a 0 read of the MENU's type only: review334e 1, HIGH)
    return ledger;
}
// a held type at count 1 with our bit on = ours alone: not "another pause type" (review334e 2)
static inline int sora_pause_ours_alone(const SoraPauseEnt *e, uint32_t ledger) {
    uint32_t hb = sora_pause_held_bit(e->hash);
    return hb && (ledger & hb) && e->count == 1;
}
// *others = the other types with a count, *stopped = something stops the world. No HELD bit on: exactly the s332 read
// (raw_stopped = PauseMgr +0x30 / +0x38 != 0). A HELD bit on: our types alone are left out, stopped = the OR of the masks of
// the types still counted (from the entries: +0x30 carries ours too and lags the counts by a frame).
static inline void sora_pause_view(const SoraPauseEnt *ents, uint32_t n, uint32_t hash, uint32_t ledger, uint32_t raw_stopped,
                                   int32_t *others, uint32_t *stopped) {
    int32_t k = 0;
    uint32_t m = 0;
    for (uint32_t i = 0; i < n; i++) {
        const SoraPauseEnt *e = &ents[i];
        if (!e->count || sora_pause_ours_alone(e, ledger)) continue;
        m |= e->mask[0] | e->mask[1] | e->mask[2];
        if (e->hash != hash) k++;
    }
    *others = k;
    *stopped = (ledger & SORA_PAUSE_HELD) ? m != 0 : raw_stopped != 0;
}

// ---- (s334 tnopause4, review334l F1 option b) the exe releases our holds after ANY driver's unload: the next copy may be an
// older DLL or the single-player driver, which know nothing of the HELD bits (Link would take no stick and no camera until
// the game restarts). op = sora_totk_pause (the host test: its fake). Nothing but one LEDGER call (no guest memory) unless a
// HELD bit is on; then UNHOLD on each held type, up to `tries` rounds (a count the game moves in that instant answers 0:
// again). Returns the HELD bits still on (0 = all back); *ops = the UNHOLD calls made.
typedef int (*SoraPauseOpFn)(uint32_t hash, int op, SoraTotkPause *out);
static inline uint32_t sora_pause_release_holds(SoraPauseOpFn op, int tries, int *ops) {
    SoraTotkPause o;
    *ops = 0;
    if (!op || op(SORA_PAUSE_MENU, SORA_PAUSE_LEDGER, &o) != 1) return 0;
    uint32_t held = o.ledger & SORA_PAUSE_HELD;
    for (int t = 0; held && t < tries; t++) {
        bool refused = false;   // (s334 tfollow334, review334m T2: a -1 on one type still tries the other type this round, then stops)
        if (held & SORA_PAUSE_HELD_CTRL) {
            ++*ops;
            if (op(SORA_PAUSE_EDC, SORA_PAUSE_UNHOLD, &o) < 0) refused = true;   // (-1: no PauseMgr / a check failed)
            else held = o.ledger & SORA_PAUSE_HELD;
        }
        if (held & SORA_PAUSE_HELD_CAM) {
            ++*ops;
            if (op(SORA_PAUSE_EDCC, SORA_PAUSE_UNHOLD, &o) < 0) refused = true;
            else held = o.ledger & SORA_PAUSE_HELD;
        }
        if (refused) return held;
    }
    return held;
}
// exe only (runtime/sora_pause_win.c; runtime/sora_host_win.c load() calls it right after the old driver's sora_mod_unload)
void sora_pause_unload_release(void);
