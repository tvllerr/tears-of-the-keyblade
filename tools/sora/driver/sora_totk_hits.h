// Sora in TotK (Tears of the Keyblade), step 9: the Keyblade's hits on TotK's enemies (fills the combo's
// sora_totk_hit hook, sora_totk_combo.h). Included once by sora_totk.c after sora_totk_combo.h. Game thread only (the
// world calls are, runtime/sora_world.h).
//
// Ported by copy from Sora in BotW (D:/SoraBotW/src/sw-a41 @ e9252784, same names):
//   runtime/sora.c blade_world (:928, the blade at motion time t -> world, with s247's slerp of the tip),
//   sweep_hits_rh (:970, the quad prev -> now of grip / tip sampled 4 x 5 vs the enemy's cylinder), enemy_body (:1011,
//   big bodies by actor-name prefix), blade_hits_one (:1896: the window loop, one hit per (swing, window, enemy), the
//   8 m / 5 m + body pre-checks, the Kingdom Key = kbreach mode 1's "bake's own Keyblade" = sweep_hits_rh exactly).
//   runtime/sora_levels.h sl_kh_apply (:1544, KH2 FM's damage function re:0x3C12F0), sl_hit (:1569), sl_credit
//   (:1445: per-enemy KH level / HP% / Cap / Min), sl_life_level (:595) (difficulty: Standard only, no table). The lvpm tables SL_LVPM / SL_LVPM2
//   (KH2's 00battle.bin) are read at start from the installer's bake (s320 kh2free, sora_totk_kh2data.h), not compiled in.
// The rest hooks in here (s324 fixups: today's compiled defaults): the world objects = sora_totk_world.h through g_hit_world
// (s323 worldobj; TOTK_SORA_BRK + _TREE + _LOGCHOP 1 since s324, _BARREL / _SWHIT 0: untested, no save near one), the abilities' finisher boost =
// sora_totk_abil.h g_hit_dmg_hook (TOTK_SORA_ABIL 1), Berserk Charge / Mickey's Strength = g_hit_str_hook (sora_totk_cust.h
// TOTK_SORA_BERSERK 1, sora_totk_mickey.h), Link's TotK weapon = sora_totk_gear.h g_hit_wpn_reach / _dmg (TOTK_SORA_WPN 1),
// each Keyblade's sparks / sounds = sora_totk_kbfx.h (TOTK_SORA_KBFX 1), the Sealing Blade beam = sora_totk_kbbeam.h
// g_hit_win_hook. (s323 wall: wall_hides + repel_try = sora_totk_repel.h through g_hit_wall_hides / g_hit_repel below; the
// finishers' root yaw = sora_totk_kbspan.h rootyaw_at.)
//
// KH2 damage (VERIFIED formula, BotW s109 recon/S109_HELPER_KH2DMG.md):
//   S = Sora's Strength + the Keyblade's = LV 1's 2 (SL_LV[0]) + Kingdom Key 3 (sora_kb.h) = 5
//   V = S - Def (lvpm[level].Defense), clamped to [max(1, Min), Cap] (Cap / Min = enmp value x KH HP / 10000, ceil)
//   KH dmg = ceil(Power x V / 100) (Power = the hit window's, A300 100, A302 65 / 33, A304 200), x difficulty dealt
//   (Standard 100 %), KH HP = ceil(hp% x lvpm[level].hp_mul / 100)
// TotK scaling = BotW's for its enemies: TotK life = round(KH dmg / KH HP x the enemy's TotK max life), at least 1. So a
// hit takes the same SHARE of the enemy's life it takes in KH2, whatever TotK's own numbers are (Keese 1, Soldier
// Construct I 15, Bokoblin 13 ...).
// Enemy level / HP%: (s323 worldlv, default ON = LoK) the installer's TotK enemy table + KH2 boss rows (TOTK_SORA_ENEMY_TAB 1)
// and the world level from TotK's story (TOTK_SORA_WORLDLV_STORY 1), sora_totk_worldlv.h. With the table off (or a name not
// in it, GUESS as BotW): HP% 100, Cap 10000, Min 500 (KH2's normal-enemy row pattern), KH level from its max life
// (sl_life_level: 1 + 7.2 ln(life)). The paragraph below is the s319 rule the keys fall back to with both off.
// The level the damage uses = BotW's default "world level" rule (sl_worldlv 1, user-picked s110: normal enemies use
// the world's KH2 level): TotK world level 1 = GUESS mirror of BotW's "no paraglider yet = 1, the KH2 prologue" (the
// Great Sky Island start). TOTK_SORA_WORLDLV=<1..99> sets it, 0 = each enemy's own level from its life (BotW worldlv 0).
// Result at world level 1 (Def 2, KH HP 20, V 3): A300 3 KH -> 15 x 3/20 = 2 life of a Soldier Construct I (15),
// A302 2 + 1, A304 6 -> 5 (lroundf 4.5), so one full combo = 10, a Construct dies in the second combo; a Keese (1) dies
// to any hit. At its own level (worldlv 0: LV 20 for 15 life, Def 11, KH HP 51) every hit would be 1, finisher 2.
//
// Kills: sora_totk_damage returning 0 = Sora's kill (counted). The game kills an enemy at life 0 by itself (worldapi:
// a near Keese did); the driver watches each kill and logs when the actor leaves the world, or that it still stands at
// life 0 after 3 s (lead, NOT used: the game's death request main+0x1b4b738 cause 16, sloppinheimer fork fact).
//
// Settings (sora_totk_cfg: env, else totk.ini): TOTK_SORA_HITS_ON=0 (no hits: the step 8 stub, 0 hits),
// TOTK_SORA_WORLDLV=<n>, TOTK_SORA_HIT_R / _H / _PAD (the enemy cylinder, metres: BotW's 0.5 / 1.6 / 0.3),
// TOTK_SORA_SWEEP_LOG=1 (a sweep line per near enemy per window; was TOTK_SORA_HIT_LOG, which is now only the exe's
// after-hit log, runtime/sora_hit_win.c: s320 rev3 N6), TOTK_SORA_HITS_NAV=1 (test aid: twice a second, Link,
// the camera's heading and the nearest enemy's bearing, for scripted walks).
#pragma once
#include <math.h>
#include <stdint.h>
#include <string.h>

