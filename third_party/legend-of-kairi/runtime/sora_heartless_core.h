// (s324 heartless1) KH2 Heartless, the GAME-NEUTRAL core: shared by Legend of Kairi (runtime/sora_heartless.h, the BotW glue) and
// later Tears of the Keyblade (its own glue, compiled through -I sw-a41/runtime, as sora_orbs_core.h / the party core).
// No game calls, no LOG, no globals: pure C, host-tested by runtime/test/heartless_test.c.
//
// Plan + every KH2 number: recon/s324/S324_HELPER_HEARTLESS0.md (stage 0), this stage: recon/s324/S324_HELPER_HEARTLESS1.md.
// Stage 1 = ONE kind, the Shadow (KH2 obj M_EX020). Its AI = KH2's own bdx act script (M_EX020 .bdx, decoded with OpenKH Bdxio,
// sb/s324/heartless0/M_EX020.lite.txt), transcribed act by act below (VERIFIED from the decode unless a line says GUESS).
//
// Units: cm, y UP, KH2 frames (60 Hz). Facing = yaw rad, direction (sin, cos) on (x, z) (BotW's / the mod's convention).
// The glue converts its world units to cm (BotW: u / to_u) before hl_tick and back after.
// KH2's act model (V): an act table, obj_act_start = replace the current act now, obj_act_push = queue after it, obj_act_clear =
// drop the queue; when no act runs the script's own pushes lead back to mode_battle (G: the engine rule; every branch pushes it).
// While the obj is "no control" (KH2: a damage reaction / a reflected recoil plays) the acts wait (the script's yield loops on
// enemy_is_no_control, V).
// The core runs fixed 1-frame substeps (hl_tick splits the host's frame time), so every frame count below is KH2's.
//
// (s324 heartless3) Stage 3 = the enemy TABLE: three kinds, the Shadow (M_EX020), the Soldier (M_EX010) and the Large Body (M_EX050).
// Every number of a kind is a row of HL_KINDS (00battle.bin enmp / przt / atkp rows, the mset attack windows, the ModelCollision
// spheres + guard, the motion roles); the shared runner (acts, motion, mover, reactions, death) reads only the table. The act
// SCRIPTS differ per kind (each is KH2's own bdx, decoded: sb/s324/heartless0/M_EX010.lite.txt / M_EX050.lite.txt + the raw
// .rb.bdscript), so each kind has its brain: hl_shadow_* (stage 1, unchanged), hl_sol_* and hl_lb_* below. Plan + facts:
// recon/s324/S324_HELPER_HEARTLESS0.md (stage 0) + recon/s324/S324_HELPER_HEARTLESS3.md (this stage).
#pragma once
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include "sora_boss_lw_vars.h"  // (s324 lw1: HlObj.lw)

#define HL_PI 3.14159265358979f

// (s324 hltears, Tears of the Keyblade) SORA_HL_HOST_TABLES: Tears defines it before the include; BotW never does. With it, the
// numbers below that come from KH2's DATA FILES are 0 and the host fills them from its bake of the player's own KH2 at load
// (Tears' KH2FREE rule, as sora_party.h SORA_PARTY_HOST_TABLES): the mset attack windows (range triggers 10 / 33) and Dark Thorn's
// turn windows (trigger 22), the 00battle atkp / enmp / przt numbers, the mdlx coll spheres + the guard, the a.us PAX death SE and
// the shockwave's mset frame trigger. The table SHAPES (row counts), the act scripts' own literals (bdx: enmp / przt ids, ranges,
// blend, turn, blow, motion roles) and the GUESSes stay compiled. Undefined: HLD(...) = {...}, HLK(x) = x, HL_TAB = static const:
// (s324 dttears: + Dark Thorn's btlv level pair (sora_boss_core.h), its room's ard / mset numbers (sora_boss_room.h) and its bons
// reward (sora_bosssave.h), each behind the same switch.)
// BotW's object is byte-identical (sb/s324/hltears objcmp before / after).
#ifdef SORA_HL_HOST_TABLES
#define HLD(...) {0}
#define HLK(x) 0
#define HL_TAB static
#else
#define HLD(...) {__VA_ARGS__}
#define HLK(x) x
#define HL_TAB static const
#endif
#define SORA_HL_HOST_TABLES_OK 1  // (the host checks for it: an older core has no switch)

// ---------------------------------------------------------------- kinds + KH2 data (compiled in LoK; GUESS-free unless marked)
enum { HL_SHADOW = 0, HL_SOLDIER, HL_LBODY, HL_DTHORN, HL_SEPH, HL_LWILL, HL_NKINDS };  // (s324 lw1: + KH2 FM Lingering Will B_EX420)  // (s324 boss1: + the first boss, Dark Thorn B_BB110; s324 seph1: + KH2 FM Sephiroth N_HB630)

// an attack window: KH2 mset range trigger 10 / 33 on <slot> frames f0..f1 (V: OpenKH MotionTrigger), atkp row (+ its SubId),
// collision group. f1 = HL_END: to the motion's end (the trigger's -1 end, V)
#define HL_END 9999
typedef struct { int16_t slot, f0, f1, atkp, group, sub; } HlWin;
// an atkp row (V: 00battle.bin atkp, S324 1.5 + this stage's re-read): Power, EnemyReaction, ReflectedMotion (the attacker's recoil
// when Guarded), Type (OpenKH AttackType: 0 Normal, 1 PierceArmor, 2 Guard), Element (0 physical, 1 fire, 2 blizzard, 3 thunder,
// 5 neutral), Interval (KH2 re-hits every Interval frames while the window stays on Sora; 0 = once a window), SubId
typedef struct { int16_t id, power, react, refl, type, element, interval, sub; } HlAtkp;
enum { HL_AT_NORMAL = 0, HL_AT_PIERCE = 1, HL_AT_GUARD = 2 };
// a ModelCollision sphere (V: obj .mdlx coll, S324 1.7): group, bone, offset in the bone's frame (cm), radius (cm)
// (s324 boss1) bone 0x4000 = the obj origin (its feet): off[1] = the coll row's height field there (V: the Shadow's OBJ sphere ph 40 r 40
// sits on the floor, so that field is the centre's height); a coll CYLINDER (shape 0) row is an HlCyl (Dark Thorn's)
typedef struct { int16_t group, bone; float off[3], r; } HlSph;
// (s324 boss1) a coll shape-0 row on the obj origin (V: B_BB110 g2): centre ph above the feet, radius r, h (GUESS: its HALF height)
typedef struct { int16_t group; float ph, r, h; } HlCyl;
// (s324 heartless3) an effect-started attack (KH2 OBJ_ANMATR_EFFECT: the mset frame trigger 1 "start effect <fx>" on <slot> @frame calls
// the script, which makes attack_new(atkp) with attack_set_radius(r, h) + attack_set_time(t, r2, h2)): the Large Body's slam shockwave
typedef struct { int16_t slot, frame, fx, atkp; float r, h, t, r2; } HlShock;

typedef struct {
    const char *name, *file;        // file = the bake's base name (<file>_model.bin / _pose.bin / _motion.bin) + its pack rows' prefix
    int enmp, przt;                 // 00battle.bin enmp id / przt id (V: btlobj_set_sheet(obj, id, 0), W+28 = przt)
    int hp_pct, max_dmg, min_dmg;   // enmp: HP % of lvpm hp_mul, Max / Min damage per 10000 of max HP (V)
    int exp_pct;                    // enmp EXP; EXP = lvpm.exp x this / 100 (GUESS: the community reading, S54)
    float atk_r, short_r;           // mode_battle ranges (V: the init call's W+48 / W+52)
    float leave_r;                  // leave check distance (V: W+56 = 2000 in a normal world)
    int blend;                      // W+36 blend frames (V)
    float body_r, body_h;           // Sora's blade / spells vs its body: a cylinder (GUESS: from its HIT spheres)
    float part_h, part_r;           // its TARGET part for the lock-on (G: height GUESS)
    const HlWin *win; int nwin;
    const HlAtkp *atkp; int natkp;
    const HlSph *sph; int nsph;
    // przt orbs (V rows 0x23a6c / 0x23a84 / 0x23a9c): small HP, small munny (counts) [kept for stage 1's glue]
    int prize_hp_small, prize_munny_small;
    // ---- (s324 heartless3) the rest of the row
    const char *obj;                // KH2 obj name (logs)
    uint8_t prize[9];               // przt orb counts (V): 0 small HP, 1 big HP, 2 big / 3 medium / 4 small munny, 5 small / 6 big MP, 7 small / 8 big drive
    float turn;                     // obj_wish_dir / obj_turn_dir speed, rad / frame (Large Body: obj_spec+12 = 0.10472 V value; the others
                                    // have move-struct turn 0 = the engine default: GUESS 12 deg / frame, HL_TURN)
    int react_rule;                 // 0 = the engine's own flinch / blow (the Shadow / Soldier scripts only change the act); 1 = the Large
                                    // Body's OBJ_DAMAGE rules (hitback / blow / small by element + reaction, V script L561)
    float blow_h;                   // a blow's rise in cm (GUESS units; Large Body: its script's enemy_exec_damage_blow(.., 25, 0))
    int guard_atkp;                 // an always-on GUARD collision (Large Body: coll GUARD group 7 arg 210 = atkp 210, Type 2), 0 = none
    HlSph guard;                    // ... its sphere (V: bone 31 (-9, 0, 0) r95)
    bool root_all;                  // every motion's root curve moves it (G: KH2 runs every motion's root); false = the Shadow's list
    bool root_y;                    // draw it at feet + the motion's root y (the pose bake has no root translation: sora_summon_nl.h's rule)
    int run_slot;                   // the move struct's run motion (V: W+72+12 = 2; the Large Body walks with 1 (2 when angry))
    int appear_slot;                // the appear act's motion (V: 44; the Shadow has its own appear_shadow)
    int death_se;                   // the dead act's PAX element 2 SE (V: M_EX0x0.a.us record id 2, +0x18)
    const HlShock *shock; int nshock;
    int angry_pct;                  // W+64 x 100: angry below this HP % (Large Body V 0.4), 0 = never
} HlKind;

HL_TAB HlWin HL_SHADOW_WIN[] = {HLD(201, 33, 46, 9, 1, 0), HLD(202, 53, 65, 10, 2, 0), HLD(203, 22, 36, 11, 3, 0)};
HL_TAB HlAtkp HL_SHADOW_ATKP[] = {HLD(9, 65, 3, 140, 0, 0, 0, 0), HLD(10, 65, 3, 140, 0, 0, 0, 0), HLD(11, 65, 3, 141, 0, 0, 0, 0)};
// g3 = bones 66 + 50 r30 (offsets not read: 0, GUESS)
HL_TAB HlSph HL_SHADOW_SPH[] = {HLD(1, 50, {13, 0, 0}, 35), HLD(2, 66, {21, 0, 5}, 30), HLD(3, 66, {0, 0, 0}, 30), HLD(3, 50, {0, 0, 0}, 30)};

// ---- (s324 heartless3) the Soldier, M_EX010 (V: S324_HELPER_HEARTLESS0.md 1.2-1.7, atkp rows re-read with this stage's atkp.py)
//   201 claw 58..70 atkp 5 g1; 202 lunge claw 58..70 atkp 1313 g1 + 91..112 atkp 1314 g2; 203 spin kick 45..67 atkp 7 g3, and its
//   GUARD 4..45 atkp 405 (Type 2) g7 = Sora's hits bounce off while it winds up; 204 jump attack 19..80 atkp 8 g4.
//   atkp 7 / 8: RefactSelf 2 (Nothing) + ReflectedMotion 0 = Sora's Guard blocks them but the Soldier does not recoil (V data)
HL_TAB HlWin HL_SOLDIER_WIN[] = {HLD(201, 58, 70, 5, 1, 0), HLD(202, 58, 70, 1313, 1, 0), HLD(202, 91, 112, 1314, 2, 0),
                                       HLD(203, 45, 67, 7, 3, 0),  HLD(203, 4, 45, 405, 7, 0),  HLD(204, 19, 80, 8, 4, 0)};
HL_TAB HlAtkp HL_SOLDIER_ATKP[] = {HLD(5, 100, 3, 140, 0, 0, 0, 0),  HLD(1313, 100, 3, 140, 0, 0, 0, 0), HLD(1314, 50, 3, 140, 0, 0, 0, 0),
                                         HLD(7, 150, 7, 0, 0, 0, 0, 0),    HLD(8, 150, 7, 0, 0, 0, 0, 0),       HLD(405, 0, 0, 0, HL_AT_GUARD, 0, 0, 0)};
// (V coll: ATTACK g1 bone 88 r40, g2 bone 63 r40, g3 / g4 bone 2 r110, g7 bone 2 (-34, 0, 0) r100)
HL_TAB HlSph HL_SOLDIER_SPH[] = {HLD(1, 88, {0, 0, 0}, 40), HLD(2, 63, {0, 0, 0}, 40), HLD(3, 2, {0, 0, 0}, 110), HLD(4, 2, {0, 0, 0}, 110),
                                       HLD(7, 2, {-34, 0, 0}, 100)};

// ---- (s324 heartless3) the Large Body, M_EX050
//   201 arm sweep 49..65 atkp 12 sub0 g1 + 82..100 atkp 12 sub1 g2 (range33 Param3 1 read as the SubId: GUESS); 202 curl 67..end
//   atkp 14 g4 (Interval 30 = re-hits while it rolls into Sora, V); 205 dash 97..end atkp 15 g3; the slam = the effect attack below.
//   GUARD: coll group 7 arg 210, bone 31 (-9, 0, 0) r95 = its belly; atkp 210 Type 2: Sora's Type 0 hits from that side bounce off.
HL_TAB HlWin HL_LBODY_WIN[] = {HLD(201, 49, 65, 12, 1, 0), HLD(201, 82, 100, 12, 2, 1), HLD(202, 67, HL_END, 14, 4, 0), HLD(205, 97, HL_END, 15, 3, 0)};
HL_TAB HlAtkp HL_LBODY_ATKP[] = {HLD(12, 150, 3, 140, 0, 0, 0, 0),  HLD(12, 50, 3, 140, 0, 0, 0, 1), HLD(14, 200, 7, 141, 0, 0, 30, 0),
                                       HLD(15, 200, 7, 142, 0, 0, 0, 0),  HLD(13, 150, 3, 0, HL_AT_PIERCE, 5, 0, 0),
                                       HLD(210, 0, 0, 0, HL_AT_GUARD, 0, 0, 0)};
// (V coll: ATTACK g1 bone 106 r75 (+ bone 96 ellipsoids: left out, GUESS), g2 bone 51 r75 (+ bone 41), g3 bone 28 r120, g4 bone 31 r120)
HL_TAB HlSph HL_LBODY_SPH[] = {HLD(1, 106, {0, 0, 0}, 75), HLD(2, 51, {0, 0, 0}, 75), HLD(3, 28, {0, 0, 0}, 120), HLD(4, 31, {0, 0, 0}, 120)};
// the slam (V): motion 204 frame trigger 1 (start effect 14) @84 -> OBJ_ANMATR_EFFECT effect 14 -> attack_new(atkp 13), radius 550,
// height 80, attack_set_time(30, 150, 0) (re:0x437C30 stores +0xd0 = 30, +0xd4 = 150, +0xd8 = h). GUESS meaning: the ring grows from
// r2 150 to r 550 over t 30 frames (a shockwave spreading out); KH2 may read it the other way round.
// (s324 hltears: slot / frame / effect = the mset frame trigger (data, host-filled in Tears); atkp / r / h / t / r2 = the script's)
HL_TAB HlShock HL_LBODY_SHOCK[] = {{HLK(204), HLK(84), HLK(14), 13, 550, 80, 30, 150}};

