// Sora in TotK (Tears of the Keyblade), s332 tnopause, co-op plan stage 4 "menus don't pause": Legend of Kairi's
// sora_nopause.h (sw-a41 runtime, LoK default ON since s291; LoK labs s290a / s291a PASS) for Tears. CO-OP driver only
// (SORA_TOTK_NET). Plan D:/SoraBotW/recon/s332/S332_HELPER_TNOPAUSE_PLAN.md, review S332_REVIEW_332D.md (F1-F4 done here),
// report S332_HELPER_TNOPAUSE.md. The pure parts: sora_totk_netnopause_core.h + LoK's sora_nopause.h core (NP_HOST);
// host test netnopause_test.c drives THIS file through fakes (TNOP_HOST).
//
// What LoK does, and the Tears form of each part:
//   LoK: while a friend is in the room and BotW's pause menu / map / quick menus are up, the world runs behind the menu (the
//     menu's own resume, called again each frame); the net ticks with Link's body (SNAPs without NF_LOADING: the friend sees
//     him, the enemies near him stay his and keep moving); Sora / the party / the avatars stay hidden as in any menu.
//   Tears: TotK stops the world for those menus with ONE PauseMgr request (type 0xba597383, runtime/sora_pause.h). The exe's
//     sora_totk_pause takes the menu's count 1 -> 0 (the world runs: "take-back") and 0 -> 1 (stopped again: "put-back"),
//     with the game's own atomic counter (a compare-exchange), and keeps a LEDGER of what of ours is out.
//   While it runs, the player update runs too: sora_mod_frame then does the PAUSED tick (camp / save point / invsora / fire /
//     Game Over / READY, what sora_mod_present does while TotK is paused) INSTEAD of the frame body (tnp_active()), and
//     tnet_frame is not driven (review332d F3: no Sora, friends, plates, prompts, dots over the menu), so LoK's net_frame
//     takes its np path: net_tick with Link's body.
//   Off again (key 0, the friend gone / net off, Game Over / DOWNED, midnight, the pouch rule, a refused call, an unload)
//     with a menu value up: the count is put back (LoK np_stop_world), the menu's own release ends it as ever. A stop owed
//     while another pause type counts waits (LoK np_owed 0; review332d F1a: no put-back in the close's window).
//   (review332d F1b, no LoK twin) The HEAL: a put-back of ours whose menu already went (the close released before it) would
//     leave the world stopped with no menu. Every update AND paused tick (not behind the net, the room or the key; the exe's
//     ledger survives a hot reload), a put-back still out with the count >= 1, no allow-listed screen and world flag 4 clear
//     for TNOP_HEAL_MS takes one count away again; retried until a read sees 0. Always logged (a repaired fault).
//   Start rules (review332d F2): only with an allow-listed screen up (PauseMenuBG_ = pause menu / map, ShortCut = quick
//     menus); a count with no such screen = another UI pause (never starts).
// Not ported (as the plan says): np_blows (LoK's PR strikes behind the menu; GUESS whether TotK's own damage reaches Link
//   behind the menu: the lab measures it), netnopausestep (BotW's paused step: no Tears twin; accepted + ignored),
//   netnopausedmg (with np_blows; accepted + ignored). Blood Moon: LoK's "a room Blood Moon on its way"
//   (sora_world_bloodmoon_busy) has no Tears twin (Tears never plays the room's Blood Moon: sora_totk_netclock.h), so only
//   LoK's midnight window (np_midnight, TotK's hour) holds the world stopped.
// Keys: TOTK_SORA_NET_NOPAUSE at start, DEFAULT 1 = ON since s336 (LoK's g_np_key 1; two-copy lab s336 tnop5 PASS: Pouch /
//   map / KH2 camp, the friend leaving mid-menu, a hit behind the menu, the orphan heal, midnight, the pouch rule on the
//   System page's Save; recon/s336/S336_HELPER_TNOP5.md). With no friend in the room nothing is written (one PauseMgr READ a
//   tick; netnopause_test section 31). TOTK_SORA_NET_NOPAUSE=0 (env, or "sora_net_nopause = 0" in totk.ini) = the way back:
//   OFF = nothing read, called or written but ONE ledger read at the first tick, no guest memory. LoK's live names through TOTK_SORA_NET_SET (netnopause, netnopauselog, netnopausedmg,
//   netnopausestep). Old exe (no sora_totk_pause): "[nopause] refused" once with the key 1, menus pause as ever.
//   netnopauselog 1 adds LoK's lines + a 1 s "watch" line in every state (the lab's stuck-pause watchdog reads it).
//   TEST AID (lab only): TOTK_SORA_NET_NPKEYAT=<s>:<v>,... = netnopause v at s wall seconds after Link is first in the world.
//   TEST AID (lab only, s333): TOTK_SORA_NET_NPORPHANAT=<s> = one orphan put-back with no menu up at s s (the live heal, D5).
// (s334 tnopause3, plan sb/s334/tnopause3/PLAN.md, review S334_REVIEW_334E.md) THE FREEZE: while the world runs behind
//   TotK's pause menu / map (and the KH2 camp over them), Link takes no input, as TotK itself does in its talks / events:
//   one count of ours on TotK's EventDisableController + EventDisableController_Camera (exe ops HOLD / UNHOLD,
//   runtime/sora_pause.h; VERIFIED live probe fz1: Link 0.00 m and the camera 0.0 deg behind the Pouch, the menu keeps its
//   pad). Held BEFORE the take-back, released AFTER the put-back / the settle, on every exit. Quick menus: never held
//   (review334e 3a: tnopause2's way). An orphan (no tnop_frame asked for it for TNOP_FREEZE_STALE_MS, an earlier copy's) is
//   released by tnop_always on any key; unload releases unconditionally. An exe before s334 (-1) = refused: nopause then
//   does not run behind TotK's own menu (single player's stop), the KH2 camp (it eats the pad) still runs.
//   Live key netnopausefreeze (default TNOP_FREEZE_DEFAULT 1; only acts under netnopause 1; 0 = tnopause2 exactly).
#pragma once
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "sora_pause.h"
#include "sora_totk_netnopause_core.h"
#ifndef NP_HOST
#define NP_HOST       // (LoK's pure core only: its BotW glue is replaced by this file)
#define TNOP_NP_HOST_SET
#endif
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wunused-function"   // (np_in_reach / np_arrow_ms: LoK's blows, not ported)
#include "sora_nopause.h"
#pragma clang diagnostic pop
#ifdef TNOP_NP_HOST_SET
#undef NP_HOST
#undef TNOP_NP_HOST_SET
#endif

