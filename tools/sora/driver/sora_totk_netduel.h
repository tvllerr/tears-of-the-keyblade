// Sora in TotK (Tears of the Keyblade), co-op STAGE 4 part 2 (s325 tcoop05a, plan D:/SoraBotW/recon/s324/S324_HELPER_TCOOPPLAN.md
// row J2), SLICE (a): the DUEL's ask / accept / ring / countdown / end, Legend of Kairi's runtime/sora_duel.h (s272..s312) BY
// COPY, same names, on the Tears hooks. Co-op driver only (SORA_TOTK_NET; included by sora_totk_net.h after the revive).
// LoK's pure rules: runtime/sora_duel_core.h (-I, unchanged); its net side runtime/sora_net_duel.h (NET_DUEL, the queue, DUS,
// g_duel default ON since s274) is already in the co-op core. How a duel goes (LoK's header, both games run this file):
//   A stands near B (6 m) facing him, both out of combat, still for 0.75 s -> A's Triangle slot shows "Duel" -> Triangle = ASK.
//   B's game checks itself -> "Accept Duel" on his Triangle for 10 s (no answer = decline) -> ANSWER accept + the ring's centre
//   (between the two, on the floor) -> both: the ring (20 m), full life + MP, the party waits, 3-2-1, "Go!", the fight (3 min).
//   End: leaving the ring 0.5 s = forfeit, an enemy within 30 m of the ring / either of us = over with no winner, a load / death
//   = forfeit, the other game gone 3 s (no NF_DUEL) = you win, the time limit = the higher HP % wins; both healed + MP full after.
//   During it world damage can't take you below 1 (the exe's survive clamp, mask 4 = LoK ca_survive's du_survive_mask).
// SLICE (a) + (b). (b) = s325 tcoop05b, the hits (LoK's code by copy, same names):
//   attacker: du_blade (the Keyblade's windows against the opponent's drawn body, KH2's Sora part as LoK's cylinder, once per
//     window), du_spell (Fire's waves / Blizzard's shard / Thunder's burst), du_thunder_aim (no enemy target = him when near
//     and ahead), du_hit_out (HIT: his S + Power + boost, "from" = where the swing started), du_targets (duellock: he is a KH2
//     target in the FIGHT), the pretend friend takes our hits with our own Defense (du_fake_take);
//   victim: du_take_hit (Guard window facing him / Reflect / the invulnerable frames / the Aerial Dodge block / a party Limit;
//     a paused player takes it; KH2's formula with our level Defense x dueldmg 50 %; du_life_set never below 1; the flinch
//     facing him through hurt.h; 1 HP = KO -> END: the 2 s KO hold, then both healed), duelrag (no TotK knock-down known: the
//     finisher is a plain hit, logged), duelfakehit (the pretend friend hits every 4 s), duelgod (God Mode's refill waits);
//   the refusals: a Drive Form / summon command and the Items page in a duel (DU_CMD_REFUSED / DU_NO_ITEMS in the
//     single-player headers, false there; Limits / party Limits cannot happen in a duel: no form, no party).
//   No Drive gauge from duel hits (LoK: no dg_hit on that path).
// SLICE (c) = s325 tcoop05c (LoK's code by copy, same names; LoK's pure parts sora_duel_reflect.h / sora_duel_magnet.h through -I):
//   duelreflect (du_reflect_burst: Reflect's burst hits him as an enemy, A on its Interval then B once = a finisher, src 7),
//   duelmagnet (du_magnet_lock / du_magnet_pull: our Magnet locks on him + grabs him once a cast = HIT src 6 + PULL op 7; the
//     victim: du_mag_accept, KH2's air flinch FRONT held at frame 8 through hurt.h (HURT_HELD), KH2's step as Link's velocity
//     (sora_totk.c du_mag_drive right after move_tick), break free with Guard / Dodge Roll / Quick Run (Square) or the Aerial
//     Dodge (Cross in the air) read in the pad filter, then 3 s immune; ends: the window, a finisher / TotK's knock-down verb,
//     KO, the duel's end, duel 0 / duelmagnet 0 / riding, no driving frame for 1 s, a warp), duelmagnetlift (KH2's 3D lift),
//   duelthrow / duelthrowr (du_throw: base Sora's thrown Keyblade meets him once out, once back; src 4; out = it turns back),
//   the Duel menu row (sora_totk_netduelmenu.h, LoK sora_duelmenu.h: page 2's slot 2 "Duel" -> Ask / Accept / Decline / Cancel /
//   Forfeit). LoK's "duel act" lab verbs (sora_duel_act.h) are not ported: Tears' test aids drive the moves instead.
// The hits' Tears hooks (each CHAINED over the Heartless' own, which keep working: LoK calls du_* first, then hl_*):
//   blade_hits_one's du_blade -> sora_totk_hits.h g_hit_extra; spell_tick's du_spell -> magic.h g_mg_extra; du_thunder_aim ->
//   g_mg_aim (the Thunder object found by its no-target aim, tdu_thunder_is); targets_build's du_target -> target.h
//   g_tgt_extra; sora.c's flinch du_front -> hurt.h g_hurt_ext; attack_start's du_swing_start -> combo.h g_combo_start_hook
// The Tears hooks (LoK -> Tears):
//   linkpos_link_life / g_hud_life_max -> sora_totk_link_life; link_heal(999) / the life write -> sora_totk_link_set_life
//   linkpos_enemies + names -> sora_totk_enemies (Enemy_* only, nearest Link, then the flat distance to the point here);
//     the "hunting you" read (BotW enemy +0xcc4 target state) has NO TotK equivalent known (TOTK_HOOKS_MAP: none): duelchase
//     reads nothing here, only the 30 m rule counts (GUESS gap, report question)
//   duelhorse's horse list -> sora_totk_objects (non-Enemy_ actors with a Life) by LoK's du_horse_name (GUESS: whether TotK's
//     horse actor names match "Animal_Horse*" / "GameRomHorse*" is not checked; none = no block, as LoK duelhorse 0)
//   duelride: our Link rides = the mimic's MC_RIDE class (GUESS by verb name, sora_totk_mimic.h); a friend's horse puppet /
//     his riding (LoK nethorse) = none in Tears (no horse sync): never blocks
//   duelatt (LoK s311: BotW's chosen A action keeps Triangle) -> (s334 trcfix, review334b F1) TotK's action prompt screen
//     DoCommand_00 open (exe sora_totk_screens; sora_totk_netduel_core.h tdu_att_*): the "Duel" / "Accept Duel" prompts yield
//     while it is up (+ LoK's 300 ms hold), Triangle goes on to TotK as A. Key duelatt (LoK's, default 1 = LoK since s312)
//   linkpos_link_hits (the gate's "hit in the last 10 s") -> a drop of Link's life this driver did not write (GUESS: LoK
//     counts the exe's hit counter; a 0-damage hit does not count here)
//   linkpos_raycast (the ring's floor) -> sora_totk_raycast (by name; none = the middle height, LoK's own fallback)
//   the Triangle prompt (rcs_show + pad_tap's eat) -> savept's Reaction Command slot / camp-font box (sv_rcs_show /
//     sv_box_draw_txt / sv_prompt_clear) + the combo's block chain (Triangle = sv_tri_bit), as sora_totk_react.h; it yields
//     to the Save / Dodge prompts (LoK: REACT.kind keeps Triangle). du_prompt_tick runs right after react_tick
//   PAUSE_STATE (a heal from the pause menu taken back) -> a paused tick since the last update (g_tnet_paused_ticks)
//   the screen text (sora_hud_notice, LoK du_text) -> revive's rv_text (the camp font, TcQuad)
//   party off / back (P.on + party_all_off), MP full (MP), the SEs (sora_sfx_event), the ring fx (sora_fx_event "cure_ring":
//     a net event as LoK's fx_spawn_g) = the Tears driver's own, the same names
// Keys (LoK's live keys at start through TOTK_SORA_NET_SET, e.g. TOTK_SORA_NET_SET=duellog=1,dueltime=20,duelenemy=0):
//   duel 0|1 (default 1 = LoK since s274, in the co-op build only), duellog, duelring <m> (20), duelringpct <%> (250), duelnear
//   <m> (6), dueltime <s> (180), duelchase (stored, nothing to read), duelenemy 0|1 (1; 0 = LAB ONLY), duelhorse <m> (5),
//   duelride 0|1 (1), duelhorseall 0|1 (0; Tears' object list already holds every horse kind: same as 1), duelfake 0|1|2
//   (LoK's one-game pretend friend: 1 = walk up to it, 2 = it asks you), duelatt 0|1 (1: the prompts yield to TotK's A action);
//   (slice (b)) dueldmg <%> (50), duellock 0|1 (1), duelrag 0|1 (1: logged, no TotK knock-down), duelgod 0|1 (1), duelfakehit
//   <ms> (4000; 0 = never), duelfakepow <Power> (100), duelfakefin <n> (3).
// TEST AID (Tears has no live file): TOTK_SORA_NET_DUELAT=<world s>:<line>[;...] = LoK's lab lines "duel ask <slot>" /
//   "accept" / "decline" / "end" / "diag" at those world seconds (sora_totk_netduel_core.h tdu_aid_*).
#pragma once
#include "sora_totk_netduel_core.h"
#include "sora_duel_reflect.h"   // (slice (c): LoK's pure Reflect burst rules, through -I)
#include "sora_duel_magnet.h"    // (slice (c): LoK's pure Magnet pull rules, through -I)

#define DU_NQ 160
#define DU_FAKE_K (-2)          // DU.k of the pretend opponent
#define DU_FAKE_ACCEPT_MS 1500  // the pretend friend's answer
#define DU_SCAN_MS 200          // the enemy scan's rate
#define DU_KO_HOLD_MS 2000      // (user s273) a KO: the loser stays at 1 HP this long (the floor holds: DU_OVER), then both are healed

static float g_du_ring_m = DU_RING_M, g_du_near_m = DU_NEAR_M;
static float g_du_horse_m = DU_HORSE_M;  // (LoK s290 duelhorse)
static int g_du_ride = 1;                // (LoK s291 duelride)
static int g_du_horse_all;               // (LoK s309 duelhorseall; Tears: the object list has every horse kind already)
static int g_du_ring_pct = 250, g_du_chase = 1, g_du_limit_s = 180;
static int g_du_enemy = 1;               // (LoK s289 lab) duelenemy 0 = LAB ONLY: enemies never block or end a duel
static int g_du_att = TDU_ATT_DEFAULT;   // (s334 trcfix = LoK s312 duelatt) 1 = the Duel prompts yield to TotK's own A action
// (slice (b), LoK's values) duellock (s279 default ON), duelfakehit ms / duelfakepow, dueldmg % (s289 "Keep 50%"), duelrag
// (s289 ON; Tears: no knock-down known, logged), duelfakefin (every n-th pretend hit a finisher); duelgod = g_du_god (net core)
#define DU_ACTOR_TAG 0xD0E1D0E1D0E1ull  // the opponent's stand-in target / hit key (no TotK actor: never dereferenced, as HL_TAG)
static int g_du_lock = 1, g_du_fake_hit_ms = 4000, g_du_fake_pow = 100, g_du_dmg_pct = 50, g_du_rag = 1, g_du_fake_fin = 3;
// (slice (c), LoK's values: s290 "Flip the passes ON" -> default ON) duelreflect, duelmagnet, duelmagnetlift (1 = KH2's 3D lift),
// duelthrow, duelthrowr (cm, flat). No env var (Tears: TOTK_SORA_NET_SET, as every duel key)
static int g_du_reflect = 1, g_du_magnet = 1, g_du_magnet_lift = 1, g_du_throw = 1, g_du_throw_r = DU_THROW_R_CM;
static DuMagPull DMP;      // the pull on US (the victim's side)
static bool g_du_mag_pose; // our held pose is up (du_mag_pose): du_mag_let_go undoes it

static struct {
    DuSm sm;
    int k;                  // the opponent's slot (DU_FAKE_K = the pretend one, -1 none)
    uint8_t player;         // his player id at the ask (a slot that changed hands = not him)
    char name[16];
    float c[3], r;          // the ring
    DuFake fk;
    int fake_mode;          // duelfake: 0 off, 1 it waits to be asked, 2 it asks you
    uint64_t fake_mark_at;
    // prompts
    int prompt;             // 0 none, 1 "Duel" (we ask prompt_k), 2 "Accept Duel"
    int prompt_k;
    bool prompt_shown;      // (Tears: our text is in savept's Reaction Command slot / box now)
    uint64_t cool_until, idle_since;
    // hits taken outside a duel (the gate's 10 s rule)
    int life_seen;
    uint64_t last_hit_ms, own_write_ms;
    // the fight
    uint16_t hseq;
    DuSeen seen;
    DuOut out;
    uint64_t last_flag_ms, ring_tx;
    float front_from[3];
    uint64_t front_at;
    int hit_swing, hit_win, hit_blade;
    bool party_was;
    int life_ok;            // the last unpaused fight frame's life (a pause-menu meal is put back)
    bool paused_seen;
    int nhits_dealt, nhits_taken, nblocked;
    // the enemy scan
    uint64_t scan_at;
    float scan_enemy_m, scan_chase_m, scan_horse_m;
    // fx
    int ring_fx;
    uint32_t ring_gen;
    struct { bool on; uint8_t a, b; float c[3], r; uint64_t at; int fx; uint32_t gen; } other[NET_MAX_PEERS];
    // the screen text
    void (*notice)(const TcQuad *, int);
    SoraHudQuad q[DU_NQ];
    TcQuad tq[DU_NQ];
    int nq;
    bool notice_sent;
    char banner[64];
    uint64_t banner_t0, banner_ms;
    int last_digit;
    uint32_t nduels;
    uint64_t heal_at;       // (s273) a KO's heal after DU_KO_HOLD_MS (0 = none pending; slice (b) makes KOs)
    bool heal_ch;
    // Tears glue
    bool inited;
    int (*ray)(const float *, const float *, float *, float *);   // sora_totk_raycast
    int (*objects)(SoraTotkEnemy *, int, float);                  // sora_totk_objects
    uint64_t (*prev_block)(void);
    bool (*prev_sv_busy)(void);
    bool sv_chained;
    TduAid aid[TDU_AID_MAX];
    int naid;
    // (slice (b)) the hooks chained over (the Heartless' / aircombo's: NULL = none)
    int (*prev_hit)(const SoraTotkHit *c, const float prev[6], const float now[6], bool wpn);
    bool (*prev_spell)(int kind, int power, const float c[3], float r, float lo, float hi);
    bool (*prev_aim)(uint64_t target, float at[3]);
    int (*prev_tgt)(const float p[3], Target *out, int32_t *mx, int max);
    bool (*prev_hurt)(const float feet[3], char *who, int n, bool *front);
    void (*prev_start)(const KhPtya *e, bool air, const float feet[3]);
    void (*prev_filter)(void);   // (slice (c)) combo.h g_pad_filter (the revive's): the Magnet break-free press first
    bool god_dw;            // God Mode's refill waits now (its two log lines)
} DU = {.k = -1, .ring_fx = -1, .last_digit = -9, .life_seen = -1, .hit_swing = -1};

