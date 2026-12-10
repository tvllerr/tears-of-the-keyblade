// Sora in TotK (Tears of the Keyblade), s327 hlcoop: the COMMON Heartless (Shadow, Soldier, Large Body) in co-op, on the co-op
// boss machinery of sora_totk_netboss.h (included from there, after nb_note: it uses NB / NbObj / nb_who / nb_live_slot).
// NEW + GUESS design (Legend of Kairi has none: sw-a41 runtime/sora_heartless.h removes every Heartless while a friend is
// connected). Design + lab: D:/SoraBotW/recon/s327/S327_HELPER_HLCOOP.md. The boss model, per Heartless (each HL slot):
//   OWNER  the copy that spawned it (Debug rows "Spawn Shadow / Soldier / Large Body", the test lines) runs its brain, chasing the
//          NEAREST player who can be hit (nb_target), and sends its STATE 20 Hz (op 7 = the boss STATE body, type 23).
//   PUPPET every other copy with the key on draws it from that STATE (nb_apply_state: motion, clock, place, HP, flags); its
//          claws / slam / shockwave hit THIS copy's Sora (LoK esync: hits on you stay local); its SE play here.
//   HITS   a friend's blade / spell on a puppet: his KH2 damage goes to the owner (op 8), who applies it = one shared HP.
//          KH2's per-hit Cap / Min read the Heartless's own KH2 HP, not a co-op HP scaling extra (sora_totk_heartless.h
//          hl_hp_max_dmg; s327 hpscale2: TOTK_SORA_HPSCALE scales its max HP once at its spawn on the owner, nb_hpscale_spawn).
//   KILL   the owner tells everyone (op 9, the killer's id). Each copy pays its OWN reward (prize orbs, EXP, Wisdom: hl_pay)
//          by LoK's shared-EXP rule (nh_kill_pay: our own kill, or a friend's kill within sharexpr m of us while we are up),
//          as a TotK enemy's kill in Tears co-op (sora_totk_netedmg.h te_died). The owner too: a friend's kill far from him pays
//          him nothing (its death effect still plays). GUESS: LoK pays shared EXP for map enemies, never for Heartless.
//   LEAVE / LOAD / GONE  the boss rules (take-over by the smallest live id, PASS on the owner's load, GONE on removal: ops 10 / 11).
//   NOT the boss rules: no "one a room", no two-spawn yield (each player's Heartless are his own), no ROOM.
// Key: TOTK_SORA_NETHL (totk.ini / env, read once; default TNH_NETHL_DEFAULT = 1 since s328 coopflip (merged-tree round h1
// PASS, user s328 "co-op lab proof is enough"); 0 = exactly as before: the common Heartless are removed while
// TOTK_SORA_NET is on, nothing sent, ops 7..11 from a friend dropped). TOTK_SORA_NETHLLOG (default 0): the per-event lines
// (puppet made / removed, each HIT / KILL / pay, the 1 s puppet lines). Both copies need TOTK_SORA_HEARTLESS=1 (+ the bake) to
// see them; a copy without it logs once and shows nothing. Independent of TOTK_SORA_NETBOSS (Dark Thorn).
#pragma once
#ifdef SORA_TOTK_NET
#include "sora_totk_nethl_core.h"

#define NH_SAID_N 8
static struct {
    bool inited, on, log;
    uint16_t said[NH_SAID_N];    // ids we could not show here (one line each)
    int said_n;
    struct { uint32_t made, noshow, paid_mine, paid_near, nopay, shock_reset, owned; } st;
} NH;

static inline bool nh_kind(int kind) { return NH.on && kind >= 0 && kind < HL_NKINDS && !hl_boss_of(kind); }
// the kinds the co-op machinery runs: Dark Thorn with TOTK_SORA_NETBOSS, the common Heartless with TOTK_SORA_NETHL
static inline bool nb_synced(int kind) { return (NB.on && kind == HL_DTHORN) || nh_kind(kind); }
// per-event lines: the boss's as before (always), a Heartless's with TOTK_SORA_NETHLLOG
static inline bool nb_ev(const NbObj *n) { return !n->hl || NH.log; }
static inline bool nb_lg(const NbObj *n) { return n->hl ? NH.log : NB.log; }
// the op of n's kind on the wire (a Heartless = its boss op + 6)
static inline int nb_op(const NbObj *n, int op) { return n->hl ? op + TNH_OP0 : op; }
static inline const char *nb_what(const NbObj *n) { return n->hl ? "heartless" : "boss"; }

// a common Heartless may spawn while co-op is on (sora_totk_heartless.h hl_spawn_live through nb_spawn_ok): key on, nothing else
// (each player spawns his own; HL_MAX places a copy, the friend's puppets count too: hl_spawn_live's free-place rule)
static bool nh_spawn_ok(int kind) { return nh_kind(kind); }

static bool nh_said(uint16_t id) {   // once per id: "not shown here"
    for (int k = 0; k < NH_SAID_N; k++) if (NH.said[k] == id) return true;
    NH.said[NH.said_n++ % NH_SAID_N] = id;
    return false;
}

