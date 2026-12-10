// (s324 hltears) Legend of Kairi's Heartless numbers as LoK COMPILES them (sw-a41 runtime/sora_heartless_core.h without
// SORA_HL_HOST_TABLES, + the glue rows of runtime/sora_heartless.h cut into hl_lok_glue.inc by hl_host_test.sh): the other side of
// hl_host_test.c's differential check of the bake (tools/sora/kh2bake/hl_bake.py -> sora_totk_hlbake.h).
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#pragma clang diagnostic ignored "-Wunused-function"
#pragma clang diagnostic ignored "-Wunused-const-variable"
#include "sora_heartless_core.h"
#include "hl_lok_glue.inc"   // (HL_OBJ_R, HlPax + HL_PAX, HL_SE_TRIG + HL_SE_NAME)
#include "sora_bosssave.h"   // (s324 dttears: BSS_REW as LoK compiles it)

const HlKind *lok_kind(int k) { return &HL_KINDS[k]; }
float lok_obj_r(int k) { return HL_OBJ_R[k]; }
int lok_npax(void) { return (int)(sizeof HL_PAX / sizeof *HL_PAX); }
void lok_pax(int i, int out[5]) { out[0] = HL_PAX[i].kind, out[1] = HL_PAX[i].el, out[2] = HL_PAX[i].bone, out[3] = HL_PAX[i].flags, out[4] = HL_PAX[i].se; }
int lok_nse_trig(void) { return (int)(sizeof HL_SE_TRIG / sizeof *HL_SE_TRIG); }
// the Shadow's play-SE triggers as (slot, frame, SE id): LoK's index into HL_SE_NAME "hl_shadow_se<id>" -> the id
void lok_se_trig(int i, int out[3]) {
    out[0] = HL_SE_TRIG[i].slot, out[1] = HL_SE_TRIG[i].frame;
    const char *n = HL_SE_NAME[HL_SE_TRIG[i].se];
    out[2] = (int)strtol(n + strlen("hl_shadow_se"), NULL, 10);
}
int lok_shadow_death_se(void) {   // (LoK's Shadow death sound = HL_SE_NAME[0], hl_se_play(0, ...))
    return (int)strtol(HL_SE_NAME[0] + strlen("hl_shadow_se"), NULL, 10);
}
// (s324 dttears) Dark Thorn's numbers past the Heartless fields, as LoK compiles them
int lok_dt_ncyl(void) { return (int)(sizeof HL_DTHORN_CYL / sizeof *HL_DTHORN_CYL); }
void lok_dt_cyl(int i, float out[4]) { out[0] = HL_DTHORN_CYL[i].group, out[1] = HL_DTHORN_CYL[i].ph, out[2] = HL_DTHORN_CYL[i].r, out[3] = HL_DTHORN_CYL[i].h; }
int lok_dt_nturn(void) { return (int)(sizeof HL_DT_TURN / sizeof *HL_DT_TURN); }
void lok_dt_turn(int i, int out[3]) { out[0] = HL_DT_TURN[i].slot, out[1] = HL_DT_TURN[i].f0, out[2] = HL_DT_TURN[i].f1; }
int lok_dt_nrv(void) { return (int)(sizeof HL_DT_RV / sizeof *HL_DT_RV); }
void lok_dt_rv(int i, int out[2]) { out[0] = HL_DT_RV[i].atkp, out[1] = HL_DT_RV[i].add; }
const HlAtkp *lok_dt_room_atkp(int i) { return &HL_DT_ROOM_ATKP[i]; }
void lok_dt_lv(int out[2]) { out[0] = HL_DT_KH2_LV, out[1] = HL_DT_KH2_FIRST; }
void lok_dt_bons(int out[5]) { const BssReward *r = &BSS_REW[BSS_DTHORN]; out[0] = r->hp, out[1] = r->mp, out[2] = r->drive, out[3] = r->item1, out[4] = r->item2; }
void lok_dt_room(float out[6]) {
    out[0] = HL_DT_ROOM_SPAWN, out[1] = HL_CH_REST_Y, out[2] = HL_DT_SPIN_ON, out[3] = HL_DT_SPIN_OFF, out[4] = HL_DT_HOLD_T1, out[5] = HL_DT_SPIN_IV;
}
// (s325 lwtears) Lingering Will's numbers past the Heartless fields, as LoK compiles them (sora_boss_lw.h without the switch)
int lok_lw_lv(void) { return HL_LW_LV; }
int lok_lw_ncyl(void) { return (int)(sizeof HL_LW_CYL / sizeof *HL_LW_CYL); }   // (s327 seplw, LoK s325 lw2)
void lok_lw_cyl(int i, float out[4]) { out[0] = HL_LW_CYL[i].group, out[1] = HL_LW_CYL[i].ph, out[2] = HL_LW_CYL[i].r, out[3] = HL_LW_CYL[i].h; }
int lok_lw_elem(int i) { return HL_LW_ELEM[i]; }
void lok_lw_bons(int out[5]) { const BssReward *r = &BSS_REW[BSS_LW]; out[0] = r->hp, out[1] = r->mp, out[2] = r->drive, out[3] = r->item1, out[4] = r->item2; }
// HL_LW_F_* in order (the 17 host frames, then the 6 jab frames of OBJ_ATTACK)
void lok_lw_frames(float out[23]) {
    const float f[23] = {HL_LW_F_HS_R0, HL_LW_F_HS_R1, HL_LW_F_HS_T1, HL_LW_F_SW_A0, HL_LW_F_SW_A1, HL_LW_F_SW_B0, HL_LW_F_SW_B1, HL_LW_F_SW_C0,
                         HL_LW_F_SW_C1, HL_LW_F_WHIP0, HL_LW_F_WHIP1, HL_LW_F_KN1_0, HL_LW_F_KN1_1, HL_LW_F_KN2_0, HL_LW_F_KN2_1, HL_LW_F_KN3_0,
                         HL_LW_F_KN3_1, HL_LW_F_JAB_A0, HL_LW_F_JAB_A1, HL_LW_F_JAB_B0, HL_LW_F_JAB_B1, HL_LW_F_JAB_C0, HL_LW_F_JAB_C1};
    memcpy(out, f, sizeof f);
}
// (s328 lwtears2) his ROD frames (LoK lw4 HL_LW4_F_*: 213 t16 start / end, t9, t22 start / end, the attack range's start / end + 1) and
// the command lock's numbers (s327 lwlock HL_LW_G1_PCT, HL_LW_LOCK_PRZT), as LoK compiles them
void lok_lw4_frames(float out[7]) {
    const float f[7] = {HL_LW4_F_R1_0, HL_LW4_F_R1_1, HL_LW4_F_T1, HL_LW4_F_TURN0, HL_LW4_F_TURN1, HL_LW4_F_ATK0, HL_LW4_F_ATK1};
    memcpy(out, f, sizeof f);
}
int lok_lw_g1_pct(void) { return HL_LW_G1_PCT[0]; }
int lok_lw_lock_przt(int r, int i) { return HL_LW_LOCK_PRZT[r][i]; }
// (s325 sephtears) Sephiroth's numbers past the Heartless fields, as LoK compiles them (his mset frames: hl_lok_seph_m.inc, cut from
// sora_boss_seph.h / _seph2.h's HL_SP_M(name, frame) tokens by hl_host_test.sh)
int lok_sp_lv(void) { return HL_SP_LV; }
int lok_sp_elem(int i) { return HL_SP_ELEM[i]; }
int lok_sp_rv_slot(int slot) { return hl_sp_rv_slot(slot); }
void lok_sp_bons(int out[5]) { const BssReward *r = &BSS_REW[BSS_SEPH]; out[0] = r->hp, out[1] = r->mp, out[2] = r->drive, out[3] = r->item1, out[4] = r->item2; }
// (s328 lwsh) his SUPER_HARD frames (LoK lw2 HL_LW2_F_*: the 23 mset trigger frames, then 217's 10 landed-window frames) and the
// desperation's turn ranges (HL_LW2_TURN), as LoK compiles them
void lok_lw2_frames(float out[33]) {
    const float f[33] = {HL_LW2_F_KC_T1,    HL_LW2_F_214_T1,   HL_LW2_F_216_T1,   HL_LW2_F_217_R1_0, HL_LW2_F_217_R1_1, HL_LW2_F_217_R2_0,
                         HL_LW2_F_217_R2_1, HL_LW2_F_217_R3_0, HL_LW2_F_217_R3_1, HL_LW2_F_217_T1,   HL_LW2_F_218_R1_0, HL_LW2_F_218_R1_1,
                         HL_LW2_F_218_T1,   HL_LW2_F_219_R1_0, HL_LW2_F_219_R1_1, HL_LW2_F_219_T1,   HL_LW2_F_220_R1_0, HL_LW2_F_220_R1_1,
                         HL_LW2_F_220_T1,   HL_LW2_F_223_T1,   HL_LW2_F_224_R2_0, HL_LW2_F_224_R2_1, HL_LW2_F_224_T1,
                         HL_LW2_F_W200_A0,  HL_LW2_F_W200_A1,  HL_LW2_F_W200_B0,  HL_LW2_F_W200_B1,  HL_LW2_F_W204_0,   HL_LW2_F_W204_1,
                         HL_LW2_F_W208_A0,  HL_LW2_F_W208_A1,  HL_LW2_F_W208_B0,  HL_LW2_F_W208_B1};
    memcpy(out, f, sizeof f);
}
int lok_lw2_nturn(void) { return (int)(sizeof HL_LW2_TURN / sizeof *HL_LW2_TURN); }
void lok_lw2_turn(int i, int out[3]) { out[0] = HL_LW2_TURN[i].slot, out[1] = HL_LW2_TURN[i].f0, out[2] = HL_LW2_TURN[i].f1; }
