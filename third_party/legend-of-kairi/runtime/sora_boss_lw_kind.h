// (s324 lw1) KH2 FM Lingering Will, B_EX420 (kh2_fifth): his KH2 data tables + his HL_KINDS row (HL_LW_KIND_ROW), included by
// sora_heartless_core.h right before HL_KINDS. V = read from the player's own KH2: mset range triggers 10 / 33 (bossrecon/B_EX420.trig.txt),
// 00battle.bin atkp rows (heartless0/atkp.py), mdlx ModelCollision (boss1/tools/coll.py). Only SWORD & KNUCKLE's motions here (stage 1).
//   201 atk_sword (50A): 24..48 atkp 1945 g4 / 86..110 1946 g4 (sub 1) / 154..180 1947 g25 (sub 2)
//   202 atk_whip (51A): 5..26 1948 g2 / 27..116 1948 g2 (1) / 32..116 1949 g9 (1) / 116..130 2055 g2 + g9 (2) / 131..145 2056 g28 + g2 (3)
//   203 atk_knuckle (52A): 13..24 1943 g1 / 28..40 2057 g1 (1) / 60..70 1943 g1 (2) / 72..104 2012 g14 (3) / 104..110 1944 g14 (4)
//   (161 highspeed_move (10A) has no attack window: it is a move)
//   atkp (V): 1943 Power 100 react 3; 1944 50 / 4 PierceArmor; 1945 / 1946 / 1947 150 / 4; 1948 100 / 4 Interval 30; 1949 50 / 4 Pierce
//   Interval 30; 2012 50 / 4 Pierce Interval 10; 2055 / 2056 50 / 4 Pierce Interval 30; 2057 100 / 3; all Element 0, ReflectedMotion 0.
//   KH2's Interval re-hits are not built (HlBoss.win_hits: each window hits once, GUESS as Sephiroth's spin).
//   coll ATTACK (V): g1 bone 3 r120 + bone 75 (50, 0, 0) r150; g2 bones 212 / 191 / 185 / 179 / 155 r120; g4 bones 212 / 3 / 176 r160;
//   g9 = a shape-0 CYLINDER on bone 3 (17, 0, 0) r650 h550 and g28 the same r750 h600 (GUESS stand-in: a sphere of that radius there);
//   g14 bone 3 (0, 0, -50) r120 + bone 69 (130, 0, 0) r200 + (320, 0, 0) r120; g25 bone 3 r160 + bone 212 (-50, -100, 0) r160.
//   body: OBJ g0 cylinder on the origin r45 h100 ph100 (V) -> body_r 45, body_h 226 (GUESS: the bind pose's top bone, bossrecon);
//   TARGET g22 bone 126 r50 h100 (V) -> part_r 50, part_h 150 (GUESS height)
#pragma once

HL_TAB HlWin HL_LW_WIN[] = {HLD(201, 24, 48, 1945, 4, 0),    HLD(201, 86, 110, 1946, 4, 1),   HLD(201, 154, 180, 1947, 25, 2),
                            HLD(202, 5, 26, 1948, 2, 0),     HLD(202, 27, 116, 1948, 2, 1),   HLD(202, 32, 116, 1949, 9, 1),
                            HLD(202, 116, 130, 2055, 2, 2),  HLD(202, 116, 130, 2055, 9, 2),  HLD(202, 131, 145, 2056, 28, 3),
                            HLD(202, 131, 145, 2056, 2, 3),  HLD(203, 13, 24, 1943, 1, 0),    HLD(203, 28, 40, 2057, 1, 1),
                            HLD(203, 60, 70, 1943, 1, 2),    HLD(203, 72, 104, 2012, 14, 3),  HLD(203, 104, 110, 1944, 14, 4),
                            // (s325 lw2) atk_super_sword's motions 214..224 (V: mset range triggers 10 / 33 = [atkp, group, sub],
                            // sb/s324/bossrecon/B_EX420.trig.txt; 221's "2..-1" = to its end). Only a SUPER_HARD Lingering Will (key lwsh)
                            // plays these motions: rows 15..44 never open for a stage-1 one
                            HLD(214, 40, 210, 2021, 29, 0),  HLD(214, 230, 242, 2022, 10, 1),
                            HLD(217, 18, 30, 1994, 10, 2),   HLD(217, 35, 45, 2017, 10, 3),   HLD(217, 48, 58, 2020, 10, 4),
                            HLD(217, 60, 70, 2020, 10, 5),   HLD(217, 74, 84, 2016, 27, 6),   HLD(217, 92, 106, 1999, 10, 7),
                            HLD(217, 107, 120, 2018, 10, 8), HLD(217, 132, 142, 1995, 10, 9), HLD(217, 144, 156, 2019, 10, 10),
                            HLD(217, 238, 248, 2039, 11, 11),
                            HLD(218, 26, 110, 1996, 11, 12), HLD(218, 112, 190, 1997, 12, 13), HLD(218, 190, 214, 2040, 12, 14),
                            HLD(218, 306, 316, 1998, 13, 15), HLD(218, 317, 330, 2000, 13, 16),
                            HLD(219, 16, 24, 1998, 13, 16),  HLD(220, 4, 14, 2000, 13, 17),
                            HLD(221, 2, HL_END, 2001, 13, 18), HLD(222, 0, 6, 2001, 13, 18),
                            HLD(223, 10, 19, 2002, 13, 19),  HLD(223, 20, 29, 2002, 13, 20),  HLD(223, 31, 40, 2002, 13, 21),
                            HLD(223, 41, 49, 2002, 13, 22),  HLD(223, 55, 64, 2002, 13, 23),  HLD(223, 65, 72, 2002, 13, 24),
                            HLD(223, 73, 82, 2002, 13, 25),  HLD(223, 85, 100, 2058, 13, 26),
                            HLD(224, 24, 55, 2003, 13, 27),
                            // (s325 lw4) the rod acts' attack (V L16966: in motion 213's range 2 = mset range trigger 17, frames 40..124,
                            // attack_new(atkp 2050 rod_attack / 2051 rod_magic) + attack_set_pos(obj_pos) + attack_set_radius(800, 0)).
                            // A script attack, not an mdlx group: group 30 = no mdlx group (B_EX420 has 0..29), its one sphere below.
                            // Row 45 = atk_rod_attack's, row 46 = atk_rod_magic's: sora_boss_lw4.h spends the other one
                            HLD(213, 40, 124, 2050, 30, 0),  HLD(213, 40, 124, 2051, 30, 1)};
