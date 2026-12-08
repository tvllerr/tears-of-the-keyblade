// Sora in TotK (Tears of the Keyblade), s321 outdodge (LOKPLAN A5 / X1 without Auto): Sora's KH2 world outfits as draw-actor
// bodies, picked by the Debug Menu's Outfit row. Ported from Legend of Kairi (D:/SoraBotW/src/sw-a41 runtime/sora_outfit.h
// ofx_*, sora_dbgmenu.h row 8; same names, same rules, same log words where they fit). Included once by sora_totk.c after
// sora_totk_form.h (it asks FM / FM_FORMS / g_fm_body). Game thread only.
//
// KH2 (LoK s146, VERIFIED there with tools/outfitbake bonecmp): Sora's per-world suits are extra models of the same
// skeleton: P_EX100_NM (Halloween Town), _XM (Christmas Town), _TR (Space Paranoids), _WI (Timeless River) and one per Drive
// Form (_BTLF Valor, _MAGF Wisdom, _TRIF Master, _ULTF Final, _KH1F Limit, _HTLF Anti); all have 228 bones with the normal
// body's parents / rest pose, so the normal pose / motion bakes drive them. LoK's sorabuild steps `outfits` / `looks` / `tunic`
// bake <nm|xm|tr|wi>_<sora|valor|wisdom|limit|master|final|anti>_model.bin + (s263 looks, base body only) rx / ka / gt _sora
// (Roxas, Kairi, Green Tunic: other characters' bodies on Sora's skeleton); Tears' installer runs the same steps
// (kh2bake TEARS_FILES, LOKPLAN P1) into sora-data\outfits (the launcher's TOTK_SORA_OUTFITS_DIR).
//
// How it plugs in (LoK): an outfit body = one more draw actor from <outfit>_<body>_model.bin + the body's OWN pose bake
// (base Sora: TOTK_SORA_POSE, the exe's actor 0 bake; a form: its pose in the forms folder as sora_totk_form.h fm_load reads
// it), loaded lazily the first time it is needed (a 5-13 MB read on the game thread: one short hitch). The body switches
// ask for it: sora_totk_form.h fm_body (Drive / revert) through g_fm_body_pick, and ofx_tick swaps an already shown body
// when the wanted outfit changes (also form <-> base). Everything the exe keeps per body (shadow, ghost, tint, hidden weapon,
// blade ids) is carried over by sora_draw_set_body (runtime/sora_draw_win.c); a Keyblade picked while an outfit body exists
// is sent to that body too (LoK ofx_blade_ids, here like sora_totk_kb.h kbt_tick). Draw actors are a fixed table (exe
// SORA_DRAW_ACTORS 48): an outfit only takes a slot while OF_RESERVE stay free; a refused one logs "[outfit] no free draw
// actor" and that body stays Normal. Looks (5-7) have no form bodies: a form body stays Normal (one line, given up for the
// session). Nothing here is saved (LoK: no sidecar field); the row's value rides a DLL hot reload in the process env
// (SORA_TOTK_OUTFIT, as LoK's DBM_ENV). Tears differences: the exe's sora_draw_actor_load hands back an already loaded
// (model, pose) pair's id, so a hot reload needs no actor id list (LoK OF_ENV); a Drive Form held "away" keeps its body in
// Tears (sora_totk_form.h), so the form's outfit stays on then (LoK: away = base body).
// (s321 dream, LOKPLAN B8) Auto Outfits = LoK's Debug row 9 (ofx_auto_pick / ofx_tick; GUESS there: KH2 never changes clothes
// by time): night (19:00..05:00, LoK ofx_night) -> Halloween Town, cold -> Christmas Town (cold wins), else Normal; a change
// must hold OF_HOLD_S (LoK OF_HOLD_MS 2000) before it applies; the Outfit row, when not Normal, wins. The hour = TotK's clock
// (sora_totk_light.h lt_hour_now, engine.md 11.1; its TEST AID TOTK_SORA_LIGHT_HOUR wins, as LoK's lighthour does). Cold: LoK
// reads BotW's weather byte (snow 4 / 5) / climate; (s323 env, gap audit J5) Tears reads TotK's weather through the exe's
// sora_totk_world_env (sora_totk_light.h lt_cold_now): cold = TotK's Snowy icon (raw 4 / 5 / 10 = LoK's snow), no read yet =
// not cold. TOTK_SORA_OUTFIT_COLD=1 forces it (LoK dbmcold 1), 0 = never (LoK dbmcold 0), default -1 = the weather (LoK).
// TOTK_SORA_OUTFIT_COLD_C=<deg C> (no LoK key, default unset = off): also cold below that temperature of Link (TotK's
// QueryGetTemperature) - the stand-in for LoK's climate path (dbmcold >= 2 = a BotW climate id; TotK has no climate id read).
// TOTK_SORA_OUTFIT_AUTO=1 shows the row (default 0 = no row, exactly as before); its value starts 0 (LoK) and rides a hot
// reload in the env ("au="); TEST AID TOTK_SORA_OUTFIT_AUTO_ON=1 = the row's value 1 at the start (LoK live dbmautoout 1).
// Not here: Roxas / Mickey (not in Tears).
//
// Settings (sora_totk_cfg: env, else totk.ini without TOTK_): TOTK_SORA_OUTFIT=0|1 (default OUTFIT_DEFAULT = 1 since its s321 lab PASS; 0 = no Debug row,
// never a body change: exactly the driver before this file), TOTK_SORA_OUTFITS_DIR=<dir> (the launcher's sora-data\outfits;
// dev default D:/SoraBotW/data/outfits), TOTK_SORA_OUTFIT_RESERVE=<n> (LoK dbmofres: draw actors that stay free, default 12).
// TEST AID: TOTK_SORA_OUTFIT_TEST=<v>[,<v>...] (0..7: the Debug row's value at the first world update Sora is drawn, then the
// next one every TOTK_SORA_OUTFIT_TEST_EVERY world seconds, default 4; LoK's live dbmoutfit).
// Log tag "[outfit]".
#pragma once
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef OUTFIT_DEFAULT
#define OUTFIT_DEFAULT 1   // (s321 outdodge: ON after its lab PASS, 7 bodies + shots; LoK has the row always; 0 = Normal = no body change)
#endif
#define OF_N 8                 // 0 Normal, 1 Halloween Town (NM), 2 Christmas Town (XM), 3 Space Paranoids (TR), 4 Timeless River (WI),
                               // (LoK s263 looks, base body only) 5 Roxas (RX), 6 Kairi (KA), 7 Green Tunic (GT) (= CP_DB_OUTFITS)
