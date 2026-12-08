// Sora in TotK (Tears of the Keyblade), s320 orbs: KH2's prize orbs. An enemy Sora kills drops MP (blue) and Drive
// (yellow) orbs (HP green and munny only with their keys) that pop out, land and fly to Sora when he is close.
// (s321 share) The RULES are Legend of Kairi's own code: sw-a41 runtime/sora_orbs_core.h (the kinds, fx names, Orb, xorshift,
// tier + counts, pickup values, pop, slot rule, one orb's step), included from $SORA_BOTW_SRC/runtime like the KH2 menu pages
// (tools/sora/build_driver.sh refuses a tree without it). A LoK fix there reaches Tears at the next driver build. This file is
// the TotK glue: Tears' state + start keys, the floor (orbc_floor: the spawn height, Tears has no ray bridge), the enemy list,
// fx, Link's life, MP, the Drive gauge, the munny sidecar, the logs. Plan: D:/SoraBotW/recon/s321/S321_HELPER_SHARE.md.
// First ported by copy from Legend of Kairi (Sora in BotW, D:/SoraBotW/src/sw-a41 @ cc4524d8): runtime/sora_orbs.h (s131 / s132,
// report recon/S131_HELPER_ORBS.md: same names, same numbers, same GUESSes) and its two ability hooks of
// runtime/sora_abil_use2.h (s293 abil2: Draw pab_draw_m, Jackpot pab_jackpot; KH2 FM constants VERIFIED there).
// Included once by sora_totk.c after sora_totk_items.h (it uses levels' TL / g_tl_kill_hook, magic's MP / mp_change,
// abilities' ABT). Game thread only.
//
// What LoK does and Tears does the same (LoK's live keys = Tears' start keys, read once; LoK's compiled defaults kept):
//   - a kill (LoK sl_kill -> orb_kill; Tears: the levels kill credit, sora_totk_levels.h g_tl_kill_hook) drops the orbs at
//     the enemy's last listed position (else 1.5 m in front of Sora), pop + gravity + landing at the spawn height (LoK
//     with no floor ray: the floor = the spawn height; TOTK_SORA_ORB_RAY = LoK's ray, s321, ON since s323), 15 s life + 3 s blink, the magnet (4 m + Draw)
//     from 0.5 s, picked within 0.9 m from 0.35 s, gone beyond 150 m (its Drive paid then).
//   - counts: LoK's GUESS tiers by the credit row's HP % and flags. Every Tears credit row is HP % 100, flags 0
//     (sora_totk_hits.h sl_credit: no TotK enemy table), so every kill is tier 0: 2 small Drive orbs, an MP orb with 50 %
//     (small), an HP orb with 60 % (small, only with TOTK_SORA_ORB_HPDROP=1), munny only with TOTK_SORA_ORB_MUNNY. The rolls
//     use LoK's xorshift from LoK's seed (a run's drops repeat run to run).
//   - pickup: HP small 1 / big 3 quarter hearts x orbhp % (GUESS), Link's life (sora_totk_link_set_life); MP small 6 / big
//     18 x orbmp % (GUESS) through magic's mp_change (MP Charge takes them as KH2 does); Drive small 1 / big 3 points
//     (VERIFIED, status_kh2 PRIZE kinds 7 / 8) to the Drive gauge (g_orb_drive_gain below); munny to the counter.
//     Sounds: sfx.bin "cure_heal" (HP, 0.35) and "item" (the rest, 0.5): LoK's GUESS stand-ins.
//   - the look: KH2's own prize orb (fx.bin prize_hp / _mp / _drive / _munny, sorabuild fx_prize; one looping element moved
//     with the orb, size x orbrscale %, big x1.4 GUESS), at most 10 drawn (60 m), no new loop while 24 of the exe's 32 fx
//     slots are busy (spells keep room); a pack without prize_* = LoK's INVENTED colour stand-ins (cure_sparkle,
//     blizzard_hit, thunder_hit, hit) respawned as the orb moves.
//   - a load / death / no world: every orb gone, unpaid (no duplicates); its Drive is NOT paid (LoK).
//   - munny (TOTK_SORA_ORB_MUNNY, LoK orbmunny): 0 (LoK's default, s131 user: no munny, the menu's Munny row shows the
//     rupees), 1 = KH2's munny counter (cap 999999) in the Munny row, 2 = counter kept, the row shows the rupees. Saved per
//     TotK save slot in the levels sidecar (",\"munny\":N", tl_extra_add, only while the mode is not 0); the DLL hot reload
//     keeps it in the process env SORA_TOTK_ORB_STATE.
//   - the Munny row of KH2's menu (LoK camp_vals): TotK's rupees, GameData PlayerStatus.CurrentRupee (Int, murmur3
//     0xa77921d7, VERIFIED S320_HELPER_RECON2 R6) through the exe's sora_totk_gdt_u32; LoK's munny counter over it in mode 1.
//     This part follows the menu (TOTK_SORA_CAMP), not TOTK_SORA_ORB (LoK reads the rupees with orbs off too).
//   - Draw (KH2 405) + Jackpot (406) (LoK drawab / jackpot, default 1): with the ability equipped (TOTK_SORA_ABIL=1):
//     the magnet + 1.25 m (sstm 125 cm), every kind's count x1.5 rounded up.
// Not ported (no Tears twin): orbsora (Tears has no Roxas: always Sora), Mickey's rescue pause (MK.active).
// Tears-only: the per-update dt is the WORLD clock (LoK: the real clock), still capped at 0.05 s.
//
// The Drive gauge is helper drive's (sora_totk_drive.h, not merged when this was written): g_orb_drive_gain = its dg_gain
// (LoK: the orbs call dg_gain: MP Charge x2, the drive mul, nothing in a form). NULL = no gauge in this driver: the Drive
// orbs are logged only ("[orb] pick: Drive orb ... (no Drive gauge: logged)"). With both merged, LoK's sl_kill rule
// `if (!orb_kill(c)) dg_kill(...)` = drive's kill hook skips its instant points when orb_kill_took() says the orbs carry them.
//
// Settings (sora_totk_cfg: env, else totk.ini without TOTK_; read once):
//   TOTK_SORA_ORB=1               the feature (default 1 = ON; 0 = OFF: no kill hook, no enemy list read, no lines, exactly as before)
//   TOTK_SORA_ORB_FX=0            invisible orbs (pickups still work)                                     (LoK orbfx)
//   TOTK_SORA_ORB_MODEL=0         the stand-ins instead of KH2's prize orb                                (LoK orbmodel)
//   TOTK_SORA_ORB_RSCALE=<%>      the prize orb's size (100)  TOTK_SORA_ORB_SCALE=<%> the stand-ins' (35) (LoK orbrscale / orbscale)
//   TOTK_SORA_ORB_MUNNY=0|1|2     see above (0)                                                           (LoK orbmunny)
//   TOTK_SORA_ORB_MAG=<x10 cm.. > magnet radius in tenths of a metre (40 = 4 m, GUESS)                    (LoK orbmag)
//   TOTK_SORA_ORB_LIFE=<s>        seconds before an orb blinks out (15, GUESS)                            (LoK orblife)
//   TOTK_SORA_ORB_HPDROP=1        HP orbs drop (default 0, s131 user: healing = hearts, food, Cure)       (LoK orbhpdrop)
//   TOTK_SORA_ORB_HP / _MP=<%>    HP / MP orb value scale (100)                                           (LoK orbhp / orbmp)
//   TOTK_SORA_ORB_LOG=0           no per-drop / pickup lines (default 1)                                  (LoK orblog)
//   TOTK_SORA_ORB_RAY=0|1         (s321 share) LoK's floor ray for a falling orb (default ORB_RAY_DEFAULT; 0 = the spawn height)
//   TOTK_SORA_DRAWAB=0, TOTK_SORA_JACKPOT=0   Draw / Jackpot do nothing (default 1)                       (LoK drawab / jackpot)
//   Test aids (LoK's debug keys, once at the first free-play update): TOTK_SORA_ORB_PT=<n> (orbpt: n orbs of each kind at
//   Sora's feet), TOTK_SORA_ORB_MUNNYSET=<n> (orbmunnyset). Tears tests only (no LoK twin, no feature): TOTK_SORA_ORB_TEST_MP=<n>
//   (MP set to n, needs TOTK_SORA_MAGIC=1), TOTK_SORA_ORB_TEST_LIFE=<quarter hearts> (Link's life set), both at that update.
// Exe parts (GetProcAddress, an older exe still loads this): sora_fx_alive / _move / _kill (s320 magic), sora_fx_count +
// sora_fx_serial (s320 orbs, runtime/sora_fx_win.c: without them no 24-slot gate, and a handle counts as ours while its slot
// is alive), sora_totk_gdt_u32 (s320 kbmile: without it the Munny row stays "--").
// Host test: tools/sora/driver/orbs_test.c (-DSORA_ORBS_HOST: the pure part only, LoK's core through -I sw-a41/runtime); the core's
// own test (and the proof that BotW did not change) is sw-a41 runtime/test/orbs_test.c.
#pragma once
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// ---------------------------------------------------------------- the pure part (host-tested)
// (s321 share) LoK's core: enum ORB_HP.. ORB_KINDS, ORB_FX (INVENTED stand-ins) / ORB_NAME / ORB_PFX (KH2's own orb, sorabuild
// fx_prize), ORB_MAX 28, ORB_FXMAX 10, ORB_FXBUSY 24, ORB_MUNNY_CAP, Orb, orbc_* (Sora in BotW runtime/)
#include "sora_orbs_core.h"
// (s320 fixrev, review #17) Draw's reach and Jackpot's rate are KH2 sstm numbers READ AT START from the bake's
// params/sstm.json (DrawRange, 1 + PrizeUp; sora_totk_params.h pj_sstm, as the Drive's numbers); LoK's compiled values
// below are only the fallback when that file / key is missing (one log line each)
#define PAB_DRAW_CM 125.0f      // (LoK sora_abil_use2.h) sstm+0x12c, VERIFIED there: the FALLBACK
#define PAB_JACKPOT_RATE 1.5f   // (LoK) 1.0 + sstm+0x15c 0.5, VERIFIED there, Sora alone: the FALLBACK
static float g_orb_draw_cm = PAB_DRAW_CM, g_orb_jackpot = PAB_JACKPOT_RATE;   // (orbs_init: sstm DrawRange, 1 + PrizeUp)
enum { PAB_DRAW = 405, PAB_JACKPOT = 406 };   // KH2 ability ids (LoK sora_abil_use2.h)