static bool du_fake(void) { return DU.k == DU_FAKE_K; }
static const char *du_who(void) { return du_fake() ? "the pretend friend" : DU.name[0] ? DU.name : "your friend"; }
static void du_banner(const char *txt, uint64_t ms, uint64_t now) {
    snprintf(DU.banner, sizeof DU.banner, "%s", txt), DU.banner_t0 = now ? now : 1, DU.banner_ms = ms;
}
static int du_life(int *mx) { return rv_life(mx); }   // (LoK linkpos_link_life; *mx = g_hud_life_max)

// ---- the opponent as seen here ----
static bool du_slot_him(int k) {
    return k >= 0 && k < NET_MAX_PEERS && NET.on && NET.slot[k].used && NET.slot[k].p.st != PEER_NONE && NET.slot[k].p.player == DU.player;
}
// a friend's drawn feet here (false = no valid pose / hidden on another map)
static bool du_peer_feet(int k, float out[3], uint64_t now) {
    if (k < 0 || k >= NET_MAX_PEERS || !NET.slot[k].used || NET.slot[k].hidden || NET.slot[k].p.st != PEER_LIVE) return false;
    PeerPose q = peer_sample(&NET.slot[k].p, now);
    if (!q.valid) return false;
    memcpy(out, q.feet, sizeof q.feet);
    return isfinite(out[0]) && isfinite(out[1]) && isfinite(out[2]);
}
static uint16_t du_peer_flags(int k) {
    const NetPeer *p = &NET.slot[k].p;
    return p->n > 0 ? p->ring[p->n - 1].flags : 0;
}
static int du_peer_hp(int k) {
    const NetPeer *p = &NET.slot[k].p;
    return p->n > 0 ? p->ring[p->n - 1].hp : 0;
}
static bool du_opp_feet(float out[3], uint64_t now) {
    if (du_fake()) { memcpy(out, DU.fk.feet, 12); return DU.fk.on; }
    return du_slot_him(DU.k) && du_peer_feet(DU.k, out, now);
}

// ---- the gate ----
// (Tears: Link's enemy list, then the flat distance to at; the horses from the object list)
static void du_scan(uint64_t now, const float at[3], bool force) {
    if (!force && now < DU.scan_at) return;
    DU.scan_at = now + DU_SCAN_MS;
    DU.scan_enemy_m = DU.scan_chase_m = DU.scan_horse_m = -1;
    float off = hypotf(at[0] - g_tnet_body[0], at[2] - g_tnet_body[2]);
    SoraTotkEnemy e[64];
    float pos[64][3];
    int32_t life[64];
    bool pick[64];
    int n = sora_totk_enemies(e, 64, off + DU_ENEMY_M + 1.0f);
    for (int i = 0; i < n; i++) memcpy(pos[i], e[i].pos, 12), life[i] = e[i].life, pick[i] = du_enemy_name(e[i].name);
    DU.scan_enemy_m = tdu_flat_pick((const float (*)[3])pos, life, pick, n, at, DU_ENEMY_M);
    // duelchase: no TotK "hunts Link" read known (the header): scan_chase_m stays -1
    if (g_du_horse_m > 0 && DU.objects) {
        n = DU.objects(e, 64, off + g_du_horse_m + 1.0f);
        for (int i = 0; i < n; i++) memcpy(pos[i], e[i].pos, 12), life[i] = e[i].life, pick[i] = du_horse_name(e[i].name);
        DU.scan_horse_m = tdu_flat_pick((const float (*)[3])pos, life, pick, n, at, g_du_horse_m);
    }
}
static bool du_menu_up(void) { return (g_mg_on && (M.sub >= 0 || M.shortcut)) || camp_busy() || MKC.on || DRG.c.st != DR_OFF; }   // (react.h's menu test)
static bool du_ground(void) { return S.ph == PH_GROUND && verb_phase(g_verb) == PH_GROUND; }
static int du_gate_now(uint64_t now, bool strict, bool busy) {
    // (LoK s289 review2 nit 2: DOWNED = "not in the world")
    DuGateIn g = {.on = g_duel, .driven = (NET.driven || g_av_local_ok) && !NET.loading && !NET.dead && !NET.downed, .busy = busy, .menu = du_menu_up(),
                  .form = fm_in_form() || MK.body, .summon = sm_out(), .board = false, .ground = du_ground(), .now = now,
                  .cool_until = DU.cool_until, .last_hit_ms = DU.last_hit_ms};
    du_scan(now, g_tnet_body, false);
    g.enemy_m = g_du_enemy ? DU.scan_enemy_m : -1, g.chase_m = g_du_enemy ? DU.scan_chase_m : -1;
    return du_gate(&g, strict);
}

// ---- sends ----
static void du_send(const NetDuelMsg *m, uint64_t now) {
    if (du_fake() || DU.k < 0) return;
    if (du_slot_him(DU.k)) net_duel_send(DU.k, m, now);
}
static void du_ring_note(int phase, uint64_t now) {
    if (du_fake()) return;
    NetDuelMsg m = {.op = NDO_RING, .id = DU.sm.id, .a = NET.me, .b = DU.player, .phase = (uint8_t)phase,
                    .radius_cm = (uint16_t)(DU.r * 100 > 65000 ? 65000 : DU.r * 100)};
    memcpy(m.c, DU.c, 12);
    net_duel_ring_all(&m, DU.k, now);
    DU.ring_tx = now + DU_RING_TX_MS;
}

// ---- the life write (LoK du_life_set: downward, never below 1) ----
static bool du_life_set(int v) {
    int cur = du_life(NULL);
    if (cur <= 0 || v < 1) return false;
    return sora_totk_link_set_life(v) == v;
}
static int du_link_heal_full(void) {   // (LoK link_heal(999): the max; returns the life after)
    int mx = -1, l = du_life(&mx);
    if (l <= 0 || mx <= 0) return l;
    int r = sora_totk_link_set_life(mx);
    return r >= 0 ? r : l;
}

// ---- (slice (c), LoK s289 duelmagnet) a Magnet pull on US: the rules are sora_duel_magnet.h's, here Sora's body ----
// the held pose, every driven frame of a pull (du_mag_drive). KH2's grab IS the reaction (EnemyReaction 5 = TORNADO, no flinch
// first): the hit's flinch (hurt.h, on the life drop) gives way to DU_MAG_MOT (KH2's air flinch FRONT, motion 14: LoK GUESS, KH2's
// Sora has no TORNADO motion) at once: frames 0..DU_MAG_FRAME play (the hit), then it holds there. Tears: hurt.h's reaction owns
// the motion (HU.on, never free while held: HURT_HELD), so no swing / cast / walk-off (LoK SP_DAMAGE) and move.h lets the body go
// ("hurt reaction"); du_mag_drive's velocity is the last word. -> false = this body's bake has no such motion (the pull still moves him)
static bool du_mag_pose(const float c[3], const float p[3]) {
    if (!mot_of(DU_MAG_MOT)) return false;
    if (S.motion != DU_MAG_MOT || !g_du_mag_pose || !HU.on) hurt_end_swing(), hurt_play(DU_MAG_MOT);  // (a new hit's flinch: again from 0)
    else if (S.clock > DU_MAG_FRAME) S.clock = DU_MAG_FRAME;
    if (!HU.on) HU.at = sora_totk_world_s();
    HU.on = true, HU.blow = HU.landing = HU.after = false;
    float dx = c[0] - p[0], dz = c[2] - p[2];
    if (dx * dx + dz * dz > 1e-6f) S.face = atan2f(dx, dz);  // (KH2: he faces the centre)
    g_du_mag_pose = true;
    return true;
}
// the pull ended (any reason): the body back to the driver (move.h's velocity next update) and Sora free again the way a reaction
// ends (hurt.h hurt_finish: in the air the Fall from here, else idle / walk / run). LoK GUESS: KH2 lets a ground TORNADO go with a
// hop and a FLYTORNADO into FLY; neither is ported (a plain stand / fall).
static void du_mag_let_go(void) {
    if (!g_du_mag_pose) return;
    g_du_mag_pose = false;
    if (MX.bridge) MX.set_vel(0, 0, 0), MX.set_vel_y(0, 0), MX.set_yaw(NAN);  // (the servo's "off": TotK's own velocity / facing)
    if (!HU.on || S.motion != DU_MAG_MOT) return;  // (something else has him now: a blow, a swing)
    hurt_finish("the Magnet pull let go");
}
static void du_mag_after(uint64_t now) {  // DMP just ended (DMP.why / DMP.brk): the body back + one line (duellog)
    du_mag_let_go();
    if (!g_duel_log) return;
    float s = (float)(now - DMP.t0) / 1000.0f;
    if (DMP.why == DUM_END_BREAK)
        LOG("[duel] pull broken: %s after %.1f s (%.2f m from the centre): no new pull for %d s", DUM_BRK_NAME[DMP.brk], s, DMP.dist / 100,
            DU_MAG_IMMUNE_MS / 1000);
    else
        LOG("[duel] pull over: %s after %.1f s (%d frames held, %.2f m from the centre): no new pull for %d s", DUM_END_NAME[DMP.why], s,
            DMP.nframes, DMP.dist / 100, DU_MAG_IMMUNE_MS / 1000);
}
static void du_mag_stop(int why, int brk, uint64_t now) {  // (no pull = nothing)
    if (du_mag_end(&DMP, why, brk, now)) du_mag_after(now);
}
// hurt.h HURT_HELD (sora_totk_netfx.h): a pull holds our pose now
static bool du_mag_held(void) { return DMP.on && g_du_mag_pose; }

// ---- start / end ----
static void du_ring_fx_off(void) {
    if (DU.ring_fx >= 0 && fx_mine(DU.ring_fx, DU.ring_gen)) sora_fx_kill(DU.ring_fx);
    DU.ring_fx = -1;
}
static void du_go_live(uint64_t now) {
    du_mag_stop(DUM_END_DUEL, DUM_BRK_NONE, now), du_mag_reset(&DMP);  // (LoK s289 duelmagnet: a new duel, no hold / immunity / lists)
    DU.hseq = 0, memset(&DU.seen, 0, sizeof DU.seen), DU.out.since = 0, DU.last_flag_ms = 0, DU.ring_tx = 0, DU.front_at = 0;
    DU.hit_swing = -1, DU.life_ok = -1, DU.paused_seen = false, DU.nhits_dealt = DU.nhits_taken = DU.nblocked = 0, DU.last_digit = -9;
    DU.party_was = P.on;
    if (P.on) P.on = false, party_all_off();  // (user: no party in a duel; Mickey's own pattern; back at the end)
    DU.heal_at = 0;
    {  // (user s273: both fully healed + MP full at the countdown, so every duel starts fair)
        int l0 = du_life(NULL), l1 = l0 > 0 ? du_link_heal_full() : l0;
        bool ch = mp_charging();
        MP.mp = MP.mp_max, MP.charge = MP.charge_total = 0;
        DU.own_write_ms = now;
        LOG("[duel] start heal: life %d -> %d, MP full%s", l0, l1, ch ? " (MP Charge ended)" : "");
    }
    DU.nduels++;
    sora_sfx_event("submenu", 1.0f);  // GUESS (LoK): the menu's submenu SE as the duel's start
    LOG("[duel] duel %08x with %s: ring %.1f m at %.2f %.2f %.2f, 3-2-1 then %d s (you are the %s)", (unsigned)DU.sm.id, du_who(), DU.r, DU.c[0],
        DU.c[1], DU.c[2], g_du_limit_s, DU.sm.role == DU_ROLE_ASKER ? "asker" : "friend");
    du_ring_note(1, now);
}
static const char *du_result_txt(int res, int reason) {
    if (res == DUR_WIN) return reason == DUE_GONE || reason == DUE_LEFT ? "You win! (your friend left)" : reason == DUE_FORFEIT ? "You win! (your friend left the ring)"
                             : reason == DUE_GAVEUP ? "You win! (your friend forfeited)" : "You win!";
    if (res == DUR_LOSE) return reason == DUE_FORFEIT ? "You lose... (you left the ring)" : reason == DUE_LEFT ? "You lose... (you left)"
                              : reason == DUE_GAVEUP ? "You lose... (you forfeited)" : "You lose...";
    if (res == DUR_DRAW) return "Draw";
    return reason == DUE_ENEMY ? "Duel over: an enemy came near" : "Duel cancelled";
}
// the heal after a duel (full life + MP); DU.heal_ch = MP Charge was cut
static int du_heal_now(uint64_t now) {
    int life = du_life(NULL), l2 = life > 0 ? du_link_heal_full() : life;
    DU.heal_ch = mp_charging();
    MP.mp = MP.mp_max, MP.charge = MP.charge_total = 0;
    DU.own_write_ms = now;
    return l2;
}
// the end on this game: heal, MP, the party back, the banner. send = tell the other game (END)
static void du_end(int result, int reason, bool send, uint64_t now) {
    du_mag_stop(reason == DUE_KO ? DUM_END_KO : DUM_END_DUEL, DUM_BRK_NONE, now);  // (LoK s289 duelmagnet: any end lets a pull on us go)
    bool was_live = du_sm_live(&DU.sm);
    int mx = -1, life = du_life(&mx);
    if (send) {
        NetDuelMsg m = {.op = NDO_END, .id = DU.sm.id, .reason = (uint8_t)reason, .result = (uint8_t)result, .pm = du_pm(life, mx)};
        du_send(&m, now);
    }
    du_sm_end(&DU.sm, result, reason, now);
    DU.prompt = 0;
    if (was_live) {
        // (user: both fully healed + MP full after; s273: a KO holds ~2 s at 1 HP first, the flinch + the win / lose moment)
        bool hold = reason == DUE_KO;
        int l2 = life;
        bool ch = false;
        if (hold) DU.heal_at = now + DU_KO_HOLD_MS;
        else DU.heal_at = 0, l2 = du_heal_now(now), ch = DU.heal_ch;
        if (!hold) {  // (s273 live: the party back with the heal)
            if (DU.party_was) P.on = true;
            DU.party_was = false;
        }
        du_ring_note(0, now);
        if (hold) LOG("[duel] over: %s (%s, %s) after %.1f s; hits dealt %d, taken %d, blocked %d; life %d, the heal in %d ms", DUR_NAME[result],
                      DUE_NAME[reason], du_who(), (now - DU.sm.count0) / 1000.0, DU.nhits_dealt, DU.nhits_taken, DU.nblocked, life, DU_KO_HOLD_MS);
        else LOG("[duel] over: %s (%s, %s) after %.1f s; hits dealt %d, taken %d, blocked %d; healed %d -> %d, MP full%s", DUR_NAME[result], DUE_NAME[reason],
            du_who(), (now - DU.sm.count0) / 1000.0, DU.nhits_dealt, DU.nhits_taken, DU.nblocked, life, l2, ch ? " (MP Charge ended)" : "");
        sora_sfx_event(result == DUR_WIN ? "decide" : result == DUR_LOSE ? "cancel" : "page", 1.0f);  // GUESS / INVENTED SEs (LoK)
    } else LOG("[duel] %s ended before the countdown: %s", du_who(), DUE_NAME[reason]);
    du_ring_fx_off();
    du_banner(was_live ? du_result_txt(result, reason) : reason == DUE_CANCEL ? "Duel cancelled" : "", DU_OVER_MS, now);
    DU.cool_until = now + DU_COOL_MS;
    if (du_fake()) DU.fk.on = DU.fake_mode != 0, DU.fk.life = DU.fk.max;  // (the pretend friend stays for the next try)
}
// a refusal / no answer before the countdown: back to idle with a short banner
static void du_drop(const char *txt, uint64_t now) {
    if (txt && txt[0]) du_banner(txt, 2500, now);
    du_sm_reset(&DU.sm), DU.prompt = 0, DU.cool_until = now + DU_COOL_MS;
    DU.k = -1;
}

