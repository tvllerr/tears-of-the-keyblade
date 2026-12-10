// (s324 lw1) KH2 Final Mix's Lingering Will (obj B_EX420, enmp 244) in Legend of Kairi, STAGE 1: the battle start with KH2's random
// weapon-mode pick and ONE full weapon mode, SWORD & KNUCKLE. Pure C, no BotW / Windows calls: included by sora_boss_core.h (it uses
// HlObj and the core's act runner); reached through the core's boss table (hl_boss_of). The glue (sora_boss_lw_glue.h +
// sora_heartless.h) spawns / draws / hits him like Sephiroth; the live key `lw` gates it there (default 0).
//
// Source (KH2 FACTS ONLY, V = verified there): D:/KH2Extract/kh2_fifth/original/obj/B_EX420.{mdlx,mset}: the bdx decoded with
// OpenKh.Command.Bdxio (sb/s324/bossrecon/B_EX420.rb.bdscript = the labels below, .lite.txt), its mset triggers (B_EX420.trig.txt),
// 00battle.bin (kh2_first) enmp 244 / atkp / bons 70, its mdlx ModelCollision (boss1/tools/coll.py), and the KH2 FM exe (Ghidra
// headless, sb/s324/lw1/gh/out: random_get re:0x41DBF0, random_getf re:0x41DC40, obj_hop re:0x42CE60 -> 0x3CBEC0, obj_exec_fall
// re:0x42F220). recon/s324/S324_HELPER_LW1.md has the act table.
//
// Why SWORD & KNUCKLE first (user s324: "the one that needs no arena walls"): its acts (atk_sword / atk_sword_end / atk_whip /
// atk_knuckle / highspeed_move 1-3 (+ _combo) / move_target / move_jump / idle_wait) never call bghit_check_line / check_bghit / the
// wall_* tests; the only "wall" in them is highspeed_move's / move_jump's "moved less than half the wish -> stop" (blocked), which an
// open BotW field never trips (GUESS: left out). BAZOOKA & BOW needs projectiles + vacuum, ROD magic threads, WAVE_RIDER the bike /
// glider wall bounces (check_bghit, bghit_check_line x9).
//
// Built (V unless marked): OBJ_MAIN (battle_start; no act -> mode_battle_boss), battle_start's mode pick (W160 / W164 / W168 = three
// DIFFERENT modes, one per phase) + its wait (290 / 260 frames by W160), mode_battle_boss (karma limit 200; W24 -> btl_normal /
// btl_hard / btl_super_hard), btl_normal (W160's brain) / btl_hard (W164's), mode_revenge_boss -> rvg_normal / rvg_hard, the engine's
// revenge act (W24 0 / 1 -> the mode's revenge pick), OBJ_DAMAGE's phases (under 70 % -> W24 1, under 40 % -> W24 2: karma limit 5
// until the next mode_battle_boss, W16 = W20 = -1; a reaction hit -> mode_battle_boss) and its reaction path (W20++,
// mode_revenge_boss), OBJ_ATTACK's W192 (atkp 1943 landed), dead.
// STAND-INS (GUESS, logged): a phase whose mode is not built uses SWORD & KNUCKLE's brain; btl_super_hard / rvg_super_hard / the
// super-hard revenge (atk_super_sword, the option rushes: not built) use SWORD & KNUCKLE's too.
// NOT built (later stages, V names): the other three modes, atk_super_sword (the desperation, atkp 2003 power 800), the options
// (atk_option_call / rush, revenge_option_*), the command lock (atkp 2050 / 2051, dc.bar 21625..21628, collision 22 / 23, gauge 1),
// the damage-rate thread (L7244: element 6's rate from W176), the prize scatter (przt 195..198), the Reaction Command 722 "Fall"
// (SKIPPED by the user s324), the OBJ_MAIN option timer (W240 / s188 600), his effects and sounds.
#pragma once

