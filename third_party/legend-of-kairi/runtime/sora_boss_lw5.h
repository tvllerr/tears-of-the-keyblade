// (s327 lwlock) KH2 Final Mix's Lingering Will (obj B_EX420), his COMMAND LOCK (lw1's stage 7). Pure C, included by sora_boss_lw.h after
// sora_boss_lw4.h. ONLY for a Lingering Will made while the live key `lwlock` is 1 (o->lw.lk, copied at his spawn); lwlock 0 (default) =
// exactly as before (lw4: his rod hit on Sora is logged "NOT BUILT", o->lw.lock stays 0). Only a ROD phase starts it (key lwrod: the rod
// acts are the only atkp 2050 / 2051 windows), so lwlock needs lwrod for a lock to happen in the game.
//
// Built (V = verified, G = GUESS, named on each line; sources: KH2Extract B_EX420 bdx = sb/s324/bossrecon/B_EX420.rb.bdscript / .lite.txt
// (the L numbers), his mdlx ModelCollision (boss1/tools/coll.py), 00battle.bin enmp / przt (heartless0/battle.py), KH2 FM exe by Ghidra
// headless on a copy in sb/s327/lwlock/gh):
//   - OBJ_ATTACK (V L4593): only while NOT locked (L4663 = W12 || W16 == 0), a hit of his on the player: atkp 2050 (atk_rod_attack) ->
//     L4680, 2051 (atk_rod_magic) -> L5856. So the two locks never stack.
//   - the lock (V L4680 / L5856): mission_information(21627) "Some commands have been locked. Something must be done." (dc.bar), W12 = 1
//     (Attack) / W16 = 1 (Magic), L4723: obj_add_hp(obj, sheet_max_hp(sheet, 1), 1, 0) = gauge 1 full, reset_collision 23 +
//     disable_collision 22, the orb thread (L4772: effect 32 x 2 for Attack / 33 x 2 for Magic); command_disable_group(1 | 2); the lock
//     thread L5760 / L6748: effect 30 (Attack) / 31 (Magic) bound to the player until the flag clears, then command_enable_group(0),
//     that effect's loop end and effect 35 on the player. The glue (sora_boss_lw5_glue.h) does the player side: the menu, text, effects.
//   - gauge 1 (V): enmp 244 health[1] = 50 (HL_LW_G1_PCT); KH2 FM exe re:0x3C2240 makes every sheet gauge i = ceil(health[i] x lvpm hp_mul
//     / 100) (gauge 0 = his HP, 1878). sheet_max_hp re:0x431070 / sheet_hp re:0x431030 read gauge i's 12-byte row.
//   - collisions 22 / 23 (V mdlx): g23 = g22's four HIT spheres + its TARGET with "parts 1" (g22's are parts 0) -> while locked every hit on
//     his body goes to gauge 1, his HP stays (G: parts = the sheet gauge index; supported by OBJ_DAMAGE testing sheet_hp(sheet, 1) right
//     after the hit, and by enemy_add_damage re:0x431D90 being an empty function on PC: the engine itself took the HP). The damage is
//     the normal one (V re:0x3C2240: the Max / Min caps are per 10000 of gauge 0's max, whichever gauge a hit goes to).
//   - OBJ_DAMAGE while locked (V L6854): a reaction hit -> obj_scatter_prize(196 when W+216 (his last rod act was atk_rod_attack), else
//     195), W+20 + 1, mode_revenge_boss; then gauge 1 at 0 -> obj_scatter_prize(197 when W+220 (atk_rod_magic), else 198), W+16 = 0,
//     W+20 = 0, W176 = HP (the damage-rate thread: not built, as before), L7421: mission_information(21628) "All commands have been
//     unlocked." for each flag set, W12 / W16 = 0, reset_collision 22 + disable_collision 23. The phase tests (alg_hard / super_hard)
//     are skipped while locked (his HP does not move).
//   - the orbs (V L4937 / L5057): two of effect 32 / 33; each frame while locked orb k ends when sheet_max_hp(1) x k / 2 >= gauge 1
//     (orb 1 at half, orb 0 at empty); L5706 ends both when the thread ends.
//   - przt (V 00battle.bin, HlKind.prize order): 195 = 1 small HP, 196 = 2 small MP, 197 = 10 big HP, 198 = 10 big MP.
// G: "busy" (an act of priority > 100 or battle_start is not replaced by the reaction's mode_revenge_boss) = lw1's rule, as hl_lw_damage.
// G: a blocked rod hit (Guard / Reflect) does not lock (LoK's landed callback runs only for a hit that reached Sora, as lw4's).
#pragma once

static int g_hl_lw_lock = 0;  // the key lwlock (the glue sets it): copied into o->lw.lk at his spawn

enum {  // o->lw.ev5 (the glue logs + clears them)
    HLW5_LOCK = 1, HLW5_UNLOCK = 2, HLW5_G1 = 4, HLW5_REACT = 8, HLW5_ORB = 16, HLW5_EMPTY = 32,
};
// V 00battle.bin enmp 244 health[1] (% of lvpm hp_mul): gauge 1's max (KH2 FM exe re:0x3C2240)
HL_TAB int HL_LW_G1_PCT[1] = HLD(50);
// V 00battle.bin przt 195..198, HlKind.prize order (0 small / 1 big HP, 2 big / 3 medium / 4 small munny, 5 small / 6 big MP, 7 / 8 drive)
HL_TAB uint8_t HL_LW_LOCK_PRZT[4][9] = {HLD(1, 0, 0, 0, 0, 0, 0, 0, 0), HLD(0, 0, 0, 0, 0, 2, 0, 0, 0), HLD(0, 10, 0, 0, 0, 0, 0, 0, 0),
                                       HLD(0, 0, 0, 0, 0, 0, 10, 0, 0)};
