// Sora in TotK (Tears of the Keyblade), s321 helper `airhold` (LOKPLAN job C3, D:/SoraBotW/recon/s321/S321_HELPER_AIRHOLD.md):
// KH2's blow / air-hop / grounded hit-back reactions on TotK's enemies, ported from Legend of Kairi's
// D:/SoraBotW/src/sw-a41/runtime/sora_airhold.h (s55..s81, same names, same numbers). Included once by sora_totk.c after
// sora_totk_form.h. Game thread only (the driver frame).
//
// KH2 (VERIFIED in LoK, S55_HELPER_AIRHOLD.md 1): re:0x3D2FE0 maps the atkp EnemyReaction through re:0x3CE980 to a class;
//   class 3 on an AIRBORNE target = air flinch + re:0x3D4800: a 50 cm jump start from where it is, at strength x 0.048
//   cm/frame along the hit (strength = KnockbackStrength1, 0x7FFF = sstm HitBackSmall 200); class 3 on the GROUND =
//   flinch + re:0x3D4960 hit-back (strength x 0.1 cm/frame, x 0.9 per frame); class 4 = BLOW: rise = KnockbackStrength1,
//   horizontal = KnockbackStrength2 (both 0: sstm BlowUp 24 / BlowSpeed 40), then ACTION 4 physics re:0x422780 (per
//   2-frame step: horizontal x0.8 down to 10 %, rise x0.8, +g, fall capped at 16 cm/frame) until it lands.
//   Thunder Lv1 = atkp 250 (4, 30, 0): straight up ~1.9 m (+ LoK's 30 KH frame hang at the top, user s60b).
// LoK moved the enemy on that curve with a velocity servo: every frame v = (curve point - where it is) / dt, written
// through BotW's RigidBody::setLinearVelocity on the ragdoll bodies, or (standing enemies, LoK's default for small ones)
// through the exe's controller lift linkpos_enemy_vel (the character controller's velocity, the game's gravity replaced;
// Havok still collides). The BotW damage type sent with such a hit was Shock (f54 7: an upright stagger, no ragdoll).
// Tears (this file + runtime/sora_ebody_win.c, looked up by name: an older exe = no air reactions, logged):
//   - the controller lift = sora_totk_enemy_vel (the enemy's Cct velocity step, the same step Link's KH2 movement uses);
//     an enemy with no Cct takes setLinearVelocity on its main body (sora_totk_body_vel, LoK's ragdoll path).
//   - LoK's f54 choice -> the Tears flinch's hit kind (sora_totk_flinch.h: kind 0 = intensity 1 Weak, the small hit
//     reaction verb 0x97; 1 / 2 = Strong). Where LoK sent Shock (7) we send kind 0 (GUESS: the closest upright reaction
//     with the least TotK knockback; Strong would push / ragdoll it against the lift). Where LoK raised the hit to BlownOff
//     (0x14: a held enemy LoK could not lift by its controller) Tears keeps the caller's kind (GUESS: no ragdoll path).
//   - LoK's floor ray (linkpos_raycast) = sora_totk_raycast (s321 rollfix); the enemy list = sora_totk_enemies.
//   - ah_small: LoK's levels table (KH2 HP% <= ahsize 100 lifted, bosses never, an enemy the table does not know =
//     lifted). Tears has no table (every credit row is HP% 100, GUESS): the families TotK shares with BotW take LoK's
//     table numbers by name prefix (AH_SIZE below), TotK's bosses (S320_HELPER_RECON2.md boss list) never, any other
//     name = lifted (LoK's unknown-name rule). GUESS: TotK names = BotW names for the shared families.
// Not in Tears (LoK parts with no Tears side): BotW's ragdoll blend states (ahfull / ahang / the death-ragdoll zeroing:
//   no ragdoll read in Tears, every enemy counts as "no ragdoll"; a killed enemy is let go at once and dropped after 10
//   frames, LoK's "no death ragdoll" branch), the exe knobs ahreq / ahsnap / ahrbreq (BotW exe fixes), co-op netreact.
//
// Settings (sora_totk_cfg: env, else totk.ini): TOTK_SORA_AIRHOLD=1 (LoK's key `ah`; default 1 = ON since s321; 0 = OFF: the hit kinds and
// calls are exactly the driver before it, no enemy is moved), and LoK's live keys as start settings TOTK_SORA_<KEY> with
// LoK's names and defaults: AHLOG 0/1/2, AHHOP, AHBLOW, AHHOPH (cm), AHTHR (cm/frame), AHVMAX (m/s), AHAIR (cm), AHCC,
// AHSIZE, AHHGAIN, AHCCHIT, AHDEAD, AHTHHOLD (KH frames), AHFORMRISE (%), AHCCHELD, AHFRZ, AHGFL, AHGF54, AHSLV, AHSRAY,
// AHSLIDE. (AHCCHELD / AHGF54 > 0 = "send the plain kind" as LoK's 7; 0 = LoK's "keep BotW's".)
// Log: "[airhold] <actor> <what>: blow rise .. / hop .. / slide ..", "[airhold] <actor> blow t ..: at x y z target ..",
// "[airhold] <actor> blow end: <why>" (LoK's [sora-ah] lines).
// Host test: tools/sora/driver/airhold_test.c (SORA_AH_HOST: the pure part only).
#pragma once
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// ---- KH2's numbers (LoK sora_airhold.h, same names and values)
#define AH_MAX 8
#define AH_STEP 2.0f                      // KH2 ACTION physics sub-step, frames (re:0x3B89A0)
#define AH_BLOW_BRAKE 0.8f                // 03system 0x183B4 / 0x183BC (BlowBrakeXZ / BlowBrakeUp)
#define AH_BLOW_MIN 0.1f                  // 0x183B8 BlowMinXZ
#define AH_BLOW_UP 24.0f                  // 0x183C0 sstm BlowUp (both atkp strengths 0)
#define AH_BLOW_SPEED 40.0f               // 0x183C4 sstm BlowSpeed
#define AH_HIT_BACK_SMALL 200.0f          // 0x183D0 (KnockbackStrength1 0x7FFF on a class-3 hit)
#define AH_HOP_SPEED 0.048f               // 0x183D4 HitBackToJump: hop speed = strength x this
#define AH_AIR_BRAKE 0.95f                // ACTION_JUMP horizontal brake with no intent, per physics step (re:0x3B7AD0)
#define AH_PUSH_SPEED 0.1f                // re:0x3D4960 grounded hit-back: speed = strength x 0.1 cm/frame
#define AH_PUSH_BRAKE 0.9f                //   x 0.9 per KH frame (A300 kb 125: 12.5 cm/frame, ~1.2 m in all)
#define AH_PUSH_END 0.5f                  //   cm/frame: the slide ends below this (GUESS: ~30 KH frames for 125)
#define AH_LAND_GOT 0.5f                  // (LoK sora.c LAND_GOT) a fall that moved less than this part of its request: landed

