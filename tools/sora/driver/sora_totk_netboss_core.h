// Sora in TotK (Tears of the Keyblade), s325 tcoopboss: the pure parts of the co-op bosses (sora_totk_netboss.h): the
// NET_BOSS packet bodies (pack / unpack / size + range check), the brain's target pick (the nearest player who can be
// hit) and the puppet's motion clock between two owner states. No game, no net, no clock: host-tested by netboss_test.c.
// NEW (no Legend of Kairi answer): LoK has no co-op Heartless / bosses at all (sw-a41 runtime/sora_heartless.h: party_mp_live
// = none spawn, every one removed). The model is LoK's enemy sync (runtime/sora_net_esync.h: an owner runs the brain, the
// others draw a puppet from its samples, hits on you stay local), on the Heartless core's own act / motion state
// (runtime/sora_heartless_core.h HlObj) instead of TotK's verbs. Design: D:/SoraBotW/recon/s325/S325_HELPER_TCOOPBOSS.md.
//
// The packet: LoK's header (sora_net_proto.h net_hdr: "SN", NET_VERSION, type, player, u16 seq; NET_HDR = 7 bytes) with the
// type TNB_NET_BOSS, then one of these bodies (little-endian; f32 = IEEE, |x| <= 1e6 and finite or the packet is refused):
//   op 1 STATE  (owner -> everyone, TNB_STATE_MS = 20 Hz while its boss is out), 62 bytes:
//     [0] op [1..2] boss id [3] kind (HL_*) [4..5] flags (TNBF_*) [6] act (HLA_*) [7] KH level [8..9] motion slot (i16)
//     [10..11] clock x10 [12..13] blend-from slot (i16) [14..15] its clock x10 [16] blend frames [17] alpha x255
//     [18..29] feet (3 x f32, KH cm, TotK world) [30..31] yaw (LoK net_yaw_enc) [32..33] root y (i16 cm) [34..37] HP (i32)
//     [38..41] max HP (i32) [42] the player its brain chases (0xff = none) [43..44] motion speed x1000 (0 = 1)
//     [45..46] shockwave age x10 (i16, < 0 = none) [47..58] its centre (3 x f32 cm) [59..60] loop start x10 [61] state count
//   op 2 HIT    (a friend -> the owner: his blade / spell hit on the puppet, damage already worked out on his side), 28:
//     [0] op [1..2] boss id [3..6] KH damage (i32, 1..TNB_DMG_MAX) [7] reaction [8] element [9..10] atkp [11..22] from
//     (3 x f32 cm: the hitter's feet) [23] flags (TNBH_FINISH = a combo finisher) [24..25] hit count [26] source (0 blade,
//     1 spell) [27] 0
//   op 3 KILL   (owner -> everyone, the moment its HP reached 0), 17: [0] op [1..2] boss id [3] kind [4] the killer's player
//     id [5..16] where (3 x f32 cm)
//   op 4 GONE   (owner -> everyone: removed without a kill), 4: [0] op [1..2] boss id [3] why (TNBG_*)
//   op 5 PASS   (owner -> one friend: "you run it now", the owner's world is loading), 4: [0] op [1..2] boss id [3] his player id
//   op 6 ROOM   (s327 tcoopboss2; owner -> everyone with each Dark Thorn STATE: its ballroom + call_dark_zako's orbs), 29 + 17 n:
//     [0] op [1..2] boss id [3] flags (TNBR_*) [4] chandelier act (HL_CH_*) [5] the act's phase (o->ph, 0..255)
//     [6..7] chandelier motion slot (i16) [8..9] its clock x10 [10..11] its height over its rest place (i16 cm) [12..13] its yaw
//     [14..25] the room's centre (3 x f32 cm) [26..27] the room's +z yaw [28] n = live orbs (0..TNB_ORBS), then n x 17:
//     [0] orb index (0..TNB_ORBS-1, each once) [1] its phase (1 puddle .. 4 fly) [2..13] where (3 x f32 cm) [14..16] its
//     flight direction (3 x i8, x127)
// Types (s327): STATE + ROOM are samples (the next one replaces a lost one) and go as TNB_NET_BOSSST = 23, which LoK's
// sora_net_udp.h nudp_rel_type sends unreliable (sw-a41 b327-tcoopboss2; a LoK tree without that line sends it reliable =
// slice 1's cost, same packets). HIT / KILL / GONE / PASS are events and stay on TNB_NET_BOSS = 22 (reliable). The receiver
// takes every op on either type.
#pragma once
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#define TNB_NET_BOSS 22   // (LoK's types end at 20 (sora_net_proto.h:29-32); 21 = LoK's NET_ESHP (s326 hpscale))
#define TNB_NET_BOSSST 23 // (s327 tcoopboss2: the samples STATE / ROOM; LoK's unreliable list names 23)
enum { TNB_STATE = 1, TNB_HIT = 2, TNB_KILL = 3, TNB_GONE = 4, TNB_PASS = 5, TNB_ROOM = 6, TNB_OPS };
#define TNB_ORBS 12       // (= LoK sora_boss_core.h HL_DT_ORBS)
#define TNB_ORB_LEN 17
enum { TNB_STATE_LEN = 62, TNB_HIT_LEN = 28, TNB_KILL_LEN = 17, TNB_GONE_LEN = 4, TNB_PASS_LEN = 4, TNB_ROOM_LEN0 = 29,
       TNB_BODY_MAX = TNB_ROOM_LEN0 + TNB_ORBS * TNB_ORB_LEN };
