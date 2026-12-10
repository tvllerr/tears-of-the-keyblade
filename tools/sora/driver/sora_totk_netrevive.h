// Sora in TotK (Tears of the Keyblade), co-op STAGE 4 part 1 (s324 tcoop04, plan D:/SoraBotW/recon/s324/S324_HELPER_TCOOPPLAN.md
// row J1): the REVIVE, Legend of Kairi's runtime/sora_revive.h (s289) BY COPY, same names, on the Tears hooks. Co-op driver
// only (SORA_TOTK_NET; included by sora_totk_net.h after the avatar).
// LoK: a KO with a live friend in the room puts Sora DOWNED instead of the death; the friend standing by him revives him.
//   "Stand by you 3 s" = a live friend within revivem (2 m) for revives (3 s), nothing to press; Mickey still comes first
//   (KH2's own rule): while his mask is armed the KO is his, when his rescue fails ("It's all over..." / a lost roll) the KO
//   comes here; revivehp 50 % of the max life (KH2's Hi-Potion), Game Over after revivetime 30 s down; hold Triangle 1.5 s =
//   give up. The rules: LoK's pure sora_revive_core.h (-I), the room scan: sora_totk_netrevive_core.h (tnet_test.c).
// The Tears hooks (LoK's exe exports -> Tears'):
//   linkpos_survive_set / _count -> sora_totk_survive_set / _count (runtime/sora_hit_win.c survive_clamp, mask bit 2 = any
//     fatal hit leaves 1 quarter heart, the one Mickey uses; VERIFIED s321 m1). The mask goes in through chestabil's
//     g_ca_surv_or chain (LoK ca_survive ORs rv_survive_mask), or from rv_tick when chestabil does not arm the clamp
//     (LoK has one ca_survive; Tears arms it from chestabil, else Mickey's mk_tick)
//   linkpos_guard_set -> sora_totk_guard_set (every hit dropped while DOWNED + 3 s, LoK mk_drops_hits)
//   sora_hud_notice -> the Tears exe's sora_hud_notice (TcQuad, the 512 x 416 frame, as kairi-diag); the camp font = Mickey's
//     choice font (mkc_seq: camp_seq.bin, LoK CAMP.seq)
//   mc_kill_link (the Game Over) -> Mickey's mkc_kill_link (Link's life 0 = TotK's own death + its Game Over, s321)
//   link_heal -> sora_totk_link_set_life (life + q, capped at TotK's max hearts)
//   pad_tap's eat (g_mc_pad_ms) -> the exe's block (g_combo_block_extra chain, RV_PAD_EAT); rv_input -> the pad filter chain
//   rv_pose_hold (KH2's blow landing held at its deepest frame) -> Tears' hurt motions (sora_totk_hurt.h HU / hurt_play)
//   g_load_end -> a frame with no world / the load flag (tnet_frame sets RV.load_flag)
//   Mickey: LoK's three one-line hooks are macros in sora_totk_mickey.h (MK_KO_VETO / MK_TAKE_KO, empty in single player:
//     the single-player driver is unchanged), defined in sora_totk_netfx.h
//   the duel (rv_duel_on): LoK's body, in sora_totk_netduel.h (s325 tcoop05a)
// Keys (LoK's live keys at start through TOTK_SORA_NET_SET, e.g. TOTK_SORA_NET_SET=revivelog=1,revivetime=10):
//   revive 0|1 (LoK default 1 since s290 in the co-op build; 0 = no mask, no flag, no state), revivelog 0|1, revivem <m> (2),
//   revives <s> (3), revivehp <%> (50), revivetime <s> (30). LoK's lab lines revforce / revgiveup are TIMED here (Tears has
//   no live file): TEST AIDS TOTK_SORA_NET_REVFORCE=<world s> (a forced KO then: life -> 1, DOWNED, needs a live friend),
//   TOTK_SORA_NET_REVGIVEUP=<world s> (give up then), TOTK_SORA_NET_REVLOW=<world s> (Tears lab only, no LoK key: Link's
//   life -> 1 quarter heart then, so the next real hit is a clamp KO; as Mickey's TOTK_SORA_MKLOW).
#pragma once
#include "sora_totk_netrevive_core.h"
static void ds_tick(unsigned wf);                 // (s328 tdownspec, sora_totk_netdownspec.h included at the end: the arrow + the spectate camera)
static int ds_quads(SoraHudQuad *q, int cap);
static bool ds_live_set(const char *key, int v);
static void ds_init(void);

