// sora_target_core.h (s321 share7): Legend of Kairi's KH2 target rules, pure (no LOG, no game calls, no globals).
// Shared with Tears of the Keyblade (D:/SoraTotK tools/sora/driver/sora_totk_target.h compiles this file through
// -I $SORA_BOTW_SRC/runtime; recon/s321/S321_HELPER_SHARE7.md). BotW's glue: sora.c (target_of / target_auto /
// target_surface / target_lock / target_switch / ptya_select_t / turn_to_lock / turn_to_lock_once keep their names as
// forwards; lock_reach, lock_tick, lockcam_tick, targets_build and attack_start_t stay there).
// The helper's runtime/sora_target_draft.c, merged session 17: the lock-on block's auto target (re:0x3BE4B0 /
// re:0x3DCD70), the ptya Type 1 / Type 2 range test (re:0x4029F0 / re:0x4027F0), the select with targets (re:0x4028D0 /
// re:0x402D20) and the turn_to_lock turn (range 28, re:0x3D4B10 / re:0x3B9F70). Every rule and its source:
// D:/SoraBotW/recon/TARGET_SELECT_RECON.md (sections cited as TSR x.y). Units: KH cm and KH frames inside, the game's
// (x, z) horizontal axes; the one vertical number is KH2's, y DOWN: dy = -(height above feet).
//   * Target: a target as the selector reads it (re:0x3C9C00 part info)
//   * tgc_of, tgc_auto (re:0x3BE4B0), tgc_surface (re:0x3BDD90), tgc_lock (re:0x3BEA30), tgc_switch (re:0x3BD460)
//   * tgc_in_range + tgc_mark (re:0x4029F0 + re:0x4027F0), tgc_select (re:0x4028D0 + re:0x402D20)
//   * tgc_window_deg + tgc_turn_to_lock (range 28), tgc_turn_once (frame trigger 21 turn_to_lockon, re:0x40DD70)
// State comes in by value / pointer: the facing, the auto range + the air reach (LoK g_air_reach; Tears 0), the jump
// height (LoK F_JUMP_H; Tears KH_JUMP_H), the block's target (or NULL), the wall probe, the playing motion, the ptya
// table + count, the turn_to_lock table + count. Host API: each game defines these before use (static):
//   static float tgc_reach(const Target *e, bool release);               // R1's lock reach, cm of surface (KH2's
//                                         // LockOnRange 1200 / release 1500; LoK: lock_reach, BotW's per type)
//   static bool tgc_eligible(const KhPtya *e, uint32_t bits, bool air);  // a ptya entry may play now (LoK
//                                         // ptya_eligible; Tears tgt_eligible)
// They are called only where the old code called lock_reach / ptya_eligible, in the same order (lock_reach has a cache
// and a log line in LoK).
#pragma once
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include "sora_params.h"       // (KhPtya, KhTurnLock, PTYA_*, RB_*: sorabake's base Sora numbers)
#include "sora_combo_core.h"   // (cbc_index / cbc_pick: the first marked entry, a repeat -> its Sub)

// ------------------------------------------------------------------ KH2 numbers (TSR 1: plyr row 0, P_EX100.mdlx)
// Re-read s320 in D:/KH2Extract/kh2_first/original/03system.bin ('pref' at 0x17480): 0x1762c..0x17640 = 300, -435, 50,
// 60, 0.4, 0.25 (row 0 from 0x175D0); 0x183E8 = 1200, 1500.
#define KH_AUTO_RANGE 300.0f     // plyr AutoLockonRange, cm (03system.bin@0x175D0 row 0)
#define KH_AUTO_MIN_H -435.0f    // plyr AutoLockonMinHeight (KH y down: 435 cm above the part)
#define KH_AUTO_MAX_H 50.0f      // plyr AutoLockonMaxHeight (50 cm below)
#define KH_AUTO_TIME 60.0f       // plyr AutoLockonTime, frames (the hold while a turn_to_lock window runs)
#define KH_AUTO_H_ADJ 0.4f       // plyr AutoLockonHeightAdjust
#define KH_AUTO_INNER 0.25f      // plyr AutoLockonInnerAdjust
#define KH_LOCK_RANGE 1200.0f    // sstm LockOnRange, cm, surface distance from Sora's point (03system.bin@0x183E8)
#define KH_LOCK_RELEASE 1500.0f  // sstm LockOnReleaseRange (03system.bin@0x183EC): a LOCK farther is released
#define KH_SORA_PART_H 70.0f     // Sora's own target part: a sphere 70 cm above the feet, radius 55 (re:0x3D7520)
#define KH_SORA_PART_R 55.0f
#define KH_TURN_MIN_DIST 50.0f   // the target turn does nothing within this horizontal distance (re:0x5B532C)
#define KH_TURN_MULT 2.0f        // turn_to_lock rate = param deg * pi/180 * 2 per frame (re:0x5B18EC)
#define KH_TURN_LOCK_DFLT_DEG 15 // turn_to_lock degrees outside the baked windows (sora_params.h kh_turn_lock: range 28)
#define PTYA_LOW_MINUS (1u << 3)   // ptya Flag bits re:0x4027F0 (sora_params.h has AIR, JUMP_HIGH, FINISHER)
#define PTYA_HIGH_PLUS (1u << 4)
#define TGC_PI 3.14159265358979f