enum { TNBR_ROOM = 1, TNBR_CHAND = 2 };   // ROOM flags: its ballroom acts are on (dt_room) / with the chandelier (dt_chand)
enum { TNB_ORB_OFF = 0, TNB_ORB_PUDDLE, TNB_ORB_CHARGE, TNB_ORB_RISE, TNB_ORB_FLY };   // (= LoK HL_ORB_*)
#define TNB_CH_MAX 4      // (LoK HL_CH_UP)
enum { TNBF_HIDDEN = 1, TNBF_SHADOW = 2, TNBF_NOCOLL = 4, TNBF_ALOFT = 8, TNBF_NOCONTROL = 16, TNBF_ANGRY = 32, TNBF_LOOP = 64,
       TNBF_ENDED = 128, TNBF_NEWMOT = 256 };
enum { TNBH_FINISH = 1 };
enum { TNBG_REMOVED = 1, TNBG_YIELD = 2, TNBG_LOAD = 3, TNBG_KEY = 4 };
#define TNB_STATE_MS 50        // 20 Hz, LoK ES_SEND_MS
#define TNB_DMG_MAX 99999
#define TNB_HP_MAX 10000000
#define TNB_F_MAX 1e6f         // (LoK NET_F_MAX)

typedef struct {
    uint16_t id;
    uint8_t kind, act, level, blend_n, target, cnt;
    uint16_t flags;
    int16_t slot, from_slot;
    float clock, from_clock, alpha, pos[3], face, root_y, mspeed, shock_t, shock_c[3], lp;
    int32_t hp, hp_max;
} TnbState;
typedef struct {
    uint16_t id, atkp, hseq;
    int32_t dmg;
    uint8_t react, element, flags, src;
    float from[3];
} TnbHit;
typedef struct { uint8_t k, ph; float p[3], d[3]; } TnbOrb;
typedef struct {   // ROOM (s327)
    uint16_t id;
    uint8_t flags, ch_act, ph, n;
    int16_t ch_slot;
    float ch_clock, ch_y, ch_face, center[3], room_yaw;
    TnbOrb orb[TNB_ORBS];
} TnbRoom;
typedef struct {   // KILL / GONE / PASS
    uint8_t op;
    uint16_t id;
    uint8_t a;     // KILL: kind; GONE: why; PASS: the new owner's player id
    uint8_t b;     // KILL: the killer's player id
    float pos[3];  // KILL only
} TnbNote;

