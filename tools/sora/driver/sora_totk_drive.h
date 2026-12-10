// Sora in TotK (Tears of the Keyblade), s320 drive: KH2's Drive gauge + the Valor / Wisdom form levels, ported from
// Legend of Kairi (D:/SoraBotW/src/sw-a41 runtime/sora_drive.h, sora_valor_lv.h, sora_wisdom_lv.h; same names, same rules,
// same log words). Included once by sora_totk.c after sora_totk_items.h (it uses MP / mp_charging of sora_totk_magic.h,
// TL / tl_extra_add of sora_totk_levels.h, sl_credit of sora_totk_hits.h); sora_totk_form.h (the forms) follows it.
// Game thread only.
//
// KH2 numbers: NONE compiled in (user rule). They come from bake2's params JSON (sora_totk_params.h): sstm DriveEnemy /
// MpDriveRate / DriveTime / DriveTimeRelax, fmlv (each form's EXP per level, Growth, Ability), cmd Cost (the forms'
// Drive commands 0x6 / 0x7 / 0x2A1 / 0xB / 0xC / 0xD), atkp DriveDrain (by Id + SubId) and the Wisdom shot's Power (atkp
// 859). What stays in code = LoK's own structure: which atkp ids the blade / spells give Drive for (DG_KEYS, LoK's
// DG_DRAIN list), the 3-bar start / 9-bar cap (KH2 exe constants START_DRIVE_MAX / BONUS_DRIVE_MAX, LoK keeps them in
// code too), the kill orb tiers (LoK's own GUESS 2 / 6 / 12), item ids used as keys (162 Combo Plus, the growth items).
// Missing / bad params = the Drive stays off, one log line ("[drive] OFF: ..."), never a crash.
//
// Gauge (LoK sora_drive.h): whole bars + fill 0..99 of the next one (100 points = 1 bar); full = bars == max, fill 100.
// Max = 3 + 1 per form level gained (Valor .. Final LV2..7 = sum of (LV - 1)), cap 9 (LoK s89 USER DECISION; s321 forms2:
// all five forms level in Tears). Gains (drive_gain): none while in a form, x MpDriveRate during MP
// Charge, x the mul (TOTK_SORA_DRIVE_MUL, default 100 = KH2), truncated. Hit: the atkp row's DriveDrain x DriveEnemy for a
// common enemy (Tears: every enemy is common, no boss flag yet = GUESS). Kill: KH2's Drive orbs by the enemy's HP% (LoK
// GUESS tiers: <= 100 -> 2 points, <= 150 -> 6, bigger / boss 12; Tears' credit rows are all 100 % = 2).
// HUD: the exe's sora_hud_drive (helper hud2, LoK's signature (state, bars, fill, max)) by GetProcAddress; an exe
// without it = log only. SEs: drive_bar when a bar fills, drive_full when the gauge becomes full.
// Saved: the levels sidecar (TOTK_SORA_LEVELS=1) gets ,"drive":bars*100+fill,"valor":EXP,"wisdom":EXP (+ s321 forms2's
// "limit" / "master" / "final"; one tl_extra_add hook; LoK's sidecar keys); a slot without them = an empty gauge, LV1 forms. Hot reload: the process env (LoK's
// SORA_KH2_DRIVE_STATE / _VALOR_STATE / _WISDOM_STATE).
// Valor EXP: +1 per hit landed in Valor; Wisdom EXP: +1 per kill in Wisdom (not an animal). Level up: KH2's form level-up
// element (fx / sfx "form_level_up") + the exe's sora_hud_levelup panel ("LV. n  Valor" + the level's ability).
// (s321 forms2, LoK sora_limit_lv.h / sora_master_lv.h / sora_final_lv.h) Limit EXP: +1 per Limit command FINISHING move
// started in Limit Form (sys.bar 20124; sora_totk_limit.h); Master EXP: +1 per Drive orb of a kill in Master (LoK's GUESS
// mapping: 2 orbs for a small / medium enemy, 4 for a big one / boss; animals 0); Final EXP: +1 per kill in Final (not an
// animal). Their EXP tables + growth + abilities = fmlv forms 3 / 4 / 5 (Master LV4 / LV6 Air Combo Plus 163 = +1 air
// combo hit each, LoK ml_air_plus). Sidecar: + ,"limit":EXP,"master":EXP,"final":EXP (LoK's keys); hot reload: LoK's
// SORA_KH2_LIMIT_STATE / _MASTER_STATE / _FINAL_STATE. Their bodies (body_limit / _master / _final.json) are optional: a
// missing one = that form greyed (not ready), Valor + Wisdom still run.
//
// Settings (sora_totk_cfg: env, else totk.ini without TOTK_): TOTK_SORA_DRIVE=1 (default 1 = ON; 0 = OFF: nothing here runs,
// the Drive row stays greyed as before), TOTK_SORA_PARAMS_DIR=<dir> (the launcher's sora-data\params; dev default
// D:/SoraBotW/data/params), TOTK_SORA_DRIVE_MUL=<x100>, TOTK_SORA_DRIVE_LOG=0 (no line per gain),
// TOTK_SORA_DRIVE_TEST=<bars>[.<fill>] TEST AID: the gauge at the first world (e.g. 2.90 = 2 bars + 90; over any sidecar).
#pragma once
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "sora_totk_params.h"

