// (s324 lw1) Lingering Will's own work variables (KH2 FM B_EX420; sora_boss_lw.h). Its own header so HlObj (sora_heartless_core.h)
// carries them in ONE member (HlObj.lw) and other bosses' changes to HlObj do not collide with these. Pure C.
#pragma once
#include <stdint.h>

typedef struct {
    int w16, w20, w24;      // V names: W+16 the btl counter (-1 = first pick), W+20 reaction hits taken, W+24 the phase (0 / 1 hard / 2 super hard)
    int mode[3];            // V W160 / W164 / W168: the weapon mode of each phase (0 SWORD & KNUCKLE, 1 BAZOOKA & BOW, 2 ROD, 3 WAVE_RIDER)
    int w192, w196;         // V: OBJ_ATTACK sets W192 when atkp 1943 (the knuckle's jab) hits the player, W196 for 1944
    int ph;                 // its act's phase (own, so the core's o->ph users stay untouched)
    float t, t0;            // a timer (highspeed_move: random_range(min, max) frames; idle_wait: its wait) / its start value
    float sp;               // highspeed_move's speed (cm / frame), atk_whip's stop flag (1 = was within W+48 once)
    float ang, sign;        // highspeed_move's angle (deg) and its random sign
    int hs;                 // the highspeed_move variant (row of HL_LW_HS)
    float vel[3];           // move_jump: the hop's per-frame velocity (cm / frame; y = up)
    float g;                // move_jump: its gravity (V obj_hop: 2 h / T^2)
    int homing;             // atk_sword: the vertical homing is on (V s48)
    int ev;                 // HLW_* events for the glue's log (the glue clears them)
    int standin;            // the weapon mode the last brain stood in for (-1 none), for the log
    int stop_why;           // highspeed_move: why it ended (1 near, 2 far, 3 time, 4 motion)
    float rv_lim_was;       // (log) the karma limit before the last change
    // ---- (s325 lw2) SUPER_HARD (sora_boss_lw2.h; only when sh = 1: the key lwsh at his spawn)
    int sh;                 // 1 = his SUPER_HARD is built for him (btl_super_hard / rvg_super_hard / the revenge's L38280, atk_super_sword,
                            // atk_knuckle_combo); 0 = stage 1 exactly (SWORD & KNUCKLE stands in)
    int w180;               // V W180 "SUPER_HARD_LEVEL": rises only in atk_rod_attack / atk_rod_magic's end callbacks (L17142 / L17342)
    int w200, w204, w208;   // V: OBJ_ATTACK L4423..L4518: 1994 / 2017 landed -> W200, 2016 -> W204, 1999 / 2018 -> W208 (217's chases)
    int w228, w232, w236;   // V: rod attack / rod magic used (L17142 / L17342), the super sword "call reserve" (L36080)
    int ss;                 // atk_super_sword's step (HLSS_*), 0 = not in it
    int ss_reach;           // V s60: 1 = 215's dash did NOT get within 400 cm (-> 216 + the first warp)
    float ss_t;             // a countdown (215's 60 frames)
    int ss_home;            // V s68: 219 / 220 / 224 still home at Sora (0 once within 100 cm)
    int warp;               // a warp: 0 none, 1 out (fading, no hits), 2 waiting for the motion's end, 3 the extra wait
    int warp_next;          // the step after the warp (HLSS_*; -1 = the knuckle combo's next knuckle)
    float warp_wait;        // V L1748's extra wait after the motion's end (8 frames; the knuckle combo's 14)
    int warp_kind;          // the pick: 0 air (bg_get_random_pos_air), 1 ground (bg_get_random_pos)
    float warp_r, warp_h;   // its radius (r0 = r1) and height arg (KH2's, y down: -100 = 100 cm BELOW Sora, 450 = 450 above)
    int warp_fb;            // the last pick found no clear sector: KH2's fallback (the centre itself)
    float warp_at[3];       // the last pick (log)
    int kc_n;               // atk_knuckle_combo: combo knuckles left (V random_get(100): < 25 -> 1, < 75 -> 2, else 3), then one plain
    int kc_plain;           // 1 = this knuckle is the last, plain one (combo 0)
    int nb;                 // the last NOT BUILT act skipped (HLA_*), for the log
    int fx[8], nfx;         // effects his script asked for (PAX element ids: 36 / 37 warp, 84..89 sword, 96 floor), for the log (not drawn)
    int ev2;                // HLW2_* events for the glue's log
    // ---- (s325 lw3) his KH2 effects + sounds (sora_boss_lw3_glue.h; only when fxon = 1: the key lwfx at his spawn)
    int fxon;               // 1 = his mset / script effects and sounds play; 0 = silent, no effects (as before lw3)
    int fxk[8], nfxk;       // effects his script ends this tick (PAX element ids: 84..89 at 224's trigger), for the glue
    // ---- (s325 lw4) his ROD weapon mode (sora_boss_lw4.h; only when rod = 1: the key lwrod at his spawn)
    int rod;                // 1 = ROD is built for him (its brains, atk_rod_attack / atk_rod_magic, highspeed_move4 / 5); 0 = as before
                            // (SWORD & KNUCKLE stands in for a ROD phase, the rod acts are skipped in one frame)
    int w216, w220;         // V: the last rod act was atk_rod_attack (W216 1, W220 0, L16792) / atk_rod_magic (W216 0, W220 1, L17207)
    int w244;               // V: "a revenge's rod act": rvg L35015 / revenge L37678 set it, so the act warps first in the hard phase too;
                            // btl L32066, rvg L35015 and the acts' end callbacks clear it
    int lock;               // V L4663 = KH2's globals W12 (Attack locked) || W16 (Magic locked): the command lock is NOT BUILT (lw1's
                            // stage 7), so this stays 0 in the game; the locked brains are built and only a host test sets it
                            // (s327 lwlock: a lwlock-1 one sets it at a lock and clears it at the unlock, sora_boss_lw5.h: = w12 || wg16)
    int rod_act;            // the rod act running (HLA_LW_NB_ROD_ATK / _MAGIC; 0 none) whose end callback (L17142 / L17342) is still due
    int rod_done;           // the rod act whose end callback ran last (for the log: a lab line / another act can cut one off)
    int rod_hit;            // its 800 cm attack (atkp 2050 / 2051) reached Sora during this act (log: the lock it would start)
    int ev4;                // HLW4_* events for the glue's log (the glue clears them)
    // ---- (s327 lwlock) the command lock (sora_boss_lw5.h; only when lk = 1: the key lwlock at his spawn)
    int lk;                 // 1 = a rod hit on Sora locks her commands (lw1's stage 7); 0 = as before (logged NOT BUILT, lock stays 0)
    int w12, wg16;          // V KH2's globals W12 (Attack locked, L4680) / W16 (Magic locked, L5856); lock = W12 || W16 (L4663)
    int g1, g1_max;         // V his gauge 1 (sheet HP index 1): refilled to its max at a lock (L4723); hits go to it while locked
    int lk_n;               // locks so far (log)
    int lk_prz;             // the przt rows this tick's events scatter: bit r = row 195 + r (the glue drops their orbs + clears it)
    int lk_orbs;            // V his two lock orbs (effect 32 Attack / 33 Magic) still out: bit k = orb k (L5057: orb 1 goes at half)
    int ev5;                // HLW5_* events for the glue (the glue clears them)
} HlLwVars;
