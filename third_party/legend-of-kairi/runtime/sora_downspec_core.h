// sora_downspec_core.h (s328 downspec; the user's s328 co-op pick "Downed arrow + spectate"): while Sora is DOWNED (the s289
// revive, sora_revive.h) (a) an arrow on the screen points toward the nearest live friend, and (b) the camera watches that
// friend (it follows him) until the revive / the Game Over; back to the player's own camera at once when DOWNED ends.
// The PURE half: no game, no NET, no clock (dt is passed in), host-tested by runtime/test/downspec_test.c. LoK's glue is
// runtime/sora_downspec.h; Tears (it copies LoK exactly) gets its own thin glue later over this same file.
//
// Nothing here is KH2 data: KH2 has no co-op KO. Every number below marked GUESS is a look / feel choice to be judged in game.
//   friend   the nearest live friend (3D metres from Link's feet, revive's own rule for "live": used, PEER_LIVE, same map, no
//            NF_DEAD / NF_LOADING / NF_DOWNED, a valid finite pose). The one picked stays picked while he is live and not more
//            than DS_SWITCH_M farther than the nearest (no camera flips between two friends at about the same distance).
//   arrow    the minimap's rim arrow (sora_hud_mm.h + the exe's mm_arrow: a dark triangle + one in the friend's slot colour) at
//            DS_AR_K x its 1440p size, turning in place just above the revive text (a compass needle), pointing at him the way
//            the minimap does (camera
//            forward = up, his offset turned by mm_turn). Solid quads (tex 2) for sora_hud_notice (the revive text's slot).
//            Hidden while the spectate camera shows him (he is in the middle of the screen then).
//   camera   behind him (his facing, turned smoothly: DS_CAM_TAU), looking at his chest; a ray from that point to the camera
//            pulls it in front of a wall / the ground (as BotW's own camera does); never nearer than DS_CAM_MIN.
//   fallback the player's own camera when: downspec 0, not DOWNED, the exe has no camera write, another camera owns the view
//            (FPS Mode, an event), the write is lost (BotW rewrites it), no live friend (he left / is down too / died / loads /
//            another map), or he is farther than DS_FAR_M (his body is not drawn here past that).
//   keys off both keys 0 and no camera of ours on = ds_frame does nothing at all (DsOut all zero, k -1, the state cleared).
#pragma once
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include "sora_hud_mm.h"  // mm_turn (the minimap's turn), mm_colour (the slot colours), MM_ARROW_* (the rim arrow's shape)

// the exe's HUD quad (sora_hud.h); defined here too for the host test, under the same guard as sora_camp_seq.h
#ifndef SORA_HUD_QUAD_DEFINED
#define SORA_HUD_QUAD_DEFINED
typedef struct {
    float x[4], y[4];   // virtual px (KH2's 512 x 416 frame, 16:9 = x -85..597), corners TL TR BL BR (OpenKH Vec0..3)
    float u[4], v[4];   // texels of the logical sheet (camp 256 x 256, font 512 x 256)
    uint32_t col[4];    // 0xAABBGGRR, 0x80 = 1.0 (multiply, then clamp)
    float wrap[4];      // UV repeat region, texels: l r t b (l == r: none in u, t == b: none in v)
    uint8_t tex;        // 0 camp sheet, 1 sys font, 2 solid colour (no texture)
    uint8_t blend;      // 0 normal, 1 add, 2 subtract (VK_BLEND_OP_REVERSE_SUBTRACT: dst - src)
} SoraHudQuad;
#endif

