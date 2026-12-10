// Sora in TotK (Tears of the Keyblade), s322 helper `magic2` (gap audit rows C1 + C3): KH2's Magnet and Reflect (three
// tiers each: Magnet / Magnera / Magnega, Reflect / Reflera / Reflega) and the three magic abilities Scan, Leaf Bracer and
// Magic Lock-On, ported from Legend of Kairi (D:/SoraBotW/src/sw-a41) runtime/sora_magic2.h (s133, same names and
// numbers: every KH2 number below is LoK's, with LoK's source; GUESS = LoK's own GUESS, kept) and runtime/sora_abil_use.h
// (s293 polish1: scangate / leafbracer / maglockon). Included once by sora_totk.c after every header it uses (magic.h,
// hits.h, flinch.h, guard.h, hurt.h, target.h, abil.h, airhold.h, form.h, mickey.h). Game thread only.
//
// KH2 DATA (LoK sora_magic2.h header, VERIFIED there):
//  - cmds: Magnet cmd 174 Cost 30, Reflect cmd 177 Cost 10 (03system.bin@0x1F24 / 0x1FB4); cast motions (P_EX100.mset):
//    Magnet ground 68 / air 70 (no finisher), Reflect ground 71 / finisher 72 / air 73 (sora_totk_magic.h KH_SPELLS).
//  - Magnet (magic_MAGNET_<n>_mag.bdx MAGIC_SHOT): the sphere's centre = the lock target's position, else the Keyblade
//    tip; a ground ray from (point + height) down 2 x height, centre = ground + height (no ground: the point itself).
//    Pull attack atkp 658 (each enemy hit ONCE per cast), radius magi+76; element 2 (start) at the shot, after 16 frames
//    element 3 (the sphere) grows over magi+64 frames, holds magi+68 frames (the pull lives to here), then element 4 and
//    the sphere shrinks over 16 frames. magi tiers: height 180 / 270 / 360, grow 16 / 24 / 32, hold 135 / 150 / 165,
//    radius 250 / 500 / 800. Pull (atkp EnemyReaction 5): hold radius rolled once between KnockbackStrength1 / 2 =
//    40..120 / 70..170 / 100..220 cm, swirl -3 / -6 / -12 cm a frame; per KH frame the enemy moves clamp((dist - hold) x
//    0.1, -20, 20) cm toward the centre + the swirl along the flat tangent. Power 100.
//  - Reflect: the barrier (element 0, 55 frames) + guard atkp 573 radius 110 / 160 / 210; every hit it takes: element 1
//    (the flash) when the last one is gone. At its end the blocked count c picks the burst: c >= 10 tier 3, >= 5 tier 2,
//    else tier 1; c = 0 = none. Burst element 4 / 5 / 6 on Sora, attack A (574 / 576 / 578, Power 50, Interval 10 / 8 / 6
//    by spell tier) radius / height by tier for 28 frames, then attack B (667 / 668 / 669, Power 550) radius + 20, height +
//    20, 6 frames.
//  - sounds = sfx.bin "magnet_cast" / "reflect_cast" + "magnet_<n>.<e>" / "reflect_<n>.<e>"; effects = fx.bin
//    "magnet_start" / "magnet_sphere" / "magnet_end" / "reflect_barrier" / "reflect_flash" / "reflect_burst<1..3>" with
//    "_2" / "_3" for the tiers (all present in D:/SoraBotW/data/fx/fx.bin + sfx/sfx.bin, checked s322).
//  - abilities (03system.bin item record -> sys.bar, LoK s293 VERIFIED): Scan 138 "Inspects the target's current HP.",
//    Leaf Bracer 402 "Casting Cure on yourself will continue even when attacked.", Magic Lock-On 403 "Automatically locks
//    on to a target when casting Fire, Blizzard, Thunder, or Magnet."
//
// TotK side (what replaces LoK's BotW calls; GUESS where marked):
//  - learned (LoK sora_unlock.h UL_SPELL_RULES: Magnet after the 2nd Divine Beast, Reflect after the 3rd) = the gap
//    audit's map: Magnet after 2 Regional Phenomena temples, Reflect after 3 (the sage-soul flags of sora_totk_form.h
//    FM_TEMPLES; with the Drive on = fm_temples(), which follows the Debug Menu's Drive Forms row as LoK's debugall fake
//    beasts 4; with it off this file reads the same four flags every 2 s). Derived each time: nothing saved (LoK).
//  - the pull = the enemy Cct lift (sora_totk_enemy_vel, airhold.h AHX.vel: LoK linkpos_enemy_vel), at most MG_PULL_N
//    enemies; needs the air hold (TOTK_SORA_AIRHOLD, default 1); a pulled enemy the air hold takes over is let go (LoK).
//    Movable = LoK mg_movable on Tears' size table (airhold.h AH_SIZE = LoK's levels sizes by name; bosses never; HP% <=
//    mgsize 150; an unknown name = movable, LoK's rule).
//  - hits = the spells' route (sora_totk_magic.h spell_hit): KH2's formula with Sora's Magic (sl_kh_apply), the game's
//    damage path (totk_flinch_damage with LoK's own f54 per hit while TOTK_SORA_HITREACT is on, HR_TAG | f54 through
//    airhold.h ah_f54_rule; off: kind 0 = 0x0f, kind 1 = 0x11 / 0x14, hitreact.h hr_base_f54's map), airhold's KH2 reaction (g_ah_pre / g_ah_post with the row's react / kb), the Drive gauge by atkp
//    (g_mg_on_dg), EXP (g_mg_on_hit), the Keyblade's hit spark + the atkp's hit sound (LoK mg_hit).
//  - Reflect's block = the guard's drop / refund (sora_totk_guard.h g_guard_reflect_up / _block: LoK guard_frame's rf and
//    guard_block's mg_block). Needs the guard code on (TOTK_SORA_GUARD, default 1).
//  - Scan's gauge = target.h's KH2 enemy gauge (g_tgt_gauge_hook); bosses = mickey.h mk_boss_name (LoK PAB_BOSSES =
//    MK_BOSSES); Mickey = always shown. Leaf Bracer = hurt.h's reaction skipped while Cure plays (g_hurt_keep_cast; LoK's
//    ragdoll = TotK's knockdown verb / big hit: still knocks him down, GUESS). Magic Lock-On = target.h's lock (g_tl) at
//    the cast start (magic.h g_mg_cast_hook), KH2's R1 pick (target_lock) when there is no auto target.
// Not here (other jobs): Blizzard freezing / Thunder shocking (magicelem), the enemy reaction rules (hitreact), the
// Customize page's shortcut editor (cust: its spell list should hide what spell_owned() says is not owned, LoK camp.h).
//
// Settings (sora_totk_cfg: env, else totk.ini without "TOTK_"), LoK's live keys with LoK's defaults:
//   TOTK_SORA_MAGNET=0|1 (1), TOTK_SORA_REFLECT=0|1 (1): 0 = the spell is never offered (exactly the menu before);
//   TOTK_SORA_SPDIAG=1 (per-event pull / barrier lines), TOTK_SORA_MGSIZE=<HP%> (150);
//   TOTK_SORA_SCANGATE=0|1 (0), TOTK_SORA_LEAFBRACER=0|1 (0), TOTK_SORA_MAGLOCKON=0|1 (0), TOTK_SORA_PABLOG=0|1 (0).
// TEST AIDS (never for players): TOTK_SORA_MAGIC2_TEMPLES=<n> (the temples counted for the two spells, LoK "set beasts n"),
//   TOTK_SORA_MAGIC2_TEST=<spell>@<from>[-<to>][,...] (world seconds; the spell is chosen as from the menu: once at
//   the first free update from <from>, or every update of <from>..<to> no cast, hurt or earlier Magnet / Reflect of it plays; spell = fire blizzard
//   thunder cure magnet reflect).
// Log: "[magic] Magnet cast: centre ..", "[magic] magnet: pulling ..", "[magic] magnet HIT ..", "[magic] reflect BLOCK #n",
// "[magic] reflect burst tier ..", "[sora] unlock: spell Magnet OBTAINED (..)", "[abil] scan / leaf bracer / magic lock-on".
// Host test: tools/sora/driver/magic2_test.c (SORA_MG2_HOST: the pure part only).
#pragma once
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
// (s325 tcoop05c) the co-op duel's Magnet / Reflect against the duel opponent (LoK s289 duelmagnet / duelreflect, sora_duel.h
// du_magnet_lock / du_magnet_pull / du_reflect_burst; sora_totk_netfx.h -> sora_totk_netduel.h). Single player: nothing.
#ifndef DU_MAGNET_LOCK
#define DU_MAGNET_LOCK(target, p) false
#endif
#ifndef DU_MAGNET_PULL
#define DU_MAGNET_PULL(c, tier, left) ((void)0)
#endif
#ifndef DU_REFLECT_BURST
#define DU_REFLECT_BURST(bt, second, btier, tier, feet, R, H) ((void)0)
#endif