#define OF_NB (FORM_ANTI + 2)  // bodies: a form id 0..FORM_ANTI, or OF_BASE = base Sora
#define OF_BASE (FORM_ANTI + 1)
#define OF_DIR_DEF "D:/SoraBotW/data/outfits"
#define OF_MIN_CAP 48          // (LoK s146b) no outfits below this many draw actors
#define OF_ENV "SORA_TOTK_OUTFIT"
#define OF_ROW 8               // the Debug Menu's Outfit row (sora_dbgmenu.h backend row 8)
#define OF_TEST_MAX 16
#define OF_ROW_AUTO 9          // the Debug Menu's Auto Outfits row (sora_dbgmenu.h backend row 9)
#define OF_HOLD_S 2.0          // (LoK OF_HOLD_MS 2000: a load briefly reads garbage)
static const char *const OF_FILE[OF_N] = {"", "nm", "xm", "tr", "wi", "rx", "ka", "gt"};
static const char *const OF_NAME[OF_N] = {"Normal", "Halloween Town", "Christmas Town", "Space Paranoids", "Timeless River", "Roxas", "Kairi", "Green Tunic"};
static const char *const OF_BODYNAME[OF_NB] = {"valor", "wisdom", "limit", "master", "final", "anti", "sora"};   // by form id; [OF_BASE] = base Sora

