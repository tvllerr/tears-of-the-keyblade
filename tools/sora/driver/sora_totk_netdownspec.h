// Sora in TotK (Tears of the Keyblade), co-op (s328 tdownspec, the user's s328 co-op pick "Downed arrow + spectate"): Legend of
// Kairi's runtime/sora_downspec.h (s328 downspec) BY COPY, same names, on the Tears hooks. Co-op driver only (SORA_TOTK_NET;
// included at the end of sora_totk_netrevive.h, as LoK includes it at the end of sora_revive.h). The rules + numbers are LoK's
// pure runtime/sora_downspec_core.h (-I, unchanged); the Tears-only pure parts are sora_totk_netdownspec_core.h (tnet_test.c).
// While Sora is DOWNED (the revive, sora_totk_netrevive.h):
//   downarrow 1: an arrow toward the nearest live friend (LoK's: the minimap's rim arrow shape, a dark triangle under one in his
//                slot colour, 2 solid quads, turning in place just above the revive text), drawn with the revive's own text in
//                its sora_hud_notice slot (rv_draw). Tears has no minimap friend dots / rim arrow of its own (plan row J4 open):
//                the arrow is LoK's geometry (no texture, no new art) through the exe's corner quads (TC_Q_CORNERS | SOLID,
//                drawn as LoK's camp_draw does: (TL TR BL) (TR BR BL), x scaled 416 / 384).
//   downspec 1:  the camera watches that friend (behind him) through the exe's camera write sora_totk_camera_set (s321 e1, FPS
//                Mode's; VERIFIED e1; the exe needs its start switch TOTK_SORA_CAMSET=1, else the player's own camera + one
//                line); the right stick is TotK's camera's no more while it shows (the exe's block mask, as FPS Mode's
//                fp_eat_rs); back to the player's own camera the same update DOWNED ends. Own camera too when the friend
//                leaves / is down too / dies / loads / is on another map / is > 150 m away, in an event (TotK's world flag)
//                or a summon Limit (sm_fps_busy), or when the write is not taken (LOST: then for the rest of this KO).
// Keys (LoK's live names, at start through TOTK_SORA_NET_SET=downarrow=1,downspec=1,downlog=1; or TOTK_SORA_DOWNARROW=1 /
// TOTK_SORA_DOWNSPEC=1): downarrow 0|1 (default 1 since s331), downspec 0|1 (default 1 since s331), downlog 0|1 (one line a second while DOWNED +
// the arrow's first show). Both 0 = exactly as before: ds_tick returns before any call, no quad, no camera write, the block
// mask unchanged (ds_block_extra adds nothing).
// LoK -> Tears: linkpos_camera_set / _override_state -> sora_totk_camera_set / _override_state (doubles, fovy 0 = the game's);
// linkpos_raycast -> sora_totk_raycast (Link's ground probe's layer 0x26; GUESS what it hits); linkpos_camera_fwd ->
// sora_totk_camera's eye -> target; g_body -> g_tnet_body; sm_fps_busy() || g_event -> sm_fps_busy() || TotK's event flag;
// pad_tap's ds_eat_rs -> the exe's block (g_combo_block_extra chain, PAD_RSTICK); LoK's chestev skip: Tears has no
// camera-off-Link event guess (its event is TotK's own world flag), nothing to skip.
#pragma once
#include "sora_totk_netdownspec_core.h"

_Static_assert(DS_RS_EAT == PAD_RSTICK, "DS_RS_EAT = sora_totk_target.h PAD_RSTICK");

static bool g_downarrow = true;  // "downarrow 0|1" (s331 coopflip2: default 1, = LoK after its ds lab PASS)
static bool g_downspec = true;   // "downspec 0|1" (s331 coopflip2: default 1, = LoK after its ds lab PASS)
static bool g_downlog;    // "downlog 0|1"
static struct {
    DsCore c;
    DsOut o;
    bool bound, camset_cfg, said_noexe, arrow_said;
    void (*camset)(int, const double *, const double *, float);
    int (*camstate)(void);
    int (*ray)(const float *, const float *, float *, float *);
    int wait, exe_state;   // (ds_exe_state's untaken count; this update's state in LoK's numbers)
    uint64_t t_tick, log_at;
    uint64_t (*prev_block)(void);
} DS = {.c = {.k = -1, .why = DSW_KEY}};

