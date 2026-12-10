// (s324 seph1) KH2 Final Mix's Sephiroth (obj N_HB630, enmp 140) in Legend of Kairi, STAGE 1: his opener and his first attacks.
// Pure C, no BotW / Windows calls: included by sora_boss_core.h (it uses HlObj and the core's act runner); reached through the core's
// boss table (hl_boss_of). The glue (sora_heartless.h) spawns / draws / hits him like Dark Thorn; the live key `seph` gates it there.
//
// Source (KH2 FACTS ONLY from the player's own KH2 data + the KH2 FM exe, V = verified there): D:/KH2Extract/kh2_sixth/original/obj/
// N_HB630.bdx decoded with OpenKh.Command.Bdxio + vmlite (sb/s324/bossrecon/N_HB630.{rb.bdscript,lite.txt}), its mset triggers
// (sb/s324/bossrecon/N_HB630.trig.txt), 00battle.bin enmp 140 / atkp rows, KH2 FM exe Ghidra headless (sb/s324/seph1/gh/out).
// recon/s324/S324_HELPER_SEPH1.md has the act table and every line number.
// Stage 1 = OBJ_MAIN (battle_start -> atk_split_flash), mode_battle_boss -> btl_normal, mode_revenge_boss -> rvg_normal, OBJ_DAMAGE's
// phases (counted; btl_hard / btl_super_hard / power_up are STAGE 2: btl_normal stands in for them, GUESS), OBJ_ATTACK (atk_upper's
// hit -> atk_air_slash), atk_spin_slash, atk_upper, atk_air_slash, atk_split_flash, move_warp, move_walk_target, idle, revenge, dead.
// Not built here: the Reaction Command 664 "Block" (SKIPPED by the user s324: split_flash just hits). (s324 seph2) Stage 2 = KH2's
// phase picks, power_up, Heartless Angel, Shadow Flare, Meteor, the fire wall, the run / roll / slide / hop moves: sora_boss_seph2.h,
// for a Sephiroth made with the key seph 2 (o->sp_stage 2); with seph 1 every line here runs as in stage 1.
#pragma once

// (s324 seph2) stage 2 (sora_boss_seph2.h, included at the end): the key seph's stage (1 / 2), copied into o->sp_stage at his spawn
static int g_hl_sp_stage = 1;
static void hl_sp2_frame1(HlObj *o, const float tgt[3]);
static bool hl_sp2_enter(HlObj *o, const HlMotIf *mi, const float tgt[3]);
static int hl_sp2_frame(HlObj *o, const HlMotIf *mi, const float tgt[3]);
static void hl_sp2_super(HlObj *o, const HlMotIf *mi, const float tgt[3]);