// ---- asking / answering ----
static void du_ask(int k, uint64_t now) {
    if (du_sm_busy(&DU.sm)) { LOG("[duel] ask refused: %s", DUG_WHY[DUG_BUSY]); return; }
    bool fake = k == DU_FAKE_K;
    if (!fake && (k < 0 || k >= NET_MAX_PEERS || !net_duel_slot_ok(k))) { LOG("[duel] ask refused: no friend in slot %d", k + 1); return; }
    int gw = du_gate_now(now, true, false);
    if (gw != DUG_OK) { sora_sfx_event("error", 1.0f); LOG("[duel] ask refused here: %s", DUG_WHY[gw]); return; }
    du_sm_ask(&DU.sm, net_duel_nonce(), now);
    DU.sm.limit_ms = (uint32_t)g_du_limit_s * 1000u;
    DU.k = k, DU.player = fake ? 0 : NET.slot[k].p.player, DU.r = g_du_ring_m;
    snprintf(DU.name, sizeof DU.name, "%s", fake ? "Pretend" : NET.slot[k].p.name);
    DU.prompt = 0;
    if (!fake) {
        NetDuelMsg m = {.op = NDO_ASK, .id = DU.sm.id};
        du_send(&m, now);
    }
    sora_sfx_event("decide", 1.0f);
    LOG("[duel] asked %s for a duel (duel %08x; the answer waits %d s)", du_who(), (unsigned)DU.sm.id, (DU_ACCEPT_MS + DU_ASK_SLACK_MS) / 1000);
}
// the ring's centre: between the two now, on the floor under it (a ray down; none = the middle height)
static void du_centre_now(const float him[3], float c[3]) {
    du_mid(g_tnet_body, him, c);
    float a[3] = {c[0], c[1] + 3.0f, c[2]}, b[3] = {c[0], c[1] - 10.0f, c[2]}, h[3] = {0}, n[3] = {0};
    if (DU.ray && DU.ray(a, b, h, n) && n[1] > 0.5f) c[1] = h[1] + 0.05f;
}
static void du_accept(uint64_t now) {
    if (DU.sm.phase != DU_ASKED) return;
    int why = du_gate_now(now, true, false);
    if (why != DUG_OK) { sora_sfx_event("error", 1.0f); LOG("[duel] Accept refused here: %s", DUG_WHY[why]); return; }
    float him[3];
    if (!du_opp_feet(him, now)) memcpy(him, g_tnet_body, 12);  // (no pose of him here: the ring on us)
    du_centre_now(him, DU.c);
    DU.r = g_du_ring_m;
    if (!du_fake()) {
        NetDuelMsg m = {.op = NDO_ANSWER, .id = DU.sm.id, .ans = DUA_ACCEPT, .radius_cm = (uint16_t)(DU.r * 100)};
        memcpy(m.c, DU.c, 12);
        du_send(&m, now);
    }
    DU.prompt = 0;
    du_banner("", 0, now);
    du_sm_count(&DU.sm, now);
    du_go_live(now);
}
static void du_decline(int ans, int why, const char *log_why, uint64_t now) {
    if (DU.sm.phase != DU_ASKED) return;
    NetDuelMsg m = {.op = NDO_ANSWER, .id = DU.sm.id, .ans = (uint8_t)ans, .why = (uint8_t)why};
    du_send(&m, now);
    LOG("[duel] %s's duel declined: %s", du_who(), log_why);
    du_banner("", 0, now);
    du_drop("", now);
}

// ---- (slice (b)) LoK du_knock: knock Link (and so Sora) down on a finisher. No TotK knock-down export is known
// (TOTK_HOOKS_MAP: none; LoK's linkpos_link_knock): -> false, as LoK on an exe without it (the finisher is a plain hit)
static bool du_knock(void) {
    static bool said;
    if (!said) said = true, LOG("[duel] knock-down: no TotK knock-down known (LoK linkpos_link_knock): finishers do not knock you down");
    return false;
}
// our level's Defense (LoK SL_LV[sl_lv() - 1].def; Tears: the KH2 level table at the levels' rule level, 1 without them)
static int du_my_def(void) {
    int slv = TL.on && tl_rule_lv() >= 1 && tl_rule_lv() <= 99 ? tl_rule_lv() : 1;
    return TL_LV[slv - 1].def;
}

// ---- hits: the victim's side ----
// is a hit on Sora at p from `from` blocked, the way KH2 blocks it (LoK du_victim_why; Tears: the Heartless' hl_victim_why's
// reads): KH2's Guard window facing the attacker, Reflect's barrier, the invulnerable frames (the post-block GU.inv, the Dodge
// Roll's RO.inv), the Aerial Dodge block (adblock), a party Limit; a paused player takes the hit (LoK s284: a paused tick since
// the last update, as slice (a)'s pause rule)
static int du_victim_why(const float p[3], const float from[3], bool *front) {
    *front = du_from_front(p, S.face, from);
    bool reflect = g_guard_reflect_up && g_guard_reflect_up();
    bool adodge = g_bdodge > 0 && g_adblock && g_guard_on > 0 && S.motion == MOT_AIR_DODGE;
    return du_block_why(g_tnet_paused_ticks != 0, GU.on && guard_window() && *front, reflect, GU.inv > 0 || RO.inv > 0, adodge, pl_invuln());
}
// the block's look (LoK du_victim_block: Guard = the spark + clang + the reflect motion; Reflect = its barrier; the others are
// swallowed: Tears' guard_block does all three, as for the Heartless)
static void du_victim_block(int why, int dmg) { guard_block(dmg, "duel hit", why == DUB_GUARD); }
static void du_take_hit(const NetDuelMsg *m, uint64_t now) {
    if (DU.sm.phase != DU_FIGHT) return;
    int life = du_life(NULL);
    if (life <= 0) return;
    float p[3] = {g_tnet_body[0], g_tnet_body[1], g_tnet_body[2]};
    bool front;
    int def = du_my_def(), v = 0, dmg = du_dmg_scale(du_dmg(m->stat, def, m->power, m->boost, TDU_KH_DIFF, &v), g_du_dmg_pct);
    int why = du_victim_why(p, m->from, &front);
    bool mag = m->src == DU_SRC_MAGNET;  // (LoK s289 duelmagnet: its PULL is applied only after a TAKEN hit, du_mag_accept)
    if (mag && why != DUB_NONE) du_mag_note_hit(&DMP, m->hseq, false);
    if (why != DUB_NONE) {
        du_victim_block(why, dmg);
        DU.nblocked++;
        if (g_duel_log) LOG("[duel] %s's hit (%d) blocked: %s", du_who(), m->hseq, du_block_name(why));
        return;
    }
    if (g_duel_log && GU.on)  // (LoK s285: why a hit during our Guard was not blocked)
        LOG("[duel] hit #%u during Guard not blocked: window %d, front %d (from %+.2f %+.2f of us, face %.1f), paused %d", m->hseq,
            (int)guard_window(), (int)front, m->from[0] - p[0], m->from[2] - p[2], S.face * 57.2958f, (int)(g_tnet_paused_ticks != 0));
    bool ko = false;
    int after = du_life_after(life, dmg, &ko);
    if (!du_life_set(after)) {
        if (mag) du_mag_note_hit(&DMP, m->hseq, false);
        LOG("[duel] hit by %s: the life write was refused (life %d)", du_who(), life);
        return;
    }
    if (mag) du_mag_note_hit(&DMP, m->hseq, true);
    // (LoK sora_guard.h refunds a drop only when BotW's own hit counter moved: never our write. Tears' guard_hit_tick has
    // no counter and gives back any drop while the Guard is armed: move its baseline, or a hit we let through is refunded)
    if (GU.life > 0) GU.life = after;
    DU.own_write_ms = now, DU.front_at = now, memcpy(DU.front_from, m->from, 12);
    if (DU.life_ok >= 0) DU.life_ok = after;
    DU.nhits_taken++;
    if (m->atkp) sora_sfx_hit(m->atkp, 1.0f, p);
    LOG("[duel] hit by %s (%s%s, #%u): S %u - Def %d = V %d x Power %u%s = %d -> life %d -> %d%s", du_who(), du_src_name(m->src),
        m->flags & NDH_FINISH ? " finisher" : "", m->hseq, m->stat, def, v, m->power, m->boost ? " +boost" : "", dmg, life, after, ko ? ": KO" : "");
    if (g_du_dmg_pct != 100) LOG("[duel]   (dueldmg %d %%: the damage above is already scaled)", g_du_dmg_pct);
    if (m->flags & NDH_FINISH) du_mag_stop(DUM_END_FINISH, DUM_BRK_NONE, now);  // (LoK s289 duelmagnet: KH2's blow class ends a hold)
    if (g_du_rag && (m->flags & NDH_FINISH)) {  // (LoK s286) a finisher knocks us down, KO or not
        bool ok = du_knock();
        LOG("[duel] finisher #%u knocks you down%s", m->hseq, ok ? "" : ": not in TotK (a plain hit)");
    }
    if (ko) du_end(DUR_LOSE, DUE_KO, true, now);
}