static inline void tnb_w16(uint8_t *p, uint16_t v) { p[0] = (uint8_t)v, p[1] = (uint8_t)(v >> 8); }
static inline uint16_t tnb_r16(const uint8_t *p) { return (uint16_t)(p[0] | p[1] << 8); }
static inline void tnb_w32(uint8_t *p, uint32_t v) { for (int i = 0; i < 4; i++) p[i] = (uint8_t)(v >> (8 * i)); }
static inline uint32_t tnb_r32(const uint8_t *p) { return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }
static inline void tnb_wf(uint8_t *p, float f) { uint32_t v; memcpy(&v, &f, 4); tnb_w32(p, v); }
static inline float tnb_rf(const uint8_t *p) { uint32_t v = tnb_r32(p); float f; memcpy(&f, &v, 4); return f; }
static inline bool tnb_fok(float f) { return isfinite(f) && fabsf(f) <= TNB_F_MAX; }
static inline uint16_t tnb_x10(float v) { float t = v * 10.0f + 0.5f; return (uint16_t)(t <= 0 ? 0 : t >= 65535.0f ? 65535 : t); }
static inline int16_t tnb_i16(float v) { float t = roundf(v); return (int16_t)(t <= -32768.0f ? -32768 : t >= 32767.0f ? 32767 : t); }
static inline uint16_t tnb_yaw_enc(float yaw) {   // (= LoK net_yaw_enc)
    double t = fmod((double)yaw, 6.283185307179586);
    if (t < 0) t += 6.283185307179586;
    return (uint16_t)((long)floor(t / 6.283185307179586 * 65536.0 + 0.5) & 0xffff);
}
static inline float tnb_yaw_dec(uint16_t v) { return (float)(v / 65536.0 * 6.283185307179586); }

static inline int tnb_len_of(int op) {   // (ROOM: its length without the orbs; tnb_body_ok adds them)
    return op == TNB_STATE ? TNB_STATE_LEN : op == TNB_HIT ? TNB_HIT_LEN : op == TNB_KILL ? TNB_KILL_LEN : op == TNB_GONE ? TNB_GONE_LEN
         : op == TNB_PASS ? TNB_PASS_LEN : op == TNB_ROOM ? TNB_ROOM_LEN0 : -1;
}
static inline int8_t tnb_i8u(float v) { float t = roundf(v * 127.0f); return (int8_t)(t <= -127.0f ? -127 : t >= 127.0f ? 127 : t); }

