// Sora in TotK (Tears of the Keyblade), s320 menu slice B (helper menub): Sora's Keyblades. Included once by sora_totk.c
// after sora_totk_magic.h (it uses SL_KEY_STR / MG_KEY_MAG, TL / tl_persist_change, sweep_hits_rh) and before
// sora_totk_camp.h (the Equipment page and the Debug row call it). Game thread, and the paused present's menu tick (the two
// never overlap: sora_totk_camp.h).
//
// The rows: NOTHING of KH2 is compiled in. Legend of Kairi's sora_kb.h is included with SORA_KB_RUNTIME (its s320 menub
// hook): its KB_TAB is empty and this file fills it at start from the installer's bake of the player's own KH2
// (sora-data/keyblades/kh2_keyblades.json, tools/sora/kh2bake/kb_bake.py: ids, names, Str / Mag, ability, KH2's attack
// spheres), in the bake's row order (row = alt - 1 = the owned-mask bit = the itempic cell = the camp_text key). Legend
// of Kairi's own logic (kb_set / kb_swap / kb_own_fix / kb_pack ...) runs on it unchanged.
//
// What it does with TOTK_SORA_KB=1 (default 1 = ON; 0 = OFF: the Kingdom Key as before: Str SL_KEY_STR, Mag MG_KEY_MAG, the body's
// own Keyblade, no sidecar field, the menu's Equipment row refused):
//   - the Equipment page (sora_totk_camp.h) lists the owned Keyblades for the main hand and (s320 drive2, with the Drive
//     Forms on) Valor's left hand; a pick = kbt_set_v / kbt_swap_v (LoK kb_set_v / kb_swap_v): one copy per Keyblade,
//     picking the one the other slot holds (Valor's: Star Seeker at the start) swaps the two (LoK g_kbswap);
//   - every Sora body draws the main Keyblade + its form's 2nd blade (the exe's sora_draw_actor_blade(actor, chain, alt),
//     looked up by name: an exe without it keeps the Kingdom Key drawn, logged), every update as LoK's kb_send: base
//     actor 0 and (s320 drive2) each Drive Form body;
//   - the hits use its Str (sora_totk_hits.h sl_hit), the spells its Mag (sora_totk_magic.h), and its own reach: LoK
//     sora_kbreach.h mode 1 (LoK's default since s250, user verified there): the blade segment lengthened by (own group
//     edge - Kingdom Key's) - (own biggest radius - Kingdom Key's), the enemy cylinder grown by the radius difference. The
//     Kingdom Key = exactly today's sweep. Our own Keyblades (no KH2 model) carry the Kingdom Key's spheres (the bake);
//   - owned at the start: rows 0 + 1 (Kingdom Key + Star Seeker, USER DECISION s320, = LoK KB_OWN_ALWAYS); the rest later by
//     TotK milestones: kbt_unlock(row, why) is the hook (NOT called by anything yet: report S320_HELPER_MENUB.md has the
//     GUESS milestone list);
//   - the Debug Menu's "Unlock Keyblades" row (LoK backend row 1): every Keyblade usable while on; off = the equipped ones not
//     really owned go back to what was equipped when it went on (LoK dbm_kb_fix_). Not saved (as God Mode: env only).
//   - saved per TotK save slot in the levels sidecar (<profile>/sora_kh2/<slot>.json, sora_totk_levels.h owns the writer):
//     "keyblade" = main | hidden Valor << 16 (LoK kb_pack) and "kb_owned" (LoK's key names), through levels' generic
//     tl_extra_add hook. Read when levels read the slot (a load); no key = Kingdom Key + the start set. Levels off = no
//     sidecar: the Keyblade is the start one every process (logged).
//   - the DLL hot reload keeps the state in the process env SORA_TOTK_KB_STATE.
// Settings (sora_totk_cfg: env, else totk.ini without TOTK_): TOTK_SORA_KB=1, TOTK_SORA_KB_FILE=<path> (the launcher
// points it at sora-data\keyblades\kh2_keyblades.json; dev default D:/SoraBotW/data/keyblades/kh2_keyblades.json; the
// rows are read whenever the file is there, KB on or off: the menu's Keyblade names / pictures use them), TOTK_SORA_KB_LOG=1
// (a line per reach-changed window). A missing / bad file = KB off (one line), never a crash.
// (s324 bustertears, Legend of Kairi s324 buster) TOTK_SORA_KBBUSTER=0|1 (default KBT_BUSTER_DEFAULT 1 since s328 (he verified it); was 0 = OFF until the user plays
// it; LoK live key kbbuster): Cloud's Buster Sword, the bake's LAST row (alt 29 = id 0x7e05, cut from the player's KH2 by the
// kit's sorabake: kh2cut). Off = that row is left out when the file is read (KB_N = the 28 rows of before: menu, Debug unlock,
// milestones, sidecar mask all exactly as today; a saved Buster goes back to the default, LoK's kb_index gate). On = the row
// stays and LoK's g_kbbuster gate is opened (sora_kb.h kb_gated); it unlocks at 40 shrines Clear (sora_totk_kbmile.h).
#pragma once
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wunused-function"   // (the shared header carries what LoK's other units use)
#include "sora_kb.h"   // (Sora in BotW runtime/, with SORA_KB_RUNTIME: KB_TAB filled below)
#pragma clang diagnostic pop

