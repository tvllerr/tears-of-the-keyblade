// Sora in TotK (Tears of the Keyblade), s320 seek: a TEST AID, never for players and never in the launcher.
// Closed-loop steering for scripted fight checks: walks Link to the nearest live enemy and stops in swing range, so a
// fight test stops depending on a timed stick script (open-loop walks drift with two test copies or a busy CPU: Link
// walks into a tree and Sora swings at nothing, s320 main runs 28a / 29a / 34). Included once by sora_totk.c after
// sora_totk_hits.h (it uses its camera import). Game thread only (the enemy list is, runtime/sora_world.h).
//
// How it drives Link: the exe's TEST PAD (runtime/sora_input.h sora_totk_test_stick / sora_totk_test_press, looked up
// with GetProcAddress so the driver still loads on an older exe): a left stick and presses merged into the game's pad
// reads BEFORE the tap and the block, i.e. exactly as the player's own pad. So Sora's combo takes the injected Y from
// its tap, the combo's swing lock zeroes the injected stick as it zeroes a real one, and a button remap that works on
// the tap sees these as the player's presses. Pass --env TOTK_INPUT=none so no real pad adds to it.
//
// Steering (each update): bearing to the target = atan2(dx, dz) (the convention of Link's facing and the camera
// heading, sora_totk_hits.h hits_nav); stick = that bearing relative to the camera's heading, up = camera forward.
// MEASURED (s319 hits run8: stick x -5700 y 32270 turned Link from 179 to -171 deg under a camera heading of 179.3):
// stick LEFT (x < 0) = a POSITIVE relative angle, so x = -sin(rel), y = cos(rel) (xsign -1). A steer check compares
// Link's real path with the wanted one and flips the x sign once if the path is the mirror image (logged).
// Blocked (Link's speed < 0.4 m/s or a climb verb for 0.5 s while pushing, or, farther than 4 m, 2.5 s without getting 0.5 m closer;
// never counted while the stick cannot move him: a swing's lock, a hurt reaction, run sk2): a side-step of
// +45, -45, +90, -90, +135, -135 deg for 1 s each (the next one on the next block; back to +45 after real progress);
// while Link climbs, B every 0.5 s of the side-step lets go of the wall (TotK's B on a wall, GUESS).
// In range (horizontal distance <= TOTK_SORA_TEST_SEEK_STOP, default 1.4 m) the stick lets go; past stop + 0.5 m (1.9)
// = no press, and seek again once no swing plays. MEASURED (s320 seek run sk1, tk_enemy_1201): A300's window hits the
// Soldier Construct at 1.73-2.12 m (run27: 1.28-2.07), A302 missed it at 2.39-2.41 m (it steps back after a hit), so
// presses only within 1.9 m and the approach to 1.4. A short nudge turns Link to the target when he faces > 50 deg away
// (not during a swing).
// TOTK_SORA_TEST_SEEK_SWING=1: in range, the attack button (TOTK_SORA_TEST_SEEK_BTN, default 8 = Y bit 3) every
// TOTK_SORA_TEST_SEEK_PRESS_MS (600) until the target's life is 0 or it leaves the world (a kill), then the next target,
// up to TOTK_SORA_TEST_SEEK_MAX targets (default 1). Without SWING it keeps Link in range of its target (the test's
// own script swings) until the target dies. TOTK_SORA_TEST_SEEK_HEAL=1: Link's life back to max when it falls to a
// third (sora_totk_link_set_life, logged; a Construct killed Link in run sk1 before the kill: the event ends the test).
// Give up: TOTK_SORA_TEST_SEEK_GIVEUP_S (20) s without getting a metre closer before first in range, or (SWING) no kill
// 30 s after first in range.
// Targets: names starting "Enemy_" (the world API's list), life > 0, within TOTK_SORA_TEST_SEEK_RADIUS (100) m on the
// ground plane and 30 m up / down, nearest first, skipping names that contain one of TOTK_SORA_TEST_SEEK_SKIP
// (comma list, default "Keese,BlockMaster": a flyer and the 200-life Flux Construct boss), or only names containing
// TOTK_SORA_TEST_SEEK_NAME when set.
// Waits for free play (world flags 0) with Sora drawn for 1 s first; a menu / event / load pauses it (stick let go).
// Log (one line per state change, prefix "seek:"): start, target (id / name / distance), steer check, blocked +
// side-step, in range, swinging, KILL / lost, give up, done (summary: targets, kills, gave up, presses, side-steps).
// Off (default, TOTK_SORA_TEST_SEEK unset / 0) = no lookup, no call, no line: exactly the driver without it.
#pragma once
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SK_PI 3.14159265358979f
#define SK_MAXE 16
#define SK_DEG (SK_PI / 180.0f)

