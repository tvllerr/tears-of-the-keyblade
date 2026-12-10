// (s324 boss1) The first KH2 boss in Legend of Kairi: Dark Thorn (obj B_BB110, enmp 22), its act script, damage rules and its
// call_dark_zako dark orbs. Pure C, no BotW / Windows calls: included at the end of sora_heartless_core.h (it uses HlObj and the
// core's act runner). The glue (sora_heartless.h) spawns / draws / hits it like a Heartless; the live key `boss` gates it there.
//
// Source (KH2 FACTS ONLY from the player's own KH2 data, V = verified there): D:/KH2Extract/kh2_fifth/original/obj/B_BB110.bdx
// decoded with OpenKh.Command.Bdxio (decode -r -b) + vmlite (sb/s324/boss1/decode/B_BB110.{rb.bdscript,lite.txt}), its mset
// triggers (sb/s324/boss1/dthorn_trig.txt), 00battle.bin enmp 22 / atkp rows. recon/s324/S324_HELPER_BOSS1.md has the act table.
// Stage 1 leaves out what needs KH2's ballroom (V names): the chandelier (down_shock_start, chandelier_ref, spin_hit), the
// curtains / stealth draw (obj_set_stealth is only a flag here), the grab's carry + throw (atk_craw_hit, atkp 535), the reaction
// command (rc_step_jump / turn_revenge) and the Beast. Every stand-in for them is marked GUESS.
#pragma once

// act priorities (V: the act_table_add first word, low 16 bits: 100 / 200 / 300). GUESS meaning: obj_act_start from OBJ_DAMAGE
// (mode_revenge, 100) does not replace a running act of a higher one (atk_craw / atk_craw_hit / atk_rip = 200)
static int hl_dt_prio(int act) {
    switch (act) {
    case HLA_ATK_CRAW: case HLA_DT_ATK_RIP: case HLA_DT_CRAW_HIT: return 200;  // (s324 boss3: atk_craw_hit 200, V)
    case HLA_DT_STEALTH_DMG: case HLA_DEAD: case HLA_LEAVE: case HLA_DT_REVENGE: case HLA_DT_CHAND_REF: return 300;  // (s324 boss2: revenge 65836 = 300, V; boss3: chandelier_ref 65836)
    default: return 100;
    }
}
// its HP as a percent (V: the script compares sheet_hp / sheet_max_hp x 100 with W4520 = 66)
static inline float hl_dt_pct(const HlObj *o) { return o->hp_max > 0 ? 100.0f * (float)o->hp / (float)o->hp_max : 0; }
#define HL_DT_PHASE 66.0f  // V: init W4520 = 66

// mset range trigger 22 (turn to the target, V: dthorn_trig.txt) per motion; the turn speed is the engine's (GUESS: HL_TURN)
// (s324 hltears: HL_TAB / HLD = sora_heartless_core.h SORA_HL_HOST_TABLES: 0 in Tears until its bake fills them, s324 dttears)
HL_TAB struct { int16_t slot, f0, f1; } HL_DT_TURN[] = {HLD(201, 0, 34), HLD(209, 0, 12), HLD(210, 0, 8), HLD(211, 0, 14), HLD(205, 0, 52),
                                                     HLD(157, 10, 60), HLD(158, 10, 60)};

// ---- (s324 boss2) its battle level (user s324: "KH2's Beast's Castle boss level for Dark Thorn, scaled with Sora's level the way LoK
// scales areas; not the Heartless area rule"). KH2 (V): enmp 22 level 0 = the world's battle level; its fight (ard bb05 btl program
// 0x4F) sets no BattleLevel, so it is Beast's Castle's: btlv row 0 (flag 2071) world 5 = 12, the first-visit level (row 4, flag 4214,
// +23 = the second visit, comes after it). Hollow Bastion, Sora's first world, is 7 in the same row. LoK's world level (sora_levels.h
// sl_world_lv) puts the paraglider at 7 = Sora's first world, so Dark Thorn sits KH2's 5 levels above the area level, never under
// KH2's own 12: LV = max(12, world level + 5), at most 99. (GUESS: the mapping; KH2's numbers are V. btlv row 18 (flag 2068: +1
// to every world) is not counted: when KH2 sets that flag is not read.)
#ifdef SORA_HL_HOST_TABLES  // (s324 dttears: Tears fills both from its bake of the player's 00battle btlv, KH2FREE)
static int g_hl_dt_kh2_lv, g_hl_dt_kh2_first;
#define HL_DT_KH2_LV g_hl_dt_kh2_lv
#define HL_DT_KH2_FIRST g_hl_dt_kh2_first
#else
#define HL_DT_KH2_LV 12     // V: btlv row 0, world 5 (Beast's Castle)
#define HL_DT_KH2_FIRST 7   // V: btlv row 0, world 4 (Hollow Bastion = Sora's first world; LoK's paraglider level)
#endif
static inline int hl_dt_level(int world_lv) {
    int lv = world_lv + (HL_DT_KH2_LV - HL_DT_KH2_FIRST);
    if (lv < HL_DT_KH2_LV) lv = HL_DT_KH2_LV;
    return lv > 99 ? 99 : lv;
}