// (s325 lwtears, Tears of the Keyblade) SORA_HL_HOST_TABLES (sora_heartless_core.h): his KH2 DATA-FILE numbers past his kind row /
// windows / atkp / spheres / element bytes are 0 in Tears too and its host fills them from its bake of the player's own KH2 (KH2FREE,
// as Dark Thorn's s324 dttears): enmp 244's level and the mset range triggers 16 / 17 / 18 + frame trigger 9 his acts test (V
// B_EX420.trig.txt: 161 t16 12..22 + t9 @22; 201 t16 24..44 / 74..104 / 158..174; 202 t16 25..110; 203 t16 0..16, t17 25..32,
// t18 60..68). OBJ_ATTACK's jab frames are his own 1943 / 1944 attack windows (+ 1: the core's window test runs to f1 + 1).
// The script's own literals (bdx) and the GUESSes stay compiled. Undefined (LoK): the literals, the same code as before.
#define HL_LW_NF 17  // (the host table's count: HL_LW_F_* below, in this order)
#ifdef SORA_HL_HOST_TABLES
static int g_hl_lw_lv;
static float g_hl_lw_f[HL_LW_NF];
#define HL_LW_LV g_hl_lw_lv
#define HL_LW_F_HS_R0 g_hl_lw_f[0]
#define HL_LW_F_HS_R1 g_hl_lw_f[1]
#define HL_LW_F_HS_T1 g_hl_lw_f[2]
#define HL_LW_F_SW_A0 g_hl_lw_f[3]
#define HL_LW_F_SW_A1 g_hl_lw_f[4]
#define HL_LW_F_SW_B0 g_hl_lw_f[5]
#define HL_LW_F_SW_B1 g_hl_lw_f[6]
#define HL_LW_F_SW_C0 g_hl_lw_f[7]
#define HL_LW_F_SW_C1 g_hl_lw_f[8]
#define HL_LW_F_WHIP0 g_hl_lw_f[9]
#define HL_LW_F_WHIP1 g_hl_lw_f[10]
#define HL_LW_F_KN1_0 g_hl_lw_f[11]
#define HL_LW_F_KN1_1 g_hl_lw_f[12]
#define HL_LW_F_KN2_0 g_hl_lw_f[13]
#define HL_LW_F_KN2_1 g_hl_lw_f[14]
#define HL_LW_F_KN3_0 g_hl_lw_f[15]
#define HL_LW_F_KN3_1 g_hl_lw_f[16]
#define HL_LW_F_JAB_A0 HL_LW_WIN[10].f0  // (203 13..24 atkp 1943)
#define HL_LW_F_JAB_A1 (HL_LW_WIN[10].f1 + 1)
#define HL_LW_F_JAB_B0 HL_LW_WIN[12].f0  // (203 60..70 atkp 1943)
#define HL_LW_F_JAB_B1 (HL_LW_WIN[12].f1 + 1)
#define HL_LW_F_JAB_C0 HL_LW_WIN[14].f0  // (203 104..110 atkp 1944)
#define HL_LW_F_JAB_C1 (HL_LW_WIN[14].f1 + 1)
#else
#define HL_LW_LV 99          // V: enmp 244 level 99 (user s324: KH2's own level)
#define HL_LW_F_HS_R0 12
#define HL_LW_F_HS_R1 22
#define HL_LW_F_HS_T1 22
#define HL_LW_F_SW_A0 24
#define HL_LW_F_SW_A1 44
#define HL_LW_F_SW_B0 74
#define HL_LW_F_SW_B1 104
#define HL_LW_F_SW_C0 158
#define HL_LW_F_SW_C1 174
#define HL_LW_F_WHIP0 25
#define HL_LW_F_WHIP1 110
#define HL_LW_F_KN1_0 0
#define HL_LW_F_KN1_1 16
#define HL_LW_F_KN2_0 25
#define HL_LW_F_KN2_1 32
#define HL_LW_F_KN3_0 60
#define HL_LW_F_KN3_1 68
#define HL_LW_F_JAB_A0 13
#define HL_LW_F_JAB_A1 25
#define HL_LW_F_JAB_B0 60
#define HL_LW_F_JAB_B1 71
#define HL_LW_F_JAB_C0 104
#define HL_LW_F_JAB_C1 111
#endif
#define HL_LW_HARD 0.7f      // V: init arg -> W+64 (OBJ_DAMAGE L7518: W24 0 and the HP rate under it -> W24 1)
#define HL_LW_SUPER 0.4f     // V: init arg -> W+68 (L7573: W24 1 and under it -> W24 2)
#define HL_LW_FAR 1500.0f    // V: init W156 = 1500 (btl's third distance band)
#define HL_LW_KARMA 200.0f   // V: enemy_set_karma_limit(200) in OBJ_INIT, mode_battle_boss, mode_revenge_boss, revenge
#define HL_LW_KARMA_PH 5.0f  // V: L7616 (a phase change) sets it to 5 until the next mode_battle_boss
#define HL_LW_TGT_DOWN 100.0f  // V: the scripts aim at target_pos + 100 on KH2's y (GUESS: y points down, as Sephiroth's air reading)
#define HL_LW_TGT_PART 70.0f   // target_pos = Sora's target part, 70 cm above his feet (V re:0x3D7520, sora_target_core.h)

static const char *const HL_LW_MODE_NAME[4] = {"SWORD & KNUCKLE", "BAZOOKA & BOW", "ROD", "WAVE_RIDER"};  // V: battle_start's puts
#define HL_LW_SK 0
#define HL_LW_ROD 2  // (s325 lw4: V battle_start "BATTLE_MODE_3 : ROD" = W160 / W164 / W168 value 2 -> brain L32066)
static inline bool hl_lw_mode_built(int m) { return m == HL_LW_SK; }  // (stage 1: only SWORD & KNUCKLE; s325 lw4: + ROD for a lwrod-1 one)

// enmp 244's element bytes (V: 100 / 50 / 50 / 50 / 50 / 100 / 100). GUESS order = KH2's atkp Element numbers (0 physical, 1 Fire,
// 2 Blizzard, 3 Thunder, 4 dark, 5 / 6 the rest): Sora's magic does half, his Keyblade full (the user's "magic 50%")
HL_TAB uint8_t HL_LW_ELEM[7] = HLD(100, 50, 50, 50, 50, 100, 100);
static inline int hl_lw_elem_rate(int element) { return element >= 0 && element < 7 ? HL_LW_ELEM[element] : 100; }

// act priorities (V: the act_table_add first words, low 16 bits: atk_sword / _end, highspeed_move*, revenge 300 (65836); atk_whip,
// atk_knuckle 200; the rest 100). Same GUESS meaning as Dark Thorn's hl_dt_prio / Sephiroth's hl_sp_prio (busy = not replaced)
static int hl_lw_prio(int act) {
    switch (act) {
    case HLA_LW_SWORD: case HLA_LW_SWORD_END: case HLA_LW_HS: case HLA_LW_HS_C: case HLA_LW_HS2: case HLA_LW_HS2_C: case HLA_LW_HS3:
    case HLA_LW_HS3_C: case HLA_DT_REVENGE: case HLA_DEAD: case HLA_LEAVE: return 300;
    case HLA_LW_WHIP: case HLA_LW_KNUCKLE: return 200;
    case HLA_LW_SUPER_SWORD: return 300;  // (s325 lw2, V: atk_super_sword 300)
    case HLA_LW_KNUCKLE_C: return 200;    // (s325 lw2, V: atk_knuckle_combo 200)
    case HLA_LW_HS4: case HLA_LW_HS4_C: case HLA_LW_HS5: case HLA_LW_HS5_C: return 300;  // (s325 lw4, V: 65836 as the other highspeeds)
    default: return 100;
    }
}
static inline float hl_lw_rate(const HlObj *o) { return o->hp_max > 0 ? (float)o->hp / (float)o->hp_max : 0; }

// KH2's random_get(n) (V re:0x41DBF0: [0, n)) / random_getf(x) (V re:0x41DC40: [0, x)) on the object's own stream
static inline int hl_lw_rget(HlObj *o, int n) {
    if (n <= 1) return 0;
    int r = (int)(hl_rnd(o) * (float)n);
    return r < 0 ? 0 : r >= n ? n - 1 : r;
}

// events for the glue's log (o->lw.ev; the glue clears them)
enum { HLW_MODES = 1, HLW_PHASE = 2, HLW_STANDIN = 4, HLW_JAB = 8, HLW_HS_END = 16, HLW_JUMP = 32, HLW_LAND = 64, HLW_KARMA = 128 };