static struct {
    int on, fx, munny_mode, mag, life, scale, hpv, mpv, log, model, rscale, hp_drop, drawab, jackpot;
    Orb o[ORB_MAX];
    struct { uint64_t a; float p[3]; } ec[64];  // the last position of every enemy listed (a kill's drop point)
    int nec;
    int munny;
    bool init, was_block, took;   // took: the last orb_kill carried that kill's Drive points (orb_kill_took)
    uint32_t rng;
    int picked[ORB_KINDS];
    unsigned drops, picks, gone_far, expired;   // (summary)
} ORB = {.on = 1, .fx = 1, .munny_mode = 0, .mag = 40, .life = 15, .scale = 35, .hpv = 100, .mpv = 100, .log = 1, .model = 1, .rscale = 100,
         .drawab = 1, .jackpot = 1, .rng = 0x9E3779B1u};

static int orb_tier(int pct, int flags) { return orbc_tier(pct, flags); }  // (LoK: boss or HP % > 150 = 2, > 100 = 1, else 0)
// Jackpot (LoK pab_jackpot_n, KH2 FUN_1403ecef0): ceilf(count x rate) when equipped (rate = 1 + sstm PrizeUp: 1.5)
static int orb_jackpot_n(bool eq, int n) { return eq && n > 0 ? (int)ceilf((float)n * g_orb_jackpot) : n; }
// the kill's orb counts (LoK's core: GUESS tiers, the rolls in LoK's order) + Jackpot (Tears: the bake's rate)
static void orb_counts(int tier, bool jackpot, int n[ORB_KINDS]) {
    orbc_counts(&ORB.rng, tier, ORB.hp_drop, ORB.munny_mode, n);
    for (int k = 0; k < ORB_KINDS; k++) n[k] = orb_jackpot_n(jackpot, n[k]);
}
static int orb_big(int kind, int tier) { return orbc_big(kind, tier); }
static int orb_munny_amt(int tier) { return orbc_munny_amt(&ORB.rng, tier); }
// pickup values (LoK's core): HP quarter hearts (small 1, big 3, GUESS), MP (small 6, big 18 of KH2's 100, GUESS), Drive
// points (small 1, big 3, VERIFIED)
static int orb_hp_q(int big, int pct) { return orbc_hp_q(big, pct); }
static int orb_mp_v(int big, int pct) { return orbc_mp_v(big, pct); }
static float orb_drive_pts(int big) { return orbc_drive_pts(big); }

