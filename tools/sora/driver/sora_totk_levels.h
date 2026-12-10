// Sora in TotK (Tears of the Keyblade), s320 levels: Sora's KH2 EXP and levels. Included once by sora_totk.c after
// sora_totk_hits.h (it uses the KH2 tables TL_LV / SL_LVPM that sora_totk_kh2data.h reads, SL_SORA_STR and the credit
// list sl_credit).
// Game thread only.
//
// Ported by copy from Sora in BotW (D:/SoraBotW/src/sw-a41 runtime/sora_levels.h, "Legend of Kairi"), SLICE 1 only:
//   the level table (SL_LV there, TL_LV here: same KH2 lvup rows, read from the bake since s320 kh2free), sl_level_of,
//   sl_curve_exp (expcurve 3 = the LV bands the user picked in BotW s88: x0.7 below LV 10, x1 below 20, x2 below 30,
//   x3 from 30; GUESS numbers, BotW recon/S88_HELPER_EXP.md), sl_gain / sl_level_up_log, the kill credit of sl_tick +
//   sl_kill (an enemy Sora hit counts when its life reaches 0 within SL.win = 10 s of his last hit), the EXP of an enemy
//   not in BotW's table (sl_credit: lvpm[KH level].exp, KH level by its life, sl_life_level), Str from the level row
//   (sl_lvstr 1, BotW's default since s91: "the KH2 way"). Not here: abilities / AP, forms, Drive, Experience Boost,
//   shared EXP, the debug menu, the BotW story floor, per-enemy tables (TotK's GameParameter format is not known yet:
//   every TotK enemy takes the life rule, GUESS as BotW's unknown names). (s323 worldlv: with TOTK_SORA_ENEMY_TAB=1 the
//   installer's TotK enemy table gives each kill LoK's table EXP / pct / flags, sora_totk_worldlv.h; the credit entry's tab.)
//
// KH2 facts: the lvup rows (EXP, Str, Mag, Def, AP) VERIFIED (KH2 00battle.bin via BotW's kh2_sora_levels.json). KH2's
// lvup rows have NO max HP / MP: those grow only by the Get Bonus rows (sora_bonus), so a level-up changes neither and
// the HUD gauge (sora_totk_hud.h, Link's hearts) has nothing new to show. Mag: no magic in TotK yet. Def: grows and
// scales TotK's damage to Link since s322 hurtdef (sora_totk_def.h + the exe's sora_totk_hurt_scale, LoK sl_def_tick).
//
// Save (per TotK save slot): the exe (runtime/fs_host.c, s320) counts the game's reads of save:/slot_NN/progress.sav
// (a load) and its save commits (fs_save_commits: the slot folder the commit wrote), sora_totk_save_slots. The level
// sidecar is <profile>/sora_kh2/<slot>.json ({"v":1,"exp":..,"kills":..,"lv":..}), NOT inside the save folder: the exe's
// journaled save mount replaces save/<uid> whole at every commit (fs_host.c "save commit"), a file of ours in there would
// be gone at the next save. Written when a commit wrote slot_NN; read when the world comes back after the game read
// slot_NN's progress.sav (a load, a reload after death). A slot without a sidecar = LV 1, EXP 0 (USER DECISION pending:
// LV 1 or from Link's hearts). An older exe without sora_totk_save_slots: one file per profile, <profile>/sora_kh2/
// profile.json, written at every EXP change, read at the first world. A death reload = the slot's sidecar again: the EXP
// since that save is lost, like the save's own progress (USER DECISION pending: whether death costs EXP).
// The DLL hot reload keeps the state in the process env (SORA_TOTK_LV_STATE), as BotW's SL_ENV.
//
// Settings (sora_totk_cfg: env, else totk.ini without TOTK_): TOTK_SORA_LEVELS=1 (default 1 = ON; 0 = OFF: Sora stays LV 1,
// Str 2, no EXP, no files: exactly the s319 hits), TOTK_SORA_EXPCURVE=0..3 (default 3), TOTK_SORA_LV_WIN=<s> (kill
// window, default 10), TOTK_SORA_LV_EXP=<n> (test aid: EXP at the first world, over any sidecar; e.g. 39 = 1 short of
// LV 2), TOTK_SORA_LV_SE=0 (no level-up chime), TOTK_SORA_LV_LOG=1 (a line per credited hit), TOTK_SORA_LEVELS_FILE=<path>
// (KH2's level table, sora_totk_kh2data.h; default D:/SoraBotW/data/levels/kh2_sora_levels.json).
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h>
#endif

// TL_LV (KH2 Sora's lvup rows: per level the total EXP that reaches it, absolute Str / Mag / Def / AP; no HP / MP, those
// come from the Get Bonus rows) is READ AT START from the installer's bake of the player's own KH2 (s320 kh2free,
// sora_totk_kh2data.h, included by sora_totk_hits.h: sora-data/levels/kh2_sora_levels.json). Nothing of KH2 compiled in;
// a missing / bad file = levels off (levels_init, one line).

#ifndef TL_HOST_TEST
int sora_sfx_id(const char *name);                // (sora_totk_sfx.c = Sora in BotW's sora_sfx.c)
int sora_sfx_event(const char *name, float gain);
#endif
typedef void (*TlSlotsFn)(char *loaded, int lcap, unsigned *loads, char *saved, int scap, unsigned *saves, char *profile,
                          int pcap);   // = runtime/sora_host_win.c sora_totk_save_slots

