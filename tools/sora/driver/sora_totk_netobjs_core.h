// Sora in TotK (Tears of the Keyblade), s336 tobjs (Duet D5 feature 5 part A): the pure parts of sora_totk_netobjs.h (no game,
// no net, times come in as ms), host-tested by netobjs_test.c. The room's broken list itself is Legend of Kairi's (sw-a41
// runtime/sora_net_objs_core.h NoWorld: nw_add / nw_find / nw_rotate / nw_clear, no_broke, no_dir_enc), included here as it is.
#pragma once
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "sora_net_objs_core.h"   // (LoK, vendored unedited: NoWorld, NwEnt, NOK_*, no_broke, no_dir_enc)

// TOTK_SORA_NET_OBJS's compiled default: 1 since the s336 two-copy lab PASS (r3: a tree felled on A broke on B; r4: B joined late
// and learned it from A's re-tell; r0 key-off control clean). TOTK_SORA_NET_OBJS=0 = the driver before.
#ifndef TOB_DEFAULT
#define TOB_DEFAULT 1
#endif
// the start-time key: unset / empty = TOB_DEFAULT, "0..." = off, anything else = on (the drivers' usual 0|1 rule)
static inline int tob_on_from(const char *e) { return e && *e ? *e != '0' : TOB_DEFAULT; }

// LoK sora_net_objs.h's numbers, the same here
#define TOB_SCAN_MS 250       // (LoK NO_SCAN_MS) the objects near Link looked at this often
#define TOB_FORGET_MS 5000    // (LoK NO_FORGET_MS) one not listed this long (and still alive) is no longer watched
#define TOB_ENFORCE_MS 1000   // (LoK NO_ENFORCE_MS) one on the room's list still standing here: broken again at most this often
#define TOB_POS_M 5.0f        // (LoK NO_POS_M) his object of an id must stand this near ours (else not it: left alone)
#define TOB_WATCH_N 160       // (LoK NO_NEAR_N) watched breakables / trees / trunks
// Tears' own (no LoK twin: LoK's list is BotW's "drawn" breakables from the exe's opacity hook, 64 + 48 trees)
#define TOB_RADIUS 40.0f      // GUESS: the objects within this of Link are watched / have a friend's break applied
#define TOB_LIST_N 128        // at most this many Life actors from one exe list call (sora_totk_objects, nearest first)

// the u64 placement Hash -> LoK's u32 wire id: lo ^ hi, 0 -> 1, 0 = none (= sora_totk_netedmg_core.h te_fold: the enemies' rule).
// s336 A1 (tools/sora/installer/worldobj.py --collisions, TotK 1.4.3): 0 folded-id collisions among the 44,778 placed
// breakables / trees / trunks / barrels / switches (and 0 placements of one Hash twice), so LoK's 32-bit NET_OBJEV carries them;
// 22 folded ids are shared with a placed actor that is not in the table: the receiver only ever matches table objects (+ 5 m).
// (s336 lab r1: a SPAWNED object, the felled tree's trunk, reads Hash 0xffffffffffffffff = "none", as BotW's HashId 0xFFFFFFFF
// in LoK's no_hid: it folded to 1, was told and broke every spawned trunk in both worlds) 0 and all-ones = none
static inline uint32_t tob_fold(uint64_t h) {
    if (!h || h == ~0ull) return 0;
    uint32_t f = (uint32_t)(h ^ (h >> 32));
    return f ? f : 1;
}
// a world-object table kind (sora_totk_world.h WoRow.kind) -> LoK's wire kind: 'b' breakable and 'k' trunk = NOK_BREAK (a whole
// break), 't' standing tree = NOK_TREE (+ its fall), 0 = never shared ('x' explosive barrel: LoK's barrels are not on its
// breakables list and a blast here would hurt the enemies near it twice; 's' hit switch: never breaks)
static inline int tob_wire_kind(char k) { return k == 'b' || k == 'k' ? NOK_BREAK : k == 't' ? NOK_TREE : 0; }

// ---- the watched objects (LoK NoNear)
typedef struct {
    uint32_t h;              // folded id (0 = a spawned object: no placement Hash, local only as LoK's HashId 0)
    uint64_t full;           // the u64 placement Hash (log)
    uint64_t actor;          // the exe's (actor, id) pair
    uint32_t id;
    char kind;               // the table kind ('b' / 't' / 'k')
    bool seen_now;
    int32_t life;
    float pos[3], link_at[3];   // where it stood / where our Link was when it was last listed
    uint64_t seen_ms, enforce_ms;
    uint64_t gone_ms;        // a tree that went with no fresh trunk at its foot yet: first seen gone (0 = not gone)
    char name[48];
} TobWatch;
// a tree that went is judged once its trunk had time to show up (GUESS: TotK spawns the trunk + stump at the tree's Lumbered
// death, the list may see the tree go one scan before the trunk); LoK judges at once (BotW's lists, same frame)
#define TOB_TREE_WAIT_MS 1500
// a gone watched object: -> 1 = judge now, 0 = wait (a tree with no trunk yet, within TOB_TREE_WAIT_MS of going)
static inline int tob_judge_now(TobWatch *e, bool trunk_at_foot, uint64_t now) {
    if (e->kind != 't' || trunk_at_foot) return 1;
    if (!e->gone_ms) e->gone_ms = now ? now : 1;
    return now - e->gone_ms >= TOB_TREE_WAIT_MS;
}
typedef struct { TobWatch w[TOB_WATCH_N]; int n; } TobWatchList;

