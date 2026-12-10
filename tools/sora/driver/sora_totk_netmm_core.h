// Sora in TotK (s332 tminimap, co-op plan row J4): the pure parts of sora_totk_netmm.h (friends on TotK's minimap), host-tested
// by netmm_test.c on a fake screen + pane tree.
//   tmm_fwd   the camera's flat forward from sora_totk_camera's eye -> target (LoK's linkpos_camera_view row; Tears has no up
//             row): normalised, the last good one held while the flat part is too short (looking straight down / up)
//   tmm_probe is TotK's minimap drawn: LoK sora_hud_mmpane.h's SoraMmPane filled from TotK's AppMap_00 screen, read through a
//             reader (the exe's sora_totk_mem_read = mem_guest_readable + memcpy) - in the DLL, no exe code (review332c S8).
// The pane read (review332c F2): a FIXED path of direct children only, never LoK's depth-first search:
//   RootPane > N_InOut_00 > N_Cut_01 > P_MapCapture_00   (romfs AppMap_00.bflyt, sb/s332/tminimap/appmap_panes.txt: the minimap
//   disc is the capture of the map N_Cut_01 shows; N_MiniMap_00 holds the full map's layer tabs in TotK, not the disc as in BotW)
// and, for the mmprobe log only, RootPane > N_InOut_00 > N_Cut_00 > N_Capture_00 > Pa_Map_00 (the map itself: its scale says a
// zoom change). Each pane by menu_cursor.c's rules: an object of the game (vtable in main), the child's parent link == the
// parent, at most 64 children a list. Found once and cached; every call re-checks screen -> layout -> root -> the chain's parent
// links and the last pane's name; while not found a new search waits MMP_RETRY calls (LoK). The AppMap_00 SCREEN is cached
// too: the screen array is only walked on a miss.
// Offsets (TotK 1.4.3, VERIFIED live by runtime/menu_cursor.c / sora_tkhud_win.c): eui::ScreenMgr::sInstance main+0x3acf960,
// count s32 +0x8, screens +0x10; eui::Screen: layout +0x28, state +0x16e (2 = open); nn::ui2d::Layout: root +0x18, name char*
// +0x30; nn::ui2d::Pane: link +0x8 (in the child), parent +0x18, children +0x20, flag +0x58 (bit 0 visible), alpha +0x59,
// global matrix +0x70 (3 x 4 floats), name +0xb0 (24). GUESS: the global alpha at +0x5a (BotW's place; menu_cursor.c does not
// read it) and "screen open" (+0x16e == 2) as LoK's draw gate: both logged by mmprobe, settled in the lab.
#pragma once
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "sora_hud_mmpane.h"   // (LoK, pure, through -I: SoraMmPane, mmp_factor, MMP_*; its mmp_find / mmp_probe are NOT used here)

// (s334 tcoopflip3) compiled defaults of sora_totk_netmm.h's live keys mmicons / mmhide = LoK's (sora_net_minimap.h: mmicons ON
// since s269, mmhide since s270). ON after the s332 two-copy lab (round B 9/9: dot distance + turn) and s334's defaults-only round.
// Flipped TOGETHER: mmhide alone does nothing (it only hides / fades the dots mmicons draws). TOTK_SORA_NET_SET=mmicons=0 = the
// driver before (no call, no line: tmm_idle); mmhide=0 = dots without following TotK's minimap (the s332 key-0 behaviour).
#ifndef TMM_ICONS_DEFAULT
#define TMM_ICONS_DEFAULT 1
#endif
#ifndef TMM_HIDE_DEFAULT
#define TMM_HIDE_DEFAULT 1
#endif
_Static_assert(TMM_ICONS_DEFAULT == TMM_HIDE_DEFAULT, "flip mmicons and mmhide together (s332 tminimap: mmhide alone does nothing)");
// mm_tick's first gate (review332c S5): nothing to draw, probe or take back = no exe call and no log line this update
static inline bool tmm_idle(bool icons, bool fake, bool probe, bool pin, bool sent) { return !icons && !fake && !probe && !pin && !sent; }
// (s334 trcfix, review334c C3) the icons count for tmm_idle only in a room: a co-op DLL with no room (Solo launcher, net off)
// stays exactly idle with mmicons 1 (no camera read, no "[mm] minimap icons" line), as the single player DLL
static inline bool tmm_icons_live(bool icons_key, bool net_on) { return icons_key && net_on; }
// (s334 trcfix, review334c C4) the minimap pane probe for the dots: only while dots can be drawn, and no more once this totk.exe
// is known to lack sora_hud_minimap (tried, no fn: ~20 checked reads an update for dots never drawn)
static inline bool tmm_probe_dots(bool can_dot, bool tried, bool have_fn) { return can_dot && (!tried || have_fn); }

