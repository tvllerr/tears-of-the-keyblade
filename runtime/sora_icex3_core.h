// Sora in TotK (Tears of the Keyblade), s324 t013c icex3: the pure decision of the exe's ice break for Sora's hits
// (runtime/sora_hit_win.c icex3_mark), shared with its host test (tools/sora/driver/icex3_test.c).
//
// Legend of Kairi: Sora's hits go through BotW's own damage, so BotW breaks a frozen enemy's ice on the next hit and adds
// its own frozen-hit bonus (sw-a41 sora_mgelem.h; the bonus itself GUESS s289 COOPCHECK G3). TotK has the same rule in
// its own code (VERIFIED static, Ghidra TotK 1.4.3, D:/SoraBotW/recon/s324/S324_HELPER_T013C.md):
//   - the frozen update main+0x3004a0 (run by the per-actor calc main+0x2f9910) breaks a frozen condition unit (+0x2c
//     bit 3) that did not freeze this update (+0x28 bit 0 clear) when this update's hit kinds lc+0x240 (1 << AttackType,
//     ORed by addDamage main+0x31dbc0 from info +0x60) & 0x443fe, its ForbidFrozenBreak timer is out (+0x74 <= 0 or
//     +0x78 <= 0) and the hit is not from the actor that froze it (src = +0x44 ? 0 : +0x3c; src 0 or != lc+0x248):
//     event +0x28 |= 2 (FrozenBreak) + its thaw;
//   - the Life update main+0x4400b0 then (main+0x44112c..0x441190; sum = lc+0x1a8 read at main+0x441144) adds (int)(FrozenBreakDamageRate x lc+0x1a8) -
//     lc+0x1a8 through addDamage (info type 0xe, AttackType 11 Ice), FrozenBreakDamageRate = the ConditionParam's
//     (getter main+0x1a88484, field +0x5e0; Enemy_Base 3.0), when any unit of the condition component [lc+0x1908] has
//     event bit 1 this update.
// Sora's hits are added by the exe right before that Life update (the sorahit site), after the frozen update ran and
// after main+0x2f9910 zeroed lc+0x240, so TotK never sees them on the ice (s323 magicelem2 m2_brk4: 1 damage, no bonus).
// The exe sets the FrozenBreak event itself when TotK's own rule says this hit breaks the ice, so the Life update right
// after applies TotK's own x rate; the thaw is TotK's own too (+0x24 bit 5, VERIFIED live s323 magicelem2).
#pragma once
#include <stdint.h>

#define IX_BREAK_KINDS 0x443feu   // the frozen update's hit kinds (main+0x300838: mov #0x43fe; movk #4, lsl 16)

typedef struct {
    uint32_t f24, ev28, st2c;   // unit +0x24 flags, +0x28 events (this update), +0x2c state
    float forbid, forbid_left;  // unit +0x74 ForbidFrozenBreakDuration, +0x78 its countdown
    uint32_t src3c, src44;      // unit +0x3c (the freezer's id), +0x44 (non-zero = no source check)
} IxUnit;

// 1 = this unit's ice breaks on a hit of these kinds (TotK's frozen-update rule) and the exe should mark it now;
// 0 = not frozen, froze this update, already breaking (+0x24 bit 5 / event bit 1), a kind that does not break ice,
// the forbid window still running, or the hit came from the actor that froze it.
static inline int ix_breaks(const IxUnit *u, uint32_t kinds, uint32_t lc248) {
    if (!(u->st2c & 8u) || (u->ev28 & 1u)) return 0;
    if ((u->f24 & 0x20u) || (u->ev28 & 2u)) return 0;
    if (!(kinds & IX_BREAK_KINDS)) return 0;
    if (!(u->forbid <= 0.0f || u->forbid_left <= 0.0f)) return 0;
    uint32_t src = u->src44 ? 0 : u->src3c;
    return src == 0 || src != lc248;
}
// TotK's own extra damage for a pending sum (the Life update's formula, for the log / test): (int)(rate x sum) - sum
static inline int32_t ix_extra(float rate, int32_t sum) { return (int32_t)(rate * (float)sum) - sum; }
