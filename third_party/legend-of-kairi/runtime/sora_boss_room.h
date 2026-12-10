// (s324 boss3) Dark Thorn's ballroom acts in Legend of Kairi: atk_craw_hit (the grab's carry + throw, atkp 535), down_shock_start
// (the wall jump onto KH2's chandelier F_BB050 and its spin, atkp 536) and chandelier_ref (Sora's Guard / Reflect knocks it off the
// spinning chandelier: KH2's way to break its stealth). Pure C (no BotW / Windows calls): included by sora_boss_core.h before its act
// bodies. The glue (sora_boss_room_glue.h) draws the chandelier, holds / throws Sora and lands the hits. Live key `bossroom` (default 0):
// 0 = boss2's Dark Thorn exactly (the stand-ins atk_rip / atk_craw for down_shock_start, the grab only grabs).
//
// KH2 FACTS (V = verified in the player's own KH2 data; sb/s324/boss3/decode has the reads):
//   B_BB110 script (sb/s324/boss1/decode/B_BB110.lite.txt): OBJ_ATTACK L996 (the grab atkp 383 hits the player -> act atk_craw_hit,
//     push mode_battle), atk_craw_hit L5695, down_shock_start L8987 (first_jump L9047, wall_jump L9225, hold L9417, look L9559,
//     spin L9622 + its attack thread L9728, go_down L10040), chandelier_ref L10096, mode_battle L11545 / mode_revenge L11949 /
//     attack L10897 (W4524 = 1 after atk_rip -> down_shock_start next).
//   F_BB050 (the chandelier) script, decoded here from its own mdlx (sb/s324/boss3/decode/F_BB050.lite.txt): down_shock_ride L4657,
//     atk_boss_spin L4780 (+ push up), up L3405 / L3425 (161, then back to its place), atk_self_ref L4835 (-> up).
//   bb05 spawns (sb/s324/boss2/ard/bb05, Dark Thorn's fight = map program 0x4F m_53 + m_54, btl program 0x4F b_41): B_BB110 at
//     (0, 0, -800), the chandelier (entry 0x284 = 644) at (0, -1500, 0): 15 m over the room's origin (KH2 -y = up).
//   mset frame triggers (sb/s324/boss1/dthorn_motinfo.txt, trig.py on F_BB050.mset): obj_motion_check_trigger(n) = frame trigger
//     type 8 + n (V KH2 FM exe: re:0x42D230 tests bit (1 << (n - 1)) of +0x2AD, set by FUN_14040dd70 cases 9..12).
//     Dark Thorn 206 trigger 1 @12, 207 trigger 1 @70; chandelier 203 trigger 1 @70 / trigger 4 @258, 201 trigger 1 @8, 201 effect 18
//     + trigger 2 @32.
//   atkp (00battle.bin, heartless0/atkp.py): 535 Power 150 reaction 4; 536 Power 200 reaction 4 Interval 60 RefactSelf 0 (Guard
//     reflects it) ReflectRange 190; 537 (Sora's chandelier spin RC) / 583 (Sora's turn_revenge RC): Sora's reaction commands, NOT built.
//   bakes (sorabake, sb/s324/boss3/bake): chandelier 201 root y 0 -> -1500 over frames 12..48 (its drop), 161 root +1450 (its rise),
//     its bone 12 x (412.02, 0, 0) during 203 = 160..167 cm over its origin, 11..47 cm off its axis (the spin attack's place).
#pragma once