// act priorities (V: the act_table_add first words, low 16 bits: move_warp / revenge 300, atk_spin_slash / atk_upper / atk_split_flash
// 200; atk_air_slash GUESS 200 as its neighbours; the rest 100). Same GUESS meaning as Dark Thorn's hl_dt_prio
static int hl_sp_prio(int act) {
    switch (act) {
    case HLA_SP_SPIN: case HLA_SP_UPPER: case HLA_SP_AIR: case HLA_SP_SPLIT: return 200;
    case HLA_SP_ANGEL: case HLA_SP_FLARE_S: case HLA_SP_FLARE_L: case HLA_SP_METEOR: case HLA_SP_FAIGA: return 200;  // (s324 seph2, V)
    case HLA_SP_WARP: case HLA_DT_REVENGE: case HLA_DEAD: case HLA_LEAVE: case HLA_SP_POWER: return 300;  // (seph2: power_up 65836, V)
    default: return 100;
    }
}
static inline float hl_sp_rate(const HlObj *o) { return o->hp_max > 0 ? (float)o->hp / (float)o->hp_max : 0; }
#define HL_SP_HARD 0.7f   // V: init arg -> W+64 (OBJ_DAMAGE: W24 0 and the HP rate under it -> W24 1)
#define HL_SP_SUPER 0.3f  // V: init arg -> W+68 (W24 1 and under it -> W24 2)
// (s325 sephtears, Tears of the Keyblade) SORA_HL_HOST_TABLES (sora_heartless_core.h): Tears fills the KH2 data-file numbers below from
// its bake of the player's own KH2 (enmp 140's level, his mset triggers, the slots with the revenge trigger 28; the KH2FREE rule);
// BotW compiles exactly the old tokens. HL_SP_M(name, v) = a frame of his mset (V N_HB630.trig.txt: t16 / t17 = the script's range
// 1 / 2, t22 = turn to the target, t9 = obj_motion_check_trigger(1), t23 param 1 = 205's rise); HL_SP_LOOP(mi, slot, v) = a motion's
// loop start (Tears: the player's motion bake through the core's own HlMotIf.loop).
#ifdef SORA_HL_HOST_TABLES
enum { HLSPM_SPIN_A0, HLSPM_SPIN_A1, HLSPM_SPIN_B0, HLSPM_SPIN_B1, HLSPM_UP_R1, HLSPM_UP_T, HLSPM_AIR_R1, HLSPM_AIR_R2, HLSPM_AIR_T,
       HLSPM_SPLIT_TURN, HLSPM_SPLIT_R0, HLSPM_SPLIT_R1, HLSPM_POW_T, HLSPM_ANG_R0, HLSPM_ANG_R1, HLSPM_ANG_T, HLSPM_FLARE_T,
       HLSPM_MET_T, HLSPM_FW_OFF_T, HLSPM_N };
static float g_hl_sp_m[HLSPM_N];
static int g_hl_sp_lv;
static int16_t g_hl_sp_rvs[24];
static int g_hl_sp_nrvs;
#define HL_SP_LV g_hl_sp_lv
#define HL_SP_M(name, v) g_hl_sp_m[HLSPM_##name]
#define HL_SP_LOOP(mi, slot, v) ((mi) && (mi)->loop ? (float)(mi)->loop((mi)->ctx, slot) : 0.0f)
#else
#define HL_SP_LV 80       // V: enmp 140 level 80 (user s324: his own KH2 level, not scaled like Dark Thorn)
#define HL_SP_M(name, v) v
#define HL_SP_LOOP(mi, slot, v) v
#endif

// enmp 140's element bytes (V: 100 / 0 / 0 / 0 / 0 / 100 / 100). GUESS order = KH2's atkp Element numbers (0 physical, 1 Fire,
// 2 Blizzard, 3 Thunder, 4 dark, 5 / 6 the rest): Sora's Fire / Blizzard / Thunder do nothing to him, his Keyblade does
HL_TAB uint8_t HL_SP_ELEM[7] = HLD(100, 0, 0, 0, 0, 100, 100);
static inline int hl_sp_elem_rate(int element) { return element >= 0 && element < 7 ? HL_SP_ELEM[element] : 100; }

// the engine's revenge (as Dark Thorn's, V re:0x3DB840: a type 3 boss, limit 100): mset trigger 28 at frame 20 of his reaction motions
// 10..16, 18, 20, 21 and the dead pair 131 / 132 (V: N_HB630.trig.txt; 17 / 19 have none). His super armour (GUESS, as Dark Thorn's)
// plays none of them in stage 1, so it is counted (the lab's "seph diag") but does not fire yet
#ifdef SORA_HL_HOST_TABLES  // (s325 sephtears: the slots with trigger 28, from the bake)
static inline bool hl_sp_rv_slot(int slot) {
    for (int i = 0; i < g_hl_sp_nrvs; i++) if (g_hl_sp_rvs[i] == slot) return true;
    return false;
}
#else
static inline bool hl_sp_rv_slot(int slot) { return (slot >= 10 && slot <= 16) || slot == 18 || slot == 20 || slot == 21 || slot == 131 || slot == 132; }
#endif
static void hl_sp_rv_add(HlObj *o, int atkp) {
    if (o->kind != HL_SEPH || !o->used) return;
    o->rv += (float)hl_dt_rv_of(atkp);  // (Sora's atkp rows: the table is the same for every boss, V +0x2A)
}