// ---- (s324 boss1) the first boss, Dark Thorn, B_BB110 (V: KH2Extract kh2_fifth obj B_BB110.mset / .mdlx, 00battle.bin; read with
//   sb/s324/boss1/tools/trig.py + coll.py + heartless0/atkp.py; recon/s324/S324_HELPER_BOSS1.md):
//   201 claw grab 36..end atkp 383 g3 + g6 (Power 0: the grab; KH2 then carries + throws Sora = atk_craw_hit, NOT BUILT stage 1)
//   209 rush 16..52 atkp 348 g5 + g1; 210 round 10..62 atkp 349 g2; 211 jump attack 28..50 atkp 350 g4 + 16..56 g1 / g3
//   atkp 348 / 349 / 350: Power 100, EnemyReaction 4 (blow class), RefactSelf 2, ReflectedMotion 0 (no recoil when Guarded)
//   atkp 412 = call_dark_zako's homing dark orb (attack_new in its thread, radius 40): Power 100, Element 4, reaction 3
//   coll ATTACK: g1 bone 134 (86,0,0) r120, g2 origin cylinder ph 300 r730 h250, g3 bone 71 (50,0,0) r140 (the grab hand: KH2
//   attaches Sora to bone 71), g4 bone 61 (-12,0,0) r300, g5 origin ph 320 r320, g6 bone 68 (109,0,0) r100
HL_TAB HlWin HL_DTHORN_WIN[] = {HLD(201, 36, HL_END, 383, 3, 0), HLD(201, 36, HL_END, 383, 6, 0), HLD(209, 16, 52, 348, 5, 0),
                                      HLD(209, 16, 52, 348, 1, 0),     HLD(210, 10, 62, 349, 2, 0),     HLD(211, 28, 50, 350, 4, 0),
                                      HLD(211, 16, 56, 350, 1, 0),     HLD(211, 16, 56, 350, 3, 0)};
HL_TAB HlAtkp HL_DTHORN_ATKP[] = {HLD(348, 100, 4, 0, 0, 0, 0, 0), HLD(349, 100, 4, 0, 0, 0, 0, 0), HLD(350, 100, 4, 0, 0, 0, 0, 0),
                                        HLD(383, 0, 3, 0, 0, 0, 0, 0),   HLD(412, 100, 3, 0, 0, 4, 0, 0)};
HL_TAB HlSph HL_DTHORN_SPH[] = {HLD(1, 134, {86, 0, 0}, 120), HLD(3, 71, {50, 0, 0}, 140), HLD(4, 61, {-12, 0, 0}, 300),
                                      HLD(5, 0x4000, {0, 320, 0}, 320), HLD(6, 68, {109, 0, 0}, 100)};
HL_TAB HlCyl HL_DTHORN_CYL[] = {HLD(2, 300, 730, 250)};

// ---- (s324 seph1) KH2 FM Sephiroth, N_HB630 (kh2_sixth; V: its mset range triggers 10 / 33 read with sb/s324/boss1/tools/trig.py,
//   00battle.bin atkp rows with sb/s324/heartless0/atkp.py, the mdlx coll with boss1/tools/coll.py; recon/s324/S324_HELPER_SEPH1.md):
//   201 atk_spin_slash (50A): atkp 1144 group 1 in SEVEN windows 20..31 (range 10) + 40..50 / 56..65 / 66..81 / 85..95 / 96..111 /
//       121..132 (range 33, third param 1..6 = read as the SubId, GUESS as the Large Body's) - one hit EACH (HlBoss win_hits)
//   202 atk_upper (51A): 22..32 atkp 1145 g1;  203 atk_air_slash (52A): 29..38 / 50..62 / 65..77 atkp 1157 g1 + 84..92 atkp 1720 g1
//   204 atk_split_flash (53A): 49..57 atkp 1353 g2 (Type 1 PierceArmor: Sora's Guard does not stop it; KH2's answer is the Reaction
//       Command 664 "Block", SKIPPED (user s324): the move just hits);  162 move_slide (11A): 0..20 atkp 1221 g1 (stage 2's slide)
//   atkp (V): 1144 Power 100 reaction 3; 1145 Power 25 reaction 4; 1157 / 1720 / 1221 Power 100 reaction 4; 1353 Power 100 reaction 0
//   Type 1; all RefactSelf 2, ReflectedMotion 0 (no recoil when Guarded)
//   coll ATTACK (V): g1 = his sword, bone 382 (the last body bone) x 45 / 99 / 154 / 203 / 261 / 314 / 368 r45; g2 = two origin spheres
//   (0, 0, 115) and (0, 0, 596) ph 100 r500 (split_flash's 11 m cut ahead of him)
HL_TAB HlWin HL_SEPH_WIN[] = {HLD(201, 20, 31, 1144, 1, 0),    HLD(201, 40, 50, 1144, 1, 1),    HLD(201, 56, 65, 1144, 1, 2),
                                    HLD(201, 66, 81, 1144, 1, 3),    HLD(201, 85, 95, 1144, 1, 4),    HLD(201, 96, 111, 1144, 1, 5),
                                    HLD(201, 121, 132, 1144, 1, 6),  HLD(202, 22, 32, 1145, 1, 0),    HLD(203, 29, 38, 1157, 1, 0),
                                    HLD(203, 50, 62, 1157, 1, 1),    HLD(203, 65, 77, 1157, 1, 2),    HLD(203, 84, 92, 1720, 1, 3),
                                    HLD(204, 49, 57, 1353, 2, 0),    HLD(162, 0, 20, 1221, 1, 0)};
HL_TAB HlAtkp HL_SEPH_ATKP[] = {HLD(1144, 100, 3, 0, 0, 0, 0, 0), HLD(1145, 25, 4, 0, 0, 0, 0, 0),  HLD(1157, 100, 4, 0, 0, 0, 0, 0),
                                      HLD(1720, 100, 4, 0, 0, 0, 0, 0), HLD(1353, 100, 0, 0, HL_AT_PIERCE, 0, 0, 0), HLD(1221, 100, 4, 0, 0, 0, 0, 0),
                                      // (s324 seph2, V 00battle.bin atkp re-read: Power, EnemyReaction, Type, Element, Interval) 1170 a
                                      // Shadow Flare orb (50, 3, Normal, dark 4; RefactOther 2 = Sora can send it back), 1636 the orb
                                      // sent back (100, 3, Pierce, 5), 1635 a meteor rock (25, 4, Pierce, 5), 1637 its impact (25, 4,
                                      // Pierce, 5), 1182 a fire wall pillar (100, 3, Pierce, fire 1, Interval 60), 1697 the Heartless
                                      // Angel's strike (0, 3, Pierce, 5)
                                      HLD(1170, 50, 3, 0, 0, 4, 0, 0), HLD(1636, 100, 3, 0, HL_AT_PIERCE, 5, 0, 0),
                                      HLD(1635, 25, 4, 0, HL_AT_PIERCE, 5, 0, 0), HLD(1637, 25, 4, 0, HL_AT_PIERCE, 5, 0, 0),
                                      HLD(1182, 100, 3, 0, HL_AT_PIERCE, 1, 60, 0), HLD(1697, 0, 3, 0, HL_AT_PIERCE, 5, 0, 0)};
HL_TAB HlSph HL_SEPH_SPH[] = {HLD(1, 382, {45, 0, 0}, 45),  HLD(1, 382, {99, 0, 0}, 45),  HLD(1, 382, {154, 0, 0}, 45), HLD(1, 382, {203, 0, 0}, 45),
                                    HLD(1, 382, {261, 0, 0}, 45), HLD(1, 382, {314, 0, 0}, 45), HLD(1, 382, {368, 0, 0}, 45),
                                    HLD(2, 0x4000, {0, 100, 115}, 500), HLD(2, 0x4000, {0, 100, 596}, 500)};

#include "sora_boss_lw_kind.h"  // (s324 lw1) Lingering Will's KH2 tables + HL_LW_KIND_ROW
HL_TAB HlKind HL_KINDS[HL_NKINDS] = {  // (s324 hltears: HLK / HLD = the host's numbers in Tears)
    {"Shadow", "shadow", 34, 2, HLK(50), HLK(10000), HLK(1000), HLK(15), 300, 600, 2000, 8, 50, 115, 70, 45,
     HL_SHADOW_WIN, 3, HL_SHADOW_ATKP, 3, HL_SHADOW_SPH, 4, HLK(1), HLK(1),
     "M_EX020", HLD(1, 0, 0, 0, 1, 0, 0, 0, 0), 0.2094f, 0, 60, HLK(0), HLD(0, 0, {0, 0, 0}, 0), false, false, 2, 0, HLK(201019), NULL, 0, 0},
    // Soldier: enmp 33 (HP 100 %, Max 10000 / Min 500, EXP 100, V row 0x2c7b4), przt 1 (2 small HP, 2 medium munny, V 0x23a6c),
    // init L4413(obj, 33, 1, 300, 500, 8, 4, 0.7, 0.35); body = HIT bones 2 / 28 / 31 r40-45 (GUESS cylinder r50 h150); death SE 109
    {"Soldier", "soldier", 33, 1, HLK(100), HLK(10000), HLK(500), HLK(100), 300, 500, 2000, 8, 50, 150, 90, 45,
     HL_SOLDIER_WIN, 6, HL_SOLDIER_ATKP, 6, HL_SOLDIER_SPH, 5, HLK(2), HLK(0),
     "M_EX010", HLD(2, 0, 0, 2, 0, 0, 0, 0, 0), 0.2094f, 0, 60, HLK(0), HLD(0, 0, {0, 0, 0}, 0), true, true, 2, 44, HLK(109), NULL, 0, 0},
    // Large Body: enmp 35 (HP 250 %, Max 2500 / Min 200, EXP 200, V row 0x2c86c), przt 3 (2 big HP, 2 big drive, V 0x23a9c),
    // init L5069(obj, 35, 3, 350, 750, 10, 4, 0.4, 0); body = HIT ellipsoids bone 28 / 5 r90 h60 (GUESS cylinder r110 h220); SE 110
    {"Large Body", "lbody", 35, 3, HLK(250), HLK(2500), HLK(200), HLK(200), 350, 750, 2000, 10, 110, 220, 120, 90,
     HL_LBODY_WIN, 4, HL_LBODY_ATKP, 6, HL_LBODY_SPH, 4, HLK(0), HLK(0),
     "M_EX050", HLD(0, 2, 0, 0, 0, 0, 0, 0, 2), 0.10472f, 1, 25, HLK(210), HLD(7, 31, {-9, 0, 0}, 95), true, true, 1, 44, HLK(110), HL_LBODY_SHOCK, 1, 40},
    // (s324 boss1) Dark Thorn: enmp 22 (V row 0x2c3c0: HP 1000 %, Max 300 / Min 50 per 10000 of max HP, EXP 0, weakness bytes
    // 100 / 50 / 50 / 50 / 50 / 100 / 100 = physical full, fire / blizzard / thunder / dark half: NOT applied yet, GUESS order),
    // no przt (its script never sets W+28 / scatters a prize: KH2's boss reward is the event's), init W+36 blend 8, W+48 600,
    // W+52 1200 (V L12154 / L12168); body = HIT spheres r35-120 on a ~4.6 m body (BG ph 240 r 220): GUESS cylinder r150 h420;
    // lock part = TARGET cylinder bone 61 r120 h220 (GUESS height 250); turn 0 = the engine default (move struct +8 = 0, V)
    {"Dark Thorn", "dthorn", 22, 0, HLK(1000), HLK(300), HLK(50), HLK(0), 600, 1200, 1e9f, 8, 150, 420, 250, 120,
     HL_DTHORN_WIN, 8, HL_DTHORN_ATKP, 5, HL_DTHORN_SPH, 5, 0, 0,
     "B_BB110", {0, 0, 0, 0, 0, 0, 0, 0, 0}, 0, 2, 60, 0, {0, 0, {0, 0, 0}, 0}, true, true, 2, 0, 0, NULL, 0, 0},
    // (s324 seph1) Sephiroth: enmp 140 (V, his script's btlobj_set_sheet(obj, 140, 0): HP 2000 %, Max 75 / Min 25 per 10000 of max HP,
    // EXP 0; element bytes 100 / 0 / 0 / 0 / 0 / 100 / 100 = Fire / Blizzard / Thunder / dark do 0: sora_boss_seph.h HL_SP_ELEM),
    // przt -1 = none (V init arg), init (V L1214 -> L12731): W+48 400, W+52 900, W+36 blend 8, W+64 0.7 / W+68 0.3 (the phase rates);
    // body = HIT spheres r20-35 on bones 161 / 2 / 230 / 5 / 47, OBJ cylinder r70 h110 ph120, top bone 231 cm high (GUESS cylinder r70
    // h230); lock part = TARGET bone 161 r30 h100 (GUESS height 150); turn 0 = the engine default (move struct +8 = 0, V L2796);
    // run 2 (move struct +12, V); react_rule 2 = a boss's own OBJ_DAMAGE (sora_boss_seph.h hl_sp_damage)
    {"Sephiroth", "seph", 140, 0, HLK(2000), HLK(75), HLK(25), HLK(0), 400, 900, 1e9f, 8, 70, 230, 150, 30,
     HL_SEPH_WIN, 14, HL_SEPH_ATKP, 12, HL_SEPH_SPH, 9, 0, 0,
     "N_HB630", {0, 0, 0, 0, 0, 0, 0, 0, 0}, 0, 2, 60, 0, {0, 0, {0, 0, 0}, 0}, true, true, 2, 0, 0, NULL, 0, 0},
    HL_LW_KIND_ROW  // (s324 lw1) Lingering Will's row (sora_boss_lw_kind.h)
};

// Shadow motion slots (V: mset + OpenKH MotionName, S324 1.2)
enum {
    HLM_IDLE = 0, HLM_RUN = 2, HLM_FALL = 4, HLM_LAND = 5,
    HLM_DMG_FH = 10, HLM_DMG_FL = 11, HLM_DMG_BH = 12, HLM_DMG_BL = 13,
    HLM_BLOW_F = 16, HLM_BLOW_F_LAND = 17, HLM_BLOW_B = 18, HLM_BLOW_B_LAND = 19,
    HLM_LEAVE = 45, HLM_FOOTWORK = 47, HLM_REFL0 = 140, HLM_REFL1 = 141,
    HLM_SINK = 161, HLM_EMERGE = 162, HLM_CRAW_L = 201, HLM_CRAW_R = 202, HLM_CRAW_F = 203,
    HLM_JUMP = 3, HLM_WALK = 1,  // (s324 heartless3: shared MotionName ids, V OpenKH enum)
};