enum { FORM_VALOR, FORM_WISDOM, FORM_LIMIT, FORM_MASTER, FORM_FINAL, FORM_ANTI, FM_NFORMS };   // (LoK FM_FORMS rows; KH2 fmlv Form = row + 1)
#define DG_ENV "SORA_KH2_DRIVE_STATE"
#define VL_ENV "SORA_KH2_VALOR_STATE"
#define WL_ENV "SORA_KH2_WISDOM_STATE"
#define LL_ENV "SORA_KH2_LIMIT_STATE"    // (s321 forms2, LoK sora_limit_lv.h)
#define ML_ENV "SORA_KH2_MASTER_STATE"   // (LoK sora_master_lv.h)
#define FF_ENV "SORA_KH2_FINAL_STATE"    // (LoK sora_final_lv.h FL_ENV)
#define AB_AIR_COMBO_PLUS 163            // (KH2 item id: Air Combo Plus, Master LV4 / LV6's fmlv Ability)
#define DV_NBODY (FORM_ANTI + 1)         // (s321 forms2) Valor .. Final's body_<form>.json (s321 anti: + body_anti.json)
#define DG_MAX_BASE 3   // KH2 new game (START_DRIVE_MAX)
#define DG_MAX_CAP 9    // KH2's BONUS_DRIVE_MAX (re:0x3EDF90)
#define FL_MAX_LV 7
#define DV_PARAMS_DEF "D:/SoraBotW/data/params"
#define AB_COMBO_PLUS 162   // (KH2 item id: Combo Plus, Valor LV4 / LV6's fmlv Ability)

// a body's combo (body_<form>.json: ptya rows + plrp combo limits + its motion slots)
#include "sora_totk_turnlock.h"   // (s322 lokgaps: the body's turn_to_lock rows, LoK's per-form table)
typedef struct { KhPtya ptya[64]; int n, combo_ground, combo_air, combo_fin, mslot_finish_v; bool ok; TlkTab tl; } DvBody;
static struct {
    int on, log, mul;
    bool loaded, ok;
    char dir[600], why[240];
    float drive_enemy, mp_drive_rate, drive_time, drive_relax;   // sstm
    int cost[FM_NFORMS];                                        // cmd Cost (bars)
    uint32_t exp_at[FM_NFORMS][FL_MAX_LV];                      // fmlv: EXP total to reach LV n+1
    uint16_t ability[FM_NFORMS][FL_MAX_LV + 1], growth[FM_NFORMS][FL_MAX_LV + 1];   // [LV]
    PjTab atkp;
    int c_id, c_sub, c_power, c_drain;
    DvBody body[DV_NBODY];                                      // Valor, Wisdom, Limit, Master, Final (s321 forms2), Anti (s321 anti)
    double test_bars;                                           // TOTK_SORA_DRIVE_TEST (< 0 off)
} DV = {.on = 1, .mul = 100, .log = 1, .test_bars = -1};

static bool dv_on(void) { return DV.on && DV.ok; }