// ---- the hook for helper `flinch` (the enemy's hit REACTION, research running in s319): called once per hit, right
// after the damage was written. actor + id = the enemy (sora_totk_enemies), dmg = the TotK life taken, dir = unit
// vector Sora -> enemy on the ground plane (x, 0, z), kind = the window's KH2 kind (0 normal, 1 ground finisher,
// 2 air finisher), atkp = its KH2 atkp row (reaction / knockback).
// (s319 flinch2) The reaction itself needs no call here: with TOTK_SORA_FLINCH=1 the damage (totk_flinch_damage,
// sora_totk_flinch.h) goes through the game's own damage path, which plays the enemy's own reaction and death.
#include "sora_totk_flinch.h"
static void totk_on_hit(uint64_t actor, uint32_t id, int dmg, const float dir[3], int kind, int atkp) {
    (void)actor, (void)id, (void)dmg, (void)dir, (void)kind, (void)atkp;
    if (g_flinch.on > 0 && g_flinch.sent && g_flinch.sent <= 3) LOG("flinch: hit %u sent through the game's damage path", g_flinch.sent);
}

// ---- KH2 tables: SL_LVPM / SL_LVPM2 (KH2 lvpm, 00battle.bin) are READ AT START from the installer's bake of the
// player's own KH2 (s320 kh2free, sora_totk_kh2data.h: sora-data/levels/kh2_sora_levels.json); nothing of KH2 compiled in.
// Without that file sl_hit takes the made-up fallback below (no KH2 formula: it needs lvpm).
#include "sora_totk_kh2data.h"
#define SL_SORA_STR ((int)TL_LV[0].str)   // KH2 Sora LV 1 Strength (the read table's LV 1 row; 0 without the file)
#define SL_KEY_STR 3    // Kingdom Key Strength (sora_kb.h KB_TAB, 03system.bin@0x13ED4, VERIFIED)
#define SL_NOTAB_PCT 15 // (s320 kh2free) no level table: a power-100 hit takes this % of the enemy's max life (made up, not KH2)
// (s320 kh2free) KH2's per-difficulty "damage dealt" table is gone: TotK only ever used Standard, whose x1 changes nothing
// ((100 x dmg + 99) / 100 = dmg), so the damage is the same without it.

// (sora_levels.h: the tool's rank < 2 rule, 1 + 7.2 ln(life), names not in a table; s321 share3: LoK's sora_levels_core.h)
static int sl_life_level(int32_t life) { return slc_life_level(life); }