#define RV_HOLD_FRONT 13.0f  // A211 (KH2 blow landing, front) f13: top of the body 84 cm, hips 60 cm, the bake's lowest held pose
#define RV_HOLD_BACK 14.0f   // A214 (back) f14: top 84 cm, hips 64 cm; both not free (bits 0x4000), no frame trigger within 3 frames
#define RV_TEXT_Y 262.0f     // the two lines, KH2 virtual px of the 512 x 416 frame (GUESS look, as the duel's text)
#define RV_NQ 160
#define RV_GU_NAME (g_mkpad == 2 ? "Y" : "Triangle")  // the give-up button = KH2's Triangle (MG_X), as mkpad names Mickey's

static bool g_revive = true;          // "revive 0|1" (LoK s290: default ON after the two-copy lab; the co-op build only)
static bool g_revive_log;             // "revivelog 1"
static int g_revive_m = 2, g_revive_s = 3, g_revive_hp = 50, g_revive_time = 30;

static struct {
    RvCore c;
    bool bound, force, gu_lab, armed_was, notice_sent, near_said, just, peer_down[NET_MAX_PEERS];  // (just: went DOWNED this frame)
    bool load_flag;                   // (Tears: a frame with no world / the load flag since the last world frame, LoK g_load_end)
    int (*count)(int *);
    int (*guard_set)(int);
    void (*surv_set)(int);
    void (*notice)(const TcQuad *, int);
    int seen, last_k, mask;
    unsigned mask_upd, held_upd;      // (Tears: the update the mask was made in / the raw pad was read in)
    uint64_t t_tick, held_raw;
    double force_at, giveup_at, low_at;   // (TEST AIDS, world s; < 0 = off)
    SoraHudQuad q[RV_NQ];
    TcQuad tq[RV_NQ];
    int nq;
    int (*prev_surv)(void);
    void (*prev_filter)(void);
    uint64_t (*prev_block)(void);
} RV = {.last_k = -1, .mask_upd = ~0u, .force_at = -1, .giveup_at = -1, .low_at = -1};

static void rv_bind(void) {
    if (RV.bound) return;
    RV.bound = true;
    HMODULE m = GetModuleHandleA(NULL);
    RV.count = (int (*)(int *))(void *)GetProcAddress(m, "sora_totk_survive_count");
    RV.surv_set = (void (*)(int))(void *)GetProcAddress(m, "sora_totk_survive_set");
    RV.guard_set = (int (*)(int))(void *)GetProcAddress(m, "sora_totk_guard_set");
    if (RV.count) RV.seen = RV.count(NULL);
    if (!RV.count || !RV.guard_set || !RV.surv_set)
        LOG("[revive] exe exports: survive count %s, set %s, guard %s (no DOWNED state on this exe)", RV.count ? "found" : "MISSING",
            RV.surv_set ? "found" : "MISSING", RV.guard_set ? "found" : "MISSING");
}

static int rv_life(int *mx) {   // (LoK linkpos_link_life; *mx = TotK's max, LoK g_hud_life_max)
    int32_t life = -1, m = -1;
    if (sora_totk_link_life(&life, &m) != 1) life = m = -1;
    if (mx) *mx = m;
    return life;
}
static RvRoom rv_room(uint64_t now) { return rv_room_of(g_tnet_body, now); }
static const char *rv_name(int k) { return k >= 0 && k < NET_MAX_PEERS && NET.slot[k].p.name[0] ? NET.slot[k].p.name : "a friend"; }
static const char *rv_gone_why(int k) {  // (the Game Over line: what the last live friend did)
    if (k < 0 || k >= NET_MAX_PEERS) return "nobody live in the room";
    const NetPeerSlot *sl = &NET.slot[k];
    if (!NET.on || !sl->used || sl->p.st != PEER_LIVE) return "he left the room";
    if (sl->hidden) return "he left the map";
    uint16_t fl = sl->p.n > 0 ? sl->p.ring[sl->p.n - 1].flags : 0;
    return fl & NF_DEAD ? "he died" : fl & NF_LOADING ? "he is loading" : fl & NF_DOWNED ? "he is down too" : "no pose";
}
// never in a duel (LoK: du_floor_on || du_on_wire || du_sm_live): s325 tcoop05a, defined in sora_totk_netduel.h (needs DU)
static bool rv_duel_on(void);