// ---- the params (one read at init)
static bool dv_body_load(int f, const char *name) {
    DvBody *b = &DV.body[f];
    char w[200] = "", *t = pj_read(DV.dir, name, w, sizeof w);
    if (!t) { snprintf(DV.why, sizeof DV.why, "%s", w); return false; }
    const char *def = kd_member(t, "defines"), *pt = kd_member(t, "ptya");
    double cg, ca, cf, fv = -1;
    PjTab p;
    bool ok = def && pt && pj_member_num(def, "COMBO_GROUND", &cg) && pj_member_num(def, "COMBO_AIR", &ca) &&
              pj_member_num(def, "COMBO_FINISHERS", &cf) && pj_table(pt, &p, w, sizeof w);
    if (!ok) { snprintf(DV.why, sizeof DV.why, "%s/%s: defines / ptya missing (%s)", DV.dir, name, w); free(t); return false; }
    pj_member_num(def, "MSLOT_FINISH_V", &fv);
    static const char *const C[] = {"id", "type", "sub", "combo_offset", "flag", "motion", "next", "jump", "jump_max", "jump_min",
                                    "speed_min", "speed_max", "near_", "far_", "low", "high", "inner_min", "inner_max", "blend",
                                    "dist_adjust", "ability", "score"};
    int ci[22];
    for (int k = 0; k < 22; k++)
        if ((ci[k] = pj_col(&p, C[k])) < 0) { snprintf(DV.why, sizeof DV.why, "%s/%s: ptya column %s missing", DV.dir, name, C[k]); pj_free(&p); free(t); return false; }
    b->n = p.nrow > 64 ? 64 : p.nrow;
    for (int i = 0; i < b->n; i++) {
#define PV(k) pj_at(&p, i, ci[k])
        b->ptya[i] = (KhPtya){(uint8_t)PV(0), (uint8_t)PV(1), (int8_t)PV(2), (int8_t)PV(3), (uint32_t)PV(4), (uint16_t)PV(5), (uint16_t)PV(6),
                              (float)PV(7), (float)PV(8), (float)PV(9), (float)PV(10), (float)PV(11), (float)PV(12), (float)PV(13),
                              (float)PV(14), (float)PV(15), (float)PV(16), (float)PV(17), (float)PV(18), (float)PV(19),
                              (uint16_t)PV(20), (uint16_t)PV(21)};
#undef PV
    }
    b->combo_ground = (int)cg, b->combo_air = (int)ca, b->combo_fin = (int)cf, b->mslot_finish_v = (int)fv, b->ok = b->n > 0;
    char tw[120];   // (s322 lokgaps) optional: no rows = base Sora's turn_to_lock windows in that form (one line)
    if (!tlk_load(t, &b->tl, tw, sizeof tw)) LOG("[drive] %s: %s: turn_to_lock in that form = base Sora's windows", name, tw);
    pj_free(&p), free(t);
    return b->ok;
}
static bool dv_params_load(void) {
    char w[200] = "", *t = pj_read(DV.dir, "sstm.json", w, sizeof w);
    double de, mr, dt, dr;
    const char *s = t ? kd_member(t, "sstm") : NULL;
    if (!s || !pj_member_num(s, "DriveEnemy", &de) || !pj_member_num(s, "MpDriveRate", &mr) || !pj_member_num(s, "DriveTime", &dt) ||
        !pj_member_num(s, "DriveTimeRelax", &dr) || dt <= 0) {
        snprintf(DV.why, sizeof DV.why, "%s", t ? "sstm.json: DriveEnemy / MpDriveRate / DriveTime / DriveTimeRelax missing" : w);
        free(t);
        return false;
    }
    free(t);
    DV.drive_enemy = (float)de, DV.mp_drive_rate = (float)mr, DV.drive_time = (float)dt, DV.drive_relax = (float)dr;
    // fmlv: rows Form, Level, Growth, Ability, Exp (Exp = EXP from that level to the next)
    PjTab f;
    if (!pj_load_table(DV.dir, "fmlv.json", &f, DV.why, sizeof DV.why)) return false;
    int cf = pj_col(&f, "Form"), cl = pj_col(&f, "Level"), cg = pj_col(&f, "Growth"), ca = pj_col(&f, "Ability"), ce = pj_col(&f, "Exp");
    if (cf < 0 || cl < 0 || cg < 0 || ca < 0 || ce < 0) { snprintf(DV.why, sizeof DV.why, "fmlv.json: Form / Level / Growth / Ability / Exp missing"); pj_free(&f); return false; }
    for (int fm = 0; fm < FM_NFORMS; fm++) {
        uint32_t sum = 0;
        for (int lv = 1; lv <= FL_MAX_LV; lv++) {
            int r = pj_find(&f, cf, fm + 1, cl, lv, 0);
            if (r < 0) { if (fm <= FORM_WISDOM) { snprintf(DV.why, sizeof DV.why, "fmlv.json: form %d LV %d missing", fm + 1, lv); pj_free(&f); return false; } continue; }
            DV.exp_at[fm][lv - 1] = sum;
            DV.growth[fm][lv] = (uint16_t)pj_at(&f, r, cg), DV.ability[fm][lv] = (uint16_t)pj_at(&f, r, ca);
            if (lv < FL_MAX_LV) sum += (uint32_t)pj_at(&f, r, ce);
        }
    }
    pj_free(&f);
    // cmd: the forms' Drive commands' Cost (LoK FM_FORMS cost, 03system cmd rows)
    PjTab c;
    if (!pj_load_table(DV.dir, "cmd.json", &c, DV.why, sizeof DV.why)) return false;
    static const int CMD[FM_NFORMS] = {0x6, 0x7, 0x2A1, 0xB, 0xC, 0xD};
    int cid = pj_col(&c, "Id"), cc = pj_col(&c, "Cost");
    for (int fm = 0; fm < FM_NFORMS; fm++) {
        int r = cid < 0 || cc < 0 ? -1 : pj_find(&c, cid, CMD[fm], -1, 0, 0);
        if (r < 0) { snprintf(DV.why, sizeof DV.why, "cmd.json: Drive command %#x (Cost) missing", CMD[fm]); pj_free(&c); return false; }
        DV.cost[fm] = (int)pj_at(&c, r, cc);
    }
    pj_free(&c);
    if (!pj_load_table(DV.dir, "atkp.json", &DV.atkp, DV.why, sizeof DV.why)) return false;
    DV.c_id = pj_col(&DV.atkp, "Id"), DV.c_sub = pj_col(&DV.atkp, "SubId"), DV.c_power = pj_col(&DV.atkp, "Power");
    DV.c_drain = pj_col(&DV.atkp, "DriveDrain");
    if (DV.c_id < 0 || DV.c_sub < 0 || DV.c_power < 0 || DV.c_drain < 0) { snprintf(DV.why, sizeof DV.why, "atkp.json: Id / SubId / Power / DriveDrain missing"); return false; }
    if (!dv_body_load(FORM_VALOR, "body_valor.json") || !dv_body_load(FORM_WISDOM, "body_wisdom.json")) return false;
    // (s321 forms2) Limit / Master / Final: optional (an older bake without them = those forms greyed, the Drive still on).
    // Final = body_final.json (LoK's compiled sora_params_final.h), not body_final_s91.json
    static const char *const NB[4] = {"body_limit.json", "body_master.json", "body_final.json", "body_anti.json"};   // (s321 anti: + Anti's, used only with TOTK_SORA_ANTI)
    char keep[240];
    snprintf(keep, sizeof keep, "%s", DV.why);
    for (int f = FORM_LIMIT; f <= FORM_ANTI; f++)
        if (!dv_body_load(f, NB[f - FORM_LIMIT])) LOG("[drive] %s: not read (%s): that form stays greyed", NB[f - FORM_LIMIT], DV.why), DV.body[f].ok = false;
    snprintf(DV.why, sizeof DV.why, "%s", keep);
    return true;
}
// atkp (Id, SubId, the nth such row) -> a column; < 0 = none
static int dv_atkp(int id, int sub, int nth, int col) {
    int r = pj_find(&DV.atkp, DV.c_id, id, DV.c_sub, sub, nth);
    double v = pj_at(&DV.atkp, r, col);
    return r < 0 || isnan(v) ? -1 : (int)v;
}

