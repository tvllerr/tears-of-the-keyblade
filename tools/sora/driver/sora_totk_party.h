// Sora in TotK (Tears of the Keyblade), s321 p1: Donald + Goofy, Legend of Kairi's party (D:/SoraBotW/recon/s321/
// S321_HELPER_PARTYPLAN.md, job P1). Included once by sora_totk.c after the headers it uses (hits, levels, magic, form, mimic,
// hurt, camp, params). Game thread only.
//
// SHARED CORE: LoK's own sora_party.h CORE (sw-a41 runtime/sora_party.h lines up to SORA_PARTY_CORE_ONLY's #ifndef: the trail,
// KH2's formation slots + speed bands, turn, warp-back, floor rays, knockdown, KH2's friend battle AI, Donald's spells, Goofy's
// abilities, MP + MP Charge, the stand-in swap state) is compiled straight from the sw-a41 tree through the -I list, with
// SORA_PARTY_HOST_TABLES: its KH2 DATA-FILE numbers are 0 there and are filled HERE from the installer's bake of the player's own
// KH2 (KH2FREE, Q-C ruling s321): prty WalkSpeed / RunSpeed / TurnSpeed / MpChargeTime (by the character's objentry moveset),
// plrp MP, the 03system weapon stat rows (Str / Mag), sstm Blow* / FallMax, 00battle lvup (EXP / Str / Mag per level). KH2-exe
// numbers (friend_param, B rows, action rows), structural ids and LoK's GUESSes stay compiled in the core, as LoK has them.
//
// GLUE (this file, ported by copy from LoK sora_party.h's GLUE, sw-a41 @ 80341cae, same names): the draw (pose + 8-frame motion
// blend + shadow + Goofy's thrown shield), the bakes, the hooks the core calls (damage = Tears' KH2 formula sl_kh_apply with the
// MEMBER's Str / Mag at his level for Sora's EXP; the hit through Tears' hit queue totk_flinch_damage; the kill credited to Sora
// (tl_on_hit = levels' EXP, KILL line, kill_watch, on_kill_hit), fx through the exe's sora_fx_*, sounds through sora_sfx.c),
// hidden while Sora is not driven, the knockdown blast on Link's knockdown verb, LoK's Debug rows "Party 1" / "Party 2" (the
// stand-ins Riku / Auron / Mulan / Aladdin / Jack Sparrow / Cloud + None; session only, rides a hot reload in SORA_PARTY_PICK as
// LoK), the HUD plates through the exe's sora_hud_party / sora_hud_party_face (helper e1: looked up by name, one line when absent),
// Drive Form absorb (form.h's g_fm_absorb / g_fm_party_battle).
//
// When they are there (LoK: they join when Roxas becomes Sora at the paraglider; Tears has no Roxas, user Q3 s320: "they join at
// the paraglider"): TotK's IsGet.Parasail (sora_totk_gdt_u32, murmur3 0x3ab92852 as chestabil) read every 2 s; before it no party.
// Vehicles (user s321, Q-B a = LoK's rule unchanged): they follow Sora's grounded trail; past 25 m (PARTY_WARP_CM) they reappear
// beside him, after he lands when he is in the air (pwarpair 0). TotK's glide = LoK's glide (Sora driven in the air).
//
// NOT ported (each one log line at start; questions in recon/s321/S321_HELPER_P1.md):
//   - (s321 ghost: PORTED, sora_totk_ghost.h ghost_party_member: LoK s87c's water ghost, Link's Cct water surface vs their
//     feet at Sora's ghost alpha, TOTK_SORA_GHOST + TOTK_SORA_PARTY_WET)
//   - co-op (pcap / net / pmpdmg): single player only. (s324 tcoop02: the CO-OP driver (SORA_TOTK_NET) defines the hooks
//     PT_PCAP_COMMIT / PT_PCAP_WEAPON (LoK pcap_commit / pcap_weapon at these draw sites) and PT_MP_SCALE (LoK pmpdmg) in
//     sora_totk_netfx.h; the single-player driver has none of them: they compile to nothing / d unchanged here)
// (s321 partyfx) PORTED since p1: the stand-ins' own KH2 sparks + swing ribbon (LoK s223 rikufx, sora_pfx.h through the core;
// TOTK_SORA_PARTY_PFX, LoK "set pfx"): the sparks spawn by name through the exe's sora_fx_find / sora_fx_event (any exe since
// s321 polish), the ribbon on the exe's party ribbons 2 / 3 (sora_fx_trail_slots / sora_fx_trail_put, s321 partyfx exe; an
// older exe: one NEEDS EXE RELINK line, no ribbon). Goofy's Bash shield spins in flight (LoK s58 goofy_weapon_flight.bin,
// W_EX030 motion 201; TOTK_SORA_PARTY_SPIN) through sora_draw_actor_weapon_at_bones (s321 partyfx exe; older: one NEEDS EXE
// RELINK line, the shield flies rigid as p1 drew it).
// (s321 partysfx) PORTED since p1: the party's VOICES (LoK PSFX_SETS + psfx_voice: attack / hurt / blow / stun end from the motion
// bake's vsb_voice2 triggers, Donald's spell + Cure voices from his script, KH2's vtbl priority + partner-name pick) and their
// play_sound SEs (LoK PSFX_WEAPON: Donald's / Goofy's weapon swings, every body + weapon SE of a stand-in), the numbers from the bake
// params/party_sfx.json (00battle vtbl + the msets, params_bake.py); also LoK's stand-in footsteps and Goofy's effect-element SEs
// (psfx_char). No party_sfx.json: those voices / swings stay off (one line), the rest as p1. Under TOTK_SORA_PARTY_SFX (LoK psfx).
//
// Settings (sora_totk_cfg: env, else totk.ini): TOTK_SORA_PARTY (default 1 = LoK, flipped s321 after the live PASS), TOTK_SORA_PARTY_DIR
// (the bakes, default D:/SoraBotW/data/party), TOTK_SORA_PARAMS_DIR (as drive.h), TOTK_SORA_PARTY_COMBAT 1 (LoK pcombat),
// _PARTY_DMG 50 (LoK pdmg: only on the no-level-table fallback; KH2's formula has no party multiplier, as LoK khformula),
// _PARTY_RAY 1 (pray), _PARTY_SFX 1 (psfx: 0 off, 1 all, 2 no footsteps), _PARTY_FX 1 (their spell / hit effects), _PARTY_HUD 1
// (hudparty), _PARTY_LOG 1 (plog + pclog), _PARTY_LVLOG 0 (a damage-formula line per hit), (s321 partyfx) _PARTY_PFX
// (PT_PFX_DEF; LoK pfx 1: the stand-ins' own sparks + ribbon, 0 = the Kingdom Key's sparks, no ribbon, as p1), _PARTY_SPIN
// (PT_SPIN_DEF; LoK: always with an s58 exe: Goofy's shield spins in flight, 0 = rigid, as p1), (s321 partysfx) _PARTY_SFX_LOG 0
// (LoK psfxlog: a "[party] sfx <who>: <name> -> <handle>" line per party sound).
// TEST AIDS: TOTK_SORA_PARTY_FORCE=1 (join without the paraglider), TOTK_SORA_PARTY_CAST=<action>[,<who>[,<s>]] (LoK "party cast": once,
// <s> (default 3; s321 partyfx: the third field) s after they are placed; _PARTY_CAST_HURT=1 first sets Link to half his life), TOTK_SORA_PARTY_PICK=<c1>,<c2> (LoK pchar1 /
// pchar2 at start: sora_pchar.h ids 0 Donald 1 Goofy 2 Riku 3 Auron 4 Mulan 5 Aladdin 6 Sparrow 7 Cloud, 8 = None),
// TOTK_SORA_PARTY_FAR=<m>[,<s>] (s321 p1, for the reappear check: <s> s after they join (default 4) both are moved <m> m behind Sora
// once; the core's LoK rule then puts them back beside him past 25 m, after he lands when he is in the air).
#pragma once
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#define SORA_PARTY_CORE_ONLY
#define SORA_PARTY_HOST_TABLES
#define PARTY_LOG LOG   // (Tears' LOG drops LoK's trailing \n)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wunused-function"   // (LoK's core helpers for the co-op / plimit glue stay unused here)
#pragma clang diagnostic ignored "-Wmissing-field-initializers"   // (LoK's PartyDef rows leave no_blow out, as in LoK)
#pragma clang diagnostic ignored "-Wsign-compare"
#include "sora_party.h"   // (sw-a41 runtime/, the -I list: LoK's own file)
#pragma clang diagnostic pop
#include "sora_totk_pwade.h"   // (s322 lokgaps: the floor ray through the water, LoK's wading)
#ifndef SORA_PARTY_HOST_TABLES_OK
#error "sora_party.h of SORA_BOTW_SRC has no SORA_PARTY_HOST_TABLES switch (sw-a41 s321 p1 b321-p1 or newer): merge sora-a41 there or set SORA_BOTW_SRC"
#endif

int sora_sfx_play_at(int id, float gain, const float pos[3]);   // (sora_totk_sfx.c = BotW's sora_sfx.c)

#define PT_EXPORT_(name) (void *)GetProcAddress(GetModuleHandleA(NULL), name)   // (the exe's exports, looked up by name as LoK)

#ifndef PT_PCAP_COMMIT   // (s324 tcoop02: the co-op driver's LoK pcap hooks, sora_totk_netfx.h; single player: nothing)
#define PT_PCAP_COMMIT(i, chr, pos, face, slot, clock, floor_y, ghost, blend, from_slot, from_clock, w, sh) ((void)0)
#define PT_PCAP_WEAPON(i, shown) ((void)0)
#endif
#ifndef PT_MP_SCALE
#define PT_MP_SCALE(d) (d)   // (s324 tcoop02: LoK pmpdmg in the co-op driver; single player: the damage unchanged)
#endif
#ifndef PT_COOP_ROW   // (s324 tcoop02: LoK s267 "one party member per player" on a Party row pick, co-op driver only)
#define PT_COOP_ROW(slot, none, c, val, why) ((void)0)
#endif

// ---- settings + state (Tears)
#ifndef PT_PFX_DEF
#define PT_PFX_DEF 1    // (s321 partyfx: LoK's g_pfx 1; ON after the FULL shots: Riku's own ribbon + pfx_riku_hit1 sparks)
#endif
#ifndef PT_SPIN_DEF
#define PT_SPIN_DEF 1   // (s321 partyfx: LoK's s58 spin; ON after the FULL shots + "shield drawn spinning" lines)
#endif
static struct {
    int on, force, combat, ray, sfx, fx, hud, log, lvlog, cast_hurt;
    int sfxlog;                     // (s321 partysfx) LoK psfxlog: a line per party sound
    int pfx, spin;                  // (s321 partyfx) LoK g_pfx; Goofy's shield spin (LoK s58)
    int dmg_pct;                    // LoK pdmg
    bool inited, loaded, tables_ok, joined;
    int glider;                     // IsGet.Parasail: -1 unknown, 0 not yet, 1 got
    double glider_at;               // world s of the next read
    int (*gdt_u32)(int, uint32_t, uint32_t *);
    int (*ray_fn)(const float *, const float *, float *, float *);
    PwRayLayerFn ray_layer;         // (s322 lokgaps) sora_totk_raycast_layer; NULL = an older exe (the water stops the ray)
    int wade, wade_log, wade_probe; // (s322 lokgaps) TOTK_SORA_PARTY_WADE / _WADE_LOG / _WADE_PROBE (TEST AID)
    unsigned wade_casts, wade_hits; // (summary) floor / wall casts that met water first; of them, reached the bed
    char dir[512], pdir[600], why[240];
    char cast[32], cast_who[16];
    double cast_at;                 // world s the cast fires (< 0 none / done)
    double cast_s;                  // (s321 partyfx) s after the join (TOTK_SORA_PARTY_CAST's 3rd field, default 3)
    float far_m;                    // TEST AID TOTK_SORA_PARTY_FAR=<m>[,<s>]: both moved <m> m behind Sora once
    double far_s, far_at;
    int pick[2];                    // TOTK_SORA_PARTY_PICK (-1 none)
    int verb_was;                   // the knockdown-verb edge
    unsigned hits, kills, refused;  // (summary)
    bool hidden_logged;
} PT = {.on = 1, .combat = 1, .ray = 1, .sfx = 1, .fx = 1, .hud = 1, .log = 1, .pfx = PT_PFX_DEF, .spin = PT_SPIN_DEF, .dmg_pct = 50, .glider = -1, .cast_at = -1, .far_s = 4, .far_at = -1,
        .pick = {-1, -1}, .verb_was = -1};
#define PT_PARASAIL 0x3ab92852u   // murmur3("IsGet.Parasail"), Bool (recon/s320 R11; sora_totk_chestabil.h CH_PARASAIL)

