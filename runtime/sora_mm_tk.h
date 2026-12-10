// Sora in TotK (s332 tminimap, co-op plan row J4): the friends' dots on TotK's minimap, the pure part of the exe side
// (runtime/sora_camp_win.c sora_hud_minimap draws them; tools/sora/hosttest/sora_mm_tk_test.c checks this file).
// Legend of Kairi's runtime/sora_hud_mm.h (mm_geo / mm_place, the dot + rim arrow sizes) and sora_hud.c mm_draw (mm_disc 16
// segments, mm_arrow, the dark rim 0.06 / 0.85 a) BY COPY, same numbers, laid out as the camp layer's solid corner quads
// (runtime/sora_hud_quads.h) instead of LoK's own triangle list. Do not include LoK's sora_hud_mm.h in the same unit.
//
// TotK's disc (measured s332 M1, 1280 x 720 FULL frames of the dev copy, sb/s332/tminimap/m1): Link's arrow at (1149.5-1150, 600),
// the disc's edge 79 px from it = at 1440p 260.5 px from the picture's right edge, 240 px from its bottom, radius 158 px: BotW's
// numbers exactly (LoK sora_hud_mm.h MM_RIGHT_PX / MM_BOTTOM_PX / MM_RADIUS_PX). The map turns with the camera (the N mark on
// the rim sat at -106 deg = LoK mm_turn's prediction for that camera, VERIFIED). Scale: TOTK_MM_PPM px per metre at 1440p:
// 1.0 = BotW's; the one icon M1 measured (In-isa Shrine, 18.7 m) gave 1.0-1.08 (+-0.5 px at 720p): GUESS until the lab's pin
// shot; TOTK_SORA_MM_PPM=<x> (test only, exe cfg) overrides it.
// The picture: the present's `to` rect. TotK lays its HUD on a 16:9 picture; other output shapes move the minimap with the
// screen edge (tools/ultrawide_layout.py), which these constants do not follow: a picture more than 1 % off 16:9 = no dots.
#pragma once
#include <math.h>
#include <stdint.h>
#include <string.h>

#include "sora_hud_quads.h"

// The DLL's dot (LoK sora_hud.h SoraHudMapDot, same layout): offsets already turned with the camera, metres from Link,
// x right, y down; rgb 0xRRGGBB; a 0..1
struct SoraTkMapDot {
    float x, y;
    uint32_t rgb;
    float a;
};

#define TMM_RIGHT_PX 260.5f   // at 1440p: the disc centre from the picture's right edge (LoK MM_RIGHT_PX)
#define TMM_BOTTOM_PX 240.0f  //   ... from its bottom edge (LoK MM_BOTTOM_PX)
#define TMM_RADIUS_PX 158.0f  //   the disc's radius (LoK MM_RADIUS_PX)
#define TMM_PPM 1.0f          //   px per metre at 1440p (BotW's 1.0; GUESS for TotK, see above)
#define TMM_DOT_R 10.0f       // LoK MM_DOT_R: the dot, 20 px across at 1440p, its dark rim included
#define TMM_DOT_RIM 3.0f      // LoK MM_DOT_RIM
#define TMM_ARROW_LEN 20.0f   // LoK MM_ARROW_LEN: the rim arrow, tip to base
#define TMM_ARROW_HALF 9.0f   // LoK MM_ARROW_HALF: half its base
#define TMM_SEG 16            // LoK MM_SEG
#define TMM_DOTS 4            // the exe keeps 4 (LoK MM_MAX)
#define TMM_QUADS_PER_DOT (2 * (TMM_SEG / 2))   // a disc = 8 corner quads (centre, p[i], p[i+1], p[i+2]); two discs a dot

typedef struct { float cx, cy, r, ppm; } TmmGeo;   // picture px: disc centre, radius, px per metre

