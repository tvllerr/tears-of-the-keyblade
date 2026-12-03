// Sora in TotK (Tears of the Keyblade), s322 updraft: TotK's updrafts lift Sora's KH2 glide the way BotW's lift it in
// Legend of Kairi (user s322: "TotK's updrafts ... must lift Sora's KH2 glide the way BotW updrafts lift it in LoK").
// Ported from LoK (D:/SoraBotW/src/sw-a41 runtime/sora_updraft.h + sora.c: g_updraft / updraft_field_ok / fireup_at and
// the glide's section 5 block "(updraft) inside a BotW updraft column"; same rules, numbers and log words):
//   columns  the map's updraft columns (TotK actors AscendingCurrent*), built on the player's PC from his own romfs by the
//            install's updrafts step (tools/sora/installer/updrafts.py) into sora-data/world/totk_updrafts.txt = LoK's
//            "updrafts v1" file, read here once on the first glide (read only). A box of size 2 * Scale standing on its
//            position, pushing along its up axis at TotK's WindSpeed (30 m/s, 15 at the Flight Range: updrafts.py)
//   fire     LoK fireup_at: above a BURNING campfire / cooking pot within FIREUP_R across and FIREUP_H above its feet the
//            push is FIREUP_V straight up (LoK's GUESSES: 1.5 m, 15 m, 20 m/s). (s322 updraft2) LoK's own pick: every loaded
//            actor whose name holds "FireWood" or "CookSet" (exe sora_totk_find_actors) that TotK's chemical system has in
//            state 2 = burning (exe sora_totk_chem_state, runtime/sora_chem_win.c; VERIFIED live: the Flight Range campfire
//            FireWood at -3796.2 252.6 -2063.5 and the Rito lit pot read 1, unlit FireWoodLong / SignalFireWood /
//            Obj_FireWoodBundle 0; run d1 lifted at LoK's +16.67 cm a KH frame). TOTK_SORA_FIREUP_BURN=0 or an exe without
//            those exports = round 1's rule (lit pots by name Item_CookSetOnFire*, sora_totk_find_actor)
//   TotK on / off (s322 updraft2, user s322): TOTK_SORA_UPDRAFT_EVENT (1): no column lift during TotK's events (its only
//            column switch in 1.4.3's romfs: the event DmT_GE_KaraBazaAfter ForceHideActors AscendingCurrent_Desert +
//            AscendingCurrent). TOTK_SORA_UPDRAFT_GATE (0, GUESS rule, not proven live): a column lifts only while TotK's
//            own contact wind at Link (exe sora_totk_chem_wind) blows >= _GATE_MIN tenths of m/s along its up axis.
//            MEASURED: that wind is the weather wind (horizontal, y 0, 1-8 m/s) everywhere a save reaches; inside a real
//            column it was never read (no save reaches one without a teleport). TOTK_SORA_UPDRAFT_SAGE (0, GUESS): Tulin's
//            gust = that wind minus its own slow average (_SAGE_TAU tenths of s, 30) when >= _SAGE_MIN (80) while
//            Tulin's avatar (Npc_Tulin_Sage) is within _SAGE_R m (60); his gust was never triggered in a scripted run
//   lift     while the KH2 glide runs (hover / glide, sora_totk_kh2glide.h kh2g_physics) inside one, UPDRAFT_K % of the push
//            (LoK g_updraft_k 50, GUESS: BotW's paraglider does not take the wind's whole speed) is added to the glide's
//            move and sink, m/s -> cm per KH frame (LoK: k = updraftk / 100 / to_u / 60)
//   log      LoK's "[sora] updraft: in / out of column|fire <n> at x y z (<q> quiet changes before)", at most once a second
// How TotK itself lifts its paraglider (s322 recon, for the record; not read here): AI/AscendingCurrent.root.ainb feeds
// WindSpeed * a base axis of the actor's rotation + a box of Actor2xScale to ExecuteChemicalActivateWindBox (the chemical
// system's wind), fires make Chemical_Updraft (exe strings IsBurnUpdraft / NumUpdraftFire / IsStrongUpdraftSource); the
// paraglider reads the chemical wind at Link. LoK did not use BotW's own detector either (its map data + fire objects).
// LoK's main-field gate (updraft_field_ok: the area text) has no Tears read yet: the table holds Banc/MainField only and no
// column of it is within 600 m (x, z) of the shrines' own frame around 0, 0 (MEASURED s322), so a shrine never matches one.
// Settings (sora_totk_cfg: env, else totk.ini without TOTK_): TOTK_SORA_UPDRAFT=0|1 (default UPDRAFT_DEFAULT; 0 = no table
// read, no actor scan, the glide exactly as before), TOTK_SORA_UPDRAFT_K=<%> (50, LoK updraftk, 0..300),
// TOTK_SORA_FIREUP=0|1 (1, LoK fireup), TOTK_SORA_FIREUP_R / _H / _V=<tenths of a metre> (15 / 150 / 200, LoK fireupr /
// fireuph / fireupv), TOTK_SORA_UPDRAFTS_FILE=<path> (the launcher's sora-data\world\totk_updrafts.txt; else <exe
// dir>/sora-data/world/totk_updrafts.txt, then dev D:/SoraBotW/data/world/totk_updrafts.txt), TOTK_SORA_UPDRAFT_LOG=2 (+ a
// line every 0.25 s inside one: the push and the glide's dz).
// TEST AID TOTK_SORA_UPDRAFT_TEST=<x>,<z> (never for players; with TOTK_INPUT=none + TOTK_SORA_SKYDIVE_TEST's B hold): while
// the KH2 glide runs, the exe's test stick steers Sora toward world (x, z), camera relative as the skydive test aid.
// TOTK_SORA_UPDRAFT_TEST=<x>,<z>,<hx>,<hz>,<hy>: first around the holding point (hx, hz) until he is below hy, then to (x, z).
// TOTK_SORA_UPDRAFT_TEST_A=<first s>,<every s>: Switch A taps in the glide; TOTK_SORA_UPDRAFT_TEST_WALK=1: after it lands, walk on
// to (x, z) with a wind log; TOTK_SORA_UPDRAFT_LOG=3: TotK's wind at Link + Tulin's distance every 0.25 s + the fire candidates.
// TOTK_SORA_UPDRAFT_TEST_RAYS=1: once at the glide's start, two down rays (from 20 m above Sora, from 2 m below him) on a 7 x 7 m grid
// around (x, z) log the floors there (the spot's shape).
// Host test: updraft_test.c (the pure part against LoK's sora_updraft.h).
#pragma once
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef UPDRAFT_DEFAULT
#define UPDRAFT_DEFAULT 1   // (ON: verified live s322, tk_dl_rito: a test column 311.4 -> 320.0 at 13.8 m/s, the Rito pot on fire +8.8 m/s; S322_HELPER_UPDRAFT.md)
#endif