// ---- tables (LoK sora_magic2.h, same names; tier 0 / 1 / 2 = Lv1 / Lv2 / Lv3)
static const int MG_MAG_H[3] = {180, 270, 360}, MG_MAG_GROW[3] = {16, 24, 32}, MG_MAG_HOLD[3] = {135, 150, 165}, MG_MAG_R[3] = {250, 500, 800};
#define MG_MAG_SHRINK 16
#define MG_MAG_WAIT 16  // the script's first wait (frames from the shot to the sphere element)
static const int MG_PULL_KB1[3] = {40, 70, 100}, MG_PULL_KB2[3] = {120, 170, 220}, MG_PULL_SWIRL[3] = {-3, -6, -12};
#define MG_PULL_RATE 0.1f  // re:0x6239F8
#define MG_PULL_MAX 20.0f  // re:0x623BC8
#define MG_MAG_POW 100     // atkp 658 Power
static const int MG_REF_GUARD[3] = {110, 160, 210};
#define MG_REF_LIFE 55     // frames: the barrier element's recording (reflect_<n>.0 = 55 frames)
static const int MG_REF_N2 = 5, MG_REF_N3 = 10;  // magi+100 / +112
static const int MG_REF_R[3][3] = {{240, 320, 380}, {300, 360, 410}, {380, 400, 440}};  // [burst tier][spell tier]
static const int MG_REF_H[3] = {150, 180, 220};
static const int MG_REF_ROW_A[3] = {574, 576, 578}, MG_REF_ROW_B[3] = {667, 668, 669};
static const int MG_REF_REACT_A[3] = {3, 4, 4}, MG_REF_KB_A[3] = {0, 15, 15};
static const int MG_REF_REACT_B[3] = {6, 6, 7}, MG_REF_KB1_B[3] = {200, 300, 40}, MG_REF_KB2_B[3] = {0, 0, 30};
static const int MG_REF_IV[3] = {10, 8, 6};  // atkp Interval per spell tier (SubId 0 / 512 / 1024)
#define MG_REF_TA 28       // magi+84
#define MG_REF_TB 6        // magi+88
#define MG_REF_POW_A 50
#define MG_REF_POW_B 550
#define MG_BODY_UP 90      // GUESS (LoK): cm from an enemy's feet to its body centre
#define MG_BODY_R 40       // GUESS (LoK): cm of enemy body radius added to the attack radius
#define MG_PULL_N 4        // (LoK s133 review) at most 4 pulled: the exe's 8 lifts are shared with the air hold (GUESS)
// the temples each spell needs (gap audit C1: LoK's 2nd / 3rd Divine Beast -> the 2nd / 3rd Regional Phenomena temple)
#define MG_MAGNET_TEMPLES 2
#define MG_REFLECT_TEMPLES 3
// KH2 ability ids (LoK sora_abil_use.h)
enum { PAB_SCAN = 138, PAB_LEAF_BRACER = 402, PAB_MAGIC_LOCKON = 403 };

// ---- pure rules (host-tested: magic2_test.c)
static float mg_curve(float x) { x = x < 0 ? 0 : x > 1 ? 1 : x; return (sinf((x - 0.5f) * 3.14159265f) + 1.0f) * 0.5f; }  // the script's scale curve
// a spell is learned at this temple count (sp 4 Magnet, 5 Reflect; others: always)
static bool mg_owned_at(int sp, int temples, bool magnet_on, bool reflect_on) {
    if (sp == 4) return magnet_on && temples >= MG_MAGNET_TEMPLES;
    if (sp == 5) return reflect_on && temples >= MG_REFLECT_TEMPLES;
    return true;
}
// the pull's step (LoK mg_magnet_tick): d = feet -> centre in KH cm, hold / swirl of the pull; out = cm per KH frame
static bool mg_pull_step(const float d[3], float hold, float swirl, float out[3]) {
    float dist = sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
    if (dist < 1e-3f) return false;
    float u[3] = {d[0] / dist, d[1] / dist, d[2] / dist};
    float v = (dist - hold) * MG_PULL_RATE;
    v = v > MG_PULL_MAX ? MG_PULL_MAX : v < -MG_PULL_MAX ? -MG_PULL_MAX : v;
    float tl = sqrtf(u[0] * u[0] + u[2] * u[2]), tx = tl > 1e-4f ? u[2] / tl : 0, tz = tl > 1e-4f ? -u[0] / tl : 0;  // flat RotY(pi/2); GUESS handedness (LoK)
    out[0] = u[0] * v + tx * swirl, out[1] = u[1] * v, out[2] = u[2] * v + tz * swirl;
    return true;
}
// Reflect's burst tier from the blocked count (-1 = no burst)
static int mg_burst_tier(int blocks) { return blocks <= 0 ? -1 : blocks >= MG_REF_N3 ? 2 : blocks >= MG_REF_N2 ? 1 : 0; }
// the burst's cylinder (LoK: Fire's ring convention, r, -h .. 2h; GUESS for the vertical window), metres
static bool mg_burst_in(float dx, float dy, float dz, float R, float H) { return dx * dx + dz * dz <= R * R && dy >= -H && dy <= 2 * H; }
// LoK sora_abil_use.h's pure rules (s293), the spell ids = KH_SPELLS order (Fire 0 .. Magnet 4)
static bool pab_gauge_ok(bool gate, bool scan, bool duel, bool boss, bool mickey) { return !gate || scan || duel || boss || mickey; }
static bool pab_cure_keeps(bool gate, bool leaf, bool casting_cure, int ragdoll) { return gate && leaf && casting_cure && ragdoll <= 0; }
static bool pab_maglock_ok(bool gate, bool equipped, bool locked, int spell) {
    return gate && equipped && !locked && (spell == 0 || spell == 1 || spell == 2 || spell == 4);
}
// the test aid's list: "<spell>@<from>[-<to>]" entries, comma separated; names = KH_SPELLS' (6 = none). Returns entries read.
typedef struct { int spell; double from, to; bool once, done; } Mg2Test;
static int mg2_test_parse(const char *s, const char *const *names, int nnames, Mg2Test *out, int cap) {
    int n = 0;
    while (s && *s && n < cap) {
        char nm[16] = "";
        double a = -1, b = -1;
        int k = 0, used = 0;
        while (s[k] && s[k] != '@' && s[k] != ',' && k < 15) nm[k] = s[k], k++;
        nm[k] = 0;
        s += k;
        if (*s == '@') {
            s++;
            if (sscanf(s, "%lf%n", &a, &used) == 1) s += used;
            if (*s == '-' && sscanf(s + 1, "%lf%n", &b, &used) == 1) s += 1 + used;
        }
        int sp = -1;
        for (int i = 0; i < nnames; i++) if (!strcmp(nm, names[i])) sp = i;
        if (sp >= 0 && a >= 0) out[n].spell = sp, out[n].from = a, out[n].to = b >= a ? b : a, out[n].once = b < a, out[n].done = false, n++;
        while (*s && *s != ',') s++;
        if (*s == ',') s++;
    }
    return n;
}

