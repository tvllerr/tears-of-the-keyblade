// Sora in TotK (Tears of the Keyblade), co-op far kills (s332 tfirefar): the pure parts of sora_totk_netfarkill.h (no game,
// no net), host-tested by netfire_test.c. LoK's own pure core (sw-a41 runtime/linkpos_farkill.h: FkTab, fk_sync,
// fk_decide / fk_decide2, fk_tried) is used AS-IS; this file only holds what Tears adds around it.
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

// Tears' wait, in PLAYER UPDATES (s333 review 332E S2; was 70 world frames). A Tears ride is a hit in the exe's queue
// (runtime/sora_hit_win.c hit_queue): it lands in the target's next Life job or is dropped once it is more than KEEP_UPDATES = 30
// player updates old (sora_totk_updates(), the same counter the exe stamps the hit with). World frames (TE.frame = world seconds
// x 60) run at a fixed rate, updates at the game's speed: below ~26 fps 70 frames were fewer than 30 updates, so a second kill hit
// could queue while the first could still land. So the glue forces only once the enemy's LAST queued kill hit (the friend's ride,
// a killsync re-send, or our own force) is more than TFK_WAIT_UPD updates old: landed or dropped by then, at any frame rate. That
// gate is both the first wait and the retry wait (LoK's FK_WAIT 20 / FK_RETRY 30 frames still run inside fk_decide, shorter).
#define TFK_HIT_KEEP_UPD 30                     // = runtime/sora_hit_win.c KEEP_UPDATES (the exe drops a hit older than this)
#define TFK_WAIT_UPD (TFK_HIT_KEEP_UPD + 2)     // + 2: our tick and the exe's Life job may run either order in one update
#define TFK_CAND_TTL 300   // frames a kill ride stays a candidate after it was sent (LoK: its queue entry, EDMG_RIDE_TTL 120,
                           // then pending; Tears' ride leaves no entry, so the candidate is ours; killsync re-sends every 3 s)
#define TFK_CAND_MAX 16    // (LoK's ride queue: 16)

// TOTK_SORA_NET_FARKILL's compiled default (s334 tcoopflip3: ON after a REAL forced far kill in a two-copy lab, round fk1:
// B dropped the friend's kill ride (TOTK_SORA_TEST_FKDROP), farkill forced the kill hit 33 updates later at 31.7 m, state 4,
// and the enemy died on B; review 332E S2 (update wait) + S3 (this lab) + 333A S3 (hold) done).
// TOTK_SORA_NET_FARKILL=0 = the driver before (the linkpos_farkill_* names not answered, no ride note, no hold).
#ifndef TFK_DEFAULT
#define TFK_DEFAULT 1
#endif
// the start-time key: unset / empty = TFK_DEFAULT, "0..." = off, anything else = on (the drivers' usual 0|1 rule)
static inline int tfk_on_from(const char *e) { return e && *e ? *e != '0' : TFK_DEFAULT; }
#define TFK_ASK_FRESH 60   // frames an ask holds (LoK exe EXE_ASK_FRESH)
#define TFK_SAID_FORCED 0x8000u   // a bit of FkWatch.said LoK leaves free (its FK_N reasons use bits 0..8): forced, death not counted yet

typedef struct {
    uint64_t actor, ride;   // the enemy, the frame of its last kill ride
    uint32_t id, hid;       // its pool id (sora_totk_hit), its wire id
    int intensity, f40;     // the kill's TotK intensity (1..4, te_intensity'd by te_tick) / LoK element (0..3), for the retry
    uint32_t hit_upd;       // sora_totk_updates() when its last kill hit went to the exe's queue (ride, re-send, or our force)
    uint32_t held_for;      // (glue, log) the hit_upd a re-sent kill was last held for (one line per held hit)
    bool held_said;
    uint32_t stamp;         // (glue) its calc stamp +0x5b4 at the last update, stamp_ok = read then
    bool stamp_ok, life_ok;
    int32_t life;           // (glue) its life at the last update (a drop = a damage call came: LoK's anyd)
} TfkCand;
typedef struct {
    TfkCand c[TFK_CAND_MAX];
    int n;
    uint64_t full;          // rides not noted: table full
} TfkCands;