// (sora_totk_form.h, set at drive_init) the form Sora is in (fm_kb_form: FORM_* 0 Valor .. 4 Final; NULL / -1 = base Sora)
// and (s320 drive2) a form's draw actor (fm_kb_actor: Valor's / Wisdom's body, <= 0 = not loaded): LoK kb_send's and
// kbreach's per-form 2nd blade
static int (*g_kbt_form)(void);
static int (*g_kbt_form_actor)(int form);

#ifdef SORA_TOTK_NO_KB   // (build_driver.sh: a Sora in BotW tree without the s320 menub hook) the Kingdom Key as before
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wunused-function"
static bool kbt_on(void) { return false; }
static int kbt_key_str(void) { return SL_KEY_STR; }
static int kbt_key_mag(void) { return MG_KEY_MAG; }
static void kbt_vals(int kb[KB_SLOTS], uint32_t *own) { kb_default(kb), *own = KB_OWN_ALWAYS; }
static int kbt_set_v(int slot, int id, const char *why) { (void)slot, (void)id, (void)why; return -1; }
static int kbt_swap_v(int slot, int id, const char *why) { (void)slot, (void)id, (void)why; return -1; }
static int kbt_set_all(int val, const char *why) { (void)val, (void)why; return 0; }
static int kbt_all(void) { return 0; }
static void kbt_init(void) { LOG("keyblades: not in this driver (built against a Sora in BotW tree without the s320 menub hook)"); }
static void kbt_tick(void) {}
static void kbt_unload(void) {}
static int kbt_tip_cm(int id) { (void)id; return 0; }   // (s323 wall: no bake rows = no tip, the ribbon as baked)
#ifndef KBT_HOST_TEST
static bool kbt_reach_hit(const HitWin *win, int blade, const float prev[6], const float now[6], const float pos[3], float br, float bh, float wrad) {
    (void)win, (void)blade;
    float ep[3] = {pos[0], pos[1] - wrad, pos[2]};
    return sweep_hits_rh(prev, now, ep, br + wrad, bh + 2 * wrad);
}
#endif
#pragma clang diagnostic pop
#else

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wunused-function"
#include "sora_totk_kh2data.h"   // (kd_* JSON walkers; LOG + sora_totk_cfg first)
#pragma clang diagnostic pop
#ifndef SORA_KB_RUNTIME
#error "sora_totk_kb.h: build with -DSORA_KB_RUNTIME (Legend of Kairi's sora_kb.h hook, build_driver.sh) or -DSORA_TOTK_NO_KB"
#endif
#ifndef SL_KEY_STR
#error "sora_totk_kb.h: include after sora_totk_hits.h (SL_KEY_STR)"
#endif
#ifndef MG_KEY_MAG
#error "sora_totk_kb.h: include after sora_totk_magic.h (MG_KEY_MAG)"
#endif

#define KBT_ENV "SORA_TOTK_KB_STATE"
#define KBT_DEFAULT "D:/SoraBotW/data/keyblades/kh2_keyblades.json"
#define KBT_MAX_FILE (256u << 10)   // (the real bake is ~10 KB)
#define KBT_SPH 32                  // attack spheres per Keyblade (the bake checks <= 32)
#define KBT_BUSTER_ID 0x7e05        // (s324: = LoK sora_kb.h KB_BUSTER; a LoK tree without it has no gate, the drop below still holds)
#ifndef KBT_BUSTER_DEFAULT
#define KBT_BUSTER_DEFAULT 1        // (s328: ON, the user verified it in his s327 play-test; was 0 since s324 bustertears)
#endif
typedef struct { int16_t grp, cm, r; } KbtSph;   // KH2 collision group, cm along the blade, radius cm
static struct {
    int on, log;
    int buster, buster_cut;          // (s324) TOTK_SORA_KBBUSTER; 1 = the bake's Buster Sword row was left out (key off)
    int state;                       // the file: 0 not read, 1 read, -1 missing / bad
    char path[600], why[200];
    char names[KB_CAP][40];          // KB_TAB[i].name points here
    KbtSph sph[KB_CAP][KBT_SPH];
    uint8_t nsph[KB_CAP];
    bool kh2[KB_CAP];                // a KH2 Keyblade (false: ours, the Kingdom Key's spheres)
    uint8_t tip[KB_CAP];             // (s323 wall) the model's tip marker, cm (the bake's "tip"; 0 = none: ours / an older bake)
    int kb[KB_SLOTS];                // the equipped ones (main = the hand; Valor hidden, holds Star Seeker at the start)
    uint32_t own;                    // the owned mask as saved (bit i = KB_TAB[i])
    int all, kbs[KB_SLOTS];          // Debug "Unlock Keyblades"; the equipped ones when it went on
    bool kept;                       // state from the hot-reload env
    void (*blade)(int id, int chain, int alt);   // exe sora_draw_actor_blade (NULL: an exe without it)
    int sent_alt;
    uint32_t reach_said[2];          // the first reach-changed hit per row was logged (main hand, a form's left hand)
    int sent_sub[1 + 6];             // (s320 drive2) the 2nd blade alt sent per body (base, then FORM_* 0..5); -1 none
    int sent_act[1 + 6];             // the draw actor it went to (a form's body appears at its first world)
    int sent_form;                   // the form Sora was in at the last drawn line
    unsigned sets, swaps, refused, unlocks, loads;
} KBT = {.on = 1, .sent_alt = -1, .sent_sub = {-1, -1, -1, -1, -1, -1, -1}, .sent_act = {-1, -1, -1, -1, -1, -1, -1}, .sent_form = -2};

