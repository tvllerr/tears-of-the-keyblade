// Sora in TotK (Tears of the Keyblade), s322 aircombo: Legend of Kairi's air combo on the KH2 movement servo. Included
// once by sora_totk.c after sora_totk_mickey.h (it reads the combo, the targets, the servo, magic, the glide, the air
// hold and Mickey). User s322: air combos "feel a little off" in Tears; they must work exactly like LoK.
//
// The pick rules were already LoK's own (runtime/sora_combo_core.h + sora_target_core.h). What Tears lacked, each from
// sw-a41 runtime/sora.c (line numbers of sw-a41 @ the s322 tree):
//   1. the JUMP START of every entry with Jump > 0 (attack_start_t, sora.c:3065-3112, re:0x3D78D0 -> ACTION vtable
//      +0x18 re:0x3CBB00): each air swing starts a new KH2 jump arc from where Sora is (h = the entry's Jump, or the
//      block target's height above his part centre clamped JumpMin..JumpMax (+ the body's JumpHeight for PTYA_JUMP_HIGH),
//      apex sqrt(2h / G)), the horizontal velocity = the line to the target x clamp((dist - radii + DistAdjust) / apex,
//      SpeedMin, SpeedMax) (no target: the facing x SpeedMax), no take-off, no short hop. This is KH2's only "hang"
//      (recon/S32_HELPER_K_AIRCOMBAT.md 1.4: A330-A333 have no no_gravity range; h 21 / 17 / 21 cm, ~10 KH frames up).
//      Before: Tears' air swings had no jump start at all, Sora fell through the combo (sora_totk_combo.h:26).
//   2. the ground -> air entries (ptya id 0 A331, A340 / A345 with their abilities): a ground press at a block target
//      190..515 cm above jumps into the swing (sora_totk_target.h tgt_eligible dropped them: "needs the servo").
//   3. KH2's own ACTION decides air / ground while the servo drives (LoK ACT_AIR(S.act), sora.c:9434-9436), not Link's
//      verb: the press is refused during the jump's take-off wind-up and a walk-off's first update (sora.c:9434
//      `S.takeoff <= 0 && !S.air_frames`), one air combo per jump is reset on the ground only (sora.c:9617).
//   4. the LANDING cuts an air swing at once unless its frame has keep_motion (sora.c:9137-9148, re:0x3B9090 -> re:0x3CB940),
//      an air cast only once its spell is out; Mickey's swing plays on (LoK mk_keep). Before: Link's verb decided.
//   5. airceil 1 (sora.c:9500-9507): a ceiling does not end an air swing / cast's arc (sora_totk_move.h step 4).
//   6. state_no_gravity (sora.c:9660-9666): a swing / cast's RB_NO_GRAVITY frames hang (Magnet Burst A346 16-82, Aerial
//      Finish A343 16-100, the air casts; sora_totk_move.h air physics).
//   7. g_swing_turn (sora.c:9549-9555): with no target turn this update a swing's facing steps toward the stick's heading
//      of the last free update at TurnSpeed (sora_totk_target.h tgt_post; move.h without the targets).
//   8. LoK's air reach (sora.c:2752 g_air_reach 100 cm: an enemy held in the air by the air hold reaches that much
//      farther: the auto target, the ground -> air entries' Far + SpeedMax, sora.c:3095) and g_big_air (sora.c:2821, s88:
//      a big body is aimed at its shell at Sora's height), the body's JumpHeight for PTYA_JUMP_HIGH (LoK F_JUMP_H).
// Not ported (no Tears twin / not air combo): Mickey's ground hops (LoK mkhit: every ground entry of his jumps; Tears
// keeps his ground swings on the ground, sora_totk_mickey.h:35), the ground lunge (RB_KEEP_KINETICS: none of base Sora's
// ACTIONs), Wisdom's momentum in a swing (allow_movement), High Jump levels (Tears has none: the body's JumpHeight).
//
// Key TOTK_SORA_AIRCOMBO (default ACB_DEFAULT; 0 = exactly the driver before: no hook is set). Needs TOTK_SORA_MOVE (the
// servo); without it nothing changes (logged). TOTK_SORA_SWINGTURN=0 (item 7 off), TOTK_SORA_AIRREACH=<cm> (100, LoK
// "set airreach"), TOTK_SORA_BIGAIR=0 (item 8's shell off), TOTK_SORA_AIRCOMBO_LOG=0 (no per-swing lines).
// Height per update: TOTK_SORA_MOVE_LOG=1 ("[move] u ... z <cm> base <cm> air <f>/<apex>").
// Host test: tools/sora/driver/aircombo_test.c (the jump start's numbers against KH2's table, S32 K 1.4).
#pragma once
#include <math.h>
#include <stdbool.h>