// ---- hits: the attacker's side ----
// the pretend friend takes it with our own Defense (LoK GUESS: as if he were us)
static void du_fake_take(const NetDuelMsg *m, uint64_t now) {
    int def = du_my_def(), v = 0, dmg = du_dmg_scale(du_dmg(m->stat, def, m->power, m->boost, TDU_KH_DIFF, &v), g_du_dmg_pct);
    bool ko = false;
    int before = DU.fk.life;
    DU.fk.life = du_life_after(DU.fk.life, dmg, &ko);
    LOG("[duel] fake: your hit (%s) S %u - Def %d = V %d x Power %u = %d: its life %d -> %d / %d%s", du_src_kind(m->src), m->stat, def, v,
        m->power, dmg, before, DU.fk.life, DU.fk.max, ko ? ": KO" : "");
    if (ko) du_end(DUR_WIN, DUE_KO, false, now);
}
// (LoK s285) where our current swing started (combo.h's swing start, chained): a blade hit's "from" (du_hit_out)
static float g_du_swing_from[3];
static bool g_du_swing_set;
static void du_swing_start(const float p[3]) { memcpy(g_du_swing_from, p, sizeof g_du_swing_from), g_du_swing_set = true; }
static void du_start_hook(const KhPtya *e, bool air, const float feet[3]) {
    du_swing_start(feet);
    if (DU.prev_start) DU.prev_start(e, air, feet);
}
// (LoK s289 kbthrow) the NEXT du_hit_out's "from", used once: du_throw / du_magnet_pull set it right before their du_hit_out (the
// thrown Keyblade one frame before contact / the Magnet sphere's centre: a Guard facing it blocks it)
static float g_du_from_next[3];
static bool g_du_from_set;
static void du_hit_out(NetDuelMsg *m, const float at[3], uint64_t now) {
    m->op = NDO_HIT, m->id = DU.sm.id, m->hseq = ++DU.hseq;
    tdu_hit_from(m->src, g_du_swing_set, g_du_swing_from, g_tnet_body, m->from);
    if (g_du_from_set) memcpy(m->from, g_du_from_next, 12), g_du_from_set = false;  // (LoK s289 kbthrow)
    memcpy(m->at, at, 12);
    DU.nhits_dealt++;
    if (g_duel_log)
        LOG("[duel] HIT %s (#%u, %s%s, Power %u, S %u%s) at %.2f %.2f %.2f", du_who(), m->hseq, du_src_kind(m->src),
            m->src > DU_SRC_THUNDER && (m->flags & NDH_FINISH) ? " finisher" : "", m->power, m->stat, m->boost ? ", boost" : "", at[0], at[1], at[2]);
    if (du_fake()) du_fake_take(m, now);
    else du_send(m, now);
}
// (LoK sora.c blade_hits_one -> du_blade, once per live window after the enemies) our blade window against the opponent's
// body (KH2's Sora part: DU_BODY_R / Y0 / H cm) -> 1 = a hit. The TotK weapon's reach in use (wpn) = the plain sweep, as the
// Heartless' (LoK kbreach's mode 0)
static int du_blade(const SoraTotkHit *c, const float prev[6], const float now6[6], bool wpn) {
    const HitWin *win = c->win;
    if (!g_duel || DU.sm.phase != DU_FIGHT || !win || !win->power) return 0;
    int blade = c->window >= 32, w = c->window;
    if (DU.hit_swing == c->swing && DU.hit_win == w && DU.hit_blade == blade) return 0;  // (one hit per window, as an enemy)
    uint64_t now = GetTickCount64();
    float e[3], to_u = KH_SCALE;
    if (!du_opp_feet(e, now)) return 0;
    float hx = e[0] - c->feet[0], hz = e[2] - c->feet[2], wrad = win->pad[0] * 2.0f * to_u;
    if (hx * hx + hz * hz > (6 + wrad) * (6 + wrad)) return 0;
    if (g_hit_wall_hides) {  // (LoK wall_hides)
        SoraTotkEnemy fe;
        memset(&fe, 0, sizeof fe);
        fe.actor = DU_ACTOR_TAG, memcpy(fe.pos, e, sizeof fe.pos), snprintf(fe.name, sizeof fe.name, "Sora_duel_%s", du_who());
        if (g_hit_wall_hides(&fe)) return 0;
    }
    float ep[3] = {e[0], e[1] + DU_BODY_Y0_CM * to_u, e[2]}, br = DU_BODY_R_CM * to_u, bh = DU_BODY_H_CM * to_u;
    if (!(wpn ? sweep_hits_rh(prev, now6, ep, br, bh) : kbt_reach_hit(win, blade, prev, now6, ep, br, bh, wrad))) return 0;
    DU.hit_swing = c->swing, DU.hit_win = w, DU.hit_blade = blade;
    NetDuelMsg m = {.power = win->power, .src = 0, .react = (uint8_t)win->reaction, .atkp = win->atkp};
    // (KH2 S: Str + Keyblade Str + 2 in Berserk Charge: g_hit_str_hook = bk_str, its Mickey delta is 0 in a duel; GUESS (LoK): a
    //  TotK weapon in hand counts as the Keyblade)
    m.stat = (uint16_t)(tl_sora_str() + kbt_key_str() + (g_hit_str_hook ? g_hit_str_hook() : 0));
    int b = g_hit_dmg_hook ? g_hit_dmg_hook(win->kind, 1000) : 1000;  // (Combo Boost / Air Combo Boost as a percent over 100)
    m.boost = (uint16_t)(b > 1000 ? (b - 1000 + 9) / 10 : 0);
    if (win->kind != 0) m.flags |= NDH_FINISH;  // (atkp Kind 1 / 2: a finisher window)
    const float *at = now6 + 3;
    if (g_kbfx_hit) g_kbfx_hit(at, e, win->kind, win->atkp, blade);  // (the Keyblade's own spark + hit sound, LoK kbfx_name + kbse_hit)
    else sora_fx_hit(at, win->kind != 0);
    du_hit_out(&m, at, now);
    return 1;
}
static int du_hit_chain(const SoraTotkHit *c, const float prev[6], const float now6[6], bool wpn) {   // (g_hit_extra)
    int h = du_blade(c, prev, now6, wpn);
    return h + (DU.prev_hit ? DU.prev_hit(c, prev, now6, wpn) : 0);
}
// (LoK sora.c spell_tick -> du_spell) Fire's wave / Blizzard's shard / Thunder's burst against the opponent: a cylinder r
// around c, his feet between lo and hi above c (metres). kind 0..2. -> true = a hit (the shard ends)
static bool du_spell(int kind, int power, const float c[3], float r, float lo, float hi) {
    if (!g_duel || DU.sm.phase != DU_FIGHT || kind < 0 || kind > 2) return false;
    uint64_t now = GetTickCount64();
    float e[3];
    if (!du_opp_feet(e, now) || !du_body_near(c, e, r, lo, hi)) return false;
    static const int ROW[3] = {502, 248, 250};  // (the spells' atkp rows: their hit sounds)
    NetDuelMsg m = {.power = (uint16_t)power, .src = (uint8_t)(kind + 1), .flags = NDH_SPELL, .react = 3, .atkp = (uint16_t)ROW[kind]};
    m.stat = (uint16_t)(mg_mag() + kbt_key_mag());  // (KH2: Mag + Keyblade Mag)
    int b = g_spell_dmg_hook ? g_spell_dmg_hook(kind, 1000) : 1000;  // (Fire / Blizzard / Thunder Boost, LoK AB_ELEMENT_UP)
    m.boost = (uint16_t)(b > 1000 ? (b - 1000 + 9) / 10 : 0);
    float to_u = KH_SCALE, at[3] = {e[0], e[1] + 0.9f, e[2]};
    static const char *const FX[3] = {"fire_hit", "blizzard_hit", "thunder_hit"};
    sora_fx_event(FX[kind], at, 0, to_u);
    du_hit_out(&m, at, now);
    return true;
}
static bool du_spell_chain(int kind, int power, const float c[3], float r, float lo, float hi) {   // (g_mg_extra)
    bool h = du_spell(kind, power, c, r, lo, hi);
    if (h && kind == 1) return true;   // (LoK: the shard ended on him: the Heartless' test after it sees o->on false)
    return (DU.prev_spell && DU.prev_spell(kind, power, c, r, lo, hi)) || h;
}
// (slice (c), LoK s289 duelreflect) magic2.h mg_reflect_burst_hits, after its enemies, on EVERY burst call (key off too: the pure
// step only resets its per-burst state at bt 0, nothing else; a key turned on mid-burst then starts clean). bt = the burst clock (KH
// frames), second = the B call, B / T = the burst / spell tier, R / H = the cylinder the enemies got (metres). The opponent is hit as
// an enemy would be: A (Power 50, the row's Interval per target), then B once (Power 550) = the duel's finisher; S = Mag + Keyblade
// Mag (a spell), no boost (LoK: the ability table has Fire / Blizzard / Thunder Boost only).
static DuRefl g_du_refl;
static void du_reflect_burst(float bt, bool second, int B, int T, const float feet[3], float R, float H) {
    bool on = g_du_reflect && g_duel && DU.sm.phase == DU_FIGHT && B >= 0 && B < 3 && T >= 0 && T < 3;
    uint64_t now = on ? GetTickCount64() : 0;
    float e[3] = {0, 0, 0};
    bool have = on && du_opp_feet(e, now);
    bool in = have && du_body_near(feet, e, R, -H, 2 * H);  // (LoK: Fire's ring convention -H .. 2H: GUESS vertical window)
    int what = du_refl_step(&g_du_refl, bt, second, on ? (float)MG_REF_IV[T] : 0.0f, in);
    if (second && on && !in && g_duel_log) {  // (the burst's one B call: he was out of reach at its end; once per burst)
        char d[112];
        if (have) snprintf(d, sizeof d, "%.2f m from you, %+.2f m up (radius %.2f, -%.2f .. +%.2f)", du_hdist(e, feet), e[1] - feet[1], R, H, 2 * H);
        else snprintf(d, sizeof d, "no pose of him here");
        LOG("[duel] Reflect's burst: %s out of reach at its end (%s), %d hit(s) before", du_who(), d, g_du_refl.na);
    }
    if (what == DU_REFL_NONE) return;
    bool b = what == DU_REFL_B;
    NetDuelMsg m;
    memset(&m, 0, sizeof m);
    du_refl_hit(&m, b, b ? MG_REF_POW_B : MG_REF_POW_A, b ? MG_REF_ROW_B[B] : MG_REF_ROW_A[B], b ? MG_REF_REACT_B[B] : MG_REF_REACT_A[B],
                mg_mag() + kbt_key_mag());
    float at[3] = {e[0], e[1] + 0.9f, e[2]};
    if (mg_fx_count() < 24) sora_fx_event(g_kbfx_spark_name ? g_kbfx_spark_name("hit") : "hit", at, 0, KH_SCALE);  // (the spark + sound mg_hit gives an enemy)
    sora_sfx_hit(m.atkp, 1.0f, at);
    du_hit_out(&m, at, now);
    if (b && g_duel_log)
        LOG("[duel] Reflect's burst on %s: %d hit(s), then the finisher (burst tier %d, %s, radius %.2f height %.2f)", du_who(), g_du_refl.na, B + 1,
            SP_TIER_NAME[SPELL_REFLECT][T], R, H);
}
// (slice (c), LoK s289 kbthrow, live duelthrow) kbthrow.h kt_flight, each frame of base Sora's thrown Keyblade after its enemy test:
// the opponent's drawn feet with that same test (du_throw_step: flat duelthrowr cm, default the 160 the Raid uses on enemies; the
// blade -50..220 cm above his feet), the FIGHT only, at most one hit on the way out and one on the way back. HIT src 4 "Keyblade
// throw": Power x kbthrowdmg % (du_throw_power), S = Str + Keyblade Str (a physical hit), the shot's atkp, not a spell, not a
// finisher; "from" = prev, the blade one frame before contact. No homing on him (LoK: his DU_ACTOR_TAG matches no enemy). -> DUT_*
static int du_throw(const float prev[3], const float pos[3], bool back, uint8_t *legs, int power, int pct, int atkp) {
    if (!g_du_throw || !g_duel || DU.sm.phase != DU_FIGHT || !legs) return DUT_NONE;
    uint64_t now = GetTickCount64();
    float e[3];
    if (!du_opp_feet(e, now)) return DUT_NONE;
    int leg = du_throw_step(legs, back, e, pos, (float)g_du_throw_r, KH_SCALE);
    if (leg == DUT_NONE) return DUT_NONE;
    int react = 3, kb1 = 0, kb2 = 0;
    ah_atkp(atkp, &react, &kb1, &kb2);  // (LoK: the row's EnemyReaction; the victim's game does not read it)
    NetDuelMsg m = {.power = (uint16_t)du_throw_power(power, pct), .src = DU_SRC_KBTHROW, .react = (uint8_t)react, .atkp = (uint16_t)atkp};
    m.stat = (uint16_t)(tl_sora_str() + kbt_key_str());
    sora_fx_event("hit_finish", pos, 0, KH_SCALE);  // (LoK lm_hit's spark for the Raid)
    sora_sfx_hit(atkp, 1.0f, e);
    if (g_duel_log)
        LOG("[duel] throw: the Keyblade meets %s on the way %s (%.2f m flat, %.2f m above his feet), from %.2f %.2f %.2f", du_who(),
            leg == DUT_OUT ? "out (it turns back)" : "back", du_hdist(e, pos), pos[1] - e[1], prev[0], prev[1], prev[2]);
    memcpy(g_du_from_next, prev, sizeof g_du_from_next), g_du_from_set = true;
    du_hit_out(&m, pos, now);
    return leg;
}
static bool du_throw_hook(const float prev[3], const float pos[3], bool back, uint8_t *legs, int power, int pct, int atkp) {   // (DU_THROW)
    return du_throw(prev, pos, back, legs, power, pct, atkp) == DUT_OUT;
}
// (slice (c), LoK s289 duelmagnet) the caster's side. magic2.h mg_magnet_spawn, when its enemy lock found none: locked on the duel
// opponent (his DU_ACTOR_TAG) = the lock target, his drawn feet (the centre then goes MG_MAG_H above the ground under him, as on an
// enemy). -> false = as before (duelmagnet 0, no fight, another target: the sphere goes ahead of Sora)
static bool du_magnet_lock(uint64_t target, float p[3]) {
    if (!g_du_magnet || !g_duel || DU.sm.phase != DU_FIGHT || target != DU_ACTOR_TAG) return false;
    float e[3];
    if (!du_opp_feet(e, GetTickCount64())) return false;
    memcpy(p, e, sizeof e);
    if (g_duel_log) LOG("[duel] Magnet: locked on %s, the sphere over his feet %.2f %.2f %.2f", du_who(), e[0], e[1], e[2]);
    return true;
}
// magic2.h mg_magnet_tick, each frame of the pull window, after its enemies: the sphere (KH2's radius; full size from the shot, as
// the enemy test) against his body (KH2's sum of radii: du_mag_grab) -> once per cast (Interval 0; Tears: DU_ACTOR_TAG in the cast's
// own hit list MGN.hit, LoK MgMagnet.du_hit): the HIT (src 6 Magnet, Power 100, S = Mag + Keyblade Mag, atkp 658; "from" = the
// sphere's centre: a Guard facing it blocks) and right after it the PULL with the same hseq (the hold radius rolled once now,
// re:0x40FBF0; left = the KH frames left in the window).
static void du_magnet_pull(const float c[3], int T, float left) {
    if (!g_du_magnet || !g_duel || DU.sm.phase != DU_FIGHT || !c || T < 0 || T > 2) return;
    MgMagnet *m = &MGN;
    for (int k = 0; k < m->nhit; k++)
        if (m->hit[k] == DU_ACTOR_TAG) return;  // (this cast had him)
    if (m->nhit >= 32) return;
    uint64_t now = GetTickCount64();
    float e[3];
    if (!du_opp_feet(e, now) || !du_mag_grab(c, e, (float)MG_MAG_R[T], KH_SCALE)) return;
    m->hit[m->nhit] = DU_ACTOR_TAG, m->hit_id[m->nhit++] = 0;
    NetDuelMsg h;
    du_mag_hit_msg(&h, mg_mag() + kbt_key_mag());
    float at[3] = {e[0], e[1] + 0.9f, e[2]};
    if (mg_fx_count() < 24) sora_fx_event(g_kbfx_spark_name ? g_kbfx_spark_name("hit") : "hit", at, 0, KH_SCALE);  // (the spark + sound mg_hit gives an enemy)
    sora_sfx_hit(h.atkp, 1.0f, at);
    memcpy(g_du_from_next, c, sizeof g_du_from_next), g_du_from_set = true;
    du_hit_out(&h, at, now);
    float hold = MG_PULL_KB1[T] + mg_rand01() * (MG_PULL_KB2[T] - MG_PULL_KB1[T]);
    NetDuelMsg q;
    du_mag_pull_msg(&q, DU.sm.id, h.hseq, c, MG_MAG_R[T], hold, MG_PULL_SWIRL[T], left, T);
    if (g_duel_log)
        LOG("[duel] Magnet grabs %s (#%u, %s): PULL, hold %u cm, swirl %d cm/frame, %u frames left%s", du_who(), q.hseq, SP_TIER_NAME[SPELL_MAGNET][T],
            q.hold_cm, q.swirl, q.frames, du_fake() ? " (the pretend friend: no body to pull)" : "");
    if (!du_fake()) du_send(&q, now);
}
// (LoK du_thunder_aim) Thunder with no enemy target: at the opponent when he is within KH2's LockOnRange and ahead (LoK GUESS:
// KH2's Thunder takes the battle target; here the friend is the only one). Tears' g_mg_aim gives (target, at) only: the cast's
// pos + direction come from its live Thunder object (magic.h g_spells, found by at = its 3 m-ahead aim)
static bool du_thunder_aim(uint64_t target, float at[3]) {
    if (!g_duel || DU.sm.phase != DU_FIGHT || (target && target != DU_ACTOR_TAG)) return false;
    float e[3];
    if (!du_opp_feet(e, GetTickCount64())) return false;
    for (int i = 0; i < 4; i++) {
        const SpellObj *o = &g_spells[i];
        if (!o->on || o->kind != SPELL_THUNDER || o->target != target || !tdu_thunder_is(o->pos, o->dir, at)) continue;
        if (!tdu_aim_ok(o->pos, o->dir, e, KH_LOCK_RANGE * KH_SCALE)) return false;
        memcpy(at, e, 12);
        return true;
    }
    return false;
}
static bool du_aim_chain(uint64_t target, float at[3]) {   // (g_mg_aim; LoK: du_thunder_aim, then hl_thunder_aim)
    if (du_thunder_aim(target, at)) return true;
    return DU.prev_aim && DU.prev_aim(target, at);
}
// (LoK s275 du_target, sora.c targets_build) the opponent as a KH2 target while the FIGHT runs (duellock): his drawn feet, his HP %
// from his SNAP (the pretend friend's own life), KH2's Sora part (a sphere 70 cm above the feet, radius 55). Then the Heartless'
static int du_targets(const float p[3], Target *out, int32_t *mx, int max) {
    int m = 0;
    float df[3];
    if (max > 0 && g_du_lock && g_duel && DU.sm.phase == DU_FIGHT && du_opp_feet(df, GetTickCount64())) {
        int pct = du_fake() ? du_pm(DU.fk.life, DU.fk.max) / 10 : du_peer_hp(DU.k);
        Target *t = &out[m];
        memset(t, 0, sizeof *t);
        t->actor = DU_ACTOR_TAG, t->life = pct < 1 ? 1 : pct > 100 ? 100 : pct, t->duel = true;
        t->d[0] = (df[0] - p[0]) / KH_SCALE, t->d[1] = (df[2] - p[2]) / KH_SCALE;
        t->dy = -((df[1] - p[1]) / KH_SCALE + KH_SORA_PART_H);
        t->hd = sqrtf(t->d[0] * t->d[0] + t->d[1] * t->d[1]);
        t->radius = KH_SORA_PART_R, t->height = KH_SORA_PART_R;  // (LoK GUESS: KH2's Sora part is a sphere; half-height = its radius)
        mx[m++] = 100;
    }
    if (DU.prev_tgt && m < max) m += DU.prev_tgt(p, out + m, mx + m, max - m);
    return m;
}
// (LoK sora.c's flinch du_front) a fresh duel hit (DU_FRONT_MS) = a hit from the attacker's side. LoK calls hl_front after it
// (a fresh Heartless claw wins): the Heartless' hook first here
static bool du_hurt_ext(const float feet[3], char *who, int n, bool *front) {
    if (DU.prev_hurt && DU.prev_hurt(feet, who, n, front)) return true;
    if (!g_duel || !DU.front_at || GetTickCount64() > DU.front_at + DU_FRONT_MS) return false;
    *front = du_from_front(feet, S.face, DU.front_from);
    snprintf(who, (size_t)n, "a duel hit from %s: %s", du_who(), *front ? "in front" : "behind");
    return true;
}