static int g_outfit;            // Debug Menu "Outfit" 0..OF_N - 1
static int g_outfit_auto;       // (s321 dream) Debug Menu "Auto Outfits" (LoK g_outfit_auto, default 0)
static int g_of_auto_row, g_of_cold = -1;   // TOTK_SORA_OUTFIT_AUTO (the row shown), TOTK_SORA_OUTFIT_COLD (LoK dbmcold)
static float (*g_of_hour)(void);   // (sora_totk_light.h light_init: lt_hour_now; NULL / < 0 = no hour: keep what is on)
static int (*g_of_cold_now)(void);   // (s323 env: sora_totk_light.h lt_cold_now; NULL / < 0 = no weather read: not cold)
static float g_of_cold_c = NAN;      // (s323 env) TOTK_SORA_OUTFIT_COLD_C, NaN = off
static int g_of_on = OUTFIT_DEFAULT, g_of_reserve = 12;
static struct {
    bool init;
    int (*cap)(void);
    int (*bones)(int);
    int (*body)(void);
    char dir[600];
    int act[OF_N][OF_NB];               // the loaded actor of (outfit, body) or 0
    double fail_at[OF_N][OF_NB];        // world s of a refused load (retried after 10 s)
    int fails[OF_N][OF_NB];             // failed loads; 3 = given up for the session
    int shown;                          // the outfit of the body last put on (log only)
    int sent_alt[OF_N][OF_NB], sent_sub[OF_N][OF_NB];   // the blades sent to that actor (0 = none yet)
    int test[OF_TEST_MAX], ntest, itest;   // TEST AID values, the next one
    double test_every, test_next;
    unsigned loads, swaps;
    int auto_now, auto_want;            // (s321 dream) the Auto outfit in force / the one waiting out OF_HOLD_S
    double auto_since;
    unsigned auto_n;
} OF;

static double of_now_s(void) { return qpc_ms() / 1000.0; }

static void ofx_env_save(void) {
#ifdef _WIN32
    char b[32];
    snprintf(b, sizeof b, "of=%d au=%d", g_outfit, g_outfit_auto);   // (s321 dream: + LoK's " au=")
    SetEnvironmentVariableA(OF_ENV, g_outfit || g_outfit_auto ? b : NULL);
#endif
}

// the pose bake body bi is drawn with (the outfit's actor = its model + this pose)
static void ofx_pose_path(int bi, char *out, size_t n) {
    if (bi == OF_BASE) {
        const char *e = sora_totk_cfg("TOTK_SORA_POSE");
        snprintf(out, n, "%s", e && *e ? e : "D:/SoraBotW/data/sora_pose.bin");   // (the exe's actor 0 bake, runtime/sora_draw_win.c)
        return;
    }
    // (sora_totk_form.h fm_load: Final's s91 pose when present)
    const char *v = bi == FORM_FINAL ? "_s91" : "";
    snprintf(out, n, "%s/%s_pose%s.bin", FM.dir, FM_FORMS[bi].file, v);
    if (*v && GetFileAttributesA(out) == INVALID_FILE_ATTRIBUTES) snprintf(out, n, "%s/%s_pose.bin", FM.dir, FM_FORMS[bi].file);
}

static int ofx_used(void) {
    int cap = OF.cap ? OF.cap() : 0, n = 0;
    for (int i = 0; i < cap && OF.bones && OF.bones(i) > 0; i++) n++;
    return n;
}

// the draw actor of outfit o on body bi; 0 = not available (use the normal one)
static int ofx_get(int o, int bi) {
    if (g_of_on <= 0 || o <= 0 || o >= OF_N || bi < 0 || bi > OF_BASE) return 0;
    if (OF.act[o][bi] > 0) return OF.act[o][bi];
    double now = of_now_s();
    if (OF.fail_at[o][bi] > 0 && now - OF.fail_at[o][bi] < 10.0) return 0;   // (a refused one is retried every 10 s)
    if (OF.fails[o][bi] >= 3) return 0;   // (given up for the session)
    int cap = OF.cap ? OF.cap() : 0, used = ofx_used();
    if (cap < OF_MIN_CAP) {
        OF.fails[o][bi] = 3;
        static bool said;
        if (!said) said = true, LOG("[outfit] this exe has %d draw actors (< %d): no outfits", cap, OF_MIN_CAP);
        return 0;
    }
    char mp[700], pp[700];
    snprintf(mp, sizeof mp, "%s/%s_%s_model.bin", OF.dir, OF_FILE[o], OF_BODYNAME[bi]);
    if (GetFileAttributesA(mp) == INVALID_FILE_ATTRIBUTES) {   // (a look has no form bodies; never read the pose for it)
        OF.fails[o][bi] = 3;
        LOG("[outfit] %s %s: %s missing; stays Normal for this session", OF_NAME[o], OF_BODYNAME[bi], mp);
        return 0;
    }
    if (cap - used <= g_of_reserve) {
        OF.fail_at[o][bi] = now;
        LOG("[outfit] no free draw actor for %s %s: %d of %d used, %d must stay free (TOTK_SORA_OUTFIT_RESERVE); stays Normal",
            OF_NAME[o], OF_BODYNAME[bi], used, cap, g_of_reserve);
        return 0;
    }
    ofx_pose_path(bi, pp, sizeof pp);
    double t0 = qpc_ms();
    int id = sora_draw_actor_load(mp, pp);
    if (id <= 0) {
        OF.fail_at[o][bi] = now, OF.fails[o][bi]++;
        LOG("[outfit] %s %s: actor load failed (%s with %s); stays Normal", OF_NAME[o], OF_BODYNAME[bi], mp, pp);
        return 0;
    }
    OF.act[o][bi] = id, OF.loads++;
    LOG("[outfit] %s %s: body loaded (draw actor %d) in %.0f ms (%d of %d actors used)", OF_NAME[o], OF_BODYNAME[bi], id, qpc_ms() - t0, ofx_used(), cap);
    return id;
}

