// Sora in TotK (Tears of the Keyblade), s322 cust: LoK's Type 0 combo abilities (gap audit / abilfx report "Decisions"
// item 2): Counterguard, Retaliating Slash, Upper Slash, Horizontal Slash, Finishing Leap. Included once by sora_totk.c
// after sora_totk_cust.h (it uses the combo's hooks g_t0_*, the guard's GU / g_guard_btn, the hurt reaction's HU, the
// targets g_tg / g_ntg, berserk_on). Game thread only.
//
// Ported by copy from LoK D:/SoraBotW/src/sw-a41 runtime/sora.c (same names): t0_entry (:4219), t0_retal_win (:4224),
// t0_reaction (:4229), t0_square (:4236), t0_near (:4240), t0_sq_pick (:4251), t0_override (:4263), t0_square_fires
// (:4290) and their two uses in sora_mod_frame_body's attack press (:9379-9382 the Square press, :9446 / :9455 the pick).
// KH2's ptya Type 0 entries are never marked by the Type 1/2/3 passes: KH2 fires them from conditions. KH2 data
// (sora_params.h kh_ptya = 00battle ptya set 1, VERIFIED bake): id 39 Counterguard A317 (motion 171), id 40 Retaliating
// Slash A344 (172), id 12 Upper Slash A310 (161), id 38 Horizontal Slash A342 (193), id 37 Finishing Leap A316 (167).
// Each plays only through the abilities' ptya rule (cbc_ability_ok = LoK ptya_ability_ok: base Sora, equipped, motion
// + hit windows baked). LoK's conditions (GUESS in LoK too, recon/S106_HELPER_COMBOABIL2.md; the button glyphs VERIFIED
// from sys.bar in LoK s288):
//   Counterguard      Attack while the Guard's block motion (42) plays after a real block (LoK g_gparry_reg is always
//                     false with LoK's defaults gparrymelee 1; Tears has no parry tiers: every block)
//   Retaliating Slash Square (t0sq) in the knock-back window: a hurt reaction plays motion 14..19 (air flinch, blow,
//                     blow landing) and Link is not rag-dolling. TotK side (GUESS): Tears reads no ragdoll, so "not
//                     rag-dolling" = not the blow's held loop while Link is down (HU.blow && !HU.landing)
//   Upper Slash       Square on a non-finisher step of the ground combo, nearest target within 180 cm (surface)
//   Horizontal Slash  Square on a non-finisher step of the air combo, nearest target within 260 cm
//   Finishing Leap    Square on the ground combo's finisher step, nearest target within 650 cm
//   t0sq off (TOTK_SORA_T0_SQUARE=0, LoK "set t0sq 0" = the s106 rules): Retaliating on Attack, Upper / Horizontal Slash
//   on the 2nd hit of a plain swing (180 / 260 cm), Finishing Leap = the plain ground finisher (ptya id 3) at 120..650 cm.
// Square = the guard button (sora_totk_guard.h g_guard_btn: B under the KH2 layout = KH2's Square). A Square press is the
// Type 0 press only when one would really fire (LoK t0_square_fires, a dry run of the pick); then it is taken out of
// this update's presses (no Guard / Dodge Roll / Glide), else Square stays Square. While Sora could use Square for one
// (a combo plays, or the knock-back window, an equipped Type 0 ability) it is blocked from Link (runtime/sora_input.h
// RULE: a button is Sora's for as long as he could use it). Berserk Charge on = none of them (LoK).
// TotK side gates (GUESS): a reaction starts in the Guard's / the hurt reaction's own frames (LoK: no combo gate for
// them) while Link is on the ground or in a jump / fall and not busy with his own things (verb_busy); the Square picks
// go through the combo's own press gate (swing_ok, not in a hurt / guard / roll's non-free frames).
//
// Settings (sora_totk_cfg: env, else totk.ini without TOTK_): TOTK_SORA_T0=0|1 (default T0_DEFAULT; 0 = no hook: the
// combo exactly as before), TOTK_SORA_T0_SQUARE=0|1 (default 1 = LoK's t0sq), TOTK_SORA_T0_LOG=0 (no per-press lines).
#pragma once
#include <stdbool.h>
#include <stdint.h>

