// (s325 lw4) KH2 Final Mix's Lingering Will (obj B_EX420), his ROD weapon mode (lw1's stage 3). Pure C, included by sora_boss_lw.h
// after sora_boss_lw2.h (it uses lw2's warp + pick helpers). ONLY for a Lingering Will made while the live key `lwrod` is 1 (o->lw.rod,
// copied at his spawn); lwrod 0 (default) = exactly as before: SWORD & KNUCKLE stands in for a ROD phase (lw1) and a rod act named by
// btl_super_hard is skipped in one frame (lw2).
//
// Built (V = verified, G = GUESS, named on each line; sources as sora_boss_lw.h: KH2Extract B_EX420 bdx decoded =
// sb/s324/bossrecon/B_EX420.rb.bdscript / .lite.txt (the L numbers), its mset triggers (B_EX420.trig.txt), 00battle.bin, the KH2 FM exe
// by Ghidra headless (sb/s325/lw4/gh)):
//   - the ROD brains: btl (V L32066, btl_normal / btl_hard with W160 / W164 = 2), rvg (V L35015) and the revenge act's (V L37678), every
//     random test in the script's order. Their "command locked" branches (L4663 = KH2's globals W12 || W16 set) are built too, but the
//     command lock itself is NOT (lw1's stage 7: mission_information 21627, command_disable_group 1 / 2, gauge 1, collisions 22 / 23,
//     the orbs 32 / 33, effects 30 / 31 / 35 on Sora): o->lw.lock stays 0 in the game, so only the "not locked" branches run there.
//   - atk_rod_attack (V L16792) / atk_rod_magic (V L17207), act priority 200: W216 / W220; in the hard phase with W244, or the super
//     hard phase, first a warp (V L15068 out + L1748(14) + bg_get_random_pos(Sora's step_pos, 300, 300) + L16927 there in one frame +
//     L16412 face him + motion 0 + L15147 in: lw2's ground warp); then L16966: motion 213 (blend 8) until it ends or another motion
//     replaces it; its range 1 (mset t16, frames 2..38): flat farther than 200 from Sora -> 10 cm a frame along his facing; its trigger 1
//     (t9, frame 2): effect 26 / 27 bound (obj_effect_start_bind(obj, 26 | 27, 1, 0)); its range 2 (t17, frames 40..124): ONE attack,
//     atkp 2050 / 2051, a sphere of 800 cm on his obj_pos (sora_boss_lw_kind.h rows 45 / 46 + group 30); out of range 2 it is freed.
//     Motion 213's turn range (t22, frames 0..39): turns to Sora (G: the engine's turn speed, HL_TURN, as lw2's).
//   - their end callbacks (V L17142 / L17342): W244 0; locked -> W16 0 (+ W228 / W232 1 and W180 + 1 in the super hard phase); not
//     locked -> W16 - 1 (so the brain asks for a rod act again soon: KH2 retries until the lock lands).
//   - highspeed_move4 / 5 (+ _combo) (V L30314 .. L30458): rows of sora_boss_lw.h HL_LW_HS (lw1's highspeed core L29559).
//   - OBJ_ATTACK (V L4593): an atkp 2050 / 2051 hit on Sora goes into the lock (L4680 / L5856): NOT BUILT, logged once a hit.
// G: when another act replaces a rod act before its end, its end callback still runs (KH2's act end proc, not read); the act's motion
// 213 is left for the idle (blend 8) at its end, as lw1's atk_knuckle.
// The acts the ROD brains also name from the other weapon modes (atk_bazu*, atk_bow_fire) stay NOT BUILT: skipped in one frame, logged.
#pragma once

static int g_hl_lw_rod = 0;  // the key lwrod (the glue sets it): copied into o->lw.rod at his spawn