#ifdef SORA_HL_HOST_TABLES  // (s324 dttears: Tears fills these 5 from its bake of the player's bb05.ard / B_BB110 + F_BB050 mset, KH2FREE)
static float g_hl_dt_room_n[5];
#define HL_DT_ROOM_SPAWN g_hl_dt_room_n[0]
#define HL_CH_REST_Y g_hl_dt_room_n[1]
#define HL_DT_SPIN_ON g_hl_dt_room_n[2]
#define HL_DT_SPIN_OFF g_hl_dt_room_n[3]
#define HL_DT_HOLD_T1 g_hl_dt_room_n[4]
#define HL_DT_SPIN_IV ((float)HL_DT_ROOM_ATKP[1].interval)
#else
#define HL_DT_ROOM_SPAWN 800.0f  // V: b_41 B_BB110 at (0, 0, -800): 8 m from the room's origin
#define HL_CH_REST_Y 1500.0f      // V: m_54 F_BB050 at (0, -1500, 0): 15 m over it
#define HL_DT_HOLD_T1 12.0f       // V: 206 trigger 1 @12 (hold: the ride starts)
#endif
#define HL_DT_CARRY_SPD 16.0f    // V L5695: obj_set_movement(dir, 16) for at most 600 frames, until nearer than 16 (GUESS: cm / frame)
#define HL_DT_THROW_SPD 40.0f    // GUESS: Sora's flight speed (KH2 moves him by his capture motion 253's root, not read)
#define HL_DT_THROW_HIT 220.0f   // V L6378: the wall hit (atkp 535) when he is nearer than 220 to the throw point
#define HL_DT_SPIN_R 600.0f      // V L9775: attack_set_radius(536, 600, 350)
#define HL_DT_SPIN_H 350.0f      //   (GUESS: 350 = its half height round the bone point)
#ifndef SORA_HL_HOST_TABLES
#define HL_DT_SPIN_ON 70.0f      // V: 207 trigger 1 @70 starts the attack thread
#define HL_DT_SPIN_OFF 258.0f    // V: the chandelier 203 trigger 4 @258 frees it
#define HL_DT_SPIN_IV 60.0f      // V: atkp 536 Interval 60
#endif

// the room acts' atkp rows (V 00battle; Tears' host tables leave them 0 = no hit): 535 the throw's wall hit, 536 the spin (Interval 60)
HL_TAB HlAtkp HL_DT_ROOM_ATKP[2] = {HLD(535, 150, 4, 0, 0, 0, 0, 0), HLD(536, 200, 4, 0, 0, 0, 60, 0)};
// the chandelier's motion facts (the glue's bake: NULL = no bake = no down_shock_start); the key `bossroom` at Dark Thorn's spawn
static const HlMotIf *g_hl_ch_mi;
static int g_hl_dt_room;

// the chandelier's acts (V F_BB050: idle 0 at its place; down_shock_ride 201 then ride 152; atk_boss_spin 203 then up; up 161)
enum { HL_CH_REST = 0, HL_CH_DOWN, HL_CH_RIDE, HL_CH_SPIN, HL_CH_UP };
static const char *const HL_CH_NAME[5] = {"rest", "down_shock_ride", "ride", "atk_boss_spin", "up"};

// room events for the glue (o->room_ev, cleared each tick by the glue)
enum { HLR_CARRY = 1, HLR_THROW = 2, HLR_SPIN_ON = 4, HLR_SPIN_OFF = 8, HLR_CH = 16, HLR_REF = 32, HLR_DOWN = 64 };