// ---- the credit list (sora_levels.h SlCredit / sl_credit, the parts TotK uses)
typedef struct {
    uint64_t actor;
    uint32_t id;
    int32_t max_life;
    uint8_t kh_level;
    uint16_t hp_pct, cap, mind;
    bool used;
    char name[48];
    // (s323 worldlv, sora_totk_worldlv.h with TOTK_SORA_ENEMY_TAB=1; 0 = as before) LoK's table credit: tab = these rule the
    // EXP / kill hooks, named = a table row, pct / flags / exp = LoK SL_ENEMY's, boss = a KH2 boss row (keeps its own level)
    uint8_t tab, named, pct, flags;
    uint16_t exp;
    bool boss;
} SlCredit;
#define SL_NC 32
static SlCredit g_sl[SL_NC];
static int g_sl_next, g_worldlv = 1;
static int g_worldlv_all;   // (s323 worldlv: LoK worldlv 2, boss rows at the world level too)
static void (*g_sl_tab)(SlCredit *c);   // (s323 worldlv: the table's credit, LoK sl_credit; NULL = the life rule below)
static int (*g_sl_enemy_lv)(const SoraTotkEnemy *e);   // (s323 worldlv: sora_totk_def.h's attacker level; NULL = as before)
#if defined(SORA_TOTK_NET) && defined(HPS_PCT_MAX)   // (s326 hpscale: the game's max less the co-op extra this copy added)
#define SL_MAX_BASE(e) hps_life_base(&HPS, (e)->actor, (e)->max_life)
#else
#define SL_MAX_BASE(e) ((e)->max_life)
#endif
static SlCredit *sl_credit(const SoraTotkEnemy *e) {
    for (int i = 0; i < SL_NC; i++)
        if (g_sl[i].used && g_sl[i].actor == e->actor && g_sl[i].id == e->id) {
            if (SL_MAX_BASE(e) > g_sl[i].max_life) g_sl[i].max_life = SL_MAX_BASE(e);
            return &g_sl[i];
        }
    SlCredit *c = &g_sl[g_sl_next];
    g_sl_next = (g_sl_next + 1) % SL_NC;
    memset(c, 0, sizeof *c);
    c->used = true, c->actor = e->actor, c->id = e->id, c->max_life = e->max_life > 0 ? SL_MAX_BASE(e) : e->life;
    snprintf(c->name, sizeof c->name, "%s", e->name);
    // (no TotK table: the life rule and KH2's normal-enemy enmp row for HP% 100, GUESS as BotW's unknown names)
    c->kh_level = (uint8_t)sl_life_level(c->max_life), c->hp_pct = 100;
    c->cap = 10000, c->mind = (uint16_t)((50000 + c->hp_pct / 2) / c->hp_pct);
    if (g_sl_tab) { g_sl_tab(c); return c; }   // (s323 worldlv: TotK's enemy table, LoK sl_credit; logs its own line)
    LOG("levels: %s id %u not in a table: KH LV%d by its life %d, HP%% %u, cap %u, min %u (GUESS); damage at %s", c->name,
        c->id, c->kh_level, c->max_life, c->hp_pct, c->cap, c->mind, g_worldlv > 0 ? "the world level" : "its own level");
    return c;
}
static int sl_dmg_lv(const SlCredit *c) {
    int lv = g_worldlv > 0 && (g_worldlv_all || !c->boss) ? g_worldlv : c->kh_level;   // (s323: LoK's boss rows keep their own)
    return lv < 1 ? 1 : lv > 99 ? 99 : lv;
}
static int sl_kh_hp_of(const SlCredit *c) {
    int hp = (c->hp_pct * SL_LVPM[sl_dmg_lv(c) - 1].hp_mul + 99) / 100;
    return hp < 1 ? 1 : hp;
}
// c's KH dmg for stat S and Power -> TotK life (sora_levels.h sl_kh_apply, same steps; why = log text)
static int sl_kh_apply(const SlCredit *c, int S, int power, char *why, int n) {
    int hp = sl_kh_hp_of(c), def = SL_LVPM2[sl_dmg_lv(c) - 1].def;
    int cap = (int)(((int64_t)c->cap * hp + 9999) / 10000), mn = (int)(((int64_t)c->mind * hp + 9999) / 10000);
    int v = S - def, vraw = v;
    if (v > cap) v = cap;
    if (v < (mn > 1 ? mn : 1)) v = mn > 1 ? mn : 1;
    int dmg = power > 0 ? (power * v + 99) / 100 : 0;
    if (power > 0 && dmg < 1) dmg = 1;
    float raw = (float)dmg / (float)hp * (float)c->max_life;
    int d = raw > 1e6f ? 1000000 : (int)lroundf(raw);
    if (d < 1) d = 1;
    snprintf(why, (size_t)n, "S %d - Def %d = %d -> clamp [%d, %d] = %d x power %d = KH %d of KH HP %d (LV%d %u%%) x max life %d",
             S, def, vraw, mn > 1 ? mn : 1, cap, v, power, dmg, hp, sl_dmg_lv(c), c->hp_pct, c->max_life);
    return d;
}
// (s320 levels, sora_totk_levels.h: Sora's Str from his KH2 level; SL_SORA_STR while TOTK_SORA_LEVELS is off) + the kill credit
static int tl_sora_str(void);
static int kbt_key_str(void);   // (s320 menub, sora_totk_kb.h: the held Keyblade's Str; TOTK_SORA_KB off = SL_KEY_STR)
static bool kbt_reach_hit(const HitWin *win, int blade, const float prev[6], const float now[6], const float pos[3], float br, float bh, float wrad);
static void tl_on_hit(const SoraTotkEnemy *e, int after);
// (s320 menuc, sora_totk_abil.h with TOTK_SORA_ABIL=1: Combo Boost / Air Combo Boost on a finisher, LoK ab_finisher_dmg;
// NULL = the damage as before) kind = the window's atkp Kind (1 ComboFinisher, 2 AirComboFinisher)
static int (*g_hit_dmg_hook)(int kind, int dmg);
// (s321 m1, sora_totk_mickey.h mk_str_delta: Mickey's KH2 Strength minus Sora's while he is out, LoK sl_str_bonus; NULL = 0)
static int (*g_hit_str_hook)(void);
// (s323 worldobj, sora_totk_world.h; NULL = as before) LoK brk_blade / swh_blade / bb_blade / world_blade: the blade vs
// TotK's world objects before the enemies and the wall repel; its hits count as connected
static int (*g_hit_world)(const SoraTotkHit *c, const float prev[6], const float now[6]);
// (s324 hltears, sora_totk_heartless.h with TOTK_SORA_HEARTLESS=1; NULL = as before) LoK hl_blade after the enemy loop: the KH2
// Heartless the blade swept this update (wpn = the TotK weapon's reach is in use); returns how many it hit
static int (*g_hit_extra)(const SoraTotkHit *c, const float prev[6], const float now[6], bool wpn);
// (s320 kbthrow, sora_totk_kbbeam.h) each update of a live window with the blade's segment now and one update before
// (grip xyz, tip xyz, world metres); NULL = nothing (the Sealing Blade beam off)
static void (*g_hit_win_hook)(const SoraTotkHit *c, const float *prev, const float *now);
// (s323 wall, sora_totk_repel.h; NULL = as before) LoK repel_try before the enemy loop (true = the blade met a wall: no
// enemy hits this update) and LoK wall_hides in it (true = the enemy is behind the wall Sora walked into: no hit)
static bool (*g_hit_repel)(const SoraTotkHit *c, const float prev[6], const float now[6]);
static bool (*g_hit_wall_hides)(const SoraTotkEnemy *e);
// (s321 gear, sora_totk_gear.h with TOTK_SORA_WPN=1: Link's TotK weapon in the main hand, LoK sora_wpn.h wpn_reach / wpn_dmg;
// NULL = the Keyblade as before) reach: the segment stretched to the weapon, true = the weapon is in use (the plain sweep,
// LoK kbreach mode 0); dmg: the hit's damage from the weapon's Attack (> 0 = used; the KH2 credit / EXP as usual)
static bool (*g_hit_wpn_reach)(float seg[6]);
static int (*g_hit_wpn_dmg)(int power, char *why, int n);
// one of Sora's blade hits (sora_levels.h sl_hit, khformula 1, lvdmg on): the TotK life it takes
static int sl_hit(const SoraTotkEnemy *e, int power, char *why, int n) {
    SlCredit *c = sl_credit(e);
    if (c->max_life < 1) { snprintf(why, (size_t)n, "no max life: 1"); return 1; }
    if (!kh2data_ensure()) {   // (s320 kh2free: no KH2 level table read: a made-up share, NOT KH2's numbers)
        int d = (int)lroundf((float)power / 100.0f * SL_NOTAB_PCT / 100.0f * (float)c->max_life);
        snprintf(why, (size_t)n, "no KH2 level table: power %d x %d%% of max life %d (fallback)", power, SL_NOTAB_PCT, c->max_life);
        return d < 1 ? 1 : d;
    }
    return sl_kh_apply(c, tl_sora_str() + kbt_key_str() + (g_hit_str_hook ? g_hit_str_hook() : 0), power, why, n);
}