typedef struct {
    uint64_t actor;
    uint32_t id;
    float pos[3];
    int32_t life, max_life;
    char name[48];
} SkEnemy;

typedef struct {        // one update's view of the world (the driver fills it; the host test fakes it)
    double t;           // world seconds
    bool ok;            // free play and Sora drawn
    float link[3];      // Link's feet
    float hs;           // Link's horizontal speed, m/s
    float face;         // Link's facing, rad (atan2(x, z) convention)
    bool cam_ok;
    float cam;          // camera heading, rad (same convention)
    bool swinging;      // a Sora swing plays
    bool busy;          // the stick cannot move Link now (a swing's lock, a hurt reaction, Link's own hit verb)
    bool climbing;      // Link climbs (his climb verbs): a wall in the way
    int n;
    SkEnemy e[SK_MAXE]; // the enemy list (nearest first or not: the pick measures itself)
} SkIn;

typedef struct {
    bool push;          // a stick this update (else the stick is let go)
    float lx, ly;       // -1..1, up = +y
    bool press;         // tap the attack button now
    bool drop;          // tap B now: let go of a wall Link climbs (TotK's B while climbing, GUESS until a run shows it)
} SkOut;

enum { SK_WAIT, SK_PICK, SK_GO, SK_SIDE, SK_NEAR, SK_DONE };
static const char *const SK_ST[] = {"wait", "pick", "go", "side-step", "in range", "done"};

typedef struct {
    // settings
    int on, swing, max;
    float stop_r, leave_r, radius, max_dy, giveup_s, fight_s, press_s, side_s, xsign;
    char skip[128], only[64];
    // state
    int st;
    double ok_since, tgt_at, near_at, go_at, next_press, blk_since, prog_t, side_end, next_nudge, chk_t, best_t, next_drop;
    float prog_d, side_deg, side_from_d, chk_p[3], best_d;
    int side_i, flips, checked, tsides, tpresses;   // (tsides / tpresses: this target's)
    bool said_none, have_tgt, hit_seen, was_near;
    uint64_t actor;
    uint32_t id;
    int32_t life0;
    char name[48];
    uint64_t gave_actor[8];
    uint32_t gave_id[8];
    int ngave;
    int done_n, targets, kills, gaveup, lost, presses, sides, drops;
} Seek;

#ifndef SK_LOG
#define SK_LOG(...) LOG(__VA_ARGS__)
#endif

static float sk_wrap(float a) {
    while (a > SK_PI) a -= 2 * SK_PI;
    while (a < -SK_PI) a += 2 * SK_PI;
    return a;
}
static float sk_bearing(const float from[3], const float to[3]) { return atan2f(to[0] - from[0], to[2] - from[2]); }
static float sk_hdist(const float a[3], const float b[3]) {
    float dx = b[0] - a[0], dz = b[2] - a[2];
    return sqrtf(dx * dx + dz * dz);
}
// the stick (-1..1) that moves Link along world heading dir under a camera heading cam: rel = dir - cam,
// x = xsign * sin(rel), y = cos(rel), scaled by mag (xsign -1 MEASURED, see the top)
static void sk_stick(float dir, float cam, float xsign, float mag, float *lx, float *ly) {
    float rel = sk_wrap(dir - cam);
    *lx = xsign * sinf(rel) * mag, *ly = cosf(rel) * mag;
}

