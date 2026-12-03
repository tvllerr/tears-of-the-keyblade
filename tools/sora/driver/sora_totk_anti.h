// Sora in TotK (Tears of the Keyblade), s321 anti: KH2 FM's Anti Form, ported EXACTLY from Legend of Kairi
// (D:/SoraBotW/src/sw-a41 runtime/sora_anti.h + sora_form.h's Anti rows + sora_levels.h's No Experience + sora_unlock.h's
// points reset; same names, rules and log words). Included once by sora_totk_form.h (needs FM, DV, the form gauge).
// Game thread only. The pure part (SORA_ANTI_HOST: the roll, the gauge, the Revert rule, the life watch's arithmetic) is
// host tested by anti_test.c.
//
// LoK (s89 anti, recon/S89_HELPER_ANTI.md): the roll = KH2's form_choice (re:0x421D60), KH2 FM's numbers from the bake
// (never compiled in here, user rule): sstm.json AntiFormDriveCount 5 (the form gauge = 5 - 2 + 3 = 6 bars, re:0x3C17C0),
// AntiFormSubCount 6 (points taken by an Anti), AntiFormDamageRate 1.5, FinalFormSubCount 10 (taken by a Final pick);
// fmlv.json form 6 rows (Level 1..3: Growth = chance %, Exp = from that many points): 25 % from 10 points, 10 % from 5,
// else 0 %. Each Drive into another form (not Final): the roll uses the points BEFORE this Drive, then points + 1; a hit
// in battle = Anti (points - 6, floor 0). A Final pick = points - 10 (floor 0), no roll. The party check comes first: a
// Drive without both Donald and Goofy able = no roll and no point. Infinite Drive (the Debug row) = no roll, no point.
// Learning a new form resets the points to 0 (khwiki; LoK sora_unlock.h ul_new_forms: a real new form, not a load).
// Anti's rules: no Revert in battle (KH2 greys it, re:0x3F36C0; outside battle allowed), no healing (BotW's / TotK's food,
// fairies, Cure: undone by the life watch), damage taken x1.5 (AntiFormDamageRate; the extra never takes the last
// quarter heart, LoK GUESS), no EXP (plrp 0x86 item 404 No Experience; the kill still pays Drive orbs, as LoK), no Magic
// (cmd 2 DisableForm bit 6, read from cmd.json by sora_totk_form.h), 6 bars, never a Drive page row, no Keyblade (the bake's
// Anti body has no weapon mesh), its claws / kicks = KH2's body-collision windows (forms/anti_hits_r / _l.bin, two
// "blades": track 1 only in a swing, LoK blade_hits), the plain sweep (no Keyblade reach, LoK kbreach IN_ANTI), no swing
// ribbon, no Sealing Blade beam, its entry fx anti_enter_0..12 / 100..102 + SE anti_enter_100 (LoK formfx 1), its own swing
// SEs at slot + 60000 (sfx.bin formse_v1, sora_totk_form.h fm_sfx_slot).
// Tears has no party yet: the party check = g_anti_party_ok (the party job's hook; NULL = passes: LoK's party is on by
// default with Donald + Goofy both able) and the roll's "battle" = the form gauge's (g_fm_party_battle, else the stand-in:
// a live enemy within 15 m / Link hit in the last 10 s = LoK's pc_battle rule).
//
// Settings (sora_totk_cfg: env, else totk.ini without TOTK_; LoK's live keys, read at start):
//   TOTK_SORA_ANTI=0 (LoK fmanti 0: no Anti, no roll, no points, nothing loaded; default 1 = LoK's, since the s321 anti live PASS)
//   TOTK_SORA_ANTI_SUB=<n> (antisub: points an Anti takes; default the bake's AntiFormSubCount)
//   TOTK_SORA_ANTI_DMG=<pct> (antidmg: damage taken, 100..400; default the bake's AntiFormDamageRate x 100; 100 = off)
//   TOTK_SORA_ANTI_HEAL=1 (antiheal: heals allowed)  TOTK_SORA_ANTI_EXP=1 (antiexp: EXP allowed)
//   TOTK_SORA_ANTI_REVERT=0|1|2 (antirevert: never / KH2 = outside battle / always; default 1)
//   TOTK_SORA_ANTI_ULRESET=0 (LoK ulantireset: a new form learned keeps the points; default 1)
//   TEST AID TOTK_SORA_ANTI_FORCE=1 (LoK antiforce: the next real Drive turns into Anti, points + 1 - AntiFormSubCount)
// Saved: the levels sidecar's "anti" (LoK's key; a slot without it = 0 points); hot reload: LoK's SORA_KH2_ANTI_STATE.
#pragma once
#include <stdbool.h>
#include <stdint.h>