#define TMM_MAIN_LO 0x7000000000ull   // MOD_MAIN_BASE (generated/v143/layout.h; as sora_totk_light.h LT_MAIN)
#define TMM_MAIN_SIZE 0x3adf000ull    // main's image in 1.4.3 (runtime/menu_cursor.c MAIN_SIZE)
#define TMM_SCREEN_MGR 0x3acf960ull   // eui::ScreenMgr::sInstance
enum { TMM_SM_COUNT = 0x8, TMM_SM_SCREENS = 0x10, TMM_SCR_LAYOUT = 0x28, TMM_SCR_STATE = 0x16e, TMM_SCR_OPENED = 2,
       TMM_LYT_ROOT = 0x18, TMM_LYT_NAME = 0x30, TMM_PANE_LINK = 0x8, TMM_PANE_PARENT = 0x18, TMM_PANE_CHILDREN = 0x20,
       TMM_PANE_FLAG = 0x58, TMM_PANE_ALPHA = 0x59, TMM_PANE_GALPHA = 0x5a, TMM_PANE_MTX = 0x70, TMM_PANE_NAME = 0xb0,
       TMM_NAME_MAX = 24, TMM_KIDS_MAX = 64 };
#define TMM_SCREEN_NAME "AppMap_00"
#define TMM_PATH_N 4
#define TMM_MAP_N 5
static const char *const k_tmm_path[TMM_PATH_N] = {"RootPane", "N_InOut_00", "N_Cut_01", "P_MapCapture_00"};
static const char *const k_tmm_map[TMM_MAP_N] = {"RootPane", "N_InOut_00", "N_Cut_00", "N_Capture_00", "Pa_Map_00"};

typedef int (*TmmRead)(uint64_t a, void *out, uint32_t n);   // 1 = read (the exe's sora_totk_mem_read)

typedef struct {
    uint64_t scr, lyt, root;
    uint64_t chain[TMM_PATH_N];
    int found, wait, scans;
} TmmCache;

// ---- the camera's flat forward
// eye / target: sora_totk_camera's (m); *f the held forward (x, z), unit; returns 1 when *f holds one (new or held)
static inline int tmm_fwd(const double eye[3], const double tg[3], float f[2], bool *have) {
    float fx = (float)(tg[0] - eye[0]), fz = (float)(tg[2] - eye[2]), fy = (float)(tg[1] - eye[1]);
    float l3 = sqrtf(fx * fx + fy * fy + fz * fz), l = sqrtf(fx * fx + fz * fz);
    if (l3 > 1e-4f && l / l3 >= 0.2f && isfinite(l)) {   // (LoK: < 0.04 of the squared unit row = 0.2 of its length)
        f[0] = fx / l, f[1] = fz / l, *have = true;
    }
    return *have;
}