enum { AH_FREE, AH_BLOW, AH_HOP, AH_SLIDE };
typedef struct {
    uint64_t actor;
    uint32_t id;
    int kind, frames, still, norag, stuck;
    float t;               // KH frames on the curve
    float base[3];         // world m: where the curve started (its feet)
    float dir[2];          // push direction (x, z), unit
    float cx, cy;          // curve offset so far, cm (along dir, up)
    float h, vy, hmin;     // BLOW state (cm/frame; vy KH-style: down positive)
    float jh, apex, hv;    // HOP: height, apex time, horizontal speed
    float last_y, last_req;
    bool cc;               // lifted through sora_totk_enemy_vel this frame (LoK: linkpos_enemy_vel)
    bool body;             // (Tears) driven by setLinearVelocity on its main body (no Cct: LoK's ragdoll path)
    int frozen;            // frames the controller-lifted enemy did not move although the curve asked
    int dead_wait;         // frames since the kill
    float hold;            // KH frames left to hang at the BLOW's apex (Thunder)
    float ymin, ymax;      // (Tears log) the lowest / highest y seen while held
    const char *what;
} AhEnt;

static int g_ah_cchit = 2, g_ah_dead = 1;
static float g_ah_th_hold = 30.0f;
static int g_ah_form_rise = 94;
static AhEnt g_ah[AH_MAX];
static int g_ah_on = -1, g_ah_log = 1, g_ah_hop = 1, g_ah_blow = 1;
static float g_ah_hop_h = 50.0f, g_ah_thunder_rise = 30.0f, g_ah_vmax = 40.0f, g_ah_air_cm = 40.0f;
static int g_ah_cc = 1, g_ah_size = 100, g_ah_ccheld = 7, g_ah_frz = 4;
static float g_ah_hgain = 100.0f;
static int g_ah_gfl = 1, g_ah_gf54 = 7, g_ah_slv = 100, g_ah_sray = 1, g_ah_slide = 1;
static uint64_t g_ah_calls, g_ah_fail;

// re:0x3CE980 (LoK net_react_class, VERIFIED decompile airhold_kh2a.c): atkp EnemyReaction -> reaction class
static int ah_class(int r) {
    switch (r & 0xff) {
    case 1: case 0xc: return 1;
    case 3: case 6: case 8: case 10: case 0xd: case 0x10: case 0x12: return 3;
    case 4: case 7: case 9: case 0xb: case 0xf: case 0x11: return 4;
    default: return r & 0xff;
    }
}

// Sora's atkp rows that take KH2's reaction override (LoK AH_ATKP's 204 atkp ids, sw-a41 runtime/sora_airhold.h, same order).
// (s321 s1, Q-C ruling "everything from KH2's data files is baked") the row VALUES (EnemyReaction, KnockbackStrength1 / 2,
// 00battle.bin atkp) are no longer compiled in: ah_rows_load reads them from the bake's params/atkp.json (the first row of
// each Id, LoK's table order). Host differential s321 s1: all 204 rows from D:/SoraBotW/data/params/atkp.json = the old
// compiled table (sb/s321/s1/ah_diff.c). Which ids LoK overrides is LoK's choice (structural), so the id list stays.
static const uint16_t AH_ATKP_ID[] = {
    126, 127, 128, 147, 130, 129, 131, 132, 133, 134, 170, 890, 1007, 1898, 1899, 968, 975, 876, 1896, 1897, 1582, 1583,
    909, 1131, 963, 967, 915, 916, 917, 927, 1882, 171, 172, 175, 176, 177, 178, 179, 180, 187, 189, 190, 191, 192, 197,
    198, 199, 200, 201, 202, 203, 204, 227, 228, 237, 238, 526, 527, 528, 529, 1857, 1858, 1859, 1860, 1861, 1862, 1866,
    1867, 1870, 1871, 1872, 1877, 1878, 1879, 1883, 1884, 1885, 1886, 1887, 1888, 1889, 1890, 1891, 1892, 1893, 1894, 1895,
    1059, 1060, 1061, 1062, 1063, 1065, 1066, 1076, 1077, 1078, 1096, 1097, 1098, 1099, 1100, 1101, 1252, 1254, 1255, 1256,
    1257, 1356, 1366, 1368, 1369, 1370, 1390, 1391, 1392, 1393, 1394, 1395, 1396, 1397, 1398, 1399, 1400, 1401, 1402, 1403,
    1404, 1405, 1406, 1407, 1408, 1409, 1410, 1411, 1412, 1413, 1414, 1415, 1416, 1417, 1418, 1419, 1420, 1421, 1422, 1423,
    1424, 1425, 1426, 1427, 1457, 1458, 1281, 1282, 1428, 1429, 1607, 1608, 30, 31, 1456, 1737, 456, 457, 458, 459, 460,
    474, 475, 476, 477, 478, 479, 480, 530, 531, 532, 533, 534, 538, 542, 543, 544, 545, 546, 547, 548, 549, 550, 551, 552,
    553, 554, 555, 556, 1901, 1903, 125, 911, 912, 854, 1581, 1869,
};
#define AH_NATKP (sizeof AH_ATKP_ID / sizeof *AH_ATKP_ID)
static struct { int16_t react, kb1, kb2; bool ok; } g_ah_row[sizeof AH_ATKP_ID / sizeof *AH_ATKP_ID];
static int g_ah_rows;   // rows read (0 = no atkp.json: no override, the caller's values as an id with no row)
// the rows from atkp.json (sora_totk_params.h PjTab: Id / EnemyReaction / KnockbackStrength1 / 2); the count read, < 0 = bad table
static int ah_rows_from(const PjTab *t) {
    int ci = pj_col(t, "Id"), cr = pj_col(t, "EnemyReaction"), c1 = pj_col(t, "KnockbackStrength1"), c2 = pj_col(t, "KnockbackStrength2");
    g_ah_rows = 0;
    memset(g_ah_row, 0, sizeof g_ah_row);
    if (ci < 0 || cr < 0 || c1 < 0 || c2 < 0) return -1;
    for (size_t i = 0; i < AH_NATKP; i++) {
        int r = pj_find(t, ci, AH_ATKP_ID[i], -1, 0, 0);
        if (r < 0) continue;
        double v[3] = {pj_at(t, r, cr), pj_at(t, r, c1), pj_at(t, r, c2)};
        if (isnan(v[0]) || isnan(v[1]) || isnan(v[2])) continue;
        g_ah_row[i].react = (int16_t)v[0], g_ah_row[i].kb1 = (int16_t)v[1], g_ah_row[i].kb2 = (int16_t)v[2], g_ah_row[i].ok = true;
        g_ah_rows++;
    }
    return g_ah_rows;
}
static bool ah_atkp(int atkp, int *react, int *kb1, int *kb2) {
    for (size_t i = 0; i < AH_NATKP; i++)
        if (AH_ATKP_ID[i] == atkp) {
            if (!g_ah_row[i].ok) return false;
            *react = g_ah_row[i].react, *kb1 = g_ah_row[i].kb1, *kb2 = g_ah_row[i].kb2;
            return true;
        }
    return false;
}