// ---- the form levels (LoK sora_valor_lv.h / sora_wisdom_lv.h: EXP + LV, one struct per form here)
typedef struct { bool init; uint32_t exp; int queue, mul; } FlState;
static FlState VL = {.mul = 1}, WL = {.mul = 1};
static FlState LL = {.mul = 1}, ML = {.mul = 1}, FF = {.mul = 1};   // (s321 forms2: Limit, Master, Final; LoK LL / ML / FL)
static int fl_lv(int f, uint32_t exp) {
    int lv = 1;
    if (!DV.exp_at[f][1]) return 1;   // (s321 forms2: no fmlv rows for this form = LV1, never LV7)
    while (lv < FL_MAX_LV && exp >= DV.exp_at[f][lv]) lv++;
    return lv;
}
static void fl_persist(FlState *s, const char *env) {
    char b[48];
    snprintf(b, sizeof b, "v1 exp=%u", s->exp);
#ifdef _WIN32
    SetEnvironmentVariableA(env, b);
#else
    (void)env;
#endif
}
static void fl_init(FlState *s, const char *env, const char *tag, int f) {
    if (s->init) return;
    s->init = true;
#ifdef _WIN32
    char b[48];
    DWORD n = GetEnvironmentVariableA(env, b, sizeof b);
    unsigned e = 0;
    if (n && n < sizeof b && sscanf(b, "v1 exp=%u", &e) == 1) s->exp = e, LOG("[%s] hot reload: EXP %u (LV%d)", tag, s->exp, fl_lv(f, s->exp));
#else
    (void)env, (void)tag, (void)f;
#endif
}
static int vl_lv(void) { fl_init(&VL, VL_ENV, "valor", FORM_VALOR); return fl_lv(FORM_VALOR, VL.exp); }
static int wl_lv(void) { fl_init(&WL, WL_ENV, "wisdom", FORM_WISDOM); return fl_lv(FORM_WISDOM, WL.exp); }
static int ll_lv(void) { fl_init(&LL, LL_ENV, "limit", FORM_LIMIT); return fl_lv(FORM_LIMIT, LL.exp); }
static int ml_lv(void) { fl_init(&ML, ML_ENV, "master", FORM_MASTER); return fl_lv(FORM_MASTER, ML.exp); }
static int ff_lv(void) { fl_init(&FF, FF_ENV, "final", FORM_FINAL); return fl_lv(FORM_FINAL, FF.exp); }
static void fl_load(FlState *s, int f, const char *env, const char *tag, long exp, const char *why) {   // (-1 = none in the sidecar)
    fl_init(s, env, tag, f);
    uint32_t mx = DV.exp_at[f][FL_MAX_LV - 1];
    s->exp = exp < 0 ? 0 : (uint32_t)exp > mx ? mx : (uint32_t)exp;
    s->queue = 0;
    LOG("[%s] %s: EXP %u (LV%d)", tag, why, s->exp, fl_lv(f, s->exp));
    fl_persist(s, env);
}
static bool dbm_form_hold(void);   // (sora_totk_form.h: a form held by the Debug Menu earns no form EXP)
static bool fm_in_wisdom(void);
// a hit landed in Valor (LoK vl_hit)
static void vl_hit(void) {
    if (dbm_form_hold()) return;
    int lv0 = vl_lv();
    uint32_t mx = DV.exp_at[FORM_VALOR][FL_MAX_LV - 1];
    VL.exp = VL.exp + (uint32_t)VL.mul > mx ? mx : VL.exp + (uint32_t)VL.mul;
    int lv = vl_lv();
    if (lv > lv0) VL.queue += lv - lv0, LOG("[valor] LEVEL UP: Valor LV%d (EXP %u)", lv, VL.exp);
    fl_persist(&VL, VL_ENV);
}
// an enemy died with Sora's credit (LoK wl_kill; flags 2 = an animal that does not fight)
static void wl_kill(int flags) {
    if (dbm_form_hold()) return;
    if (!fm_in_wisdom() || (flags & 2)) return;
    int lv0 = wl_lv();
    uint32_t mx = DV.exp_at[FORM_WISDOM][FL_MAX_LV - 1];
    WL.exp = WL.exp + (uint32_t)WL.mul > mx ? mx : WL.exp + (uint32_t)WL.mul;
    int lv = wl_lv();
    LOG("[wisdom] kill: EXP %u (LV%d)", WL.exp, lv);
    if (lv > lv0) WL.queue += lv - lv0, LOG("[wisdom] LEVEL UP: Wisdom LV%d (EXP %u)", lv, WL.exp);
    fl_persist(&WL, WL_ENV);
}
// (s321 forms2) n EXP to a form's level state (capped at LV7's total), the level-ups queued
static void fl_add(FlState *s, int f, const char *env, const char *tag, const char *Name, uint32_t n) {
    fl_init(s, env, tag, f);
    int lv0 = fl_lv(f, s->exp);
    uint32_t mx = DV.exp_at[f][FL_MAX_LV - 1];
    s->exp = s->exp + n > mx ? mx : s->exp + n;
    int lv = fl_lv(f, s->exp);
    if (lv > lv0) s->queue += lv - lv0, LOG("[%s] LEVEL UP: %s LV%d (EXP %u)", tag, Name, lv, s->exp);
    fl_persist(s, env);
}
// (LoK ll_finish) a Limit command's finishing move started in Limit Form (sora_totk_limit.h): +1 Limit EXP
static void ll_finish(const char *what) {
    if (dbm_form_hold()) return;
    ll_lv();
    uint32_t e0 = LL.exp;
    fl_add(&LL, FORM_LIMIT, LL_ENV, "limit", "Limit", (uint32_t)LL.mul);
    LOG("[limit] finisher %s: limit EXP +%u -> EXP %u (LV%d)", what, LL.exp - e0, LL.exp, ll_lv());
}
// (LoK ml_kill) an enemy died with Sora's credit in Master (the caller, form.h fm_on_kill, checks the form): the Drive orbs
// it would drop, +1 EXP each (flags 1 boss, 2 animal)
static void ml_kill(int pct, int flags) {
    if (dbm_form_hold() || (flags & 2)) return;
    int orbs = (flags & 1) || pct > 150 ? 4 : 2;   // (LoK dg_kill's sizes: 2 small / 2 big / 4 big orbs)
    fl_add(&ML, FORM_MASTER, ML_ENV, "master", "Master", (uint32_t)(orbs * ML.mul));
    LOG("[master] kill: %d orbs -> EXP %u (LV%d)", orbs, ML.exp, ml_lv());
}
// (LoK fl_kill) an enemy died with Sora's credit in Final (the caller checks the form; not an animal): +1 Final EXP
static void ff_kill(int flags) {
    if (dbm_form_hold() || (flags & 2)) return;
    fl_add(&FF, FORM_FINAL, FF_ENV, "final", "Final", (uint32_t)FF.mul);
    LOG("[final] kill: EXP %u (LV%d)", FF.exp, ff_lv());
}
static float vl_gauge_bars(void) { return (float)(vl_lv() - 1 + 3); }   // (re:0x3C17C0: (LV - 1 + 3) bars)
static float wl_gauge_bars(void) { return (float)(wl_lv() - 1 + 3); }
static float ll_gauge_bars(void) { return (float)(ll_lv() - 1 + 3); }
static float ml_gauge_bars(void) { return (float)(ml_lv() - 1 + 3); }
static float ff_gauge_bars(void) { return (float)(ff_lv() - 1 + 3); }
// (LoK ml_air_plus) +1 air combo per Air Combo Plus row (fmlv Ability 163, LoK: LV4 / LV6) up to Master's LV
static int ml_air_plus(void) {
    int lv = ml_lv(), n = 0;
    for (int l = 1; l <= lv; l++) n += DV.ability[FORM_MASTER][l] == AB_AIR_COMBO_PLUS;
    return n;
}
// (LoK vl_combo_plus: +1 ground combo per Combo Plus at LV4 / LV6 = the fmlv rows' Ability up to his LV)
static int vl_combo_plus(void) {
    int lv = vl_lv(), n = 0;
    for (int l = 1; l <= lv; l++) n += DV.ability[FORM_VALOR][l] == AB_COMBO_PLUS;
    return n;
}
// (LoK fm_lv_bonus) sum of (form LV - 1): Valor .. Final (s321 forms2: Limit / Master / Final level too)
static int fm_lv_bonus(void) { return (vl_lv() - 1) + (wl_lv() - 1) + (ll_lv() - 1) + (ml_lv() - 1) + (ff_lv() - 1); }