// ---- the early hooks
// LoK rv_survive_mask (ca_survive, once a world frame): 4 while armed / DOWNED; also the KO owner shift (rvc_mask). Tears:
// once per driver update (RV.mask_upd), whoever asks first (chestabil's chain, else rv_tick)
static int rv_survive_mask(int mk_mask, int life) {
    if (RV.mask_upd == g_tnet_upd) return RV.mask;
    RV.mask_upd = g_tnet_upd;
    if (!g_revive && !RV.c.down) return RV.mask = rvc_mask(&RV.c, false);  // (revive 0: no scan, mask 0)
    rv_bind();
    RvRoom r = rv_room(GetTickCount64());
    bool duel = rv_duel_on(), can = RV.count && RV.guard_set && rvc_can_arm(g_revive, life, mk_mask, duel, r.nlive);
    if (g_revive_log && can != RV.armed_was)
        LOG("[revive] %s", can ? "armed: a fatal hit = DOWNED (a live friend in the room)"
                           : life <= 0 ? "disarmed: life 0" : mk_mask ? "disarmed: Mickey is armed (a boss near / his KO)"
                           : duel ? "disarmed: a duel" : r.nlive <= 0 ? "disarmed: no live friend in the room" : "disarmed");
    RV.armed_was = can;
    return RV.mask = rvc_mask(&RV.c, can);
}
static int rv_mk_mask(void) { return g_mickey ? mk_survive_mask() : 0; }   // (LoK mk_survive_mask: Mickey off = 0)
// chestabil's chain (LoK ca_survive: mask |= rv_survive_mask(mkm, life)); the earlier holders' masks stay in
static int rv_surv_or(void) {
    int prev = RV.prev_surv ? RV.prev_surv() : 0;
    return prev | rv_survive_mask(rv_mk_mask(), rv_life(NULL));
}
static bool rv_ko_mine(void) { return rvc_ko_mine(&RV.c); }        // Mickey's KO test: this clamp count change is revive's
static bool rv_drops_hits(void) { return rvc_drops_hits(&RV.c); }  // (the exe guard drops every hit: DOWNED + 3 s)

static void rv_life_to_1(int cur) {  // (a forced KO: DOWNED is always 1 quarter heart, as the clamp leaves it)
    if (cur > 1) LOG("[revive] forced KO: Link's life %d -> 1 (set %d)", cur, sora_totk_link_set_life(1));
}
static void rv_down(const char *why, int life, const RvRoom *r) {
    rvc_go_down(&RV.c);
    RV.t_tick = GetTickCount64(), RV.near_said = false, RV.just = true;
    if (r->near_k >= 0) RV.last_k = r->near_k;
    if (life > 1) rv_life_to_1(life);
    NET.downed = true;
    char nr[48];
    if (r->near_m >= 0) snprintf(nr, sizeof nr, "%.15s %.1f m", rv_name(r->near_k), r->near_m);
    else snprintf(nr, sizeof nr, "%s", r->nlive ? "no pose yet" : "-");
    LOG("[revive] DOWNED (%s, life %d): %d live friend%s, nearest %s; a friend within %d m for %d s revives, Game Over in %d s "
        "(hold %s %.1f s = give up)", why, life, r->nlive, r->nlive == 1 ? "" : "s", nr, g_revive_m, g_revive_s, g_revive_time, RV_GU_NAME, RV_GIVEUP_S);
}
// Mickey gave this KO up ("It's all over..." / a lost roll): DOWNED instead of the Game Over when a live friend is here
static bool rv_take_ko(const char *why) {
    if (!g_revive) return false;
    rv_bind();
    int life = rv_life(NULL);
    RvRoom r = rv_room(GetTickCount64());
    if (!RV.count || !RV.guard_set || !rvc_can_take(&RV.c, g_revive, life, rv_duel_on(), r.nlive)) return false;
    rv_down(why, life, &r);
    return true;
}