// ---- the KH2 numbers from the bake (SORA_PARTY_HOST_TABLES): structural ids per character (sora_pchar.h order)
// objentry NeoMoveset = the prty row's key (LoK's comments: Donald 17, Goofy 20, Riku 35, Auron 24, Mulan 25, Aladdin 23,
// Sparrow 36; Cloud has none: LoK's GUESS = the party's numbers, here Auron's row whose friend block he uses)
static const int PT_MOVESET[PCH_N] = {17, 20, 35, 24, 25, 23, 36, 24};
// 03system item stat row ids of their weapons (LoK's offsets: Mage's Staff @0x13F34, Knight's Shield @0x13FE4, Way to the Dawn
// @0x14144, Battlefields of War @0x140B4, Sword of the Ancestor @0x140C4, Scimitar @0x140A4, Skill and Crossbones @0x14134 =
// stat ids 86 / 99 / 121 / 112 / 113 / 111 / 120 counted from the Kingdom Key's 80 @0x13ED4, 16 bytes a row); Cloud -1 = none
// (LoK's GUESS Str 3 Mag 0 stays compiled in his row)
static const int PT_WSTAT[PCH_N] = {86, 99, 121, 112, 113, 111, 120, -1};
static PartyDef *pt_def_of(int c) {   // the character's PartyDef row the core reads (Donald / Goofy: their slot's)
    static PartyDef *const D[PCH_N] = {&PARTY[0], &PARTY[1], &PARTY_RIKU, &PARTY_AURON, &PARTY_MULAN, &PARTY_ALADDIN, &PARTY_SPARROW, &PARTY_CLOUD};
    return pchar_valid(c) ? D[c] : NULL;
}
static PLv *pt_lv_of(int c) {
    switch (c) {
    case PCH_DONALD: return PARTY_LV[0];
    case PCH_GOOFY: return PARTY_LV[1];
    case PCH_RIKU: return PARTY_LV_RIKU;
    case PCH_AURON: case PCH_MULAN: case PCH_ALADDIN: case PCH_SPARROW: return PARTY_LV_MEMBERS[c - PCH_AURON];
    default: return NULL;   // (Cloud: LoK's PCHAR_LV = Auron's curve)
    }
}
// lvup.json {"chars": {"<id>": [[Exp, Strength, Magic, ...] x 99]}}: row k = the step to level k + 2 (its Exp) with level
// k + 1's Str / Mag (LoK's generated PARTY_LV: {EXP that reaches L = row L-2's Exp (0 at L 1), Str / Mag = row L-1's})
static bool pt_lvup_char(const char *chars, int id, PLv *out, char *why, size_t wn) {
    char key[8];
    snprintf(key, sizeof key, "%d", id);
    const char *a = kd_member(chars, key);
    if (!a || *kd_ws(a) != '[') { snprintf(why, wn, "lvup.json: no character %d", id); return false; }
    const char *p = kd_ws(kd_ws(a) + 1);
    int n = 0;
    uint32_t prev_exp = 0;
    while (*p == '[' && n < 99) {
        const char *q = kd_ws(p + 1), *e;
        double v[3];
        for (int k = 0; k < 3; k++) {
            v[k] = pj_num_at(q, &e);
            if (!e || isnan(v[k])) { snprintf(why, wn, "lvup.json: character %d row %d: bad cell %d", id, n, k); return false; }
            q = kd_ws(e);
            if (*q == ',') q = kd_ws(q + 1);
        }
        out[n].exp = n ? prev_exp : 0, out[n].str = (uint8_t)v[1], out[n].mag = (uint8_t)v[2];
        prev_exp = (uint32_t)v[0];
        if (!(p = kd_skip_val(p, 1))) { snprintf(why, wn, "lvup.json: character %d row %d: bad JSON", id, n); return false; }
        n++, p = kd_ws(p);
        if (*p == ',') p = kd_ws(p + 1);
    }
    if (n != 99) { snprintf(why, wn, "lvup.json: character %d has %d rows (99 wanted)", id, n); return false; }
    return true;
}
// Fill every zeroed field of the core from the bake; false + why = no party (as kh2data: one line, never a crash)
static bool pt_tables_load(void) {
    char w[240] = "";
    PjTab prty = {0}, plrp = {0};
    bool ok = false;
    char *items = NULL, *lvup = NULL;
    do {
        if (!pj_load_table(PT.pdir, "prty.json", &prty, w, sizeof w)) break;
        if (!pj_load_table(PT.pdir, "plrp.json", &plrp, w, sizeof w)) break;
        // prty.json's "moveset" [[moveset, row], ...] is not a cols / rows table: read the pairs by hand
        char *pt = pj_read(PT.pdir, "prty.json", w, sizeof w);
        if (!pt) break;
        const char *ms = kd_member(pt, "moveset");
        int row_of[PCH_N];
        for (int c = 0; c < PCH_N; c++) row_of[c] = -1;
        if (ms && *kd_ws(ms) == '[') {
            const char *p = kd_ws(kd_ws(ms) + 1);
            while (*p == '[') {
                const char *q = kd_ws(p + 1), *e;
                double a = pj_num_at(q, &e);
                q = e ? kd_ws(e) : NULL;
                if (q && *q == ',') q = kd_ws(q + 1);
                double b = q ? pj_num_at(q, &e) : NAN;
                for (int c = 0; c < PCH_N; c++)
                    if (a == PT_MOVESET[c]) row_of[c] = (int)b;
                if (!(p = kd_skip_val(p, 1))) break;
                p = kd_ws(p);
                if (*p == ',') p = kd_ws(p + 1);
            }
        }
        free(pt);
        int cw = pj_col(&prty, "WalkSpeed"), cr = pj_col(&prty, "RunSpeed"), ct = pj_col(&prty, "TurnSpeed"), cm = pj_col(&prty, "MpChargeTime");
        int pc = pj_col(&plrp, "Character"), pm = pj_col(&plrp, "Mp");
        if (cw < 0 || cr < 0 || ct < 0 || cm < 0 || pc < 0 || pm < 0) { snprintf(w, sizeof w, "prty / plrp columns missing"); break; }
        items = pj_read(PT.pdir, "item.json", w, sizeof w);
        if (!items) break;
        PjTab st = {0};
        const char *so = kd_member(items, "stats"), *sc = kd_member(items, "stat_cols");
        (void)sc;
        // item.json: "stat_cols" + "stats" (pj_table wants "cols" + "rows": a tiny object made of the two)
        {
            const char *a = kd_member(items, "stat_cols");
            const char *ea = a ? kd_skip_val(kd_ws(a), 1) : NULL, *eb = so ? kd_skip_val(kd_ws(so), 1) : NULL;
            if (!a || !so || !ea || !eb) { snprintf(w, sizeof w, "item.json: no stat_cols / stats"); break; }
            size_t la = (size_t)(ea - kd_ws(a)), lb = (size_t)(eb - kd_ws(so));
            char *o = malloc(la + lb + 32);
            if (!o) { snprintf(w, sizeof w, "out of memory"); break; }
            snprintf(o, la + lb + 32, "{\"cols\":%.*s,\"rows\":%.*s}", (int)la, kd_ws(a), (int)lb, kd_ws(so));
            bool t = pj_table(o, &st, w, sizeof w);
            free(o);
            if (!t) break;
        }
        int si = pj_col(&st, "Id"), sa = pj_col(&st, "Attack"), sm = pj_col(&st, "Magic");
        lvup = pj_read(PT.pdir, "lvup.json", w, sizeof w);
        const char *chars = lvup ? kd_member(lvup, "chars") : NULL;
        bool bad = !chars || si < 0 || sa < 0 || sm < 0;
        if (bad && !*w) snprintf(w, sizeof w, "lvup.json: no chars / item.json: no Id / Attack / Magic");
        for (int c = 0; c < PCH_N && !bad; c++) {
            PartyDef *d = pt_def_of(c);
            int r = row_of[c];
            if (r < 0 || r >= prty.nrow) { snprintf(w, sizeof w, "prty.json: no row for moveset %d (%s)", PT_MOVESET[c], PCH_TAB[c].key); bad = true; break; }
            if (c != PCH_CLOUD) d->walk = (float)pj_at(&prty, r, cw);
            d->run = (float)pj_at(&prty, r, cr), d->turn = (float)pj_at(&prty, r, ct), d->mp_charge = (float)pj_at(&prty, r, cm);
            int lvc = PCH_TAB[c].lvup ? PCH_TAB[c].lvup : PCH_TAB[PCH_AURON].lvup;   // (Cloud: Auron's rows, LoK's GUESS)
            int pr = pj_find(&plrp, pc, lvc, -1, 0, 0);
            if (pr < 0) { snprintf(w, sizeof w, "plrp.json: no character %d (%s)", lvc, PCH_TAB[c].key); bad = true; break; }
            d->mp_max = (float)pj_at(&plrp, pr, pm);
            if (PT_WSTAT[c] >= 0) {
                int sr = pj_find(&st, si, PT_WSTAT[c], -1, 0, 0);
                if (sr < 0) { snprintf(w, sizeof w, "item.json: no stat row %d (%s's weapon)", PT_WSTAT[c], PCH_TAB[c].key); bad = true; break; }
                d->wstr = (uint8_t)pj_at(&st, sr, sa), d->wmag = (uint8_t)pj_at(&st, sr, sm);
            }
            PLv *lv = pt_lv_of(c);
            if (lv && !pt_lvup_char(chars, PCH_TAB[c].lvup, lv, w, sizeof w)) { bad = true; break; }
            if (!(d->run > 0) || !(d->turn > 0) || !(d->mp_max > 0) || !(d->mp_charge > 0)) {
                snprintf(w, sizeof w, "%s: prty / plrp numbers not positive", PCH_TAB[c].key); bad = true; break;
            }
        }
        pj_free(&st);
        if (bad) break;
        // sstm (the core's KD_* knockdown numbers)
        static const char *const SK[6] = {"BlowUp", "BlowSpeed", "BlowBrakeXZ", "BlowMinXZ", "BlowBrakeUp", "FallMax"};
        for (int k = 0; k < 6; k++) {
            double v = pj_sstm(SK[k], NAN, "[party] knockdown");
            if (isnan(v)) { snprintf(w, sizeof w, "sstm.json: no %s", SK[k]); bad = true; break; }
            g_pkd_sstm[k] = (float)v;
        }
        if (bad) break;
        ok = true;
    } while (0);
    pj_free(&prty), pj_free(&plrp), free(items), free(lvup);
    if (!ok) snprintf(PT.why, sizeof PT.why, "%s", w);
    return ok;
}

// (Cloud's walk: LoK 2.3333 cm / frame = his R10A's own root, 168 cm in 72 frames: measured from his motion bake's walk slot)
static void party_cloud_walk(int slot) {
    const PMotX *w = pmot_find(slot, PARTY[slot].slot[1]);
    if (w && w->root && w->frames) {
        float dx = w->root[w->frames * 4] - w->root[0], dz = w->root[w->frames * 4 + 2] - w->root[2];
        PARTY[slot].walk = hypotf(dx, dz) / (float)w->frames;
    }
    if (!(PARTY[slot].walk > 0)) PARTY[slot].walk = PARTY[slot].run > 0 ? PARTY[slot].run / 4 : 2;   // (no root: GUESS)
    LOG("[party] Cloud: walk %.4f cm / frame from his walk slot %d's root (LoK: R10A's own, 168 cm / 72 frames)", PARTY[slot].walk, PARTY[slot].slot[1]);
}