// ---- the bake file -> KB_TAB (+ names, spheres)
static bool kbt_jstr(const char *obj, const char *key, char *out, size_t cap) {   // a short ASCII string member
    const char *v = kd_member(obj, key);
    size_t n = 0;
    if (!v || *v != '"') return false;
    for (v++; *v && *v != '"'; v++) {
        char c = *v;
        if (c == '\\') {
            c = *++v;
            if (c != '"' && c != '\\' && c != '/') return false;   // (kb_bake writes ASCII names: no \u)
        }
        if ((unsigned char)c < 0x20 || n + 1 >= cap) return false;
        out[n++] = c;
    }
    out[n] = 0;
    return *v == '"' && n > 0;
}
static const char *kbt_jint(const char *p, long lo, long hi, long *out) {   // a number at p -> after it, NULL = bad
    char *e;
    p = kd_ws(p);
    long n = strtol(p, &e, 10);
    if (e == p || *e == '.' || n < lo || n > hi) return NULL;
    *out = n;
    return kd_ws(e);
}
static bool kbt_row(const char *r, int i, char *why, size_t n) {
    long alt, id, s, m, ab;
    if (i >= KB_CAP) { snprintf(why, n, "more than %d rows", KB_CAP); return false; }
    if (!kd_int(r, "alt", 1, 255, &alt) || alt != i + 1) { snprintf(why, n, "row %d: alt not %d", i, i + 1); return false; }
    if (!kd_int(r, "id", 1, 0xffff, &id) || !kd_int(r, "str", 0, 255, &s) || !kd_int(r, "mag", 0, 255, &m) ||
        !kd_int(r, "ability", 0, 0xffff, &ab)) { snprintf(why, n, "row %d: id / str / mag / ability missing or out of range", i); return false; }
    if (!kbt_jstr(r, "name", KBT.names[i], sizeof KBT.names[i])) { snprintf(why, n, "row %d: no name", i); return false; }
    const char *k = kd_member(r, "kh2");
    KBT.kh2[i] = k && !strncmp(k, "true", 4);
    long tip = 0;   // (s323 wall: optional, kb_bake.py since s323; an older bake has none = 0, sora_totk_kbspan.h keeps the baked ribbon)
    KBT.tip[i] = kd_member(r, "tip") && kd_int(r, "tip", 1, 255, &tip) ? (uint8_t)tip : 0;
    const char *p = kd_member(r, "reach");
    int ns = 0;
    if (!p || *p != '[') { snprintf(why, n, "row %d: no reach", i); return false; }
    p = kd_ws(p + 1);
    while (*p == '[') {
        long g, cm, rad;
        if (ns >= KBT_SPH) { snprintf(why, n, "row %d: more than %d spheres", i, KBT_SPH); return false; }
        if (!(p = kbt_jint(p + 1, 0, 255, &g)) || *p != ',' || !(p = kbt_jint(p + 1, -2000, 2000, &cm)) || *p != ',' ||
            !(p = kbt_jint(p + 1, 1, 255, &rad)) || *p != ']') { snprintf(why, n, "row %d: bad sphere %d", i, ns); return false; }
        KBT.sph[i][ns++] = (KbtSph){(int16_t)g, (int16_t)cm, (int16_t)rad};
        p = kd_ws(p + 1);
        if (*p == ',') p = kd_ws(p + 1);
    }
    if (*p != ']' || !ns) { snprintf(why, n, "row %d: bad reach", i); return false; }
    KBT.nsph[i] = (uint8_t)ns;
    for (int j = 0; j < i; j++)
        if (KB_TAB[j].id == id) { snprintf(why, n, "row %d: id %ld twice", i, id); return false; }
    KB_TAB[i] = (KbRow){(uint16_t)id, KBT.names[i], (int)s, (int)m, (int)ab};
    return true;
}
static void kbt_clear(void) {
    memset(KB_TAB, 0, sizeof KB_TAB);
    g_kb_n = 0;
    memset(KBT.nsph, 0, sizeof KBT.nsph);
    memset(KBT.tip, 0, sizeof KBT.tip);
}
// (s323 wall, sora_totk_kbspan.h) Keyblade item id -> its model's tip marker in cm (LoK sora_kbspan.h KBSPAN_TAB, read from the
// bake here); 0 = no row / no tip (ours, an older bake): the caller keeps the baked ribbon
__attribute__((unused)) static int kbt_tip_cm(int id) {   // (used by sora_totk_kbspan.h; the host tests include this file alone)
    for (int i = 0; i < g_kb_n && i < KB_CAP; i++)
        if (KB_TAB[i].id == id) return KBT.tip[i];
    return 0;
}
static int kbt_parse(const char *b, char *why, size_t wn) {
    long v;
    const char *meta = kd_member(b, "_meta"), *rows = kd_member(b, "keyblades");
    kbt_clear();
    if (!meta || !kd_int(meta, "v", 1, 1, &v)) { snprintf(why, wn, "not a v1 Keyblade bake (_meta.v)"); return 0; }
    if (!rows) { snprintf(why, wn, "no keyblades rows"); return 0; }
    int n = kd_rows(rows, kbt_row, why, wn);
    if (n < 2) {
        if (n >= 0) snprintf(why, wn, "%d rows (at least the Kingdom Key + Star Seeker)", n);
        kbt_clear();
        return 0;
    }
    g_kb_n = n;
    // (s324 bustertears) key off: the bake's last row = the Buster Sword is left out (the 28 rows of before); a bake where it is
    // not the last row keeps it, closed by LoK's kb_index gate (g_kbbuster 0)
    KBT.buster_cut = 0;
    if (!KBT.buster && n > 2 && KB_TAB[n - 1].id == KBT_BUSTER_ID) {
        memset(&KB_TAB[n - 1], 0, sizeof KB_TAB[0]), KBT.nsph[n - 1] = 0, KBT.tip[n - 1] = 0;
        g_kb_n = n - 1, KBT.buster_cut = 1;
    }
#ifdef KB_BUSTER
    g_kbbuster = KBT.buster;   // (LoK's gate: kb_index / kb_all_mask see the row only with the key on)
#endif
    return 1;
}
static int kbt_load(const char *path) {
    snprintf(KBT.path, sizeof KBT.path, "%s", path);
    KBT.why[0] = 0;
    FILE *f = fopen(path, "rb");
    if (!f) { snprintf(KBT.why, sizeof KBT.why, "no file"); kbt_clear(); return KBT.state = -1, 0; }
    char *b = NULL;
    long sz = fseek(f, 0, SEEK_END) == 0 ? ftell(f) : -1;
    int ok = 0;
    if (sz > 0 && (unsigned long)sz <= KBT_MAX_FILE && fseek(f, 0, SEEK_SET) == 0 && (b = (char *)malloc((size_t)sz + 1)) &&
        fread(b, 1, (size_t)sz, f) == (size_t)sz) {
        b[sz] = 0;
        ok = kbt_parse(b, KBT.why, sizeof KBT.why);
    } else {
        snprintf(KBT.why, sizeof KBT.why, sz <= 0 ? "empty / unreadable" : (unsigned long)sz > KBT_MAX_FILE ? "too big" : "read failed");
        kbt_clear();
    }
    free(b), fclose(f);
    return KBT.state = ok ? 1 : -1, ok;
}