// ---- the gauge (LoK sora_drive.h)
static struct {
    bool init;
    int bars, fill;   // KH2 status +0x1B1 / +0x1B0
    uint32_t points;  // total points gained (log / test)
} DG;
// (s325 sephtears / lwtears) LoK dg_max's + bss_drive_ups(BS.done): a beaten KH2 boss's Drive up (Sephiroth's bons 35, Lingering Will's
// bons 70), sora_totk_heartless.h's hl_dg_boss_ups
// (set at heartless_init whatever the keys); NULL = 0 = as before
static int (*g_dg_boss_ups)(void);
static int dg_max(void) {
    if (g_tl_devlv > 0) return DG_MAX_CAP;   // (s323 growth: LoK dg_max's devlv -> DG_MAX_DEV 9 = BONUS_DRIVE_MAX)
    int m = DG_MAX_BASE + fm_lv_bonus() + (g_dg_boss_ups ? g_dg_boss_ups() : 0);
    return m > DG_MAX_CAP ? DG_MAX_CAP : m;
}
static bool dg_full(void) { return DG.bars >= dg_max() && DG.fill >= 100; }
static int dg_points(void) { return DG.bars * 100 + DG.fill; }
static void dg_persist(void) {
#ifdef _WIN32
    char b[96];
    snprintf(b, sizeof b, "v1 bars=%d fill=%d mul=%d log=%d points=%u", DG.bars, DG.fill, DV.mul, DV.log, DG.points);
    SetEnvironmentVariableA(DG_ENV, b);
#endif
}
static void dg_init(void) {
    if (DG.init) return;
    DG.init = true;
#ifdef _WIN32
    char b[96];
    DWORD n = GetEnvironmentVariableA(DG_ENV, b, sizeof b);
    int ba = 0, fi = 0, mu = 100, lg = 1;
    unsigned pt = 0;
    if (n && n < sizeof b && sscanf(b, "v1 bars=%d fill=%d mul=%d log=%d points=%u", &ba, &fi, &mu, &lg, &pt) == 5) {
        DG.bars = ba, DG.fill = fi, DG.points = pt;
        LOG("[drive] hot reload: %d bars + %d (max %d)", DG.bars, DG.fill, dg_max());
    }
#endif
}
#ifndef DV_HOST_TEST
int sora_sfx_event(const char *name, float gain);
#endif
// a bar filled / the gauge became full: KH2's SEs (the HUD plays its own bar-up and full animations)
static void dg_changed(int bars0, bool full0, const char *why) {
    bool full = dg_full();
    if (full && !full0) sora_sfx_event("drive_full", 1.0f);
    else if (DG.bars > bars0) sora_sfx_event("drive_bar", 1.0f);
    if (DV.log || DG.bars != bars0 || full != full0)
        LOG("[drive] gauge %d bars + %d (max %d) after %s%s", DG.bars, DG.fill, dg_max(), why, full && !full0 ? " FULL" : DG.bars > bars0 ? " BAR" : "");
    dg_persist();
}
// re:0x3C0AD0 drive_add: fill += points with the bar carry; a full gauge holds fill 100
static void dg_add(int points, const char *why) {
    dg_init();
    int bars0 = DG.bars, v = DG.fill + points;
    bool full0 = dg_full();
    if (points < 0) {
        if (v < 0) {
            if (DG.bars > 0) DG.bars--, DG.fill = v + 100;
            else DG.fill = 0;
        } else DG.fill = v;
    } else {
        while (v > 99) {
            if (DG.bars >= dg_max()) { v = 100; break; }
            DG.bars++;
            if (DG.bars >= dg_max()) { v = 100; break; }
            v -= 100;
        }
        DG.fill = v;
        DG.points += (uint32_t)points;
    }
    dg_changed(bars0, full0, why);
}
static bool fm_in_form(void);
// (s321 s1, sora_totk_summon.h; NULL = no summons) KH2's drive state 3 while a summon is out (LoK sm_out): no Drive gain, a
// hit Sora lands refills the summon's gauge instead (drain x DriveEnemy, LoK su_refill), the summon's gauge on the plate
static bool (*g_dg_sm_out)(void);
static void (*g_dg_sm_refill)(float drain);
static bool (*g_dg_sm_plate)(int *state, int *bars, int *fill, int *max);
// re:0x3A9CF0 drive_gain (normal state): x MpDriveRate during MP Charge, x the mul, truncated
static void dg_gain(float x, const char *why) {
    if (!dv_on() || fm_in_form()) return;   // (in a form KH2's gains go to the form gauge: none, as LoK)
    if (g_dg_sm_out && g_dg_sm_out()) return;   // (s321 s1: a summon is out, LoK)
    if (mp_charging()) x *= DV.mp_drive_rate;
    x *= (float)DV.mul / 100.0f;
    int p = (int)x;
    if (p > 0) dg_add(p, why);
    else if (DV.log) LOG("[drive] %s: %.2f points -> 0 (truncated)", why, x);
}
// LoK's DG_DRAIN keys (the atkp rows Sora's blade windows + spells use); the drain itself = atkp.json DriveDrain. Pseudo
// keys 50200 + (Lv - 2) * 10 + wave = Fira / Firaga's tier rows (Id 502, SubId, the nth row with that SubId; LoK s88)
static const uint16_t DG_KEYS[] = {126, 127, 128, 147, 130, 129, 131, 132, 133, 134, 170, 890, 1007, 1898, 1899, 968, 975, 876,
                                   1896, 1897, 1582, 1583, 909, 1131, 963, 967, 915, 916, 917, 927, 1882, 248, 250, 502,
                                   658, 574, 576, 578, 667, 668, 669};