// LoK's levels-table sizes for the families Tears shares with BotW (sw-a41 runtime/sora_levels.h SL rows: the KH2 HP %
// column; flags 1 = boss). Longest prefix wins. GUESS: Tears uses these names for them. TotK's bosses from
// S320_HELPER_RECON2.md's boss list. Anything else = not in a table (LoK: lifted).
static const struct { const char *pre; int pct, flags; } AH_SIZE[] = {
    {"Enemy_Bokoblin", 100, 0}, {"Enemy_Bokoblin_Bone_Junior", 50, 0},
    {"Enemy_Chuchu", 100, 0}, {"Enemy_Chuchu_Junior", 50, 0}, {"Enemy_Chuchu_Fire_Junior", 50, 0},
    {"Enemy_Chuchu_Ice_Junior", 50, 0}, {"Enemy_Chuchu_Electric_Junior", 50, 0},
    {"Enemy_Keese", 50, 0}, {"Enemy_Octarock", 100, 0}, {"Enemy_AirOctarock", 50, 0},
    {"Enemy_Moriblin", 150, 0}, {"Enemy_Moriblin_Bone_Junior", 50, 0}, {"Enemy_Lizalfos", 150, 0},
    {"Enemy_Wizzrobe", 150, 0}, {"Enemy_Assassin", 150, 0},
    {"Enemy_Lynel", 200, 0}, {"Enemy_Giant", 200, 0}, {"Enemy_Golem", 200, 0}, {"Enemy_Golem_Little", 100, 0},
    {"Enemy_Drake", 0, 1}, {"Enemy_Mogurudo", 0, 1}, {"Enemy_Zonau_BlockMaster", 0, 1}, {"Enemy_DungeonBoss", 0, 1},
    {"Enemy_Ganondorf", 0, 1}, {"Enemy_Dragon_Darkness", 0, 1}, {"Enemy_PhantomGanon", 0, 1},
};
// 1 = in the table (*pct, *flags set), 0 = not
static int ah_size_of(const char *name, int *pct, int *flags) {
    size_t best = 0;
    for (size_t i = 0; i < sizeof AH_SIZE / sizeof *AH_SIZE; i++) {
        size_t l = strlen(AH_SIZE[i].pre);
        if (l > best && !strncmp(name, AH_SIZE[i].pre, l)) best = l, *pct = AH_SIZE[i].pct, *flags = AH_SIZE[i].flags;
    }
    return best > 0;
}
// LoK ah_small: a KH2 blow takes only on a small / medium enemy (HP% <= ahsize), never a boss; an unknown name = lifted
static bool ah_small_name(const char *name) {
    int pct = 0, flags = 0;
    if (!ah_size_of(name, &pct, &flags)) return true;
    return !(flags & 1) && pct && pct <= g_ah_size;
}

// LoK sora.c spell_hit's airhold rows (S55_HELPER_AIRHOLD.md 1.2): Thunder 250 = blow (30 x the tier's kb / 30, 0), its
// finisher = react 7 with 1.5 x the rise; Fire's ticks = blow (6, 0), its last hit (power >= 150) react 3; Blizzard react 3,
// strength 50. SP_THU_KB = LoK s87c (Lv2 / Lv3 kb 36 / 42 of 30). kind: 0 fire, 1 blizzard, 2 thunder (KH_SPELLS order).
static const int AH_THU_KB[3] = {30, 36, 42};
static void ah_spell_react(int kind, int tier, int power, bool fin, int *react, int *kb1, int *kb2) {
    *react = 3, *kb1 = 0, *kb2 = 0;
    if (tier < 0) tier = 0;
    if (tier > 2) tier = 2;
    if (kind == 2) {
        float rise = g_ah_thunder_rise * (float)AH_THU_KB[tier] / 30.0f;
        *react = fin ? 7 : 4, *kb1 = (int)lroundf(fin ? rise * 1.5f : rise);
    } else if (kind == 0) *react = power >= 150 ? 3 : 4, *kb1 = power >= 150 ? 0 : 6;
    else if (kind == 1) *kb1 = 50;
}