#ifndef TNOP_KEY_DEFAULT
#define TNOP_KEY_DEFAULT 1   // (s336 tnop5: ON like LoK after the two-copy lab PASS; TOTK_SORA_NET_NOPAUSE=0 = off)
#endif
#ifndef TNOP_FREEZE_DEFAULT
#define TNOP_FREEZE_DEFAULT 1   // (s334: only acts under netnopause 1, default 1 since s336)
#endif
#define TNOP_FREEZE_STALE_MS 500u   // (review334e 4) a hold nobody asked for this long = an orphan: released
#define TNOP_FREEZE_STALE_CALLS 3u  // (s334 tnopause4, review334l F2) ... AND for this many tnop_always calls (one long frame is not an orphan)

// what the logic reads / calls (the game's in the driver, fakes in the host test)
typedef struct {
    int (*pause)(uint32_t hash, int op, SoraTotkPause *out);   // NULL = an exe without sora_totk_pause
    unsigned (*flags)(void);                                   // sora_totk_world_flags (1 event, 2 loading, 4 menu screen)
    int (*screens)(char *out, int n);                          // sora_totk_screens
    bool (*room)(void);                                        // LoK np_room: a friend live in the room
    bool (*dead)(void);                                        // NET.dead || NET.downed
    float (*hour)(void);                                       // the game's hour 0..24, -1 = not known
    int (*pad_owner)(void);                                    // NP_PAD_CAMP / _BOTW / _HANDOVER
    uint64_t (*pad_held)(int owner);                           // the buttons TotK's menu gets (after the KH2 layout)
    void (*move_off)(void);                                    // LoK drive_off: the velocity servo lets go
    bool (*link_pos)(float p[3]);
    unsigned (*updates)(void);                                 // player updates so far (the 1 s line)
    int (*life)(int32_t *life, int32_t *max);                  // Link's life (quarter hearts; the on / off lines)
    void (*surv_set)(int mask);                                // sora_totk_survive_set (NULL = an exe without the clamp)
    int (*surv_count)(int *what);                              // sora_totk_survive_count
    void (*ko_taken)(int n);                                   // the clamp's count n was ours: chestabil / Mickey / revive skip it
    int (*verb)(void);                                         // (s334) Link's verb now (the 1 s line: the lab's D1V)
    bool (*cam_yaw)(float *deg);                               // (s334) the camera's yaw in degrees (the lab's D1C)
} TnopIo;

static int g_tnop_key = TNOP_KEY_DEFAULT;   // live netnopause
static int g_tnop_log = 0;                  // live netnopauselog
static int g_tnop_freeze = TNOP_FREEZE_DEFAULT;   // (s334) live netnopausefreeze
static bool g_tnop_body_off;                // tnp_active(): this update's body was replaced by the paused tick
static bool g_tnop_in_present;              // (s334 tfollow334, review334m T1) true inside sora_mod_present: g_tnop_body_off is only written by a player update, so it can be stale there
static struct {
    TnopIo io;
    bool tried, bound, ledger_read, said_refused;
    bool active, run, held, failed, night, owed;   // LoK's (run: the world really runs: no other type stops it, S7)
    bool taken, put_out;                           // the exe's ledger as last read
    uint64_t btn_was;
    int pad_was;
    uint32_t ps_said[8], ps_ran[8];
    uint32_t menus, takes, retakes, puts, heals, heal_fails, refused, menu_takes;
    uint64_t heal_since;
    unsigned read_fails;                           // (D4d) READs failed in a row with something of ours out
    int surv_seen;                                 // (D2) the exe clamp's count at our last look
    bool surv_armed;                               // (D2) we armed the clamp at the last tick
    unsigned saves;                                // (D2) fatal hits the clamp took behind the menu
    char scr_said[200];                            // (F2) the last unknown-holder screen list logged
    uint64_t next_sec;
    float hour_was, pos_was[3];
    unsigned upd_was;
    bool pos_ok;
    uint64_t next_watch;                           // (lab: the watch line, netnopauselog only)
    unsigned watch_upd;
    // (s334 tnopause3) the freeze. No "held" bool of our own: held = the exe ledger's bits 4 / 8 as last mirrored (review334e 4)
    uint32_t hbits;                                 // SORA_PAUSE_HELD_CTRL | _CAM from the last op's ledger
    bool frz_on, frz_refused;                      // both held (the "held" line said) / the exe refused a HOLD (this copy)
    uint64_t frz_asked;                            // the last tick tnop_frame asked for the hold (0 = never)
    unsigned frz_since_ask;                        // (s334 tnopause4 F2) tnop_always calls with a hold out since that ask (saturates)
    unsigned frz_holds, frz_fails, frz_rel_fails;
    int verbs[6], nverbs;                          // Link's verbs seen this second behind the menu
    float yaw_was;
    bool yaw_ok;
    float wpos[3];                                 // (watch line: Link moved since the last watch line)
    bool wpos_ok;
} TNOP;
static int tnop_life(void) {
    int32_t l = -1, m = -1;
    return TNOP.io.life && TNOP.io.life(&l, &m) == 1 ? l : -1;
}

static void tnop_mirror(const SoraTotkPause *o) {
    TNOP.taken = (o->ledger & SORA_PAUSE_TAKEN) != 0;
    TNOP.put_out = (o->ledger & SORA_PAUSE_PUT_OUT) != 0;
    TNOP.hbits = o->ledger & SORA_PAUSE_HELD;
}
static int tnop_op(int op, SoraTotkPause *o) {
    memset(o, 0, sizeof *o), o->count = -1;
    if (!TNOP.io.pause) return -1;
    int r = TNOP.io.pause(TNOP_PM_MENU, op, o);
    tnop_mirror(o);
    return r;
}
// once, at the first tick (also with the key 0): what an earlier copy of this DLL left out (a hot reload). No guest memory.
static void tnop_ledger_once(void) {
    if (TNOP.ledger_read) return;
    TNOP.ledger_read = true;
    SoraTotkPause o;
    if (tnop_op(SORA_PAUSE_LEDGER, &o) < 0) return;
    if (TNOP.taken) TNOP.owed = true;   // (its take-back: put back if a menu value is still up, LoK np_unload's rule)
    if (TNOP.taken || TNOP.put_out)
        LOG("[nopause] an earlier copy left %s%s%s: %s", TNOP.taken ? "its take-back" : "", TNOP.taken && TNOP.put_out ? " and " : "",
            TNOP.put_out ? "a put-back" : "", TNOP.taken ? "stopped again / settled as the menu goes" : "healed if it outlives its menu");
    if (TNOP.hbits) LOG("[nopause] an earlier copy left Link's controller held (ledger %u): released now (the orphan rule)", o.ledger);
}