// ---- (s321 partysfx) the party's KH2 voice rows + play_sound SEs (LoK sora_party.h s56 / s220 riku2 / s223 voices PSFX_SETS /
// PSFX_WEAPON, same names and types). LoK compiles the numbers; here they come from the bake params/party_sfx.json
// (tools/sora/kh2bake/params_bake.py: 00battle vtbl rows + the body / weapon msets' play_sound rows of the player's own KH2).
// PSFX_SETS below = the KEYS only (which vtbl row of which character the party plays + the sfx pack's set name for it: LoK's
// rows, LoK's order); pri / n / name_w are 0 here and filled from the bake: pri = the row's priority byte, n = its choices whose
// cue has audio (the pack's <key>_<set>.<k>), name_w = the weight of its -3 (partner name) choice. PSFX_WEAPON = the bake's
// play_sound rows that have a pack name (LoK's rows: Donald's / Goofy's weapon swings, every body + weapon row of a stand-in).
typedef struct { uint8_t member, vtbl, pri; const char *base; uint8_t n, name_w; } PSfxSet;
static PSfxSet PSFX_SETS[] = {
    {PCH_DONALD, 4, 0, "attack", 0, 0}, {PCH_DONALD, 6, 0, "spell", 0, 0}, {PCH_DONALD, 21, 0, "cure_self", 0, 0},
    {PCH_DONALD, 3, 0, "item", 0, 0}, {PCH_DONALD, 29, 0, "hurt", 0, 0}, {PCH_DONALD, 30, 0, "hurt_low", 0, 0},
    {PCH_DONALD, 1, 0, "blown", 0, 0}, {PCH_DONALD, 2, 0, "ko", 0, 0}, {PCH_DONALD, 10, 0, "stun_end", 0, 0},
    {PCH_DONALD, 16, 0, "megaduck", 0, 0},   // (LoK s150: Duck Flare's Megaduck voice; plimit.h calls it)
    {PCH_GOOFY, 6, 0, "spell", 0, 0},        // (LoK s149: Goofy's limit voice)
    {PCH_GOOFY, 4, 0, "attack", 0, 0}, {PCH_GOOFY, 3, 0, "item", 0, 0}, {PCH_GOOFY, 29, 0, "hurt", 0, 0},
    {PCH_GOOFY, 30, 0, "hurt_low", 0, 0}, {PCH_GOOFY, 1, 0, "blown", 0, 0}, {PCH_GOOFY, 2, 0, "ko", 0, 0},
    {PCH_GOOFY, 10, 0, "stun_end", 0, 0},
#define PSFX_STANDIN(c) {c, 4, 0, "attack", 0, 0}, {c, 6, 0, "attack2", 0, 0}, {c, 3, 0, "item", 0, 0}, {c, 29, 0, "hurt", 0, 0}, \
    {c, 30, 0, "hurt_low", 0, 0}, {c, 1, 0, "blown", 0, 0}, {c, 2, 0, "ko", 0, 0}, {c, 10, 0, "stun_end", 0, 0}
    PSFX_STANDIN(PCH_RIKU), PSFX_STANDIN(PCH_AURON), PSFX_STANDIN(PCH_MULAN), PSFX_STANDIN(PCH_ALADDIN), PSFX_STANDIN(PCH_SPARROW),
#undef PSFX_STANDIN
};
#define PSFX_SETS_N ((int)(sizeof PSFX_SETS / sizeof PSFX_SETS[0]))
typedef struct { uint8_t member; uint16_t slot, frame; char name[32]; } PSfxW;
#define PSFX_W_MAX 192
static PSfxW PSFX_WEAPON[PSFX_W_MAX];
static int g_psfx_wn;           // PSFX_WEAPON rows filled
static bool g_psfx_tab;         // party_sfx.json read: voices + play_sound rows on (else: footsteps / effect / hit SEs only, as p1)
static char g_psfx_why[240];    // (no bake) why, for the start line
// party_sfx.json -> PSFX_SETS' pri / n / name_w + PSFX_WEAPON; false + g_psfx_why = no voice / swing rows (the party stays on)
static bool psfx_tables_load(const char *dir) {
    char w[200] = "";
    PjTab vt = {0};
    bool ok = false;
    g_psfx_wn = 0;
    for (int k = 0; k < PSFX_SETS_N; k++) PSFX_SETS[k].pri = PSFX_SETS[k].n = PSFX_SETS[k].name_w = 0;
    char *b = pj_read(dir, "party_sfx.json", w, sizeof w);
    do {
        if (!b) break;
        const char *chs = kd_member(b, "chars");
        bool bad = false;
        for (int c = 0; c < PCH_N && !bad; c++) {
            long v = -1;
            if (PCH_TAB[c].sfx && (!chs || !kd_int(chs, PCH_TAB[c].key, 0, 255, &v) || v != PCH_TAB[c].lvup))
                snprintf(w, sizeof w, "party_sfx.json: chars.%s = %ld, sora_pchar.h's vtbl character %d", PCH_TAB[c].key, v, PCH_TAB[c].lvup), bad = true;
        }
        if (bad) break;
        if (!pj_table(kd_member(b, "vtbl"), &vt, w, sizeof w)) {
            char t[200];
            snprintf(t, sizeof t, "party_sfx.json vtbl: %s", w), snprintf(w, sizeof w, "%s", t);
            break;
        }
        int cc = pj_col(&vt, "Character"), ci = pj_col(&vt, "Id"), cp = pj_col(&vt, "Priority"), cv[5], cw[5], ca[5];
        for (int j = 0; j < 5; j++) {
            char nm[16];
            snprintf(nm, sizeof nm, "Vsb%d", j), cv[j] = pj_col(&vt, nm);
            snprintf(nm, sizeof nm, "Weight%d", j), cw[j] = pj_col(&vt, nm);
            snprintf(nm, sizeof nm, "Audio%d", j), ca[j] = pj_col(&vt, nm);
            bad |= cv[j] < 0 || cw[j] < 0 || ca[j] < 0;
        }
        if (bad || cc < 0 || ci < 0 || cp < 0) { snprintf(w, sizeof w, "party_sfx.json vtbl: columns missing"); break; }
        for (int k = 0; k < PSFX_SETS_N && !bad; k++) {
            PSfxSet *s = &PSFX_SETS[k];
            int r = pj_find(&vt, cc, PCH_TAB[s->member].lvup, ci, s->vtbl, 0);
            if (r < 0) { snprintf(w, sizeof w, "party_sfx.json: no vtbl row %d of character %d (%s)", s->vtbl, PCH_TAB[s->member].lvup, PCH_TAB[s->member].key), bad = true; break; }
            s->pri = (uint8_t)pj_at(&vt, r, cp);
            for (int j = 0; j < 5; j++) {   // (LoK's n = the choices with a sound; name_w = the -3 pick's weight, re:0x3CDB60)
                if (pj_at(&vt, r, ca[j]) == 1) s->n++;
                if (pj_at(&vt, r, cv[j]) == -3) s->name_w = (uint8_t)pj_at(&vt, r, cw[j]);
            }
        }
        if (bad) break;
        // play: {"cols": [... 6], "rows": [[Character, Slot, Frame, Se, Weapon, "Name"], ...]} (pj_table holds numbers only: by hand)
        const char *pl = kd_member(b, "play"), *rows = pl ? kd_member(pl, "rows") : NULL;
        if (!rows || *kd_ws(rows) != '[') { snprintf(w, sizeof w, "party_sfx.json: no play rows"); break; }
        const char *p = kd_ws(kd_ws(rows) + 1);
        int nrow = 0;
        while (*p == '[' && !bad) {
            const char *q = kd_ws(p + 1), *e = NULL;
            double v[5];
            for (int j = 0; j < 5 && !bad; j++) {
                v[j] = pj_num_at(q, &e);
                if (!e || isnan(v[j])) { snprintf(w, sizeof w, "party_sfx.json play row %d: bad cell %d", nrow, j), bad = true; break; }
                q = kd_ws(e);
                if (*q == ',') q = kd_ws(q + 1);
            }
            if (bad) break;
            const char *se = *q == '"' ? kd_skip_str(q) : NULL;
            if (!se) { snprintf(w, sizeof w, "party_sfx.json play row %d: no name", nrow), bad = true; break; }
            size_t nl = (size_t)(se - 1 - (q + 1));
            int m = -1;
            for (int c = 0; c < PCH_N; c++)
                if (PCH_TAB[c].sfx && PCH_TAB[c].lvup == (int)v[0]) m = c;
            if (nl && m >= 0) {   // ("" = the packs give it no name: LoK has no row)
                if (g_psfx_wn >= PSFX_W_MAX || nl >= sizeof PSFX_WEAPON[0].name) { snprintf(w, sizeof w, "party_sfx.json: more than %d named play rows or a long name", PSFX_W_MAX), bad = true; break; }
                PSfxW *r = &PSFX_WEAPON[g_psfx_wn++];
                r->member = (uint8_t)m, r->slot = (uint16_t)v[1], r->frame = (uint16_t)v[2];
                memcpy(r->name, q + 1, nl), r->name[nl] = 0;
            }
            if (!(p = kd_skip_val(p, 1))) { snprintf(w, sizeof w, "party_sfx.json play row %d: bad JSON", nrow), bad = true; break; }
            nrow++, p = kd_ws(p);
            if (*p == ',') p = kd_ws(p + 1);
        }
        if (bad) break;
        if (*p != ']' || !g_psfx_wn) { snprintf(w, sizeof w, "party_sfx.json: play rows end badly or none is named"); break; }
        ok = true;
    } while (0);
    pj_free(&vt), free(b);
    snprintf(g_psfx_why, sizeof g_psfx_why, "%s", ok ? "" : w);
    if (!ok) {
        g_psfx_wn = 0;
        for (int k = 0; k < PSFX_SETS_N; k++) PSFX_SETS[k].pri = PSFX_SETS[k].n = PSFX_SETS[k].name_w = 0;
    }
    return g_psfx_tab = ok;
}

#ifndef SORA_TOTK_PARTY_HOST   // (party_test.c: the tables + the core only; the glue below needs the game)
// ---- the draw (runtime/sora_draw_win.c sora_draw_actor_*: looked up by name, as LoK)
static struct {
    int (*load)(const char *model_path, const char *pose_path);
    void (*pose)(int id, int slot, float clock, const float feet[3], float face, float scale);
    void (*shadow)(int id, float floor_y, float strength);
    void (*shape)(int id, float radius, float fade_h, float min_scale, float min_alpha);
    void (*off)(int id);
    int (*bones)(int id);
    bool (*slot_pose)(int id, int slot, float clock, float *out);
    void (*world)(int id, const float *bones, const float feet[3], float face, float scale);
    void (*weapon)(int id, bool shown);
    void (*weapon_at)(int id, const float pos[3], float yaw, float scale);   // (Tears: no bones / n, sora_draw.h)
    // (s321 partyfx) LoK's weapon_at WITH bones (sora_draw_actor_weapon_at_bones; NULL = an exe before s321 partyfx: rigid)
    void (*weapon_at_b)(int id, const float *bones, int n, const float pos[3], float yaw, float scale);
} PD;
// (s321 partyfx, LoK s58 sora_party.h pwf_load / pwf_sample, same names) <name>_weapon_flight.bin ('SKRP' v1 of the weapon
// alone, partybake "wpose" with PARTYBAKE_SEEK=1): KH2's motion of the thrown weapon object, its own space (Goofy: W_EX030
// motion 201 = slot 804, 20 frames, loops from 0). Kept in memory (~4 KB, never freed, as LoK). None = the shield flies rigid.
#define PWF_SLOT 804
static struct { int nb, frames; const float *m; } g_pwf[PARTY_N];
static void pwf_load(int i, const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) { LOG("[party] %s: no weapon flight bake %s", PARTY[i].name, path); return; }
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    uint8_t *b = n > 16 ? (uint8_t *)malloc((size_t)n) : NULL;
    if (!b || fread(b, 1, (size_t)n, f) != (size_t)n || memcmp(b, "SKRP", 4)) {
        fclose(f), free(b);
        LOG("[party] %s: bad weapon flight bake %s", PARTY[i].name, path);
        return;
    }
    fclose(f);
    uint32_t ns, nb;
    memcpy(&ns, b + 8, 4), memcpy(&nb, b + 12, 4);
    for (uint32_t k = 0; k < ns && 16 + (k + 1) * 8 <= (uint32_t)n; k++) {
        uint16_t slot, poses;
        uint32_t off;
        memcpy(&slot, b + 16 + k * 8, 2), memcpy(&poses, b + 18 + k * 8, 2), memcpy(&off, b + 20 + k * 8, 4);
        if (slot != PWF_SLOT || poses < 2 || !nb || nb > 16 || off + (size_t)poses * nb * 48 > (size_t)n) continue;
        g_pwf[i].nb = (int)nb, g_pwf[i].frames = poses - 1, g_pwf[i].m = (const float *)(b + off);
        LOG("[party] %s: weapon flight motion (slot %d, %d frames, %u bones): the shield spins in flight (LoK s58)", PARTY[i].name, PWF_SLOT, poses - 1, nb);
        return;
    }
    free(b);
    LOG("[party] %s: weapon flight bake %s has no slot %d", PARTY[i].name, path, PWF_SLOT);
}
// its bones at KH clock t (looped; between baked frames blended, rows re-normalised as the party blend does)
static const float *pwf_sample(int i, float t) {
    static float out[16 * 12];
    int nb = g_pwf[i].nb, n = g_pwf[i].frames;
    if (!g_pwf[i].m || nb <= 0 || n <= 0) return NULL;
    float f = fmodf(t > 0 ? t : 0, (float)n);
    int f0 = (int)f;
    if (f0 >= n) f0 = n - 1;
    float u = f - (float)f0;
    const float *a = g_pwf[i].m + (size_t)f0 * nb * 12, *b = a + (size_t)nb * 12;   // (pose n = pose 0: the loop)
    for (int k = 0; k < nb; k++) {
        float *d = out + k * 12, len[3];
        const float *x = a + k * 12, *y = b + k * 12;
        for (int r = 0; r < 3; r++) {
            float la = sqrtf(rgc_dot(x + 3 * r, x + 3 * r)), lb = sqrtf(rgc_dot(y + 3 * r, y + 3 * r));
            len[r] = la + (lb - la) * u;
        }
        for (int j = 0; j < 12; j++) d[j] = x[j] + (y[j] - x[j]) * u;
        if (u > 0) rgc_ortho_rows(d, len);
    }
    return out;
}
#define PARTY_MAX_BONES 256
static int g_party_id[PARTY_N] = {-1, -1};
static float g_pb_from[PARTY_N][PARTY_MAX_BONES * 12], g_pb_cur[PARTY_N][PARTY_MAX_BONES * 12];
static bool g_pb_cur_ok[PARTY_N], g_pw_on[PARTY_N], g_pw_hid[PARTY_N];
static bool g_pwfield;   // (LoK s218 pwfield, default 0: a stand-in's weapon hidden on his field slots)
static int g_party_hud_on = 1;
static struct {   // the exe's fx (sora_fx_win.c), as drive.h DVX
    int (*alive)(int);
    void (*move)(int, const float *, float);
    void (*kill)(int);
    void (*fadeout)(int, float);
} PFX;