// One KH frame-span of the curve: advances e->t by kh and returns the offset (cm) in e->cx / e->cy (LoK ah_curve)
static void ah_curve(AhEnt *e, float kh) {
    if (e->kind == AH_BLOW) {  // re:0x422780 in AH_STEP sub-steps
        float left = kh;
        while (left > 1e-4f) {
            float dt = left < AH_STEP ? left : AH_STEP, k = dt / AH_STEP;
            if (e->hold > 0 && e->vy >= 0) {  // (LoK s60b ahthhold) past the apex: hang there first (not KH2: user wish)
                float use = dt < e->hold ? dt : e->hold;
                e->hold -= use, left -= use;
                continue;
            }
            float brake = powf(AH_BLOW_BRAKE, k);
            e->h = fmaxf(e->h * brake, e->hmin);
            if (e->vy < 0) e->vy *= brake;
            e->vy = fminf(e->vy + KH_G * k, KH_FALL_MAX);
            e->cx += e->h * dt, e->cy -= e->vy * dt;
            left -= dt;
        }
    } else if (e->kind == AH_SLIDE) {  // re:0x3D4960: per KH frame move hv, then hv x 0.9
        float left = kh;
        while (left > 1e-4f) {
            float dt = left < 1.0f ? left : 1.0f;
            e->cx += e->hv * dt, e->hv *= powf(AH_PUSH_BRAKE, dt);
            left -= dt;
        }
    } else {  // HOP = ACTION_JUMP from here (sora.c arc_at's curve, re:0x3CB360): sin-sin rise, then g, FallMax
        float t1 = e->t + kh, y;
        if (t1 <= e->apex) y = e->jh * sinf(sinf(t1 / e->apex * PI * 0.5f) * PI * 0.5f);
        else {
            float tf = t1 - e->apex, tmax = KH_FALL_MAX / KH_G;
            y = tf <= tmax ? e->jh - KH_G * tf * tf * 0.5f : e->jh - KH_G * tmax * tmax * 0.5f - KH_FALL_MAX * (tf - tmax);
        }
        e->cy = y;
        float steps = kh / AH_STEP;
        e->cx += e->hv * kh, e->hv *= powf(AH_AIR_BRAKE, steps);
    }
    e->t += kh;
}

// LoK ah_hit_ex's choice (pure): which curve a hit starts (AH_FREE = none) and its numbers into e (cleared first)
//   cls = ah_class(react), air = the enemy is airborne (held, not sliding), small = ah_small, cc = the lift is there,
//   blade = the hit is a blade hit ("blade"), thunder = Thunder's hit (the apex hang), form = Sora is in a Drive form
static int ah_pick(AhEnt *e, int cls, int kb1, int kb2, bool air, bool small, bool cc, bool blade, bool thunder, bool form) {
    if (cls == 4 && g_ah_blow && !small) return AH_FREE;   // (LoK: "no blow (big enemy / boss)")
    if (cls == 4 && g_ah_blow && (air || cc)) {            // re:0x3D2FE0 case 4 + re:0x3CEA00
        float rise = (float)kb1, sp = (float)kb2;
        if (!kb1 && !kb2) rise = AH_BLOW_UP, sp = AH_BLOW_SPEED;
        if (form && !thunder) rise *= g_ah_form_rise / 100.0f;
        e->kind = AH_BLOW, e->h = sp, e->vy = -rise, e->hmin = fabsf(sp) * AH_BLOW_MIN;  // (re:0x4228B0)
        if (thunder) e->hold = g_ah_th_hold;
        return AH_BLOW;
    }
    if (cls == 3 && air && g_ah_hop) {                     // re:0x3D2FE0 case 3, airborne: re:0x3D3840 + re:0x3D4800
        float strength = kb1 == 0x7fff ? AH_HIT_BACK_SMALL : (float)kb1;
        e->kind = AH_HOP, e->jh = g_ah_hop_h, e->apex = sqrtf(2 * g_ah_hop_h / KH_G), e->hv = strength * AH_HOP_SPEED;
        return AH_HOP;
    }
    if (cls == 3 && !air && g_ah_gfl && blade && small && cc) {   // (LoK s66) grounded: flinch + re:0x3D4960 hit-back
        float strength = kb1 == 0x7fff ? AH_HIT_BACK_SMALL : (float)kb1;
        if (strength * AH_PUSH_SPEED < AH_PUSH_END || !g_ah_slide) return AH_FREE;
        e->kind = AH_SLIDE, e->hv = strength * AH_PUSH_SPEED;
        return AH_SLIDE;
    }
    return AH_FREE;
}

// LoK ah_hit_f54 / ah_f54 / ah_thunder_dmg (pure): the Tears flinch kind to send for a hit (kind = the caller's: 0 normal
// = Weak, 1 / 2 = Strong). Where LoK sent Shock (7: ahccheld / ahgf54) this sends 0. held_cc = the enemy is held by the
// controller lift now; air = airborne (held, not sliding); spell = -1 for a blade-family hit, else the spell (2 = Thunder).
static int ah_kind_rule(int kind, int cls, bool air, bool held_cc, bool small, bool cc, int spell) {
    // ah_f54: a held (airborne) enemy: on the controller = ahccheld (7 -> 0); else LoK's BlownOff (Tears: the caller's kind)
    int out = kind;
    if (air && held_cc && g_ah_ccheld > 0) out = 0;
    if (spell >= 0) {
        // ah_thunder_dmg (before ah_f54 in LoK spell_hit): big = 0x11 (a plain hit, as Fire / Blizzard: Tears kind 0);
        // small + lift + ahblow = ahlf54 7 (no TotK knockback: 0); small without the lift / ahblow 0 = 0x14, BotW's
        // BlownOff (Tears: the caller's kind, Thunder's Strong)
        if (spell == 2 && (!small || (cc && g_ah_blow))) return 0;
        return out;
    }
    if (!g_ah_cchit || g_ah_ccheld <= 0 || !cc || !small) return out;
    bool kh2 = (cls == 3 && g_ah_hop && air) || (cls == 4 && g_ah_blow && (air || g_ah_cchit >= 2));
    if (!kh2 && cls == 3 && !air && g_ah_gfl && g_ah_gf54 > 0) return 0;   // (s66 grounded flinch)
    return kh2 ? 0 : out;
}