// ---- the state
static bool kbt_on(void) { return KBT.on && g_kb_n >= 2; }
static uint32_t kbt_all_mask(void) { return g_kb_n >= 32 ? 0xffffffffu : (1u << g_kb_n) - 1; }
static uint32_t kbt_own_mask(void) { return KBT.all ? kbt_all_mask() : kb_own_fix(KBT.own, KBT.kb); }   // (LoK ul_kb_own_mask)
static bool kbt_ok(int id) { return kb_index(id) >= 0 && (kbt_own_mask() & kb_own_bit(id)); }       // (LoK ul_kb_ok)
// the hits' / spells' Keyblade numbers (off = the Kingdom Key's constants, exactly as before)
static int kbt_key_str(void) { return kbt_on() ? kb_str(KBT.kb[KB_MAIN]) : SL_KEY_STR; }
static int kbt_key_mag(void) { return kbt_on() ? kb_mag(KBT.kb[KB_MAIN]) : MG_KEY_MAG; }
// the menu's values (sora_totk_camp.h tc_vals): off = LoK's default (Kingdom Key, Star Seeker owned), as the A3 menu
static void kbt_vals(int kb[KB_SLOTS], uint32_t *own) {
    if (!kbt_on()) { kb_default(kb), *own = KB_OWN_ALWAYS; return; }
    memcpy(kb, KBT.kb, sizeof KBT.kb), *own = kbt_own_mask();
}
static void kbt_log(const char *why) {
    int m = KBT.kb[KB_MAIN];
    LOG("keyblades: %s: main %s (0x%x, Str %d Mag %d, alt %d), hidden Valor slot %s, owned 0x%x%s", why, kb_name(m), m, kb_str(m),
        kb_mag(m), kb_alt(m), kb_name(KBT.kb[KB_VALOR]), kb_own_fix(KBT.own, KBT.kb), KBT.all ? " (Debug: all unlocked)" : "");
}
static void kbt_env_save(void) {
#ifdef _WIN32
    char b[160];
    snprintf(b, sizeof b, "v1 kb=%u own=%u all=%d kbs=%u", kb_pack(KBT.kb), KBT.own, KBT.all, kb_pack(KBT.kbs));
    SetEnvironmentVariableA(KBT_ENV, b);
#endif
}
static bool kbt_env_load(void) {
#ifdef _WIN32
    char b[160];
    unsigned k, o, s;
    int a;
    DWORD n = GetEnvironmentVariableA(KBT_ENV, b, sizeof b);
    if (!n || n >= sizeof b || sscanf(b, "v1 kb=%u own=%u all=%d kbs=%u", &k, &o, &a, &s) != 4) return false;
    kb_unpack(k, KBT.kb), kb_unpack(s, KBT.kbs);
    KBT.own = o & kbt_all_mask(), KBT.all = a != 0;
    return true;
#else
    return false;
#endif
}
static void kbt_changed(void) {   // (a pick / an unlock: the hot-reload env; the sidecar follows the next save commit)
    kbt_env_save();
#ifndef KBT_NO_LEVELS
    if (TL.on) tl_persist_change();   // (an older exe: profile.json now; with save slots: the next save commit writes it)
#endif
}
// (LoK kb_set_v) slot <- id -> 1 changed, 0 same, -1 refused (logged)
static int kbt_set_v(int slot, int id, const char *why) {
    int r = !kbt_on() || !kbt_ok(id) ? -1 : kb_set(KBT.kb, slot, id);
    if (r < 0) { KBT.refused++; LOG("keyblades: slot %d = 0x%x REFUSED (%s)", slot, id, why); return r; }
    if (r > 0) KBT.sets++, kbt_changed();
    char w[96];
    snprintf(w, sizeof w, "equipped %s (%s%s)", kb_name(id), why, r ? "" : ", already");
    kbt_log(w);
    return r;
}
// (LoK kb_swap_v) the pick another slot holds: this slot takes it, that slot takes this slot's old one
static int kbt_swap_v(int slot, int id, const char *why) {
    int r = !kbt_on() || !kbt_ok(id) ? -1 : kb_swap(KBT.kb, slot, id);
    if (r < 0) { KBT.refused++; LOG("keyblades: swap %d = 0x%x REFUSED (%s)", slot, id, why); return r; }
    KBT.swaps++, kbt_changed();
    char w[96];
    snprintf(w, sizeof w, "equipped %s by a swap (%s)", kb_name(id), why);
    kbt_log(w);
    return r;
}
// the milestone hook (NOT called yet: the TotK milestones are later work, GUESS list in the report): row = KB_TAB index
__attribute__((unused)) static int kbt_unlock(int row, const char *why) {
    if (row < 0 || row >= g_kb_n) return -1;
    if (KBT.own >> row & 1) return 0;
    KBT.own |= 1u << row, KBT.unlocks++;
    LOG("keyblades: %s unlocked (%s)", KB_TAB[row].name, why);
    kbt_changed();
    return 1;
}
static int kbt_all(void) { return kbt_on() && KBT.all; }   // (the Debug row's value)
// the Debug Menu row "Unlock Keyblades" (LoK dbm_set row 1 + dbm_kb_fix_) -> the state in force
static int kbt_set_all(int val, const char *why) {
    if (!kbt_on()) return 0;
    val = val != 0;
    if (val == KBT.all) return KBT.all;
    if (val) memcpy(KBT.kbs, KBT.kb, sizeof KBT.kbs);
    KBT.all = val;
    if (!val) {
        uint32_t real = kb_own_fix(KBT.own, KBT.kbs);
        int n = 0;
        for (int i = 0; i < KB_VALOR + 1; i++)
            if (!(real & kb_own_bit(KBT.kb[i]))) KBT.kb[i] = KBT.kbs[i], n++;
        int bad = kb_unpack(kb_pack(KBT.kb), KBT.kb);   // (one copy per Keyblade)
        if (n || bad) kbt_changed();
        LOG("keyblades: back to what is really owned (%s): %d slot(s) put back, %d reset by the one-copy rule", why, n, bad);
    }
    kbt_env_save();
    LOG("dbgmenu: Unlock Keyblades %s (%s): %d Keyblades usable", KBT.all ? "ON" : "OFF", why, __builtin_popcount(kbt_own_mask()));
    return KBT.all;
}