#define HL_LW_NWIN 47     // (s325 lw2: 15 -> 45; s325 lw4: 47)
#define HL_LW_WIN_ROD 45  // (s325 lw4) row of atkp 2050's window (2051's = + 1)
HL_TAB HlAtkp HL_LW_ATKP[] = {HLD(1943, 100, 3, 0, 0, 0, 0, 0),  HLD(1944, 50, 4, 0, HL_AT_PIERCE, 0, 0, 0),
                              HLD(1945, 150, 4, 0, 0, 0, 0, 0),  HLD(1946, 150, 4, 0, 0, 0, 0, 0),
                              HLD(1947, 150, 4, 0, 0, 0, 0, 0),  HLD(1948, 100, 4, 0, 0, 0, 30, 0),
                              HLD(1949, 50, 4, 0, HL_AT_PIERCE, 0, 30, 0), HLD(2012, 50, 4, 0, HL_AT_PIERCE, 0, 10, 0),
                              HLD(2055, 50, 4, 0, HL_AT_PIERCE, 0, 30, 0), HLD(2056, 50, 4, 0, HL_AT_PIERCE, 0, 30, 0),
                              HLD(2057, 100, 3, 0, 0, 0, 0, 0),
                              // (s325 lw2) atk_super_sword's rows (V: 00battle.bin atkp, SubId 0; heartless0/atkp.py): Power, EnemyReaction,
                              // ReflectedMotion 0, Type (1 = PierceArmor), Element 0, Interval; 2003 = his last slash, Power 800
                              HLD(1994, 100, 3, 0, 0, 0, 0, 0),  HLD(1995, 100, 4, 0, 0, 0, 0, 0),
                              HLD(1996, 25, 3, 0, HL_AT_PIERCE, 0, 10, 0), HLD(1997, 25, 4, 0, HL_AT_PIERCE, 0, 10, 0),
                              HLD(1998, 100, 3, 0, 0, 0, 0, 0),  HLD(1999, 100, 4, 0, 0, 0, 0, 0),
                              HLD(2000, 100, 3, 0, 0, 0, 0, 0),  HLD(2001, 100, 4, 0, 0, 0, 0, 0),
                              HLD(2002, 50, 4, 0, 0, 0, 0, 0),   HLD(2003, 800, 4, 0, 0, 0, 0, 0),
                              HLD(2016, 100, 4, 0, 0, 0, 0, 0),  HLD(2017, 100, 3, 0, 0, 0, 0, 0),
                              HLD(2018, 100, 4, 0, 0, 0, 0, 0),  HLD(2019, 100, 4, 0, 0, 0, 0, 0),
                              HLD(2020, 100, 3, 0, 0, 0, 0, 0),  HLD(2021, 50, 3, 0, HL_AT_PIERCE, 0, 30, 0),
                              HLD(2022, 50, 3, 0, 0, 0, 0, 0),   HLD(2039, 100, 3, 0, 0, 0, 0, 0),
                              HLD(2040, 100, 4, 0, HL_AT_PIERCE, 0, 0, 0), HLD(2058, 100, 4, 0, 0, 0, 0, 0),
                              // (s325 lw4) the rod acts' (V: 00battle.bin atkp 2050 / 2051: Power 100, EnemyReaction 4, Type 1 =
                              // PierceArmor, Element 0, Interval 0; EffectOnHit 6 / 7, KB 30). OBJ_ATTACK sends a hit of these into the
                              // command lock (V L4593 -> L4680 / L5856): NOT BUILT, logged
                              HLD(2050, 100, 4, 0, HL_AT_PIERCE, 0, 0, 0), HLD(2051, 100, 4, 0, HL_AT_PIERCE, 0, 0, 0)};