// ---- the pure part: LoK sora_updraft.h updraft_num / updraft_parse / updraft_find, verbatim (renamed)
typedef struct { float pos[3], r[9], half[3], push; } TudCol;
#define TUD_MAX 1024
#define TUD_FILE_MAX (1u << 20)

static bool tud_num(const char **s, float *out) {
    const char *p = *s;
    while (*p == ' ' || *p == '\t') p++;
    char *e;
    float v = strtof(p, &e);
    if (e == p || !isfinite(v) || !(*e == ' ' || *e == '\t' || *e == '\r' || *e == '\n' || *e == 0)) return false;
    *out = v, *s = e;
    return true;
}
// txt (NUL-terminated) -> rows in out (cap rows). Returns the row count, or -1 (why = a short reason)
static int tud_parse(const char *txt, TudCol *out, int cap, const char **why) {
    const char *dummy;
    if (!why) why = &dummy;
    *why = "";
    if (!txt) return *why = "no text", -1;
    int count = -1, used = 0;
    if (strncmp(txt, "updrafts v1 ", 12)) return *why = "not an updrafts v1 file", -1;
    const char *p = txt + 12;
    char *e;
    long c = strtol(p, &e, 10);
    if (e == p || c < 0 || c > TUD_MAX || c > cap) return *why = "bad row count", -1;
    count = (int)c, p = e;
    while (*p == ' ' || *p == '\t' || *p == '\r') p++;
    if (*p != '\n' && *p != 0) return *why = "bad header", -1;
    while (*p) {
        if (*p == '\n') { p++; continue; }
        const char *ln = p;
        while (*ln == ' ' || *ln == '\t' || *ln == '\r') ln++;
        if (*ln == '\n' || *ln == 0) { p = ln; continue; }  // (a blank line)
        if (used >= count) return *why = "more rows than the header says", -1;
        float v[16];
        const char *q = p;
        for (int i = 0; i < 16; i++)
            if (!tud_num(&q, &v[i])) return *why = "a row is not 16 finite numbers", -1;
        while (*q == ' ' || *q == '\t' || *q == '\r') q++;
        if (*q != '\n' && *q != 0) return *why = "a row has more than 16 numbers", -1;
        TudCol *u = &out[used];
        memcpy(u->pos, v, 12), memcpy(u->r, v + 3, 36), memcpy(u->half, v + 12, 12), u->push = v[15];
        if (u->half[0] < 0 || u->half[1] < 0 || u->half[2] < 0) return *why = "a negative half size", -1;
        used++, p = q;
    }
    if (used != count) return *why = "fewer rows than the header says", -1;
    return used;
}
// the push (m/s, world) of the column p (m, world) is in: its index, else -1
static int tud_find(const TudCol *t, int n, const float p[3], float push[3]) {
    for (int i = 0; i < n; i++) {
        const TudCol *u = &t[i];
        float d[3] = {p[0] - u->pos[0], p[1] - u->pos[1], p[2] - u->pos[2]};
        if (fabsf(d[0]) > u->half[0] + u->half[1] * 2 || fabsf(d[2]) > u->half[2] + u->half[1] * 2) continue;  // (cheap reject)
        float l[3];  // local = R^T * d (R rows: world = R * local)
        for (int k = 0; k < 3; k++) l[k] = u->r[0 + k] * d[0] + u->r[3 + k] * d[1] + u->r[6 + k] * d[2];
        if (fabsf(l[0]) > u->half[0] || fabsf(l[2]) > u->half[2] || l[1] < 0 || l[1] > 2 * u->half[1]) continue;
        for (int k = 0; k < 3; k++) push[k] = u->r[k * 3 + 1] * u->push;  // (R's y column = the column's up)
        return i;
    }
    return -1;
}
// LoK fireup_at's test of one burning object: p within r across and 0..h above its feet (m)
static bool tud_fire_in(const float p[3], const float feet[3], float r, float h) {
    float dx = p[0] - feet[0], dy = p[1] - feet[1], dz = p[2] - feet[2];
    return !(dx * dx + dz * dz > r * r || dy < 0 || dy > h);
}
// LoK's lift: k_pct % of push (m/s, world x y z) on top of the glide's move (cm, x z) and dz (cm, up) for kh KH frames
// (LoK: k = updraftk / 100 / to_u / 60, to_u = 0.01 u per cm; 1 TotK unit = 1 m as BotW's)
static void tud_apply(const float push[3], int k_pct, float kh, float move[2], float *dz) {
    float k = (float)k_pct / 100.0f / 0.01f / 60.0f;  // (m/s -> cm per KH frame)
    move[0] += push[0] * k * kh, move[1] += push[2] * k * kh;
    *dz += push[1] * k * kh;
}