// battle_start's pick (V L38528, n = 4): W160 = random_get(n); W164 = random_get(n - 1), +1 if >= W160; W168 = random_get(n - 2), +1 if
// >= W164's RAW roll, then +1 if >= W160. Three different modes (host test: every roll)
static void hl_lw_pick_raw(int n, int r0, int r1, int r2, int out[3]) {
    (void)n;
    out[0] = r0;
    out[1] = r1 + (r1 >= r0 ? 1 : 0);
    out[2] = r2 + (r2 >= r1 ? 1 : 0);
    if (out[2] >= r0) out[2]++;
}
static void hl_lw_pick(HlObj *o, int out[3]) {
    int r0 = hl_lw_rget(o, 4), r1 = hl_lw_rget(o, 3), r2 = hl_lw_rget(o, 2);
    hl_lw_pick_raw(4, r0, r1, r2, out);
}

// the engine's revenge (as Sephiroth's / Dark Thorn's, V re:0x3DB840): mset trigger 28 at frame 20 of his reaction motions 10..16, 18,
// 20, 21, 22 and the dead pair 131 / 132 (V: B_EX420.trig.txt; 17 / 19 have none)
static inline bool hl_lw_rv_slot(int slot) { return (slot >= 10 && slot <= 16) || slot == 18 || (slot >= 20 && slot <= 22) || slot == 131 || slot == 132; }
static void hl_lw_rv_add(HlObj *o, int atkp) {
    if (o->kind != HL_LWILL || !o->used) return;
    o->rv += (float)hl_dt_rv_of(atkp);  // (Sora's atkp rows: the same table for every boss, V +0x2A)
}
static void hl_lw_karma(HlObj *o, float lim) {
    if (o->rv_lim != lim) o->lw.rv_lim_was = o->rv_lim, o->rv_lim = lim, o->lw.ev |= HLW_KARMA;
}

// target_pos + 100 (KH2 y down): the point his flights aim at, in our cm (y up)
static inline void hl_lw_aim(const float tgt[3], float out[3]) {
    out[0] = tgt[0], out[1] = tgt[1] + HL_LW_TGT_PART - HL_LW_TGT_DOWN, out[2] = tgt[2];
}
static void hl_lw_fwd(HlObj *o, float sp) { o->pos[0] += sinf(o->face) * sp, o->pos[2] += cosf(o->face) * sp; }  // obj_set_movement(obj_dir)
// a flight ends: KH2 obj_idle + motion 4 + obj_exec_fall (V re:0x42F220 sets the fall flag): the root's height becomes his own and he
// falls with the core's gravity (GUESS: KH2's enemy gravity not read)
static void hl_lw_fall(HlObj *o, const HlMotIf *mi, float blend) {
    if (o->aloft || o->root_y > 0) o->pos[1] += o->root_y;
    o->root_y = 0;
    o->aloft = false, o->dive = false, o->vy = o->vf = 0;
    o->air = o->pos[1] > o->floor_y + 1.0f;
    hl_motion(o, mi, HLM_FALL, blend, true);
}
static inline void hl_lw_up(HlObj *o) {  // a flight starts: the script moves him (aloft), gravity off
    o->aloft = true, o->air = false, o->dive = false, o->vy = o->vf = 0;
}
static inline void hl_lw_floor_clamp(HlObj *o) { if (o->pos[1] < o->floor_y) o->pos[1] = o->floor_y; }

// highspeed_move's variants (V wrappers L29511 .. L30266, args of L29559): angle (deg), wish straight at him (else at the turned aim),
// "half way: angle 0 + 20 faster", stop nearer than (3D, cm), stop farther than, combo (= start 161 at frame 22: no wind-up),
// random_range(t0, t1) frames. (move4 / move5 / _bike are other modes' acts: not built)
typedef struct { float ang; int direct, turn_in; float near_, far_; int combo; float t0, t1; const char *name; } HlLwHs;
static const HlLwHs HL_LW_HS[10] = {
    {0, 0, 0, 300, 0, 0, 120, 240, "highspeed_move"},   {0, 0, 0, 300, 0, 1, 120, 240, "highspeed_move_combo"},
    {60, 1, 0, 300, 0, 0, 120, 240, "highspeed_move2"}, {60, 1, 0, 300, 0, 1, 120, 240, "highspeed_move2_combo"},
    {89, 1, 1, 300, 0, 0, 60, 90, "highspeed_move3"},   {89, 1, 1, 300, 0, 1, 60, 90, "highspeed_move3_combo"},
    // (s325 lw4) the ROD brains' (V wrappers L30314 / L30362 / L30410 / L30458, args of L29559): turned 180 / 115 deg from the aim, no
    // near stop, stop farther than 2500 (3D), 120..240 frames. Only a lwrod-1 Lingering Will queues them (sora_boss_lw4.h)
    {180, 0, 0, 0, 2500, 0, 120, 240, "highspeed_move4"}, {180, 0, 0, 0, 2500, 1, 120, 240, "highspeed_move4_combo"},
    {115, 0, 0, 0, 2500, 0, 120, 240, "highspeed_move5"}, {115, 0, 0, 0, 2500, 1, 120, 240, "highspeed_move5_combo"},
};
static inline int hl_lw_hs_of(int act) {
    return act >= HLA_LW_HS && act <= HLA_LW_HS3_C ? act - HLA_LW_HS : act >= HLA_LW_HS4 && act <= HLA_LW_HS5_C ? 6 + act - HLA_LW_HS4 : -1;
}
// the turned aim (V: vector_roty(target_pos + 100 - pos, rad(sign x angle)); GUESS the turn's sign: random anyway)
static void hl_lw_hs_dir(const HlObj *o, const float tgt[3], float d[3]) {
    float a[3];
    hl_lw_aim(tgt, a);
    float v[3] = {a[0] - o->pos[0], a[1] - o->pos[1], a[2] - o->pos[2]}, r = o->lw.sign * o->lw.ang * HL_PI / 180.0f;
    float c = cosf(r), s = sinf(r);
    d[0] = v[0] * c + v[2] * s, d[1] = v[1], d[2] = -v[0] * s + v[2] * c;
}