// ---- the reads
static inline int tmm_ok(uint64_t a) { return a >= 0x10000 && a < (1ull << 47) && !(a & 7); }
static inline uint64_t tmm_u64(TmmRead rd, uint64_t a) {
    uint64_t v = 0;
    return tmm_ok(a) && rd(a, &v, 8) ? v : 0;
}
static inline uint8_t tmm_u8(TmmRead rd, uint64_t a, int *ok) {
    uint8_t v = 0;
    if (!rd(a, &v, 1)) *ok = 0;
    return v;
}
static inline int tmm_obj(TmmRead rd, uint64_t p) {   // an object of the game: readable, its vtable in main's image
    uint64_t vt = tmm_u64(rd, p);
    return vt >= TMM_MAIN_LO && vt < TMM_MAIN_LO + TMM_MAIN_SIZE;
}
static inline int tmm_pane_named(TmmRead rd, uint64_t pane, const char *name) {
    char nm[TMM_NAME_MAX + 1];
    if (!rd(pane + TMM_PANE_NAME, nm, TMM_NAME_MAX)) return 0;
    nm[TMM_NAME_MAX] = 0;
    return !strcmp(nm, name);
}
// the layout's name is "AppMap_00" (its char* at +0x30, read one string of the name's length + its end)
static inline int tmm_lyt_is(TmmRead rd, uint64_t lyt, const char *name) {
    uint64_t s = tmm_u64(rd, lyt + TMM_LYT_NAME);
    char nm[16];
    size_t l = strlen(name);
    if (!s || l + 1 > sizeof nm) return 0;
    for (size_t i = 0; i <= l; i++)   // (one byte a read: the string may end near a page end)
        if (!rd(s + i, &nm[i], 1)) return 0;
    return !memcmp(nm, name, l + 1);
}
// the direct child of pane called name (0 = none); *walked += children looked at
static inline uint64_t tmm_child(TmmRead rd, uint64_t pane, const char *name, int *walked) {
    uint64_t head = pane + TMM_PANE_CHILDREN, link = tmm_u64(rd, head);
    for (int n = 0; link && link != head && n < TMM_KIDS_MAX; n++, link = tmm_u64(rd, link)) {
        uint64_t child = link - TMM_PANE_LINK;
        (*walked)++;
        if (!tmm_ok(link) || !tmm_obj(rd, child) || tmm_u64(rd, child + TMM_PANE_PARENT) != pane) return 0;
        if (tmm_pane_named(rd, child, name)) return child;
    }
    return 0;
}
// a fixed path from the root (names[0] = the root's own name): out[0..n-1]; returns how many were found in a row
static inline int tmm_path(TmmRead rd, uint64_t root, const char *const *names, int n, uint64_t *out, int *walked) {
    if (!tmm_obj(rd, root) || !tmm_pane_named(rd, root, names[0])) return 0;
    out[0] = root;
    int i = 1;
    for (; i < n; i++)
        if (!(out[i] = tmm_child(rd, out[i - 1], names[i], walked))) break;
    return i;
}
// the AppMap_00 screen (the array walk, only on a cache miss): *lyt its layout
static inline uint64_t tmm_screen(TmmRead rd, uint64_t main_lo, uint64_t *lyt) {
    uint64_t sm = tmm_u64(rd, main_lo + TMM_SCREEN_MGR);
    if (!tmm_obj(rd, sm)) return 0;
    int32_t cnt = 0;
    if (!rd(sm + TMM_SM_COUNT, &cnt, 4)) return 0;
    uint64_t arr = tmm_u64(rd, sm + TMM_SM_SCREENS);
    if (cnt <= 0 || cnt > 1024 || !tmm_ok(arr)) return 0;
    for (int32_t i = 0; i < cnt; i++) {
        uint64_t scr = tmm_u64(rd, arr + 8ull * (uint64_t)i);
        if (!tmm_obj(rd, scr)) continue;
        uint64_t l = tmm_u64(rd, scr + TMM_SCR_LAYOUT);
        if (tmm_obj(rd, l) && tmm_lyt_is(rd, l, TMM_SCREEN_NAME)) { *lyt = l; return scr; }
    }
    return 0;
}