enum {  // o->lw.ev4 (the glue logs + clears them)
    HLW4_ROD = 1, HLW4_ROD_WARP = 2, HLW4_213 = 4, HLW4_END = 8, HLW4_LOCK_NB = 16, HLW4_BTL = 32, HLW4_RVG = 64, HLW4_REV = 128,
};
// (s328 lwtears2, Tears of the Keyblade) SORA_HL_HOST_TABLES (sora_heartless_core.h): motion 213's mset trigger frames are KH2
// DATA-FILE numbers, so Tears fills them from its bake of the player's own KH2 (KH2FREE, as lw1's HL_LW_F_*): V B_EX420.trig.txt 213
// range trigger 16 frames 2..38, frame trigger 9 @ 2, range trigger 22 frames 0..39; the attack range (trigger 17, 40..124) is his own
// rod window row (HL_LW_WIN[HL_LW_WIN_ROD], + 1: the landed test runs to f1 + 1, as lw1's jab). Undefined (LoK): the literals, the
// same code as before.
#define HL_LW4_NF 5  // (the host table's count: HL_LW4_F_R1_0 .. HL_LW4_F_TURN1 below, in this order)
#ifdef SORA_HL_HOST_TABLES
static float g_hl_lw4_f[HL_LW4_NF];
#define HL_LW4_F_R1_0 g_hl_lw4_f[0]
#define HL_LW4_F_R1_1 g_hl_lw4_f[1]
#define HL_LW4_F_T1 g_hl_lw4_f[2]
#define HL_LW4_F_TURN0 g_hl_lw4_f[3]
#define HL_LW4_F_TURN1 g_hl_lw4_f[4]
#define HL_LW4_F_ATK0 ((float)HL_LW_WIN[HL_LW_WIN_ROD].f0)
#define HL_LW4_F_ATK1 ((float)HL_LW_WIN[HL_LW_WIN_ROD].f1 + 1.0f)
#else
#define HL_LW4_F_R1_0 2.0f
#define HL_LW4_F_R1_1 38.0f
#define HL_LW4_F_T1 2.0f
#define HL_LW4_F_TURN0 0.0f
#define HL_LW4_F_TURN1 39.0f
#define HL_LW4_F_ATK0 40.0f
#define HL_LW4_F_ATK1 125.0f
#endif
#define HL_LW4_ATK HLA_LW_NB_ROD_ATK    // atk_rod_attack (the lw2 id; built here for a lwrod-1 one)
#define HL_LW4_MAGIC HLA_LW_NB_ROD_MAGIC  // atk_rod_magic
static inline bool hl_lw4_is_rod(int act) { return act == HL_LW4_ATK || act == HL_LW4_MAGIC; }
// his act priority (V: atk_rod_attack / atk_rod_magic 200); a lwrod-0 one keeps lw2's 100 for the skipped act (as before)
static int hl_lw4_prio(const HlObj *o) { return o->lw.rod && hl_lw4_is_rod(o->act) ? 200 : hl_lw_prio(o->act); }