// (s322 updraft2) LoK's rule for TotK's own wind at Link (the gate and the sage gust below): k_pct % of TotK's wind vector w
// (m/s, world) where it adds to what the column / fire rule already gave (none of those here: w alone)
static bool tud_gate_on(const float w[3], const float up[3], float min_ms) {   // (the column's own up axis; min m/s)
    return w[0] * up[0] + w[1] * up[1] + w[2] * up[2] >= min_ms;
}
// (s322 updraft2) the gust part of TotK's wind at Link: w minus the place's own slow wind (MEASURED a1-c1: TotK's contact
// wind at Link while gliding is the weather wind, horizontal, y 0, 3-7 m/s, turning over tens of seconds). base follows w
// with time constant tau s (base = w on the first call: base_ok). -> |gust| m/s, gust[3] written.
static float tud_gust(const float w[3], float base[3], bool *base_ok, float dt, float tau, float gust[3]) {
    if (!*base_ok) base[0] = w[0], base[1] = w[1], base[2] = w[2], *base_ok = true;
    for (int i = 0; i < 3; i++) gust[i] = w[i] - base[i];
    float a = tau > 0 && dt > 0 ? (dt >= tau ? 1.0f : dt / tau) : 1.0f;
    for (int i = 0; i < 3; i++) base[i] += (w[i] - base[i]) * a;
    return sqrtf(gust[0] * gust[0] + gust[1] * gust[1] + gust[2] * gust[2]);
}

#ifndef TUD_HOST
// ---- the game side (sora_totk.c: LOG, sora_totk_cfg, S, MV / kh2g_act of sora_totk_move.h + sora_totk_kh2glide.h)
typedef int (*TudFindFn)(const char *, int, uint64_t *, uint32_t *);
typedef int (*TudMtxFn)(uint64_t, uint32_t, float[12]);
typedef int (*TudFindsFn)(const char *, uint64_t *, uint32_t *, char (*)[48], int);   // exe sora_totk_find_actors (s322 updraft2)
typedef int (*TudChemStateFn)(uint64_t, uint32_t, int);                               // exe sora_totk_chem_state
typedef int (*TudChemWindFn)(uint64_t, uint32_t, float[3]);                           // exe sora_totk_chem_wind
#define TUD_FIRE_MAX 48   // (LoK: linkpos_fire_objects(o, 48))
#define TUD_CAND_MAX 96   // (updraft2: FireWood* / CookSet* actors read a scan, burning or not)
static const char *const TUD_FIRE_NAMES[] = {"Item_CookSetOnFire", "Item_CookSetOnFire_C", "Item_CookSetOnFire_PanOnly"};
static const char *const TUD_FIRE_SUBS[] = {"FireWood", "CookSet"};   // (LoK fireup_at: strstr(name, "FireWood") / "CookSet")
#define TUD_SAGE_NAME "Npc_Tulin_Sage"   // (TotK's Tulin avatar, Pack/Actor/Npc_Tulin_Sage.pack.zs: his SageSkillWind gust)
#ifndef UPDRAFT_BURN_DEFAULT
#define UPDRAFT_BURN_DEFAULT 1
#endif
#ifndef UPDRAFT_GATE_DEFAULT
#define UPDRAFT_GATE_DEFAULT 0
#endif
#ifndef UPDRAFT_SAGE_DEFAULT
#define UPDRAFT_SAGE_DEFAULT 0
#endif
static int g_updraft = UPDRAFT_DEFAULT, g_updraft_k = 50, g_ud_log = 1;
static int g_fireup = 1, g_fireup_r = 15, g_fireup_h = 150, g_fireup_push = 200;
static int g_ud_burn = UPDRAFT_BURN_DEFAULT;    // TOTK_SORA_FIREUP_BURN: TotK's own burning state (+ campfires), else round 1's lit-pot names
static int g_ud_gate = UPDRAFT_GATE_DEFAULT;    // TOTK_SORA_UPDRAFT_GATE: a table column lifts only while TotK's wind at Link blows up it
static int g_ud_gate_min = 10;                  // TOTK_SORA_UPDRAFT_GATE_MIN: tenths of a m/s along the column's up (GUESS 1 m/s)
static int g_ud_sage = UPDRAFT_SAGE_DEFAULT;    // TOTK_SORA_UPDRAFT_SAGE: Tulin's gust (TotK's wind at Link while his avatar is near)
static int g_ud_event = 1;                      // TOTK_SORA_UPDRAFT_EVENT: no column lift during TotK's events (DmT_GE_KaraBazaAfter hides the desert ones)
static int g_ud_sage_min = 80, g_ud_sage_r = 60, g_ud_sage_tau = 30;   // TOTK_SORA_UPDRAFT_SAGE_MIN (tenths of m/s above the place's wind) / _R (m) / _TAU (tenths of s): GUESSES
static struct {
    TudCol *t;
    int n;
    bool loaded;
    char file[420];
    TudFindFn find;
    TudMtxFn mtx;
    TudFindsFn finds;
    TudChemStateFn chem;
    TudChemWindFn wind;
    float fire[TUD_FIRE_MAX][3];
    char fire_nm[TUD_FIRE_MAX][48];
    int fire_name[TUD_FIRE_MAX], nfire, nfire_said, ncand, ncand_said;
    double fire_t;   // world s of the last fire scan
    int in_col;      // LoK in_col (-1 out, else column / 1000 + fire, 2000 = TotK's wind (sage))
    double t_log, said;
    int quiet;
    unsigned ins, fire_ins, sage_ins, gated, frames_in;
    float best_dz;   // (log) the most cm a KH frame the lift gave in one update this glide
    float w[3];      // TotK's wind at Link this update (exe sora_totk_chem_wind), w_ok = read
    bool w_ok, w_said_bad;
    float wbase[3], gust[3], gust_ms;   // (Tulin) the place's slow wind, the gust above it
    bool wbase_ok;
    double w_t;
    int gated_col;   // (log) the table column TotK has off at Link now, -1 none
    float sage_d;    // Tulin's avatar: metres from Link at the last scan (-1 = none loaded)
    double sage_t, wlog_t;
    // TEST AID
    bool test, steered, held, rays_done;
    float tx, tz, hx, hz, hy;
    double test_said;
    void (*stick)(int32_t, int32_t, int);
    void (*press)(uint64_t, int);
    float a_first, a_every;
    bool walk, landed_once;   // (TEST WALK)
    double g0, a_next;   // (TEST A) this glide's start, the next tap (s into it)
    unsigned a_taps;
} UD = {.in_col = -1, .gated_col = -1, .sage_d = -1, .g0 = -1};