// LoK mmp_probe's contract on TotK: fills o (keeps o->size, counts o->searches); 1 = P_MapCapture_00 found, 0 = not (o says
// what is known: screen / draws). mode = -1 (TotK's map mode is not read; the full map is the deny list's AppMenuBG_00, the
// DLL's why chain).
static inline int tmm_probe(TmmRead rd, uint64_t main_lo, TmmCache *c, SoraMmPane *o) {
    uint32_t size = o->size;
    int searches = o->searches;
    memset(o, 0, sizeof *o);
    o->size = size, o->searches = searches, o->mode = -1, o->depth = -1;
    // the cached screen: still the AppMap_00 screen with the same layout?
    int scr_ok = c->scr && tmm_obj(rd, c->scr) && tmm_u64(rd, c->scr + TMM_SCR_LAYOUT) == c->lyt && c->lyt && tmm_obj(rd, c->lyt);
    if (!scr_ok) {
        c->found = 0;
        if (c->wait > 0) { c->wait--; return 0; }
        c->wait = MMP_RETRY, c->scans++;
        c->scr = tmm_screen(rd, main_lo, &c->lyt);
        if (!c->scr) { c->lyt = 0; return 0; }
    }
    o->screen = 1;
    int ok = 1;
    o->draws = tmm_u8(rd, c->scr + TMM_SCR_STATE, &ok) == TMM_SCR_OPENED;
    uint64_t root = tmm_u64(rd, c->lyt + TMM_LYT_ROOT);
    int hit = c->found && root == c->root && c->chain[0] == root;
    for (int i = 1; hit && i < TMM_PATH_N; i++) hit = tmm_obj(rd, c->chain[i]) && tmm_u64(rd, c->chain[i] + TMM_PANE_PARENT) == c->chain[i - 1];
    hit = hit && tmm_pane_named(rd, c->chain[TMM_PATH_N - 1], k_tmm_path[TMM_PATH_N - 1]);
    if (!hit) {
        c->found = 0;
        if (c->wait > 0 && root == c->root) { c->wait--; return 0; }
        c->root = root, c->wait = MMP_RETRY;
        int walked = 0;
        int got = root ? tmm_path(rd, root, k_tmm_path, TMM_PATH_N, c->chain, &walked) : 0;
        o->walked = walked, o->searches = ++searches;
        if (got < TMM_PATH_N) return 0;
        c->found = 1, c->wait = 0;
    }
    o->found = 1, o->depth = TMM_PATH_N - 1;
    uint64_t p = c->chain[TMM_PATH_N - 1];
    o->vis = tmm_u8(rd, p + TMM_PANE_FLAG, &ok) & 1;
    o->alpha = tmm_u8(rd, p + TMM_PANE_ALPHA, &ok), o->glb_alpha = tmm_u8(rd, p + TMM_PANE_GALPHA, &ok);
    o->chain_vis = 1;
    for (int i = 0; i < TMM_PATH_N; i++)
        if (!(tmm_u8(rd, c->chain[i] + TMM_PANE_FLAG, &ok) & 1)) {
            o->chain_vis = 0;
            snprintf(o->hidden_at, sizeof o->hidden_at, "%s", k_tmm_path[i]);
            break;
        }
    if (!ok) { c->found = 0; o->found = 0; return 0; }   // (a read failed under us: look again next call)
    return 1;
}

// mmprobe only: a pane's global matrix row 0 (m00 m01 tx) + row 1 (m10 m11 ty) in layout units; 0 = not read
static inline int tmm_mtx(TmmRead rd, uint64_t pane, float m[6]) {
    float r[12];
    if (!pane || !rd(pane + TMM_PANE_MTX, r, sizeof r)) return 0;
    m[0] = r[0], m[1] = r[1], m[2] = r[3], m[3] = r[4], m[4] = r[5], m[5] = r[7];
    for (int i = 0; i < 6; i++) if (!isfinite(m[i])) return 0;
    return 1;
}