// ---- the packets ----
static void du_on_msg(int k, const NetDuelMsg *m, uint64_t now) {
    bool mine = DU.sm.phase != DU_IDLE && m->id == DU.sm.id && k == DU.k;
    if (g_duel_log && m->op != NDO_RING) LOG("[duel] net: %s from slot %d (duel %08x%s)", NDO_NAME[m->op < 8 ? m->op : 0], k + 1, (unsigned)m->id, mine ? "" : ", not ours");
    switch (m->op) {
    case NDO_ASK: {
        if (DU.sm.phase == DU_ASKED && m->id == DU.sm.id) return;  // (a copy)
        int why = du_gate_now(now, false, du_sm_busy(&DU.sm));
        if (why == DUG_OK) {  // (LoK s284: an ASK from a friend not drawn near us = too far / another map)
            float him[3];
            if (!du_peer_feet(k, him, now) || du_hdist(him, g_tnet_body) > 3 * g_du_near_m || fabsf(him[1] - g_tnet_body[1]) > 20.0f) why = DUG_FAR;
        }
        if (why != DUG_OK) {
            NetDuelMsg r = {.op = NDO_ANSWER, .id = m->id, .ans = DUA_BUSY, .why = (uint8_t)why};
            net_duel_send(k, &r, now);
            if (net_lograte_ok(&NETD.lr, now, NULL)) LOG("[duel] \"%s\" asked for a duel: answered busy (%s)", NET.slot[k].p.name, DUG_WHY[why]);
            return;
        }
        du_sm_asked(&DU.sm, m->id, now);
        DU.sm.limit_ms = (uint32_t)g_du_limit_s * 1000u;
        DU.k = k, DU.player = NET.slot[k].p.player;
        snprintf(DU.name, sizeof DU.name, "%s", NET.slot[k].p.name);
        DU.prompt = 2;
        sora_sfx_event("submenu", 1.0f);
        LOG("[duel] \"%s\" asks you for a duel: Triangle = Accept Duel (%d s)", DU.name, DU_ACCEPT_MS / 1000);
        char b[48];
        snprintf(b, sizeof b, "%.15s wants to duel", DU.name);
        du_banner(b, DU_ACCEPT_MS, now);
        return;
    }
    case NDO_ANSWER:
        if (!mine || DU.sm.phase != DU_ASKING) return;
        if (m->ans == DUA_ACCEPT) {
            int gw = du_gate_now(now, false, false);  // (LoK s273 review M3: the asker is checked again at the accept, not strict)
            if (gw != DUG_OK) {
                NetDuelMsg e = {.op = NDO_END, .id = DU.sm.id, .reason = DUE_CANCEL, .result = DUR_CANCEL};
                du_send(&e, now);
                LOG("[duel] \"%s\" accepted, but you can't duel now: %s (cancelled)", DU.name, DUG_WHY[gw]);
                du_drop("Duel cancelled", now);
                return;
            }
            memcpy(DU.c, m->c, 12), DU.r = m->radius_cm >= 100 && m->radius_cm <= 3000 ? m->radius_cm / 100.0f : g_du_ring_m;  // (review L5: 1 - 30 m)
            if (du_hdist(g_tnet_body, DU.c) > 60.0f || fabsf(DU.c[1] - g_tnet_body[1]) > 20.0f) memcpy(DU.c, g_tnet_body, 12);  // (a far centre = ours)
            du_sm_count(&DU.sm, now);
            LOG("[duel] \"%s\" accepted", DU.name);
            du_go_live(now);
        } else {
            char b[64];
            if (m->ans == DUA_BUSY) snprintf(b, sizeof b, "%.15s can't duel now", DU.name);
            else snprintf(b, sizeof b, "%.15s declined", DU.name);
            LOG("[duel] \"%s\" %s%s", DU.name, m->ans == DUA_BUSY ? "can't duel now: " : "declined (or let it time out)",
                m->ans == DUA_BUSY && m->why < DUG_N ? DUG_WHY[m->why] : "");
            du_drop(b, now);
        }
        return;
    case NDO_HIT:  // (LoK's magslamfree MS_FREE_ID case has no Tears side: no Magnesis slam)
        if (!mine || DU.sm.phase != DU_FIGHT || !du_seen_add(&DU.seen, m->hseq)) return;
        du_take_hit(m, now);
        return;
    case NDO_PULL: {  // (slice (c), LoK s289 duelmagnet) his Magnet's pull, after its HIT: its OWN seen list (du_mag_accept)
        int r = du_mag_accept(&DMP, m, mine ? DU.sm.id : 0, DU.sm.phase == DU_FIGHT, g_du_magnet != 0, g_du_magnet_lift != 0, now);
        if (!g_duel_log || r == DUMP_REPEAT) return;  // (the UDP copies: silent)
        if (r == DUMP_OK)
            LOG("[duel] pulled by %s's Magnet (#%u, tier %d): centre %.2f %.2f %.2f, radius %.0f cm, hold %.0f cm, swirl %.0f cm/frame, %.1f s (%s)",
                du_who(), m->hseq, DMP.tier + 1, DMP.c[0], DMP.c[1], DMP.c[2], DMP.radius, DMP.hold, DMP.swirl, DMP.left / KH_FPS,
                DMP.lift ? "lifted toward the centre" : "flat: duelmagnetlift 0");
        else if (r == DUMP_IMMUNE) LOG("[duel] PULL #%u ignored: immune (%.1f s left)", m->hseq, (double)(DMP.immune_until - now) / 1000.0);
        else LOG("[duel] PULL #%u ignored: %s", m->hseq, DUMP_WHY[r]);
        return;
    }
    case NDO_END:
        if (!mine) return;
        if (m->reason >= DUE_N || m->result >= DUR_N) {  // (LoK s273 review H1: a newer build's reason)
            NetDuelMsg c = *m;
            c.reason = m->reason >= DUE_N ? DUE_CANCEL : m->reason, c.result = m->result >= DUR_N ? DUR_CANCEL : m->result;
            LOG("[duel] END from slot %d with an unknown reason %u / result %u: read as cancel", k + 1, m->reason, m->result);
            du_on_msg(k, &c, now);
            return;
        }
        if (DU.sm.phase == DU_ASKED || DU.sm.phase == DU_ASKING) { LOG("[duel] \"%s\" called it off", DU.name); du_drop("Duel cancelled", now); return; }
        if (du_sm_live(&DU.sm)) { du_end(du_result_from_peer(m->reason, m->result), m->reason, false, now); return; }
        // (both of us dropped to 1 HP at once: each said "I lost" -> a draw on both)
        if (DU.sm.phase == DU_OVER && DU.sm.result == DUR_LOSE && DU.sm.reason == DUE_KO && m->reason == DUE_KO && m->result == DUR_LOSE) {
            DU.sm.result = DUR_DRAW;
            du_banner(du_result_txt(DUR_DRAW, DUE_KO), DU_OVER_MS, now);
            LOG("[duel] both KO at once: a draw");
        }
        return;
    case NDO_TIME:
        if (!mine || !du_sm_live(&DU.sm)) return;
        du_sm_time_his(&DU.sm, m->pm > 1000 ? 1000 : m->pm);
        return;
    case NDO_RING: {
        if (m->a == NET.me || m->b == NET.me) return;  // (our own duel: we draw it from our state)
        // (LoK s292 mpsec) a ring comes from one of its two duelists
        if (k < 0 || k >= NET_MAX_PEERS || (NET.slot[k].p.player != m->a && NET.slot[k].p.player != m->b)) return;
        uint8_t lo = m->a < m->b ? m->a : m->b, hi = m->a < m->b ? m->b : m->a;
        int s = -1;
        for (int i = 0; i < NET_MAX_PEERS; i++) {
            uint8_t ol = DU.other[i].a < DU.other[i].b ? DU.other[i].a : DU.other[i].b, oh = DU.other[i].a < DU.other[i].b ? DU.other[i].b : DU.other[i].a;
            if (DU.other[i].on && ol == lo && oh == hi) s = i;
        }
        if (!m->phase) {
            if (s >= 0) {
                if (DU.other[s].fx >= 0 && fx_mine(DU.other[s].fx, DU.other[s].gen)) sora_fx_kill(DU.other[s].fx);
                DU.other[s].on = false, DU.other[s].fx = -1;
                if (g_duel_log) LOG("[duel] the duel of players %u and %u is over (their ring is gone)", lo, hi);
            }
            return;
        }
        for (int i = 0; i < NET_MAX_PEERS && s < 0; i++) if (!DU.other[i].on) s = i, DU.other[i].fx = -1;
        if (s < 0) return;
        if (!DU.other[s].on && g_duel_log) LOG("[duel] players %u and %u duel: their ring at %.2f %.2f %.2f (you can't hit or be hit there)", lo, hi, m->c[0], m->c[1], m->c[2]);
        DU.other[s].on = true, DU.other[s].a = m->a, DU.other[s].b = m->b, DU.other[s].at = now;
        memcpy(DU.other[s].c, m->c, 12), DU.other[s].r = m->radius_cm >= 100 && m->radius_cm <= 3000 ? m->radius_cm / 100.0f : DU_RING_M;
        return;
    }
    }
}

// ---- the ring fx (KH2's Cure ring scaled, as the save points: user FYI "ring look = scaled Cure ring") ----
static void du_ring_fx_keep(int *fx, uint32_t *gen, const float c[3], float r) {
    bool alive = *fx >= 0 && fx_mine(*fx, *gen) && sora_fx_alive(*fx);
    if (alive) return;
    // the ring's size: duelringpct at 10 m, scaled with the radius (LoK GUESS: the Cure ring is ~4 m at 100 %)
    float sc = KH_SCALE * (float)g_du_ring_pct / 100.0f * (r / DU_RING_FX_REF_M);
    int h = sora_fx_event("cure_ring", c, 0, sc);
    *fx = h, *gen = fx_gen(h);
}

// ---- the screen text (sora_hud_notice: one slot; kairi-diag's notice wins; ours draws after the revive's, as LoK) ----
static void du_draw(uint64_t now) {
    DU.nq = 0;
    bool want = false;
#ifndef SORA_TOTK_NO_CAMP
    if (!DU.notice) DU.notice = (void (*)(const TcQuad *, int))(void *)GetProcAddress(GetModuleHandleA(NULL), "sora_hud_notice");
    const CampSeq *seq = DU.notice && !KDG.shown_kind ? mkc_seq() : NULL;
    if (seq) {
        CsOut o = {DU.q, 0, DU_NQ};
        int dg = DU.sm.phase == DU_COUNT || DU.sm.phase == DU_FIGHT ? du_count_digit(DU.sm.count0, now) : -1;
        if (dg != DU.last_digit && dg >= 0) sora_sfx_event(dg ? "cursor" : "decide", 1.0f);  // GUESS (LoK): the menu's cursor / decide SEs
        DU.last_digit = dg;
        if (dg > 0) {
            char b[4] = {(char)('0' + dg), 0};
            rv_text(&o, seq, b, 256, 150, 3.0f, 1, false);  // (LoK: big digits; GUESS look)
        } else if (dg == 0) rv_text(&o, seq, "Go!", 256, 150, 2.5f, 1, false);
        if (DU.sm.phase == DU_FIGHT || DU.sm.phase == DU_TIMEUP) {
            char b[16];
            du_clock_txt(du_sm_left(&DU.sm, now), b, (int)sizeof b);
            rv_text(&o, seq, b, 256, 18, 0.7f, 1, true);
        }
        if (DU.sm.phase == DU_ASKING) {
            char b[48];
            snprintf(b, sizeof b, "Duel: waiting for %.15s", du_who());
            rv_text(&o, seq, b, 256, 34, 0.5f, 1, true);
        }
        if (DU.banner_t0 && now < DU.banner_t0 + DU.banner_ms && DU.banner[0]) {
            uint64_t left = DU.banner_t0 + DU.banner_ms - now;
            float al = left >= 500 ? 1.0f : (float)left / 500.0f;
            bool big = DU.sm.phase == DU_OVER;
            rv_text(&o, seq, DU.banner, 256, big ? 150 : 34, big ? 1.2f : 0.5f, al, true);
        }
        for (int i = 0; i < o.n; i++) tc_quad_from_lok(&DU.tq[i], &DU.q[i]);
        DU.nq = o.n;
        want = o.n > 0;
    }
#else
    (void)now;
#endif
    if (want) {
        if (!DU.notice_sent && g_duel_log) LOG("[duel] text shown (%d quads)", DU.nq);
        DU.notice(DU.tq, DU.nq), DU.notice_sent = true;
    } else if (DU.notice_sent) {
        if (DU.notice && !KDG.shown_kind) DU.notice(NULL, 0);
        DU.notice_sent = false;
    }
}

