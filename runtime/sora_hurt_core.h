// Sora in TotK (Tears of the Keyblade), s322 hurtdef: the pure part of the exe's KH2 Defense on Link's incoming damage
// (runtime/sora_hit_win.c hurt_scale), shared with its host test (tools/sora/driver/hurtdef_test.c). Legend of Kairi's
// exe does the same in BotW's player addDamage hook (sw-a41 runtime/linkpos.c hurt_scale + linkpos_hurt_scale_set):
// the damage x pct %, rounded UP, at least 1; falls are never scaled; pct 100 = the hit as it is.
// Link's Life component lc right before his Life update (main+0x4400b0): sum = lc+0x1a8 (the calc's attack-hit sum),
// sum2 = lc+0x1230 (the damage the step main+0x300a30 adds for a non-attack record), bits = lc+0x122c (bit 1 << that
// record's type). TotK's fall damage = record type 4 (bit HS_FALL_BITS, MEASURED s322 nofall n1).
#pragma once
#include <stdint.h>

#define HS_FALL_BITS 0x10u
// (LoK linkpos_hurt_scale_set) the factor the driver may set: 0..1000 %
static inline int hs_clamp_pct(int pct) { return pct < 0 ? 0 : pct > 1000 ? 1000 : pct; }
// (LoK hurt_scale) one pending damage x pct %, rounded up, at least 1; damage <= 0 or pct 100 = unchanged
static inline int32_t hs_scale(int32_t dmg, int pct) {
    if (pct == 100 || dmg <= 0) return dmg;
    int32_t d = (int32_t)(((int64_t)dmg * pct + 99) / 100);
    return d < 1 ? 1 : d;
}
// the scaled pair: the attack sum always; the non-attack sum only when no fall type is in it (LoK: a fall is never
// scaled; a fall mixed with another type in one update is left whole, GUESS-safe). Returns 1 when anything changed.
static inline int hs_apply(int32_t sum, int32_t sum2, uint32_t bits, int pct, int32_t *out, int32_t *out2) {
    *out = hs_scale(sum, pct);
    *out2 = (bits & HS_FALL_BITS) ? sum2 : hs_scale(sum2, pct);
    return *out != sum || *out2 != sum2;
}