// ---- pack (the body only: the caller writes LoK's header in front). Returns the body length, -1 = no room / bad input.
static int tnb_pack_state(uint8_t *b, int cap, const TnbState *s) {
    if (!b || !s || cap < TNB_STATE_LEN) return -1;
    memset(b, 0, TNB_STATE_LEN);
    b[0] = TNB_STATE, tnb_w16(b + 1, s->id), b[3] = s->kind, tnb_w16(b + 4, s->flags), b[6] = s->act, b[7] = s->level;
    tnb_w16(b + 8, (uint16_t)s->slot), tnb_w16(b + 10, tnb_x10(s->clock));
    tnb_w16(b + 12, (uint16_t)s->from_slot), tnb_w16(b + 14, tnb_x10(s->from_clock));
    b[16] = s->blend_n;
    float a = s->alpha * 255.0f + 0.5f;
    b[17] = (uint8_t)(a <= 0 ? 0 : a >= 255 ? 255 : a);
    for (int i = 0; i < 3; i++) tnb_wf(b + 18 + 4 * i, s->pos[i]);
    tnb_w16(b + 30, tnb_yaw_enc(s->face)), tnb_w16(b + 32, (uint16_t)tnb_i16(s->root_y));
    tnb_w32(b + 34, (uint32_t)s->hp), tnb_w32(b + 38, (uint32_t)s->hp_max);
    b[42] = s->target;
    float ms = s->mspeed * 1000.0f + 0.5f;
    tnb_w16(b + 43, (uint16_t)(ms <= 0 ? 0 : ms >= 65535 ? 65535 : ms));
    tnb_w16(b + 45, (uint16_t)tnb_i16(s->shock_t < 0 ? -10.0f : s->shock_t * 10.0f));
    for (int i = 0; i < 3; i++) tnb_wf(b + 47 + 4 * i, s->shock_c[i]);
    tnb_w16(b + 59, tnb_x10(s->lp));
    b[61] = s->cnt;
    return TNB_STATE_LEN;
}
static int tnb_pack_hit(uint8_t *b, int cap, const TnbHit *h) {
    if (!b || !h || cap < TNB_HIT_LEN || h->dmg < 1 || h->dmg > TNB_DMG_MAX) return -1;
    memset(b, 0, TNB_HIT_LEN);
    b[0] = TNB_HIT, tnb_w16(b + 1, h->id), tnb_w32(b + 3, (uint32_t)h->dmg), b[7] = h->react, b[8] = h->element;
    tnb_w16(b + 9, h->atkp);
    for (int i = 0; i < 3; i++) tnb_wf(b + 11 + 4 * i, h->from[i]);
    b[23] = h->flags, tnb_w16(b + 24, h->hseq), b[26] = h->src;
    return TNB_HIT_LEN;
}
// (s327) ROOM: r->n orbs from r->orb[0..n-1]
static int tnb_pack_room(uint8_t *b, int cap, const TnbRoom *r) {
    if (!b || !r || r->n > TNB_ORBS) return -1;
    int len = TNB_ROOM_LEN0 + r->n * TNB_ORB_LEN;
    if (cap < len) return -1;
    memset(b, 0, (size_t)len);
    b[0] = TNB_ROOM, tnb_w16(b + 1, r->id), b[3] = r->flags, b[4] = r->ch_act, b[5] = r->ph;
    tnb_w16(b + 6, (uint16_t)r->ch_slot), tnb_w16(b + 8, tnb_x10(r->ch_clock)), tnb_w16(b + 10, (uint16_t)tnb_i16(r->ch_y));
    tnb_w16(b + 12, tnb_yaw_enc(r->ch_face));
    for (int i = 0; i < 3; i++) tnb_wf(b + 14 + 4 * i, r->center[i]);
    tnb_w16(b + 26, tnb_yaw_enc(r->room_yaw)), b[28] = r->n;
    for (int j = 0; j < r->n; j++) {
        uint8_t *q = b + TNB_ROOM_LEN0 + j * TNB_ORB_LEN;
        const TnbOrb *o = &r->orb[j];
        if (o->k >= TNB_ORBS || o->ph < TNB_ORB_PUDDLE || o->ph > TNB_ORB_FLY) return -1;
        q[0] = o->k, q[1] = o->ph;
        for (int i = 0; i < 3; i++) tnb_wf(q + 2 + 4 * i, o->p[i]), q[14 + i] = (uint8_t)tnb_i8u(o->d[i]);
    }
    return len;
}
static int tnb_pack_note(uint8_t *b, int cap, const TnbNote *n) {
    int len = n ? tnb_len_of(n->op) : -1;
    if (!b || len < 0 || n->op == TNB_STATE || n->op == TNB_HIT || n->op == TNB_ROOM || cap < len) return -1;
    memset(b, 0, (size_t)len);
    b[0] = n->op, tnb_w16(b + 1, n->id), b[3] = n->a;
    if (n->op == TNB_KILL) {
        b[4] = n->b;
        for (int i = 0; i < 3; i++) tnb_wf(b + 5 + 4 * i, n->pos[i]);
    }
    return len;
}

