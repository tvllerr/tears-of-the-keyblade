// Sora in TotK (Tears of the Keyblade), co-op (s332 tminimap, plan row J4, plan recon/s332/S332_HELPER_TMINIMAP_PLAN.md + review
// recon/s332/S332_REVIEW_332C.md): friends on TotK's minimap. Legend of Kairi's runtime/sora_net_minimap.h (s268 / s269) BY COPY,
// same names, same keys, on the Tears hooks. Co-op driver only (SORA_TOTK_NET; included by sora_totk_net.h).
// Each world update (tnet_frame, after avatar_tick, LoK's place) mm_tick turns each friend's offset from Link with the camera
// (LoK sora_hud_mm.h mm_turn, -I) and sends the dots to the exe's sora_hud_minimap (looked up by name: an older exe = nothing,
// logged once). Colours per slot (LoK mm_colour): red, green, purple. The exe places them on TotK's disc (runtime/sora_mm_tk.h:
// BotW's geometry, measured equal in TotK s332 M1) and draws a 10 px dot or a rim arrow for a friend off the disc.
// Shown only (LoK's rule): live mmicons, this update drove the world (g_av_local_ok), no event / load / menu screen (TotK's world
// flags: bit 0 event, bit 1 loading, bit 2 a deny-list screen = the pause menu, the full map AppMenuBG_00, the inventory, the
// title ...; review332c F1: LoK's exe gates menu / map / event / load / title, Tears' update may keep running under a menu once
// "menus don't pause" lands), on MainField (or the area not known), and per friend: a sample, not loading, not hidden.
// mmhide (LoK s269): follow TotK's own minimap: no dots while the AppMap_00 screen is closed or its P_MapCapture_00 (or a pane
// above it) is hidden, faded with its global alpha (sora_totk_netmm_core.h tmm_probe: read in THIS DLL through the exe's
// sora_totk_mem_read, a fixed path of direct children; no exe export of LoK's sora_hud_minimap_pane). MMP_DIM: Tears has no
// Drive dim (LoK FD.a): no-op.
// Keys (LoK's names, at start through TOTK_SORA_NET_SET=mmicons=0,mmhide=0,...): mmicons (default TMM_ICONS_DEFAULT 1 since s334 = LoK),
// mmhide (default TMM_HIDE_DEFAULT 1 since s334 = LoK; flipped together, sora_totk_netmm_core.h), mmhidem <mask> (LoK: 1 pane, 2 screen, 4 alpha, 8 dim; default 15),
// mmfake (three pretend friends: 100 m circling, 40 m south, 400 m north-east = the rim arrow; no room needed), mmlog (one line a
// second, with each friend's height difference dy: LoK has no height rule, so a friend in the sky / Depths right above you shows
// beside you, as in LoK; review332c S7), mmprobe (one [mm] pane line a second + one on each change, with the P_MapCapture_00 /
// N_Cut_01 / Pa_Map_00 global matrices: a zoom change shows there).
// TEST ONLY, never a player key, never in player notes / env files: TOTK_SORA_MMPIN=<x>,<z> = one white dot on that world point
// (a shrine door from romfs) to check the transform against TotK's own map icon in a shot. The pin + three fakes = 4 (the exe's
// cap), a 5th is dropped.
// Key 0 (mmicons, mmfake, mmprobe, pin all off and nothing sent) = mm_tick returns before any call or log (review332c S5).
// LoK -> Tears: linkpos_camera_view -> sora_totk_camera eye -> target (tmm_fwd: normalised, the last good one held when looking
// straight down); g_body -> g_tnet_body; g_event -> the world flags; GetProcAddress("sora_hud_minimap_pane") -> tmm_probe over
// sora_totk_mem_read; LOG adds its own line end (LoK's multi-call mmlog line is one buffer here).
#pragma once
#ifdef SORA_TOTK_NET
#include "sora_hud_mm.h"            // (LoK, pure: mm_turn, mm_colour; its BotW mm_geo / mm_place are the exe's, unused here)
#include "sora_totk_netmm_core.h"   // (Tears, pure: tmm_probe, tmm_fwd; netmm_test.c)

typedef struct { float x, y; uint32_t rgb; float a; } SoraHudMapDot;