// a kill ride went to the exe's hit queue (sora_totk_netedmg.h te_tick): a new candidate, or the same enemy's again
static inline int tfk_cand_note(TfkCands *t, uint64_t actor, uint32_t id, uint32_t hid, int intensity, int f40, uint64_t now, uint32_t upd) {
    if (!actor || !hid) return 0;
    int i;
    for (i = 0; i < t->n && !(t->c[i].actor == actor && t->c[i].id == id); i++) {}
    if (i == t->n) {
        if (t->n == TFK_CAND_MAX) {   // (full: the oldest ride goes)
            int o = 0;
            for (int k = 1; k < t->n; k++) if (t->c[k].ride < t->c[o].ride) o = k;
            t->c[o] = t->c[--t->n], t->full++;
            i = t->n;
        }
        memset(&t->c[i], 0, sizeof t->c[i]);
        t->n++;
    } else if (t->c[i].hid != hid) t->c[i].stamp_ok = t->c[i].life_ok = false;   // (another enemy at that address: fresh reads)
    t->c[i].actor = actor, t->c[i].id = id, t->c[i].hid = hid, t->c[i].intensity = intensity, t->c[i].f40 = f40, t->c[i].ride = now;
    t->c[i].hit_upd = upd;
    return 1;
}
// drop the candidates older than TFK_CAND_TTL frames, but (s333 tfirefar3) never while their last kill hit may still land
// (upd - hit_upd <= TFK_WAIT_UPD: the hold needs it; at most 33 updates past the TTL, and it expires before tfk_tick's force
// in the update its wait ends, so the TTL still ends the tries);
// -> how many went
static inline int tfk_cand_expire(TfkCands *t, uint64_t now, uint32_t upd) {
    int k = 0;
    for (int i = 0; i < t->n;)
        if (now >= t->c[i].ride && now - t->c[i].ride > TFK_CAND_TTL && (uint32_t)(upd - t->c[i].hit_upd) > TFK_WAIT_UPD)
            t->c[i] = t->c[--t->n], k++;
        else i++;
    return k;
}
static inline const TfkCand *tfk_cand_find(const TfkCands *t, uint64_t actor, uint32_t hid) {
    for (int i = 0; i < t->n; i++)
        if (t->c[i].actor == actor && t->c[i].hid == hid) return &t->c[i];
    return NULL;
}
// TotK BaseProc state +0x24 -> LoK's wake-guard answer (fk_decide's state: 1 = may be called into). 4 = calc (awake), 5 = asleep:
// Tears wakes it first (sora_totk_wake, s324 VERIFIED), so both count; 0..3 (being made), 6 (paused: another wake, not ours),
// 7..11 (going away) do not (S324_HELPER_WAKE.md 1.1).
static inline int tfk_state_ok(uint32_t state) { return state == 4 || state == 5; }
// the per-actor calc stamp +0x5b4 (written by the first of its 7 job functions each frame it calcs, S324_HELPER_WAKE.md 1.1):
// a change since the last update = it calcs here (LoK's RootAi::calc note). prev 0 = not read yet (no note).
static inline bool tfk_calc_ran(uint32_t prev, uint32_t now_stamp, bool prev_ok) { return prev_ok && now_stamp != prev; }
static inline bool tfk_ask_live(uint64_t ask, uint64_t now) { return ask && now >= ask && now - ask <= TFK_ASK_FRESH; }
// Tears' extra wait before LoK's rule (see TFK_WAIT_UPD): true = still waiting = the last kill hit may still be in the exe's
// queue. Unsigned difference: right across the counter's wrap.
static inline bool tfk_wait(uint32_t hit_upd, uint32_t upd) { return (uint32_t)(upd - hit_upd) <= TFK_WAIT_UPD; }
// (s333 tfirefar3, review 333A S3) the other direction: a kill-only ride (killsync's re-send, every KS_REAPPLY_MS 3 s) for an
// enemy whose last kill hit (ride, re-send or our force) may still be delivered waits in te_tick, by the same gate, so at most
// one kill hit per enemy is ever in the exe's queue (LoK: one queue entry per actor, by construction). Only a candidate (a
// watched kill ride of this ask) holds; an unknown enemy rides as before. -> the candidate's index when it holds, else -1.
static inline int tfk_hold(const TfkCands *t, uint64_t actor, uint32_t id, uint32_t hid, uint32_t upd) {
    for (int i = 0; i < t->n; i++)
        if (t->c[i].actor == actor && t->c[i].id == id && t->c[i].hid == hid) return tfk_wait(t->c[i].hit_upd, upd) ? i : -1;
    return -1;
}