static inline float tob_d3(const float a[3], const float b[3]) {
    float x = a[0] - b[0], y = a[1] - b[1], z = a[2] - b[2];
    return sqrtf(x * x + y * y + z * z);
}
static inline TobWatch *tob_by_actor(TobWatchList *L, uint64_t actor, uint32_t id) {
    for (int i = 0; i < L->n; i++)
        if (L->w[i].actor == actor && L->w[i].id == id) return &L->w[i];
    return NULL;
}
// one listed object this scan (LoK no_near_see, without the apply): -> its entry, NULL = the watch list is full
static inline TobWatch *tob_see(TobWatchList *L, uint64_t actor, uint32_t id, uint64_t full, char kind, const float pos[3], int32_t life,
                                const char *name, const float link[3], uint64_t now) {
    TobWatch *e = tob_by_actor(L, actor, id);
    if (!e) {
        if (L->n >= TOB_WATCH_N) return NULL;
        e = &L->w[L->n++];
        memset(e, 0, sizeof *e);
        e->actor = actor, e->id = id, e->full = full, e->h = tob_fold(full);
    } else if (e->full != full) {   // (review336n O1c: the Hash is read each scan; a reused (actor, id) pair = a new object)
        e->full = full, e->h = tob_fold(full), e->enforce_ms = 0, e->gone_ms = 0;
    }
    e->kind = kind, e->seen_now = true, e->life = life, e->seen_ms = now;
    memcpy(e->pos, pos, sizeof e->pos), memcpy(e->link_at, link, sizeof e->link_at);
    size_t k = 0;
    for (; name && name[k] && k < sizeof e->name - 1; k++) e->name[k] = name[k];
    e->name[k] = 0;
    return e;
}

// a gone entry whose id another entry listed this scan still has (LoK keys its near list by HashId: a re-made actor is the
// same object, not a break; review336n O1b)
static inline bool tob_seen_again(const TobWatchList *L, const TobWatch *e) {
    if (!e->h) return false;
    for (int i = 0; i < L->n; i++)
        if (&L->w[i] != e && L->w[i].seen_now && L->w[i].h == e->h) return true;
    return false;
}

// is a friend's break of this object due now (LoK no_near_see + no_apply's first checks)? -> the room-list index to apply,
// -1 = not on the list / not yet (TOB_ENFORCE_MS since the last try), -2 = the same id stands elsewhere here (more than
// TOB_POS_M from where his stood: not it, left alone; LoK's wrong_pos). A due one starts its next TOB_ENFORCE_MS.
static inline int tob_due(TobWatch *e, const NoWorld *w, uint64_t now) {
    if (!e->h) return -1;
    int i = nw_find(w, e->h);
    if (i < 0 || now < e->enforce_ms) return -1;
    e->enforce_ms = now + TOB_ENFORCE_MS;
    if (tob_d3(e->pos, w->e[i].pos) > TOB_POS_M) return -2;
    return i;
}

// a felled tree's fresh trunk at its foot (LoK: a fresh trunk's ROOT END within NO_TRUNK_FOOT of the tree's place). TotK's trunk
// actor stands at the log's middle (GUESS: sora_totk_world.h's chop sweeps -8..+8 m around it), so the test is the tree's foot
// within NO_TRUNK_FOOT + LoK's LOGCHOP_PAD 0.4 m of the trunk's axis line, at most 8 m along it (GUESS); axis not read = the
// trunk's centre within 8 m of the foot (GUESS). fall (x, z) = from the foot to the trunk's centre (the log lies beyond its stump).
#define TOB_TRUNK_LEN 8.0f
#define TOB_TRUNK_PAD 0.4f
static inline bool tob_trunk_at_foot(const float foot[3], const float tpos[3], const float ax[3], bool axok, float fall[2]) {
    float v[3] = {foot[0] - tpos[0], foot[1] - tpos[1], foot[2] - tpos[2]};
    bool at;
    if (axok) {
        float a = v[0] * ax[0] + v[1] * ax[1] + v[2] * ax[2];
        float px = v[0] - a * ax[0], py = v[1] - a * ax[1], pz = v[2] - a * ax[2];
        at = a >= -TOB_TRUNK_LEN && a <= TOB_TRUNK_LEN && sqrtf(px * px + py * py + pz * pz) <= NO_TRUNK_FOOT + TOB_TRUNK_PAD;
    } else
        at = v[0] * v[0] + v[2] * v[2] <= TOB_TRUNK_LEN * TOB_TRUNK_LEN;
    if (at) fall[0] = -v[0], fall[1] = -v[2];
    return at;
}