// ---- the levels sidecar fields (sora_totk_levels.h tl_extra_add)
// (under the Debug unlock the real set is the snapshot: the test tool is never saved, LoK dbg_restore)
static void kbt_sc_out(FILE *f) { fprintf(f, ",\"keyblade\":%u,\"kb_owned\":%u", kb_pack(KBT.all ? KBT.kbs : KBT.kb), KBT.own); }
static void kbt_sc_in(const char *json, int found, const char *why) {
    const char *k = found ? strstr(json, "\"keyblade\":") : NULL, *o = found ? strstr(json, "\"kb_owned\":") : NULL;
    uint32_t own = o ? (uint32_t)strtoul(o + 11, NULL, 10) : 0;
    int bad = kb_load(k != NULL, k ? (uint32_t)strtoul(k + 11, NULL, 10) : 0, KBT.kb);
    KBT.own = own & kbt_all_mask();
    memcpy(KBT.kbs, KBT.kb, sizeof KBT.kbs);   // (the loaded ones are the real ones, also under the Debug unlock: LoK dbg_restore)
    KBT.loads++;
    kbt_env_save();
    char w[200];
    snprintf(w, sizeof w, "%s: %s%s", why, k ? "sidecar keys read" : "no keyblade key: the start set", bad ? " (bad ids set back)" : "");
    kbt_log(w);
}