// ---- sounds (LoK s56 psfx + s220 riku2 / s223 voices, sora_party.h, same names): footsteps + effect-element SEs from the motion
// bake's frame triggers (id 2 / id 1), the VOICES (frame trigger id 14 = vsb_voice2 p1 vtbl; Donald's script moments PSND_ACT /
// PSND_CURE_VOICE) and the play_sound SEs (swings) by the rows of params/party_sfx.json (psfx_tables_load above), the hit SEs.
// Voices: KH2's vtbl pick as LoK plays it (-3 = the partner's name with its weight, else one of the n voiced choices) and one voice
// channel per member (taken when silent or priority >= the playing line's, which it stops: re:0x3CE580 / re:0x3CE260).
// A stand-in sounds only when this sfx.bin has his marker <key>_sfx_v1 (LoK psfx_char). No party_sfx.json (a bake before s321
// partysfx): one line at the first sound, no voices / swing SEs, the rest as p1 (footsteps of Donald / Goofy, Donald's effects, hits).
// TOTK_SORA_PARTY_SFX 0 off / 1 all / 2 no footsteps (LoK psfx), TOTK_SORA_PARTY_SFX_LOG 1 = a line per party sound (LoK psfxlog).
bool sora_sfx_playing(int h);   // (sora_totk_sfx.c = LoK's sora_sfx.c)
void sora_sfx_stop(int h);
static struct {
    int ready, mode;   // ready: -1 not probed, 0 off (no party sounds in this sfx.bin / sfx off), 1 on; mode = TOTK_SORA_PARTY_SFX
    bool log;
    uint32_t rnd;
    int8_t has[PCH_N];   // a stand-in's sounds are in this sfx.bin (<key>_sfx_v1): 0 not probed, 1 yes, -1 no (he stays silent)
    struct PSfxM { bool seen; int slot; float clock; int voice, vpri; uint64_t present; uint8_t step[11]; } m[PARTY_N];
} PS = {.ready = -1, .mode = 1, .m = {{.voice = -1}, {.voice = -1}}};
static bool psfx_on(void) {
    if (PS.ready < 0) {
        PS.mode = PT.sfx, PS.log = PT.sfxlog;
        PS.rnd = (uint32_t)GetTickCount() | 1;
        PS.ready = sora_sfx_ready() && sora_sfx_id("donald_step0.0") >= 0;
        if (!PS.ready)
            LOG("[party] sfx: no party sounds in this sfx.bin or sfx off: party sounds off (TOTK_SORA_PARTY_SFX %d)", PS.mode);
        else if (g_psfx_tab)
            LOG("[party] sfx: footsteps, effect SEs, hit SEs, voices (%d vtbl rows from party_sfx.json) + swing SEs (%d play_sound rows) on "
                "(TOTK_SORA_PARTY_SFX %d, log %d)", PSFX_SETS_N, g_psfx_wn, PS.mode, PS.log);
        else
            LOG("[party] sfx: footsteps, effect SEs, hit SEs on; voices + swing SEs OFF: %s (re-run the install's bake: params/party_sfx.json) "
                "(TOTK_SORA_PARTY_SFX %d)", g_psfx_why, PS.mode);
    }
    return PS.ready > 0 && PS.mode > 0;
}
static int psfx_rand(int n) { return PS.rnd = PS.rnd * 214013u + 2531011u, n > 0 ? (int)((PS.rnd >> 16) & 0x7fff) % n : 0; }
static int psfx_play(int i, const char *name, const float at[3]) {
    int id = sora_sfx_id(name);
    int h = id >= 0 ? sora_sfx_play_at(id, 1.0f, at ? at : P.m[i].pos) : -1;
    if (PS.log) LOG("[party] sfx %s: %s -> %d", PARTY[i].name, name, h);
    return h;
}
// the character standing in slot i whose sounds play, -1 = none (LoK psfx_char: Donald / Goofy always; a stand-in with sound rows
// when this sfx.bin has his marker <key>_sfx_v1, one line per character; Cloud none)
static int psfx_char(int i) {
    int c = i >= 0 && i < PARTY_N ? g_pchar[i] : -1;
    if (!pchar_valid(c) || !PCH_TAB[c].sfx) return -1;
    if (PCH_TAB[c].home >= 0) return c;
    if (!PS.has[c] && PS.ready > 0) {
        char nm[40];
        snprintf(nm, sizeof nm, "%s_sfx_v1", PCH_TAB[c].key);
        PS.has[c] = sora_sfx_id(nm) >= 0 ? 1 : -1;
        LOG("[party] sfx: %s %s", PCH_TAB[c].name, PS.has[c] > 0 ? "has his KH2 sounds in this sfx.bin (voice, steps, swings, hits)" :
            "has no sounds in this sfx.bin (an older pack: Riku s220, Auron / Mulan / Aladdin / Sparrow s223): silent, his hits keep the base Keyblade hit");
    }
    return PS.has[c] > 0 ? c : -1;
}
// a voice line by vtbl id; target = the KH2 character the line may name (1 Sora, 2 Donald, 3 Goofy; 0 none) (LoK psfx_voice)
static void psfx_voice(int i, int vtbl, int target, const float at[3]) {
    const PSfxSet *s = NULL;
    int pc = psfx_char(i);
    if (!g_psfx_tab || pc < 0) return;
    for (int k = 0; k < PSFX_SETS_N && !s; k++)
        if (PSFX_SETS[k].member == pc && PSFX_SETS[k].vtbl == vtbl) s = &PSFX_SETS[k];
    if (!s) return;   // (a row the party never plays here: no sound)
    char nm[48];
    static const char *const CHAR[4] = {"", "sora", "donald", "goofy"};
    if (s->name_w && target >= 1 && target <= 3 && target != PCH_TAB[pc].lvup && psfx_rand(100) < s->name_w)
        snprintf(nm, sizeof nm, "%s_name_%s", PARTY[i].name, CHAR[target]);
    else if (s->n)
        snprintf(nm, sizeof nm, "%s_%s.%d", PARTY[i].name, s->base, psfx_rand(s->n));
    else
        return;
    if (PS.m[i].voice >= 0 && sora_sfx_playing(PS.m[i].voice)) {
        if (s->pri < PS.m[i].vpri) return;   // (the playing line keeps the channel)
        sora_sfx_stop(PS.m[i].voice);
    }
    PS.m[i].voice = psfx_play(i, nm, at), PS.m[i].vpri = s->pri;
}
// an element of his own effect set: its SE when sfx.bin has one (LoK's PSFX_FX_D / _G = the elements the pack gave a sound:
// <name>_fx<element> exists; Donald / Goofy only, a stand-in's effects carry none)
static void psfx_fx(int i, int element, const float at[3]) {
    int pc = psfx_char(i);
    if (!psfx_on() || (pc != PCH_DONALD && pc != PCH_GOOFY)) return;
    char nm[32];
    snprintf(nm, sizeof nm, "%s_fx%d", PARTY[i].name, element);
    if (sora_sfx_id(nm) >= 0) psfx_play(i, nm, at);
}
// every trigger of slot with a < frame <= b (the body bake's + the play_sound rows) (LoK psfx_fire)
static void psfx_fire(int i, int slot, const PMotX *mo, float a, float b) {
    for (int k = 0; mo && k < mo->nft; k++) {
        uint16_t fr;
        int16_t p1;
        memcpy(&fr, mo->ft + k * 8, 2), memcpy(&p1, mo->ft + k * 8 + 4, 2);
        if (!(a < (float)fr && (float)fr <= b)) continue;
        int id = mo->ft[k * 8 + 2];
        if (id == 14) psfx_voice(i, p1, 0, NULL);
        else if (id == 1) psfx_fx(i, p1, NULL);
        else if (id == 2 && PS.mode == 1 && p1 >= 0 && p1 <= 10) {   // footstep kind: 0 run / 4 walk cycle 4 variants
            int n = p1 == 0 || p1 == 4 ? 4 : 1;
            char nm[32];
            snprintf(nm, sizeof nm, "%s_step%d.%d", PARTY[i].name, p1, PS.m[i].step[p1] % n);
            PS.m[i].step[p1] = (uint8_t)((PS.m[i].step[p1] + 1) % n);
            psfx_play(i, nm, NULL);
        }
    }
    int pc = psfx_char(i);
    for (int k = 0; k < g_psfx_wn; k++) {
        const PSfxW *w = &PSFX_WEAPON[k];
        if (w->member == pc && w->slot == slot && a < (float)w->frame && (float)w->frame <= b) psfx_play(i, w->name, NULL);
    }
}
// once per drawn member per present: the triggers its motion passed since the last present (LoK psfx_tick)
static void psfx_tick(int i, uint64_t present) {
    if (!psfx_on() || psfx_char(i) < 0) return;
    float c;
    int s = party_draw_slot(i, &c);
    struct PSfxM *q = &PS.m[i];
    bool fresh = !q->seen || present - q->present > PARTY_GAP;   // (load / hot reload / shown again: no burst)
    const PMotX *mo = pmot_find(i, s);
    if (!fresh) {
        if (s != q->slot) psfx_fire(i, s, mo, -1, c);   // a new motion: from its frame 0
        else if (c > q->clock) psfx_fire(i, s, mo, q->clock, c);
        else if (c < q->clock) {   // back: a loop (from its loop frame) or the same motion again
            if (mo && mo->loop < mo->frames) psfx_fire(i, s, mo, q->clock, mo->frames), psfx_fire(i, s, mo, mo->loop - 0.5f, c);
            else psfx_fire(i, s, mo, -1, c);
        }
    }
    q->seen = true, q->slot = s, q->clock = c, q->present = present;
}
// PHooks.sound: Donald's script moments (LoK party_sound_cb: his P_EX020 BDX; Goofy's acts request no voice / start no element)
static void party_sound_cb(int i, int ev, int arg, const float at[3]) {
    if (!psfx_on() || psfx_char(i) != PCH_DONALD) return;
    switch (ev) {
    case PSND_ACT:   // trap_obj_voice(self, 6) in the fire / blizzard / thunder acts
        if (arg == PS_FIRE || arg == PS_BLIZZARD || arg == PS_THUNDER) psfx_voice(i, 6, 0, at);
        break;
    case PSND_CURE_VOICE:   // himself -> vtbl 21; Sora / Goofy -> vtbl 3 (the -3 entry: "Sora!" / "Goofy!")
        if (arg == 1) psfx_voice(i, 21, 0, at);
        else psfx_voice(i, 3, arg == 0 ? 1 : 3, at);
        break;
    case PSND_RELEASE:   // fire: elements 0 + 1 bound on him; blizzard 3; thunder 7; cure 11
        if (arg == PS_FIRE) psfx_fx(i, 0, at), psfx_fx(i, 1, at);
        else if (arg == PS_BLIZZARD) psfx_fx(i, 3, at);
        else if (arg == PS_THUNDER) psfx_fx(i, 7, at);
        else if (arg == PS_CURE) psfx_fx(i, 11, at);
        break;
    case PSND_BOLT: psfx_fx(i, 8, at); break;       // thunder: element 8 / 9 started at the target (same SE)
    case PSND_CURE_ON: psfx_fx(i, 12, at); break;   // cure: element 12 bound on the target
    default: break;
    }
}

// ---- this update's enemies (sora_totk_enemies -> the core's PEnemy list; the hooks find the TotK actor again by address)
#define PT_EN_MAX 64
#define PT_EN_RADIUS 40.0f   // m (the core's battle check is 15 m, search 8 m, leash 12 m)
static SoraTotkEnemy g_pt_en[PT_EN_MAX];
static PEnemy g_pt_pe[PT_EN_MAX];
static int g_pt_nen;
static SoraTotkEnemy *pt_enemy(uint64_t actor) {
    for (int k = 0; k < g_pt_nen; k++)
        if (g_pt_en[k].actor == actor) return &g_pt_en[k];
    return NULL;
}

// ---- (s321 partyfx, LoK s223 rikufx sora_party.h glue, same names) the stand-ins' own KH2 weapon effects (sora_pfx.h, in the
// core): the spark by the window's EffectOnHit + the swing ribbon. TOTK_SORA_PARTY_PFX 0 = every stand-in as p1 (the Kingdom
// Key's sparks, no ribbon). Tears: LoK's sora_fx_id = the exe's sora_fx_find; LoK's sora_fx_spawn(id) = sora_fx_event(name)
// (the same element: the name sora_fx_find resolved); LoK's sora_fx_trail_window = sora_fx_trail_open; LoK's
// sora_fx_trail_ex = sora_fx_trail_put (party ribbons only)
typedef struct { int tried, hit[PFX_NEOH], trail; char hn[PFX_NEOH][32]; } PfxIds;
static PfxIds g_pfx_ids[PCH_N];
static int (*g_pfx_find)(const char *);
static int (*g_pfx_open)(int, float);
static int g_pfx_looked;
static void pfx_look(void) {
    if (g_pfx_looked) return;
    g_pfx_looked = 1;
    g_pfx_find = (int (*)(const char *))PT_EXPORT_("sora_fx_find");
    g_pfx_open = (int (*)(int, float))PT_EXPORT_("sora_fx_trail_open");
    if (!g_pfx_find) LOG("[party] pfx: this totk.exe has no sora_fx_find (NEEDS EXE RELINK): the stand-ins draw the Kingdom Key's sparks, no ribbon");
}
// the fx.bin ids of character c's rows (resolved once, when fx.bin is loaded); NULL = no row / off / fx.bin not loaded yet
static const PfxIds *pfx_ids(int c) {
    if (!PT.pfx || !pchar_valid(c) || pfx_row(c) < 0) return NULL;
    pfx_look();
    if (!g_pfx_find) return NULL;
    PfxIds *d = &g_pfx_ids[c];
    if (!d->tried) {
        if (g_pfx_find("hit") < 0) return NULL;   // (LoK sora_fx_ready: the pack is not loaded yet / off: ask again next time)
        char b[48];
        int nown = 0;
        d->tried = 1;
        for (int k = 0; k < PFX_NEOH; k++) {
            d->hit[k] = pfx_hit_name(c, k + 1, b, sizeof b) ? g_pfx_find(b) : -1;
            snprintf(d->hn[k], sizeof d->hn[k], "%s", d->hit[k] >= 0 ? b : "");
            nown += d->hit[k] >= 0;
        }
        d->trail = pfx_trail_name(c, b, sizeof b) ? g_pfx_find(b) : -1;
        if (d->trail < 0 && !nown)
            LOG("[party] pfx: fx.bin has no pfx_%s_* rows (an older pack): %s draws the Kingdom Key's sparks, no ribbon",
                PFX_TAB[pfx_row(c)].key, PCH_TAB[c].name);
        else
            LOG("[party] pfx: %s draws his own KH2 sparks (EffectOnHit 1 / 2 / 3: %s / %s / %s) and %s", PCH_TAB[c].name,
                d->hit[0] >= 0 ? "own" : "base", d->hit[1] >= 0 ? "own" : "base", d->hit[2] >= 0 ? "own" : "base",
                d->trail >= 0 ? "his own swing ribbon" : "no ribbon");
    }
    return d;
}
// The spark of member i's melee hit (atkp row): his own element's name for the window's EffectOnHit, NULL = the old rule
static const char *pfx_hit_id(int i, int atkp) {
    if (i < 0 || i >= PARTY_N) return NULL;
    const PfxIds *d = pfx_ids(g_pchar[i]);
    const PMember *m = &P.m[i];
    const PHSlot *h = d && m->act ? phit_find(i, m->act_slot) : NULL;
    if (!h) return NULL;
    int eoh = -1;
    if (m->act_win >= 0 && m->act_win < h->nwin && h->win[m->act_win].atkp == atkp) eoh = h->win[m->act_win].effect;   // (pc_sweep's window)
    for (int w = 0; eoh < 0 && w < h->nwin; w++)
        if (h->win[w].atkp == atkp) eoh = h->win[w].effect;
    return eoh >= 1 && eoh <= PFX_NEOH && d->hit[eoh - 1] >= 0 ? d->hn[eoh - 1] : NULL;
}
// once per present per drawn member (party_tick): his weapon's ribbon while his playing motion is inside a KH2 weapon_trail window
static void pfx_ribbon(int i, float to_u) {
    typedef int (*TrailPut)(int, const float *, const float *, int, int, int);
    static TrailPut ex;
    static int nslots = -1;
    static bool was_on[PARTY_N];
    if (nslots < 0) {
        int (*slots)(void) = (int (*)(void))PT_EXPORT_("sora_fx_trail_slots");
        ex = (TrailPut)PT_EXPORT_("sora_fx_trail_put");
        pfx_look();
        nslots = slots && ex && g_pfx_open ? slots() : 0;
        if (!nslots) LOG("[party] pfx: this totk.exe has no sora_fx_trail_slots / _trail_put (NEEDS EXE RELINK): no stand-in ribbon (their sparks still their own)");
        else LOG("[party] pfx: exe has %d ribbon slots: stand-in ribbons on %d / %d", nslots, pfx_ribbon_slot(0, nslots), pfx_ribbon_slot(1, nslots));
    }
    int r = pfx_ribbon_slot(i, nslots);
#ifndef PFX_RIBBON_BUSY
#define PFX_RIBBON_BUSY(r) false   // (s324 tcoop01: the co-op driver's sora_totk_netav.h av_ribbon_busy; single player: never)
#endif
    if (r < 0 || !ex || PFX_RIBBON_BUSY(r)) { was_on[i] = false; return; }   // (LoK av_ribbon_busy: a shown co-op friend's ribbon wins)
    const PMember *m = &P.m[i];
    int c = g_pchar[i];
    const PfxIds *d = pfx_ids(c);
    bool on = false;
    float s[6] = {0};
    if (d && d->trail >= 0 && m->act && g_pfx_open(pfx_trail_key(c, m->act_slot), m->act_clock) == 1) {
        const PHSlot *h = phit_find(i, m->act_slot);
        if (h && h->nseg) phit_seg(h, m->act_clock, m->pos, m->face, to_u, s), on = true;
    }
    if (on || was_on[i]) ex(r, s, s + 3, on, d ? d->trail : -1, 0);   // (on false: the ribbon fades over its length; LoK g_kbfx_vflip 0)
    was_on[i] = on;
}

