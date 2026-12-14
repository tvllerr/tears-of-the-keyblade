// Sora in TotK (Tears of the Keyblade), s325 tcoopboss: KH2 bosses in co-op, slice 1 = Dark Thorn (sora_totk_heartless.h,
// LoK sw-a41 s324 boss1-3). NEW: Legend of Kairi has no co-op Heartless or bosses (runtime/sora_heartless.h removes them all
// while a friend is connected), so this is our own design on LoK's enemy-sync model (runtime/sora_net_esync.h) and the
// Heartless core's own act / motion state (runtime/sora_heartless_core.h HlObj). Design + lab: D:/SoraBotW/recon/s325/
// S325_HELPER_TCOOPBOSS.md. Packets: sora_totk_netboss_core.h (type TNB_NET_BOSS, host-tested by netboss_test.c), taken out of
// LoK's receive loop by sora_totk_netboss_rx.h (LoK files unchanged).
//   OWNER  the copy that spawned it runs its brain (hl_tick), as single player, and sends STATE 20 Hz: act, motion slot / clock,
//          blend, feet, yaw, HP, flags. Its brain chases the NEAREST player who can be hit (not loading / dead / DOWNED,
//          tcoop04's revive; GUESS: LoK esync's "nearest" rule, KH2 is single player).
//   PUPPET every other copy draws the same Heartless object from the newest STATE (no brain): its motion clock runs on between
//          states, its place follows (tnb_follow). Its attack windows still come from that slot / clock, so its claws / slams
//          hit THIS copy's Sora here (LoK esync: "hits on you stay local"); its own bake's SE / effect triggers play here too.
//   HITS   a friend's blade / spell on the puppet: his KH2 damage (worked out on his side, his Str / Keyblade / abilities) goes
//          to the owner as HIT; the owner applies it (the core's reaction + revenge + death) = ONE shared HP; the next STATE
//          shows it. The owner's own hits apply as in single player.
//   KILL   the owner's kill (whoever landed it) goes out as KILL: each copy that had it on screen pays it as its own kill (prize
//          orbs, Wisdom count, the boss's first-kill KH2 Get Bonus + "bossdone" in ITS OWN save: hl_pay / hl_boss_reward).
//   ONE BOSS A ROOM  a spawn is refused while a friend's boss is out; two spawned at once: the smaller id stays (tnb_keep_mine).
//   LEAVE  the owner leaves / times out: the friend's puppet becomes his own boss (its brain starts again from mode_battle at
//          the HP it had). The owner's world loads (a warp, his death): PASS to a live friend (he runs it on), else GONE.
// Keys (totk.ini / env, read once): TOTK_SORA_NETBOSS (default TNB_NETBOSS_DEFAULT = 1 since s331; =0 = everything exactly as before: Heartless
// and bosses single player, removed while TOTK_SORA_NET is on; s331 coopflip2: merged-tree rounds s1 + s2 PASSED, default ON), TOTK_SORA_NETBOSSLOG (default 0: the per-event + 1 s lines). Both copies need
// TOTK_SORA_BOSS=1 (+ the heartless bake) to see it; a copy without them logs once and shows nothing.
// NOT in slice 1 (report Questions): Sephiroth / Lingering Will (being ported now). (s327 hlcoop) The common Heartless run on this
// same machinery with their own key TOTK_SORA_NETHL + ops 7..11 and without the boss rules: sora_totk_nethl.h.
// s327 tcoopboss2 (slice 2, same key; design + 5b: D:/SoraBotW/recon/s327/S327_HELPER_TCOOPBOSS2.md):
//   ROOM   with each Dark Thorn STATE the owner sends ROOM: its chandelier (act, motion, clock, height, the room's centre) and
//          call_dark_zako's live orbs (phase, place, flight). The puppet draws the chandelier as the owner's and puts the orbs
//          on its object, so the glue's hl_orbs_late draws their effects; orbs + the chandelier spin hit THIS copy's Sora (hits on
//          you stay local); an orb that hit here stays off here (tnb_orb_merge). The puppet's own ballroom acts stay off
//          (o->dt_room 0: no claw carry / chandelier_ref of its own; the owner's acts move it). The friend's chandelier bake
//          loads for the owner's room whatever his own TOTK_SORA_BOSSROOM (GUESS: the room is the owner's boss's).
//   TAKE   3+ players: the owner left = the smallest live player id takes it, the others stay puppets (tnb_take_rank: each
//          waits its turn; tnb_taker_yields: two owners = the spawner, else the smaller id, keeps it).
//   TYPES  STATE + ROOM go as TNB_NET_BOSSST (23: LoK's unreliable list), the events stay on 22 (reliable).
// s328 tbatch (Neon s328 item 8): each tick's STATE / HLSTATE / ROOM records of every owned one go in ONE op 12 BATCH packet
// (sora_totk_netbatch_core.h; 3 Heartless: 60 -> 20 packets/s per friend), split only past one LoK packet. The records are the
// same bytes; the receiver takes them in order exactly as single packets (nb_take per record). Key TOTK_SORA_NETBATCH (read
// once; default 1 = batched, since Tears co-op is unreleased; 0 = one packet per record as before s328). A receiver takes both.
// s336 tpasslost (review J2 #1): LEAVE's PASS goes to one friend, who may have no copy of it (no free place, his key off). A puppet
// whose owner is still live but sends no STATE of it (1 s while his world loads, else 3 s) is now taken over in the TAKE turn by
// the copies that draw it, instead of being removed after 3 s on every copy (sora_totk_netboss_core.h tnb_owner_gone).
#pragma once
#ifdef SORA_TOTK_NET

enum { NBR_NONE = 0, NBR_OWNER, NBR_PUPPET };
#define NB_HITQ 8
#define NB_OWNER_GONE_MS 1000    // GUESS: the owner's slot not live this long = he left (LoK's 10 s quiet already dropped him)
#define NB_STATE_LOST_MS 3000    // GUESS: no STATE this long while he is still live = his copy lost it: our take-over turn starts
                                 // (s336 tpasslost; before: the puppet went). While his world loads: NB_OWNER_GONE_MS
#define NB_REMOTE_MS 2000        // a friend's STATE within this long = "his boss is out" (one boss a room)
#define NB_ROOM_LOST_MS 500      // (s327) GUESS: no ROOM this long = the puppet's orbs go off (the chandelier holds)
#define NB_GONE_KEEP_MS 3000     // (s327) a boss gone here: a late STATE of it (unreliable samples) makes no new puppet

typedef struct {
    uint8_t role, owner, target, cnt;
    uint16_t id;
    bool have, fresh, promote, kill, paid, sent_kill;
    TnbState st;
    float adv;                   // puppet: frames played here since that state
    uint64_t st_ms, gone_ms;
    int sent_slot;
    float sent_clock;
    uint8_t killer;
    struct { TnbHit h; uint8_t who; } hq[NB_HITQ];
    int nhq;
    // (s327 tcoopboss2) the puppet's room + orbs (the owner's newest ROOM), the take-over turn
    TnbRoom rm;
    bool rm_have, rm_fresh, said_room;
    uint64_t rm_ms;
    float radv;                  // KH frames played here since that ROOM
    uint8_t oph[TNB_ORBS];       // the orb phases we put on the object last update
    uint16_t spent;              // orbs that hit our Sora (off here until the owner's slot starts a new one)
    bool orbs_out;               // owner: the last ROOM had orbs (one more, empty, after the last one ends)
    uint32_t take_wait;          // puppet: this copy's turn to take it over after its owner left (ms)
    bool hl;                     // (s327 hlcoop) a common Heartless (sora_totk_nethl.h: ops 7..11, no boss rules)
    uint8_t kind;                // (s327 hlcoop) its kind when it became ours / our puppet (a place reused by another kind = gone)
    float shock_age;             // (s327 hlcoop) puppet: the owner's last shockwave age taken (sora_totk_nethl.h nh_puppet_state)
    uint16_t hits;               // (s336 tkillpay) puppet: the HITs this copy sent to its owner (its KILL pays where we took part)
} NbObj;