#define DS_MAX_CAND 8        // friends looked at (>= NET_MAX_PEERS)
#define DS_DT_MAX 0.2f       // a frame counts at most this long (as the revive's RV_DT_MAX)
#define DS_SWITCH_M 5.0f     // GUESS: another friend must be this much nearer before the pick moves to him
#define DS_FAR_M 150.0f      // = sora_net_avatar.h AV_FAR_CM (15000 cm): his body is not drawn here farther away
#define DS_AT_H 1.4f         // GUESS: the camera looks at his feet + this (BotW units = metres): his chest
#define DS_CAM_BACK 4.0f     // GUESS: the camera this far behind him ...
#define DS_CAM_UP 1.0f       //   ... and this far above the look point (about 14 degrees down)
#define DS_CAM_TAU 0.3f      // GUESS: seconds: the camera swings behind him with this time constant (no snap on each turn)
#define DS_CAM_MIN 0.6f      // a clipped camera stays at least this far from the look point
#define DS_CAM_PAD 0.3f      // ... and this far in front of what the ray hit
#define DS_AR_CX 256.0f      // GUESS: the arrow turns about this point (virtual px): centred, just above the revive text, whose box
#define DS_AR_CY 236.0f      //   starts at y 259 (RV_TEXT_Y 262 - 3); the arrow reaches 15.4 px from it (s328 lab: a ring of 112 px
#define DS_AR_R 0.0f         //   around the screen centre put it ON the text when he was behind: shot ds_spec1_dsp1439)
#define DS_AR_K 3.0f         // GUESS: x the minimap arrow's 1440p size (its 20 px would be 5.8 virtual px; this = 60 px at 1440p)
#define DS_AR_NEAR 0.3f      // metres: nearer than this (flat) = no direction, no arrow
#define DS_VPX (1440.0f / 416.0f)   // 1440p px per virtual px (the frame's height is 416)
#define DS_VX (384.0f / 416.0f)     // virtual x per screen-square unit: camp_draw scales x by sy * 416 / 384

enum { DSW_ON, DSW_KEY, DSW_UP, DSW_NOEXE, DSW_BUSY, DSW_LOST, DSW_NOFRIEND, DSW_FAR, DSW_N };
static const char *const DSW_NAME[DSW_N] = {"watching", "downspec 0", "not down", "the exe has no camera write (linkpos_camera_set)",
                                            "another camera owns the view (FPS Mode / an event)", "the camera write does not hold (BotW rewrites it)",
                                            "no live friend", "the friend is farther than 150 m"};

typedef struct {
    bool live;           // a live friend (the revive's rule, see the top)
    float feet[3], yaw;  // his sampled feet (BotW units) and facing (forward = (sin yaw, cos yaw), as S.face / the puppet)
} DsCand;

typedef struct {
    bool arrow_key, spec_key;  // live downarrow / downspec
    bool down;                 // the revive's DOWNED
    bool can_cam;              // the exe has the camera write + its state
    bool busy;                 // another camera user (FPS Mode) or an event: no spectate
    int cam_state;             // the exe's override state: 0 off, 1 written, 2 kept, 3 lost
    float dt;                  // this world frame's seconds
    float me[3];               // Link's feet
    bool fwd_ok;               // the camera's flat forward (fx, fz) is known
    float fx, fz;
    const DsCand *c;           // the friends, index = slot
    int n;
} DsIn;

typedef bool (*DsRay)(void *ud, const float from[3], const float to[3], float hit[3]);  // the game's ray (static ground layers)

typedef struct {
    int k;                     // the friend picked (slot; -1 none)
    bool cam;                  // the spectate camera was set last frame
    bool lost;                 // the write was lost during this KO: own camera until DOWNED ends
    bool sm_have;
    float sm_yaw;              // the camera's smoothed yaw behind him
    int why;                   // last frame's DSW_*
} DsCore;

typedef struct {
    int k, k_prev;             // the friend picked this frame / last frame
    float dist;                // his 3D distance (m), -1 = none
    bool arrow;                // draw the arrow this frame ...
    float ux, uy;              //   ... pointing this way on screen (x right, y down; unit)
    bool cam;                  // set the camera this frame (pos, at, up = +y)
    float pos[3], at[3];
    bool clipped;              // the ray pulled the camera in
    bool cam_off;              // our camera was on: switch it off this frame (back to the player's own camera)
    int why, why_prev;         // DSW_* this frame / last frame (the glue logs a change while downspec is or was on)
} DsOut;

static inline void ds_reset(DsCore *c) {
    memset(c, 0, sizeof *c);
    c->k = -1, c->why = DSW_KEY;
}

static inline float ds_wrap(float a) {
    while (a > 3.14159265f) a -= 6.2831853f;
    while (a < -3.14159265f) a += 6.2831853f;
    return a;
}
static inline float ds_dist3(const float a[3], const float b[3]) {
    float dx = a[0] - b[0], dy = a[1] - b[1], dz = a[2] - b[2];
    return sqrtf(dx * dx + dy * dy + dz * dz);
}
static inline bool ds_finite3(const float p[3]) { return isfinite(p[0]) && isfinite(p[1]) && isfinite(p[2]); }