// ---- the pretend opponent (LoK duelfake: a still target 3 m ahead; its hits are slice (b)) ----
static void du_fake_place(void) {
    DU.fk.on = true, DU.fk.max = DU.fk.life = DU_FAKE_LIFE, DU.fk.next_hit = 0;
    DU.fk.feet[0] = g_tnet_body[0] + sinf(S.face) * DU_FAKE_DIST, DU.fk.feet[1] = g_tnet_body[1], DU.fk.feet[2] = g_tnet_body[2] + cosf(S.face) * DU_FAKE_DIST;
    LOG("[duel] fake: a pretend friend at %.2f %.2f %.2f (3 m ahead), %d quarter hearts", DU.fk.feet[0], DU.fk.feet[1], DU.fk.feet[2], DU.fk.life);
}
static void du_fake_tick(uint64_t now) {
    // (Tears: the key comes at start through TOTK_SORA_NET_SET, before the world: placed at the first world update)
    if (DU.fake_mode && !DU.fk.on && !du_sm_busy(&DU.sm) && g_av_local_ok) du_fake_place();
    if (!DU.fk.on) return;
    if (now >= DU.fake_mark_at) {  // (a sparkle on its feet every 2 s: where it stands)
        DU.fake_mark_at = now + 2000;
        float m[3] = {DU.fk.feet[0], DU.fk.feet[1] + 0.9f, DU.fk.feet[2]};
        sora_fx_event("cure_sparkle", m, 0, KH_SCALE);
    }
    if (!du_fake()) {
        if (DU.fake_mode == 2 && !du_sm_busy(&DU.sm) && now >= DU.cool_until) {  // (it asks you)
            if (du_gate_now(now, false, false) != DUG_OK) return;
            du_sm_asked(&DU.sm, net_duel_nonce(), now);
            DU.sm.limit_ms = (uint32_t)g_du_limit_s * 1000u;
            DU.k = DU_FAKE_K, snprintf(DU.name, sizeof DU.name, "Pretend"), DU.prompt = 2;
            sora_sfx_event("submenu", 1.0f);
            du_banner("Pretend wants to duel", DU_ACCEPT_MS, now);
            LOG("[duel] fake: the pretend friend asks you for a duel: Triangle = Accept Duel");
        }
        return;
    }
    if (DU.sm.phase == DU_ASKING && now >= DU.sm.t0 + DU_FAKE_ACCEPT_MS) {
        du_centre_now(DU.fk.feet, DU.c), DU.r = g_du_ring_m;
        du_sm_count(&DU.sm, now);
        LOG("[duel] fake: the pretend friend accepted");
        du_go_live(now);
    }
    if (DU.sm.phase == DU_FIGHT && g_du_fake_hit_ms > 0) {  // (slice (b), LoK: it hits you every duelfakehit ms, the real victim path)
        if (!DU.fk.next_hit) DU.fk.next_hit = now + (uint64_t)g_du_fake_hit_ms;
        if (now >= DU.fk.next_hit) {
            DU.fk.next_hit = now + (uint64_t)g_du_fake_hit_ms;
            NetDuelMsg m = {.op = NDO_HIT, .id = DU.sm.id, .hseq = ++DU.fk.hseq, .power = (uint16_t)g_du_fake_pow,
                            .stat = (uint16_t)(tl_sora_str() + SL_KEY_STR), .atkp = 0, .react = 3};   // (LoK: our own Str + the Kingdom Key's)
            if (g_du_fake_fin > 0 && m.hseq % (unsigned)g_du_fake_fin == 0) m.flags |= NDH_FINISH;  // (LoK s286: the ragdoll check)
            memcpy(m.from, DU.fk.feet, 12), memcpy(m.at, g_tnet_body, 12);
            if (du_seen_add(&DU.seen, m.hseq)) du_take_hit(&m, now);
        }
    }
}

// ---- once a driver update (tnet_frame, after net_frame; LoK: sora_mod_frame after warp_tick) ----
static void du_off_all(const char *why, uint64_t now) {
    du_mag_stop(DUM_END_OFF, DUM_BRK_NONE, now);  // (LoK s289 duelmagnet: no pull = nothing)
    if (du_sm_live(&DU.sm)) du_end(DUR_CANCEL, DUE_CANCEL, true, now), LOG("[duel] stopped: %s", why);
    else if (DU.sm.phase == DU_ASKED) du_decline(DUA_BUSY, DUG_OFF, why, now);
    else if (DU.sm.phase == DU_ASKING) { NetDuelMsg m = {.op = NDO_END, .id = DU.sm.id, .reason = DUE_CANCEL}; du_send(&m, now); du_drop("", now); }
    if (DU.heal_at) {  // (a KO hold still waiting: heal + the party now)
        DU.heal_at = 0, du_heal_now(now);
        if (DU.party_was) P.on = true;
        DU.party_was = false;
    }
    du_sm_reset(&DU.sm), DU.prompt = 0, DU.k = -1;
    du_ring_fx_off();
    for (int i = 0; i < NET_MAX_PEERS; i++) {
        if (DU.other[i].on && DU.other[i].fx >= 0 && fx_mine(DU.other[i].fx, DU.other[i].gen)) sora_fx_kill(DU.other[i].fx);
        DU.other[i].on = false, DU.other[i].fx = -1;
    }
    DUS.live = DUS.floor = DUS.ko_hold = false, DUS.eat_x_until = 0;
    net_duel_drop_all();
}
static void du_live_line(const char *a, uint64_t now);
static void du_aids_tick(uint64_t now) {   // TEST AID TOTK_SORA_NET_DUELAT (LoK's live lab lines, timed)
    double t = sora_totk_world_s();
    if (!DU.naid || t < 0) return;
    for (int i = 0; i < DU.naid; i++) {
        TduAid *a = &DU.aid[i];
        bool ready = true;
        float f[3];
        if (a->op == TDA_ASK) ready = (a->arg == 0 && DU.fake_mode) || (a->arg >= 1 && a->arg <= NET_MAX_PEERS && net_duel_slot_ok(a->arg - 1) && du_peer_feet(a->arg - 1, f, now) && du_gate_now(now, true, false) == DUG_OK);
        else if (a->op == TDA_ACCEPT) ready = DU.sm.phase == DU_ASKED;
        int due = tdu_aid_due(a, t, ready);
        if (!due) continue;
        a->done = true;
        char ln[32];
        if (a->op == TDA_ASK) snprintf(ln, sizeof ln, "ask %d", a->arg);
        else snprintf(ln, sizeof ln, "%s", TDA_NAME[a->op]);
        LOG("[duel] TEST AID TOTK_SORA_NET_DUELAT: \"duel %s\" at world %.2f s%s", ln, t, due == 2 ? " (waited 60 s: goes anyway)" : "");
        du_live_line(ln, now);
    }
}
// (Tears) the KO floor when chestabil does not arm the exe clamp: Mickey's mask | revive's | the floor (LoK ca_survive ORs them)
static void du_floor_arm(void) {
    if (!DUS.floor || mk_ch_arms()) return;
    rv_bind();
    if (RV.surv_set) RV.surv_set(rv_mk_mask() | RV.mask | du_survive_mask());
}
static void du_frame(uint64_t now) {
    if (!g_duel || !NET.on) {
        bool other = false;  // (LoK s284: two others' ring seen here is cleaned up too)
        for (int i = 0; i < NET_MAX_PEERS; i++) other = other || DU.other[i].on;
        if (DUS.live || DUS.floor || DU.sm.phase != DU_IDLE || DU.ring_fx >= 0 || other || DU.heal_at) du_off_all(g_duel ? "net off" : "duel 0", now);
        du_mag_stop(DUM_END_OFF, DUM_BRK_NONE, now);  // (LoK s289 duelmagnet: no pull = nothing)
        if (DU.notice_sent) du_draw(now);
        if (DU.prompt_shown) DU.prompt_shown = false, sv_prompt_clear(), DUS.eat_x_until = 0;
        return;
    }
    net_duel_tick(now);
    int k;
    NetDuelMsg m;
    while (net_duel_pop(&k, &m)) du_on_msg(k, &m, now);
    // (LoK s289 duelmagnet) no driving frame for 1 s (Link has the body: a climb / swim / Sora hidden / an event) ends a pull; a
    // paused game (Tears: a paused tick since the last update, or KH2's pause menu up) never does
    if (du_mag_stale(&DMP, g_tnet_paused_ticks != 0 || camp_busy(), now)) du_mag_stop(DUM_END_OFF, DUM_BRK_NONE, now);
    du_aids_tick(now);
    // hits taken outside a duel (the gate's "a hit in 10 s"): a life drop we did not write
    int life = du_life(NULL);
    if (DU.life_seen >= 0 && life >= 0 && life < DU.life_seen && now > DU.own_write_ms + 500) DU.last_hit_ms = now;
    DU.life_seen = life;
    du_fake_tick(now);
    if (DU.heal_at && now >= DU.heal_at) {  // (s273: the KO hold is over)
        int l0 = du_life(NULL), l1 = du_heal_now(now);
        DU.heal_at = 0;
        if (DU.party_was) P.on = true;
        DU.party_was = false;
        LOG("[duel] KO hold over: healed %d -> %d, MP full%s", l0, l1, DU.heal_ch ? " (MP Charge ended)" : "");
    }
    // the opponent gone from the room / the slot
    if (DU.sm.phase != DU_IDLE && DU.sm.phase != DU_OVER && !du_fake() && !du_slot_him(DU.k)) {
        if (du_sm_live(&DU.sm)) du_end(DUR_WIN, DUE_GONE, false, now);
        else du_drop("Your friend left", now);
    }
    switch (du_sm_step(&DU.sm, now)) {
    case DUS_ASK_TIMEOUT:
        LOG("[duel] no answer from %s (duels off there, or an older build)", du_who());
        {
            char b[48];
            snprintf(b, sizeof b, "No answer from %.15s", du_who());
            du_drop(b, now);
        }
        break;
    case DUS_PROMPT_TIMEOUT: du_decline(DUA_DECLINE, 0, "no answer in 10 s", now); break;
    case DUS_FIGHT: LOG("[duel] Go! (%d s)", g_du_limit_s); break;
    case DUS_TIMEUP: {
        int mx = -1;
        uint16_t pm = du_pm(du_life(&mx), mx);
        du_sm_time_mine(&DU.sm, pm);
        if (du_fake()) du_sm_time_his(&DU.sm, du_pm(DU.fk.life, DU.fk.max));
        NetDuelMsg t = {.op = NDO_TIME, .id = DU.sm.id, .pm = pm};
        du_send(&t, now);
        LOG("[duel] time up: your HP %.1f %%", pm / 10.0);
        break;
    }
    case DUS_TIME_DECIDE:
        if (!DU.sm.his_time) {
            int hp = du_fake() ? du_pm(DU.fk.life, DU.fk.max) / 10 : du_peer_hp(DU.k);
            du_sm_time_his(&DU.sm, (uint16_t)(hp * 10));
            LOG("[duel] no TIME from %s: his last SNAP's HP %d %% decides", du_who(), hp);
        }
        break;
    case DUS_IDLE:
        DU.k = -1;
        break;
    }
    if (du_sm_time_ready(&DU.sm)) {
        int r = du_time_result(DU.sm.my_pm, DU.sm.his_pm);
        LOG("[duel] time limit: you %.1f %% vs %s %.1f %%", DU.sm.my_pm / 10.0, du_who(), DU.sm.his_pm / 10.0);
        du_end(r, DUE_TIME, true, now);  // (LoK s284: END carries our judged result)
    }
    if (du_sm_live(&DU.sm)) {
        if (P.on) P.on = false, party_all_off(), DU.party_was = true, LOG("[duel] the party was turned on mid-duel: off again (back after)");
        if (NET.loading || NET.dead) du_end(DUR_LOSE, DUE_LEFT, true, now);
        else {
            // enemies: near the ring or near me (one scan around each, alternating, 5 a second)
            static bool alt;
            static uint64_t next;
            bool scanned = false;
            if (now >= next) next = now + DU_SCAN_MS, alt = !alt, du_scan(now, alt ? DU.c : g_tnet_body, true), DU.scan_at = 0, scanned = true;
            if (scanned && g_du_enemy && (DU.scan_enemy_m >= 0 || DU.scan_chase_m >= 0)) {
                LOG("[duel] an enemy %s %.0f m from %s: no winner", DU.scan_enemy_m >= 0 ? "is" : "hunts you", DU.scan_enemy_m >= 0 ? DU.scan_enemy_m : DU.scan_chase_m,
                    alt ? "the ring" : "you");
                du_end(DUR_CANCEL, DUE_ENEMY, true, now);
            }
        }
        // (LoK s286: a finisher's knock-down may throw us across the line: the ring-out clock waits while BotW tumbles us;
        //  Tears: no knock-down / ragdoll known (du_knock): nothing tumbles us, the plain rule)
        if (du_sm_live(&DU.sm) && DU.sm.phase != DU_COUNT && du_out_step(&DU.out, !du_inside(DU.c, DU.r, g_tnet_body), now)) {
            LOG("[duel] you left the ring (%.1f m from its centre, radius %.1f): forfeit", du_hdist(g_tnet_body, DU.c), DU.r);
            du_end(DUR_LOSE, DUE_FORFEIT, true, now);
        }
        if (du_sm_live(&DU.sm) && !du_fake()) {
            // (LoK s273 review M2: the flag's own SNAP arrival time, not now)
            if (du_slot_him(DU.k) && (du_peer_flags(DU.k) & NF_DUEL)) {
                const NetPeer *pp = &NET.slot[DU.k].p;
                uint64_t at = pp->n > 0 ? pp->at[pp->n - 1] : 0;
                if (at > now) at = now;
                if (at > DU.last_flag_ms) DU.last_flag_ms = at;
            }
            if (du_peer_gone(DU.sm.count0, DU.last_flag_ms, now)) {
                LOG("[duel] %s's game shows no duel for %d s: it left (you win)", du_who(), DU_PEER_MS / 1000);
                du_end(DUR_WIN, DUE_GONE, true, now);
            }
        }
        // (no items: a meal from TotK's pause menu is put back; LoK PAUSE_STATE = a paused tick since the last update here)
        if (du_sm_live(&DU.sm) && DU.sm.phase != DU_COUNT) {
            if (g_tnet_paused_ticks) DU.paused_seen = true;
            int l = du_life(NULL);
            if (DU.paused_seen && DU.life_ok > 0 && l > DU.life_ok && du_life_set(DU.life_ok))
                LOG("[duel] a heal from TotK's menu (%d -> %d) taken back: no items in a duel", DU.life_ok, l), DU.own_write_ms = now;
            DU.paused_seen = false;
            DU.life_ok = du_life(NULL);
        }
        if (du_sm_live(&DU.sm) && now >= DU.ring_tx) du_ring_note(DU.sm.phase == DU_COUNT ? 1 : 2, now);
    }
    DUS.live = du_sm_live(&DU.sm);
    DUS.floor = DUS.live || DU.sm.phase == DU_OVER;
    DUS.ko_hold = DU.heal_at != 0;
    du_floor_arm();
    // fx: our ring, the others' rings
    if (DUS.live) du_ring_fx_keep(&DU.ring_fx, &DU.ring_gen, DU.c, DU.r);
    else du_ring_fx_off();
    for (int i = 0; i < NET_MAX_PEERS; i++) {
        if (!DU.other[i].on) continue;
        if (now > DU.other[i].at + DU_RING_STALE_MS) {
            if (DU.other[i].fx >= 0 && fx_mine(DU.other[i].fx, DU.other[i].gen)) sora_fx_kill(DU.other[i].fx);
            DU.other[i].on = false, DU.other[i].fx = -1;
            continue;
        }
        if (hypotf(DU.other[i].c[0] - g_tnet_body[0], DU.other[i].c[2] - g_tnet_body[2]) < 60.0f) du_ring_fx_keep(&DU.other[i].fx, &DU.other[i].gen, DU.other[i].c, DU.other[i].r);
    }
    du_draw(now);
}