static struct {
    bool inited, on, log;
    bool batch;                  // (s328 tbatch) TOTK_SORA_NETBATCH: the tick's samples in one BATCH packet (default 1)
    int lab_rank;                // (s327, LAB ONLY) TOTK_SORA_NETBOSS_LABRANK: this many made-up friends with smaller ids in the take-over turn
    NbObj o[HL_MAX];
    uint8_t serial;
    uint16_t seq, hseq, remote_id;
    uint64_t next_send, remote_ms, stats_at;
    bool said_noshow, said_nokind;
    struct { uint32_t st_tx, st_rx, hit_tx, hit_rx, hit_ok, hit_drop, kill_tx, kill_rx, gone_tx, gone_rx, pass_tx, pass_rx, made, promoted,
             yielded, notlive, nokey, room_tx, room_rx, orb_spent, st_old, st_gone, demoted,
             pk_tx, batch_rx, batch_split; } st;   // (s328 tbatch: samples packets sent, batches taken, batches split)
    struct { uint16_t id; uint64_t at; } gone[4];   // (s327) bosses gone here lately
    int gone_n;
} NB;

static const char *nb_who(uint8_t player) {
    if (player == NET.me) return NET.name;
    for (int k = 0; k < NET_MAX_PEERS; k++)
        if (NET.slot[k].used && NET.slot[k].p.st != PEER_NONE && NET.slot[k].p.player == player) return NET.slot[k].p.name;
    return "?";
}
static int nb_live_slot(uint8_t player) {   // his slot while he is live here, -1 none
    for (int k = 0; k < NET_MAX_PEERS; k++)
        if (NET.slot[k].used && NET.slot[k].p.st == PEER_LIVE && NET.slot[k].p.player == player) return k;
    return -1;
}
static bool nb_peer_playing(int k, float feet_m[3]) {   // a live friend in this world (not loading / dead / DOWNED, same map)
    const NetPeerSlot *sl = &NET.slot[k];
    if (!sl->used || sl->p.st != PEER_LIVE || sl->p.n <= 0 || sl->hidden) return false;
    const NetSnap *s = &sl->p.ring[sl->p.n - 1];
    if (s->flags & (NF_LOADING | NF_DEAD | NF_DOWNED)) return false;
    if (feet_m) memcpy(feet_m, s->feet, 3 * sizeof(float));
    return true;
}

// ---- out
static void nb_send(int k, int type, const uint8_t *body, int n) {   // k < 0 = everyone; type: the events' 22 / the samples' 23
    if (!NET.on || n <= 0) return;
    uint8_t b[NET_HDR + TNB_PKT_BODY];   // (s328 tbatch: a whole batch)
    if (n > TNB_PKT_BODY) return;
    int h = net_hdr(b, type, NET.me, ++NB.seq);
    memcpy(b + h, body, (size_t)n);
    if (k >= 0) { if (NET.slot[k].used && NET.slot[k].ip) net_send_to(NET.slot[k].ip, NET.slot[k].port, b, h + n); return; }
    NetAddr d[NET_DESTS_MAX];
    net_send_all(d, net_dests(d, false), b, h + n);
}
static void nb_note(int k, int op, uint16_t id, uint8_t a, uint8_t bb, const float pos[3]) {   // (s327 hlcoop: op 9..11 = a Heartless's)
    bool hl = tnh_is_hl((uint8_t)op);
    TnbNote m = {.op = (uint8_t)(hl ? op - TNH_OP0 : op), .id = id, .a = a, .b = bb};
    if (pos) memcpy(m.pos, pos, sizeof m.pos);
    uint8_t body[TNB_BODY_MAX];
    int n = tnb_pack_note(body, sizeof body, &m);
    nb_send(k, TNB_NET_BOSS, body, hl ? tnh_mark(body, n) : n);
}
#ifndef TNB_NETBOSS_DEFAULT
#define TNB_NETBOSS_DEFAULT 1   // (s331 coopflip2) TOTK_SORA_NETBOSS unset = ON: merged-tree rounds s1 + s2 PASSED (cf_s1_0929, cf_s2_0931); =0 = off
#endif
#ifndef TNH_NETHL_DEFAULT
#define TNH_NETHL_DEFAULT 1     // (s328 coopflip) TOTK_SORA_NETHL unset = on (sora_totk_nethl.h nh_init)
#endif
#include "sora_totk_nethl.h"   // (s327 hlcoop: the common Heartless on this machinery; uses NB / nb_who / nb_live_slot / nb_note)

// ---- (s327 tcoopboss2) bosses gone here lately (a late sample of one makes no new puppet)
static void nb_gone_add(uint16_t id) {
    int k = NB.gone_n++ % 4;
    NB.gone[k].id = id, NB.gone[k].at = GetTickCount64();
}
static bool nb_gone_recent(uint16_t id, uint64_t now) {
    for (int k = 0; k < 4; k++) if (NB.gone[k].at && NB.gone[k].id == id && now - NB.gone[k].at < NB_GONE_KEEP_MS) return true;
    return false;
}
// (s327) this copy's turn after the owner `left`: live friends (not loading) with a smaller player id go first
static int nb_take_rank(uint8_t left) {
    uint8_t ids[NET_MAX_PEERS];
    int m = 0;
    for (int k = 0; k < NET_MAX_PEERS; k++) {
        const NetPeerSlot *sl = &NET.slot[k];
        if (!sl->used || sl->p.st != PEER_LIVE || sl->p.player == NET.me) continue;
        if (sl->p.n > 0 && (sl->p.ring[sl->p.n - 1].flags & NF_LOADING)) continue;
        ids[m++] = sl->p.player;
    }
    return tnb_take_rank(NET.me, left, ids, m) + NB.lab_rank;
}