// (main s332, tnopause plan item 3b) "a menu is up" that still holds once menus stop pausing the world: tnopause's
// sora_totk_netnopause.h tnp_menu_up (s332 tnopause, review332d S6: world flag 4 OR the world runs behind a menu now, one cached
// bool; no screen scan). The co-op driver includes that header before this file (it defines TNP_MENU_UP); this stub with the
// same signature is for a build without it (world flag 4: the deny list, PauseMenuBG / AppMenuBG = the full map / Pouch ...).
#ifndef TNP_MENU_UP
static bool tnp_menu_up(void) { return (sora_totk_world_flags() & 4) != 0; }
#endif   // LoK sora_hud.h SoraHudMapDot = the exe's struct SoraTkMapDot

static bool g_mm_on = TMM_ICONS_DEFAULT;     // live mmicons (LoK default ON since s269; Tears ON since s334 tcoopflip3)
static bool g_mm_fake;                       // live mmfake
static bool g_mm_log;                        // live mmlog
static bool g_mm_hide = TMM_HIDE_DEFAULT;    // live mmhide (LoK default ON since s270; Tears ON since s334, with mmicons)
static unsigned g_mm_hide_mask = MMP_ALL;    // live mmhidem
static bool g_mm_probe;                      // live mmprobe

// TotK's minimap, read once a world update while mmhide or mmprobe is on
static struct { bool tried; TmmRead rd; TmmCache c; SoraMmPane p; int ok; uint64_t log_at, chg_at; int key; } MMP;

static int mm_pane_key(const SoraMmPane *p, int ok) {
    int a = p->glb_alpha <= 0 ? 0 : p->glb_alpha >= 255 ? 2 : 1;
    return ok | p->screen << 1 | p->draws << 2 | (p->mode + 1) << 3 | p->found << 5 | p->vis << 6 | p->chain_vis << 7 | a << 8;
}
static float mm_pane_tick(uint64_t now) {
    if (!MMP.tried) {
        MMP.tried = true;
        MMP.rd = (TmmRead)(void *)GetProcAddress(GetModuleHandleA(NULL), "sora_totk_mem_read");
        LOG("[mm] TotK's minimap probe: %s", MMP.rd ? "AppMap_00 > P_MapCapture_00 read through sora_totk_mem_read" : "sora_totk_mem_read not in this totk.exe: dots as before");
    }
    MMP.ok = 0;
    if (MMP.rd) {
        MMP.p.size = sizeof MMP.p;
        tmm_probe(MMP.rd, TMM_MAIN_LO, &MMP.c, &MMP.p);
        MMP.ok = 1;
    }
    float k = mmp_factor(MMP.ok, &MMP.p, g_mm_hide_mask);
    if (g_mm_probe) {
        int key = mm_pane_key(&MMP.p, MMP.ok);
        bool chg = key != MMP.key && now >= MMP.chg_at;
        if (chg || now >= MMP.log_at) {
            const SoraMmPane *p = &MMP.p;
            MMP.key = key, MMP.log_at = now + 1000, MMP.chg_at = now + 100;
            float mc[6] = {0}, m1[6] = {0}, mp[6] = {0};
            uint64_t chain[TMM_MAP_N] = {0};
            int walked = 0, have_map = 0;
            if (MMP.rd && MMP.c.found) {
                tmm_mtx(MMP.rd, MMP.c.chain[3], mc), tmm_mtx(MMP.rd, MMP.c.chain[2], m1);
                if (tmm_path(MMP.rd, MMP.c.root, k_tmm_map, TMM_MAP_N, chain, &walked) == TMM_MAP_N) have_map = tmm_mtx(MMP.rd, chain[4], mp);
            }
            LOG("[mm] pane%s: exe %s, AppMap_00 %s, open %d, P_MapCapture_00 %s (vis %d, chain %s%s, alpha %d, global %d, depth %d, walked %d, "
                "searches %d, screen scans %d) -> dots x%.2f (mmhide %d mask %u); mtx P_MapCapture_00 %.3f %.3f %.1f / %.3f %.3f %.1f, N_Cut_01 %.3f %.3f %.1f / "
                "%.3f %.3f %.1f, Pa_Map_00 %s %.4f %.4f %.1f / %.4f %.4f %.1f",
                chg ? " CHANGED" : "", MMP.rd ? "ok" : "none", p->screen ? "up" : "none", p->draws, p->found ? "found" : "not found", p->vis,
                p->chain_vis ? "visible" : "hidden at ", p->chain_vis ? "" : p->hidden_at, p->alpha, p->glb_alpha, p->depth, p->walked,
                p->searches, MMP.c.scans, (double)k, g_mm_hide, g_mm_hide_mask, (double)mc[0], (double)mc[1], (double)mc[2], (double)mc[3], (double)mc[4],
                (double)mc[5], (double)m1[0], (double)m1[1], (double)m1[2], (double)m1[3], (double)m1[4], (double)m1[5], have_map ? "" : "(not read)",
                (double)mp[0], (double)mp[1], (double)mp[2], (double)mp[3], (double)mp[4], (double)mp[5]);
        }
    }
    return k;
}