// ---- (s324 boss2) KH2's engine revenge (V, KH2 FM exe):
//   - objentry type 3 (boss) objects are made by FUN_1403f8da0 -> FUN_1403db840: revenge count +0xD48 = 0, limit +0xD4C = 100.0f,
//     flag +0x6C8 bit 4 (type 4 enemies the same through FUN_140419e30).
//   - every hit it takes (FUN_1403dbb90, its damage entry): count += the attack's atkp row byte +0x2A (Sora's combo rows 8 / 8 / 8,
//     the finishers 24..28, Thunder 32; read from 00battle.bin below).
//   - every frame (FUN_1403dbbf0): count -= frametime (1 a KH2 frame), not below 0, unless FUN_1403ca250 says no. GUESS reading of
//     that test: no decay while a reaction plays (enemy no-control) in an act of priority under 300.
//   - mset frame trigger 28 (FUN_14040dd70 case 0x1C): limit <= count -> obj_act_start "revenge". Dark Thorn's mset has it at frame
//     20 of its reaction motions 10..21 and of 131 / 132 (sb/s324/boss1/dthorn_trig.txt, V); super armour leaves only the finisher's
//     blow 16 / 17 of them in play. (GUESS: the dead act is never replaced by it.) The count is not reset by the revenge (no write
//     seen outside the constructors + the decay): it only decays.
//   - the limit setter FUN_140431e30 is a script trap; B_BB110's bdx calls no trap with "revenge" in its name (GUESS: it is that
//     one), so its limit stays 100.
// atkp row byte +0x2A (V: 00battle.bin atkp SubId 0, the rows sora_airhold.h AH_ATKP / sora_drive.h DG_DRAIN name; their +0x29
// DriveDrain bytes match DG_DRAIN). Rows not listed: 0 (V for the listed Sora rows with 0; GUESS for any row not in either table).
HL_TAB struct { uint16_t atkp; uint8_t add; } HL_DT_RV[] = {  // (s324 hltears: HLD = 0 in Tears, KH2FREE)
    HLD(126, 8), HLD(127, 8), HLD(128, 8), HLD(129, 24), HLD(130, 24), HLD(131, 12), HLD(132, 12), HLD(133, 28), HLD(134, 28), HLD(170, 24), HLD(175, 4),
    HLD(176, 4), HLD(177, 4), HLD(178, 4), HLD(179, 8), HLD(197, 12), HLD(198, 12), HLD(200, 28), HLD(201, 6), HLD(202, 6), HLD(227, 6), HLD(228, 6), HLD(248, 16),
    HLD(250, 32), HLD(456, 4), HLD(458, 8), HLD(459, 4), HLD(460, 24), HLD(475, 4), HLD(478, 24), HLD(526, 24), HLD(527, 24), HLD(528, 14), HLD(529, 14),
    HLD(530, 8), HLD(531, 4), HLD(532, 4), HLD(533, 8), HLD(538, 24), HLD(543, 2), HLD(546, 20), HLD(547, 6), HLD(548, 6), HLD(549, 12), HLD(552, 12),
    HLD(554, 28), HLD(556, 28), HLD(658, 36), HLD(667, 24), HLD(668, 24), HLD(669, 24), HLD(854, 24), HLD(876, 24), HLD(890, 8), HLD(909, 20), HLD(912, 24),
    HLD(927, 28), HLD(967, 12), HLD(968, 8), HLD(975, 8), HLD(1060, 20), HLD(1062, 20), HLD(1077, 20), HLD(1101, 28), HLD(1131, 12), HLD(1256, 14),
    HLD(1281, 10), HLD(1282, 10), HLD(1356, 14), HLD(1390, 4), HLD(1391, 4), HLD(1392, 4), HLD(1393, 2), HLD(1394, 2), HLD(1395, 2), HLD(1396, 2), HLD(1397, 2),
    HLD(1398, 2), HLD(1399, 2), HLD(1400, 2), HLD(1401, 4), HLD(1402, 4), HLD(1403, 1), HLD(1404, 1), HLD(1405, 2), HLD(1406, 2), HLD(1407, 2), HLD(1408, 2),
    HLD(1409, 4), HLD(1410, 4), HLD(1411, 4), HLD(1412, 4), HLD(1413, 4), HLD(1416, 2), HLD(1417, 2), HLD(1420, 20), HLD(1421, 20), HLD(1422, 4), HLD(1423, 4),
    HLD(1424, 4), HLD(1425, 4), HLD(1426, 4), HLD(1427, 4), HLD(1581, 8), HLD(1582, 12), HLD(1737, 20), HLD(1862, 5), HLD(1867, 75), HLD(1869, 8),
    HLD(1870, 24), HLD(1872, 28), HLD(1877, 24), HLD(1879, 75), HLD(1882, 12), HLD(1895, 75), HLD(1897, 8), HLD(1899, 8), HLD(1903, 28),
};
#define HL_DT_RV_LIM 100.0f
static int hl_dt_rv_of(int atkp) {
    for (size_t i = 0; i < sizeof HL_DT_RV / sizeof *HL_DT_RV; i++)
        if (HL_DT_RV[i].atkp == atkp) return HL_DT_RV[i].add;
    return 0;
}
static void hl_dt_rv_add(HlObj *o, int atkp) {
    if (o->kind != HL_DTHORN || !o->used) return;
    o->rv += (float)hl_dt_rv_of(atkp);
}
// mset trigger 28 at frame 20 (V: Dark Thorn's reaction motions + the dead pair)
static inline bool hl_dt_rv_slot(int slot) { return (slot >= 10 && slot <= 21) || slot == 131 || slot == 132; }
#define HL_DT_RV_FRAME 20.0f