// ---- reach (LoK sora_kbreach.h mode 1): the window's group on the held Keyblade vs the Kingdom Key's (row 0)
typedef struct { int n; float edge, rmax; } KbtGrp;
static KbtGrp kbt_grp(int row, int grp) {
    KbtGrp g = {0, -1e9f, 0};
    for (int i = 0; row >= 0 && row < g_kb_n && i < KBT.nsph[row]; i++) {
        const KbtSph *s = &KBT.sph[row][i];
        if (s->grp != grp) continue;
        g.n++;
        if (s->cm + s->r > g.edge) g.edge = (float)(s->cm + s->r);
        if (s->r > g.rmax) g.rmax = s->r;
    }
    return g;
}
#define KBT_SUB_BAKE_ROW 1   // (LoK KBREACH_SS: Valor's / Master's / Final's left-hand hit bakes were made with Star Seeker = row 1)
// 1 = this window hits with the held Keyblade's own reach: *dreach / *dr (cm) = its group edge / biggest radius minus the
// bake's Keyblade's; 0 = today's sweep (off, the bake's own Keyblade, a group neither has, a body-shape window).
// blade 0 = the main hand vs the Kingdom Key (row 0); (s320 drive2, LoK kbreach_hit kbfx_item(blade)) blade 1 = a form's
// left hand: that form's 2nd Keyblade (kb_sub_id) vs Star Seeker, the left-hand bake's
static int kbt_reach_b(int blade, int grp, int pad0, float *dreach, float *dr) {
    *dreach = *dr = 0;
    if (!kbt_on()) return 0;
    int ref = blade ? KBT_SUB_BAKE_ROW : 0, f = g_kbt_form ? g_kbt_form() : -1;
    if (f == 5) return 0;   // (s321 anti, LoK kbreach_hit IN_ANTI: no Keyblade, its body windows = the plain sweep; 5 = FORM_ANTI)
    int own = kb_index(blade ? kb_sub_id(KBT.kb, f < 0 ? 0 : f) : KBT.kb[KB_MAIN]);
    if (own < 0 || own == ref || ref >= g_kb_n) return 0;
    KbtGrp rg = kbt_grp(ref, grp), og = kbt_grp(own, grp);
    if (!rg.n || !og.n) return 0;
    if (pad0 && abs(pad0 * 2 - (int)rg.rmax) > 1) return 0;   // (FBODY's pad[0] = the body shape: not the blade)
    *dreach = og.edge - rg.edge, *dr = og.rmax - rg.rmax;
    if (*dreach == 0 && *dr == 0) return 0;   // (the same shape as the bake's Keyblade: ours, or a twin: today exactly)
    uint32_t *said = &KBT.reach_said[blade ? 1 : 0];
    if (!(*said >> own & 1)) {
        KbtGrp o1 = kbt_grp(own, 1), r1 = kbt_grp(ref, 1);
        *said |= 1u << own;
        LOG("keyblades: %s%s hits with its own KH2 spheres (mode 1): group %d edge %.0f cm (%s %.0f), radius %+.0f cm; "
            "group 1 reach %.0f cm (%s %.0f)%s", KB_TAB[own].name, blade ? " (a form's left hand)" : "", grp, og.edge, KB_TAB[ref].name,
            rg.edge, *dr, o1.edge, KB_TAB[ref].name, r1.edge, KBT.kh2[own] ? "" : " [ours: the Kingdom Key's spheres]");
    }
    return 1;
}
__attribute__((unused)) static int kbt_reach(int grp, int pad0, float *dreach, float *dr) { return kbt_reach_b(0, grp, pad0, dreach, dr); }
// the segment of one blade sample lengthened by ext (m), kept from the grip (LoK kbreach_hit mode 1)
static void kbt_stretch(const float a[6], float ext, float out[6]) {
    float d[3] = {a[3] - a[0], a[4] - a[1], a[5] - a[2]}, l = sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
    float f = l > 1e-4f ? (l + ext) / l : 1;
    if (f < 0.1f) f = 0.1f;
    for (int k = 0; k < 3; k++) out[k] = a[k], out[3 + k] = a[k] + d[k] * f;
}