// (s322 hitreact, sora_totk_hitreact.h; used while TOTK_SORA_HITREACT is on) LoK's own f54 for a hit instead of the kind:
// ah_hit_f54 + ah_f54 (pure, LoK's steps and knobs: ahccheld = LoK ahccheld_f54 7, ahgf54 7, held = LoK ahheld 0x14).
// f54 = the caller's LoK base (hr_base_f54: 0xf, or a finisher's 0x14 small / 0x11 big).
#define AH_HELD_F54 0x14     // (LoK g_ah_held_f54)
#define AH_LAUNCH_F54 7      // (LoK g_ah_launch_f54: Thunder's ahlf54)
static int ah_f54_rule(int f54, int cls, bool air, bool held_cc, bool small, bool cc) {
    int out = f54;
    if (air) out = held_cc && g_ah_ccheld > 0 ? g_ah_ccheld : f54 > AH_HELD_F54 ? f54 : AH_HELD_F54;   // (LoK ah_f54)
    if (!g_ah_cchit || g_ah_ccheld <= 0 || !cc || !small) return out;
    bool kh2 = (cls == 3 && g_ah_hop && air) || (cls == 4 && g_ah_blow && (air || g_ah_cchit >= 2));
    if (!kh2 && cls == 3 && !air && g_ah_gfl && g_ah_gf54 > 0) return g_ah_gf54;   // (s66 grounded flinch: Shock)
    return kh2 ? g_ah_ccheld : out;
}
// LoK spell_hit's f54 (spell 0 Fire, 1 Blizzard, 2 Thunder; kind = Tears' 1 for Fire's last wave): its callers' base (Fire
// 0xf / last 0x14, Blizzard 0x11, Thunder 0x14), ah_thunder_dmg (big 0x11; small: ahlf54 7 with the lift, 0x14 without
// it / ahblow 0), then ah_f54
static int ah_spell_f54_rule(int spell, int kind, bool air, bool held_cc, bool small, bool cc) {
    int f54 = spell == 0 ? (kind ? 0x14 : 0xf) : spell == 1 ? 0x11 : 0x14;
    if (spell == 2) {
        int lf = g_ah_blow ? AH_LAUNCH_F54 : 0x14;
        f54 = !small ? 0x11 : cc || lf >= 0x14 ? lf : 0x14;
    }
    if (air) f54 = held_cc && g_ah_ccheld > 0 ? g_ah_ccheld : f54 > AH_HELD_F54 ? f54 : AH_HELD_F54;
    return f54;
}

#ifndef SORA_AH_HOST
// ---- the driver part
#include <windows.h>
#include "../../../runtime/sora_ebody.h"

typedef int (*ah_vel_fn)(uint64_t, uint32_t, int, float, float, float);
typedef int (*ah_body_fn)(uint64_t, uint32_t, const float *);
typedef int (*ah_info_fn)(uint64_t, uint32_t, SoraTotkEBody *);
typedef int (*ah_ray_fn)(const float *, const float *, float *, float *);
static struct { ah_vel_fn vel; ah_body_fn body; ah_info_fn info; ah_ray_fn ray; bool tried; } AHX;

static bool ah_enabled(void) { return g_ah_on > 0; }
static bool ah_cc_ok(void) { return AHX.vel && g_ah_cc; }

static AhEnt *ah_find(uint64_t actor, uint32_t id) {
    for (int i = 0; i < AH_MAX; i++) if (g_ah[i].kind && g_ah[i].actor == actor && g_ah[i].id == id) return &g_ah[i];
    return NULL;
}
static bool ah_small(const SoraTotkEnemy *e) { return ah_small_name(e->name); }

// More than ahair above the floor (or no floor within 5 m) (LoK ah_off_floor; no ray = off the floor unknown: false)
static bool ah_off_floor(const float epos[3]) {
    if (!AHX.ray) return false;
    float a[3] = {epos[0], epos[1] + 0.2f, epos[2]}, b[3] = {epos[0], epos[1] - 5.0f, epos[2]}, h[3], nr[3];
    int r = AHX.ray(a, b, h, nr);
    if (r < 0) return false;
    return !r || epos[1] - h[1] > g_ah_air_cm * KH_SCALE;
}
// LoK ah_airborne: one we hold (not a slide); BotW's own ragdolls off the floor: Tears has no ragdoll read
static bool ah_airborne(const SoraTotkEnemy *e) {
    const AhEnt *h = ah_find(e->actor, e->id);
    return h && h->kind != AH_SLIDE;
}