// ---- the pure part (host tested)
#define AN_NCH 4
typedef struct { int pct, pts; } AnChance;   // fmlv form 6 rows: from pts points, pct % (the last row: 0 / 0)
typedef struct {
    int on, force, sub, final_sub, drive_count, dmg_pct, heal, exp, revert;   // LoK g_fmanti / g_antiforce / g_anti_* (from the bake)
    AnChance ch[AN_NCH];
    int nch;
    int pts;
    uint32_t rng;
    int cap;      // the life Sora may have in Anti (-1 = read it next tick)
    float frac;   // the x1.5's fraction of a quarter heart, carried
    int blocked;  // heals undone this form (log)
} AnCore;
// (LoK ANTI_CHANCE walk) the chance % at <pts> points: the first row whose points are reached (rows in fmlv order 10, 5, 0)
static int anc_chance(const AnCore *c, int pts) {
    int i = 0;
    while (i < c->nch - 1 && c->ch[i].pts && pts < c->ch[i].pts) i++;
    return c->nch > 0 ? c->ch[i].pct : 0;
}
static int anc_rand100(AnCore *c) {   // (LoK anti_rand100: the same LCG)
    c->rng = c->rng * 1664525u + 1013904223u;
    return (int)((c->rng >> 8) % 100);
}
// LoK anti_choice's decision, in its order. pts changes as LoK's (the caller logs by the result).
enum { ANR_SAME, ANR_OFF, ANR_FORCED, ANR_FORCE_NOT_READY, ANR_FREE, ANR_INF, ANR_FINAL, ANR_LOCKED, ANR_PARTY, ANR_HIT,
       ANR_MISS, ANR_HIT_NOT_READY };
typedef struct { bool is_anti, is_final, free_cost, no_force, inf, allowed, party, battle, ready; } AnIn;
static int anc_choice(AnCore *c, const AnIn *in, int *chance, int *roll, int *before) {
    *chance = *roll = -1, *before = c->pts;
    if (in->is_anti) return ANR_SAME;
    if (!c->on) return ANR_OFF;
    if (c->force && !in->no_force) {   // (the Debug row keeps antiforce for the next real Drive, LoK dbm_form_tick)
        c->force = 0;
        if (!in->ready) return ANR_FORCE_NOT_READY;
        c->pts = c->pts + 1 - c->sub < 0 ? 0 : c->pts + 1 - c->sub;
        return ANR_FORCED;
    }
    if (in->free_cost) return ANR_FREE;
    if (in->inf) return ANR_INF;
    if (in->is_final) {
        c->pts = c->pts - c->final_sub < 0 ? 0 : c->pts - c->final_sub;
        return ANR_FINAL;
    }
    if (!in->allowed) return ANR_LOCKED;
    if (!in->party) return ANR_PARTY;
    *chance = anc_chance(c, c->pts), *roll = anc_rand100(c);
    bool hit = *roll < *chance && in->battle;
    c->pts++;
    if (hit && in->ready) {
        c->pts = c->pts - c->sub < 0 ? 0 : c->pts - c->sub;
        return ANR_HIT;
    }
    return hit ? ANR_HIT_NOT_READY : ANR_MISS;
}
static float anc_gauge_bars(const AnCore *c) { return (float)(c->drive_count - 2 + 3); }   // (re:0x3C17C0: n = 5 - 2; 6 bars)
static bool anc_revert_ok(const AnCore *c, bool battle) { return c->revert == 2 || (c->revert == 1 && !battle); }
// LoK anti_life_tick's arithmetic: cur = Link's life now (quarter hearts), can = it may be written. Returns the life to
// write (-1 = none); *what: 0 nothing, 1 the cap taken, 2 a heal undone, 3 the damage's extra
static int anc_life(AnCore *c, int cur, bool can, int *what, int *d) {
    *what = 0, *d = 0;
    if (cur <= 0) return -1;
    if (c->cap < 0) { c->cap = cur, *what = 1; return -1; }
    if (cur > c->cap) {
        if (!c->heal && can) { *what = 2; c->blocked++; return c->cap; }
        c->cap = cur;
    } else if (cur < c->cap) {
        int dd = c->cap - cur, v = cur;
        *d = dd;
        if (c->dmg_pct != 100 && can) {
            c->frac += (float)dd * (float)(c->dmg_pct - 100) / 100.0f;
            int extra = (int)c->frac;
            c->frac -= (float)extra;
            v = cur - extra < 1 ? (cur < 1 ? cur : 1) : cur - extra;
            *what = 3;
            c->cap = v;
            return v != cur ? v : -1;
        }
        c->cap = v;
    }
    return -1;
}