static void orb_spawn_at(Orb *o, int kind, int big, int amt, const float at[3]) { orbc_spawn_at(&ORB.rng, o, kind, big, amt, at); }
// the slot for a new orb (LoK's core): a free one, else the oldest non-Drive orb, else the oldest (the caller pays its Drive
// and ends its fx)
static Orb *orb_slot_pick(void) { return orbc_slot_pick(ORB.o); }
// the core's floor (sora_orbs_core.h orbc_floor; LoK: linkpos_raycast 0.6 m above to 0.6 m below the orb).
// TOTK_SORA_ORB_RAY (default ORB_RAY_DEFAULT = 1 since s323 env; s321 share): LoK's exact rule through the exe's world ray (sora_totk_raycast, s321 rollfix,
// LoK's linkpos_raycast signature; g_orb_ray below, set by orbs_init). Off, or an exe without the ray: the floor = the spawn
// height (the enemy's feet), i.e. LoK's ray answer on flat ground (GUESS: on a slope / a ledge the orb floats or sinks a
// little; LoK's 2 s fallback alone would let every orb fall through the ground for 2 s and come back metres away), so a
// falling orb lands at y0 + 0.3 m once it is within 0.35 m of y0, exactly as before s321.
#ifndef ORB_RAY_DEFAULT
#define ORB_RAY_DEFAULT 1   // (s323 env, gap audit K3: LoK's ray; ON after its live PASS)
#endif
static int (*g_orb_ray)(const float from[3], const float to[3], float hit[3], float normal[3]);
static unsigned g_orb_rays, g_orb_ray_hits;   // (s323 env) the floor rays cast / hit (the unload line)
static bool orbc_floor(const Orb *o, float h[3], float n[3]) {
    if (g_orb_ray) {   // LoK: a = 0.6 m above, b = 0.6 m below; 1 = hit (0 no hit, -1 no ray now: LoK's 2 s fallback)
        float a[3] = {o->pos[0], o->pos[1] + 0.6f, o->pos[2]}, b[3] = {o->pos[0], o->pos[1] - 0.6f, o->pos[2]};
        int got = g_orb_ray(a, b, h, n);
        g_orb_rays++, g_orb_ray_hits += got == 1;
        return got == 1;
    }
    h[0] = o->pos[0], h[1] = o->y0, h[2] = o->pos[2];
    n[0] = 0, n[1] = 1, n[2] = 0;
    return true;
}
// one orb's movement this step (LoK's core orbc_step): tgt = Sora's chest (feet + 0.8 m), mag = magnet radius m.
// Returns ORB_MV_KEEP, _PICK (within 0.9 m from 0.35 s), _FAR (> 150 m: GUESS), _EXPIRED (life + 3 s); *dist = to tgt
enum { ORB_MV_KEEP, ORB_MV_PICK, ORB_MV_FAR, ORB_MV_EXPIRED };
static int orb_move(Orb *o, const float tgt[3], float mag, float dt, int life_s, float *dist) {
    bool toofar = false;
    int r = orbc_step(o, tgt, mag, dt, life_s, dist, &toofar);
    return r == ORBC_PICK ? ORB_MV_PICK : r == ORBC_GONE ? (toofar ? ORB_MV_FAR : ORB_MV_EXPIRED) : ORB_MV_KEEP;
}

