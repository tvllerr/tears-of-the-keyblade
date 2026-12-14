// Sora in TotK (Tears of the Keyblade), s321 s1: KH2's SUMMONS, a port of Legend of Kairi (sw-a41) runtime/sora_summon.h +
// sora_summon_tbl.h + sora_summon_pp.h + sora_summon_tink.h + sora_sumlv.h (+ sora_sumlv_late.h). The menu side (page 2, the
// Summon list, the HUD, the unlocks, the Debug row) is sora_totk_summon_menu.h, included at the end. Notes: recon/s321/S321_HELPER_S1.md.
//
// What LoK does (and this does the same):
//   * Chicken Little (cmd 447), Stitch (88, built but PARKED: never in the Summon list, LoK SMN.own_st 0), Genie (89),
//     Peter Pan (306) + Tinker Bell. Each = two draw actors: his body + "call", a second actor wearing Sora's own model
//     (TOTK_SORA_MODEL, default D:/SoraBotW/data/sora_model.bin) for Sora's call motions 252 / 253 (<k>call_pose.bin).
//   * cast (sm_gate): 3 Drive bars (cmd.json Cost of the cast command), Donald AND Goofy present (the party hook, below),
//     Sora is the body (not a Drive Form), on the ground, not mid-action, no event. The summon absorbs both members.
//   * Sora plays the call (252) on the call actor while the summon plays his entry (231); then he follows Sora (idle / walk /
//     run), fights the nearest enemy (his attack windows), and when the gauge runs out he leaves (232 / a puff).
//   * the gauge = (Summon LV + 3) bars x sstm DriveTime, drained x1 in battle, x DriveTimeRelax out of it (LoK FM_RELAX);
//     shown on the Drive plate (state 2 = KH2's summon plate). Hits Sora lands while it is out refill it (atkp DriveDrain x
//     DriveEnemy x ChangeTimeAddRate). 1 Summon EXP per whole bar drained; LV cap by the charms owned (sumlv below).
//   * Peter Pan: Tinker Bell flies in with his call (her 231), then a light orbits Sora and heals 5 quarter hearts every 300
//     KH frames until he leaves. Genie: a random owned Drive-Form version (Valor / Wisdom / Master / Final).
//   * Summon Limits (FPS Mode, Ohana!, Never Land, Genie's) are job S2: the g_sml hooks below (NULL = not built: the
//     Limit row is greyed while a summon is out).
// Q-C rule (s321): every number from a KH2 DATA file comes from the bake (sora-data/params): the cast Cost (cmd.json), the
// gauge numbers (sstm.json DriveTime / DriveTimeRelax / ChangeTimeAddRate / DriveEnemy), the Summon EXP table (fmlv.json form 0),
// the atkp rows of the hits (atkp.json Power / EnemyReaction / KnockbackStrength1 / 2 / Interval), the effect cues
// (summon_cues.json, all four summons + fxse), Peter Pan's / Stitch's hit windows (their motion bake: Peter's RB_ATTACK runs
// split by the row's Interval, Stitch's shot triggers id 7 p1 1000 at [f, f + 2]). In code: structural ids (mset slots, cmd /
// atkp ids, cmd.bin labels), KH2 EXE facts (Stitch's 2 shots per arm 0 / 1 trigger re:0x1C9920, the cap rule rva 40d680, the
// party bands re:0x1B41A0) and LoK's GUESSes (Chicken Little's windows, reach numbers, search / leash, the follow spot).
//
// Keys: TOTK_SORA_SUMMON (default 1 = LoK since the s321 s1 live PASS; 0 = off, as before), _SUMMON_MENU 1, _SUMMON_DMG 100 (%), _SUMMON_LOG 1 (the
// per-hit "[summon] dmg" / "HIT" lines, LoK slog; on here), _TINKFX 1, _TINKHEAL 1, _TINKLOG 0.
// TEST AIDS: TOTK_SORA_SCALL=1|2|3|4 (LoK scall: Chicken Little / Stitch / Genie / Peter Pan cast once as soon as Sora stands,
// no gauge / party gate), TOTK_SORA_SDONE=<s> (dismiss <s> seconds after the call is over), TOTK_SORA_SOWN / _SOWNST / _SOWNGN /
// _SOWNPP = -1 (the real rule) | 0 | 1, TOTK_SORA_SGVER=1..4 (Genie's version at the next cast).
// Host test: summon_test.c (SORA_SM_HOST: only the pure part, no game calls).
#pragma once
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// ======================================================================================== the pure part (host-tested)
#define SM_NDEF 4
#define SM_MAXWIN 16
#define SM_MAXCUE 160    // (LoK: Genie has 127 cue rows)
#define SM_MAXFXSE 48
#define SM_BONE_ROOT 0x4000
enum { SMC_SUMMON, SMC_SORA };                  // cue who (LoK sora_summon_fx.h)
enum { SMC_FX, SMC_SFX, SMC_VOICE };            // cue kind
enum { SMU_GLIDER = -1 };                       // unlock: the paraglider; >= 0 = that Regional Phenomena temple bit (form.h FM_TEMPLES)
enum { SMW_CODE, SMW_BITS, SMW_SHOTS };         // where an attack's windows come from (code = LoK GUESS; bits / shots = the motion bake)
typedef struct { float a, b; int power, n; int atkp, react, kb1, kb2; } SmHitW;   // LoK SmHitW
typedef struct { int slot, nwin, src, atkp; SmHitW win[SM_MAXWIN]; } SmAtk;      // src / atkp: (Tears) how the windows are filled
typedef struct { int slot, frame, who, kind, guess, bone; char name[24]; } SmCue;
typedef struct { char fx[24], se[24]; float wait; } SmFxSe;
typedef struct {
    const char *name, *key;                                   // menu row / logs; the file key (forms/<key>_*.bin, summon_cues set)
    int need;                                                 // draw actors the exe must have (LoK)
    int idle, walk, run, entry, exit, call, call_end, exit_cue;
    float exit_frames;
    int natk;
    SmAtk atk[4];
    float shape, stop_cm, atk_cm, hit_r_cm, hit_dy_cm;        // LoK GUESS reach numbers
    int atkp, react, kb1, kb2;                                // atkp > 0: react / kb from atkp.json at load
    int ranged, entry_shift;
    float start_left, start_ahead;
    int cast_cmd, limit_cmd, fps, ohana, unlock, sfx_base, loop_from, limit_label, tink, genie, attach, neverland;
    int label;                                                // cmd.bin label of his Summon-list row (sora_hud_menu_page sub_label)
    // filled at load
    int cost;                                                 // cmd.json Cost of cast_cmd (-1 = not read)
    SmCue *cues;
    int ncues;
    SmFxSe *fxse;
    int nfxse;
    bool win_ok;                                              // the derived windows were read
} SmDef;
// LoK sora_summon_tbl.h SM_DEF, the same rows; numbers from KH2 data files are left 0 here and read by sm_table_load
static SmDef SM_DEF[SM_NDEF] = {
    {   // 0: Chicken Little (P_EX350). LoK's windows are GUESS (no KH2 hit data in his mset): they stay in code
        .name = "Chicken Little", .key = "chicken", .need = 16,
        .idle = 0, .walk = 1, .run = 2, .entry = 231, .exit = 232, .call = 252, .call_end = 253, .exit_cue = 0, .exit_frames = 0,
        .natk = 3,
        .atk = {{.slot = 201, .nwin = 1, .src = SMW_CODE, .win = {{.a = 26, .b = 44, .power = 60}}},
                {.slot = 202, .nwin = 1, .src = SMW_CODE, .win = {{.a = 14, .b = 34, .power = 60}}},
                {.slot = 203, .nwin = 1, .src = SMW_CODE, .win = {{.a = 16, .b = 38, .power = 100}}}},
        .shape = 0.30f, .stop_cm = 200.0f, .atk_cm = 220.0f, .hit_r_cm = 260.0f, .hit_dy_cm = 260.0f,
        .start_left = 190.0f, .start_ahead = 5.0f,
        .cast_cmd = 447, .limit_cmd = 529, .fps = 1, .unlock = SMU_GLIDER, .label = 45,
    },
    {   // 1: Stitch (N_HB040_BTL). Windows = his mset's own SHOT triggers (id 7 p1 1000; p2 = the arm) at [f, f + 2], power = atkp 883
        .name = "Stitch", .key = "stitch", .need = 18,
        .idle = 0, .walk = 0, .run = 0, .entry = 231, .exit = -1, .call = 252, .call_end = 253, .exit_cue = 232, .exit_frames = 30.0f,
        .natk = 3,
        .atk = {{.slot = 201, .src = SMW_SHOTS, .atkp = 883}, {.slot = 202, .src = SMW_SHOTS, .atkp = 883},
                {.slot = 206, .src = SMW_SHOTS, .atkp = 883}, {.slot = 242, .src = SMW_SHOTS, .atkp = 883}},
        .atkp = 883,
        .shape = 0.22f, .stop_cm = 450.0f, .atk_cm = 520.0f, .hit_r_cm = 700.0f, .hit_dy_cm = 400.0f, .ranged = 1,
        .entry_shift = 1, .start_left = 100.0f, .start_ahead = 150.0f,
        .cast_cmd = 88, .limit_cmd = 519, .ohana = 1, .unlock = 2, .label = 51,   // (Water temple: Stitch's charm; PARKED)
    },
    {   // 2: Genie (P_AL010). No attack state of his own (LoK natk 0): he follows; his versions = sora_draw_actor_blade group alts
        .name = "Genie", .key = "genie", .need = 20,
        .idle = 0, .walk = 152, .run = 152, .entry = 231, .exit = -1, .call = 252, .call_end = -1, .exit_cue = 900, .exit_frames = 30.0f,
        .natk = 0,
        .shape = 0.45f, .stop_cm = 200.0f, .atk_cm = 220.0f, .hit_r_cm = 260.0f, .hit_dy_cm = 260.0f,
        .entry_shift = 1, .attach = 1,
        .cast_cmd = 89, .limit_cmd = 542, .unlock = 3, .sfx_base = 97000, .genie = 1, .limit_label = 68, .label = 58,   // (Lightning)
    },
    {   // 3: Peter Pan (P_EX330) + Tinker Bell (P_EX340). Windows = his mset's RB_ATTACK runs, each window's own atkp row (690 /
        // 691 / 1135; 1135's Interval splits its run: a re-hit every Interval frames)
        .name = "Peter Pan", .key = "peterpan", .need = 23,
        .idle = 0, .walk = 161, .run = 165, .entry = 231, .exit = -1, .call = 252, .call_end = -1, .exit_cue = 900, .exit_frames = 30.0f,
        .natk = 3,
        .atk = {{.slot = 201, .src = SMW_BITS, .atkp = 690}, {.slot = 202, .src = SMW_BITS, .atkp = 691}, {.slot = 203, .src = SMW_BITS, .atkp = 1135}},
        .atkp = 690,
        .shape = 0.25f, .stop_cm = 130.0f, .atk_cm = 170.0f, .hit_r_cm = 230.0f, .hit_dy_cm = 300.0f,
        .entry_shift = 1, .attach = 1,
        .cast_cmd = 306, .limit_cmd = 468, .neverland = 1, .unlock = 0, .sfx_base = 95000, .loop_from = 1, .tink = 1,
        .limit_label = 59, .label = 57,   // (Wind)
    },
};
static int g_sm_def;   // the row that is out / being cast
#define SMD() (&SM_DEF[g_sm_def])
#define SM_RB_ATTACK (1u << 23)   // (sora_params.h RB_ATTACK: the bake's range-trigger bit of a hit window)