// ---- the Triangle prompts (LoK du_input_prompt; Tears: right after react_tick, the pad latched this update) ----
static bool du_horse_near(uint64_t now) {
    static uint64_t said_at;
    if (g_du_horse_m <= 0 || DU.scan_horse_m < 0) return false;
    if (g_duel_log && now >= said_at + 5000) said_at = now, LOG("[duel] a horse %.1f m off: no \"Duel\" prompt (Triangle stays TotK's)", DU.scan_horse_m);
    return true;
}
static bool du_ride_near(uint64_t now) {   // (LoK s291 duelride: we ride; a friend's horse puppet = none in Tears)
    static uint64_t said_at;
    int why = du_ride_block(g_du_ride, MI.cls == MC_RIDE, -1.0f, g_du_horse_m);
    if (why == DURB_NONE) return false;
    if (g_duel_log && now >= said_at + 5000) said_at = now, LOG("[duel] you ride: no \"Duel\" prompt");
    return true;
}
// (s334 trcfix, review334b F1 = LoK s311 du_botw_action) -> true = TotK has its own A action prompt up now (or within
// TDU_ATT_HOLD_MS): the duel prompt txt yields, Triangle stays TotK's A. duelatt 0 = false, nothing read (the s333 prompts).
// One duellog line per 5 s while it holds a prompt back.
static struct { uint64_t seen_at, said_at; bool was_up; } DUATT;
static bool du_totk_action_up(void) {
    char scr[2048];   /* s334 review334h H2: was 512 */
    return sora_totk_screens(scr, sizeof scr) > 0 && tdu_att_open(scr);
}
static bool du_totk_action(uint64_t now, const char *txt) {
    if (!g_du_att) return false;
    if (!tdu_att_yield(g_du_att, du_totk_action_up(), now, &DUATT.seen_at)) return false;
    if (g_duel_log && (!DUATT.said_at || now >= DUATT.said_at + 5000))
        DUATT.said_at = now ? now : 1, LOG("[duel] TotK's own A action is up (DoCommand): no \"%s\" prompt (Triangle stays TotK's)", txt);
    return true;
}
// duellog only (the lab's proof): one line each time TotK's action prompt screen opens / closes while duels run
static void du_totk_action_watch(bool can) {
    if (!g_duel_log || !g_du_att) return;
    bool up = du_totk_action_up();
    if (up == DUATT.was_up) return;
    DUATT.was_up = up;
    LOG("[duel] TotK's own A prompt (DoCommand) %s at %.2f %.2f %.2f (%s)", up ? "UP" : "down", g_tnet_body[0], g_tnet_body[1], g_tnet_body[2], can ? "free play" : "no free play");
}
static uint64_t du_block_extra(void) { return (DU.prev_block ? DU.prev_block() : 0) | (du_eat_x() ? sv_tri_bit(kh2_layout()) : 0); }
static bool du_sv_busy(void) { return (DU.prev_sv_busy && DU.prev_sv_busy()) || DU.prompt_shown; }
static void du_prompt_off(void) {
    if (!DU.prompt_shown) return;
    DU.prompt_shown = false;
    sv_prompt_clear();
}
// block = no free play (event, load, a menu screen, Sora not drawn, KH2's pause menu), as react_tick's
static void du_prompt_tick(bool block) {
    if (!DU.sv_chained) {   // (after react_init: it sets the busy hook itself)
        DU.sv_chained = true;
        DU.prev_sv_busy = g_sv_busy_hook, g_sv_busy_hook = du_sv_busy;
    }
    if (!g_duel || !NET.on) { du_prompt_off(); return; }
    uint64_t now = GetTickCount64();
    bool react = RC.up || SVP.up;   // (a Save / Dodge prompt is up: it keeps Triangle, LoK REACT.kind)
    bool can = !block && S.ph == PH_GROUND && !A.special && !hurt_owns() && !guard_owns() && !roll_owns();   // (LoK: ground, ACT_IDLE, no special)
    const char *txt = NULL;
    if (DU.sm.phase == DU_ASKED && DU.prompt == 2) {
        if (!react && can && !du_menu_up()) txt = "Accept Duel";
        float him[3];  // (he walked off: declined)
        if (!du_fake() && du_opp_feet(him, now) && du_hdist(him, g_tnet_body) > 3 * g_du_near_m) { du_decline(DUA_DECLINE, 0, "he walked off", now); du_prompt_off(); return; }
        int why = du_gate_now(now, false, false);
        if (why != DUG_OK) { du_decline(DUA_BUSY, why, DUG_WHY[why], now); du_prompt_off(); return; }
    } else if (DU.sm.phase == DU_IDLE && !react && can) {
        DU.prompt = 0;
        if (!DU.idle_since) DU.idle_since = now;
        // (LoK: Triangle is the game's A too: "Duel" only after standing still DU_IDLE_MS facing the friend)
        if (now >= DU.idle_since + DU_IDLE_MS && du_gate_now(now, true, false) == DUG_OK && !du_horse_near(now) && !du_ride_near(now)) {
            float best = g_du_near_m, f[3], fw[2] = {sinf(S.face), cosf(S.face)};
            int pick = -1;
            if (DU.fake_mode == 1 && DU.fk.on && du_hdist(DU.fk.feet, g_tnet_body) <= best && du_facing(g_tnet_body, fw, DU.fk.feet)) pick = DU_FAKE_K, best = du_hdist(DU.fk.feet, g_tnet_body);
            for (int k = 0; k < NET_MAX_PEERS; k++) {
                if (!net_duel_slot_ok(k) || !du_peer_feet(k, f, now)) continue;
                uint16_t fl = du_peer_flags(k);
                if (fl & (NF_DEAD | NF_LOADING | NF_DUEL | NF_DOWNED)) continue;
                float d = du_hdist(f, g_tnet_body);
                if (d <= best && fabsf(f[1] - g_tnet_body[1]) < 3.0f && du_facing(g_tnet_body, fw, f)) best = d, pick = k;
            }
            if (pick != -1) DU.prompt = 1, DU.prompt_k = pick, txt = "Duel";
        }
    }
    if (!can) DU.idle_since = 0;
    du_totk_action_watch(can);   // (duellog only)
    if (!txt) { du_prompt_off(); return; }
    if (du_totk_action(now, txt)) {   // (s334 trcfix = LoK s311 duelprompt: Open / Talk / Pick up ... up: no prompt, Triangle goes on to TotK as A)
        if (DU.prompt == 1) DU.prompt = 0;   // ("Accept Duel" keeps prompt 2: his ask still waits; step away or use the command menu)
        du_prompt_off();
        return;
    }
    DUS.eat_x_until = now + 150;  // (the block chain: TotK does not get this Triangle)
    uint64_t tri = sv_tri_bit(kh2_layout());
    if (g_pad_ok && (g_pad.pressed & tri)) {
        g_pad.pressed &= ~tri, g_pad.held &= ~tri;
        du_prompt_off();
        if (DU.prompt == 1) du_ask(DU.prompt_k, now);
        else du_accept(now);
        return;
    }
    if (!sv_prompt_ok()) {
        static bool said;
        if (!said) said = true, LOG("[duel] no Reaction Command slot / camp font: the prompt is not drawn, Triangle still works");
        return;
    }
    if (!DU.prompt_shown) {
        SVP.t0 = now;   // (the box's fade in)
        if (g_duel_log) LOG("[duel] Triangle prompt \"%s\"", txt);
    }
    DU.prompt_shown = true;
    if (sv_rcs_show(txt)) {   // KH2's slot over the command menu; an old box that was up is cleared once
        if (SVP.box && SVP.quads) SVP.quads(NULL, 0), SVP.box = false;
    } else sv_box_draw_txt(txt);
}

// ---- (slice (c), LoK s289 duelmagnet) the pull on us: the break-free press + the drive ----
// LoK du_input's du_mag_input: while a pull holds us, a Guard / Dodge Roll / Quick Run press (Square = the guard button: the stick
// picks which, guard.h's own neutral rule) or an Aerial Dodge press (Cross = Jump in the air) on THIS game breaks free. Tears: read
// in the pad filter (combo.h pad_tick, the presses as latched, before the free-play block uses them), so the move itself plays this
// update if Sora can do it now (LoK). LoK GUESS (the user's to judge): the press breaks free whether or not the move is learned.
// Not a press the L shortcut page (its face buttons) or an open submenu (Cross = back there) takes. air = Sora's phase is not the
// ground (GUESS for LoK's LINK_GROUND).
static void du_mag_input(void) {
    if (!DMP.on || !g_pad_ok || (g_mg_l && (g_pad.held & MG_L)) || M.shortcut) return;
    bool sq = (g_pad.pressed & g_guard_btn) != 0, cr = (g_pad.pressed & PAD_X) != 0 && M.sub < 0;
    if (!sq && !cr) return;
    bool stick = !guard_stick_neutral(g_pad.lx, g_pad.ly);
    bool roll = gw_roll_form_ok() && g_roll_on > 0 && (!g_roll_ab_hook || g_roll_ab_hook()) && mot_of(MOT_ROLL);
    int brk = du_mag_break(sq, cr, S.ph != PH_GROUND, stick, roll, qr_lv() > 0);
    if (brk) du_mag_stop(DUM_END_BREAK, brk, GetTickCount64());
}
static void du_pad_filter(void) {   // (combo.h g_pad_filter, over the revive's)
    du_mag_input();
    if (DU.prev_filter) DU.prev_filter();
}
// sora_totk.c, right after move_tick (LoK: the driving tick's last word on the velocity): a pull on us = KH2's step REPLACING the
// velocity (move.h lets the body go while the hold's reaction owns it: "hurt reaction"). It is the velocity route, so TotK's
// collision stays: walls and the floor stop him. lift: the y servo carries him (no gravity); flat: TotK's gravity keeps him down.
// Driven only in free play with the Cct in its ground / air step mode (else no driving frame: du_mag_stale ends it after 1 s,
// LoK's "Link has the pad"). Ends here: duelmagnet / duel 0, the fight over, riding (LoK: the board), TotK's knock-down verb (LoK:
// BotW's ragdoll; GUESS by verb, hurt.h hurt_big_verb), the warp failsafe, the window. No pull = nothing.
static void du_mag_drive(const float p[3], float kh, int verb, bool free) {
    if (!DMP.on) return;
    uint64_t now = GetTickCount64();
    if (DU.sm.phase != DU_FIGHT) { du_mag_stop(DUM_END_DUEL, DUM_BRK_NONE, now); return; }
    if (!g_du_magnet || !g_duel || !NET.on || MI.cls == MC_RIDE) { du_mag_stop(DUM_END_OFF, DUM_BRK_NONE, now); return; }
    if (hurt_big_verb(verb)) { du_mag_stop(DUM_END_FINISH, DUM_BRK_NONE, now); return; }
    if (!free || !MX.bridge || MX.mode() >= 2) return;  // (no driving frame: Link's own state)
    float v[3];
    if (du_mag_tick(&DMP, kh, p, KH_SCALE, now, v)) { du_mag_after(now); return; }
    static float y0;
    if (DMP.nframes == 1) y0 = p[1];
    bool posed = du_mag_pose(DMP.c, p);
    float sc = KH_FPS * KH_SCALE;  // (cm per KH frame -> m/s, as move.h's velocity out)
    MX.set_vel(1, v[0] * sc, v[2] * sc);
    MX.set_vel_y(DMP.lift, v[1] * sc);
    if (posed) MX.set_yaw(S.face);
    static uint64_t next_log;
    if (g_duel_log && (DMP.nframes == 1 || now >= next_log)) {
        next_log = now + 500;
        LOG("[duel] pull: %.2f m from the centre, up %+.2f m, %.1f s left, v %.1f %.1f %.1f cm/frame%s", DMP.dist / 100, p[1] - y0,
            DMP.left / KH_FPS, v[0], v[1], v[2], posed ? "" : " (no held motion in this bake)");
    }
}

#include "sora_totk_netduelmenu.h"   // (slice (c): the command menu's "Duel", LoK sora_duelmenu.h)