#ifndef SORA_ANTI_HOST
// ---- the game part
#define ANTI_ENV "SORA_KH2_ANTI_STATE"
static AnCore AN = {.on = 1, .revert = 1, .cap = -1};   // (s321 anti: on = LoK g_fmanti 1, after the live PASS)
static bool g_an_init, g_an_ok, g_an_ulreset = true, g_an_gate_synced;
static int g_an_gate_temples = -1;
static bool g_fm_dbg_drive;   // (sora_totk_form.h fm_dbg_tick: the Debug row's Drive = free, no antiforce, LoK dbm_form_tick)
// (the party job's hook, LoK anti_party_ok: Donald and Goofy in the party, loaded, standing, not absorbed; NULL = Tears has
// no party: passes, as LoK's default party always has both)
static bool (*g_anti_party_ok)(void);

static bool fm_in_anti(void) { return FM.st == FM_FORM && FM.form == FORM_ANTI; }
static bool anti_on(void) { return AN.on && g_an_ok; }
static void anti_persist(void) {
    char b[48];
    snprintf(b, sizeof b, "v1 pts=%d", AN.pts);
    SetEnvironmentVariableA(ANTI_ENV, b);
}
static void anti_env_init(void) {
    if (g_an_init) return;
    g_an_init = true;
    AN.rng = GetTickCount() * 2654435761u | 1;
    char b[48];
    DWORD n = GetEnvironmentVariableA(ANTI_ENV, b, sizeof b);
    int p = 0;
    if (n && n < sizeof b && sscanf(b, "v1 pts=%d", &p) == 1) AN.pts = p < 0 ? 0 : p, LOG("[anti] hot reload: %d anti points", AN.pts);
}
static void anti_load(int pts, const char *why) {   // (LoK sl_slot_load: -1 = none in the sidecar = 0)
    anti_env_init();
    AN.pts = pts < 0 ? 0 : pts;
    LOG("[anti] %s: %d anti points", why, AN.pts);
    anti_persist();
}
static void anti_set_pts(int v, const char *why) {
    anti_env_init();
    int old = AN.pts;
    AN.pts = v < 0 ? 0 : v;
    LOG("[anti] points %d -> %d (%s)", old, AN.pts, why);
    anti_persist();
}
// (LoK sora_unlock.h ul_new_forms -> anti_points_reset) a REAL new form: the temples' own count rose after this world's
// first read (a load is not learning: drive_rest clears the sync; the Debug row's fake count is not counted)
static void anti_gate(int temples) {
    if (!anti_on()) return;
    if (!g_an_gate_synced || g_an_gate_temples < 0) { g_an_gate_synced = true, g_an_gate_temples = temples; return; }
    int was = g_an_gate_temples;
    g_an_gate_temples = temples;
    for (int f = FORM_LIMIT; f <= FORM_FINAL; f++)
        if (FM_TEMPLES_NEED[f] > was && FM_TEMPLES_NEED[f] <= temples) {
            LOG("[sora] unlock: NEW Drive Form %s learned%s", FM_FORMS[f].name, g_an_ulreset ? ": Anti points reset (KH2)" : " (ulantireset 0: Anti points kept)");
            if (g_an_ulreset) {
                char why[64];
                snprintf(why, sizeof why, "new form %s learned", FM_FORMS[f].name);
                anti_set_pts(0, why);
            }
        }
}
static bool fm_battle_now(double t);   // (sora_totk_form.h: the form gauge's battle rule, LoK's party battle flag)