// (Peter Pan) an attack's windows from its motion bits: each run of RB_ATTACK frames [s, e]; e = the motion's end when the run
// reaches its last frame (LoK 203: 73-78 of 78 frames); Interval > 0 splits a run into [s, s + Interval - 1] pieces (re-hits).
// power / react / kb = the atkp row. Returns the count (<= max).
static int sm_bits_windows(const uint32_t *bits, int frames, int interval, const SmHitW *row, SmHitW *out, int max) {
    int n = 0;
    for (int f = 0; f < frames && n < max;) {
        if (!(bits[f] & SM_RB_ATTACK)) { f++; continue; }
        int s = f;
        while (f < frames && (bits[f] & SM_RB_ATTACK)) f++;
        int e = f >= frames ? frames : f - 1;
        for (int a = s; a <= e && n < max; a += interval > 0 ? interval : e - s + 1) {
            int b = interval > 0 && a + interval - 1 < e ? a + interval - 1 : e;
            out[n] = *row, out[n].a = (float)a, out[n].b = (float)b, out[n].n = 1, n++;
        }
    }
    return n;
}
// (Stitch) an attack's windows from its frame triggers (8 bytes each: u16 frame, u8 id, u8 n, i16 p1, i16 p2): id 7 p1 1000 =
// trap_stitch_shot_effect (his bdx) -> [f, f + 2]; KH2 fires 2 shots per trigger of arm 0 / 1 (re:0x1C9920), else 1
static int sm_shot_windows(const uint8_t *ft, int nft, const SmHitW *row, SmHitW *out, int max) {
    int n = 0;
    for (int k = 0; k < nft && n < max; k++) {
        uint16_t f;
        int16_t p1, p2;
        memcpy(&f, ft + 8 * k, 2), memcpy(&p1, ft + 8 * k + 4, 2), memcpy(&p2, ft + 8 * k + 6, 2);
        if (ft[8 * k + 2] != 7 || p1 != 1000) continue;
        out[n] = *row, out[n].a = (float)f, out[n].b = (float)f + 2, out[n].n = p2 == 0 || p2 == 1 ? 2 : 1, n++;
    }
    return n;
}

// summon_cues.json (params_bake.py): {"sets": {"<key>": [[slot, frame, "SMC_SUMMON"|"SMC_SORA", "SMC_FX"|"SMC_SFX"|"SMC_VOICE",
// guess, bone, "name"], ...]}, "fxse": {"<key>": [["fx", "se", wait], ...]}} -> rows; -1 = no such set / bad
static const char *sm_jstr(const char *p, char *out, size_t n) {   // p at '"' -> out, after it (NULL = bad)
    const char *e = kd_skip_str(p);
    if (!e) return NULL;
    size_t l = (size_t)(e - 1 - (p + 1));
    if (l >= n) l = n - 1;
    memcpy(out, p + 1, l), out[l] = 0;
    return e;
}
static const char *sm_jnext(const char *p) { p = kd_ws(p); return *p == ',' ? kd_ws(p + 1) : p; }
static int sm_cues_parse(const char *doc, const char *key, SmCue *out, int max) {
    const char *sets = kd_member(doc, "sets"), *a = sets ? kd_member(sets, key) : NULL;
    if (!a || *(a = kd_ws(a)) != '[') return -1;
    const char *p = kd_ws(a + 1);
    int n = 0;
    while (*p == '[') {
        if (n >= max) return -1;
        SmCue *c = &out[n];
        memset(c, 0, sizeof *c);
        double v[2];
        const char *e;
        p = kd_ws(p + 1);
        for (int i = 0; i < 2; i++) { v[i] = pj_num_at(p, &e); if (!e || isnan(v[i])) return -1; p = sm_jnext(e); }
        char who[16], kind[16];
        if (*p != '"' || !(p = sm_jstr(p, who, sizeof who))) return -1;
        p = sm_jnext(p);
        if (*p != '"' || !(p = sm_jstr(p, kind, sizeof kind))) return -1;
        p = sm_jnext(p);
        double g = pj_num_at(p, &e);
        if (!e || isnan(g)) return -1;
        p = sm_jnext(e);
        double b = pj_num_at(p, &e);
        if (!e || isnan(b)) return -1;
        p = sm_jnext(e);
        if (*p != '"' || !(p = sm_jstr(p, c->name, sizeof c->name))) return -1;
        p = kd_ws(p);
        if (*p != ']') return -1;
        c->slot = (int)v[0], c->frame = (int)v[1], c->guess = (int)g, c->bone = (int)b;
        c->who = !strcmp(who, "SMC_SORA") ? SMC_SORA : SMC_SUMMON;
        c->kind = !strcmp(kind, "SMC_FX") ? SMC_FX : !strcmp(kind, "SMC_VOICE") ? SMC_VOICE : SMC_SFX;
        n++, p = sm_jnext(p + 1);
    }
    return *p == ']' ? n : -1;
}
static int sm_fxse_parse(const char *doc, const char *key, SmFxSe *out, int max) {
    const char *fs = kd_member(doc, "fxse"), *a = fs ? kd_member(fs, key) : NULL;
    if (!a || *(a = kd_ws(a)) != '[') return -1;
    const char *p = kd_ws(a + 1);
    int n = 0;
    while (*p == '[') {
        if (n >= max) return -1;
        const char *e;
        p = kd_ws(p + 1);
        if (*p != '"' || !(p = sm_jstr(p, out[n].fx, sizeof out[n].fx))) return -1;
        p = sm_jnext(p);
        if (*p != '"' || !(p = sm_jstr(p, out[n].se, sizeof out[n].se))) return -1;
        p = sm_jnext(p);
        double w = pj_num_at(p, &e);
        if (!e || isnan(w)) return -1;
        out[n].wait = (float)w;
        p = kd_ws(e);
        if (*p != ']') return -1;
        n++, p = sm_jnext(p + 1);
    }
    return *p == ']' ? n : -1;
}

// ---- Summon EXP + Summon LV (LoK sora_sumlv.h; KH2 truth recon/S139_RESEARCH_SUMEXP.md): one level + one EXP pool for every summon.
// fmlv form 0's EXP column = EXP to the next level (6 16 25 42 63 98, LV7 max): read at load into SU_EXP_AT (cumulative).
#define SU_MAX_LV 7
static uint32_t SU_EXP_AT[SU_MAX_LV];   // EXP total to reach LV n + 1 (filled by su_table; all 0 = not read: LV1 forever)
static bool g_su_table_ok;
static struct {
    bool init;
    uint32_t exp;
    int queue;       // level-ups waiting to show
    int cap_on, refill, log;
    float prev;      // the gauge value last tracked (-1 = none)
    int64_t snap;    // the real EXP while a debug unlock is ON (-1 = none)
    float add_rate;  // sstm ChangeTimeAddRate (KH2 12)
} SU = {.cap_on = 1, .refill = 1, .prev = -1, .snap = -1};
static int su_charms_(void);   // (charms owned for the cap: sora_totk_summon_menu.h; the host test has its own)
static bool su_debug_(void);   // (a debug unlock is ON: sora_totk_summon_menu.h)
static void su_persist(void);
static void su_init(void);
// fmlv rows of form 0 in level order: EXP to the next level each -> the cumulative table; false = not LV1..7 with 6 steps
static bool su_table(const uint32_t *to_next, int n) {
    if (n < SU_MAX_LV - 1) return false;
    SU_EXP_AT[0] = 0;
    for (int i = 1; i < SU_MAX_LV; i++) {
        if (!to_next[i - 1]) return false;
        SU_EXP_AT[i] = SU_EXP_AT[i - 1] + to_next[i - 1];
    }
    return g_su_table_ok = true;
}
static int su_lv_of(uint32_t e) {
    int lv = 1;
    while (g_su_table_ok && lv < SU_MAX_LV && e >= SU_EXP_AT[lv]) lv++;
    return lv;
}
static int su_lv(void) { return su_lv_of(SU.exp); }
static int su_cap_of(int charms) { return charms >= 4 ? 7 : charms == 3 ? 5 : charms == 2 ? 4 : 3; }   // (rva 40d680: 2 + charms, 6 -> 7)
static int su_cap(void) { return SU.cap_on ? su_cap_of(su_charms_()) : SU_MAX_LV; }
static uint32_t su_exp_max(void) { return SU_EXP_AT[SU_MAX_LV - 1]; }
static uint32_t su_exp_get(void) { su_init(); return SU.snap >= 0 ? (uint32_t)SU.snap : SU.exp; }   // (what the sidecar saves)
static void su_load(long exp, const char *why) {   // (the sidecar: -1 = no "summon" in it = LV1)
    su_init();
    SU.exp = exp < 0 ? 0 : (uint32_t)exp > su_exp_max() ? su_exp_max() : (uint32_t)exp;
    if (SU.snap >= 0) SU.snap = SU.exp;
    SU.queue = 0;
    LOG("[sumlv] %s: EXP %u (Summon LV%d)", why, SU.exp, su_lv());
    su_persist();
}
// n whole bars crossed downward (40d530): EXP += n, level ups while the cap allows; at the cap the EXP stops there
static void su_exp_add(int n, const char *why) {
    su_init();
    if (n <= 0) return;
    int lv0 = su_lv(), cap = su_cap();
    if (lv0 >= cap) { if (SU.log) LOG("[sumlv] +%d EXP (%s) dropped: Summon LV%d = the cap (%d charm(s))", n, why, lv0, su_charms_()); return; }
    uint32_t mx = SU_EXP_AT[cap - 1];
    SU.exp = SU.exp + (uint32_t)n > mx ? mx : SU.exp + (uint32_t)n;
    int lv = su_lv();
    LOG("[sumlv] +%d EXP (%s): EXP %u, Summon LV%d%s", n, why, SU.exp, lv, lv < SU_MAX_LV ? "" : " (max)");
    if (lv > lv0) SU.queue += lv - lv0, LOG("[sumlv] LEVEL UP: Summon LV%d -> the next cast has %d bars", lv, lv + 3);
    su_persist();
}
static int su_gauge_bars(void) { su_init(); return su_lv() + 3; }   // (3de610: Summon LV + 3)
static int su_bar_idx_(float t, float total, float bar) {   // (3c0b50) floor(t / bar), minus 1 when the gauge is full
    int i = (int)(t / bar);
    return t >= total - 0.001f ? i - 1 : i;
}
static void su_track_start(float total) { su_init(); SU.prev = total; }
static void su_track(float t, float total, float bar, const char *why) {
    if (SU.prev < 0) return;
    if (t < 0) t = 0;
    int n = su_bar_idx_(SU.prev, total, bar) - su_bar_idx_(t, total, bar);
    SU.prev = t;
    if (n > 0) su_exp_add(n, why);
}
static void su_track_stop(void) { SU.prev = -1; }
// a hit Sora landed while a summon is out: drain (x DriveEnemy) x ChangeTimeAddRate back into its gauge, only while > 0, clamped
static float su_refill(float drain, float *t, float total) {
    if (!SU.refill || !(*t > 0) || drain <= 0) return 0;
    float add = drain * SU.add_rate, before = *t;
    *t = *t + add > total ? total : *t + add;
    if (SU.log) LOG("[sumlv] hit refill: %.1f drain x %.0f -> gauge %.0f -> %.0f of %.0f", drain, SU.add_rate, before, *t, total);
    return *t - before;
}
// the summon gauge on the Drive plate (LoK sm_gauge): bars / fill / max of t of total, bar KH frames each
static bool sm_gauge_of(float t, float total, float bar, int *bars, int *fill, int *max) {
    if (total <= 0 || bar <= 0) return false;
    if (t < 0) t = 0;
    *max = (int)(total / bar + 0.5f);
    *bars = (int)(t / bar);
    *fill = (int)((t - (float)*bars * bar) * 100 / bar);
    if (*bars >= *max) *bars = *max, *fill = 100;
    return true;
}

