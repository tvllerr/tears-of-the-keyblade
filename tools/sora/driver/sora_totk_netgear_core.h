// Sora in TotK (Tears of the Keyblade), s337 tgear: the pure parts of "a friend's held TotK weapon drawn on his Sora" (Duet D5
// feature 5 part B; LoK sora_net_gear.h + sora_net_gear_draw.h). No game, no socket, no exe: host-tested by netgear_test.c.
// The glue is sora_totk_netgear.h; the wire is LoK's NET_GEAR (vendored sora_net_gear.h / _core.h, AS-IS).
//   tng_want        LoK ngd_pick's rule: the weapon to draw for a friend this update (NULL = his hand as before)
//   tng_grip_world  his grip bone in the world from his posed bones (the exe's sora_draw_bone_world math, runtime/sora_draw_win.c)
//   tng_decide      the per-friend actor's next step (one actor per friend, one create request at a time in the exe)
//   tng_servo       the velocity that keeps the actor's BODY on its hold point (s337 B1: GUESS route, see the glue's header)
// LoK draws the weapon with its own renderer from a model baked at install; Tears makes TotK's own weapon actor by name and
// moves its model onto his grip (exe runtime/sora_attach.h SORA_ATTACH_WORLD): only the wire + LoK's rules are reused here.
#pragma once
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define TNG_SLOT0 12           // the exe's attach slots 12..14 (runtime/sora_attach.h SORA_ATTACH_SLOTS 16): one per friend
#define TNG_FRIENDS 3          // NET_MAX_PEERS (LoK sora_net_peer.h)
#define TNG_NAME_MAX 31        // NET_GEAR_NAME_MAX
#define TNG_RETRY_MS 1000      // a create the exe could not take now / a deleted actor: the next create no sooner
#define TNG_BAD_N 3            // (review337c B3) this many guard / far deletes of a friend's actor within TNG_BAD_WIN_MS ...
#define TNG_BAD_WIN_MS 10000
#define TNG_BAD_WAIT_MS 30000  // ... = no create for this long (his Keyblade) or until he moved TNG_BAD_MOVE_M (a low ceiling: the
#define TNG_BAD_MOVE_M 10.0f   //     held body pressed down next to Link, or a hold point inside rock: no create + delete loop)
#define TNG_GRACE_MS 1500      // not wanted this long (sheathed / left / hidden / far) = deleted; shorter = kept, its model hidden.
                               // s337 r2 MEASURED: his Sora is hidden for single updates when a snapshot is late (244 re-shows in
                               // 3 min on one PC): deleting at once made + deleted the actor 57 times
#define TNG_FAIL_MS 10000      // a create the game refused / failed: tried again this much later
#define TNG_MAX_FAILS 5        // ... and given up for that name after this many (one line)
#define TNG_MAX_LOST 2         // made ones of a name the game removed by itself: given up for that name after this many
#define TNG_HOLD_UP 6.0f       // the body is kept this far above the higher of his feet and Link's: out of Link's reach (s337 B1
                               // MEASURED: held 0.7 m from Link it WAS picked up by one A press; GUESS: 6 m up never is, see B1)
#define TNG_GUARD_M 2.5f       // Link this near the body anyway (a glide, a climb): deleted at once, before he can take it
#define TNG_SERVO_K 8.0f       // velocity = (hold - body) x this (1/s) ...
#define TNG_SERVO_MAX 30.0f    // ... clamped to this (m/s)
#define TNG_FAR_M 25.0f        // a body this far from its hold point (a warp, a fall): deleted, made again at the point

enum { TNG_NONE = 0, TNG_ASK = 1, TNG_HAVE = 2 };
enum { TNG_DO_NOTHING = 0, TNG_DO_CREATE, TNG_DO_DELETE, TNG_DO_KEEP };

typedef struct {
    int st;                         // TNG_NONE / TNG_ASK (the exe's one request is ours, for this friend) / TNG_HAVE
    char name[TNG_NAME_MAX + 1];    // the actor asked for / held
    uint64_t actor;                 // TNG_HAVE: the actor + its pool id
    uint32_t id;
    uint64_t retry_at;              // no create before this (ms)
    uint64_t want_at;               // the last update he wanted <name> (ms; set at the ask too)
    int bad;                        // guard / far deletes since bad_t0 (review337c B3)
    uint64_t bad_t0, quiet_until;   // no create before quiet_until unless he is TNG_BAD_MOVE_M from bad_at
    float bad_at[3];
    int fails;                      // refused / failed creates of <fail_name> in a row
    int lost;                       // made ones of <fail_name> the game removed by itself (no delete of ours)
    char fail_name[TNG_NAME_MAX + 1];
} TngSlot;

