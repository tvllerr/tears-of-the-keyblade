// PINNED (s321 share7, never edit): sora-totk d9363ce tools/sora/driver/sora_totk_target.h lines 56-226, 253-283, byte
// for byte (the KH2 numbers, Target, tgt_wrap, target_of, target_auto, target_surface, target_lock, target_switch,
// ptya_in_range, ptya_mark_target, ptya_select_t, turn_window_deg, turn_to_lock, turn_to_lock_once, TgtLock,
// lock_auto_tick, lock_press) before they compiled LoK's runtime/sora_target_core.h.
// ---- sora_totk_target.h 56-226
// ---- KH2 numbers (sora.c 2782-2800, their sources). Re-read s320 in D:/KH2Extract/kh2_first/original/03system.bin
// ('pref' at 0x17480): 0x1762c..0x17640 = 300, -435, 50, 60, 0.4, 0.25 (row 0 from 0x175D0); 0x183E8 = 1200, 1500.
#define KH_AUTO_RANGE 300.0f     // plyr AutoLockonRange, cm (03system.bin@0x175D0 row 0)
#define KH_AUTO_MIN_H -435.0f    // plyr AutoLockonMinHeight (KH y down: 435 cm above the part)
#define KH_AUTO_MAX_H 50.0f      // plyr AutoLockonMaxHeight (50 cm below)
#define KH_AUTO_TIME 60.0f       // plyr AutoLockonTime, frames (the hold while a turn_to_lock window runs)
#define KH_AUTO_H_ADJ 0.4f       // plyr AutoLockonHeightAdjust
#define KH_AUTO_INNER 0.25f      // plyr AutoLockonInnerAdjust
#define KH_LOCK_RANGE 1200.0f    // sstm LockOnRange, cm, surface distance from Sora's point (03system.bin@0x183E8)
#define KH_LOCK_RELEASE 1500.0f  // sstm LockOnReleaseRange (03system.bin@0x183EC)
#define KH_SORA_PART_H 70.0f     // Sora's own target part: 70 cm above the feet, radius 55 (re:0x3D7520)
#define KH_SORA_PART_R 55.0f
#define KH_TURN_MIN_DIST 50.0f   // the target turn does nothing within this horizontal distance (re:0x5B532C)
#define KH_TURN_MULT 2.0f        // turn_to_lock rate = param deg * pi/180 * 2 per frame (re:0x5B18EC)
#define KH_TURN_LOCK_DFLT_DEG 15
#define PTYA_LOW_MINUS (1u << 3)   // ptya Flag bits re:0x4027F0
#define PTYA_HIGH_PLUS (1u << 4)
#define TGT_PI 3.14159265358979f

// A target as the selector reads it (re:0x3C9C00 part info): the part's centre relative to Sora's feet (cm, TotK x / z
// horizontal, KH y DOWN), its radius and half-height
typedef struct {
    uint64_t actor;
    uint32_t id;
    float d[2];     // centre - Sora's feet, horizontal (x, z), cm
    float dy;       // centre - Sora's feet, vertical, cm, KH y DOWN (negative = above)
    float hd;       // |d|
    float radius, height;
    int32_t life;
} Target;

static float tgt_wrap(float a) {
    while (a > TGT_PI) a -= 2 * TGT_PI;
    while (a < -TGT_PI) a += 2 * TGT_PI;
    return a;
}

static const Target *target_of(const Target *t, int n, uint64_t actor) {
    for (int i = 0; i < n; i++)
        if (t[i].actor == actor) return &t[i];
    return NULL;
}

// re:0x3BE4B0: parts within `range` of the surface horizontally, the centre from 435 + height above to 50 + height
// below the feet; score = (hd + |dy| x 0.4) x ((1 - cos) x 0.5 x 0.75 + 0.25), lowest wins
static const Target *target_auto(const Target *t, int n, float face, float range) {
    float fx = sinf(face), fz = cosf(face), best_s = 0;
    const Target *best = NULL;
    for (int i = 0; i < n; i++) {
        const Target *e = &t[i];
        if (e->dy < KH_AUTO_MIN_H - e->height || e->dy > KH_AUTO_MAX_H + e->height || e->hd - e->radius > range) continue;
        float cosang = e->hd > 0 ? (e->d[0] * fx + e->d[1] * fz) / e->hd : 1;
        float s = (e->hd + fabsf(e->dy) * KH_AUTO_H_ADJ) * ((1 - cosang) * 0.5f * (1 - KH_AUTO_INNER) + KH_AUTO_INNER);
        if (!best || s < best_s) best = e, best_s = s;
    }
    return best;
}

// |part centre - Sora's point| - radius (re:0x3BDD90): his point = his own part's centre, 70 cm above the feet
static float target_surface(const Target *e) {
    float dy = e->dy + KH_SORA_PART_H;
    return sqrtf(e->hd * e->hd + dy * dy) - e->radius;
}