// ---- the blade sweep (sora.c, same names; to_u = KH cm -> TotK metres)
static float g_hit_r = 0.5f, g_hit_h = 1.6f, g_hit_pad = 0.3f;   // (BotW's defaults, metres; TotK: GUESS the same)
static void blade_world(const HitSlot *h, float t, const float feet[3], float face, float to_u, float out[6]) {
    if (t < 0) t = 0;
    if (t > h->nseg - 1) t = (float)(h->nseg - 1);
    int i = (int)t;
    if (i >= h->nseg - 1) i = h->nseg > 1 ? h->nseg - 2 : 0;
    float u = h->nseg > 1 ? t - (float)i : 0, s = sinf(face), c = cosf(face);
    // (s247 bladeslerp, default on in BotW) the tip between two baked frames: the blade's direction turned (slerp) and
    // its length lerped from the lerped grip
    float tipq[3];
    bool sl = false;
    if (h->nseg > 1 && u > 1e-3f) {
        const float *a = h->seg + i * 6, *b = a + 6;
        float da[3] = {a[3] - a[0], a[4] - a[1], a[5] - a[2]}, db[3] = {b[3] - b[0], b[4] - b[1], b[5] - b[2]};
        float la = sqrtf(da[0] * da[0] + da[1] * da[1] + da[2] * da[2]), lb = sqrtf(db[0] * db[0] + db[1] * db[1] + db[2] * db[2]);
        if (la > 1e-4f && lb > 1e-4f) {
            float d = (da[0] * db[0] + da[1] * db[1] + da[2] * db[2]) / (la * lb);
            d = d > 1 ? 1 : d < -1 ? -1 : d;
            float th = acosf(d), sn = sinf(th);
            if (th > 1e-3f && th < 3.0f && sn > 1e-4f) {
                float wa = sinf((1 - u) * th) / sn / la, wb = sinf(u * th) / sn / lb, len = la + (lb - la) * u;
                for (int k = 0; k < 3; k++) tipq[k] = a[k] + (b[k] - a[k]) * u + (da[k] * wa + db[k] * wb) * len;
                sl = true;
            }
        }
    }
    for (int k = 0; k < 2; k++) {
        const float *a = h->seg + i * 6 + k * 3, *b = h->nseg > 1 ? a + 6 : a;
        float q[3] = {a[0] + (b[0] - a[0]) * u, a[1] + (b[1] - a[1]) * u, a[2] + (b[2] - a[2]) * u};
        if (k && sl) q[0] = tipq[0], q[1] = tipq[1], q[2] = tipq[2];
        // (the same RotY(face) as runtime/sora_draw_win.c skin_verts: the blade is where the drawn Keyblade is)
        out[k * 3 + 0] = feet[0] + (c * q[0] + s * q[2]) * to_u;
        out[k * 3 + 1] = feet[1] + q[1] * to_u;
        out[k * 3 + 2] = feet[2] + (-s * q[0] + c * q[2]) * to_u;
    }
}
static float g_sweep_min;   // (log) the closest sample's horizontal distance, last sweep
static bool sweep_hits_rh(const float a[6], const float b[6], const float e[3], float hit_r, float hit_h) {
    float r = hit_r + g_hit_pad;
    g_sweep_min = 1e9f;
    for (int ti = 0; ti < 4; ti++)
        for (int ui = 0; ui < 5; ui++) {
            float t = (float)ti / 3, u = (float)ui / 4, p[3];
            for (int c = 0; c < 3; c++) {
                float pa = a[c] + (a[3 + c] - a[c]) * u, pb = b[c] + (b[3 + c] - b[c]) * u;
                p[c] = pa + (pb - pa) * t;
            }
            float dx = p[0] - e[0], dz = p[2] - e[2], d = sqrtf(dx * dx + dz * dz);
            if (d < g_sweep_min) g_sweep_min = d;
            if (dx * dx + dz * dz <= r * r && p[1] >= e[1] - g_hit_pad && p[1] <= e[1] + hit_h + g_hit_pad) return true;
        }
    return false;
}
// big bodies by name prefix (sora.c enemy_body's BotW table, the families TotK shares; sizes GUESS from BotW's
// models; TotK's Constructs = the default 0.5 x 1.6 m, GUESS; BlockMaster (Flux Construct) GUESS 2.5 x 4)
static void enemy_body(const char *nm, float *r, float *h) {
    *r = g_hit_r, *h = g_hit_h;
    static const struct { const char *pre; float r, h; } BODY[] = {
        {"Enemy_Zonau_BlockMaster", 2.5f, 4.0f},
        {"Enemy_Golem", 1.8f, 4.0f},    // (Stone Talus)
        {"Enemy_Giant", 1.4f, 5.5f},    // (Hinox)
        {"Enemy_Lynel", 0.9f, 2.6f},
        {"Enemy_Moblin", 0.7f, 2.4f},
    };
    for (size_t k = 0; k < sizeof BODY / sizeof *BODY; k++)
        if (!strncmp(nm, BODY[k].pre, strlen(BODY[k].pre))) { *r = BODY[k].r, *h = BODY[k].h; return; }
}