// the munny's sidecar text (levels' tl_extra_add) and the hot-reload env string
static void orb_munny_set(int m) { ORB.munny = orbc_munny_clamp(m); }
static int orb_munny_parse(const char *json) {   // ,"munny":N -> N; -1 = none
    const char *p = json ? strstr(json, "\"munny\":") : NULL;
    if (!p) return -1;
    long v = strtol(p + 8, NULL, 10);
    return v < 0 ? 0 : v > ORB_MUNNY_CAP ? ORB_MUNNY_CAP : (int)v;
}
// the menu's Munny row (LoK camp_vals + orb_munny): the KH2 counter in mode 1 (with orbs on), else the rupees; -1 = "--"
static int orb_menu_munny(int rupees_ok, uint32_t rupees) {
    if (ORB.on && ORB.munny_mode == 1) return ORB.munny;
    if (!rupees_ok) return -1;
    return (int32_t)rupees < 0 ? 0 : (int)(int32_t)rupees;
}

#ifndef SORA_ORBS_HOST
// ---------------------------------------------------------------- the game side
#define ORB_ENV "SORA_TOTK_ORB_STATE"
#define ORB_RUPEE_HASH 0xa77921d7u   // murmur3("PlayerStatus.CurrentRupee"), GameDataList Int (recon s320 R6, VERIFIED)
__declspec(dllimport) int sora_totk_link_set_life(int32_t life);
// (s320 drive) the Drive gauge's gain (sora_totk_drive.h dg_gain); NULL = no gauge in this driver: Drive orbs logged only
static void (*g_orb_drive_gain)(float pts, const char *why);
static struct {
    int (*alive)(int);
    void (*move)(int, const float *, float);
    void (*kill)(int);
    int (*count)(void);
    uint32_t (*serial)(int);
    int (*u32)(int, uint32_t, uint32_t *);
    int pfx_ok[ORB_KINDS];   // 0 not tried, 1 the pack has prize_<kind>, -1 not (stand-ins)
    bool started, first_done;
    long pt, munnyset, test_mp, test_life;
    unsigned updates;
} ORBX = {.pt = -1, .munnyset = -1, .test_mp = -1, .test_life = -1};

static bool orb_fx_mine(const Orb *o) {   // (LoK fx_mine: the slot still holds the element this orb spawned)
    if (o->fx < 0 || !ORBX.alive || !ORBX.alive(o->fx)) return false;
    return !ORBX.serial || ORBX.serial(o->fx) == o->fxg;
}
static void orb_fx_off(Orb *o) {
    if (orb_fx_mine(o) && ORBX.kill) ORBX.kill(o->fx);  // never a slot a spell has taken since
    o->fx = -1;
}
static void orb_clear(void) {
    for (int i = 0; i < ORB_MAX; i++) if (ORB.o[i].used) orb_fx_off(&ORB.o[i]), ORB.o[i].used = false;
}
static void orb_drive(float pts, const char *why) {
    if (g_orb_drive_gain) g_orb_drive_gain(pts, why);
    else if (ORB.log) LOG("[orb] %s: +%.0f Drive (no Drive gauge in this driver: logged only)", why, pts);
}
static void orb_pay_drive(const Orb *o) {  // an orb dropped before pickup (evicted / out of reach) still pays its Drive
    if (o->used && o->kind == ORB_DRIVE) orb_drive(orb_drive_pts(o->big), "Drive orb paid (dropped)");
}
static void orb_spawn(int kind, int big, int amt, const float at[3]) {
    Orb *o = orb_slot_pick();
    if (o->used) orb_pay_drive(o), orb_fx_off(o);
    orb_spawn_at(o, kind, big, amt, at);
}
static void orb_persist(void) {
    char b[48];
    snprintf(b, sizeof b, "v1 munny=%d", ORB.munny);
    SetEnvironmentVariableA(ORB_ENV, b);
}

// Draw / Jackpot equipped (LoK pab2_has: All Abilities or the ability on)
static bool orb_pab_has(int id) {
#ifndef SORA_TOTK_NO_ABIL
    return abt_on() && (abt_all() || ab_on(ABT.m_on, id));
#else
    (void)id;
    return false;
#endif
}
static float orb_draw_m(void) {   // (LoK pab_draw_m) metres added to the magnet: KH2's sstm DrawRange (125 cm) with Draw equipped
    if (!ORB.drawab) return 0;
    static int said = -1;
    float m = orb_pab_has(PAB_DRAW) ? g_orb_draw_cm * 0.01f : 0.0f;
    if (ORB.log && (m > 0) != said) said = m > 0, LOG("[orb] draw: orb magnet +%.2f m", m);
    return m;
}