// ---- (s334 tnopause3) the freeze: EDC / EDCC ops. Only the ledger is taken from their answers (they describe EDC / EDCC,
// not the menu's type: review334e 2), and only when the exe answered (an exe before s334 returns -1 without filling *out).
static int tnop_hold_op(uint32_t hash, int op) {
    SoraTotkPause t;
    memset(&t, 0, sizeof t), t.count = -1;
    if (!TNOP.io.pause) return -1;
    int r = TNOP.io.pause(hash, op, &t);
    if (r >= 0) tnop_mirror(&t);
    return r;
}
// want: our one count on each type (1 = both held, 0 = not yet: a count moved, again next tick, -1 = refused); !want: both
// back (again next tick until the ledger says so). why = the release's reason (the netnopauselog line).
static int tnop_freeze(bool want, uint64_t now, const char *why) {
    if (want) {
        TNOP.frz_asked = now ? now : 1, TNOP.frz_since_ask = 0;
        if (TNOP.frz_refused) return -1;
        int r = 1;
        if (!(TNOP.hbits & SORA_PAUSE_HELD_CTRL)) r = tnop_hold_op(SORA_PAUSE_EDC, SORA_PAUSE_HOLD);
        if (r >= 0 && !(TNOP.hbits & SORA_PAUSE_HELD_CAM)) {
            int r2 = tnop_hold_op(SORA_PAUSE_EDCC, SORA_PAUSE_HOLD);
            if (r2 < 0 || r == 1) r = r2;
        }
        if (r < 0) {   // (review334e 5: EDCC refused = EDC back too, then refused)
            TNOP.frz_refused = true;
            tnop_freeze(false, now, "the hold was refused");
            LOG("[nopause] freeze REFUSED (exe %d: a totk.exe before s334, or a PauseMgr check failed): Link is not held, so the world "
                "stops behind TotK's own menu as in single player; behind the KH2 camp it still runs", r);
            return -1;
        }
        if ((TNOP.hbits & SORA_PAUSE_HELD) == SORA_PAUSE_HELD) {
            TNOP.frz_fails = 0;
            if (!TNOP.frz_on) {
                TNOP.frz_on = true, TNOP.frz_holds++;
                if (g_tnop_log) LOG("[nopause] freeze: Link's controller held (TotK's EventDisableController + _Camera; hold %u)", TNOP.frz_holds);
            }
            return 1;
        }
        if (++TNOP.frz_fails <= 3 || !(TNOP.frz_fails % 100))
            LOG("[nopause] freeze: a count moved under the hold (ledger bits %u): again next tick, the world waits (%u tries)", TNOP.hbits, TNOP.frz_fails);
        return 0;
    }
    if (TNOP.hbits & SORA_PAUSE_HELD_CTRL) tnop_hold_op(SORA_PAUSE_EDC, SORA_PAUSE_UNHOLD);
    if (TNOP.hbits & SORA_PAUSE_HELD_CAM) tnop_hold_op(SORA_PAUSE_EDCC, SORA_PAUSE_UNHOLD);
    if (TNOP.hbits) {
        if (++TNOP.frz_rel_fails <= 3 || !(TNOP.frz_rel_fails % 100))
            LOG("[nopause] freeze: the release did not go through (ledger bits %u, %s): again next tick (%u tries)", TNOP.hbits, why ? why : "-", TNOP.frz_rel_fails);
        return 0;
    }
    TNOP.frz_rel_fails = 0;
    if (TNOP.frz_on) {
        TNOP.frz_on = false;
        if (g_tnop_log) LOG("[nopause] freeze: released (%s)", why ? why : "-");
    }
    return 0;
}
// (review334e 4) every update + paused tick, any key: a hold of ours that tnop_frame did not ask for in TNOP_FREEZE_STALE_MS
// (or an earlier copy's, frz_asked 0) goes now. Nothing is called unless the ledger says a hold is out.
// (s334 tnopause4, review334l F2) stale = TNOP_FREEZE_STALE_MS AND TNOP_FREEZE_STALE_CALLS calls since the ask: tnop_tick runs
// before np_frame in the same update, so one long frame (a hitch) behind the menu is not released and taken again.
static void tnop_freeze_orphan(uint64_t now) {
    if (!TNOP.hbits) return;
    if (TNOP.frz_asked) {
        if (TNOP.frz_since_ask < TNOP_FREEZE_STALE_CALLS) TNOP.frz_since_ask++;
        if (now - TNOP.frz_asked <= TNOP_FREEZE_STALE_MS || TNOP.frz_since_ask < TNOP_FREEZE_STALE_CALLS) return;
    }
    bool mine = TNOP.frz_asked != 0;
    tnop_freeze(false, now, "an orphan");
    if (!TNOP.hbits) LOG("[nopause] freeze: an orphan hold released (%s)", mine ? "nobody asked for it for 500 ms" : "an earlier copy's, from the exe's ledger");
}
static bool tnop_bind(void) {
    if (TNOP.tried) return TNOP.bound;
    TNOP.tried = true;
    TNOP.bound = TNOP.io.pause != NULL;
    if (!TNOP.bound && !TNOP.said_refused)
        TNOP.said_refused = true, LOG("[nopause] refused: this totk.exe has no sora_totk_pause (NEEDS THE s332 EXE RELINK): TotK's menus stop the world as ever");
    return TNOP.bound;
}
static int tnop_screen_kind(char *buf, int n) {
    buf[0] = 0;
    return TNOP.io.screens && TNOP.io.screens(buf, n) > 0 ? tnop_scr_kind(buf) : TNOP_SCR_NONE;
}