// KH2 room coordinates (x, y down, z; cm) -> LoK cm. Room +z = room_yaw; KH2 x = the mod's +x left (hl_root_apply's rule, GUESS)
static void hl_dt_room_pt(const HlObj *o, float kx, float ky, float kz, float out[3]) {
    float fx = sinf(o->room_yaw), fz = cosf(o->room_yaw);
    out[0] = o->center[0] + kz * fx + kx * fz, out[1] = o->center[1] - ky, out[2] = o->center[2] + kz * fz - kx * fx;
}
static float hl_dt_room_z(const HlObj *o) {  // its own room z
    return (o->pos[0] - o->center[0]) * sinf(o->room_yaw) + (o->pos[2] - o->center[2]) * cosf(o->room_yaw);
}
// at its spawn (hl_dt_spawn, key on): KH2's room = 8 m ahead of it (V b_41: its spawn 8 m from the origin; GUESS: toward Sora = the
// room's +z), the chandelier at its place
static void hl_dt_room_spawn(HlObj *o) {
    o->dt_room = g_hl_dt_room != 0;
    if (!o->dt_room) return;
    o->dt_chand = g_hl_ch_mi != NULL && g_hl_ch_mi->frames && g_hl_ch_mi->frames(g_hl_ch_mi->ctx, 203) > 0;
    o->room_yaw = o->face;
    o->center[0] = o->pos[0] + sinf(o->face) * HL_DT_ROOM_SPAWN, o->center[1] = o->pos[1];
    o->center[2] = o->pos[2] + cosf(o->face) * HL_DT_ROOM_SPAWN;
    o->ch_act = HL_CH_REST, o->ch_slot = 0, o->ch_clock = 0, o->ch_y = o->ch_y0 = 0, o->ch_face = o->face;
}
static void hl_dt_ch_origin(const HlObj *o, float out[3]) {
    out[0] = o->center[0], out[1] = o->center[1] + HL_CH_REST_Y + o->ch_y, out[2] = o->center[2];
}

// ---- the chandelier's own act runner (one KH2 frame)
static float hl_ch_root_y(int slot, float c) {
    float p[3] = {0, 0, 0};
    if (g_hl_ch_mi && g_hl_ch_mi->root_at && g_hl_ch_mi->root_at(g_hl_ch_mi->ctx, slot, c, p)) return p[1];
    return 0;
}
static void hl_ch_set(HlObj *o, int act) {
    static const int16_t SLOT[5] = {0, 201, 152, 203, 161};
    o->ch_act = act, o->ch_slot = SLOT[act], o->ch_clock = 0, o->ch_ended = false, o->ch_y0 = o->ch_y;
    if (act == HL_CH_REST) o->ch_y = o->ch_y0 = 0;
    o->room_ev |= HLR_CH;
}
static void hl_ch_frame(HlObj *o) {
    if (!o->dt_chand || !g_hl_ch_mi) return;
    float n = hl_frames(g_hl_ch_mi, o->ch_slot, 60);
    bool loop = o->ch_act == HL_CH_REST || o->ch_act == HL_CH_RIDE;
    o->ch_clock += 1;
    if (o->ch_clock >= n) {
        if (loop) o->ch_clock -= n;
        else o->ch_clock = n, o->ch_ended = true;
    }
    switch (o->ch_act) {
    case HL_CH_DOWN:  // V L4657: 201 until its trigger 1 (@8), then ride 152. GUESS: it plays 201 to frame 48, the end of its root
        // drop (V bake: 0 at 12, -900 at 24, -1470 at 36, -1500 at 48 = its whole 15 m height: it comes down to the floor); cut at 8 it
        // never comes down, and its up act (161) climbs back 14.5 m
        o->ch_y = o->ch_y0 + hl_ch_root_y(201, o->ch_clock);
        if (o->ch_clock >= 48.0f) { float y = o->ch_y; hl_ch_set(o, HL_CH_RIDE); o->ch_y = o->ch_y0 = y; }
        break;
    case HL_CH_SPIN:  // V L4780: 203 to its end, then up (pushed by its listener L4818)
        if (o->ch_ended) { float y = o->ch_y; hl_ch_set(o, HL_CH_UP); o->ch_y = o->ch_y0 = y; }
        break;
    case HL_CH_UP:  // V L3425: 161 (its root climbs 14.5 m), then obj_set_pos (0, -1500, 0) = its place, motion 0
        o->ch_y = o->ch_y0 + hl_ch_root_y(161, o->ch_clock);
        if (o->ch_ended) hl_ch_set(o, HL_CH_REST);
        break;
    default: break;
    }
}
// the spin's attack (atkp 536) is live now (V: from 207 trigger 1 @70 until the chandelier's 203 trigger 4 @258)
static inline bool hl_dt_spin_live(const HlObj *o) {
    return o->used && o->act == HLA_DT_DOWN_SHOCK && o->ph == 7 && o->ch_act == HL_CH_SPIN && o->clock >= HL_DT_SPIN_ON &&
           o->ch_clock < HL_DT_SPIN_OFF;
}
// its place without the bake's bone (the host tests; the glue uses the chandelier's bone 12 x (412, 0, 0)): 165 cm over its origin (V bake)
static void hl_dt_spin_at(const HlObj *o, float out[3]) {
    hl_dt_ch_origin(o, out);
    out[1] += 165.0f;
}
// is Sora's part (feet p, part h / r) inside the spin's attack centred at c? (GUESS shape: a cylinder r 600, +-350 round c)
static bool hl_dt_spin_hits(const float c[3], const float p[3], float part_h, float part_r) {
    float y = p[1] + part_h;
    return hypotf(p[0] - c[0], p[2] - c[2]) <= HL_DT_SPIN_R + part_r && y >= c[1] - HL_DT_SPIN_H - part_r && y <= c[1] + HL_DT_SPIN_H + part_r;
}