// the kill (levels' credit: LoK sl_kill -> orb_kill). Tears' credit rows: HP % 100, flags 0 (sl_credit) -> tier 0
static bool orb_kill(uint64_t actor, const char *name, int pct, int flags) {
    ORB.took = false;
    if (!ORB.on) return false;
    if (flags & 2) return ORB.took = true;  // an animal that does not fight: no prize (dg_kill gave none either)
    float at[3];
    bool have = false;
    for (int i = 0; i < ORB.nec; i++) if (ORB.ec[i].a == actor) memcpy(at, ORB.ec[i].p, sizeof at), have = true;
    if (!have) {
        float p[3];
        if (!sora_totk_link_pos(p)) return false;
        at[0] = p[0] + sinf(S.face) * 1.5f, at[1] = p[1], at[2] = p[2] + cosf(S.face) * 1.5f;  // GUESS: in front of him
    }
    int tier = orb_tier(pct, flags), n[ORB_KINDS];
    bool jp = ORB.jackpot && orb_pab_has(PAB_JACKPOT);
    orb_counts(tier, jp, n);
    for (int k = 0; k < ORB_KINDS; k++)
        for (int i = 0; i < n[k]; i++) orb_spawn(k, orb_big(k, tier), k == ORB_MUNNY ? orb_munny_amt(tier) : 0, at);
    ORB.drops++;
    if (ORB.log) LOG("[orb] drop: %s (tier %d): %d HP %d MP %d Drive %d munny orbs at %.1f %.1f %.1f%s%s", name, tier, n[ORB_HP],
                     n[ORB_MP], n[ORB_DRIVE], n[ORB_MUNNY], at[0], at[1], at[2], have ? "" : " (no enemy position: in front of Sora)",
                     jp ? " (Jackpot)" : "");
    return ORB.took = true;
}
// levels' hook (sora_totk_levels.h g_tl_kill_hook), right before the kill's EXP
static void orb_on_kill(uint64_t actor, uint32_t id, const char *name) { (void)id, orb_kill(actor, name, 100, 0); }
// (for drive's kill hook, LoK `if (!orb_kill(c)) dg_kill(...)`): 1 = the orbs carry the kill just credited; read once
static __attribute__((unused)) bool orb_kill_took(void) {
    bool t = ORB.took;
    ORB.took = false;
    return t;
}

static void orb_pick(Orb *o) {
    ORB.picked[o->kind]++, ORB.picks++;
    switch (o->kind) {
    case ORB_HP: {  // GUESS amounts; the hearts are TotK's
        int q = orb_hp_q(o->big, ORB.hpv);
        int32_t life = -1, mx = -1, now = -1;
        if (sora_totk_link_life(&life, &mx) == 1 && life > 0 && q > 0) now = sora_totk_link_set_life(life + q > mx ? mx : life + q);
        sora_sfx_event("cure_heal", 0.35f);  // GUESS (LoK): KH2's prize SEs are not in sfx.bin; the Cure heal chime stands in
        if (ORB.log) LOG("[orb] pick: HP orb %s +%d quarter hearts (life %d -> %d, max %d)", o->big ? "big" : "small", q, life,
                         now >= 0 ? now : life, mx);
        break;
    }
    case ORB_MP: {  // GUESS amounts; MP Charge takes them as the real mp_change does (x12 faster charge)
        int m = orb_mp_v(o->big, ORB.mpv);
        float was = MP.mp;
        if (!g_mg_on) {   // (Tears: magic off = no MP: logged)
            if (ORB.log) LOG("[orb] pick: MP orb %s +%d (magic off: no MP, TOTK_SORA_MAGIC=1)", o->big ? "big" : "small", m);
            break;
        }
        if (m > 0) mp_change(m);
        sora_sfx_event("item", 0.5f);  // GUESS / INVENTED SE (LoK)
        if (ORB.log) LOG("[orb] pick: MP orb %s +%d (MP %.0f -> %.0f%s)", o->big ? "big" : "small", m, was, MP.mp, mp_charging() ? ", charging" : "");
        break;
    }
    case ORB_DRIVE:  // VERIFIED values (small 1, big 3 points)
        if (ORB.log) LOG("[orb] pick: Drive orb %s +%.0f", o->big ? "big" : "small", orb_drive_pts(o->big));
        orb_drive(orb_drive_pts(o->big), o->big ? "Drive orb big" : "Drive orb small");
        sora_sfx_event("item", 0.5f);
        break;
    default:
        if (ORB.munny_mode) {
            orb_munny_set(ORB.munny + o->amt);
            orb_persist();
            sora_sfx_event("item", 0.5f);
            if (ORB.log) LOG("[orb] pick: munny +%d = %d", o->amt, ORB.munny);
        }
    }
}

// the levels sidecar (munny modes 1 / 2 only: mode 0 writes nothing, LoK has no munny file then either)
static void orb_sc_out(FILE *f) { fprintf(f, ",\"munny\":%d", ORB.munny); }
static void orb_sc_in(const char *json, int found, const char *why) {
    orb_clear();  // a load: no orb of the old world is collectable (their Drive is not paid, no duplicates)
    int m = found ? orb_munny_parse(json) : -1;
    orb_munny_set(m < 0 ? 0 : m);
    orb_persist();
    LOG("[orb] %s: munny %d (%s)", why, ORB.munny, m >= 0 ? "sidecar" : "none in the sidecar: 0");
}