// events for the glue's log (o->sp_ev; the glue clears them)
enum { HLS_VOICE = 1, HLS_PHASE = 2, HLS_WARP_OUT = 4, HLS_WARP_IN = 8, HLS_WARP_FAIL = 16, HLS_LIGHT = 32, HLS_AIR = 64 };
static inline void hl_sp_voice(HlObj *o, int id) { o->sp_voice = id, o->sp_ev |= HLS_VOICE; }

// ---- bg_get_random_pos (V re:0x42EAD0 -> FUN_1403f3fa0): a point round c at a radius uniform in [r0, r1], the angle = sector x pi/4
// + random x pi/4, the sector stepping through a bit-reversed counter mod 8 (V: KH2's counter is one global; here one per object), then
// a ground check (V FUN_1403f4180, not read: GUESS = "is there floor there") - the host's mi->ground; up to 8 tries (GUESS).
// air (bg_get_random_pos_air, V re:0x42EB90 -> FUN_1403f4080 -> FUN_1403f44a0: KH2 y = c's y - h, and KH2's y points DOWN (V obj_hop
// re:0x3CBEC0 stores its up speed negated), so the script's -100 / -100 = 100 cm BELOW c; s325 lw3, was "100 cm above" in seph1): y = c's
// - 100, (G, as lw2's hl_lw2_pick_air) clamped up onto the floor there (KH2's BG collision); the ground only has to exist.
// -> false = no floor found (he stays where he is: GUESS)
// g_hl_ground: is there floor at (x, z) near height y_hint (cm)? -> its height in *y. NULL (host tests) = every point has floor at y_hint;
// the BotW glue casts BotW's ray there (sora_heartless.h)
static bool (*g_hl_ground)(float x, float z, float y_hint, float *y);
static bool hl_sp2_pick(HlObj *o, const float c[3], float r0, float r1, float out[3]);  // (s324 seph2: KH2's ground rule, V)
static bool hl_sp_pick(HlObj *o, const HlMotIf *mi, const float c[3], float r0, float r1, bool air, float out[3]) {
    (void)mi;
    if (o->sp_stage >= 2 && !air) return hl_sp2_pick(o, c, r0, r1, out) || true;  // (s324 seph2: its fallback is a place too)
    static const int BR[8] = {0, 4, 2, 6, 1, 5, 3, 7};
    for (int t = 0; t < 8; t++) {
        float a = (float)BR[o->wp_sec++ & 7] * (HL_PI / 4) + hl_rnd(o) * (HL_PI / 4), r = hl_range(o, r0, r1);
        out[0] = c[0] + sinf(a) * r, out[2] = c[2] + cosf(a) * r, out[1] = c[1];
        float y = c[1];
        if (g_hl_ground && !g_hl_ground(out[0], out[2], c[1], &y)) continue;
        out[1] = air ? (c[1] - 100.0f > y ? c[1] - 100.0f : y) : y;  // (s325 lw3: was c[1] + 100, see above)
        return true;
    }
    return false;
}
// move_warp's halves (V L3875: obj flags 3 + 5 set (GUESS: no hit / no lock-on), effect 1, fade out 4, wait 20 + 8 frames; V L3938:
// obj_fly + obj_set_movement to arrive in one frame; V L4003: face the player, effect 1, fade in 4, flags 3 / 5 reset)
#define HL_SP_WARP_T 28.0f
static void hl_sp_warp_out(HlObj *o) {
    o->nocoll = true, o->fade = -1, o->fade_n = 4, o->wp_ph = 1, o->wp_t = HL_SP_WARP_T;
    o->sp_ev |= HLS_WARP_OUT;
}
static bool hl_sp_warp_wait(HlObj *o) {
    if (o->wp_t > 0) o->wp_t -= 1;
    return o->wp_t <= 0;
}
static void hl_sp_warp_in(HlObj *o, const HlMotIf *mi, const float tgt[3], float r0, float r1, bool air) {
    float p[3];
    if (hl_sp_pick(o, mi, tgt, r0, r1, air, p)) {
        memcpy(o->pos, p, sizeof o->pos);
        if (!air) o->floor_y = p[1];  // (this tick's frames stand on the new floor; the glue's next tick reads it there)
        o->ev |= HLE_WARP;
    } else
        o->sp_ev |= HLS_WARP_FAIL;
    o->aloft = air, o->air = false, o->vy = o->vf = 0;
    o->face = hl_yaw_to(o->pos, tgt);
    o->fade = 1, o->fade_n = 4, o->nocoll = false, o->wp_ph = 2, o->wp_t = 4;
    o->sp_ev |= HLS_WARP_IN;
}
static inline bool hl_sp_tgt_air(const HlObj *o, const float tgt[3]) { return tgt[1] > o->floor_y + 60.0f; }  // (GUESS, as Dark Thorn's)
static void hl_sp_fwd(HlObj *o, float sp) { o->pos[0] += sinf(o->face) * sp, o->pos[2] += cosf(o->face) * sp; }  // obj_set_movement