// ---- the hooks the core calls (LoK party_dmg_cb / _hit_cb / _heal_cb / fx / weapon)
static int party_level(int i) {   // (LoK: the level his own lvup table gives for Sora's EXP; KH2 pays all three the same)
    int lv = 1;
    uint32_t exp = TL.on ? TL.exp : 0;
    while (lv < 99 && exp >= party_lv_tab(i)[lv].exp) lv++;
    return lv;
}
static int party_dmg_cb(int i, uint64_t actor, int32_t life, int power, int magic) {
    (void)life;
    SoraTotkEnemy *e = pt_enemy(actor);
    if (!e) return 1;
    SlCredit *c = sl_credit(e);
    int lv = party_level(i);
    const PLv *r = &party_lv_tab(i)[lv - 1];
    int st = magic ? r->mag + PARTY[i].wmag : r->str + PARTY[i].wstr;
    char why[200];
    int d;
    if (c->max_life < 1) d = 1, snprintf(why, sizeof why, "no max life: 1");
    else if (!kh2data_ensure()) {   // (no KH2 level table: Tears' made-up share, x pdmg as LoK's non-KH rule)
        d = (int)lroundf((float)power / 100.0f * SL_NOTAB_PCT / 100.0f * (float)c->max_life * (float)PT.dmg_pct / 100.0f);
        d = d < 1 ? 1 : d;
        snprintf(why, sizeof why, "no KH2 level table: power %d x %d%% of max life %d x pdmg %d%% (fallback)", power, SL_NOTAB_PCT, c->max_life, PT.dmg_pct);
    } else
        d = sl_kh_apply(c, st, power, why, (int)sizeof why);   // (LoK s109: KH2's own function; KH2 has no party multiplier: no pdmg)
    if (PT.lvlog) LOG("[party] lvdmg %s LV%d %s id %u: %s %d: %s -> %d", PARTY[i].name, lv, e->name, e->id, magic ? "Mag+staff" : "Str+weapon", st, why, d);
    return PT_MP_SCALE(d);   // (s324 tcoop02: LoK party_mp_scale, x25% while a co-op friend is connected; single player: d)
}
static void party_hit_cb(int i, uint64_t actor, int dmg, int f54, int f40, const float at[3], const char *fx, int atkp) {
    (void)f40;   // (BotW's damage flags; LoK's airhold f54 tweak is BotW-only)
    SoraTotkEnemy *e = pt_enemy(actor);
    if (!e || e->life <= 0) return;
    const PMember *m = &P.m[i];
    // Tears' hit queue (sora_totk_flinch.h): kind 1 = a big reaction for the KH2 rows LoK sends as BotW medium / big (Goofy
    // Turbo / Bash 0x11, Fire's last wave 0x14, Blizzard 0x11, Thunder 0x14): GUESS mapping, as the magic's
    int kind = hr_kind_f54(f54 > F54_PARTY ? 1 : 0, f54);   // (s322 hitreact: LoK's f54 itself; off = the kind as before)
    float hx = e->pos[0] - m->pos[0], hz = e->pos[2] - m->pos[2];
    int before = e->life, after = totk_flinch_damage(e, dmg, hx, hz, kind);
    if (after < 0) {
        g_hits_refused++, PT.refused++;
        if (P.clog) LOG("[party] %s HIT %s id %u refused by the world API (gone this update): no damage", PARTY[i].name, e->name, e->id);
        return;
    }
    e->life = after;
    for (int k = 0; k < g_pt_nen; k++)
        if (g_pt_pe[k].actor == actor) g_pt_pe[k].life = after;   // (the core's list: no second hit on a dead one this update)
    PT.hits++;
    if (P.clog) LOG("[party] %s HIT %s id %u: life %d -> %d (damage %d, atkp %d, kind %d)", PARTY[i].name, e->name, e->id, before, after, dmg, atkp, kind);
    if (after == 0) {
        g_kills_n++, PT.kills++;
        LOG("KILL %s id %u by %s's %s (party; kills %u)", e->name, e->id, PCH_TAB[g_pchar[i]].name,
            m->act_entry >= 0 && m->act_entry < PENT_N[i] ? PENT[i][m->act_entry].name : "hit", g_kills_n);
        kill_watch(e);
    }
    tl_on_hit(e, after);   // (LoK: the party's hits sit in Sora's credit list: a kill pays Sora's EXP)
    if (after == 0) on_kill_hit(e);
    // (s321 partyfx, LoK s223 rikufx: a stand-in's own spark for "hit" / "hit_finish"; PFX 0 = the p1 call exactly)
    const char *own = PT.pfx && fx && (!strcmp(fx, "hit") || !strcmp(fx, "hit_finish")) ? pfx_hit_id(i, atkp) : NULL;
    if (PT.fx && fx) sora_fx_event(own ? own : fx, at, m->face, KH_SCALE);
    if (atkp > 0 && (PS.mode && psfx_on() ? sora_sfx_hit(atkp, 1.0f, at) : -1) < 0) {
        static int hit_se = -2;
        if (hit_se == -2) hit_se = sora_sfx_id("hit");
        if (hit_se >= 0) sora_sfx_play_at(hit_se, 1.0f, at);
    }
}
static int party_heal_cb(int i) {   // (LoK: Sora's own Cure rule; Tears' = magic.h's Cure LV1 quarter hearts)
    (void)i;
    int32_t life = 0, mx = 0;
    if (sora_totk_link_life(&life, &mx) != 1 || mx <= 0) return -1;
    int q = cure_quarters(g_cure_q, 0);
    return sora_totk_link_set_life(life + q > mx ? mx : life + q);
}
static int party_fx_cb(const char *name, const float pos[3], float yaw) { return PT.fx ? sora_fx_event(name, pos, yaw, KH_SCALE) : -1; }
static void party_fx_move_cb(int h, const float pos[3], float yaw) { if (PFX.alive && PFX.move && PFX.alive(h)) PFX.move(h, pos, yaw); }
static void party_fx_end_cb(int h, float fade) {
    if (!PFX.alive || !PFX.alive(h)) return;
    if (fade > 0 && PFX.fadeout) PFX.fadeout(h, fade);
    else if (PFX.kill) PFX.kill(h);
}
static void party_weapon_cb(int i, bool shown) { PT_PCAP_WEAPON(i, shown); if (PD.weapon && g_party_id[i] > 0) PD.weapon(g_party_id[i], shown); }
static const PHooks PARTY_HOOKS = {party_dmg_cb, party_hit_cb, party_heal_cb, party_fx_cb, party_fx_move_cb, party_fx_end_cb,
                                   party_weapon_cb, party_sound_cb};

// ---- load (LoK party_load)
#define PPICK_ENV "SORA_PARTY_PICK"
static int party_swap(int slot, int c, const char *why);
static void party_pick_restore(void);
static void party_load(void) {
    PD.load = (int (*)(const char *, const char *))PT_EXPORT_("sora_draw_actor_load");
    PD.pose = (void (*)(int, int, float, const float *, float, float))PT_EXPORT_("sora_draw_actor_pose");
    PD.shadow = (void (*)(int, float, float))PT_EXPORT_("sora_draw_actor_shadow");
    PD.shape = (void (*)(int, float, float, float, float))PT_EXPORT_("sora_draw_actor_shadow_shape");
    PD.off = (void (*)(int))PT_EXPORT_("sora_draw_actor_off");
    PD.bones = (int (*)(int))PT_EXPORT_("sora_draw_actor_bone_count");
    PD.slot_pose = (bool (*)(int, int, float, float *))PT_EXPORT_("sora_draw_actor_slot_pose");
    PD.world = (void (*)(int, const float *, const float *, float, float))PT_EXPORT_("sora_draw_actor_world");
    PD.weapon = (void (*)(int, bool))PT_EXPORT_("sora_draw_actor_weapon");
    PD.weapon_at = (void (*)(int, const float *, float, float))PT_EXPORT_("sora_draw_actor_weapon_at");
    PD.weapon_at_b = (void (*)(int, const float *, int, const float *, float, float))PT_EXPORT_("sora_draw_actor_weapon_at_bones");
    PFX.alive = (int (*)(int))PT_EXPORT_("sora_fx_alive");
    PFX.move = (void (*)(int, const float *, float))PT_EXPORT_("sora_fx_move");
    PFX.kill = (void (*)(int))PT_EXPORT_("sora_fx_kill");
    PFX.fadeout = (void (*)(int, float))PT_EXPORT_("sora_fx_fadeout");
    if (!PD.load || !PD.pose || !PD.shadow || !PD.shape || !PD.off) {
        LOG("[party] off: sora_draw_actor_* not in this exe");
        return;
    }
    if (!PD.bones || !PD.slot_pose || !PD.world) PD.bones = NULL, LOG("[party] no motion blend (actor pose API missing)");
    for (int i = 0; i < PARTY_N; i++) {
        char mp[600], pp[600], mo[600];
        snprintf(mp, sizeof mp, "%s/%s_model.bin", PT.dir, PARTY[i].name);
        snprintf(pp, sizeof pp, "%s/%s_pose.bin", PT.dir, PARTY[i].name);
        snprintf(mo, sizeof mo, "%s/%s_motion.bin", PT.dir, PARTY[i].name);
        int id = PD.load(mp, pp);
        g_party_id[i] = id > 0 ? id : -1;
        if (id > 0) PD.shape(id, PARTY[i].shadow_r, 0, 0, 0);
        if (id > 0 && PD.weapon) PD.weapon(id, true);
        if (id > 0 && PD.weapon_at) PD.weapon_at(id, NULL, 0, 0);
        if (id > 0) PD.off(id);   // (not drawn until he is placed and posed)
        g_pw_on[i] = false, g_pw_hid[i] = false;
        if (id > 0 && PD.bones && PD.bones(id) > PARTY_MAX_BONES) LOG("[party] %s: too many bones for the blend", PARTY[i].name);
        LOG("[party] %s: draw actor %d%s", PARTY[i].name, id, id > 0 ? "" : " (not drawn)");
        if (!party_mot_load(i, mo)) LOG("[party] %s: no motion bake %s (built-in frame counts, no root motion)", PARTY[i].name, mo);
        snprintf(mo, sizeof mo, "%s/%s_hits.bin", PT.dir, PARTY[i].name);
        if (!party_hits_load(i, mo)) LOG("[party] %s: no hit bake %s: his attacks don't hit", PARTY[i].name, mo);
        if (i == 1 && PT.spin && PD.weapon_at_b) {   // (s321 partyfx, LoK s58: Goofy's thrown shield; Donald throws nothing)
            snprintf(mo, sizeof mo, "%s/%s_weapon_flight.bin", PT.dir, PARTY[i].name);
            pwf_load(i, mo);
        }
        LOG("[party] %s: combat: %d actions, %d motion slots, %d hit slots, battle idle/walk/run %.0f/%.0f/%.0f frames; walk %.2f run %.2f turn %.4f, "
            "MP %.0f charge %.0f, weapon Str %d Mag %d, LV %d Str %d Mag %d (from the bake)", PARTY[i].name, PENT_N[i], PMOT_N[i], PHIT_N[i],
            PARTY[i].bframes[0], PARTY[i].bframes[1], PARTY[i].bframes[2], PARTY[i].walk, PARTY[i].run, PARTY[i].turn, PARTY[i].mp_max,
            PARTY[i].mp_charge, PARTY[i].wstr, PARTY[i].wmag, party_level(i), party_lv_tab(i)[party_level(i) - 1].str, party_lv_tab(i)[party_level(i) - 1].mag);
    }
    if (PD.weapon_at)
        LOG("[party] flying shield: sora_draw_actor_weapon_at found; %s", !PT.spin ? "TOTK_SORA_PARTY_SPIN 0: the shield flies rigid (as p1)"
            : !PD.weapon_at_b ? "this totk.exe has no sora_draw_actor_weapon_at_bones (NEEDS EXE RELINK): the shield flies rigid"
            : g_pwf[1].m ? "the shield spins in flight (LoK s58, TOTK_SORA_PARTY_SPIN 1)" : "no flight motion: the shield flies rigid");
    P.rnd = (uint32_t)GetTickCount();
    P.combat = PT.combat != 0, P.ray_on = PT.ray != 0, P.log = P.clog = PT.log != 0;
    PT.loaded = g_party_id[0] > 0 || g_party_id[1] > 0;
    party_pick_restore();
}