// ---- the brains (V; "r" = one random_getf(1) each, in the script's order; r < p = the script's first branch)
static void hl_lw_btl_sk(HlObj *o, const HlMotIf *mi, const float tgt[3]) {  // V L30735: btl_normal / btl_hard's SWORD & KNUCKLE
    const HlKind *k = hl_kind(o);
    float d = o->tgt_d;
    HlLwVars *w = &o->lw;
    if (w->w16 == -1) {
        w->w16 = 0;  // (and W156 = 1500: HL_LW_FAR)
        if (hl_rnd(o) < 0.6f) hl_act_start(o, mi, tgt, HLA_LW_SWORD_END);
        else hl_act_start(o, mi, tgt, HLA_MOVE_TARGET), hl_act_push(o, HLA_LW_KNUCKLE);
        return;
    }
    if (w->w16 >= 3) {
        w->w16 = 0;
        hl_act_start(o, mi, tgt, HLA_LW_HS);
        if (hl_rnd(o) < 0.8f) {
            hl_act_push(o, HLA_LW_SWORD);
            if (hl_rnd(o) < 0.8f) {
                hl_act_push(o, hl_rnd(o) < 0.6f ? HLA_LW_HS2_C : HLA_LW_HS3_C);
                hl_act_push(o, HLA_LW_SWORD);
                if (hl_rnd(o) < 0.8f) {
                    hl_act_push(o, hl_rnd(o) < 0.6f ? HLA_LW_HS2_C : HLA_LW_HS_C);
                    hl_act_push(o, HLA_LW_SWORD), hl_act_push(o, HLA_LW_HS_C), hl_act_push(o, HLA_LW_WHIP), hl_act_push(o, HLA_LW_IDLE_WAIT);
                } else
                    hl_act_push(o, HLA_LW_HS_C), hl_act_push(o, HLA_LW_WHIP);
            } else
                hl_act_push(o, HLA_LW_HS_C), hl_act_push(o, HLA_LW_WHIP);
        } else
            hl_act_push(o, HLA_LW_WHIP);
        return;
    }
    w->w16++;
    if (d < k->atk_r) {  // W+48 = 500
        if (hl_rnd(o) < 0.4f) hl_act_start(o, mi, tgt, HLA_MOVE_TARGET);
        if (hl_rnd(o) < 0.8f) hl_act_push(o, HLA_LW_KNUCKLE);
        else hl_act_push(o, HLA_LW_SWORD_END), hl_act_push(o, HLA_LW_IDLE_WAIT);
    } else if (d < k->short_r) {  // W+52 = 1000
        if (hl_rnd(o) < 0.4f) {
            if (hl_rnd(o) < 0.4f) hl_act_start(o, mi, tgt, HLA_LW_JUMP);
            hl_act_push(o, HLA_MOVE_TARGET), hl_act_push(o, HLA_LW_KNUCKLE);
        } else {
            hl_act_start(o, mi, tgt, HLA_LW_SWORD);
            hl_act_push(o, HLA_LW_HS2_C), hl_act_push(o, HLA_LW_SWORD_END), hl_act_push(o, HLA_LW_IDLE_WAIT);
        }
        hl_act_push(o, HLA_MOVE_TARGET);
        if (hl_rnd(o) < 0.6f) hl_act_push(o, HLA_LW_KNUCKLE);
        if (hl_rnd(o) < 0.8f) {
            hl_act_push(o, HLA_LW_HS2), hl_act_push(o, HLA_LW_SWORD), hl_act_push(o, HLA_LW_HS2_C), hl_act_push(o, HLA_LW_SWORD);
            hl_act_push(o, HLA_LW_HS2_C), hl_act_push(o, HLA_LW_SWORD_END), hl_act_push(o, HLA_LW_IDLE_WAIT);
        } else
            hl_act_push(o, HLA_MOVE_TARGET), hl_act_push(o, HLA_LW_KNUCKLE);
    } else if (d < HL_LW_FAR) {  // W156 = 1500
        if (hl_rnd(o) < 0.7f) {
            hl_act_start(o, mi, tgt, hl_rnd(o) < 0.6f ? HLA_LW_HS : HLA_LW_HS3);
            hl_act_push(o, HLA_LW_SWORD_END), hl_act_push(o, HLA_LW_IDLE_WAIT);
        } else {
            hl_act_start(o, mi, tgt, HLA_MOVE_TARGET), hl_act_push(o, HLA_LW_KNUCKLE);
            if (hl_rnd(o) < 0.6f) hl_act_push(o, HLA_MOVE_TARGET), hl_act_push(o, HLA_LW_KNUCKLE);
        }
    } else {
        if (hl_rnd(o) < 0.4f) hl_act_start(o, mi, tgt, HLA_LW_IDLE_WAIT);
        if (hl_rnd(o) < 0.4f) hl_act_push(o, HLA_MOVE_TARGET);
        hl_act_push(o, HLA_LW_JUMP);
    }
}
static void hl_lw_rvg_sk(HlObj *o, const HlMotIf *mi, const float tgt[3]) {  // V L34772: rvg_normal / rvg_hard's SWORD & KNUCKLE
    const HlKind *k = hl_kind(o);
    HlLwVars *w = &o->lw;
    if (w->w20 >= 10) {
        w->w20 = 0;
        hl_act_start(o, mi, tgt, HLA_LW_SWORD), hl_act_push(o, HLA_LW_SWORD);
        if (hl_rnd(o) < 0.8f) hl_act_push(o, HLA_LW_HS_C), hl_act_push(o, HLA_LW_WHIP);
        else hl_act_push(o, HLA_LW_HS2_C), hl_act_push(o, HLA_LW_SWORD_END);
        return;
    }
    if (o->tgt_d < k->short_r) hl_act_start(o, mi, tgt, HLA_MOVE_TARGET), hl_act_push(o, HLA_LW_KNUCKLE);
    else hl_act_start(o, mi, tgt, HLA_LW_HS);
    hl_act_push(o, HLA_LW_SWORD_END);
}
static void hl_lw_rev_sk(HlObj *o, const HlMotIf *mi, const float tgt[3]) {  // V L37490: the revenge act's SWORD & KNUCKLE
    if (o->tgt_d < hl_kind(o)->atk_r) {
        hl_act_start(o, mi, tgt, HLA_LW_WHIP);
        if (hl_rnd(o) < 0.6f) hl_act_push(o, HLA_LW_HS3_C), hl_act_push(o, HLA_LW_SWORD);
        hl_act_push(o, HLA_LW_SWORD_END);
    } else {
        hl_act_start(o, mi, tgt, HLA_LW_SWORD), hl_act_push(o, HLA_LW_HS_C), hl_act_push(o, HLA_LW_WHIP);
        if (hl_rnd(o) < 0.4f) hl_act_push(o, HLA_LW_WHIP);
    }
}
// a phase's mode -> its brain (stage 1: SWORD & KNUCKLE stands in for a mode not built yet, GUESS, logged; s325 lw4: ROD is built for a
// lwrod-1 one)
static int hl_lw_use_mode(HlObj *o, int m) {
    if (hl_lw_mode_built(m) || (m == HL_LW_ROD && o->lw.rod)) { o->lw.standin = -1; return m; }
    o->lw.standin = m, o->lw.ev |= HLW_STANDIN;
    return HL_LW_SK;
}