static void sk_defaults(Seek *s) {
    memset(s, 0, sizeof *s);
    s->max = 1, s->stop_r = 1.4f, s->radius = 100, s->max_dy = 30, s->giveup_s = 20, s->fight_s = 30, s->press_s = 0.6f;
    s->side_s = 1.0f, s->xsign = -1;
    snprintf(s->skip, sizeof s->skip, "Keese,BlockMaster");
    s->leave_r = s->stop_r + 0.5f, s->ok_since = -1, s->blk_since = -1;
}
static bool sk_skipped(const Seek *s, const char *name) {
    if (s->only[0] && !strstr(name, s->only)) return true;
    const char *p = s->skip;
    while (*p) {
        const char *c = strchr(p, ',');
        size_t l = c ? (size_t)(c - p) : strlen(p);
        if (l) {
            char tok[64];
            if (l >= sizeof tok) l = sizeof tok - 1;
            memcpy(tok, p, l), tok[l] = 0;
            if (strstr(name, tok)) return true;
        }
        if (!c) break;
        p = c + 1;
    }
    return false;
}
static int sk_find(const SkIn *in, uint64_t actor, uint32_t id) {
    for (int i = 0; i < in->n; i++)
        if (in->e[i].actor == actor && in->e[i].id == id) return i;
    return -1;
}
// the nearest live enemy (ground plane) within reach, not skipped, not given up on; -1 = none
static int sk_pick(const Seek *s, const SkIn *in) {
    int best = -1;
    float bd = 1e9f;
    for (int i = 0; i < in->n; i++) {
        const SkEnemy *e = &in->e[i];
        if (e->life <= 0 || sk_skipped(s, e->name)) continue;
        if (fabsf(e->pos[1] - in->link[1]) > s->max_dy) continue;
        float d = sk_hdist(in->link, e->pos);
        if (d > s->radius || d >= bd) continue;
        bool gave = false;
        for (int k = 0; k < s->ngave; k++) gave |= s->gave_actor[k] == e->actor && s->gave_id[k] == e->id;
        if (!gave) best = i, bd = d;
    }
    return best;
}

// SWING: the attack press, every press_s while the target is within reach (leave_r)
static void sk_press(Seek *s, const SkIn *in, SkOut *out, const SkEnemy *e, float d) {
    if (!s->swing || d > s->leave_r || in->t < s->next_press) return;
    out->press = true, s->presses++, s->tpresses++, s->next_press = in->t + s->press_s;
    if (s->tpresses == 1)
        SK_LOG("seek: swinging at %s id %u (life %d/%d, %.2f m): attack every %.0f ms", s->name, s->id, e->life, e->max_life, d, s->press_s * 1000);
}
static void sk_go(Seek *s, double t, float d) {
    s->st = SK_GO, s->go_at = t, s->blk_since = -1, s->prog_t = t, s->prog_d = d;
    s->chk_t = t, s->checked = s->checked > 0 ? s->checked : 0;
}
// the target's end (kill / lost / give up): the next one, or done
static void sk_end_target(Seek *s, const SkIn *in, const char *how) {
    s->have_tgt = false, s->done_n++;
    if (s->done_n >= s->max) {
        s->st = SK_DONE;
        SK_LOG("seek: done at world %.2f s (%s): targets %d, kills %d, gave up %d, lost %d, attack presses %d, side-steps %d, B drops %d",
               in->t, how, s->targets, s->kills, s->gaveup, s->lost, s->presses, s->sides, s->drops);
    } else
        s->st = SK_PICK, s->said_none = false;
}
static void sk_give_up(Seek *s, const SkIn *in, const char *why, float d) {
    s->gaveup++;
    if (s->ngave < 8) s->gave_actor[s->ngave] = s->actor, s->gave_id[s->ngave] = s->id, s->ngave++;
    SK_LOG("seek: give up on %s id %u at world %.2f s: %s (%.1f m, %d side-steps, %d attack presses)", s->name, s->id, in->t, why, d,
           s->tsides, s->tpresses);
    sk_end_target(s, in, "gave up");
}