// the DOWNED state ended this frame (e = RVE_*): the revive's heal, or the Game Over
static void rv_end(int e, int life, const RvRoom *r) {
    float secs = RV.c.t_down;
    NET.downed = false;
    if (e == RVE_REVIVED) {
        int mx = -1, cur = rv_life(&mx), q = rvc_heal_q(mx, g_revive_hp), v = rv_heal_to(cur, mx, q);
        int ok = cur > 0 ? sora_totk_link_set_life(v) : 0;
        LOG("[revive] revived by %.15s (slot %d, %.1f m for %d s) after %.1f s down: life %d -> %d (+%d = %d%% of %d, set %d), %.0f s of no hits",
            rv_name(r->near_k), r->near_k + 1, r->near_m, g_revive_s, secs, life, v, q, g_revive_hp, mx, ok, RV_GRACE_S);
    } else if (e == RVE_HEALED) LOG("[revive] healed while down (life %d: food / a fairy / a heal): up, %.0f s of no hits", life, RV_GRACE_S);
    else if (e == RVE_DIED) LOG("[revive] life 0 while down: TotK's death runs (the Game Over)");
    else if (e == RVE_LOAD_UP) LOG("[revive] a load while down (life %d after it): up, no Game Over", life);
    else if (e == RVE_OFF) LOG("[revive] revive 0 while down: up (life stays %d)", life);
    else if (rve_gameover(e)) {
        LOG("[revive] %s%s%s after %.1f s down -> Game Over (clamp off, life 0)", RVE_NAME[e], e == RVE_NOFRIEND ? ": " : "",
            e == RVE_NOFRIEND ? rv_gone_why(RV.last_k) : "", secs);
        mkc_kill_link();  // (Link's life 0 = TotK's death -> its Game Over; mkc_kill_watch: no death in 10 s -> 1 quarter heart back, still doomed)
    }
}

// the screen text (sora_hud_notice: one slot; kairi-diag's notice wins)
#ifndef SORA_TOTK_NO_CAMP
static void rv_text(CsOut *o, const CampSeq *seq, const char *txt, float cx, float y, float scale, float alpha, bool box) {   // (LoK du_text)
    uint8_t m[64];
    int n = 0;
    for (int i = 0; txt[i] && n < 63; i++) {
        uint8_t b = txt[i] == ' ' ? 0x01 : cs_ascii(seq, txt[i]);
        if (b) m[n++] = b;
    }
    if (!n || o->n + n + 1 > o->cap) return;
    float w = 0, h = 0;
    cs_text(seq, NULL, m, n, 0, 0, scale, NULL, &w, &h);
    float x0 = cx - w * 0.5f;
    if (box) {
        SoraHudQuad *b = &o->q[o->n++];
        memset(b, 0, sizeof *b);
        const float bx0 = x0 - 6, bx1 = x0 + w + 6, by0 = y - 3, by1 = y + h + 2;
        b->x[0] = bx0, b->y[0] = by0, b->x[1] = bx1, b->y[1] = by0, b->x[2] = bx0, b->y[2] = by1, b->x[3] = bx1, b->y[3] = by1;
        uint32_t ba = (uint32_t)(0x60 * alpha + 0.5f);
        for (int k = 0; k < 4; k++) b->col[k] = ba << 24;
        b->tex = 2;
    }
    const float tc[4] = {1, 1, 1, alpha};
    cs_text(seq, o, m, n, x0, y, scale, tc, NULL, NULL);
}
#endif
static void rv_draw(const RvRoom *r) {
    char l1[64] = "", l2[48] = "";
    if (RV.c.down) {
        snprintf(l1, sizeof l1, "Waiting for a friend... (hold %s to give up)", RV_GU_NAME);
        if (RV.c.t_gu > 0) snprintf(l2, sizeof l2, "Giving up...");
        else if (RV.c.t_near > 0) snprintf(l2, sizeof l2, "Reviving... %d%%", (int)(100.0f * RV.c.t_near / (float)g_revive_s));
        else {
            int left = (int)ceilf((float)g_revive_time - RV.c.t_down);
            snprintf(l2, sizeof l2, "Game Over in %d s", left > 0 ? left : 0);
        }
    } else if (g_revive && r->down_k >= 0) {  // (this side: a downed friend)
        if (r->down_m >= 0 && r->down_m <= (float)g_revive_m) snprintf(l1, sizeof l1, "Reviving %.15s... stay close", rv_name(r->down_k));
        else if (r->down_m >= 0) snprintf(l1, sizeof l1, "%.15s is down! %d m away: stand close to revive", rv_name(r->down_k), (int)(r->down_m + 0.5f));
        else snprintf(l1, sizeof l1, "%.15s is down! Stand close to revive", rv_name(r->down_k));
    }
#ifndef SORA_TOTK_NO_CAMP
    bool want = false;
    RV.nq = 0;
    if (l1[0]) {
        if (!RV.notice) RV.notice = (void (*)(const TcQuad *, int))(void *)GetProcAddress(GetModuleHandleA(NULL), "sora_hud_notice");
        const CampSeq *seq = RV.notice && !KDG.shown_kind ? mkc_seq() : NULL;
        if (seq) {
            CsOut o = {RV.q, 0, RV_NQ};
            rv_text(&o, seq, l1, 256, RV_TEXT_Y, 0.55f, 1, true);
            if (l2[0]) rv_text(&o, seq, l2, 256, RV_TEXT_Y + 20, 0.5f, 1, true);
            if (RV.c.down) o.n += ds_quads(o.q + o.n, o.cap - o.n);  // (s328 tdownspec: the arrow; downarrow 0 = none)
            for (int i = 0; i < o.n; i++) tc_quad_from_lok(&RV.tq[i], &RV.q[i]);
            RV.nq = o.n, want = o.n > 0;
        }
    }
    if (want) {
        if (!RV.notice_sent) LOG("[revive] notice shown (%d quads): %s%s%s", RV.nq, l1, l2[0] ? " / " : "", l2);
        RV.notice(RV.tq, RV.nq), RV.notice_sent = true;
    } else if (RV.notice_sent) {
        if (RV.notice && !KDG.shown_kind) RV.notice(NULL, 0);
        RV.notice_sent = false;
    }
#endif
}