// to = the picture {x, y, w, h} in the target; ppm1440 = px per metre at 1440p. 0 = not a 16:9 picture (no dots)
static inline int tmm_geo(const int to[4], float ppm1440, TmmGeo *g) {
    if (to[2] <= 0 || to[3] <= 0) return 0;
    float shape = (float)to[2] / (float)to[3] / (16.0f / 9.0f);
    if (fabsf(shape - 1.0f) > 0.01f) return 0;
    float u = (float)to[3] / 1440.0f;
    if (!(ppm1440 > 0)) ppm1440 = TMM_PPM;
    g->cx = (float)(to[0] + to[2]) - TMM_RIGHT_PX * u, g->cy = (float)(to[1] + to[3]) - TMM_BOTTOM_PX * u;
    g->r = TMM_RADIUS_PX * u, g->ppm = ppm1440 * u;
    return 1;
}

// LoK mm_place: false = inside the disc at (*px, *py); true = off it: an arrow on the rim, (*ux, *uy) outward. The sizes
// (dot, arrow) scale with the picture (u), the offsets with ppm
static inline int tmm_place(const TmmGeo *g, float u, float mx, float my, float *px, float *py, float *ux, float *uy) {
    float x = mx * g->ppm, y = my * g->ppm, d = sqrtf(x * x + y * y);
    float edge = g->r - (TMM_DOT_R + 1.0f) * u;
    if (d <= edge || d < 1e-3f) { *px = g->cx + x, *py = g->cy + y, *ux = 0, *uy = -1; return 0; }
    *ux = x / d, *uy = y / d;
    float c = g->r - TMM_ARROW_LEN * 0.35f * u;
    *px = g->cx + *ux * c, *py = g->cy + *uy * c;
    return 1;
}

// 0xRRGGBB + alpha 0..1 -> the camp quad's 0xAABBGGRR with 0x80 = 1.0 (sora_hud_quads.h)
static inline uint32_t tmm_col(uint32_t rgb, float a) {
    if (!(a > 0)) a = 0;
    if (a > 1) a = 1;
    uint32_t r = (uint32_t)((float)(rgb >> 16 & 0xFF) * 128.0f / 255.0f + 0.5f), gg = (uint32_t)((float)(rgb >> 8 & 0xFF) * 128.0f / 255.0f + 0.5f),
             b = (uint32_t)((float)(rgb & 0xFF) * 128.0f / 255.0f + 0.5f), al = (uint32_t)(a * 128.0f + 0.5f);
    return al << 24 | b << 16 | gg << 8 | r;
}