static void ud_init(void) {
    const char *e;
    if ((e = sora_totk_cfg("TOTK_SORA_UPDRAFT")) && *e) g_updraft = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_UPDRAFT_K")) && *e) g_updraft_k = atoi(e) < 0 ? 0 : atoi(e) > 300 ? 300 : atoi(e);
    if ((e = sora_totk_cfg("TOTK_SORA_UPDRAFT_LOG")) && *e) g_ud_log = atoi(e);
    if ((e = sora_totk_cfg("TOTK_SORA_FIREUP")) && *e) g_fireup = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_FIREUP_R")) && *e) g_fireup_r = atoi(e) < 1 ? 1 : atoi(e);
    if ((e = sora_totk_cfg("TOTK_SORA_FIREUP_H")) && *e) g_fireup_h = atoi(e) < 1 ? 1 : atoi(e);
    if ((e = sora_totk_cfg("TOTK_SORA_FIREUP_V")) && *e) g_fireup_push = atoi(e) < 0 ? 0 : atoi(e);
    if ((e = sora_totk_cfg("TOTK_SORA_FIREUP_BURN")) && *e) g_ud_burn = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_UPDRAFT_GATE")) && *e) g_ud_gate = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_UPDRAFT_EVENT")) && *e) g_ud_event = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_UPDRAFT_GATE_MIN")) && *e) g_ud_gate_min = atoi(e) < 0 ? 0 : atoi(e);
    if ((e = sora_totk_cfg("TOTK_SORA_UPDRAFT_SAGE")) && *e) g_ud_sage = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_UPDRAFT_SAGE_MIN")) && *e) g_ud_sage_min = atoi(e) < 1 ? 1 : atoi(e);
    if ((e = sora_totk_cfg("TOTK_SORA_UPDRAFT_SAGE_R")) && *e) g_ud_sage_r = atoi(e) < 1 ? 1 : atoi(e);
    if ((e = sora_totk_cfg("TOTK_SORA_UPDRAFT_SAGE_TAU")) && *e) g_ud_sage_tau = atoi(e) < 1 ? 1 : atoi(e);
    if (!g_updraft) { LOG("[sora] updraft off (TOTK_SORA_UPDRAFT=0): the KH2 glide never rises"); return; }
    HMODULE exe = GetModuleHandleA(NULL);
    UD.find = (TudFindFn)(void *)GetProcAddress(exe, "sora_totk_find_actor");
    UD.mtx = (TudMtxFn)(void *)GetProcAddress(exe, "sora_totk_actor_mtx");
    UD.finds = (TudFindsFn)(void *)GetProcAddress(exe, "sora_totk_find_actors");
    UD.chem = (TudChemStateFn)(void *)GetProcAddress(exe, "sora_totk_chem_state");
    UD.wind = (TudChemWindFn)(void *)GetProcAddress(exe, "sora_totk_chem_wind");
    bool burn = g_ud_burn && UD.finds && UD.chem;
    LOG("[sora] updraft on (columns: the map's AscendingCurrent table, read at the first glide; fire: %s, r %.1f h %.1f push %.1f m/s); lift %d%%",
        !g_fireup ? "off (TOTK_SORA_FIREUP=0)" : !UD.find || !UD.mtx ? "MISSING (exe without sora_totk_find_actor / _actor_mtx)"
        : burn ? "campfires + cooking pots TotK has burning" : "cooking pots on fire",
        g_fireup_r / 10.0f, g_fireup_h / 10.0f, g_fireup_push / 10.0f, g_updraft_k);
    LOG("[sora] updraft: TotK's own state %s: burning %s, column gate %s (min %.1f m/s up), columns in events %s, Tulin's gust %s (min %.1f m/s above the place's wind, avatar within %d m)",
        UD.finds && UD.chem && UD.wind ? "read" : "NOT in this exe (sora_totk_find_actors / _chem_state / _chem_wind): round 1's rules",
        burn ? "on" : g_ud_burn ? "MISSING" : "off (TOTK_SORA_FIREUP_BURN=0)", g_ud_gate ? (UD.wind ? "on" : "MISSING") : "off",
        g_ud_gate_min / 10.0f, g_ud_event ? "off (TotK hides them)" : "on (TOTK_SORA_UPDRAFT_EVENT=0)", g_ud_sage ? (UD.wind && UD.finds ? "on" : "MISSING") : "off", g_ud_sage_min / 10.0f, g_ud_sage_r);
    if ((e = sora_totk_cfg("TOTK_SORA_UPDRAFT_TEST")) && *e && sscanf(e, "%f,%f", &UD.tx, &UD.tz) == 2) {
        UD.held = sscanf(e, "%*f,%*f,%f,%f,%f", &UD.hx, &UD.hz, &UD.hy) == 3;   // (a holding point first, until below hy)
        UD.stick = (void (*)(int32_t, int32_t, int))(void *)GetProcAddress(exe, "sora_totk_test_stick");
        UD.test = UD.stick != NULL;
        LOG("[sora] updraft TEST AID %s: the glide steers to %.1f %.1f%s", UD.test ? "on" : "OFF (no test pad in this exe)", UD.tx, UD.tz,
            UD.held ? " after circling the holding point until low enough" : "");
        // (s322 updraft2) TOTK_SORA_UPDRAFT_TEST_A=<first s>,<every s>: Switch A (TotK's interact: Tulin's gust when his prompt
        // is up) tapped 4 reads at <first> s into each glide, then every <every> s (0 = once)
        UD.walk = (e = sora_totk_cfg("TOTK_SORA_UPDRAFT_TEST_WALK")) && *e == '1';
        if (UD.walk) LOG("[sora] updraft TEST AID: after the glide lands, walk on to the target (wind log every 0.25 s)");
        if ((e = sora_totk_cfg("TOTK_SORA_UPDRAFT_TEST_A")) && *e && sscanf(e, "%f,%f", &UD.a_first, &UD.a_every) >= 1 && UD.a_first > 0) {
            UD.press = (void (*)(uint64_t, int))(void *)GetProcAddress(exe, "sora_totk_test_press");
            LOG("[sora] updraft TEST AID: A taps at %.1f s into a glide, every %.1f s%s", UD.a_first, UD.a_every, UD.press ? "" : " (NO test press in this exe)");
        }
    }
}