// every world update, right after mk_tick (LoK: rv_tick(life) after mk_tick)
static void rv_tick(double t, unsigned wf) {
    int life = rv_life(NULL);
    // TEST AIDS (timed: LoK's revforce / revgiveup are live lines)
    if (RV.force_at >= 0 && t >= RV.force_at) RV.force_at = -1, RV.force = true, LOG("[revive] TEST AID TOTK_SORA_NET_REVFORCE: a forced KO at world %.2f s", t);
    if (RV.giveup_at >= 0 && t >= RV.giveup_at) RV.giveup_at = -1, RV.gu_lab = true, LOG("[revive] TEST AID TOTK_SORA_NET_REVGIVEUP: give up at world %.2f s", t);
    if (RV.low_at >= 0 && t >= RV.low_at && life > 1)
        RV.low_at = -1, LOG("[revive] TEST AID TOTK_SORA_NET_REVLOW: Link's life %d -> 1 at world %.2f s (set %d): the next hit is a clamp KO", life, t, sora_totk_link_set_life(1));
    bool load = RV.load_flag && !(wf & 2);   // (the first world update after a load / its fade)
    if (load) RV.load_flag = false;
    if (!g_revive && !RV.c.down && !RV.c.doomed && RV.c.grace <= 0 && !RV.notice_sent && !RV.force && !RV.gu_lab) {   // (revive 0: nothing)
        if (RV.mask_upd != g_tnet_upd) rv_survive_mask(0, life);   // (the owner shift, LoK's ca_survive runs every frame)
        NET.downed = false;
        return;
    }
    rv_bind();
    // the clamp mask (LoK ca_survive): chestabil's chain made it this update, else it is made + armed here (Mickey's mask in too)
    if (RV.mask_upd != g_tnet_upd) {
        int mkm = rv_mk_mask(), m = rv_survive_mask(mkm, life);
        if (RV.surv_set && !mk_ch_arms()) RV.surv_set(mkm | m);
    }
    uint64_t now = GetTickCount64();
    float dt = RV.t_tick ? (float)(now - RV.t_tick) / 1000.0f : 0.0f;
    RV.t_tick = now;
    rvc_undoom(&RV.c, life, load);
    RvRoom r = rv_room(now);
    if (r.near_k >= 0) RV.last_k = r.near_k;
    // the KO: the clamp saved a fatal hit while last frame's mask was revive's (one owner per KO, rvc_ko_mine)
    if (RV.count) {
        int what = 0, n = RV.count(&what);
        if (n != RV.seen) {
            RV.seen = n;
            if (what == 3 && RV.c.own_prev && !RV.c.down && !RV.c.doomed && g_revive && !rv_duel_on()) rv_down("a fatal hit", life, &r);
        }
    }
    if (RV.force) {
        RV.force = false;
        if (RV.c.down) LOG("[revive] revforce: already DOWNED");
        else if (!RV.count || !RV.guard_set) LOG("[revive] revforce: no exe clamp / guard: nothing");
        else if (!rvc_can_take(&RV.c, g_revive, life, rv_duel_on(), r.nlive))
            LOG("[revive] revforce: not armed (%s): nothing", !g_revive ? "revive 0" : RV.c.doomed ? "doomed until healed / a load" : life <= 0 ? "life 0"
                                                           : rv_duel_on() ? "a duel" : "no live friend in the room");
        else rv_down("revforce (lab)", life, &r);
    }
    int e = RVE_NONE;
    if (RV.gu_lab) {
        RV.gu_lab = false;
        if (RV.c.down) e = rvc_giveup_now(&RV.c);
        else LOG("[revive] revgiveup: not DOWNED");
    }
    if (RV.just) {  // (went DOWNED this frame, here or in mk_tick: a forced KO's life write is not in this frame's life yet)
        RV.just = false;
        if (life > 1) life = 1;
        load = false;  // (the KO came after this frame's load check)
    }
    if (!e) {
        RvCfg g = {(float)g_revive_m, (float)g_revive_s, (float)g_revive_time};
        bool gu = RV.held_upd == g_tnet_upd && (RV.held_raw & MG_X);   // (the raw pad of this update, before rv_pad_filter ate it)
        RvIn in = {dt, life, r.nlive, r.near_m, gu, load, g_revive};
        e = rvc_step(&RV.c, &g, &in);
    }
    if (e) rv_end(e, life, &r);
    else if (RV.c.down && g_revive_log && (RV.c.t_near > 0) != RV.near_said) {
        RV.near_said = RV.c.t_near > 0;
        LOG("[revive] %s (%.15s %.1f m, radius %d m)", RV.near_said ? "a friend is near: the count starts" : "the friend stepped away: the count is back at 0",
            rv_name(r.near_k), r.near_m, g_revive_m);
    }
    if (rv_drops_hits() && RV.guard_set) RV.guard_set(1);  // (every update: the guard's own arm lapses after 2 updates)
    NET.downed = RV.c.down;
    if (g_revive_log)
        for (int k = 0; k < NET_MAX_PEERS; k++) {  // (this side: a friend's NF_DOWNED, the bit as received)
            const NetPeerSlot *sl = &NET.slot[k];
            bool d = NET.on && sl->used && sl->p.st == PEER_LIVE && sl->p.n > 0 && (sl->p.ring[sl->p.n - 1].flags & NF_DOWNED);
            if (d != RV.peer_down[k]) RV.peer_down[k] = d, LOG("[revive] friend %.15s (slot %d): NF_DOWNED %s", rv_name(k), k + 1, d ? "on (he is down)" : "off");
        }
    ds_tick(wf);  // (s328 tdownspec: both keys 0 = nothing)
    rv_draw(&r);
}