// A target as the selector reads it (re:0x3C9C00 part info): the part's centre relative to Sora's feet, its radius
// and height term (half-height). BotW enemies have one part: linkpos's feet + half the hit cylinder (TSR 4.1).
typedef struct {
    uint64_t actor;
    float d[2];     // centre - Sora's feet, horizontal, cm, the game's (x, z)
    float dy;       // centre - Sora's feet, vertical, cm, KH y DOWN (negative = above)
    float hd;       // |d| horizontal, cm
    float radius, height;  // part radius, half-height, cm
    int32_t life;
    bool big;              // (LoK s88) a big-body cylinder target (radius = the body's)
    bool air;              // (LoK) held in the air by sora_airhold.h (Thunder pop, air hop, blow), not a slide
    bool duel;             // (LoK s275) the duel opponent's stand-in (actor = DU_ACTOR_TAG, no BotW actor: never dereference it)
    uint32_t id;           // (Tears) the enemy's actor id (TotK's sora_totk_enemies); LoK does not use it
} Target;

static float tgc_reach(const Target *e, bool release);
static bool tgc_eligible(const KhPtya *e, uint32_t bits, bool air);

static inline float tgc_wrap(float a) {
    while (a > TGC_PI) a -= 2 * TGC_PI;
    while (a < -TGC_PI) a += 2 * TGC_PI;
    return a;
}

static inline const Target *tgc_of(const Target *t, int n, uint64_t actor) {
    for (int i = 0; i < n; i++)
        if (t[i].actor == actor) return &t[i];
    return NULL;
}

// ------------------------------------------------------------------ the lock-on block (actor+0xDC8), AUTO state only
// re:0x3BE4B0: the auto-target search. Parts within `range` cm of the surface horizontally (+ air_reach for a target
// held in the air) and with the centre from 435 + height above to 50 + height below the feet; score = (hd + |dy| x 0.4)
// x ((1 - cos) x 0.5 x 0.75 + 0.25), lowest wins (straight ahead x0.25, behind x1). TSR 3.1.
static inline const Target *tgc_auto(const Target *t, int n, float face, float range, float air_reach) {
    float fx = sinf(face), fz = cosf(face), best_s = 0;
    const Target *best = NULL;
    for (int i = 0; i < n; i++) {
        const Target *e = &t[i];
        if (e->dy < KH_AUTO_MIN_H - e->height || e->dy > KH_AUTO_MAX_H + e->height ||
            e->hd - e->radius > range + (e->air ? air_reach : 0))
            continue;
        float cosang = e->hd > 0 ? (e->d[0] * fx + e->d[1] * fz) / e->hd : 1;
        float s = (e->hd + fabsf(e->dy) * KH_AUTO_H_ADJ) * ((1 - cosang) * 0.5f * (1 - KH_AUTO_INNER) + KH_AUTO_INNER);
        if (!best || s < best_s) best = e, best_s = s;
    }
    return best;
}

// |part centre - Sora's point| - radius (re:0x3BDD90): his point is his own part's centre, 70 cm above the feet
static inline float tgc_surface(const Target *e) {
    float dy = e->dy + KH_SORA_PART_H;  // (KH y down: the point is at -70)
    return sqrtf(e->hd * e->hd + dy * dy) - e->radius;
}