static const struct { uint16_t key, id, sub, nth; } DG_PSEUDO[] = {
    {50200, 502, 512, 0}, {50201, 502, 513, 0}, {50202, 502, 515, 0}, {50210, 502, 1024, 0}, {50211, 502, 1024, 1}, {50212, 502, 1028, 0}};
static int dg_drain(int key) {   // -1 = not a Drive key (LoK: no Drive for it)
    for (size_t i = 0; i < sizeof DG_PSEUDO / sizeof *DG_PSEUDO; i++)
        if (DG_PSEUDO[i].key == key) return dv_atkp(DG_PSEUDO[i].id, DG_PSEUDO[i].sub, DG_PSEUDO[i].nth, DV.c_drain);
    for (size_t i = 0; i < sizeof DG_KEYS / sizeof *DG_KEYS; i++)
        if (DG_KEYS[i] == key) return dv_atkp(key, 0, 0, DV.c_drain);
    return -1;
}
// re:0x3A8800 hit_dealt: a hit Sora landed (atkp row of the window / spell); Tears has no boss flag: every enemy common (GUESS)
static void dg_hit(int atkp) {
    if (!dv_on()) return;
    int d = dg_drain(atkp);
    if (d >= 0) {
        char why[48];
        snprintf(why, sizeof why, "hit atkp %d drain %d", atkp, d);
        if (g_dg_sm_out && g_dg_sm_out()) { if (g_dg_sm_refill) g_dg_sm_refill((float)d * DV.drive_enemy); return; }   // (s321 s1, LoK)
        dg_gain((float)d * DV.drive_enemy, why);
        return;
    }
    static int unknown[16], nunk;
    for (int i = 0; i < nunk; i++) if (unknown[i] == atkp) return;
    if (nunk < 16) unknown[nunk++] = atkp;
    LOG("[drive] atkp %d not in DG_DRAIN: no Drive for it", atkp);
}
// a kill (LoK sl_kill -> dg_kill): Drive orbs by size (LoK GUESS amounts); flags 1 boss, 2 animal
static void dg_kill(int pct, int flags) {
    if (!dv_on() || (flags & 2)) return;
    int pts = (flags & 1) || pct > 150 ? 12 : pct > 100 ? 6 : 2;
    char why[48];
    snprintf(why, sizeof why, "kill orbs (pct %d%s)", pct, flags & 1 ? " boss" : "");
    dg_gain((float)pts, why);
}
// the sidecar's value: -1 = no "drive" in it -> empty
static void dg_load_points(long p, const char *why) {
    dg_init();
    if (p < 0) p = 0;
    int mx = dg_max();
    DG.bars = (int)(p / 100), DG.fill = (int)(p % 100);
    if (DG.bars >= mx) DG.bars = mx, DG.fill = 100;
    LOG("[drive] %s: %d bars + %d (max %d)", why, DG.bars, DG.fill, mx);
    dg_persist();
}
// (s320 drive2; LoK sora_form.h fm_other + sora.c's Link-state branch) a form on an update Sora does not drive (Link's own
// state: climb / swim / ride / down, Link at 0 life, a load): st = FM_BASE 0 / FM_CHANGE 1 / FM_FORM 2 (sora_totk_form.h),
// away = not driven, hard = a load, or Link dead without the dying pose (LoK g_fm_keep_dying 1: the form's body rides the
// death pose, the revert waits for its end / the Game Over screen / the load).
// -> DVA_DRIVEN (the form runs: gauge down), DVA_HOLD (LoK s70 user: the form keeps its body, the gauge holds),
// DVA_REVERT_HARD ("dead / loading", no fx), DVA_REVERT_CHANGE (a CHANGEFORM cut by Link's own state)
enum { DVA_DRIVEN, DVA_HOLD, DVA_REVERT_HARD, DVA_REVERT_CHANGE };
static int dv_away_rule(int st, bool away, bool hard) {
    if (st == 0) return DVA_DRIVEN;
    if (hard) return DVA_REVERT_HARD;
    if (!away) return DVA_DRIVEN;
    return st == 1 ? DVA_REVERT_CHANGE : DVA_HOLD;
}
static void dg_set(int bars, int fill, const char *why) {   // (LoK live "drive": the Debug row / test aid)
    int mx = dg_max(), b0 = DG.bars;
    bool f0 = dg_full();
    DG.bars = bars < 0 ? 0 : bars > mx ? mx : bars, DG.fill = DG.bars >= mx ? 100 : fill < 0 ? 0 : fill > 99 ? 99 : fill;
    dg_changed(b0, f0, why);
}