static void orbs_init(void) {
    ORBX.started = true;
    const char *e;
    if ((e = sora_totk_cfg("TOTK_SORA_ORB")) && *e) ORB.on = *e != '0';
    if (!ORB.on) { LOG("orbs off (TOTK_SORA_ORB=1 = KH2's prize orbs on Sora's kills)"); return; }
#define ORB_KEY(name, field, lo, hi) if ((e = sora_totk_cfg(name)) && *e) { long v_ = atol(e); ORB.field = v_ < (lo) ? (lo) : v_ > (hi) ? (hi) : (int)v_; }
    ORB_KEY("TOTK_SORA_ORB_FX", fx, 0, 1)
    ORB_KEY("TOTK_SORA_ORB_MODEL", model, 0, 1)
    ORB_KEY("TOTK_SORA_ORB_RSCALE", rscale, 1, 1000)
    ORB_KEY("TOTK_SORA_ORB_SCALE", scale, 1, 1000)
    ORB_KEY("TOTK_SORA_ORB_MUNNY", munny_mode, 0, 2)
    ORB_KEY("TOTK_SORA_ORB_MAG", mag, 0, 200)
    ORB_KEY("TOTK_SORA_ORB_LIFE", life, 1, 120)
    ORB_KEY("TOTK_SORA_ORB_HPDROP", hp_drop, 0, 1)
    ORB_KEY("TOTK_SORA_ORB_HP", hpv, 0, 10000)
    ORB_KEY("TOTK_SORA_ORB_MP", mpv, 0, 10000)
    ORB_KEY("TOTK_SORA_ORB_LOG", log, 0, 1)
    ORB_KEY("TOTK_SORA_DRAWAB", drawab, 0, 1)
    ORB_KEY("TOTK_SORA_JACKPOT", jackpot, 0, 1)
#undef ORB_KEY
    if ((e = sora_totk_cfg("TOTK_SORA_ORB_PT")) && *e) ORBX.pt = atol(e);
    if ((e = sora_totk_cfg("TOTK_SORA_ORB_MUNNYSET")) && *e) ORBX.munnyset = atol(e);
    if ((e = sora_totk_cfg("TOTK_SORA_ORB_TEST_MP")) && *e) ORBX.test_mp = atol(e);
    if ((e = sora_totk_cfg("TOTK_SORA_ORB_TEST_LIFE")) && *e) ORBX.test_life = atol(e);
    HMODULE exe = GetModuleHandleA(NULL);
    ORBX.alive = (int (*)(int))(void *)GetProcAddress(exe, "sora_fx_alive");
    ORBX.move = (void (*)(int, const float *, float))(void *)GetProcAddress(exe, "sora_fx_move");
    ORBX.kill = (void (*)(int))(void *)GetProcAddress(exe, "sora_fx_kill");
    ORBX.count = (int (*)(void))(void *)GetProcAddress(exe, "sora_fx_count");
    ORBX.serial = (uint32_t (*)(int))(void *)GetProcAddress(exe, "sora_fx_serial");
    if (!ORBX.alive || !ORBX.move || !ORBX.kill) ORB.fx = 0;   // (an exe without the s320 magic fx calls: invisible orbs)
    e = sora_totk_cfg("TOTK_SORA_ORB_RAY");
    if (e && *e ? *e != '0' : ORB_RAY_DEFAULT) {   // (s321 share) LoK's floor ray; off = no line, as before
        g_orb_ray = (int (*)(const float *, const float *, float *, float *))(void *)GetProcAddress(exe, "sora_totk_raycast");
        LOG("[orb] floor: %s", g_orb_ray ? "LoK's ray, 0.6 m above to 0.6 m below a falling orb (sora_totk_raycast, TOTK_SORA_ORB_RAY=1)"
                                         : "the spawn height (TOTK_SORA_ORB_RAY=1, but this exe has no sora_totk_raycast)");
    }
    // (s320 fixrev #17) KH2's sstm numbers from the bake (LoK's compiled ones only when missing, logged)
    g_orb_draw_cm = (float)pj_sstm("DrawRange", PAB_DRAW_CM, "Draw (orb magnet reach, cm)");
    g_orb_jackpot = 1.0f + (float)pj_sstm("PrizeUp", PAB_JACKPOT_RATE - 1.0f, "Jackpot (orb count rate - 1)");
    if (!TL.on) LOG("[orb] note: levels are off (TOTK_SORA_LEVELS=0): no kill credit, so no kill drops orbs");
    else g_tl_kill_hook = orb_on_kill;
    if (ORB.munny_mode) tl_extra_add("munny", orb_sc_out, orb_sc_in);
    char b[48];
    int m;
    if (GetEnvironmentVariableA(ORB_ENV, b, sizeof b) && sscanf(b, "v1 munny=%d", &m) == 1) orb_munny_set(m), LOG("[orb] hot reload: munny %d", ORB.munny);
    LOG("[orb] on: kills drop KH2 prize orbs (HP %s, munny mode %d, magnet %.1f m, life %d s, look %s, fx %s%s%s); Drive orbs -> %s; "
        "Draw %d (+%.0f cm) Jackpot %d (x%.2f) (with the ability equipped)", ORB.hp_drop ? "on" : "off (LoK default)", ORB.munny_mode, ORB.mag / 10.0f,
        ORB.life, ORB.model ? "KH2 prize orb (fx.bin prize_*; stand-ins if missing)" : "stand-ins", ORB.fx ? "on" : "OFF",
        ORBX.count && ORBX.serial ? "" : " (older exe: no sora_fx_count / _serial: no busy gate, alive = ours)",
        ORB.fx && !ORBX.alive ? " (no sora_fx_alive: invisible)" : "", g_orb_drive_gain ? "the Drive gauge" : "logged only (no Drive gauge yet)",
        ORB.drawab, g_orb_draw_cm, ORB.jackpot, g_orb_jackpot);
}