#ifndef SORA_SM_HOST
// ======================================================================================== the game part
int sora_sfx_id(const char *name);   // (sora_totk_sfx.c = LoK's sora_sfx.c, in this DLL)
int sora_sfx_play_at(int id, float gain, const float pos[3]);
int sora_sfx_event(const char *name, float gain);
#define SU_ENV "SORA_KH2_SUMMON_STATE"
static void su_persist(void) {
    char b[64];
    snprintf(b, sizeof b, "v1 exp=%u snap=%lld", SU.exp, (long long)SU.snap);
    SetEnvironmentVariableA(SU_ENV, b);
}
static void su_init(void) {
    if (SU.init) return;
    SU.init = true;
    char b[64];
    DWORD n = GetEnvironmentVariableA(SU_ENV, b, sizeof b);
    unsigned e = 0;
    long long s = -1;
    if (n && n < sizeof b && sscanf(b, "v1 exp=%u snap=%lld", &e, &s) >= 1)
        SU.exp = e > su_exp_max() ? su_exp_max() : e, SU.snap = s,
        LOG("[sumlv] hot reload: EXP %u (LV%d)%s", SU.exp, su_lv(), SU.snap >= 0 ? ", debug snapshot kept" : "");
}
static void su_debug_tick(void) {   // (LoK s142 rule: EXP earned under a debug unlock is thrown away when it goes OFF)
    su_init();
    bool on = su_debug_();
    if (on && SU.snap < 0) SU.snap = SU.exp, su_persist(), LOG("[sumlv] debug ON: Summon EXP snapshot %u (LV%d)", SU.exp, su_lv());
    else if (!on && SU.snap >= 0) {
        uint32_t was = SU.exp;
        SU.exp = (uint32_t)SU.snap, SU.snap = -1, SU.queue = 0, su_persist();
        LOG("[sumlv] debug OFF: Summon EXP back to %u (LV%d), %u -> thrown away", SU.exp, su_lv(), was);
    }
}

#define SM_HIT_ARC 1.6f        // LoK GUESS: half angle (rad) of his front arc
#define SM_SEARCH_CM 900.0f    // LoK GUESS: a target within this of him
#define SM_LEASH_CM 1500.0f    // LoK GUESS: and within this of Sora
#define SM_WALK_CM 2.0f        // LoK: cm per KH frame (the party's)
#define SM_RUN_CM 8.0f
#define SM_TURN 0.261799f      // rad per KH frame
#define SM_BLEND 8.0f          // KH frames (PHH BLEND, as the party)
// the party's bands (LoK sora_party.h PARTY_BANDS re:0x1B41A0, PBAND_*, PARTY_WARP_CM: KH2 exe numbers, copied)
enum { SM_PBAND_STAND, SM_PBAND_WALK, SM_PBAND_RUN };
static const float SM_PARTY_BANDS[3][2] = {{0, 200}, {160, 240}, {200, 1000}};
#define SM_PARTY_WARP_CM 2500.0f
#define SMS_IDLE (SMD()->idle)
#define SMS_WALK (SMD()->walk)
#define SMS_RUN (SMD()->run)
#define SMS_ENTRY (SMD()->entry)
#define SMS_EXIT (SMD()->exit)
#define SMS_CALL (SMD()->call)
#define SMS_CALL_END (SMD()->call_end)
#define SP_SUMMON 7   // A.special: Sora plays the summon's call (combo 1, magic 2, items 3, drive 4, kbthrow 5, limit 6)
enum { SM_OFF, SM_CALL, SM_ACTIVE, SM_DISMISS };
static const char *const SM_STNAME[4] = {"off", "call", "active", "dismiss"};
#define SM_MAXB 256
#define SM_FORMS_DEF "D:/SoraBotW/data/forms"
#define SM_MODEL_DEF "D:/SoraBotW/data/sora_model.bin"

static Mot g_sm_chs[SM_NDEF][32], g_sm_ccs[SM_NDEF][32];
static int g_sm_nchs[SM_NDEF], g_sm_nccs[SM_NDEF];
static float g_sm_from[SM_MAXB * 12], g_sm_cur[SM_MAXB * 12];
static SmCue g_sm_cue_buf[SM_NDEF][SM_MAXCUE];
static SmFxSe g_sm_fxse_buf[SM_NDEF][SM_MAXFXSE];

// (job S2, the summon Limits: FPS Mode / Ohana! / Never Land / Genie's; LoK's sm_fps_* / oh_* / nl_* / gl_* hooks; set by
// sora_totk_sumlimit.h sumlimit_init) NULL = not built / TOTK_SORA_SUMLIMIT=0
static struct {
    bool (*busy)(void);                  // a Limit holds the summon (no dismiss / gauge end)
    bool (*on)(void);                    // a Limit runs (no melee AI)
    bool (*hide_sora)(void);             // Sora is not drawn (FPS Mode)
    void (*abort)(const char *why);      // the summon ended: the Limit goes too
    void (*leave)(const char *why);      // Link's own state: the Limit ends now
    bool (*late)(float kh, float to_u);  // true = the Limit drew the summon this frame
    bool (*call_clock)(float kh);        // true = the Limit drives Sora's call-actor clock (Ohana / Never Land / Genie)
    bool (*call_adj)(float feet[3], float *face);   // true = Sora hangs (no shadow)
    float (*yoff_cm)(void);              // Sora lifted (Genie's Limit)
    bool (*hit_keeps)(void);             // a hit does not break the call off (Never Land)
    bool (*can)(void);                   // the page-2 Limit row usable while a summon is out
    void (*request)(void);               // the Limit row picked
    bool (*gl_menu)(void);               // Genie's version menu takes page 2's slot 2
    int (*gl_state)(void);               // (s2) its state: 0 usable, 5 greyed (Genie busy / a Limit runs)
    bool (*gl_switch)(int v);            // (s2) a version picked from it (1..4): S1's sm_genie_change
    const char *(*why)(void);            // (s2) why the Limit row is greyed (NULL = usable), for the menu's log
} g_sml;

static struct {
    int on, menu, log, dmg_pct, kb, scall, sgver;
    float sdone;                  // TEST AID: dismiss this many seconds after the call is over (0 = off)
    bool init, tried_data, failed_d[SM_NDEF], hidden, scall_done;
    int st, req, req_def;         // SM_*; req 1 = cast when allowed, 2 = forced (TEST AID), 3 = dismiss
    unsigned try_at_d[SM_NDEF], ray_at;
    int ach, acall, ach_d[SM_NDEF], acall_d[SM_NDEF];
    bool data_d[SM_NDEF];
    int win;
    float t, total, bar, relax, enemy;   // gauge (KH frames), sstm DriveTime / DriveTimeRelax / DriveEnemy
    bool hold, call_on;
    int cslot;
    float cclock;
    float pos[3], face, floor_s, ray_y, yoff, yv;
    bool placed, ray_ok;
    int slot, from_slot, band, combo, atk_i;
    bool atk;
    float clock, from_clock, blend, pause, idle_t, active_s;
    uint64_t tgt, hit[16];
    int nhit;
    bool abs[2], battle;
    int hits;
    float u;                      // KH cm -> metres
    char dir[600], model[600];
    // the exe's draw calls (GetProcAddress, as LoK)
    int (*load)(const char *, const char *);
    void (*pose)(int, int, float, const float *, float, float);
    void (*off)(int);
    void (*shadow)(int, float, float);
    void (*shape)(int, float, float, float, float);
    int (*cap)(void);
    int (*body)(void);
    bool (*slot_pose)(int, int, float, float *);
    void (*world)(int, const float *, const float *, float, float);
    int (*bones)(int);
    void (*blade)(int, int, int);
    void (*weapon)(int, bool);
    int (*fx_alive)(int);
    void (*fx_move)(int, const float *, float);
    void (*fx_kill)(int);
    int (*ray)(const float *, const float *, float *, float *);
    int (*set_life)(int32_t);
} SM = {.on = 1, .menu = 1, .log = 1, .dmg_pct = 100, .blend = -1, .u = KH_SCALE, .bar = 600, .relax = 0.5f, .enemy = 0.75f};

// ---- the party (job p1, sora_totk_party.h, included after this header: party_member_ok / party_absorb_slot, wired in
// summon_init; NULL = LoK's answer with no member there: the cast refused, "needs Donald AND Goofy")
static bool party_member_ok(int slot);
static void party_absorb_slot(int slot, bool on);
static bool (*g_sm_skating)(void);   // (s337 tskate, LoK SKT.riding: sora_totk_skate.h sets it; NULL = never on a board)
static bool (*g_sm_party_ok)(int slot);               // slot 0 Donald, 1 Goofy: out with Sora, not KO'd, not absorbed
static void (*g_sm_party_absorb)(int slot, bool on);   // on: the summon takes him in (hidden); off: back beside Sora
// ---- Peter Pan's attack pick: Sora's last finisher hit (hits.h's g_ah_pre chain sees every blade hit with its kind)
static uint64_t g_sm_fin_actor;
static unsigned g_sm_fin_at;
static int (*g_sm_prev_ah_pre)(const SoraTotkEnemy *e, int kind, int atkp, int *react, int *kb1, int *kb2);
static int sm_ah_pre(const SoraTotkEnemy *e, int kind, int atkp, int *react, int *kb1, int *kb2) {
    if (kind != 0) g_sm_fin_actor = e->actor, g_sm_fin_at = sora_totk_updates();
    return g_sm_prev_ah_pre ? g_sm_prev_ah_pre(e, kind, atkp, react, kb1, kb2) : kind;
}

static bool sm_out(void) { return SM.st != SM_OFF; }

// ---- the effect / sound cues (LoK sm_cue: who 0 = his own motion, 1 = Sora's call)
#define SM_NFXH 12
static int g_sm_fxh[SM_NFXH] = {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1};
static void sm_fx_follow(const float at[3]) {
    for (int i = 0; i < SM_NFXH; i++)
        if (g_sm_fxh[i] >= 0) {
            if (SM.fx_alive && SM.fx_alive(g_sm_fxh[i])) { if (SM.fx_move) SM.fx_move(g_sm_fxh[i], at, SM.face); }
            else g_sm_fxh[i] = -1;
        }
}
static void sm_fx_clear(void) {
    for (int i = 0; i < SM_NFXH; i++) {
        if (g_sm_fxh[i] >= 0 && SM.fx_alive && SM.fx_alive(g_sm_fxh[i]) && SM.fx_kill) SM.fx_kill(g_sm_fxh[i]);
        g_sm_fxh[i] = -1;
    }
}
static void sm_cue(const SmCue *c, const float at[3]) {
    const SmDef *d = SMD();
    int sid = c->kind != SMC_FX ? sora_sfx_id(c->name) : 0;
    if (SM.log > 1) LOG("[summon] cue %s %s %d f%d: %s", d->name, c->who == SMC_SORA ? "sora" : "own", c->slot, c->frame, c->name);
    if (c->kind != SMC_FX) { if (sid >= 0) sora_sfx_play_at(sid, 1.0f, at); return; }
    int h = sora_fx_event(c->name, at, c->who == SMC_SORA ? S.face : SM.face, SM.u);
    for (int q = 0; h >= 0 && q < d->nfxse; q++)   // (the element's own sound, played when it starts; LoK drops the small wait: GUESS)
        if (!strcmp(d->fxse[q].fx, c->name)) { int se = sora_sfx_id(d->fxse[q].se); if (se >= 0) sora_sfx_play_at(se, 1.0f, at); }
    if (h < 0 || c->who == SMC_SORA) return;
    if (d->exit < 0 && c->slot == d->exit_cue) return;   // (LoK s137 review S1: the leave puff outlives him)
    for (int i = 0; i < SM_NFXH; i++)
        if (g_sm_fxh[i] < 0) { g_sm_fxh[i] = h; break; }
}
static void sm_cues_slot(int who, int slot, float from, float to, const float at[3]) {   // cues of slot with from < frame <= to
    if (who == SMC_SUMMON) sm_fx_follow(at);
    const SmDef *d = SMD();
    if (d->sfx_base) sora_sfx_motion(d->sfx_base + slot, from, to, at);   // (LoK s138: sfx.bin triggers at sfx_base + mset slot)
    for (int k = 0; k < d->ncues; k++) {
        const SmCue *c = &d->cues[k];
        if (c->who == who && c->slot == slot && (float)c->frame > from && (float)c->frame <= to) sm_cue(c, at);
    }
}
static void sm_cues(int who, const Mot *m, float from, float to, const float at[3]) { if (m) sm_cues_slot(who, m->slot, from, to, at); }