// ---- (LoK s217 / s220 / s233) the party swap: Debug rows Party 1 / Party 2, this session only
static void party_char_path(int c, const char *what, char *out, size_t n) { snprintf(out, n, "%s/%s_%s.bin", PT.dir, PCH_TAB[c].key, what); }
static bool party_file_ok(const char *p) { DWORD a = GetFileAttributesA(p); return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY); }
static bool party_char_data(int c, char *miss, size_t n) {
    if (!pchar_valid(c)) return false;
    if (PCS[c].ok || PCH_TAB[c].home >= 0) return true;
    static const char *const W[3] = {"model", "pose", "motion"};
    for (int k = 0; k < 3; k++) {
        char p[600];
        party_char_path(c, W[k], p, sizeof p);
        if (!party_file_ok(p)) {
            if (miss) snprintf(miss, n, "%s", p);
            return false;
        }
    }
    return true;
}
static uint32_t party_have_mask(void) {
    uint32_t m = 0;
    for (int c = 0; c < PCH_N; c++)
        if (party_char_data(c, NULL, 0)) m |= 1u << c;
    return m;
}
static void party_pick_persist(void) {
    char b[64];
    int n = snprintf(b, sizeof b, "0:%d 1:%d", g_pchar[0], g_pchar[1]);
    party_pick_tail_fmt(b + n, sizeof b - (size_t)n);
    SetEnvironmentVariableA(PPICK_ENV, pchar_home(g_pchar, 0) && pchar_home(g_pchar, 1) && !g_pslot_off[0] && !g_pslot_off[1] ? NULL : b);
}
static int party_swap(int slot, int c, const char *why) {
    if (slot < 0 || slot >= PARTY_N) return PCH_DONALD;
    int old = g_pchar[slot];
    if (!pchar_valid(c) || c == old) return old;
    const char *who = PCH_TAB[c].name;
    if (!pchar_can(c, slot)) { LOG("[party] swap: %s can't stand in slot %d (%s): %s stays", who, slot, why, PCH_TAB[old].name); return old; }
    if (pchar_elsewhere(g_pchar, slot, c)) {
        LOG("[party] swap: %s already stands in the other slot (%s): %s stays in slot %d", who, why, PCH_TAB[old].name, slot);
        return old;
    }
    if (!PD.load || !PD.off || !PT.loaded) { LOG("[party] swap: %s refused, the party is not loaded (party off / old exe) (%s)", who, why); return old; }
    if (g_party_absorbed[slot] || g_plim_hold[slot] || P.m[slot].kd != KD_NONE) {
        LOG("[party] swap: %s refused, %s is %s right now (%s): try again in a moment", who, PCH_TAB[old].name,
            g_pslot_off[slot] ? "off (Debug Menu Party row None: pick a character on the row)" : g_party_absorbed[slot] ? "in a Drive Form / Summon"
            : g_plim_hold[slot] ? "in a party Limit" : "knocked down", why);
        return old;
    }
    char mp[600], pp[600], mo[600], ht[600], miss[600] = "";
    party_char_path(c, "model", mp, sizeof mp), party_char_path(c, "pose", pp, sizeof pp);
    party_char_path(c, "motion", mo, sizeof mo), party_char_path(c, "hits", ht, sizeof ht);
    if (!party_char_data(c, miss, sizeof miss)) {
        LOG("[party] swap: %s's data is missing (%s): %s stays in slot %d (%s)", who, miss, PCH_TAB[old].name, slot, why);
        return old;
    }
    ULONGLONG t0 = GetTickCount64();
    int id = PD.load(mp, pp);
    if (id <= 0 && PCH_TAB[c].home < 0) { LOG("[party] swap: %s's draw actor did not load (%s, %s; [sora-draw] says why): %s stays (%s)", who, mp, pp, PCH_TAB[old].name, why); return old; }
    if (id <= 0) id = -1, LOG("[party] swap: %s's draw actor is not loaded (as at the start: not drawn); he takes his slot back anyway", who);
    bool first = !PCS[c].ok;
    if (first) {
        party_char_begin(slot, c);
        int got = party_mot_load(slot, mo);
        if (!PMOT_N[slot]) {
            LOG("[party] swap: %s's motion bake did not load (%s): %s stays (%s)", who, mo, PCH_TAB[old].name, why);
            g_pchar[slot] = c, party_char_put(slot, old);
            PCS[c].ok = false;
            return old;
        }
        if (c == PCH_CLOUD) party_cloud_walk(slot);
        if (!party_hits_load(slot, ht)) LOG("[party] %s: FALLBACK no hit bake %s: his attacks play but don't hit", who, ht);
        LOG("[party] %s: motion %d slots (%d of 7 idle / walk / run / blow slots found), %d hit slots", who, PMOT_N[slot], got, PHIT_N[slot]);
        party_char_take(slot, c);
    } else
        party_char_put(slot, c);
    int prev = g_party_id[slot];
    if (prev > 0 && prev != id) PD.off(prev);
    g_party_id[slot] = id;
    if (id > 0) PD.shape(id, PARTY[slot].shadow_r, 0, 0, 0);
    if (id > 0 && PD.weapon) PD.weapon(id, true);
    PT_PCAP_WEAPON(slot, true);   // (LoK s267 review F1: the friend's copy shows the new member's weapon too; co-op driver only)
    if (id > 0 && PD.weapon_at) PD.weapon_at(id, NULL, 0, 0);
    g_pw_on[slot] = false, g_pw_hid[slot] = false, g_pb_cur_ok[slot] = false;
    PS.m[slot].seen = false, PS.m[slot].voice = -1;
    int nb = PD.bones && id > 0 ? PD.bones(id) : 0;
    const PMotX *idle = pmot_find(slot, PARTY[slot].slot[0]), *a300 = pmot_find(slot, 604);
    const PHSlot *h300 = phit_find(slot, 604), *h301 = phit_find(slot, 608);
    LOG("[party] swap: slot %d = %s (was %s) (%s): draw actor %d (%d bones%s), %s, %llu ms", slot, who, PCH_TAB[old].name, why, id, nb,
        nb > PARTY_MAX_BONES ? ": too many for the blend, plain poses" : "", first ? "first load" : "loaded before", (unsigned long long)(GetTickCount64() - t0));
    LOG("[party] %s: idle / walk / run slots %d / %d / %d (%.0f / %.0f / %.0f frames), battle %d / %d / %d, blow %d / %d, idle %s, A300 %s "
        "(%u frames, %d hit windows), A301 %d hit windows; %d actions (%s), LV %d Str %d + weapon %d, MP %.0f",
        who, PARTY[slot].slot[0], PARTY[slot].slot[1], PARTY[slot].slot[2], PARTY[slot].frames[0], PARTY[slot].frames[1], PARTY[slot].frames[2],
        PARTY[slot].bslot[0], PARTY[slot].bslot[1], PARTY[slot].bslot[2], PARTY[slot].kd[0].slot, PARTY[slot].kd[2].slot,
        idle ? "baked" : "MISSING (built-in frame count)", a300 ? "baked" : "MISSING (attack1 skipped)", a300 ? (unsigned)a300->frames : 0u,
        h300 ? h300->nwin : 0, h301 ? h301->nwin : 0, PENT_N[slot], PCH_TAB[c].home < 0 ? "pause move attack1 attack2 air1 air2: no spells" : "his own",
        party_level(slot), party_lv_tab(slot)[party_level(slot) - 1].str, PARTY[slot].wstr, PARTY[slot].mp_max);
    if (PCH_TAB[c].home < 0)
        LOG("[party] %s stands in %s's place: weapon %s on the field (session only)", who, slot ? "Goofy" : "Donald", PCH_TAB[c].wfield ? "shown" : "hidden");
    party_pick_persist();
    return c;
}
static void party_pick_restore(void) {
    char b[64];
    DWORD n = GetEnvironmentVariableA(PPICK_ENV, b, sizeof b);
    int s[2], c[2];
    if (!n || n >= sizeof b) return;
    int k = sscanf(b, "%d:%d %d:%d", &s[0], &c[0], &s[1], &c[1]) / 2;
    for (int j = 0; j < k; j++) {
        if (s[j] < 0 || s[j] >= PARTY_N || c[j] == g_pchar[s[j]]) continue;
        LOG("[party] hot reload: this session's pick %s comes back in slot %d", pchar_valid(c[j]) ? PCH_TAB[c[j]].name : "?", s[j]);
        party_swap(s[j], c[j], "hot reload: the session's pick");
    }
    const char *o = strstr(b, " off=");
    for (int s2 = 0; o && s2 < PARTY_N; s2++)
        if (o[5 + s2] == '1') {
            g_pslot_off[s2] = true, g_party_absorbed[s2] = true;
            if (g_party_id[s2] > 0 && PD.off) PD.off(g_party_id[s2]);
            LOG("[party] hot reload: slot %d (%s's place) stays empty (Debug Menu None)", s2, s2 ? "Goofy" : "Donald");
        }
#ifdef SORA_TOTK_NET   // (s324 tcoop02, co-op driver only: LoK s269 F3, the co-op rule's None marks: the room's end gives the slot back)
    bool au[PARTY_N];
    party_pick_auto_parse(b, au);
    for (int s2 = 0; s2 < PARTY_N; s2++)
        if (au[s2] && g_pslot_off[s2]) g_coop_auto[s2] = true, LOG("[party] hot reload: slot %d's None was made by the co-op rule", s2);
#endif
    party_pick_persist();
}
static void party_all_off(void) {
    for (int i = 0; i < PARTY_N; i++)
        if (g_party_id[i] > 0 && PD.off) PD.off(g_party_id[i]);
}
// (LoK sora_dbgmenu.h dbm_party_none_) the Party rows' "None": the slot empty this session (held through g_party_absorbed)
static bool party_none_set(int slot, bool on, const char *why) {
    if (slot < 0 || slot >= PARTY_N || party_slot_off(slot) == on) return true;
    const char *home = PCH_TAB[PCH_HOME[slot]].name;
    if (on) {
        if (g_plim_hold[slot] || P.m[slot].kd != KD_NONE) {
            LOG("[dbgmenu] party: None in %s's place refused (%s): %s is %s right now, try again in a moment", home, why,
                PCH_TAB[g_pchar[slot]].name, g_plim_hold[slot] ? "in a party Limit" : "knocked down");
            return false;
        }
        if (!pchar_home(g_pchar, slot)) {
            if (g_party_absorbed[slot]) {
                LOG("[dbgmenu] party: None in %s's place refused (%s): %s is in a Drive Form / summon, try again after it", home, why, PCH_TAB[g_pchar[slot]].name);
                return false;
            }
            if (party_swap(slot, PCH_HOME[slot], why) != PCH_HOME[slot]) { LOG("[dbgmenu] party: None in %s's place refused (%s): the [party] line says why", home, why); return false; }
        }
        g_pslot_off[slot] = true;
        if (!g_party_absorbed[slot]) {
            g_party_absorbed[slot] = true;
            if (g_party_id[slot] > 0 && PD.off) PD.off(g_party_id[slot]);
        }
        LOG("[dbgmenu] party: None in %s's place (%s): not drawn, no fighting / sounds / Cure / HUD plate", home, why);
    } else {
        g_pslot_off[slot] = false;
        if (FM.st == FM_FORM && FM.form >= 0 && ((FM.form == FORM_VALOR && slot == 1) || (FM.form == FORM_WISDOM && slot == 0) ||
                                                FM.form == FORM_MASTER || FM.form == FORM_FINAL || FM.form == FORM_ANTI))
            LOG("[dbgmenu] party: %s's place filled again (%s): %s comes back at the Drive Form's revert", home, why, home);
        else {
            g_party_absorbed[slot] = false, P.m[slot].placed = false;
            LOG("[dbgmenu] party: %s's place filled again (%s): %s back beside Sora", home, why, home);
        }
    }
    return true;
}
// LoK dbm_state / dbm_set rows 10 / 11 (camp.h's g_tc_row_state / _set)
static int party_row_state(int slot) { return party_slot_off(slot) ? PCH_NONE : g_pchar[slot]; }
static int party_row_set(int slot, int val, const char *why) {
    if (val == PCH_NONE || val < 0) {
        if (!party_none_set(slot, true, why)) return g_pchar[slot];
        PT_COOP_ROW(slot, true, PCH_NONE, val, why);   // (LoK s267: the player's own None: not given back when the room ends)
        party_pick_persist();
        return PCH_NONE;
    }
    if (party_slot_off(slot) && !party_none_set(slot, false, why)) return PCH_NONE;
    int c = party_swap(slot, val, why);
    LOG("[dbgmenu] party: %s in %s's place (%s)%s", PCH_TAB[c].name, slot ? "Goofy" : "Donald", why, c != val ? " (refused: the [party] line says why)" : "");
    PT_COOP_ROW(slot, false, c, val, why);   // (LoK s267 co-op: this pick wins, the other row goes None)
    return c;
}
static int party_row10_state(void) { return party_row_state(0); }
static int party_row11_state(void) { return party_row_state(1); }
static int party_row10_set(int val, const char *why) { return party_row_set(0, val, why); }
static int party_row11_set(int val, const char *why) { return party_row_set(1, val, why); }

// ---- (LoK s68) Drive Form absorb: form.h's g_fm_absorb (Valor takes slot 1 / Goofy, Wisdom slot 0 / Donald, Master / Final /
// Anti both, Limit none: LoK FM_FORMS absorb + fm_takes with mboth 1)
static bool party_form_takes(int f, int mb) {
    return f == FORM_VALOR ? mb == 1 : f == FORM_WISDOM ? mb == 0 : f == FORM_MASTER || f == FORM_FINAL || f == FORM_ANTI;
}
static void party_form_absorb(int f, bool absorbed) {
    static const char *const MEMBER[2] = {"Donald", "Goofy"};
    for (int mb = 0; mb < PARTY_N; mb++) {
        if (absorbed ? !party_form_takes(f, mb) : !g_party_absorbed[mb]) continue;
        if (!absorbed && party_slot_off(mb)) continue;
        if (g_party_absorbed[mb] == absorbed) continue;
        g_party_absorbed[mb] = absorbed;
        if (!absorbed) P.m[mb].placed = false;
        else if (g_party_id[mb] > 0 && PD.off) PD.off(g_party_id[mb]);
        LOG("[form] %s %s", MEMBER[mb], absorbed ? "absorbed (hidden)" : "back beside Sora");
    }
}
static int party_battle_flag(void) { return PT.on && P.on && PT.joined ? (P.combat && P.battle) : -1; }   // (LoK: P.on && P.combat && P.battle)

// ---- (s321 m1 / anti hooks, set in party_init while the party key is on)
// Mickey's rescue (sora_totk_mickey.h g_mk_party_off): LoK mk_enter_body P.on = false + party_all_off, remembering the user's
// flag (MK.party_was = P.on); mk_leave_body gives it back
static bool g_pt_mk_was;
static void party_mk_off(bool off) {
    if (off) {
        g_pt_mk_was = P.on;
        if (P.on) P.on = false, party_all_off(), LOG("[party] hidden: Mickey's body is out (LoK mickey rescue)");
    } else if (g_pt_mk_was) {
        g_pt_mk_was = false;
        if (PT.joined) P.on = true, LOG("[party] back: Mickey's body gone, Sora again");
    }
}
// Anti Form's party check (sora_totk_anti.h g_anti_party_ok): LoK sora_anti.h anti_party_ok (KH2 re:0x4005E0, both slots):
// party out, Donald + Goofy in their own slots (pchar_need_ok PNEED_ANTI), loaded, standing, not absorbed
static bool party_anti_ok(void) {
    if (!P.on || !P.ticks) return false;
    if (!pchar_need_ok(g_pchar, PNEED_ANTI)) return false;
    for (int mb = 0; mb < 2; mb++)
        if (g_party_id[mb] <= 0 || P.m[mb].hp <= 0 || g_party_absorbed[mb]) return false;
    return true;
}

// ---- (s321 plan) for the other party-wave jobs, safe with the party off / not joined. A header included BEFORE this one
// declares the ones it calls (`static bool party_member_ok(int slot);` ...): same unit, defined here.
// party_member_ok: the member in that slot is out with Sora right now (joined, drawn, placed, not KO'd, not absorbed by a form /
// summon, not "None", not held by a party Limit): LoK pchar_need_ok's per-member part (summons need both, Limits their own)
__attribute__((unused)) static bool party_member_ok(int slot) {
    if (slot < 0 || slot >= PARTY_N || !PT.on || !P.on || !PT.joined) return false;
    const PMember *m = &P.m[slot];
    return g_party_id[slot] > 0 && m->placed && m->hp > 0 && !g_party_absorbed[slot] && !party_slot_off(slot) && !g_plim_hold[slot];
}
// party_absorb_slot: a summon takes the member in (on: hidden, not ticked) / gives him back (off: placed beside Sora next tick);
// LoK SM.abs[slot] + g_party_absorbed. A "None" slot stays empty when given back.
__attribute__((unused)) static void party_absorb_slot(int slot, bool on) {
    if (slot < 0 || slot >= PARTY_N || !PT.on || g_party_absorbed[slot] == on) return;
    if (!on && party_slot_off(slot)) return;
    g_party_absorbed[slot] = on;
    if (on) { if (g_party_id[slot] > 0 && PD.off) PD.off(g_party_id[slot]); }
    else P.m[slot].placed = false;
    LOG("[party] %s %s", PCH_TAB[g_pchar[slot]].name, on ? "absorbed (summon)" : "back beside Sora (summon over)");
}
// party_set_on: Mickey's rescue hides the party while his body is out (LoK sora_mickey.h: P.on = false + party_all_off, back
// to the user's flag after). Returns the flag before (false with the party off / not joined: nothing to give back)
__attribute__((unused)) static bool party_set_on(bool on) {
    if (!PT.on || !PT.joined) return false;
    bool was = P.on;
    if (was == on) return was;
    P.on = on;
    if (!on) party_all_off();   // (back on: where they were; the core's far warp as LoK)
    LOG("[party] %s (Mickey)", on ? "back beside Sora" : "hidden");
    return was;
}