// (s325 lw2) his SUPER_HARD: btl_super_hard / rvg_super_hard / the revenge's L38280, atk_super_sword, atk_knuckle_combo (key lwsh)
#include "sora_boss_lw2.h"
// (s325 lw4) his ROD weapon mode: its btl / rvg / revenge brains, atk_rod_attack / atk_rod_magic, highspeed_move4 / 5 (key lwrod)
#include "sora_boss_lw4.h"
// (s327 lwlock) his command lock: atkp 2050 / 2051 on Sora -> W12 / W16, gauge 1, its orbs, the unlock (key lwlock)
#include "sora_boss_lw5.h"

// OBJ_MAIN (V L7695): battle_start; whenever no act runs -> mode_battle_boss (the core's empty queue). OBJ_INIT (V L9873): W16 = W20 =
// -1 (L38968), W24 0, karma limit 200, W192 / W196 0
static void hl_lw_spawn(HlObj *o, const HlMotIf *mi, const float tgt[3]) {
    o->face = hl_yaw_to(o->pos, tgt);
    memset(&o->lw, 0, sizeof o->lw);
    o->lw.w16 = o->lw.w20 = -1, o->lw.w24 = 0, o->lw.standin = -1;
    o->lw.sh = g_hl_lw_sh != 0, o->lw.nb = -1;  // (s325 lw2: the key lwsh at his spawn; one already out keeps his)
    o->lw.fxon = g_hl_lw_fx != 0;                // (s325 lw3: the key lwfx at his spawn; one already out keeps his)
    o->lw.rod = g_hl_lw_rod != 0;                // (s325 lw4: the key lwrod at his spawn; one already out keeps his)
    o->lw.lk = g_hl_lw_lock != 0;                // (s327 lwlock: the key lwlock at his spawn; one already out keeps his)
    o->rv = 0, o->rv_lim = HL_LW_KARMA, o->rv_ps = -1, o->rv_pc = 0, o->rv_n = 0;
    o->win_mask = 0;
    hl_act_start(o, mi, tgt, HLA_DT_BATTLE_START);
}

static void hl_lw_frame1(HlObj *o, const HlMotIf *mi, const float tgt[3]) {
    // (lab lw1a: a flight's root / dash carried him over rising ground, up to 132 cm under it: never under the floor under him now)
    if (o->aloft) hl_lw_floor_clamp(o);
    // the engine's revenge (as Sephiroth's hl_sp_frame1: decay 1 a frame, trigger 28 at frame 20 of a reaction motion)
    if (o->rv > 0 && !(o->nocontrol && hl_lw4_prio(o) < 300)) o->rv = o->rv > 1.0f ? o->rv - 1.0f : 0;
    bool crossed = o->slot >= 0 && hl_lw_rv_slot(o->slot) &&
                   (o->slot == o->rv_ps ? o->rv_pc < HL_DT_RV_FRAME && o->clock >= HL_DT_RV_FRAME : o->clock >= HL_DT_RV_FRAME);
    o->rv_ps = o->slot, o->rv_pc = o->clock;
    if (crossed && o->rv_lim <= o->rv && o->act != HLA_DEAD && o->act != HLA_LEAVE && o->hp > 0) {
        o->nocontrol = false, o->nc_next = 0;
        o->rv_n++;
        hl_act_start(o, mi, tgt, HLA_DT_REVENGE);
    }
    if (o->lw.sh) hl_lw2_frame1(o, tgt);  // (s325 lw2: the desperation's turn ranges)
    if (o->lw.rod) hl_lw4_frame1(o, tgt);  // (s325 lw4: motion 213's turn range)
}