static const Mot *sm_mot(int slot) { return mot_find(g_sm_chs[g_sm_def], g_sm_nchs[g_sm_def], slot); }
static const Mot *sm_cmot(int slot) { return mot_find(g_sm_ccs[g_sm_def], g_sm_nccs[g_sm_def], slot); }
static float sm_frames(int slot, float dflt) { const Mot *m = sm_mot(slot); return m && m->frames ? (float)m->frames : dflt; }
static void sm_mot_root(const Mot *m, float t, float r[3]) {   // (LoK sora.c mot_root: linear between the baked frames)
    r[0] = r[1] = r[2] = 0;
    if (!m || !m->root || !m->frames) return;
    if (t < 0) t = 0;
    if (t > m->frames) t = m->frames;
    int i = (int)t;
    if (i >= m->frames) i = m->frames - 1;
    float u = t - (float)i;
    for (int c = 0; c < 3; c++) r[c] = m->root[i * 4 + c] + (m->root[(i + 1) * 4 + c] - m->root[i * 4 + c]) * u;
}
static float sm_wrap(float a) { return atan2f(sinf(a), cosf(a)); }
static float sm_clampf(float x, float a, float b) { return x < a ? a : x > b ? b : x; }

static bool sm_feet(float f[3]);
static void sm_play(int slot);
static void sm_hold_end(void);
static void su_show(const float feet[3]);
#include "sora_totk_summon_pp.h"   // Genie's version, Peter Pan's Tinker Bell + her light (LoK sora_summon_pp.h + sora_summon_tink.h)

static void sm_actors_off(void) {
    if (!SM.off) return;
    if (SM.ach > 0) SM.off(SM.ach);
    if (SM.acall > 0) SM.off(SM.acall);
    smx_off();
}
static void sm_select(int d) {
    g_sm_def = d;
    SM.ach = SM.ach_d[d], SM.acall = SM.acall_d[d];
}

// ---- the bake: cmd Cost, atkp rows, the derived windows, the cues, sstm, fmlv form 0 (sm_table_load, once)
static void sm_table_load(void) {
    const char *e = sora_totk_cfg("TOTK_SORA_PARAMS_DIR");
    char dir[600], why[240] = "";
    snprintf(dir, sizeof dir, "%s", e && *e ? e : PJ_PARAMS_DEF);
    PjTab t;
    // cmd Cost of each cast command
    if (pj_load_table(dir, "cmd.json", &t, why, sizeof why)) {
        int ci = pj_col(&t, "Id"), cc = pj_col(&t, "Cost");
        for (int d = 0; d < SM_NDEF; d++) {
            int r = ci >= 0 && cc >= 0 ? pj_find(&t, ci, SM_DEF[d].cast_cmd, -1, 0, 0) : -1;
            SM_DEF[d].cost = r >= 0 ? (int)pj_at(&t, r, cc) : -1;
        }
        pj_free(&t);
    } else for (int d = 0; d < SM_NDEF; d++) SM_DEF[d].cost = -1;
    // atkp rows: the row's reaction (Stitch 883, Peter 690) + each derived attack's own row
    PjTab at;
    bool atok = pj_load_table(dir, "atkp.json", &at, why, sizeof why);
    int ai = atok ? pj_col(&at, "Id") : -1, ap = atok ? pj_col(&at, "Power") : -1, ar = atok ? pj_col(&at, "EnemyReaction") : -1,
        ak1 = atok ? pj_col(&at, "KnockbackStrength1") : -1, ak2 = atok ? pj_col(&at, "KnockbackStrength2") : -1,
        av = atok ? pj_col(&at, "Interval") : -1;
    if (atok && (ai < 0 || ap < 0 || ar < 0 || ak1 < 0 || ak2 < 0 || av < 0)) atok = false, snprintf(why, sizeof why, "atkp.json without its columns");
    for (int d = 0; d < SM_NDEF; d++) {
        SmDef *D = &SM_DEF[d];
        if (D->atkp > 0) {
            int r = atok ? pj_find(&at, ai, D->atkp, -1, 0, 0) : -1;
            D->react = r >= 0 ? (int)pj_at(&at, r, ar) : 0, D->kb1 = r >= 0 ? (int)pj_at(&at, r, ak1) : 0x7fff, D->kb2 = r >= 0 ? (int)pj_at(&at, r, ak2) : 0;
            if (r < 0) D->atkp = 0;   // (no row: the plain party hit, LoK's rows without atkp)
        }
        D->win_ok = true;
        for (int k = 0; k < 4 && D->atk[k].slot; k++) {   // (Stitch's atk[3] = 242, Ohana!'s Blast: job S2, outside the natk cycle)
            SmAtk *A = &D->atk[k];
            if (A->src == SMW_CODE) continue;
            int r = atok ? pj_find(&at, ai, A->atkp, -1, 0, 0) : -1;
            const Mot *m = mot_find(g_sm_chs[d], g_sm_nchs[d], A->slot);
            if (r < 0 || !m) { A->nwin = 0, D->win_ok = false; continue; }
            SmHitW row = {0, 0, (int)pj_at(&at, r, ap), 1, A->src == SMW_BITS ? A->atkp : 0, (int)pj_at(&at, r, ar), (int)pj_at(&at, r, ak1), (int)pj_at(&at, r, ak2)};
            A->nwin = A->src == SMW_BITS ? sm_bits_windows(m->bits, m->frames, (int)pj_at(&at, r, av), &row, A->win, SM_MAXWIN)
                                         : sm_shot_windows(m->ft, m->nft, &row, A->win, SM_MAXWIN);
            if (A->nwin <= 0) D->win_ok = false;
        }
    }
    if (atok) pj_free(&at);
    else LOG("[summon] atkp.json not read (%s): Stitch / Peter Pan have no hits", why);
    // the cues + the effects' own sounds
    char *doc = pj_read(dir, "summon_cues.json", why, sizeof why);
    for (int d = 0; d < SM_NDEF; d++) {
        SmDef *D = &SM_DEF[d];
        D->cues = g_sm_cue_buf[d], D->fxse = g_sm_fxse_buf[d];
        D->ncues = doc ? sm_cues_parse(doc, D->key, D->cues, SM_MAXCUE) : -1;
        D->nfxse = doc ? sm_fxse_parse(doc, D->key, D->fxse, SM_MAXFXSE) : -1;
        if (D->ncues < 0) D->ncues = 0, LOG("[summon] %s: no cue set \"%s\" in %s/summon_cues.json%s: his effects / sounds are silent",
                                           D->name, D->key, dir, doc ? " (a bake before s321 s1)" : " (missing)");
        if (D->nfxse < 0) D->nfxse = 0;
    }
    free(doc);
    // sstm: the gauge
    char *ss = pj_read(dir, "sstm.json", why, sizeof why);
    const char *so = ss ? kd_member(ss, "sstm") : NULL;
    double v;
    bool sok = so && pj_member_num(so, "DriveTime", &v) && v > 0;
    if (sok) SM.bar = (float)v;
    if (so && pj_member_num(so, "DriveTimeRelax", &v)) SM.relax = (float)v;
    if (so && pj_member_num(so, "DriveEnemy", &v)) SM.enemy = (float)v;
    SU.add_rate = so && pj_member_num(so, "ChangeTimeAddRate", &v) ? (float)v : 0;
    double str = -1;
    if (so) pj_member_num(so, "SummonTimeRelax", &str);
    free(ss);
    // fmlv form 0: Summon EXP to the next level
    uint32_t nx[SU_MAX_LV] = {0};
    int nn = 0;
    if (pj_load_table(dir, "fmlv.json", &t, why, sizeof why)) {
        int cf = pj_col(&t, "Form"), cl = pj_col(&t, "Level"), ce = pj_col(&t, "Exp");
        for (int lv = 1; lv < SU_MAX_LV && cf >= 0 && cl >= 0 && ce >= 0; lv++) {
            int r = pj_find(&t, cf, 0, cl, lv, 0);
            if (r < 0) break;
            nx[nn++] = (uint32_t)pj_at(&t, r, ce);
        }
        pj_free(&t);
    }
    bool sut = su_table(nx, nn);
    LOG("[summon] bake %s: cast Cost %d / %d / %d / %d bars (cmd 447 / 88 / 89 / 306), gauge bar %.0f KH frames, relax x%.2f (LoK's "
        "DriveTimeRelax; sstm SummonTimeRelax %.2f not used, as LoK), hit refill x%.2f x%.0f; Summon EXP table %s; windows Stitch %s, "
        "Peter Pan %s (%d / %d / %d); cues %d / %d / %d / %d",
        dir, SM_DEF[0].cost, SM_DEF[1].cost, SM_DEF[2].cost, SM_DEF[3].cost, SM.bar, SM.relax, str, SM.enemy, SU.add_rate,
        sut ? "read (fmlv form 0)" : "NOT read (Summon LV1 forever)", SM_DEF[1].win_ok ? "read" : "MISSING", SM_DEF[3].win_ok ? "read" : "MISSING",
        SM_DEF[3].atk[0].nwin, SM_DEF[3].atk[1].nwin, SM_DEF[3].atk[2].nwin, SM_DEF[0].ncues, SM_DEF[1].ncues, SM_DEF[2].ncues, SM_DEF[3].ncues);
}