// one update; out = what the pad does now
static void sk_step(Seek *s, const SkIn *in, SkOut *out) {
    memset(out, 0, sizeof *out);
    if (!s->on || s->st == SK_DONE) return;
    double t = in->t;
    if (!in->ok) {
        if (s->st != SK_WAIT) SK_LOG("seek: paused at world %.2f s (%s): not free play or Sora not drawn, stick let go", t, SK_ST[s->st]);
        s->st = SK_WAIT, s->ok_since = -1;
        return;
    }
    if (s->st == SK_WAIT) {
        if (s->ok_since < 0) s->ok_since = t;
        if (t - s->ok_since < 1.0) return;
        int k = s->have_tgt ? sk_find(in, s->actor, s->id) : -1;
        SK_LOG("seek: %s at world %.2f s, Link %.2f %.2f %.2f, %d enemies listed", s->targets ? "resumes" : "starts", t, in->link[0],
               in->link[1], in->link[2], in->n);
        if (k >= 0) sk_go(s, t, sk_hdist(in->link, in->e[k].pos));
        else s->have_tgt = false, s->st = SK_PICK;
    }
    if (s->st == SK_PICK) {
        int i = sk_pick(s, in);
        if (i < 0) {
            if (!s->said_none) SK_LOG("seek: no enemy to seek at world %.2f s (%d listed, radius %.0f m, skip \"%s\"%s%s): waiting", t,
                                      in->n, s->radius, s->skip, s->only[0] ? ", only " : "", s->only);
            s->said_none = true;
            return;
        }
        const SkEnemy *e = &in->e[i];
        s->have_tgt = true, s->actor = e->actor, s->id = e->id, s->life0 = e->life, s->hit_seen = false, s->was_near = false;
        snprintf(s->name, sizeof s->name, "%s", e->name);
        s->tgt_at = t, s->side_i = 0, s->tsides = 0, s->tpresses = 0, s->targets++;
        float d = sk_hdist(in->link, e->pos), b = sk_bearing(in->link, e->pos);
        s->best_d = d, s->best_t = t;
        SK_LOG("seek: target %d: %s id %u at %.1f %.1f %.1f, %.1f m (dy %+.1f), life %d/%d, bearing %.1f deg, %.1f from the camera%s", s->targets,
               e->name, e->id, e->pos[0], e->pos[1], e->pos[2], d, e->pos[1] - in->link[1], e->life, e->max_life, b / SK_DEG,
               in->cam_ok ? sk_wrap(b - in->cam) / SK_DEG : 0.0f, in->cam_ok ? "" : " (no camera)");
        sk_go(s, t, d);
    }
    // the target now
    int k = sk_find(in, s->actor, s->id);
    if (k < 0 || in->e[k].life <= 0) {
        if (k >= 0 || s->hit_seen) {
            s->kills++;
            SK_LOG("seek: KILL %s id %u at world %.2f s (%s), %.1f s after the pick: kills %d", s->name, s->id, t,
                   k >= 0 ? "life 0" : "left the world after a hit", t - s->tgt_at, s->kills);
            sk_end_target(s, in, "kill");
        } else {
            s->lost++;
            SK_LOG("seek: lost %s id %u at world %.2f s: left the enemy list unhit (despawned / out of reach)", s->name, s->id, t);
            sk_end_target(s, in, "lost");
        }
        return;
    }
    const SkEnemy *e = &in->e[k];
    if (e->life < s->life0) s->hit_seen = true;
    float d = sk_hdist(in->link, e->pos), b = sk_bearing(in->link, e->pos);
    if (!in->cam_ok) return;   // (no camera heading: no stick this update)
    if (d < s->best_d - 1.0f) s->best_d = d, s->best_t = t;   // (the give-up clock: a metre closer restarts it)
    if (s->st == SK_GO || s->st == SK_SIDE) {
        if (d <= s->stop_r) {
            s->st = SK_NEAR;
            if (!s->was_near) s->near_at = t, s->was_near = true;
            SK_LOG("seek: in range of %s id %u: %.2f m at world %.2f s (%.1f s after the pick, %d side-steps), Link faces %.0f deg off it",
                   s->name, s->id, d, t, t - s->tgt_at, s->tsides, sk_wrap(b - in->face) / SK_DEG);
        } else if (!s->was_near && t - s->best_t > s->giveup_s) {
            sk_give_up(s, in, "not in range in time (no metre closer)", d);
            return;
        } else if (s->was_near && s->swing && t - s->near_at > s->fight_s) {
            sk_give_up(s, in, "no kill in time", d);
            return;
        }
    }
    if (s->st == SK_GO) {
        if (d < s->prog_d - 0.5f) {
            s->prog_d = d, s->prog_t = t;
            if (s->side_i && d < s->side_from_d - 1.5f) s->side_i = 0;   // (real progress: the next block starts at +45 again)
        }
        if (in->busy) s->blk_since = -1, s->prog_t = t, s->go_at = t;   // (the stick is not his: no block counted)
        else if (in->hs < 0.4f || in->climbing) {   // (a climb = a wall: s320 sk6 climbed a rock for 8 s at ~0 m/s across)
            if (s->blk_since < 0) s->blk_since = t;
        } else
            s->blk_since = -1;
        bool stuck = s->blk_since >= 0 && t - s->blk_since >= 0.5;
        if (t - s->go_at > 0.6 && (stuck || (d > 4 && t - s->prog_t > 2.5))) {
            static const float SIDES[] = {45, -45, 90, -90, 135, -135};
            s->side_deg = SIDES[s->side_i % 6], s->side_i++, s->sides++, s->tsides++, s->side_from_d = d;
            s->st = SK_SIDE, s->side_end = t + s->side_s;
            SK_LOG("seek: blocked at %.2f %.2f %.2f (speed %.2f m/s, %.1f m to go, %s): side-step %+.0f deg for %.1f s", in->link[0], in->link[1],
                   in->link[2], in->hs, d, in->climbing ? "climbing: B to let go" : stuck ? "not moving" : "no progress", s->side_deg, s->side_s);
            s->next_drop = t;
        }
    }
    if (s->st == SK_SIDE && in->climbing && t >= s->next_drop) out->drop = true, s->drops++, s->next_drop = t + 0.5;   // (off the wall)
    if (s->st == SK_SIDE && t >= s->side_end) sk_go(s, t, d);
    if (s->st == SK_GO || s->st == SK_SIDE) {
        float dir = b + (s->st == SK_SIDE ? s->side_deg * SK_DEG : 0);
        // (full stick until 0.6 m before the stop, then 0.6: runs sk3 / sk4, the Construct steps back at ~2.8 m/s after a
        // hit and a lighter push only trailed it at 1.8-1.9 m)
        float mag = d > s->stop_r + 0.6f ? 1.0f : 0.6f;
        out->push = true;
        sk_stick(dir, in->cam, s->xsign, mag, &out->lx, &out->ly);
        sk_press(s, in, out, e, d);   // (SWING: also while chasing, once within reach)
        // steer check (GO, 0.5 s windows while Link really moves): his path against the wanted heading; the mirror image
        // = the x sign is wrong: flipped once
        if (s->st != SK_GO || in->hs < 1.0f) s->chk_t = t, memcpy(s->chk_p, in->link, sizeof s->chk_p);
        else if (t - s->chk_t >= 0.5) {
            float mv[3] = {in->link[0], in->link[1], in->link[2]};
            if (s->checked < 1 && sk_hdist(s->chk_p, mv) > 0.3f) {
                float mh = sk_bearing(s->chk_p, mv), rel = sk_wrap(dir - in->cam);
                float err = sk_wrap(mh - dir), errm = sk_wrap(mh - (in->cam - rel));
                if (fabsf(rel) > 25 * SK_DEG && fabsf(err) > 60 * SK_DEG && fabsf(errm) < 30 * SK_DEG && !s->flips) {
                    s->xsign = -s->xsign, s->flips++;
                    SK_LOG("seek: steer check: wanted %.0f deg, Link went %.0f (the mirror image, %.0f off): stick x sign flipped to %+.0f",
                           dir / SK_DEG, mh / SK_DEG, err / SK_DEG, s->xsign);
                } else if (fabsf(err) < 30 * SK_DEG && fabsf(rel) > 10 * SK_DEG) {
                    s->checked = 1;
                    SK_LOG("seek: steer check ok: wanted %.0f deg (%.0f from the camera), Link went %.0f", dir / SK_DEG, rel / SK_DEG, mh / SK_DEG);
                }
            }
            s->chk_t = t, memcpy(s->chk_p, mv, sizeof s->chk_p);
        }
        return;
    }
    if (s->st == SK_NEAR) {
        if (d > s->leave_r) {
            if (in->busy) return;   // (no press out of reach; the swing / hurt plays out, then the approach)
            SK_LOG("seek: %s id %u out of range again (%.2f m) at world %.2f s: seeking", s->name, s->id, d, t);
            sk_go(s, t, d);
            return;
        }
        if (s->swing && t - s->near_at > s->fight_s) {
            sk_give_up(s, in, "no kill in time", d);
            return;
        }
        float fe = sk_wrap(b - in->face);
        if (!in->swinging && fabsf(fe) > 50 * SK_DEG && t >= s->next_nudge) {   // (turn Link to it: a short light push)
            out->push = true, s->next_nudge = t + 0.25;
            sk_stick(b, in->cam, s->xsign, 0.3f, &out->lx, &out->ly);
        }
        sk_press(s, in, out, e, d);
    }
}