// a looping prize orb (or a stand-in) for orb o this update (LoK orb_tick's visual part)
static int orb_fx_spawn(Orb *o, const char *nm, float sc) {
    int h = sora_fx_event(nm, o->pos, 0, sc);
    o->fxg = h >= 0 && ORBX.serial ? ORBX.serial(h) : 0;
    return h;
}
static void orb_visual(Orb *o, float d, int *fxn) {
    bool blink = o->t > (float)ORB.life && ((int)(o->t * 6.0f) & 1);   // the last 3 s blink
    if (!(ORB.fx && !blink && *fxn < ORB_FXMAX && d < 60.0f)) {   // (fxn cap ORB_FXMAX and 60 m draw range: GUESS)
        if (o->fx >= 0) orb_fx_off(o);
        return;
    }
    (*fxn)++;
    bool alive = orb_fx_mine(o);
    int k = o->kind, want = ORB.model && ORBX.pfx_ok[k] >= 0;   // the real orb unless the pack has no prize_<kind>
    if (alive && o->fxm != want) orb_fx_off(o), alive = false;  // (the look changed: drop the other one)
    if (want) {
        if (!alive && ORBX.count && ORBX.count() >= ORB_FXBUSY) { o->fx = -1; return; }  // slots busy: no new loop (retries)
        if (!alive) {
            o->fxm = 1;
            o->fx = orb_fx_spawn(o, ORB_PFX[k], KH_SCALE * (float)ORB.rscale / 100.0f * (o->big ? 1.4f : 1.0f));  // (big 1.4x: GUESS)
            if (o->fx < 0 && !ORBX.pfx_ok[k]) {
                ORBX.pfx_ok[k] = -1, o->fxm = 0;
                LOG("[orb] fx.bin has no %s: the %s orbs use the stand-in %s (LoK's fallback)", ORB_PFX[k], ORB_NAME[k], ORB_FX[k]);
            } else if (o->fx >= 0) ORBX.pfx_ok[k] = 1;
        } else ORBX.move(o->fx, o->pos, 0);
        memcpy(o->fxp, o->pos, sizeof o->fxp), o->fxk = 0;
        if (o->fxm) return;
    }
    // the stand-in: respawned when it ends or when the orb moved away from where it was spawned
    float mv = hypotf(o->pos[0] - o->fxp[0], o->pos[2] - o->fxp[2]) + fabsf(o->pos[1] - o->fxp[1]);
    if (alive && mv > 0.4f && ++o->fxk >= 3) orb_fx_off(o), alive = false;
    if (!alive) {
        o->fxm = 0;
        o->fx = orb_fx_spawn(o, ORB_FX[k], KH_SCALE * (float)ORB.scale / 100.0f * (o->big ? 1.4f : 1.0f));
        memcpy(o->fxp, o->pos, sizeof o->fxp), o->fxk = 0;
    } else ORBX.move(o->fx, o->pos, 0);  // bound elements follow; the others stay (then the respawn above catches up)
}

// the test aids, once at the first free-play update
static void orb_first(const float p[3]) {
    ORBX.first_done = true;
    if (ORBX.munnyset >= 0) orb_munny_set((int)ORBX.munnyset), orb_persist(), LOG("[orb] munny set to %d (TOTK_SORA_ORB_MUNNYSET)", ORB.munny);
    if (ORBX.test_mp >= 0 && g_mg_on) {
        float was = MP.mp;
        MP.mp = ORBX.test_mp > MP.mp_max ? MP.mp_max : (float)ORBX.test_mp;
        LOG("[orb] TEST AID: MP %.0f -> %.0f (TOTK_SORA_ORB_TEST_MP)", was, MP.mp);
    }
    if (ORBX.test_life > 0) {
        int32_t life = -1, mx = -1;
        if (sora_totk_link_life(&life, &mx) == 1 && life > 0)
            LOG("[orb] TEST AID: Link's life %d -> %d (TOTK_SORA_ORB_TEST_LIFE)", life,
                sora_totk_link_set_life((int32_t)(ORBX.test_life > mx ? mx : ORBX.test_life)));
    }
    if (ORBX.pt > 0) {   // (LoK orbpt: v of each kind at Sora's feet)
        for (int i = 0; i < ORBX.pt && i < 6; i++) {
            if (ORB.hp_drop) orb_spawn(ORB_HP, i & 1, 0, p);
            orb_spawn(ORB_MP, i & 1, 0, p), orb_spawn(ORB_DRIVE, i & 1, 0, p), orb_spawn(ORB_MUNNY, 0, 10, p);
        }
        LOG("[orb] debug drop: %ld of each kind at %.1f %.1f %.1f (TOTK_SORA_ORB_PT)", ORBX.pt, p[0], p[1], p[2]);
    }
}

