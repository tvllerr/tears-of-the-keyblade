// Sora in TotK (s321 e1): the pure layout maths of the party / summon / Mickey HUD pieces (runtime/sora_hud_win.c), from
// Legend of Kairi's sora_hud.c (party_draw, orb_draw, menu_draw, pad_draw, rc_draw). No state, no Vulkan: host-tested by
// tools/sora/driver/hudparty_test.c.
#pragma once

#include <stdint.h>

// KH2's GaugeFriend state (LoK party_draw): 2 KO (HP 0), 1 low (HP <= max HP / 4 in integers), 0 normal
static inline int hpm_party_state(float hp, float hp_max) {
    return hp <= 0 ? 2 : (int)hp <= (int)hp_max / 4 ? 1 : 0;
}
// shader mode 5's cut (KH2 CIRCLE_MASK: a fragment at angle atan(|x|, y) > cut is dropped): ratio x pi, full = 4 (> pi)
static inline float hpm_cut(float r) { return r >= 1 ? 4.0f : r * 3.14159265f; }
// the top rows of a mask (bit i = slot i; 0 or > 0xF bits ignored = all 4), packed: pos[i] = the row slot i is drawn in,
// -1 hidden. Returns the visible rows.
static inline int hpm_rows(int mask, int pos[4]) {
    int m = (mask & 0xF) ? (mask & 0xF) : 0xF, nv = 0;
    for (int i = 0; i < 4; i++) pos[i] = (m >> i) & 1 ? nv++ : -1;
    return nv;
}
// menu-local PS2 y of a row (row 0 at the top) with nv rows shown, and of the page title (LoK menu_draw / pad_draw)
static inline float hpm_row_y(int nv, int row) { return (float)(410 - 22 * nv + 22 * row); }
static inline float hpm_title_y(int nv) { return (float)(388 - 22 * nv); }
// the RC slot's y (above the title) and the value sora_hud_menu_rc_drawn reports: 1 + (4 - nv), so the camp layer moves
// the RC name (composed for 4 rows) 22 x (value - 1) down
static inline float hpm_rc_y(int nv) { return (float)(377 - 22 * nv); }
static inline int hpm_rc_drawn(int nv) { return 1 + (4 - (nv < 0 ? 0 : nv > 4 ? 4 : nv)); }
// a summon face's uv in sumface.bin's atlas (face id 1..n, tiles in rows of cols): u0 v0 u1 v1
static inline void hpm_sface_uv(int id, uint32_t cols, uint32_t tile, uint32_t w, uint32_t h, float uv[4]) {
    uint32_t i = (uint32_t)(id - 1);
    uv[0] = (float)(i % cols * tile) / (float)w, uv[2] = uv[0] + (float)tile / (float)w;
    uv[1] = (float)(i / cols * tile) / (float)h, uv[3] = uv[1] + (float)tile / (float)h;
}
// the party face stack (texture 7): face k's v range in a stack of n faces of fh px with gap px between
static inline void hpm_face_v(int k, int n, uint32_t fh, uint32_t gap, float v[2]) {
    float H = (float)n * (float)(fh + gap);
    v[0] = (float)k * (float)(fh + gap) / H, v[1] = ((float)k * (float)(fh + gap) + (float)fh) / H;
}