// ---------------------------------------------------------------- acts (the act tables of M_EX020 / M_EX010 / M_EX050 OBJ_INIT, V)
enum {
    HLA_NONE = 0, HLA_APPEAR, HLA_MODE_BATTLE, HLA_BTL_ATTACK, HLA_BTL_SHORT, HLA_BTL_LONG, HLA_MODE_REVENGE, HLA_RVG_SHORT,
    HLA_RVG_LONG, HLA_BATTLE_IDLE, HLA_CRAW_L, HLA_CRAW_R, HLA_CRAW_F, HLA_MOVE_TARGET, HLA_MOVE_ROUND, HLA_MOVE_STARGET,
    HLA_LEAVE, HLA_DEAD,
    // (s324 heartless3) the Soldier's (M_EX010) and the Large Body's (M_EX050) acts; idle / idle_time / footwork are in both tables
    HLA_IDLE, HLA_IDLE_TIME, HLA_FOOTWORK, HLA_MOVE_STEP, HLA_FIGHT, HLA_ATK_CRAW, HLA_ATK_KICK, HLA_ATK_JUMP, HLA_MOVE_BACK,
    HLA_MOVE_ROLL, HLA_ANGRY, HLA_THINK, HLA_MOVE_WALK, HLA_ATK_BRUSH, HLA_ATK_DUSH, HLA_ATK_DUSH_HIT, HLA_ATK_CURLING,
    HLA_ATK_CURLING_HIT, HLA_BTL_NORMAL, HLA_BTL_HARD,
    // (s324 boss1) Dark Thorn's (B_BB110 act table, V); move_target / move_back / idle_time / atk_craw / mode_* are the names above
    HLA_DT_BATTLE_START, HLA_DT_ATTACK, HLA_DT_SHORT, HLA_DT_LONG, HLA_DT_STEP, HLA_DT_HOP, HLA_DT_MOVE_ANGLE, HLA_DT_MOVE_CENTER,
    HLA_DT_ONLY_RIP, HLA_DT_ATK_RIP, HLA_DT_CALL_ZAKO, HLA_DT_WEAK, HLA_DT_STEALTH_DMG, HLA_DT_DOWN_SHOCK,
    HLA_DT_REVENGE, HLA_DT_AIR_REVENGE, HLA_DT_STEALTH,  // (s324 boss2: the engine's revenge act + its air form, the stealth act)
    HLA_DT_CRAW_HIT, HLA_DT_CHAND_REF,  // (s324 boss3: the grab's carry + throw, the chandelier spin reflected; sora_boss_room.h)
    // (s324 seph1) Sephiroth's (N_HB630 act table, V names); battle_start / mode_battle / mode_revenge / btl_normal / idle / revenge /
    // dead are the names above (sora_boss_seph.h)
    HLA_SP_SPIN, HLA_SP_UPPER, HLA_SP_AIR, HLA_SP_SPLIT, HLA_SP_WARP, HLA_SP_WALK,
    // (s324 seph2) his stage 2 (sora_boss_seph2.h; V names from the same act table): the phase picks, power_up, the four magic
    // attacks, the moves they push; btl_hard is the name above
    HLA_SP_RVG_HARD, HLA_SP_BTL_SUPER, HLA_SP_RVG_SUPER, HLA_SP_POWER, HLA_SP_ANGEL, HLA_SP_FLARE_S, HLA_SP_FLARE_L, HLA_SP_METEOR,
    HLA_SP_FAIGA, HLA_SP_RUN_TARGET, HLA_SP_RUN_ROLL, HLA_SP_SLIDE_ROLL, HLA_SP_HOP,
    // (s324 lw1) Lingering Will's (B_EX420 act table, V names; sora_boss_lw.h): battle_start / mode_battle(_boss) / mode_revenge(_boss) /
    // btl_normal / btl_hard / move_target / revenge / dead are the names above
    HLA_LW_SWORD, HLA_LW_SWORD_END, HLA_LW_WHIP, HLA_LW_KNUCKLE, HLA_LW_HS, HLA_LW_HS_C, HLA_LW_HS2, HLA_LW_HS2_C, HLA_LW_HS3,
    HLA_LW_HS3_C, HLA_LW_JUMP, HLA_LW_IDLE_WAIT, HLA_LW_BTL_SUPER, HLA_LW_RVG, HLA_LW_RVG_HARD, HLA_LW_RVG_SUPER,
    // (s325 lw2) his SUPER_HARD (sora_boss_lw2.h, key lwsh): the desperation + atk_knuckle_combo (built), then the other modes' acts
    // btl_super_hard / rvg_super_hard / revenge name (V names, NOT BUILT yet: each one is skipped in one frame, logged)
    HLA_LW_SUPER_SWORD, HLA_LW_KNUCKLE_C, HLA_LW_NB_ROD_ATK, HLA_LW_NB_ROD_MAGIC, HLA_LW_NB_BOW_FIRE, HLA_LW_NB_BOW_FIRE_NW,
    HLA_LW_NB_BAZU, HLA_LW_NB_BAZU_WARP, HLA_LW_NB_BAZU_NEAR, HLA_LW_NB_BAZU_SHORT, HLA_LW_NB_BIKE_SHORT, HLA_LW_NB_BIKE_B,
    HLA_LW_NB_BIKE_A2, HLA_LW_NB_BIKE_SWARP, HLA_LW_NB_HS_BIKE2, HLA_LW_NB_OPT_CALL, HLA_LW_NB_RUSH_AIR,
    // (s325 lw4) his ROD weapon mode's highspeed_move4 / 5 (+ _combo) (V names; sora_boss_lw4.h, key lwrod). atk_rod_attack /
    // atk_rod_magic are the NB_ROD ids above: built for a lwrod-1 Lingering Will, still skipped for the others
    HLA_LW_HS4, HLA_LW_HS4_C, HLA_LW_HS5, HLA_LW_HS5_C,
    HLA_N
};
static const char *const HL_ACT_NAME[HLA_N] = {"none", "appear_shadow", "mode_battle", "btl_attack", "btl_short", "btl_long",
                                              "mode_revenge", "rvg_short", "rvg_long", "battle_idle", "atk_craw_l", "atk_craw_r",
                                              "atk_craw_f", "move_target", "move_shadow_round", "move_shadow_target", "leave", "dead",
                                              "idle", "idle_time", "footwork", "move_step", "fight", "atk_craw", "atk_kick", "atk_jump",
                                              "move_back", "move_roll", "angry", "think", "move_walk", "atk_brush", "atk_dush",
                                              "atk_dush_hit", "atk_curling", "atk_curling_hit", "btl_normal", "btl_hard",
                                              "battle_start", "attack", "short", "long", "step", "hop", "move_target_angle",
                                              "move_center", "only_rip", "atk_rip", "call_dark_zako", "weak_mode", "stealth_damage",
                                              "down_shock_start", "revenge", "air_revenge", "stealth",
                                              "atk_craw_hit", "chandelier_ref",
                                              "atk_spin_slash", "atk_upper", "atk_air_slash", "atk_split_flash", "move_warp",
                                              "move_walk_target",
                                              "rvg_hard", "btl_super_hard", "rvg_super_hard", "power_up", "atk_hless_angel",
                                              "atk_shadow_flare_s", "atk_shadow_flare_l", "atk_meteor", "atk_faiga_wall",
                                              "move_run_target", "move_run_roll", "move_slide_roll", "move_hop",
                                              "atk_sword", "atk_sword_end", "atk_whip", "atk_knuckle", "highspeed_move",
                                              "highspeed_move_combo", "highspeed_move2", "highspeed_move2_combo", "highspeed_move3",
                                              "highspeed_move3_combo", "move_jump", "idle_wait", "btl_super_hard", "rvg_normal",
                                              "rvg_hard", "rvg_super_hard",  // (s324 lw1)
                                              "atk_super_sword", "atk_knuckle_combo", "atk_rod_attack", "atk_rod_magic", "atk_bow_fire",
                                              "atk_bow_fire_no_warp", "atk_bazu", "atk_bazu_warp", "atk_bazu_warp_near",
                                              "atk_bazu_warp_short", "atk_bike_short", "atk_bike_b", "atk_bike_a2", "atk_bike_short_warp",
                                              "highspeed_move_bike2", "atk_option_call", "revenge_option_rush_air",  // (s325 lw2)
                                              "highspeed_move4", "highspeed_move4_combo", "highspeed_move5", "highspeed_move5_combo"};  // (s325 lw4)

// events out of one hl_tick / hl_take_hit (the glue logs / pays / draws them)
enum {
    HLE_ACT = 1,        // the act changed (o->act)
    HLE_ATK = 2,        // an attack motion started (o->slot)
    HLE_HURT = 4,       // a damage reaction started (o->slot)
    HLE_KILLED = 8,     // HP reached 0 now: pay EXP + prize once
    HLE_GONE = 16,      // the dead / leave act is over: remove it
    HLE_LEFT = 32,      // the leave act started (too far)
    HLE_SINK = 64,      // sank into the floor (shadow move on)
    HLE_EMERGE = 128,   // the emerge started
    HLE_LANDED = 256,   // atk_craw_f landed
    HLE_GUARDHIT = 512, // (s324 heartless3) its hit landed on its own act's callback (dash / curl -> its _hit act)
    HLE_SHOCK = 1024,   // (s324 heartless3) an effect attack (the slam's shockwave) started (o->shock_t = 0)
    HLE_FX = 2048,      // (s324 heartless3) a script effect: o->fx_req = its PAX element id (the Large Body's angry effect 10)
    HLE_HITBACK = 4096, // (s324 heartless3) a hit it took without a reaction motion (the Large Body's hitback)
    HLE_ORB = 8192,     // (s324 boss1) a call_dark_zako orb changed phase (o->orb_ev = the orbs' bits)
    HLE_WARP = 16384,   // (s324 seph1) it warped (move_warp's obj_fly): pos / floor_y are the new place (the glue re-reads its floor)
};

// the motion facts the core needs from the bake (host): frames / loop start of a slot (0 = missing), root delta between two clocks
// in the entity frame (+x left, +y up, +z ahead, cm)
typedef struct {
    void *ctx;
    int (*frames)(void *ctx, int slot);
    int (*loop)(void *ctx, int slot);
    bool (*root)(void *ctx, int slot, float c0, float c1, float d[3]);
    bool (*root_at)(void *ctx, int slot, float c, float p[3]);  // (s324 heartless3) the root's place at clock c (NULL = none)
} HlMotIf;

#define HL_QMAX 16  // (s324 lw1: 8 -> 16: Lingering Will's btl_normal pushes up to 12 acts (V L31067 path); the other kinds push <= 8)
typedef struct { uint8_t ph; float t, p[3], d[3], base_y; } HlOrb;  // (s324 boss1) one call_dark_zako orb (sora_boss_core.h)
// (s324 seph2) one of Sephiroth's magic shots (sora_boss_seph2.h): a Shadow Flare orb, a meteor rock, a rock's impact, a fire wall
// pillar. kind 0 = free; ph = its phase; t = frames left in it; sp = speed (cm / f); p = place (cm), d = flight direction, off = a flare
// orb's place round Sora; gy = the ground height a rock falls to; scale = a rock's growing scale; hit = it already hit (one hit each)
typedef struct { uint8_t kind, ph, hit, flare; float t, sp, scale, gy, cool, p[3], d[3], off[3]; } HlShot;
#define HL_SP_SHOTS 32
typedef struct {
    bool used;
    int kind;
    float pos[3], face;            // feet, cm; yaw
    float floor_y;                 // the floor under it this tick (host)
    float vy, vf;                  // in a jump: vertical speed (cm / frame, up +), forward speed
    bool air;
    int hp, hp_max, level;         // KH2 HP (lvpm x enmp %), the battle level it was made at
    uint32_t rng;
    // acts
    int act, q[HL_QMAX], nq;
    float at, timer;               // frames in this act / an act's own countdown
    int ph;                        // the act's phase
    float pt[3], pt2[3], stop;     // glide / run goal, the second round point, the stop distance
    float w4;                      // W4 (degrees): the glide's wobble phase (V: init random 360, += 3..5 per frame)
    float gwish, gmoved;           // the glide's wished / done distance this frame (the 30 % stop rule)
    int counter, revenge;          // W+16, W+20
    // motion (the glue blends from from_slot / from_clock over blend frames when blend_n > 0)
    int slot;
    float clock;
    bool loop, ended;
    float lp;                      // (s324 seph2) the loop start frame of the last wrap (a wrap replays lp..end only)
    int from_slot;
    float from_clock, blend_n;
    bool mot_new;
    // state
    bool nocontrol;                // a damage / recoil motion plays: acts wait (V: enemy_is_no_control)
    int nc_next;                   // a blow's landing motion after the air part (0 = none)
    bool shadow_move;              // sunk in the floor (V: obj+0x8c8 bit 0x40): no hits, no lock-on (G: flags 3 + 1 meaning)
    bool hidden;                   // not drawn (appear's first frames, GUESS)
    float alpha;                   // KH2's sysobj alpha 0..1 (the glue has no alpha draw: GUESS look, see the glue)
    float fade, fade_n;            // a running fade (sysobj_fadein / fadeout): -1 out, +1 in
    int hit_mask;                  // attack groups that already hit during this motion (one hit per window)
    float dead_t;                  // the dead / leave act's clock
    float acc;                     // frame accumulator (hl_tick's substeps)
    float tgt_d;                   // last flat distance to the target (cm)
    float tgt_yaw;                 // (s324 heartless3) last yaw from it to the target (diag: facing him / away)
    int ev;                        // HLE_* of the last call
    // ---- (s324 heartless3) the Soldier's / Large Body's runner
    int angry;                     // W+24 (Large Body: 1 = angry, below 40 % HP)
    bool wish_on, wish_track;      // obj_wish_dir: it turns toward `wish` at the kind's speed; track = re-aimed at the target each frame
    float wish;
    float mv_t, mv_near, mv_far, mv_ang;  // the mover (KH2 L3433 / L3550): timer, stop nearer / farther than, angle offset (rad, signed)
    int mv_slot;                   // its locomotion motion
    int next_slot;                 // a motion act's next motion at its end (-1 none)
    int face_mode;                 // a motion act: 0 face the target once at the start, 1 every frame, 3 never (V: L2086 mode 3)
    float wait;                    // a motion act's wait after its motion (atk_brush 210, atk_jump 10, ...)
    float vel[3];                  // the Soldier's atk_jump dive (cm / frame, 3D)
    bool dive;
    float push, push_dir[2];       // a push (KH2 re:0x3D4960: power x 0.1 cm / frame; GUESS decay x0.9 a frame)
    uint8_t cool[8];               // a window group's re-hit countdown (atkp Interval)
    float shock_t;                 // the shockwave's age (frames, -1 = none), its centre, did it hit
    float shock_c[3];
    bool shock_hit;
    int fx_req;                    // HLE_FX: the PAX element id
    float root_y;                  // the motion's root y now (cm; drawn, not physics)
    // ---- (s324 boss1) Dark Thorn (B_BB110 work vars, V names from its bdx)
    int dt_btl;                    // W4508: mode_battle runs since its last rip
    int dt_stealth;                // W4512: 0 = stealth (obj_set_stealth after the roar), 1 = broken (stage 1: nothing breaks it)
    int dt_nost;                   // W4516: mode_battle runs since the stealth broke
    int dt_rip;                    // W4524: 1 once it ran atk_rip (KH2 then picks down_shock_start: NOT BUILT, GUESS -> atk_rip)
    float center[3];               // the room's centre (KH2: the map origin = the ballroom's middle; LoK: where it spawned)
    float mspeed;                  // obj_motion_speed (0 = 1; the dead act's 0.05)
    bool in_finish;                // the hit it takes now is a combo finisher (KH2 damage_is_finish; the glue sets it)
    int rip_n, rip_mot;            // atk_rip: moves done (5 in all, V), the move playing
    float mv_a, mv_add, mv_lim;    // move_target_angle: angle (deg), its per-frame part, the stop distance
    bool mv_out, mv_stop;          // (move_target_angle: it started near him = it circles out to mv_lim)
    float tspeed;                  // a turn speed asked by the act (obj_turn_dir's third arg, rad / frame: GUESS units; 0 = default)
    bool zk_on, zk_first;          // call_dark_zako's magic thread (V L6624): on, the first orb not made yet
    float zk_t, zk_next;           // its 600-frame life, the next orb's countdown (70, then every 60)
    HlOrb orb[12];                 // the orbs: ph 0 off, 1 puddle 54 f, 2 charge 40 f, 3 rise 8 f, 4 fly
    int orb_ev;                    // HLE_ORB: bit k = orb k entered a new phase this tick
    // ---- (s324 boss2) KH2's engine revenge (re:0x3DBB90 / 0x3DBBF0 / 0x40DD70 trigger 28, V; sora_boss_core.h)
    float rv, rv_lim;              // obj +0xD48 the revenge count (+ atkp +0x2A per hit taken, -1 a frame), +0xD4C its limit (100)
    int rv_ps;                     // the motion slot / clock of the last frame (trigger 28's frame crossing)
    float rv_pc;
    int rv_n;                      // revenges started (diag)
    // ---- (s324 boss3) the ballroom acts (sora_boss_room.h; all 0 = boss2's behaviour)
    bool dt_room;                  // its ballroom acts are on (live key bossroom 1 at its spawn): KH2's room frame, atk_craw_hit, ...
    bool dt_chand;                 // ... and the chandelier's bake is there: down_shock_start (else boss1's stand-ins atk_rip / atk_craw)
    bool nocoll;                   // method_obj_disable_collision(10) (V down_shock_start .. go_down): Sora's hits / lock-on pass through
    bool aloft;                    // no floor under it (the wall jump, the chandelier): pos[1] is not put on the floor
    float room_yaw;                // the room's +z (KH2: from its spawn point toward the room's origin)
    int ch_act, ch_slot;           // the chandelier F_BB050: its act (HL_CH_*), its motion
    float ch_clock, ch_y, ch_y0;   // its clock, its height over its rest place (cm; its motions' root y), the height its act started at
    bool ch_ended;
    float ch_face;
    int cw_ph;                     // atk_craw_hit: 0 none, 1 carry (Sora on bone 71), 2 thrown (he flies at cw_pt), 3 over
    float cw_pt[3];                // the throw's point (KH2 room (-297, -250, -2250))
    float spin_cool;               // the spin's atkp 536 Interval countdown (60, V)
    bool spin_was;                 // the spin attack was live last frame (its start / end lines)
    int room_ev;                   // HLR_* events of the room acts (the glue reads + clears them)
    // ---- (s324 seph1) per-window hits (a HlBoss.win_hits boss) + Sephiroth's work vars (sora_boss_seph.h; V names from N_HB630's bdx)
    uint64_t win_mask;             // its windows (bit = row of the kind's win table) already spent during this motion (s325 lw2: 32 -> 64
                                   // rows: Lingering Will's 15 + his desperation's 30)
    int sp_w16, sp_w20, sp_w24;    // W+16 btl_normal's counter, W+20 reaction hits taken, W+24 the phase (0 normal, 1 hard, 2 super hard)
    int sp_w64;                    // W64: move_walk_target's count (his voice every 5th)
    int sp_air_n;                  // atk_air_slash's repeats left (V s32: 3 / 5 / 7 by phase)
    float sp_mv;                   // a range-1 movement speed (atk_spin_slash 0 / 20 / 70, atk_split_flash's (d - 600) / 100 x 13)
    bool sp_mv_set;                // atk_split_flash: its speed was taken (at range 1's first frame, V L5144)
    int wp_ph;                     // a warp (V L3875 / L3938 / L4003): 0 none, 1 gone (fading out, hidden), 2 over
    float wp_t;                    // its hidden frames left (V: fade out 4, wait 20 + 8)
    int wp_sec;                    // bg_get_random_pos' 8-sector counter (V re:0x3F3FA0: KH2's own is one global)
    int tgt_life;                  // Sora's life now (the host sets it before hl_tick; 0 = not known: tests)
    int sp_ev;                     // HLS_* events of Sephiroth's acts (the glue logs + clears them)
    int sp_voice;                  // the last voice id his script asked for (V: 24 battle_start, 28 walk, 29 phase 1, 32 dead)
    // ---- (s324 seph2) Sephiroth's stage 2 (sora_boss_seph2.h): all 0 / sp_stage 1 = stage 1 exactly
    int sp_stage;                  // 1 = stage 1's picks (btl_normal stands in), 2 = KH2's phase picks + his magic (key seph 2 at his spawn)
    int sp_w60;                    // W60: btl_hard / rvg_* count of small flares (3 -> a large one)
    int sp_w68;                    // W68: power_up done (V L9259 at its end; btl_super_hard starts it while 0)
    int sp_fx[12], sp_nfx;         // script effects asked this tick (PAX element ids; the glue starts them bound to him, then clears)
    bool sp_fx_sora;               // ... sp_fx 20 / 21 / 22 go on Sora (obj_effect_start_bind_other, the Heartless Angel)
    HlShot shot[HL_SP_SHOTS];      // his flare orbs / meteor rocks / impacts / fire wall pillars
    uint32_t shot_ev;              // bit k = shot k started / changed phase / ended this tick (the glue's effects)
    int fl_left, fl_n;             // a Shadow Flare's spawner (V L5879): orbs still to make, its count (3 / 10)
    float fl_t, fl_ang;            // its 2-frame countdown, the next orb's angle
    int mt_left;                   // the meteor thread (V L7515): rocks still to make (60), every 10 frames
    float mt_t, mt_p;              // its countdown, the chance a rock aims at Sora himself (V s64: 0.1, + 0.1 a miss)
    float ag_t;                    // the Heartless Angel thread (V L5513): frames to its strike (-1 none)
    bool vac;                      // the fire wall's vacuum (V vacuum_create at his place, power 6, near 250, rate 0.01, range 2000)
    float vac_p[3];
    float fw_t, fw_s;              // atk_faiga_wall: its 300 frames, the pillar countdown (every 20)
    float mt_w16[3], mt_w32[3];    // atk_meteor's two room points (V W16 / W32; LoK: from his spawn point, GUESS)
    int sp_ev2;                    // HLS2_* events of stage 2 (the glue reads + clears them)
    HlLwVars lw;                   // (s324 lw1) Lingering Will's work vars (sora_boss_lw_vars.h)
} HlObj;