// ---- the brains (V; "r" = one random_getf(1) each in the script's order; r < p = the script's first branch). d = L14482 = the flat
// distance to Sora's target_pos (o->tgt_d); W+48 = 500 (k->atk_r), W+52 = 1000 (k->short_r)
static void hl_lw4_btl_rod(HlObj *o, const HlMotIf *mi, const float tgt[3]) {  // V L32066
    const HlKind *k = hl_kind(o);
    HlLwVars *w = &o->lw;
    float d = o->tgt_d;
    w->w244 = 0, w->ev4 |= HLW4_BTL;
    if (!w->lock) {  // V L32101: not locked
        if (w->w16 == -1 || w->w16 >= 3) {  // (W16 is not reset here: the end callback moves it)
            float s4 = hl_rnd(o);
            if (d < k->short_r) hl_act_start(o, mi, tgt, hl_rnd(o) < 0.5f ? HL_LW4_ATK : HL_LW4_MAGIC);
            else hl_act_start(o, mi, tgt, s4 < 0.4f ? HLA_LW_HS : s4 < 0.7f ? HLA_LW_HS2 : HLA_LW_HS3);
            return;
        }
        w->w16++;  // V L32193
        if (d < k->atk_r) {
            if (hl_rnd(o) < 0.2f) { hl_act_start(o, mi, tgt, HLA_LW_NB_BAZU_WARP); return; }
            if (hl_rnd(o) < 0.7f) hl_act_start(o, mi, tgt, HLA_LW_KNUCKLE);  // V L32240
            else {
                if (hl_rnd(o) < 0.4f) hl_act_start(o, mi, tgt, HLA_LW_HS2), hl_act_push(o, HLA_LW_SWORD_END);
                else hl_act_start(o, mi, tgt, HLA_LW_SWORD_END);
                hl_act_push(o, HLA_LW_IDLE_WAIT);
            }
            if (hl_rnd(o) < 0.4f) {  // V L32298
                hl_act_push(o, HLA_LW_WHIP);
                if (hl_rnd(o) < 0.5f) {
                    hl_act_push(o, HLA_LW_SWORD_END), hl_act_push(o, HLA_LW_IDLE_WAIT);
                    if (hl_rnd(o) < 0.3f) hl_act_push(o, HLA_LW_HS4), hl_act_push(o, HLA_LW_NB_BAZU_WARP);
                } else if (hl_rnd(o) < 0.3f)  // V L32368
                    hl_act_push(o, HLA_LW_HS4_C), hl_act_push(o, HLA_LW_NB_BAZU_WARP);
            } else if (hl_rnd(o) < 0.3f)  // V L32396
                hl_act_push(o, HLA_LW_HS4), hl_act_push(o, HLA_LW_NB_BAZU_WARP);
        } else if (d < k->short_r) {  // V L32424
            if (hl_rnd(o) < 0.6f) {
                if (hl_rnd(o) < 0.5f) hl_act_start(o, mi, tgt, HLA_MOVE_TARGET);
                if (hl_rnd(o) < 0.5f) hl_act_push(o, HLA_LW_HS2);
                hl_act_push(o, HLA_LW_SWORD_END), hl_act_push(o, HLA_LW_IDLE_WAIT);
            } else
                hl_act_start(o, mi, tgt, HLA_MOVE_TARGET), hl_act_push(o, HLA_LW_KNUCKLE);
            if (hl_rnd(o) < 0.4f) hl_act_push(o, HLA_LW_HS), hl_act_push(o, HLA_LW_WHIP);  // V L32515
        } else if (hl_rnd(o) < 0.3f)  // V L32543
            hl_act_start(o, mi, tgt, HLA_LW_NB_BAZU_WARP), hl_act_push(o, HLA_MOVE_TARGET);
        else if (hl_rnd(o) < 0.6f)  // V L32569
            hl_act_start(o, mi, tgt, HLA_MOVE_TARGET);
        else {  // V L32589
            hl_act_start(o, mi, tgt, hl_rnd(o) < 0.6f ? HLA_LW_HS : HLA_LW_HS3);
            hl_act_push(o, hl_rnd(o) < 0.5f ? HLA_LW_SWORD_END : HLA_LW_WHIP);
        }
        return;
    }
    if (w->w216) {  // V L32643: Attack is locked (his rod_attack landed): bow / bazooka + sword
        if (w->w16 == -1 || w->w16 >= 3) {
            w->w16 = 0;
            if (hl_rnd(o) < 0.3f) { hl_act_start(o, mi, tgt, HLA_LW_NB_BOW_FIRE); return; }
            hl_act_start(o, mi, tgt, HLA_LW_HS);  // V L32701
            hl_act_push(o, hl_rnd(o) < 0.6f ? HLA_LW_SWORD_END : HLA_LW_WHIP);
            hl_act_push(o, hl_rnd(o) < 0.6f ? HLA_LW_HS3 : HLA_MOVE_TARGET);
            if (hl_rnd(o) < 0.7f) {  // V L32759
                hl_act_push(o, HLA_LW_KNUCKLE);
                if (hl_rnd(o) < 0.4f) hl_act_push(o, hl_rnd(o) < 0.6f ? HLA_LW_HS3 : HLA_MOVE_TARGET), hl_act_push(o, HLA_LW_KNUCKLE);
            } else
                hl_act_push(o, HLA_LW_WHIP);
            hl_act_push(o, HLA_LW_IDLE_WAIT);
            return;
        }
        w->w16++;  // V L32839
        if (d < k->atk_r) {
            if (hl_rnd(o) < 0.3f) hl_act_start(o, mi, tgt, HLA_LW_NB_BAZU);
            else {
                hl_act_start(o, mi, tgt, HLA_LW_HS4);
                if (hl_rnd(o) < 0.5f) hl_act_push(o, HLA_LW_HS2);
            }
        } else {  // V L32920 (< W+52) / L33013 (farther): the same chain, other odds / last move
            bool mid = d < k->short_r;
            if (hl_rnd(o) < (mid ? 0.5f : 0.7f)) hl_act_start(o, mi, tgt, HLA_LW_HS2);
            hl_act_push(o, HLA_LW_NB_BAZU_WARP);
            if (hl_rnd(o) < 0.4f) hl_act_push(o, HLA_LW_NB_BAZU_WARP);
            hl_act_push(o, hl_rnd(o) < 0.3f ? HLA_LW_JUMP : mid ? HLA_LW_HS4 : HLA_LW_HS2);
        }
        hl_act_push(o, HLA_LW_IDLE_WAIT);
        return;
    }
    if (!w->w220) return;  // V L33093
    // Magic is locked (his rod_magic landed): sword + highspeed chains
    if (w->w16 == -1 || w->w16 >= 3) {
        w->w16 = 0;
        if (d < HL_LW_FAR) {  // V: 1500 here (a literal, = W156)
            if (hl_rnd(o) < 0.8f) {
                hl_act_start(o, mi, tgt, HLA_LW_HS2);
                hl_act_push(o, HLA_LW_SWORD), hl_act_push(o, HLA_LW_HS2_C), hl_act_push(o, HLA_LW_SWORD);
                if (hl_rnd(o) < 0.7f) hl_act_push(o, HLA_LW_HS2_C), hl_act_push(o, HLA_LW_SWORD_END);
                if (hl_rnd(o) < 0.5f) hl_act_push(o, HLA_LW_HS2_C), hl_act_push(o, HLA_LW_SWORD_END);
                if (hl_rnd(o) < 0.3f) hl_act_push(o, HLA_LW_HS2_C), hl_act_push(o, HLA_LW_SWORD_END);
            } else
                hl_act_start(o, mi, tgt, HLA_LW_NB_BAZU_WARP);
        } else
            hl_act_start(o, mi, tgt, hl_rnd(o) < 0.8f ? HLA_LW_NB_BAZU_WARP : HLA_LW_NB_BOW_FIRE);  // V L33267
        return;
    }
    w->w16++;  // V L33295
    if (d < k->atk_r) {
        hl_act_start(o, mi, tgt, hl_rnd(o) < 0.4f ? HLA_LW_SWORD_END : HLA_LW_KNUCKLE);
        if (hl_rnd(o) < 0.6f) {  // V L33348
            hl_act_push(o, hl_rnd(o) < 0.5f ? HLA_MOVE_TARGET : HLA_LW_HS);
            hl_act_push(o, hl_rnd(o) < 0.6f ? HLA_LW_SWORD_END : HLA_LW_KNUCKLE);
        }
        if (hl_rnd(o) < 0.5f) {  // V L33414
            hl_act_push(o, hl_rnd(o) < 0.5f ? HLA_LW_HS3 : HLA_LW_HS);
            hl_act_push(o, HLA_LW_WHIP);
            if (hl_rnd(o) < 0.3f) hl_act_push(o, HLA_LW_HS4_C), hl_act_push(o, HLA_LW_HS3_C);
        } else if (hl_rnd(o) < 0.3f)  // V L33486
            hl_act_push(o, HLA_LW_HS4), hl_act_push(o, HLA_LW_HS3);
    } else if (d < k->short_r) {  // V L33514
        if (hl_rnd(o) < 0.6f) {
            if (hl_rnd(o) < 0.5f) hl_act_start(o, mi, tgt, HLA_MOVE_TARGET);
            if (hl_rnd(o) < 0.5f) hl_act_push(o, HLA_LW_HS2);
            hl_act_push(o, HLA_LW_SWORD_END);
        } else
            hl_act_start(o, mi, tgt, HLA_MOVE_TARGET), hl_act_push(o, HLA_LW_KNUCKLE);
        if (hl_rnd(o) < 0.6f) {  // V L33599
            hl_act_push(o, hl_rnd(o) < 0.5f ? HLA_LW_HS : HLA_LW_HS3);
            hl_act_push(o, HLA_LW_KNUCKLE);
        } else
            hl_act_push(o, HLA_MOVE_TARGET), hl_act_push(o, HLA_LW_SWORD_END);
        if (hl_rnd(o) < 0.4f) hl_act_push(o, HLA_LW_HS), hl_act_push(o, HLA_LW_WHIP);  // V L33657
    } else {  // V L33685
        float s4 = hl_rnd(o);
        if (hl_rnd(o) < 0.6f) hl_act_start(o, mi, tgt, s4 < 0.4f ? HLA_LW_HS : s4 < 0.7f ? HLA_LW_HS2 : HLA_LW_HS3);
        else hl_act_start(o, mi, tgt, HLA_MOVE_TARGET);
    }
}
static void hl_lw4_rvg_rod(HlObj *o, const HlMotIf *mi, const float tgt[3]) {  // V L35015 (rvg_normal / rvg_hard with ROD)
    const HlKind *k = hl_kind(o);
    HlLwVars *w = &o->lw;
    float d = o->tgt_d;
    w->w244 = 0, w->ev4 |= HLW4_RVG;
    if (!w->lock) {
        if (w->w16 >= 3) {
            w->w244 = 1;
            hl_act_start(o, mi, tgt, hl_rnd(o) < 0.5f ? HL_LW4_ATK : HL_LW4_MAGIC);
        } else if (d < k->short_r) {  // V L35072
            if (hl_rnd(o) < 0.6f) hl_act_start(o, mi, tgt, HLA_MOVE_TARGET), hl_act_push(o, HLA_LW_KNUCKLE);
            else hl_act_start(o, mi, tgt, HLA_LW_SWORD_END);
        } else if (hl_rnd(o) < 0.4f) {  // V L35119
            hl_act_start(o, mi, tgt, HLA_LW_NB_BAZU_WARP);
            if (hl_rnd(o) < 0.4f) hl_act_push(o, HLA_LW_NB_BAZU_SHORT);
            if (hl_rnd(o) < 0.6f) hl_act_push(o, HLA_MOVE_TARGET), hl_act_push(o, HLA_LW_KNUCKLE);
            hl_act_push(o, HLA_LW_NB_BOW_FIRE);
        } else
            hl_act_start(o, mi, tgt, HLA_LW_HS), hl_act_push(o, HLA_LW_WHIP);  // V L35191
        return;
    }
    if (w->w216) {  // V L35205
        if (hl_rnd(o) < 0.6f) hl_act_start(o, mi, tgt, HLA_LW_HS), hl_act_push(o, HLA_LW_WHIP);
        else hl_act_start(o, mi, tgt, HLA_LW_HS3), hl_act_push(o, HLA_LW_SWORD);
        hl_act_push(o, hl_rnd(o) < 0.6f ? HLA_LW_HS4_C : HLA_LW_HS5_C);
    } else if (w->w220) {  // V L35275
        if (d < k->short_r) hl_act_start(o, mi, tgt, hl_rnd(o) < 0.6f ? HLA_LW_SWORD_END : HLA_LW_KNUCKLE);
        else if (hl_rnd(o) < 0.7f) {  // V L35320
            if (hl_rnd(o) < 0.7f) hl_act_start(o, mi, tgt, HLA_MOVE_TARGET);
            else hl_act_start(o, mi, tgt, HLA_LW_JUMP), hl_act_push(o, HLA_MOVE_TARGET);
            hl_act_push(o, HLA_LW_KNUCKLE);
        } else
            hl_act_start(o, mi, tgt, HLA_LW_HS3), hl_act_push(o, HLA_LW_WHIP);
    }
}
static void hl_lw4_rev_rod(HlObj *o, const HlMotIf *mi, const float tgt[3]) {  // V L37678 (the revenge act, W24 0 / 1 with ROD)
    const HlKind *k = hl_kind(o);
    HlLwVars *w = &o->lw;
    float d = o->tgt_d;
    w->ev4 |= HLW4_REV;
    if (w->lock && w->w216) {  // V L37689
        if (hl_rnd(o) < 0.6f) hl_act_start(o, mi, tgt, HLA_LW_HS), hl_act_push(o, HLA_LW_WHIP);
        else hl_act_start(o, mi, tgt, HLA_LW_HS2), hl_act_push(o, HLA_LW_SWORD);
        if (hl_rnd(o) < 0.6f) hl_act_push(o, HLA_LW_HS_C), hl_act_push(o, HLA_LW_WHIP);
        hl_act_push(o, hl_rnd(o) < 0.6f ? HLA_LW_HS4_C : HLA_LW_HS5_C);
        if (hl_rnd(o) < 0.6f) hl_act_push(o, HLA_LW_NB_BAZU_WARP);
    } else if (w->lock && w->w220) {  // V L37812
        if (d < k->atk_r) {
            hl_act_start(o, mi, tgt, hl_rnd(o) < 0.4f ? HLA_LW_SWORD : HLA_LW_WHIP);
            if (hl_rnd(o) < 0.4f) hl_act_push(o, HLA_LW_HS_C), hl_act_push(o, HLA_LW_WHIP);
            hl_act_push(o, HLA_LW_SWORD_END);
        } else {  // V L37887
            hl_act_start(o, mi, tgt, HLA_LW_HS), hl_act_push(o, HLA_LW_WHIP);
            if (hl_rnd(o) < 0.4f) hl_act_push(o, HLA_LW_SWORD_END);
        }
        if (hl_rnd(o) < 0.6f) hl_act_push(o, HLA_MOVE_TARGET), hl_act_push(o, HLA_LW_KNUCKLE);  // V L37919
    } else if (w->w16 >= 3) {  // V L37947
        w->w244 = 1;
        hl_act_start(o, mi, tgt, hl_rnd(o) < 0.6f ? HLA_LW_WHIP : HLA_LW_SWORD_END);
        hl_act_push(o, hl_rnd(o) < 0.5f ? HL_LW4_ATK : HL_LW4_MAGIC);
    } else if (hl_rnd(o) < 0.6f) {  // V L38017
        if (d < k->atk_r) hl_act_start(o, mi, tgt, HLA_LW_WHIP), hl_act_push(o, HLA_LW_SWORD_END);
        else hl_act_start(o, mi, tgt, HLA_LW_SWORD), hl_act_push(o, HLA_LW_HS_C), hl_act_push(o, HLA_LW_WHIP);
    } else {  // V L38076
        hl_act_start(o, mi, tgt, HLA_LW_SWORD);
        if (hl_rnd(o) < 0.6f) hl_act_push(o, HLA_LW_SWORD_END);
        else hl_act_push(o, hl_rnd(o) < 0.6f ? HLA_LW_HS4_C : HLA_LW_HS5_C);
        if (hl_rnd(o) < 0.6f) hl_act_push(o, HLA_LW_NB_BAZU_NEAR);
        hl_act_push(o, HLA_MOVE_TARGET), hl_act_push(o, HLA_LW_KNUCKLE);
    }
}