static bool ds_ray(void *ud, const float a[3], const float b[3], float h[3]) {
    (void)ud;
    float n[3];
    return DS.ray && DS.ray(a, b, h, n) > 0;
}

static void ds_cam_off(void) {
    if (DS.camset) DS.camset(0, NULL, NULL, 0);
}

// the Tears words for LoK's two exe reasons (the rest is LoK's DSW_NAME)
static const char *ds_why(int w) {
    if (w == DSW_NOEXE) return DS.camset && DS.camstate ? "the exe's camera write is off (start totk.exe with TOTK_SORA_CAMSET=1)"
                                                        : "this exe has no sora_totk_camera_set";
    if (w == DSW_LOST) return "the camera write was not taken (60 updates)";
    return DSW_NAME[w];
}

// rv_tick, every world update, after the revive's step (RV.c.down = this update's DOWNED) and before rv_draw
static void ds_tick(unsigned wf) {
    if (!g_downarrow && !g_downspec && !DS.c.cam) {  // (both 0: nothing; ds_frame would only clear the state)
        if (DS.c.k != -1 || DS.c.why != DSW_KEY) ds_reset(&DS.c);
        DS.o.arrow = false, DS.o.cam = false, DS.t_tick = 0, DS.wait = 0, DS.exe_state = 0;
        return;
    }
    if (!DS.bound) {
        DS.bound = true;
        HMODULE m = GetModuleHandleA(NULL);
        DS.camset = (void (*)(int, const double *, const double *, float))(void *)GetProcAddress(m, "sora_totk_camera_set");
        DS.camstate = (int (*)(void))(void *)GetProcAddress(m, "sora_totk_camera_override_state");
        DS.ray = (int (*)(const float *, const float *, float *, float *))(void *)GetProcAddress(m, "sora_totk_raycast");
        const char *e = sora_totk_cfg("TOTK_SORA_CAMSET");   // (the exe's own start switch, the same cfg_get: 0 = it ignores our calls)
        DS.camset_cfg = e && *e == '1';
    }
    uint64_t now = GetTickCount64();
    float dt = DS.t_tick ? (float)(now - DS.t_tick) / 1000.0f : 0.0f;
    DS.t_tick = now;
    DS.exe_state = ds_exe_state(DS.camstate ? DS.camstate() : 0, DS.c.cam, &DS.wait);
    DsCand cand[DS_MAX_CAND];
    // (review328c L6: by field name, so a field added to LoK's DsIn cannot shift these; a field not named starts 0 / false)
    DsIn in = {.arrow_key = g_downarrow,
               .spec_key = g_downspec,
               .down = RV.c.down,
               .can_cam = DS.camset && DS.camstate && DS.camset_cfg,
               .busy = sm_fps_busy() || (wf & 1),
               .cam_state = DS.exe_state,
               .dt = dt,
               .me = {g_tnet_body[0], g_tnet_body[1], g_tnet_body[2]},
               .fwd_ok = false,
               .fx = 0,
               .fz = 0,
               .c = cand,
               .n = ds_cands_of(cand, now)};
    double eye[3], tg[3];
    in.fwd_ok = ds_fwd_of(sora_totk_camera(eye, tg, NULL), eye, tg, &in.fx, &in.fz);
    ds_frame(&DS.c, &in, ds_ray, NULL, &DS.o);
    const DsOut *o = &DS.o;
    if (o->cam) {
        double pe[3] = {o->pos[0], o->pos[1], o->pos[2]}, pt[3] = {o->at[0], o->at[1], o->at[2]};
        DS.camset(1, pe, pt, 0);
    } else if (o->cam_off) ds_cam_off();
    // the lines (LoK's): into / out of "watching", a new friend while watching, and the first reason at a KO (downspec 1)
    if (o->why == DSW_ON && (o->why_prev != DSW_ON || o->k != o->k_prev))
        LOG("[downspec] watching %.15s (slot %d, %.1f m): the camera follows him until the revive%s", rv_name(o->k), o->k + 1, o->dist,
            o->why_prev == DSW_ON ? " (the nearer friend)" : "");
    else if (o->why_prev == DSW_ON && o->why != DSW_ON)
        LOG("[downspec] own camera: %s%s%s", o->why == DSW_UP ? "up again (revived / gave up / Game Over / healed)" : ds_why(o->why),
            o->why == DSW_NOFRIEND ? ": " : "", o->why == DSW_NOFRIEND ? rv_gone_why(o->k_prev) : "");
    else if (g_downspec && o->why_prev == DSW_UP && o->why != DSW_UP && o->why != DSW_KEY)
        LOG("[downspec] DOWNED, own camera: %s", ds_why(o->why));
    if (g_downspec && o->why == DSW_NOEXE && !DS.said_noexe) DS.said_noexe = true, LOG("[downspec] no spectate: %s", ds_why(DSW_NOEXE));
    if (!RV.c.down) DS.arrow_said = false;
    else if (g_downlog && o->arrow && !DS.arrow_said)
        DS.arrow_said = true, LOG("[downspec] arrow to %.15s (slot %d, %.1f m): screen dir %.2f %.2f", rv_name(o->k), o->k + 1, o->dist, o->ux, o->uy);
    if (g_downlog && RV.c.down && now >= DS.log_at) {
        DS.log_at = now + 1000;
        LOG("[downspec] friend %d (%.1f m), arrow %d (%.2f %.2f), cam %d at %.1f %.1f %.1f from %.1f %.1f %.1f%s, exe state %d, stick %s, %s", o->k + 1,
            o->dist, o->arrow, o->ux, o->uy, o->cam, o->at[0], o->at[1], o->at[2], o->pos[0], o->pos[1], o->pos[2], o->clipped ? " (pulled in by a wall)" : "",
            in.cam_state, ds_rs_eat(o->cam, DS.exe_state) ? "eaten" : "TotK's", ds_why(o->why));
    }
}