#define TL_NC 16
#ifndef TL_LOAD_HOOK   // (s324 tcoop03: the co-op driver's hook, sora_totk_netfx.h; the single-player driver: nothing)
#define TL_LOAD_HOOK(slot)
#endif
#define TL_ENV "SORA_TOTK_LV_STATE"
#ifdef TL_HOST_TEST   // (s320 drive: sora_totk_hits.h declares these in the driver; a host test of levels alone has none)
static void (*g_on_kill)(int pct, int flags);
static bool g_kill_by_levels;
#endif
static struct {
    int on, curve, win, se, log;
    long test_exp;                  // TOTK_SORA_LV_EXP (< 0 off)
    uint32_t exp, kills;
    int lv;
    // the save slot link
    TlSlotsFn slots;                // NULL: an older exe (one file per profile)
    bool bound, have_world, first_world_done;
    double last_t, read_at;         // read_at: world time a save read was first seen, not applied yet (< 0 none)
    unsigned loads_fresh, saves_seen;   // the exe's read / commit counters as last handled
    char slot[64];                  // the slot the state came from / was last saved to ("" none)
    char profile[600];
    int lvup_pending;               // levels gained, chime not played yet
    unsigned panels;                // (s320 fixrev #9) LEVEL UP panels sent to the exe
    struct { uint64_t actor; uint32_t id; double hit_at; int32_t max_life; uint8_t kh; bool used, paid; char name[48];
             uint8_t tab, pct, flags; uint16_t exp; } c[TL_NC];   // (s323 worldlv: tab 1 = the TotK enemy table's pct / flags / EXP)
    unsigned credited, missed;      // (summary) kills paid / hit enemies that died outside the window or left
} TL = {.on = 1, .curve = 3, .win = SLC_WIN, .se = 1, .test_exp = -1, .lv = 1, .read_at = -1};

// (s321 share3) the level math + the expcurve are LoK's runtime/sora_levels_core.h (included by sora_totk_kh2data.h with
// TL_LV as its table); the tl_* names stay for this file, the HUD / camp and the tests
static uint32_t tl_exp_max(void) { return slc_exp_max(); }
static int tl_level_of(uint32_t exp) { return slc_level_of(exp); }   // (sl_level_of)
static uint32_t tl_next(int lv) { return slc_next(lv); }   // EXP that reaches lv + 1
// (sl_curve_exp, expcurve 1..3; 0 = the lvpm EXP as it is)
static uint32_t tl_curve_exp(uint32_t e, int kh, int lv, int curve) { return slc_curve_exp(e, kh, lv, curve); }
// an enemy's EXP before the curve (sl_credit for a name not in a table: lvpm[KH level].exp, at least 1)
static uint32_t tl_enemy_exp(int kh) {
    if (kh < 1) kh = 1;
    if (kh > 99) kh = 99;
    return SL_LVPM[kh - 1].exp > 0 ? SL_LVPM[kh - 1].exp : 1;
}
// Sora's Strength for the KH2 damage formula (sora_totk_hits.h sl_hit): the level row's, or LV 1's while off
// (s323 growth, LoK SL.devlv + sl_lv(): the Debug Menu's Sora Level, sora_totk_growth.h) 1..99 = the rules (Str, Mag, Def,
// the spell tier, AP + the level's abilities, the Drive max, the Status page) act as that level; TL.lv / EXP / the sidecar
// stay the real ones (EXP's curve too, LoK sl_curve_exp(.., SL.lv)). 0 = Off = the real level (exactly as before)
static int g_tl_devlv;
static int tl_rule_lv(void) { return g_tl_devlv > 0 && g_tl_devlv <= 99 ? g_tl_devlv : TL.lv; }
static int tl_sora_str(void) { return TL.on ? TL_LV[tl_rule_lv() - 1].str : SL_SORA_STR; }