// fm_drive: the form a Drive gives (re:0x421D60). free_cost (a test aid's late drive, the Debug row) = only antiforce applies.
static int anti_choice(int f, bool free_cost) {
    anti_env_init();
    if (!anti_on()) return f;
    bool ready = fm_ready(FORM_ANTI), party = g_anti_party_ok ? g_anti_party_ok() : true;
    AnIn in = {.is_anti = f == FORM_ANTI, .is_final = f == FORM_FINAL, .free_cost = free_cost, .no_force = g_fm_dbg_drive,
               .inf = FM.inf != 0, .allowed = fm_unlocked(FORM_ANTI), .party = party, .ready = ready};
    in.battle = !in.is_anti && !free_cost && !in.inf && !in.is_final && in.allowed && party ? fm_battle_now(sora_totk_world_s()) : false;
    int chance, roll, before, r = anc_choice(&AN, &in, &chance, &roll, &before);
    switch (r) {
    case ANR_FORCE_NOT_READY:
        LOG("[anti] antiforce: Anti's draw actor / bake is not loaded (actor %d, %d motion slots) - %s instead", FM.actor[FORM_ANTI],
            FM.nmots[FORM_ANTI], FM_FORMS[f].name);
        return f;
    case ANR_FORCED:
        LOG("[anti] points %d -> %d (antiforce: Anti (+1 - AntiFormSubCount))", before, AN.pts);
        LOG("[anti] ROLL forced (antiforce 1): %s -> Anti", FM_FORMS[f].name);
        anti_persist();
        return FORM_ANTI;
    case ANR_INF: LOG("[anti] no roll, no point: Debug Menu Infinite Drive is ON (%d points kept)", AN.pts); return f;
    case ANR_FINAL:
        LOG("[anti] points %d -> %d (Final Form picked (FinalFormSubCount))", before, AN.pts);
        anti_persist();
        return f;
    case ANR_LOCKED: LOG("[anti] no roll: Anti not unlocked yet (%d points)", AN.pts); return f;
    case ANR_PARTY: LOG("[anti] no roll, no point: KH2 needs Donald and Goofy both able (the party job's check said no) - %d points", AN.pts); return f;
    case ANR_HIT: case ANR_MISS: case ANR_HIT_NOT_READY:
        LOG("[anti] ROLL on %s: %d points -> chance %d%%, roll %d, battle %d -> %s (points now %d)", FM_FORMS[f].name, before, chance, roll,
            in.battle, r == ANR_HIT ? "ANTI" : r == ANR_HIT_NOT_READY ? "Anti, but its actor is not loaded: no" : "no", before + 1);
        if (r == ANR_HIT) LOG("[anti] points %d -> %d (Anti (AntiFormSubCount))", before + 1, AN.pts);
        anti_persist();
        return r == ANR_HIT ? FORM_ANTI : f;
    default: return f;   // (ANR_SAME / ANR_OFF / ANR_FREE)
    }
}
static float anti_gauge_bars(void) { return anc_gauge_bars(&AN); }
static bool anti_revert_ok(void) { return anc_revert_ok(&AN, fm_battle_now(sora_totk_world_s())); }
static void anti_on_enter(void) {
    AN.cap = -1, AN.frac = 0, AN.blocked = 0;
    LOG("[anti] in Anti Form: %.0f bars, no heal %d, damage taken %d%%, no EXP %d, Revert %s", anti_gauge_bars(), !AN.heal, AN.dmg_pct,
        !AN.exp, AN.revert == 2 ? "always" : AN.revert ? "outside battle" : "never");
}
// every update (drive_tick): in Anti a life rise (food, fairy, Cure) is undone and a life drop gets its x1.5. Life = Link's
// life holder (sora_totk_link_life / _set_life: written at once, as LoK's +0x848). The extra never takes the last quarter.
static void anti_life_tick(void) {
    if (!fm_in_anti()) { AN.cap = -1; return; }
    int32_t cur = -1, mx = -1;
    bool can = sora_totk_link_life(&cur, &mx) == 1;
    if (!can) return;
    int what, d, old = AN.cap, w = anc_life(&AN, cur, can, &what, &d);
    // (Tears: hurt_tick + the form's battle watch follow Link's life; our own write is not a new hit / heal for them)
    if (w >= 0 && sora_totk_link_set_life(w) >= 0) {
        if (HU.life >= 0) HU.life = w;
        if (FM.life_prev >= 0) FM.life_prev = w;
    }
    if (what == 2 && AN.blocked <= 20) LOG("[anti] heal undone: life %d -> %d (Anti can't heal)", cur, w);
    if (what == 3) LOG("[anti] damage taken %d quarter hearts x%.2f: life %d -> %d", d, AN.dmg_pct / 100.0f, old, w >= 0 ? w : cur);
}
// sora_totk_levels.h tl_gain: KH2's No Experience (plrp 0x86 item 404) while in Anti
static bool anti_no_exp(void) { return anti_on() && fm_in_anti() && !AN.exp; }
static void drive_rest_anti(void) { g_an_gate_synced = false; }   // (a load: the next gate read is that save's, not learning)