// re:0x3BEA30: R1 with no target: the part nearest to Sora's point by surface distance within LockOnRange
static const Target *target_lock(const Target *t, int n) {
    const Target *best = NULL;
    float best_d = 0;
    for (int i = 0; i < n; i++) {
        float d = target_surface(&t[i]);
        if (d > KH_LOCK_RANGE) continue;
        if (!best || d < best_d) best = &t[i], best_d = d;
    }
    return best;
}

// re:0x3BD460: the next part around Sora from the current one by the smallest positive angle times the sign, within
// LockOnRange. atan2(x, z) grows to the left of a viewer facing +z with +y up in a right-handed world (as BotW's): a
// right flick = sign -1 (sora.c lockcam_tick; TotK's handedness = BotW's: GUESS, same engine family, checked by the log)
static const Target *target_switch(const Target *t, int n, const Target *cur, float sign) {
    float base = atan2f(cur->d[0], cur->d[1]), best_a = 0;
    const Target *best = NULL;
    for (int i = 0; i < n; i++) {
        if (t[i].actor == cur->actor || target_surface(&t[i]) > KH_LOCK_RANGE) continue;
        float a = tgt_wrap(atan2f(t[i].d[0], t[i].d[1]) - base) * sign;
        if (a > 0 && (!best || a < best_a)) best = &t[i], best_a = a;
    }
    return best;
}

// ---- Type 1 / 2 marks (re:0x4029F0 + re:0x4027F0): Near <= dist < Far, High' < dy <= Low', InnerMin < cos <= InnerMax
static bool ptya_in_range(const KhPtya *e, float dist, float dy, float cosang, float height) {
    float hi = e->high, lo = e->low;
    if (dist < 0) dist = 0;
    if (e->flag & PTYA_JUMP_HIGH) hi -= KH_JUMP_H;   // (re:0x3B5A40; base Sora's jump height, no High Jump yet)
    lo = (e->flag & PTYA_LOW_MINUS) ? lo - height : lo + height;
    hi = (e->flag & PTYA_HIGH_PLUS) ? hi + height : hi - height;
    return !(dist < e->near_ || e->far_ <= dist || lo < dy || dy <= hi || e->inner_max < cosang || cosang <= e->inner_min);
}

typedef bool (*TgtEligible)(const KhPtya *e, uint32_t bits, bool air);
typedef const KhPtya *(*TgtPick)(const bool *marks);

// one target against the entries of one Type: dist = horizontal surface distance, cos off `dir` (capped at 1)
static void ptya_mark_target(bool *marks, int n_ptya, const KhPtya *tab, const Target *t, const float dir[2], int type,
                             uint32_t bits, bool air, TgtEligible eligible) {
    float dist = t->hd - t->radius, cosang = t->hd > 0 ? (t->d[0] * dir[0] + t->d[1] * dir[1]) / t->hd : 0;
    if (dist < 0) dist = 0;
    if (cosang > 1) cosang = 1;
    for (int i = 0; i < n_ptya; i++) {
        const KhPtya *e = &tab[i];
        if (e->type == type && eligible(e, bits, air) && ptya_in_range(e, dist, t->dy, cosang, t->height)) marks[i] = true;
    }
}

// re:0x4028D0 with targets (sora.c ptya_select_t without the wall probe): Type 2 per enemy, Type 1 the block's target
// (lock, or NULL), Type 3 always; the pick + the Id 5 / 9 default as the combo's ptya_select. dir = the facing, or the
// line to the block's target when there is one (TSR 4.1).
#define TGT_PTYA_MAX 64
static const KhPtya *ptya_select_t(int n_ptya, const KhPtya *tab, uint32_t bits, bool air, const Target *t, int n,
                                   const Target *lock, float face, TgtEligible eligible, TgtPick pick) {
    bool marks[TGT_PTYA_MAX];
    memset(marks, 0, sizeof marks);
    if (n_ptya > TGT_PTYA_MAX) n_ptya = TGT_PTYA_MAX;
    float dir[2] = {sinf(face), cosf(face)};
    if (lock && lock->hd > 0) dir[0] = lock->d[0] / lock->hd, dir[1] = lock->d[1] / lock->hd;
    for (int i = 0; i < n; i++) ptya_mark_target(marks, n_ptya, tab, &t[i], dir, PTYA_ENEMY, bits, air, eligible);
    if (lock) ptya_mark_target(marks, n_ptya, tab, lock, dir, PTYA_LOCK, bits, air, eligible);
    for (int i = 0; i < n_ptya; i++)
        if (tab[i].type == PTYA_ALWAYS && eligible(&tab[i], bits, air)) marks[i] = true;
    const KhPtya *e = pick(marks);
    if (!e) {
        for (int i = 0; i < n_ptya; i++)
            if (tab[i].id == (air ? PTYA_ENTRY_AIR : PTYA_ENTRY_GROUND)) { marks[i] = true, e = pick(marks); break; }
    }
    return e;
}

