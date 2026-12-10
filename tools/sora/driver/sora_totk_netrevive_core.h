// Sora in TotK (Tears of the Keyblade), co-op STAGE 4 (s324 tcoop04, plan D:/SoraBotW/recon/s324/S324_HELPER_TCOOPPLAN.md
// row J1): the parts of the revive (Legend of Kairi runtime/sora_revive.h) that need no game, host-tested by tnet_test.c.
// Needs LoK's net core first (sora_totk_netcore.h: NET, NetPeerSlot, peer_sample, NF_*). The rules themselves are LoK's
// own pure sora_revive_core.h (through -I, unchanged; LoK's runtime/test/revive_test.c tests them).
//   rv_room_of   LoK sora_revive.h rv_room BY COPY with the player's feet as an argument (LoK reads g_body; Tears: Link's
//                feet of the last driven update, g_tnet_body): live friends (used, PEER_LIVE, same map, no NF_DEAD /
//                NF_LOADING / NF_DOWNED in his last SNAP), the nearest one's 3D distance, the nearest DOWNED friend
//   rv_heal_to   LoK sora.c link_heal: + q quarter hearts, capped at the max (Tears writes it with sora_totk_link_set_life)
//   RV_PAD_EAT   LoK sora.c pad_tap's eat while the choice screen / DOWNED owns the pad (0x3df | BTN_MENU, stick 0): A B X Y,
//                L-stick click, L R ZL ZR, the d-pad and the left stick; + / - / the camera stick stay TotK's (Tears: the
//                exe's block mask, runtime/sora_input.h bits)
#pragma once
#include "sora_revive_core.h"

#define RV_PAD_EAT (0x3dfull | (0xfull << 12) | (0xfull << 16))

typedef struct { int nlive, near_k, down_k; float near_m, down_m; } RvRoom;

static RvRoom rv_room_of(const float me[3], uint64_t now) {
    RvRoom r = {0, -1, -1, -1.0f, -1.0f};
    if (!NET.on || g_net_loop) return r;
    for (int k = 0; k < NET_MAX_PEERS; k++) {
        const NetPeerSlot *sl = &NET.slot[k];
        if (!sl->used || sl->hidden || sl->p.st != PEER_LIVE || sl->p.n <= 0) continue;
        uint16_t fl = sl->p.ring[sl->p.n - 1].flags;
        bool down = (fl & NF_DOWNED) && !(fl & (NF_DEAD | NF_LOADING));
        if ((fl & (NF_DEAD | NF_LOADING | NF_DOWNED)) && !down) continue;
        PeerPose q = peer_sample(&sl->p, now);
        float d = -1.0f;
        if (q.valid && isfinite(q.feet[0]) && isfinite(q.feet[1]) && isfinite(q.feet[2])) {
            float dx = q.feet[0] - me[0], dy = q.feet[1] - me[1], dz = q.feet[2] - me[2];
            d = sqrtf(dx * dx + dy * dy + dz * dz);
        }
        if (down) {
            if (r.down_k < 0 || (d >= 0 && (r.down_m < 0 || d < r.down_m))) r.down_k = k, r.down_m = d;
            continue;
        }
        r.nlive++;
        if (r.near_k < 0 || (d >= 0 && (r.near_m < 0 || d < r.near_m))) r.near_k = k, r.near_m = d;
    }
    return r;
}

// LoK link_heal's value: the new life (the max is TotK's own max hearts; LoK: max(g_hud_life_max, cur))
static inline int rv_heal_to(int cur, int max, int q) {
    int mx = max > cur ? max : cur;
    return cur + q > mx ? mx : cur + q;
}