// LoK rv_input (the driving path, next to mc_input): DOWNED owns the pad (no presses, nothing held, the stick 0). Tears: the
// pad filter chain (combo.h pad_tick); the raw buttons are kept first for the give-up hold (LoK reads g_held, the raw pad)
static void rv_pad_filter(void) {
    RV.held_raw = g_pad_ok ? g_pad.held : 0, RV.held_upd = g_tnet_upd;
    if (RV.c.down) g_pad.pressed = g_pad.held = 0, g_pad.lx = g_pad.ly = 0;   // (first: the command menu's filter gets nothing either, LoK mc_ui)
    if (RV.prev_filter) RV.prev_filter();
}
// LoK pad_tap's eat (g_mc_pad_ms) while DOWNED: Link gets none of A B X Y, L3, L R ZL ZR, the d-pad, the left stick
static uint64_t rv_block_extra(void) {
    uint64_t m = RV.prev_block ? RV.prev_block() : 0;
    return RV.c.down ? m | RV_PAD_EAT : m;
}

// LoK rv_pose_hold (the driving path, before the motion end check, next to mk_dchg_loop): while DOWNED Sora drops into KH2's
// blow landing and holds its deepest frame (GUESS, LoK: KH2 has no co-op KO motion). A blow still in the air lands first
// (Tears: sora_totk_hurt.h's blow -> landing step); a swing ends first; on the ground only. On the revive the hold lets go: the
// landing plays on (free from f40 = the get-up, hurt_tick ends it). Not driving (the mimic: swim, climb ...): Link's pose stays.
static void rv_pose_hold(void) {
    if (!RV.c.down) return;
    if (HU.on && HU.blow && !HU.landing) return;
    bool back = HU.on && (S.motion == MOT_FLINCH_BACK || S.motion == MOT_AIR_FLINCH_BACK || S.motion == MOT_BLOW_BACK + 1);
    int m = back ? MOT_BLOW_BACK + 1 : MOT_BLOW_FRONT + 1;
    if (!HU.on || S.motion != m) {
        if (A.special || MI.cls != MC_NONE || S.ph != PH_GROUND || verb_phase(g_verb) != PH_GROUND || !mot_of(m)) return;
        hurt_end_swing();
        hurt_play(m);
        HU.on = HU.blow = HU.landing = true, HU.after = false, HU.at = sora_totk_world_s();
        if (g_revive_log) LOG("[revive] pose: motion %d (KH2 blow landing, %s), held at f%.0f", m, back ? "back" : "front", back ? RV_HOLD_BACK : RV_HOLD_FRONT);
    }
    float hold = back ? RV_HOLD_BACK : RV_HOLD_FRONT;
    if (S.clock > hold) S.clock = hold;
}