#define HL_LW5_PRZT0 195  // the first row of HL_LW_LOCK_PRZT

static inline bool hl_lw5_locked(const HlObj *o) { return o->lw.w12 || o->lw.wg16; }  // V L4663
// KH2's command group bits this Lingering Will holds disabled (V command_disable_group(g) re:0x430230 = mask |= 1 << g): 1 Attack, 2 Magic
static inline unsigned hl_lw5_groups(const HlObj *o) {
    if (!o->used || o->kind != HL_LWILL || !o->lw.lk || o->act == HLA_DEAD) return 0;
    return (o->lw.w12 ? 1u << 1 : 0) | (o->lw.wg16 ? 1u << 2 : 0);
}
// gauge 1's max: ceil(50 x hp_mul / 100) (V); hp_mul = his HP max x 100 / enmp health[0] (exact for hl_hp_of with health >= 100: the
// next hp_mul would add >= 1 HP). G: a boss whose HP was scaled after his spawn (co-op) scales gauge 1 the same way
static int hl_lw5_g1_max(const HlObj *o) {
    int pct = hl_kind(o)->hp_pct;
    if (pct <= 0) return 1;
    int mul = (int)((int64_t)o->hp_max * 100 / pct);
    return hl_hp_of(HL_LW_G1_PCT[0], mul);
}
// V L5057: orb k ends when max x k / 2 >= gauge 1
static void hl_lw5_orbs(HlObj *o) {
    HlLwVars *w = &o->lw;
    for (int k = 0; k < 2; k++)
        if ((w->lk_orbs & (1 << k)) && (w->g1_max * k) / 2 - w->g1 >= 0) w->lk_orbs &= ~(1 << k), w->ev5 |= HLW5_ORB;
}
// V L4680 (magic 0) / L5856 (magic 1), from OBJ_ATTACK L4593 (not locked); true = it locked now
static bool hl_lw5_lock(HlObj *o, bool magic) {
    HlLwVars *w = &o->lw;
    if (!w->lk || hl_lw5_locked(o)) return false;  // V L4593: L4663 == 0 first; L4680 / L5856 test their own flag again
    if (magic) w->wg16 = 1;
    else w->w12 = 1;
    w->lock = 1;  // (lw4's brains read it: V L4663)
    w->g1_max = hl_lw5_g1_max(o), w->g1 = w->g1_max;  // V L4723: obj_add_hp(obj, sheet_max_hp(sheet, 1), 1, 0)
    w->lk_orbs = 3, w->lk_n++;                          // V L4772: the two orbs
    w->ev5 |= HLW5_LOCK;
    return true;
}
// V L7421: each flag set -> 21628, flag 0, collisions 22 on / 23 off (G for the lab line `lw lock off`: the same)
static void hl_lw5_unlock(HlObj *o) {
    HlLwVars *w = &o->lw;
    if (!hl_lw5_locked(o)) return;
    w->w12 = w->wg16 = 0, w->lock = 0, w->lk_orbs = 0;
    w->ev5 |= HLW5_UNLOCK;
}
// the core's hit while locked (sora_heartless_core.h hl_take_hit_ex): the hit goes to gauge 1 (mdlx g23 "parts 1"), his HP stays.
// true = taken here
static bool hl_lw5_absorb(HlObj *o, int dmg) {
    if (!o->used || o->kind != HL_LWILL || !o->lw.lk || !hl_lw5_locked(o)) return false;
    HlLwVars *w = &o->lw;
    w->g1 = w->g1 > dmg ? w->g1 - dmg : 0;
    w->ev5 |= HLW5_G1;
    hl_lw5_orbs(o);
    return true;
}
// OBJ_DAMAGE's locked path (V L6854); true = handled (hl_lw_damage skips its phase tests / revenge)
static bool hl_lw5_damage(HlObj *o, const HlMotIf *mi, int cls, const float tgt[3]) {
    HlLwVars *w = &o->lw;
    if (!w->lk || !hl_lw5_locked(o)) return false;
    bool busy = hl_lw4_prio(o) > 100 || o->act == HLA_DT_BATTLE_START;  // (G: lw1's rule, as hl_lw_damage)
    if (cls > 1) {  // V damage_is_reaction
        w->lk_prz |= 1 << ((w->w216 ? 196 : 195) - HL_LW5_PRZT0);
        w->w20++, w->ev5 |= HLW5_REACT;
        if (!busy) hl_act_clear(o), hl_act_start(o, mi, tgt, HLA_MODE_REVENGE);
    }
    if (w->g1 <= 0) {  // V L6918: sheet_hp(sheet, 1) == 0
        w->lk_prz |= 1 << ((w->w220 ? 197 : 198) - HL_LW5_PRZT0);
        w->w16 = 0, w->w20 = 0;  // V L6960 (W+16 / W+20)
        w->ev5 |= HLW5_EMPTY;
        hl_lw5_unlock(o);
    }
    return true;
}