// (hits.h g_ah_pre) a blade-family hit, before its damage: the reaction row (react in: the window's / the caller's
// default; atkp > 0 = LoK's ah_atkp override, kb1 0x7fff / kb2 0 when it has no row) and the flinch kind to send
static int ah_pre(const SoraTotkEnemy *e, int kind, int atkp, int *react, int *kb1, int *kb2) {
    if (atkp > 0) ah_atkp(atkp, react, kb1, kb2);
    if (!ah_enabled()) return kind;
    const AhEnt *h = ah_find(e->actor, e->id);
    if (hr_on())   // (s322 hitreact: LoK's f54 itself, TotK's row picked in sora_totk_flinch.h)
        return HR_TAG | hr_finblow(ah_f54_rule(hr_base_f54(kind, ah_small(e)), ah_class(*react), ah_airborne(e), h && h->cc, ah_small(e), ah_cc_ok()),
                                   kind, ah_class(*react), ah_airborne(e), ah_small(e));
    return ah_kind_rule(kind, ah_class(*react), ah_airborne(e), h && h->cc, ah_small(e), ah_cc_ok(), -1);
}
// (magic.h g_ah_spell_pre) a spell's hit, before its damage (LoK spell_hit: ah_thunder_dmg + ah_f54)
static int ah_spell_pre(const SoraTotkEnemy *e, int spell, int kind) {
    if (!ah_enabled()) return kind;
    const AhEnt *h = ah_find(e->actor, e->id);
    if (hr_on() && spell >= 0 && spell <= 2)   // (s322 hitreact)
        return HR_TAG | ah_spell_f54_rule(spell, kind, ah_airborne(e), h && h->cc, ah_small(e), ah_cc_ok());
    return ah_kind_rule(kind, 0, ah_airborne(e), h && h->cc, ah_small(e), ah_cc_ok(), spell);
}

static AhEnt *ah_start(const SoraTotkEnemy *en, const float dir[2], const char *what) {
    AhEnt *e = ah_find(en->actor, en->id);
    for (int i = 0; i < AH_MAX && !e; i++) if (!g_ah[i].kind) e = &g_ah[i];
    if (!e) {  // (full: the oldest)
        e = &g_ah[0];
        for (int i = 1; i < AH_MAX; i++) if (g_ah[i].frames > e->frames) e = &g_ah[i];
        if (e->cc && AHX.vel) AHX.vel(e->actor, e->id, 0, 0, 0, 0);
    }
    bool same = e->kind && e->actor == en->actor && e->id == en->id;   // (a restart keeps the lift / body path on)
    bool cc = same && e->cc, body = same && e->body;
    memset(e, 0, sizeof *e);
    e->actor = en->actor, e->id = en->id, e->what = what, e->cc = cc, e->body = body;
    memcpy(e->base, en->pos, sizeof e->base);
    e->dir[0] = dir[0], e->dir[1] = dir[1];
    e->last_y = e->ymin = e->ymax = en->pos[1];
    return e;
}

// After every Sora hit on an enemy (LoK ah_hit / ah_hit_ex; single player: no netreact): KH2's reaction class.
// from = the attacker point (Sora's feet / the spell), react / kb1 / kb2 = the row's
static void ah_hit(const SoraTotkEnemy *en, const float from[3], int react, int kb1, int kb2, const char *what) {
    if (!ah_enabled()) return;
    int cls = ah_class(react);
    float dx = en->pos[0] - from[0], dz = en->pos[2] - from[2], d = sqrtf(dx * dx + dz * dz), dir[2] = {0, 0};
    if (d > 1e-3f) dir[0] = dx / d, dir[1] = dz / d;
    bool air = ah_airborne(en), small = ah_small(en), thunder = !strcmp(what, "thunder");
    AhEnt t;
    memset(&t, 0, sizeof t);
    int k = ah_pick(&t, cls, kb1, kb2, air, small, ah_cc_ok(), !strcmp(what, "blade"), thunder, fm_in_form());
    if (cls == 4 && g_ah_blow && !small) {
        if (g_ah_log) LOG("[airhold] %llx %s %s: no blow (big enemy / boss, TOTK_SORA_AHSIZE %d)", (unsigned long long)en->actor, en->name, what, g_ah_size);
        return;
    }
    if (k == AH_FREE) return;
    AhEnt *e = ah_start(en, dir, what);
    e->kind = t.kind, e->h = t.h, e->vy = t.vy, e->hmin = t.hmin, e->hold = t.hold, e->jh = t.jh, e->apex = t.apex, e->hv = t.hv;
    if (!g_ah_log) return;
    if (k == AH_BLOW)
        LOG("[airhold] %llx %s %s: blow rise %.0f speed %.0f cm/frame, apex hang %.0f KH frames (react %d, %s) at %.2f %.2f %.2f",
            (unsigned long long)en->actor, en->name, what, -e->vy, e->h, e->hold, react, air ? "airborne" : "grounded", en->pos[0], en->pos[1], en->pos[2]);
    else if (k == AH_HOP)
        LOG("[airhold] %llx %s %s: hop %.0f cm, %.1f cm/frame (react %d kb %d) at %.2f %.2f %.2f", (unsigned long long)en->actor, en->name,
            what, e->jh, e->hv, react, kb1, en->pos[0], en->pos[1], en->pos[2]);
    else
        LOG("[airhold] %llx %s %s: slide %.1f cm/frame (react %d kb %d) at %.2f %.2f %.2f", (unsigned long long)en->actor, en->name, what,
            e->hv, react, kb1, en->pos[0], en->pos[1], en->pos[2]);
}
// (hits.h g_ah_post) the blade family's reaction after the damage
static void ah_post(const SoraTotkEnemy *e, const float from[3], int react, int kb1, int kb2, const char *what) {
    ah_hit(e, from, react, kb1, kb2, what);
}
// (magic.h g_ah_spell_post) a spell's reaction after its damage (LoK spell_hit; fin = the Thunder finisher motion plays)
static void ah_spell_post(const SoraTotkEnemy *e, const float from[3], int spell, int tier, int power) {
    if (!ah_enabled() || spell < 0 || spell > 2) return;
    bool fin = KH_SPELLS[SPELL_THUNDER].finish >= 0 && S.motion == KH_SPELLS[SPELL_THUNDER].finish;
    int react, kb1, kb2;
    ah_spell_react(spell, tier, power, spell == 2 && fin, &react, &kb1, &kb2);
    ah_hit(e, from, react, kb1, kb2, KH_SPELLS[spell].name);
}