// (lab, netnopauselog 1 only) one line a second in every state: the stuck-pause watchdog's input (a check script FAILs when
// the PauseMgr stops something with no load, no menu screen and no player update for > 2 s). NOTE (review333b S6): with
// netnopauselog 1 this reads the PauseMgr even with the key 0, so that copy logs "[sora-pause] first call" (check.py KEY0
// expects the key-0 copy to run WITHOUT netnopauselog).
static void tnop_watch(uint64_t now) {
    if (!g_tnop_log || now < TNOP.next_watch || !TNOP.io.pause) return;
    TNOP.next_watch = now + 1000;
    SoraTotkPause o;
    if (tnop_op(SORA_PAUSE_READ, &o) < 0) return;
    char scr[2048];
    int kind = tnop_screen_kind(scr, sizeof scr);
    unsigned u = TNOP.io.updates ? TNOP.io.updates() : 0, wf = TNOP.io.flags ? TNOP.io.flags() : 0;
    // (s334 review334e L2) the raw EDC / EDCC counts (op HOLDS; -1 -1 = an exe before s334) and Link's metres since the last
    // watch line (the lab's D1R: control comes back after the menu), after the s333 fields so old regexes still match
    SoraTotkPause h;
    memset(&h, 0, sizeof h);
    if (TNOP.io.pause(SORA_PAUSE_EDC, SORA_PAUSE_HOLDS, &h) < 0) h.count = h.others = -1;
    float p[3] = {0, 0, 0};
    bool pok = TNOP.io.link_pos && TNOP.io.link_pos(p);
    float mv = pok && TNOP.wpos_ok ? sqrtf((p[0] - TNOP.wpos[0]) * (p[0] - TNOP.wpos[0]) + (p[1] - TNOP.wpos[1]) * (p[1] - TNOP.wpos[1]) +
                                           (p[2] - TNOP.wpos[2]) * (p[2] - TNOP.wpos[2])) : -1.0f;
    memcpy(TNOP.wpos, p, sizeof p), TNOP.wpos_ok = pok;
    LOG("[nopause] watch: updates +%u, count %d, other types %d, stops %d, flags %u, menu screen %d, ledger %u, on %d run %d, key %d, freeze counts %d %d, freeze key %d, moved %.2f m",
        u - TNOP.watch_upd, o.count, o.others, o.stopped ? 1 : 0, wf, kind, o.ledger, TNOP.active, TNOP.run, g_tnop_key,
        h.count, h.others, g_tnop_freeze, mv);
    TNOP.watch_upd = u;
}
// (F1b) every update and every paused tick, whatever the key / net / room: an orphaned put-back of ours goes. Cheap: nothing
// but the ledger's once-read unless a put-back is out.
static void tnop_always(uint64_t now) {
    tnop_ledger_once();
    tnop_freeze_orphan(now);   // (s334)
    tnop_watch(now);
    if (!TNOP.put_out) { TNOP.heal_since = 0; return; }
    SoraTotkPause o;
    if (tnop_op(SORA_PAUSE_READ, &o) < 0 || !TNOP.put_out) { TNOP.heal_since = TNOP.put_out ? TNOP.heal_since : 0; return; }
    char scr[2048];
    int kind = tnop_screen_kind(scr, sizeof scr);
    unsigned wf = TNOP.io.flags ? TNOP.io.flags() : 0;
    if (!tnop_heal_due(true, o.count, kind != TNOP_SCR_NONE, (wf & 4) != 0, now, &TNOP.heal_since)) return;
    int c0 = o.count, r = tnop_op(SORA_PAUSE_HEAL, &o);
    if (r == 1) {
        TNOP.heals++, TNOP.heal_since = 0;
        LOG("[nopause] HEALED: a put-back of ours outlived its menu (count %d -> %d, no menu screen for %u ms): the world runs again (heal %u)",
            c0, o.count, TNOP_HEAL_MS, TNOP.heals);
    } else if (++TNOP.heal_fails <= 3 || !(TNOP.heal_fails % 100)) {
        LOG("[nopause] heal: the count moved (%d, exe %d): again next tick (%u tries)", o.count, r, TNOP.heal_fails);
    }
}

// LoK's 1 s line (N2), Tears form: the hour, player updates a second, the PauseMgr, our counts
static void tnop_second(uint64_t now, const SoraTotkPause *o) {
    if (now < TNOP.next_sec) return;
    bool first = !TNOP.next_sec;
    TNOP.next_sec = now + 1000;
    float h = TNOP.io.hour ? TNOP.io.hour() : -1, p[3] = {0, 0, 0};
    unsigned u = TNOP.io.updates ? TNOP.io.updates() : 0;
    bool pok = TNOP.io.link_pos && TNOP.io.link_pos(p);
    float yaw = 0;
    bool yok = TNOP.io.cam_yaw && TNOP.io.cam_yaw(&yaw);
    if (g_tnop_log && !first) {
        float dh = h - TNOP.hour_was, dx = p[0] - TNOP.pos_was[0], dy = p[1] - TNOP.pos_was[1], dz = p[2] - TNOP.pos_was[2];
        if (dh < -12) dh += 24;
        float dyaw = yaw - TNOP.yaw_was;   // (s334: the camera's turn this second, -180..180; 999 = not known)
        while (dyaw > 180) dyaw -= 360;
        while (dyaw < -180) dyaw += 360;
        char vb[64] = "";
        for (int i = 0, n = 0; i < TNOP.nverbs && n < (int)sizeof vb - 8; i++) n += snprintf(vb + n, sizeof vb - (size_t)n, "%s%d", i ? "," : "", TNOP.verbs[i]);
        LOG("[nopause] 1 s behind the menu: hour %.3f (%+.4f; play = +0.0167), player updates %u, PauseMgr %s (count %d, other types %d), Link moved %.2f m, life %d, take-backs %u (+%u again), put-backs %u, freeze %d, verbs {%s}, camera %+.1f deg",
            h, dh, u - TNOP.upd_was, o->stopped ? "STOPS something" : "stops nothing", o->count, o->others,
            pok && TNOP.pos_ok ? sqrtf(dx * dx + dy * dy + dz * dz) : -1.0f, tnop_life(), TNOP.takes, TNOP.retakes, TNOP.puts,
            (TNOP.hbits & SORA_PAUSE_HELD) == SORA_PAUSE_HELD, vb, yok && TNOP.yaw_ok ? dyaw : 999.0f);
    }
    TNOP.hour_was = h, TNOP.upd_was = u, TNOP.pos_ok = pok, TNOP.yaw_was = yaw, TNOP.yaw_ok = yok, TNOP.nverbs = 0;
    memcpy(TNOP.pos_was, p, sizeof p);
}
// (s334) Link's verbs while the world runs behind the menu, for the 1 s line (the lab's D1V)
static void tnop_verb_note(void) {
    if (!g_tnop_log || !TNOP.io.verb) return;
    int v = TNOP.io.verb();
    for (int i = 0; i < TNOP.nverbs; i++)
        if (TNOP.verbs[i] == v) return;
    if (TNOP.nverbs < 6) TNOP.verbs[TNOP.nverbs++] = v;
}