// ---- call_dark_zako's orbs (V: L6624 magic thread, L6733 first puddle, L8370 the others, L6960 / L7336 / L7888 / L8070 an orb)
//   thread: 600 frames; the first orb after 70 frames, then one every 60 (9 in all)
//   first puddle: from Sora toward Dark Thorn, 500..600 cm (half the distance when nearer than 500), + 0..200 cm at a random angle
//   the others: 500..600 cm from Sora at a random angle
//   an orb: puddle (effect 1) 54 f on the ground (+10 cm), then effect 2 + attack 412 r40 fades in 20 f + waits 20 f, rises 8 f at
//   25 cm / f, then flies 15 cm / f homing 0.087266 rad (5 deg) / f at Sora for 120 f; nearer than 50 cm it stops homing; below
//   100 cm (KH2: world y > -100, GUESS: above its own floor) it flies level. Its hit ends it (effect_loop_end in the hit callback).
#define HL_DT_ORBS 12
#define HL_DT_ORB_R 40.0f
enum { HL_ORB_OFF = 0, HL_ORB_PUDDLE, HL_ORB_CHARGE, HL_ORB_RISE, HL_ORB_FLY };
static void hl_dt_orb_new(HlObj *o, const float tgt[3], bool first) {
    int k = 0;
    while (k < HL_DT_ORBS && o->orb[k].ph) k++;
    if (k >= HL_DT_ORBS) return;
    float p[3];
    if (first) {  // V L6733: dir = obj - target (flat? no: KH2 vector_sub of the two positions; GUESS flat), len < 500 -> half way
        float dx = o->pos[0] - tgt[0], dz = o->pos[2] - tgt[2], l = hypotf(dx, dz);
        float r = l < 500.0f ? l * 0.5f : 500.0f + hl_rnd(o) * 100.0f;
        if (l > 1e-3f) dx /= l, dz /= l; else dx = 0, dz = 1;
        float a = hl_rnd(o) * 2 * HL_PI, j = hl_range(o, 0.0f, 200.0f);  // V L6891(0, 200): random_range(200, 0) at a random yaw
        p[0] = tgt[0] + dx * r + sinf(a) * j, p[2] = tgt[2] + dz * r + cosf(a) * j;
    } else {  // V L8370: L6891(500, 600)
        float a = hl_rnd(o) * 2 * HL_PI, r = hl_range(o, 500.0f, 600.0f);
        p[0] = tgt[0] + sinf(a) * r, p[2] = tgt[2] + cosf(a) * r;
    }
    p[1] = tgt[1] + 10.0f;  // V L6960: bg_ground_pos, + 10 (GUESS: Sora's floor stands in for the ground under the point)
    memset(&o->orb[k], 0, sizeof o->orb[k]);
    o->orb[k].ph = HL_ORB_PUDDLE, o->orb[k].t = 54;
    memcpy(o->orb[k].p, p, sizeof p);
    o->orb[k].base_y = tgt[1];
    o->orb_ev |= 1 << k, o->ev |= HLE_ORB;
}
static void hl_dt_orbs_frame(HlObj *o, const float tgt[3]) {
    if (o->zk_on) {
        o->zk_next -= 1;
        if (o->zk_next <= 0) {
            hl_dt_orb_new(o, tgt, o->zk_first);
            o->zk_first = false, o->zk_next = 60;
        }
        o->zk_t -= 1;
        if (o->zk_t <= 0) o->zk_on = false;  // (V L8429: W0 = 0, the thread is over)
    }
    float aim[3] = {tgt[0], tgt[1] + 100.0f, tgt[2]};  // (GUESS: target_pos = his body, ~1 m over his feet)
    for (int k = 0; k < HL_DT_ORBS; k++) {
        HlOrb *b = &o->orb[k];
        if (!b->ph) continue;
        b->t -= 1;
        switch (b->ph) {
        case HL_ORB_PUDDLE:
            if (b->t <= 0) b->ph = HL_ORB_CHARGE, b->t = 40, o->orb_ev |= 1 << k, o->ev |= HLE_ORB;
            break;
        case HL_ORB_CHARGE:
            if (b->t <= 0) b->ph = HL_ORB_RISE, b->t = 8, b->d[0] = b->d[2] = 0, b->d[1] = 1, o->orb_ev |= 1 << k, o->ev |= HLE_ORB;
            break;
        case HL_ORB_RISE:
            b->p[1] += 25.0f;
            if (b->t <= 0) b->ph = HL_ORB_FLY, b->t = 120, o->orb_ev |= 1 << k, o->ev |= HLE_ORB;
            break;
        case HL_ORB_FLY: {
            float v[3] = {aim[0] - b->p[0], aim[1] - b->p[1], aim[2] - b->p[2]};
            float l = sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
            if (l >= 50.0f) {  // vector_homing(dir, to, 0.087266): turn dir toward v by at most that angle (G: a slerp in the plane)
                float c = (b->d[0] * v[0] + b->d[1] * v[1] + b->d[2] * v[2]) / l;
                c = c > 1 ? 1 : c < -1 ? -1 : c;
                float ang = acosf(c);
                if (ang <= 0.087266f) for (int j = 0; j < 3; j++) b->d[j] = v[j] / l;
                else {
                    float u = 0.087266f / ang;
                    for (int j = 0; j < 3; j++) b->d[j] += (v[j] / l - b->d[j]) * u;
                    float n = sqrtf(b->d[0] * b->d[0] + b->d[1] * b->d[1] + b->d[2] * b->d[2]);
                    if (n > 1e-4f) for (int j = 0; j < 3; j++) b->d[j] /= n;
                }
            }
            if (b->p[1] - b->base_y < 100.0f && b->d[1] < 0) {  // V L8253: low -> level flight (G: its own floor)
                b->d[1] = 0;
                float n = hypotf(b->d[0], b->d[2]);
                if (n > 1e-4f) b->d[0] /= n, b->d[2] /= n;
            }
            for (int j = 0; j < 3; j++) b->p[j] += b->d[j] * 15.0f;
            if (b->t <= 0) b->ph = HL_ORB_OFF, o->orb_ev |= 1 << k, o->ev |= HLE_ORB;
            break;
        }
        default: b->ph = HL_ORB_OFF; break;
        }
    }
}
// does orb k's attack (atkp 412, r40, V) reach Sora's part now? (live from the charge on: attack_new is made at effect 2, V L7463)
static bool hl_dt_orb_hits(const HlObj *o, int k, const float feet[3], float part_h, float part_r) {
    if (k < 0 || k >= HL_DT_ORBS || o->orb[k].ph < HL_ORB_CHARGE) return false;
    return hl_sph_hits(o->orb[k].p, HL_DT_ORB_R, feet, part_h, part_r);
}
static void hl_dt_orb_end(HlObj *o, int k) {  // its hit (V L7524: effect_loop_end) or a block (GUESS: a Guard / Reflect ends it too)
    if (k < 0 || k >= HL_DT_ORBS || !o->orb[k].ph) return;
    o->orb[k].ph = HL_ORB_OFF, o->orb_ev |= 1 << k, o->ev |= HLE_ORB;
}
static int hl_dt_orbs_live(const HlObj *o) {
    int n = 0;
    for (int k = 0; k < HL_DT_ORBS; k++) n += o->orb[k].ph != 0;
    return n;
}