// (s321 dream, LoK ofx_night / ofx_auto_pick) -1 = no hour (keep what is on), else 0 Normal / 1 Halloween / 2 Christmas
static bool ofx_night(float hour) { return hour >= 19.0f || hour < 5.0f; }   // (LoK: sora_light.h's sun is up 05:00..19:00, GUESS)
static int ofx_auto_pick(void) {
    float hour = g_of_hour ? g_of_hour() : -1.0f;
    if (hour < 0) return -1;
    int wc = g_of_cold == -1 && g_of_cold_now ? g_of_cold_now() : -1;   // (s323 env: LoK's snow weather, TotK's Snowy icon)
    bool cold = g_of_cold == 1 || wc == 1;
    int a = cold ? 2 : ofx_night(hour) ? 1 : 0;
    if (OF.auto_n++ % 300 == 0)
        LOG("[outfit] auto env: hour %.2f weather cold %d (%s) cold key %d -> %s", hour, wc, wc < 0 ? "no TotK weather read" : "TotK's Snowy icon / COLD_C", g_of_cold, cold ? "cold (Christmas Town)" : a ? "night (Halloween Town)" : "day (Normal)");
    return a;
}
static int ofx_want(void) {
    if (g_of_on <= 0) return 0;
    if (g_outfit) return g_outfit;
    return g_outfit_auto ? OF.auto_now : 0;   // (LoK ofx_want)
}
static bool ofx_in_form(void) { return FM.st == FM_FORM && FM.form >= 0 && FM.form < FM_NB; }
// (LoK ofx_actor_base / ofx_actor_form) the body a switch asks for: the outfit's, or 0 = the normal one
static int ofx_body_pick(int f) { return ofx_get(ofx_want(), f < 0 ? OF_BASE : f); }
static bool ofx_is_sora_actor(int id) {
    if (id == 0) return true;
    for (int f = 0; f < FM_NB; f++)
        if (FM.actor[f] > 0 && FM.actor[f] == id) return true;
    for (int o = 1; o < OF_N; o++)
        for (int b = 0; b < OF_NB; b++)
            if (OF.act[o][b] > 0 && OF.act[o][b] == id) return true;
    return false;
}

// (LoK ofx_blade_ids via kb_send) the equipped Keyblade on every loaded outfit body, as sora_totk_kb.h kbt_tick does for
// base Sora + the forms (base body: FORM_VALOR's 2nd blade, as kbt_tick's actor 0)
static void ofx_blades(void) {
#ifndef SORA_TOTK_NO_KB
    if (!kbt_on() || !KBT.blade) return;
    int alt = kbt_alt1(KBT.kb[KB_MAIN]);
    for (int o = 1; o < OF_N; o++)
        for (int b = 0; b < OF_NB; b++) {
            int id = OF.act[o][b];
            if (id <= 0) continue;
            int sub = kbt_alt1(kb_sub_id(KBT.kb, b == OF_BASE ? FORM_VALOR : b));
            if (OF.sent_alt[o][b] == alt && OF.sent_sub[o][b] == sub) continue;
            KBT.blade(id, 0, alt), KBT.blade(id, 1, sub);
            OF.sent_alt[o][b] = alt, OF.sent_sub[o][b] = sub;
            LOG("[outfit] %s %s (actor %d): Keyblade %s (alt %d), 2nd blade alt %d", OF_NAME[o], OF_BODYNAME[b], id, kb_name(KBT.kb[KB_MAIN]), alt, sub);
        }
#endif
}