// (review333b D2) LoK's rule: never the last quarter heart behind a menu (sora_nopause.h np_blow: a blow behind the menu
// leaves at least 1, np_hit "never the last quarter heart here"). In Tears TotK's own hits land on the running world, and
// the frame body (chestabil's ch_survive, which arms the exe's survive clamp every player update) is off, so the clamp
// lapses after 3 updates. Here: while the world runs behind the menu, arm the clamp's bit 2 ("any fatal hit leaves 1
// quarter heart", runtime/sora_hit_win.c survive_clamp, VERIFIED s321 m1) every tick; a save it makes while we armed it is
// ours: logged, and its count is marked seen for chestabil / Mickey / revive (no rescue, no DOWNED after the menu for a
// hit LoK would never have landed). The body re-arms its own mask at its next update.
static void tnop_guard(bool running) {
    if (!TNOP.io.surv_set || !TNOP.io.surv_count) return;
    int what = 0, n = TNOP.io.surv_count(&what);
    if (n != TNOP.surv_seen) {
        if (TNOP.surv_armed && what == 3) {
            TNOP.saves++;
            if (TNOP.io.ko_taken) TNOP.io.ko_taken(n);
            LOG("[nopause] a fatal hit behind the menu: 1 quarter heart left (LoK: never the last quarter heart in a menu; save %u, life %d)",
                TNOP.saves, tnop_life());
        }
        TNOP.surv_seen = n;
    }
    if (running) TNOP.io.surv_set(4);
    TNOP.surv_armed = running;
}