#include "sora_boss_room.h"  // (s324 boss3: the ballroom acts, live key bossroom; 0 = nothing of it runs)

// ---- one KH2 frame's extras (before the act runs): the orbs, the motions' turn-to-target ranges
static void hl_dt_frame1(HlObj *o, const HlMotIf *mi, const float tgt[3]) {
    o->orb_ev = 0;
    hl_dt_room_frame1(o);  // (s324 boss3: the chandelier + its ride; dt_room 0 = nothing)
    hl_dt_orbs_frame(o, tgt);
    // (s324 boss2) the engine's revenge: the count decays (V 1 a frame; GUESS: not while a reaction plays in an act under 300), and
    // trigger 28 at frame 20 of a reaction motion starts "revenge" once the count reached the limit (V)
    if (o->rv > 0 && !(o->nocontrol && hl_dt_prio(o->act) < 300)) o->rv = o->rv > 1.0f ? o->rv - 1.0f : 0;
    bool crossed = o->slot >= 0 && hl_dt_rv_slot(o->slot) &&
                   (o->slot == o->rv_ps ? o->rv_pc < HL_DT_RV_FRAME && o->clock >= HL_DT_RV_FRAME : o->clock >= HL_DT_RV_FRAME);
    o->rv_ps = o->slot, o->rv_pc = o->clock;
    if (crossed && o->rv_lim <= o->rv && o->act != HLA_DEAD && o->act != HLA_LEAVE && o->hp > 0) {
        o->nocontrol = false, o->nc_next = 0;  // (G: the act takes the body back from the reaction at once)
        o->rv_n++;
        hl_act_start(o, mi, tgt, HLA_DT_REVENGE);
        return;
    }
    if (o->nocontrol || o->act == HLA_DEAD) return;
    for (size_t t = 0; t < sizeof HL_DT_TURN / sizeof *HL_DT_TURN; t++)
        if (HL_DT_TURN[t].slot == o->slot && o->clock >= HL_DT_TURN[t].f0 && o->clock <= HL_DT_TURN[t].f1) {
            hl_turn_at(o, hl_yaw_to(o->pos, tgt), hl_turn_of(o));
            break;
        }
}

// OBJ_MAIN (V L12154..): battle_start, push call_dark_zako, push mode_battle. W4508 = W4516 = W4524 = 0, W4512 = 0, W4520 = 66
static void hl_dt_spawn(HlObj *o, const HlMotIf *mi, const float tgt[3]) {
    memcpy(o->center, o->pos, sizeof o->center);  // (GUESS: the ballroom's middle = where it was made)
    o->face = hl_yaw_to(o->pos, tgt);
    o->dt_btl = o->dt_nost = o->dt_rip = o->dt_stealth = 0;
    o->rv = 0, o->rv_lim = HL_DT_RV_LIM, o->rv_ps = -1, o->rv_pc = 0, o->rv_n = 0;  // (s324 boss2: V FUN_1403db840)
    hl_dt_room_spawn(o);  // (s324 boss3: KH2's room frame + the chandelier, key bossroom; 0 = the centre above, as before)
    hl_act_start(o, mi, tgt, HLA_DT_BATTLE_START);
    hl_act_push(o, HLA_DT_CALL_ZAKO);
    hl_act_push(o, HLA_MODE_BATTLE);
}

// the act ended without starting another: the queue runs now (KH2: an act whose body only pushes ends at once)
static void hl_dt_next_if(HlObj *o, const HlMotIf *mi, const float tgt[3], int act0) {
    if (o->act == act0) hl_act_next(o, mi, tgt);
}
static void hl_dt_mot(HlObj *o, const HlMotIf *mi, int slot, bool loop) {  // sysobj_motion_start(slot, W+36)
    hl_motion(o, mi, slot, (float)hl_kind(o)->blend, loop);
}