// re:0x3BEA30: R1 with no target, the part nearest to Sora's point by surface distance within the lock reach
static inline const Target *tgc_lock(const Target *t, int n) {
    const Target *best = NULL;
    float best_d = 0;
    for (int i = 0; i < n; i++) {
        float d = tgc_surface(&t[i]);
        if (d > tgc_reach(&t[i], false)) continue;  // (KH2's large actors have no limit: LoK's BotW reach per type)
        if (!best || d < best_d) best = &t[i], best_d = d;
    }
    return best;
}

// re:0x3BD460 (lockon_kh2.py search_switch): the next part around Sora from the current target by the smallest
// positive angle times the sign, within the lock reach. atan2(x, z) falls to the camera's right (its right is
// (-fz, fx)), so a right flick is sign -1.
static inline const Target *tgc_switch(const Target *t, int n, const Target *cur, float sign) {
    float base = atan2f(cur->d[0], cur->d[1]), best_a = 0;
    const Target *best = NULL;
    for (int i = 0; i < n; i++) {
        if (t[i].actor == cur->actor || tgc_surface(&t[i]) > tgc_reach(&t[i], false)) continue;
        float a = tgc_wrap(atan2f(t[i].d[0], t[i].d[1]) - base) * sign;
        if (a > 0 && (!best || a < best_a)) best = &t[i], best_a = a;
    }
    return best;
}

// ------------------------------------------------------------------ Type 1 / 2 marks (re:0x4029F0 + re:0x4027F0)
// TSR 4.2: Near <= dist < Far, High' < dy <= Low', InnerMin < cos <= InnerMax, the Low / High window widened by the
// target's half-height (narrowed with the LOW_MINUS / HIGH_PLUS flags), High raised by the jump height with JUMP_HIGH.
// far_add: (LoK s66 air reach) Far + far_add (Near is 0 on those entries); jump_h: the jump height in use (re:0x3B5A40:
// High Jump would raise it).
static inline bool tgc_in_range(const KhPtya *e, float dist, float dy, float cosang, float height, float far_add, float jump_h) {
    float hi = e->high, lo = e->low;
    if (e->far_ > 0) dist -= far_add;
    if (dist < 0) dist = 0;
    if (e->flag & PTYA_JUMP_HIGH) hi -= jump_h;
    lo = (e->flag & PTYA_LOW_MINUS) ? lo - height : lo + height;
    hi = (e->flag & PTYA_HIGH_PLUS) ? hi + height : hi - height;
    return !(dist < e->near_ || e->far_ <= dist || lo < dy || dy <= hi || e->inner_max < cosang || cosang <= e->inner_min);
}

// one target against the entries of one Type: dist = horizontal surface distance (>= 0), cos = angle off `dir`
// (the facing, or the line to the block's target when there is one: re:0x4028D0, TSR 4.1), capped at 1. A target
// held in the air reaches air_reach farther for the ground -> air entries (Jump > 0, Near 0).
static inline void tgc_mark(bool *marks, const KhPtya *tab, int n, const Target *t, const float dir[2], int type, uint32_t bits,
                            bool air, float air_reach, float jump_h) {
    float dist = t->hd - t->radius, cosang = t->hd > 0 ? (t->d[0] * dir[0] + t->d[1] * dir[1]) / t->hd : 0;
    if (dist < 0) dist = 0;
    if (cosang > 1) cosang = 1;
    for (int i = 0; i < n; i++) {
        const KhPtya *e = &tab[i];
        float far_add = t->air && !air && e->jump > 0 && e->near_ <= 0 ? air_reach : 0;
        if (e->type == type && tgc_eligible(e, bits, air) && tgc_in_range(e, dist, t->dy, cosang, t->height, far_add, jump_h))
            marks[i] = true;
    }
}