// ---- the receiver's check of a whole body (the op, its exact length, every float finite and in range, HP sane): false =
// the packet is dropped as a whole
static bool tnb_body_ok(const uint8_t *b, int n) {
    if (b && n >= TNB_ROOM_LEN0 && b[0] == TNB_ROOM) {   // (s327) the orb count says the length; each orb once, phase 1..4
        if (b[28] > TNB_ORBS || n != TNB_ROOM_LEN0 + b[28] * TNB_ORB_LEN || b[4] > TNB_CH_MAX) return false;
        for (int i = 0; i < 3; i++) if (!tnb_fok(tnb_rf(b + 14 + 4 * i))) return false;
        unsigned seen = 0;
        for (int j = 0; j < b[28]; j++) {
            const uint8_t *q = b + TNB_ROOM_LEN0 + j * TNB_ORB_LEN;
            if (q[0] >= TNB_ORBS || (seen >> q[0] & 1) || q[1] < TNB_ORB_PUDDLE || q[1] > TNB_ORB_FLY) return false;
            seen |= 1u << q[0];
            for (int i = 0; i < 3; i++) if (!tnb_fok(tnb_rf(q + 2 + 4 * i))) return false;
        }
        return true;
    }
    if (!b || n < 1 || tnb_len_of(b[0]) != n || b[0] == TNB_ROOM) return false;
    if (b[0] == TNB_STATE) {
        for (int i = 0; i < 3; i++) if (!tnb_fok(tnb_rf(b + 18 + 4 * i)) || !tnb_fok(tnb_rf(b + 47 + 4 * i))) return false;
        int32_t hp = (int32_t)tnb_r32(b + 34), mx = (int32_t)tnb_r32(b + 38);
        return mx >= 1 && mx <= TNB_HP_MAX && hp >= 0 && hp <= mx;
    }
    if (b[0] == TNB_HIT) {
        int32_t d = (int32_t)tnb_r32(b + 3);
        for (int i = 0; i < 3; i++) if (!tnb_fok(tnb_rf(b + 11 + 4 * i))) return false;
        return d >= 1 && d <= TNB_DMG_MAX;
    }
    if (b[0] == TNB_KILL) {
        for (int i = 0; i < 3; i++) if (!tnb_fok(tnb_rf(b + 5 + 4 * i))) return false;
    }
    return true;
}
static bool tnb_unpack_state(const uint8_t *b, int n, TnbState *s) {
    if (!tnb_body_ok(b, n) || b[0] != TNB_STATE || !s) return false;
    memset(s, 0, sizeof *s);
    s->id = tnb_r16(b + 1), s->kind = b[3], s->flags = tnb_r16(b + 4), s->act = b[6], s->level = b[7];
    s->slot = (int16_t)tnb_r16(b + 8), s->clock = tnb_r16(b + 10) / 10.0f;
    s->from_slot = (int16_t)tnb_r16(b + 12), s->from_clock = tnb_r16(b + 14) / 10.0f;
    s->blend_n = b[16], s->alpha = b[17] / 255.0f;
    for (int i = 0; i < 3; i++) s->pos[i] = tnb_rf(b + 18 + 4 * i), s->shock_c[i] = tnb_rf(b + 47 + 4 * i);
    s->face = tnb_yaw_dec(tnb_r16(b + 30)), s->root_y = (float)(int16_t)tnb_r16(b + 32);
    s->hp = (int32_t)tnb_r32(b + 34), s->hp_max = (int32_t)tnb_r32(b + 38);
    s->target = b[42], s->mspeed = tnb_r16(b + 43) / 1000.0f;
    int16_t st = (int16_t)tnb_r16(b + 45);
    s->shock_t = st < 0 ? -1.0f : st / 10.0f;
    s->lp = tnb_r16(b + 59) / 10.0f, s->cnt = b[61];
    return true;
}
static bool tnb_unpack_hit(const uint8_t *b, int n, TnbHit *h) {
    if (!tnb_body_ok(b, n) || b[0] != TNB_HIT || !h) return false;
    memset(h, 0, sizeof *h);
    h->id = tnb_r16(b + 1), h->dmg = (int32_t)tnb_r32(b + 3), h->react = b[7], h->element = b[8], h->atkp = tnb_r16(b + 9);
    for (int i = 0; i < 3; i++) h->from[i] = tnb_rf(b + 11 + 4 * i);
    h->flags = b[23], h->hseq = tnb_r16(b + 24), h->src = b[26];
    return true;
}
static bool tnb_unpack_room(const uint8_t *b, int n, TnbRoom *r) {
    if (!tnb_body_ok(b, n) || b[0] != TNB_ROOM || !r) return false;
    memset(r, 0, sizeof *r);
    r->id = tnb_r16(b + 1), r->flags = b[3], r->ch_act = b[4], r->ph = b[5];
    r->ch_slot = (int16_t)tnb_r16(b + 6), r->ch_clock = tnb_r16(b + 8) / 10.0f, r->ch_y = (float)(int16_t)tnb_r16(b + 10);
    r->ch_face = tnb_yaw_dec(tnb_r16(b + 12));
    for (int i = 0; i < 3; i++) r->center[i] = tnb_rf(b + 14 + 4 * i);
    r->room_yaw = tnb_yaw_dec(tnb_r16(b + 26)), r->n = b[28];
    for (int j = 0; j < r->n; j++) {
        const uint8_t *q = b + TNB_ROOM_LEN0 + j * TNB_ORB_LEN;
        r->orb[j].k = q[0], r->orb[j].ph = q[1];
        for (int i = 0; i < 3; i++) r->orb[j].p[i] = tnb_rf(q + 2 + 4 * i), r->orb[j].d[i] = (int8_t)q[14 + i] / 127.0f;
    }
    return true;
}
static bool tnb_unpack_note(const uint8_t *b, int n, TnbNote *o) {
    if (!tnb_body_ok(b, n) || b[0] == TNB_STATE || b[0] == TNB_HIT || b[0] == TNB_ROOM || !o) return false;
    memset(o, 0, sizeof *o);
    o->op = b[0], o->id = tnb_r16(b + 1), o->a = b[3];
    if (o->op == TNB_KILL) {
        o->b = b[4];
        for (int i = 0; i < 3; i++) o->pos[i] = tnb_rf(b + 5 + 4 * i);
    }
    return true;
}