// ---------------------------------------------------------------- small helpers
static inline float hl_rnd(HlObj *o) {  // [0, 1), xorshift32
    uint32_t x = o->rng ? o->rng : 0x9E3779B1u;
    x ^= x << 13, x ^= x >> 17, x ^= x << 5;
    o->rng = x;
    return (float)(x & 0xFFFFFF) / 16777216.0f;
}
static inline float hl_range(HlObj *o, float a, float b) { return a + (b - a) * hl_rnd(o); }  // KH2 random_range (V shape)
static inline float hl_wrap(float a) {
    while (a > HL_PI) a -= 2 * HL_PI;
    while (a < -HL_PI) a += 2 * HL_PI;
    return a;
}
static inline float hl_flat(const float a[3], const float b[3]) { return hypotf(a[0] - b[0], a[2] - b[2]); }
static inline float hl_yaw_to(const float from[3], const float to[3]) { return atan2f(to[0] - from[0], to[2] - from[2]); }
static inline const HlKind *hl_kind(const HlObj *o) { return &HL_KINDS[o->kind >= 0 && o->kind < HL_NKINDS ? o->kind : 0]; }

// KH2 lvpm-based HP (V: rva 0x3C2240 HP = ceil(hp% x lvpm.hp_mul / 100))
static inline int hl_hp_of(int hp_pct, int hp_mul) {
    int hp = (hp_pct * hp_mul + 99) / 100;
    return hp < 1 ? 1 : hp;
}
// EXP of a kill (GUESS: lvpm[level].exp x enmp exp % / 100, rounded up, at least 1; S54 "community reading", not traced)
static inline int hl_exp_of(int exp_pct, int lv_exp) {
    int e = (exp_pct * lv_exp + 99) / 100;
    return e < 1 ? 1 : e;
}
// Sora's hit on it: KH2 FUN_1403c12f0 (V, S109; sora_levels.h sl_kh_apply): V = S - Def, V <= Cap, V >= max(1, Min) (Min wins),
// dmg = ceil(Power x V / 100), then x difficulty dealt (pct, ceil). Cap / Min = enmp value x max HP / 10000, rounded up.
static inline int hl_dmg_in(int S, int def, int power, int hp_max, int cap_pm, int min_pm, int diff_pct, int *v_out) {
    int cap = (int)(((int64_t)cap_pm * hp_max + 9999) / 10000), mn = (int)(((int64_t)min_pm * hp_max + 9999) / 10000);
    int v = S - def;
    if (v > cap) v = cap;
    if (v < (mn > 1 ? mn : 1)) v = mn > 1 ? mn : 1;
    if (v_out) *v_out = v;
    if (power <= 0) return 0;
    int d = (power * v + 99) / 100;
    if (d < 1) d = 1;
    d = (diff_pct * d + 99) / 100;
    return d < 1 ? 1 : d;
}
// its hit on Sora: the same function with the enemy as attacker (V, S109 sec 4; sora_levels.h sl_def_tick):
// V = clamp(enemy lvpm Str - Sora Def, [max(1, MinStr), MaxStr]); dmg = ceil(Power x V / 100) x difficulty taken (pct, ceil)
static inline int hl_dmg_out(int str, int min_str, int max_str, int def, int power, int taken_pct, int *v_out) {
    int lo = min_str > 1 ? min_str : 1, hi = max_str > lo ? max_str : lo;
    int v = str - def;
    v = v < lo ? lo : v > hi ? hi : v;
    if (v_out) *v_out = v;
    if (power <= 0) return 0;
    int d = (power * v + 99) / 100;
    if (d < 1) d = 1;
    d = (taken_pct * d + 99) / 100;
    return d < 1 ? 1 : d;
}
// damage reaction class of an atkp EnemyReaction byte (V: FUN_1403ce980): {1,12} -> 1, {3,6,8,10,13,16,18} -> 3,
// {4,7,9,11,15,17} -> 4, else 0. damage_is_reaction = class > 1 (V: 0x431F70).
static inline int hl_react_class(int r) {
    switch (r) {
    case 1: case 12: return 1;
    case 3: case 6: case 8: case 10: case 13: case 16: case 18: return 3;
    case 4: case 7: case 9: case 11: case 15: case 17: return 4;
    default: return 0;
    }
}
static inline const HlAtkp *hl_atkp(const HlKind *k, int id) {
    for (int i = 0; i < k->natkp; i++) if (k->atkp[i].id == id) return &k->atkp[i];
    return NULL;
}
// (s324 heartless3) a window's atkp row (id + SubId)
static inline const HlAtkp *hl_win_atkp(const HlKind *k, const HlWin *w) {
    if (!w) return NULL;
    for (int i = 0; i < k->natkp; i++) if (k->atkp[i].id == w->atkp && k->atkp[i].sub == w->sub) return &k->atkp[i];
    return hl_atkp(k, w->atkp);
}

// ---------------------------------------------------------------- motion
static void hl_motion(HlObj *o, const HlMotIf *mi, int slot, float blend, bool loop) {
    if (o->slot >= 0 && blend > 0) o->from_slot = o->slot, o->from_clock = o->clock, o->blend_n = blend;
    else o->blend_n = 0;
    o->slot = slot, o->clock = 0, o->loop = loop, o->ended = false, o->mot_new = true, o->hit_mask = 0;
    o->lp = 0;
    o->win_mask = 0;  // (s324 seph1: a win_hits boss's spent windows; 0 for every other kind)
    memset(o->cool, 0, sizeof o->cool);
    (void)mi;
}
static float hl_frames(const HlMotIf *mi, int slot, float dflt) {
    int n = mi && mi->frames ? mi->frames(mi->ctx, slot) : 0;
    return n > 0 ? (float)n : dflt;
}
// motions that move the body by their root curve (V: run 2 = 166.67 cm / 40 f; claws 201 -55, 202 +253; blow land 17; recoils)
static bool hl_root_moves(int slot) {
    return slot == HLM_RUN || slot == HLM_CRAW_L || slot == HLM_CRAW_R || (slot >= HLM_DMG_FH && slot <= 21) || slot == HLM_REFL0 ||
           slot == HLM_REFL1;
}
static void hl_root_apply(HlObj *o, const HlMotIf *mi, float c0, float c1) {
    if (!mi || !mi->root || c1 <= c0) return;
    if (!(o->kind >= 0 && o->kind < HL_NKINDS && HL_KINDS[o->kind].root_all) && !hl_root_moves(o->slot)) return;  // (s324 heartless3)
    float d[3] = {0, 0, 0};
    if (!mi->root(mi->ctx, o->slot, c0, c1, d)) return;
    float fx = sinf(o->face), fz = cosf(o->face);
    o->pos[0] += d[2] * fx + d[0] * fz, o->pos[2] += d[2] * fz - d[0] * fx;  // (+x left, +z ahead: the mod's sm_root rule)
}
// one frame of the playing motion (clock, loop / end, root motion)
static void hl_motion_step(HlObj *o, const HlMotIf *mi) {
    if (o->slot < 0) return;
    float n = hl_frames(mi, o->slot, 60), c0 = o->clock, c1 = c0 + (o->mspeed > 0 ? o->mspeed : 1);  // (s324 boss1: obj_motion_speed)
    if (c1 >= n) {
        if (o->loop) {
            float lp = mi && mi->loop ? (float)mi->loop(mi->ctx, o->slot) : 0;
            if (lp < 0 || lp >= n) lp = 0;
            hl_root_apply(o, mi, c0, n);
            c1 = lp + (c1 - n);
            o->lp = lp;
            hl_root_apply(o, mi, lp, c1);
            o->clock = c1;
            // (a looping motion's windows open again: none of the Shadow's attacks loop; s324 heartless3: a group still in its
            // atkp Interval countdown keeps waiting - the Large Body's curl, Interval 30, loops every 24 frames)
            for (int g = 0; g < 8; g++)
                if (!o->cool[g]) o->hit_mask &= ~(1 << g);
            o->hit_mask &= 0xFF;
            o->win_mask = 0;  // (s324 seph1)
            return;
        }
        hl_root_apply(o, mi, c0, n);
        o->clock = n, o->ended = true;
        return;
    }
    hl_root_apply(o, mi, c0, c1);
    o->clock = c1;
}

// ---------------------------------------------------------------- the act runner
static void hl_act_enter(HlObj *o, const HlMotIf *mi, const float tgt[3]);
static void hl_act_start(HlObj *o, const HlMotIf *mi, const float tgt[3], int act) {  // KH2 obj_act_start: replace now
    o->act = act, o->at = 0, o->ph = 0, o->timer = 0, o->ev |= HLE_ACT;
    hl_act_enter(o, mi, tgt);
}
static void hl_act_push(HlObj *o, int act) {  // KH2 obj_act_push: after the current one
    if (o->nq < HL_QMAX) o->q[o->nq++] = act;
}
static void hl_act_clear(HlObj *o) { o->nq = 0; }  // KH2 obj_act_clear
static void hl_act_next(HlObj *o, const HlMotIf *mi, const float tgt[3]) {
    int a = HLA_MODE_BATTLE;  // (G: an empty queue = mode_battle; the script pushes it on every path)
    if (o->nq > 0) {
        a = o->q[0];
        memmove(o->q, o->q + 1, (size_t)(o->nq - 1) * sizeof o->q[0]);
        o->nq--;
    }
    hl_act_start(o, mi, tgt, a);
}

// the leave check (V: L2152 obj_leave when farther than the leave distance; the Shadow: 2000)
static bool hl_leave_check(HlObj *o, const HlMotIf *mi, const float tgt[3]) {
    if (o->tgt_d <= hl_kind(o)->leave_r) return false;
    hl_act_clear(o);
    hl_act_start(o, mi, tgt, HLA_LEAVE);
    return true;
}

// turning: KH2's move struct turn 0 = the engine default (GUESS: 12 degrees / frame); set_dir = at once (V: obj_set_dir)
#define HL_TURN 0.2094f
static void hl_turn_to(HlObj *o, float want) {
    float d = hl_wrap(want - o->face);
    if (d > HL_TURN) d = HL_TURN;
    if (d < -HL_TURN) d = -HL_TURN;
    o->face = hl_wrap(o->face + d);
}

// the sink (V: L2835): motion 161 from 0, alpha 1 - t / loop_top; at the loop top alpha 1 + shadow_move_start
static void hl_sink_start(HlObj *o, const HlMotIf *mi) { hl_motion(o, mi, HLM_SINK, 0, true); o->ph = 1, o->timer = 0; }
// -> true while sinking
static bool hl_sink_step(HlObj *o, const HlMotIf *mi) {
    float top = mi && mi->loop ? (float)mi->loop(mi->ctx, HLM_SINK) : 48;
    if (top <= 0) top = 48;
    o->timer += 1;
    if (o->timer < top) { o->alpha = 1 - o->timer / top; return true; }
    o->alpha = 1, o->shadow_move = true, o->ev |= HLE_SINK;
    return false;
}
// one frame of the floor glide (V: L2967 + L3219): direction to the point turned by sin(W4) x 60 deg, speed = that distance per
// frame capped at 14 cm, W4 += 3..5. -> true = keep gliding (stop: timer out, within stop, or moved < 30 % of the wish)
static bool hl_glide_step(HlObj *o) {
    o->alpha = 0.1f;
    float dx = o->pt[0] - o->pos[0], dz = o->pt[2] - o->pos[2];
    float r = sinf(o->w4 * HL_PI / 180.0f) * 60.0f * HL_PI / 180.0f, c = cosf(r), s = sinf(r);
    // vector_roty: a yaw turn of the (x, z) vector by r (KH2's sign convention for roty: GUESS, both are a +-60 deg wobble)
    float vx = dx * c + dz * s, vz = -dx * s + dz * c, len = hypotf(vx, vz);
    if (len > 1e-4f) o->face = atan2f(vx, vz);  // (obj_turn_dir with turn 0: G = at once)
    float sp = len < 14.0f ? len : 14.0f;
    o->gwish = sp, o->gmoved = 0;
    if (len > 1e-4f) {
        o->pos[0] += vx / len * sp, o->pos[2] += vz / len * sp;
        o->gmoved = sp;  // (no walls in the core: the host may shorten it, see hl_glide_blocked)
    }
    o->w4 += hl_rnd(o) * 2.0f + 3.0f;
    o->timer -= 1;
    float d = hypotf(o->pt[0] - o->pos[0], o->pt[2] - o->pos[2]);
    if (o->timer <= 0 || d < o->stop) return false;
    if (o->gwish > 0 && o->gmoved < o->gwish * 0.3f) return false;
    return true;
}
static void hl_glide_to(HlObj *o, const float p[3], float stop) {
    memcpy(o->pt, p, sizeof o->pt);
    o->stop = stop, o->timer = hl_range(o, 75.0f, 120.0f);
}
static void hl_emerge_start(HlObj *o, const HlMotIf *mi) {  // V: L2682
    o->shadow_move = false;
    hl_motion(o, mi, HLM_EMERGE, 0, false);
    o->alpha = 0, o->ev |= HLE_EMERGE;
}
// -> true while emerging; at the end: motion 47 blend 2 (V)
static bool hl_emerge_step(HlObj *o, const HlMotIf *mi) {
    float n = hl_frames(mi, HLM_EMERGE, 66);
    o->alpha = o->clock / n > 1 ? 1 : o->clock / n;
    if (!o->ended) return true;
    o->alpha = 1;
    hl_motion(o, mi, HLM_FOOTWORK, 2, true);
    return false;
}