// ---- turn_to_lock (range 28; re:0x3D4B10 -> re:0x3B9F70): each KH frame of the window the facing steps toward the
// line to the target by at most deg * pi/180 * 2; nothing within 50 cm. kh KH frames at once (as sora.c). The window's
// degrees from kh_turn_lock by slot + clock (inclusive end + 1, sora.c). Returns true when a window owned the facing.
static bool turn_window_deg(int slot, float clock, int *deg) {
    bool in = false;
    for (size_t i = 0; i < sizeof kh_turn_lock / sizeof *kh_turn_lock; i++)
        if (kh_turn_lock[i].slot == slot && clock >= kh_turn_lock[i].start && clock <= kh_turn_lock[i].end + 1)
            *deg = kh_turn_lock[i].deg, in = true;
    return in;
}
static bool turn_to_lock(float *face, uint32_t bits, int slot, float clock, float kh, const Target *lock) {
    if (!(bits & RB_TURN_TO_LOCK) || !lock || lock->hd <= KH_TURN_MIN_DIST) return false;
    int deg = KH_TURN_LOCK_DFLT_DEG;
    turn_window_deg(slot, clock, &deg);
    float rate = (float)deg * TGT_PI / 180 * KH_TURN_MULT * kh, d = tgt_wrap(atan2f(lock->d[0], lock->d[1]) - *face);
    *face = tgt_wrap(*face + (d > rate ? rate : d < -rate ? -rate : d));
    return true;
}
// frame trigger 21 turn_to_lockon at frame 0 (A332, param 360 = a full snap): once, by p1 x 2 deg at most. ft = the
// slot's frame triggers {u16 frame, u8 id, u8 n, i16 p1, i16 p2} (sora_motion.bin, as sora.c 129)
static bool turn_to_lock_once(float *face, const uint8_t *ft, int nft, const Target *lock) {
    if (!ft || !lock || lock->hd <= KH_TURN_MIN_DIST) return false;
    for (int i = 0; i < nft; i++) {
        uint16_t fr;
        int16_t p1;
        memcpy(&fr, ft + i * 8, 2), memcpy(&p1, ft + i * 8 + 4, 2);
        if (ft[i * 8 + 2] != 21 || fr != 0 || p1 <= 0) continue;
        float rate = (float)p1 * TGT_PI / 180 * KH_TURN_MULT, d = tgt_wrap(atan2f(lock->d[0], lock->d[1]) - *face);
        *face = tgt_wrap(*face + (d > rate ? rate : d < -rate ? -rate : d));
        return true;
    }
    return false;
}
// ---- sora_totk_target.h 253-283
// ---- the lock block (KH2 actor+0x6B0-ish: target, AutoLockonTime hold, locked)
typedef struct {
    uint64_t actor;   // the block's target (0 none): AUTO, or the lock with `locked`
    uint32_t id;
    float timer;
    bool locked;
} TgtLock;

// re:0x3DD280 + re:0x3DCD70, the AUTO half (sora.c lock_tick without R1): a gone target is dropped; while the hold
// runs the target is kept, else the auto search runs again (a better part replaces it). in_window = a swing's
// turn_to_lock window ran last update (fills the hold). Returns true when the target changed.
static bool lock_auto_tick(TgtLock *L, const Target *t, int n, float kh, bool in_window, float face) {
    const Target *cur = L->actor ? target_of(t, n, L->actor) : NULL;
    uint64_t was = L->actor;
    if (!cur) L->actor = 0, L->timer = 0;
    if (L->locked && (!cur || target_surface(cur) > KH_LOCK_RELEASE)) L->locked = false, L->actor = 0, L->timer = 0, cur = NULL;
    if (L->locked) return false;   // (a lock released here falls through to the auto search, as sora.c lock_tick)
    if (in_window && cur) L->timer = KH_AUTO_TIME;
    if (cur && L->timer > 0) { L->timer -= kh; return false; }
    const Target *p = target_auto(t, n, face, KH_AUTO_RANGE);
    L->actor = p ? p->actor : 0, L->id = p ? p->id : 0;
    if (!p) L->timer = 0;
    return L->actor != was;
}
// R1 (ZL here, Sora's own toggle): locked -> release; else the AUTO target, or with none the nearest part
static const Target *lock_press(TgtLock *L, const Target *t, int n) {
    if (L->locked) { L->locked = false, L->actor = 0, L->timer = 0; return NULL; }
    const Target *cur = L->actor ? target_of(t, n, L->actor) : NULL, *p = cur ? cur : target_lock(t, n);
    if (p) L->actor = p->actor, L->id = p->id, L->locked = true, L->timer = 0;
    return p;
}
