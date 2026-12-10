// Sora in TotK (Tears of the Keyblade), s327 hlcoop: the pure parts of the co-op COMMON Heartless (Shadow, Soldier, Large Body:
// sora_totk_heartless.h, LoK runtime/sora_heartless_core.h). Glue: sora_totk_nethl.h + sora_totk_netboss.h. No game, no net, no
// clock: host-tested by netboss_test.c.
// NEW (no Legend of Kairi answer): LoK has no co-op Heartless at all (sw-a41 runtime/sora_heartless.h:29 / 344 / 1251: while a
// friend is connected none spawn and every one is removed; no sora_net*.h names them). So this is the co-op boss model that is in
// Tears today (s325 tcoopboss + s327 tcoopboss2, sora_totk_netboss*.h: one owner runs the brain, the friends draw a puppet from
// its STATE, hits on a puppet go to the owner, KILL to everyone), generalised from one boss to the Heartless group, plus LoK's
// shared-EXP rule (sora_sharexp.h / sora_net_edmg.h net_sharexp_note: a friend's kill pays you when you are alive and within
// sharexpr m of HIS feet) for the kill reward, as the TotK enemies' kills in Tears co-op (sora_totk_netedmg.h te_died).
//
// The packets: the SAME bodies as the boss ops 1..5 (sora_totk_netboss_core.h, the same types: STATE on TNB_NET_BOSSST = 23,
// the events on TNB_NET_BOSS = 22) with the op byte + TNH_OP0:
//   7 HLSTATE (= op 1 STATE, 62 bytes)  8 HLHIT (= op 2, 28)  9 HLKILL (= op 3, 17)  10 HLGONE (= op 4, 4)  11 HLPASS (= op 5, 4)
// No new packet type, no LoK change. An older Tears co-op driver (s325 / s327 tcoopboss: ops 1..6 only) refuses op 7..11 in its
// receive catch (sora_totk_netboss_rx.h tnb_body_ok: unknown op = refused, no line) = the friend just sees no Heartless there,
// and its boss rules (one boss a room, the two-spawn yield) never see a Heartless. A copy without the catch (LoK, an older
// Tears): type 22 / 23 is LoK's "bad" count, dropped, no line (s325 r4).
#pragma once
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include "sora_totk_netboss_core.h"

#define TNH_OP0 6   // a Heartless op = its boss op + 6 (op 6 = the boss's ROOM, the Heartless have none)
enum { TNH_STATE = TNB_STATE + TNH_OP0, TNH_HIT = TNB_HIT + TNH_OP0, TNH_KILL = TNB_KILL + TNH_OP0, TNH_GONE = TNB_GONE + TNH_OP0,
       TNH_PASS = TNB_PASS + TNH_OP0 };
static inline bool tnh_is_hl(uint8_t op) { return op >= TNH_STATE && op <= TNH_PASS; }

// a packed boss body (ops 1..5) -> the same body as a Heartless op (in place). Returns n, -1 = not a boss op 1..5 / no body.
static inline int tnh_mark(uint8_t *b, int n) {
    if (!b || n < 1 || b[0] < TNB_STATE || b[0] > TNB_PASS) return -1;
    b[0] = (uint8_t)(b[0] + TNH_OP0);
    return n;
}
// a Heartless body (ops 7..11) -> its boss form in out (the boss's tnb_body_ok / tnb_unpack_* then read it). -1 = not one /
// too long for out. The check of the whole body is the boss's (tnb_body_ok on out).
static inline int tnh_to_boss(const uint8_t *b, int n, uint8_t *out, int cap) {
    if (!b || !out || n < 1 || n > cap || !tnh_is_hl(b[0])) return -1;
    memcpy(out, b, (size_t)n);
    out[0] = (uint8_t)(b[0] - TNH_OP0);
    return n;
}
// the receive catch's check (sora_totk_netboss_rx.h): a Heartless op whose boss form passes the boss's check
static inline bool tnh_body_ok(const uint8_t *b, int n) {
    uint8_t t[TNB_STATE_LEN > TNB_HIT_LEN ? TNB_STATE_LEN : TNB_HIT_LEN];
    int m = tnh_to_boss(b, n, t, (int)sizeof t);
    return m > 0 && tnb_body_ok(t, m);
}

// ---- the kill reward (LoK s270 sharexp, sora_net_edmg.h net_sharexp_note + sora_levels.h sl_died_shared): a Heartless died
// (the owner's KILL, or a friend's hit applied on the owner): does THIS copy pay it (prize orbs, EXP, Wisdom count: hl_pay)?
//   - its killer is us: yes (our own kill, as single player);
//   - else LoK's shared EXP: sharexp on, we are not down (LoK: NET.dead), we know where we stand, the killer's slot has a place
//     and is on our map (not hidden), and he is within sharexpr m of us (his feet, LoK: his last SNAP). Else no (its death
//     effect still plays: LoK's die hook pays nothing either).
enum { TNHP_MINE = 1, TNHP_NEAR, TNHP_NO_SHAREXP = -1, TNHP_NO_DEAD = -2, TNHP_NO_POS = -3, TNHP_NO_HIS = -4, TNHP_NO_MAP = -5,
       TNHP_NO_FAR = -6 };
typedef struct {
    bool mine;          // the killer's player id is ours
    bool sharexp;       // LoK's live sharexp (g_sharexp)
    bool dead;          // NET.dead
    bool have_me;       // NET.have_feet
    bool have_his;      // his slot has a SNAP
    bool hidden;        // his slot is on another map
    float me[3], his[3];   // feet, TotK m
    float r;            // sharexpr, m
} TnhPayIn;
static inline int tnh_pay_rule(const TnhPayIn *p, float *dist) {
    if (dist) *dist = -1;
    if (p->mine) return TNHP_MINE;
    if (!p->sharexp) return TNHP_NO_SHAREXP;
    if (p->dead) return TNHP_NO_DEAD;
    if (!p->have_me) return TNHP_NO_POS;
    if (!p->have_his) return TNHP_NO_HIS;
    if (p->hidden) return TNHP_NO_MAP;
    float dx = p->me[0] - p->his[0], dy = p->me[1] - p->his[1], dz = p->me[2] - p->his[2], d2 = dx * dx + dy * dy + dz * dz;
    if (!(d2 >= 0) || !(d2 < 1e12f)) return TNHP_NO_FAR;   // (NaN / inf: LoK sx_near's false)
    float d = sqrtf(d2);
    if (dist) *dist = d;
    return d <= p->r ? TNHP_NEAR : TNHP_NO_FAR;   // (LoK sx_near: d <= r)
}
static inline const char *tnh_pay_why(int r) {
    return r == TNHP_MINE ? "our own kill" : r == TNHP_NEAR ? "a friend's kill near us (LoK shared EXP)" : r == TNHP_NO_SHAREXP ? "sharexp is off"
         : r == TNHP_NO_DEAD ? "we are down" : r == TNHP_NO_POS ? "no position of ours" : r == TNHP_NO_HIS ? "no position of the killer"
         : r == TNHP_NO_MAP ? "the killer is on another map" : r == TNHP_NO_FAR ? "too far from the killer" : "?";
}

// ---- the puppet's shockwave (the Large Body's slam): the core starts a wave with shock_hit = false (sora_heartless_core.h
// hl_frame1), but a puppet runs no core tick, so its "this wave hit you already" mark must be cleared here when the owner's
// STATE shows a NEW wave: one now (age >= 0) and none before, or younger than the last one taken (a second slam).
static inline bool tnh_shock_new(float prev_age, float age) { return age >= 0 && (prev_age < 0 || age + 0.05f < prev_age); }