// ---- the state: hot-reload env + sidecar files
static void tl_env_save(void) {
#ifdef _WIN32
    char b[200];
    snprintf(b, sizeof b, "v1 exp=%u kills=%u loads=%u saves=%u world=%d slot=%s", TL.exp, TL.kills, TL.loads_fresh,
             TL.saves_seen, TL.first_world_done ? 1 : 0, TL.slot[0] ? TL.slot : "-");
    SetEnvironmentVariableA(TL_ENV, b);
#endif
}
static bool tl_env_load(void) {
#ifdef _WIN32
    char b[200], s[64];
    DWORD n = GetEnvironmentVariableA(TL_ENV, b, sizeof b);
    unsigned e, k, l, v;
    int w;
    if (!n || n >= sizeof b || sscanf(b, "v1 exp=%u kills=%u loads=%u saves=%u world=%d slot=%63s", &e, &k, &l, &v, &w, s) != 6)
        return false;
    TL.exp = e > tl_exp_max() ? tl_exp_max() : e, TL.kills = k, TL.loads_fresh = l, TL.saves_seen = v;
    TL.first_world_done = w != 0, TL.lv = tl_level_of(TL.exp);
    snprintf(TL.slot, sizeof TL.slot, "%s", strcmp(s, "-") ? s : "");
    return true;
#else
    return false;
#endif
}
static bool tl_slot_ok(const char *s) {
    if (strncmp(s, "slot_", 5) || !s[5]) return false;
    for (const char *p = s + 5; *p; p++)
        if (*p < '0' || *p > '9') return false;
    return true;
}
static int tl_path(char *out, size_t cap, const char *name) {   // <profile>/sora_kh2/<name>.json; 0 = no profile
    if (!TL.profile[0]) return 0;
    return snprintf(out, cap, "%s/sora_kh2/%s.json", TL.profile, name) < (int)cap;
}
// (s320 menub) other parts' fields in the same sidecar, the smallest generic hook (today: Sora's Keyblades, sora_totk_kb.h):
// out adds ',"key":value' members after "slot" when a sidecar is written; in gets the file's text when a slot's sidecar is
// read (found 0 = no sidecar: its defaults; why = the levels line's reason). No hook added = the files exactly as before.
typedef struct { const char *name; void (*out)(FILE *f); void (*in)(const char *json, int found, const char *why); } TlExtra;
// (s320 fixrev, review #15) room for the parts still to come (save points, chest abilities, gear, party, summons; LoK's
// sidecar has ~30 keys in a 2048-byte buffer): 16 hooks, 4096 bytes of text
#define TL_NX 16
#define TL_TEXT 4096
static TlExtra g_tl_x[TL_NX];
static int g_tl_nx;
static char g_tl_text[TL_TEXT];   // the last sidecar read (tl_file_read)
static bool g_tl_text_ok;         // (s320 fixrev #3) g_tl_text = this DLL copy's last read ("" = that slot had none)
__attribute__((unused)) static void tl_extra_add(const char *name, void (*out)(FILE *), void (*in)(const char *, int, const char *)) {
    for (int i = 0; i < g_tl_nx; i++)
        if (!strcmp(g_tl_x[i].name, name)) { g_tl_x[i].out = out, g_tl_x[i].in = in; return; }
    if (g_tl_nx < TL_NX) g_tl_x[g_tl_nx++] = (TlExtra){name, out, in};
    else LOG("levels: sidecar hook %s refused (%d already)", name, TL_NX);
}
static void tl_extra_in(int found, const char *why) {
    for (int i = 0; i < g_tl_nx; i++)
        if (g_tl_x[i].in) g_tl_x[i].in(found ? g_tl_text : "", found, why);
}
// parse {"v":1,"exp":N,"kills":N,...}: 1 = read
static int tl_parse(const char *b, uint32_t *exp, uint32_t *kills) {
    const char *e = strstr(b, "\"exp\":"), *k = strstr(b, "\"kills\":");
    if (!strstr(b, "\"v\":1") || !e) return 0;
    *exp = (uint32_t)strtoul(e + 6, NULL, 10);
    *kills = k ? (uint32_t)strtoul(k + 8, NULL, 10) : 0;
    return 1;
}
static int tl_file_read(const char *name, uint32_t *exp, uint32_t *kills) {
    char p[700], *b = g_tl_text;   // (s320 menub: kept for the sidecar hooks, tl_extra_in; was a 256-byte local)
    b[0] = 0;
    if (!tl_path(p, sizeof p, name)) return 0;
    g_tl_text_ok = true;   // (fixrev #3: the members kept at the next write come from this read, "" = none)
    FILE *f = fopen(p, "rb");
    if (!f) return 0;
    size_t n = fread(b, 1, sizeof g_tl_text - 1, f);
    fclose(f);
    b[n] = 0;
    return tl_parse(b, exp, kills);
}
// (s320 fixrev, review #3) the members of the old sidecar text that no part of this run wrote (a feature off for one run,
// its params folder missing, ...): copied after ours, unchanged, so that run's save loses none of them. ours = this
// write's members as one whole object. An old text that is not one whole object keeps nothing (logged). Returns the count.
static int tl_keep_old(FILE *f, const char *ours, const char *old, char *keys, size_t kcap) {
    const char *p = kd_ws(old);
    keys[0] = 0;
    if (!*p) return 0;
    if (*p != '{' || !kd_skip_val(p, 1)) { LOG("levels: the old sidecar text is not one whole JSON object: none of its members kept"); return 0; }
    int n = 0;
    size_t kl = 0;
    p = kd_ws(p + 1);
    while (*p == '"') {
        const char *k = p, *ke = kd_skip_str(p);
        const char *v = kd_ws(kd_ws(ke) + 1), *ve = kd_skip_val(v, 1);   // (the whole object was checked above: never NULL)
        char key[64];
        size_t l = (size_t)(ke - 1 - (k + 1));
        if (l < sizeof key) {
            memcpy(key, k + 1, l), key[l] = 0;
            if (!kd_member(ours, key)) {
                fprintf(f, ",%.*s:%.*s", (int)(ke - k), k, (int)(ve - v), v), n++;
                if (kl + l + 2 < kcap) kl += (size_t)snprintf(keys + kl, kcap - kl, "%s%s", kl ? " " : "", key);
            }
        }
        p = kd_ws(ve);
        if (*p == ',') p = kd_ws(p + 1);
    }
    return n;
}
static int tl_file_write(const char *name) {   // written to <name>.json.tmp, then moved over (no half file)
    char p[700], t[720], d[700];
    if (!tl_path(p, sizeof p, name)) return 0;
    snprintf(d, sizeof d, "%s/sora_kh2", TL.profile);
#ifdef _WIN32
    CreateDirectoryA(d, NULL);
#endif
    snprintf(t, sizeof t, "%s.tmp", p);
    // (fixrev #3) the old text: this copy's last read (the state being played), else (a hot reload, no read yet) the file
    // this write replaces
    static char ob[TL_TEXT];
    const char *old = g_tl_text;
    if (!g_tl_text_ok) {
        FILE *o = fopen(p, "rb");
        size_t on = o ? fread(ob, 1, sizeof ob - 1, o) : 0;
        if (o) fclose(o);
        ob[on] = 0, old = ob;
    }
    FILE *f = fopen(t, "w+b");
    if (!f) return 0;
    fprintf(f, "{\"v\":1,\"exp\":%u,\"kills\":%u,\"lv\":%d,\"str\":%d,\"slot\":\"%s\"", TL.exp, TL.kills, TL.lv,
            TL_LV[TL.lv - 1].str, name);
    for (int i = 0; i < g_tl_nx; i++)   // (s320 menub: the hooks' members; none = the same bytes as before)
        if (g_tl_x[i].out) g_tl_x[i].out(f);
    if (*kd_ws(old)) {   // (fixrev #3) ours read back as one object, then the old members it lacks
        long n = ftell(f);
        char *ours = n > 0 ? malloc((size_t)n + 2) : NULL;
        bool rd = ours && fflush(f) == 0 && fseek(f, 0, SEEK_SET) == 0 && fread(ours, 1, (size_t)n, f) == (size_t)n;
        if (rd) {
            ours[n] = '}', ours[n + 1] = 0;
            char keys[200];
            fseek(f, 0, SEEK_END);
            int kept = tl_keep_old(f, ours, old, keys, sizeof keys);
            if (kept) LOG("levels: sidecar %s keeps %d member%s no part of this run owns: %s", name, kept, kept == 1 ? "" : "s", keys);
        } else LOG("levels: sidecar %s: our text not read back: the old members not kept", name);
        free(ours);
        fseek(f, 0, SEEK_END);
    }
    fputs("}\n", f);
    int ok = fclose(f) == 0;
#ifdef _WIN32
    ok = ok && MoveFileExA(t, p, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH);
#else
    ok = ok && rename(t, p) == 0;
#endif
    return ok;
}