// ---- (s327 tcoopboss2) the room + orbs
_Static_assert(HL_DT_ORBS == TNB_ORBS, "ROOM carries every orb of LoK's call_dark_zako (sora_boss_core.h HL_DT_ORBS)");
// the friend's chandelier bake for the owner's room (once; hl_room_load reads the bossroom key: the owner's room decides here)
static bool nb_chand_ready(NbObj *n) {
    if (HLRM.id > 0) return true;
    if (!HLRM.tried) {
        int was = g_hl_dt_room;
        g_hl_dt_room = 1;
        hl_room_load();
        g_hl_dt_room = was;
    }
    if (HLRM.id <= 0 && !n->said_room) n->said_room = true, LOG("[netboss] boss %04x has its ballroom: no chandelier bake here (the lines above say why): not drawn", n->id);
    return HLRM.id > 0;
}
// we run it now (taken over / passed): its ballroom acts on as the owner had them (the chandelier only with our bake in)
static void nb_room_own(int i) {
    NbObj *n = &NB.o[i];
    HlObj *o = &HL.o[i];
    if (o->kind != HL_DTHORN || !n->rm_have || !(n->rm.flags & TNBR_ROOM)) return;
    o->dt_room = true, o->dt_chand = (n->rm.flags & TNBR_CHAND) && nb_chand_ready(n) && g_hl_ch_mi;
    o->spin_cool = 0, o->cw_ph = 0, o->room_ev = 0;
    if (o->dt_chand && o->ch_act != HL_CH_REST) hl_ch_set(o, HL_CH_REST);   // (GUESS: its brain starts again from mode_battle: the lamp back up)
}
// back to a puppet of `player` (its spawner is back / a smaller taker): no brain, no ballroom acts of its own here
static void nb_demote(int i, uint8_t player, const char *why) {
    NbObj *n = &NB.o[i];
    n->role = NBR_PUPPET, n->owner = player, n->gone_ms = 0, n->promote = false, n->have = false, n->rm_have = false, n->spent = 0;
    HL.o[i].dt_room = HL.o[i].dt_chand = false;
    for (int k = 0; k < HL_DT_ORBS && k < TNB_ORBS; k++) n->oph[k] = HL.o[i].orb[k].ph;   // (its orbs now: the owner's next ROOM replaces them)
    NB.st.demoted++;
    LOG("[netboss] boss %04x: %s (%s; puppet #%d here)", n->id, why, nb_who(player), i);
}
// (s328 tbatch) one sample record out: into this tick's batch (key on), or alone as before s328 (key off). A full batch goes
// out first and a new one starts; a record the batch refuses (never: the owner's own values) goes alone as before.
static void nb_sample_out(TnbBatch *w, uint8_t *bb, const uint8_t *rec, int n) {
    if (n <= 0) return;
    int r = NB.batch ? tnb_batch_add(w, rec, n) : -1;
    if (r == 0) {
        nb_send(-1, TNB_NET_BOSSST, bb, tnb_batch_end(w)), NB.st.pk_tx++, NB.st.batch_split++;
        tnb_batch_begin(w, bb, TNB_PKT_BODY);
        r = tnb_batch_add(w, rec, n);
    }
    if (r < 0) nb_send(-1, TNB_NET_BOSSST, rec, n), NB.st.pk_tx++;
}
// owner: ROOM right behind each Dark Thorn STATE (its chandelier, its live orbs; one empty one after the last orb ends)
static void nb_send_room(int i, TnbBatch *w, uint8_t *bb) {
    NbObj *n = &NB.o[i];
    const HlObj *o = &HL.o[i];
    TnbRoom r;
    memset(&r, 0, sizeof r);
    r.id = n->id, r.flags = (uint8_t)((o->dt_room ? TNBR_ROOM : 0) | (o->dt_chand ? TNBR_CHAND : 0));
    r.ch_act = (uint8_t)(o->ch_act < 0 ? 0 : o->ch_act > TNB_CH_MAX ? TNB_CH_MAX : o->ch_act), r.ph = (uint8_t)(o->ph < 0 ? 0 : o->ph > 255 ? 255 : o->ph);
    r.ch_slot = (int16_t)o->ch_slot, r.ch_clock = o->ch_clock, r.ch_y = o->ch_y, r.ch_face = o->ch_face, r.room_yaw = o->room_yaw;
    memcpy(r.center, o->center, sizeof r.center);
    for (int k = 0; k < HL_DT_ORBS && k < TNB_ORBS; k++) {
        if (o->orb[k].ph < TNB_ORB_PUDDLE || o->orb[k].ph > TNB_ORB_FLY) continue;
        TnbOrb *b = &r.orb[r.n++];
        b->k = (uint8_t)k, b->ph = o->orb[k].ph;
        memcpy(b->p, o->orb[k].p, sizeof b->p), memcpy(b->d, o->orb[k].d, sizeof b->d);
    }
    if (!r.flags && !r.n && !n->orbs_out) return;   // (no room, no orbs now or just before: nothing to say)
    n->orbs_out = r.n > 0;
    uint8_t body[TNB_BODY_MAX];
    nb_sample_out(w, bb, body, tnb_pack_room(body, sizeof body, &r));
    NB.st.room_tx++;
}
// puppet, after its STATE: the owner's orbs on our object (hl_orbs_late then draws them + tests them on OUR Sora) and its
// chandelier drawn as his (+ the spin's hits on our Sora; a Guard / Reflect of it does NOT knock his boss off: Question)
static void nb_apply_room(int i, float kh, const float tg[3]) {
    NbObj *n = &NB.o[i];
    HlObj *o = &HL.o[i];
    if (o->kind != HL_DTHORN) return;
    uint64_t now = GetTickCount64();
    o->orb_ev = 0, o->room_ev = 0;
    if (n->rm_fresh) n->radv = 0;
    else n->radv += kh;
    n->rm_fresh = false;
    bool live = n->rm_have && now - n->rm_ms <= NB_ROOM_LOST_MS;
    const TnbOrb *samp[TNB_ORBS] = {0};
    if (live) for (int j = 0; j < n->rm.n; j++) samp[n->rm.orb[j].k] = &n->rm.orb[j];
    for (int k = 0; k < HL_DT_ORBS && k < TNB_ORBS; k++) {
        bool sp = (n->spent >> k) & 1, was = sp;
        uint8_t now_ph = o->orb[k].ph, ph = tnb_orb_merge(samp[k] ? samp[k]->ph : TNB_ORB_OFF, now_ph, n->oph[k], &sp);
        if (sp && !was) NB.st.orb_spent++;
        n->spent = (uint16_t)(sp ? n->spent | 1u << k : n->spent & ~(1u << k));
        if (ph && samp[k]) {
            tnb_orb_at(samp[k], n->radv, o->orb[k].p);
            memcpy(o->orb[k].d, samp[k]->d, sizeof o->orb[k].d);
            o->orb[k].base_y = o->pos[1];
        }
        if (ph != now_ph) o->orb[k].ph = ph, o->orb_ev |= 1 << k, o->ev |= HLE_ORB;
        n->oph[k] = ph;
    }
    if (!n->rm_have || !(n->rm.flags & TNBR_ROOM)) { if (HLRM.shown) hl_room_off(); return; }
    memcpy(o->center, n->rm.center, sizeof o->center);   // (the room's frame too: a take-over runs its ballroom acts from it)
    o->room_yaw = n->rm.room_yaw, o->ch_act = n->rm.ch_act, o->ch_slot = n->rm.ch_slot, o->ph = n->rm.ph;
    o->ch_clock = tnb_clock(n->rm.ch_clock, n->radv, g_hl_ch_mi ? hl_frames(g_hl_ch_mi, o->ch_slot, 60) : 0,
                            o->ch_act == HL_CH_REST || o->ch_act == HL_CH_RIDE, 0);
    o->ch_y = n->rm.ch_y, o->ch_face = n->rm.ch_face;
    if (!(n->rm.flags & TNBR_CHAND) || !nb_chand_ready(n)) { if (HLRM.shown) hl_room_off(); return; }
    float to_u = KH_SCALE;
    float org[3];
    hl_dt_ch_origin(o, org);
    float at[3] = {org[0] * to_u, org[1] * to_u, org[2] * to_u};
    HL.pose(HLRM.id, o->ch_slot, o->ch_clock, at, o->ch_face, to_u);
    if (HL.shadow) HL.shadow(HLRM.id, HL.ray_y[i], 0);
    if (!HLRM.shown && NB.log) LOG("[netboss] %s's Dark Thorn (boss %04x): its chandelier drawn here (motion %d, %.0f cm over its place)", nb_who(n->owner), n->id, o->ch_slot, o->ch_y);
    HLRM.shown = true;
    if (o->spin_cool > 0) o->spin_cool -= kh;   // (the spin's atkp 536 Interval, counted here: the core's tick does not run on a puppet)
    if (hl_dt_spin_live(o) && o->spin_cool <= 0) {
        float c[3];
        hl_room_spin_c(o, c);
        if (hl_dt_spin_hits(c, tg, KH_SORA_PART_H, KH_SORA_PART_R)) {
            memcpy(g_hl_room_from, c, sizeof g_hl_room_from);
            o->spin_cool = HL_DT_SPIN_IV;
            int why = hl_atk_hit_ex(i, NULL, &HL_DT_ROOM_ATKP[1], "chandelier spin", to_u, HL_HIT_ROOM);
            if (why == HLB_GUARD || why == HLB_REFLECT)
                LOG("[netboss] %s's Dark Thorn: its spin was %s here: chandelier_ref runs on its owner's copy only (not sent: Question)", nb_who(n->owner), hl_block_name(why));
        }
    }
}