// once a mod tick (LoK net_frame's call, both from the update and the paused tick): true = the world runs behind a menu now
// and feet = Link's body position (the net ticks with it). Key 0 and nothing of ours out: returns at once.
static bool tnop_frame(uint64_t now, float feet[3]) {
    tnop_ledger_once();
    if (!g_tnop_key && !TNOP.active && !TNOP.owed && !TNOP.taken) { TNOP.run = false; return false; }   // (key 0: nothing read)
    bool exe_ok = tnop_bind();
    SoraTotkPause o = {.count = -1};
    if (exe_ok && tnop_op(SORA_PAUSE_READ, &o) < 0) {
        if (TNOP.taken || TNOP.active || TNOP.owed) {   // (review333b D4d: a failed READ is not "the menu went": keep the ledger, settle nothing)
            if (!TNOP.read_fails++ || !(TNOP.read_fails % 100))
                LOG("[nopause] the PauseMgr read failed with a take-back of ours out: nothing settled, again next tick (%u fails)", TNOP.read_fails);
            TNOP.run = false;
            return false;
        }
        o.count = 0, o.others = 0;
    } else TNOP.read_fails = 0;
    unsigned wf = TNOP.io.flags ? TNOP.io.flags() : 0;
    char scr[2048] = "";
    int kind = exe_ok && (o.count > 0 || TNOP.taken) ? tnop_screen_kind(scr, sizeof scr) : TNOP_SCR_NONE;
    uint32_t ps = exe_ok ? tnop_ps(o.count > 0, TNOP.taken, kind, o.others > 0, (wf & 2) != 0, (wf & 4) != 0) : 0;
    if (g_tnop_log && g_tnop_key && o.count > 0 && kind == TNOP_SCR_NONE && !o.others && strncmp(TNOP.scr_said, scr, sizeof TNOP.scr_said - 1)) {
        snprintf(TNOP.scr_said, sizeof TNOP.scr_said, "%s", scr);   // (F2: another holder of the menu's type: never starts)
        LOG("[nopause] the menu's pause type with no menu screen (screens: %s): another UI, the world stops there as ever", scr);
    }
    if (g_tnop_log && TNOP.taken && kind == TNOP_SCR_NONE && (wf & 4) && !o.others && !(wf & 2) && strncmp(TNOP.scr_said, scr, sizeof TNOP.scr_said - 1)) {
        snprintf(TNOP.scr_said, sizeof TNOP.scr_said, "%s", scr);   // (review333b D4c: the lab's tab walk reads these)
        LOG("[nopause] kept: a menu screen with no listed name, world flag 4 up (screens: %s): not \"the menu went\"", scr);
    }
    if (!ps) TNOP.held = TNOP.failed = TNOP.night = false;   // (the menu went: the next one starts afresh)
    NpIn in = {.key = g_tnop_key != 0, .exe_ok = exe_ok, .room = feet && TNOP.io.room && TNOP.io.room(),
               .dead = TNOP.io.dead && TNOP.io.dead(), .held = TNOP.held, .failed = TNOP.failed, .active = TNOP.active, .ps = ps};
    if (!TNOP.night && in.key && in.exe_ok && in.room && (np_menu_ps(ps) || TNOP.active)) {   // (midnight: LoK's window)
        float hr = TNOP.io.hour ? TNOP.io.hour() : -1;
        if (np_midnight(hr)) {
            TNOP.night = true;
            if (g_tnop_log) LOG("[nopause] midnight (hour %.3f): the world stays stopped behind this menu (LoK: never crosses midnight in one)", hr);
        }
    }
    in.night = TNOP.night;
    NpWhy why = np_decide(&in);
    // the pouch rule (LoK): A or X with the pause menu / map up stops it until the menu goes. The pad is read only here
    // (the body is off: nobody else latches it; under the KH2 camp's handover the camp's own read of this tick)
    int pad = TNOP.io.pad_owner ? TNOP.io.pad_owner() : NP_PAD_CAMP;
    if (why == NP_ON && ps == NP_PS_MENU && pad != NP_PAD_CAMP) {
        if (!TNOP.active) TNOP.btn_was = 0;   // (a button held into the menu counts: LoK's safe side)
        uint64_t raw = TNOP.io.pad_held ? TNOP.io.pad_held(pad) : 0;
        if (np_pad_newly(raw, pad, TNOP.pad_was, &TNOP.btn_was)) {
            TNOP.held = true, why = NP_HELD;
            if (g_tnop_log) LOG("[nopause] A or X with the pause menu up (the pouch's take): the world stops until the menu goes");
        }
    } else if (pad == NP_PAD_CAMP) TNOP.btn_was = 0;
    TNOP.pad_was = pad;
    if (ps && !(ps & NP_PS_LOAD) && !np_menu_ps(ps) && in.key && in.exe_ok && in.room && g_tnop_log) {   // (each other value once)
        bool run = why == NP_ON;
        uint32_t *said = run ? TNOP.ps_ran : TNOP.ps_said;
        int q = 0;
        while (q < 8 && said[q] && said[q] != ps) q++;
        if (q < 8 && !said[q]) {
            said[q] = ps;
            LOG(run ? "[nopause] another pause type came while the world runs behind the menu (%d other type(s)): kept on, the world is stopped by it meanwhile"
                    : "[nopause] another pause type is up (%d other type(s)): the world stops there as ever", o.others);
        }
    }
    if (why == NP_ON && !(TNOP.io.link_pos && TNOP.io.link_pos(feet))) why = NP_FAILED, TNOP.failed = true;   // (no Link body)
    // (s334 tnopause3) the freeze: Link's controller + camera held while the world runs behind TotK's pause menu / map (and the
    // KH2 camp over them), BEFORE the take-back (no take this tick until both are held). Kept through a tab change that reads
    // OTHER (review333b D4c) once held. Quick menus: never (review334e 3a). netnopausefreeze 0 = tnopause2 exactly.
    bool frz_want = why == NP_ON && g_tnop_freeze && ps != NP_PS_QUICK && (ps == NP_PS_MENU || TNOP.frz_on);
    bool frz_ok = true;
    if (frz_want) {
        int f = tnop_freeze(true, now, NULL);
        frz_ok = f == 1 || (f < 0 && pad == NP_PAD_CAMP);
        if (f < 0 && pad != NP_PAD_CAMP) {   // (refused + TotK's own menu has the pad: every tick, the camp's handover too: review334e 5)
            why = NP_FAILED, TNOP.failed = true;
            if (g_tnop_log) LOG("[nopause] the freeze is refused and TotK's own menu has the pad (owner %d): the world stops behind it as in single player", pad);
        }
    }
    if (why == NP_ON && g_tnop_body_off && !g_tnop_in_present) tnop_verb_note();   // (s334 tnopause4, review334l F3: a player update only, never the present thread's paused tick)
    bool ran = TNOP.active;
    if (why == NP_ON) {
        if (!TNOP.active) {
            TNOP.menus++, TNOP.next_sec = 0, TNOP.menu_takes = 0;
            if (TNOP.io.move_off) TNOP.io.move_off();   // (S5, LoK drive_off: Sora's last speed must not push Link on)
            if (g_tnop_log) LOG("[nopause] on: %s up, a friend in the room: the world runs behind it (menu %u, life %d)",
                                ps == NP_PS_QUICK ? "a quick menu" : "the pause menu / map", TNOP.menus, tnop_life());
        }
        ran = true;
        if (np_menu_ps(ps) && o.count == 1 && !o.others && frz_ok) {   // (the menu's own request: take it; again whenever it reads 1, LoK re-resumes each frame, N1. Only with an allow-listed screen up: review333b D3, a count with none is another holder's)
            SoraTotkPause t;
            int r = tnop_op(SORA_PAUSE_TAKE, &t);
            if (r == 1) {
                if (TNOP.menu_takes++) { TNOP.retakes++; if (g_tnop_log) LOG("[nopause] the menu asked again: taken back again"); }
                TNOP.takes++, o = t;
            }
            else if (r < 0) { TNOP.failed = true, why = NP_FAILED, TNOP.refused++; LOG("[nopause] the take-back was REFUSED (exe %d): the world stops again for this menu", r); }
            else o = t;   // (the count moved under us: next tick)
        } else if (o.count >= 2 && !TNOP.taken) {
            TNOP.failed = true, why = NP_FAILED;   // (more than the menu's own request: not ours to take)
            LOG("[nopause] the menu's pause type counts %d: not ours to take, the world stays stopped behind this menu", o.count);
        }
    }
    tnop_guard(why == NP_ON && !o.others && TNOP.taken && o.count == 0);
    if (why == NP_ON) {
        if (!frz_want && TNOP.hbits) tnop_freeze(false, now, ps == NP_PS_QUICK ? "a quick menu" : !g_tnop_freeze ? "netnopausefreeze 0" : "not the pause menu / map");
        TNOP.active = true;
        TNOP.run = !o.others && TNOP.taken && o.count == 0;   // (S7: another type stops the world meanwhile = not a running world)
        tnop_second(now, &o);
        return TNOP.run;
    }
    TNOP.run = false;
    if (ran) TNOP.owed = true;
    int ow = TNOP.owed ? np_owed(ps) : -1;
    if (ow > 0 && TNOP.taken) {   // (LoK np_stop_world: the menu's own resume ends it as it closes)
        SoraTotkPause t;
        int r = tnop_op(SORA_PAUSE_PUT, &t);
        if (r == 1) TNOP.puts++;
        else if (r == 0 && t.count >= 1) tnop_op(SORA_PAUSE_SETTLE, &t);   // (the menu asked again itself: the count is its own)
        if (g_tnop_log || r < 0) LOG("[nopause] the world stops again behind the menu (%s)%s", NP_WHY_TXT[why], r < 0 ? ": the put-back was REFUSED" : r ? "" : " (it had asked again itself)");
    } else if (!ow && ran && g_tnop_log) LOG("[nopause] another pause type is up: the world is stopped again once only the menu is left");
    if (ow < 0 && TNOP.taken && o.count <= 0) {   // (no menu / a load: its release found our 0: settled)
        SoraTotkPause t;
        tnop_op(SORA_PAUSE_SETTLE, &t);
    }
    // (s334) the freeze goes AFTER the put-back / the settle. A stop that waits for another type (ow 0, the take-back still
    // out: the world may run) keeps it, asked again so the orphan rule leaves it.
    if (TNOP.hbits) {
        if (!ow && TNOP.taken) TNOP.frz_asked = now ? now : 1, TNOP.frz_since_ask = 0;
        else tnop_freeze(false, now, NP_WHY_TXT[why]);
    }
    if (ow) TNOP.owed = false;
    if (ran && g_tnop_log) LOG("[nopause] off: %s (take-backs %u, again %u, put-backs %u, life %d)", NP_WHY_TXT[why], TNOP.takes, TNOP.retakes, TNOP.puts, tnop_life());
    TNOP.active = false;
    return false;
}