#define HL_LW_NATKP 33  // (s325 lw2: 11 -> 31; s325 lw4: 33)
HL_TAB HlSph HL_LW_SPH[] = {HLD(1, 3, {0, 0, 0}, 120),     HLD(1, 75, {50, 0, 0}, 150),    HLD(2, 212, {0, 0, 0}, 120),
                            HLD(2, 191, {0, 0, 0}, 120),   HLD(2, 185, {0, 0, 0}, 120),    HLD(2, 179, {0, 0, 0}, 120),
                            HLD(2, 155, {0, 0, 0}, 120),   HLD(4, 212, {0, 0, 0}, 160),    HLD(4, 3, {0, 0, 0}, 160),
                            HLD(4, 176, {0, 0, 0}, 160),   HLD(9, 3, {17, 0, 0}, 650),     HLD(14, 3, {0, 0, -50}, 120),
                            HLD(14, 69, {130, 0, 0}, 200), HLD(14, 69, {320, 0, 0}, 120),  HLD(25, 3, {0, 0, 0}, 160),
                            HLD(25, 212, {-50, -100, 0}, 160), HLD(28, 3, {17, 0, 0}, 750),
                            // (s325 lw2) atk_super_sword's ATTACK groups (V: mdlx ModelCollision, boss1/tools/coll.py; shape 3 = sphere)
                            HLD(10, 174, {120, 0, 0}, 150), HLD(10, 179, {-20, 0, 0}, 150), HLD(10, 212, {30, 0, 0}, 150),
                            HLD(11, 212, {20, 0, 0}, 160),  HLD(11, 174, {50, 0, 0}, 160),
                            HLD(12, 212, {0, 0, 0}, 250),   HLD(12, 174, {0, 0, 0}, 220),
                            HLD(13, 155, {9, 0, 0}, 160),   HLD(13, 212, {80, 0, 0}, 160),  HLD(13, 185, {20, 0, 0}, 160),
                            HLD(27, 205, {50, -70, 0}, 150), HLD(27, 182, {20, -70, 0}, 150), HLD(27, 174, {60, 70, 0}, 150),
                            // (s325 lw4) the rod acts' script attack: at his obj_pos (bone 0x4000 = the obj origin), radius 800 (V:
                            // attack_set_radius(800, 0) -> re:0x437C00 keeps h = r when h <= 0, and ATTACK_MAGIC's hit test re:0x4376B0
                            // uses shape 3 = a sphere when r == h)
                            HLD(30, 0x4000, {0, 0, 0}, 800)};
#define HL_LW_NSPH 31  // (s325 lw2: 17 -> 30; s325 lw4: 31)
// (s325 lw2) g29 = a shape-0 CYLINDER on his origin, ph 150 r 350 h 400 (V coll row 64): 214's wind-up aura (atkp 2021). The glue tests it
// as Dark Thorn's (hl_cyl_hits: h read as the half height, GUESS as there)
HL_TAB HlCyl HL_LW_CYL[] = {HLD(29, 150, 350, 400)};

// his row: enmp 244 (V: btlobj_set_sheet(obj, 244, 0): HP 1878 % (+ a second value 50: GUESS the lock's gauge 1, not built), Max 79 /
// Min 26 per 10000 of max HP, EXP 0, element bytes in sora_boss_lw.h HL_LW_ELEM), przt -1 = none (V init arg -> W+28), init (V L9873 ->
// L38921 / L38968 / L39070): W+48 500, W+52 1000, W+36 blend 8; turn 0 = the engine default (move struct +8 = 0, V L13491); run 2 (move
// struct +12, V); react_rule 2 = a boss's own OBJ_DAMAGE (sora_boss_lw.h hl_lw_damage); root_all + root_y (his whip rises 4 m: V root)
#define HL_LW_KIND_ROW                                                                                                             \
    {"Lingering Will", "lwill", 244, 0, HLK(1878), HLK(79), HLK(26), HLK(0), 500, 1000, 1e9f, 8, 45, 226, 150, 50,                 \
     HL_LW_WIN, HL_LW_NWIN, HL_LW_ATKP, HL_LW_NATKP, HL_LW_SPH, HL_LW_NSPH, 0, 0,                                                   \
     "B_EX420", {0, 0, 0, 0, 0, 0, 0, 0, 0}, 0, 2, 60, 0, {0, 0, {0, 0, 0}, 0}, true, true, 2, 0, 0, NULL, 0, 0},