// LoK updraft_load: once, on the first glide with updraft on (off = the file is never opened)
static void ud_load(void) {
    if (UD.loaded) return;
    UD.loaded = true;
    char cand[3][400];
    int nc = 0;
    const char *e = sora_totk_cfg("TOTK_SORA_UPDRAFTS_FILE");
    if (e && *e) snprintf(cand[nc++], sizeof cand[0], "%s", e);
    char exe[MAX_PATH];
    DWORD k = GetModuleFileNameA(NULL, exe, sizeof exe);
    if (k > 0 && k < sizeof exe) {
        char *s = strrchr(exe, '\\'), *s2 = strrchr(exe, '/');
        if (s2 > s) s = s2;
        if (s) *s = 0, snprintf(cand[nc++], sizeof cand[0], "%s/sora-data/world/totk_updrafts.txt", exe);
    }
    snprintf(cand[nc++], sizeof cand[0], "D:/SoraBotW/data/world/totk_updrafts.txt");
    for (int c = 0; c < nc; c++) {
        FILE *f = fopen(cand[c], "rb");
        if (!f) continue;
        fseek(f, 0, SEEK_END);
        long sz = ftell(f);
        fseek(f, 0, SEEK_SET);
        char *txt = sz > 0 && sz <= (long)TUD_FILE_MAX ? (char *)malloc((size_t)sz + 1) : NULL;
        TudCol *t = (TudCol *)malloc(sizeof(TudCol) * TUD_MAX);
        if (!txt || !t || fread(txt, 1, (size_t)sz, f) != (size_t)sz) {
            fclose(f), free(txt), free(t);
            LOG("[sora] updraft: could not read %s (%ld bytes): no map updrafts", cand[c], sz);
            return;
        }
        fclose(f);
        txt[sz] = 0;
        const char *why;
        int n = tud_parse(txt, t, TUD_MAX, &why);
        free(txt);
        if (n < 0) { free(t); LOG("[sora] updraft: %s is not a valid table (%s): no map updrafts", cand[c], why); return; }
        UD.t = t, UD.n = n;
        snprintf(UD.file, sizeof UD.file, "%s", cand[c]);
        LOG("[sora] updraft: %d columns from %s", n, cand[c]);
        return;
    }
    LOG("[sora] updraft: no column table (%s; the install's updrafts step builds it): no map updrafts", nc ? cand[0] : "?");
}