// ---- per-swing state (sora.c S.seg / S.hit_swing / S.hit_win / S.nhit / S.hit_actor)
static struct {
    int hit_swing, nhit;
    uint64_t hit_actor[32];   // (s320 drive: kept for the whole swing, keyed (enemy, window): Valor's two blades overlap)
    uint32_t hit_id[32];
    int hit_win[32];
    float hit_clk[32];   // (s321 forms2, LoK g_hit_clk) the clock of that row's last hit: an Interval re-hit
    unsigned enemies_at;   // sora_totk_updates() of the list below (fetched once per update, at the first live window)
    int n;
    SoraTotkEnemy e[32];
} H = {.hit_swing = -1, .enemies_at = ~0u};
static int g_hits_on = 1, g_hit_log, g_hits_nav;
// (s320 drive, sora_totk_drive.h / _form.h; NULL = nothing) a blade hit landed (atkp row: the Drive gauge, Valor EXP) /
// an enemy died to Sora (KH2 HP % of the credit row, flags 1 boss 2 animal: Drive orbs, Wisdom EXP). With
// TOTK_SORA_LEVELS on, levels.h pays kills at its own credit (g_kill_by_levels: a hit's kill or one seen at life 0 in
// its window); else the lethal hit here, a spell's or a Wisdom shot's does (on_kill_hit).
static void (*g_on_blade_hit)(int atkp);
static void (*g_on_kill)(int pct, int flags);
// (s321 airhold, sora_totk_airhold.h with TOTK_SORA_AIRHOLD=1; NULL = as before) LoK's ah_hit_f54 before a hit's damage:
// react / kb1 / kb2 in = the caller's default row (atkp > 0: LoK's ah_atkp override), the flinch kind to send back; and
// LoK's ah_hit after it (KH2's blow / hop / hit-back on the enemy)
static int (*g_ah_pre)(const SoraTotkEnemy *e, int kind, int atkp, int *react, int *kb1, int *kb2);
static void (*g_ah_post)(const SoraTotkEnemy *e, const float from[3], int react, int kb1, int kb2, const char *what);
static bool g_kill_by_levels;
static unsigned g_hits_n, g_kills_n, g_hits_refused;
static struct { uint64_t actor; uint32_t id; double at; int said; char name[48]; } g_dead[8];   // kills being watched