// rv_draw: the arrow's 2 quads after the revive text (same notice slot); 0 = none this update
static int ds_quads(SoraHudQuad *q, int cap) {
    if (!g_downarrow || !DS.o.arrow || !RV.c.down) return 0;
    return ds_arrow_quads(q, cap, DS.o.ux, DS.o.uy, mm_colour(DS.o.k), 1.0f);
}

// the exe's block (LoK pad_tap's ds_eat_rs): the right stick is not TotK's camera's while the spectate camera shows (TotK's pause
// stops the player update, the block lapses there as LoK's PAUSE_STATE check); keys 0 = the chain's mask unchanged
static uint64_t ds_block_extra(void) {
    uint64_t m = DS.prev_block ? DS.prev_block() : 0;
    return ds_rs_eat(DS.o.cam, DS.exe_state) ? m | DS_RS_EAT : m;
}

static bool ds_live_set(const char *key, int v) {
    bool *p = !strcmp(key, "downarrow") ? &g_downarrow : !strcmp(key, "downspec") ? &g_downspec : !strcmp(key, "downlog") ? &g_downlog : NULL;
    if (!p) return false;
    if (*p == (v != 0)) return true;  // (one line only when it changes)
    *p = v != 0;
    if (p == &g_downarrow) LOG("[downspec] downarrow %d (%s)", *p, *p ? "DOWNED: an arrow toward the nearest live friend" : "off: no arrow");
    else if (p == &g_downspec) LOG("[downspec] downspec %d (%s)", *p, *p ? "DOWNED: the camera watches that friend until the revive" : "off: your own camera");
    else LOG("[downspec] downlog %d", *p);
    return true;
}

// rv_init (tnet_frame's first call, before tnet_set_keys: TOTK_SORA_NET_SET wins): the block chain + the start keys
static void ds_init(void) {
    DS.prev_block = g_combo_block_extra, g_combo_block_extra = ds_block_extra;
    const char *e;
    if ((e = sora_totk_cfg("TOTK_SORA_DOWNARROW")) && *e) ds_live_set("downarrow", atoi(e));
    if ((e = sora_totk_cfg("TOTK_SORA_DOWNSPEC")) && *e) ds_live_set("downspec", atoi(e));
}