// LoK ngd_pick: netgear on there (hand = net_gear_hand: his NET_GEAR list says a melee weapon is in his hand), our key on, his
// body is base Sora (0; Tears has no Roxas 7), and the name is a weapon Sora swings in OUR table (known: gr_wpn found and not
// keyblade-marked). NULL = nothing new: his Keyblade as before. His bone pose frames (LoK ngd_pick: no weapon drawn that frame)
// are NOT here: the actor is kept and only hidden then (tng_hidden_mtx), s337 r2 MEASURED: deleting on them made + deleted it
// 57 times in 2 minutes (Tears draws a friend from streamed bones often).
static inline const char *tng_want(bool key, int body, const char *hand, bool known) {
    if (!key || body != 0 || !hand || !hand[0] || !known) return NULL;
    size_t l = strlen(hand);
    return l <= TNG_NAME_MAX ? hand : NULL;
}

// The grip bone b (the bake's rows: r0 r1 r2 = its axes, r3 = the joint, KH cm, model space; sora_draw_actor_slot_pose) of a body
// drawn at feet facing face (rad, direction (sin, cos) in x, z) at scale (KH cm -> m) -> out (row-major 3x4, columns = the
// bone's axes in the world, unit length; column 3 = its place, metres). Exactly runtime/sora_draw_win.c sora_draw_bone_world.
static inline bool tng_grip_world(const float b[12], const float feet[3], float face, float scale, float out[12]) {
    if (!b || !feet || !out) return false;
    float s = sinf(face), c = cosf(face);
    for (int r = 0; r < 3; r++) {
        float x = b[r * 3], y = b[r * 3 + 1], z = b[r * 3 + 2];
        float wx = c * x + s * z, wy = y, wz = -s * x + c * z, l = sqrtf(wx * wx + wy * wy + wz * wz);
        if (l < 1e-6f) l = 1, wx = (r == 0), wy = (r == 1), wz = (r == 2);
        out[0 * 4 + r] = wx / l, out[1 * 4 + r] = wy / l, out[2 * 4 + r] = wz / l;
    }
    out[3] = feet[0] + (c * b[9] + s * b[11]) * scale, out[7] = feet[1] + b[10] * scale, out[11] = feet[2] + (-s * b[9] + c * b[11]) * scale;
    for (int i = 0; i < 12; i++)
        if (!(out[i] == out[i])) return false;
    return true;
}

// Names never made: the Master Sword. s337 lab r1 MEASURED: a made Weapon_Sword_070_Broken (Decayed Master Sword) was removed
// by the game itself within ~1 s, 9 times out of 9 (its actor's memory then held an apple), while Weapon_Sword_167 stayed 30 s+
// (B1). GUESS: every Weapon_Sword_070* (the whole Master Sword) is the game's one-of-a-kind weapon and does the same.
// His Sora shows the Keyblade for it (today's picture).
static inline bool tng_never(const char *name) {
    return name && !strncmp(name, "Weapon_Sword_070", 16);
}

// A frame his weapon is not drawn (LoK ngd_pick NULL: his bone pose / no grip) while our actor is kept: its model shrunk to
// 1/10000 at <at> (a 0.1 mm sword: nothing on screen; not 0 so no normal turns NaN). GUESS: the model draws nothing visible.
static inline void tng_hidden_mtx(const float at[3], float out[12]) {
    for (int i = 0; i < 12; i++) out[i] = 0;
    out[0] = out[5] = out[10] = 1e-4f;
    out[3] = at[0], out[7] = at[1], out[11] = at[2];
}

// The friend's actor's next step. live = the world runs (no load, Link in the world); req_free = the exe's one create request
// is free (neither ours nor tloot's pending; the exe answers -1 otherwise anyway). A held actor whose weapon is no longer
// wanted (sheathed, another weapon, he left / is hidden / far, our key off) or a load = DELETE; one actor per friend.
static inline int tng_decide(const TngSlot *s, const char *want, bool live, bool req_free, uint64_t now) {
    if (s->st == TNG_HAVE) {
        if (!live) return TNG_DO_DELETE;
        if (want) return strcmp(s->name, want) ? TNG_DO_DELETE : TNG_DO_KEEP;
        return now - s->want_at >= TNG_GRACE_MS ? TNG_DO_DELETE : TNG_DO_KEEP;   // (kept hidden for a short gap)
    }
    if (s->st == TNG_ASK || !live || !want || !req_free || now < s->retry_at) return TNG_DO_NOTHING;
    if (tng_never(want)) return TNG_DO_NOTHING;
    if ((s->fails >= TNG_MAX_FAILS || s->lost >= TNG_MAX_LOST) && !strcmp(s->fail_name, want)) return TNG_DO_NOTHING;   // (given up)
    return TNG_DO_CREATE;
}