// ---- the owner's brain target: of n players (feet, KH cm) the nearest (flat) one that may be chased (ok[i]: in the
// world, not loading / dead / DOWNED, on this map). -1 = none (the caller keeps its own Sora). GUESS (no KH2 answer: KH2
// is single player): "the nearest" is LoK esync's owner rule, used here for the target.
static int tnb_pick(const float boss[3], const float (*feet)[3], const bool *ok, int n) {
    int best = -1;
    float bd = 0;
    for (int i = 0; i < n; i++) {
        if (!ok[i] || !tnb_fok(feet[i][0]) || !tnb_fok(feet[i][2])) continue;
        float d = hypotf(feet[i][0] - boss[0], feet[i][2] - boss[2]);
        if (best < 0 || d < bd) best = i, bd = d;
    }
    return best;
}

// ---- the puppet's motion clock now: the owner's clock + the frames played here since that state (adv, already x its
// motion speed), on a motion of `frames` frames; a looping one wraps to its loop start lp (as the core's hl_motion_step), a
// one-shot one holds its last frame. frames <= 0 = not known: no limit.
static float tnb_clock(float clock, float adv, float frames, bool loop, float lp) {
    float c = clock + (adv > 0 ? adv : 0);
    if (frames <= 0 || c < frames) return c;
    if (!loop) return frames;
    if (lp < 0 || lp >= frames) lp = 0;
    float span = frames - lp;
    return span > 0 ? lp + fmodf(c - frames, span) : lp;
}
// the shortest turn from a to b, t of the way (0..1)
static float tnb_yaw_lerp(float a, float b, float t) {
    float d = fmodf(b - a, 6.2831853f);
    if (d > 3.14159265f) d -= 6.2831853f;
    if (d < -3.14159265f) d += 6.2831853f;
    return a + d * t;
}
// GUESS look: each update the drawn place goes this part of the way to the owner's newest one (20 Hz states, ~30 fps
// updates: about 100 ms behind, as LoK's ES_INTERP_MS); past TNB_SNAP_CM it jumps (LoK ES_SNAP_M)
#define TNB_FOLLOW 0.35f
#define TNB_SNAP_CM 300.0f
static void tnb_follow(float pos[3], const float to[3]) {
    float dx = to[0] - pos[0], dy = to[1] - pos[1], dz = to[2] - pos[2];
    if (dx * dx + dy * dy + dz * dz > TNB_SNAP_CM * TNB_SNAP_CM) { memcpy(pos, to, 3 * sizeof(float)); return; }
    pos[0] += dx * TNB_FOLLOW, pos[1] += dy * TNB_FOLLOW, pos[2] += dz * TNB_FOLLOW;
}
// boss ids: the spawner's player id in the high byte, his own count below (never 0)
static inline uint16_t tnb_id(uint8_t player, uint8_t serial) { return (uint16_t)(player << 8 | (serial ? serial : 1)); }
// two bosses at once in one room (both spawned before either heard of the other): the smaller id stays, the other goes
static inline bool tnb_keep_mine(uint16_t mine, uint16_t theirs) { return mine < theirs; }
// (s336 tbossid, review J2 #10) an id comes round again: its count is 8 bits and starts again with its spawner's game (a rejoin
// under the same player id: always in a room that seats him again, else 1 in 256). So a STATE's id may name ANOTHER Heartless than
// the one a copy holds under it. Two rules:
// - the same one? The one held here under the id and the STATE's: the same machinery (boss / common Heartless) and the same
//   kind. Not = never ours. A copy that RUNS it (it took it over) asks this BEFORE it hands it back to its spawner
//   (tnb_taker_yields); before s336 the hand-back came first, then the kind test refused every STATE: a puppet no STATE fed,
//   hidden, never timed out (nb_frame's 3 s wants one STATE), in one of the 8 places while that spawner stayed.
static inline bool tnb_same_one(bool my_hl, uint8_t my_kind, bool his_hl, uint8_t his_kind) { return my_hl == his_hl && my_kind == his_kind; }
// - the count of the next spawn here: 1..255 round, never 0 (tnb_id reads 0 as 1: before s336 the 256th and the 257th spawn of a
//   game got the same id), and past every id on this copy's table (used[0..n-1]: the ones it runs AND its puppets), so a spawner
//   who is back and draws his old one as a friend's puppet does not give its id to a new one.
static inline uint8_t tnb_serial_next(uint8_t player, uint8_t serial, const uint16_t *used, int n) {
    for (int tries = 0; tries < 255; tries++) {
        serial = (uint8_t)(serial >= 255 ? 1 : serial + 1);
        bool taken = false;
        for (int i = 0; i < n; i++) taken = taken || used[i] == tnb_id(player, serial);
        if (!taken) break;
    }
    return serial;
}