// the burning cooking pots loaded now (unit pool by name), every 0.5 s while gliding
static void ud_fire_scan(double t, const float p[3]) {
    if (!g_fireup || !UD.find || !UD.mtx || (UD.fire_t > 0 && t - UD.fire_t < 0.5 && t >= UD.fire_t)) return;
    UD.fire_t = t, UD.nfire = 0;
    if (g_ud_burn && UD.finds && UD.chem) {
        // (s322 updraft2) LoK fireup_at exactly: every loaded actor whose name holds "FireWood" or "CookSet" that TotK's own
        // chemical state calls burning (exe sora_totk_chem_state 1 = state 2, the state LoK reads in BotW)
        UD.ncand = 0;
        for (int k = 0; k < (int)(sizeof TUD_FIRE_SUBS / sizeof *TUD_FIRE_SUBS); k++) {
            uint64_t a[TUD_CAND_MAX];
            uint32_t id[TUD_CAND_MAX];
            static char nm[TUD_CAND_MAX][48];
            int n = UD.finds(TUD_FIRE_SUBS[k], a, id, nm, TUD_CAND_MAX);
            bool say = g_ud_log >= 3 && n + UD.ncand != UD.ncand_said;
            UD.ncand += n;
            for (int i = 0; i < n && UD.nfire < TUD_FIRE_MAX; i++) {
                float m[12];
                int st = UD.chem(a[i], id[i], 1);
                if (say) {
                    int okm = UD.mtx(a[i], id[i], m);
                    LOG("[sora] updraft fire cand %s state %d (burnt %d frozen %d s1 %d) at %.1f %.1f %.1f", nm[i], st, UD.chem(a[i], id[i], 2), UD.chem(a[i], id[i], 3),
                        UD.chem(a[i], id[i], 4), okm ? m[3] : 0.0f, okm ? m[7] : 0.0f, okm ? m[11] : 0.0f);
                }
                if (st != 1 || !UD.mtx(a[i], id[i], m)) continue;
                UD.fire[UD.nfire][0] = m[3], UD.fire[UD.nfire][1] = m[7], UD.fire[UD.nfire][2] = m[11];
                memcpy(UD.fire_nm[UD.nfire], nm[i], 48), UD.fire_nm[UD.nfire][47] = 0, UD.fire_name[UD.nfire++] = -1;
            }
        }
        if (UD.nfire != UD.nfire_said || UD.ncand != UD.ncand_said) {
            UD.nfire_said = UD.nfire, UD.ncand_said = UD.ncand;
            int nearest = -1;
            float nd = 1e9f;
            for (int i = 0; i < UD.nfire; i++) {
                float d = hypotf(UD.fire[i][0] - p[0], UD.fire[i][2] - p[2]);
                if (d < nd) nd = d, nearest = i;
            }
            if (nearest >= 0) LOG("[sora] updraft: %d fire%s burning loaded (of %d FireWood / CookSet actors), nearest %s at %.1f %.1f %.1f (%.0f m)", UD.nfire,
                               UD.nfire == 1 ? "" : "s", UD.ncand, UD.fire_nm[nearest], UD.fire[nearest][0], UD.fire[nearest][1], UD.fire[nearest][2], nd);
            else LOG("[sora] updraft: no fire burning loaded (%d FireWood / CookSet actors)", UD.ncand);
        }
        return;
    }
    for (int k = 0; k < (int)(sizeof TUD_FIRE_NAMES / sizeof *TUD_FIRE_NAMES); k++)
        for (int nth = 0; UD.nfire < TUD_FIRE_MAX; nth++) {
            uint64_t a = 0;
            uint32_t id = 0;
            float m[12];
            if (!UD.find(TUD_FIRE_NAMES[k], nth, &a, &id)) break;
            if (!UD.mtx(a, id, m)) continue;
            UD.fire[UD.nfire][0] = m[3], UD.fire[UD.nfire][1] = m[7], UD.fire[UD.nfire][2] = m[11], UD.fire_name[UD.nfire++] = k;
        }
    if (UD.nfire != UD.nfire_said) {
        UD.nfire_said = UD.nfire;
        if (UD.nfire) LOG("[sora] updraft: %d cooking pot%s on fire loaded, first %s at %.1f %.1f %.1f", UD.nfire, UD.nfire == 1 ? "" : "s",
                          TUD_FIRE_NAMES[UD.fire_name[0]], UD.fire[0][0], UD.fire[0][1], UD.fire[0][2]);
        else LOG("[sora] updraft: no cooking pot on fire loaded");
    }
}
// (s322 updraft2) Tulin's avatar near Link? (every 0.5 s while gliding; -1 = none loaded). Position = its model matrix.
static void ud_sage_scan(double t, const float p[3]) {
    if (!UD.finds || !UD.mtx || (UD.sage_t > 0 && t - UD.sage_t < 0.5 && t >= UD.sage_t)) return;
    UD.sage_t = t;
    uint64_t a[2];
    uint32_t id[2];
    float m[12], was = UD.sage_d;
    UD.sage_d = -1;
    if (UD.finds(TUD_SAGE_NAME, a, id, NULL, 2) > 0 && UD.mtx(a[0], id[0], m))
        UD.sage_d = sqrtf((m[3] - p[0]) * (m[3] - p[0]) + (m[7] - p[1]) * (m[7] - p[1]) + (m[11] - p[2]) * (m[11] - p[2]));
    if ((was < 0) != (UD.sage_d < 0) && g_ud_log >= 1)
        LOG("[sora] updraft: Tulin's avatar %s%s", UD.sage_d < 0 ? "not loaded" : "loaded", UD.sage_d < 0 ? "" : " (his gust can lift the glide)");
}
// (s322 updraft2) TotK's own wind at Link (the chemical system's contact wind, exe sora_totk_chem_wind), every update
static void ud_wind_read(double t) {
    UD.w_ok = false;
    if (!UD.wind) return;
    int r = UD.wind(0, 0, UD.w);
    UD.w_ok = r == 1;
    if (UD.w_ok) UD.gust_ms = tud_gust(UD.w, UD.wbase, &UD.wbase_ok, (float)(t - UD.w_t), g_ud_sage_tau / 10.0f, UD.gust);
    else UD.wbase_ok = false, UD.gust_ms = 0;
    UD.w_t = t;
    if (!UD.w_ok && !UD.w_said_bad) UD.w_said_bad = true, LOG("[sora] updraft: TotK's wind at Link not readable (%d): column gate / Tulin's gust off this time", r);
}
// LoK fireup_at: the up push (m/s) when p is in the updraft of a burning pot: its list index, else -1
static int ud_fire_at(const float p[3], float push[3]) {
    float r = g_fireup_r / 10.0f, h = g_fireup_h / 10.0f;
    for (int i = 0; i < UD.nfire; i++) {
        if (!tud_fire_in(p, UD.fire[i], r, h)) continue;
        push[0] = push[2] = 0, push[1] = g_fireup_push / 10.0f;
        return i;
    }
    return -1;
}