static void hits_init(void) {
    const char *e;
    if ((e = sora_totk_cfg("TOTK_SORA_HITS_ON")) && *e) g_hits_on = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_WORLDLV")) && *e) g_worldlv = atoi(e);
    if ((e = sora_totk_cfg("TOTK_SORA_HIT_R")) && *e) g_hit_r = (float)atof(e);
    if ((e = sora_totk_cfg("TOTK_SORA_HIT_H")) && *e) g_hit_h = (float)atof(e);
    if ((e = sora_totk_cfg("TOTK_SORA_HIT_PAD")) && *e) g_hit_pad = (float)atof(e);
    if ((e = sora_totk_cfg("TOTK_SORA_SWEEP_LOG")) && *e) g_hit_log = *e == '1';
    if ((e = sora_totk_cfg("TOTK_SORA_HITS_NAV")) && *e) g_hits_nav = *e == '1';
    if (g_worldlv > 99) g_worldlv = 99;
    if (!kh2data_ensure())   // (s320 kh2free: the lvpm table is read from the bake; without it no KH2 formula)
        LOG("hits %s: KH2 blade sweep vs enemy cylinder r %.2f h %.2f pad %.2f m; damage = FALLBACK %d%% of max life x power "
            "(no KH2 level table: %s: %s; TOTK_SORA_LEVELS_FILE); reaction: TOTK_SORA_FLINCH (sora_totk_flinch.h)",
            g_hits_on ? "on" : "OFF (TOTK_SORA_HITS_ON=0)", g_hit_r, g_hit_h, g_hit_pad, SL_NOTAB_PCT, g_kh2d.path, g_kh2d.why);
    else
    LOG("hits %s: KH2 blade sweep vs enemy cylinder r %.2f h %.2f pad %.2f m; damage = KH2 formula, Sora LV 1 Str %d + Kingdom Key %d, "
        "%s %d (GUESS), difficulty Standard; reaction: TOTK_SORA_FLINCH (sora_totk_flinch.h)", g_hits_on ? "on" : "OFF (TOTK_SORA_HITS_ON=0)", g_hit_r, g_hit_h,
        g_hit_pad, SL_SORA_STR, SL_KEY_STR, g_worldlv > 0 ? "world level" : "each enemy's level from its life, worldlv", g_worldlv);
}

static void on_kill_hit(const SoraTotkEnemy *e) {   // (s320 drive) a kill with levels off: LoK sl_kill's Drive / Wisdom part
    const SlCredit *c = sl_credit(e);   // (s323 worldlv: the table's pct / flags, LoK sl_kill's dg_kill(pct, flags))
    if (g_on_kill && !g_kill_by_levels) g_on_kill(c->tab ? c->pct : c->hp_pct, c->tab ? c->flags : 0);
}
static void kill_watch(const SoraTotkEnemy *e) {
    for (int i = 0; i < 8; i++)
        if (!g_dead[i].actor) {
            g_dead[i].actor = e->actor, g_dead[i].id = e->id, g_dead[i].at = sora_totk_world_s(), g_dead[i].said = 0;
            snprintf(g_dead[i].name, sizeof g_dead[i].name, "%s", e->name);
            return;
        }
}
// every update: the kills' fate (left the world / dying = refused by the world API; or still standing at 0)
static void hits_tick(void) {
    hr_tick();   // (s322 hitreact: TOTK_SORA_HR_LOG's per-hit reaction watch; off = returns at once)
    me_tick();   // (s322 magicelem: TOTK_SORA_ME_LOG's element-hit watch; off = returns at once)
    double t = sora_totk_world_s();
    for (int i = 0; i < 8; i++) {
        if (!g_dead[i].actor) continue;
        int32_t life = -1, mx = -1;
        int r = sora_totk_enemy_life(g_dead[i].actor, g_dead[i].id, &life, &mx);
        if (r < 0) {
            LOG("kill: %s id %u left the world / is dying %.2f s after Sora's last hit (the game's own death)", g_dead[i].name,
                g_dead[i].id, t - g_dead[i].at);
            g_dead[i].actor = 0;
        } else if (life > 0 && (!g_flinch.sent || t - g_dead[i].at > 0.25)) {   // (flinch2: a queued hit lands a frame later)
            LOG("kill: %s id %u is back at life %d / %d %.2f s later (healed?)", g_dead[i].name, g_dead[i].id, life, mx, t - g_dead[i].at);
            g_dead[i].actor = 0;
        } else if (t - g_dead[i].at > 3.0 && !g_dead[i].said) {
            g_dead[i].said = 1;
            LOG("kill: %s id %u still in the world at life 0 after 3 s: the game did not kill it (lead, not used: death request "
                "main+0x1b4b738 cause 16)", g_dead[i].name, g_dead[i].id);
        } else if (t - g_dead[i].at > 20.0) {
            g_dead[i].actor = 0;   // (stop watching)
        }
    }
}