// ---- the heartless.h hooks
static bool nb_spawn_ok(int kind) {
    if (!hl_boss_of(kind)) return nh_spawn_ok(kind);   // (s327 hlcoop: the common Heartless: TOTK_SORA_NETHL; no boss rule below)
    if (!NB.on || kind != HL_DTHORN) return false;   // (slice 1: Dark Thorn only)
    for (int i = 0; i < HL_MAX; i++)
        if (NB.o[i].role == NBR_PUPPET && HL.o[i].used && !NB.o[i].hl) { LOG("[netboss] spawn refused: %s's Dark Thorn is out (one boss a room)", nb_who(NB.o[i].owner)); return false; }
    uint64_t now = GetTickCount64();
    if (NB.remote_ms && now - NB.remote_ms < NB_REMOTE_MS) { LOG("[netboss] spawn refused: a friend's boss (%04x) is out (one boss a room)", NB.remote_id); return false; }
    return true;
}
// the owner's brain target: the nearest player who can be hit (tg in / out, KH cm)
static void nb_target(int i, float tg[3]) {
    NbObj *n = &NB.o[i];
    const HlObj *o = &HL.o[i];
    float c[1 + NET_MAX_PEERS][3];
    bool ok[1 + NET_MAX_PEERS];
    uint8_t who[1 + NET_MAX_PEERS];
    int m = 0;
    memcpy(c[0], tg, sizeof c[0]), ok[0] = !NET.dead && !NET.downed, who[m++] = NET.me;
    for (int k = 0; k < NET_MAX_PEERS; k++) {
        float f[3];
        if (!nb_peer_playing(k, f)) continue;
        c[m][0] = f[0] / KH_SCALE, c[m][1] = f[1] / KH_SCALE, c[m][2] = f[2] / KH_SCALE, ok[m] = true, who[m++] = NET.slot[k].p.player;
    }
    int p = tnb_pick(o->pos, (const float (*)[3])c, ok, m);
    if (p < 0) p = 0;
    memcpy(tg, c[p], sizeof c[p]);
    if (who[p] != n->target && nb_lg(n)) LOG("[netboss] %s #%d chases %s now (%.0f cm away)", hl_kind(o)->name, i, nb_who(who[p]), hypotf(c[p][0] - o->pos[0], c[p][2] - o->pos[2]));
    n->target = who[p];
}
// the owner: a friend's queued hits, as hl_hit_obj after its damage (the core's reaction, death)
static void nb_apply_hits(int i) {
    NbObj *n = &NB.o[i];
    HlObj *o = &HL.o[i];
    for (int q = 0; q < n->nhq; q++) {
        const TnbHit *h = &n->hq[q].h;
        if (!hl_hittable(o)) {
            NB.st.hit_drop++;
            if (nb_ev(n)) LOG("[netboss] HIT #%u from %s on %s #%d not applied: it cannot be hit now (act %s, HP %d)", h->hseq, nb_who(n->hq[q].who), hl_kind(o)->name, i, hl_act_name(o), o->hp);
            continue;
        }
        int before = o->hp;
        n->killer = n->hq[q].who;
        o->in_finish = (h->flags & TNBH_FINISH) != 0;
        hl_take_hit_ex(o, HL_MI_OF(o), h->dmg, h->react, h->element, h->atkp, h->from, h->from);
        o->in_finish = false;
        int ev = o->ev;
        HL.nhits_in++, NB.st.hit_ok++;
        if (nb_ev(n)) LOG("[netboss] HIT #%u from %s on %s #%d (%s, atkp %u, reaction %u, element %u%s): KH %d: HP %d -> %d / %d (shared)%s", h->hseq,
            nb_who(n->hq[q].who), hl_kind(o)->name, i, h->src ? "spell" : "blade", h->atkp, h->react, h->element, h->flags & TNBH_FINISH ? ", finisher" : "",
            h->dmg, before, o->hp, o->hp_max, ev & HLE_KILLED ? ": KILLED" : "");
        if (ev & HLE_FX) hl_fx_start(i, o->fx_req, false, KH_SCALE, "angry");
        if (ev & HLE_KILLED) { if (n->hl) nh_kill_pay(i, n->killer); else hl_pay(o, i, KH_SCALE); }   // (s327 hlcoop: LoK's shared-EXP rule)
        n->killer = NET.me;
    }
    n->nhq = 0;
}
// the puppet: the newest STATE on the object (the draw, the windows and the SE triggers read it after this)
static void nb_apply_state(int i, float kh) {
    NbObj *n = &NB.o[i];
    HlObj *o = &HL.o[i];
    const TnbState *s = &n->st;
    o->ev = 0, o->mot_new = false;
    if (!n->have) { o->hidden = true; return; }
    float sp = s->mspeed > 0 ? s->mspeed : 1;
    if (n->fresh) n->adv = 0;
    else n->adv += kh * sp;
    bool loop = (s->flags & TNBF_LOOP) != 0;
    float c = tnb_clock(s->clock, n->adv, hl_frames(HL_MI_OF(o), s->slot, 0), loop, s->lp);
    bool newmot = s->slot != o->slot || (n->fresh && (s->flags & TNBF_NEWMOT));
    if (newmot) {
        if (o->slot >= 0 && s->blend_n > 0) o->from_slot = o->slot, o->from_clock = o->clock, o->blend_n = s->blend_n;
        else o->blend_n = 0;
        o->mot_new = true;
    }
    if (newmot || c + 0.5f < o->clock) o->hit_mask = 0, o->win_mask = 0, memset(o->cool, 0, sizeof o->cool);   // (a new pass: its windows open again here)
    o->slot = s->slot, o->clock = c, o->loop = loop, o->ended = (s->flags & TNBF_ENDED) != 0, o->lp = s->lp;
    o->act = s->act, o->level = s->level, o->hp = s->hp, o->hp_max = s->hp_max;
    o->hidden = (s->flags & TNBF_HIDDEN) != 0, o->shadow_move = (s->flags & TNBF_SHADOW) != 0, o->nocoll = (s->flags & TNBF_NOCOLL) != 0;
    o->aloft = (s->flags & TNBF_ALOFT) != 0, o->nocontrol = (s->flags & TNBF_NOCONTROL) != 0, o->angry = (s->flags & TNBF_ANGRY) != 0;
    o->alpha = s->alpha, o->root_y = s->root_y, o->mspeed = s->mspeed;
    o->shock_t = s->shock_t >= 0 ? s->shock_t + n->adv : -1;
    memcpy(o->shock_c, s->shock_c, sizeof o->shock_c);
    tnb_follow(o->pos, s->pos);
    o->face = tnb_yaw_lerp(o->face, s->face, 0.5f);
    o->floor_y = o->pos[1];
    HL.ray_y[i] = o->pos[1] * KH_SCALE, HL.ray_ok[i] = true;
    o->tgt_d = hypotf(o->pos[0] - HL.body[0] / KH_SCALE, o->pos[2] - HL.body[2] / KH_SCALE);
    nh_puppet_state(i);   // (s327 hlcoop: a Heartless's new shockwave hits our Sora again)
    n->fresh = false;
}
// the owner left / passed it on: our puppet runs its own brain from here (mode_battle at its HP; dead = its dead act)
static void nb_promote(int i, const float tg[3]) {
    NbObj *n = &NB.o[i];
    HlObj *o = &HL.o[i];
    uint8_t was = n->owner;
    n->role = NBR_OWNER, n->owner = NET.me, n->promote = false, n->killer = NET.me, n->sent_slot = -1;
    nb_room_own(i);   // (s327: its ballroom acts run here now, when the owner's had them and our chandelier bake is in)
    hl_act_clear(o);
    o->nocontrol = false, o->nc_next = 0, o->hidden = false;
    o->aloft = o->nocoll = false;   // (s327: taken mid wall jump / chandelier ride: on its floor again; GUESS)
    hl_act_start(o, HL_MI_OF(o), tg, o->hp > 0 ? HLA_MODE_BATTLE : HLA_DEAD);
    NB.st.promoted++;
    if (nb_ev(n)) LOG("[netboss] %s's %s (boss %04x) runs HERE now (puppet #%d -> owner): act %s, HP %d / %d", nb_who(was), hl_kind(o)->name, n->id, i,
        hl_act_name(o), o->hp, o->hp_max);
}
// (s336 tkillpay, review J3 #2) the puppet's KILL: did this copy take part in the fight (netboss_core tnb_kill_part: a HIT of
// ours went to its owner, or our Sora stands near the puppet now)? < 0 = no: no reward here. dist = m to it (-1 = not known)
static int nb_kill_part(int i, float *dist) {
    const NbObj *n = &NB.o[i];
    TnbKillIn k;
    memset(&k, 0, sizeof k);
    k.hit = n->hits > 0, k.have_me = NET.have_feet, k.r = n->hl ? (float)g_sharexp_r : TNB_KILL_NEAR_M;
    memcpy(k.me, NET.feet, sizeof k.me);
    for (int c = 0; c < 3; c++) k.at[c] = HL.o[i].pos[c] * KH_SCALE;
    return tnb_kill_part(&k, dist);
}
static int nb_tick_hook(int i, float kh, float tg[3]) {
    NbObj *n = &NB.o[i];
    if (n->role == NBR_OWNER) { nb_apply_hits(i); nb_target(i, tg); return 0; }
    if (n->role != NBR_PUPPET) return 0;
    if (n->promote) { nb_promote(i, tg); nb_target(i, tg); return 0; }
    if (n->kill && !n->paid) {   // (the owner's KILL: our own kill pay, the boss reward in OUR save)
        n->paid = true;
        float d;
        if (nb_kill_part(i, &d) < 0) {   // (s336 tkillpay: we sent no HIT of it and are not near it: its death effect only)
            const HlObj *o = &HL.o[i];
            float at[3] = {o->pos[0] * KH_SCALE, o->pos[1] * KH_SCALE + 0.3f, o->pos[2] * KH_SCALE};
            hl_death_fx(i, at, KH_SCALE);
            if (nb_ev(n)) LOG("[netboss] KILL of %s's %s (%s %04x, landed by %s): NO reward here (no HIT of ours went to it and it is %.0f m "
                              "from us, -1 = not known; within %.0f m pays), its death effect only", nb_who(n->owner), hl_kind(o)->name, nb_what(n), n->id,
                              nb_who(n->killer), (double)d, (double)(n->hl ? (float)g_sharexp_r : TNB_KILL_NEAR_M));
        } else if (n->hl) nh_kill_pay(i, n->killer);   // (s327 hlcoop: a Heartless: LoK's shared-EXP rule)
        else {
            LOG("[netboss] KILL of %s's %s (boss %04x, landed by %s): paid here too", nb_who(n->owner), hl_kind(&HL.o[i])->name, n->id, nb_who(n->killer));
            hl_pay(&HL.o[i], i, KH_SCALE);
        }
    }
    nb_apply_state(i, kh);
    nb_apply_room(i, kh, tg);   // (s327: the owner's chandelier + orbs here)
    return 1;
}
static bool nb_hit_hook(int i, int dmg, int react, int element, int atkp, const float from_u[3]) {
    NbObj *n = &NB.o[i];
    if (n->role != NBR_PUPPET) return false;
    HlObj *o = &HL.o[i];
    int k = nb_live_slot(n->owner);
    if (k < 0) { NB.st.hit_drop++; if (nb_ev(n)) LOG("[netboss] hit on %s's %s dropped: he is not live here", nb_who(n->owner), hl_kind(o)->name); return true; }
    TnbHit h = {.id = n->id, .dmg = dmg < 1 ? 1 : dmg > TNB_DMG_MAX ? TNB_DMG_MAX : dmg, .react = (uint8_t)react, .element = (uint8_t)element,
                .atkp = (uint16_t)atkp, .flags = o->in_finish ? TNBH_FINISH : 0, .hseq = ++NB.hseq, .src = element ? 1 : 0};
    for (int c = 0; c < 3; c++) h.from[c] = from_u[c] / KH_SCALE;
    uint8_t body[TNB_BODY_MAX];
    int len = tnb_pack_hit(body, sizeof body, &h);
    nb_send(k, TNB_NET_BOSS, body, n->hl ? tnh_mark(body, len) : len);   // (s327 hlcoop: a Heartless's = op 8)
    NB.st.hit_tx++;
    if (n->hits < 0xffff) n->hits++;   // (s336 tkillpay: this copy fights it: its KILL pays here, nb_kill_part)
    if (nb_ev(n)) LOG("[netboss] HIT #%u on %s's %s #%d sent to its owner: KH %d (%s, atkp %d, reaction %d, element %d%s); its HP here %d / %d", h.hseq, nb_who(n->owner),
        hl_kind(o)->name, i, h.dmg, h.src ? "spell" : "blade", atkp, react, element, h.flags ? ", finisher" : "", o->hp, o->hp_max);
    return true;
}
static void nb_killed_hook(int i) {
    NbObj *n = &NB.o[i];
    if (n->role != NBR_OWNER || n->sent_kill) return;
    const HlObj *o = &HL.o[i];
    n->sent_kill = true;
    nb_note(-1, nb_op(n, TNB_KILL), n->id, (uint8_t)o->kind, n->killer, o->pos);
    NB.st.kill_tx++;
    if (nb_ev(n)) LOG("[netboss] KILL of %s (boss %04x) sent: landed by %s", hl_kind(o)->name, n->id, nb_who(n->killer));
}