// ---- the HUD plates (LoK party_hud / party_face_sync, the exe's sora_hud_party / _face: helper e1; missing = one line)
static void party_face_sync(void) {
    static void (*fn)(int, int);
    static int tried, last[PARTY_N] = {-1, -1};
    if (!tried) {
        tried = 1, fn = (void (*)(int, int))PT_EXPORT_("sora_hud_party_face");
        LOG("[party] HUD face: sora_hud_party_face %s", fn ? "found" : "not in this exe (plates keep Donald's / Goofy's faces until e1's exe)");
    }
    if (!fn) return;
    for (int i = 0; i < PARTY_N; i++) {
        int c = g_pchar[i], ch = pchar_valid(c) ? PCH_TAB[c].lvup : 0;
        if (ch == last[i]) continue;
        last[i] = ch;
        fn(i, ch);
        LOG("[party] HUD face: slot %d = %s (KH2 character %d)", i, pchar_valid(c) ? PCH_TAB[c].name : "?", ch);
    }
}
static void party_hud(void) {
    static void (*fn)(int, float, float, float, float, bool);
    static int tried;
    if (!tried) {
        tried = 1, fn = (void (*)(int, float, float, float, float, bool))PT_EXPORT_("sora_hud_party");
        LOG("[party] HUD: sora_hud_party %s", fn ? "found" : "not in this exe (no party plates until e1's exe: the hook is here)");
    }
    if (!fn) return;
    party_face_sync();
    for (int i = 0; i < PARTY_N; i++) {
        const PMember *m = &P.m[i];
        bool shown = g_party_hud_on && PT.on && P.on && PT.joined && P.ticks > 0 && g_party_id[i] > 0 && m->hp_max > 0 && !g_party_absorbed[i];
        float ct = PARTY[i].mp_charge > 0 ? PARTY[i].mp_charge : 1;
        float mp = m->charge > 0 ? -(1 - pt_clampf(m->charge / ct, 0, 1)) * PARTY[i].mp_max : m->mp;
        fn(i, m->hp, m->hp_max, mp, PARTY[i].mp_max, shown);
    }
}

// ---- draw member i (LoK party_draw_member: the 8-frame blend from the frozen last pose, or the plain pose)
static bool party_weapon_field_hidden(int i, int slot, bool blending, int from_slot);
static void party_draw_member(int i, float to_u) {
    PMember *m = &P.m[i];
    float clock;
    int id = g_party_id[i], slot = party_draw_slot(i, &clock), nb = PD.bones ? PD.bones(id) : 0;
    float floor_y = m->kd == KD_AIR ? m->floor_t : m->floor_s;
    PD.shadow(id, floor_y, 0.55f);   // (LoK blob_str(0.55): BotW's time-of-day blob scale; GUESS the base strength)
    ghost_party_member(i, id, m->pos[1]);   // (s321 ghost: LoK s87c's water ghost, sora_totk_ghost.h; TOTK_SORA_GHOST 0 = nothing)
#ifdef SORA_TOTK_NET   // (s324 tcoop02, co-op driver only: LoK's pcap_commit arguments, the wet ghost + Goofy's flying shield)
    float pc_sh[5] = {0};
    bool pc_has_sh = false, pc_wet = WGH.key > 0 && WGH.actor_ghost && gh_party_wet(WGH.pwet, m->pos[1], WGH.surf);
#endif
    if (PD.weapon_at) {   // (LoK s58: Goofy Bash's shield in flight, spinning with KH2's W_EX030 motion 201; s321 partyfx)
        float wp[3], wy, wt;
        static int spun[PARTY_N];   // (log: the flight frames drawn with the spin this flight)
        static float spun_t[PARTY_N];
        if (pc_bash_shield(i, wp, &wy, &wt)) {
#ifdef SORA_TOTK_NET
            memcpy(pc_sh, wp, sizeof wp), pc_sh[3] = wy, pc_sh[4] = wt, pc_has_sh = true;
#endif
            const float *wb = PT.spin && PD.weapon_at_b ? pwf_sample(i, wt) : NULL;
            if (wb) PD.weapon_at_b(id, wb, g_pwf[i].nb, wp, wy, to_u), spun[i]++, spun_t[i] = wt;
            else PD.weapon_at(id, wp, wy, to_u);   // (SPIN 0 / old exe / no flight bake: rigid, the p1 call)
            g_pw_on[i] = true;
        } else if (g_pw_on[i]) {
            PD.weapon_at(id, NULL, 0, 0), g_pw_on[i] = false;
            if (P.log && spun[i])
                LOG("[party] %s: shield drawn spinning for %d draws, flight clock to %.1f KH frames = %.1f turns of W_EX030 motion 201 (%d frames a loop, 2 turns)",
                    PARTY[i].name, spun[i], spun_t[i], spun_t[i] / (float)g_pwf[i].frames * 2.0f, g_pwf[i].frames);
            spun[i] = 0;
        }
    }
    if (PD.weapon) {   // (LoK s218: Riku's Way to the Dawn off on his field slots)
        bool hid = !g_pwfield && party_weapon_field_hidden(i, slot, m->blend >= 0, m->from_slot);
        if (hid != g_pw_hid[i]) {
            PD.weapon(id, !hid), g_pw_hid[i] = hid, PT_PCAP_WEAPON(i, !hid);   // (LoK s267: the friend's copy hides it too)
            if (P.log) LOG("[party] %s: weapon %s (slot %d%s)", PARTY[i].name, hid ? "hidden: field slot" : "shown", slot, m->blend >= 0 ? ", blending" : "");
        }
    }
    // (LoK s58) the catch's blend moves the body only: its weapon bones start where the flying shield ended (A402 f0)
    // (g_pwf is loaded only with TOTK_SORA_PARTY_SPIN 1 and the bones exe: else wb0 = nb, the p1 blend)
    int wb0 = m->act == PACT_CAST && m->act_spell == PS_BASH && m->act_phase == 1 && g_pwf[i].nb > 0 ? nb - g_pwf[i].nb : nb;
    bool can = nb > 0 && nb <= PARTY_MAX_BONES;
    if (can && m->blend == 0) {
        if (!(m->blend_from_blend && g_pb_cur_ok[i])) g_pb_cur_ok[i] = PD.slot_pose(id, m->from_slot, m->from_clock, g_pb_cur[i]);
        if (g_pb_cur_ok[i]) memcpy(g_pb_from[i], g_pb_cur[i], sizeof(float) * 12 * (size_t)nb);
        else m->blend = -1;
    }
    if (can && m->blend >= 0 && PD.slot_pose(id, slot, clock, g_pb_cur[i])) {
        float w = m->blend / party_blend_len(m);
        for (int k = 0; k < wb0; k++) {
            float *d = g_pb_cur[i] + k * 12, *a = g_pb_from[i] + k * 12, len[3];
            for (int r = 0; r < 3; r++) {
                float la = sqrtf(rgc_dot(a + 3 * r, a + 3 * r)), lb = sqrtf(rgc_dot(d + 3 * r, d + 3 * r));
                len[r] = la + (lb - la) * w;
            }
            for (int j = 0; j < 12; j++) d[j] = a[j] + (d[j] - a[j]) * w;
            rgc_ortho_rows(d, len);   // (LoK ortho_rows = this, s321 share5)
        }
        g_pb_cur_ok[i] = true;
        PD.world(id, g_pb_cur[i], m->pos, m->face, to_u);
        PT_PCAP_COMMIT(i, g_pchar[i], m->pos, m->face, slot, clock, floor_y, pc_wet, true, m->from_slot, m->from_clock, w, pc_has_sh ? pc_sh : NULL);   // (LoK s267)
        return;
    }
    g_pb_cur_ok[i] = false;
    PD.pose(id, slot, clock, m->pos, m->face, to_u);
    PT_PCAP_COMMIT(i, g_pchar[i], m->pos, m->face, slot, clock, floor_y, pc_wet, false, 0, 0, 0, pc_has_sh ? pc_sh : NULL);   // (LoK slice 3)
}

// ---- the world ray (rollfix: sora_totk_raycast, LoK's linkpos_raycast signature)
// (s322 lokgaps) TOTK_SORA_PARTY_WADE=1: through the water surface as LoK's ray (sora_totk_pwade.h); 0 = the s321 call
static void party_wade_probe(const float a[3], const float b[3]) {   // (s322 lokgaps, TEST AID TOTK_SORA_PARTY_WADE_PROBE=1)
    static int n;
    PwRayLayerFn f = PT.ray_layer;
    if (!f || n >= 3) return;
    uint32_t m0 = 0;
    float h[3], nn[3];
    if (f(a, b, h, nn, &m0, -1) != 1 || m0 != PW_WATER_MAT) return;
    n++;
    static const int L[] = {0x20, 0x25, 0x26, 0x80, 0xb, 0x2c};
    char out[600];
    float wy = h[1];
    int k = snprintf(out, sizeof out, "[party] WADE PROBE %d (%.2f %.2f %.2f -> y %.2f): water at y %.3f;", n, a[0], a[1], a[2], b[1], wy);
    for (size_t i = 0; i < sizeof L / sizeof *L; i++) {
        uint32_t m = 0;
        int r = f(a, b, h, nn, &m, L[i]);
        k += snprintf(out + k, sizeof out - (size_t)k, " layer %#x: %s y %.3f mat %#x;", L[i], r == 1 ? "hit" : r == 0 ? "none" : "ERR", r == 1 ? h[1] : 0.0f, m);
    }
    static const float D[] = {0.02f, 0.10f, 0.50f};
    for (size_t i = 0; i < sizeof D / sizeof *D; i++) {
        float s2[3] = {a[0], wy - D[i], a[2]};
        uint32_t m = 0;
        int r = f(s2, b, h, nn, &m, -1);
        k += snprintf(out + k, sizeof out - (size_t)k, " from %.2f under: %s y %.3f mat %#x;", D[i], r == 1 ? "hit" : "none", r == 1 ? h[1] : 0.0f, m);
    }
    {   // upward, from the end point to the water hit
        float e[3] = {a[0], wy + 0.05f, a[2]};
        uint32_t m = 0;
        int r = f(b, e, h, nn, &m, -1);
        k += snprintf(out + k, sizeof out - (size_t)k, " up from the end: %s y %.3f ny %.2f mat %#x", r == 1 ? "hit" : "none", r == 1 ? h[1] : 0.0f, r == 1 ? nn[1] : 0.0f, m);
    }
    LOG("%s", out);
}
static bool party_ray_cb(const float a[3], const float b[3], float h[3], float n[3]) {
    if (PT.wade_probe) party_wade_probe(a, b);
    if (!PT.wade || !PT.ray_layer) return PT.ray_fn && PT.ray_fn(a, b, h, n) == 1;
    uint32_t m = 0;
    int wet = 0, r = pw_cast(PT.ray_layer, PW_WATER_MAT, PW_DRY_LAYER, a, b, h, n, &m, &wet);
    if (wet) {
        PT.wade_casts++, PT.wade_hits += r == 1;
        if (PT.wade_log && (PT.wade_casts <= 5 || PT.wade_casts % 50 == 0))
            LOG("[party] wade: the floor ray at %.2f %.2f met the water: %s (layer %#x), %u water casts so far (%u reached the bed)", a[0], a[2],
                r == 1 ? "through it to the bed" : "no bed in reach (LoK's miss)", PW_DRY_LAYER, PT.wade_casts, PT.wade_hits);
        if (r == 1 && PT.wade_log && PT.wade_casts <= 5) LOG("[party] wade:   bed y %.3f ny %.2f material %#x", h[1], n[1], m);
    }
    return r == 1;
}