#ifndef SORA_MG2_HOST
// =====================================================================================================================
// The game glue
static int g_mg_magnet = 1, g_mg_reflect = 1, g_mg_diag = 0, g_mg_size = 150;   // (LoK s133 defaults)
static int g_scangate = 0, g_leafbracer = 0, g_maglockon = 0, g_pablog = 0;     // (LoK s293 defaults: OFF)
static int g_mg2_fake_temples = -1;   // (test aid)
static Mg2Test g_mg2_tests[8];
static int g_mg2_ntests;
int sora_sfx_play_at(int id, float gain, const float pos[3]);   // (sora_totk_sfx.c = LoK's sora_sfx.c)
static struct {
    int (*find)(const char *);
    int (*count)(void);
    uint32_t (*serial)(int);
    int (*ray)(const float *, const float *, float *, float *);
    int (*gdt)(int, uint32_t, uint32_t *);
    int temples;          // own read (the Drive off), -1 = not read
    double next_read;
    int said;             // bit per spell: logged as owned
    bool said_init;
} M2 = {.temples = -1, .said = 0};

// ---- ownership (LoK mg_owned + ul_spell_owned)
static int mg2_temples(void) {
    if (g_mg2_fake_temples >= 0) return g_mg2_fake_temples;
    if (FM.on) return fm_temples();   // (the Drive's own read + the Debug Menu's Drive Forms row, LoK debugall's fake beasts)
    return M2.temples < 0 ? 0 : M2.temples;
}
static void mg2_temples_read(void) {   // (the Drive off: the same four sage-soul flags as sora_totk_form.h, every 2 s)
    if (g_mg2_fake_temples >= 0 || FM.on || !M2.gdt) return;
    double t = sora_totk_world_s();
    if (t < M2.next_read) return;
    M2.next_read = t + 2.0;
    int n = 0, ok = 0;
    for (int i = 0; i < 4; i++) {
        uint32_t v = 0;
        if (!M2.gdt(SORA_GDT_BOOL, FM_TEMPLES[i].hash, &v)) continue;
        ok++;
        if (v) n++;
    }
    if (ok) M2.temples = n;
}
static bool mg2_owned(int sp) { return mg_owned_at(sp, mg2_temples(), g_mg_magnet != 0, g_mg_reflect != 0); }
static void mg2_owned_log(void) {   // (LoK ul_spells_log) once per change
    static const char *const nm[2] = {"Magnet", "Reflect"};
    static const int need[2] = {MG_MAGNET_TEMPLES, MG_REFLECT_TEMPLES};
    for (int i = 0; i < 2; i++) {
        bool on = mg2_owned(SPELL_MAGNET + i), was = (M2.said >> i & 1) != 0;
        if (on == was && M2.said_init) continue;
        if (on != was) M2.said ^= 1 << i;
        if (on || M2.said_init)
            LOG("[sora] unlock: spell %s %s (%d Regional Phenomena temples, have %d%s)", nm[i], on ? "OBTAINED" : "locked again", need[i],
                mg2_temples(), g_mg2_fake_temples >= 0 ? ", test aid TOTK_SORA_MAGIC2_TEMPLES" : FM.on && FM.fake >= 0 ? ", Debug Menu Drive Forms" : "");
    }
    M2.said_init = true;
}

// ---- effects (LoK mg_have_fx / mg_fx / MgFx: a handle + its serial, exe slots are reused)
typedef struct { int h; uint32_t g; } MgFx;
static const MgFx MG_NOFX = {-1, 0};
static int mg_have_fx(void) {
    static int have = -1;
    if (have < 0 && M2.find && M2.find("fire_ring") >= 0) {
        have = M2.find("magnet_start") >= 0 && M2.find("reflect_barrier") >= 0;
        LOG("[magic] fx pack %s", have ? "has the Magnet / Reflect elements" : "has NO Magnet / Reflect elements: the spells run without effects");
    }
    return have > 0;
}
static const char *mg_fxname(const char *base, int tier, char *buf, size_t n) {   // "<base>", "<base>_2", "<base>_3"
    if (tier <= 0) return base;
    snprintf(buf, n, "%s_%d", base, tier + 1);
    return buf;
}
static MgFx mg_fx(const char *base, int tier, const float pos[3], float yaw, float scale) {
    MgFx f = MG_NOFX;
    if (!mg_have_fx()) return f;
    char nb[48];
    f.h = sora_fx_event(mg_fxname(base, tier, nb, sizeof nb), pos, yaw, scale);
    if (f.h < 0) f.h = -1;
    else if (M2.serial) f.g = M2.serial(f.h);
    return f;
}
static bool mg_alive(MgFx *f) {
    if (f->h >= 0 && (!fx_alive(f->h) || (M2.serial && M2.serial(f->h) != f->g))) *f = MG_NOFX;
    return f->h >= 0;
}
static void mg_kill(MgFx *f) { if (mg_alive(f)) fx_kill(f->h); *f = MG_NOFX; }
static void mg_move(MgFx *f, const float p[3], float yaw) { if (mg_alive(f)) fx_move(f->h, p, yaw); }
static int mg_fx_count(void) { return M2.count ? M2.count() : 0; }
static void mg_sfx_at(const char *fmt, int tier, int elem, const float pos[3]) {   // "magnet_%d.%d": the PAX element's own sound
    char nm[40];
    snprintf(nm, sizeof nm, fmt, tier + 1, elem);
    int id = sora_sfx_id(nm);
    if (id >= 0) sora_sfx_play_at(id, 1.0f, pos);
}