// the glide's start (kh2g_start): a fresh count for this glide's log
static void ud_glide_start(void) { UD.frames_in = 0, UD.best_dz = 0; }

// sora_totk_kh2glide.h kh2g_physics (LoK section 5's updraft block): the push on top of the glide's move / dz (cm)
#define TUD_KIND(c) ((c) >= 2000 ? "Tulin's gust" : (c) >= 1000 ? "fire" : "column")
static void ud_glide(const float p[3], float kh, float move[2], float *dz, double t) {
    if (!g_updraft) return;
    ud_load();
    ud_fire_scan(t, p);
    if (g_ud_sage || g_ud_log >= 3) ud_sage_scan(t, p);
    if (g_ud_gate || g_ud_sage || g_ud_log >= 3) ud_wind_read(t);
    if (g_ud_log >= 3 && UD.w_ok && t - UD.wlog_t >= 0.25)   // (probe) TotK's wind at Link while gliding
        UD.wlog_t = t, LOG("[sora] updraft wind t %.2f TotK %.2f %.2f %.2f m/s (gust %.2f) at %.2f %.2f %.2f (Tulin %.1f m)", t, UD.w[0], UD.w[1], UD.w[2], UD.gust_ms, p[0], p[1], p[2], UD.sage_d);
    float push[3] = {0, 0, 0};
    int col = UD.t ? tud_find(UD.t, UD.n, p, push) : -1;
    // (s322 updraft2) a column TotK has switched off does not lift (user s322): TotK hides its columns in events
    // (EventSetting AscendingCurrent_Desert_Off: ForceHideActors in DmT_GE_KaraBazaAfter) and its logic deletes /
    // creates them (Logic/LargeDungeonWind_6e77: LargeDungeonWind_OffAscending); either way no wind box blows at Link
    if (col >= 0 && g_ud_event && (sora_totk_world_flags() & SORA_WORLD_EVENT)) col = -1;
    if (col >= 0 && g_ud_gate && UD.w_ok) {
        float up[3] = {UD.t[col].r[1], UD.t[col].r[4], UD.t[col].r[7]};
        if (!tud_gate_on(UD.w, up, g_ud_gate_min / 10.0f)) {
            if (UD.gated_col != col && g_ud_log >= 1)
                LOG("[sora] updraft: column %d is OFF in TotK (its wind at Link %.2f %.2f %.2f m/s): no lift", col, UD.w[0], UD.w[1], UD.w[2]);
            UD.gated++, UD.gated_col = col, col = -1;
        } else UD.gated_col = -1;
    } else UD.gated_col = -1;
    if (col < 0 && g_fireup) {   // (fire) a burning pot below: column ids 1000 + list index
        int f = ud_fire_at(p, push);
        if (f >= 0) col = 1000 + f;
    }
    // (s322 updraft2) Tulin's gust (user s322: "his sage ability's wind lifts the KH2 glide"): LoK has no sage; its lift rule
    // (UPDRAFT_K % of the wind) on TotK's own wind at Link while Tulin's avatar is near and no column / fire already lifts
    if (col < 0 && g_ud_sage && UD.w_ok && UD.sage_d >= 0 && UD.sage_d <= (float)g_ud_sage_r &&
        UD.gust_ms >= g_ud_sage_min / 10.0f)
        memcpy(push, UD.gust, sizeof push), col = 2000;
    if (col != UD.in_col) {   // (LoK s288: a change logged at most once a second)
        if (col >= 0) { if (col >= 2000) UD.sage_ins++; else if (col >= 1000) UD.fire_ins++; else UD.ins++; }
        if (t - UD.t_log >= 1.0 || t < UD.t_log) {
            int c = col >= 0 ? col : UD.in_col;
            LOG("[sora] updraft: %s %s %d at %.1f %.1f %.1f (%d quiet changes before)", col >= 0 ? "in" : "out of", TUD_KIND(c), c % 1000,
                p[0], p[1], p[2], UD.quiet);
            UD.t_log = t, UD.quiet = 0;
        } else UD.quiet++;
        UD.in_col = col;
    }
    if (col < 0) return;
    float dz0 = *dz;
    tud_apply(push, g_updraft_k, kh, move, dz);
    UD.frames_in++;
    if (kh > 0 && (*dz - dz0) / kh > UD.best_dz) UD.best_dz = (*dz - dz0) / kh;
    if (g_ud_log >= 2 && t - UD.said >= 0.25)
        UD.said = t, LOG("[sora] updraft t %.2f %s %d push %.2f %.2f %.2f m/s x %d%%: dz %.2f -> %.2f cm (%.2f KH f) at %.2f %.2f %.2f", t, TUD_KIND(col),
                         col % 1000, push[0], push[1], push[2], g_updraft_k, dz0, *dz, kh, p[0], p[1], p[2]);
}
// the glide's end / land (log): how long the lift ran in it
static void ud_glide_over(void) {
    UD.landed_once = true;   // (TEST WALK)
    if (g_updraft && UD.frames_in) LOG("[sora] updraft: this glide was lifted %u updates (best +%.2f cm a KH frame); columns entered %u, fires %u, Tulin's gusts %u, columns TotK had off %u updates", UD.frames_in,
                                       UD.best_dz, UD.ins, UD.fire_ins, UD.sage_ins, UD.gated);
    UD.frames_in = 0;
}