static bool hl_dt_enter(HlObj *o, const HlMotIf *mi, const float tgt[3]) {
    const HlKind *k = hl_kind(o);
    float d = o->tgt_d, pct = hl_dt_pct(o);
    bool high = pct > HL_DT_PHASE;
    int a0 = o->act;
    o->mspeed = 0, o->wish_on = false;
    switch (o->act) {
    case HLA_DT_BATTLE_START:  // V L11253: wait 100, the stealth act's body (roar 231 till its trigger, obj_set_stealth, idle), wait 70
        hl_motion(o, mi, HLM_IDLE, 0, true);
        o->ph = 0, o->timer = 100;
        return true;
    case HLA_MODE_BATTLE: {  // V L11330
        o->dt_btl++;
        if (o->dt_stealth == 1) o->dt_nost++;  // (V W4516: counts while the stealth is broken; nothing breaks it in stage 1)
        if (o->hp <= 1) { hl_act_start(o, mi, tgt, HLA_DT_WEAK); return true; }
        // (s324 boss2) V L11461: the stealth broken (W4512 1) for 5 mode_battle runs (4 under 66 %) -> back to the stealth, from
        // the room's centre when farther than 960 from it. (Only KH2's ballroom breaks it (the chandelier / turn_revenge): in LoK
        // only the lab line "boss unstealth" does.)
        if (o->dt_stealth == 1 && o->dt_nost >= (pct > HL_DT_PHASE ? 5 : 4)) {
            o->dt_btl = 0;
            if (hl_flat(o->pos, o->center) > 960.0f) hl_act_start(o, mi, tgt, HLA_DT_MOVE_CENTER);
            hl_act_push(o, HLA_DT_STEALTH);
            hl_dt_next_if(o, mi, tgt, a0);
            return true;
        }
        if (o->dt_btl >= 3 && pct < HL_DT_PHASE) {
            o->dt_btl = 0;
            // V: W4524 == 0 -> (far: move_target first) atk_rip; else down_shock_start (s324 boss3: built, key bossroom + the
            // chandelier's bake; else boss1's stand-in atk_rip)
            if (o->dt_chand && o->dt_rip) hl_act_start(o, mi, tgt, HLA_DT_DOWN_SHOCK);
            else if (d > k->short_r) hl_act_start(o, mi, tgt, HLA_MOVE_TARGET), hl_act_push(o, HLA_DT_ATK_RIP);
            else hl_act_start(o, mi, tgt, HLA_DT_ATK_RIP);
            return true;
        }
        if (hl_flat(o->pos, o->center) > 960.0f && o->dt_stealth == 0) { hl_act_start(o, mi, tgt, HLA_DT_MOVE_CENTER); return true; }
        hl_act_start(o, mi, tgt, d < k->atk_r ? HLA_DT_ATTACK : d < k->short_r ? HLA_DT_SHORT : HLA_DT_LONG);
        return true;
    }
    case HLA_DT_ATTACK:  // V L10809
        if (high) {
            hl_act_start(o, mi, tgt, HLA_MOVE_BACK);
            if (!o->zk_on) hl_act_push(o, HLA_DT_CALL_ZAKO);
            hl_act_push(o, HLA_IDLE_TIME);
        } else {
            if (hl_rnd(o) < 0.5f) hl_act_start(o, mi, tgt, HLA_DT_STEP);
            if (!o->zk_on && hl_rnd(o) > 0.5f) hl_act_push(o, HLA_DT_CALL_ZAKO);
            // V: W4524 == 0 or r > 0.5 -> atk_craw, else down_shock_start (s324 boss3: built with the chandelier; V the random is
            // drawn only when W4524 != 0. Without it: boss1's stand-in atk_craw, one draw as before)
            if (o->dt_chand) hl_act_push(o, o->dt_rip == 0 || hl_rnd(o) > 0.5f ? HLA_ATK_CRAW : HLA_DT_DOWN_SHOCK);
            else (void)hl_rnd(o), hl_act_push(o, HLA_ATK_CRAW);
            hl_act_push(o, HLA_DT_STEP);
        }
        hl_dt_next_if(o, mi, tgt, a0);
        return true;
    case HLA_DT_SHORT:  // V L10936
        hl_act_start(o, mi, tgt, high ? HLA_DT_MOVE_ANGLE : HLA_DT_STEP);
        if (!o->zk_on && hl_rnd(o) > 0.3f) hl_act_push(o, HLA_DT_CALL_ZAKO);
        if (high) {
            hl_act_push(o, HLA_IDLE_TIME);
            if (hl_rnd(o) < 0.5f) hl_act_push(o, HLA_DT_HOP);
        } else
            hl_act_push(o, HLA_DT_HOP), hl_act_push(o, HLA_ATK_CRAW);
        return true;
    case HLA_DT_LONG:  // V L11042
        if (high) {
            hl_act_start(o, mi, tgt, HLA_IDLE_TIME);
            if (!o->zk_on) hl_act_push(o, HLA_DT_CALL_ZAKO);
            hl_act_push(o, HLA_MOVE_TARGET), hl_act_push(o, HLA_IDLE_TIME);
        } else {
            hl_act_start(o, mi, tgt, HLA_MOVE_TARGET);
            if (hl_rnd(o) < 0.5f) hl_act_push(o, HLA_DT_HOP);
            hl_act_push(o, HLA_ATK_CRAW);
        }
        return true;
    case HLA_MODE_REVENGE:  // V L11894: W4508 = 0; HP > 66 -> only_rip; W4524 == 0 -> atk_rip; else down_shock (boss3: with the chandelier)
        o->dt_btl = 0;
        hl_act_start(o, mi, tgt, high ? HLA_DT_ONLY_RIP : o->dt_chand && o->dt_rip ? HLA_DT_DOWN_SHOCK : HLA_DT_ATK_RIP);
        hl_act_push(o, HLA_MODE_BATTLE);
        return true;
    case HLA_DT_WEAK:  // V L11270
        if (d > k->short_r) hl_act_start(o, mi, tgt, HLA_MOVE_TARGET);
        hl_act_push(o, HLA_ATK_CRAW), hl_act_push(o, HLA_IDLE_TIME);
        if (!o->zk_on && hl_rnd(o) > 0.5f) hl_act_push(o, HLA_DT_CALL_ZAKO);
        hl_dt_next_if(o, mi, tgt, a0);
        return true;
    case HLA_IDLE: hl_motion(o, mi, HLM_IDLE, (float)k->blend, true); return true;
    case HLA_IDLE_TIME:  // V L3925: idle, random 90..150 f (stealthed) else 60..90, turning to him at 0.01 / f (obj_turn_dir 3rd arg)
        o->timer = o->dt_stealth == 0 ? hl_range(o, 90.0f, 150.0f) : hl_range(o, 60.0f, 90.0f);
        if (o->slot != HLM_IDLE) hl_motion(o, mi, HLM_IDLE, (float)k->blend, true);
        return true;
    case HLA_MOVE_TARGET:  // V L4068: run 2 at him (GUESS: random 180..240 f, until within W+48 = 600)
        hl_mover(o, hl_range(o, 180.0f, 240.0f), 0, k->atk_r, 0, k->run_slot);
        return true;
    case HLA_MOVE_BACK:  // V L4956: run away (roty pi) up to 200 f until farther than 780 (stealthed; G) / 1200
        hl_mover(o, 200.0f, 180.0f, 0, o->dt_stealth == 0 ? 780.0f : 1200.0f, k->run_slot);
        return true;
    case HLA_DT_MOVE_ANGLE: {  // V L4533: run 2 round him for 300..400 f at +-90 deg (+6 when near), turn 0.05 / f; last 30 f at him
        o->mv_out = d <= 1200.0f;
        o->mv_lim = o->mv_out ? 900.0f : 1200.0f, o->mv_add = o->mv_out ? 6.0f : 0;
        o->mv_a = 90.0f;
        if (hl_rnd(o) < 0.5f) o->mv_a = -o->mv_a, o->mv_add = -o->mv_add;
        o->timer = hl_range(o, 300.0f, 400.0f), o->mv_stop = false;
        return true;
    }
    case HLA_DT_MOVE_CENTER:  // V L5472: run 2 to the room's centre, up to 200 f, until within 600 (G: as move_target's stop)
        o->timer = 200;
        return true;
    case HLA_DT_STEP:  // V L5299: 157 (r > 0.5) or 158, then idle
        hl_dt_mot(o, mi, hl_rnd(o) > 0.5f ? 157 : 158, false);
        o->ph = 0;
        return true;
    case HLA_DT_HOP:  // V L5368: obj_hop along its own facing (speed 24, x0.98 a frame: GUESS reading), motion 3, land 5, idle
        o->air = true, o->vy = sqrtf(2.0f * 0.40816f * 300.0f), o->vf = 24.0f;  // (GUESS: a 3 m hop; KH2's 700 / 26 not read)
        hl_dt_mot(o, mi, HLM_JUMP, true);
        o->ph = 0;
        return true;
    case HLA_ATK_CRAW:  // V L5643: 201 (the grab), 202, idle. Its hit = atk_craw_hit (the carry + throw: NOT BUILT)
        hl_dt_mot(o, mi, 201, false);
        o->ph = 0, o->ev |= HLE_ATK;
        return true;
    case HLA_DT_CALL_ZAKO:  // V L6469: motion 205, the magic thread (orbs) starts; idle at its end
        hl_dt_mot(o, mi, 205, false);
        o->zk_on = true, o->zk_first = true, o->zk_t = 600, o->zk_next = 70;
        o->ph = 0, o->ev |= HLE_ATK;
        return true;
    case HLA_DT_ONLY_RIP:  // V L8451: 208, then 211 (him in the air) / 210 (nearer than 600) / 209, then idle
        hl_dt_mot(o, mi, 208, false);
        o->ph = 0, o->ev |= HLE_ATK;
        return true;
    case HLA_DT_ATK_RIP:  // V L8554: W4524 = 1, 208, five moves, 212, idle
        o->dt_rip = 1, o->rip_n = 0, o->rip_mot = 208;
        hl_dt_mot(o, mi, 208, false);
        o->ph = 0, o->ev |= HLE_ATK;
        return true;
    case HLA_DT_REVENGE:  // (s324 boss2) V L11830: in the air -> air_revenge; HP > 66 % -> only_rip; nearer than 1200 -> atk_craw; else
        // atk_rip (each by obj_act_start: the queue stays)
        hl_act_start(o, mi, tgt, o->air ? HLA_DT_AIR_REVENGE : high ? HLA_DT_ONLY_RIP : d < 1200.0f ? HLA_ATK_CRAW : HLA_DT_ATK_RIP);
        return true;
    case HLA_DT_AIR_REVENGE:  // (s324 boss2) V L11710: obj_jump_direct (GUESS: left out, it keeps the blow's arc), 210 nearer than 600
        // else 209 (blend 8), to its end; still in the air -> motion 4 (blend 16) until it lands; then idle
        hl_motion(o, mi, d < 600.0f ? 210 : 209, 8.0f, false);
        o->face = hl_yaw_to(o->pos, tgt);
        o->ph = 0, o->ev |= HLE_ATK;
        return true;
    case HLA_DT_STEALTH:  // (s324 boss2) V L11167: W4516 = W4512 = 0, roar 231 until its trigger 1, obj_set_stealth, idle
        o->dt_nost = 0, o->dt_stealth = 0;
        hl_dt_mot(o, mi, 231, false);
        o->ph = 0, o->ev |= HLE_ATK;
        return true;
    case HLA_DT_STEALTH_DMG:  // V L12116: 191 to its end
        hl_motion(o, mi, 191, 0, false);
        return true;
    case HLA_DT_DOWN_SHOCK: hl_dt_ds_enter(o, mi); return true;  // (s324 boss3: sora_boss_room.h)
    case HLA_DT_CRAW_HIT: hl_dt_cw_enter(o, mi); return true;
    case HLA_DT_CHAND_REF: return true;  // (its body runs in hl_dt_chand_ref; this is the restart after the blow's landing: over)
    case HLA_DEAD:  // V L11975: 132 in the air else 131, obj_motion_speed 0.05, wait 30 (then KH2's event; G: fade out 30)
        hl_motion(o, mi, o->air ? 132 : 131, 0, false);
        o->mspeed = 0.05f, o->dead_t = 0, o->fade = 0;
        o->wish_on = false, o->dive = false, o->zk_on = false;
        for (int j = 0; j < HL_DT_ORBS; j++) hl_dt_orb_end(o, j);  // (G: its orbs go with it)
        return true;
    default: return false;
    }
}