// ---- row d's two draw actors + its two motion bakes (LoK sm_actors; retried every 600 updates when a file is missing)
static bool sm_actors(int d, unsigned now) {
    SmDef *D = &SM_DEF[d];
    if (SM.ach_d[d] > 0 && SM.acall_d[d] > 0 && SM.data_d[d] && smx_ready(d)) return true;
    if (!SM.load || !SM.pose || !SM.off || !SM.body || !SM.slot_pose || !SM.world || !SM.bones || !SM.cap) return false;
    if (SM.cap() < D->need) {
        if (!SM.failed_d[d]) SM.failed_d[d] = true, LOG("[summon] no %s: this exe has %d draw actors, it needs %d", D->name, SM.cap(), D->need);
        return false;
    }
    if (SM.try_at_d[d] && now - SM.try_at_d[d] < 600) return false;
    SM.try_at_d[d] = now ? now : 1;
    char f1[700], f2[700];
    if (!SM.data_d[d]) {
        snprintf(f1, sizeof f1, "%s/%s_motion.bin", SM.dir, D->key);
        snprintf(f2, sizeof f2, "%s/%scall_motion.bin", SM.dir, D->key);
        g_sm_nchs[d] = mot_file_load(f1, g_sm_chs[d], 32);
        g_sm_nccs[d] = mot_file_load(f2, g_sm_ccs[d], 32);
        SM.data_d[d] = g_sm_nchs[d] > 0 && g_sm_nccs[d] > 0;
        if (!SM.data_d[d]) LOG("[summon] %s motion bakes missing (%s)", D->name, f1);
        else if (!SM.tried_data) SM.tried_data = true, sm_table_load();   // (the windows need the motions: the bake read once, on the first one)
        else {   // (another row's motions now: derive its windows again)
            SM.tried_data = false;
            sm_table_load();
            SM.tried_data = true;
        }
    }
    snprintf(f1, sizeof f1, "%s/%s_model.bin", SM.dir, D->key), snprintf(f2, sizeof f2, "%s/%s_pose.bin", SM.dir, D->key);
    if (SM.ach_d[d] <= 0) SM.ach_d[d] = SM.load(f1, f2);
    snprintf(f2, sizeof f2, "%s/%scall_pose.bin", SM.dir, D->key);
    if (SM.acall_d[d] <= 0) SM.acall_d[d] = SM.load(SM.model, f2);
    int ach = SM.ach_d[d], acall = SM.acall_d[d];
    LOG("[summon] draw actors: %s %d, Sora's call %d%s", D->name, ach, acall, ach > 0 && acall > 0 && SM.data_d[d] ? "" : " (a bake is missing: no summon)");
    if (ach > 0 && SM.shape) SM.shape(ach, D->shape, 0, 0, 0);
    if (acall > 0 && SM.weapon) SM.weapon(acall, SM.kb != 0);   // (LoK skb 0: no Keyblade on the call actor)
    bool xok = smx_actors(d);
    char b[160] = "";
    for (int k = 0; k < SM_NDEF; k++) {   // every row's actors, for the hot reload
        char t[24];
        snprintf(t, sizeof t, "%s%d,%d", k ? "," : "", SM.ach_d[k], SM.acall_d[k]);
        strncat(b, t, sizeof b - strlen(b) - 1);
    }
    smx_env(b, sizeof b);
    SetEnvironmentVariableA("SORA_TOTK_SM_ACT", b);
    return ach > 0 && acall > 0 && SM.data_d[d] && xok;
}

// ---- who may be summoned right now (LoK sm_gate, Tears equivalents)
typedef struct { bool ground, idle, form, event, other; int bars; } SmGateIn;
static bool sm_party_ok(void) { return g_sm_party_ok && g_sm_party_ok(0) && g_sm_party_ok(1); }
static const char *sm_gate(bool force, const SmGateIn *g) {
    if (!SM.on) return "summon is off (TOTK_SORA_SUMMON=1)";
    if (SM.st != SM_OFF) return "a summon is already out";
    if (g->form) return "in a Drive Form";
    if (g_sm_skating && g_sm_skating()) return "on the skateboard";   // (s337 tskate, LoK sora_summon.h:291)
    if (!g->ground) return "not on the ground";
    if (!g->idle) return "Sora is mid-action";
    if (g->event || g->other) return "an event / Link's own state";
    if (!force) {
        int cost = SMD()->cost > 0 ? SMD()->cost : SM_DEF[SM.req_def].cost;
        if (cost < 0) return "no cast Cost read (cmd.json)";
        if (g->bars < cost) return "needs 3 Drive bars (cast cmd Cost 3: Chicken Little 447, Stitch 88, Genie 89, Peter Pan 306)";
        if (!sm_party_ok()) return "needs Donald AND Goofy present and not KO'd";
    }
    return NULL;
}
static void sm_request_def(int d, bool force) { SM.req = force ? 2 : 1, SM.req_def = d < 0 || d >= SM_NDEF ? 0 : d; }

static bool sm_feet(float f[3]) { return sora_totk_link_pos(f) != 0; }

// ---- the end: both actors off, Donald + Goofy back (only the ones WE absorbed)
static void sm_end(const char *why) {
    if (SM.st == SM_OFF) return;
    su_track(SM.t, SM.total, SM.bar, "gauge"), su_track_stop();
    LOG("[summon] END (%s) from %s: %.0f of %.0f gauge frames left, %d hit(s)", why, SM_STNAME[SM.st], SM.t, SM.total, SM.hits);
    sm_actors_off();
    sm_fx_clear();
    if (g_sml.abort) g_sml.abort(why);
    smx_reset();
    for (int mb = 0; mb < 2; mb++) {
        if (!SM.abs[mb]) continue;
        SM.abs[mb] = false;
        if (g_sm_party_absorb) g_sm_party_absorb(mb, false);
        LOG("[summon] %s back beside Sora", mb ? "Goofy" : "Donald");
    }
    sm_hold_end();
    SM.st = SM_OFF, SM.hold = SM.call_on = false, SM.placed = false, SM.blend = -1, SM.hidden = false;
}

static void sm_play(int slot) {   // his motion, blended from the frozen last pose
    if (slot == SM.slot && SM.placed) return;
    SM.from_slot = SM.slot, SM.from_clock = SM.clock;
    SM.blend = SM.placed && SM.slot >= 0 && SM.from_slot != slot ? 0 : -1;
    SM.slot = slot, SM.clock = 0, SM.yoff = 0;
}
static void sm_place_beside(const float feet[3], const char *why) {   // 150 cm to Sora's left
    float fx = sinf(S.face), fz = cosf(S.face);
    SM.pos[0] = feet[0] + fz * 150.0f * SM.u, SM.pos[1] = feet[1], SM.pos[2] = feet[2] - fx * 150.0f * SM.u;
    SM.floor_s = SM.ray_y = feet[1], SM.face = S.face, SM.ray_ok = false, SM.placed = true;
    LOG("[summon] %s placed beside Sora (%s) at %.2f %.2f %.2f", SMD()->name, why, SM.pos[0], SM.pos[1], SM.pos[2]);
}
// (entry_shift rows) bone 0's travel of the entry at clock at (< 0 = its last frame) minus the idle's first frame (x left, z ahead)
static void sm_entry_shift_at(float at, float out[3]) {
    out[0] = out[1] = out[2] = 0;
    static float a[SM_MAXB * 12], b[SM_MAXB * 12];
    int nb = SM.bones && SM.ach > 0 ? SM.bones(SM.ach) : 0;
    if (nb <= 0 || nb > SM_MAXB || !SM.slot_pose) return;
    float clk = at < 0 ? sm_frames(SMS_ENTRY, 328.0f) : at;
    if (SM.slot_pose(SM.ach, SMS_ENTRY, clk, a) && SM.slot_pose(SM.ach, SMS_IDLE, 0, b))
        for (int k = 0; k < 3; k++) out[k] = a[9 + k] - b[9 + k];
}
static void sm_entry_shift_world(float clk, float w[3]) {
    float sh[3], fx = sinf(SM.face), fz = cosf(SM.face);
    sm_entry_shift_at(clk, sh);
    w[0] = (sh[2] * fx + sh[0] * fz) * SM.u, w[1] = 0, w[2] = (sh[2] * fz - sh[0] * fx) * SM.u;
}
static void sm_entry_leave_early(void) {
    if (!SMD()->entry_shift || SM.slot != SMS_ENTRY || !SM.placed) return;
    float w[3];
    sm_entry_shift_world(SM.clock, w);
    SM.pos[0] += w[0], SM.pos[2] += w[2];
    sm_play(SMS_IDLE);
    SM.blend = -1;
    sm_fx_clear();
    LOG("[summon] %s leaves his entry early at f%.0f (origin moved %.0f cm)", SMD()->name, SM.clock, hypotf(w[0], w[2]) / SM.u);
}

// Sora's hold during the call: A.special SP_SUMMON on the looping idle (combo_tick's end check never fires; pick_motion / the
// move servo leave him standing), the swings vetoed
// (Tears: S.hold freezes Sora's clock, so combo_tick's end check never ends SP_SUMMON; his body is not drawn meanwhile)
static void sm_hold_start(void) {
    A.special = SP_SUMMON, A.air = false, A.after = false;
    change_motion(MOT_IDLE, 0);
    S.clock = 0, S.hold = true;
}
static void sm_hold_end(void) {
    if (A.special == SP_SUMMON) A.special = SP_NONE, A.after = true, S.hold = false;
}
static bool (*g_sm_prev_veto)(void);
static bool sm_swing_veto(void) { return SM.hold || (g_sm_prev_veto && g_sm_prev_veto()); }

// ---- the cast: 3 Drive bars, Donald + Goofy leave, Sora starts the call, the summon his entry
static void sm_cast(int d, bool force, const float feet[3]) {
    sm_select(d);
    const SmDef *D = SMD();
    if (!force) {
        int b0 = DG.bars;
        bool f0 = dg_full();
        if (f0) DG.fill = 0;   // (re:0x3C2780: the partial bar of a full gauge is lost)
        DG.bars -= D->cost;
        if (DG.bars < 0) DG.bars = 0, DG.fill = 0;
        char why[64];
        snprintf(why, sizeof why, "summon %s (cmd %d, %d bars)", D->name, D->cast_cmd, D->cost);
        dg_changed(b0, f0, why);
    }
    for (int mb = 0; mb < 2; mb++) {   // (LoK SM.abs: only the members that were out; only those come back at the end)
        SM.abs[mb] = g_sm_party_absorb && g_sm_party_ok && g_sm_party_ok(mb);
        if (SM.abs[mb]) g_sm_party_absorb(mb, true);
    }
    int bars = su_gauge_bars();
    SM.total = SM.t = (float)bars * SM.bar;
    su_track_start(SM.total);
    LOG("[sumlv] cast: Summon LV%d (EXP %u, cap LV%d) -> %d bars", su_lv(), SU.exp, su_cap(), bars);
    SM.st = SM_CALL, SM.hold = SM.call_on = true, SM.cslot = SMS_CALL, SM.cclock = 0, SM.hits = 0, SM.nhit = 0, SM.tgt = 0, SM.hidden = false;
    SM.pause = 0, SM.combo = 0, SM.band = 0, SM.slot = -1, SM.placed = false, SM.active_s = 0;
    float fx = sinf(S.face), fz = cosf(S.face), left = D->start_left, ahead = D->start_ahead;
    if (D->attach) SM.pos[0] = feet[0], SM.pos[2] = feet[2];   // (KH2 obj_attach(Sora, 0x4002): the pose is relative to Sora's feet)
    else if (D->entry_shift) {
        float sh[3];
        SM.ach = SM.ach_d[d];
        sm_entry_shift_at(-1, sh);
        float ex = left - sh[0], ez = ahead - sh[2];
        SM.pos[0] = feet[0] + (fz * ex + fx * ez) * SM.u, SM.pos[2] = feet[2] + (-fx * ex + fz * ez) * SM.u;
    } else SM.pos[0] = feet[0] + (fz * left + fx * ahead) * SM.u, SM.pos[2] = feet[2] + (-fx * left + fz * ahead) * SM.u;
    SM.pos[1] = feet[1];
    SM.floor_s = SM.ray_y = feet[1], SM.face = S.face, SM.ray_ok = false, SM.placed = true, SM.yoff = 0;
    SM.slot = -1, SM.blend = -1;
    sm_play(SMS_ENTRY);
    SM.blend = -1;
    sm_hold_start();
    if (SM.body) SM.off(SM.body());
    LOG("[summon] CAST %s%s: %d bars of gauge, %s, Sora's call motion %d, he enters (motion %d) at %.2f %.2f %.2f; Drive now %d bars + %d",
        D->name, force ? " (forced: no gauge / party gate)" : "", bars,
        SM.abs[0] && SM.abs[1] ? "Donald + Goofy absorbed" : SM.abs[0] || SM.abs[1] ? (SM.abs[0] ? "Donald absorbed" : "Goofy absorbed")
        : g_sm_party_absorb ? "no member to absorb" : "no party (job p1 not wired)", SMS_CALL, SMS_ENTRY, SM.pos[0], SM.pos[1], SM.pos[2], DG.bars, DG.fill);
    smx_cast(d, feet);
    sm_cues(SMC_SUMMON, sm_mot(SMS_ENTRY), -1, 0, SM.pos);
    sm_cues(SMC_SORA, sm_cmot(SMS_CALL), -1, 0, feet);
}