static bool hl_lw_enter(HlObj *o, const HlMotIf *mi, const float tgt[3]) {
    const HlKind *k = hl_kind(o);
    HlLwVars *w = &o->lw;
    if (w->rod && hl_lw4_enter(o, mi, tgt)) return true;  // (s325 lw4: the rod acts; rod 0 = as before)
    if (w->sh && hl_lw2_enter(o, mi, tgt)) return true;  // (s325 lw2: SUPER_HARD's acts; sh 0 = stage 1 exactly)
    o->mspeed = 0, o->wish_on = false;
    w->ph = 0;
    int hs = hl_lw_hs_of(o->act);
    if (hs >= 0) {  // highspeed_move* (V L29559): speed 60 (+20 when farther than W+52), time random_range(t0, t1), sign random_getf < 0.5 -> -1
        const HlLwHs *h = &HL_LW_HS[hs];
        w->hs = hs, w->ang = h->ang, w->sp = 60.0f + (o->tgt_d > k->short_r ? 20.0f : 0.0f);
        w->t = w->t0 = hl_range(o, h->t0, h->t1);
        w->sign = hl_rnd(o) < 0.5f ? -1.0f : 1.0f;
        w->stop_why = 0;
        hl_lw_up(o);
        hl_motion(o, mi, 161, 8.0f, true);  // (V: motion 161 blend 8; _combo: from frame 22 = past the wind-up)
        if (h->combo) o->clock = (float)HL_LW_F_HS_T1, w->ph = 1;
        return true;
    }
    switch (o->act) {
    case HLA_DT_BATTLE_START:  // V L38389: pick the three modes, motion 0, wait 290 (modes 0 / 2) or 260 (1 / 3) frames (no turn)
        hl_lw_pick(o, w->mode);
        w->ev |= HLW_MODES;
        hl_motion(o, mi, HLM_IDLE, 0, true);
        o->timer = (w->mode[0] == 0 || w->mode[0] == 2) ? 290.0f : 260.0f;
        return true;
    case HLA_MODE_BATTLE:  // V L38625 mode_battle_boss: target_search(2), karma limit 200, W24 0 / 1 / 2 -> btl_normal / btl_hard / btl_super_hard
        hl_lw_karma(o, HL_LW_KARMA);
        hl_act_start(o, mi, tgt, w->w24 == 0 ? HLA_BTL_NORMAL : w->w24 == 1 ? HLA_BTL_HARD : HLA_LW_BTL_SUPER);
        return true;
    case HLA_BTL_NORMAL:  // V L30665: W160's mode (s325 lw4: ROD -> L32066)
        if (hl_lw_use_mode(o, w->mode[0]) == HL_LW_ROD) hl_lw4_btl_rod(o, mi, tgt);
        else hl_lw_btl_sk(o, mi, tgt);
        return true;
    case HLA_BTL_HARD:  // V L35626: W164's mode, the same brains
        if (hl_lw_use_mode(o, w->mode[1]) == HL_LW_ROD) hl_lw4_btl_rod(o, mi, tgt);
        else hl_lw_btl_sk(o, mi, tgt);
        return true;
    case HLA_LW_BTL_SUPER:  // V L35766: its own brain (atk_super_sword first, then every mode's acts) - NOT BUILT: GUESS stand-in
        w->standin = 4, w->ev |= HLW_STANDIN;
        hl_lw_btl_sk(o, mi, tgt);
        return true;
    case HLA_MODE_REVENGE:  // V L38699 mode_revenge_boss: karma limit 200, W24 -> rvg_normal / rvg_hard / rvg_super_hard
        hl_lw_karma(o, HL_LW_KARMA);
        hl_act_start(o, mi, tgt, w->w24 == 0 ? HLA_LW_RVG : w->w24 == 1 ? HLA_LW_RVG_HARD : HLA_LW_RVG_SUPER);
        return true;
    case HLA_LW_RVG: case HLA_LW_RVG_HARD:  // V L34702 / L35696 (s325 lw4: ROD -> L35015)
        if (hl_lw_use_mode(o, w->mode[o->act == HLA_LW_RVG ? 0 : 1]) == HL_LW_ROD) hl_lw4_rvg_rod(o, mi, tgt);
        else hl_lw_rvg_sk(o, mi, tgt);
        return true;
    case HLA_LW_RVG_SUPER:  // V L37153 (not built: GUESS stand-in)
        w->standin = 4, w->ev |= HLW_STANDIN;
        hl_lw_rvg_sk(o, mi, tgt);
        return true;
    case HLA_DT_REVENGE:  // V L37299 revenge: karma limit 200; W24 0 -> W160's pick, 1 -> W164's, 2 -> L38280 (options / super sword: GUESS stand-in)
        hl_lw_karma(o, HL_LW_KARMA);
        if (w->w24 == 2) w->standin = 4, w->ev |= HLW_STANDIN;
        else if (hl_lw_use_mode(o, w->mode[w->w24 == 0 ? 0 : 1]) == HL_LW_ROD) { hl_lw4_rev_rod(o, mi, tgt); return true; }  // (s325 lw4: L37678)
        hl_lw_rev_sk(o, mi, tgt);
        return true;
    case HLA_LW_SWORD: case HLA_LW_SWORD_END:  // V L17455: 201 (blend 8); in range 1 he homes up / down toward the aim (W s48)
        hl_lw_up(o);
        hl_motion(o, mi, 201, 8.0f, false);
        w->homing = 1;
        o->ev |= HLE_ATK;
        return true;
    case HLA_LW_WHIP:  // V L17790: 202 (blend 8); farther than W+48: 10 cm / frame along his facing in range 1, until once within W+48
        hl_motion(o, mi, 202, 8.0f, false);
        w->sp = 0;  // (the V s4 "was near" flag)
        o->ev |= HLE_ATK;
        return true;
    case HLA_LW_KNUCKLE:  // V L18181 (combo 0): W192 = W196 = 0, 203 (blend 8)
        w->w192 = w->w196 = 0;
        hl_motion(o, mi, 203, 8.0f, false);
        o->ev |= HLE_ATK;
        return true;
    case HLA_MOVE_TARGET:  // V L28539 -> L28581: first wait to land (L14041), then the move struct's run (2, blend 8) at him for
                           // random_range(120, 240) frames, stop within W+48 - 100 = 400; then motion 0 (blend 8). obj_check_step's
                           // step-up jumps are not built (GUESS: BotW ground)
        hl_mover(o, hl_range(o, 120.0f, 240.0f), 0, k->atk_r - 100.0f, 0, HLM_RUN);
        return true;
    case HLA_LW_JUMP: {  // V L29229 -> L29337: obj_hop at him: (T 20, h 200, 40 cm / f) under 1200, (20, 400, 40) under 1800, else (20, 600, 60)
        float T = 20.0f, h = o->tgt_d < 1200.0f ? 200.0f : o->tgt_d < 1800.0f ? 400.0f : 600.0f, sp = o->tgt_d < 1800.0f ? 40.0f : 60.0f;
        // V obj_hop (re:0x3CBEC0): gravity g = 2 h / T^2, up speed g T (h reached after T frames), forward = the wish dir x speed;
        // motion 3 (blend 0), its fall / land motions 4 / 5 (re:0x42CE60 +0x118 / +0x11c). The script sets the forward speed every frame
        // while it jumps (obj_set_movement(dir, speed)), so the 0.95 decay never shows
        o->face = hl_yaw_to(o->pos, tgt);
        w->g = 2.0f * h / (T * T);
        w->vel[0] = sinf(o->face) * sp, w->vel[2] = cosf(o->face) * sp, w->vel[1] = w->g * T;
        hl_lw_up(o);
        hl_motion(o, mi, 3, 0, false);
        w->ev |= HLW_JUMP, w->sp = h;
        return true;
    }
    case HLA_LW_IDLE_WAIT:  // V L28135: W24 0 -> random_range(45, 60) frames; W24 1 -> half (no command lock); W24 2 -> no wait (no lock)
        if (w->w24 == 2) { w->ph = 9; return true; }
        w->t = hl_range(o, 45.0f, 60.0f) * (w->w24 == 1 ? 0.5f : 1.0f);
        return true;
    case HLA_DEAD:  // V L38782: 132 in the air else 131 (no blend), wait 30, obj_motion_speed 0.05 (then KH2's event; G: fade out 30)
        hl_motion(o, mi, o->air || o->aloft ? 132 : 131, 0, false);
        if (o->aloft) o->aloft = false, o->air = o->pos[1] > o->floor_y, o->vy = o->vf = 0;  // (G: he falls to the floor)
        o->mspeed = 0.05f, o->dead_t = 0, o->fade = 0, o->nocoll = false;
        o->wish_on = false, o->dive = false;
        return true;
    default: return false;
    }
}

