// PINNED (s321 share6) pre-share tools/sora/driver/sora_totk_combo.h (sora-totk 9961521) lines 120-161, 166-174, 180-181, 222-226,
// byte for byte: the combo rules before LoK's runtime/sora_combo_core.h. The differential oracle of combo_test.c. NEVER EDIT.
// ---- sora_totk_combo.h 120-161
static bool finisher_ok(uint32_t bits, int offset, bool air) {   // re:0x3D7780: the air / ground limit (+0x201 / +0x200)
    return (bits & RB_ALLOW_FINISHER) || A.d74 + offset >= (air ? F_COMBO_AIR : F_COMBO_GROUND);
}
static bool combo_over(uint32_t bits, bool air) {   // re:0x3D7850
    if (!(bits & RB_ALLOW_FINISHER) && A.d74 < (air ? F_COMBO_AIR : F_COMBO_GROUND)) return false;
    return A.d75 > 1;
}
// (TotK: no abilities equipped = every ability-gated entry is out, as sora.c ptya_ability_ok with none on; s320 menuc:
// g_ptya_ab_hook = the equipped ability's entry, its motion + hit windows baked)
static bool ptya_eligible(const KhPtya *e, uint32_t bits, bool air) {
    if (!e->motion || (e->ability && !(g_ptya == kh_ptya && g_ptya_ab_hook && g_ptya_ab_hook(e)))) return false;   // (LoK ptya_ability_ok: base Sora only, none in a form)
    if (air != ((e->flag & PTYA_AIR) != 0)) return false;
    return e->flag & PTYA_FINISHER ? finisher_ok(bits, e->combo_offset, air) : !combo_over(bits, air);
}
static int ptya_index(int id) {
    for (int i = 0; i < NPTYA; i++)
        if (PTYA[i].id == id) return i;
    return -1;
}
static const KhPtya *ptya_pick(const bool *marks) {   // the first marked entry; a repeat of the playing motion -> Sub
    const KhPtya *fallback = NULL;
    for (int i = 0; i < NPTYA; i++) {
        const KhPtya *e = &PTYA[i];
        if (!marks[i]) continue;
        if (e->sub == e->id || e->motion != S.motion) return e;
        if (!fallback && e->sub >= 0 && ptya_index(e->sub) >= 0) fallback = &PTYA[ptya_index(e->sub)];
    }
    return fallback;
}
// sora.c ptya_select_t with no targets and no wall: the Type 3 "always" entries, else the default entry
static const KhPtya *ptya_select(uint32_t bits, bool air) {
    bool marks[PTYA_MAX];
    memset(marks, 0, sizeof marks);
    for (int i = 0; i < NPTYA; i++)
        if (PTYA[i].type == PTYA_ALWAYS && ptya_eligible(&PTYA[i], bits, air)) marks[i] = true;
    const KhPtya *e = ptya_pick(marks);
    if (!e) {
        int d = ptya_index(air ? PTYA_ENTRY_AIR : PTYA_ENTRY_GROUND);
        if (d >= 0) marks[d] = true, e = ptya_pick(marks);
    }
    return e;
}
// ---- sora_totk_combo.h 166-174
static bool combo_gate(uint32_t bits, bool free) {   // re:0x3D6CA0: continue, restart from a free frame, or drop
    bool cont = A.hit || g_combo_master || (g_combo_master_hook && g_combo_master_hook());
    if ((bits & RB_ALLOW_FINISHER) && cont && A.d75 < F_COMBO_FINISHERS) A.d74++, A.d75++;
    else if ((bits & RB_ALLOW_COMBO) && cont) A.d74++;
    else if (free) A.d74 = A.d75 = 1;
    else return false;
    A.hit = false;
    return true;
}
// ---- sora_totk_combo.h 180-181
typedef struct { uint16_t start, end, atkp, group, power, kind; uint8_t reaction, effect, pad[2]; } HitWin;
typedef struct { uint16_t slot, nwin, nseg; const HitWin *win; const float *seg; } HitSlot;
// ---- sora_totk_combo.h 222-226
static const HitSlot *hit_slot(int slot) {
    for (int i = 0; i < g_nhslots; i++)
        if (g_hslots[i].slot == slot) return &g_hslots[i];
    return NULL;
}