// ---- the sidecar (one hook, LoK's three keys)
// (s320 drive2, review #5; LoK sora_dbgmenu.h dbm_suspend / dbm_resume, :28 / :836) the Debug Menu's Infinite Drive never
// reaches the save: sora_totk_form.h sets these while TOTK_SORA_DRIVE is on. g_dv_side_drive = the "drive" a save writes
// (Infinite Drive ON: the gauge from before it went on); g_dv_side_loaded = after a load set the gauge (Infinite Drive ON:
// that slot's gauge is the new "before", the refill comes back the next update). NULL = the live gauge, as before.
static int (*g_dv_side_drive)(void);
static void (*g_dv_side_loaded)(const char *why);
static void dv_side_out(FILE *f) {
    fprintf(f, ",\"drive\":%d,\"valor\":%u,\"wisdom\":%u,\"limit\":%u,\"master\":%u,\"final\":%u",
            g_dv_side_drive ? g_dv_side_drive() : dg_points(), VL.exp, WL.exp, LL.exp, ML.exp, FF.exp);
}
static void dv_side_in(const char *json, int found, const char *why) {
    long d = -1, v = -1, w = -1, l = -1, m = -1, fi = -1;
    if (found && *json == '{') {
        if (!kd_int(json, "drive", 0, 100000, &d)) d = -1;
        if (!kd_int(json, "valor", 0, 0x7fffffffL, &v)) v = -1;
        if (!kd_int(json, "wisdom", 0, 0x7fffffffL, &w)) w = -1;
        if (!kd_int(json, "limit", 0, 0x7fffffffL, &l)) l = -1;   // (s321 forms2: LoK's keys; an older sidecar = LV1)
        if (!kd_int(json, "master", 0, 0x7fffffffL, &m)) m = -1;
        if (!kd_int(json, "final", 0, 0x7fffffffL, &fi)) fi = -1;
    }
    char b[160];
    snprintf(b, sizeof b, "%s%s", why, found ? "" : " (no sidecar: empty gauge, forms LV1)");
    fl_load(&VL, FORM_VALOR, VL_ENV, "valor", v, b);   // (the form LVs first: the gauge's max follows them)
    fl_load(&WL, FORM_WISDOM, WL_ENV, "wisdom", w, b);
    fl_load(&LL, FORM_LIMIT, LL_ENV, "limit", l, b);
    fl_load(&ML, FORM_MASTER, ML_ENV, "master", m, b);
    fl_load(&FF, FORM_FINAL, FF_ENV, "final", fi, b);
    dg_load_points(d, b);
    if (g_dv_side_loaded) g_dv_side_loaded(b);
}

// ---- the exe's optional calls (looked up by name: an exe without one still loads this driver; NULL = log only)
// (the LoK type, same layout as the exe's: runtime/sora_hud.h of hud2 = Sora in BotW's SoraHudLevelUp)
typedef struct { int level, n_lines; uint32_t line[2], name; } DvLevelUp;
static struct {
    void (*hud_drive)(int state, int bars, int fill, int max_bars);   // hud2 sora_hud_drive (LoK's signature)
    void (*menu_top)(int slot, int label);                            // hud2 sora_hud_menu_top
    void (*levelup)(const DvLevelUp *u);                              // hud2 sora_hud_levelup
    int (*fx_alive)(int h);
    void (*fx_move)(int h, const float *p, float yaw);
    void (*fx_kill)(int h);
    void (*fx_fadeout)(int h, float frames);
} DVX;
static void dvx_bind(void) {
#ifndef DV_HOST_TEST
    HMODULE x = GetModuleHandleA(NULL);
    DVX.hud_drive = (void (*)(int, int, int, int))(void *)GetProcAddress(x, "sora_hud_drive");
    DVX.menu_top = (void (*)(int, int))(void *)GetProcAddress(x, "sora_hud_menu_top");
    DVX.levelup = (void (*)(const DvLevelUp *))(void *)GetProcAddress(x, "sora_hud_levelup");
    DVX.fx_alive = (int (*)(int))(void *)GetProcAddress(x, "sora_fx_alive");
    DVX.fx_move = (void (*)(int, const float *, float))(void *)GetProcAddress(x, "sora_fx_move");
    DVX.fx_kill = (void (*)(int))(void *)GetProcAddress(x, "sora_fx_kill");
    DVX.fx_fadeout = (void (*)(int, float))(void *)GetProcAddress(x, "sora_fx_fadeout");
#endif
}
static bool dv_fx_alive(int h) { return h >= 0 && DVX.fx_alive && DVX.fx_alive(h); }
static void dv_fx_move(int h, const float p[3], float yaw) { if (h >= 0 && DVX.fx_move) DVX.fx_move(h, p, yaw); }
static void dv_fx_kill(int h) { if (h >= 0 && DVX.fx_kill) DVX.fx_kill(h); }
static void dv_fx_fadeout(int h, float f) { if (h >= 0 && DVX.fx_fadeout) DVX.fx_fadeout(h, f); else dv_fx_kill(h); }

// ---- KH2's level-up panel + burst for a form (LoK sl_form_lvup_hud + vl_show / wl_show)
#define DV_LVUP_ABILITY(item) (0x10000u + (uint32_t)(item))
#define DV_LVUP_NAME_FORM(form) (0x200u + (uint32_t)(form))
// the growth ability's item id at growth level g >= 1 (LoK s89 table: Valor High Jump 94.., Wisdom Quick Run 98.., Limit
// Dodge Roll 564.., Master Aerial Dodge 102.., Final Glide 106..; ids = keys of the exe's lvup.bin, not stats)
static const uint16_t FL_GROW_ITEM[5] = {94, 98, 564, 102, 106};
// the ability line of form f's level l (LoK AB[form][l]: the fmlv row's Ability, else on a growth level the growth item
// it raised; 0 = none)
static int fl_lvup_item(int f, int l) {
    if (f < 0 || f > FORM_FINAL || l < 2 || l > FL_MAX_LV) return 0;
    return DV.ability[f][l] ? DV.ability[f][l] : DV.growth[f][l] > DV.growth[f][l - 1] ? FL_GROW_ITEM[f] + DV.growth[f][l] - 2 : 0;
}
static void dv_form_lvup_hud(int f, int lv, int n) {
    void (*fn)(const DvLevelUp *) = DVX.levelup;
    if (!fn || f < 0 || f > FORM_FINAL) return;
    for (int l = lv - n + 1; l <= lv; l++) {
        if (l < 2 || l > FL_MAX_LV) continue;
        int ab = fl_lvup_item(f, l);
        DvLevelUp u = {.level = l, .n_lines = ab ? 1 : 0, .line = {DV_LVUP_ABILITY(ab)}, .name = DV_LVUP_NAME_FORM(f + 1)};
        fn(&u);
    }
}
#ifndef DV_HOST_TEST
int sora_sfx_id(const char *name);
#endif
static void fl_show(FlState *s, int f, const char *tag, int *h, const float feet[3], float face) {
    float ctr[3] = {feet[0], feet[1] + 90 * KH_SCALE, feet[2]};
    if (*h >= 0) { if (dv_fx_alive(*h)) dv_fx_move(*h, ctr, face); else *h = -1; }
    if (!s->queue) return;
    int n = s->queue;
    s->queue = 0;
    *h = sora_fx_event("form_level_up", ctr, face, KH_SCALE);
    bool se = sora_sfx_id("form_level_up") >= 0;
    if (se) sora_sfx_event("form_level_up", 1.0f);
    dv_form_lvup_hud(f, fl_lv(f, s->exp), n);
    LOG("[%s] level-up shown (%d): fx %s, se %s", tag, n, *h >= 0 ? "system.16" : "MISSING (fx pack)", se ? "se000 #26" : "MISSING (sfx pack)");
}