// ---- atk_craw_hit (V L5695): the grab landed. The glue calls this on atkp 383's hit on Sora (V OBJ_ATTACK: the player, not blocked)
static bool hl_dt_craw_landed(HlObj *o, const HlMotIf *mi, const float tgt[3]) {
    if (!o->used || !o->dt_room || o->act != HLA_ATK_CRAW || o->cw_ph == 1 || o->cw_ph == 2) return false;
    hl_act_start(o, mi, tgt, HLA_DT_CRAW_HIT);
    hl_act_push(o, HLA_MODE_BATTLE);
    return true;
}
static void hl_dt_cw_enter(HlObj *o, const HlMotIf *mi) {  // V: Sora on bone 71 (capture 252), carry motion 203, 600 frames at 16
    hl_motion(o, mi, 203, 0, true);
    o->cw_ph = 1, o->timer = 600, o->ph = 0;
    hl_dt_room_pt(o, -297.0f, -250.0f, -2250.0f, o->cw_pt);  // V L5902: the throw's point (KH2 -y = up: 2.5 m up the far wall)
    o->room_ev |= HLR_CARRY, o->ev |= HLE_ATK;
}
static int hl_dt_cw_frame(HlObj *o, const HlMotIf *mi) {
    if (o->ph == 0) {
        float dx = o->center[0] - o->pos[0], dz = o->center[2] - o->pos[2], d = hypotf(dx, dz);
        if (o->timer > 0 && d >= HL_DT_CARRY_SPD) {  // V L5836: to the room's origin
            o->pos[0] += dx / d * HL_DT_CARRY_SPD, o->pos[2] += dz / d * HL_DT_CARRY_SPD;
            hl_turn_at(o, atan2f(dx, dz), hl_turn_of(o));  // (GUESS: it faces the way it walks; obj_set_movement does not turn)
            o->timer -= 1;
            return 0;
        }
        o->face = hl_yaw_to(o->pos, o->cw_pt);  // V L5902: obj_set_dir at the point, Sora capture 253, motion 204
        hl_motion(o, mi, 204, 0, false);
        o->ph = 1;
        return 0;
    }
    if (o->ph == 1) {
        // V: "attach_wait" until Sora's capture 253 lets him go. GUESS: at 204 frame 14 (its throw SE 241033, the mset trigger 8 there)
        if (o->cw_ph == 1 && o->clock >= 14.0f) o->cw_ph = 2, o->room_ev |= HLR_THROW;
        if (!o->ended) return 0;
        hl_motion(o, mi, HLM_IDLE, 0, true);  // V: sysobj_motion_push(0), then L3369(100)
        o->ph = 2, o->timer = 100;
        return 0;
    }
    return --o->timer <= 0;
}