static void ah_let_go(AhEnt *e) {
    if (e->cc && AHX.vel) AHX.vel(e->actor, e->id, 0, 0, 0, 0);
    e->cc = false;
}

// Once a world update (sora_totk.c, after every hit of the update; LoK sora_frame's ah_tick + the reactidle branch:
// also while Link has the pad): servo every held enemy to its curve. kh = KH frames this update (0 = paused).
static void ah_tick(float kh, bool loading) {
    if (!ah_enabled() || kh <= 0 || loading) return;
    static SoraTotkEnemy list[64];
    int n = -1;
    for (int k = 0; k < AH_MAX; k++) {
        AhEnt *e = &g_ah[k];
        if (!e->kind) continue;
        if (n < 0) n = sora_totk_enemies(list, 64, 0);
        int i = 0;
        while (i < n && !(list[i].actor == e->actor && list[i].id == e->id)) i++;
        const char *why = NULL;
        const float *pos = i < n ? list[i].pos : NULL;
        if (i == n) why = "gone";
        else if (g_ah_dead && list[i].life <= 0) {   // (LoK ahdead: killed = no more servo; Tears has no death-ragdoll read)
            ah_let_go(e);
            if (++e->dead_wait <= 10) { e->frames++; continue; }
            why = "killed (no death ragdoll read in Tears: let go)";
        }
        bool ok = !why;
        if (ok && e->t == 0) memcpy(e->base, pos, sizeof e->base), e->last_y = pos[1];   // (curve starts)
        if (ok) {
            float dt = kh / KH_FPS, y_now = pos[1], got = y_now - e->last_y;
            if (y_now < e->ymin) e->ymin = y_now;
            if (y_now > e->ymax) e->ymax = y_now;
            if (e->last_req < -0.02f && got > e->last_req * AH_LAND_GOT && !ah_off_floor(pos)) e->still++;
            else e->still = 0;
            if (e->still >= 2) why = "landed";
            if (e->cc && fabsf(e->last_req) > 0.03f && fabsf(got) < 0.005f) e->frozen++;
            else e->frozen = 0;
            if (!why && g_ah_frz > 0 && e->frozen >= g_ah_frz) why = "frozen (the controller stopped moving)";
            float cy0 = e->cy;
            ah_curve(e, kh);
            float tgt[3] = {e->base[0] + e->dir[0] * e->cx * KH_SCALE, e->base[1] + e->cy * KH_SCALE, e->base[2] + e->dir[1] * e->cx * KH_SCALE};
            if (e->kind == AH_SLIDE) {   // (LoK s66) on the floor under the target spot
                float a[3] = {tgt[0], pos[1] + 0.3f, tgt[2]}, b[3] = {tgt[0], pos[1] - 2.0f, tgt[2]}, h[3], nr[3];
                int r = g_ah_sray && AHX.ray ? AHX.ray(a, b, h, nr) : -1;
                tgt[1] = r < 0 ? pos[1] : r ? h[1] : pos[1] - 0.3f;
                if (e->hv < AH_PUSH_END) why = "slid";
            }
            float v[3];
            for (int c = 0; c < 3; c++) {
                v[c] = (tgt[c] - pos[c]) / dt;
                if (c != 1 && e->body) v[c] *= g_ah_hgain / 100.0f;   // (LoK: the sideways servo on ragdolls)
                if (e->kind == AH_SLIDE) v[c] *= g_ah_slv / 100.0f;
                v[c] = fmaxf(-g_ah_vmax, fminf(g_ah_vmax, v[c]));
            }
            float err = hypotf(hypotf(tgt[0] - pos[0], tgt[2] - pos[2]), tgt[1] - pos[1]);
            if (err > 1.5f && ++e->stuck > 10) why = "stuck (servo error > 1.5 m for 10 frames)";
            else if (err <= 1.5f) e->stuck = 0;
            if (e->t > 240) why = "timeout";
            if (!why && e->kind == AH_BLOW && e->t > 4 && e->cy < 0) why = "landed (curve back at the start height)";
            if (!why) {
                int r = 0;
                if (!e->body && ah_cc_ok()) {
                    r = AHX.vel(e->actor, e->id, 1, v[0], v[1], v[2]);
                    e->cc = r == 1;
                    if (r == 0) e->body = true;   // (no Cct: LoK's ragdoll path, the main body)
                }
                if (e->body) {
                    r = AHX.body ? AHX.body(e->actor, e->id, v) : -1;
                    if (r == 1) g_ah_calls++;
                    else g_ah_fail++;
                }
                if (!e->cc && !e->body && ++e->norag > 8) why = "no lift (the exe refused the Cct lift)";
                e->last_req = (e->cy - cy0) * KH_SCALE, e->last_y = y_now;
                if (g_ah_log >= 2 || (g_ah_log && e->frames % 6 == 0)) {
                    SoraTotkEBody b;
                    memset(&b, 0, sizeof b);
                    if (AHX.info) AHX.info(e->actor, e->id, &b);
                    LOG("[airhold] %llx %s t %.1f: at %.2f %.2f %.2f target %.2f %.2f %.2f (curve %+.0f %+.0f cm) v %.1f %.1f %.1f m/s, %s, "
                        "life %d; Cct mode %d, %u / %u steps ours, game v %.1f %.1f %.1f", (unsigned long long)e->actor,
                        e->kind == AH_BLOW ? "blow" : e->kind == AH_SLIDE ? "slide" : "hop", e->t, pos[0], pos[1], pos[2], tgt[0], tgt[1],
                        tgt[2], e->cx, e->cy, v[0], v[1], v[2], e->cc ? "lift" : e->body ? "body" : "none", list[i].life, b.mode, b.lifted,
                        b.steps, b.game_v[0], b.game_v[1], b.game_v[2]);
                }
            }
        }
        e->frames++;
        if (why) {
            if (g_ah_log)
                LOG("[airhold] %llx %s end: %s (t %.1f, %d frames; y %.2f .. %.2f, start %.2f; %llu body calls, %llu failed)",
                    (unsigned long long)e->actor, e->kind == AH_BLOW ? "blow" : e->kind == AH_SLIDE ? "slide" : "hop", why, e->t, e->frames,
                    e->ymin, e->ymax, e->base[1], (unsigned long long)g_ah_calls, (unsigned long long)g_ah_fail);
            ah_let_go(e);
            e->kind = AH_FREE, e->body = false;
        }
    }
}