// is Sora "in the air" for its picks (V obj_is_air(target)): the glue sets tgt[1] = his feet; GUESS: 60 cm over its floor
static inline bool hl_dt_tgt_air(const HlObj *o, const float tgt[3]) { return tgt[1] > o->pos[1] + 60.0f; }

// -> 1 the act is over, 0 runs on, -1 not one of its acts here
static int hl_dt_frame(HlObj *o, const HlMotIf *mi, const float tgt[3]) {
    const HlKind *k = hl_kind(o);
    switch (o->act) {
    case HLA_DT_BATTLE_START:
        if (o->ph == 0) {
            hl_turn_at(o, hl_yaw_to(o->pos, tgt), hl_turn_of(o));
            if (--o->timer > 0) return 0;
            hl_dt_mot(o, mi, 231, false);  // the roar (V: frame triggers 8..16 effects @36..40, SE 241041 @58)
            o->ph = 1, o->ev |= HLE_ATK;
            return 0;
        }
        if (o->ph == 1) {  // V: till obj_motion_check_trigger(1) (GUESS: its frame trigger 9 @60), obj_set_stealth, idle
            if (o->clock < 60 && !o->ended) return 0;
            o->dt_stealth = 0;
            hl_motion(o, mi, HLM_IDLE, 0, true);
            o->ph = 2, o->timer = 70;
            return 0;
        }
        return --o->timer <= 0;
    case HLA_MODE_BATTLE: case HLA_MODE_REVENGE: case HLA_DT_ATTACK: case HLA_DT_SHORT: case HLA_DT_LONG: case HLA_DT_WEAK:
        return 1;
    case HLA_IDLE: return 1;
    case HLA_IDLE_TIME:
        hl_turn_at(o, hl_yaw_to(o->pos, tgt), 0.01f);  // (V obj_turn_dir(.., 0.01): GUESS rad / frame)
        return --o->timer <= 0;
    case HLA_MOVE_TARGET: case HLA_MOVE_BACK:
        if (hl_mover_frame(o, mi, tgt)) { hl_motion(o, mi, HLM_IDLE, (float)k->blend, true); return 1; }
        return 0;
    case HLA_DT_MOVE_ANGLE: {
        float d = o->tgt_d;
        if (o->timer <= 0) { hl_motion(o, mi, HLM_IDLE, (float)k->blend, true); return 1; }
        if (o->slot != k->run_slot) hl_motion(o, mi, k->run_slot, (float)k->blend, true);
        if (!o->mv_stop && ((!o->mv_out && d < o->mv_lim) || (o->mv_out && d > o->mv_lim))) o->timer = 30, o->mv_stop = true;  // V "stop?"
        float want = hl_yaw_to(o->pos, tgt);
        if (o->timer > 30) want += (o->mv_a + o->mv_add) * HL_PI / 180.0f;  // (V: roty(rad(s8 + s12 x frametime)); G: the sign of roty)
        hl_turn_at(o, want, 0.05f);
        o->timer -= 1;
        return 0;
    }
    case HLA_DT_MOVE_CENTER: {
        if (o->timer <= 0 || hl_flat(o->pos, o->center) < 600.0f) { hl_motion(o, mi, HLM_IDLE, (float)k->blend, true); return 1; }
        if (o->slot != k->run_slot) hl_motion(o, mi, k->run_slot, (float)k->blend, true);
        hl_turn_at(o, hl_yaw_to(o->pos, o->center), hl_turn_of(o));
        o->timer -= 1;
        return 0;
    }
    case HLA_DT_STEP:
        if (o->ph == 0) {
            if (!o->ended) return 0;
            hl_motion(o, mi, HLM_IDLE, 0, true);
            o->ph = 1;
        }
        return 1;
    case HLA_DT_HOP:
        if (o->ph == 0) {
            o->vf *= 0.98f;
            if (o->air) return 0;
            hl_dt_mot(o, mi, HLM_LAND, false);
            o->ph = 1;
            return 0;
        }
        if (!o->ended) return 0;
        hl_dt_mot(o, mi, HLM_IDLE, true);
        return 1;
    case HLA_ATK_CRAW:
        if (!o->ended) return 0;
        if (o->ph == 0) { hl_motion(o, mi, 202, 0, false); o->ph = 1; return 0; }
        hl_motion(o, mi, HLM_IDLE, 0, true);
        return 1;
    case HLA_DT_CALL_ZAKO:
        if (!o->ended) return 0;
        hl_dt_mot(o, mi, HLM_IDLE, true);
        return 1;
    case HLA_DT_ONLY_RIP:
        if (!o->ended) return 0;
        if (o->ph == 0) {
            int m = hl_dt_tgt_air(o, tgt) ? 211 : o->tgt_d < 600.0f ? 210 : 209;
            hl_motion(o, mi, m, 0, false);
            o->ph = 1, o->ev |= HLE_ATK;
            return 0;
        }
        hl_dt_mot(o, mi, HLM_IDLE, true);
        return 1;
    case HLA_DT_ATK_RIP:
        if (!o->ended) return 0;
        if (o->ph == 0) {  // a move ended (the windup 208 or one of the five)
            if (o->rip_n >= 5 && o->rip_mot != 211) {
                hl_motion(o, mi, 212, 0, false);  // V: the rip's end
                o->ph = 1;
                return 0;
            }
            int m;
            if (o->rip_mot == 211) m = 209;  // (V: 211 is always followed by 209 in the same move)
            else {
                o->rip_n++;
                if (hl_dt_tgt_air(o, tgt) || o->tgt_d > 960.0f) m = hl_rnd(o) < 0.5f ? 211 : 209;
                else m = hl_rnd(o) < 0.5f ? 210 : 209;
            }
            o->rip_mot = m;
            hl_motion(o, mi, m, 0, false);
            o->ev |= HLE_ATK;
            return 0;
        }
        hl_dt_mot(o, mi, HLM_IDLE, true);
        return 1;
    case HLA_DT_REVENGE: return 1;  // (it started its pick at once)
    case HLA_DT_AIR_REVENGE:
        if (o->ph == 0) {
            if (!o->ended) return 0;
            if (!o->air) { hl_dt_mot(o, mi, HLM_IDLE, true); return 1; }
            hl_motion(o, mi, 4, 16.0f, true);  // (V: sysobj_motion_change(4, 16): the fall)
            o->ph = 1;
            return 0;
        }
        if (o->air) return 0;
        hl_dt_mot(o, mi, HLM_IDLE, true);
        return 1;
    case HLA_DT_STEALTH:
        if (o->clock < 60 && !o->ended) return 0;  // (as battle_start's roar: GUESS trigger 1 = its frame trigger 9 @60)
        o->dt_stealth = 0;
        hl_motion(o, mi, HLM_IDLE, 0, true);
        return 1;
    case HLA_DT_STEALTH_DMG: return o->ended;
    case HLA_DT_DOWN_SHOCK: return hl_dt_ds_frame(o, mi, tgt);  // (s324 boss3)
    case HLA_DT_CRAW_HIT: return hl_dt_cw_frame(o, mi);
    case HLA_DT_CHAND_REF: return 1;
    case HLA_DEAD:
        o->dead_t += 1;
        if (o->dead_t == 30) o->fade = -1, o->fade_n = 30;  // (G: KH2's event takes over here; we fade it out)
        if (o->dead_t >= 60) { o->ev |= HLE_GONE; o->used = false; }
        return 0;
    case HLA_LEAVE: return -1;
    default: return 1;  // (an act of another table: never started for it)
    }
}