#ifndef SORA_SEEK_HOST
// ---- the driver part (sora_totk.c: seek_init with the other inits, seek_tick each update, seek_rest without a world)
static Seek SK;
static void (*g_sk_stick)(int32_t lx, int32_t ly, int reads);
static void (*g_sk_press)(uint64_t mask, int reads);
// (s323 worldobj, sora_totk_world.h with TOTK_SORA_TEST_SEEK_OBJ=1; NULL = the enemies) the targets' list
static int (*g_sk_list)(SoraTotkEnemy *out, int max, float radius);
static uint64_t g_sk_btn = 1ull << 3;   // Y
// (s322 cust) TOTK_SORA_TEST_SEEK_SEQ="<mask>[:<ms>],...": the k-th press in range is seq[k % n]'s buttons and the next one
// comes <ms> later (default press_ms) in place of TOTK_SORA_TEST_SEEK_BTN every press_ms (e.g. "8,2" = Y, Square in turn;
// "0x4:150,8:350,2" = jump, air swing, Square). Unset = exactly as before.
#define SK_SEQ_MAX 16
static uint64_t g_sk_seq[SK_SEQ_MAX];
static float g_sk_seq_s[SK_SEQ_MAX];
static int g_sk_nseq, g_sk_iseq;
static bool g_sk_pushed;
static int g_sk_heal, g_sk_heals;   // (TOTK_SORA_TEST_SEEK_HEAL)
static int g_sk_trace;              // (TOTK_SORA_TEST_SEEK_TRACE=1: a line every 0.5 s)
#define SK_STICK_READS 6   // (the game reads the pad ~2x per update: lapses ~3 updates after the driver stops)
#define SK_PRESS_READS 4   // (a tap: sora_input.h, 4 reads for a press the game takes)

