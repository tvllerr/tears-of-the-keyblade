// Sora in TotK (Tears of the Keyblade), s334 tbossbrain: the pure rules of "the co-op boss keeps fighting behind our menu"
// (sora_totk_netbossbrain.h is the co-op glue; sora_totk_heartless.h holds the kill pay queue + the blow floor, so the
// single player driver compiles them too and never fills them). Host-tested by netbossbrain_test.c. No game, no socket.
// Plan sb/s334/tbossbrain/PLAN.md, review recon/s334/S334_REVIEW_334N.md (changes 1-9).
//
// LoK (sw-a41 runtime/sora_nopause.h:6-8, 33-42; sora.c:8120): with a friend in the room the world runs behind BotW's menus
// and the KH2 camp: the enemies keep fighting, their blows still land on Link (no guard: he has no pad) and never take the
// last quarter heart; the KH2 camp branch returns before the frame body, so the kill pay / levels / Get Bonus wait for the
// first body frame after the camp. LoK has no co-op Heartless: the Tears boss gets LoK's ENEMY rule.
// Tears: the body is off behind the menu (sora_totk.c sora_mod_frame, g_tnop_body_off), so the boss's brain
// (heartless_late) runs from the body-off branch (hlb_behind_tick) on its own clock, with these rules.
#pragma once
#include <stdbool.h>
#include <stdint.h>

#ifndef HLB_PAYQ_N
#define HLB_PAYQ_N 16   // (review334n 2: HL_MAX 8 common Heartless can be killed over and over behind one menu)
#endif

// a kill's OWNER half, queued behind the menu (review334n 1: only these values are used at the flush, never HL.o[i])
typedef struct {
    int kind;          // HL_* kind (the boss reward row)
    int i;             // its place: tl_gain's id 0xEA700000 | i and the credit's actor HL_TAG + i
    int lv;            // its level 1..99
    int hp_max;        // the credit's max life
    int hp_pct;        // the credit's pct (k->hp_pct)
    unsigned exp;      // the EXP hl_pay worked out (0 for a boss)
    bool boss;         // hl_boss_of(kind): the credit's flags
    uint64_t at_ms;    // when it was queued (the "waited N ms" line)
    char kname[40];    // the kind's name (k->name)
} HlbPay;

typedef struct {
    HlbPay q[HLB_PAYQ_N];
    int head, n;
    unsigned full_drops;   // the newest owner half dropped: the ring was full
    unsigned dropped;      // dropped by a load / no world / Game Over / unload
    unsigned paid;         // paid at the close
} HlbPayQ;

// false = the ring is full: the NEWEST is dropped (never paid over the camp), counted
static inline bool hlb_payq_push(HlbPayQ *r, const HlbPay *p) {
    if (r->n >= HLB_PAYQ_N) { r->full_drops++; return false; }
    r->q[(r->head + r->n) % HLB_PAYQ_N] = *p;
    r->n++;
    return true;
}
static inline bool hlb_payq_pop(HlbPayQ *r, HlbPay *out) {
    if (r->n <= 0) return false;
    *out = r->q[r->head];
    r->head = (r->head + 1) % HLB_PAYQ_N, r->n--;
    if (!r->n) r->head = 0;
    r->paid++;
    return true;
}
static inline int hlb_payq_drop(HlbPayQ *r) {
    int n = r->n;
    r->n = r->head = 0;
    r->dropped += (unsigned)n;
    return n;
}

// the body's top (every body tick; review334n 1): what to do with the waiting owner halves. The DROP tests come first and
// are not behind hl_any() / hl_on() / the key / the net: the boss is gone after its kill and the friend can leave.
enum { HLB_TOP_NONE, HLB_TOP_DROP, HLB_TOP_WAIT, HLB_TOP_FLUSH };
typedef struct {
    int queued;      // owner halves waiting
    bool world;      // Link's position + world time >= 0
    bool loading;    // world flag 2 (SORA_WORLD_LOADING)
    bool gameover;   // TotK's GameOver_* screen is up
    bool camp;       // camp_busy(): the KH2 camp is still open / closing
} HlbTopIn;
static inline int hlb_top_rule(const HlbTopIn *in) {
    if (in->queued <= 0) return HLB_TOP_NONE;
    if (!in->world || in->loading || in->gameover) return HLB_TOP_DROP;
    return in->camp ? HLB_TOP_WAIT : HLB_TOP_FLUSH;
}
static inline const char *hlb_top_why(const HlbTopIn *in) {
    return !in->world ? "no world (the title / a load)" : in->loading ? "a load" : in->gameover ? "Game Over" : "";
}

// the behind tick runs the brain: the key, co-op bosses / Heartless on, the net on, the body replaced by the paused tick
// (the world runs behind our menu), Link in the world. TotK really paused (sora_mod_present) never calls it.
typedef struct {
    bool key;        // TOTK_SORA_NETBOSS_MENUHITS
    bool on;         // NB.on || NH.on
    bool net_on;     // NET.on
    bool body_off;   // g_tnop_body_off
    bool world;      // Link's position + world time >= 0
    bool loading;    // world flag 2: heartless_late's own load rule still runs (it removes them), the pay waits are dropped
} HlbGateIn;
static inline bool hlb_behind_on(const HlbGateIn *in) { return in->key && in->on && in->net_on && in->body_off && in->world; }

// the brain's own frame step behind the menu (the body's g_last_t is left alone: its first tick after the close gets dt 0,
// sora_totk.c sora_mod_frame_body). Same 0.25 s clamp as the body. *last < 0 = a new stretch: dt 0.
static inline float hlb_kh(double t, double *last, float fps) {
    double dt = *last >= 0 ? t - *last : 0;
    *last = t;
    if (dt < 0 || dt > 0.25) dt = 0;
    return (float)dt * fps;
}

// a Heartless blow on a player behind his menu (LoK sora_nopause.h:33-38): never the last quarter heart. Returns the new
// life; == life = the blow does nothing (life already 1 or less).
static inline int hlb_floor_life(int life, int dmg) {
    if (life <= 1) return life;
    int n = life - (dmg > 0 ? dmg : 0);
    return n < 1 ? 1 : n;
}
// does a kill's owner half wait for the close
static inline bool hlb_pay_waits(bool key, bool body_off) { return key && body_off; }