// ---- atk_rod_attack / atk_rod_magic
// the end callback (V L17142 / L17342): W244 0; locked -> W16 0 and, in the super hard phase, W228 (attack) / W232 (magic) 1 + W180 + 1;
// not locked -> W16 - 1
static void hl_lw4_rod_end(HlObj *o) {
    HlLwVars *w = &o->lw;
    if (!w->rod_act) return;
    bool atk = w->rod_act == HL_LW4_ATK;
    w->w244 = 0;
    if (w->lock) {
        w->w16 = 0;
        if (w->w24 == 2) {
            if (atk) w->w228 = 1;
            else w->w232 = 1;
            w->w180++;
        }
    } else
        w->w16 -= 1;
    w->rod_done = w->rod_act, w->rod_act = 0, w->ev4 |= HLW4_END;
}
// V L16966's start: motion 213 (blend 8); only the act's own window (2050 or 2051) may open
static void hl_lw4_213(HlObj *o, const HlMotIf *mi) {
    hl_motion(o, mi, 213, 8.0f, false);
    o->win_mask |= (uint64_t)1 << (unsigned)(HL_LW_WIN_ROD + (o->lw.w216 ? 1 : 0));
    o->ev |= HLE_ATK, o->lw.ev4 |= HLW4_213;
}
// an act starts -> true = handled here (only for a lwrod-1 one)
static bool hl_lw4_enter(HlObj *o, const HlMotIf *mi, const float tgt[3]) {
    (void)tgt;
    HlLwVars *w = &o->lw;
    hl_lw4_rod_end(o);  // (G: a rod act replaced before its end still runs its end callback)
    if ((w->warp || w->ss) && o->act != HLA_LW_SUPER_SWORD) hl_lw2_warp_cancel(o);  // (a running warp / desperation replaced: as lw2's enter)
    // the other weapon modes' acts the ROD brains name (atk_bazu*, atk_bow_fire): NOT BUILT, skipped in one frame and logged, as lw2's
    // (here also for a lwsh-0 one, whose ROD brain names them)
    if (hl_lw2_nb(o->act) && !hl_lw4_is_rod(o->act)) { w->nb = o->act, w->ev2 |= HLW2_NB; return true; }
    if (!hl_lw4_is_rod(o->act)) return false;
    bool atk = o->act == HL_LW4_ATK;
    w->w216 = atk, w->w220 = !atk;  // V L16792 / L17207
    w->rod_act = o->act, w->rod_hit = 0, w->ev4 |= HLW4_ROD;
    o->mspeed = 0, o->wish_on = false, o->dive = false;
    if (w->w24 == 2 || (w->w24 == 1 && w->w244)) {  // V: the warp first (L15068(6), L1748(14), the ground pick r 300, L15147(6))
        hl_lw2_warp_out(o, -2, 1, 300.0f, 0, false, 14.0f);
        w->ev4 |= HLW4_ROD_WARP;
        return true;
    }
    hl_lw4_213(o, mi);
    return true;
}
// an act's frame -> 1 over, 0 runs on, -1 not one of the rod's
static int hl_lw4_frame(HlObj *o, const HlMotIf *mi, const float tgt[3]) {
    if (hl_lw2_nb(o->act) && !hl_lw4_is_rod(o->act)) return 1;  // (G as lw2: a not-built act is over at once)
    if (!hl_lw4_is_rod(o->act)) return -1;
    HlLwVars *w = &o->lw;
    if (w->warp) {  // V L1748(14), then the pick, there in one frame (L16927), face him (L16412), motion 0, in (L15147), L16966
        if (w->warp_wait > 0) { w->warp_wait -= 1; return 0; }
        hl_lw2_warp_in(o, tgt, false);
        hl_motion(o, mi, HLM_IDLE, 0, true);
        hl_lw4_213(o, mi);
        return 0;
    }
    if (o->slot != 213) { hl_lw4_rod_end(o); return 1; }  // (V L14171: another motion replaced 213 -> the loop ends)
    o->win_mask |= (uint64_t)1 << (unsigned)(HL_LW_WIN_ROD + (w->w216 ? 1 : 0));  // (the other act's window stays shut)
    if (hl_lw2_rng(o, HL_LW4_F_R1_0, HL_LW4_F_R1_1) && o->tgt_d > 200.0f) hl_lw_fwd(o, 10.0f);  // V range 1 (t16 2..38): obj_set_movement(obj_dir, 10)
    if (hl_lw2_trig(o, HL_LW4_F_T1)) hl_lw2_fx(o, w->w216 ? 26 : 27);     // V trigger 1 (t9 @2): obj_effect_start_bind(obj, 26 | 27, 1, 0)
    if (!o->ended) return 0;
    hl_motion(o, mi, HLM_IDLE, 8.0f, true);  // (G as atk_knuckle: KH2 leaves 213's last frame for the next act; the idle reads the same)
    hl_lw4_rod_end(o);
    return 1;
}
// one KH2 frame's extras: motion 213's TURN_TO_TARGET range (V t22, frames 0..39; G the engine's turn speed, as lw2's)
static void hl_lw4_frame1(HlObj *o, const float tgt[3]) {
    if (!hl_lw4_is_rod(o->act) || o->lw.warp || o->slot != 213 || o->clock < HL_LW4_F_TURN0 || o->clock > HL_LW4_F_TURN1) return;
    hl_turn_at(o, hl_yaw_to(o->pos, tgt), hl_turn_of(o));
}
// OBJ_ATTACK (V L4593): a 2050 / 2051 hit on Sora while not locked -> L4680 / L5856 lock Attack / Magic: NOT BUILT (lw1's stage 7);
// (s327 lwlock) built in sora_boss_lw5.h for a lwlock-1 one
static bool hl_lw5_lock(HlObj *o, bool magic);
static void hl_lw4_landed(HlObj *o) {
    if (!hl_lw4_is_rod(o->act) || o->slot != 213 || o->lw.lock) return;
    if (o->clock >= HL_LW4_F_ATK0 && o->clock <= HL_LW4_F_ATK1) {  // (t17 40..124, + 1 as the window test)
        o->lw.rod_hit = 1;
        if (!o->lw.lk || !hl_lw5_lock(o, !o->lw.w216)) o->lw.ev4 |= HLW4_LOCK_NB;  // (s327 lwlock: L4680 / L5856 for a lwlock-1 one)
    }
}