// ---- one hit of Magnet / Reflect on an enemy (LoK mg_hit, through Tears' spell route: sora_totk_magic.h spell_hit)
static unsigned g_mg2_hits, g_mg2_kills, g_mg2_blocks;
static int mg_hit(const char *name, int spell, int tier, SoraTotkEnemy *e, const float from[3], int power, int atkp, int react, int kb1, int kb2, int f54) {
    int kind = f54 == HR_F54_SMALL ? 0 : 1;   // (LoK's f54 0x0f = Tears' kind 0, 0x11 / 0x14 = kind 1: hitreact.h hr_base_f54's map)
    SlCredit *c = sl_credit(e);
    char why[200] = "no max life: 1";
    int dmg = c->max_life < 1 ? 1 : sl_kh_apply(c, mg_mag() + kbt_key_mag(), power, why, (int)sizeof why);   // (Mag-based: LoK sl_hit magic 1)
    float hx = e->pos[0] - from[0], hz = e->pos[2] - from[2];
    if (g_ah_pre) kind = g_ah_pre(e, kind, 0, &react, &kb1, &kb2);   // (LoK ah_hit_f54; no atkp override row for these ids)
    if (g_ah_pre && ah_enabled() && hr_on()) {   // (s322 hitreact on: LoK's own f54 for the hit, as LoK mg_hit's ah_hit_f54(f54), no finisher rule)
        const AhEnt *h = ah_find(e->actor, e->id);
        kind = HR_TAG | ah_f54_rule(f54, ah_class(react), ah_airborne(e), h && h->cc, ah_small(e), ah_cc_ok());
    }
    int before = e->life, after = totk_flinch_damage(e, dmg, hx, hz, kind);
    if (after < 0) {
        g_hits_refused++;
        LOG("[magic] %s HIT %s id %u refused by the world API (gone this update)", name, e->name, e->id);
        return -1;
    }
    e->life = after;
    g_spell_hits++, g_mg2_hits++;
    if (g_ah_post) g_ah_post(e, from, react, kb1, kb2, name);   // (LoK ah_hit: react 5 = no KH2 curve; the burst's 3 / 4 / 6 / 7 do)
    if (mg_fx_count() < 24) sora_fx_event(g_kbfx_spark_name ? g_kbfx_spark_name("hit") : "hit", e->pos, 0, KH_SCALE);   // (LoK: the held Keyblade's hit spark, GUESS there)
    sora_sfx_hit(atkp, 1.0f, e->pos);
    LOG("[magic] %s HIT %s id %u: life %d -> %d (damage %d, atkp %d power %d react %d, f54 %#x kind %#x) by %s; Mag: %s", name, e->name, e->id, before,
        after, dmg, atkp, power, react, f54, kind, SP_TIER_NAME[spell][tier], why);
    if (after == 0) {
        g_kills_n++, g_spell_kills++, g_mg2_kills++;
        LOG("KILL %s id %u by %s (kills %u)", e->name, e->id, SP_TIER_NAME[spell][tier], g_kills_n);
        kill_watch(e);
    }
    if (g_mg_on_dg) g_mg_on_dg(atkp);   // (LoK dg_hit(atkp))
    if (g_mg_on_hit) g_mg_on_hit(e, after);
    if (after == 0) on_kill_hit(e);
    return dmg;
}

// ---- Magnet
static uint32_t mg_rng = 0x12345678u;
static float mg_rand01(void) { mg_rng ^= mg_rng << 13, mg_rng ^= mg_rng >> 17, mg_rng ^= mg_rng << 5; return (float)(mg_rng & 0xffffff) / 16777216.0f; }
typedef struct { uint64_t actor; uint32_t id; float hold, swirl; bool on; } MgPull;
typedef struct {
    bool on, started_in_form;
    int tier;
    float t, c[3], q_last;
    MgFx fx_start, fx_sphere, fx_end;
    bool end_started, pull_open, from_lock;
    uint64_t hit[32];
    uint32_t hit_id[32];
    int nhit, npulled, nunmov, nfull;
    MgPull pull[MG_PULL_N];
    float next_diag;
    float y0[MG_PULL_N], ymax[MG_PULL_N];   // (log) the pulled enemy's height at the grab / highest
} MgMagnet;
static MgMagnet MGN;