// OBJ_MAIN (V L1214 + main): W16 = W20 = -1, W24 = 0; start battle_start, push atk_split_flash; no act left -> mode_battle_boss
static void hl_sp_spawn(HlObj *o, const HlMotIf *mi, const float tgt[3]) {
    o->face = hl_yaw_to(o->pos, tgt);
    o->sp_w16 = o->sp_w20 = -1, o->sp_w24 = 0, o->sp_w64 = 0;
    o->rv = 0, o->rv_lim = HL_DT_RV_LIM, o->rv_ps = -1, o->rv_pc = 0, o->rv_n = 0;
    o->wp_sec = 0, o->win_mask = 0;
    o->sp_stage = g_hl_sp_stage >= 2 ? 2 : 1, o->sp_w60 = o->sp_w68 = 0, o->ag_t = -1;  // (s324 seph2: the key at his spawn)
    memcpy(o->center, o->pos, sizeof o->center), o->room_yaw = hl_wrap(hl_yaw_to(tgt, o->pos));  // (seph2 meteor's frame, GUESS)
    hl_act_start(o, mi, tgt, HLA_DT_BATTLE_START);
    hl_act_push(o, HLA_SP_SPLIT);
}

static void hl_sp_frame1(HlObj *o, const HlMotIf *mi, const float tgt[3]) {
    // the engine's revenge (as Dark Thorn's hl_dt_frame1: decay 1 a frame, trigger 28 at frame 20 of a reaction motion)
    if (o->rv > 0 && !(o->nocontrol && hl_sp_prio(o->act) < 300)) o->rv = o->rv > 1.0f ? o->rv - 1.0f : 0;
    bool crossed = o->slot >= 0 && hl_sp_rv_slot(o->slot) &&
                   (o->slot == o->rv_ps ? o->rv_pc < HL_DT_RV_FRAME && o->clock >= HL_DT_RV_FRAME : o->clock >= HL_DT_RV_FRAME);
    o->rv_ps = o->slot, o->rv_pc = o->clock;
    if (crossed && o->rv_lim <= o->rv && o->act != HLA_DEAD && o->act != HLA_LEAVE && o->hp > 0) {
        o->nocontrol = false, o->nc_next = 0;
        o->rv_n++;
        hl_act_start(o, mi, tgt, HLA_DT_REVENGE);
    }
    hl_sp2_frame1(o, tgt);  // (s324 seph2: stage 2's threads + shots; sp_stage 1 = nothing)
}