// every update in the world (sora_totk.c, before the fx tick); p = Link's feet, wf = sora_totk_world_flags, t = world s
static void orbs_tick(const float p[3], unsigned wf, double t) {
    if (!ORBX.started) orbs_init();
    if (!ORB.on) return;
    static double last_t = -1;
    float dt = last_t >= 0 && t >= last_t ? (float)(t - last_t) : 0.016f;
    last_t = t;
    if (dt > 0.05f) dt = 0.05f;  // a pause / load gap: no teleporting
    ORBX.updates++;
    {   // (s323 env) the floor ray's count on a change, at most every 2 s (the live proof of LoK's ray)
        static unsigned said_rays;
        static double said_t = -10;
        if (ORB.log && g_orb_rays != said_rays && t - said_t >= 2.0)
            said_rays = g_orb_rays, said_t = t, LOG("[orb] floor rays %u (hit %u: the orbs landed on TotK's ground)", g_orb_rays, g_orb_ray_hits);
    }
    {  // the enemies' last positions (a kill comes after the actor left the list)
        SoraTotkEnemy es[64];
        int n = sora_totk_enemies(es, 64, 0);
        for (int i = 0; i < n && i < 64; i++) ORB.ec[i].a = es[i].actor, memcpy(ORB.ec[i].p, es[i].pos, sizeof ORB.ec[i].p);
        if (n > 0) ORB.nec = n > 64 ? 64 : n;
        else if (ORB.nec && ((ORBX.updates & 63) == 0)) ORB.nec = 0;
    }
    int32_t life = -1, mx = -1;
    bool block = (wf & 2) || (sora_totk_link_life(&life, &mx) == 1 && life <= 0);   // dead / loading
    if (block && !ORB.was_block) orb_clear();  // the old world's orbs are gone (a load must not leave pickable orbs; no pay)
    ORB.was_block = block;
    if (block) return;
    if (!ORBX.first_done && !(wf & 1)) orb_first(p);
    float mag = (float)ORB.mag / 10.0f + orb_draw_m();
    float tgt[3] = {p[0], p[1] + 0.8f, p[2]};
    int fxn = 0;
    for (int i = 0; i < ORB_MAX; i++) {
        Orb *o = &ORB.o[i];
        if (!o->used) continue;
        float d;
        int r = orb_move(o, tgt, mag, dt, ORB.life, &d);
        if (r == ORB_MV_FAR || r == ORB_MV_EXPIRED) {
            if (r == ORB_MV_FAR) orb_pay_drive(o), ORB.gone_far++;  // out of reach: the Drive is paid, as the old instant gain was
            else ORB.expired++;
            if (ORB.log) LOG("[orb] %s orb %s (%.1f s, %.1f m)", ORB_NAME[o->kind], r == ORB_MV_FAR ? "out of reach" : "faded out", o->t, d);
            orb_fx_off(o), o->used = false;
            continue;
        }
        if (r == ORB_MV_PICK) {
            orb_pick(o), orb_fx_off(o), o->used = false;
            continue;
        }
        orb_visual(o, d, &fxn);
    }
}
// no world (the title, a load): every orb gone
static void orbs_rest(void) {
    if (!ORB.on) return;
    if (!ORB.was_block) orb_clear();
    ORB.was_block = true;
}
static void orbs_unload(void) {
    if (!ORB.on) return;
    orb_clear();   // (the looping prize orbs would outlive this DLL in the exe's fx slots)
    LOG("[orb] drops %u, picked HP %d MP %d Drive %d munny %d, out of reach %u, faded %u; munny %d; floor rays %u (hit %u)", ORB.drops,
        ORB.picked[ORB_HP], ORB.picked[ORB_MP], ORB.picked[ORB_DRIVE], ORB.picked[ORB_MUNNY], ORB.gone_far, ORB.expired, ORB.munny,
        g_orb_rays, g_orb_ray_hits);
}
// the KH2 menu's Munny row (sora_totk.c fills TcIn from the update, LoK camp_vals): the rupees, or the munny counter
static void orb_camp_munny(int32_t *munny, bool *ok) {
    if (!ORBX.u32) {
        static bool tried;
        if (!tried) tried = true, ORBX.u32 = (int (*)(int, uint32_t, uint32_t *))(void *)GetProcAddress(GetModuleHandleA(NULL), "sora_totk_gdt_u32");
    }
    uint32_t r = 0;
    int got = ORBX.u32 && ORBX.u32(SORA_GDT_INT, ORB_RUPEE_HASH, &r) == 1;
    int m = orb_menu_munny(got, r);
    *ok = m >= 0, *munny = m;
    static int said = -2;
    if (m != said)
        said = m, LOG("camp: Munny row %d (%s)", m, ORB.on && ORB.munny_mode == 1 ? "KH2 munny counter, TOTK_SORA_ORB_MUNNY=1"
                                                    : got ? "TotK's rupees, GameData PlayerStatus.CurrentRupee"
                                                    : ORBX.u32 ? "--: the rupees not read" : "--: no sora_totk_gdt_u32 in this exe");
}
#endif  // SORA_ORBS_HOST