// ---- (s327 tcoopboss2) the puppet's orbs: the owner's sample + what happened to that orb HERE
// One orb on the puppet this update. samp = the owner's newest phase of orb k (0 = not in his list), now = its phase on our
// object now, last = the phase we put there last update, *spent = it hit THIS copy's Sora (LoK esync: hits on you stay local;
// the hit ended it here, hl_dt_orb_end). A spent orb stays off here until the owner's slot k starts a new orb (puddle) or goes
// off. An orb first seen past its charge (a lost sample / a late puppet) shows its charge for one update, so the glue's
// effect 2 starts (sora_totk_bossroom.h hl_orbs_late starts it on the charge only). Returns the phase to put on the object.
static uint8_t tnb_orb_merge(uint8_t samp, uint8_t now, uint8_t last, bool *spent) {
    if (last >= TNB_ORB_CHARGE && now == TNB_ORB_OFF) *spent = true;   // (ended here since our last update: its hit)
    if (*spent && samp <= TNB_ORB_PUDDLE) *spent = false;            // (the owner's orb k is over / a new one: show it again)
    if (*spent) return TNB_ORB_OFF;
    if (samp >= TNB_ORB_RISE && last < TNB_ORB_CHARGE) return TNB_ORB_CHARGE;
    return samp;
}
// where an orb is `adv` KH frames after the owner's sample (LoK sora_boss_core.h hl_dt_orbs_frame: it rises 25 cm a frame, flies
// 15 cm a frame along its direction; puddle / charge stand still). At most TNB_ORB_AHEAD frames ahead (GUESS: 2 samples), then held.
#define TNB_ORB_AHEAD 6.0f
static void tnb_orb_at(const TnbOrb *o, float adv, float out[3]) {
    float a = adv < 0 ? 0 : adv > TNB_ORB_AHEAD ? TNB_ORB_AHEAD : adv;
    memcpy(out, o->p, 3 * sizeof(float));
    if (o->ph == TNB_ORB_RISE) out[1] += 25.0f * a;
    else if (o->ph == TNB_ORB_FLY) for (int i = 0; i < 3; i++) out[i] += o->d[i] * 15.0f * a;
}