// ---- in: a friend's boss here as a puppet (the bake loaded + one draw actor, as hl_spawn_live)
static int nb_make_puppet(const TnbState *s, uint8_t owner, bool hl) {   // (s327 hlcoop: hl = a common Heartless, op 7)
    if (hl) return nh_make_puppet(s, owner);
    if (s->kind != HL_DTHORN) { if (!NB.said_nokind) NB.said_nokind = true, LOG("[netboss] %s's boss kind %u: not Dark Thorn, not shown (slice 1)", nb_who(owner), s->kind); return -1; }
    if (!hl_on() || !g_boss || !g_tnet_drove) {   // (g_tnet_drove: this update drove the world; LoK clears NET.driven inside net_frame)
        if (!NB.said_noshow) NB.said_noshow = true, LOG("[netboss] %s's Dark Thorn is out: NOT shown here (%s)", nb_who(owner), !g_boss ? "TOTK_SORA_BOSS is 0" : "no world");
        return -1;
    }
    int i = 0;
    while (i < HL_MAX && HL.o[i].used) i++;
    if (i >= HL_MAX || hl_actor(s->kind, i) <= 0) { LOG("[netboss] %s's Dark Thorn: no free place / draw actor here", nb_who(owner)); return -1; }
    return nb_puppet_at(i, s, owner, false);
}
// the puppet in place i (free, its draw actor loaded): the kind's spawn (its state is the owner's from the next STATE on)
static int nb_puppet_at(int i, const TnbState *s, uint8_t owner, bool hl) {
    hl_hide(i), hl_fx_drop(i);
    int lv = s->level < 1 ? 1 : s->level > 99 ? 99 : s->level;
    float tg[3] = {HL.body[0] / KH_SCALE, HL.body[1] / KH_SCALE, HL.body[2] / KH_SCALE};
    HlObj *o = &HL.o[i];
    hl_spawn(o, s->kind, s->pos, s->face, lv, (int)SL_LVPM[lv - 1].hp_mul, (uint32_t)GetTickCount64() * 2654435761u, &HL_MIK[s->kind], tg);
    o->dt_room = o->dt_chand = false;   // (slice 1: its ballroom acts run on the owner only)
    HL.ray_y[i] = s->pos[1] * KH_SCALE, HL.ray_ok[i] = true, HL.ray_at[i] = 0, HL.hit_swing[i] = -1, HL.blend_t[i] = -1, HL.said_slot[i] = -1;
    NbObj *n = &NB.o[i];
    memset(n, 0, sizeof *n);
    n->role = NBR_PUPPET, n->owner = owner, n->id = s->id, n->target = 0xff, n->sent_slot = -1;
    n->hl = hl, n->kind = s->kind, n->shock_age = -1;   // (s327 hlcoop)
    NB.st.made++;
    if (nb_ev(n)) LOG("[netboss] %s's %s (%s %04x) here: puppet #%d at %.2f %.2f %.2f, KH LV%d, HP %d / %d, act %s, draw actor %d", nb_who(owner),
        hl_kind(o)->name, nb_what(n), s->id, i, s->pos[0] * KH_SCALE, s->pos[1] * KH_SCALE, s->pos[2] * KH_SCALE, lv, s->hp, s->hp_max,
        s->act < HLA_N ? HL_ACT_NAME[s->act] : "?", HL.actor[s->kind][i]);
    return i;
}
static void nb_drop_local(int i, const char *why) {   // a boss here goes now (no line of the heartless file: ours)
    HlObj *o = &HL.o[i];
    if (o->used) o->used = false, o->hidden = true, hl_hide(i), hl_fx_drop(i);
    if (o->kind == HL_DTHORN) hl_room_off();
    if (nb_ev(&NB.o[i])) LOG("[netboss] %s #%d removed here (%s)", hl_kind(o)->name, i, why);
    nb_gone_add(NB.o[i].id);
    NB.o[i].role = NBR_NONE;
}
static int nb_find(uint16_t id, int role) {
    for (int i = 0; i < HL_MAX; i++) if (NB.o[i].role == role && NB.o[i].id == id && (role != NBR_PUPPET || HL.o[i].used)) return i;
    return -1;
}
static void nb_take(int k, uint8_t player, const uint8_t *b, int n, uint64_t now) {
    if (n >= 1 && b[0] == TNB_BATCH) {   // (s328 tbatch: each record in order, exactly as if it came alone; checked whole in the catch)
        NB.st.batch_rx++;
        int off = 0, rn;
        const uint8_t *r = NULL;
        while ((rn = tnb_batch_next(b, n, &off, &r)) > 0) nb_take(k, player, r, rn, now);
        return;
    }
    uint8_t hb[TNB_STATE_LEN];
    bool hl = tnh_is_hl(b[0]);   // (s327 hlcoop: a common Heartless's op 7..11 = the boss body; its own key, no boss rule)
    if (hl ? !NH.on : !NB.on) { NB.st.nokey++; return; }
    if (hl && (n = tnh_to_boss(b, n, hb, (int)sizeof hb)) < 0) return;
    if (hl) b = hb;
    if (b[0] == TNB_STATE) {
        TnbState s;
        if (!tnb_unpack_state(b, n, &s)) return;
        NB.st.st_rx++;
        if (!hl) NB.remote_id = s.id, NB.remote_ms = now;   // (s327 hlcoop: "one boss a room" counts the bosses only)
        int mo = nb_find(s.id, NBR_OWNER);
        if (mo >= 0 && !tnb_same_one(NB.o[mo].hl, NB.o[mo].kind, hl, s.kind)) return;   // (an id of the other machinery: never ours; s336
                                                                                         //  tbossid: nor another kind's = an id used again: we keep running ours)
        if (mo >= 0) {   // (we run it: we took it over / it was passed to us)
            if (!tnb_taker_yields(NET.me, player, s.id)) return;   // (s327: we keep it: ours is the spawner's / the smaller id; he yields on ours)
            nb_demote(mo, player, (s.id >> 8) == player ? "its spawner is back: it runs there again" : "two took it over: the smaller player id keeps it");
        }
        int i = nb_find(s.id, NBR_PUPPET);
        if (i >= 0 && !tnb_same_one(NB.o[i].hl, NB.o[i].kind, hl, s.kind)) return;   // (s327 hlcoop: not the one we draw)
        if (i >= 0 && NB.o[i].have && NB.o[i].owner == player && !tnb_cnt_newer(s.cnt, NB.o[i].st.cnt)) { NB.st.st_old++; return; }   // (s327: late / twice)
        if (i < 0 && nb_gone_recent(s.id, now)) { NB.st.st_gone++; return; }   // (s327: a late sample of a boss gone here)
        if (i < 0) {
            for (int m = 0; m < HL_MAX && !hl; m++)   // (two at once: the smaller id stays; s327 hlcoop: bosses only)
                if (NB.o[m].role == NBR_OWNER && HL.o[m].used && !NB.o[m].hl) {
                    if (tnb_keep_mine(NB.o[m].id, s.id)) return;
                    NB.st.yielded++;
                    nb_note(-1, TNB_GONE, NB.o[m].id, TNBG_YIELD, 0, NULL);
                    nb_drop_local(m, "yielded: the friend's boss was out first (smaller id)");
                }
            i = nb_make_puppet(&s, player, hl);
            if (i < 0) return;
        }
        NbObj *o = &NB.o[i];
        o->st = s, o->have = o->fresh = true, o->st_ms = now, o->owner = player;
    } else if (b[0] == TNB_ROOM) {   // (s327) the owner's chandelier + orbs: on our puppet of it
        TnbRoom r;
        if (!tnb_unpack_room(b, n, &r)) return;
        NB.st.room_rx++;
        int i = nb_find(r.id, NBR_PUPPET);
        if (i < 0 || NB.o[i].owner != player) return;   // (no puppet yet: its STATE makes it; another taker's: his STATE decides)
        NB.o[i].rm = r, NB.o[i].rm_have = NB.o[i].rm_fresh = true, NB.o[i].rm_ms = now;
    } else if (b[0] == TNB_HIT) {
        TnbHit h;
        if (!tnb_unpack_hit(b, n, &h)) return;
        NB.st.hit_rx++;
        int i = nb_find(h.id, NBR_OWNER);
        if (i >= 0 && NB.o[i].hl != hl) i = -1;
        if (i < 0 || NB.o[i].nhq >= NB_HITQ) { NB.st.hit_drop++; if (!hl || NH.log) LOG("[netboss] HIT #%u from %s for boss %04x dropped (%s)", h.hseq, nb_who(player), h.id, i < 0 ? "not ours" : "queue full"); return; }
        NB.o[i].hq[NB.o[i].nhq].h = h, NB.o[i].hq[NB.o[i].nhq++].who = player;
    } else {
        TnbNote m;
        if (!tnb_unpack_note(b, n, &m)) return;
        int i = nb_find(m.id, NBR_PUPPET);
        if (i >= 0 && NB.o[i].hl != hl) i = -1;
        if (m.op == TNB_KILL) {
            NB.st.kill_rx++;
            if (i >= 0) NB.o[i].kill = true, NB.o[i].killer = tnb_kill_by(m.b, NET.me, player, NB.o[i].hits > 0);   // (s336 tkillpay: "our kill" = we sent a HIT)
            else if (!hl || NH.log) LOG("[netboss] KILL of %s's boss %04x: it was not on screen here: no reward here", nb_who(player), m.id);
        } else if (m.op == TNB_GONE) {
            NB.st.gone_rx++;
            if (!hl) NB.remote_ms = 0;
            nb_gone_add(m.id);
            if (i >= 0) nb_drop_local(i, m.a == TNBG_YIELD ? "its owner yielded to another boss" : m.a == TNBG_LOAD ? "its owner's world loads" : m.a == TNBG_KEY ? "its owner's key went off" : "its owner removed it");
        } else if (m.op == TNB_PASS) {
            NB.st.pass_rx++;
            if (i >= 0 && m.a == NET.me) { NB.o[i].promote = true; if (nb_ev(&NB.o[i])) LOG("[netboss] %s passed %s %04x to us", nb_who(player), nb_what(&NB.o[i]), m.id); }
            else if (i >= 0) NB.o[i].owner = m.a;   // (a third player: the new owner's STATEs follow)
        }
    }
    (void)k;
}
static void nb_drain(uint64_t now) {
    if (TNBQ.unbad) { NET.st.bad -= NET.st.bad >= TNBQ.unbad ? TNBQ.unbad : NET.st.bad; TNBQ.unbad = 0; }   // (never bad: LoK's count back)
    while (TNBQ.count > 0) {
        int h = TNBQ.head;
        TNBQ.head = (TNBQ.head + 1) % TNBQ_N, TNBQ.count--;
        if (!NB.on && !NH.on) { NB.st.nokey++; continue; }   // (s327 hlcoop: each op's own key: nb_take)
        uint8_t pl = TNBQ.q[h].player;
        int k = netslot_find(NET.slot, NET_MAX_PEERS, TNBQ.q[h].ip, TNBQ.q[h].port, pl);
        if (k < 0 || NET.slot[k].p.st != PEER_LIVE || NET.slot[k].p.player != pl || pl == NET.me) { NB.st.notlive++; continue; }   // (only a live friend's own slot)
        nb_take(k, pl, TNBQ.q[h].b, TNBQ.q[h].n, now);
    }
}