static void sm_begin_dismiss(const char *why) {
    sm_entry_leave_early();
    smx_dismiss();
    SM.st = SM_DISMISS;
    SM.atk = false;
    SM.hold = SM.call_on = false;   // (LoK sendcall 0 = KH2: Sora plays no 253 at the end)
    sm_hold_end();
    sm_play(SMS_EXIT >= 0 ? SMS_EXIT : SMS_IDLE);
    if (SMS_EXIT < 0) SM.clock = 0, SM.blend = -1;   // (a row without an exit motion: the clock is the puff timer)
    LOG("[summon] DISMISS %s (%s): plays his exit (%d)", SMD()->name, why, SMS_EXIT);
    if (SMS_EXIT >= 0) sm_cues(SMC_SUMMON, sm_mot(SMS_EXIT), -1, 0, SM.pos);
    else sm_cues_slot(SMC_SUMMON, SMD()->exit_cue, -1, 0, SM.pos);
}

// ---- every update, before pick_motion (LoK sm_tick): the state machine, the gauge, the aborts. block = dead / loading
static void sm_tick(const SmGateIn *g, bool block, float kh) {
    if (!SM.on) return;
    su_debug_tick();
    if (SM.st == SM_OFF) {
        if (SM.scall && !SM.scall_done && !SM.req && !block && g->ground && g->idle && !g->event && !g->other && !g->form) {
            SM.scall_done = true;   // (TEST AID, LoK scall: one cast, no gauge / party gate)
            LOG("[summon] TEST AID TOTK_SORA_SCALL=%d: %s now", SM.scall, SM_DEF[SM.scall - 1].name);
            sm_request_def(SM.scall - 1, true);
        }
        if (!SM.req || SM.req == 3) { SM.req = 0; return; }
        bool force = SM.req == 2;
        SM.req = 0;
        float feet[3];
        int rd = SM.req_def;
        const char *why = block ? "dead / loading" : sm_gate(force, g);
        if (!why && !sm_feet(feet)) why = "no Link position";
        if (!why && !sm_actors(rd, sora_totk_updates())) why = "draw actors / bakes not ready";
        if (why) { LOG("[summon] cast refused (%s): %s", SM_DEF[rd].name, why); sora_sfx_event("error", 1.0f); return; }
        sm_cast(rd, force, feet);
        return;
    }
    su_track(SM.t, SM.total, SM.bar, "gauge");
    if (SM.req == 1 || SM.req == 2) SM.req = 0, LOG("[summon] cast ignored: already out");
    const char *end = !SM.on ? "summon 0" : block ? "Sora KO / loading" : g->form ? "a Drive Form"
                    : g_sm_skating && g_sm_skating() ? "the skateboard" : NULL;   // (s337 tskate, LoK sora_summon.h:477)
    if (end) { sm_end(end); return; }
    if (g->other) {   // (swim / climb / event / Link's own pose: the calls cannot play, an active summon waits hidden, the gauge holds)
        if (g_sml.busy && g_sml.busy() && g_sml.leave) g_sml.leave("Link's own state");
        if (SM.st != SM_ACTIVE) { sm_end("Link's own state during the call"); return; }
        if (!SM.hidden) SM.hidden = true, sm_actors_off(), LOG("[summon] hidden (Sora not driven)");
        return;
    }
    if (SM.hidden) {
        SM.hidden = false;
        float f[3];
        if (sm_feet(f) && hypotf(SM.pos[0] - f[0], SM.pos[2] - f[2]) / SM.u > 1500.0f) sm_entry_leave_early(), sm_place_beside(f, "back from a hidden stretch");
        else LOG("[summon] shown again");
    }
    if (SM.hold || SM.call_on) {   // Sora plays the call: the menu stays dead; a hit (or leaving the ground) breaks it off (GUESS)
        M.dead = 8, M.sub = -1;
        bool hurt = A.special != SP_SUMMON || hurt_owns();
        if (hurt && !(g_sml.hit_keeps && g_sml.hit_keeps())) {
            LOG("[summon] Sora was hit during the %s: the call is cut short", SM_STNAME[SM.st]);
            SM.hold = SM.call_on = false;
            sm_hold_end();
            if (SM.acall > 0 && SM.off) SM.off(SM.acall);
            if (SM.st == SM_CALL) SM.st = SM_ACTIVE;
        }
    }
    float now = SM.cclock + kh;
    if (g_sml.call_clock && g_sml.call_clock(kh)) {}
    else if (SM.call_on) {
        const Mot *cm = sm_cmot(SM.cslot);
        float fr = cm && cm->frames ? (float)cm->frames : (SM.cslot == SMS_CALL ? 350.0f : 66.0f);
        float f[3];
        if (sm_feet(f)) sm_cues(SMC_SORA, cm, SM.cclock, now > fr ? fr : now, f);
        SM.cclock = now;
        if (SM.cclock >= fr) {
            SM.cclock = fr, SM.call_on = SM.hold = false;
            sm_hold_end();
            if (SM.acall > 0 && SM.off) SM.off(SM.acall);
            if (SM.st == SM_CALL) SM.st = SM_ACTIVE, LOG("[summon] the call is over: %s fights beside Sora (gauge %.0f of %.0f frames)", SMD()->name, SM.t, SM.total);
        }
    } else if (SM.st == SM_CALL) SM.st = SM_ACTIVE;
    static float dis_s;   // (s322 review prezip2 #5) seconds in SM_DISMISS: a 3 s safety end if the exit clock never gets there
    if (SM.st != SM_DISMISS) dis_s = 0;
    if (SM.st == SM_ACTIVE) {
        bool busy = g_sml.busy && g_sml.busy();
        SM.t -= kh * (SM.battle ? 1.0f : SM.relax);
        if (SM.t < 0) SM.t = 0;
        SM.active_s += kh / 60.0f;
        if (SM.sdone > 0 && SM.active_s >= SM.sdone && !SM.req) SM.req = 3, LOG("[summon] TEST AID TOTK_SORA_SDONE=%.0f: dismiss now", SM.sdone);
        if (SM.req == 3 && !busy) SM.req = 0, sm_begin_dismiss("Dismiss");
        else if (SM.t <= 0 && !busy) SM.t = 0, sm_begin_dismiss("the gauge ran out");
    } else if (SM.st == SM_DISMISS) {
        bool done = SMS_EXIT >= 0 ? SM.clock >= sm_frames(SMS_EXIT, 60.0f) - 0.01f : SM.clock >= SMD()->exit_frames;
        dis_s += kh / 60.0f;
        if (!done && dis_s > 3.0f) done = true, LOG("[summon] dismiss: safety end after 3 s (exit clock %.1f)", SM.clock);
        if (done && !SM.call_on) sm_end("dismissed");
    }
}

// ---- his damage: KH2's formula on the enemy's credit, Str = Sora's bare Str (LoK GUESS), x sdmg; credited to Sora
static int sm_damage(const SoraTotkEnemy *e, int power, char *why, int n) {
    SlCredit *c = sl_credit(e);
    int d;
    if (c->max_life < 1) d = 1, snprintf(why, (size_t)n, "no max life: 1");
    else if (!kh2data_ensure()) {
        d = (int)lroundf((float)power / 100.0f * SL_NOTAB_PCT / 100.0f * (float)c->max_life);
        snprintf(why, (size_t)n, "no KH2 level table: power %d x %d%% of max life %d (fallback)", power, SL_NOTAB_PCT, c->max_life);
    } else d = sl_kh_apply(c, tl_sora_str(), power, why, n);
    if (SM.dmg_pct != 100) d = (int)lroundf((float)d * (float)SM.dmg_pct / 100.0f);
    return d < 1 ? 1 : d;
}
static float sm_dist_cm(const float a[3], const float b[3]) { return hypotf(a[0] - b[0], a[2] - b[2]) / SM.u; }

static void sm_hit_window(SoraTotkEnemy *en, int n) {
    const SmAtk *A = &SMD()->atk[SM.atk_i];
    float c = SM.clock;
    int wi = -1;
    for (int w = 0; w < A->nwin; w++)
        if (c >= A->win[w].a && c <= A->win[w].b) { wi = w; break; }
    if (wi < 0) return;
    if (wi != SM.win) SM.win = wi, SM.nhit = 0;
    const SmHitW *HW = &A->win[wi];
    const SmDef *D = SMD();
    int per = HW->n > 0 ? HW->n : 1;
    float fx = sinf(SM.face), fz = cosf(SM.face);
    for (int k = 0; k < n; k++) {
        SoraTotkEnemy *e = &en[k];
        if (e->life <= 0) continue;
        int had = 0;
        for (int h = 0; h < SM.nhit; h++) had += SM.hit[h] == e->actor;
        if (had >= per) continue;
        float dx = e->pos[0] - SM.pos[0], dz = e->pos[2] - SM.pos[2], d = hypotf(dx, dz) / SM.u;
        float dy = fabsf(e->pos[1] - (SM.pos[1] + SM.yoff * SM.u)) / SM.u;
        if (d > D->hit_r_cm || dy > D->hit_dy_cm) continue;
        if (D->ranged) { if (e->actor != SM.tgt) continue; }
        else if (d > 90.0f && acosf(sm_clampf((dx * fx + dz * fz) / (d * SM.u), -1, 1)) > SM_HIT_ARC) continue;
        for (int s = had; s < per; s++) {
            if (SM.nhit >= 16) return;
            SM.hit[SM.nhit++] = e->actor;
            char why[200];
            int dmg = sm_damage(e, HW->power, why, (int)sizeof why);
            if (SM.log) LOG("[summon] dmg %llx %s: Str %d: %s -> %d (sdmg %d%%)", (unsigned long long)e->actor, e->name, tl_sora_str(), why, dmg, SM.dmg_pct);
            int react = D->react, kb1 = D->kb1, kb2 = D->kb2, ap = D->atkp, hkind = 0;
            if (HW->atkp > 0) ap = HW->atkp, react = HW->react, kb1 = HW->kb1, kb2 = HW->kb2;
            bool rowed = ap > 0 && g_ah_pre;
            if (rowed) hkind = g_ah_pre(e, 0, ap, &react, &kb1, &kb2);
            float hx = e->pos[0] - SM.pos[0], hz = e->pos[2] - SM.pos[2];
            int before = e->life, after = totk_flinch_damage(e, dmg, hx, hz, hkind);
            if (after < 0) { LOG("[summon] HIT %s id %u refused by the world API (gone this update)", e->name, e->id); continue; }
            e->life = after;
            if (rowed && g_ah_post) g_ah_post(e, SM.pos, react, kb1, kb2, "summon");
            float at[3] = {e->pos[0], e->pos[1] + 0.9f, e->pos[2]};
            sora_fx_hit(at, 0);
            int hit_se = sora_sfx_id("hit");
            if (hit_se >= 0) sora_sfx_play_at(hit_se, 1.0f, at);
            SM.hits++;
            if (SM.log) LOG("[summon] HIT %s id %u: life %d -> %d by %s motion %d f%.0f window %d shot %d power %d%s: damage %d", e->name, e->id,
                            before, after, D->name, A->slot, c, wi, s + 1, HW->power, ap > 0 ? (HW->atkp > 0 ? " (window atkp row)" : " (atkp row)") : "", dmg);
            if (after == 0) {
                g_kills_n++;
                LOG("KILL %s id %u by %s (kills %u)", e->name, e->id, D->name, g_kills_n);
                kill_watch(e);
            }
            tl_on_hit(e, after);
            if (after == 0) on_kill_hit(e);
            if (after == 0) break;
        }
    }
}