// the friend: the nearest live one; the previous pick stays while he is live and at most DS_SWITCH_M farther than the nearest
static inline int ds_pick(int prev, const DsCand *c, int n, const float me[3], float *dist) {
    int best = -1;
    float bd = 0;
    if (n > DS_MAX_CAND) n = DS_MAX_CAND;
    for (int i = 0; i < n; i++) {
        if (!c[i].live || !ds_finite3(c[i].feet)) continue;
        float d = ds_dist3(c[i].feet, me);
        if (best < 0 || d < bd) best = i, bd = d;
    }
    if (best >= 0 && prev >= 0 && prev < n && prev != best && c[prev].live && ds_finite3(c[prev].feet)) {
        float dp = ds_dist3(c[prev].feet, me);
        if (dp <= bd + DS_SWITCH_M) best = prev, bd = dp;
    }
    if (dist) *dist = best >= 0 ? bd : -1.0f;
    return best;
}

// the arrow's screen direction (x right, y down) toward fr seen from me, camera forward (fx, fz) = up; false = no direction
static inline bool ds_arrow_dir(const float me[3], const float fr[3], float fx, float fz, float *ux, float *uy) {
    float mx, my;
    if (!mm_turn(fr[0] - me[0], fr[2] - me[2], fx, fz, &mx, &my)) return false;
    float l = sqrtf(mx * mx + my * my);
    if (!(l >= DS_AR_NEAR)) return false;
    *ux = mx / l, *uy = my / l;
    return true;
}

// one solid triangle as a quad (camp_draw: (TL TR BL) (TR BR BL); TL = TR = the tip leaves one triangle tip, b2, b1)
static inline void ds_tri(SoraHudQuad *q, const float t[2], const float b1[2], const float b2[2], uint32_t col) {
    memset(q, 0, sizeof *q);
    q->x[0] = q->x[1] = t[0], q->y[0] = q->y[1] = t[1];
    q->x[2] = b1[0], q->y[2] = b1[1], q->x[3] = b2[0], q->y[3] = b2[1];
    for (int k = 0; k < 4; k++) q->col[k] = col;
    q->tex = 2;
}
// 0xRRGGBB + alpha 0..1 -> the quad colour 0xAABBGGRR (0x80 = 1.0)
static inline uint32_t ds_col(uint32_t rgb, float a) {
    if (!(a > 0)) a = 0;
    if (a > 1) a = 1;
    uint32_t r = (rgb >> 16 & 0xFF) * 128u / 255u, g = (rgb >> 8 & 0xFF) * 128u / 255u, b = (rgb & 0xFF) * 128u / 255u;
    uint32_t aa = (uint32_t)(a * 128.0f + 0.5f);
    return aa << 24 | b << 16 | g << 8 | r;
}
// mm_arrow's three corners (tip, the base's two ends) around the centre (x, y), in screen-square units then x * DS_VX
static inline void ds_arrow_tri(float x, float y, float ux, float uy, float len, float half, float t[2], float b1[2], float b2[2]) {
    float tx = ux * len * 0.5f, ty = uy * len * 0.5f, bx = -tx, by = -ty;
    t[0] = x + tx * DS_VX, t[1] = y + ty;
    b1[0] = x + (bx - uy * half) * DS_VX, b1[1] = y + by + ux * half;
    b2[0] = x + (bx + uy * half) * DS_VX, b2[1] = y + by - ux * half;
}
// the arrow: 2 quads (the dark rim triangle, then the colour one) pointing (ux, uy) about the pivot (+ DS_AR_R out); 0 = no room / no direction
static inline int ds_arrow_quads(SoraHudQuad *q, int cap, float ux, float uy, uint32_t rgb, float a) {
    if (cap < 2 || !isfinite(ux) || !isfinite(uy) || fabsf(ux * ux + uy * uy - 1.0f) > 0.01f) return 0;
    float u = DS_AR_K / DS_VPX;  // (1440p px -> virtual px, x DS_AR_K)
    float x = DS_AR_CX + ux * DS_AR_R * DS_VX, y = DS_AR_CY + uy * DS_AR_R;
    float t[2], b1[2], b2[2];
    ds_arrow_tri(x, y, ux, uy, (MM_ARROW_LEN + 2 * MM_DOT_RIM) * u, (MM_ARROW_HALF + MM_DOT_RIM) * u, t, b1, b2);
    ds_tri(&q[0], t, b1, b2, ds_col(0x0F0F0F, 0.85f * a));  // (the exe's rim: 0.06 grey, 0.85 alpha)
    ds_arrow_tri(x, y, ux, uy, MM_ARROW_LEN * u, MM_ARROW_HALF * u, t, b1, b2);
    ds_tri(&q[1], t, b1, b2, ds_col(rgb, a));
    return 2;
}