// no world (a load / the title): every lift let go at once
static void ah_rest(void) {
    for (int k = 0; k < AH_MAX; k++)
        if (g_ah[k].kind) ah_let_go(&g_ah[k]), g_ah[k].kind = AH_FREE;
}

static void airhold_init(void) {
    const char *s = sora_totk_cfg("TOTK_SORA_AIRHOLD");
    g_ah_on = s && *s ? *s != '0' : 1;   // (s321: default ON = LoK s61; Thunder lift + blade slide verified live)
    static const struct { const char *k; int *i; float *f; } KEYS[] = {
        {"TOTK_SORA_AHLOG", &g_ah_log, NULL}, {"TOTK_SORA_AHHOP", &g_ah_hop, NULL}, {"TOTK_SORA_AHBLOW", &g_ah_blow, NULL},
        {"TOTK_SORA_AHHOPH", NULL, &g_ah_hop_h}, {"TOTK_SORA_AHTHR", NULL, &g_ah_thunder_rise}, {"TOTK_SORA_AHVMAX", NULL, &g_ah_vmax},
        {"TOTK_SORA_AHAIR", NULL, &g_ah_air_cm}, {"TOTK_SORA_AHCC", &g_ah_cc, NULL}, {"TOTK_SORA_AHSIZE", &g_ah_size, NULL},
        {"TOTK_SORA_AHHGAIN", NULL, &g_ah_hgain}, {"TOTK_SORA_AHCCHIT", &g_ah_cchit, NULL}, {"TOTK_SORA_AHDEAD", &g_ah_dead, NULL},
        {"TOTK_SORA_AHTHHOLD", NULL, &g_ah_th_hold}, {"TOTK_SORA_AHFORMRISE", &g_ah_form_rise, NULL},
        {"TOTK_SORA_AHCCHELD", &g_ah_ccheld, NULL}, {"TOTK_SORA_AHFRZ", &g_ah_frz, NULL}, {"TOTK_SORA_AHGFL", &g_ah_gfl, NULL},
        {"TOTK_SORA_AHGF54", &g_ah_gf54, NULL}, {"TOTK_SORA_AHSLV", &g_ah_slv, NULL}, {"TOTK_SORA_AHSRAY", &g_ah_sray, NULL},
        {"TOTK_SORA_AHSLIDE", &g_ah_slide, NULL},
    };
    char set[300] = "";
    int ns = 0;
    for (size_t i = 0; i < sizeof KEYS / sizeof *KEYS; i++) {
        const char *v = sora_totk_cfg(KEYS[i].k);
        if (!v || !*v) continue;
        if (KEYS[i].i) *KEYS[i].i = (int)strtol(v, NULL, 0);
        else *KEYS[i].f = (float)atof(v);
        ns += snprintf(set + ns, sizeof set - (size_t)ns, " %s=%s", KEYS[i].k + 10, v);
        if (ns >= (int)sizeof set) ns = (int)sizeof set - 1;
    }
    if (!g_ah_on) { LOG("[airhold] off (TOTK_SORA_AIRHOLD=0 set; 1 = KH2's blow / hop / hit-back reactions, Legend of Kairi's `ah`)"); return; }
    HMODULE exe = GetModuleHandleA(NULL);
    AHX.vel = (ah_vel_fn)(void *)GetProcAddress(exe, "sora_totk_enemy_vel");
    AHX.body = (ah_body_fn)(void *)GetProcAddress(exe, "sora_totk_body_vel");
    AHX.info = (ah_info_fn)(void *)GetProcAddress(exe, "sora_totk_enemy_body");
    AHX.ray = (ah_ray_fn)(void *)GetProcAddress(exe, "sora_totk_raycast");
    g_ah_pre = ah_pre, g_ah_post = ah_post, g_ah_spell_pre = ah_spell_pre, g_ah_spell_post = ah_spell_post;
    {   // (s321 s1) KH2's atkp reaction rows from the bake (params/atkp.json), no longer compiled in
        const char *pd = sora_totk_cfg("TOTK_SORA_PARAMS_DIR");
        char why[240] = "";
        PjTab t;
        if (!pj_load_table(pd && *pd ? pd : PJ_PARAMS_DEF, "atkp.json", &t, why, sizeof why))
            LOG("[airhold] atkp.json not read (%s): no KH2 row override (the hits' own reaction rows)", why);
        else {
            int n = ah_rows_from(&t);
            pj_free(&t);
            LOG("[airhold] atkp.json: %d of LoK's %d reaction rows read%s", n < 0 ? 0 : n, (int)AH_NATKP,
                n < 0 ? " (Id / EnemyReaction / KnockbackStrength1 / 2 missing: no override)" : "");
        }
    }
    LOG("[airhold] ON: KH2 air hit reactions (Thunder rise %.0f cm/frame, apex hang %.0f KH frames, hop %.0f cm, servo max %.0f m/s, "
        "size <= %d%%); exe: lift %s, body %s, floor ray %s%s%s", g_ah_thunder_rise, g_ah_th_hold, g_ah_hop_h, g_ah_vmax, g_ah_size,
        AHX.vel ? "yes" : "NO (an older exe: nothing is moved)", AHX.body ? "yes" : "no", AHX.ray ? "yes" : "no (landing by the curve only)",
        ns ? ";" : "", set);
}
#endif  // SORA_AH_HOST