static bool mg_movable(const SoraTotkEnemy *e) {   // (LoK mg_movable: the size table; bosses never)
    int pct = 0, flags = 0;
    if (!ah_size_of(e->name, &pct, &flags)) return true;
    return !(flags & 1) && pct && pct <= g_mg_size;
}
static void mg_pull_release(MgMagnet *m) {
    for (int i = 0; i < MG_PULL_N; i++)
        if (m->pull[i].on) {
            if (AHX.vel && !ah_find(m->pull[i].actor, m->pull[i].id)) AHX.vel(m->pull[i].actor, m->pull[i].id, 0, 0, 0, 0);
            m->pull[i].on = false;
        }
}
static void mg_sphere_set(MgMagnet *m, float s) {   // GUESS (LoK): no effect_set_scale: the sphere respawned at 1/8 scale steps
    float q = floorf(s * 8.0f + 0.5f) / 8.0f;
    if (q == m->q_last) return;
    m->q_last = q;
    mg_kill(&m->fx_sphere);
    if (q <= 0) return;
    float c[3] = {m->c[0], m->c[1] + 0.01f, m->c[2]};   // the script lifts element 3 by 1 cm
    m->fx_sphere = mg_fx("magnet_sphere", m->tier, c, S.face, KH_SCALE * q);
}
static void mg_magnet_end(MgMagnet *m, const char *why) {
    if (!m->on) return;
    mg_pull_release(m);
    mg_kill(&m->fx_sphere);
    if (strcmp(why, "finished")) mg_kill(&m->fx_start), mg_kill(&m->fx_end);   // (the end burst plays out; a cancel cuts it)
    LOG("[magic] magnet end (%s): %d hit, %d pulled, %d not movable, %d no free pull slot, fx live %d", why, m->nhit, m->npulled, m->nunmov, m->nfull, mg_fx_count());
    m->on = false;
}
static void mg_magnet_spawn(const float feet[3], float face, uint64_t target, uint32_t target_id) {
    MgMagnet *m = &MGN;
    mg_magnet_end(m, "recast");
    memset(m, 0, sizeof *m);
    m->on = true, m->tier = spell_tier(), m->q_last = -1, m->pull_open = true;
    m->fx_start = m->fx_sphere = m->fx_end = MG_NOFX;
    m->started_in_form = fm_in_form();
    static SoraTotkEnemy es[64];
    int n = sora_totk_enemies(es, 64, 30.0f);
    float p[3];
    bool lock = false;
    for (int i = 0; i < n && !lock; i++)
        if (target && es[i].actor == target && es[i].id == target_id && es[i].life > 0) memcpy(p, es[i].pos, sizeof p), lock = true;
    if (!lock && DU_MAGNET_LOCK(target, p)) lock = true;   // (s325 tcoop05c, LoK s289 duelmagnet: locked on the duel opponent = his feet)
    if (!lock) cast_tip(feet, p);   // KH2: element 1's position = the Keyblade tip (GUESS cast_tip, LoK)
    float h = MG_MAG_H[m->tier] * KH_SCALE, a[3] = {p[0], p[1] + h, p[2]}, b[3] = {p[0], p[1] - h, p[2]}, hit[3], nr[3];
    int r = M2.ray ? M2.ray(a, b, hit, nr) : -1;
    if (r > 0) m->c[0] = hit[0], m->c[1] = hit[1] + h, m->c[2] = hit[2];
    else memcpy(m->c, p, sizeof m->c);   // the script keeps the point when there is no ground
    m->from_lock = lock;
    m->fx_start = mg_fx("magnet_start", m->tier, m->c, face, KH_SCALE);
    mg_sfx_at("magnet_%d.%d", m->tier, 2, m->c);
    LOG("[magic] %s cast: centre %.2f %.2f %.2f (%s, ground %s), height %d cm, radius %d cm, grow %d + hold %d + shrink %d frames, pull "
        "window %d frames (target %s %llx); MP %.0f", SP_TIER_NAME[SPELL_MAGNET][m->tier], m->c[0], m->c[1], m->c[2], lock ? "on the target" : "ahead of Sora",
        r > 0 ? "found" : r == 0 ? "none" : "no ray", MG_MAG_H[m->tier], MG_MAG_R[m->tier], MG_MAG_GROW[m->tier], MG_MAG_HOLD[m->tier], MG_MAG_SHRINK,
        MG_MAG_WAIT + MG_MAG_GROW[m->tier] + MG_MAG_HOLD[m->tier], target ? tgt_name(target) : "none", (unsigned long long)target, MP.mp);
}
static void mg_magnet_tick(float kh) {
    MgMagnet *m = &MGN;
    if (!m->on) return;
    int T = m->tier;
    float grow = (float)MG_MAG_GROW[T], hold = (float)MG_MAG_HOLD[T];
    float t_grow = MG_MAG_WAIT, t_hold = t_grow + grow, t_pull_end = t_hold + hold, t_end = t_pull_end + MG_MAG_SHRINK;
    m->t += kh;
    if (m->t >= t_grow && m->t < t_pull_end) mg_sphere_set(m, mg_curve(m->t < t_hold ? (m->t - t_grow) / grow : 1.0f));
    if (m->t >= t_pull_end) {
        if (!m->end_started) {
            m->end_started = true;
            float c1[3] = {m->c[0], m->c[1] + 0.01f, m->c[2]};
            m->fx_end = mg_fx("magnet_end", T, c1, S.face, KH_SCALE);
            mg_sfx_at("magnet_%d.%d", T, 4, m->c);
        }
        float left = t_end - m->t;
        if (left > 0) mg_sphere_set(m, mg_curve(left / MG_MAG_SHRINK));
        else if (m->fx_sphere.h >= 0) mg_kill(&m->fx_sphere), m->q_last = 0;
    }
    if (m->pull_open && m->t > t_pull_end) {   // the script's attack_free: the held enemies are let go
        m->pull_open = false;
        for (int k = 0; k < MG_PULL_N; k++)
            if (m->pull[k].on) LOG("[magic] magnet pull %llx done: height %.2f at the grab, highest %.2f (+%.2f m)", (unsigned long long)m->pull[k].actor,
                                   m->y0[k], m->ymax[k], m->ymax[k] - m->y0[k]);
        mg_pull_release(m);
        LOG("[magic] magnet pull over at t %.0f: %d hit, %d pulled", m->t, m->nhit, m->npulled);
    }
    if (m->pull_open) {
        static SoraTotkEnemy es[64];
        int n = sora_totk_enemies(es, 64, 30.0f);
        float R = (MG_MAG_R[T] + MG_BODY_R) * KH_SCALE, up = MG_BODY_UP * KH_SCALE;
        for (int i = 0; i < n; i++) {
            SoraTotkEnemy *e = &es[i];
            if (e->life <= 0) continue;
            float dx = e->pos[0] - m->c[0], dy = e->pos[1] + up - m->c[1], dz = e->pos[2] - m->c[2];
            if (dx * dx + dy * dy + dz * dz > R * R) continue;
            bool seen = false;
            for (int k = 0; k < m->nhit && !seen; k++) seen = m->hit[k] == e->actor && m->hit_id[k] == e->id;
            if (seen || m->nhit >= 32) continue;
            m->hit[m->nhit] = e->actor, m->hit_id[m->nhit++] = e->id;
            float y0 = e->pos[1];
            mg_hit("magnet", SPELL_MAGNET, T, e, m->c, MG_MAG_POW, 658, 5, MG_PULL_KB1[T], MG_PULL_KB2[T], HR_F54_SMALL);
            bool can = ah_enabled() && ah_cc_ok() && mg_movable(e) && !ah_find(e->actor, e->id) && e->life > 0;
            if (!can) {
                m->nunmov++;
                LOG("[magic] magnet: %s %llx not pulled (%s): hit only", e->name, (unsigned long long)e->actor,
                    !ah_enabled() || !ah_cc_ok() ? "no enemy lift (TOTK_SORA_AIRHOLD off / an older exe)" : e->life <= 0 ? "killed" : !mg_movable(e) ? "too big / a boss" : "held by the air hold");
                continue;
            }
            int slot = -1;
            for (int k = 0; k < MG_PULL_N && slot < 0; k++) if (!m->pull[k].on) slot = k;
            if (slot < 0) { m->nfull++; continue; }
            MgPull *pl = &m->pull[slot];
            pl->on = true, pl->actor = e->actor, pl->id = e->id;
            pl->hold = MG_PULL_KB1[T] + mg_rand01() * (MG_PULL_KB2[T] - MG_PULL_KB1[T]);
            pl->swirl = (float)MG_PULL_SWIRL[T];
            m->y0[slot] = m->ymax[slot] = y0;
            m->npulled++;
            LOG("[magic] magnet: pulling %s %llx at %.2f %.2f %.2f, %.2f m from the centre, hold radius %.0f cm, swirl %.0f cm/frame", e->name,
                (unsigned long long)e->actor, e->pos[0], e->pos[1], e->pos[2], sqrtf(dx * dx + dy * dy + dz * dz), pl->hold, pl->swirl);
        }
        DU_MAGNET_PULL(m->c, T, t_pull_end - m->t);   // (s325 tcoop05c, LoK s289 duelmagnet: the duel opponent, grabbed once a cast: HIT + PULL)
        // one velocity per pulled enemy per update (the exe's lift lapses after 2 updates without a call)
        for (int k = 0; k < MG_PULL_N; k++) {
            MgPull *pl = &m->pull[k];
            if (!pl->on) continue;
            int i = 0;
            while (i < n && !(es[i].actor == pl->actor && es[i].id == pl->id)) i++;
            if (i == n || es[i].life <= 0 || ah_find(pl->actor, pl->id)) {   // (the air hold owns it now: its lift stays on)
                if (AHX.vel && !ah_find(pl->actor, pl->id)) AHX.vel(pl->actor, pl->id, 0, 0, 0, 0);
                LOG("[magic] magnet pull %llx let go: %s", (unsigned long long)pl->actor, i == n ? "gone" : es[i].life <= 0 ? "killed" : "the air hold took it");
                pl->on = false;
                continue;
            }
            if (es[i].pos[1] > m->ymax[k]) m->ymax[k] = es[i].pos[1];
            float d[3] = {(m->c[0] - es[i].pos[0]) / KH_SCALE, (m->c[1] - es[i].pos[1]) / KH_SCALE, (m->c[2] - es[i].pos[2]) / KH_SCALE}, mv[3];
            if (!mg_pull_step(d, pl->hold, pl->swirl, mv)) continue;
            float vel[3];
            for (int c = 0; c < 3; c++) vel[c] = fmaxf(-g_ah_vmax, fminf(g_ah_vmax, mv[c] * KH_FPS * KH_SCALE));
            int r = AHX.vel(pl->actor, pl->id, 1, vel[0], vel[1], vel[2]);
            if (r != 1) {
                LOG("[magic] magnet pull %llx: the exe refused the lift (%d: no Cct): let go", (unsigned long long)pl->actor, r);
                pl->on = false;
                continue;
            }
            if (g_mg_diag && m->t >= m->next_diag)
                LOG("[magic] magnet pull %llx: at %.2f %.2f %.2f, dist %.0f cm hold %.0f, v %.1f %.1f %.1f m/s", (unsigned long long)pl->actor, es[i].pos[0],
                    es[i].pos[1], es[i].pos[2], sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]), pl->hold, vel[0], vel[1], vel[2]);
        }
        if (m->t >= m->next_diag) m->next_diag = m->t + 30;
    }
    if (m->t >= t_end) mg_magnet_end(m, "finished");
}