// test aid (TOTK_SORA_HITS_NAV=1): where the nearest enemy is from Link, relative to the camera's heading (degrees,
// + = to the right of the camera's forward GUESS sign), for walking Link there with a scripted stick
__declspec(dllimport) int sora_totk_camera(double eye[3], double target[3], float *fovy);
static void hits_nav(const float feet[3]) {
    static double next;
    double t = sora_totk_world_s();
    if (!g_hits_nav || t < next) return;
    next = t + 0.5;
    SoraTotkEnemy e[4];
    int n = sora_totk_enemies(e, 4, 0);
    double eye[3], tg[3];
    float fov;
    int cam = sora_totk_camera(eye, tg, &fov);
    float cy = cam ? (float)atan2(tg[0] - eye[0], tg[2] - eye[2]) : 0;
    char out[400];
    int k = snprintf(out, sizeof out, "nav %.2f s: Link %.2f %.2f %.2f face %.0f deg, camera heading %.1f deg%s", t, feet[0], feet[1],
                     feet[2], S.face * 57.2958f, cy * 57.2958f, cam ? "" : " (no camera)");
    for (int i = 0; i < n && i < 3 && k < (int)sizeof out - 80; i++) {
        float b = (float)atan2(e[i].pos[0] - feet[0], e[i].pos[2] - feet[2]), rel = (b - cy) * 57.2958f;
        while (rel > 180) rel -= 360;
        while (rel < -180) rel += 360;
        k += snprintf(out + k, sizeof out - (size_t)k, "; %s at %.1f %.1f %.1f, %.1f m, bearing %.1f, rel camera %.1f, life %d/%d",
                      e[i].name, e[i].pos[0], e[i].pos[1], e[i].pos[2], e[i].dist, b * 57.2958f, rel, e[i].life, e[i].max_life);
    }
    LOG("%s", out);
}

