// (s321 share) The pure core of KH2's prize orbs, shared by Legend of Kairi (runtime/sora_orbs.h, the BotW glue) and Tears of
// the Keyblade (D:/SoraTotK tools/sora/driver/sora_totk_orbs.h, the TotK glue, which includes this file from this tree through
// -I $SORA_BOTW_SRC/runtime). Plan: D:/SoraBotW/recon/s321/S321_HELPER_SHARE.md.
// What is here: the kinds and their fx names, the orb record, the xorshift, a kill's tier + orb counts (GUESS tiers, s131),
// the pickup values, the spawn pop, the slot rule and one orb's step (age, reach, pickup, magnet, fall, landing, float).
// No game, no LOG, no fx, no clock, no globals: the caller passes its state (the rng, its settings).
// Host API (each game defines it BEFORE including this file's users run, as a static function):
//   static bool orbc_floor(const Orb *o, float h[3], float n[3]);
//     the floor under a falling orb: true + the hit point h and its normal n. LoK: linkpos_raycast from 0.6 m above to
//     0.6 m below the orb. Tears (no ray bridge yet): the spawn height (h = the orb at y0, n = up).
// Rule (s321): BotW's sora_mod.o must stay the same code (sb/s321/share/objcmp.sh: -g0 objdump of sora.c before / after);
// runtime/test/orbs_test.c checks this core against the pre-s321 LoK code, pinned in the test.
#pragma once
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

enum { ORB_HP, ORB_MP, ORB_DRIVE, ORB_MUNNY, ORB_KINDS };
// fx.bin stand-ins, INVENTED: by colour only (cure sparkle green, blizzard hit blue, thunder hit yellow, keyblade hit spark = munny gold/white)
static const char *const ORB_FX[ORB_KINDS] = {"cure_sparkle", "blizzard_hit", "thunder_hit", "hit"};
static const char *const ORB_NAME[ORB_KINDS] = {"HP", "MP", "Drive", "munny"};
#define ORB_MAX 28
static const char *const ORB_PFX[ORB_KINDS] = {"prize_hp", "prize_mp", "prize_drive", "prize_munny"};  // (s131 prize) KH2's own orb, fx.bin from tools_s131p/prizefx.py
#define ORB_FXMAX 10  // orbs with a live fx at once (the exe has 32 fx slots shared with spells; s132 review: 12 -> 10, the prize orbs LOOP)
#define ORB_FXBUSY 24  // (s132 review) no NEW looping prize orb while this many fx slots are live (a Drive change = 12+ loops): spells keep room
#define ORB_MUNNY_CAP 999999  // KH2's munny cap

typedef struct {
    bool used, landed;
    int kind, big;       // big: 0 small, 1 big (munny: the amount is in .amt)
    int amt;
    float pos[3], vel[3], t, y0, sp;  // t = age s, y0 = spawn height (landing fallback), sp = magnet speed m/s
    float fxp[3];
    int fx, fxk;         // fx handle; frames since respawn
    int fxm;             // (s132 review) 1 = fx is the looping prize orb, 0 = a stand-in (orbmodel switched live -> respawn)
    uint32_t fxg;        // the fx slot's generation / serial when this orb spawned it (the slot is still ours)
} Orb;

static bool orbc_floor(const Orb *o, float h[3], float n[3]);  // (host API, see above)

static float orbc_rnd(uint32_t *rng) {  // 0..1 (xorshift; LoK's seed 0x9E3779B1)
    *rng ^= *rng << 13, *rng ^= *rng >> 17, *rng ^= *rng << 5;
    return (float)(*rng & 0xFFFFFF) / 16777216.0f;
}
static int orbc_munny_clamp(int m) { return m < 0 ? 0 : m > ORB_MUNNY_CAP ? ORB_MUNNY_CAP : m; }

// a kill's tier: a boss (flags 1) or KH HP % > 150 = 2, > 100 = 1, else 0
static int orbc_tier(int pct, int flags) { return (flags & 1) || pct > 150 ? 2 : pct > 100 ? 1 : 0; }
// the kill's orb counts before Jackpot (GUESS tiers: przt counts are not decoded per enemy); the rolls in this order: HP (only
// with hp_drop), MP. Drive = the old dg_kill points (2 small = 2 / 2 big = 6 / 4 big = 12); munny only with a munny mode
static void orbc_counts(uint32_t *rng, int tier, int hp_drop, int munny_mode, int n[ORB_KINDS]) {
    static const int DRV_N[3] = {2, 2, 4};
    static const int HP_PCT[3] = {60, 80, 100}, HP_N[3] = {1, 1, 2};
    static const int MP_PCT[3] = {50, 70, 100}, MP_N[3] = {1, 1, 2};
    static const int MUN_N[3] = {1, 2, 3};
    n[ORB_HP] = n[ORB_MP] = n[ORB_MUNNY] = 0, n[ORB_DRIVE] = DRV_N[tier];
    if (hp_drop && orbc_rnd(rng) * 100.0f < (float)HP_PCT[tier]) n[ORB_HP] = HP_N[tier];
    if (orbc_rnd(rng) * 100.0f < (float)MP_PCT[tier]) n[ORB_MP] = MP_N[tier];
    if (munny_mode) n[ORB_MUNNY] = MUN_N[tier];
}
static int orbc_big(int kind, int tier) {  // HP / MP / Drive: small at tier 0, else big; munny: the tier
    static const int BIG[3] = {0, 1, 1};
    return kind == ORB_MUNNY ? tier : BIG[tier];
}
static int orbc_munny_amt(uint32_t *rng, int tier) {  // a munny orb's amount: 5..9 / 10..19 / 25..49
    static const int LO[3] = {5, 10, 25}, SPAN[3] = {5, 10, 25};
    return LO[tier] + (int)(orbc_rnd(rng) * (float)SPAN[tier]);
}
// pickup values: HP quarter hearts (small 1, big 3: GUESS, the Drive orbs' 1 : 3 ratio), MP (small 6, big 18 of KH2's 100:
// GUESS), Drive points (small 1, big 3: VERIFIED, status_kh2 PRIZE kinds 7 / 8); pct = the game's value scale (orbhp / orbmp)
static int orbc_hp_q(int big, int pct) { return ((big ? 3 : 1) * pct + 50) / 100; }
static int orbc_mp_v(int big, int pct) { return ((big ? 18 : 6) * pct + 50) / 100; }
static float orbc_drive_pts(int big) { return big ? 3.0f : 1.0f; }

