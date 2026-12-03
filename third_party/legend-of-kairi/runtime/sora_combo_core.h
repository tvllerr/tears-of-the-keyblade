// sora_combo_core.h (s321 share6): Legend of Kairi's KH2 combo rules, pure (no LOG, no game calls, no globals).
// Shared with Tears of the Keyblade (D:/SoraTotK tools/sora/driver/sora_totk_combo.h compiles this file through
// -I $SORA_BOTW_SRC/runtime; recon/s321/S321_HELPER_SHARE6.md). BotW's glue: sora.c (finisher_ok / combo_over /
// ptya_eligible / ptya_index / ptya_pick / ptya_select / combo_gate / hit_slot_form keep their names as one-line forwards).
//   * HitWin / HitSlot: one slot of the hit bake (sorabake hitbake, sora_hits.bin: attack_hitbox windows + the blade's
//     grip / tip per frame); cbc_hit_slot = the slot's record in a table
//   * cbc_finisher_ok (re:0x3D7780: the air / ground limit, +0x201 / +0x200), cbc_combo_over (re:0x3D7850)
//   * cbc_eligible: a ptya entry may play now (motion, ability, finisher / combo limit, air)
//   * cbc_index / cbc_pick (re:0x402C50: the first marked entry; a repeat of the playing motion -> its Sub)
//   * cbc_select (re:0x4028D0 with no targets and no wall: the Type 3 "always" entries, else the Id 5 / 9 default)
//   * cbc_gate (re:0x3D6CA0): continue (ALLOW_COMBO / ALLOW_FINISHER while the last swing connected or Combo Master),
//     restart from a free frame, or drop
// State comes in by value / pointer (d74 / d75 = KH2 actor +0xD74 / +0xD75: the combo's hit and finisher index; the
// table + its count; the playing motion). Host API: each game defines these before use (static):
//   static int cbc_lim(int which);                 // the combo limits in use: 0 ground, 1 air, 2 finishers (the
//                                                  // form's own + the abilities + the Keyblade's; LoK ab_combo_lim)
//   static bool cbc_ability_ok(const KhPtya *e);   // an ability-gated entry may play (LoK ptya_ability_ok)
//   static bool cbc_no_finisher(void);             // finishers are out (LoK: Berserk Charge during MP Charge)
// They are called only where the old code evaluated them (the limits lazily), so a game's hooks run as often as before.
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include "sora_params.h"  // (KhPtya, PTYA_*, RB_*: sorabake's base Sora numbers; both games already include it)

typedef struct { uint16_t start, end, atkp, group, power, kind; uint8_t reaction, effect, pad[2]; } HitWin;
typedef struct { uint16_t slot, nwin, nseg; const HitWin *win; const float *seg; } HitSlot;

static int cbc_lim(int which);
static bool cbc_ability_ok(const KhPtya *e);
static bool cbc_no_finisher(void);

// a slot's record in a hit-bake table (tab may be NULL: none)
static inline const HitSlot *cbc_hit_slot(const HitSlot *tab, int n, int slot) {
    for (int i = 0; tab && i < n; i++)
        if (tab[i].slot == slot) return &tab[i];
    return NULL;
}

static inline bool cbc_finisher_ok(int d74, uint32_t bits, int offset, bool air) {  // re:0x3D7780
    return (bits & RB_ALLOW_FINISHER) || d74 + offset >= cbc_lim(air ? 1 : 0);
}

static inline bool cbc_combo_over(int d74, int d75, uint32_t bits, bool air) {  // re:0x3D7850
    if (!(bits & RB_ALLOW_FINISHER) && d74 < cbc_lim(air ? 1 : 0)) return false;
    return d75 > 1;
}

static inline bool cbc_eligible(const KhPtya *e, int d74, int d75, uint32_t bits, bool air) {
    if (!e->motion || (e->ability && !cbc_ability_ok(e))) return false;
    if ((e->flag & PTYA_FINISHER) && cbc_no_finisher()) return false;
    if (air != ((e->flag & PTYA_AIR) != 0)) return false;
    return e->flag & PTYA_FINISHER ? cbc_finisher_ok(d74, bits, e->combo_offset, air) : !cbc_combo_over(d74, d75, bits, air);
}

static inline int cbc_index(const KhPtya *tab, int n, int id) {
    for (int i = 0; i < n; i++)
        if (tab[i].id == id) return i;
    return -1;
}

// the first marked entry; a repeat of the playing motion -> its Sub (the first such Sub that exists)
static inline const KhPtya *cbc_pick(const KhPtya *tab, int n, const bool *marks, int motion) {
    const KhPtya *fallback = NULL;
    for (int i = 0; i < n; i++) {
        const KhPtya *e = &tab[i];
        if (!marks[i]) continue;
        if (e->sub == e->id || e->motion != motion) return e;
        if (!fallback && e->sub >= 0 && cbc_index(tab, n, e->sub) >= 0) fallback = &tab[cbc_index(tab, n, e->sub)];
    }
    return fallback;
}

// no targets, no wall: the Type 3 "always" entries, else the default entry (Id 5 ground / 9 air). marks = n bools of
// the caller's (cleared here).
static inline const KhPtya *cbc_select(const KhPtya *tab, int n, bool *marks, int d74, int d75, int motion, uint32_t bits, bool air) {
    memset(marks, 0, (size_t)n * sizeof *marks);
    for (int i = 0; i < n; i++)
        if (tab[i].type == PTYA_ALWAYS && cbc_eligible(&tab[i], d74, d75, bits, air)) marks[i] = true;
    const KhPtya *e = cbc_pick(tab, n, marks, motion);
    if (!e) {
        int d = cbc_index(tab, n, air ? PTYA_ENTRY_AIR : PTYA_ENTRY_GROUND);
        if (d >= 0) marks[d] = true, e = cbc_pick(tab, n, marks, motion);
    }
    return e;
}

// re:0x3D6CA0: cont = the last swing connected or Combo Master (the caller's rule). True = the press plays (d74 / d75
// stepped or restarted, hit cleared); false = dropped (nothing changed).
static inline bool cbc_gate(int *d74, int *d75, bool *hit, bool cont, uint32_t bits, bool free) {
    if ((bits & RB_ALLOW_FINISHER) && cont && *d75 < cbc_lim(2)) (*d74)++, (*d75)++;
    else if ((bits & RB_ALLOW_COMBO) && cont) (*d74)++;
    else if (free) *d74 = *d75 = 1;
    else return false;
    *hit = false;
    return true;
}