// the camera behind him: the yaw follows his facing (snap = jump to it), the look point = his chest
static inline void ds_cam_goal(DsCore *c, const float feet[3], float yaw, float dt, bool snap, float pos[3], float at[3]) {
    if (!isfinite(yaw)) yaw = c->sm_have ? c->sm_yaw : 0;
    if (snap || !c->sm_have) c->sm_yaw = ds_wrap(yaw), c->sm_have = true;
    else c->sm_yaw = ds_wrap(c->sm_yaw + ds_wrap(yaw - c->sm_yaw) * (1.0f - expf(-dt / DS_CAM_TAU)));
    at[0] = feet[0], at[1] = feet[1] + DS_AT_H, at[2] = feet[2];
    pos[0] = at[0] - sinf(c->sm_yaw) * DS_CAM_BACK, pos[1] = at[1] + DS_CAM_UP, pos[2] = at[2] - cosf(c->sm_yaw) * DS_CAM_BACK;
}
// a ray hit between the look point and the camera: the camera moves in to DS_CAM_PAD before it, never nearer than DS_CAM_MIN
static inline bool ds_cam_clip(const float at[3], float pos[3], const float hit[3]) {
    float full = ds_dist3(pos, at);
    if (!(full > 1e-4f) || !ds_finite3(hit)) return false;
    float k = (ds_dist3(hit, at) - DS_CAM_PAD) / full;
    float kmin = DS_CAM_MIN / full;
    if (k > 1) k = 1;
    if (k < kmin) k = kmin;
    if (k >= 1) return false;
    for (int i = 0; i < 3; i++) pos[i] = at[i] + (pos[i] - at[i]) * k;
    return true;
}

// once a world frame (after the revive's step: in->down is this frame's DOWNED). ray may be NULL (no clip).
static inline void ds_frame(DsCore *c, const DsIn *in, DsRay ray, void *ud, DsOut *o) {
    memset(o, 0, sizeof *o);
    o->k = o->k_prev = -1, o->dist = -1.0f, o->why = o->why_prev = DSW_KEY;
    if (!in->arrow_key && !in->spec_key && !c->cam) {  // (both keys 0: nothing)
        ds_reset(c);
        return;
    }
    o->k_prev = c->k, o->why_prev = c->why;
    if (!in->down) c->lost = false;  // (a new KO starts with a fresh try)
    float dt = !(in->dt > 0) ? 0 : in->dt > DS_DT_MAX ? DS_DT_MAX : in->dt;
    float dist = -1.0f;
    int k = in->down && in->c ? ds_pick(c->k, in->c, in->n, in->me, &dist) : -1;
    o->k = c->k = k, o->dist = dist;
    int why = !in->spec_key ? DSW_KEY : !in->down ? DSW_UP : !in->can_cam ? DSW_NOEXE : in->busy ? DSW_BUSY : c->lost ? DSW_LOST
            : k < 0 ? DSW_NOFRIEND : dist > DS_FAR_M ? DSW_FAR : DSW_ON;
    if (why == DSW_ON && c->cam && in->cam_state == 3) c->lost = true, why = DSW_LOST;
    if (why == DSW_ON) {
        const DsCand *f = &in->c[k];
        ds_cam_goal(c, f->feet, f->yaw, dt, !c->cam || k != o->k_prev, o->pos, o->at);
        float h[3];
        if (ray && ray(ud, o->at, o->pos, h)) o->clipped = ds_cam_clip(o->at, o->pos, h);
        o->cam = true;
    } else {
        o->cam_off = c->cam;
        c->sm_have = false;
    }
    c->cam = o->cam, o->why = c->why = why;
    if (in->arrow_key && in->down && k >= 0 && !o->cam && in->fwd_ok)
        o->arrow = ds_arrow_dir(in->me, in->c[k].feet, in->fx, in->fz, &o->ux, &o->uy);
}