static bool hl_sp_enter(HlObj *o, const HlMotIf *mi, const float tgt[3]) {
    const HlKind *k = hl_kind(o);
    float d = o->tgt_d;
    o->mspeed = 0, o->wish_on = false, o->sp_mv = 0, o->sp_mv_set = false;
    switch (o->act) {
    case HLA_DT_BATTLE_START:  // V L11024: voice 24, wait 220 frames (GUESS: idle, turning to him)
        hl_motion(o, mi, HLM_IDLE, 0, true);
        hl_sp_voice(o, 24);
        o->timer = 220;
        return true;
    case HLA_MODE_BATTLE:  // mode_battle_boss (V): target_search(2); W24 0 -> btl_normal, 1 btl_hard, 2 btl_super_hard (stage 1: btl_normal, GUESS)
        hl_act_start(o, mi, tgt, o->sp_stage < 2 || o->sp_w24 == 0 ? HLA_BTL_NORMAL : o->sp_w24 == 1 ? HLA_BTL_HARD : HLA_SP_BTL_SUPER);
        return true;
    case HLA_BTL_NORMAL:  // V L11042
        if (o->sp_w16 >= 3) {
            o->sp_w16 = 0;
            hl_act_start(o, mi, tgt, HLA_SP_SPLIT);
            hl_act_push(o, HLA_SP_SPIN), hl_act_push(o, HLA_IDLE);
            return true;
        }
        o->sp_w16++;
        if (d < k->atk_r) {
            hl_act_start(o, mi, tgt, HLA_SP_SPIN);
            hl_act_push(o, HLA_IDLE), hl_act_push(o, HLA_SP_WARP);
        } else if (d < k->short_r) {
            if (hl_rnd(o) >= 0.7f) hl_act_start(o, mi, tgt, HLA_SP_UPPER);
            else if (hl_rnd(o) >= 0.3f) {
                hl_act_start(o, mi, tgt, HLA_SP_SPIN);
                hl_act_push(o, HLA_IDLE), hl_act_push(o, HLA_SP_WARP);
            } else
                hl_act_start(o, mi, tgt, HLA_SP_WALK);
        } else
            hl_act_start(o, mi, tgt, hl_rnd(o) >= 0.6f ? HLA_SP_UPPER : HLA_SP_WALK);
        return true;
    case HLA_MODE_REVENGE:  // mode_revenge_boss -> rvg_normal (V; W24 1 / 2 -> rvg_hard / rvg_super_hard: s324 seph2, stage 1 GUESS rvg_normal)
        if (o->sp_stage >= 2 && o->sp_w24 > 0) { hl_act_start(o, mi, tgt, o->sp_w24 == 1 ? HLA_SP_RVG_HARD : HLA_SP_RVG_SUPER); return true; }
        if (d < k->short_r) {
            hl_act_start(o, mi, tgt, HLA_SP_SPIN);
            hl_act_push(o, HLA_IDLE), hl_act_push(o, HLA_SP_WARP);
        } else
            hl_act_start(o, mi, tgt, HLA_SP_UPPER);
        return true;
    case HLA_IDLE:  // V L10995: motion 0 (blend 8), obj_wish_dir at him once, wait random 45..60
        if (o->slot != HLM_IDLE) hl_motion(o, mi, HLM_IDLE, (float)k->blend, true);
        o->wish = hl_yaw_to(o->pos, tgt), o->wish_on = true, o->wish_track = false;
        o->timer = hl_range(o, 45.0f, 60.0f);
        return true;
    case HLA_SP_WALK:  // V L9279: W64++, voice 28 every 5th; walk 1 at him for random 60..90 f (GUESS: stops within W+48 = 400)
        o->sp_w64++;
        if (o->sp_w64 % 5 == 0) hl_sp_voice(o, 28);
        hl_mover(o, hl_range(o, 60.0f, 90.0f), 0, k->atk_r, 0, HLM_WALK);
        return true;
    case HLA_SP_WARP:  // V L3809: out, to bg_get_random_pos(him, W+48 400, W+52 x 2 = 1800), in
        hl_sp_warp_out(o);
        o->ph = 0;
        return true;
    case HLA_SP_SPIN:  // V L4137: 201 (blend 8); range 1 = obj_set_movement along its facing at 0 / 20 / 70 by W24; then motion 0
        hl_motion(o, mi, 201, (float)k->blend, false);
        o->sp_mv = o->sp_w24 == 0 ? 0.0f : o->sp_w24 == 1 ? 20.0f : 70.0f;
        o->ph = 0, o->ev |= HLE_ATK;
        return true;
    case HLA_SP_UPPER:  // V L4255: warp out, to random_pos_air(him, 200, 300) 100 cm below his feet (on the floor, G), 202 (no blend) facing him
        hl_sp_warp_out(o);
        o->ph = 0;
        return true;
    case HLA_SP_AIR:  // V L4516 (OBJ_ATTACK: the upper's atkp 1145 hit): 3 / 5 / 7 repeats by W24; first 202's trigger 1 (or end)
        o->sp_air_n = o->sp_w24 == 0 ? 3 : o->sp_w24 == 1 ? 5 : 7;
        o->ph = 0, o->sp_ev |= HLS_AIR;
        return true;
    case HLA_SP_SPLIT:  // V L5080: obj flag 1 (GUESS meaning), the light, 204 (blend 8)
        hl_motion(o, mi, 204, (float)k->blend, false);
        o->ph = 0, o->ev |= HLE_ATK, o->sp_ev |= HLS_LIGHT;
        return true;
    case HLA_DT_REVENGE:  // V L12544 revenge: idle, motion 4 (blend 8), start move_warp
        hl_motion(o, mi, HLM_FALL, (float)k->blend, true);
        hl_act_start(o, mi, tgt, HLA_SP_WARP);
        return true;
    case HLA_DEAD:  // V L12569: voice 32, 132 in the air else 131, obj_motion_speed 0.05, wait 30 (then KH2's event; G: fade out 30)
        hl_sp_voice(o, 32);
        hl_motion(o, mi, o->air || o->aloft ? 132 : 131, 0, false);
        if (o->aloft) o->aloft = false, o->air = o->pos[1] > o->floor_y, o->vy = o->vf = 0;  // (G: he falls to the floor)
        o->mspeed = 0.05f, o->dead_t = 0, o->fade = 0, o->nocoll = false, o->wp_ph = 0;
        o->wish_on = false, o->dive = false;
        return true;
    default: return o->sp_stage >= 2 && hl_sp2_enter(o, mi, tgt);  // (s324 seph2)
    }
}