// ---- out: STATE 20 Hz of the bosses we own
static void nb_send_states(uint64_t now) {
    if (now < NB.next_send) return;
    NB.next_send = now + TNB_STATE_MS;
    bool any = false;
    for (int k = 0; k < NET_MAX_PEERS && !any; k++) any = NET.slot[k].used && NET.slot[k].p.st == PEER_LIVE;
    if (!any) return;
    uint8_t bb[TNB_PKT_BODY];   // (s328 tbatch: this tick's batch)
    TnbBatch w;
    tnb_batch_begin(&w, bb, (int)sizeof bb);
    for (int i = 0; i < HL_MAX; i++) {
        NbObj *n = &NB.o[i];
        const HlObj *o = &HL.o[i];
        if (n->role != NBR_OWNER || !o->used) continue;
        TnbState s;
        memset(&s, 0, sizeof s);
        s.id = n->id, s.kind = (uint8_t)o->kind, s.act = (uint8_t)o->act, s.level = (uint8_t)o->level, s.target = n->target, s.cnt = ++n->cnt;
        s.flags = (uint16_t)((o->hidden ? TNBF_HIDDEN : 0) | (o->shadow_move ? TNBF_SHADOW : 0) | (o->nocoll ? TNBF_NOCOLL : 0) | (o->aloft ? TNBF_ALOFT : 0) |
                             (o->nocontrol ? TNBF_NOCONTROL : 0) | (o->angry ? TNBF_ANGRY : 0) | (o->loop ? TNBF_LOOP : 0) | (o->ended ? TNBF_ENDED : 0));
        if (o->slot == n->sent_slot && !o->loop && o->clock + 0.5f < n->sent_clock) s.flags |= TNBF_NEWMOT;   // (the same motion again)
        s.slot = (int16_t)o->slot, s.clock = o->clock, s.from_slot = (int16_t)o->from_slot, s.from_clock = o->from_clock;
        s.blend_n = (uint8_t)(o->blend_n <= 0 ? 0 : o->blend_n >= 255 ? 255 : o->blend_n);
        s.alpha = o->alpha, s.root_y = o->root_y, s.mspeed = o->mspeed, s.shock_t = o->shock_t, s.lp = o->lp;
        memcpy(s.pos, o->pos, sizeof s.pos), memcpy(s.shock_c, o->shock_c, sizeof s.shock_c);
        s.face = o->face, s.hp = o->hp < 0 ? 0 : o->hp, s.hp_max = o->hp_max < 1 ? 1 : o->hp_max;
        if (s.hp > s.hp_max) s.hp = s.hp_max;
        uint8_t body[TNB_BODY_MAX];
        int len = tnb_pack_state(body, sizeof body, &s);
        nb_sample_out(&w, bb, body, n->hl ? tnh_mark(body, len) : len);   // (s327 hlcoop: a Heartless's = op 7; s328: batched)
        n->sent_slot = o->slot, n->sent_clock = o->clock;
        NB.st.st_tx++;
        if (o->kind == HL_DTHORN) nb_send_room(i, &w, bb);   // (s327: its room + orbs, right behind its STATE)
    }
    int bl = tnb_batch_end(&w);   // (s328 tbatch: the tick's one packet; 0 = key off / nothing owned)
    if (bl > 0) nb_send(-1, TNB_NET_BOSSST, bb, bl), NB.st.pk_tx++;
}