static int ofx_set(int o, const char *why) {
    o = o < 0 ? 0 : o >= OF_N ? OF_N - 1 : o;
    g_outfit = o;
    ofx_env_save();
    LOG("[outfit] outfit %d (%s) (%s)", o, OF_NAME[o], why);
    return g_outfit;
}
// the Debug Menu row (sora_totk_camp.h g_tc_row_state / _set, LoK dbm_state / dbm_set row 8)
static int ofx_row_state(void) { return g_outfit; }
static int ofx_row_set(int val, const char *why) {
    val = val < 0 || val >= OF_N ? 0 : val;
    if (val == g_outfit) return val;
    return ofx_set(val, why);
}
// (s321 dream) the Auto Outfits row (LoK dbm_set row 9)
static int ofx_auto_state(void) { return g_outfit_auto; }
static int ofx_auto_set(int val, const char *why) {
    val = val != 0;
    if (val == g_outfit_auto) return val;
    g_outfit_auto = val;
    ofx_env_save();
    LOG("[dbgmenu] auto outfits: %s (%s)", val ? "ON, night -> Halloween Town, cold -> Christmas Town (the Outfit row wins when not Normal)" : "OFF", why);
    return g_outfit_auto;
}

// once per world update (sora_totk.c, after drive_tick): the TEST AID, then swap the body on screen if its outfit is not
// the wanted one (LoK ofx_tick)
static void ofx_tick(double t) {
    if (g_of_on <= 0) return;
    if (OF.ntest && OF.itest < OF.ntest && g_sora_shown && t >= OF.test_next) {
        char why[64];
        snprintf(why, sizeof why, "TEST AID TOTK_SORA_OUTFIT_TEST %d of %d", OF.itest + 1, OF.ntest);
        ofx_row_set(OF.test[OF.itest++], why);
        OF.test_next = t + OF.test_every;
    }
    if (g_outfit_auto && !g_outfit) {   // (s321 dream, LoK ofx_tick: the Auto outfit, after OF_HOLD_S)
        int a = ofx_auto_pick();
        double now = of_now_s();
        if (a >= 0 && a != OF.auto_now) {
            if (OF.auto_want != a) OF.auto_want = a, OF.auto_since = now;
            if (now - OF.auto_since >= OF_HOLD_S) {
                LOG("[outfit] auto: %s -> %s", OF_NAME[OF.auto_now], OF_NAME[a]);
                OF.auto_now = a;
            }
        } else OF.auto_want = OF.auto_now;
    } else if (OF.auto_now) OF.auto_now = 0, OF.auto_want = 0;
    if (!OF.body) return;
    bool in_form = ofx_in_form();
    int f = in_form ? FM.form : -1;
    int id = ofx_body_pick(f);
    if (id <= 0) id = in_form ? FM.actor[f] : 0;
    int cur = OF.body();
    ofx_blades();
    if (cur == id || !ofx_is_sora_actor(cur)) return;   // (a body of another module is left alone)
    sora_draw_set_body(id);
    g_fm_body = id;   // (sora_totk.c: the weapon flag + the motion slots go to the body drawn; same skeleton + pose bake)
    g_gblend = -1, g_glast_ok = false;   // (no blend across two bodies: a cut, as fm_body)
    OF.shown = ofx_want(), OF.swaps++;
    LOG("[outfit] %s on %s: body actor %d -> %d", OF_NAME[OF.shown], in_form ? FM_FORMS[f].name : "base Sora", cur, id);
}