// (s324 t013b, TEST AID) TOTK_SORA_TEST_SEEK_TBOX=1: the target = the nearest treasure chest (exe sora_totk_tbox_near, the
// read chestanim uses), so a run walks Link to a chest and taps TOTK_SORA_TEST_SEEK_BTN at it (1 = Switch A = TotK's open).
// Life 1 = never a kill: it ends by the give-up / fight timer. Unset = exactly as before.
// TOTK_SORA_TEST_SEEK_TBOX_AT=x,y,z: only the chest within 3 m of that point (from a romfs Banc read); while the nearest
// chest is another one (or that one is not loaded yet) the target is that point itself, same id, so the walk goes on.
static float (*g_sk_tbox)(float *, char *, int);
static bool g_sk_tbox_at_on, g_sk_climb;
static float g_sk_tbox_at[3];
static int sk_tbox_list(SoraTotkEnemy *l, int max, float radius) {
    char tn[48] = "";
    float tp[3] = {0, 0, 0}, d = g_sk_tbox ? g_sk_tbox(tp, tn, sizeof tn) : -1;
    if (max >= 1 && g_sk_tbox_at_on) {
        float dx = tp[0] - g_sk_tbox_at[0], dy = tp[1] - g_sk_tbox_at[1], dz = tp[2] - g_sk_tbox_at[2];
        if (!(d >= 0 && dx * dx + dy * dy + dz * dz <= 9.0f)) {
            memcpy(tp, g_sk_tbox_at, sizeof tp), d = 0;
            snprintf(tn, sizeof tn, "TBox (the TBOX_AT point)");
        }
    }
    if (max < 1 || !(d >= 0 && d <= radius)) return 0;
    memset(l, 0, sizeof *l);
    l->actor = 1, l->id = 1, l->state = 4, l->dist = d, l->life = 1, l->max_life = 1;
    memcpy(l->pos, tp, sizeof l->pos);
    snprintf(l->name, sizeof l->name, "%s", tn);
    return 1;
}