// one attack: face the target once (V: L1874 wish_dir; turn speed G = at once), the motion to its end
static void hl_attack_start(HlObj *o, const HlMotIf *mi, const float tgt[3], int slot) {
    o->face = hl_yaw_to(o->pos, tgt);
    hl_motion(o, mi, slot, (float)hl_kind(o)->blend, false);
    o->ev |= HLE_ATK;
}

// ================================================================ (s324 heartless3) the Soldier's + Large Body's scripts
// Both are KH2 bdx act tables of the same shape (V: M_EX010 / M_EX050 .rb.bdscript; their helper calls have the same bodies):
//   motion act  L2086 / L2542(obj, motion, mode, next): wait while in the air / no control, mode != 3: obj_wish_dir at the target
//               (once), motion_change(motion, blend L2251), wait for its end, then motion_change(next) if next >= 0
//   blend       L2251 / L2707: W+36, but 0 when changing to idle 0 from anything but walk 1 / run 2
//   mover       L3433 / L3550(obj, T, angle, near, far): every frame toward pos + roty(dir to the target, +-angle) x 500 with the move
//               struct's run motion (blend 8) + obj_turn_dir, stop after T frames, nearer than near or farther than far (the sign of
//               the angle: random_get(2) == 0 -> +, V)
// obj_wish_dir / obj_turn_dir turn the body over frames at the kind's turn speed (HlKind.turn: GUESS for the Soldier).
static inline float hl_turn_of(const HlObj *o) { float t = hl_kind(o)->turn; return t > 0 ? t : HL_TURN; }
static void hl_turn_at(HlObj *o, float want, float sp) {
    float d = hl_wrap(want - o->face);
    if (d > sp) d = sp;
    if (d < -sp) d = -sp;
    o->face = hl_wrap(o->face + d);
}
static float hl_blend_to(const HlObj *o, int slot) {  // V L2251
    if (slot == HLM_IDLE && o->slot != HLM_WALK && o->slot != HLM_RUN) return 0;
    return (float)hl_kind(o)->blend;
}
// a motion act: face 0 = obj_wish_dir at the target once, 1 = every frame (L2212 in the wait loop), 3 = never; next = the motion after
// its end (-1 none); wait = frames to stay after it (atk_brush's 210 idle, atk_jump's W+36)
static void hl_mact(HlObj *o, const HlMotIf *mi, const float tgt[3], int slot, int face, int next, float wait) {
    o->face_mode = face, o->next_slot = next, o->wait = wait, o->ph = 0;
    o->wish_on = face != 3, o->wish_track = face == 1;
    if (o->wish_on) o->wish = hl_yaw_to(o->pos, tgt);
    hl_motion(o, mi, slot, hl_blend_to(o, slot), false);
}
static bool hl_mact_frame(HlObj *o, const HlMotIf *mi) {
    if (o->ph == 0) {
        if (!o->ended) return false;
        o->ph = 1, o->wish_track = false;
        if (o->next_slot >= 0) hl_motion(o, mi, o->next_slot, 0, true);  // (V: motion_change(next, 0))
    }
    if (o->wait > 0) { o->wait -= 1; return false; }
    return true;
}
static void hl_mover(HlObj *o, float T, float ang_deg, float near_, float far_, int slot) {
    o->mv_t = T, o->mv_near = near_, o->mv_far = far_, o->mv_slot = slot, o->wish_on = false;
    o->mv_ang = (hl_rnd(o) < 0.5f ? 1.0f : -1.0f) * ang_deg * HL_PI / 180.0f;
}
static bool hl_mover_frame(HlObj *o, const HlMotIf *mi, const float tgt[3]) {
    if (o->mv_t <= 0) return true;
    float d = o->tgt_d;
    if ((o->mv_near > 0 && d < o->mv_near) || (o->mv_far > 0 && d > o->mv_far)) return true;
    // (vector_roty's sign: GUESS; +-angle is random anyway, and 0 / 180 do not care)
    hl_turn_at(o, hl_yaw_to(o->pos, tgt) + o->mv_ang, hl_turn_of(o));
    if (o->slot != o->mv_slot) hl_motion(o, mi, o->mv_slot, 8.0f, true);  // (V: the move struct's blend 8)
    o->mv_t -= 1;
    return false;
}
// the appear act (V L1605 / L2083): set_dir at the player, motion 44 to its end facing him (obj_wish_dir every frame), then idle from a
// random frame of it, then wait random 0..30 frames (the appear_way 2 skip is not taken: GUESS)
static void hl_appear(HlObj *o, const HlMotIf *mi, const float tgt[3]) {
    o->face = hl_yaw_to(o->pos, tgt), o->wish = o->face, o->wish_on = o->wish_track = true;
    hl_motion(o, mi, hl_kind(o)->appear_slot, 0, false);
    o->ph = 0;
}
static bool hl_appear_frame(HlObj *o, const HlMotIf *mi) {
    if (o->ph == 0) {
        if (!o->ended) return false;
        o->wish_track = false, o->ph = 1;
        hl_motion(o, mi, HLM_IDLE, 0, true);
        o->clock = hl_rnd(o) * hl_frames(mi, HLM_IDLE, 54);  // (V: sysobj_motion_frame_start(0, random_getf(length)))
        o->timer = hl_rnd(o) * 30.0f;
        return false;
    }
    o->timer -= 1;
    return o->timer <= 0;
}
static void hl_idle_time(HlObj *o, const HlMotIf *mi, const float tgt[3]) {  // V L2344: random 15..45 frames of idle, facing him once
    o->timer = hl_range(o, 15.0f, 45.0f);
    o->wish = hl_yaw_to(o->pos, tgt), o->wish_on = true, o->wish_track = false;
    if (o->slot != HLM_IDLE) hl_motion(o, mi, HLM_IDLE, hl_blend_to(o, HLM_IDLE), true);
}

// ---- the Soldier (M_EX010, sb/s324/heartless0/M_EX010.lite.txt; V unless marked)
static bool hl_sol_enter(HlObj *o, const HlMotIf *mi, const float tgt[3]) {
    const HlKind *k = hl_kind(o);
    float d = o->tgt_d;
    switch (o->act) {
    case HLA_APPEAR: hl_appear(o, mi, tgt); return true;
    case HLA_MODE_BATTLE:  // L2416: W+16++, leave check, target_search(0), < 300 btl_attack, < 500 btl_short, else btl_long
        o->counter++;
        if (hl_leave_check(o, mi, tgt)) return true;
        hl_act_start(o, mi, tgt, d < k->atk_r ? HLA_BTL_ATTACK : d < k->short_r ? HLA_BTL_SHORT : HLA_BTL_LONG);
        return true;
    case HLA_MODE_REVENGE:  // L2679: target_search(1), < 500 rvg_short else rvg_long, push mode_battle
        hl_act_start(o, mi, tgt, d < k->short_r ? HLA_RVG_SHORT : HLA_RVG_LONG);
        hl_act_push(o, HLA_MODE_BATTLE);
        return true;
    case HLA_BTL_ATTACK:  // L3950
        if (o->counter >= 3 && hl_rnd(o) < 0.6f) {
            o->counter = 0;
            hl_act_start(o, mi, tgt, HLA_MOVE_BACK);
            hl_act_push(o, HLA_ATK_JUMP), hl_act_push(o, HLA_IDLE);
        } else {
            if (hl_rnd(o) < 0.6f) {
                hl_act_start(o, mi, tgt, HLA_MOVE_ROLL);
                hl_act_push(o, HLA_ATK_CRAW);
            } else
                hl_act_start(o, mi, tgt, HLA_ATK_CRAW);
            hl_act_push(o, HLA_IDLE_TIME);
        }
        hl_act_push(o, hl_rnd(o) < 0.5f ? HLA_MOVE_ROLL : HLA_MOVE_STEP);
        if (hl_rnd(o) < 0.5f) hl_act_push(o, hl_rnd(o) < 0.5f ? HLA_MOVE_ROLL : HLA_MOVE_STEP);
        if (hl_rnd(o) < 0.3f) hl_act_push(o, HLA_ATK_JUMP), hl_act_push(o, HLA_IDLE);
        return true;
    case HLA_BTL_SHORT: {  // L4144
        float r = hl_rnd(o);
        if (r < 0.4f) {
            hl_act_start(o, mi, tgt, HLA_ATK_CRAW);
            hl_act_push(o, HLA_IDLE_TIME);
        } else if (r < 0.8f)
            hl_act_start(o, mi, tgt, HLA_MOVE_ROLL);
        else
            hl_act_start(o, mi, tgt, HLA_MOVE_TARGET);
        hl_act_push(o, HLA_MOVE_ROLL);
        if (hl_rnd(o) < 0.4f) hl_act_push(o, HLA_ATK_CRAW), hl_act_push(o, HLA_IDLE_TIME);
        else hl_act_push(o, HLA_MOVE_STEP), hl_act_push(o, HLA_ATK_CRAW), hl_act_push(o, HLA_IDLE_TIME);
        return true;
    }
    case HLA_BTL_LONG:  // L4249: (r < 0.3: idle_time, replaced at once:) clear, move_target
        (void)hl_rnd(o);
        hl_act_clear(o);
        hl_act_start(o, mi, tgt, HLA_MOVE_TARGET);
        return true;
    case HLA_RVG_SHORT:  // L4281
        if (o->revenge >= 2) {
            o->revenge = 0;
            if (hl_rnd(o) < 0.9f) hl_act_start(o, mi, tgt, HLA_ATK_KICK);
            else hl_act_start(o, mi, tgt, HLA_ATK_JUMP), hl_act_push(o, HLA_IDLE);
        } else {
            hl_act_start(o, mi, tgt, hl_rnd(o) < 0.6f ? HLA_ATK_JUMP : HLA_ATK_CRAW);
            hl_act_push(o, HLA_IDLE);
        }
        return true;
    case HLA_RVG_LONG:  // L4369: leave check; r < 0.7 fight else move_target; push atk_jump, atk_kick
        if (hl_leave_check(o, mi, tgt)) return true;
        hl_act_start(o, mi, tgt, hl_rnd(o) < 0.7f ? HLA_FIGHT : HLA_MOVE_TARGET);
        hl_act_push(o, HLA_ATK_JUMP), hl_act_push(o, HLA_ATK_KICK);
        return true;
    case HLA_IDLE: hl_mact(o, mi, tgt, HLM_IDLE, 0, -1, 0); return true;          // L2070
    case HLA_IDLE_TIME: hl_idle_time(o, mi, tgt); return true;                    // L2344
    case HLA_FOOTWORK: hl_mact(o, mi, tgt, HLM_FOOTWORK, 0, -1, 0); return true;  // L2400
    case HLA_MOVE_STEP:  // L2912: 151 (left) or 152 (right) 50 / 50, facing him every frame, then idle
        hl_mact(o, mi, tgt, hl_rnd(o) < 0.5f ? 152 : 151, 1, HLM_IDLE, 0);
        return true;
    case HLA_FIGHT: hl_mact(o, mi, tgt, 154, 0, -1, 0); return true;  // L3036 (its motion_change(4) first is cut at once: left out)
    case HLA_ATK_CRAW: hl_mact(o, mi, tgt, d > 200.0f ? 202 : 201, 0, -1, 0); o->ev |= HLE_ATK; return true;  // L3064
    case HLA_ATK_KICK: hl_mact(o, mi, tgt, 203, 0, -1, 0); o->ev |= HLE_ATK; return true;                     // L3102
    case HLA_ATK_JUMP:  // L3118: method_obj_jump(own dir, y 260, forward 0, type 3) (GUESS units as atk_craw_f: a 260 cm rise)
        o->wish_on = false;
        o->air = true, o->vy = sqrtf(2.0f * 0.40816f * 260.0f), o->vf = 0, o->dive = false;
        hl_motion(o, mi, HLM_JUMP, (float)k->blend, false);  // (GUESS: the engine's jump motion 3 until 204 starts)
        o->ph = 0, o->timer = -1;
        o->ev |= HLE_ATK;
        return true;
    case HLA_MOVE_TARGET: hl_mover(o, hl_range(o, 90.0f, 180.0f), 0, 300.0f, 0, k->run_slot); return true;  // L3409
    case HLA_MOVE_BACK: hl_mover(o, hl_range(o, 20.0f, 40.0f), 180.0f, 0, 0, k->run_slot); return true;    // L3902
    case HLA_MOVE_ROLL: hl_mover(o, hl_range(o, 20.0f, 40.0f), 90.0f, 0, 0, k->run_slot); return true;     // L3926
    default: return false;
    }
}
// -> 1 the act is over, 0 runs on, -1 not a Soldier act here
static int hl_sol_frame(HlObj *o, const HlMotIf *mi, const float tgt[3]) {
    switch (o->act) {
    case HLA_APPEAR: return hl_appear_frame(o, mi);
    case HLA_IDLE: case HLA_FOOTWORK: case HLA_MOVE_STEP: case HLA_FIGHT: case HLA_ATK_CRAW: case HLA_ATK_KICK:
        return hl_mact_frame(o, mi);
    case HLA_IDLE_TIME: o->timer -= 1; return o->timer <= 0;
    case HLA_MOVE_TARGET: case HLA_MOVE_BACK: case HLA_MOVE_ROLL: return hl_mover_frame(o, mi, tgt);
    case HLA_ATK_JUMP:
        // L3181..L3408: once in the air: face him (wish once), wait 24 frames, motion 204 (blend 8) and the dive: velocity = the
        // direction to him (3D, read once) x min(distance / 30, 30) cm / frame (V: w = len / 30 capped 30; GUESS that vector_normalize
        // leaves the length in w), every frame until it lands (V: obj_is_jump == 0 -> velocity 0) or 204 ends
        if (o->ph == 0) {
            if (!o->air) return 1;
            if (o->timer < 0) o->timer = 24, o->wish = hl_yaw_to(o->pos, tgt), o->wish_on = true;
            o->timer -= 1;
            if (o->timer > 0) return 0;
            hl_motion(o, mi, 204, 8.0f, false);
            float v[3] = {tgt[0] - o->pos[0], tgt[1] - o->pos[1], tgt[2] - o->pos[2]};
            float len = sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]), sp = len / 30.0f;
            if (sp > 30.0f) sp = 30.0f;
            for (int i = 0; i < 3; i++) o->vel[i] = len > 1e-3f ? v[i] / len * sp : 0;
            o->dive = true, o->ph = 1, o->wish_on = false;
            if (len > 1e-3f) o->face = atan2f(v[0], v[2]);  // (V: obj_turn_dir(dir, 0) every frame along the fixed direction)
            return 0;
        }
        if (o->ph == 1) {
            if (!o->air) { o->dive = false; return 1; }
            if (o->ended) o->dive = false, o->ph = 2;  // (GUESS: 204 over in the air = fall; KH2 would wait 24 and dive again)
            return 0;
        }
        return !o->air;
    default: return -1;
    }
}