// the DLL goes (sora_mod_unload): never leave the world running for a copy that is gone (LoK np_unload). The exe's ledger
// keeps a put-back's fact for the next copy (its heal) and a take-back's when no menu value is up (settled by the next copy).
static void tnop_unload_menu(void) {
    if (!TNOP.active && !TNOP.owed) return;
    SoraTotkPause o;
    if (tnop_op(SORA_PAUSE_READ, &o) < 0) return;
    char scr[2048];
    unsigned wf = TNOP.io.flags ? TNOP.io.flags() : 0;
    int kind = o.count > 0 || TNOP.taken ? tnop_screen_kind(scr, sizeof scr) : TNOP_SCR_NONE;
    uint32_t ps = tnop_ps(o.count > 0, TNOP.taken, kind, o.others > 0, (wf & 2) != 0, (wf & 4) != 0);
    int ow = np_owed(ps);
    if (ow > 0 && TNOP.taken) {
        int r = tnop_op(SORA_PAUSE_PUT, &o);
        LOG("[nopause] unload: the world stops again behind the menu%s", r == 1 ? "" : r < 0 ? " (the put-back was REFUSED)" : " (it had asked again itself)");
    } else if (!ow) LOG("[nopause] unload with another pause type up: the take-back is left in the exe's ledger, the next copy settles it");
    TNOP.active = TNOP.owed = false;
}
static void tnop_unload(void) {
    tnop_unload_menu();
    // (s334 review334e 4) the freeze, unconditionally and after the put-back: never left for the next copy (it may be an older
    // DLL or the single-player driver). The ledger read fresh (no guest memory): held = its bits, whatever this copy last saw.
    SoraTotkPause l;
    if (!TNOP.io.pause || TNOP.io.pause(TNOP_PM_MENU, SORA_PAUSE_LEDGER, &l) != 1) return;
    tnop_mirror(&l);
    if (!TNOP.hbits) return;
    tnop_freeze(false, 0, "unload");
    LOG("[nopause] unload: Link's controller hold %s", TNOP.hbits ? "NOT released (the exe releases it after this unload, s334; else the next copy's orphan rule)" : "released");
}

// live keys (LoK's names, through TOTK_SORA_NET_SET -> LoK net_live_set -> np_live_set). Only a change logs.
// (s334 tnopause4, review334c N1 / 334l F5: key 0 = no line; tfollow334 review334m T3: also when the key goes 0 -> 1 live)
static void tnop_clamp_note(void) {
    if (g_tnop_key && (!TNOP.io.surv_set || !TNOP.io.surv_count))
        LOG("[nopause] exe survive clamp MISSING: a fatal hit behind the menu is not held at 1 quarter heart (review333b D2)");
}
static bool tnop_live_set(const char *key, int v) {
    if (!strcmp(key, "netnopause")) {
        if (g_tnop_key == (v != 0)) return true;
        g_tnop_key = v != 0;
        bool ok = !g_tnop_key || tnop_bind();
        LOG("[nopause] netnopause %d: %s", g_tnop_key,
            !g_tnop_key ? "TotK's menus stop the world as ever"
            : ok ? "with a friend in the room, TotK's pause menu / map / quick menus (and the KH2 menu over them) leave the world running"
                 : "REFUSED (see the line above): nothing changes");
        if (ok && g_tnop_key) tnop_clamp_note();   // (T3: io was bound at the first call, with the key off the line was skipped)
    } else if (!strcmp(key, "netnopausefreeze")) {   // (s334: 1 -> 0 releases at the next tick, nopause stays on; 0 -> 1 holds then)
        if (g_tnop_freeze == (v != 0)) return true;
        g_tnop_freeze = v != 0;
        LOG("[nopause] netnopausefreeze %d: %s", g_tnop_freeze, g_tnop_freeze ? "Link takes no input while the world runs behind TotK's pause menu / map"
                                                                             : "Link keeps TotK's pad behind the menu (tnopause2)");
    } else if (!strcmp(key, "netnopauselog")) {
        if (g_tnop_log != (v != 0)) LOG("[nopause] netnopauselog %d", v != 0);
        g_tnop_log = v != 0;
    } else if (!strcmp(key, "netnopausedmg") || !strcmp(key, "netnopausestep")) {
        LOG("[nopause] %s %d: not in Tears (LoK's blows behind the menu / BotW's paused step): ignored", key, v);   // (N3)
    } else return false;
    return true;
}

// (tminimap's hide rule, review332d S6) a menu is up: TotK's menu screen flag, or the world runs behind a menu now
// (the tnp_ prefix, not tnop_, is the party's name that tminimap's netmm.h already calls: review333b N4)
#define TNP_MENU_UP 1
static bool tnp_active(void) { return g_tnop_body_off; }