// ---- (s320 fixrev, review #9) KH2's LEVEL UP panel (LoK sl_lvup_hud, sora_levels.h): the exe's sora_hud_levelup (hud2,
// runtime/sora_hud_win.c; looked up by name: an older exe = the chime only, logged once). The red "LEVEL UP! LV. n  Sora"
// panel, one per level (the exe queues them, 4 shown at once), with KH2's lines (re:0x3ED7D0): the stats that grew over
// the previous level in the order Strength / Magic / Defense / Maximum AP, then the level's ability (the Dream Weapon
// column: sora_totk_abil.h's hook with TOTK_SORA_ABIL=1); the first two go on the panel. LoK shows Str (sl_lvstr 1) and
// Mag only while it grows with the level (sl_lvmag): Tears' Str and Mag both come from the level row (tl_sora_str,
// sora_totk_magic.h mg_tl_mag), so both lines show when they grow. TOTK_SORA_LVUP_BIN=0 (the exe's key) = no panels.
typedef struct { int level, n_lines; uint32_t line[2], name; } TlLevelUp;   // = runtime/sora_hud.h SoraHudLevelUp
#define TL_LVUP_STR 0x101u
#define TL_LVUP_MAG 0x102u
#define TL_LVUP_DEF 0x103u
#define TL_LVUP_AP 0x104u
#define TL_LVUP_DRIVE 0x105u   // (s325 lwtears, LoK s324 seph2 SORA_LVUP_DRIVE) "Drive Gauge Powered Up!" (sys.bar 0xae4, lvup.bin key drv)
#define TL_LVUP_ABILITY(item) (0x10000u + (uint32_t)(item))   // "<icon><name>!" (the KH2 item's name; a Keyblade too)
#define TL_LVUP_NAME_SORA 0u
static void (*g_tl_lvup_fn)(const TlLevelUp *u);   // (tl_bind: the exe's sora_hud_levelup; NULL = no panel)
static int (*g_tl_lv_ability)(int lv);             // (sora_totk_abil.h: the KH2 item id the level teaches, 0 = none)
static int tl_lvup_lines(int lv, uint32_t line[2]) {   // (pure) the panel's lines for level lv (2..99): the count
    if (lv < 2 || lv > 99) return 0;
    const TlLevel *s = &TL_LV[lv - 1], *p = &TL_LV[lv - 2];
    uint32_t cand[5];
    int n = 0, ab = g_tl_lv_ability ? g_tl_lv_ability(lv) : 0, k = 0;
    if (s->str > p->str) cand[n++] = TL_LVUP_STR;
    if (s->mag > p->mag) cand[n++] = TL_LVUP_MAG;
    if (s->def > p->def) cand[n++] = TL_LVUP_DEF;
    if (s->ap > p->ap) cand[n++] = TL_LVUP_AP;
    if (ab > 0) cand[n++] = TL_LVUP_ABILITY(ab);
    for (int i = 0; i < n && k < 2; i++) line[k++] = cand[i];
    return k;
}
static void tl_lvup_panel(int lv) {
    if (!g_tl_lvup_fn || lv < 2 || lv > 99) return;
    TlLevelUp u = {.level = lv, .name = TL_LVUP_NAME_SORA};
    u.n_lines = tl_lvup_lines(lv, u.line);
    g_tl_lvup_fn(&u);
    TL.panels++;
}
// (LoK ul_kb_label) lvup.bin (the exe's TOTK_SORA_LVUP_BIN, 'SKLV': header {magic, ver, n_grp, n_frames, w, h, n_label, as},
// 24-byte labels with the key at +20 after 16-byte groups and 20-byte frames) has the label of key: true
static bool tl_lvup_has_label(uint32_t key) {
    const char *p = sora_totk_cfg("TOTK_SORA_LVUP_BIN");
    if (p && !strcmp(p, "0")) return false;
    if (!p || !*p || !strcmp(p, "1")) p = "D:/SoraBotW/data/hud/lvup.bin";
    FILE *f = fopen(p, "rb");
    if (!f) return false;
    uint32_t h[8];
    bool ok = fread(h, 4, 8, f) == 8 && !memcmp(h, "SKLV", 4) && h[6] <= 4096, hit = false;
    for (uint32_t i = 0; ok && !hit && i < h[6]; i++) {
        uint8_t rec[24];
        uint32_t k;
        if (fseek(f, (long)(32 + 16ull * h[2] + 20ull * h[3] + 24ull * i), SEEK_SET) || fread(rec, 1, 24, f) != 24) break;
        memcpy(&k, rec + 20, 4), hit = k == key;
    }
    fclose(f);
    return hit;
}