#define ACB_DEFAULT 1           // (s322: ON = LoK, verified live: per-swing heights within 1 cm of KH2 / LoK, swing turn, the land cut, aerial finishers)
#define ACB_MK_STOP 20.0f       // LoK g_mk_stop (sora.c:782): Mickey's hop stops this far from the target's part

// ---- the jump start: pure math (host test). bd = body delta (x, y down, z, cm) to the block target, radii = its r + 55;
// lock = a target; tgt_air / air = LoK lock->air / the press in the air; jump_h = the body's JumpHeight; mk = Mickey's rule
typedef struct { float h, dir[2], speed, apex; } AcbJump;
static float acb_clamp(float v, float lo, float hi) { return v < lo ? lo : v > hi ? hi : v; }
static AcbJump acb_jump(const KhPtya *e, bool lock, const float bd[3], float radii, bool tgt_air, bool air, float face, float jump_h,
                      float g, float air_reach, bool mk, float mk_radius) {
    AcbJump j;
    if (!lock) {
        j.h = e->jump, j.dir[0] = sinf(face), j.dir[1] = cosf(face), j.speed = e->speed_max;
    } else {
        float jmax = e->jump_max + ((e->flag & PTYA_JUMP_HIGH) ? jump_h : 0);
        j.h = acb_clamp(-bd[1], e->jump_min, jmax);   // the target centre's height above Sora's part centre
        float hn = sqrtf(bd[0] * bd[0] + bd[2] * bd[2]);
        j.dir[0] = hn > 0 ? bd[0] / hn : sinf(face), j.dir[1] = hn > 0 ? bd[2] / hn : cosf(face);
        float apex = sqrtf(fabsf(2 * j.h / g));   // re:0x3B73F0
        float smax = e->speed_max;
        if (mk) radii = mk_radius + ACB_MK_STOP, smax *= 1.5f;   // (LoK s110 mkhit)
        if (tgt_air && !air && e->far_ > 0 && e->near_ <= 0) smax *= (e->far_ + air_reach) / e->far_;   // (LoK s66 air reach)
        j.speed = acb_clamp(apex > 0 ? ((hn - radii) + e->dist_adjust) / apex : smax, e->speed_min, smax);
    }
    j.apex = sqrtf(2 * j.h / g);
    return j;
}

#ifndef ACB_HOST_TEST
static int g_acb_on = ACB_DEFAULT, g_acb_log = 1, g_acb_swingturn = 1;
static float g_acb_air_reach = 100.0f;   // LoK g_air_reach (sora.c:2752)
static struct { unsigned starts, ground_starts, land_cuts, land_keeps, refused; } ACB;
static bool acb_drives(void) { return g_acb_on && g_move_on && MV.drove; }

