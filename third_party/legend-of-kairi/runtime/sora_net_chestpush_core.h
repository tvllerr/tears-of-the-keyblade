// sora_net_chestpush_core.h (s311 chestpush): the pure parts of three live keys (host test runtime/test/maglife_test.c).
// The user's 3-player hand test (s311dk logs, pc + copy2 + Steam Deck): the Deck held an iron crate (Obj_BreakBoxIron
// 0xa888e8d3) and then a treasure chest (TBox_Field_Iron 0x6260c604) with Magnesis; copy2's Sora ended under the ground.
//
// netrecbudget 0|1 (default 0): which of a friend's kind-1 records are taken in his stream.
//   Why: no_rec_take (sora_net_objs_core.h, s298 review 3 S2) lets a record move at most NO_REC_MAX_M * dt / NO_REC_STEP_MS
//   from his last record that passed, dt = OUR receive time since that one. `now` is ONE GetTickCount64 per mod frame for every
//   packet drained that frame, so a second record of the same object in one frame has dt 0 = 0 m allowed = refused unless the
//   object stood still. A receiver slower than his 20 Hz sends gets 2+ records a frame: s311dk pc ran 4-7 fps (41-75 mod
//   frames / 10 s) and refused 397 of the crate's records (165 taken, 70 %), copy2 13-25 fps refused 252 (414 taken, 37 %).
//   The follow then saw his place jump by several records at once ("his biggest step 6.55 m", "ours moved at most 6.542 m in
//   a frame", 35 jumps warped on pc; copy2 5.18 m / 5.602 m / 6 warps). It is NOT the netmagbodycm 100 cm check (that one only
//   picks warp vs velocity for a gap we follow; it refuses nothing).
//   Now (key 1): a budget in metres per stream, refilled at NO_REC_MAX_M per NO_REC_STEP_MS of our clock (the same 200 m/s),
//   capped at NO_REC_MAX_M, spent by each record that passes. Bunched records pass while their steps fit the budget; the
//   review's bound stays: whatever arrives, the object walks at most NO_REC_MAX_M + 200 m/s x time (100 records in one ms
//   cannot walk it 1 km: 10 m at most). A stream's first record = within NO_FAR of our copy, as before.
//
// netmagjump 0|1 (default 0): a friend's Magnesis-HELD object we follow (non-breakable through its body: chests, metal rocks,
//   iron boards; and with netmagbody a breakable) whose gap to his place is over netmagbodycm in one frame:
//   - far from our Link: one warp (the netmagbody rule, now also for non-breakables: before, objs_body_to took ANY gap in one
//     physics step: a 3.24 m gap = ~97 m/s for that step, GUESS 1/30 s)
//   - near our Link (NCP_NEAR_M flat of its place or his): NO warp (a warp that lands inside our Link is resolved by
//     depenetration: the magbody core's fix311lab finding) and no huge velocity: driven through its body to a point
//     netmagbodycm toward his place (NCP_STEP), the next frame goes on from there.
//   Key 0 = the calls of today (non-breakable: objs_body_to to his place whatever the gap; breakable: nmg_pick's warp).
//
// netmagsink 0|1 (default 0), netmagsinkcm <cm> (15): while a friend's Magnesis-held object we follow is near our Link (and
//   NCP_AFTER_MS after), every NCP_RAY_MS one ground ray straight down through our Link from NCP_RAY_UP above his feet
//   (linkpos_raycast: static ground layers only, no loose objects, no water: the crate he holds or rides is not seen). A hit
//   with an upward normal more than netmagsinkcm ABOVE his feet = he was pushed under the ground skin: he is put back on it
//   (linkpos_move, straight up, + NCP_PUT_UP). At most NCP_MAX_LIFTS per contact, NCP_LIFT_GAP_MS apart.
//   Why: s311dk copy2: "our Link pushed 0.01 m out of Deck's Magnesis Obj_BreakBoxIron 0xa888e8d3 (46 pushes)", walk-off at
//   y 171.623 under a 171.777 floor (16.7 cm), then 171.254 and 171.035 with floor ray NO HIT, "swim latch on", Link state
//   0x410, and stuck at -700.6 171.2 1549.7 (the water volume under this patch, pond level ~171.1: sora_gotosafe_core.h s307)
//   for the rest of the run, the chest swing included. The ray starts NCP_RAY_UP (1 m) above his feet: under any ceiling he
//   can stand under (GUESS: Link ~1.7 m), so a roof or a bridge over him is never taken for the ground.
// Units: BotW u (= m). The numbers are GUESSES (made keys where it matters) until a lab round says otherwise.
#pragma once
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include "sora_net_objs_core.h"

// ---- netrecbudget ----
typedef struct { float m; uint64_t at; } NcpBudget;  // metres left in his stream, our clock of the last refill (0 = none)
// -> true = take his record (same meaning as no_rec_take); key 0 = no_rec_take itself (today)
static inline bool ncp_rec_take(bool key, NoRxNear *s, NcpBudget *b, uint64_t now, const float *ours, const float m[12], bool *in_stream) {
    if (!key) return no_rec_take(s, now, ours, m, in_stream);
    bool stream = s->at && now >= s->at && now - s->at <= NO_GAP_MS;
    if (in_stream) *in_stream = stream;
    bool ok;
    if (!stream) {
        ok = ours && no_rec_within(ours, m, NO_FAR);
        if (ok) b->m = NO_REC_MAX_M, b->at = now;  // (a new stream: a full budget)
    } else {
        uint64_t dt = b->at && now > b->at ? now - b->at : 0;
        float add = dt >= (uint64_t)NO_REC_STEP_MS * 64 ? NO_REC_MAX_M : NO_REC_MAX_M * (float)dt / (float)NO_REC_STEP_MS;
        b->m += add;
        if (!(b->m <= NO_REC_MAX_M)) b->m = NO_REC_MAX_M;  // (NaN too)
        if (b->m < 0) b->m = 0;
        if (now > b->at) b->at = now;
        float dx = m[3] - s->p[0], dy = m[7] - s->p[1], dz = m[11] - s->p[2], d = sqrtf(dx * dx + dy * dy + dz * dz);
        ok = d <= b->m;  // (NaN = refused)
        if (ok) b->m -= d;
    }
    if (ok) s->p[0] = m[3], s->p[1] = m[7], s->p[2] = m[11], s->at = now ? now : 1;
    return ok;
}

