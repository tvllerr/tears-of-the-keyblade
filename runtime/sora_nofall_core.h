// Sora in TotK (Tears of the Keyblade), s322 nofall: the pure decision of the exe's fall-damage drop (runtime/sora_hit_win.c
// nofall_drop), shared with its host test (tools/sora/driver/nofall_test.c). Legend of Kairi drops ALL of BotW's fall
// damage in Sora mode (sw-a41 linkpos.c fall_gather_hook: "KH2 has no fall damage").
// Link's Life component lc right before his Life update (main+0x4400b0): sum = lc+0x1a8 (the calc's attack-hit sum),
// sum2 = lc+0x1230 (the damage the step main+0x300a30 adds for a non-attack record), bits = lc+0x122c (bit 1 << that
// record's type), mask = the type bits the driver calls fall damage (0 = off).
#pragma once
#include <stdint.h>

enum { NF_NONE = 0, NF_DROP = 1, NF_KEEP = 2 };
// NF_NONE: nothing to do (off, or no non-attack damage pending); NF_DROP: all pending damage is fall damage = drop it;
// NF_KEEP: non-attack damage pending that is not only fall damage (another type, or an attack hit in the same update) =
// TotK's (logged)
static inline int nf_decide(int32_t sum, int32_t sum2, uint32_t bits, uint32_t mask) {
    if (!mask || sum2 <= 0) return NF_NONE;
    if (sum > 0 || !bits || (bits & ~mask)) return NF_KEEP;
    return NF_DROP;
}
