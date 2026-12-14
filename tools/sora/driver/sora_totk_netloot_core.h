// Sora in TotK (Tears of the Keyblade), s337 tloot (Duet D5 feature 1, the glue step): the pure parts of sora_totk_netloot.h
// (no game, no net, times come in as ms), host-tested by netloot_test.c. The room's loot list, its wire and every rule that
// decides (who owns a death's drops, the tie, what is plainly the enemy's, a pickup, a map item taken) are Legend of Kairi's
// pure core (sw-a41 runtime/sora_net_loot.h without NET_LOOT_GLUE: LtList, lt_add / lt_take, lt_death_kind, lt_death_match,
// lt_pick, lt_map_*, lt_tie ...), included here as it is.
#pragma once
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "sora_net_loot.h"   // (LoK, vendored unedited: its pure core; the glue part needs NET_LOOT_GLUE, which sora_net.h defines)

// TOTK_SORA_NET_LOOT's compiled default: 1 since the s337 lab of review337b's fixes (r5 key 1: L1 + L2 + no dup removed
// before its copy was made; r6 key 0 control). (0 in f8b3c26a, 1 in 806e2ea0, 0 again for the fixes in 081f8911.)
#ifndef TLT_DEFAULT
#define TLT_DEFAULT 1
#endif
// the start-time key: unset / empty = TLT_DEFAULT, "0..." = off, anything else = on (the drivers' usual 0|1 rule)
static inline int tlt_on_from(const char *e) { return e && *e ? *e != '0' : TLT_DEFAULT; }

// Tears' own numbers (no LoK twin)
#define TLT_ITEMS_N 384       // (LoK LT_ITEMS) actors from one sora_totk_items call (nearest first, within LT_SEEN_R)
#define TLT_ENEMIES_N 128     // (LoK LT_ENEMIES) enemies from one sora_totk_enemies call (within LT_SEEN_R)
#define TLT_ASK_WAIT_MS 15000 // GUESS: a create the exe has not answered in this long is left (said once; the exe keeps one request)
#define TLT_ASK_GIVEUP_MS 20000 // GUESS: a create still pending this long is cancelled (review337b F6; the exe's one slot frees)
// (review337b F2) Weapons are left out: Tears has no read of what an enemy holds (LoK reads its weapon / shield links at actor
// +0xb98 / +0xbb0) nor of Link's hands (LoK never removes what Link holds). So nothing is ever "held by it": a Weapon_ is never
// an enemy's drop here (lt_drop_class(name, false)), never listed, never removed: each player keeps the enemy's weapon (as before).

// the u64 placement Hash -> LoK's u32 wire id: lo ^ hi, 0 -> 1; 0 and all-ones = none (a spawned actor: drops, created copies,
// Link's gear; s336 probe lp2-lp6 + tobjs lab r1) = sora_totk_netobjs_core.h tob_fold / sora_totk_netedmg_core.h te_fold.
// s336 probe coll.py: 0 folded-id collisions among the 63,724 placed item-like actors (Item_, Weapon_, MinusRupee_, fruit).
static inline uint32_t tlt_fold(uint64_t h) {
    if (!h || h == ~0ull) return 0;
    uint32_t f = (uint32_t)(h ^ (h >> 32));
    return f ? f : 1;
}

// (review337b F1, Tears-only guard; LoK removes at once because its look and its copies are sure) our duplicate of a friend's
// kill's drop is removed only when that kill's drop of the same name, from another game, is on the list AND made here
// (LTE_HERE): else it is left unjudged (asked again next look) and stays ours when the death watch ends. Worst case = a
// duplicate, never a loss.
static inline bool tlt_copy_here(const LtList *L, uint32_t src, const char *name, uint8_t me) {
    for (int i = 0; src && name && i < L->n; i++) {
        const LtEnt *e = &L->e[i];
        if (e->w.src == src && e->w.kind == NLK_DROP && lt_gid_origin(e->w.gid) != me && e->state == LTE_HERE && !strcmp(e->w.name, name))
            return true;
    }
    return false;
}