// his floor: a ray down under him (the party's rule, simplified: every 6 updates moving, 60 standing, eased)
static void sm_floor(const float feet[3], unsigned now, bool moving, float kh) {
    if (!SM.ray_ok || now - SM.ray_at >= (moving ? 6u : 60u)) {
        SM.ray_at = now;
        float hi = fmaxf(SM.floor_s, feet[1]) + 2.0f, lo = fminf(SM.floor_s, feet[1]) - 6.0f;
        float a[3] = {SM.pos[0], hi, SM.pos[2]}, b[3] = {SM.pos[0], lo, SM.pos[2]}, h[3] = {0}, nr[3] = {0};
        if (SM.ray && SM.ray(a, b, h, nr) == 1 && nr[1] > 0.3f) SM.ray_y = h[1], SM.ray_ok = true;
        else if (hypotf(SM.pos[0] - feet[0], SM.pos[2] - feet[2]) < 800.0f * SM.u) SM.ray_y = feet[1], SM.ray_ok = true;
        else SM.ray_ok = true;
    }
    float k = 1.0f - expf(-kh / 60.0f * 30.0f), y = SM.floor_s + (SM.ray_y - SM.floor_s) * k, fall = 15.0f * kh * SM.u;
    if (y < SM.floor_s - fall) y = SM.floor_s - fall;
    SM.floor_s = SM.pos[1] = y;
}
static void sm_steer(const float goal[3], float kh, float stop_cm, float face_to, bool force_band, int fband) {
    float dx = goal[0] - SM.pos[0], dz = goal[2] - SM.pos[2], dist = hypotf(dx, dz), dcm = dist / SM.u;
    if (force_band) SM.band = fband;
    else {
        if (dcm > SM_PARTY_BANDS[SM.band][1] && SM.band < SM_PBAND_RUN) SM.band++;
        else if (dcm < SM_PARTY_BANDS[SM.band][0] && SM.band > SM_PBAND_STAND) SM.band--;
    }
    float speed = SM.band == SM_PBAND_RUN ? SM_RUN_CM : SM.band == SM_PBAND_WALK ? SM_WALK_CM : 0;
    if (stop_cm > 0 && dcm <= stop_cm) speed = 0, SM.band = SM_PBAND_STAND;
    float want = speed > 0 && dist > 1e-5f ? atan2f(dx, dz) : face_to, step = SM_TURN * kh, df = sm_wrap(want - SM.face);
    SM.face = sm_wrap(SM.face + sm_clampf(df, -step, step));
    if (speed > 0 && dist > 1e-5f) {
        float mv = fminf(dist - (stop_cm > 0 ? stop_cm * SM.u : 0), speed * kh * SM.u);
        if (mv > 0) SM.pos[0] += dx / dist * mv, SM.pos[2] += dz / dist * mv;
    }
}
static void sm_loco_motion(float kh) {
    sm_play(SM.band == SM_PBAND_RUN ? SMS_RUN : SM.band == SM_PBAND_WALK ? SMS_WALK : SMS_IDLE);
    SM.clock += kh;
    float n = sm_frames(SM.slot, 30.0f);
    const Mot *lm = sm_mot(SM.slot);
    if (n > 0 && SMD()->loop_from && lm && lm->loop > 0 && lm->loop < (int)n && SM.clock >= n) SM.clock = (float)lm->loop + fmodf(SM.clock - (float)lm->loop, n - (float)lm->loop);
    else if (n > 0) SM.clock = fmodf(SM.clock, n);
}
static void sm_root(int slot, float c0, float c1) {
    const Mot *m = sm_mot(slot);
    if (!m || !m->root) return;
    float a[3], b[3];
    sm_mot_root(m, c0, a), sm_mot_root(m, c1, b);
    float fx = sinf(SM.face), fz = cosf(SM.face), dx = b[0] - a[0], dz = b[2] - a[2];
    SM.pos[0] += (dz * fx + dx * fz) * SM.u, SM.pos[2] += (dz * fz - dx * fx) * SM.u;
    SM.yoff = b[1];
}

// ---- every driven update after pick_motion (LoK sm_late): the AI, the move, the draw. ground = Link on the ground
static void sm_late(float kh, bool ground) {
    if (!SM.on) return;
    if (SM.st != SM_OFF && !SM.hidden) smx_late(kh);
    float feet[3];
    if (SM.st != SM_OFF && sm_feet(feet)) su_show(feet);
    if (g_sml.late && g_sml.late(kh, SM.u)) return;
    if (SM.st == SM_OFF || SM.hidden || !SM.placed || SM.ach <= 0) return;
    if (!sm_feet(feet)) return;
    unsigned now = sora_totk_updates();
    static SoraTotkEnemy en[32];
    int n = SM.st == SM_ACTIVE && !(g_sml.on && g_sml.on()) ? sora_totk_enemies(en, 32, 40.0f) : 0;
    if (n < 0) n = 0;
    SM.battle = false;
    for (int k = 0; k < n; k++)
        if (en[k].life > 0 && sm_dist_cm(en[k].pos, feet) < SM_LEASH_CM) SM.battle = true;
    float c0 = SM.clock;
    bool moving = false;
    if (SM.st == SM_CALL || SM.st == SM_DISMISS || (SM.slot == SMS_ENTRY && SM.clock < sm_frames(SMS_ENTRY, 350.0f))) {   // the entry / the exit
        SM.clock += kh;
        float fr = sm_frames(SM.slot, 350.0f);
        if (SM.clock > fr) SM.clock = fr;
        sm_root(SM.slot, c0, SM.clock);
        float cat[3] = {SM.pos[0], SM.pos[1], SM.pos[2]};
        if (SMD()->entry_shift && SM.slot == SMS_ENTRY) {
            float w[3];
            sm_entry_shift_world(SM.clock, w);
            cat[0] += w[0], cat[2] += w[2];
        }
        sm_cues(SMC_SUMMON, sm_mot(SM.slot), c0, SM.clock, cat);
        moving = SM.slot == SMS_ENTRY;
    } else {
        if (SM.slot == SMS_ENTRY || SM.slot == SMS_EXIT) {
            SM.atk = false, SM.band = SM_PBAND_STAND;
            if (SMD()->entry_shift && SM.slot == SMS_ENTRY) {
                float sh[3], fx = sinf(SM.face), fz = cosf(SM.face);
                sm_entry_shift_at(-1, sh);
                SM.pos[0] += (sh[2] * fx + sh[0] * fz) * SM.u, SM.pos[2] += (sh[2] * fz - sh[0] * fx) * SM.u;
                sm_play(SMS_IDLE);
                SM.blend = -1;
                sm_fx_clear();
            } else sm_play(SMS_IDLE);
        }
        int cur = -1, best = -1;
        float bd = SM_SEARCH_CM;
        for (int k = 0; k < n; k++) {
            if (en[k].life <= 0) continue;
            float d = sm_dist_cm(en[k].pos, SM.pos);
            if (SM.tgt && en[k].actor == SM.tgt && d < SM_SEARCH_CM * 1.3f) cur = k;
            if (SM.battle && d < bd && sm_dist_cm(en[k].pos, feet) < SM_LEASH_CM) bd = d, best = k;
        }
        if (!SM.atk && SM.yoff != 0) {   // (an attack ended in the air: fall, 0.27 cm per KH frame2, LoK GUESS)
            SM.yv += 0.27f * kh, SM.yoff -= SM.yv * kh;
            if (SM.yoff <= 0) SM.yoff = 0, SM.yv = 0;
        }
        int tk = SMD()->natk <= 0 ? -1 : cur >= 0 ? cur : best;
        SM.tgt = tk >= 0 ? en[tk].actor : 0;
        if (SM.atk) {
            if (tk >= 0 && SM.clock < 12.0f) {
                float want = atan2f(en[tk].pos[0] - SM.pos[0], en[tk].pos[2] - SM.pos[2]), step = SM_TURN * kh;
                SM.face = sm_wrap(SM.face + sm_clampf(sm_wrap(want - SM.face), -step, step));
            }
            SM.clock += kh;
            sm_root(SM.slot, c0, SM.clock);
            sm_cues(SMC_SUMMON, sm_mot(SM.slot), c0, SM.clock, SM.pos);
            smx_atk_tick(c0, SM.clock);
            if (SMD()->natk > 0 && SM.slot == SMD()->atk[SM.atk_i].slot) sm_hit_window(en, n);
            if (SM.clock >= sm_frames(SM.slot, 60.0f)) {
                SM.atk = false, SM.nhit = 0, SM.pause = 30.0f + (float)(rand() % 60), SM.idle_t = 0;
                SM.band = SM_PBAND_STAND;
                float y = SM.yoff;
                sm_play(SMS_IDLE);
                SM.yoff = y, SM.yv = 0;
            }
        } else {
            if (SM.pause > 0) SM.pause -= kh;
            if (tk >= 0) {
                float ed = sm_dist_cm(en[tk].pos, SM.pos);
                if (ed > SMD()->atk_cm) {
                    float goal[3] = {en[tk].pos[0], SM.pos[1], en[tk].pos[2]};
                    sm_steer(goal, kh, SMD()->stop_cm, atan2f(en[tk].pos[0] - SM.pos[0], en[tk].pos[2] - SM.pos[2]), true, ed > 450.0f ? SM_PBAND_RUN : SM_PBAND_WALK);
                    moving = SM.band != SM_PBAND_STAND;
                } else {
                    float want = atan2f(en[tk].pos[0] - SM.pos[0], en[tk].pos[2] - SM.pos[2]), step = SM_TURN * kh;
                    SM.face = sm_wrap(SM.face + sm_clampf(sm_wrap(want - SM.face), -step, step));
                    SM.band = SM_PBAND_STAND;
                    if (SM.pause <= 0 && fabsf(sm_wrap(want - SM.face)) < 0.35f) {
                        SM.idle_t = 0;
                        SM.atk_i = smx_pick_atk(SM.tgt), SM.combo++, SM.atk = true, SM.nhit = 0, SM.win = -1;
                        sm_play(SMD()->atk[SM.atk_i].slot);
                        sm_cues(SMC_SUMMON, sm_mot(SM.slot), -1, 0, SM.pos);
                        if (SM.log) LOG("[summon] attack %d (motion %d) on %llx at %.0f cm", SM.atk_i + 1, SMD()->atk[SM.atk_i].slot, (unsigned long long)SM.tgt, ed);
                    }
                }
            } else {   // follow Sora: 138 cm to his left, 82 cm ahead (LoK GUESS), the party's bands; far = back beside him
                if (!SM.battle) SM.idle_t += kh;
                float fx = sinf(S.face), fz = cosf(S.face), gx = fz * 138.0f + fx * 82.0f, gz = -fx * 138.0f + fz * 82.0f;
                float goal[3] = {feet[0] + gx * SM.u, feet[1], feet[2] + gz * SM.u};
                if (sm_dist_cm(SM.pos, feet) > SM_PARTY_WARP_CM && ground) sm_place_beside(feet, "far from Sora");
                sm_steer(goal, kh, 0, S.face, false, 0);
                moving = SM.band != SM_PBAND_STAND;
            }
            if (!SM.atk) sm_loco_motion(kh);
        }
    }
    sm_floor(feet, now, moving || SM.atk, kh);
    // ---- draw (the party's blend: the frozen last pose lerps into the new motion over SM_BLEND frames)
    int id = SM.ach, nb = SM.bones ? SM.bones(id) : 0;
    if (SM.shadow) SM.shadow(id, SM.floor_s, 1.0f);   // (e1: strength > 0 = the actor's own drop shadow; LoK blob 0.55)
    float at[3] = {SM.pos[0], SM.floor_s + SM.yoff * SM.u, SM.pos[2]};
    bool can = nb > 0 && nb <= SM_MAXB && SM.slot_pose;
    if (can && SM.blend == 0) {
        if (SM.slot_pose(id, SM.from_slot, SM.from_clock, g_sm_from)) SM.blend = 0.001f;
        else SM.blend = -1;
    }
    if (can && SM.blend > 0 && SM.slot_pose(id, SM.slot, SM.clock, g_sm_cur)) {
        SM.blend += kh;
        float w = SM.blend / SM_BLEND;
        if (w >= 1.0f) SM.blend = -1;
        else {
            for (int k = 0; k < nb; k++) {
                float *d = g_sm_cur + k * 12, *a2 = g_sm_from + k * 12, len[3];
                for (int r = 0; r < 3; r++) {
                    float la = sqrtf(v3dot(a2 + 3 * r, a2 + 3 * r)), lb = sqrtf(v3dot(d + 3 * r, d + 3 * r));
                    len[r] = la + (lb - la) * w;
                }
                for (int j = 0; j < 12; j++) d[j] = a2[j] + (d[j] - a2[j]) * w;
                ortho_rows(d, len);
            }
            SM.world(id, g_sm_cur, at, SM.face, SM.u);
            return;
        }
    }
    SM.pose(id, SM.slot, SM.clock, at, SM.face, SM.u);
}