#ifndef KBT_HOST_TEST
// the blade test of sora_totk_hits.h sora_totk_hit (today's line when kbt_reach says 0)
// (s320 drive2) blade 1 = a form's left-hand window (sora_totk_hits.h: window id >= 32)
static bool kbt_reach_hit(const HitWin *win, int blade, const float prev[6], const float now[6], const float pos[3], float br, float bh, float wrad) {
    float dreach, dr;
    float ep[3] = {pos[0], pos[1] - wrad, pos[2]};
    if (!kbt_reach_b(blade, win->group, win->pad[0], &dreach, &dr)) return sweep_hits_rh(prev, now, ep, br + wrad, bh + 2 * wrad);
    float p2[6], n2[6], ext = (dreach - dr) * KH_SCALE, wr = wrad + dr * KH_SCALE;
    kbt_stretch(prev, ext, p2), kbt_stretch(now, ext, n2);
    if (br + wr < 0.05f) wr = 0.05f - br;
    float e2[3] = {pos[0], pos[1] - wr, pos[2]};
    bool hit = sweep_hits_rh(p2, n2, e2, br + wr, bh + 2 * wr);
    if (KBT.log) LOG("keyblades: reach window group %d%s: blade %+.2f m, radius %+.2f m -> %s", win->group, blade ? " (left hand)" : "", ext, dr * KH_SCALE, hit ? "HIT" : "miss");
    return hit;
}
#endif