// ---- the sidecar (LoK's "anti" member)
static void anti_side_out(FILE *f) { anti_env_init(); fprintf(f, ",\"anti\":%d", AN.pts); }
static void anti_side_in(const char *json, int found, const char *why) {
    long p = -1;
    if (!found || *json != '{' || !kd_int(json, "anti", 0, 0x7fffffffL, &p)) p = -1;
    char b[160];
    snprintf(b, sizeof b, "%s%s", why, found ? "" : " (no sidecar: 0 points)");
    anti_load((int)p, b);
}

// ---- init (sora_totk_form.h drive_init, after the params): the keys + KH2's numbers from the bake
static void anti_init(void) {
    const char *e;
    if ((e = sora_totk_cfg("TOTK_SORA_ANTI")) && *e) AN.on = *e == '1';
    if (!AN.on) { LOG("[anti] off (TOTK_SORA_ANTI=1 = KH2's Anti Form: the roll on a Drive, Anti points, Anti's body)"); return; }
    // sstm: AntiFormDriveCount / AntiFormSubCount / AntiFormDamageRate / FinalFormSubCount
    char w[200] = "", *t = pj_read(DV.dir, "sstm.json", w, sizeof w);
    const char *s = t ? kd_member(t, "sstm") : NULL;
    double dc, sc, dr, fs;
    bool ok = s && pj_member_num(s, "AntiFormDriveCount", &dc) && pj_member_num(s, "AntiFormSubCount", &sc) &&
              pj_member_num(s, "AntiFormDamageRate", &dr) && pj_member_num(s, "FinalFormSubCount", &fs);
    free(t);
    if (!ok) { LOG("[anti] OFF: sstm.json: AntiFormDriveCount / AntiFormSubCount / AntiFormDamageRate / FinalFormSubCount missing (%s)", w); return; }
    AN.drive_count = (int)dc, AN.sub = (int)sc, AN.final_sub = (int)fs, AN.dmg_pct = (int)lround(dr * 100);
    // fmlv form 6 (Anti) rows: Level 1.. = Growth (chance %), Exp (from that many points)
    PjTab f;
    if (!pj_load_table(DV.dir, "fmlv.json", &f, w, sizeof w)) { LOG("[anti] OFF: fmlv.json (%s)", w); return; }
    int cf = pj_col(&f, "Form"), cl = pj_col(&f, "Level"), cg = pj_col(&f, "Growth"), ce = pj_col(&f, "Exp");
    AN.nch = 0;
    for (int lv = 1; lv <= AN_NCH && cf >= 0 && cl >= 0 && cg >= 0 && ce >= 0; lv++) {
        int r = pj_find(&f, cf, FORM_ANTI + 1, cl, lv, 0);
        if (r < 0) break;
        AN.ch[AN.nch++] = (AnChance){(int)pj_at(&f, r, cg), (int)pj_at(&f, r, ce)};
    }
    pj_free(&f);
    if (AN.nch < 1 || AN.ch[AN.nch - 1].pts) { LOG("[anti] OFF: fmlv.json: Anti's chance rows (Form 6) missing (%d read)", AN.nch); return; }
    if (!DV.body[FORM_ANTI].ok) { LOG("[anti] OFF: body_anti.json not read: no Anti body / combo"); return; }
    // LoK's live keys (env at start)
    if ((e = sora_totk_cfg("TOTK_SORA_ANTI_SUB")) && *e) AN.sub = atoi(e) < 0 ? 0 : atoi(e);
    if ((e = sora_totk_cfg("TOTK_SORA_ANTI_DMG")) && *e) AN.dmg_pct = atoi(e) < 100 ? 100 : atoi(e) > 400 ? 400 : atoi(e);
    if ((e = sora_totk_cfg("TOTK_SORA_ANTI_HEAL")) && *e) AN.heal = *e == '1';
    if ((e = sora_totk_cfg("TOTK_SORA_ANTI_EXP")) && *e) AN.exp = *e == '1';
    if ((e = sora_totk_cfg("TOTK_SORA_ANTI_REVERT")) && *e) AN.revert = atoi(e) < 0 ? 0 : atoi(e) > 2 ? 2 : atoi(e);
    if ((e = sora_totk_cfg("TOTK_SORA_ANTI_ULRESET")) && *e) g_an_ulreset = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_ANTI_FORCE")) && *e) AN.force = *e == '1';
    g_an_ok = true;
    anti_env_init();
    tl_extra_add("anti", anti_side_out, anti_side_in);
    g_tl_no_exp = anti_no_exp;   // (LoK sl_kill: no EXP in Anti)
    char ct[96];
    int k = 0;
    for (int i = 0; i < AN.nch; i++) k += snprintf(ct + k, sizeof ct - (size_t)k, "%s%d%% from %d", i ? ", " : "", AN.ch[i].pct, AN.ch[i].pts);
    LOG("[anti] Anti Form ON (KH2's roll): chance %s points; AntiFormDriveCount %d (%.0f bars), AntiFormSubCount %d, FinalFormSubCount %d, "
        "damage taken %d%%, heal %s, EXP %s, Revert %s, ulantireset %d; party check: %s; %d points%s", ct, AN.drive_count, anti_gauge_bars(), AN.sub,
        AN.final_sub, AN.dmg_pct, AN.heal ? "allowed" : "undone", AN.exp ? "allowed" : "none", AN.revert == 2 ? "always" : AN.revert ? "outside battle" : "never",
        g_an_ulreset, g_anti_party_ok ? "the party job's" : "none in Tears (passes: LoK's party always has both)", AN.pts,
        AN.force ? "; TEST AID TOTK_SORA_ANTI_FORCE: the next real Drive turns into Anti" : "");
}
#endif   // SORA_ANTI_HOST