#ifndef T0_DEFAULT
#define T0_DEFAULT 1
#endif
enum { T0_ID_UPPER = 12, T0_ID_LEAP = 37, T0_ID_HSLASH = 38, T0_ID_COUNTER = 39, T0_ID_RETAL = 40 };

static int g_t0 = -1, g_t0sq = 1, g_t0log = 1;
static unsigned g_t0_n[5], g_t0_sq_n, g_t0_sq_no;
static uint64_t (*g_t0_prev_extra)(void);

static const KhPtya *t0_entry(int id) {
    if (g_t0 <= 0 || PTYA != kh_ptya) return NULL;
    int i = cbc_index(PTYA, NPTYA, id);
    return i >= 0 && cbc_ability_ok(&PTYA[i]) ? &PTYA[i] : NULL;
}
static bool t0_retal_win(void) {   // getting up from a knock-back with no ragdoll left (Retaliating Slash's window)
    return HU.on && S.motion >= MOT_AIR_FLINCH_FRONT && S.motion <= MOT_BLOW_BACK + 1 && (!HU.blow || HU.landing);
}
// a press while Guard's block plays (Counterguard, id 39: Attack) / in Retaliating's window (id 40: Square with t0sq;
// sq = the press came from Square)
static const KhPtya *t0_reaction(bool sq) {
    if (g_t0 <= 0 || PTYA != kh_ptya) return NULL;
    if (!sq && GU.on && S.motion == MOT_GUARD_REFLECT) return t0_entry(T0_ID_COUNTER);   // (LoK: only after a real block; !g_gparry_reg)
    if (sq == (g_t0sq != 0) && t0_retal_win()) return t0_entry(T0_ID_RETAL);
    return NULL;
}
// (t0sq) this update's Square press may be a Type 0 ability's
static bool t0_square(void) {
    if (g_t0 <= 0 || !g_t0sq || PTYA != kh_ptya || berserk_on()) return false;
    return A.special == SP_ATTACK || (t0_retal_win() && t0_entry(T0_ID_RETAL));
}
static float t0_near(void) {   // surface distance of the nearest target (cm), -1 = none
    float best = -1;
    for (int i = 0; i < g_ntg; i++) {
        float d = g_tg[i].hd - g_tg[i].radius;
        if (d < 0) d = 0;
        if (best < 0 || d < best) best = d;
    }
    return best;
}
// (t0sq) Square's pick over combo pick e (d = t0_near): Upper / Horizontal Slash on a non-finisher step, Finishing Leap on
// the ground finisher step, NULL = none
static const KhPtya *t0_sq_pick(const KhPtya *e, bool air, float d) {
    bool fin = (e->flag & PTYA_FINISHER) || e->id == 3;
    if (!air && !fin && d >= 0 && d < 180) return t0_entry(T0_ID_UPPER);
    if (air && !fin && d >= 0 && d < 260) return t0_entry(T0_ID_HSLASH);
    if (!air && fin && d >= 0 && d < 650) return t0_entry(T0_ID_LEAP);
    return NULL;
}
static void t0_count(const KhPtya *o) {
    int k = o->id == T0_ID_COUNTER ? 0 : o->id == T0_ID_RETAL ? 1 : o->id == T0_ID_UPPER ? 2 : o->id == T0_ID_HSLASH ? 3 : 4;
    g_t0_n[k]++;
}
static const char *t0_name(int id) {
    return id == T0_ID_COUNTER ? "Counterguard" : id == T0_ID_RETAL ? "Retaliating Slash" : id == T0_ID_UPPER ? "Upper Slash"
         : id == T0_ID_HSLASH ? "Horizontal Slash" : id == T0_ID_LEAP ? "Finishing Leap" : "?";
}
// (combo.h g_t0_override) LoK t0_override: with Square (sq) in place of any pick; a plain Attack press keeps the pick
// (t0sq on) or gets the s106 GUESS rules (t0sq off)
static const KhPtya *t0_override(const KhPtya *e, bool air, bool sq) {
    if (!e || g_t0 <= 0 || PTYA != kh_ptya || berserk_on()) return sq ? NULL : e;
    if (g_t0sq && !sq) return e;
    float d = t0_near();
    const KhPtya *o = NULL;
    bool plain = e->ability == 0 && (air || e->jump <= 0) && e->id != 1;   // (LoK review: only over a plain swing)
    if (sq) {   // (LoK t0sq test 2: Square takes ANY step the combo would play next, whatever the pick)
        bool fin = (e->flag & PTYA_FINISHER) || e->id == 3;
        o = t0_sq_pick(e, air, d);
        if (o) t0_count(o), LOG("[combo] Type 0 %s: Square: ptya id %d -> %d (motion %d -> %d, A%d, hit %d, nearest target %.0f cm), world %.2f s",
                                t0_name(o->id), e->id, o->id, e->motion, o->motion, atk_name(o->motion), A.d74, d, sora_totk_world_s());
        else if (g_t0log) LOG("[combo] Square: no Type 0 ability here (ptya id %d, %s %s, hit %d, nearest target %.0f cm)", e->id,
                              air ? "air" : "ground", fin ? "finisher step" : "combo step", A.d74, d);
        return o;
    }
    if (!plain) return e;
    if (!air && !(e->flag & PTYA_FINISHER) && A.d74 == 2 && d >= 0 && d < 180) o = t0_entry(T0_ID_UPPER);
    else if (air && !(e->flag & PTYA_FINISHER) && A.d74 == 2 && d >= 0 && d < 260) o = t0_entry(T0_ID_HSLASH);
    else if (!air && e->id == 3 && d >= 120 && d < 650) o = t0_entry(T0_ID_LEAP);
    if (o) t0_count(o), LOG("[combo] Type 0 %s: override ptya id %d -> %d (motion %d -> %d, A%d, hit %d, nearest target %.0f cm) GUESS rule",
                            t0_name(o->id), e->id, o->id, e->motion, o->motion, atk_name(o->motion), A.d74, d);
    return o ? o : e;
}
// (combo.h g_t0_reaction) the reaction for this press + the TotK gate: Link on the ground / in a jump or fall and not busy
static const KhPtya *t0_react(bool sq, int verb) {
    int ph = verb_phase(verb);
    if (!(ph == PH_GROUND || ph == PH_JUMP || ph == PH_FALL) || verb_busy(verb) || S.hold || roll_owns() || (g_swing_veto && g_swing_veto())) return NULL;
    const KhPtya *e = t0_reaction(sq);
    if (e && mot_of(e->motion)) {
        t0_count(e);
        LOG("[combo] Type 0 %s: %s in %s (motion %d clock %.1f) -> ptya id %d (motion %d, A%d), world %.2f s", t0_name(e->id),
            sq ? "Square" : "Attack", e->id == T0_ID_COUNTER ? "the Guard's block" : "the knock-back window", S.motion, S.clock, e->id,
            e->motion, atk_name(e->motion), sora_totk_world_s());
    }
    return e;
}
// LoK t0_square_fires: would this Square press really fire a Type 0 ability? A dry run of the attack press (aironce,
// t0_reaction, combo_gate + the pick + Square's pick, mot_of) with d74 / d75 / hit put back
static bool t0_square_fires(int verb, uint32_t bits, bool is_free, bool air) {
    bool new_combo = A.special != SP_ATTACK, cont = A.hit || g_combo_master || (g_combo_master_hook && g_combo_master_hook());
    bool restart = !new_combo && !((bits & (RB_ALLOW_FINISHER | RB_ALLOW_COMBO)) && cont);
    if (air && (new_combo || restart) && A.air_done) return false;   // (aironce)
    int ph = verb_phase(verb);
    const KhPtya *e = (ph == PH_GROUND || ph == PH_JUMP || ph == PH_FALL) && !verb_busy(verb) ? t0_reaction(true) : NULL;
    if (!e && !berserk_on() && swing_ok(verb) && !S.hold && !hurt_owns() && !guard_owns() && !roll_owns() && !(g_swing_veto && g_swing_veto())) {
        int d74 = A.d74, d75 = A.d75, tlog = g_tgt_log;
        bool hit = A.hit;
        if (combo_gate(bits, is_free)) {
            g_tgt_log = 0;   // (the dry run's pick is not a swing: no target line)
            const KhPtya *pick = g_ptya_select(bits, air);
            g_tgt_log = tlog;
            if (pick) e = t0_sq_pick(pick, air, t0_near());
        }
        A.d74 = d74, A.d75 = d75, A.hit = hit;
    }
    return e && mot_of(e->motion);
}
// (combo.h g_t0_square) LoK sora.c:9379: Square (and not Attack) pressed and t0_square, and one would fire: Square is
// taken out of this update's presses (the combo makes it the attack press)
static bool t0_sq_press(int verb, uint32_t bits, bool is_free, bool air) {
    if (!g_pad_ok || !(g_pad.pressed & g_guard_btn) || (g_pad.pressed & PAD_Y) || !t0_square()) return false;
    if (!t0_square_fires(verb, bits, is_free, air)) {
        g_t0_sq_no++;
        if (g_t0log) LOG("[combo] Square press: no Type 0 ability would fire (motion %d clock %.1f): Square stays Square", S.motion, S.clock);
        return false;
    }
    g_pad.pressed &= ~g_guard_btn;
    g_t0_sq_n++;
    if (g_t0log) LOG("[combo] Square press: Type 0 ability try (motion %d clock %.1f)", S.motion, S.clock);
    return true;
}
// Square is Sora's while he could use it for one (a combo plays / the knock-back window with an equipped one)
static bool t0_any_sq(void) {
    return t0_entry(T0_ID_UPPER) || t0_entry(T0_ID_HSLASH) || t0_entry(T0_ID_LEAP) || t0_entry(T0_ID_RETAL);
}
static uint64_t t0_block_extra(void) {
    uint64_t m = g_t0_prev_extra ? g_t0_prev_extra() : 0;
    if (g_t0 > 0 && g_t0sq && t0_square() && t0_any_sq()) m |= g_guard_btn;
    return m;
}