// ---- netmagjump ----
#define NCP_NEAR_M 3.0f   // flat metres from our Link (its place or his place of it) that count as "near" (GUESS: reach 1.1 + 2)
#define NCP_NEAR_DY 4.0f  // and within this up / down of his feet
enum { NCP_BODY = 0, NCP_WARP = 1, NCP_STEP = 2 };
static inline bool ncp_near1(const float L[3], const float p[3]) {
    float dx = p[0] - L[0], dz = p[2] - L[2], dy = p[1] - L[1];
    return dx * dx + dz * dz <= NCP_NEAR_M * NCP_NEAR_M && fabsf(dy) <= NCP_NEAR_DY;  // (NaN = not near)
}
// near our Link: its place (cur, NULL = unknown) or his place of it (his)
static inline bool ncp_near(const float *L, const float *cur, const float his[3]) {
    if (!L) return false;
    return (cur && ncp_near1(L, cur)) || ncp_near1(L, his);
}
// one frame of a friend's Magnesis-held object we follow whose drive would be a jump (gap over jump_m, or NaN):
// key 0 = what today does (`today`: NCP_BODY for a non-breakable, NCP_WARP for a breakable's jump)
static inline int ncp_jump_pick(bool key, int today, float gap, float jump_m, bool near_link) {
    if (!key) return today;
    if (gap <= jump_m) return NCP_BODY;              // (not a jump)
    if (!(gap == gap)) return near_link ? NCP_BODY : NCP_WARP;  // (ours unreadable: no step to cut; a warp far away, else his place)
    return near_link ? NCP_STEP : NCP_WARP;
}
// the step's target: his rotation, the translation jump_m from cur toward his place (cur / his row-major 3x4)
static inline void ncp_step_to(const float cur[12], const float his[12], float jump_m, float out[12]) {
    for (int i = 0; i < 12; i++) out[i] = his[i];
    float dx = his[3] - cur[3], dy = his[7] - cur[7], dz = his[11] - cur[11], d = sqrtf(dx * dx + dy * dy + dz * dz);
    if (!(d > jump_m) || !(jump_m >= 0)) return;  // (already within: his place)
    float k = jump_m / d;
    out[3] = cur[3] + dx * k, out[7] = cur[7] + dy * k, out[11] = cur[11] + dz * k;
}

// ---- netmagsink ----
#define NCP_SINK_CM_DEF 15
#define NCP_SINK_CM_MIN 5
#define NCP_SINK_CM_MAX 90
#define NCP_RAY_UP 1.0f       // the ray starts this far above his feet (under any ceiling he stands under: GUESS)
#define NCP_RAY_DOWN 0.3f     // and ends this far under them
#define NCP_SINK_NY 0.7f      // the hit's normal y at least this (ground, not a wall)
#define NCP_PUT_UP 0.05f      // put back this far over the hit
#define NCP_AFTER_MS 2000u    // after the object was last nearby: still watched this long
#define NCP_RAY_MS 100u       // one ray this often while watched
#define NCP_LIFT_GAP_MS 300u  // lifts at least this far apart
#define NCP_MAX_LIFTS 8       // lifts in one contact, then no more until the contact is over (one line)
typedef struct { uint64_t near_until, next_ray; int lifts; bool capped; } NcpSink;
static inline int ncp_sink_cm(int cm) { return cm < NCP_SINK_CM_MIN ? NCP_SINK_CM_MIN : cm > NCP_SINK_CM_MAX ? NCP_SINK_CM_MAX : cm; }
// once a frame: near = a friend's Magnesis-held object we follow is near our Link now. -> true = cast the ray this frame
static inline bool ncp_sink_due(NcpSink *s, uint64_t now, bool nearby) {
    if (nearby) s->near_until = now + NCP_AFTER_MS;
    if (!s->near_until || now >= s->near_until) {  // (no contact: a new one starts with a fresh count)
        s->near_until = 0, s->lifts = 0, s->capped = false;
        return false;
    }
    if (s->lifts >= NCP_MAX_LIFTS) return false;
    if (now < s->next_ray) return false;
    s->next_ray = now + NCP_RAY_MS;
    return true;
}
// the ray's answer (hit, its y, its normal y) under feet L -> metres to lift him (0 = none: not under the ground)
static inline float ncp_sink_lift(const float L[3], bool hit, float hit_y, float ny, int sink_cm) {
    if (!hit || !(ny >= NCP_SINK_NY)) return 0;
    float under = hit_y - L[1];
    if (!(under >= (float)ncp_sink_cm(sink_cm) * 0.01f) || under > NCP_RAY_UP + 0.01f) return 0;
    return under + NCP_PUT_UP;
}
// a lift was done now -> true = that was the last one allowed in this contact (say it once)
static inline bool ncp_sink_lifted(NcpSink *s, uint64_t now) {
    s->lifts++, s->next_ray = now + NCP_LIFT_GAP_MS;
    if (s->lifts >= NCP_MAX_LIFTS && !s->capped) return s->capped = true;
    return false;
}