// ---- EXP + level-up (sl_gain, sl_level_up_log, sl_set_exp)
static void tl_level_up_log(int lv) {
    const TlLevel *s = &TL_LV[lv - 1], *p = &TL_LV[lv > 1 ? lv - 2 : 0];
    LOG("LEVEL UP -> LV %d (Str %d%s Mag %d Def %d%s AP %d; next at EXP %u)", lv, s->str, s->str > p->str ? " up" : "", s->mag,
        s->def, s->def > p->def ? " up" : "", 2 + s->ap, tl_next(lv));
    TL.lvup_pending++;
    tl_lvup_panel(lv);   // (s320 fixrev #9: KH2's panel; the exe paces it, the chime stays one per batch in levels_tick)
}
static void tl_set_exp(uint32_t exp, uint32_t kills, const char *why) {
    TL.exp = exp > tl_exp_max() ? tl_exp_max() : exp, TL.kills = kills;
    TL.lv = tl_level_of(TL.exp);
    const TlLevel *s = &TL_LV[TL.lv - 1];
    LOG("levels: %s: LV %d EXP %u (next %u) Str %d Mag %d Def %d AP %d, kills %u", why, TL.lv, TL.exp, tl_next(TL.lv), s->str,
        s->mag, s->def, 2 + s->ap, TL.kills);
    tl_env_save();
}
static void tl_persist_change(void) {   // (an older exe: the profile file follows every change)
    tl_env_save();
    if (!TL.slots && TL.profile[0] && !tl_file_write("profile")) LOG("levels: could not write %s/sora_kh2/profile.json", TL.profile);
}
// one kill paid: EXP of the enemy's KH level through the curve; returns the EXP given
// (s320 menuc, sora_totk_abil.h with TOTK_SORA_ABIL=1: Experience Boost, LoK sl_gain's ab_exp; NULL = as before)
static uint32_t (*g_tl_exp_hook)(uint32_t e);
// (s320 orbs, sora_totk_orbs.h with TOTK_SORA_ORB=1: LoK sl_kill -> orb_kill, right before the kill's EXP; NULL = as before)
static void (*g_tl_kill_hook)(uint64_t actor, uint32_t id, const char *name);
// (s321 anti, sora_totk_anti.h with TOTK_SORA_ANTI=1: LoK sl_kill's anti_no_exp, KH2's No Experience in Anti; NULL = as before)
static bool (*g_tl_no_exp)(void);
static uint32_t tl_gain(int kh, const char *name, uint32_t id, int32_t max_life, const char *how) {
    int old = TL.lv, x = -1;
    // (s323 worldlv) the credit entry's table numbers (TOTK_SORA_ENEMY_TAB=1: LoK SL_ENEMY's EXP / pct / flags); tab 0 = as before
    for (int i = 0; i < TL_NC && x < 0; i++)
        if (TL.c[i].used && TL.c[i].id == id && TL.c[i].tab && !strcmp(TL.c[i].name, name)) x = i;
    uint32_t base = x >= 0 ? TL.c[x].exp : tl_enemy_exp(kh), e = tl_curve_exp(base, kh, TL.lv, TL.curve);
    bool no_exp = base && g_tl_no_exp && g_tl_no_exp();
    if (g_tl_exp_hook && !no_exp) e = g_tl_exp_hook(e);
    TL.kills++, TL.credited++;
    // (s320 drive: LoK sl_kill -> dg_kill / wl_kill; HP % 100 = every TotK credit row without the table, sl_credit)
    if (g_on_kill) g_on_kill(x >= 0 ? TL.c[x].pct : 100, x >= 0 ? TL.c[x].flags : 0);
    if (x >= 0 && !base) {   // (LoK sl_kill: EXP 0 in the table = no EXP: a boss (a Get Bonus) / an animal that does not fight)
        LOG("KILL %s id %u (%s): no EXP (%s)", name, id, how, TL.c[x].flags & 1 ? "boss: a Get Bonus in LoK" :
            TL.c[x].flags & 2 ? "an animal that does not fight" : "0 in the table");
        tl_persist_change();
        return 0;
    }
    if (no_exp) {   // (LoK: the Drive / form part above still runs, then no EXP)
        LOG("[anti] KILL %s id %u: no EXP in Anti Form (%u lost)", name, id, base);
        tl_persist_change();
        return 0;
    }
    TL.exp = TL.exp + e > tl_exp_max() || TL.exp + e < TL.exp ? tl_exp_max() : TL.exp + e;
    TL.lv = tl_level_of(TL.exp);
    LOG("EXP +%u (%s id %u, max life %d -> KH LV%d: %s EXP %u, expcurve %d at Sora LV %d; %s) total %u LV %d (next %u)", e,
        name, id, max_life, kh, x >= 0 ? "enemy table" : "lvpm", base, TL.curve, old, how, TL.exp, TL.lv, tl_next(TL.lv));
    if (TL.lv - old <= 3)
        for (int l = old + 1; l <= TL.lv; l++) tl_level_up_log(l);
    else LOG("LEVEL UP -> LV %d (%d levels at once)", TL.lv, TL.lv - old), TL.lvup_pending++;
    tl_persist_change();
    return e;
}