// ---- the Large Body (M_EX050, sb/s324/heartless0/M_EX050.lite.txt + .rb.bdscript; V unless marked)
static bool hl_lb_enter(HlObj *o, const HlMotIf *mi, const float tgt[3]) {
    const HlKind *k = hl_kind(o);
    float d = o->tgt_d;
    switch (o->act) {
    case HLA_APPEAR: hl_appear(o, mi, tgt); return true;
    case HLA_MODE_BATTLE:  // L4813: leave check, target_search(0), W+24 0 -> btl_normal, else btl_hard
        if (hl_leave_check(o, mi, tgt)) return true;
        hl_act_start(o, mi, tgt, o->angry ? HLA_BTL_HARD : HLA_BTL_NORMAL);
        return true;
    case HLA_BTL_NORMAL:  // L4636: pushes only (the act ends at once, the queue runs)
        if (d < k->atk_r) hl_act_push(o, HLA_MOVE_WALK), hl_act_push(o, HLA_ATK_BRUSH);
        else if (d < k->short_r) hl_act_push(o, HLA_MOVE_WALK), hl_act_push(o, hl_rnd(o) < 0.4f ? HLA_ATK_JUMP : HLA_ATK_DUSH);
        else if (hl_rnd(o) < 0.6f) hl_act_push(o, HLA_FOOTWORK), hl_act_push(o, HLA_ATK_DUSH);
        else hl_act_push(o, HLA_MOVE_WALK), hl_act_push(o, hl_rnd(o) < 0.6f ? HLA_ATK_BRUSH : HLA_ATK_JUMP);
        return true;
    case HLA_BTL_HARD:  // L4778
        if (d > k->short_r) hl_act_push(o, HLA_MOVE_WALK);
        hl_act_push(o, HLA_ATK_CURLING);
        return true;
    case HLA_MODE_REVENGE:  // L4975: target_search(1); angry -> atk_curling; < 350 atk_jump; < 750 50 / 50 atk_jump / atk_dush; else atk_dush
        if (o->angry) hl_act_start(o, mi, tgt, HLA_ATK_CURLING);
        else if (d < k->atk_r) hl_act_start(o, mi, tgt, HLA_ATK_JUMP);
        else if (d < k->short_r) hl_act_start(o, mi, tgt, hl_rnd(o) < 0.5f ? HLA_ATK_JUMP : HLA_ATK_DUSH);
        else hl_act_start(o, mi, tgt, HLA_ATK_DUSH);
        return true;
    case HLA_IDLE: hl_mact(o, mi, tgt, HLM_IDLE, 0, -1, 0); return true;          // L2526
    case HLA_IDLE_TIME: hl_idle_time(o, mi, tgt); return true;                    // L2800
    case HLA_FOOTWORK: hl_mact(o, mi, tgt, HLM_FOOTWORK, 0, -1, 0); return true;  // L2856
    case HLA_ANGRY: hl_mact(o, mi, tgt, 234, 1, HLM_IDLE, 0); return true;        // L3078: 234 facing him, then idle
    case HLA_THINK: hl_mact(o, mi, tgt, 233, 3, -1, 0); return true;              // L3175: 233 (296 frames), no turn
    case HLA_FIGHT: hl_mact(o, mi, tgt, 235, 1, HLM_IDLE, 0); return true;        // L3191
    case HLA_MOVE_WALK:  // L3204: walk 1 (run 2 when angry); near him (< 500): first to a random point 300..500 cm round him (300 f, till
                         // 250 from it), then L3550 toward him for 240..300 f till within W+48 (350)
        o->mv_slot = o->angry ? HLM_RUN : HLM_WALK;
        if (d < 500.0f) {
            float a = hl_rnd(o) * 2 * HL_PI, r = hl_range(o, 300.0f, 500.0f);
            o->pt[0] = tgt[0] + sinf(a) * r, o->pt[1] = tgt[1], o->pt[2] = tgt[2] + cosf(a) * r;
            o->timer = 300, o->ph = 0;
        } else {
            o->ph = 1;
            hl_mover(o, hl_range(o, 240.0f, 300.0f), 0, k->atk_r, 0, o->mv_slot);
        }
        return true;
    case HLA_ATK_BRUSH: hl_mact(o, mi, tgt, 201, 0, HLM_IDLE, 210); o->ev |= HLE_ATK; return true;  // L4019: 201, then idle 210 f, no turn
    case HLA_ATK_JUMP: hl_mact(o, mi, tgt, 204, 0, -1, (float)k->blend); o->ev |= HLE_ATK; return true;  // L4161: 204, wait W+36, think
    case HLA_ATK_DUSH:  // L4213: 205 (blend W+36 x 0.5) facing him until it reaches its loop, then 90 frames on, idle (x1.5), wait x5, think
        hl_motion(o, mi, 205, (float)k->blend * 0.5f, true);
        o->wish = hl_yaw_to(o->pos, tgt), o->wish_on = o->wish_track = true, o->ph = 0;
        o->ev |= HLE_ATK;
        return true;
    case HLA_ATK_DUSH_HIT: hl_mact(o, mi, tgt, 206, 3, -1, 0); return true;  // L4320
    case HLA_ATK_CURLING:  // L4395: wish once, 202 (x0.5) till its loop, 30 frames, 75 frames facing him every frame, then curling_hit
        o->wish = hl_yaw_to(o->pos, tgt), o->wish_on = true, o->wish_track = false;
        hl_motion(o, mi, 202, (float)k->blend * 0.5f, true);
        o->ph = 0;
        o->ev |= HLE_ATK;
        return true;
    case HLA_ATK_CURLING_HIT: hl_motion(o, mi, 203, 0, false); o->wish_on = false; return true;  // L4611: obj_idle + 203 to its end
    default: return false;
    }
}
static int hl_lb_frame(HlObj *o, const HlMotIf *mi, const float tgt[3]) {
    const HlKind *k = hl_kind(o);
    switch (o->act) {
    case HLA_APPEAR: return hl_appear_frame(o, mi);
    case HLA_BTL_NORMAL: case HLA_BTL_HARD: return 1;
    case HLA_IDLE: case HLA_FOOTWORK: case HLA_ANGRY: case HLA_THINK: case HLA_FIGHT: case HLA_ATK_BRUSH: case HLA_ATK_DUSH_HIT:
        return hl_mact_frame(o, mi);
    case HLA_IDLE_TIME: o->timer -= 1; return o->timer <= 0;
    case HLA_ATK_JUMP:
        if (!hl_mact_frame(o, mi)) return 0;
        hl_act_start(o, mi, tgt, HLA_THINK);  // (V: obj_act_start "think")
        return 0;
    case HLA_MOVE_WALK:
        if (o->ph == 0) {
            float dx = o->pt[0] - o->pos[0], dz = o->pt[2] - o->pos[2];
            if (hypotf(dx, dz) < 250.0f || o->timer <= 0) {
                o->ph = 1;
                hl_mover(o, hl_range(o, 240.0f, 300.0f), 0, k->atk_r, 0, o->mv_slot);
                return 0;
            }
            o->wish = atan2f(dx, dz), o->wish_on = true, o->wish_track = false;
            if (o->slot != o->mv_slot) hl_motion(o, mi, o->mv_slot, (float)k->blend, true);
            o->timer -= 1;
            return 0;
        }
        o->wish_on = false;
        return hl_mover_frame(o, mi, tgt);
    case HLA_ATK_DUSH: {
        float top = mi && mi->loop ? (float)mi->loop(mi->ctx, 205) : 98;
        if (o->ph == 0) {  // (V re:0x3C7E70 obj_is_motion_in_loop = clock >= the loop top)
            if (o->clock >= top && top > 0) o->ph = 1, o->timer = 90, o->wish_on = o->wish_track = false;
            return 0;
        }
        if (o->ph == 1) {
            if (--o->timer > 0) return 0;
            hl_motion(o, mi, HLM_IDLE, (float)k->blend * 1.5f, true);
            o->timer = (float)k->blend * 5.0f, o->ph = 2;
            return 0;
        }
        if (--o->timer > 0) return 0;
        hl_act_start(o, mi, tgt, HLA_THINK);
        return 0;
    }
    case HLA_ATK_CURLING: {
        float top = mi && mi->loop ? (float)mi->loop(mi->ctx, 202) : 68;
        if (o->ph == 0) {
            if (o->clock >= top && top > 0) o->ph = 1, o->timer = 30;
            return 0;
        }
        if (o->ph == 1) {
            if (--o->timer > 0) return 0;
            o->ph = 2, o->timer = 75, o->wish_on = o->wish_track = true;
            return 0;
        }
        if (--o->timer > 0) return 0;
        hl_act_start(o, mi, tgt, HLA_ATK_CURLING_HIT);
        return 0;
    }
    case HLA_ATK_CURLING_HIT: return o->ended;
    default: return -1;
    }
}
// (s324 seph1) the KH2 bosses' own scripts, one row per boss kind (sora_boss_core.h HL_BOSSES; hl_boss_of -> NULL = not a boss: the
// Heartless rules). The core calls these where it called Dark Thorn's functions by name before (same calls, same order).
typedef struct {
    int kind;
    void (*spawn)(HlObj *o, const HlMotIf *mi, const float tgt[3]);   // its OBJ_MAIN
    void (*frame1)(HlObj *o, const HlMotIf *mi, const float tgt[3]);  // one KH2 frame's extras, before its act runs
    bool (*enter)(HlObj *o, const HlMotIf *mi, const float tgt[3]);   // an act starts -> handled here
    int (*frame)(HlObj *o, const HlMotIf *mi, const float tgt[3]);    // an act's frame: 1 over, 0 runs on, -1 not its act here
    void (*damage)(HlObj *o, const HlMotIf *mi, int cls, bool front, const float tgt[3]);  // its OBJ_DAMAGE (react_rule 2)
    void (*rv_add)(HlObj *o, int atkp);                               // the engine's revenge count (V re:0x3DBB90)
    bool (*landed)(HlObj *o, const HlMotIf *mi, const float tgt[3]);  // its OBJ_ATTACK: its attack reached Sora (not blocked)
    bool win_hits;  // each attack window hits once on its own (V Sephiroth: spin_slash's 7 windows share atkp 1144 + group 1, the
                    // range-33 third param numbers them: GUESS each is its own hit); 0 = the one-hit-per-atkp-row rule (Dark Thorn)
} HlBoss;
static const HlBoss *hl_boss_of(int kind);

// its attack reached Sora (not blocked): the act table's "my attack hit" callback (V slot 5 in the act_table_add list: atk_dush ->
// atk_dush_hit + push mode_battle; atk_curling -> atk_curling_hit). Other acts have none.
static void hl_attack_landed(HlObj *o, const HlMotIf *mi, const float tgt[3]) {
    const HlBoss *b = o->used ? hl_boss_of(o->kind) : NULL;  // (s324 seph1: a boss's OBJ_ATTACK; Dark Thorn = s324 boss3's atk_craw_hit)
    if (b) { if (b->landed) b->landed(o, mi, tgt); return; }
    if (!o->used || o->kind != HL_LBODY) return;
    if (o->act == HLA_ATK_DUSH) hl_act_start(o, mi, tgt, HLA_ATK_DUSH_HIT), hl_act_push(o, HLA_MODE_BATTLE), o->ev |= HLE_GUARDHIT;
    else if (o->act == HLA_ATK_CURLING) hl_act_start(o, mi, tgt, HLA_ATK_CURLING_HIT), o->ev |= HLE_GUARDHIT;
}

// (s324 boss1) Dark Thorn's brain + damage rules + its orbs: sora_boss_core.h (included at the end of this file; s324 seph1: reached
// through hl_boss_of, as Sephiroth's sora_boss_seph.h)

// ---- act bodies
static void hl_act_enter(HlObj *o, const HlMotIf *mi, const float tgt[3]) {
    const HlKind *k = hl_kind(o);
    float d = o->tgt_d;
    if (o->kind == HL_SOLDIER && hl_sol_enter(o, mi, tgt)) return;  // (s324 heartless3: their own scripts; leave / dead are shared below)
    if (o->kind == HL_LBODY && hl_lb_enter(o, mi, tgt)) return;
    const HlBoss *bs = hl_boss_of(o->kind);  // (s324 boss1: sora_boss_core.h; s324 seph1: any boss)
    if (bs && bs->enter(o, mi, tgt)) return;
    switch (o->act) {
    case HLA_APPEAR:  // appear_shadow (V L2574): hidden, face the player, wait rand 0-30 f (+ the 30 f fade-in: GUESS it is unseen)
        o->hidden = true, o->alpha = 0, o->face = hl_yaw_to(o->pos, tgt);
        o->timer = 30.0f + hl_rnd(o) * 30.0f;
        hl_motion(o, mi, HLM_IDLE, 0, true);
        break;
    case HLA_MODE_BATTLE:  // V L2078: counter++, leave check, target_search(0), then by distance
        o->counter++;
        if (hl_leave_check(o, mi, tgt)) break;
        hl_act_start(o, mi, tgt, d < k->atk_r ? HLA_BTL_ATTACK : d < k->short_r ? HLA_BTL_SHORT : HLA_BTL_LONG);
        break;
    case HLA_BTL_ATTACK: {  // V L4367 (unit_arg 99 branches not taken: a normal room)
        hl_act_clear(o);  // (start battle_idle + clear: replaced at once below)
        if (hl_rnd(o) < 0.5f) {
            if (d < 150.0f) {
                hl_act_start(o, mi, tgt, HLA_CRAW_L);
                if (hl_rnd(o) < 0.2f) hl_act_push(o, HLA_MOVE_ROUND);
            } else if (d < 350.0f) {
                float s4 = hl_rnd(o);
                hl_act_start(o, mi, tgt, s4 < 0.3f ? HLA_MOVE_ROUND : s4 < 0.9f ? HLA_CRAW_R : HLA_CRAW_F);
            } else
                hl_act_start(o, mi, tgt, hl_rnd(o) < 0.2f ? HLA_CRAW_F : HLA_CRAW_R);
        } else
            hl_act_start(o, mi, tgt, HLA_MOVE_ROUND);
        hl_act_push(o, HLA_BATTLE_IDLE);
        break;
    }
    case HLA_BTL_SHORT:  // V L4606
        if (hl_rnd(o) < 0.5f) {
            hl_act_start(o, mi, tgt, HLA_BATTLE_IDLE);
            hl_act_push(o, HLA_MOVE_TARGET);
        } else {
            hl_act_start(o, mi, tgt, HLA_MOVE_TARGET);
            hl_act_push(o, HLA_BATTLE_IDLE), hl_act_push(o, HLA_MOVE_ROUND), hl_act_push(o, HLA_BATTLE_IDLE);
        }
        break;
    case HLA_BTL_LONG:  // V L4680: move_shadow_round; r < 0.2 push move_target + the leave check
        hl_act_start(o, mi, tgt, HLA_MOVE_ROUND);
        if (hl_rnd(o) < 0.2f) {
            hl_act_push(o, HLA_MOVE_TARGET);
            hl_leave_check(o, mi, tgt);
        }
        break;
    case HLA_MODE_REVENGE: {  // V L2341: target_search(1), < 600 rvg_short else rvg_long, push mode_battle
        int nx = d < k->short_r ? HLA_RVG_SHORT : HLA_RVG_LONG;
        hl_act_start(o, mi, tgt, nx);
        hl_act_push(o, HLA_MODE_BATTLE);
        break;
    }
    case HLA_RVG_SHORT:  // V L4734
        if (d < 400.0f) hl_act_start(o, mi, tgt, hl_rnd(o) < 0.3f ? HLA_CRAW_F : HLA_CRAW_R);
        else hl_act_start(o, mi, tgt, HLA_MOVE_ROUND);
        break;
    case HLA_RVG_LONG:  // V L4803: leave check, move_shadow_round
        if (!hl_leave_check(o, mi, tgt)) hl_act_start(o, mi, tgt, HLA_MOVE_ROUND);
        break;
    case HLA_BATTLE_IDLE:  // V L3485: motion 47 for rand 60-90 f, facing the target
        if (o->slot != HLM_FOOTWORK) hl_motion(o, mi, HLM_FOOTWORK, (float)k->blend, true);
        o->timer = hl_range(o, 60.0f, 90.0f);
        break;
    case HLA_CRAW_L: hl_attack_start(o, mi, tgt, HLM_CRAW_L); break;  // V L3619
    case HLA_CRAW_R: hl_attack_start(o, mi, tgt, HLM_CRAW_R); break;  // V L3603
    case HLA_CRAW_F:  // V L3635: face the target, jump (y 100, forward 5, type 3)
        o->face = hl_yaw_to(o->pos, tgt);
        // GUESS units: y 100 = the jump's height in cm under Sora's KH2 gravity 0.40816 cm/f^2 (sora_params.h KH_G); fwd 5 cm/f
        o->air = true, o->vy = sqrtf(2.0f * 0.40816f * 100.0f), o->vf = 5.0f;
        hl_motion(o, mi, HLM_CRAW_F, 2, false);
        o->ev |= HLE_ATK;
        break;
    case HLA_MOVE_TARGET:  // V L3874: rand 60-90 f, run toward the target until within 150 (angle offset 0)
        o->timer = hl_range(o, 60.0f, 90.0f);
        (void)hl_rnd(o);  // (V: random_get(2) picks the offset's sign; the offset is 0)
        break;
    case HLA_MOVE_ROUND:  // V L3340: sink, glide to a point 200-300 cm around itself (stop 100), then to the target's spot (100)
    case HLA_MOVE_STARGET:  // V L2806: sink, glide to the target (stop 150)
        hl_sink_start(o, mi);
        break;
    case HLA_LEAVE:  // V L1541: motion 45, effect 1, fade out 30, obj_leave, wait 30
        o->wish_on = false, o->dive = false;
        hl_motion(o, mi, HLM_LEAVE, 0, false);
        o->fade = -1, o->fade_n = 30, o->dead_t = 0, o->ev |= HLE_LEFT;
        break;
    case HLA_DEAD:  // V L1601: scatter_prize, effect 2, fade out W32 x 0.5 = 15, leave, wait 15 + 15
        o->fade = -1, o->fade_n = 15, o->dead_t = 0;
        o->wish_on = false, o->dive = false, o->shock_t = -1;  // (s324 heartless3)
        break;
    default: break;
    }
}