// -> 1 the act is over, 0 runs on, -1 not one of his acts here
static int hl_sp_frame(HlObj *o, const HlMotIf *mi, const float tgt[3]) {
    const HlKind *k = hl_kind(o);
    switch (o->act) {
    case HLA_DT_BATTLE_START:
        hl_turn_at(o, hl_yaw_to(o->pos, tgt), hl_turn_of(o));
        return --o->timer <= 0;
    case HLA_MODE_BATTLE: case HLA_BTL_NORMAL: case HLA_MODE_REVENGE: return 1;
    case HLA_IDLE: return --o->timer <= 0;
    case HLA_SP_WALK:
        if (hl_mover_frame(o, mi, tgt)) { hl_motion(o, mi, HLM_IDLE, (float)k->blend, true); return 1; }
        return 0;
    case HLA_SP_WARP:
        if (o->ph == 0) {
            if (!hl_sp_warp_wait(o)) return 0;
            hl_sp_warp_in(o, mi, tgt, k->atk_r, k->short_r * 2, false);
            if (o->slot != HLM_IDLE) hl_motion(o, mi, HLM_IDLE, 0, true);
            o->ph = 1;
            return 0;
        }
        return hl_sp_warp_wait(o);
    case HLA_SP_SPIN:
        hl_turn_at(o, hl_yaw_to(o->pos, tgt), hl_turn_of(o));  // (V: range 22 over the whole motion)
        if ((o->clock >= HL_SP_M(SPIN_A0, 59) && o->clock <= HL_SP_M(SPIN_A1, 70)) || (o->clock >= HL_SP_M(SPIN_B0, 97) && o->clock <= HL_SP_M(SPIN_B1, 108))) hl_sp_fwd(o, o->sp_mv);  // (V: range 1)
        if (!o->ended) return 0;
        hl_motion(o, mi, HLM_IDLE, 0, true);
        return 1;
    case HLA_SP_UPPER:
        if (o->ph == 0) {  // out -> in the air near him -> 202
            if (!hl_sp_warp_wait(o)) return 0;
            hl_sp_warp_in(o, mi, tgt, 200.0f, 300.0f, true);
            hl_motion(o, mi, 202, 0, false);
            o->ph = 1, o->ev |= HLE_ATK;
            return 0;
        }
        if (o->ph == 1) {  // range 1 (0..20): wish at him + 10 cm / f; trigger 1 (frame trigger 9 @50): motion 0, warp to the ground
            if (o->clock <= HL_SP_M(UP_R1, 20)) hl_turn_at(o, hl_yaw_to(o->pos, tgt), hl_turn_of(o)), hl_sp_fwd(o, 10.0f);
            if (o->clock < HL_SP_M(UP_T, 50) && !o->ended) return 0;
            hl_motion(o, mi, HLM_IDLE, 0, true);
            hl_sp_warp_out(o);
            o->ph = 2;
            return 0;
        }
        if (o->ph == 2) {
            if (!hl_sp_warp_wait(o)) return 0;
            hl_sp_warp_in(o, mi, tgt, k->atk_r, k->short_r, false);  // (V: random_pos(400, 900) on the ground)
            o->ph = 3;
            return 0;
        }
        return hl_sp_warp_wait(o);
    case HLA_SP_AIR:
        switch (o->ph) {
        case 0:  // 202's trigger 1 or its end
            if (o->slot == 202 && o->clock < HL_SP_M(UP_T, 50) && !o->ended) return 0;
            o->ph = 1;
            // fall through
        case 1:  // the loop's test (V: him in the air (GUESS reading) && repeats left && his life > 1)
            if (hl_sp_tgt_air(o, tgt) && o->sp_air_n > 0 && (o->tgt_life == 0 || o->tgt_life > 1)) {
                hl_sp_warp_out(o);
                o->ph = 2;
            } else {
                hl_motion(o, mi, HLM_IDLE, 0, true);
                hl_sp_warp_out(o);
                o->ph = 4;
            }
            return 0;
        case 2:  // in, near him in the air, 203
            if (!hl_sp_warp_wait(o)) return 0;
            hl_sp_warp_in(o, mi, tgt, 200.0f, 300.0f, true);
            hl_motion(o, mi, 203, 0, false);
            o->ph = 3, o->ev |= HLE_ATK;
            return 0;
        case 3: {  // range 1 (0..30): toward his height + 100 (KH2 y down = 100 cm BELOW his feet) at 5; range 2 (30..100): at his
                   // obj_pos (V L4859: no + 100) at 5; trigger 1 @108: him on the ground -> out (s325 lw3: both were "+ 100 = above")
            if (o->clock <= HL_SP_M(AIR_R1, 30)) {
                float want = tgt[1] - 100.0f, dy = want - o->pos[1];
                o->pos[1] += dy > 5.0f ? 5.0f : dy < -5.0f ? -5.0f : dy;
            } else if (o->clock <= HL_SP_M(AIR_R2, 100)) {
                float v[3] = {tgt[0] - o->pos[0], tgt[1] - o->pos[1], tgt[2] - o->pos[2]}, l = sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
                if (l > 5.0f) o->pos[0] += v[0] / l * 5.0f, o->pos[1] += v[1] / l * 5.0f, o->pos[2] += v[2] / l * 5.0f;
                o->face = hl_yaw_to(o->pos, tgt);
            }
            if (o->pos[1] < o->floor_y) o->pos[1] = o->floor_y;  // (s325 lw3, G as lw2: KH2's BG collision keeps him over the floor)
            if (o->clock < HL_SP_M(AIR_T, 108) && !o->ended) return 0;
            o->sp_air_n--;
            o->ph = 1;
            return 0;
        }
        case 4:  // out -> the ground (V: random_pos(400, 900))
            if (!hl_sp_warp_wait(o)) return 0;
            hl_sp_warp_in(o, mi, tgt, k->atk_r, k->short_r, false);
            o->ph = 5;
            return 0;
        default: return hl_sp_warp_wait(o);
        }
    case HLA_SP_SPLIT:
        if (o->clock <= HL_SP_M(SPLIT_TURN, 57)) hl_turn_at(o, hl_yaw_to(o->pos, tgt), hl_turn_of(o));  // (V: range 22, 0..57)
        if (o->clock >= HL_SP_M(SPLIT_R0, 49) && o->clock <= HL_SP_M(SPLIT_R1, 57)) {  // V L5144: range 1; its speed taken at its first frame: d > 600 -> (d - 600) / 100 x 13
            if (!o->sp_mv_set) o->sp_mv = o->tgt_d > 600.0f ? (o->tgt_d - 600.0f) / 100.0f * 13.0f : 0, o->sp_mv_set = true;
            hl_sp_fwd(o, o->sp_mv);
        }
        if (!o->ended) return 0;
        hl_motion(o, mi, HLM_IDLE, 0, true);
        return 1;
    case HLA_DT_REVENGE: return 1;  // (it started move_warp at once)
    case HLA_DEAD:
        o->dead_t += 1;
        if (o->dead_t == 30) o->fade = -1, o->fade_n = 30;  // (G: KH2's event takes over here; he fades out, as Dark Thorn)
        if (o->dead_t >= 60) { o->ev |= HLE_GONE; o->used = false; }
        return 0;
    case HLA_LEAVE: return -1;
    default: {
        int r = o->sp_stage >= 2 ? hl_sp2_frame(o, mi, tgt) : -1;  // (s324 seph2)
        return r < 0 ? 1 : r;
    }
    }
}