// ---- the kill credit (sl_tick + sl_kill: life 0 within TL.win s of Sora's last hit)
static int tl_find(uint64_t actor, uint32_t id) {
    for (int i = 0; i < TL_NC; i++)
        if (TL.c[i].used && TL.c[i].actor == actor && TL.c[i].id == id) return i;
    return -1;
}
// Sora's blade hit e (sora_totk_hits.h sora_totk_hit, after the damage): life before -> after; kh = its KH level
static void tl_on_hit_kh(const SoraTotkEnemy *e, int kh, int32_t max_life, int after, double now, const SlCredit *cr) {
    if (!TL.on) return;
    int i = tl_find(e->actor, e->id);
    if (i >= 0 && TL.c[i].paid && after > 0) TL.c[i].used = false, i = -1;   // (paid but alive again: a new actor in that pool unit)
    if (i < 0) {
        for (int k = 0; k < TL_NC && i < 0; k++)
            if (!TL.c[k].used) i = k;
        if (i < 0) {   // (full: the oldest hit gives way)
            i = 0;
            for (int k = 1; k < TL_NC; k++)
                if (TL.c[k].hit_at < TL.c[i].hit_at) i = k;
        }
        memset(&TL.c[i], 0, sizeof TL.c[i]);
        TL.c[i].used = true, TL.c[i].actor = e->actor, TL.c[i].id = e->id;
        snprintf(TL.c[i].name, sizeof TL.c[i].name, "%s", e->name);
    }
    TL.c[i].hit_at = now, TL.c[i].kh = (uint8_t)(kh < 1 ? 1 : kh > 99 ? 99 : kh);
    if (cr && cr->tab) TL.c[i].tab = 1, TL.c[i].pct = cr->pct, TL.c[i].flags = cr->flags, TL.c[i].exp = cr->exp;   // (s323 worldlv)
    if (max_life > TL.c[i].max_life) TL.c[i].max_life = max_life;
    if (TL.log) LOG("levels: hit %s id %u (KH LV%d) life -> %d", e->name, e->id, TL.c[i].kh, after);
    if (after <= 0 && !TL.c[i].paid) {
        TL.c[i].paid = true;
        if (g_tl_kill_hook) g_tl_kill_hook(e->actor, e->id, TL.c[i].name);   // (s320 orbs)
        tl_gain(TL.c[i].kh, TL.c[i].name, e->id, TL.c[i].max_life, "Sora's hit");
    }
}
static void tl_on_hit(const SoraTotkEnemy *e, int after) {
    if (!TL.on) return;
    const SlCredit *c = sl_credit(e);   // (the hits' credit row: the KH level by its life)
    tl_on_hit_kh(e, c->kh_level, c->max_life, after, sora_totk_world_s(), c);
}
// every update: hit enemies that reached life 0 by something else within the window (a fall, a bomb, fire)
static void tl_credit_tick(double now) {
    for (int i = 0; i < TL_NC; i++) {
        if (!TL.c[i].used) continue;
        if (!slc_in_window(now - TL.c[i].hit_at, TL.win) || now < TL.c[i].hit_at) {   // (window over (LoK's core) / a load reset the clock)
            TL.c[i].used = false;
            continue;
        }
        if (TL.c[i].paid) continue;
        int32_t life = -1, mx = -1;
        if (sora_totk_enemy_life(TL.c[i].actor, TL.c[i].id, &life, &mx) < 0) {
            // (left the pool / dying before we saw life 0: no EXP, GUESS as BotW's no-die-hook rule: only a lethal hit of
            // Sora's own pays then, and that one was paid at the hit)
            TL.missed++;
            if (TL.log) LOG("levels: %s id %u left the world %.1f s after Sora's hit, life not seen at 0: no EXP", TL.c[i].name,
                            TL.c[i].id, now - TL.c[i].hit_at);
            TL.c[i].used = false;
        } else if (life <= 0) {
            char how[64];
            snprintf(how, sizeof how, "seen at life 0, %.1f s after Sora's hit", now - TL.c[i].hit_at);
            TL.c[i].paid = true;
            if (g_tl_kill_hook) g_tl_kill_hook(TL.c[i].actor, TL.c[i].id, TL.c[i].name);   // (s320 orbs)
            tl_gain(TL.c[i].kh, TL.c[i].name, TL.c[i].id, TL.c[i].max_life, how);
        }
    }
}