// ---- (s327 tcoopboss2) take-over with 3+ players (design: S327_HELPER_TCOOPBOSS2.md; NEW, LoK has no co-op bosses)
// The owner left: each copy holding the puppet waits TNB_TAKE_MS + its rank x TNB_TAKE_STEP_MS, rank = how many live friends
// (the one who left not counted, a loading one not counted) have a SMALLER player id. So the smallest id takes it first and the
// others stay puppets (his STATE reaches them before their turn and names him the owner). A smaller one who has no puppet (key
// off, not loaded) just never sends: the next one takes it one step later. GUESS numbers.
#define TNB_TAKE_MS 1000
#define TNB_TAKE_STEP_MS 1500
static int tnb_take_rank(uint8_t me, uint8_t left, const uint8_t *ids, int n) {
    int r = 0;
    for (int i = 0; i < n; i++) r += ids[i] != left && ids[i] != me && ids[i] < me;
    return r;
}
static inline uint32_t tnb_take_wait_ms(int rank) { return TNB_TAKE_MS + (uint32_t)(rank < 0 ? 0 : rank > 30 ? 30 : rank) * TNB_TAKE_STEP_MS; }
// (s336 tpasslost, review J2 #1) is a puppet's owner gone for this copy, so that its turn above starts? Before s336 only when
// his slot is not live here (he left / timed out). But a load takes his boss off his copy while he stays live (his SNAPs go on,
// with NF_LOADING), and his PASS goes to ONE friend, the first playing one in slot order. When that friend has no copy of it (no
// free place, the key off there) the PASS does nothing there, nobody runs it on, and every copy that did draw it removed it after
// 3 s without a STATE: gone for everyone (3+ players). Now a live owner who sent no STATE of it for lost_ms counts as gone too:
// the copies that draw it take their turn, the smallest player id first, exactly as when he leaves. lost_ms is the glue's
// (shorter while his newest SNAP says loading). Never by NF_LOADING alone: a paused owner's SNAPs say loading too and his STATEs
// keep coming (the paused net tick sends them). have = this puppet took a STATE at all.
static inline bool tnb_owner_gone(bool live, bool have, uint64_t quiet_ms, uint32_t lost_ms) { return !live || (have && quiet_ms > lost_ms); }
// two copies run the same boss (both took it, or its spawner came back): does ours go back to being a puppet of `them`? Its
// spawner (the id's high byte) always keeps it (slice 1's hand-back); between two takers the smaller player id keeps it.
static inline bool tnb_taker_yields(uint8_t me, uint8_t them, uint16_t id) {
    uint8_t sp = (uint8_t)(id >> 8);
    if (sp == me) return false;
    if (them == sp) return true;
    return them < me;
}
// a STATE's count (byte 61) newer than the last one taken from the same owner (samples may come late / twice once unreliable)
static inline bool tnb_cnt_newer(uint8_t now, uint8_t last) { return (int8_t)(uint8_t)(now - last) > 0; }

// ---- (s336 tkillpay, review J3 #2) a friend's KILL pays here only where this copy took part in the fight. Before, any KILL
// from a live friend paid any puppet here (prize orbs, EXP, the kill count, a boss's Get Bonus + its "done" mark in OUR save)
// wherever the puppet was shown, and a KILL that named US the killer was "our own kill" for the shared-EXP rule (always paid).
//   took part = this copy sent a HIT of its own to the owner, or our Sora stands within r m of the puppet when the KILL is
//   paid (a boss: TNB_KILL_NEAR_M; a common Heartless: sharexpr). No part = its death effect only, as tnh_pay_rule's no.
//   NOT a wall against a changed build (the owner places the puppet: he can show it next to us): it ends the reward for a
//   thing shown far from us, and the "you killed it" told to a copy that sent no HIT.
#define TNB_KILL_NEAR_M 60.0f   // GUESS: a boss fight's reach (LoK's co-op HP scaling counts the players within 60 m: HPS_RADIUS_M)
enum { TNBK_HIT = 1, TNBK_NEAR, TNBK_NO_POS = -1, TNBK_NO_FAR = -2 };
typedef struct {
    bool hit;           // this copy sent a HIT of it to its owner
    bool have_me;       // NET.have_feet
    float me[3], at[3];   // our feet, the puppet here: TotK m
    float r;            // m
} TnbKillIn;
static inline int tnb_kill_part(const TnbKillIn *k, float *dist) {
    if (dist) *dist = -1;
    if (k->hit) return TNBK_HIT;
    if (!k->have_me) return TNBK_NO_POS;
    float dx = k->me[0] - k->at[0], dy = k->me[1] - k->at[1], dz = k->me[2] - k->at[2], d2 = dx * dx + dy * dy + dz * dz;
    if (!(d2 >= 0) || !(d2 < 1e12f)) return TNBK_NO_FAR;   // (NaN / inf, as tnh_pay_rule)
    float d = sqrtf(d2);
    if (dist) *dist = d;
    return d <= k->r ? TNBK_NEAR : TNBK_NO_FAR;
}
// the killer a KILL names: us only where this copy sent a HIT (an owner names the last HIT's sender); else it is its sender's
static inline uint8_t tnb_kill_by(uint8_t named, uint8_t me, uint8_t from, bool hit) { return (named == me && !hit) ? from : named; }