// OBJ_DAMAGE (V): W24 0 and HP rate < 0.7 -> voice 29, W16 = W20 = -1, W24 = 1, start mode_battle_boss; W24 1 and < 0.3 -> W16 =
// W20 = -1, W24 = 2, damage_exec_reaction + start power_up (STAGE 2: only W24 here); else a reaction hit -> W20++, start
// mode_revenge_boss. GUESS (as Dark Thorn): super armour (no engine flinch), a reaction = class > 1, and an act of priority > 100
// (his attacks, move_warp) or battle_start is not replaced (the phase still counts; the next mode_battle_boss reads it)
static void hl_sp_damage(HlObj *o, const HlMotIf *mi, int cls, bool front, const float tgt[3]) {
    (void)front;
    bool busy = hl_sp_prio(o->act) > 100 || o->act == HLA_DT_BATTLE_START;
    float r = hl_sp_rate(o);
    if (o->sp_w24 == 0 && r < HL_SP_HARD) {
        hl_sp_voice(o, 29);
        o->sp_w16 = o->sp_w20 = -1, o->sp_w24 = 1, o->sp_ev |= HLS_PHASE;
        if (!busy) hl_act_clear(o), hl_act_start(o, mi, tgt, HLA_MODE_BATTLE);
        return;
    }
    if (o->sp_w24 == 1 && r < HL_SP_SUPER) {
        o->sp_w16 = o->sp_w20 = -1, o->sp_w24 = 2, o->sp_ev |= HLS_PHASE;
        if (o->sp_stage >= 2 && o->act != HLA_SP_POWER) hl_sp2_super(o, mi, tgt);  // (s324 seph2: + damage_exec_reaction, power_up, V)
        return;
    }
    if (cls <= 1) return;
    o->sp_w20++;
    if (busy) return;
    hl_act_clear(o);
    hl_act_start(o, mi, tgt, HLA_MODE_REVENGE);
}

// OBJ_ATTACK (V): atkp 1145 (atk_upper) hit him -> start atk_air_slash (GUESS: "not star" = always); 1353 = the RC path (skipped);
// 1221 (move_slide, stage 2) -> atk_spin_slash + move_warp
static bool hl_sp_landed(HlObj *o, const HlMotIf *mi, const float tgt[3]) {
    if (o->act == HLA_SP_UPPER && o->ph == 1 && o->slot == 202) { hl_act_start(o, mi, tgt, HLA_SP_AIR); return true; }
    if (o->sp_stage >= 2 && o->act == HLA_SP_SLIDE_ROLL && o->slot == 162) {  // (s324 seph2) V OBJ_ATTACK: 1221 -> spin slash + move_warp
        hl_act_clear(o);
        hl_act_start(o, mi, tgt, HLA_SP_SPIN);
        hl_act_push(o, HLA_SP_WARP);
        return true;
    }
    return false;
}

#include "sora_boss_seph2.h"  // (s324 seph2: stage 2, o->sp_stage 2 only)