// ---- down_shock_start (V L8987)
static void hl_dt_ds_enter(HlObj *o, const HlMotIf *mi) {
    o->dt_rip = 0;      // V: W4524 = 0 (L1485 == 0: GUESS always, its "no reaction" flag W292 is not set in LoK)
    o->nocoll = true;   // V: method_obj_disable_collision(10)
    o->ph = 0;
    // V L9047 first_jump: at the wall (0, 0, -2000) when its room z > 0, else (0, 0, 2000) (GUESS: which branch is which)
    float w[3];
    hl_dt_room_pt(o, 0, 0, hl_dt_room_z(o) > 0 ? -2000.0f : 2000.0f, w);
    memcpy(o->pt, w, sizeof o->pt);
    hl_motion(o, mi, 159, (float)hl_kind(o)->blend, false);
    o->timer = hl_frames(mi, 159, 48) - 4.0f;
    o->ev |= HLE_ATK;
}
static void hl_dt_ds_attach(HlObj *o) {  // obj_attach(chandelier, 16384): it rides the chandelier's origin
    float c[3];
    hl_dt_ch_origin(o, c);
    memcpy(o->pos, c, sizeof c);
    o->air = false, o->vy = o->vf = 0;
}
static int hl_dt_ds_frame(HlObj *o, const HlMotIf *mi, const float tgt[3]) {
    switch (o->ph) {
    case 0:  // first_jump: 159 for its length - 4, turning at the wall 0.08 / frame; fade out 4, to its end
        if (o->timer > 0) { hl_turn_at(o, hl_yaw_to(o->pos, o->pt), 0.08f); o->timer -= 1; return 0; }
        if (o->fade == 0 && o->alpha > 0) o->fade = -1, o->fade_n = 4;
        if (!o->ended) return 0;
        o->ph = 1, o->timer = 30, o->pt2[2] = hl_dt_room_z(o);  // (its room z: the wall_jump's side)
        return 0;
    case 1: case 3:  // L3369(30)
        if (--o->timer > 0) return 0;
        if (o->ph == 1) {  // V L9225 wall_jump: room z > 0 -> at (0, -900, -1900) facing (0, -900, -2500), else (0, -900, 2650) facing
            // (0, -900, 2700) (GUESS: the branch reading); 160, fade in 4, its length - 8, fade out 4, to its end
            bool pz = o->pt2[2] > 0;
            float p[3], f[3];
            hl_dt_room_pt(o, 0, -900.0f, pz ? -1900.0f : 2650.0f, p);
            hl_dt_room_pt(o, 0, -900.0f, pz ? -2500.0f : 2700.0f, f);
            memcpy(o->pos, p, sizeof p);
            o->face = hl_yaw_to(p, f), o->aloft = true, o->air = false;
            hl_motion(o, mi, 160, 0, false);
            o->alpha = 0, o->fade = 1, o->fade_n = 4;
            o->ph = 2, o->timer = hl_frames(mi, 160, 40) - 8.0f;
            return 0;
        }
        // V L9417 hold: the chandelier's down_shock_ride; 206 at the chandelier's place, fade in 4, until its trigger 1 (@12)
        hl_ch_set(o, HL_CH_DOWN);
        o->ch_face = o->face;  // (V: the chandelier takes its direction at its trigger)
        hl_dt_ds_attach(o);
        hl_motion(o, mi, 206, 0, false);
        o->alpha = 0, o->fade = 1, o->fade_n = 4;
        o->ph = 4;
        o->room_ev |= HLR_DOWN, o->ev |= HLE_ATK;
        return 0;
    case 2:
        if (o->timer > 0) { o->timer -= 1; return 0; }
        if (o->fade == 0 && o->alpha > 0) o->fade = -1, o->fade_n = 4;
        if (!o->ended) return 0;
        o->ph = 3, o->timer = 30;
        return 0;
    case 4:  // until 206's trigger 1, then hold 161 on the chandelier (attached to its origin) to its end
        if (o->clock < HL_DT_HOLD_T1 && !o->ended) return 0;
        hl_motion(o, mi, 161, 0, false);
        o->ph = 5;
        return 0;
    case 5:
        if (!o->ended) return 0;
        o->ph = 6, o->timer = 120;  // V L9559 look: up to 120 frames, until Sora is nearer than 900 (flat)
        return 0;
    case 6:
        o->timer -= 1;
        if (o->timer > 0 && hl_flat(o->pos, tgt) >= 900.0f) return 0;
        hl_ch_set(o, HL_CH_SPIN);  // V L9622: the chandelier's atk_boss_spin, 207; the attack from its trigger 1
        hl_motion(o, mi, 207, 0, false);
        o->ph = 7, o->spin_cool = 0, o->ev |= HLE_ATK;
        return 0;
    case 7:
        if (!o->ended) return 0;
        // V L10040 go_down: detach, collision back, 162, then 4 until it lands, idle
        o->nocoll = false, o->aloft = false;
        hl_motion(o, mi, 162, 0, false);
        o->ph = 8;
        return 0;
    case 8:
        if (!o->ended) return 0;
        if (o->air) { if (o->slot != HLM_FALL) hl_motion(o, mi, HLM_FALL, 0, true); return 0; }  // (G: on the floor = landed at once)
        hl_motion(o, mi, HLM_IDLE, 0, true);
        return 1;
    default: return 1;
    }
}