// OBJ_DAMAGE (V L561-ish of B_BB110, super armour): no flinch; a reaction hit (class > 1) starts mode_revenge. A blow (reaction class
// 4) that is a combo finisher while stealthed (W4512 == 0): self_blow (exec_reaction blow 16) + stealth_damage, push mode_revenge.
// GUESS (act priorities, hl_dt_prio): it does not replace atk_craw / atk_rip (200); a running only_rip / call_dark_zako /
// battle_start is not restarted either (else Sora's combo would re-start its counter every hit)
static void hl_dt_damage(HlObj *o, const HlMotIf *mi, int cls, bool front, const float tgt[3]) {
    (void)front;
    if (cls <= 1) return;
    int busy = hl_dt_prio(o->act);
    bool stuck = o->act == HLA_DT_ONLY_RIP || o->act == HLA_DT_CALL_ZAKO || o->act == HLA_DT_BATTLE_START || o->act == HLA_DT_STEALTH_DMG;
    if (cls == 4 && o->in_finish && o->dt_stealth == 0 && o->act != HLA_DT_STEALTH_DMG && !o->air) {
        hl_act_clear(o);
        o->wish_on = false, o->dive = false;
        hl_motion(o, mi, HLM_BLOW_F, 0, true);  // (V: blow 16; its landing 17; G: KH2 picks no back blow for it)
        o->air = true, o->vy = sqrtf(2.0f * 0.40816f * 60.0f), o->vf = -4.0f;  // (G: the engine blow's rise / slide)
        o->nc_next = HLM_BLOW_F_LAND, o->nocontrol = true, o->ev |= HLE_HURT;
        o->act = HLA_DT_STEALTH_DMG, o->ev |= HLE_ACT;
        hl_act_push(o, HLA_MODE_REVENGE);
        return;
    }
    if (busy > 100 || stuck || o->nocontrol) return;
    hl_act_clear(o);
    hl_act_start(o, mi, tgt, HLA_MODE_REVENGE);
}

