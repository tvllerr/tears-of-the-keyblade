// Sora in TotK (Tears of the Keyblade), co-op stage 3 (s324 tcoop03): the pure parts of sora_totk_netedmg.h (no game, no
// net), host-tested by tnet_test.c. Needs LoK's linkpos_edmg.h (EdmgEchoTab) first.
#pragma once
#include <math.h>
#include <stdint.h>
#include <stdbool.h>
#define TE_ECHO 64      // frames a ride's echo / a hit's f54 note waits for its life drop (LoK 2 / 1: sora_totk_netedmg.h's top)

static uint32_t te_fold(uint64_t h) {   // the u64 instance Hash -> LoK's u32 wire id (0 = none)
    if (!h) return 0;
    uint32_t f = (uint32_t)(h ^ (h >> 32));
    return f ? f : 1;
}
static int te_elem_of_type(int type) { return type == 10 ? 1 : type == 11 ? 2 : type == 12 ? 3 : 0; }
static int te_type_of_elem(int f40) { return f40 == 1 ? 10 : f40 == 2 ? 11 : f40 == 3 ? 12 : 2; }
static int te_intensity(int f54) { return f54 >= 1 && f54 <= 4 ? f54 : 1; }
// LoK linkpos_edmg.h edmg_echo_add / _take with Tears' window (TE_ECHO frames instead of 2)
static void te_echo_add(EdmgEchoTab *t, uint64_t actor, int32_t amt, uint64_t frame) {
    if (!actor || amt <= 0) return;
    for (int i = 0; i < t->n;)
        if (frame - t->e[i].frame > TE_ECHO && frame >= t->e[i].frame) t->e[i] = t->e[--t->n];
        else i++;
    for (int i = 0; i < t->n; i++)
        if (t->e[i].actor == actor) { t->e[i].amt += amt, t->e[i].frame = frame; return; }
    if (t->n == EDMG_ECHO_N) {
        int o = 0;
        for (int i = 1; i < t->n; i++) if (t->e[i].frame < t->e[o].frame) o = i;
        t->e[o] = t->e[--t->n];
    }
    t->e[t->n].actor = actor, t->e[t->n].amt = amt, t->e[t->n++].frame = frame;
}
// up to drop of the remote damage noted for this actor (the rest waits: the ride may land over two updates)
static int32_t te_echo_take(EdmgEchoTab *t, uint64_t actor, int32_t drop, uint64_t frame) {
    for (int i = 0; i < t->n; i++)
        if (t->e[i].actor == actor) {
            bool fresh = frame >= t->e[i].frame && frame - t->e[i].frame <= TE_ECHO;
            if (!fresh) { t->e[i] = t->e[--t->n]; return 0; }
            int32_t a = t->e[i].amt < drop ? t->e[i].amt : drop;
            t->e[i].amt -= a;
            if (t->e[i].amt <= 0) t->e[i] = t->e[--t->n];
            return a;
        }
    return 0;
}

// ---- (s336 sxnear, security review J3 #3) shared EXP: the receiver's own two checks. LoK notes a friend's kill for shared
// EXP when HIS feet are within sharexpr m of ours (sora_net_edmg.h net_sharexp_note): his feet are his own SNAP's, a number he
// sends, and his kill packet works on any enemy loaded here. So a changed copy that reports itself next to us gets us paid
// for every enemy it kills from anywhere. Tears pays in te_died (sora_totk_netedmg.h); there it asks two things only THIS
// game knows, after LoK's note:
//   te_sx_near      the enemy, where this game has it, is within sharexpr + TE_SX_REACH_M of OUR player (a friend within
//                   sharexpr of us whose target is within TE_SX_REACH_M of him pays as before; nothing pays that LoK's note
//                   did not pay);
//   te_sx_cap_take  per friend at most TE_SX_BURST payouts at once, then TE_SX_PER_S more each second.
// A kill that fails either still dies here (the room's world stays one): only its EXP / orbs / Drive are not paid.
#define TE_SX_REACH_M 20.0f   // GUESS: m from a friend to the enemy he kills (magic, a thrown blade)
#define TE_SX_BURST 16        // payouts at once per friend (LoK keeps SX_ROWS 16 notes, a packet carries NET_EDMG_MAX 16 kills)
#define TE_SX_PER_S 2         // GUESS: and this many more each second
// me = our player's feet, enemy = the dead enemy where THIS game has it, r = sharexpr (m); *dist = the distance (-1 = not a number)
static bool te_sx_near(const float me[3], const float enemy[3], float r, float *dist) {
    float dx = me[0] - enemy[0], dy = me[1] - enemy[1], dz = me[2] - enemy[2];
    float d2 = dx * dx + dy * dy + dz * dz;
    if (dist) *dist = -1;
    if (!(d2 >= 0) || !(d2 < 1e12f)) return false;   // (NaN / inf, as LoK sx_near)
    float d = sqrtf(d2);
    if (dist) *dist = d;
    return d <= r + TE_SX_REACH_M;
}
typedef struct { uint64_t at; uint32_t milli; bool used; } TeSxCap;   // one per friend's slot: payouts left x 1000, as of at (ms)
// one shared-EXP payout for a kill of this friend's at now (ms): true = pay it (a refused one takes nothing)
static bool te_sx_cap_take(TeSxCap *c, uint64_t now) {
    const uint32_t full = TE_SX_BURST * 1000u;
    if (!c->used) c->used = true, c->milli = full, c->at = now;
    uint64_t dt = now > c->at ? now - c->at : 0;             // (a clock that went back: nothing comes back)
    if (dt > full / TE_SX_PER_S) dt = full / TE_SX_PER_S;    // (a full refill)
    c->milli += (uint32_t)dt * TE_SX_PER_S, c->at = now;
    if (c->milli > full) c->milli = full;
    if (c->milli < 1000u) return false;
    c->milli -= 1000u;
    return true;
}