// ---- chandelier_ref (V L10096): Sora reflected the spin while it rides the chandelier (V L4184: attack_is_reflect + obj_is_attach)
static bool hl_dt_chand_ref(HlObj *o, const HlMotIf *mi) {
    if (!o->used || o->act != HLA_DT_DOWN_SHOCK || o->ph < 5 || o->ph > 7) return false;
    bool was = o->dt_stealth == 0;
    o->dt_stealth = 1, o->dt_nost = 0;  // V: W4512 = 1, W4516 = 0 (stealthed: obj_reset_stealth + effects 58..66: NOT drawn, no pack rows)
    o->nocoll = false, o->aloft = false;  // V: obj_detach, reset_collision(10)
    hl_ch_set(o, HL_CH_UP);  // V: the chandelier's atk_self_ref -> up (L4835 -> L3425)
    // V: dir = -(its facing), y 20, w 100, motion 16, obj_blow. GUESS units: 2 cm / frame up, 10 back; from its hang height (~6.5 m:
    // its 161 / 207 poses' root, V bake) it falls
    o->pos[1] += 600.0f;
    o->air = true, o->vy = 2.0f, o->vf = -10.0f;
    hl_motion(o, mi, HLM_BLOW_F, 0, true);
    o->nc_next = HLM_BLOW_F_LAND, o->nocontrol = true, o->ev |= HLE_HURT;
    o->act = HLA_DT_CHAND_REF, o->ph = 0, o->ev |= HLE_ACT;  // (the queue stays: V obj_act_start)
    o->room_ev |= HLR_REF;
    return was;
}

// ---- one KH2 frame (hl_dt_frame1): the chandelier, its ride, the spin's countdown
static void hl_dt_room_frame1(HlObj *o) {
    if (!o->dt_room) return;
    hl_ch_frame(o);
    if (o->act == HLA_DT_DOWN_SHOCK && o->ph >= 4 && o->ph <= 7) hl_dt_ds_attach(o);
    if (o->spin_cool > 0) o->spin_cool -= 1;
    bool live = hl_dt_spin_live(o);
    if (live != o->spin_was) o->room_ev |= live ? HLR_SPIN_ON : HLR_SPIN_OFF;
    o->spin_was = live;
    // left the act mid-carry (a finisher's stealth_damage, the revenge, dead): Sora is let go (the glue drops him)
    if (o->cw_ph == 1 && o->act != HLA_DT_CRAW_HIT) o->cw_ph = 3;
    // left down_shock_start in the air (the revenge / dead): back on the floor, hittable (G)
    if (o->act != HLA_DT_DOWN_SHOCK && (o->nocoll || o->aloft)) {
        o->nocoll = false;
        if (o->aloft) o->aloft = false, o->air = o->pos[1] > o->floor_y + 1.0f;
    }
}