// A create of ours came back made: keep it for the friend (he still wants that very name, the world runs) or delete it at once.
static inline bool tng_made_keep(const TngSlot *s, const char *want, bool live, uint64_t now) {
    return s->st == TNG_ASK && live && (want ? !strcmp(s->name, want) : now - s->want_at < TNG_GRACE_MS);
}

// every update: he still wants the very weapon our actor / ask is of
static inline void tng_seen(TngSlot *s, const char *want, uint64_t now) {
    if (want && s->st != TNG_NONE && !strcmp(s->name, want)) s->want_at = now;
}

// A create that did not make an actor (refused at once / failed later): count it per name, the next try later.
static inline void tng_failed(TngSlot *s, const char *name, uint64_t now) {
    if (strcmp(s->fail_name, name)) s->fails = 0, s->lost = 0, snprintf(s->fail_name, sizeof s->fail_name, "%s", name);
    s->fails++;
    s->st = TNG_NONE, s->actor = 0, s->id = 0, s->retry_at = now + TNG_FAIL_MS;
}

// (review337c B3) a guard / far delete: counted; TNG_BAD_N within TNG_BAD_WIN_MS = quiet (true = it starts now)
static inline bool tng_bad(TngSlot *s, const float feet[3], uint64_t now) {
    if (!s->bad || now - s->bad_t0 > TNG_BAD_WIN_MS) s->bad = 0, s->bad_t0 = now;
    if (++s->bad < TNG_BAD_N) return false;
    s->bad = 0, s->quiet_until = now + TNG_BAD_WAIT_MS;
    for (int i = 0; i < 3; i++) s->bad_at[i] = feet[i];
    return true;
}
// quiet: no create (his Keyblade) until the time is up or he moved away from where it looped
static inline bool tng_quiet(const TngSlot *s, const float feet[3], uint64_t now) {
    if (now >= s->quiet_until) return false;
    float d2 = 0;
    for (int i = 0; i < 3; i++) d2 += (feet[i] - s->bad_at[i]) * (feet[i] - s->bad_at[i]);
    return !(d2 >= TNG_BAD_MOVE_M * TNG_BAD_MOVE_M);   // (NaN feet = still quiet)
}

// A made one the game removed by itself: counted per name (TNG_MAX_LOST of a name = given up), the next try later.
static inline void tng_lost(TngSlot *s, uint64_t now) {
    if (strcmp(s->fail_name, s->name)) s->fails = 0, s->lost = 0, snprintf(s->fail_name, sizeof s->fail_name, "%s", s->name);
    s->lost++;
    s->st = TNG_NONE, s->actor = 0, s->id = 0, s->retry_at = now + TNG_FAIL_MS;
}

// The hold point: above the friend's feet, TNG_HOLD_UP over the higher of his feet and Link's (Link standing on a ledge over
// him still cannot reach it).
static inline void tng_hold_point(const float feet[3], const float link[3], float h[3]) {
    float y = feet[1];
    if (link && link[1] == link[1] && link[1] > y) y = link[1];
    h[0] = feet[0], h[1] = y + TNG_HOLD_UP, h[2] = feet[2];
}
// Link within TNG_GUARD_M of the body: it must go now (he could take it)
static inline bool tng_link_near(const float body[3], const float link[3]) {
    if (!link) return false;
    float d2 = 0;
    for (int i = 0; i < 3; i++) d2 += (body[i] - link[i]) * (body[i] - link[i]);
    return d2 < TNG_GUARD_M * TNG_GUARD_M;
}
// The velocity that takes the body to the hold point h (clamped); false = the body is TNG_FAR_M or more away (make it again
// there: a servo would drag it through the world).
static inline bool tng_servo(const float body[3], const float h[3], float v[3]) {
    float l2 = 0, d2 = 0;
    for (int i = 0; i < 3; i++) {
        float d = h[i] - body[i];
        d2 += d * d, v[i] = d * TNG_SERVO_K, l2 += v[i] * v[i];
    }
    if (!(d2 == d2) || d2 >= TNG_FAR_M * TNG_FAR_M) { v[0] = v[1] = v[2] = 0; return false; }
    if (l2 > TNG_SERVO_MAX * TNG_SERVO_MAX) {
        float k = TNG_SERVO_MAX / sqrtf(l2);
        for (int i = 0; i < 3; i++) v[i] *= k;
    }
    return true;
}