// combo.h g_combo_act_hook: KH2's ACTION while the servo drives (LoK ACT_AIR(S.act)) + the press gate
static int acb_act(bool *press_ok) {
    g_tgt_jump_h = g_acb_on && g_move_on ? mv_jump_h() : KH_JUMP_H;   // (LoK F_JUMP_H: the body in force; s323 growth: + High Jump)
    g_mv_free_pre = !A.special || (S.mot && (mot_bits(S.mot, S.clock) & RB_FREE));   // (LoK step 2's is_free, before the presses: the wish)
    if (!acb_drives()) return -1;
    if (MV.act != MV_IDLE) return 1;   // (the arc, the hover / glide: LoK ACT_JUMP / 17 / 18)
    if (MV.takeoff > 0 || MV.air_frames) {   // (LoK: S.takeoff <= 0 && !S.air_frames)
        *press_ok = false;
        if (attack_pressed()) {
            ACB.refused++;
            if (g_acb_log) LOG("[aircombo] attack press skipped (%s, LoK: no swing then)", MV.takeoff > 0 ? "the jump's take-off" : "a walk-off's first update");
        }
    }
    return 0;
}

// combo.h g_combo_start_hook: LoK attack_start_t's air entry (Jump > 0), after the swing started
static void acb_start(const KhPtya *e, bool air, const float feet[3]) {
    if (!acb_drives() || !e || e->jump <= 0) return;   // (a ground entry's lunge needs RB_KEEP_KINETICS: none of base Sora's)
    if (!air && MK.body) return;   // (Mickey's ground hops: not ported, his ground swings stay on the ground as before)
    const Target *lock = g_tgt_on && g_tl.actor ? target_of(g_tg, g_ntg, g_tl.actor) : NULL;
    float bd[3] = {0, 0, 0}, radii = 0;
    if (lock) bd[0] = lock->d[0], bd[1] = lock->dy + KH_SORA_PART_H, bd[2] = lock->d[1], radii = lock->radius + KH_SORA_PART_R;
    if (!air) A.d74 = A.d75 = 1;   // (from the ground it restarts the combo count)
    AcbJump j = acb_jump(e, lock != NULL, bd, radii, lock && lock->air, air, S.face, mv_jump_h(), MVP.g, g_acb_air_reach,
                       MK.body && g_mkhit, lock ? lock->radius : 0);
    if (kh2g_act(MV.act)) {   // (LoK: the swing leaves the glide, ACT_JUMP; sora_totk_kh2glide.h kh2g_tick4's own end)
        LOG("[sora] glide end (a swing / cast, motion %d) at %.3f %.3f %.3f after %.2f s", S.motion, feet[0], feet[1], feet[2], sora_totk_world_s() - KH2G.t0);
        KH2G.ends++, KH2G.want = -1;
        ud_glide_over();
    }
    float z_up = feet[1] * 100;
    mv_arc(j.h);   // the ACTION's jump start (re:0x3CBB00): the arc from here, no take-off wind-up
    MV.hvel[0] = j.dir[0] * j.speed, MV.hvel[1] = j.dir[1] * j.speed;
    MV.takeoff = 0;
    mv_enter_jump(z_up, true);
    MV.jump_held = MV.jump_released = false;
    MV.fall_motion = true;   // (LoK: the swing's NextMotionId 4 = Fall follows it, never the Jump motion)
    A.air = true;            // (an air swing now: the landing cuts it)
    ACB.starts++;
    if (!air) ACB.ground_starts++;
    if (g_acb_log)
        LOG("[aircombo] air attack jump h %.0f speed %.1f apex %.1f (ptya id %d A%d, %s%s) at %.3f %.3f %.3f face %.1f, target %s %.0f cm, dy %.0f",
            j.h, j.speed, j.apex, e->id, atk_name(e->motion), air ? "air" : "from the ground", lock && lock->air ? ", target held in the air" : "",
            feet[0], feet[1], feet[2], S.face * 180 / PI, lock ? tgt_name(lock->actor) : "none", lock ? lock->hd : -1.0f, lock ? lock->dy : 0.0f);
}