// one frame of the current act. -> true = the act is over (the runner takes the next)
static bool hl_act_frame(HlObj *o, const HlMotIf *mi, const float tgt[3]) {
    o->at += 1;
    if (o->kind == HL_SOLDIER || o->kind == HL_LBODY) {  // (s324 heartless3) their own act bodies; leave / dead below
        int r = o->kind == HL_SOLDIER ? hl_sol_frame(o, mi, tgt) : hl_lb_frame(o, mi, tgt);
        if (r >= 0) return r != 0;
    }
    const HlBoss *bs = hl_boss_of(o->kind);
    if (bs) {  // (s324 boss1) its own act bodies; leave below (s324 seph1: any boss)
        int r = bs->frame(o, mi, tgt);
        if (r >= 0) return r != 0;
    }
    switch (o->act) {
    case HLA_APPEAR:
        if (o->ph == 0) {
            o->timer -= 1;
            if (o->timer > 0) return false;
            o->hidden = false, o->ph = 1;
            hl_emerge_start(o, mi);  // (V: shadow_move_end, motion 162, alpha = t / len)
            return false;
        }
        return !hl_emerge_step(o, mi);
    case HLA_BATTLE_IDLE:
        hl_turn_to(o, hl_yaw_to(o->pos, tgt));
        o->timer -= 1;
        return o->timer <= 0;
    case HLA_CRAW_L:
    case HLA_CRAW_R:
        return o->ended;  // (no turn during the claw: V)
    case HLA_CRAW_F:
        if (o->ph == 0) {  // in the air: 203 to its end (V: the homing vector is computed and NEVER applied - do not add homing)
            if (o->ended) { o->ph = 1; if (o->air) hl_motion(o, mi, HLM_FALL, 0, true); }
        }
        if (o->ph == 1 && !o->air) return true;
        return false;
    case HLA_MOVE_TARGET: {
        if (o->tgt_d < 150.0f) return true;
        // aim = pos + dir x 500 (V), the run motion moves it (root: 4.17 cm / f, V)
        hl_turn_to(o, hl_yaw_to(o->pos, tgt));
        if (o->slot != HLM_RUN) hl_motion(o, mi, HLM_RUN, (float)hl_kind(o)->blend, true);
        o->timer -= 1;
        if (o->timer <= 0) {
            hl_motion(o, mi, HLM_FOOTWORK, (float)hl_kind(o)->blend, true);  // (G: the stop look; KH2 changes motion in the next act)
            return true;
        }
        return false;
    }
    case HLA_MOVE_ROUND:
    case HLA_MOVE_STARGET:
        switch (o->ph) {
        case 1:  // sinking
            if (hl_sink_step(o, mi)) return false;
            if (o->act == HLA_MOVE_ROUND) {  // a random point 200-300 cm around itself (V: L3415 roty(random 2pi) x range)
                float a = hl_rnd(o) * 2 * HL_PI, r = hl_range(o, 200.0f, 300.0f);
                float p[3] = {o->pos[0] + sinf(a) * r, o->pos[1], o->pos[2] + cosf(a) * r};
                hl_glide_to(o, p, 100.0f);
                memcpy(o->pt2, tgt, sizeof o->pt2);  // (V: the target's position, read right after the sink)
                o->ph = 2;
            } else {
                hl_glide_to(o, tgt, 150.0f);
                o->ph = 3;
            }
            return false;
        case 2:  // round: the first point
            if (hl_glide_step(o)) return false;
            hl_glide_to(o, o->pt2, 100.0f);
            o->ph = 3;
            return false;
        case 3:  // the last glide
            if (hl_glide_step(o)) return false;
            hl_emerge_start(o, mi);
            o->ph = 4;
            return false;
        default:
            return !hl_emerge_step(o, mi);
        }
    case HLA_LEAVE:
    case HLA_DEAD:
        o->dead_t += 1;
        if (o->dead_t >= (o->act == HLA_LEAVE ? 60.0f : 30.0f)) { o->ev |= HLE_GONE; o->used = false; return false; }
        return false;
    default:
        return true;
    }
}

// ---------------------------------------------------------------- spawn / tick / hits
// lv = the battle level (KH2 enmp level 0 = the world's battle level; LoK: sora_levels.h's world level); hp_mul = lvpm[lv].hp_mul
static void hl_spawn(HlObj *o, int kind, const float feet[3], float face, int lv, int hp_mul, uint32_t seed, const HlMotIf *mi,
                     const float tgt[3]) {
    memset(o, 0, sizeof *o);
    o->used = true, o->kind = kind, o->face = face, o->level = lv;
    memcpy(o->pos, feet, sizeof o->pos);
    o->floor_y = feet[1];
    o->rng = seed ? seed : 0x2545F491u;
    o->hp = o->hp_max = hl_hp_of(hl_kind(o)->hp_pct, hp_mul);
    o->w4 = hl_rnd(o) * 360.0f;  // V: W4 = random_getf(360)
    o->slot = -1, o->from_slot = -1, o->alpha = 1;
    o->tgt_d = hl_flat(o->pos, tgt);
    if (kind != HL_SHADOW) o->counter = -1, o->revenge = -1;  // (s324 heartless3: the Soldier's W+16 / W+20 start at -1, V; the Shadow never reads them)
    o->shock_t = -1, o->next_slot = -1;
    const HlBoss *bs = hl_boss_of(kind);
    if (bs) { bs->spawn(o, mi, tgt); return; }  // (s324 boss1: its own OBJ_MAIN; s324 seph1: any boss)
    hl_act_start(o, mi, tgt, HLA_APPEAR);  // V OBJ_MAIN: start appear_shadow (appear for the others), push mode_battle
    hl_act_push(o, HLA_MODE_BATTLE);
}

// (s324 heartless3) the shockwave now: its radius (cm), -1 = none. GUESS: from r2 to r over t frames (see HL_LBODY_SHOCK)
static float hl_shock_r(const HlObj *o) {
    const HlKind *k = hl_kind(o);
    if (o->shock_t < 0 || !k->nshock) return -1;
    const HlShock *s = &k->shock[0];
    float u = s->t > 0 ? o->shock_t / s->t : 1;
    if (u > 1) u = 1;
    return s->r2 + (s->r - s->r2) * u;
}
// does the shockwave reach feet p (cm) now? (GUESS: a flat disc of that radius, p no higher than h above its centre; one hit)
static bool hl_shock_hits(const HlObj *o, const float p[3]) {
    float r = hl_shock_r(o);
    if (r < 0 || o->shock_hit) return false;
    const HlShock *s = &hl_kind(o)->shock[0];
    float dy = p[1] - o->shock_c[1];
    return hl_flat(o->shock_c, p) <= r && dy >= -s->h && dy <= s->h;
}

// one KH2 frame
static void hl_frame1(HlObj *o, const HlMotIf *mi, const float tgt[3]) {
    o->tgt_d = hl_flat(o->pos, tgt), o->tgt_yaw = hl_yaw_to(o->pos, tgt);
    int pslot = o->slot;
    float pclock = o->clock;
    hl_motion_step(o, mi);
    // (s324 heartless3) a window group's Interval countdown: at 0 its hit may land again (V atkp Interval)
    for (int g = 0; g < 8; g++)
        if (o->cool[g] && --o->cool[g] == 0) o->hit_mask &= ~(1 << g);
    // (s324 heartless3) the effect attack (the slam) at its frame trigger; its age
    const HlKind *kk = hl_kind(o);
    if (o->shock_t >= 0 && ++o->shock_t > (kk->nshock ? kk->shock[0].t : 0)) o->shock_t = -1;
    for (int i = 0; i < kk->nshock; i++) {
        const HlShock *sh = &kk->shock[i];
        bool hit = o->slot == sh->slot && pslot == o->slot &&
                   (o->clock >= pclock ? (sh->frame > pclock && sh->frame <= o->clock) : (sh->frame > pclock || sh->frame <= o->clock));
        if (hit)
            o->shock_t = 0, o->shock_hit = false, memcpy(o->shock_c, o->pos, sizeof o->shock_c), o->ev |= HLE_SHOCK;
    }
    // (s324 heartless3) the root's height for the draw
    o->root_y = 0;
    if (kk->root_y && mi && mi->root_at && o->slot >= 0) {
        float rp[3];
        if (mi->root_at(mi->ctx, o->slot, o->clock, rp)) o->root_y = rp[1];
    }
    // (s324 heartless3) a push (re:0x3D4960 hitback: power x 0.1 cm / frame along the hit; GUESS decay x 0.85 a frame)
    if (o->push > 0.05f) {
        o->pos[0] += o->push_dir[0] * o->push, o->pos[2] += o->push_dir[1] * o->push;
        o->push *= 0.85f;
    } else
        o->push = 0;
    if (o->dive) {  // (s324 heartless3) the Soldier's atk_jump: velocity set every frame (no gravity) until it lands (V)
        o->pos[0] += o->vel[0], o->pos[1] += o->vel[1], o->pos[2] += o->vel[2];
        if (o->pos[1] <= o->floor_y) {
            o->pos[1] = o->floor_y, o->air = false, o->dive = false, o->vy = o->vf = 0, o->ev |= HLE_LANDED;
            memset(o->vel, 0, sizeof o->vel);
        }
    } else if (o->air) {  // a jump (atk_craw_f / a blow): forward speed along the facing, gravity, land on the floor
        o->pos[0] += sinf(o->face) * o->vf, o->pos[2] += cosf(o->face) * o->vf;
        o->pos[1] += o->vy, o->vy -= 0.40816f;  // (GUESS: Sora's KH2 gravity for the enemy too)
        if (o->vy < 0 && o->pos[1] <= o->floor_y) {
            o->pos[1] = o->floor_y, o->air = false, o->vy = o->vf = 0, o->ev |= HLE_LANDED;
            if (o->nocontrol && o->nc_next) {  // a blow's landing motion (V slots 17 / 19)
                hl_motion(o, mi, o->nc_next, 0, false);
                o->nc_next = 0;
            }
        }
    } else if (!o->aloft)  // (s324 boss3: not on the wall / the chandelier; aloft 0 = as before)
        o->pos[1] = o->floor_y;
    if (o->fade != 0) {
        o->alpha += o->fade / (o->fade_n > 0 ? o->fade_n : 1);
        if (o->alpha <= 0) o->alpha = 0, o->fade = 0;
        if (o->alpha >= 1) o->alpha = 1, o->fade = 0;
    }
    const HlBoss *bs = hl_boss_of(o->kind);  // (s324 boss1: Dark Thorn's orbs + the motions' TURN_TO_TARGET ranges; s324 seph1: any boss)
    if (bs && bs->frame1) bs->frame1(o, mi, tgt);
    if (o->act == HLA_DEAD || o->act == HLA_LEAVE) { hl_act_frame(o, mi, tgt); return; }
    if (o->nocontrol) {  // the reaction plays to its end, then the act (mode_revenge / mode_battle) runs (V: no-control yield)
        if (o->ended && !o->air && !o->nc_next) o->nocontrol = false;
        else return;
        hl_motion(o, mi, HLM_FOOTWORK, (float)hl_kind(o)->blend, true);
        hl_act_start(o, mi, tgt, o->act);  // (the act set at the hit starts now)
        return;
    }
    for (int guard = 0; guard < 6 && o->used; guard++) {  // (instant acts like mode_battle chain within one frame)
        int a0 = o->act;
        if (!hl_act_frame(o, mi, tgt)) {
            if (o->act == a0) break;
            continue;
        }
        hl_act_next(o, mi, tgt);
        if (o->act == HLA_DEAD || o->act == HLA_LEAVE) break;
        if (o->act != HLA_MODE_BATTLE && o->act != HLA_MODE_REVENGE && o->act != HLA_BTL_NORMAL && o->act != HLA_BTL_HARD &&
            o->act != HLA_SP_RVG_HARD && o->act != HLA_SP_BTL_SUPER && o->act != HLA_SP_RVG_SUPER) break;  // (s324 seph2: + his picks)
    }
    // (s324 heartless3) obj_wish_dir: turn toward the wish at the kind's speed (the Shadow never sets one)
    if (o->wish_on && !o->nocontrol && !o->dive && o->used) {
        if (o->wish_track) o->wish = hl_yaw_to(o->pos, tgt);
        hl_turn_at(o, o->wish, hl_turn_of(o));
    }
}

// the host's frame: kh = KH2 frames since the last call (1 at 60 fps); floor_y = the floor under o->pos (cm), tgt = the player's
// feet (cm). Runs whole KH2 frames (at most 8 a call), so the acts' frame counts are KH2's.
static void hl_tick(HlObj *o, const HlMotIf *mi, const float tgt[3], float floor_y, float kh) {
    o->ev = 0;
    o->mot_new = false;
    if (!o->used) return;
    o->floor_y = floor_y;
    o->acc += kh > 0 ? kh : 0;
    int n = 0;
    while (o->acc >= 1.0f && n < 8 && o->used) o->acc -= 1.0f, n++, hl_frame1(o, mi, tgt);
    if (o->acc > 1.0f) o->acc = 1.0f;
}

// (s324 heartless2) did this tick pass frame f of the motion o plays now? prev = its slot / clock before the tick. A motion started
// in the tick (mot_new, or another slot) counts from frame -1; a looping motion that wrapped counts (prev, end] and [start, clock]
// (GUESS: KH2 fires a frame trigger once per pass, as the mset triggers of Sora's bake do)
static bool hl_trig_crossed(int prev_slot, float prev_clock, const HlObj *o, float f) {
    if (o->slot != prev_slot || o->mot_new) return f <= o->clock;
    if (o->clock < prev_clock) return f > prev_clock || (f >= o->lp && f <= o->clock);  // (s324 seph2: frames before the loop start play once)
    return f > prev_clock && f <= o->clock;
}

// (s324 heartless2) member k of a group of n: where it stands from the spawn point, in the player's frame (cm): side = to his right,
// ahead = away from him. KH2 places each member by its own ARD spawn entry; the plain-Shadow 3-groups stand ~200-350 cm apart, so
// GUESS layout: a row across the view, gap apart, every other one 100 cm further (no two on one line of fire)
static void hl_group_place(int k, int n, float gap, float *side, float *ahead) {
    if (n < 1) n = 1;
    *side = ((float)k - (float)(n - 1) * 0.5f) * gap;
    *ahead = (k & 1) ? 100.0f : 0.0f;
}