// ---- Reflect
typedef struct { uint64_t actor; uint32_t id; float next; } MgRehit;
typedef struct {
    int phase;   // 0 off, 1 barrier up, 2 burst A (Power 50 rows, re-hit by Interval), 3 burst B (Power 550, once)
    bool form0;
    int tier, btier, blocks, nhit;
    float t, bt;
    MgFx fx_barrier, fx_flash, fx_burst;
    MgRehit rh[32];
    int nrh;
} MgReflect;
static MgReflect MGR;

static bool mg_reflect_up(void) { return MGR.phase == 1; }   // guard.h: while true every hit on Link is dropped (GUESS: all hits, LoK)
static void mg_reflect_end(MgReflect *r, const char *why) {
    if (!r->phase) return;
    mg_kill(&r->fx_barrier);
    mg_kill(&r->fx_flash);
    if (strncmp(why, "burst over", 10)) mg_kill(&r->fx_burst);   // (the burst element plays out; a cancel cuts it)
    LOG("[magic] reflect end (%s): %d blocked, %d burst hits, fx live %d", why, r->blocks, r->nhit, mg_fx_count());
    r->phase = 0;
}
static void mg_reflect_spawn(const float feet[3], float face) {
    MgReflect *r = &MGR;
    int carry = r->phase == 1 ? r->blocks : 0;   // the script's counter survives a re-cast while the barrier is up
    if (r->phase == 1) { mg_kill(&r->fx_barrier), mg_kill(&r->fx_flash); r->phase = 0; }
    else mg_reflect_end(r, "recast");
    memset(r, 0, sizeof *r);
    r->phase = 1, r->tier = spell_tier(), r->blocks = carry, r->form0 = fm_in_form();
    r->fx_barrier = r->fx_flash = r->fx_burst = MG_NOFX;
    r->fx_barrier = mg_fx("reflect_barrier", r->tier, feet, face, KH_SCALE);
    mg_sfx_at("reflect_%d.%d", r->tier, 0, feet);
    LOG("[magic] %s cast: barrier on Sora for %d frames, guard radius %d cm%s; MP %.0f%s", SP_TIER_NAME[SPELL_REFLECT][r->tier], MG_REF_LIFE,
        MG_REF_GUARD[r->tier], carry ? " (blocked count carried over)" : "", MP.mp, g_guard_on > 0 ? "" : " (guard code OFF: no hit is dropped)");
}
// guard.h's g_guard_reflect_block: a hit the barrier swallowed (the exe's drop or the life refund)
static void mg_block(int32_t dmg, const char *how) {
    MgReflect *r = &MGR;
    if (r->phase != 1) return;
    r->blocks++, g_mg2_blocks++;
    float p[3] = {0, 0, 0};
    sora_totk_link_pos(p);
    if (!mg_alive(&r->fx_flash)) {   // the script starts element 1 only when the last one is gone
        r->fx_flash = mg_fx("reflect_flash", r->tier, p, S.face, KH_SCALE);
        mg_sfx_at("reflect_%d.%d", r->tier, 1, p);
    }
    LOG("[magic] reflect BLOCK #%d (damage %d, %s) at %.3f %.3f %.3f, barrier t %.0f / %d, world %.2f s", r->blocks, dmg, how, p[0], p[1], p[2], r->t,
        MG_REF_LIFE, sora_totk_world_s());
}
static bool mg_rehit_due(MgReflect *r, const SoraTotkEnemy *e, float iv) {   // an attack's per-target interval slot (re:0x3CF600)
    for (int i = 0; i < r->nrh; i++)
        if (r->rh[i].actor == e->actor && r->rh[i].id == e->id) {
            if (r->bt < r->rh[i].next) return false;
            r->rh[i].next = r->bt + iv;
            return true;
        }
    if (r->nrh >= 32) return false;
    r->rh[r->nrh].actor = e->actor, r->rh[r->nrh].id = e->id, r->rh[r->nrh++].next = r->bt + iv;
    return true;
}
static void mg_reflect_burst_hits(MgReflect *r, const float feet[3], bool second) {
    int B = r->btier, T = r->tier;
    float R = (MG_REF_R[B][T] + (second ? 20 : 0)) * KH_SCALE, H = (MG_REF_H[B] + (second ? 20 : 0)) * KH_SCALE;
    static SoraTotkEnemy es[64];
    int n = sora_totk_enemies(es, 64, 10.0f);
    if (g_mg_diag && (second || r->bt == 0))
        for (int i = 0; i < n; i++)
            LOG("[magic] reflect burst %c: %s id %u life %d at d %.2f %.2f %.2f (radius %.2f height %.2f)", second ? 'B' : 'A', es[i].name, es[i].id, es[i].life,
                es[i].pos[0] - feet[0], es[i].pos[1] - feet[1], es[i].pos[2] - feet[2], R, H);
    for (int i = 0; i < n; i++) {
        SoraTotkEnemy *e = &es[i];
        if (e->life <= 0 || !mg_burst_in(e->pos[0] - feet[0], e->pos[1] - feet[1], e->pos[2] - feet[2], R, H)) continue;
        if (second) {
            r->nhit++;
            int react = MG_REF_REACT_B[B];
            mg_hit("reflect", SPELL_REFLECT, T, e, feet, MG_REF_POW_B, MG_REF_ROW_B[B], react, MG_REF_KB1_B[B], MG_REF_KB2_B[B], react == 7 ? HR_F54_LARGE : HR_F54_MIDDLE);   // (LoK 0x14 / 0x11)
        } else if (mg_rehit_due(r, e, (float)MG_REF_IV[T])) {
            r->nhit++;
            mg_hit("reflect", SPELL_REFLECT, T, e, feet, MG_REF_POW_A, MG_REF_ROW_A[B], MG_REF_REACT_A[B], MG_REF_KB_A[B], 0, MG_REF_REACT_A[B] == 4 ? HR_F54_LARGE : HR_F54_SMALL);   // (LoK 0x14 / 0x0f)
        }
    }
    DU_REFLECT_BURST(r->bt, second, B, T, feet, R, H);   // (s325 tcoop05c, LoK s289: the duel opponent, as an enemy: same cylinder, same burst clock)
}
static void mg_reflect_tick(float kh, const float feet[3]) {
    MgReflect *r = &MGR;
    if (!r->phase) return;
    if (r->phase == 1) {
        float t0 = r->t;
        r->t += kh;
        mg_move(&r->fx_barrier, feet, S.face);   // bound to Sora (bone 0x4000)
        mg_move(&r->fx_flash, feet, S.face);
        if (g_mg_diag && (int)(r->t / 10) != (int)(t0 / 10)) LOG("[magic] reflect up: t %.0f / %d, %d blocked", r->t, MG_REF_LIFE, r->blocks);
        if (r->t < MG_REF_LIFE) return;
        mg_kill(&r->fx_barrier), mg_kill(&r->fx_flash);
        int bt = mg_burst_tier(r->blocks);
        if (bt < 0) { mg_reflect_end(r, "barrier over, nothing blocked: no burst"); return; }
        r->btier = bt;
        char base[24];
        snprintf(base, sizeof base, "reflect_burst%d", r->btier + 1);
        r->fx_burst = mg_fx(base, r->tier, feet, S.face, KH_SCALE);
        mg_sfx_at("reflect_%d.%d", r->tier, 4 + r->btier, feet);
        r->phase = 2, r->bt = 0, r->nrh = 0;
        LOG("[magic] reflect burst tier %d (%d blocked; >= %d tier 2, >= %d tier 3): radius %d cm height %d cm, rows %d then %d", r->btier + 1, r->blocks,
            MG_REF_N2, MG_REF_N3, MG_REF_R[r->btier][r->tier], MG_REF_H[r->btier], MG_REF_ROW_A[r->btier], MG_REF_ROW_B[r->btier]);
        mg_reflect_burst_hits(r, feet, false);
        return;
    }
    r->bt += kh;
    mg_move(&r->fx_burst, feet, S.face);
    if (r->phase == 2) {
        mg_reflect_burst_hits(r, feet, false);
        if (r->bt >= MG_REF_TA) r->phase = 3, mg_reflect_burst_hits(r, feet, true);
    } else if (r->bt >= MG_REF_TA + MG_REF_TB) {
        mg_reflect_end(r, "burst over");
    }
}