// ---- keys
static bool rv_live_set(const char *key, int v) {
    if (!strcmp(key, "revive")) {
        if (g_revive == (v != 0)) return true;
        g_revive = v != 0;
        LOG("[revive] revive %d (%s)", g_revive, g_revive ? "a KO with a live friend in the room = DOWNED, he revives you by standing close" : "off: TotK's death as before");
    } else if (!strcmp(key, "revivelog")) g_revive_log = v != 0, LOG("[revive] revivelog %d", g_revive_log);
    else if (!strcmp(key, "revivem")) g_revive_m = v < 1 ? 1 : v > 10 ? 10 : v, LOG("[revive] a friend within %d m revives", g_revive_m);
    else if (!strcmp(key, "revives")) g_revive_s = v < 1 ? 1 : v > 30 ? 30 : v, LOG("[revive] ... after %d s close", g_revive_s);
    else if (!strcmp(key, "revivehp")) g_revive_hp = v < 1 ? 1 : v > 100 ? 100 : v, LOG("[revive] back with %d%% of the max life", g_revive_hp);
    else if (!strcmp(key, "revivetime")) g_revive_time = v < 5 ? 5 : v > 300 ? 300 : v, LOG("[revive] Game Over after %d s down", g_revive_time);
    else if (!strcmp(key, "revforce")) { if (v) RV.force = true, LOG("[revive] revforce: a forced KO at the next world frame"); }
    else if (!strcmp(key, "revgiveup")) { if (v) RV.gu_lab = true, LOG("[revive] revgiveup: give up at the next world frame"); }
    else return ds_live_set(key, v);  // (s328 tdownspec: downarrow / downspec / downlog)
    return true;
}

// tnet_frame's first call: the chains (after every feature header's init: revive wraps them) + the test aids
static void rv_init(void) {
    RV.prev_surv = g_ca_surv_or, g_ca_surv_or = rv_surv_or;
    RV.prev_filter = g_pad_filter, g_pad_filter = rv_pad_filter;
    RV.prev_block = g_combo_block_extra, g_combo_block_extra = rv_block_extra;
    ds_init();   // (s328 tdownspec: its block chain + TOTK_SORA_DOWNARROW / _DOWNSPEC; both 0 = the mask unchanged)
    const char *e;
    if ((e = sora_totk_cfg("TOTK_SORA_NET_REVFORCE")) && *e) RV.force_at = atof(e);
    if ((e = sora_totk_cfg("TOTK_SORA_NET_REVGIVEUP")) && *e) RV.giveup_at = atof(e);
    if ((e = sora_totk_cfg("TOTK_SORA_NET_REVLOW")) && *e) RV.low_at = atof(e);
    LOG("[revive] co-op revive %d (LoK sora_revive.h): a friend within %d m for %d s revives, %d%% life back, Game Over after %d s; "
        "clamp armed by %s; TEST AIDS (world s, -1 = off): revforce %.1f, revgiveup %.1f, revlow %.1f", g_revive, g_revive_m, g_revive_s,
        g_revive_hp, g_revive_time, mk_ch_arms() ? "chestabil's chain" : "rv_tick", RV.force_at, RV.giveup_at, RV.low_at);
}

#include "sora_totk_netdownspec.h"  // (s328 tdownspec: the arrow + the spectate camera while DOWNED, LoK sora_downspec.h)