// (review337b F5) LoK's pouch rule: a new item at Link's feet right after a menu is his: JUDGED (a death watch never takes it;
// LTS_OLD alone would hand it to lt_death_match from the next look on, and a friend's kill near by would remove it)
static inline int tlt_seen_pouch(LtSeen *s, int n, uint32_t id, const float p[3], uint64_t first, uint64_t now) {
    int k = lt_seen_add(s, n, id, p, false, first, now);
    s[k].st = LTS_JUDGED;
    return k;
}

// (review337b F6) our one pending create, asked at ask_at: wait, say once that it is slow, or give it up (the exe frees its slot)
enum { TLT_ASK_WAIT = 0, TLT_ASK_SAY = 1, TLT_ASK_GIVEUP = 2 };
static inline int tlt_ask_due(uint64_t ask_at, uint64_t now, bool can_cancel, bool said) {
    uint64_t t = now >= ask_at ? now - ask_at : 0;
    if (can_cancel && t > TLT_ASK_GIVEUP_MS) return TLT_ASK_GIVEUP;
    if (!said && t > TLT_ASK_WAIT_MS) return TLT_ASK_SAY;
    return TLT_ASK_WAIT;
}
// an entry whose copy failed or was given up: asked again in 1 s, gone here after LoK's LT_MAKE_TRIES (it comes back near)
static inline void tlt_ent_retry(LtEnt *e, uint64_t now) {
    e->state = ++e->tries >= LT_MAKE_TRIES ? LTE_GONE : LTE_WAIT;
    e->retry_at = now + 1000;
}

// where our copy goes and its yaw: LoK lt_place_mtx's spot (0.2 m above the place when the wire carries no rotation, 0.02 m
// with one) and the yaw of its rotation (row 0 = (cos, 0, sin) about +Y: sora_item.h sora_item_arg_fill's GUESS layout);
// TotK's create takes a place + a yaw only (sora_totk_actor_create), so a tilted item is made upright
static inline float tlt_place(const NetLootAdd *a, float out[3]) {
    float m[12];
    lt_place_mtx(a, m);
    out[0] = m[3], out[1] = m[7], out[2] = m[11];
    float y = atan2f(m[2], m[0]);
    return isfinite(y) ? y : 0.0f;
}

// Our own items' (and our copies') actors, by gid, kept beside LoK's list: LoK's net_loot_on_load (called by Tears' load hook,
// sora_totk_netedmg.h te_on_load) checks each listed actor with BotW's reads, which find nothing in Tears, so it marks every one
// "to make again". Tears looks again (tlt_sh_get + the exe's alive check) before it asks for a copy: one still here is kept.
#define TLT_SH_N LT_LIST_MAX
typedef struct { uint32_t gid, id; uint64_t actor; } TltSh;
typedef struct { TltSh e[TLT_SH_N]; int n; } TltShadow;
static inline void tlt_sh_set(TltShadow *s, uint32_t gid, uint64_t actor, uint32_t id) {
    if (!gid) return;
    for (int i = 0; i < s->n; i++)
        if (s->e[i].gid == gid) { s->e[i].actor = actor, s->e[i].id = id; return; }
    if (s->n >= TLT_SH_N) s->e[0] = s->e[--s->n];   // (full: the oldest goes; LoK's list is never longer than TLT_SH_N)
    s->e[s->n].gid = gid, s->e[s->n].actor = actor, s->e[s->n].id = id, s->n++;
}
static inline bool tlt_sh_get(const TltShadow *s, uint32_t gid, uint64_t *actor, uint32_t *id) {
    for (int i = 0; gid && i < s->n; i++)
        if (s->e[i].gid == gid && s->e[i].actor) {
            *actor = s->e[i].actor, *id = s->e[i].id;
            return true;
        }
    return false;
}
static inline void tlt_sh_del(TltShadow *s, uint32_t gid) {
    for (int i = 0; gid && i < s->n; i++)
        if (s->e[i].gid == gid) { s->e[i] = s->e[--s->n]; return; }
}
// entries that left LoK's list (taken, expired, forgotten) leave the shadow too
static inline void tlt_sh_prune(TltShadow *s, const LtList *L) {
    for (int i = 0; i < s->n; i++)
        if (lt_find(L, s->e[i].gid) < 0) s->e[i--] = s->e[--s->n];
}