// ---- common (LoK mg_cancel / mg_spawn / mg_tick)
static void mg2_cancel(const char *why) {
    if (MGN.on) mg_magnet_end(&MGN, why);
    if (MGR.phase) mg_reflect_end(&MGR, why);
}
static void mg2_spawn(int kind, const float feet[3], float face, uint64_t target, uint32_t target_id) {
    if (kind == SPELL_MAGNET) mg_magnet_spawn(feet, face, target, target_id);
    else if (kind == SPELL_REFLECT) mg_reflect_spawn(feet, face);
}
static void mg2_tick(float kh, const float feet[3]) {
    mg2_temples_read();
    mg2_owned_log();
    if (!MGN.on && !MGR.phase) return;
    int32_t life = -1, mx = -1;
    const char *why = NULL;
    bool form = fm_in_form();
    if (sora_totk_link_life(&life, &mx) == 1 && life <= 0) why = "Sora KO";
    else if ((MGN.on && MGN.started_in_form != form) || (MGR.phase && MGR.form0 != form)) why = "Drive Form";
    if (why) { mg2_cancel(why); return; }
    mg_magnet_tick(kh);
    mg_reflect_tick(kh, feet);
}
static void mg2_unload(void) { mg2_cancel("unload"); }   // (LoK sora.c: Magnet's pulled enemies get their controllers back)

// ---- the abilities (LoK sora_abil_use.h game side)
static bool pab_has(int id) { return abt_all() || (abt_on() && ab_on(ABT.m_on, id)); }   // (LoK pab_has: ab_all() || ab_on(AB.on, id))
static int32_t mg2_gauge(uint64_t actor, uint32_t id, int32_t lmax) {   // LoK pab_gauge_max
    (void)id;
    if (!g_scangate || lmax <= 0) return lmax;
    static uint64_t last;
    static bool last_boss;
    static int said = -1;
    bool scan = pab_has(PAB_SCAN);
    if (actor != last) {
        const char *nm = tgt_name(actor);
        last = actor, last_boss = mk_boss_name(nm, false), said = -1;
        if (g_pablog) LOG("[abil] scan: target %llx %s%s", (unsigned long long)actor, nm, last_boss ? " = boss" : "");
    }
    bool ok = pab_gauge_ok(true, scan, false, last_boss, MK.body);
    if (g_pablog && said != (int)ok) said = ok, LOG("[abil] scan: gauge %s (Scan %s%s)", ok ? "shown" : "HIDDEN", scan ? "equipped" : "not equipped", last_boss ? ", boss" : "");
    return ok ? lmax : 0;
}
static bool mg2_keep_cast(bool big) {   // LoK pab_cure_hit_kept (hurt.h g_hurt_keep_cast)
    if (!pab_cure_keeps(g_leafbracer != 0, g_leafbracer && pab_has(PAB_LEAF_BRACER), A.special == SP_MAGIC && C.spell == SPELL_CURE, big ? 1 : 0)) return false;
    if (g_pablog) LOG("[abil] leaf bracer: hit during Cure, the cast goes on");
    return true;
}
static void mg2_cast_lock(int spell) {   // LoK pab_cast_lock (magic.h g_mg_cast_hook)
    if (!pab_maglock_ok(g_maglockon != 0, g_maglockon && g_tgt_on && g_tgt_lockon && pab_has(PAB_MAGIC_LOCKON), g_tl.locked, spell)) return;
    const Target *cur = g_tl.actor ? target_of(g_tg, g_ntg, g_tl.actor) : NULL;
    const Target *p = cur ? cur : target_lock(g_tg, g_ntg);
    if (!p) { if (g_pablog) LOG("[abil] magic lock-on: no target in reach"); return; }
    g_tl.actor = p->actor, g_tl.id = p->id, g_tl.locked = true, g_tl.timer = 0;
    sora_sfx_event("lock_on", 1);
    LOG("target: lock-on %s %llx (%.0f cm surface, Magic Lock-On, %s)", tgt_name(p->actor), (unsigned long long)p->actor, target_surface(p), cur ? "auto target" : "search");
}