// The step 9 hook (sora_totk_combo.h hit_windows calls it each update a window of the playing swing is live): the
// enemies the blade swept this update take KH2's damage, one hit per (swing, window, enemy) as sora.c blade_hits_one.
// Returns how many it hit (> 0 = "connected" for the combo gate).
static int sora_totk_hit(const SoraTotkHit *c) {
    if (!g_hits_on || !c->h || !c->h->nseg) return 0;
    float now[6], prev[6];
    blade_world(c->h, c->clock, c->feet, c->face + rootyaw_at(c->clock), KH_SCALE, now);   // (s323 wall: LoK s247 rootyaw, the finisher's spin as the draw)
    // (sora.c keeps last update's segment in S.seg; here the same blade at last update's clock, with this update's
    // feet + facing: GUESS, the same while Sora stands in a swing, which TotK's stick block makes the rule)
    blade_world(c->h, c->clock_old, c->feet, c->face + rootyaw_at(c->clock_old), KH_SCALE, prev);
    if (g_hit_win_hook) g_hit_win_hook(c, prev, now);   // (s320 kbthrow: the Sealing Blade beam, sora_totk_kbbeam.h)
    bool wpn = c->window < 32 && g_hit_wpn_reach && g_hit_wpn_reach(now) && g_hit_wpn_reach(prev);   // (s321 gear: the TotK weapon's reach)
    if (H.hit_swing != c->swing) H.hit_swing = c->swing, H.nhit = 0;
    int whits = g_hit_world ? g_hit_world(c, prev, now) : 0;   // (s323 worldobj: LoK's boxes / switches / barrels / trees first)
    unsigned up = sora_totk_updates();
    if (H.enemies_at != up) H.enemies_at = up, H.n = sora_totk_enemies(H.e, 32, 12.0f);
    if (g_hit_repel && g_hit_repel(c, prev, now)) return 0;   // (s323 wall: LoK repel_try, after the enemy list: the blade met the wall first)
    const HitWin *win = c->win;
    float wrad = win->pad[0] * 2.0f * KH_SCALE;   // (s89 anti: a bodyhits window's shape radius, 2 cm units; 0 for Sora's)
    int hits = whits;
    for (int i = 0; i < H.n; i++) {
        SoraTotkEnemy *e = &H.e[i];
        if (e->life <= 0) continue;
        int k = 0;
        while (k < H.nhit && !(H.hit_actor[k] == e->actor && H.hit_id[k] == e->id && H.hit_win[k] == c->window)) k++;
        // (s321 forms2, LoK blade_hits_one s89 anti / s92 ffin) a window with an atkp Interval (the bake's pad[1], KH frames:
        // Final's _s92 hits, Limit's) hits the same enemy again every Interval frames; without it once per (swing, window)
        bool rehit = k < H.nhit && win->pad[1] && c->clock - H.hit_clk[k] >= win->pad[1];
        if (k < H.nhit && !rehit) continue;   // (already hit by this window of this swing)
        float hx = e->pos[0] - c->feet[0], hz = e->pos[2] - c->feet[2];
        if (hx * hx + hz * hz > (8 + wrad) * (8 + wrad)) continue;
        float br, bh;
        enemy_body(e->name, &br, &bh);
        if (sqrtf(hx * hx + hz * hz) > 5.0f + br - g_hit_r + wrad) continue;
        if (g_hit_wall_hides && g_hit_wall_hides(e)) continue;   // (s323 wall: LoK wall_hides)
        float wep[3] = {e->pos[0], e->pos[1] - wrad, e->pos[2]};
        bool hit = wpn ? sweep_hits_rh(prev, now, wep, br + wrad, bh + 2 * wrad) :   // (s321 gear: the TotK weapon, LoK kbreach mode 0)
                         kbt_reach_hit(win, c->window >= 32, prev, now, e->pos, br, bh, wrad);   // (s320 menub: off / Kingdom Key = sweep_hits_rh as before; s320 drive2: window >= 32 = Valor's left blade, its own Keyblade)
        if (g_hit_log && hx * hx + hz * hz < 25)
            LOG("sweep slot %d win %d clock %.1f: %s id %u at %.2f %.2f %.2f, %.2f m from Sora, closest blade sample %.2f m; "
                "grip %.2f %.2f %.2f tip %.2f %.2f %.2f%s", c->slot, c->window, c->clock, e->name, e->id, e->pos[0], e->pos[1],
                e->pos[2], sqrtf(hx * hx + hz * hz), g_sweep_min, now[0], now[1], now[2], now[3], now[4], now[5], hit ? " HIT" : "");
        if (!hit) continue;
        if (rehit) H.hit_clk[k] = c->clock;
        else if (H.nhit < 32) H.hit_actor[H.nhit] = e->actor, H.hit_id[H.nhit] = e->id, H.hit_win[H.nhit] = c->window, H.hit_clk[H.nhit] = c->clock, H.nhit++;
        char why[200];
        int dmg = sl_hit(e, win->power, why, (int)sizeof why);
        if (wpn && g_hit_wpn_dmg) { int wd = g_hit_wpn_dmg(win->power, why, (int)sizeof why); if (wd > 0) dmg = wd; }   // (s321 gear: LoK sl_dmg_force)
        if (g_hit_dmg_hook) dmg = g_hit_dmg_hook(win->kind, dmg);   // (s320 menuc: the abilities' finisher boost)
        int react = win->reaction, kb1 = 0x7fff, kb2 = 0, hkind = win->kind;   // (s321 airhold: LoK blade_hits_one's row)
        if (g_ah_pre) hkind = g_ah_pre(e, hkind, win->atkp, &react, &kb1, &kb2);
        int before = e->life, after = totk_flinch_damage(e, dmg, hx, hz, hkind);   // (flinch2: off = sora_totk_damage)
        if (after < 0) {
            g_hits_refused++;
            LOG("HIT %s id %u refused by the world API (gone this update): no damage", e->name, e->id);
            continue;
        }
        e->life = after;
        g_hits_n++, hits++;
        if (g_ah_post) g_ah_post(e, c->feet, react, kb1, kb2, "blade");   // (s321 airhold: LoK ah_hit)
        float d = sqrtf(hx * hx + hz * hz), dir[3] = {d > 1e-4f ? hx / d : sinf(c->face), 0, d > 1e-4f ? hz / d : cosf(c->face)};
        LOG("HIT %s id %u: life %d -> %d (damage %d) by A%d (combo step %d%s, swing %d) window %d (KH2 frames %d-%d, atkp %d "
            "power %d kind %d) at clock %.1f, %.2f m; %s", e->name, e->id, before, after, dmg, atk_name(c->motion), c->d74,
            c->d75 > 1 ? " finisher" : "", c->swing, c->window, win->start, win->end, win->atkp, win->power, win->kind, c->clock, d, why);
        if (after == 0) {
            g_kills_n++;
            LOG("KILL %s id %u by A%d (kills %u)", e->name, e->id, atk_name(c->motion), g_kills_n);
            kill_watch(e);
        }
        if (g_on_blade_hit) g_on_blade_hit(win->atkp);   // (s320 drive: LoK's order, vl_hit + dg_hit after the damage)
        tl_on_hit(e, after);   // (s320 levels: the kill credit / EXP)
        if (after == 0) on_kill_hit(e);
        // (s319 fx) KH2's spark at the blade's tip, as Sora in BotW's sora.c blade_hits_one: "hit_finish" for a finisher window
        // (s321 kbfx: the blade's own Keyblade's spark + its hit sound, LoK kbfx_name + kbse_hit; window >= 32 = the 2nd blade)
        if (g_kbfx_hit) g_kbfx_hit(now + 3, e->pos, win->kind, win->atkp, c->window >= 32);
        else sora_fx_hit(now + 3, win->kind != 0);
        totk_on_hit(e->actor, e->id, dmg, dir, win->kind, win->atkp);   // (helper flinch: the reaction)
    }
    if (g_hit_extra) hits += g_hit_extra(c, prev, now, wpn);   // (s324 hltears: LoK hl_blade, the KH2 Heartless' bodies)
    return hits;
}