// a new orb at a kill's point: a small pop (GUESS)
static void orbc_spawn_at(uint32_t *rng, Orb *o, int kind, int big, int amt, const float at[3]) {
    memset(o, 0, sizeof *o);
    o->used = true, o->kind = kind, o->big = big, o->amt = amt, o->fx = -1;
    float a = orbc_rnd(rng) * 2.0f * 3.14159265358979f, sp = 1.2f + orbc_rnd(rng) * 2.2f;  // GUESS: a small pop
    o->pos[0] = at[0], o->pos[1] = at[1] + 0.7f, o->pos[2] = at[2];
    o->vel[0] = sinf(a) * sp, o->vel[1] = 4.0f + orbc_rnd(rng) * 2.0f, o->vel[2] = cosf(a) * sp;
    o->y0 = at[1];
}
// the slot for a new orb in o[ORB_MAX]: a free one, else the oldest non-Drive orb, else the oldest (a used one comes back:
// the caller pays its Drive and ends its fx)
static Orb *orbc_slot_pick(Orb *o) {
    for (int i = 0; i < ORB_MAX; i++) if (!o[i].used) return &o[i];
    Orb *old = NULL;
    for (int i = 0; i < ORB_MAX; i++) if (o[i].kind != ORB_DRIVE && (!old || o[i].t > old->t)) old = &o[i];
    if (!old) {
        old = &o[0];
        for (int i = 1; i < ORB_MAX; i++) if (o[i].t > old->t) old = &o[i];
    }
    return old;
}

// one orb's step of dt s. tgt = Sora's chest (feet + 0.8 m), mag = the magnet radius m, life_s = seconds before the 3 s blink.
// Returns ORBC_KEEP, ORBC_GONE (too far: *toofar = true, GUESS 150 m; or expired: life + 3 s), ORBC_PICK (within 0.9 m from
// 0.35 s: GUESS); *dist = to tgt. The caller pays a far orb's Drive, ends its fx and frees it.
enum { ORBC_KEEP, ORBC_GONE, ORBC_PICK };
static int orbc_step(Orb *o, const float tgt[3], float mag, float dt, int life_s, float *dist, bool *toofar) {
    o->t += dt;
    float dx = tgt[0] - o->pos[0], dy = tgt[1] - o->pos[1], dz = tgt[2] - o->pos[2], d = sqrtf(dx * dx + dy * dy + dz * dz);
    *dist = d;
    if (d > 150.0f || o->t > (float)life_s + 3.0f) {  // too far (GUESS 150 u) / expired (GUESS 15 s + 3 s blink)
        *toofar = d > 150.0f;
        return ORBC_GONE;
    }
    if (d < 0.9f && o->t > 0.35f) return ORBC_PICK;  // picked up (GUESS: 0.9 m, not before 0.35 s)
    if (o->landed || o->t > 0.6f) {
        if (d < mag && o->t > 0.5f) {  // the magnet: faster the closer GUESS
            o->sp += 22.0f * dt;
            float k = o->sp * dt / (d > 0.01f ? d : 0.01f);
            if (k > 1.0f) k = 1.0f;
            o->pos[0] += dx * k, o->pos[1] += dy * k, o->pos[2] += dz * k;
            o->landed = false, o->vel[0] = o->vel[1] = o->vel[2] = 0;
            return ORBC_KEEP;
        } else o->sp = 0;
    }
    if (!o->landed) {
        o->vel[1] -= 14.0f * dt;  // GUESS gravity
        o->pos[0] += o->vel[0] * dt, o->pos[1] += o->vel[1] * dt, o->pos[2] += o->vel[2] * dt;
        if (o->vel[1] < 0) {
            float h[3] = {0}, n[3] = {0};
            if (orbc_floor(o, h, n) && n[1] > 0.3f && h[1] + 0.3f >= o->pos[1] - 0.05f) o->pos[1] = h[1] + 0.3f, o->landed = true;
            else if (o->t > 2.0f && o->pos[1] < o->y0 + 0.3f) o->pos[1] = o->y0 + 0.3f, o->landed = true;  // no floor ray (water / thin air): the spawn height
            if (o->landed) o->vel[0] = o->vel[1] = o->vel[2] = 0;
        }
    } else {  // landed: a gentle float
        o->pos[1] += sinf(o->t * 3.0f) * 0.15f * dt;
    }
    return ORBC_KEEP;
}