// ---- entry points
static void kbt_init(void) {
    const char *e;
    if ((e = sora_totk_cfg("TOTK_SORA_KB")) && *e) KBT.on = *e == '1';
    if ((e = sora_totk_cfg("TOTK_SORA_KB_LOG")) && *e) KBT.log = *e == '1';
    KBT.buster = KBT_BUSTER_DEFAULT;
    if ((e = sora_totk_cfg("TOTK_SORA_KBBUSTER")) && *e) KBT.buster = *e == '1';
    e = sora_totk_cfg("TOTK_SORA_KB_FILE");
    int ok = kbt_load(e && *e ? e : KBT_DEFAULT);
    if (ok && KBT.buster) {   // (s324: one line for the key, LoK ul_kbbuster's)
        int b = -1;
        for (int i = 0; i < g_kb_n; i++) b = KB_TAB[i].id == KBT_BUSTER_ID ? i : b;
        if (b >= 0)
            LOG("keyblades: kbbuster 1 (TOTK_SORA_KBBUSTER): the Buster Sword is a Keyblade (row %d, Str %d Mag %d, tip %d cm), "
                "unlocked at 40 shrines", b, KB_TAB[b].str, KB_TAB[b].mag, KBT.tip[b]);
        else
            LOG("keyblades: kbbuster 1 (TOTK_SORA_KBBUSTER) but %s has no Buster Sword row (an older bake: Update to re-bake)", KBT.path);
    } else if (ok && KBT.buster_cut) {
        LOG("keyblades: kbbuster 0: the bake's Buster Sword row is left out (TOTK_SORA_KBBUSTER=1 = a Keyblade)");
    }
    kb_default(KBT.kb), memcpy(KBT.kbs, KBT.kb, sizeof KBT.kb), KBT.own = 0;
    if (!ok) {
        LOG("keyblades %s: no Keyblade rows (%s: %s; TOTK_SORA_KB_FILE = the installer's sora-data/keyblades/kh2_keyblades.json)%s",
            KBT.on ? "OFF" : "off", KBT.path, KBT.why, KBT.on ? ": the Kingdom Key as before" : "");
        KBT.on = 0;
        return;
    }
    if (!KBT.on) {
        LOG("keyblades off (TOTK_SORA_KB=1 = equip Keyblades): %d rows read from %s (the menu's names); Kingdom Key Str %d Mag %d as before",
            g_kb_n, KBT.path, SL_KEY_STR, MG_KEY_MAG);
        return;
    }
    KBT.kept = kbt_env_load();
#ifndef KBT_NO_LEVELS
    tl_extra_add("keyblades", kbt_sc_out, kbt_sc_in);
#endif
#if defined(_WIN32) && !defined(KBT_HOST_TEST)
    KBT.blade = (void (*)(int, int, int))(void *)GetProcAddress(GetModuleHandleA(NULL), "sora_draw_actor_blade");
#endif
    LOG("keyblades ON: %d rows from %s; exe sora_draw_actor_blade %s; saved in the levels sidecar%s; %s", g_kb_n, KBT.path,
        KBT.blade ? "found" : "MISSING (the Kingdom Key stays drawn)",
#ifndef KBT_NO_LEVELS
        TL.on ? "" : " - levels OFF: NOT saved",
#else
        " (host test: no levels)",
#endif
        KBT.kept ? "state kept over the hot reload" : "state from the save's sidecar at the first world");
    kbt_log(KBT.kept ? "hot reload" : "start");
}
// every update while Sora is in the world (after sora_draw_actor_weapon): LoK sora.c kb_send. Every Sora body gets the
// main Keyblade (chain 0) and its form's 2nd blade (chain 1, kb_sub_id: Valor's slot; base Sora's chain 1 = Valor's
// slot, as LoK): base actor 0 and (s320 drive2) every loaded form body, so a pick while in a form is drawn at once and
// Valor's left hand shows the Equipment page's Valor row (review #4 / #10). One line when what is drawn changes.
static const char *const KBT_FORM_NAME[6] = {"Valor", "Wisdom", "Limit", "Master", "Final", "Anti"};   // (FORM_* order)
static int kbt_alt1(int id) { int a = kb_alt(id); return a < 1 ? 1 : a; }
static void kbt_tick(void) {
    if (!kbt_on() || !KBT.blade) return;
    int alt = kbt_alt1(KBT.kb[KB_MAIN]);
    bool changed = alt != KBT.sent_alt;
    int nact = 0;
    for (int i = 0; i < 1 + 6; i++) {   // (0 = base Sora with FORM_VALOR's 2nd blade, 1 + f = form f's body)
        int f = i ? i - 1 : 0, id = i ? (g_kbt_form_actor ? g_kbt_form_actor(f) : -1) : 0;
        if (id < 0 || (i && id == 0)) { KBT.sent_act[i] = -1; continue; }
        int sub = kbt_alt1(kb_sub_id(KBT.kb, f));
        KBT.blade(id, 0, alt), KBT.blade(id, 1, sub);
        nact++;
        if (sub != KBT.sent_sub[i] || id != KBT.sent_act[i]) changed = true;
        KBT.sent_sub[i] = sub, KBT.sent_act[i] = id;
    }
    int fnow = g_kbt_form ? g_kbt_form() : -1;
    if (!changed) { KBT.sent_form = fnow; return; }
    char forms[200] = "";
    for (int i = 1, k = 0; i < 1 + 6; i++)
        if (KBT.sent_act[i] > 0)
            k += snprintf(forms + k, sizeof forms - (size_t)k, "; %s body actor %d 2nd blade %s (alt %d)", KBT_FORM_NAME[i - 1],
                          KBT.sent_act[i], kb_name(kb_sub_id(KBT.kb, i - 1)), KBT.sent_sub[i]);
    char in[64] = "";
    if (fnow >= 0 && fnow < 6)
        snprintf(in, sizeof in, KBT.sent_form == fnow ? " (Sora in %s: its body redrawn now)" : " (Sora in %s)", KBT_FORM_NAME[fnow]);
    LOG("keyblades: drawn %s (alt %d) on %d body actor(s)%s%s", kb_name(KBT.kb[KB_MAIN]), alt, nact, forms, in);
    KBT.sent_alt = alt, KBT.sent_form = fnow;
}
static void kbt_unload(void) {
    if (!kbt_on()) return;
    kbt_env_save();
    LOG("keyblades: sets %u, swaps %u, refused %u, unlocks %u, sidecar reads %u; main %s", KBT.sets, KBT.swaps, KBT.refused,
        KBT.unlocks, KBT.loads, kb_name(KBT.kb[KB_MAIN]));
}
#endif   // SORA_TOTK_NO_KB

// (s320 fixrev, review #8; LoK sora.c ab_combo_lim) the Keyblade's own ability, no AP, whatever TOTK_SORA_ABIL / KB say:
// Air Combo Plus +1 air for the main Keyblade, and in Valor / Master / Final for that form's 2nd blade (kb_sub_id); Combo
// Plus +1 ground for the main Keyblade, base Sora only (LoK: !g_fmots_on). The KH2 item ids are keys (as the Drive's
// AB_COMBO_PLUS); the Keyblades' abilities come from the bake (kb_ability). sora_totk.c's init chain sets combo.h's
// g_combo_kb_hook to it, KB on or off.
#define KBT_COMBO_PLUS 162
#define KBT_AIR_COMBO_PLUS 163
__attribute__((unused)) static void kbt_combo_lim(int *g, int *a) {
    int kb[KB_SLOTS];
    uint32_t own;
    kbt_vals(kb, &own);
    int f = g_kbt_form ? g_kbt_form() : -1;
    bool two = f == 0 || f == 3 || f == 4;   // (LoK IN_VALOR || IN_MASTER || IN_FINAL: the forms with a 2nd blade)
    if (kb_ability(kb[KB_MAIN]) == KBT_AIR_COMBO_PLUS || (two && kb_ability(kb_sub_id(kb, f)) == KBT_AIR_COMBO_PLUS)) (*a)++;
    if (f < 0 && kb_ability(kb[KB_MAIN]) == KBT_COMBO_PLUS) (*g)++;
}