// a friend's Heartless here as a puppet (nb_take on its first op 7): a free place + its draw actor, then the boss's puppet spawn
// (sora_totk_netboss.h nb_puppet_at). Not shown = one line per Heartless (each next STATE tries again quietly).
static int nb_puppet_at(int i, const TnbState *s, uint8_t owner, bool hl);
static int nh_make_puppet(const TnbState *s, uint8_t owner) {
    if (!g_tnet_drove) return -1;   // (no world this update: the next STATE tries again)
    const char *no = !nh_kind(s->kind) ? "not a common Heartless kind" : !g_heartless ? "TOTK_SORA_HEARTLESS is 0 here"
                     : !hl_on() ? "Heartless off here" : !kh2data_ensure() ? "no KH2 level table (lvpm) here" : NULL;
    int i = 0;
    while (!no && i < HL_MAX && HL.o[i].used) i++;
    if (!no && i >= HL_MAX) no = "no free place (8 Heartless here already)";
    if (!no && hl_actor(s->kind, i) <= 0) no = "no draw actor / bake here (the [heartless] line above says why)";
    if (no) {
        if (!nh_said(s->id)) NH.st.noshow++, LOG("[nethl] %s's heartless %04x (kind %u) is out: NOT shown here (%s)", nb_who(owner), s->id, s->kind, no);
        return -1;
    }
    NH.st.made++;
    return nb_puppet_at(i, s, owner, true);
}

// a Heartless died (the owner: a friend's hit applied here, or the owner's KILL on a puppet): pay it here or not (nethl_core
// tnh_pay_rule = LoK's shared EXP). No pay = the owner's KILL still goes out (hl_pay's first line) + its death effect plays.
static void nh_kill_pay(int i, uint8_t killer) {
    HlObj *o = &HL.o[i];
    TnhPayIn p;
    memset(&p, 0, sizeof p);
    p.mine = killer == NET.me, p.sharexp = g_sharexp, p.dead = NET.dead, p.have_me = NET.have_feet, p.r = (float)g_sharexp_r;
    memcpy(p.me, NET.feet, sizeof p.me);
    int k = nb_live_slot(killer);
    if (k >= 0) {
        const NetPeerSlot *sl = &NET.slot[k];
        p.have_his = sl->p.n > 0, p.hidden = sl->hidden;
        if (p.have_his) memcpy(p.his, sl->p.ring[sl->p.n - 1].feet, sizeof p.his);
    }
    float d;
    int r = tnh_pay_rule(&p, &d);
    if (r > 0) {
        if (r == TNHP_MINE) NH.st.paid_mine++;
        else NH.st.paid_near++;
        if (NH.log) LOG("[nethl] %s #%d (heartless %04x) killed by %s: paid here (%s, %.0f m from the killer)", hl_kind(o)->name, i, NB.o[i].id,
                        nb_who(killer), tnh_pay_why(r), r == TNHP_NEAR ? (double)d : 0.0);
        hl_pay(o, i, KH_SCALE);
        return;
    }
    NH.st.nopay++;
    if (g_hl_nb_killed) g_hl_nb_killed(i);   // (the owner's KILL to the friends: hl_pay's first line)
    float at[3] = {o->pos[0] * KH_SCALE, o->pos[1] * KH_SCALE + 0.3f, o->pos[2] * KH_SCALE};
    hl_death_fx(i, at, KH_SCALE);
    if (NH.log) LOG("[nethl] %s #%d (heartless %04x) killed by %s: NO reward here (%s; %.0f m from the killer, -1 = not known; sharexpr %d m), "
                    "its death effect only", hl_kind(o)->name, i, NB.o[i].id, nb_who(killer), tnh_pay_why(r), (double)d, g_sharexp_r);
}

// the puppet, on each new STATE: a new shockwave of the owner's opens its hit on our Sora again (nethl_core tnh_shock_new)
static void nh_puppet_state(int i) {
    NbObj *n = &NB.o[i];
    if (!n->hl || !n->fresh) return;
    if (tnh_shock_new(n->shock_age, n->st.shock_t)) {
        if (HL.o[i].shock_hit) NH.st.shock_reset++;
        HL.o[i].shock_hit = false;
    }
    n->shock_age = n->st.shock_t;
}

static void nh_stats(void) {
    if (!NH.log) return;
    int own = 0, pup = 0;
    for (int i = 0; i < HL_MAX; i++) own += NB.o[i].hl && NB.o[i].role == NBR_OWNER, pup += NB.o[i].hl && NB.o[i].role == NBR_PUPPET;
    LOG("[nethl] 1 s: heartless owned %d, puppets %d; puppets made %u, not shown %u; kills paid: ours %u, near a friend's %u, not paid %u; "
        "shockwave re-opened %u", own, pup, NH.st.made, NH.st.noshow, NH.st.paid_mine, NH.st.paid_near, NH.st.nopay, NH.st.shock_reset);
}

static void nh_init(void) {
    if (NH.inited) return;
    NH.inited = true;
    const char *e = sora_totk_cfg("TOTK_SORA_NETHL");
    NH.on = e && *e ? atoi(e) != 0 : TNH_NETHL_DEFAULT;   // (s328 coopflip: unset = the default; =0 still turns it off)
    e = sora_totk_cfg("TOTK_SORA_NETHLLOG");
    NH.log = e && *e && atoi(e) != 0;
    g_hl_nb_common = NH.on;
    LOG("[nethl] co-op Heartless (TOTK_SORA_NETHL) %s%s; nethllog %d", NH.on ? "ON: Shadow / Soldier / Large Body in co-op (the spawner runs them, friends see them, shared HP, kills paid by LoK's shared-EXP rule)"
        : "off: the common Heartless stay single player", NH.on && !g_heartless ? " (TOTK_SORA_HEARTLESS is 0 here: a friend's Heartless are not shown)" : "", NH.log);
}
#endif