static void outfit_init(void) {
    const char *e;
    if ((e = sora_totk_cfg("TOTK_SORA_OUTFIT")) && *e) g_of_on = *e != '0';
    if (g_of_on <= 0) { LOG("[outfit] off (TOTK_SORA_OUTFIT=1 = LoK's Debug Menu Outfit row: KH2's world outfits)"); return; }
    e = sora_totk_cfg("TOTK_SORA_OUTFITS_DIR");
    snprintf(OF.dir, sizeof OF.dir, "%s", e && *e ? e : OF_DIR_DEF);
    if ((e = sora_totk_cfg("TOTK_SORA_OUTFIT_RESERVE")) && *e) g_of_reserve = atoi(e) < 0 ? 0 : atoi(e) > 40 ? 40 : atoi(e);
    OF.test_every = 4.0;
    if ((e = sora_totk_cfg("TOTK_SORA_OUTFIT_TEST_EVERY")) && *e && atof(e) > 0) OF.test_every = atof(e);
    if ((e = sora_totk_cfg("TOTK_SORA_OUTFIT_TEST")) && *e) {
        for (const char *p = e; *p && OF.ntest < OF_TEST_MAX;) {
            char *end;
            long v = strtol(p, &end, 10);
            if (end == p) break;
            OF.test[OF.ntest++] = v < 0 ? 0 : v >= OF_N ? OF_N - 1 : (int)v;
            p = *end == ',' ? end + 1 : end;
        }
    }
    HMODULE exe = GetModuleHandleA(NULL);
    OF.cap = (int (*)(void))(void *)GetProcAddress(exe, "sora_draw_actor_capacity");
    OF.bones = (int (*)(int))(void *)GetProcAddress(exe, "sora_draw_actor_bone_count");
    OF.body = (int (*)(void))(void *)GetProcAddress(exe, "sora_draw_body");
#ifdef _WIN32
    char b[32];
    int v;
    int au = 0;
    if (GetEnvironmentVariableA(OF_ENV, b, sizeof b) && sscanf(b, "of=%d au=%d", &v, &au) >= 1) {
        if (v > 0 && v < OF_N) g_outfit = v, LOG("[outfit] hot reload: outfit %d (%s) still on", v, OF_NAME[v]);
        if (au) g_outfit_auto = 1, LOG("[outfit] hot reload: auto outfits still on");
    }
#endif
    // (s321 dream) Auto Outfits: the row only with TOTK_SORA_OUTFIT_AUTO=1
    if ((e = sora_totk_cfg("TOTK_SORA_OUTFIT_AUTO")) && *e) g_of_auto_row = *e == '1';
    if ((e = sora_totk_cfg("TOTK_SORA_OUTFIT_COLD")) && *e) g_of_cold = atoi(e) == 1 ? 1 : atoi(e) == 0 ? 0 : -1;
    if ((e = sora_totk_cfg("TOTK_SORA_OUTFIT_COLD_C")) && *e) g_of_cold_c = (float)atof(e);   // (s323 env, no LoK key: off unset)
    if (!g_of_auto_row) g_outfit_auto = 0;
    else if ((e = sora_totk_cfg("TOTK_SORA_OUTFIT_AUTO_ON")) && *e == '1') ofx_auto_set(1, "TEST AID TOTK_SORA_OUTFIT_AUTO_ON");
    g_fm_body_pick = ofx_body_pick;
#ifndef SORA_TOTK_NO_CAMP
    g_tc_row_state[OF_ROW] = ofx_row_state, g_tc_row_set[OF_ROW] = ofx_row_set;
    if (g_of_auto_row) g_tc_row_state[OF_ROW_AUTO] = ofx_auto_state, g_tc_row_set[OF_ROW_AUTO] = ofx_auto_set;
#endif
    if (g_of_auto_row) LOG("[outfit] Auto Outfits row ON (value %d, cold %d, cold below %.1f C; the hour + weather: TotK's through sora_totk_light.h)",
                           g_outfit_auto, g_of_cold, g_of_cold_c);
    LOG("[outfit] ON: Debug Menu row Outfit (%d values), bodies from %s; exe calls: capacity %s (%d), bone_count %s, body %s; reserve %d actors%s",
        OF_N, OF.dir, OF.cap ? "ok" : "MISSING", OF.cap ? OF.cap() : 0, OF.bones ? "ok" : "MISSING", OF.body ? "ok" : "MISSING (no swap)",
        g_of_reserve, OF.ntest ? ", TEST AID TOTK_SORA_OUTFIT_TEST" : "");
}

// the old copy (sora_mod_unload): an outfit body drawn goes back to the normal one (the new copy's own ofx_tick puts it on again)
static void outfit_unload(void) {
    if (g_of_on <= 0 || !OF.body) return;
    int cur = OF.body();
    bool mine = false;
    for (int o = 1; o < OF_N; o++)
        for (int b = 0; b < OF_NB; b++) mine |= OF.act[o][b] > 0 && OF.act[o][b] == cur;
    if (mine) {
        int id = ofx_in_form() ? FM.actor[FM.form] : 0;
        sora_draw_set_body(id > 0 ? id : 0);
        LOG("[outfit] unload: body actor %d -> %d", cur, id > 0 ? id : 0);
    }
    LOG("[outfit] outfit %d (%s): %u bodies loaded, %u swaps", g_outfit, OF_NAME[g_outfit], OF.loads, OF.swaps);
}