// ---- the test aid (MG.pending through magic.h g_mg2_test)
static int mg2_test(int verb) {
    (void)verb;
    double t = sora_totk_world_s();
    for (int i = 0; i < g_mg2_ntests; i++) {
        Mg2Test *q = &g_mg2_tests[i];
        if (q->done || t < q->from) continue;
        if (!q->once && t > q->to) { q->done = true; continue; }
        if (A.special == SP_MAGIC || hurt_owns() || spell_state(q->spell) >= 4 || !magic_ok()) continue;
        if (q->once) { q->done = true; LOG("[magic] TEST AID: cast %s at world %.2f s", KH_SPELLS[q->spell].name, t); return q->spell; }
        if ((q->spell == SPELL_MAGNET && MGN.on) || (q->spell == SPELL_REFLECT && MGR.phase)) continue;   // (its last cast plays out: the burst is seen)
        return q->spell;
    }
    return -1;
}

static void magic2_init(void) {
    const char *e;
    static const struct { const char *k; int *v; } KEYS[] = {
        {"TOTK_SORA_MAGNET", &g_mg_magnet}, {"TOTK_SORA_REFLECT", &g_mg_reflect}, {"TOTK_SORA_SPDIAG", &g_mg_diag}, {"TOTK_SORA_MGSIZE", &g_mg_size},
        {"TOTK_SORA_SCANGATE", &g_scangate}, {"TOTK_SORA_LEAFBRACER", &g_leafbracer}, {"TOTK_SORA_MAGLOCKON", &g_maglockon}, {"TOTK_SORA_PABLOG", &g_pablog},
        {"TOTK_SORA_MAGIC2_TEMPLES", &g_mg2_fake_temples},
    };
    for (size_t i = 0; i < sizeof KEYS / sizeof *KEYS; i++)
        if ((e = sora_totk_cfg(KEYS[i].k)) && *e) *KEYS[i].v = atoi(e);
    if ((e = sora_totk_cfg("TOTK_SORA_MAGIC2_TEST")) && *e) {
        const char *nm[NSPELL];
        for (int i = 0; i < NSPELL; i++) nm[i] = KH_SPELLS[i].name;
        g_mg2_ntests = mg2_test_parse(e, nm, NSPELL, g_mg2_tests, 8);
    }
    HMODULE exe = GetModuleHandleA(NULL);
    M2.find = (int (*)(const char *))(void *)GetProcAddress(exe, "sora_fx_find");
    M2.count = (int (*)(void))(void *)GetProcAddress(exe, "sora_fx_count");
    M2.serial = (uint32_t (*)(int))(void *)GetProcAddress(exe, "sora_fx_serial");
    M2.ray = (int (*)(const float *, const float *, float *, float *))(void *)GetProcAddress(exe, "sora_totk_raycast");
    M2.gdt = (int (*)(int, uint32_t, uint32_t *))(void *)GetProcAddress(exe, "sora_totk_gdt_u32");
    // the abilities' hooks (each with its own key; off = no hook, exactly as before)
    if (g_scangate) g_tgt_gauge_hook = mg2_gauge;
    if (g_leafbracer) g_hurt_keep_cast = mg2_keep_cast;
    if (g_maglockon) g_mg_cast_hook = mg2_cast_lock;
    if (g_scangate || g_leafbracer || g_maglockon) {   // (the Abilities page's "works" rows, abil.h abt_works_find)
        static const int ID[3] = {PAB_SCAN, PAB_LEAF_BRACER, PAB_MAGIC_LOCKON};
        int on[3] = {g_scangate, g_leafbracer, g_maglockon};
        for (int i = 0; i < 3; i++) { int r = ab_idx(ID[i]); if (on[i] && r >= 0) g_abt_row_works |= (abm_t)1 << r; }
    }
    LOG("[abil] Scan gate %s, Leaf Bracer %s, Magic Lock-On %s (LoK defaults: all OFF; TOTK_SORA_SCANGATE / _LEAFBRACER / _MAGLOCKON)%s",
        g_scangate ? "ON" : "off", g_leafbracer ? "ON" : "off", g_maglockon ? "ON" : "off", g_pablog ? ", per-event lines" : "");
    if (!g_mg_on || (!g_mg_magnet && !g_mg_reflect)) {
        LOG("[magic] Magnet / Reflect off (%s)", !g_mg_on ? "magic off" : "TOTK_SORA_MAGNET=0 + TOTK_SORA_REFLECT=0");
        return;
    }
    g_mg_owned = mg2_owned, g_mg2_spawn = mg2_spawn, g_mg2_tick = mg2_tick, g_mg2_cancel = mg2_cancel;
    g_guard_reflect_up = mg_reflect_up, g_guard_reflect_block = mg_block;
    if (g_mg2_ntests) g_mg2_test = mg2_test;
    const Mot *m1 = mot_of(KH_SPELLS[SPELL_MAGNET].motion), *m2 = mot_of(KH_SPELLS[SPELL_REFLECT].motion);
    LOG("[magic] Magnet %s (after %d temples), Reflect %s (after %d temples): cost %d / %d MP, motions %d slot %d (cast frame %.0f) / %d slot %d "
        "(cast frame %.0f); temples from %s; pull %s (at most %d, size <= %d%%), block %s; exe fx serial %s, ray %s%s%s",
        g_mg_magnet ? "ON" : "off", MG_MAGNET_TEMPLES, g_mg_reflect ? "ON" : "off", MG_REFLECT_TEMPLES, KH_SPELLS[SPELL_MAGNET].cost,
        KH_SPELLS[SPELL_REFLECT].cost, KH_SPELLS[SPELL_MAGNET].motion, m1 ? m1->slot : -1, m1 ? cast_frame_of(m1->ft, m1->nft, KH_SPELLS[SPELL_MAGNET].motion) : -1,
        KH_SPELLS[SPELL_REFLECT].motion, m2 ? m2->slot : -1, m2 ? cast_frame_of(m2->ft, m2->nft, KH_SPELLS[SPELL_REFLECT].motion) : -1,
        g_mg2_fake_temples >= 0 ? "the TEST AID" : FM.on ? "the Drive's gate" : M2.gdt ? "its own flag read" : "NOTHING (no sora_totk_gdt_u32: never learned)",
        ah_enabled() && ah_cc_ok() ? "the enemy lift" : "OFF (TOTK_SORA_AIRHOLD off / no lift: hit only)", MG_PULL_N, g_mg_size,
        g_guard_on > 0 ? "the guard's drop / refund" : "OFF (guard off)", M2.serial ? "yes" : "no", M2.ray ? "yes" : "no",
        g_mg2_ntests ? "; TEST AID casts: " : "", g_mg2_ntests ? sora_totk_cfg("TOTK_SORA_MAGIC2_TEST") : "");
}
#endif  // SORA_MG2_HOST