// ---- the save link
static void tl_bind(void) {
    if (TL.bound) return;
    TL.bound = true;
#ifdef _WIN32
    TL.slots = (TlSlotsFn)(void *)GetProcAddress(GetModuleHandleA(NULL), "sora_totk_save_slots");
#endif
#if defined(_WIN32) && !defined(TL_HOST_TEST)
    g_tl_lvup_fn = (void (*)(const TlLevelUp *))(void *)GetProcAddress(GetModuleHandleA(NULL), "sora_hud_levelup");   // (s320 fixrev #9)
    LOG("levels: level-up panel: sora_hud_levelup %s", g_tl_lvup_fn ? "found (KH2's LEVEL UP panel per level)" : "not in this exe (the chime only)");
#endif
    if (TL.slots) {
        unsigned l = 0, s = 0;
        TL.slots(NULL, 0, &l, NULL, 0, &s, TL.profile, (int)sizeof TL.profile);
    } else {   // (older exe: --profile <dir> on the command line, else <exe dir>/profile, runtime/main.c portable_paths)
#ifdef _WIN32
        const char *cl = GetCommandLineA(), *p = cl ? strstr(cl, "--profile ") : NULL;
        if (p) {
            p += 10;
            while (*p == ' ') p++;
            char q = *p == '"' ? *p++ : ' ';
            size_t n = 0;
            while (p[n] && p[n] != q && n < sizeof TL.profile - 1) n++;
            memcpy(TL.profile, p, n), TL.profile[n] = 0;
        } else {
            char x[MAX_PATH];
            DWORD n = GetModuleFileNameA(NULL, x, sizeof x);
            char *s = n && n < sizeof x ? strrchr(x, '\\') : NULL;
            if (s) *s = 0, snprintf(TL.profile, sizeof TL.profile, "%s/profile", x);
        }
#endif
    }
    for (char *p = TL.profile; *p; p++)
        if (*p == '\\') *p = '/';
    LOG("levels: save link %s, profile %s", TL.slots ? "sora_totk_save_slots (one sidecar per save slot)"
                                                     : "none in this exe: one sidecar per profile (profile.json)",
        TL.profile[0] ? TL.profile : "(unknown: no files)");
}
// the state of a save just loaded: its sidecar, else LV 1 (user decision pending); the test aid over both
static void tl_load_slot(const char *slot, const char *why) {
    uint32_t e = 0, k = 0;
    int got = tl_file_read(slot, &e, &k);
    snprintf(TL.slot, sizeof TL.slot, "%s", slot);
    char w[160];
    snprintf(w, sizeof w, "%s %s: %s", why, slot, got ? "sidecar read" : "no sidecar, LV 1 (GUESS start: user decision)");
    tl_set_exp(got ? e : 0, got ? k : 0, w);
    tl_extra_in(got, w);   // (s320 menub: the hooks' fields of the same file)
    for (int i = 0; i < TL_NC; i++) TL.c[i].used = false;
    TL_LOAD_HOOK(slot);   // (s324 tcoop03: the co-op driver's load reset, LoK sora_levels.h; empty in single player)
}
// every update while Link is in the world. A load = the game read a slot's progress.sav, then the world shows the load.
// (Run s320lv3, a quick load: the reads came while no player update ran, the first update after them had world flag 2
// "loading", and the world clock did NOT go back.) So a read is applied at the first update with the loading flag, or
// with the world gone and back / the clock set back, after it (and at the first world of the process). A read followed
// by TL_READ_GRACE s of world time without one of those = not a load: ignored, logged.
#define TL_READ_GRACE 10.0
static void tl_world_tick(double t, bool loading) {
    bool fresh = !TL.have_world || t < TL.last_t - 0.5, first = !TL.first_world_done;
    TL.have_world = true, TL.last_t = t;
    char loaded[64] = "", saved[64] = "";
    unsigned loads = 0, saves = 0;
    bool slot_in = false;   // (s321 rev4 F1) a slot's sidecar was read in this call
    if (TL.slots) TL.slots(loaded, sizeof loaded, &loads, saved, sizeof saved, &saves, NULL, 0);
    if (TL.slots && loads != TL.loads_fresh) {
        if (TL.read_at < 0 || t < TL.read_at) TL.read_at = t;
        if (fresh || loading || first) {
            if (tl_slot_ok(loaded)) tl_load_slot(loaded, "save loaded"), slot_in = true;
            else LOG("levels: the game read '%s' (not a slot): state kept", loaded);
            TL.loads_fresh = loads, TL.read_at = -1;
            TL.saves_seen = saves;   // (commits before the load belong to the state it replaced)
            tl_env_save();
        } else if (t - TL.read_at > TL_READ_GRACE) {
            LOG("levels: the game read %s's progress.sav without a load (%.0f s of world time, no loading): ignored", loaded,
                TL_READ_GRACE);
            TL.loads_fresh = loads, TL.read_at = -1, tl_env_save();
        }
    }
    if (first) {
        if (!TL.slots) {
            uint32_t e = 0, k = 0;
            int got = tl_file_read("profile", &e, &k);
            tl_set_exp(got ? e : 0, got ? k : 0, got ? "first world: profile.json read" : "first world: no profile.json, LV 1");
            tl_extra_in(got, got ? "first world: profile.json" : "first world: no profile.json");
        } else if (!slot_in) {
            // (s321 rev4 F1) save link present but no slot read before the first world = New Game: the sidecar
            // readers (chest abilities' ch_sc_in ...) still need their "loaded" call, else they wait forever
            tl_extra_in(0, "first world: no save read (New Game)");
        }
        if (TL.test_exp >= 0) tl_set_exp((uint32_t)TL.test_exp, TL.kills, "test aid TOTK_SORA_LV_EXP");
        TL.first_world_done = true, TL.saves_seen = saves;
        tl_env_save();
        return;
    }
    if (TL.slots && saves != TL.saves_seen) {   // a save commit wrote a slot: its sidecar
        TL.saves_seen = saves;
        if (tl_slot_ok(saved)) {
            snprintf(TL.slot, sizeof TL.slot, "%s", saved);
            int ok = tl_file_write(saved);
            LOG("levels: the game saved %s: sidecar %s (LV %d EXP %u kills %u)%s", saved, ok ? "written" : "NOT written", TL.lv,
                TL.exp, TL.kills, ok ? "" : " (no profile path?)");
        }
        tl_env_save();
    }
}
static void tl_world_gone(void) { TL.have_world = false; }