typedef void (*MmSend)(const SoraHudMapDot *, int);
static struct { bool tried; MmSend fn; bool sent; uint64_t log_at; const char *why; } MM;
static struct { bool read, on; float x, z; } MMPIN;   // TOTK_SORA_MMPIN (test only)
static struct { bool have; float f[2]; } MMF;         // the held camera forward

static void mm_send(const SoraHudMapDot *d, int n) {
    if (!MM.tried) {
        MM.tried = true;
        MM.fn = (MmSend)(void *)GetProcAddress(GetModuleHandleA(NULL), "sora_hud_minimap");
        LOG("[mm] minimap icons: %s", MM.fn ? "the exe draws them (sora_hud_minimap)" : "sora_hud_minimap not in this totk.exe (NEEDS EXE RELINK): no icons");
    }
    if (!MM.fn || (!n && !MM.sent)) return;
    MM.fn(d, n);
    MM.sent = n > 0;
}

static bool mm_area_ok(void) { return !NET.area[0] || !strcmp(NET.area, "MainField"); }

// wf = sora_totk_world_flags() of this update (tnet_frame)
static void mm_tick(uint64_t now, unsigned wf) {
    if (!MMPIN.read) {
        MMPIN.read = true;
        const char *e = sora_totk_cfg("TOTK_SORA_MMPIN");
        if (e && *e && sscanf(e, "%f,%f", &MMPIN.x, &MMPIN.z) == 2) MMPIN.on = true, LOG("[mm] TEST pin: a white dot at world x %.1f z %.1f (TOTK_SORA_MMPIN, test only)", (double)MMPIN.x, (double)MMPIN.z);
    }
    if (tmm_idle(tmm_icons_live(g_mm_on, NET.on), g_mm_fake, g_mm_probe, MMPIN.on, MM.sent)) {   // (review332c S5: keys 0 = no call, no line; s334 C3: no room = idle too)
        if (MM.why) MM.why = NULL;
        return;
    }
    SoraHudMapDot d[NET_MAX_PEERS + 4];
    float dy[NET_MAX_PEERS + 4];
    int n = 0;
    float fx = 0, fz = 0;
    bool can_dot = (g_mm_on && NET.on) || g_mm_fake || MMPIN.on;
    float hk = (g_mm_hide && tmm_probe_dots(can_dot, MM.tried, MM.fn != NULL)) || g_mm_probe ? mm_pane_tick(now) : 1;   // (s334 C4)   // (TotK's minimap: 0 hidden .. 1 as it is)
    if (!g_mm_hide) hk = 1;
    double eye[3], tg[3];
    bool cam = sora_totk_camera(eye, tg, NULL) && tmm_fwd(eye, tg, MMF.f, &MMF.have);
    const char *why = !(g_mm_on || g_mm_fake || MMPIN.on) ? "off" : !g_av_local_ok ? "not in the world" : (wf & 1) ? "event"
                      : (wf & 2) ? "loading" : ((wf & 4) || tnp_menu_up()) ? "a menu screen" : !mm_area_ok() ? "not on MainField"
                      : !(hk > 0) ? "hidden: TotK hides its minimap (mmhide)" : !cam ? "no camera" : NULL;
    if (!why) {
        fx = MMF.f[0], fz = MMF.f[1];
        const float *lk = g_tnet_body;
        if (g_mm_on && NET.on)
            for (int k = 0; k < NET_MAX_PEERS && n < (int)(sizeof d / sizeof d[0]); k++) {
                NetPeerSlot *sl = &NET.slot[k];
                if (!sl->used || sl->hidden) continue;
                PeerPose q = peer_sample(&sl->p, now);
                if (!q.valid || q.alpha <= 0 || (q.flags & NF_LOADING)) continue;
                float mx, my;
                if (!mm_turn(q.feet[0] - lk[0], q.feet[2] - lk[2], fx, fz, &mx, &my)) continue;
                dy[n] = q.feet[1] - lk[1];
                d[n++] = (SoraHudMapDot){mx, my, mm_colour(k), q.alpha < 1 ? q.alpha : 1};
            }
        if (g_mm_fake) {
            float t = (float)(now % 600000) * 0.001f;
            const float off[3][2] = {{100.0f * cosf(t * 0.3f), 100.0f * sinf(t * 0.3f)}, {0, 40.0f}, {283.0f, -283.0f}};
            for (int i = 0; i < 3 && n < (int)(sizeof d / sizeof d[0]); i++) {
                float mx, my;
                if (mm_turn(off[i][0], off[i][1], fx, fz, &mx, &my)) dy[n] = 0, d[n++] = (SoraHudMapDot){mx, my, mm_colour(i), 1};
            }
        }
        if (MMPIN.on && n < (int)(sizeof d / sizeof d[0])) {
            float mx, my;
            if (mm_turn(MMPIN.x - lk[0], MMPIN.z - lk[2], fx, fz, &mx, &my)) dy[n] = 0, d[n++] = (SoraHudMapDot){mx, my, 0xFFFFFF, 1};
        }
    }
    if (n > 4) n = 4;   // (the exe keeps 4)
    if (g_mm_hide)      // (LoK s269: TotK's own fade; MMP_DIM: no Drive dim in Tears)
        for (int i = 0; i < n; i++) d[i].a *= hk;
    mm_send(d, n);
    if (why != MM.why) {   // (LoK s269: single player (no room, no fake) stays quiet)
        if (can_dot) LOG("[mm] icons %s", why ? why : "shown");
        MM.why = why;
    }
    if (g_mm_log && !why && now >= MM.log_at) {
        MM.log_at = now + 1000;
        char b[512];
        int o = snprintf(b, sizeof b, "[mm] %d dot(s), camera fwd %.2f %.2f, Link %.1f %.1f %.1f, area %s", n, (double)fx, (double)fz,
                         (double)g_tnet_body[0], (double)g_tnet_body[1], (double)g_tnet_body[2], NET.area[0] ? NET.area : "-");
        for (int i = 0; i < n && o > 0 && o < (int)sizeof b; i++)
            o += snprintf(b + o, sizeof b - (size_t)o, "%s (%.0f %.0f m, dy %.0f, #%06x)", i ? "" : ":", (double)d[i].x, (double)d[i].y, (double)dy[i], (unsigned)d[i].rgb);
        LOG("%s", b);
    }
}