// The camp frame (sora_camp_win.c: s_y = h / 416, s_x = s_y * 416 / 384, x 256 at the picture's centre, y 0 at its top)
typedef struct { float sx, sy, cx, vy; } TmmFrame;
static inline TmmFrame tmm_frame(const int to[4]) {
    TmmFrame f;
    f.sy = (float)to[3] / 416.0f, f.sx = f.sy * 416.0f / 384.0f, f.cx = (float)to[0] + (float)to[2] * 0.5f, f.vy = (float)to[1];
    return f;
}
static inline void tmm_corner(const TmmFrame *f, struct SoraTkQuad *q, int k, float X, float Y) {   // picture px -> camp units
    q->cx[k] = 256.0f + (X - f->cx) / f->sx, q->cy[k] = (Y - f->vy) / f->sy;
}
static inline void tmm_quad0(struct SoraTkQuad *q, uint32_t col) {
    memset(q, 0, sizeof *q);
    q->tex = 2, q->flags = SORA_HUD_Q_SOLID | SORA_HUD_Q_CORNERS;
    for (int k = 0; k < 4; k++) q->ccol[k] = col;
    q->rgba = col;
}
// a disc of radius r at (x, y): 8 corner quads TL centre, TR p[i], BR p[i+1], BL p[i+2] = the fan (c p[i] p[i+2]) + (p[i] p[i+1] p[i+2])
static inline int tmm_disc(const TmmFrame *f, struct SoraTkQuad *o, int cap, float x, float y, float r, uint32_t col) {
    if (cap < TMM_SEG / 2) return 0;
    for (int i = 0; i < TMM_SEG; i += 2) {
        struct SoraTkQuad *q = &o[i / 2];
        tmm_quad0(q, col);
        float a0 = 6.2831853f * (float)i / TMM_SEG, a1 = 6.2831853f * (float)(i + 1) / TMM_SEG, a2 = 6.2831853f * (float)(i + 2) / TMM_SEG;
        tmm_corner(f, q, 0, x, y);
        tmm_corner(f, q, 1, x + r * cosf(a0), y + r * sinf(a0));
        tmm_corner(f, q, 3, x + r * cosf(a1), y + r * sinf(a1));
        tmm_corner(f, q, 2, x + r * cosf(a2), y + r * sinf(a2));
    }
    return TMM_SEG / 2;
}
// LoK mm_arrow: tip ahead along (ux, uy), base behind; one quad TL tip, TR / BR base corner 1, BL base corner 2
static inline int tmm_arrow(const TmmFrame *f, struct SoraTkQuad *o, int cap, float x, float y, float ux, float uy, float len, float half,
                            uint32_t col) {
    if (cap < 1) return 0;
    float tx = x + ux * len * 0.5f, ty = y + uy * len * 0.5f, bx = x - ux * len * 0.5f, by = y - uy * len * 0.5f;
    tmm_quad0(o, col);
    tmm_corner(f, o, 0, tx, ty);
    tmm_corner(f, o, 1, bx - uy * half, by + ux * half);
    tmm_corner(f, o, 3, bx - uy * half, by + ux * half);
    tmm_corner(f, o, 2, bx + uy * half, by - ux * half);
    return 1;
}

// The dots -> camp quads into o (cap of them). Returns the quads written; -1 = not a 16:9 picture (none). LoK mm_draw's rules:
// a NaN / inf offset or alpha <= 0 is skipped (LoK s268 review F3), alpha clamped to 1, the dark rim 0.06 grey at 0.85 a
static inline int tmm_quads(const struct SoraTkMapDot *d, int n, const int to[4], float ppm1440, struct SoraTkQuad *o, int cap, TmmGeo *geo_out) {
    TmmGeo g;
    if (!tmm_geo(to, ppm1440, &g)) return -1;
    if (geo_out) *geo_out = g;
    TmmFrame f = tmm_frame(to);
    float u = (float)to[3] / 1440.0f;
    int m = 0;
    if (n > TMM_DOTS) n = TMM_DOTS;
    for (int i = 0; i < n; i++) {
        if (!isfinite(d[i].x) || !isfinite(d[i].y) || !(d[i].a > 0)) continue;
        float a = d[i].a > 1 ? 1 : d[i].a;
        uint32_t c = tmm_col(d[i].rgb, a), k = tmm_col(0x0F0F0F, 0.85f * a);   // (0.06 x 255 = 15)
        float px, py, ux, uy;
        if (tmm_place(&g, u, d[i].x, d[i].y, &px, &py, &ux, &uy)) {
            if (cap - m < 2) break;
            m += tmm_arrow(&f, o + m, cap - m, px, py, ux, uy, (TMM_ARROW_LEN + 2 * TMM_DOT_RIM) * u, (TMM_ARROW_HALF + TMM_DOT_RIM) * u, k);
            m += tmm_arrow(&f, o + m, cap - m, px, py, ux, uy, TMM_ARROW_LEN * u, TMM_ARROW_HALF * u, c);
        } else {
            if (cap - m < TMM_QUADS_PER_DOT) break;
            m += tmm_disc(&f, o + m, cap - m, px, py, TMM_DOT_R * u, k);
            m += tmm_disc(&f, o + m, cap - m, px, py, (TMM_DOT_R - TMM_DOT_RIM) * u, c);
        }
    }
    return m;
}