// ---- init / gate / tick
static void party_init(void) {
    const char *e;
    if ((e = sora_totk_cfg("TOTK_SORA_PARTY")) && *e) PT.on = *e != '0';
    PT.inited = true;
    if (!PT.on) return;   // (off = nothing: no line, no load, as before)
    if ((e = sora_totk_cfg("TOTK_SORA_PARTY_FORCE")) && *e) PT.force = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_PARTY_COMBAT")) && *e) PT.combat = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_PARTY_DMG")) && *e) PT.dmg_pct = atoi(e) < 0 ? 0 : atoi(e);
    if ((e = sora_totk_cfg("TOTK_SORA_PARTY_RAY")) && *e) PT.ray = *e != '0';
    PT.wade = PW_DEF;   // (s322 lokgaps: LoK's floor ray goes through water)
    if ((e = sora_totk_cfg("TOTK_SORA_PARTY_WADE")) && *e) PT.wade = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_PARTY_WADE_LOG")) && *e) PT.wade_log = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_PARTY_WADE_PROBE")) && *e) PT.wade_probe = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_PARTY_SFX")) && *e) PT.sfx = atoi(e) < 0 ? 0 : atoi(e) > 2 ? 2 : atoi(e);
    if ((e = sora_totk_cfg("TOTK_SORA_PARTY_SFX_LOG")) && *e) PT.sfxlog = *e != '0';   // (s321 partysfx, LoK "set psfxlog")
    if ((e = sora_totk_cfg("TOTK_SORA_PARTY_FX")) && *e) PT.fx = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_PARTY_HUD")) && *e) PT.hud = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_PARTY_LOG")) && *e) PT.log = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_PARTY_LVLOG")) && *e) PT.lvlog = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_PARTY_PFX")) && *e) PT.pfx = *e != '0';     // (s321 partyfx, LoK "set pfx")
    if ((e = sora_totk_cfg("TOTK_SORA_PARTY_SPIN")) && *e) PT.spin = *e != '0';   // (s321 partyfx, LoK s58 spin)
    if ((e = sora_totk_cfg("TOTK_SORA_PARTY_CAST_HURT")) && *e) PT.cast_hurt = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_PARTY_CAST")) && *e) {
        char b[64];
        snprintf(b, sizeof b, "%s", e);
        char *cm = strchr(b, ',');
        char *c2 = cm ? strchr(cm + 1, ',') : NULL;
        if (c2) *c2 = 0, PT.cast_s = atof(c2 + 1);
        if (cm) *cm = 0, snprintf(PT.cast_who, sizeof PT.cast_who, "%s", cm + 1);
        snprintf(PT.cast, sizeof PT.cast, "%s", b);
    }
    if ((e = sora_totk_cfg("TOTK_SORA_PARTY_PICK")) && *e) sscanf(e, "%d,%d", &PT.pick[0], &PT.pick[1]);
    if ((e = sora_totk_cfg("TOTK_SORA_PARTY_FAR")) && *e) sscanf(e, "%f,%lf", &PT.far_m, &PT.far_s);
    g_party_hud_on = PT.hud;
    e = sora_totk_cfg("TOTK_SORA_PARTY_DIR");
    snprintf(PT.dir, sizeof PT.dir, "%s", e && *e ? e : "D:/SoraBotW/data/party");
    e = sora_totk_cfg("TOTK_SORA_PARAMS_DIR");
    snprintf(PT.pdir, sizeof PT.pdir, "%s", e && *e ? e : PJ_PARAMS_DEF);
    if (!(PT.tables_ok = pt_tables_load())) {
        LOG("[party] OFF: KH2's party numbers not read from the bake (%s; TOTK_SORA_PARAMS_DIR %s)", PT.why, PT.pdir);
        PT.on = 0;
        return;
    }
    psfx_tables_load(PT.pdir);   // (s321 partysfx: the voice + swing SE rows; none = those sounds off, one line at the first sound)
    PT.gdt_u32 = (int (*)(int, uint32_t, uint32_t *))PT_EXPORT_("sora_totk_gdt_u32");
    PT.ray_fn = (int (*)(const float *, const float *, float *, float *))PT_EXPORT_("sora_totk_raycast");
    PT.ray_layer = (PwRayLayerFn)PT_EXPORT_("sora_totk_raycast_layer");
    if (PT.wade && PT.ray_fn)
        LOG("[party] wading (TOTK_SORA_PARTY_WADE=1, LoK's floor ray): %s (water material %#x, dry layer %#x)", PT.ray_layer
            ? "a floor ray that meets TotK's water is cast again through it to the bed" : "NEEDS EXE RELINK (no sora_totk_raycast_layer): the water stops the ray as before",
            PW_WATER_MAT, PW_DRY_LAYER);
    P.on = false;   // (until the paraglider / the force aid: party_gate)
    party_load();
    if (!PT.loaded) { LOG("[party] OFF: no draw actor loaded (%s)", PT.dir); PT.on = 0; return; }
    g_fm_absorb = party_form_absorb, g_fm_party_battle = party_battle_flag;
    g_mk_party_off = party_mk_off, g_anti_party_ok = party_anti_ok;   // (s321 m1 / anti: LoK's rules; NULL with the key off = their old behaviour)
#ifndef SORA_TOTK_NO_CAMP
    g_tc_row_state[10] = party_row10_state, g_tc_row_set[10] = party_row10_set;
    g_tc_row_state[11] = party_row11_state, g_tc_row_set[11] = party_row11_set;
    g_tc_party_have = party_have_mask;
#endif
    for (int s = 0; s < PARTY_N; s++)
        if (PT.pick[s] >= 0) party_row_set(s, PT.pick[s], "TOTK_SORA_PARTY_PICK (test aid)");
    LOG("[party] ON (TOTK_SORA_PARTY=1): LoK's party core (sw-a41 sora_party.h, SORA_PARTY_HOST_TABLES: KH2 numbers from %s), dir %s; "
        "combat %d, ray %s, sfx %d, fx %d, pfx %d, spin %d, HUD %d, pdmg %d%% (fallback only); joins at %s; Debug rows Party 1 / 2 (stand-ins: mask 0x%x)%s%s",
        PT.pdir, PT.dir, PT.combat, PT.ray_fn ? (PT.ray ? "on" : "off") : "NONE (no sora_totk_raycast: trail height)", PT.sfx, PT.fx, PT.pfx, PT.spin, PT.hud, PT.dmg_pct,
        PT.force ? "once (TOTK_SORA_PARTY_FORCE=1, TEST AID)" : PT.gdt_u32 ? "the paraglider (IsGet.Parasail)" : "NEVER (no sora_totk_gdt_u32 in this exe)",
        party_have_mask(), PT.cast[0] ? ", TEST AID cast " : "", PT.cast);
}
// the paraglider gate (LoK: Roxas becomes Sora at the paraglider, the party joins; user Q3 s320)
static void party_gate(double t) {
    int g = PT.glider;
    if (PT.force) g = 1;
    else if (t >= PT.glider_at || t < PT.glider_at - 10) {
        PT.glider_at = t + 2.0;
        uint32_t v = 0;
        g = PT.gdt_u32 && PT.gdt_u32(0, PT_PARASAIL, &v) == 1 ? v != 0 : PT.glider;
    }
    bool want = g == 1;
    if (g != PT.glider) {
        if (PT.glider < 0 && !PT.force)
            LOG("[party] paraglider: IsGet.Parasail %s at world %.2f s%s", g < 0 ? "not read (no sora_totk_gdt_u32 / no world)" : g ? "set" : "not set",
                t, g == 1 ? "" : ": Donald + Goofy join when Link gets it (LoK: at the paraglider)");
        PT.glider = g;
    }
    if (want == PT.joined) return;
    PT.joined = want, P.on = want;
    if (want) {
        for (int i = 0; i < PARTY_N; i++) P.m[i].placed = false;   // (party_core_tick places them beside Sora: "first frame")
        if (PT.cast[0]) PT.cast_at = t + (PT.cast_s > 0 ? PT.cast_s : 3.0);
        if (PT.far_m > 0) PT.far_at = t + PT.far_s;
        LOG("[party] %s + %s join (%s) at world %.2f s", party_slot_off(0) ? "nobody" : PCH_TAB[g_pchar[0]].name, party_slot_off(1) ? "nobody" : PCH_TAB[g_pchar[1]].name,
            PT.force ? "TOTK_SORA_PARTY_FORCE=1, TEST AID" : "the paraglider: IsGet.Parasail", t);
    } else {
        party_all_off();
        LOG("[party] Donald + Goofy leave: no paraglider in this save (IsGet.Parasail not set) at world %.2f s", t);
    }
}
// the TEST AID cast (LoK live "party cast <action> [who]")
static void party_cast_aid(double t) {
    if (PT.cast_at < 0 || t < PT.cast_at) return;
    PT.cast_at = -1;
    if (PT.cast_hurt) {
        int32_t life = 0, mx = 0;
        if (sora_totk_link_life(&life, &mx) == 1 && mx > 1) LOG("[party] TEST AID: Link's life %d -> %d before the cast", life, sora_totk_link_set_life(mx / 2));
    }
    int n = 0;
    for (int i = 0; i < PARTY_N; i++) {
        int k = pc_find_entry(i, PT.cast);
        if (k >= 0 && (!PT.cast_who[0] || !strcmp(PT.cast_who, PARTY[i].name))) P.m[i].forced = k, n++;
    }
    if (!n) LOG("[party] TEST AID: no member has \"%s\" (attack1 attack2 fire blizzard thunder cure tornado bash turbo)", PT.cast);
    else LOG("[party] TEST AID: party cast %s%s%s", PT.cast, PT.cast_who[0] ? " " : "", PT.cast_who);
}
// LoK party_tick: one driven update. p = Link's feet, v = his verb
static void party_tick(float kh, const float p[3], int v, double t) {
    if ((g_party_id[0] < 0 && g_party_id[1] < 0) || !P.on) return;
    PIn in = {.feet = {p[0], p[1], p[2]}, .face = S.face, .grounded = S.ph == PH_GROUND, .kh = kh, .to_u = KH_SCALE,
              .present = sora_totk_updates(), .ray = PT.ray && PT.ray_fn ? party_ray_cb : NULL};
    int n = P.combat ? sora_totk_enemies(g_pt_en, PT_EN_MAX, PT_EN_RADIUS) : 0;
    g_pt_nen = n < 0 ? 0 : n;
    for (int k = 0; k < g_pt_nen; k++)   // (Tears' list is Enemy_* only: no animals, LoK pnoanimal 1 holds by itself)
        g_pt_pe[k].actor = g_pt_en[k].actor, memcpy(g_pt_pe[k].pos, g_pt_en[k].pos, sizeof g_pt_pe[k].pos), g_pt_pe[k].life = g_pt_en[k].life;
    int32_t life = -1, mx = -1;
    if (sora_totk_link_life(&life, &mx) != 1) life = mx = -1;
    in.en = g_pt_pe, in.nen = g_pt_nen, in.hit_r = g_hit_r, in.hit_h = g_hit_h;
    in.sora_hp = (float)life, in.sora_hp_max = (float)mx, in.hk = &PARTY_HOOKS, in.sora_down = false;
    // (LoK: a ragdoll START of Link blows the members within pkdr; Tears: Link's knockdown verb edge, hurt.h)
    bool rag = hurt_big_verb(v), rag_start = rag && PT.verb_was >= 0 && !hurt_big_verb(PT.verb_was);
    PT.verb_was = v;
    if (PT.far_at >= 0 && t >= PT.far_at) {   // (TEST AID TOTK_SORA_PARTY_FAR)
        PT.far_at = -1;
        for (int i = 0; i < PARTY_N; i++)
            if (P.m[i].placed) P.m[i].pos[0] = p[0] - sinf(S.face) * PT.far_m, P.m[i].pos[2] = p[2] - cosf(S.face) * PT.far_m;
        LOG("[party] TEST AID: both moved %.0f m behind Sora at world %.2f s (Sora %s)", PT.far_m, t, in.grounded ? "on the ground" : "in the air");
    }
    if (!party_core_tick(&in)) return;
    if (rag_start) {
        int nb = party_blast_core(in.feet, P.kd_radius_cm, KH_SCALE);
        LOG("[party] Link knockdown verb %d at %.3f %.3f %.3f: %d member(s) blown (radius %.0f cm)", v, in.feet[0], in.feet[1], in.feet[2], nb, P.kd_radius_cm);
    }
    party_cast_aid(t);
    bool say = P.log && P.ticks % 60 == 1;
    for (int i = 0; i < PARTY_N; i++) {
        if (g_party_id[i] < 0) continue;
        if (g_party_absorbed[i]) { if (PD.off) PD.off(g_party_id[i]); continue; }
        if (g_plim_hold[i]) continue;
        party_draw_member(i, KH_SCALE);
        if (PT.pfx) pfx_ribbon(i, KH_SCALE);   // (s321 partyfx, LoK s223 rikufx: a stand-in's own swing ribbon; PFX 0 = no call, as p1)
        psfx_tick(i, in.present);
        PMember *m = &P.m[i];
        float clock;
        int slot = party_draw_slot(i, &clock);
        if (say && P.battle)
            LOG("[party] %s battle: target %llx d=%.0f h=%.0f%s, %s, mp %.0f%s, hits %d, lv %d", PARTY[i].name, (unsigned long long)m->tgt_actor,
                m->tgt >= 0 ? m->t_d : -1.0f, m->tgt >= 0 ? -m->t_dy : 0.0f, m->leash ? " (leash)" : "",
                m->act ? PENT[i][m->act_entry >= 0 ? m->act_entry : 0].name : m->cur >= 0 ? PENT[i][m->cur].name : "loco",
                m->mp, m->charge > 0 ? " (charging)" : "", m->hits, party_level(i));
        if (say)
            LOG("[party] %s d=%.0f band=%s y=%.3f (%s) motion %s slot %d clock %.1f%s at %.3f %.3f face %.2f | Sora %.3f %.3f %.3f%s, trail %d, casts %llu hits %llu",
                PARTY[i].name, m->d_cm, PARTY_BAND_NAME[m->band], m->pos[1], PARTY_SRC_NAME[m->src],
                m->kd == KD_AIR ? "blown" : m->kd == KD_DOWN ? "down" : m->act ? (m->act_entry >= 0 ? PENT[i][m->act_entry].name : "hop") : PARTY_BAND_NAME[m->motion],
                slot, clock, m->blend >= 0 ? " (blend)" : "", m->pos[0], m->pos[2], m->face, in.feet[0], in.feet[1], in.feet[2],
                in.grounded ? "" : " (air)", P.trail.n, (unsigned long long)P.casts, (unsigned long long)P.hits);
    }
}
// LoK party_other: Sora not driven. hard = loading / no world: both off. Else while a member is still blown they keep ticking (the
// follow aims at Link's feet); otherwise both off once per stretch.
static void party_other(bool hard, float kh, const float p[3], int v, double t) {
    bool kd = false;
    for (int i = 0; i < PARTY_N; i++) kd = kd || P.m[i].kd != KD_NONE;
    if (!hard && !P.hidden && kd && p) { party_tick(kh, p, v, t); return; }
    if (party_core_hide(sora_totk_updates())) party_all_off();
}
// the per-update call (sora_totk.c, after Sora's own draw). driven = Sora drawn in free play on his own pose (not a climb / swim /
// ride / event mimic; LoK's LINK_OTHER = climb, swim, puppet, cutscene, warp); Link's knockdown (mimic MC_DOWN) = LoK's ragdoll:
// the core keeps running
static void party_update(float kh, const float p[3], int v, unsigned wf, double t, bool sora_shown) {
    if (!PT.on) return;
    party_gate(t);
    if (!P.on) return;
    bool driven = sora_shown && !(wf & 3) && S.ph != PH_CLIMB && (MI.cls == MC_NONE || MI.cls == MC_DOWN);
    if (driven) party_tick(kh, p, v, t);
    else party_other((wf & 2) != 0, kh, p, v, t);
    if (g_party_hud_on) party_hud();
}
static void party_rest(void) {   // (no world: the title, a load)
    if (!PT.on) return;
    PT.verb_was = -1;
    if (party_core_hide(sora_totk_updates())) party_all_off();
}
static void party_unload(void) {
    if (!PT.on) return;
    party_all_off();
    party_pick_persist();
    LOG("[party] unload: %u hits, %u kills (credited to Sora), %u refused; wading: %u floor casts met water, %u reached the bed", PT.hits, PT.kills, PT.refused, PT.wade_casts, PT.wade_hits);
}
#endif   // SORA_TOTK_PARTY_HOST