// -> 1 the act is over, 0 runs on, -1 not one of his acts here
static int hl_lw_frame(HlObj *o, const HlMotIf *mi, const float tgt[3]) {
    const HlKind *k = hl_kind(o);
    HlLwVars *w = &o->lw;
    if (w->rod) {  // (s325 lw4)
        int r4 = hl_lw4_frame(o, mi, tgt);
        if (r4 >= 0) return r4;
    }
    if (w->sh) {  // (s325 lw2)
        int r2 = hl_lw2_frame(o, mi, tgt);
        if (r2 >= 0) return r2;
    }
    int hs = hl_lw_hs_of(o->act);
    if (hs >= 0) {
        const HlLwHs *h = &HL_LW_HS[hs];
        if (w->ph == 0) {  // wind-up: until 161 loops (frame 24) or its trigger 1 (frame 22); range 1 (12..22): wish at the turned aim
            if (!h->direct && o->clock >= HL_LW_F_HS_R0 && o->clock <= HL_LW_F_HS_R1) {
                float d[3];
                hl_lw_hs_dir(o, tgt, d);
                hl_turn_at(o, atan2f(d[0], d[2]), hl_turn_of(o));
            }
            if (o->clock < HL_LW_F_HS_T1) return 0;
            w->ph = 1;
        }
        // the dash (V L29795): while time is left and 161 plays
        float a[3];
        hl_lw_aim(tgt, a);
        float dd = sqrtf((a[0] - o->pos[0]) * (a[0] - o->pos[0]) + (tgt[1] - o->pos[1]) * (tgt[1] - o->pos[1]) + (a[2] - o->pos[2]) * (a[2] - o->pos[2]));
        // (V: |player step_pos - his step_pos|, 3D; GUESS: both at the feet)
        if (w->t <= 0 || o->slot != 161 || (h->near_ > 0 && dd < h->near_) || (h->far_ > 0 && dd > h->far_)) {
            w->stop_why = w->t <= 0 ? 3 : o->slot != 161 ? 4 : (h->near_ > 0 && dd < h->near_) ? 1 : 2;
            w->ev |= HLW_HS_END;
            hl_lw_fall(o, mi, 8.0f);  // (V: obj_idle, motion_change(4, 8))
            return 1;
        }
        if (h->turn_in && w->ang != 0 && w->t <= w->t0 * 0.5f) w->ang = 0, w->sp += 20.0f;  // (V: highspeed_move3's turn in)
        float d[3];
        hl_lw_hs_dir(o, tgt, d);
        float l = sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
        if (h->direct) hl_turn_at(o, hl_yaw_to(o->pos, tgt), hl_turn_of(o));  // (V L14070: wish at him)
        else hl_turn_at(o, atan2f(d[0], d[2]), hl_turn_of(o));
        if (l > 0.001f) {  // obj_set_movement(dir, speed) (GUESS: dir normalised: FUN_1403b9da0 not read)
            o->pos[0] += d[0] / l * w->sp, o->pos[1] += d[1] / l * w->sp, o->pos[2] += d[2] / l * w->sp;
            hl_lw_floor_clamp(o);
        }
        w->t -= 1;
        return 0;
    }
    switch (o->act) {
    case HLA_DT_BATTLE_START: return --o->timer <= 0;
    case HLA_MODE_BATTLE: case HLA_BTL_NORMAL: case HLA_BTL_HARD: case HLA_LW_BTL_SUPER: case HLA_MODE_REVENGE: case HLA_LW_RVG:
    case HLA_LW_RVG_HARD: case HLA_LW_RVG_SUPER: case HLA_DT_REVENGE: return 1;
    case HLA_LW_SWORD: case HLA_LW_SWORD_END: {
        if (w->ph == 1) {  // atk_sword_end after 201: falling (the fall motion loops: no "ended" here)
            if (o->air) { o->wish = hl_yaw_to(o->pos, tgt), o->wish_on = true, o->wish_track = false; return 0; }  // (V: wish at him while falling)
            o->wish_on = false;
            hl_motion(o, mi, HLM_IDLE, 8.0f, true);  // (V L14041 then motion_change(0, 8))
            return 1;
        }
        bool r1 = o->slot == 201 && ((o->clock >= HL_LW_F_SW_A0 && o->clock <= HL_LW_F_SW_A1) || (o->clock >= HL_LW_F_SW_B0 && o->clock <= HL_LW_F_SW_B1) ||
                                     (o->clock >= HL_LW_F_SW_C0 && o->clock <= HL_LW_F_SW_C1));  // V t16
        if (r1 && w->homing) {
            // V: s32 = his flat dir to the aim, turned toward the 3D dir by at most 0.5236 rad (vector_homing); up / down at |s32.y| x 60
            float a[3];
            hl_lw_aim(tgt, a);
            float v[3] = {a[0] - o->pos[0], a[1] - o->pos[1], a[2] - o->pos[2]}, fl = sqrtf(v[0] * v[0] + v[2] * v[2]);
            float el = atan2f(v[1], fl > 0.001f ? fl : 0.001f);
            if (el > 0.523599f) el = 0.523599f;
            if (el < -0.523599f) el = -0.523599f;
            o->pos[1] += sinf(el) * 60.0f;
            hl_lw_floor_clamp(o);
            // V: s48 = target_dist(him, his point 0x4001) - 60 > 0 (GUESS: that point = 100 cm above his feet)
            float c[3] = {tgt[0] - o->pos[0], tgt[1] + HL_LW_TGT_PART - (o->pos[1] + 100.0f), tgt[2] - o->pos[2]};
            w->homing = sqrtf(c[0] * c[0] + c[1] * c[1] + c[2] * c[2]) - 60.0f > 0;
        } else if (!r1)
            w->homing = 1;
        if (!o->ended) return 0;
        if (o->act == HLA_LW_SWORD) { hl_lw_fall(o, mi, 0); return 1; }  // (V: obj_idle, motion_change(4, 0); the next act flies on)
        hl_lw_fall(o, mi, 0), w->ph = 1;
        return 0;
    }
    case HLA_LW_WHIP: {
        float d = o->tgt_d;
        if (d > k->atk_r && w->sp == 0) {
            if (o->clock >= HL_LW_F_WHIP0 && o->clock <= HL_LW_F_WHIP1) hl_lw_fwd(o, 10.0f);  // (V: range 1)
        } else if (d <= k->atk_r)
            w->sp = 1;
        // (V: in range 1, higher than KH2 y -100 -> along the root step at 5: GUESS left out, his root carries him)
        if (!o->ended) return 0;
        hl_lw_fall(o, mi, 0);  // (V: obj_idle, motion_start(4, 0), obj_exec_fall: he falls from the whip's 4 m rise)
        return 1;
    }
    case HLA_LW_KNUCKLE: {
        float d = o->tgt_d;
        if (o->clock <= HL_LW_F_KN1_1 && d < k->atk_r && d > 300.0f) hl_lw_fwd(o, 20.0f);                            // V range 1
        if (o->clock >= HL_LW_F_KN2_0 && o->clock <= HL_LW_F_KN2_1 && w->w192 && d > 200.0f) hl_lw_fwd(o, 40.0f);              // V range 2 (his jab landed)
        if (o->clock >= HL_LW_F_KN3_0 && o->clock <= HL_LW_F_KN3_1 && w->w192 && d > 500.0f) hl_lw_fwd(o, 20.0f);              // V range 3
        if (!o->ended) return 0;
        hl_motion(o, mi, HLM_IDLE, 8.0f, true);  // (GUESS: KH2 leaves 203's last frame for the next act; the idle reads the same)
        return 1;
    }
    case HLA_MOVE_TARGET:
        if (w->ph == 0) {
            if (o->air) return 0;  // (V L14041: wait to land)
            w->ph = 1;
        }
        if (hl_mover_frame(o, mi, tgt)) { hl_motion(o, mi, HLM_IDLE, 8.0f, true); return 1; }
        return 0;
    case HLA_LW_JUMP:
        o->pos[0] += w->vel[0], o->pos[1] += w->vel[1], o->pos[2] += w->vel[2];
        w->vel[1] -= w->g;
        if (w->vel[1] < 0 && o->slot == 3) hl_motion(o, mi, HLM_FALL, 0, true);  // (GUESS: the engine's fall motion from the top)
        if (w->vel[1] < 0 && o->pos[1] <= o->floor_y) {
            o->pos[1] = o->floor_y, o->aloft = false, w->ev |= HLW_LAND;
            hl_motion(o, mi, HLM_LAND, 0, false);  // (V: its land motion 5)
            o->wish = hl_yaw_to(o->pos, tgt), o->wish_on = true, o->wish_track = false;  // (V L29301: wish at the player)
            return 1;
        }
        return 0;
    case HLA_LW_IDLE_WAIT:
        if (w->ph == 9) return 1;
        if (w->ph == 0) {
            if (o->air) return 0;  // (V L14041)
            hl_motion(o, mi, HLM_IDLE, o->slot == HLM_RUN ? 8.0f : 0, true);
            w->ph = 1;
        }
        if (o->slot != HLM_IDLE) return 1;
        w->t -= 1;
        return w->t <= 0;
    case HLA_DEAD:
        o->dead_t += 1;
        if (o->dead_t == 30) o->fade = -1, o->fade_n = 30;  // (G: KH2's event takes over here; he fades out, as the other bosses)
        if (o->dead_t >= 60) { o->ev |= HLE_GONE; o->used = false; }
        return 0;
    case HLA_LEAVE: return -1;
    default: return 1;
    }
}