static void levels_init(void) {
    const char *e;
    if ((e = sora_totk_cfg("TOTK_SORA_LEVELS")) && *e) TL.on = *e != '0';  // default ON since s320 (check PASS; user: LV 1 start, death reload = saved level)
    if ((e = sora_totk_cfg("TOTK_SORA_EXPCURVE")) && *e) TL.curve = atoi(e) < 0 || atoi(e) > 3 ? 3 : atoi(e);
    if ((e = sora_totk_cfg("TOTK_SORA_LV_WIN")) && *e) TL.win = atoi(e) < 1 ? 1 : atoi(e);
    if ((e = sora_totk_cfg("TOTK_SORA_LV_EXP")) && *e) TL.test_exp = atol(e);
    if ((e = sora_totk_cfg("TOTK_SORA_LV_SE")) && *e) TL.se = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_LV_LOG")) && *e) TL.log = *e == '1';
    if (!TL.on) {
        LOG("levels OFF (TOTK_SORA_LEVELS=1 = KH2 EXP + levels): Sora stays LV 1, Str %d", SL_SORA_STR);
        return;
    }
    if (!kh2data_ensure()) {   // (s320 kh2free: KH2's level table is the installer's bake; none = no levels, never a crash)
        TL.on = 0;
        LOG("levels OFF: no KH2 level table (%s: %s; TOTK_SORA_LEVELS_FILE = the installer's sora-data/levels/kh2_sora_levels.json)",
            g_kh2d.path, g_kh2d.why);
        return;
    }
    tl_bind();
    g_kill_by_levels = true;   // (s320 drive: kills reach g_on_kill through tl_gain, not the hits' KILL line)
    bool kept = tl_env_load();
    LOG("levels ON: KH2 EXP on Sora's kills (life 0 within %d s of his hit), expcurve %d, Str from the KH2 level row (table %s); %s",
        TL.win, TL.curve, g_kh2d.path, kept ?"state kept over the hot reload" : "state from the save's sidecar at the first world");
    if (kept) tl_set_exp(TL.exp, TL.kills, "hot reload");
}
// every driver update; in_world = Link is in the world (sora_totk.c's own test), t = the world clock, wflags =
// sora_totk_world_flags (bit 2 = loading)
static void levels_tick(bool in_world, double t, unsigned wflags) {
    if (!TL.on) return;
    if (!in_world) { tl_world_gone(); return; }
    tl_world_tick(t, (wflags & 2) != 0);
    tl_credit_tick(t);
    if (TL.lvup_pending) {   // (KH2 re:0x3ED190: one chime per batch, BotW sl_lvup_show; the panels: tl_lvup_panel, s320 fixrev #9)
        int n = TL.lvup_pending;
        TL.lvup_pending = 0;
        int ok = -1;
#ifndef TL_HOST_TEST
        if (TL.se && sora_sfx_id("level_up") >= 0) ok = sora_sfx_event("level_up", 1.0f);
#endif
        LOG("level-up shown (%d): chime %s; KH2's LEVEL UP panel %s (%u sent)", n,
            !TL.se ? "off" : ok >= 0 ? "sfx.bin level_up" : "none (no level_up in sfx.bin / not loaded)",
            g_tl_lvup_fn ? "per level (the exe's sora_hud_levelup)" : "none (no sora_hud_levelup in this exe)", TL.panels);
    }
}
