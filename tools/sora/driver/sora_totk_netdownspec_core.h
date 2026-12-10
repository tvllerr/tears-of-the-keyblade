// Sora in TotK (Tears of the Keyblade), co-op (s328 tdownspec): the parts of Legend of Kairi's DOWNED arrow + spectate camera
// (sw-a41 runtime/sora_downspec.h, s328 downspec) that need no game, host-tested by tnet_test.c. The rules themselves are
// LoK's own pure runtime/sora_downspec_core.h (through -I, unchanged; LoK's runtime/test/downspec_test.c tests them, and
// tools/sora/hosttest/test_downspec.sh compiles that same test with the TotK kit's clang). Needs LoK's net core first
// (sora_totk_netcore.h: NET, NetPeerSlot, peer_sample, NF_*, g_net_loop).
//   ds_cands_of   LoK sora_downspec.h ds_cands BY COPY: the friends as the revive sees them (rv_room's "live" rule), with a pose
//   ds_exe_state  the Tears exe's camera override state (runtime/sora_cam_win.c sora_totk_camera_override_state: 0 off / lapsed /
//                 the free camera, 1 written, 2 taken by the camera update) -> LoK's linkpos_camera_override_state (0 off,
//                 1 written, 2 kept, 3 LOST). Tears has no "lost": our write not taken (state != 2) for more than DS_CAM_WAIT
//                 updates in a row while our camera is on counts as LoK's 3 (as FPS Mode's FP_CAM_WAIT fallback,
//                 sora_totk_sumlimit_fps.h); ds_frame then gives the view back for the rest of that KO, as LoK
//   ds_fwd_of     the camera's flat forward from sora_totk_camera's eye -> target (LoK linkpos_camera_fwd; as sora_totk_sfx.c)
//   DS_RS_EAT     the right stick's direction bits in the exe's block mask (= sora_totk_target.h PAD_RSTICK, LoK pad_tap's
//                 *rx = *ry = 0), eaten only while the spectate camera is ours: set this update and taken (state 2)
#pragma once
#include "sora_downspec_core.h"

#define DS_CAM_WAIT 60                 // updates our write may stay untaken before it counts as LOST (= FP_CAM_WAIT)
#define DS_RS_EAT (0xfull << 20)       // = PAD_RSTICK (sora_totk_target.h)

static int ds_cands_of(DsCand *c, uint64_t now) {
    int n = NET_MAX_PEERS < DS_MAX_CAND ? NET_MAX_PEERS : DS_MAX_CAND;
    memset(c, 0, sizeof *c * (size_t)n);
    if (!NET.on || g_net_loop) return n;
    for (int k = 0; k < n; k++) {
        const NetPeerSlot *sl = &NET.slot[k];
        if (!sl->used || sl->hidden || sl->p.st != PEER_LIVE || sl->p.n <= 0) continue;
        if (sl->p.ring[sl->p.n - 1].flags & (NF_DEAD | NF_LOADING | NF_DOWNED)) continue;
        PeerPose q = peer_sample(&sl->p, now);
        if (!q.valid || !ds_finite3(q.feet)) continue;
        c[k].live = true, memcpy(c[k].feet, q.feet, sizeof c[k].feet), c[k].yaw = q.yaw;
    }
    return n;
}

// st = the exe's state this update (before our write), ours = our camera was set last update; *wait = the untaken count
static inline int ds_exe_state(int st, bool ours, int *wait) {
    if (!ours || st == 2) {
        *wait = 0;
        return st;
    }
    return ++*wait > DS_CAM_WAIT ? 3 : st;
}

static inline bool ds_fwd_of(int ok, const double eye[3], const double tg[3], float *fx, float *fz) {
    if (!ok) return false;
    double x = tg[0] - eye[0], z = tg[2] - eye[2];
    if (!isfinite(x) || !isfinite(z) || !(x * x + z * z > 1e-8)) return false;
    *fx = (float)x, *fz = (float)z;
    return true;
}

// the right stick is the spectate camera's (TotK's camera gets none) while our camera is on and the exe took it
static inline bool ds_rs_eat(bool cam, int exe_state) { return cam && exe_state == 2; }