// re:0x4028D0 + re:0x402D20 with targets: Type 2 per targetable enemy (t, nt), Type 1 the block's target (lock, or
// NULL), Type 3 always; the wall entry Id 1 when the forward wall probe hit; then the pick and the Id 5 / 9 default
// (as the combo core's cbc_select). marks = n bools of the caller's (cleared here).
static inline const KhPtya *tgc_select(const KhPtya *tab, int n, bool *marks, const Target *t, int nt, const Target *lock, float face,
                                       bool wall, int motion, uint32_t bits, bool air, float air_reach, float jump_h) {
    memset(marks, 0, (size_t)n * sizeof *marks);
    float dir[2] = {sinf(face), cosf(face)};
    if (lock && lock->hd > 0) dir[0] = lock->d[0] / lock->hd, dir[1] = lock->d[1] / lock->hd;
    for (int i = 0; i < nt; i++) tgc_mark(marks, tab, n, &t[i], dir, PTYA_ENEMY, bits, air, air_reach, jump_h);
    if (lock) tgc_mark(marks, tab, n, lock, dir, PTYA_LOCK, bits, air, air_reach, jump_h);
    for (int i = 0; i < n; i++)
        if (tab[i].type == PTYA_ALWAYS && tgc_eligible(&tab[i], bits, air)) marks[i] = true;
    // re:0x402D20 (PHH combo_kh2.py:450-453): grounded, no ACTION bit 1 / keep_kinetics, not on a platform, the forward
    // wall probe hit -> the wall entry Id 1 is marked, unconditionally (A330 with a 21 cm jump start: up the wall)
    if (wall && !air && !(bits & RB_KEEP_KINETICS)) {
        int w = cbc_index(tab, n, PTYA_ENTRY_WALL);
        if (w >= 0) marks[w] = true;
    }
    const KhPtya *e = cbc_pick(tab, n, marks, motion);
    if (!e) {
        int d = cbc_index(tab, n, air ? PTYA_ENTRY_AIR : PTYA_ENTRY_GROUND);
        if (d >= 0) marks[d] = true, e = cbc_pick(tab, n, marks, motion);
    }
    return e;
}

// ------------------------------------------------------------------ turn_to_lock (range 28; TSR 7)
// The window's degrees from a turn_to_lock table (sorabake: range 28's param, by mset slot) for the playing slot +
// clock (start .. end + 1, the last match wins); true when one matched (deg untouched otherwise).
static inline bool tgc_window_deg(const KhTurnLock *tl, size_t ntl, int slot, float clock, int *deg) {
    bool in = false;
    for (size_t i = 0; i < ntl; i++)
        if (tl[i].slot == slot && clock >= tl[i].start && clock <= tl[i].end + 1) *deg = tl[i].deg, in = true;
    return in;
}

// re:0x3D4B10 -> re:0x3B9F70, every KH frame of the window: the horizontal line from Sora's feet to the block target's
// point; nothing within 50 cm; else the facing steps toward it by at most deg * pi/180 * 2 per frame. Steps `kh`
// frames at once (the game's frame = kh KH frames), as PHH does (kh2ctl.py:959). true when it owned the facing.
static inline bool tgc_turn_to_lock(float *face, uint32_t bits, const KhTurnLock *tl, size_t ntl, int slot, float clock, float kh,
                                    const Target *lock) {
    if (!(bits & RB_TURN_TO_LOCK) || !lock || lock->hd <= KH_TURN_MIN_DIST) return false;
    int deg = KH_TURN_LOCK_DFLT_DEG;
    tgc_window_deg(tl, ntl, slot, clock, &deg);
    float rate = (float)deg * TGC_PI / 180 * KH_TURN_MULT * kh, d = tgc_wrap(atan2f(lock->d[0], lock->d[1]) - *face);
    *face = tgc_wrap(*face + (d > rate ? rate : d < -rate ? -rate : d));
    return true;
}

// Frame trigger 21 turn_to_lockon (re:0x40DD70 -> re:0x3D4AA0; A332 @frame 0, param 360): the same turn once, by
// deg x 2 at most (360 -> a full snap); param 0 would only set the wish yaw (re:0x3B65C0), which has no twin yet.
// ft = the motion's frame triggers {u16 frame, u8 id, u8 n, i16 p1, i16 p2} (sora.c 129). The frame-0 case only (called
// right after the motion starts). true when it turned.
static inline bool tgc_turn_once(float *face, const uint8_t *ft, int nft, const Target *lock) {
    if (!ft || !lock || lock->hd <= KH_TURN_MIN_DIST) return false;
    for (int i = 0; i < nft; i++) {
        uint16_t fr;
        int16_t p1;
        memcpy(&fr, ft + i * 8, 2), memcpy(&p1, ft + i * 8 + 4, 2);
        if (ft[i * 8 + 2] != 21 || fr != 0 || p1 <= 0) continue;
        float rate = (float)p1 * TGC_PI / 180 * KH_TURN_MULT, d = tgc_wrap(atan2f(lock->d[0], lock->d[1]) - *face);
        *face = tgc_wrap(*face + (d > rate ? rate : d < -rate ? -rate : d));
        return true;
    }
    return false;
}