// the attack window open now (its group not yet hit during this motion): the row, else NULL
// (s324 boss1) hl_attack_window_n: the n-th open one (Dark Thorn's attacks open 2-3 groups at once: the glue tries each)
static const HlWin *hl_attack_window_n(const HlObj *o, int n) {
    if (!o->used || o->act == HLA_DEAD || o->nocontrol) return NULL;
    const HlKind *k = hl_kind(o);
    const HlBoss *bs = hl_boss_of(o->kind);
    bool wh = bs && bs->win_hits;  // (s324 seph1: each window once on its own)
    for (int i = 0; i < k->nwin; i++) {
        const HlWin *w = &k->win[i];
        if (w->slot == o->slot && o->clock >= w->f0 && o->clock <= w->f1 + 1 &&
            !(wh ? (i >= 64 || ((o->win_mask >> i) & 1u)) : (o->hit_mask & (1 << w->group)))) {  // (s325 lw2: a row past 64 never opens)
            const HlAtkp *a = hl_win_atkp(k, w);
            if (a && a->type == HL_AT_GUARD) continue;  // (s324 heartless3: a GUARD window is not an attack, hl_guard_window)
            if (n-- == 0) return w;
        }
    }
    return NULL;
}
static const HlWin *hl_attack_window(const HlObj *o) { return hl_attack_window_n(o, 0); }
// (s324 heartless3) its atkp Interval: the group may hit again that many frames later (0 = once a window)
static void hl_attack_hit(HlObj *o, const HlWin *w) {
    if (!w) return;
    {  // (s324 seph1) a win_hits boss: only this window is spent
        const HlBoss *bs = hl_boss_of(o->kind);
        const HlKind *kk = hl_kind(o);
        if (bs && bs->win_hits && w >= kk->win && w < kk->win + kk->nwin && w - kk->win < 64) { o->win_mask |= (uint64_t)1 << (unsigned)(w - kk->win); return; }  // (s325 lw2: 64)
    }
    o->hit_mask |= 1 << w->group;
    // (s324 boss1) one hit per attack: every window of this motion with the same atkp row (id + SubId) is spent too (GUESS: KH2 makes one
    // attack per atkp row and its groups are that attack's shapes; Dark Thorn's 209 / 211 windows share 348 / 350 over 2-3 groups)
    const HlKind *kw = hl_kind(o);
    for (int i = 0; i < kw->nwin; i++)
        if (kw->win[i].slot == w->slot && kw->win[i].atkp == w->atkp && kw->win[i].sub == w->sub) o->hit_mask |= 1 << kw->win[i].group;
    const HlAtkp *a = hl_win_atkp(hl_kind(o), w);
    if (a && a->interval > 0 && w->group >= 0 && w->group < 8) o->cool[w->group] = (uint8_t)(a->interval > 255 ? 255 : a->interval);
}
// (s324 heartless3) a GUARD window open now (the Soldier's spin kick wind-up 203 frames 4..45, atkp 405 Type 2), else NULL
static const HlWin *hl_guard_window(const HlObj *o) {
    if (!o->used || o->act == HLA_DEAD || o->nocontrol) return NULL;
    const HlKind *k = hl_kind(o);
    for (int i = 0; i < k->nwin; i++) {
        const HlWin *w = &k->win[i];
        const HlAtkp *a = hl_win_atkp(k, w);
        if (a && a->type == HL_AT_GUARD && w->slot == o->slot && o->clock >= w->f0 && o->clock <= w->f1 + 1) return w;
    }
    return NULL;
}
// (s324 heartless3) does its GUARD collision stop a hit of atkp Type `type` from `from` (cm)? A Type 1 PierceArmor hit (Sora's
// Fire / Blizzard / Thunder, V) passes every guard. The Soldier: its GUARD window, any side (GUESS: the bone-2 sphere r100 wraps it).
// The Large Body: its always-on belly GUARD (bone 31 (-9, 0, 0) r95, V) stops what comes from its front half; its back takes the hit
// (GUESS: the half-plane stands in for "the blade touched the belly sphere first"; KH2 tests the spheres).
static bool hl_hittable(const HlObj *o);
static int hl_guard_blocks(const HlObj *o, const float from[3], int type) {
    if (type == HL_AT_PIERCE || !hl_hittable(o)) return 0;
    const HlKind *k = hl_kind(o);
    const HlWin *g = hl_guard_window(o);
    if (g) return g->atkp;
    if (k->guard_atkp && !o->nocontrol) {
        float dx = from[0] - o->pos[0], dz = from[2] - o->pos[2];
        if (dx * sinf(o->face) + dz * cosf(o->face) > 0) return k->guard_atkp;
    }
    return 0;
}

// its attack was Guarded / Reflected by Sora: the atkp's ReflectedMotion recoil (V: atkp +0x15 = 140 / 141), then mode_battle (G)
static void hl_reflected(HlObj *o, const HlMotIf *mi, const HlWin *w) {
    const HlAtkp *a = w ? hl_win_atkp(hl_kind(o), w) : NULL;
    if (w) hl_attack_hit(o, w);  // (s324 heartless3: a Guarded window is spent even without a recoil, atkp 7 / 8 refl 0)
    if (!o->used || o->act == HLA_DEAD || !a || a->refl <= 0) return;
    o->wish_on = false, o->dive = false;
    hl_act_clear(o);
    o->act = HLA_MODE_BATTLE, o->ev |= HLE_ACT;
    o->air = false, o->vy = o->vf = 0;
    hl_motion(o, mi, a->refl, 0, false);
    o->nocontrol = true, o->nc_next = 0;
}

// can Sora hit / lock it now? (not while sunk / hidden / dying: G, KH2 flags 3 + 1 during the shadow move)
static bool hl_hittable(const HlObj *o) { return o->used && !o->shadow_move && !o->hidden && !o->nocoll && o->act != HLA_DEAD && o->act != HLA_LEAVE && o->hp > 0; }  // (s324 boss3: + nocoll)

// (s324 heartless3) the Large Body's own OBJ_DAMAGE (V: M_EX050 L561 / L516). Only a reaction hit counts (class > 1), never Sora's
// atkp 148; orig reaction 16 / 17 / 18 -> mode_revenge only; element 0 / 5 (physical / neutral): reaction 11 or 7 -> on the ground
// enemy_exec_damage_blow(16, 18, 25, 0) + mode_revenge, else -> on the ground enemy_exec_damage_hitback(10) and NO act change (it
// keeps attacking); any other element -> enemy_exec_damage_small(100) + mode_revenge. Then: not angry yet and HP rate < W+64 (0.4)
// -> angry: act angry, push mode_battle, effect 10 once.
static void hl_lb_act(HlObj *o, const HlMotIf *mi, const float tgt[3], int act) {  // obj_act_start (waits out a reaction: V L2086)
    hl_act_clear(o);
    if (o->nocontrol) o->act = act, o->ev |= HLE_ACT;
    else hl_act_start(o, mi, tgt, act);
}
static void hl_push_from(HlObj *o, const float from[3], float power) {  // re:0x3D4960: power x 0.1 (GUESS the 0.1 constant)
    float dx = o->pos[0] - from[0], dz = o->pos[2] - from[2], l = hypotf(dx, dz);
    if (l < 1e-3f) dx = -sinf(o->face), dz = -cosf(o->face), l = 1;
    o->push_dir[0] = dx / l, o->push_dir[1] = dz / l, o->push = power * 0.1f;
}
static void hl_lb_damage(HlObj *o, const HlMotIf *mi, int react, int element, int atkp_id, const float from[3], bool front,
                         const float tgt[3]) {
    if (hl_react_class(react) <= 1 || atkp_id == 148) return;
    bool ground = !o->air;
    if (react == 16 || react == 17 || react == 18) { hl_lb_act(o, mi, tgt, HLA_MODE_REVENGE); return; }
    if (element == 0 || element == 5) {
        if (react == 11 || react == 7) {
            if (ground) {  // re:0x3D3F50 blow: motion 16 when hit from the front (dot < 0), else 18; up = p5 (25: GUESS cm), across p6 = 0
                o->wish_on = false, o->dive = false;
                hl_motion(o, mi, front ? HLM_BLOW_F : HLM_BLOW_B, 0, true);
                o->air = true, o->vy = sqrtf(2.0f * 0.40816f * hl_kind(o)->blow_h), o->vf = 0;
                o->nc_next = front ? HLM_BLOW_F_LAND : HLM_BLOW_B_LAND;
                o->nocontrol = true, o->ev |= HLE_HURT;
            }
            hl_lb_act(o, mi, tgt, HLA_MODE_REVENGE);
        } else if (ground) {
            hl_push_from(o, from, 10.0f);  // re:0x3D4120 hitback = a push only, no motion
            o->ev |= HLE_HITBACK;
        }
        return;
    }
    if (ground) {  // re:0x3D4260 damage_small on the ground: flinch 10 / 12 (front / back, high) + push(100)
        o->wish_on = false, o->dive = false;
        hl_motion(o, mi, front ? HLM_DMG_FH : HLM_DMG_BH, 0, false);
        o->nc_next = 0, o->nocontrol = true, o->ev |= HLE_HURT;
        hl_push_from(o, from, 100.0f);
    }
    hl_lb_act(o, mi, tgt, HLA_MODE_REVENGE);
}

// one hit from Sora: dmg = KH2 HP already computed (hl_dmg_in), react = the attack's EnemyReaction byte, from = where it came from
// (cm). The reaction (V: OBJ_DAMAGE: damage_is_reaction -> mode_revenge; the engine's flinch: small FUN_1403d43b0 table {10, 11,
// 12, 13}, front = 10 / 11, back = 12 / 13, high = 10 / 12 (G: high always); class 4 = a blow 16 / 18 + landing 17 / 19 (G)).
// (s324 heartless3) element / atkp_id = Sora's atkp row (the Large Body's rules read them). -> the HP after it (0 = killed)
static bool hl_lw5_absorb(HlObj *o, int dmg);  // (s327 lwlock, sora_boss_lw5.h: Lingering Will's command lock takes the hit into gauge 1)
static int hl_take_hit_ex(HlObj *o, const HlMotIf *mi, int dmg, int react, int element, int atkp_id, const float from[3],
                          const float tgt[3]) {
    o->ev = 0;
    if (!hl_hittable(o) || dmg <= 0) return o->hp;
    if (!hl_lw5_absorb(o, dmg)) o->hp = o->hp > dmg ? o->hp - dmg : 0;  // (s327 lwlock: false unless a lwlock-1 one is locked)
    int cls = hl_react_class(react);
    bool front = (from[0] - o->pos[0]) * sinf(o->face) + (from[2] - o->pos[2]) * cosf(o->face) >= 0;
    const HlKind *k = hl_kind(o);
    const HlBoss *bs = k->react_rule == 2 ? hl_boss_of(o->kind) : NULL;
    if (bs) {  // (s324 boss1) a boss's OBJ_DAMAGE (sora_boss_core.h; s324 seph1: any boss)
        if (bs->rv_add) bs->rv_add(o, atkp_id);  // (s324 boss2: the engine's revenge count, V re:0x3DBB90, before the script's OBJ_DAMAGE)
        if (o->hp > 0) bs->damage(o, mi, cls, front, tgt);
    } else if (k->react_rule == 1) {
        if (o->hp > 0) {
            hl_lb_damage(o, mi, react, element, atkp_id, from, front, tgt);
            if (!o->angry && k->angry_pct > 0 && o->hp * 100 < o->hp_max * k->angry_pct) {  // V L753 / L516 / L807
                o->angry = 1;
                hl_lb_act(o, mi, tgt, HLA_ANGRY);
                hl_act_push(o, HLA_MODE_BATTLE);
                o->fx_req = 10, o->ev |= HLE_FX;
            }
        }
    } else if (cls > 1) {
        hl_act_clear(o);
        o->air = false, o->vy = o->vf = 0, o->shadow_move = false;
        o->wish_on = false, o->dive = false;
        if (o->kind == HL_SOLDIER) o->revenge++;  // (V M_EX010 OBJ_DAMAGE: W+20++ then mode_revenge)
        if (cls == 4) {  // blow (G: class 4 -> the engine's blow 0x3D3F50): up and back (G: 60 cm, 8 cm/f back), then the landing
            hl_motion(o, mi, front ? HLM_BLOW_F : HLM_BLOW_B, 0, true);
            o->air = true, o->vy = sqrtf(2.0f * 0.40816f * 60.0f), o->vf = front ? -8.0f : 8.0f;
            o->nc_next = front ? HLM_BLOW_F_LAND : HLM_BLOW_B_LAND;
        } else {
            hl_motion(o, mi, front ? HLM_DMG_FH : HLM_DMG_BH, 0, false);
            o->nc_next = 0;
        }
        o->nocontrol = true, o->ev |= HLE_HURT;
        o->act = HLA_MODE_REVENGE, o->ev |= HLE_ACT;  // (V: attacker = the player -> mode_revenge; starts once the reaction ends)
    }
    if (o->hp <= 0) {
        hl_act_clear(o);
        o->act = HLA_DEAD, o->at = 0, o->ph = 0, o->ev |= HLE_KILLED | HLE_ACT;
        hl_act_enter(o, mi, tgt);
    }
    return o->hp;
}
static int hl_take_hit(HlObj *o, const HlMotIf *mi, int dmg, int react, const float from[3], const float tgt[3]) {
    return hl_take_hit_ex(o, mi, dmg, react, 0, 0, from, tgt);
}
// (s324 heartless3) an act's display name (the Shadow's appear is appear_shadow; the others' table calls it appear)
static inline const char *hl_act_name(const HlObj *o) {
    if (o->act == HLA_APPEAR && o->kind != HL_SHADOW) return "appear";
    return o->act >= 0 && o->act < HLA_N ? HL_ACT_NAME[o->act] : "?";
}

// a world point (cm) of bone sphere s given the bone's model-space matrix m (12 floats: rows x y z axes + translation; model space
// KH +x left, +y up, +z ahead, feet at 0) at feet / face (cm)
static void hl_sph_world(const float m[12], const HlSph *s, const float feet[3], float face, float out[3]) {
    float lx = s->off[0] * m[0] + s->off[1] * m[3] + s->off[2] * m[6] + m[9];
    float ly = s->off[0] * m[1] + s->off[1] * m[4] + s->off[2] * m[7] + m[10];
    float lz = s->off[0] * m[2] + s->off[1] * m[5] + s->off[2] * m[8] + m[11];
    float sn = sinf(face), c = cosf(face);
    out[0] = feet[0] + c * lx + sn * lz, out[1] = feet[1] + ly, out[2] = feet[2] - sn * lx + c * lz;
}
// a sphere (centre c, radius r) against Sora's KH2 body part: a sphere part_h above his feet, radius part_r (cm)
static bool hl_sph_hits(const float c[3], float r, const float feet[3], float part_h, float part_r) {
    float dx = c[0] - feet[0], dy = c[1] - (feet[1] + part_h), dz = c[2] - feet[2];
    float R = r + part_r;
    return dx * dx + dy * dy + dz * dz <= R * R;
}
// (s324 boss1) the world centre (cm) of a sphere on the obj origin (bone 0x4000): body + its offset turned by face (off[1] = height)
static void hl_sph_origin(const HlSph *s, const float body[3], float face, float out[3]) {
    float sn = sinf(face), c = cosf(face);
    out[0] = body[0] + c * s->off[0] + sn * s->off[2], out[1] = body[1] + s->off[1], out[2] = body[2] - sn * s->off[0] + c * s->off[2];
}
// (s324 boss1) a cylinder on the obj origin (body = its feet / root point) against that part (GUESS reading: radius r round the
// origin, centre ph up, h = half its height): flat distance <= r + part_r and the part within h + part_r of that height.
// d = the flat distance (the log's "nearest")
static bool hl_cyl_hits(const HlCyl *cy, const float body[3], const float feet[3], float part_h, float part_r, float *d) {
    float dx = body[0] - feet[0], dz = body[2] - feet[2], dy = body[1] + cy->ph - (feet[1] + part_h);
    float fl = sqrtf(dx * dx + dz * dz);
    if (d) *d = fl;
    return fl <= cy->r + part_r && fabsf(dy) <= cy->h + part_r;
}

// (s324 boss1) the first boss: Dark Thorn's act script, damage rules and orbs
#include "sora_boss_core.h"