// ---- keys (LoK du_live_key, slice (a)'s keys; slices (b) / (c) add theirs here) ----
static bool du_live_key(const char *key, int v) {
    uint64_t now = GetTickCount64();
    if (!strcmp(key, "duel")) {
        if (g_duel == (v != 0)) return true;
        g_duel = v != 0;
        LOG("[duel] duel %d (%s)", g_duel, g_duel ? "a Triangle \"Duel\" near a friend, his \"Accept Duel\", the ring, KH2 damage" : "off: no prompt, no answer, no hits");
    } else if (!strcmp(key, "duellog")) g_duel_log = v != 0, LOG("[duel] duellog %d", g_duel_log);
    else if (!strcmp(key, "duelring")) g_du_ring_m = v < 3 ? 3.0f : v > 30 ? 30.0f : (float)v, LOG("[duel] ring radius %.0f m (next duel)", g_du_ring_m);
    else if (!strcmp(key, "duelringpct")) g_du_ring_pct = v < 5 ? 5 : v > 1000 ? 1000 : v, du_ring_fx_off(), LOG("[duel] ring fx size %d %%", g_du_ring_pct);
    else if (!strcmp(key, "duelhorse")) g_du_horse_m = v < 0 ? 0.0f : v > 30 ? 30.0f : (float)v,
                                        LOG("[duel] duelhorse %.0f (%s)", g_du_horse_m, g_du_horse_m > 0 ? "no \"Duel\" prompt with a horse this close" : "off: as before");
    else if (!strcmp(key, "duelride")) g_du_ride = v != 0, LOG("[duel] duelride %d (%s)", g_du_ride, g_du_ride ? "no \"Duel\" while you ride" : "off: as before");
    else if (!strcmp(key, "duelhorseall")) g_du_horse_all = v != 0, LOG("[duel] duelhorseall %d (Tears: TotK's object list already holds every horse kind)", g_du_horse_all);
    else if (!strcmp(key, "duelnear")) g_du_near_m = v < 1 ? 1.0f : v > 30 ? 30.0f : (float)v, LOG("[duel] the Duel prompt within %.0f m", g_du_near_m);
    else if (!strcmp(key, "dueltime")) g_du_limit_s = v < 10 ? 10 : v > 3600 ? 3600 : v, LOG("[duel] time limit %d s (next duel)", g_du_limit_s);
    else if (!strcmp(key, "duelchase")) g_du_chase = v != 0, LOG("[duel] duelchase %d (Tears: no TotK \"hunts you\" read known: only the 30 m rule counts)", g_du_chase);
    else if (!strcmp(key, "duelatt")) {   // (s334 trcfix = LoK s312 pinflips: one line only when the value changes)
        if (g_du_att != (v != 0)) {
            g_du_att = v != 0, DUATT.seen_at = 0, DUATT.was_up = false;
            LOG("[duel] duelatt %d (%s)", g_du_att, g_du_att ? "the Duel prompts yield to TotK's own A action (Open, Talk, Pick up ...)" : "off: the Duel prompts never yield to TotK's A action (as in s333)");
        }
    }
    else if (!strcmp(key, "duelenemy")) g_du_enemy = v != 0, LOG("[duel] duelenemy %d (%s)", g_du_enemy, g_du_enemy ? "an Enemy_* within 30 m blocks / ends a duel" : "LAB: enemies never block or end a duel");
    // (slice (b), LoK's keys)
    else if (!strcmp(key, "duelfakehit")) g_du_fake_hit_ms = v < 0 ? 0 : v, LOG("[duel] the pretend friend hits every %d ms (0 = never)", g_du_fake_hit_ms);
    else if (!strcmp(key, "duellock")) g_du_lock = v != 0, LOG("[duel] lock-on to the opponent %s", g_du_lock ? "ON" : "off");
    else if (!strcmp(key, "duelfakepow")) g_du_fake_pow = v < 1 ? 1 : v > 1000 ? 1000 : v, LOG("[duel] the pretend friend's Power %d", g_du_fake_pow);
    else if (!strcmp(key, "dueldmg")) g_du_dmg_pct = v < 1 ? 1 : v > 1000 ? 1000 : v, LOG("[duel] damage you take in a duel x %d %%", g_du_dmg_pct);
    else if (!strcmp(key, "duelrag")) g_du_rag = v != 0, LOG("[duel] duelrag %d (a finisher on you %s)", g_du_rag, g_du_rag ? "knocks you down (Tears: no knock-down known, logged)" : "is a normal hit");
    else if (!strcmp(key, "duelfakefin")) g_du_fake_fin = v < 0 ? 0 : v, LOG("[duel] the pretend friend's every %d-th hit is a finisher (0 = none)", g_du_fake_fin);
    else if (!strcmp(key, "duelgod")) {
        if (g_du_god != (v != 0))  // (LoK s290: one line only when the value changes)
            g_du_god = v != 0, LOG("[duel] duelgod %d (%s)", g_du_god, g_du_god ? "the Debug Menu's God Mode does not refill your life while a duel runs here; back after it"
                                                                                : "off: God Mode refills your life in a duel too (as before)");
    }
    // (slice (c), LoK's keys; s290: default ON, a rewrite re-applies every line: one line only when the value changes)
    else if ((!strcmp(key, "duelreflect") && g_du_reflect == (v != 0)) || (!strcmp(key, "duelmagnet") && g_du_magnet == (v != 0)) ||
             (!strcmp(key, "duelthrow") && g_du_throw == (v != 0))) {
    } else if (!strcmp(key, "duelreflect"))
        g_du_reflect = v != 0, LOG("[duel] duelreflect %d (Reflect's burst %s)", g_du_reflect,
                                   g_du_reflect ? "hits the duel opponent too: A on its Interval, then B once as a finisher (src 7 Reflect)" : "hits TotK's enemies only");
    else if (!strcmp(key, "duelmagnet")) {
        g_du_magnet = v != 0;
        if (!g_du_magnet) du_mag_stop(DUM_END_OFF, DUM_BRK_NONE, now);
        LOG("[duel] duelmagnet %d (%s)", g_du_magnet, g_du_magnet ? "your Magnet pulls the duel opponent and hits him once (src 6 Magnet); a pull on you breaks with Guard / Dodge Roll / Aerial Dodge / Quick Run, then 3 s with no new pull"
                                                                  : "off: Magnet ignores the duel opponent, a pull from him is dropped (as before)");
    } else if (!strcmp(key, "duelmagnetlift"))
        g_du_magnet_lift = v != 0, LOG("[duel] duelmagnetlift %d (the next pull on you: %s)", g_du_magnet_lift,
                                       g_du_magnet_lift ? "lifted toward Magnet's raised centre, KH2's 3D pull" : "flat, in the ground plane: you stay down");
    else if (!strcmp(key, "duelthrow"))
        g_du_throw = v != 0, LOG("[duel] duelthrow %d (%s)", g_du_throw, g_du_throw ? "your thrown Keyblade hits the opponent: once on the way out, once back" : "off: the thrown Keyblade flies through him");
    else if (!strcmp(key, "duelthrowr")) g_du_throw_r = v < 20 ? 20 : v > 600 ? 600 : v, LOG("[duel] the thrown Keyblade meets him within %d cm (flat)", g_du_throw_r);
    else if (dum_live_set(key, v)) {}   // (the Duel menu row: duelmenu / duelmenux / duelmenuy, sora_totk_netduelmenu.h)
    else if (!strcmp(key, "duelfake")) {
        if (du_fake() && du_sm_busy(&DU.sm)) du_off_all("duelfake changed", now);
        DU.fake_mode = v < 0 ? 0 : v > 2 ? 2 : v;
        if (DU.fake_mode && g_av_local_ok) du_fake_place();   // (else at the first world update, du_fake_tick)
        else DU.fk.on = false;
        LOG("[duel] duelfake %d (%s)", DU.fake_mode, DU.fake_mode == 1 ? "walk up to it: Triangle = Duel" : DU.fake_mode == 2 ? "it asks you: Triangle = Accept Duel" : "off");
    } else return false;
    return true;
}
// LoK "duel diag": the state + one line per friend (du_prompt_diag_fmt) + the net counts
static void du_diag_friends(uint64_t now) {
    float fw[2] = {sinf(S.face), cosf(S.face)}, f[3];
    int gate = du_gate_now(now, true, false);
    int ride_why = du_ride_block(g_du_ride, MI.cls == MC_RIDE, -1.0f, g_du_horse_m);
    int n = 0;
    for (int k = 0; k < NET_MAX_PEERS; k++) {
        if (!NET.slot[k].used) continue;
        n++;
        DuPromptDiag g = {.slot = k + 1, .name = NET.slot[k].p.name[0] ? NET.slot[k].p.name : "?", .slot_ok = net_duel_slot_ok(k), .near_m = g_du_near_m,
                          .phase = DU_PH_NAME[DU.sm.phase], .gate = DUG_WHY[gate], .horse_m = DU.scan_horse_m, .horse_cap = g_du_horse_m, .ride_why = ride_why,
                          .own_horse_m = DU.scan_horse_m, .own_on = g_du_horse_all != 0};
        g.cool_left_s = now < DU.cool_until ? (float)(DU.cool_until - now) / 1000.0f : 0.0f;
        g.idle_s = DU.idle_since && now >= DU.idle_since ? (float)(now - DU.idle_since) / 1000.0f : 0.0f;
        g.have_pose = du_peer_feet(k, f, now);
        if (g.have_pose) {
            g.dist = du_hdist(f, g_tnet_body), g.dy = f[1] - g_tnet_body[1], g.ang_deg = du_face_angle_deg(g_tnet_body, fw, f);
            g.flags = du_peer_flags(k), g.bad_flags = (g.flags & (NF_DEAD | NF_LOADING | NF_DUEL | NF_DOWNED)) != 0;
        }
        char ln[640];
        du_prompt_diag_fmt(ln, sizeof ln, &g);
        LOG("%s", ln);
    }
    if (!n) LOG("[duel] diag: no friend in a slot (nobody to ask)");
}
// LoK du_live_line's lab lines (here from the TEST AID): ask <slot> | accept | decline | end | diag
static void du_live_line(const char *a, uint64_t now) {
    int s;
    if (!g_duel) LOG("[duel] live: duel %s ignored: duel is 0", a);
    else if (sscanf(a, "ask %d", &s) == 1) {
        if (s == 0 && DU.fake_mode) du_ask(DU_FAKE_K, now);
        else du_ask(s - 1, now);
    } else if (!strcmp(a, "accept")) du_accept(now);
    else if (!strcmp(a, "decline")) du_decline(DUA_DECLINE, 0, "live duel decline", now);
    else if (!strcmp(a, "end")) {
        if (du_sm_live(&DU.sm)) du_end(DUR_LOSE, DUE_GAVEUP, true, now);
        else if (DU.sm.phase == DU_ASKING) { NetDuelMsg m = {.op = NDO_END, .id = DU.sm.id, .reason = DUE_CANCEL}; du_send(&m, now); du_drop("Duel cancelled", now); }
        else if (DU.sm.phase == DU_ASKED) du_decline(DUA_DECLINE, 0, "live duel end", now);
    } else if (!strcmp(a, "diag")) {
        du_scan(now, g_tnet_body, true);
        int why = du_gate_now(now, true, du_sm_busy(&DU.sm));
        LOG("[duel] diag: phase %s (%s), %s, ring %.1f m at %.2f %.2f %.2f, gate here: %s (enemy %.0f m, hunting %.0f m), hits dealt %d taken %d blocked %d, "
            "duels %u, floor %d", DU_PH_NAME[DU.sm.phase], DU.sm.role == DU_ROLE_ASKER ? "asker" : DU.sm.role == DU_ROLE_FRIEND ? "friend" : "-",
            du_who(), DU.r, DU.c[0], DU.c[1], DU.c[2], DUG_WHY[why], DU.scan_enemy_m, DU.scan_chase_m, DU.nhits_dealt, DU.nhits_taken, DU.nblocked, DU.nduels, DUS.floor);
        if (g_du_magnet || DMP.on)  // (LoK s289 duelmagnet)
            LOG("[duel] diag: Magnet pull on you %s (#%u, %.1f s left), last end: %s%s%s, immune %.1f s more, lift %d", DMP.on ? "ON" : "off", DMP.hseq,
                DMP.on ? DMP.left / KH_FPS : 0.0f, DUM_END_NAME[DMP.why < DUM_END_N ? DMP.why : 0], DMP.why == DUM_END_BREAK ? " by " : "",
                DMP.why == DUM_END_BREAK ? DUM_BRK_NAME[DMP.brk < DUM_BRK_N ? DMP.brk : 0] : "", DMP.immune_until > now ? (double)(DMP.immune_until - now) / 1000.0 : 0.0,
                g_du_magnet_lift);
        du_diag_friends(now);
        {   // (s334 trcfix = LoK s311's diag line)
            bool up = du_totk_action_up();
            LOG("[duel] diag TotK's own A action: %s (duelatt %d: %s)", up ? "DoCommand up" : "none", g_du_att,
                up && g_du_att ? "BLOCKS: the duel prompts yield, Triangle stays TotK's" : "ok");
        }
        net_duel_diag();
    } else LOG("[duel] live: \"%s\"? (ask <slot> | accept | decline | end | diag)", a);
}

// ---- the early hooks' Tears side ----
// chestabil's chain (LoK ca_survive: mask |= du_survive_mask()); the earlier holders' masks stay in
static int (*g_du_prev_surv)(void);
static int du_surv_or(void) { return (g_du_prev_surv ? g_du_prev_surv() : 0) | du_survive_mask(); }
// the revive never arms in a duel (LoK sora_revive.h rv_duel_on)
static bool rv_duel_on(void) { return du_floor_on() || du_on_wire() || du_sm_live(&DU.sm); }
// (slice (b)) the refusals in the single-player headers (sora_totk_netfx.h's macros)
static bool du_cmd_refused(const char *what) {   // (LoK du_cast_gate: Drive Forms / Limits / party Limits / summons)
    if (!g_duel || !DUS.live) return false;
    sora_sfx_event("error", 1.0f);
    LOG("[duel] command %s refused in a duel (no Drive Forms / Limits / summons)", what);
    return true;
}
static bool du_items_refused(void) {   // (LoK sora_meals.h du_no_items: the Items page's use; the error SE is the page's)
    if (!du_no_items()) return false;
    LOG("[duel] Items: use refused in a duel (no items)");
    return true;
}
static bool du_god_wait_tick(int life, int max) {   // (LoK sora_dbgmenu.h dbm_god_tick_'s wait + its two lines)
    int e = du_god_edge(&DU.god_dw, du_god_wait());
    if (e > 0) LOG("[dbgmenu] god mode: paused for the duel (no life refill until it is over; life %d / %d)", life, max);
    else if (e < 0) LOG("[dbgmenu] god mode: back after the duel (the life refill runs again; life %d / %d)", life, max);
    return DU.god_dw;
}

// tnet_frame's first call, after rv_init (the chains) + the test aids
static void du_init(void) {
    if (DU.inited) return;
    DU.inited = true;
    HMODULE x = GetModuleHandleA(NULL);
    DU.ray = (int (*)(const float *, const float *, float *, float *))(void *)GetProcAddress(x, "sora_totk_raycast");
    DU.objects = (int (*)(SoraTotkEnemy *, int, float))(void *)GetProcAddress(x, "sora_totk_objects");
    g_du_prev_surv = g_ca_surv_or, g_ca_surv_or = du_surv_or;
    DU.prev_block = g_combo_block_extra, g_combo_block_extra = du_block_extra;
    // (slice (b)) the hits' hooks, over the Heartless' (heartless_init) / aircombo's (aircombo_init): both ran at the first call
    DU.prev_hit = g_hit_extra, g_hit_extra = du_hit_chain;
    DU.prev_spell = g_mg_extra, g_mg_extra = du_spell_chain;
    DU.prev_aim = g_mg_aim, g_mg_aim = du_aim_chain;
    DU.prev_tgt = g_tgt_extra, g_tgt_extra = du_targets;
    DU.prev_hurt = g_hurt_ext, g_hurt_ext = du_hurt_ext;
    DU.prev_start = g_combo_start_hook, g_combo_start_hook = du_start_hook;
    DU.prev_filter = g_pad_filter, g_pad_filter = du_pad_filter;   // (slice (c): the Magnet break-free press, over the revive's)
    dum_init();   // (slice (c): the Duel menu row's chains, over the summon menu's: sora_totk_netduelmenu.h)
#ifndef SORA_TOTK_NO_CAMP
    if (!SVP.rc) SVP.rc = (int (*)(int, int, const TcQuad *, int))(void *)GetProcAddress(x, "sora_hud_menu_rc");   // (as react_init: savept off = here)
    if (!SVP.quads) SVP.quads = (void (*)(const TcQuad *, int))(void *)GetProcAddress(x, "sora_hud_quads");
    if (!SVP.icon) { const char *ic = sora_totk_cfg("TOTK_PROMPTS"); SVP.icon = ic && !strcmp(ic, "xbox") ? 43 : 42; }
    if (!SVP.seq_buf) sv_font_load();
#endif
    const char *e = sora_totk_cfg("TOTK_SORA_NET_DUELAT");
    if (e && *e) DU.naid = tdu_aid_parse(e, DU.aid, TDU_AID_MAX);
    LOG("[duel] co-op duels %d (LoK sora_duel.h, slices (a) + (b) + (c): ask / accept / ring / countdown / end + the blade / spell hits, "
        "dueldmg %d %%, duellock %d, duelgod %d, duelatt %d; duelreflect %d, duelmagnet %d (lift %d), duelthrow %d (%d cm), duelmenu %d): ring %.0f m, prompt within "
        "%.0f m, %d s; floor ray %s, horse list %s, \"hunts you\" read none (duelchase N/A); hooks over: hits %s, spells %s, aim %s, targets %s, "
        "flinch %s, swing start %s; TEST AID duelat: %d line(s)%s%s",
        g_duel, g_du_dmg_pct, g_du_lock, (int)g_du_god, g_du_att, g_du_reflect, g_du_magnet, g_du_magnet_lift, g_du_throw, g_du_throw_r, g_dum, g_du_ring_m, g_du_near_m, g_du_limit_s, DU.ray ? "sora_totk_raycast" : "MISSING (the middle height)",
        DU.objects ? "sora_totk_objects" : "MISSING (duelhorse sees none)", DU.prev_hit ? "the Heartless'" : "none", DU.prev_spell ? "the Heartless'" : "none",
        DU.prev_aim ? "the Heartless'" : "none", DU.prev_tgt ? "the Heartless'" : "none", DU.prev_hurt ? "the Heartless'" : "none",
        DU.prev_start ? "aircombo's" : "none", DU.naid, DU.naid ? ": " : "", DU.naid ? e : "");
}