// move.h g_mv_land_hook: the servo's arc landed (LoK section 1, sora.c:9137-9148)
static void acb_land(const float p[3]) {
    if (!g_acb_on || !A.special || !A.air) return;
    bool air_sp = A.special == SP_ATTACK || (A.special == SP_MAGIC && C.fired);   // (an air cast plays on until its spell is out)
    bool mk_keep = MK.body && g_mkhit && A.special == SP_ATTACK;
    uint32_t bits = S.mot ? mot_bits(S.mot, S.clock) : 0;
    if (mk_keep || (air_sp && (bits & RB_KEEP_MOTION))) {
        ACB.land_keeps++;
        if (g_acb_log) LOG("[aircombo] landed in A%d at clock %.1f: the swing plays on (%s)", atk_name(S.motion), S.clock, mk_keep ? "LoK mk_keep" : "keep_motion");
        return;
    }
    if (!air_sp) return;
    ACB.land_cuts++;
    if (g_acb_log) LOG("[aircombo] land cuts air %s A%d at clock %.1f at %.3f %.3f %.3f", A.special == SP_MAGIC ? "cast" : "swing", atk_name(S.motion), S.clock, p[0], p[1], p[2]);
    attack_end("landed: LoK's land cut", PH_GROUND);
}

// target.h hooks
static bool acb_jump_entries(void) { return acb_drives(); }
static bool acb_air_of(uint64_t actor, uint32_t id) {
    const AhEnt *h = ah_find(actor, id);
    return h && h->kind != AH_SLIDE;
}
static void acb_swing_turn(float *face, float kh) {   // (LoK g_swing_turn: TurnSpeed toward the wish, speed 0 in a swing)
    if (!g_acb_swingturn || !g_move_on || !MV.drove || A.special != SP_ATTACK) return;
    float st = mv_body()->turn * kh, d = mvk_wrap(MV.wish - *face);
    static int said = -1;
    if (fabsf(d) > 0.01f && said != A.swing && g_acb_log)
        said = A.swing, LOG("[aircombo] swing turn (LoK g_swing_turn): A%d clock %.1f face %.1f -> the wish %.1f deg (%s)", atk_name(S.motion), S.clock,
                            *face * 180 / PI, MV.wish * 180 / PI, A.air ? "air" : "ground");
    *face = mvk_wrap(*face + (d > st ? st : d < -st ? -st : d));
}

static void aircombo_init(void) {
    const char *e = sora_totk_cfg("TOTK_SORA_AIRCOMBO");
    if (e && *e) g_acb_on = *e == '1';
    if ((e = sora_totk_cfg("TOTK_SORA_AIRCOMBO_LOG")) && *e) g_acb_log = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_SWINGTURN")) && *e) g_acb_swingturn = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_AIRREACH")) && *e) g_acb_air_reach = (float)atof(e);
    int bigair = 1;
    if ((e = sora_totk_cfg("TOTK_SORA_BIGAIR")) && *e) bigair = *e != '0';
    if (!g_acb_on) { LOG("aircombo OFF (TOTK_SORA_AIRCOMBO=0): Tears' air swings as before s322"); return; }
    if (!g_move_on) { LOG("aircombo: no KH2 movement servo (TOTK_SORA_MOVE=0): Tears' air swings as before s322"); g_acb_on = 0; return; }
    g_combo_act_hook = acb_act, g_combo_start_hook = acb_start, g_mv_land_hook = acb_land, g_mv_ac = 1;
    g_tgt_jump_entries = acb_jump_entries, g_tgt_air_of = acb_air_of, g_tgt_air_reach = g_acb_air_reach, g_tgt_bigair = bigair;
    if (g_acb_swingturn) g_tgt_swing_turn = acb_swing_turn;
    else g_mv_ac = 2;   // (2 = the ACTION rules without move.h's own swing turn)
    LOG("aircombo ON (LoK's air combo): the jump start of every Jump > 0 entry, ground -> air entries, KH2's ACTION for air / ground, "
        "the land cut, airceil, no_gravity; swing turn %s, air reach %.0f cm, bigair %d, log %d",
        g_acb_swingturn ? "on" : "OFF", g_acb_air_reach, bigair, g_acb_log);
}
#endif