// ---- the HUD (LoK dg_hud: every update with sora_hud_set)
static bool fm_gauge(int *bars, int *fill, int *max);
static void dg_hud(void) {
    if (!dv_on()) return;
    dg_init();
    void (*fn)(int, int, int, int) = DVX.hud_drive;
    {   // the max moved: a form level-up / a load
        static int last;
        int mx = dg_max();
        if (last && mx != last) {
            LOG("[drive] max %d -> %d bars (form levels +%d, boss Drive ups +%d)", last, mx, fm_lv_bonus(), g_dg_boss_ups ? g_dg_boss_ups() : 0);
            if (mx > last) dg_add(0, "drive max up");   // (KH2 re:0x3EDF90: drive_add(0) after the max rises)
        }
        last = mx;
    }
    if (DG.bars > dg_max()) DG.bars = dg_max(), DG.fill = 100;
    int fb, ff, fmx;
    int st;
    if (fn && fm_gauge(&fb, &ff, &fmx)) fn(1, fb, ff, fmx);   // (in a form: its own gauge on the plate)
    else if (fn && g_dg_sm_plate && g_dg_sm_plate(&st, &fb, &ff, &fmx)) fn(st, fb, ff, fmx);   // (s321 s1: the summon's gauge, LoK)
    else if (fn) fn(1, DG.bars, DG.fill, dg_max());
}

// ---- init (drive_init, from sora_totk.c's init chain after levels_init)
static void dv_init(void) {
    const char *e;
    if ((e = sora_totk_cfg("TOTK_SORA_DRIVE")) && *e) DV.on = *e == '1';
    if ((e = sora_totk_cfg("TOTK_SORA_DRIVE_LOG")) && *e) DV.log = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_DRIVE_MUL")) && *e) DV.mul = atoi(e) < 0 ? 0 : atoi(e);
    if ((e = sora_totk_cfg("TOTK_SORA_DRIVE_TEST")) && *e) DV.test_bars = atof(e);
    e = sora_totk_cfg("TOTK_SORA_PARAMS_DIR");
    snprintf(DV.dir, sizeof DV.dir, "%s", e && *e ? e : DV_PARAMS_DEF);
    if (!DV.on) { LOG("[drive] off (TOTK_SORA_DRIVE=1 = KH2's Drive gauge + Drive Forms)"); return; }
    DV.loaded = true;
    DV.ok = dv_params_load();
    if (!DV.ok) { LOG("[drive] OFF: KH2 params not read (%s; TOTK_SORA_PARAMS_DIR)", DV.why); return; }
    tl_extra_add("drive", dv_side_out, dv_side_in);
    dg_init();
    dvx_bind();
    LOG("[drive] ON: params %s: DriveEnemy %.2f MpDriveRate %.1f DriveTime %.0f Relax %.2f; costs Valor %d Wisdom %d Limit %d "
        "Master %d Final %d Anti %d; Valor EXP LV2..7 %u/%u/%u/%u/%u/%u, Wisdom %u/%u/%u/%u/%u/%u; Valor ptya %d (combo %d/%d/%d), "
        "Wisdom ptya %d (combo %d/%d/%d); Limit / Master / Final bodies %d/%d/%d; gauge %d bars + %d (max %d)%s",
        DV.dir, DV.drive_enemy, DV.mp_drive_rate, DV.drive_time, DV.drive_relax, DV.cost[0], DV.cost[1], DV.cost[2], DV.cost[3],
        DV.cost[4], DV.cost[5], DV.exp_at[0][1], DV.exp_at[0][2], DV.exp_at[0][3], DV.exp_at[0][4], DV.exp_at[0][5], DV.exp_at[0][6],
        DV.exp_at[1][1], DV.exp_at[1][2], DV.exp_at[1][3], DV.exp_at[1][4], DV.exp_at[1][5], DV.exp_at[1][6], DV.body[0].n,
        DV.body[0].combo_ground, DV.body[0].combo_air, DV.body[0].combo_fin, DV.body[1].n, DV.body[1].combo_ground,
        DV.body[1].combo_air, DV.body[1].combo_fin, DV.body[FORM_LIMIT].n, DV.body[FORM_MASTER].n, DV.body[FORM_FINAL].n, DG.bars, DG.fill,
        dg_max(), TL.on ? "" : "; levels off (TOTK_SORA_LEVELS=0): the gauge + form EXP are not saved");
    LOG("[drive] exe calls: sora_hud_drive %s, sora_hud_menu_top %s, sora_hud_levelup %s, fx move %s",
        DVX.hud_drive ? "yes" : "NO (the gauge = log only until an exe with hud2's exports)", DVX.menu_top ? "yes" : "NO (the Drive slot keeps its label)",
        DVX.levelup ? "yes" : "NO (no form level-up panel)", DVX.fx_move ? "yes" : "NO");
}
// every world update: the test aid 2 s into the first world (after the levels sidecar's read)
static void dv_world(double t) {
    static bool done;
    static double t0 = -1;
    if (done || !dv_on()) return;
    if (t0 < 0) t0 = t;
    if (t - t0 < 2.0) return;
    done = true;
    if (DV.test_bars >= 0) {
        int b = (int)DV.test_bars, f = (int)lround((DV.test_bars - b) * 100);
        dg_set(b, f, "TEST AID TOTK_SORA_DRIVE_TEST");
    }
}