// OBJ_DAMAGE (V L6854, no command lock): W24 0 and HP rate < W+64 0.7 -> "alg_hard!", L7616 (W16 = W20 = -1, karma limit 5), W24 = 1,
// a reaction hit -> mode_battle_boss; W24 1 and < W+68 0.4 -> "alg_super_hard!", the same, W24 = 2; else a reaction hit -> W20++,
// mode_revenge_boss. GUESS (as Dark Thorn / Sephiroth): a reaction = class > 1; an act of priority > 100 or battle_start is not replaced
// (the phase still counts; the next mode_battle_boss reads it). The lock path (W12 / W16 globals, gauge 1, prizes): sora_boss_lw5.h
// (s327 lwlock, key lwlock; lwlock 0 = not built, as before).
static void hl_lw_damage(HlObj *o, const HlMotIf *mi, int cls, bool front, const float tgt[3]) {
    (void)front;
    HlLwVars *w = &o->lw;
    if (hl_lw5_damage(o, mi, cls, tgt)) return;  // (s327 lwlock: V L6854's locked path; lwlock 0 / not locked = false, as before)
    bool busy = hl_lw4_prio(o) > 100 || o->act == HLA_DT_BATTLE_START;
    bool react = cls > 1;
    float r = hl_lw_rate(o);
    if ((w->w24 == 0 && r < HL_LW_HARD) || (w->w24 == 1 && r < HL_LW_SUPER)) {
        w->w24++;
        w->w16 = w->w20 = -1, w->ev |= HLW_PHASE;
        hl_lw_karma(o, HL_LW_KARMA_PH);
        if (react && !busy) hl_act_clear(o), hl_act_start(o, mi, tgt, HLA_MODE_BATTLE);
        return;
    }
    if (!react) return;
    w->w20++;
    if (busy) return;
    hl_act_clear(o);
    hl_act_start(o, mi, tgt, HLA_MODE_REVENGE);
}

// OBJ_ATTACK (V L4385): atkp 1943 (atk_knuckle's jab: 203 frames 13..24 / 60..70, the only 1943 windows) hit the player -> W192 = 1
// (its ranges 2 / 3 then chase him); 1944 (203 104..110) -> W196 = 1. 2050 / 2051 = the command lock (not built)
static bool hl_lw_landed(HlObj *o, const HlMotIf *mi, const float tgt[3]) {
    (void)mi, (void)tgt;
    if (o->lw.sh) hl_lw2_landed(o);  // (s325 lw2: 217's W200 / W204 / W208)
    if (o->lw.rod) hl_lw4_landed(o);  // (s325 lw4: 2050 / 2051 -> the command lock: NOT BUILT, logged)
    if (o->slot != 203) return false;
    if ((o->clock >= HL_LW_F_JAB_A0 && o->clock <= HL_LW_F_JAB_A1) || (o->clock >= HL_LW_F_JAB_B0 && o->clock <= HL_LW_F_JAB_B1)) { o->lw.w192 = 1, o->lw.ev |= HLW_JAB; return true; }
    if (o->clock >= HL_LW_F_JAB_C0 && o->clock <= HL_LW_F_JAB_C1) { o->lw.w196 = 1; return true; }
    return false;
}