static void seek_init(void) {
    sk_defaults(&SK);
    const char *e = sora_totk_cfg("TOTK_SORA_TEST_SEEK");
    if (!(e && *e == '1')) return;   // (off: nothing looked up, nothing logged)
    if ((e = sora_totk_cfg("TOTK_SORA_TEST_SEEK_TBOX")) && *e == '1') {
        g_sk_tbox = (float (*)(float *, char *, int))(void *)GetProcAddress(GetModuleHandleW(NULL), "sora_totk_tbox_near");
        if (g_sk_tbox) g_sk_list = sk_tbox_list;
        if ((e = sora_totk_cfg("TOTK_SORA_TEST_SEEK_TBOX_AT")) && *e)
            g_sk_tbox_at_on = sscanf(e, "%f,%f,%f", &g_sk_tbox_at[0], &g_sk_tbox_at[1], &g_sk_tbox_at[2]) == 3;
        LOG("seek: TEST AID target = the nearest treasure chest (TOTK_SORA_TEST_SEEK_TBOX=1): exe sora_totk_tbox_near %s%s",
            g_sk_tbox ? "found" : "MISSING: enemies as before", g_sk_tbox_at_on ? ", only the chest at TOTK_SORA_TEST_SEEK_TBOX_AT" : "");
    }
    if ((e = sora_totk_cfg("TOTK_SORA_TEST_SEEK_MAXDY")) && *e) SK.max_dy = (float)atof(e);
    // (s324 t013b) TOTK_SORA_TEST_SEEK_CLIMB=1: a climb is not a block (Link keeps pushing up a ledge instead of letting go)
    if ((e = sora_totk_cfg("TOTK_SORA_TEST_SEEK_CLIMB")) && *e) g_sk_climb = *e == '1';
    if ((e = sora_totk_cfg("TOTK_SORA_TEST_SEEK_SWING")) && *e) SK.swing = *e == '1';
    if ((e = sora_totk_cfg("TOTK_SORA_TEST_SEEK_MAX")) && *e) SK.max = atoi(e) > 0 ? atoi(e) : 1;
    if ((e = sora_totk_cfg("TOTK_SORA_TEST_SEEK_STOP")) && *e) SK.stop_r = (float)atof(e), SK.leave_r = SK.stop_r + 0.5f;
    if ((e = sora_totk_cfg("TOTK_SORA_TEST_SEEK_RADIUS")) && *e) SK.radius = (float)atof(e);
    if ((e = sora_totk_cfg("TOTK_SORA_TEST_SEEK_GIVEUP_S")) && *e) SK.giveup_s = (float)atof(e);
    if ((e = sora_totk_cfg("TOTK_SORA_TEST_SEEK_PRESS_MS")) && *e) SK.press_s = (float)atof(e) / 1000.0f;
    if ((e = sora_totk_cfg("TOTK_SORA_TEST_SEEK_XSIGN")) && *e) SK.xsign = atof(e) < 0 ? -1.0f : 1.0f;
    if ((e = sora_totk_cfg("TOTK_SORA_TEST_SEEK_SKIP"))) snprintf(SK.skip, sizeof SK.skip, "%s", e);
    if ((e = sora_totk_cfg("TOTK_SORA_TEST_SEEK_NAME")) && *e) snprintf(SK.only, sizeof SK.only, "%s", e);
    if ((e = sora_totk_cfg("TOTK_SORA_TEST_SEEK_BTN")) && *e) g_sk_btn = strtoull(e, NULL, 0) & 0xffff;
    if ((e = sora_totk_cfg("TOTK_SORA_TEST_SEEK_SEQ")) && *e) {   // (s322 cust)
        for (const char *q = e; *q && g_sk_nseq < SK_SEQ_MAX;) {
            char *end;
            g_sk_seq[g_sk_nseq] = strtoull(q, &end, 0) & 0xffff;
            g_sk_seq_s[g_sk_nseq] = *end == ':' ? (float)strtod(end + 1, &end) / 1000.0f : -1;
            g_sk_nseq++;
            q = *end == ',' ? end + 1 : end;
            if (*end != ',') break;
        }
        SK_LOG("seek: TEST AID press sequence (TOTK_SORA_TEST_SEEK_SEQ=%s): %d step(s)", e, g_sk_nseq);
    }
    if ((e = sora_totk_cfg("TOTK_SORA_TEST_SEEK_HEAL")) && *e) g_sk_heal = *e == '1';
    if ((e = sora_totk_cfg("TOTK_SORA_TEST_SEEK_TRACE")) && *e) g_sk_trace = *e == '1';
    HMODULE exe = GetModuleHandleW(NULL);
    g_sk_stick = (void (*)(int32_t, int32_t, int))(void *)GetProcAddress(exe, "sora_totk_test_stick");
    g_sk_press = (void (*)(uint64_t, int))(void *)GetProcAddress(exe, "sora_totk_test_press");
    if (!g_sk_stick || !g_sk_press) {
        LOG("seek: TEST AID asked (TOTK_SORA_TEST_SEEK=1) but this totk.exe has no sora_totk_test_stick / _press: seek OFF");
        return;
    }
    SK.on = 1;
    LOG("seek: TEST AID ON (never for players): walk to the nearest enemy, stop at %.1f m, %s, max %d target(s), give up after %.0f s, "
        "radius %.0f m, skip \"%s\"%s%s, stick x sign %+.0f, attack button %#llx%s", SK.stop_r,
        SK.swing ? "then attack until it dies (SWING=1)" : "no attack (SWING=0)", SK.max, SK.giveup_s, SK.radius, SK.skip,
        SK.only[0] ? ", only " : "", SK.only, SK.xsign, (unsigned long long)g_sk_btn, g_sk_heal ? ", Link healed at a third (HEAL=1)" : "");
}
static void seek_release(void) {
    if (g_sk_pushed && g_sk_stick) g_sk_stick(0, 0, 0);
    g_sk_pushed = false;
}
static void seek_rest(void) {   // (no world: a load / the title) the stick let go, the target kept for a resume
    if (!SK.on) return;
    seek_release();
    if (SK.st != SK_DONE && SK.st != SK_WAIT) SK_LOG("seek: no world: waiting (%s)", SK_ST[SK.st]), SK.st = SK_WAIT;
    SK.ok_since = -1;
}
static void seek_tick(const float p[3], unsigned wf, double t, bool sora_shown, int verb) {
    if (!SK.on) return;
    static SkIn in;
    memset(&in, 0, sizeof in);
    in.t = t, in.ok = wf == 0 && sora_shown, in.hs = V.hs, in.swinging = A.special != SP_NONE;
    in.busy = in.swinging || HU.on || verb_hurt(verb) || (g_pad_ok && (g_pad.blocked & PAD_LSTICK));
    in.climbing = verb_phase(verb) == PH_CLIMB;
    if (g_sk_climb && in.climbing) in.climbing = false, in.hs = in.hs < 1.0f ? 1.0f : in.hs;   // (TOTK_SORA_TEST_SEEK_CLIMB=1)
    memcpy(in.link, p, sizeof in.link);
    if (!sora_totk_link_face(&in.face)) in.face = S.face;
    double eye[3], tg[3];
    float fov;
    in.cam_ok = sora_totk_camera(eye, tg, &fov) != 0;
    if (in.cam_ok) in.cam = (float)atan2(tg[0] - eye[0], tg[2] - eye[2]);
    if (SK.st != SK_DONE && in.ok) {
        SoraTotkEnemy l[SK_MAXE];
        int n = g_sk_list ? g_sk_list(l, SK_MAXE, SK.radius + 20) : sora_totk_enemies(l, SK_MAXE, SK.radius + 20);
        for (int i = 0; i < n; i++) {
            SkEnemy *e = &in.e[in.n++];
            e->actor = l[i].actor, e->id = l[i].id, e->life = l[i].life, e->max_life = l[i].max_life;
            memcpy(e->pos, l[i].pos, sizeof e->pos);
            snprintf(e->name, sizeof e->name, "%s", l[i].name);
        }
    }
    SkOut o;
    sk_step(&SK, &in, &o);
    if (o.push) {
        g_sk_stick((int32_t)lroundf(o.lx * 32767), (int32_t)lroundf(o.ly * 32767), SK_STICK_READS);
        g_sk_pushed = true;
    } else
        seek_release();
    if (o.press && g_sk_nseq) {   // (s322 cust: the press sequence)
        int k = g_sk_iseq++ % g_sk_nseq;
        g_sk_press(g_sk_seq[k], SK_PRESS_READS);
        if (g_sk_seq_s[k] >= 0) SK.next_press = t + g_sk_seq_s[k];
    } else if (o.press) g_sk_press(g_sk_btn, SK_PRESS_READS);
    else if (o.drop) g_sk_press(1ull << 1, SK_PRESS_READS);   // (B)
    static double next_trace;
    if (g_sk_trace && t >= next_trace && SK.st != SK_DONE) {
        next_trace = t + 0.5;
        int k = SK.have_tgt ? sk_find(&in, SK.actor, SK.id) : -1;
        SK_LOG("seek trace %.2f s: %s, Link %.2f %.2f %.2f speed %.2f, face %.0f, camera %.0f, target %s %.2f m bearing %.0f life %d%s, "
               "stick %s %.2f %.2f%s%s%s", t, SK_ST[SK.st], p[0], p[1], p[2], in.hs, in.face / SK_DEG, in.cam / SK_DEG, k >= 0 ? "at" : "-",
               k >= 0 ? sk_hdist(p, in.e[k].pos) : 0.0f, k >= 0 ? sk_bearing(p, in.e[k].pos) / SK_DEG : 0.0f, k >= 0 ? in.e[k].life : -1,
               in.busy ? ", busy" : "", o.push ? "on" : "off", o.lx, o.ly, o.press ? ", press" : "", in.climbing ? ", climbing" : "",
               o.drop ? ", B" : "");
    }
    int32_t life = -1, mx = -1;
    if (g_sk_heal && in.ok && SK.st != SK_DONE && sora_totk_link_life(&life, &mx) == 1 && life > 0 && mx > 0 && life * 3 <= mx) {
        int r = sora_totk_link_set_life(mx);
        g_sk_heals++;
        SK_LOG("seek: test heal %d at world %.2f s: Link's life %d -> %d / %d (sora_totk_link_set_life: %d)", g_sk_heals, t, life, mx, mx, r);
    }
}
static void seek_unload(void) {
    if (!SK.on) return;
    seek_release();
    if (g_sk_press) g_sk_press(0, 0);
}
#endif