// (s327 hpscale2, user s326: "bosses use the slider") the boss's max HP scaled ONCE, at its spawn, on its owner only: LoK's
// net_hpscale_boss_max (sora_net_hpscale.h: the room's lowest hpscale, the players within 60 m of it now; base when hpscale is 0,
// alone, or the room's pct not settled yet). The friends' puppets take hp + hp_max from this owner's STATE (nb_make_puppet,
// nb_apply_state): every copy shows the same max. A take-over (nb_promote) / PASS keeps the HP it has: never scaled again.
// Sora's KH2 per-hit Cap / Min keep the unscaled max (sora_totk_heartless.h hl_hp_max_dmg). hpscale 0 = returns at once, no
// line (today exactly). A LoK tree without s326 hpscale: nothing here.
static void nb_hpscale_spawn(int i, HlObj *o, uint16_t id) {
#ifdef HPS_PCT_MAX
    if (g_hpscale <= 0) return;
    float at[3] = {o->pos[0] * KH_SCALE, o->pos[1] * KH_SCALE, o->pos[2] * KH_SCALE};   // (KH cm -> TotK m: the esync players' unit)
    int base = o->hp_max, mx = net_hpscale_boss_max(base, at);
    if (mx <= base) {
        LOG("[hpscale] %s %04x (%s #%d): max HP %d kept at its spawn (hpscale %d %%: alone near it, the room's pct 0, or not settled yet)",
            hl_boss_of(o->kind) ? "boss" : "heartless", id, hl_kind(o)->name, i, base, g_hpscale);   // (s327 hlcoop: + the common Heartless)
        return;
    }
    int hp = o->hp + (mx - base);   // (full at its spawn: hp = base)
    o->hp_max = mx, o->hp = hp > mx ? mx : hp;
    LOG("[hpscale] %s %04x (%s #%d): max HP %d -> %d at its spawn (x%.2f; decided here, its owner; the friends get it through STATE)",
        hl_boss_of(o->kind) ? "boss" : "heartless", id, hl_kind(o)->name, i, base, mx, (double)mx / (double)base);
#else
    (void)i, (void)o, (void)id;
#endif
}

#include "sora_totk_netbosshitq.h"   // (s334 tbosshitq: a friend's hits land behind our menu, TOTK_SORA_NETBOSS_MENUHITS; off = nothing)
#include "sora_totk_netbossbrain.h"  // (s334 tbossbrain: the boss keeps fighting behind our menu, same key; off = nothing)