// Sora's call, in place of his body (sora_totk.c: instead of pose_draw); true = drawn here
static bool sm_call_draw(float kh) {
    (void)kh;
    if (!SM.on) return false;
    if (g_sml.hide_sora && g_sml.hide_sora()) { if (SM.body && SM.off) SM.off(SM.body()); return true; }
    if (!SM.call_on || SM.acall <= 0 || !SM.pose) return false;
    float feet[3], cface = S.face;
    if (!sm_feet(feet)) return false;
    bool hang = g_sml.call_adj && g_sml.call_adj(feet, &cface);
    if (SM.body && SM.off) SM.off(SM.body());
    if (SM.shadow) SM.shadow(SM.acall, feet[1], hang ? 0.0f : 1.0f);
    if (g_sml.yoff_cm) feet[1] += g_sml.yoff_cm() * SM.u;
    SM.pose(SM.acall, SM.cslot, SM.cclock, feet, cface, SM.u);
    return true;
}

// ---- drive.h's hooks: KH2 drive state 3 while a summon is out (no Drive gain; a hit refills the summon gauge; its gauge on the plate)
static void sm_hit_refill(float drain) {
    if (SM.st != SM_ACTIVE && SM.st != SM_CALL) return;
    if (su_refill(drain, &SM.t, SM.total) > 0 && SU.prev >= 0 && SU.prev < SM.t) SU.prev = SM.t;   // (a refill gives no EXP)
}
static int smn_gauge_state(void);
static bool sm_plate(int *state, int *bars, int *fill, int *max) {
    if (SM.st == SM_OFF || fm_in_form() || !sm_gauge_of(SM.t, SM.total, SM.bar, bars, fill, max)) return false;
    *state = smn_gauge_state();
    return true;
}

// ---- the level-up show (LoK su_show: KH2's form level-up burst on Sora's centre + its SE, once per batch)
static int g_su_show_h = -1;
static void su_show(const float feet[3]) {
    float ctr[3] = {feet[0], feet[1] + 90 * SM.u, feet[2]};
    if (g_su_show_h >= 0) { if (SM.fx_alive && SM.fx_alive(g_su_show_h)) { if (SM.fx_move) SM.fx_move(g_su_show_h, ctr, S.face); } else g_su_show_h = -1; }
    if (!SU.queue) return;
    int n = SU.queue;
    SU.queue = 0;
    g_su_show_h = sora_fx_event("form_level_up", ctr, S.face, SM.u);
    bool se = sora_sfx_id("form_level_up") >= 0;
    if (se) sora_sfx_event("form_level_up", 1.0f);
    LOG("[sumlv] level-up shown (%d): Summon LV%d, fx %s, se %s", n, su_lv(), g_su_show_h >= 0 ? "system.16" : "MISSING (fx pack)", se ? "se000 #26" : "MISSING (sfx pack)");
}

// ---- the sidecar's "summon" (Summon EXP total, LoK sl_slot_save / sl_slot_load)
static void su_side_out(FILE *f) { fprintf(f, ",\"summon\":%u", su_exp_get()); }
static void su_side_in(const char *json, int found, const char *why) {
    long e = -1;
    if (!(found && *json == '{' && kd_int(json, "summon", 0, 0x7fffffffL, &e))) e = -1;
    char b[160];
    snprintf(b, sizeof b, "%s%s", why, e < 0 ? " (no \"summon\" in the sidecar: LV1)" : "");
    su_load(e, b);
}

#include "sora_totk_summon_menu.h"

// ---- the init / rest / unload (sora_totk.c)
static void summon_init(void) {
    const char *e;
    if ((e = sora_totk_cfg("TOTK_SORA_SUMMON")) && *e) SM.on = *e != '0';
    if (!SM.on) { LOG("[summon] off (TOTK_SORA_SUMMON=0; 1 = LoK's summons: Chicken Little, Genie, Peter Pan + Tinker Bell; page 2 of the command menu)"); return; }
    g_sm_party_ok = party_member_ok, g_sm_party_absorb = party_absorb_slot;   // (job p1's party: safe with it off, = no member)
    if (!dv_on()) LOG("[summon] note: the Drive gauge is off (TOTK_SORA_DRIVE): no Drive bars to pay, only the TEST AID casts");
    if ((e = sora_totk_cfg("TOTK_SORA_SUMMON_MENU")) && *e) SM.menu = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_SUMMON_DMG")) && *e) SM.dmg_pct = atoi(e) < 1 ? 1 : atoi(e) > 1000 ? 1000 : atoi(e);
    if ((e = sora_totk_cfg("TOTK_SORA_SUMMON_LOG")) && *e) SM.log = atoi(e);
    if ((e = sora_totk_cfg("TOTK_SORA_SCALL")) && *e) SM.scall = atoi(e) >= 1 && atoi(e) <= SM_NDEF ? atoi(e) : 0;
    if ((e = sora_totk_cfg("TOTK_SORA_SDONE")) && *e) SM.sdone = (float)atof(e);
    if ((e = sora_totk_cfg("TOTK_SORA_SGVER")) && *e) SMX.force = atoi(e) >= 1 && atoi(e) <= 4 ? atoi(e) : 0;
    if ((e = sora_totk_cfg("TOTK_SORA_TINKFX")) && *e) TK.fx = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_TINKHEAL")) && *e) TK.heal = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_TINKLOG")) && *e) TK.log = *e != '0';
    e = sora_totk_cfg("TOTK_SORA_FORMS_DIR");
    snprintf(SM.dir, sizeof SM.dir, "%s", e && *e ? e : SM_FORMS_DEF);
    e = sora_totk_cfg("TOTK_SORA_MODEL");
    snprintf(SM.model, sizeof SM.model, "%s", e && *e ? e : SM_MODEL_DEF);
    HMODULE exe = GetModuleHandleA(NULL);
    SM.load = (int (*)(const char *, const char *))(void *)GetProcAddress(exe, "sora_draw_actor_load");
    SM.pose = (void (*)(int, int, float, const float *, float, float))(void *)GetProcAddress(exe, "sora_draw_actor_pose");
    SM.off = (void (*)(int))(void *)GetProcAddress(exe, "sora_draw_actor_off");
    SM.shadow = (void (*)(int, float, float))(void *)GetProcAddress(exe, "sora_draw_actor_shadow");
    SM.shape = (void (*)(int, float, float, float, float))(void *)GetProcAddress(exe, "sora_draw_actor_shadow_shape");
    SM.cap = (int (*)(void))(void *)GetProcAddress(exe, "sora_draw_actor_capacity");
    SM.body = (int (*)(void))(void *)GetProcAddress(exe, "sora_draw_body");
    SM.slot_pose = (bool (*)(int, int, float, float *))(void *)GetProcAddress(exe, "sora_draw_actor_slot_pose");
    SM.world = (void (*)(int, const float *, const float *, float, float))(void *)GetProcAddress(exe, "sora_draw_actor_world");
    SM.bones = (int (*)(int))(void *)GetProcAddress(exe, "sora_draw_actor_bone_count");
    SM.blade = (void (*)(int, int, int))(void *)GetProcAddress(exe, "sora_draw_actor_blade");
    SM.weapon = (void (*)(int, bool))(void *)GetProcAddress(exe, "sora_draw_actor_weapon");
    SM.fx_alive = (int (*)(int))(void *)GetProcAddress(exe, "sora_fx_alive");
    SM.fx_move = (void (*)(int, const float *, float))(void *)GetProcAddress(exe, "sora_fx_move");
    SM.fx_kill = (void (*)(int))(void *)GetProcAddress(exe, "sora_fx_kill");
    SM.ray = (int (*)(const float *, const float *, float *, float *))(void *)GetProcAddress(exe, "sora_totk_raycast");
    SM.set_life = (int (*)(int32_t))(void *)GetProcAddress(exe, "sora_totk_link_set_life");
    char b[160];
    if (GetEnvironmentVariableA("SORA_TOTK_SM_ACT", b, sizeof b) && SM.off) {   // (a hot reload: the old copy's actors hidden)
        int hid = 0;
        for (char *q = b; *q;) {
            int a = (int)strtol(q, &q, 10);
            if (a > 0) SM.off(a), hid++;
            if (*q == ',') q++;
            else break;
        }
        LOG("[summon] hot reload: %d summon actor(s) hidden (%s), nothing absorbed (module state reset)", hid, b);
        SetEnvironmentVariableA("SORA_TOTK_SM_ACT", NULL);
    }
    // the hooks: drive.h (KH2 drive state 3), combo (no swing in the call), hits (Sora's finisher for Peter's pick), the sidecar
    g_dg_sm_out = sm_out, g_dg_sm_refill = sm_hit_refill, g_dg_sm_plate = sm_plate;   // (drive.h: KH2 drive state 3)
    g_sm_prev_veto = g_swing_veto, g_swing_veto = sm_swing_veto;
    g_sm_prev_ah_pre = g_ah_pre, g_ah_pre = sm_ah_pre;
    tl_extra_add("summon", su_side_out, su_side_in);
    smn_init();
    su_init();
    LOG("[summon] ON: %s; draw functions %s, exe actor table %d (needs %d for %s, %d for %s); forms %s, call model %s; damage %d%%, per-hit log %s; "
        "party hook %s%s%s%s",
        SM.menu ? "page 2 of the command menu (d-pad Left)" : "no menu entry (TOTK_SORA_SUMMON_MENU=0: test aids only)",
        SM.load && SM.pose && SM.off && SM.body && SM.slot_pose && SM.world && SM.bones ? "found" : "MISSING (no summon)", SM.cap ? SM.cap() : 0,
        SM_DEF[0].need, SM_DEF[0].name, SM_DEF[SM_NDEF - 1].need, SM_DEF[SM_NDEF - 1].name, SM.dir, SM.model, SM.dmg_pct, SM.log ? "on" : "off",
        "wired to the party (Donald + Goofy: party_member_ok / party_absorb_slot)",
        SM.scall ? "; TEST AID TOTK_SORA_SCALL " : "", SM.scall ? SM_DEF[SM.scall - 1].name : "", SM.sdone > 0 ? " + TOTK_SORA_SDONE" : "");
}
static void summon_rest(void) {   // no world (the title, a load): the summon goes (LoK: "a load")
    if (!SM.on) return;
    if (SM.st != SM_OFF) sm_end("a load / no world");
    smn_rest();
}
static void summon_unload(void) {
    if (!SM.on) return;
    if (SM.st != SM_OFF) sm_end("unload");
    smn_unload();
}
#endif