static void t0_init(void) {
    const char *e;
    g_t0 = T0_DEFAULT;
    if ((e = sora_totk_cfg("TOTK_SORA_T0")) && *e) g_t0 = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_T0_SQUARE")) && *e) g_t0sq = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_T0_LOG")) && *e) g_t0log = *e != '0';
    if (g_t0 <= 0) { LOG("t0 off (TOTK_SORA_T0=1 = KH2's Type 0 combo abilities)"); return; }
    if (!g_combo_on || !abt_on()) { LOG("t0: off (%s)", !g_combo_on ? "the combo is off" : "the abilities are off: no Type 0 ability can be equipped"); g_t0 = 0; return; }
    g_t0_square = t0_sq_press, g_t0_reaction = t0_react, g_t0_override = t0_override;
    g_t0_prev_extra = g_combo_block_extra, g_combo_block_extra = t0_block_extra;
    char b[200] = "";
    static const int ids[] = {T0_ID_COUNTER, T0_ID_RETAL, T0_ID_UPPER, T0_ID_HSLASH, T0_ID_LEAP};
    for (int k = 0; k < 5; k++) {
        int i = cbc_index(PTYA, NPTYA, ids[k]);
        const Mot *m = i >= 0 ? mot_of(PTYA[i].motion) : NULL;
        snprintf(b + strlen(b), sizeof b - strlen(b), "%s%s A%d %s", k ? ", " : "", t0_name(ids[k]), i >= 0 ? atk_name(PTYA[i].motion) : 0,
                 m && hit_slot(m->slot) ? "baked" : "NOT baked");
    }
    LOG("t0 ON: KH2's Type 0 combo abilities (LoK t0 1, t0sq %d: Retaliating / Upper / Horizontal Slash, Finishing Leap on %s, "
        "Counterguard on Attack in the Guard's block); %s", g_t0sq, g_t0sq ? "Square" : "Attack", b);
}
static void t0_unload(void) {
    if (g_t0 > 0 && (g_t0_n[0] | g_t0_n[1] | g_t0_n[2] | g_t0_n[3] | g_t0_n[4] | g_t0_sq_n | g_t0_sq_no))
        LOG("t0: Counterguard %u, Retaliating Slash %u, Upper Slash %u, Horizontal Slash %u, Finishing Leap %u; Square presses taken %u, "
            "left to Square %u", g_t0_n[0], g_t0_n[1], g_t0_n[2], g_t0_n[3], g_t0_n[4], g_t0_sq_n, g_t0_sq_no);
}