// ---- after each net step (tnet_frame; the paused tick: drain + states only): packets in, ownership, timeouts, states out
static void nb_frame(uint64_t now, bool paused) {
    nb_drain(now);
    if ((!NB.on && !NH.on) || !NET.on) return;
    for (int i = 0; i < HL_MAX && !paused; i++) {
        NbObj *n = &NB.o[i];
        HlObj *o = &HL.o[i];
        if (n->role == NBR_OWNER && (!o->used || o->kind != n->kind)) {   // (ours went: removed / died / a load; s327 hlcoop: its place
            int to = -1;                                                    //  reused by another kind = gone too; Dark Thorn: kind = HL_DTHORN)
            for (int k = 0; k < NET_MAX_PEERS && to < 0 && NET.loading && o->hp > 0; k++) if (nb_peer_playing(k, NULL)) to = k;
            if (to >= 0) nb_note(to, nb_op(n, TNB_PASS), n->id, NET.slot[to].p.player, 0, NULL), NB.st.pass_tx++;
            else nb_note(-1, nb_op(n, TNB_GONE), n->id, NET.loading ? TNBG_LOAD : TNBG_REMOVED, 0, NULL), NB.st.gone_tx++;
            if (nb_ev(n)) LOG("[netboss] our %s (%s %04x) is gone here (%s): %s", hl_kind(o)->name, nb_what(n), n->id, NET.loading ? "a load" : o->hp <= 0 ? "its kill" : "removed",
                to >= 0 ? "PASS to a friend" : "GONE to the friends");
            n->role = NBR_NONE;
        } else if (n->role == NBR_PUPPET && !o->used) n->role = NBR_NONE;
        else if (n->role == NBR_NONE && o->used && nb_synced(o->kind)) {   // (spawned here this update: ours; s327 hlcoop: + the common Heartless)
            memset(n, 0, sizeof *n);
            uint16_t ids[HL_MAX];   // (s336 tbossid: an id on our table, ours or a puppet's, is not given again: tnb_serial_next)
            int m = 0;
            for (int j = 0; j < HL_MAX; j++) if (NB.o[j].role != NBR_NONE) ids[m++] = NB.o[j].id;
            NB.serial = tnb_serial_next(NET.me, NB.serial, ids, m);
            n->role = NBR_OWNER, n->owner = n->killer = NET.me, n->id = tnb_id(NET.me, NB.serial), n->target = NET.me, n->sent_slot = -1;
            n->hl = !hl_boss_of(o->kind), n->kind = (uint8_t)o->kind, NH.st.owned += n->hl;
            if (nb_ev(n)) LOG("[netboss] our %s #%d = %s %04x: its brain runs here, 20 Hz STATE to the friends, their hits come here", hl_kind(o)->name, i, nb_what(n), n->id);
            nb_hpscale_spawn(i, o, n->id);   // (s327 hpscale2: co-op HP scaling, once, before its first STATE)
        } else if (n->role == NBR_PUPPET && !n->promote) {
            int k = nb_live_slot(n->owner);
            // (s336 tpasslost) live, but no STATE of it for 1 s while his world loads / 3 s else = his copy lost it and nobody runs
            // it (his PASS went to a friend with no copy of it): gone as if he left = our turn. Before s336: removed here after 3 s.
            bool loading = k >= 0 && NET.slot[k].p.n > 0 && (NET.slot[k].p.ring[NET.slot[k].p.n - 1].flags & NF_LOADING);
            bool gone = tnb_owner_gone(k >= 0, n->have, now - n->st_ms, loading ? NB_OWNER_GONE_MS : NB_STATE_LOST_MS);
            if (gone && !n->gone_ms) {   // (s327: our turn to take it: the smallest live player id first, tnb_take_rank)
                n->gone_ms = now, n->take_wait = tnb_take_wait_ms(nb_take_rank(n->owner));
                if (k >= 0 && nb_ev(n))
                    LOG("[netboss] %s (the owner of %s %04x) is live but sent no STATE of it for %u ms%s: nobody runs it; ours in %u ms if no STATE comes",
                        nb_who(n->owner), nb_what(n), n->id, (unsigned)(now - n->st_ms), loading ? " (his world loads)" : "", n->take_wait);
                else if (n->take_wait > NB_OWNER_GONE_MS && nb_ev(n))
                    LOG("[netboss] %s (the owner of %s %04x) is gone: a friend with a smaller player id takes it first; ours in %u ms if no STATE comes",
                        nb_who(n->owner), nb_what(n), n->id, n->take_wait);
            }
            if (!gone) n->gone_ms = 0;
            if (n->gone_ms && now - n->gone_ms > n->take_wait) {
                if (o->hp > 0) { n->promote = true; if (nb_ev(n)) LOG("[netboss] %s (the owner of %s %04x) %s: it will run here", nb_who(n->owner), nb_what(n), n->id, k >= 0 ? "lost it" : "left"); }
                else nb_drop_local(i, k >= 0 ? "its owner sent no STATE after its kill" : "its owner left after its kill");
            }
        }
    }
    nbq_frame(paused);   // (s334 tbosshitq: before the STATE, so it carries the HP; key off = returns at once)
    nb_send_states(now);
    if ((NB.log || NH.log) && now >= NB.stats_at) {   // (s327 hlcoop: + nethllog: the Heartless puppets' lines + nh_stats)
        NB.stats_at = now + 1000;
        int own = 0, pup = 0;
        for (int i = 0; i < HL_MAX; i++) own += NB.o[i].role == NBR_OWNER, pup += NB.o[i].role == NBR_PUPPET;
        for (int i = 0; i < HL_MAX; i++)
            if (NB.o[i].role == NBR_PUPPET && NB.o[i].have && nb_lg(&NB.o[i])) {
                const HlObj *o = &HL.o[i];
                const TnbState *s = &NB.o[i].st;
                LOG("[netboss] 1 s puppet #%d (%s %04x of %s): act %s slot %d clock %.1f (owner %.1f + %.1f), HP %d / %d, %.0f cm off the owner's place, chases %s",
                    i, nb_what(&NB.o[i]), NB.o[i].id, nb_who(NB.o[i].owner), hl_act_name(o), o->slot, o->clock, s->clock, NB.o[i].adv, o->hp, o->hp_max,
                    hypotf(o->pos[0] - s->pos[0], o->pos[2] - s->pos[2]), s->target == 0xff ? "-" : nb_who(s->target));
            }
        LOG("[netboss] 1 s: owned %d, puppets %d; STATE tx %u rx %u; HIT tx %u rx %u applied %u dropped %u; KILL tx %u rx %u; GONE tx %u rx %u; "
            "PASS tx %u rx %u; made %u promoted %u yielded %u demoted %u; ROOM tx %u rx %u, orbs spent here %u; STATE late %u after-gone %u; "
            "queue taken %u refused %u full %u, not a live friend %u; samples packets tx %u (%s, split %u), batches rx %u",
            own, pup, NB.st.st_tx, NB.st.st_rx, NB.st.hit_tx, NB.st.hit_rx, NB.st.hit_ok, NB.st.hit_drop, NB.st.kill_tx, NB.st.kill_rx, NB.st.gone_tx,
            NB.st.gone_rx, NB.st.pass_tx, NB.st.pass_rx, NB.st.made, NB.st.promoted, NB.st.yielded, NB.st.demoted, NB.st.room_tx, NB.st.room_rx,
            NB.st.orb_spent, NB.st.st_old, NB.st.st_gone, TNBQ.taken, TNBQ.refused, TNBQ.full, NB.st.notlive, NB.st.pk_tx,
            NB.batch ? "batched" : "one per record", NB.st.batch_split, NB.st.batch_rx);
        nh_stats();
    }
}

static void nb_init(void) {
    if (NB.inited) return;
    NB.inited = true;
    const char *e = sora_totk_cfg("TOTK_SORA_NETBOSS");
    NB.on = e && *e ? atoi(e) != 0 : TNB_NETBOSS_DEFAULT;   // (s328 coopflip: unset = the default; =0 still turns it off)
    e = sora_totk_cfg("TOTK_SORA_NETBOSSLOG");
    NB.log = e && *e && atoi(e) != 0;
    e = sora_totk_cfg("TOTK_SORA_NETBOSS_LABRANK");   // (s327, LAB ONLY: a 3rd player's turn on two copies; default 0)
    NB.lab_rank = e && *e ? atoi(e) : 0;
    NB.lab_rank = NB.lab_rank < 0 ? 0 : NB.lab_rank > 8 ? 8 : NB.lab_rank;
    if (NB.lab_rank) LOG("[netboss] LAB: %d made-up friend(s) with a smaller player id count in the take-over turn (TOTK_SORA_NETBOSS_LABRANK)", NB.lab_rank);
    e = sora_totk_cfg("TOTK_SORA_NETBATCH");   // (s328 tbatch: default 1 = batched; Tears co-op is unreleased)
    NB.batch = !(e && *e && atoi(e) == 0);
    nh_init();   // (s327 hlcoop: TOTK_SORA_NETHL, the common Heartless on the same hooks)
    nbq_init();   // (s334 tbosshitq: TOTK_SORA_NETBOSS_MENUHITS, read once)
    hlb_init();   // (s334 tbossbrain: TOTK_SORA_NETBOSS_MENUDRAW + the pay hook, only with MENUHITS 1)
    if (NB.on || NH.on) g_hl_nb_spawn_ok = nb_spawn_ok, g_hl_nb_tick = nb_tick_hook, g_hl_nb_hit = nb_hit_hook, g_hl_nb_killed = nb_killed_hook;
    LOG("[netboss] co-op bosses (TOTK_SORA_NETBOSS) %s%s; netbosslog %d; samples %s (TOTK_SORA_NETBATCH %d)", NB.on ? "ON: Dark Thorn in co-op (owner runs it, friends see it, shared HP)" : "off: the Heartless + bosses stay single player",
        NB.on && !g_boss ? " (TOTK_SORA_BOSS is 0 here: a friend's boss is not shown)" : "", NB.log,
        NB.batch ? "one BATCH packet a tick for every owned one" : "one packet per Heartless / boss (before s328)", NB.batch);
}
static void nb_unload(void) {
    g_hl_nb_spawn_ok = NULL, g_hl_nb_tick = NULL, g_hl_nb_hit = NULL, g_hl_nb_killed = NULL, g_hl_nb_common = false, g_hl_pay_waits = NULL;   // (s334 tbossbrain: + the pay hook)
}
#endif