#ifndef TNOP_HOST
// ------------------------------------------------------------------ the game's side (co-op driver)
static bool tnp_menu_up(void) { return (sora_totk_world_flags() & 4) != 0 || tnp_active(); }
static bool tnop_io_room(void) {   // (LoK np_room)
    if (!NET.on || !net_room_up()) return false;
    for (int k = 0; k < NET_MAX_PEERS; k++)
        if (NET.slot[k].used && NET.slot[k].p.st == PEER_LIVE) return true;
    return false;
}
static bool tnop_io_dead(void) { return NET.dead || NET.downed; }
static float tnop_io_hour(void) { return TCK.now ? TCK.now() : -1; }
static int tnop_io_pad_owner(void) { return camp_np_pad_owner(); }
static uint64_t tnop_io_pad_held(int owner) {
    if (owner == NP_PAD_HANDOVER) return g_camp_np_held;   // (the camp read the pad this tick: camp_present)
    SoraTotkPad p;
    memset(&p, 0, sizeof p);
    p.size = sizeof p;
    return sora_totk_pad(&p) == 1 ? p.held : 0;
}
static void (*g_tnop_setvel)(int, float, float);
// (D2) a clamp save behind the menu was nopause's: the KO owners' "seen" counts move past it (LoK: no KO behind a menu)
static void tnop_io_ko_taken(int n) { CH.surv_seen = n, MK.seen_surv = n, RV.seen = n; }
static void tnop_io_move_off(void) { if (g_tnop_setvel) g_tnop_setvel(0, 0, 0); }
static bool tnop_io_link_pos(float p[3]) { return sora_totk_link_pos(p) != 0; }
static unsigned tnop_io_updates(void) { return sora_totk_updates(); }
static int tnop_io_verb(void) { return sora_totk_verb(); }
static bool tnop_io_cam_yaw(float *deg) {   // (s334: the camera's heading, eye -> target over the ground, for the 1 s line)
    double e[3], t[3];
    if (!sora_totk_camera(e, t, NULL)) return false;
    *deg = atan2f((float)(t[0] - e[0]), (float)(t[2] - e[2])) * 57.2957795f;
    return true;
}
// TEST AID (lab only, s332): TOTK_SORA_NET_NPKEYAT=<s>:<v>[,<s>:<v> ...] sets netnopause to v at s wall seconds after the
// first tick with Link in the world (the control half of a round with the key 0, then 1). Unset = nothing.
static struct { int n, next; float at[8]; int v[8]; uint64_t t0; } TNKA;
static void tnop_keyat_tick(uint64_t now) {
    if (TNKA.next >= TNKA.n) return;
    if (!TNKA.t0) { float p[3]; if (!sora_totk_link_pos(p)) return; TNKA.t0 = now; }
    while (TNKA.next < TNKA.n && now - TNKA.t0 >= (uint64_t)(TNKA.at[TNKA.next] * 1000)) {
        LOG("[nopause] TEST AID TOTK_SORA_NET_NPKEYAT: netnopause %d at %.1f s", TNKA.v[TNKA.next], TNKA.at[TNKA.next]);
        tnop_live_set("netnopause", TNKA.v[TNKA.next]), TNKA.next++;
    }
}
// TEST AID (lab only, s333 review333b D5): TOTK_SORA_NET_NPORPHANAT=<s> makes ONE orphan put-back s wall seconds after the
// first tick with Link in the world: a PUT (0 -> 1) with NO menu up (no allow-listed screen, no world flag 4, no load), as
// the close's 3-instruction window could leave one. The world stops; the heal (tnop_always) must take it away within
// ~TNOP_HEAL_MS and log HEALED. Waits (re-tries each tick) while a menu / load is up or the count is not 0. Unset = nothing.
static struct { float at; bool armed, done; uint64_t t0; } TNOR;
static void tnop_orphan_tick(uint64_t now) {
    if (!TNOR.armed || TNOR.done || !TNOP.io.pause) return;
    if (!TNOR.t0) { float p[3]; if (!sora_totk_link_pos(p)) return; TNOR.t0 = now; }
    if (now - TNOR.t0 < (uint64_t)(TNOR.at * 1000)) return;
    char scr[2048];
    unsigned wf = sora_totk_world_flags();
    SoraTotkPause o;
    if ((wf & 6) || tnop_screen_kind(scr, sizeof scr) != TNOP_SCR_NONE || TNOP.active || TNOP.taken) return;
    if (tnop_op(SORA_PAUSE_READ, &o) < 0 || o.count != 0) return;
    int r = tnop_op(SORA_PAUSE_PUT, &o);
    TNOR.done = r == 1;
    LOG("[nopause] TEST AID TOTK_SORA_NET_NPORPHANAT: an orphan put-back with no menu up at %.1f s: exe %d (count %d, ledger %u): the heal must take it",
        (double)(now - TNOR.t0) / 1000.0, r, o.count, o.ledger);
}
static void tnop_io_init(void) {
    static bool done;
    if (done) return;
    done = true;
    HMODULE x = GetModuleHandleA(NULL);
    TNOP.io.pause = (int (*)(uint32_t, int, SoraTotkPause *))(void *)GetProcAddress(x, "sora_totk_pause");   // (never dllimport: old exe = refused)
    g_tnop_setvel = (void (*)(int, float, float))(void *)GetProcAddress(x, "sora_totk_set_velocity");
    TNOP.io.flags = sora_totk_world_flags, TNOP.io.screens = sora_totk_screens, TNOP.io.room = tnop_io_room, TNOP.io.dead = tnop_io_dead;
    TNOP.io.hour = tnop_io_hour, TNOP.io.pad_owner = tnop_io_pad_owner, TNOP.io.pad_held = tnop_io_pad_held;
    TNOP.io.move_off = tnop_io_move_off, TNOP.io.link_pos = tnop_io_link_pos, TNOP.io.updates = tnop_io_updates;
    TNOP.io.life = sora_totk_link_life;
    TNOP.io.surv_set = (void (*)(int))(void *)GetProcAddress(x, "sora_totk_survive_set");
    TNOP.io.surv_count = (int (*)(int *))(void *)GetProcAddress(x, "sora_totk_survive_count");
    TNOP.io.ko_taken = tnop_io_ko_taken;
    TNOP.io.verb = tnop_io_verb, TNOP.io.cam_yaw = tnop_io_cam_yaw;
    if (TNOP.io.surv_count) TNOP.surv_seen = TNOP.io.surv_count(NULL);
    const char *e = sora_totk_cfg("TOTK_SORA_NET_NOPAUSE");
    if (e && *e) g_tnop_key = *e != '0';
    e = sora_totk_cfg("TOTK_SORA_NET_NPKEYAT");
    for (const char *q = e; q && *q && TNKA.n < 8;) {
        float at = 0;
        int v = 0, used = 0;
        if (sscanf(q, "%f:%d%n", &at, &v, &used) != 2) break;
        TNKA.at[TNKA.n] = at, TNKA.v[TNKA.n++] = v != 0, q += used;
        if (*q == ',') q++;
    }
    if (TNKA.n) LOG("[nopause] TEST AID TOTK_SORA_NET_NPKEYAT: %d key change(s) scheduled", TNKA.n);
    e = sora_totk_cfg("TOTK_SORA_NET_NPORPHANAT");
    if (e && *e && sscanf(e, "%f", &TNOR.at) == 1 && TNOR.at >= 0) {
        TNOR.armed = true;
        LOG("[nopause] TEST AID TOTK_SORA_NET_NPORPHANAT: one orphan put-back at %.1f s", TNOR.at);
    }
    LOG("[nopause] netnopause %d (TOTK_SORA_NET_NOPAUSE, default %d): %s; exe sora_totk_pause %s", g_tnop_key, TNOP_KEY_DEFAULT,
        g_tnop_key ? "TotK's menus leave the world running with a friend in the room" : "TotK's menus stop the world as ever",
        TNOP.io.pause ? "found" : "MISSING (an exe before s332: the key is refused)");
    tnop_clamp_note();
}
// LoK's names (sora_net.h calls them)
static bool np_frame(uint64_t now, float feet[3]) { tnop_io_init(); return tnop_frame(now, feet); }
static bool np_live_set(const char *key, int v) { tnop_io_init(); return tnop_live_set(key, v); }
static void np_unload(void) { tnop_unload(); }
// sora_mod_frame / sora_mod_present, before anything else: the heal; and sora_mod_frame's switch (true = the paused tick
// replaces this update's body: the world runs behind a menu)
static void tnop_tick(uint64_t now) { tnop_io_init(); tnop_keyat_tick(now); tnop_orphan_tick(now); tnop_always(now); }
static bool tnop_body_off(void) { return TNOP.active && TNOP.run; }
#endif   // TNOP_HOST