// (s324 boss1, LAB ONLY) set its HP to pct % of its max (the glue's "boss hp <pct>" line: test the < 66 % phase / a kill quickly)
static void hl_dt_set_pct(HlObj *o, float pct) {
    if (!o->used || o->hp <= 0) return;
    int hp = (int)((float)o->hp_max * pct / 100.0f + 0.5f);
    o->hp = hp < 1 ? 1 : hp > o->hp_max ? o->hp_max : hp;
}
// (s324 boss2, LAB ONLY) the revenge count now (the glue's "boss rv <n>": test the revenge without 100 points of hits)
static void hl_dt_set_rv(HlObj *o, float v) { if (o->used) o->rv = v < 0 ? 0 : v; }
// (s324 boss2, LAB ONLY) break its stealth as KH2's turn_revenge / chandelier do (V L1144: W4512 = 1, obj_reset_stealth)
static void hl_dt_unstealth(HlObj *o) { if (o->used) o->dt_stealth = 1, o->dt_nost = 0; }

// ---- (s324 seph1) the second KH2 boss: Sephiroth (N_HB630), sora_boss_seph.h
#include "sora_boss_seph.h"
#include "sora_boss_lw.h"  // (s324 lw1: the third KH2 boss, Lingering Will B_EX420)

// (s324 seph1) the boss table the core dispatches by (sora_heartless_core.h HlBoss): Dark Thorn's row = the functions it called by name
static const HlBoss HL_BOSSES[] = {
    {HL_DTHORN, hl_dt_spawn, hl_dt_frame1, hl_dt_enter, hl_dt_frame, hl_dt_damage, hl_dt_rv_add, hl_dt_craw_landed, false},
    {HL_SEPH, hl_sp_spawn, hl_sp_frame1, hl_sp_enter, hl_sp_frame, hl_sp_damage, hl_sp_rv_add, hl_sp_landed, true},
    {HL_LWILL, hl_lw_spawn, hl_lw_frame1, hl_lw_enter, hl_lw_frame, hl_lw_damage, hl_lw_rv_add, hl_lw_landed, true},  // (s324 lw1)
};
static const HlBoss *hl_boss_of(int kind) {
    for (size_t i = 0; i < sizeof HL_BOSSES / sizeof *HL_BOSSES; i++)
        if (HL_BOSSES[i].kind == kind) return &HL_BOSSES[i];
    return NULL;
}