// live keys (TOTK_SORA_NET_SET): true = taken
static bool mm_live_key(const char *key, int v) {
    if (!strcmp(key, "mmicons")) g_mm_on = v != 0, LOG("[mm] friends on the minimap %s", g_mm_on ? "on" : "off (mmicons 0)");
    else if (!strcmp(key, "mmfake")) g_mm_fake = v != 0, LOG("[mm] pretend friends %s", g_mm_fake ? "on (100 m circling, 40 m south, 400 m north-east)" : "off");
    else if (!strcmp(key, "mmlog")) g_mm_log = v != 0, LOG("[mm] log %s", g_mm_log ? "on" : "off");
    else if (!strcmp(key, "mmhide")) g_mm_hide = v != 0, LOG("[mm] follow TotK's minimap (hidden / faded) %s", g_mm_hide ? "on" : "off (dots as before)");
    else if (!strcmp(key, "mmhidem")) g_mm_hide_mask = (unsigned)v & MMP_ALL, LOG("[mm] mmhide signs %u (1 pane hidden, 2 screen not open, 4 its alpha, 8 dim: none in Tears)", g_mm_hide_mask);
    else if (!strcmp(key, "mmprobe")) g_mm_probe = v != 0, MMP.key = -1, LOG("[mm] minimap pane probe log %s", g_mm_probe ? "on" : "off");
    else return false;
    return true;
}
#endif