// TEST AID: steer the glide to (tx, tz); every update from kh2g_tick4
static void ud_test_tick(const float p[3], double t) {
    if (!UD.test) return;
    if (!kh2g_act(MV.act)) {
        UD.g0 = -1;
        if (UD.walk && UD.landed_once) return;   // (TEST WALK: ud_walk_tick steers)
        if (UD.steered) UD.stick(0, 0, 0), UD.steered = false;
        return;
    }
    if (UD.press && UD.a_first > 0) {   // (TEST A taps)
        if (UD.g0 < 0) UD.g0 = t, UD.a_next = UD.a_first;
        if (UD.a_next > 0 && t - UD.g0 >= UD.a_next) {
            UD.press(1, 4), UD.a_taps++;
            LOG("[sora] updraft TEST: A tap %u at %.2f s into the glide (verb %d, Tulin %.1f m, TotK wind %.2f %.2f %.2f)", UD.a_taps, t - UD.g0, sora_totk_verb(),
                UD.sage_d, UD.w[0], UD.w[1], UD.w[2]);
            UD.a_next = UD.a_every > 0 ? UD.a_next + UD.a_every : -1;
        }
    }
    double eye[3], tg[3];
    float fov, ch = MV.face;
    if (sora_totk_camera(eye, tg, &fov)) ch = (float)atan2(tg[0] - eye[0], tg[2] - eye[2]);
    bool hold = UD.held && p[1] > UD.hy;
    if (UD.held && !hold) UD.held = false, LOG("[sora] updraft TEST: below %.1f at %.2f %.2f %.2f: now to the target", UD.hy, p[0], p[1], p[2]);
    if (!hold && !UD.rays_done && MX.ray && sora_totk_cfg("TOTK_SORA_UPDRAFT_TEST_RAYS")) {
        UD.rays_done = true;   // (the floors around the target, once: down rays)
        for (int i = -3; i <= 3; i++) {
            char ln[600];
            int o = snprintf(ln, sizeof ln, "[sora] updraft TEST rays x %+d:", i);
            for (int j = -3; j <= 3; j++) {
                float a[3] = {UD.tx + i, p[1] + 20, UD.tz + j}, b[3] = {a[0], p[1] - 40, a[2]}, h[3] = {0}, n[3] = {0};
                int r = MX.ray(a, b, h, n);
                float a2[3] = {a[0], p[1] - 2, a[2]}, h2[3] = {0};
                int r2 = MX.ray(a2, b, h2, n);
                o += snprintf(ln + o, sizeof ln - o, " %.1f/%.1f", r == 1 ? h[1] : -1.0f, r2 == 1 ? h2[1] : -1.0f);
                if (o >= (int)sizeof ln) break;
            }
            LOG("%s (z %+d..+3 from %.1f %.1f)", ln, -3, UD.tx, UD.tz);
        }
    }
    float dx = (hold ? UD.hx : UD.tx) - p[0], dz = (hold ? UD.hz : UD.tz) - p[2], rel = atan2f(dx, dz) - ch;
    UD.stick((int32_t)(-sinf(rel) * 32767), (int32_t)(cosf(rel) * 32767), 6);
    UD.steered = true;
    if (t - UD.test_said >= 0.25)
        UD.test_said = t, LOG("[sora] updraft TEST steer at %.2f %.2f %.2f: target %.1f m (dx %.1f dz %.1f) face %.1f cam %.1f", p[0], p[1], p[2], hypotf(dx, dz), dx, dz,
                              MV.face * 180 / PI, ch * 180 / PI);
}
// (s322 updraft2) TEST WALK, every update from sora_totk.c (after move_tick): on the ground after the first glide
static void ud_walk_tick(const float p[3], double t) {
    // TOTK_SORA_UPDRAFT_TEST_WALK=1: after the glide lands, walk on to the target (stick held its way) and log TotK's wind at
    // Link + the table column he stands in every 0.25 s (does TotK's contact wind see a column's wind box?)
    if (!UD.test || !UD.walk || !UD.landed_once || !UD.loaded || kh2g_act(MV.act)) return;
    double eye[3], tg[3];
    float fov, ch = MV.face;
    if (sora_totk_camera(eye, tg, &fov)) ch = (float)atan2(tg[0] - eye[0], tg[2] - eye[2]);
    float dx = UD.tx - p[0], dz = UD.tz - p[2], rel = atan2f(dx, dz) - ch;
    bool there = dx * dx + dz * dz < 4.0f;
    UD.stick(there ? 0 : (int32_t)(-sinf(rel) * 32767), there ? 0 : (int32_t)(cosf(rel) * 32767), 6);
    UD.steered = true;
    if (t - UD.wlog_t >= 0.25 || t < UD.wlog_t) {
        ud_wind_read(t);
        float push[3] = {0, 0, 0};
        int col = UD.t ? tud_find(UD.t, UD.n, p, push) : -1;
        UD.wlog_t = t, LOG("[sora] updraft walk t %.2f TotK %.2f %.2f %.2f m/s (ok %d) at %.2f %.2f %.2f, table column %d (push %.1f %.1f %.1f)%s", t, UD.w[0],
                           UD.w[1], UD.w[2], UD.w_ok, p[0], p[1], p[2], col, push[0], push[1], push[2], there ? " at the target" : "");
    }
}

#endif
