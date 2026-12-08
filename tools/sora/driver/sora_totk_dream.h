// Sora in TotK (Tears of the Keyblade), s321 dream: KH2's Dream Weapon picker at a new game, ported EXACTLY from Legend of
// Kairi (D:/SoraBotW/src/sw-a41 runtime/sora_dream.h, recon/S54_HELPER_DREAM.md; its sidecar part from sora_levels.h).
// Included once by sora_totk.c after sora_totk_abil.h (ABT.dream = the level abilities' column), sora_totk_levels.h (the
// sidecar hook tl_extra_add) and sora_totk_magic.h (SoraHudDream, MG_A / MG_B: KH2's Circle / Cross on this layout).
// Game thread only.
//
// What LoK does (every rule below is LoK's unless marked TotK / GUESS):
//   When: no pick yet (-1), Sora standing (idle on the ground, life > 0) for DREAM_WAIT -> the picker opens. The world
//   keeps running; Sora stands (his pad + stick are taken while it is up) and is kept alive: a life drop is healed back
//   to the life at opening (LoK linkpos_link_heal; here sora_totk_link_set_life). A single hit from full to 0 still kills.
//   Look: the exe's sora_hud_dream (runtime/sora_hud_win.c, hud2: KH2's own Station of Awakening lines, hud/dream.bin)
//   over the command menu, looked up by name: an exe without it = the picker never opens (one log line).
//   Flow (KH2's lines; KH2 has no give-up step):
//     LIST  Sword / Shield / Staff, the message = the cursor weapon's examine lines; d-pad up / down, A = ask, B = error SE
//     ASK   "Is strength / protection / wisdom important?" -> "Not really." / "You bet it is!"; yes = picked -> GOT;
//           no or B = back to LIST on that weapon
//     GOT   "Received the power of the warrior / guardian / mystic.", A or DREAM_GOT_HOLD -> done (or GLIST)
//     GLIST (give-up step, LoK "set dreamgu 1"; LoK default 0 = KH2-exact single pick, user s56) the two others; A = ask
//     GASK  the same question; "Not really." = give that one up -> done; "You bet it is!" = back to GLIST. B gives it
//           up too: LoK's code (dream_tick's "no" includes B; its header comment says "or B = back": the code is ported)
//   Effect on growth (LoK sora_levels.h sl_dream): the level-up abilities come from the KH2 lvup column of the pick
//   (no pick = sword's column, LoK's default); the give-up has NO effect (KH2's lvup rows carry only the three columns).
//   Here: ABT.dream (sora_totk_abil.h) = that column; abt_tick re-learns when it changes (LoK ab_sync). Abilities off
//   (TOTK_SORA_ABIL=0) = the pick is kept and saved, nothing learns from it (as today).
//   Memory: the process env (SORA_TOTK_DREAM_PICK = "<pick>,<giveup>": a DLL hot reload keeps it, a new process forgets
//   it) + the levels sidecar per save slot: members "dream" / "dream_giveup" = "sword" / "shield" / "staff" / "-" (LoK's
//   names). A slot's sidecar with "dream" sets the pick; a sidecar without it or no sidecar keeps the pick in force (LoK:
//   only its sl_json_dream hit changes it); a New Game (TotK: no save read before the first world) forgets it (LoK).
// TotK (user s320 Q9): the picker waits for TotK's opening events to be over: GameData Bool HavePlayedEvent.DmF_OP_Title
// (murmur3 0xf08c3ce0; the title card after the Room of Awakening). VERIFIED in the saves (read only): 1 in tk_sky_1201
// slot_00 / 01 / 05, tk_dl_*; 0 / missing in the prologue saves (OpeningField: tk_sky_1201 slot_02 / 03, the dev
// profile's slot_00 / 01) and in slot_04 (MainField, before the title card). Not found in GameData = no gate (LoK).
//
// Settings (sora_totk_cfg: env, else totk.ini without TOTK_; LoK's live keys as start-time keys):
//   TOTK_SORA_DREAM_PICKER=1        on (default 1 = ON, LoK; 0 = OFF: exactly as before; the column stays TOTK_SORA_DREAM's)
//   TOTK_SORA_DREAM_AUTO=0          no automatic opening (LoK dreamauto, default 1)
//   TOTK_SORA_DREAM_GU=1            the give-up step (LoK dreamgu, default 0)
//   TOTK_SORA_DREAM_WAIT=<s>        world seconds standing before it opens (LoK dreamwait 90 presents at BotW's 30 a
//                                   second = 3 s; GUESS conversion: TotK's world clock)
//   TOTK_SORA_DREAM_RESET=1         TEST AID: forget the pick at the first world (after the slot's sidecar)
//   TOTK_SORA_DREAM_READY=0         (s321 zipfix, prezip P1; default 1) 1 = the picker opens only when the exe can draw its
//                                   panel (sora_hud_dream_ready != -1: dream.bin, cmd.bin and hud.bin loaded or not tried
//                                   yet) and closes when the exe says -1, so it never takes the pad with nothing on screen;
//                                   an exe without that export: the TOTK_SORA_DREAM_BIN file must start 'SKDM' v1. 0 = as before
//   TOTK_SORA_DREAM_TEST=1          TEST AID: the test pad presses A, Down, A, A, Down, A, A (LoK names; one each 0.7 s,
//                                   from 1.5 s after it opens, only while it is up) = sword picked (+ staff given up with
//                                   DREAM_GU=1); =<letters> another list: A (Circle), B (Cross), U (Up), D (Down), max 15
// Log tag "[dream]": "[dream] picker open ...", "[dream] picked sword, gave up staff (picker)", the sidecar lines.
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// dream.bin label ids (LoK SORA_DREAM_L_*: data/dream/dream_labels.txt order)
enum { DREAM_L_ROW = 0, DREAM_L_DESC = 3, DREAM_L_ASK = 9, DREAM_L_NO = 12, DREAM_L_YES = 13, DREAM_L_GOT = 14 };
static const char *const DREAM_NAME[3] = {"sword", "shield", "staff"};
#define DREAM_BTN_UP (1ull << 13)
#define DREAM_BTN_DOWN (1ull << 15)
#define DREAM_GOT_HOLD 3.0        // s the "Received ..." line stays without A (LoK 90 presents at 30 a second; GUESS there)
#define DREAM_WAIT_DEF 3.0        // s standing (LoK DR.wait 90 presents)
enum { DR_OFF, DR_LIST, DR_ASK, DR_GOT, DR_GLIST, DR_GASK };
static const char *const DR_STATE[] = {"off", "list", "ask", "got", "give-up list", "give-up ask"};

// ---- the pure core (no game: dream_test.c). LoK dream_tick's state machine, time in world seconds.
typedef struct {
    int st, cur, w;              // state, cursor row, the weapon being asked about
    int rows[3], nrows;          // the list's weapons (GLIST: the two not picked)
    int pick, giveup;            // LoK dream_weapon / dream_giveup (0 sword, 1 shield, 2 staff; -1 none)
    int gu_on;                   // LoK dreamgu
    double got_at;
    uint64_t btn_a, btn_b;       // KH2's Circle / Cross as this layout's Switch bits (magic.h MG_A / MG_B)
    int changed;                 // set when the pick / give-up was decided (the glue saves + logs)
} DrCore;

static void drc_list(DrCore *d, int st) {   // LIST: all three; GLIST: the two not picked (LoK dream_list)
    d->st = st, d->cur = 0, d->nrows = 0;
    for (int w = 0; w < 3; w++)
        if (st == DR_LIST || w != d->pick) d->rows[d->nrows++] = w;
}
static void drc_open(DrCore *d) { drc_list(d, DR_LIST); }
// One update with the picker up: p = this update's presses (Sora's). Returns the sound to play ("cursor", "decide",
// "cancel", "error", NULL) through *se; the state moves as LoK's. done = it closed this update.
static bool drc_press(DrCore *d, uint64_t p, double now, const char **se) {
    *se = NULL;
    if (d->st == DR_OFF) return false;
    int n = d->st == DR_LIST || d->st == DR_GLIST ? d->nrows : d->st == DR_GOT ? 0 : 2;
    if (n && (p & DREAM_BTN_UP)) d->cur = (d->cur + n - 1) % n, *se = "cursor";
    if (n && (p & DREAM_BTN_DOWN)) d->cur = (d->cur + 1) % n, *se = "cursor";
    if (d->st == DR_LIST || d->st == DR_GLIST) {
        if (p & d->btn_a) d->w = d->rows[d->cur], d->st = d->st == DR_LIST ? DR_ASK : DR_GASK, d->cur = 0, *se = "decide";
        else if (p & d->btn_b) *se = "error";
    } else if (d->st == DR_ASK || d->st == DR_GASK) {
        bool yes = (p & d->btn_a) && d->cur == 1, no = ((p & d->btn_a) && d->cur == 0) || (p & d->btn_b);
        bool take = d->st == DR_ASK ? yes : no;   // (ASK: "You bet it is!" picks it; GASK: "Not really." gives it up)
        if (take) {
            *se = "decide";
            if (d->st == DR_ASK) {
                d->pick = d->w;
                if (d->giveup == d->pick) d->giveup = -1;
                d->st = DR_GOT, d->got_at = now, d->changed = 1;
            } else {
                d->giveup = d->w, d->changed = 1;
                d->st = DR_OFF;
                return true;
            }
        } else if (yes || no) {   // back to the list, on the weapon just asked about
            int w = d->w;
            drc_list(d, d->st == DR_ASK ? DR_LIST : DR_GLIST);
            for (int i = 0; i < d->nrows; i++)
                if (d->rows[i] == w) d->cur = i;
            *se = "cancel";
        }
    } else if (d->st == DR_GOT && ((p & d->btn_a) || now - d->got_at >= DREAM_GOT_HOLD)) {
        if (d->gu_on) drc_list(d, DR_GLIST);
        else {
            d->st = DR_OFF;
            return true;
        }
    }
    return false;
}
// the panel for the exe (LoK's SoraHudDream fill): n_text / text[2] / n_rows / row[3] / cursor
static void drc_panel(const DrCore *d, int *n_text, int16_t text[4], int *n_rows, int16_t row[4], int *cursor) {
    *cursor = d->cur;
    if (d->st == DR_LIST || d->st == DR_GLIST) {
        int w = d->rows[d->cur];
        *n_text = 2, text[0] = (int16_t)(DREAM_L_DESC + 2 * w), text[1] = (int16_t)(DREAM_L_DESC + 2 * w + 1);
        *n_rows = d->nrows;
        for (int i = 0; i < d->nrows; i++) row[i] = (int16_t)(DREAM_L_ROW + d->rows[i]);
    } else if (d->st == DR_ASK || d->st == DR_GASK) {
        *n_text = 1, text[0] = (int16_t)(DREAM_L_ASK + d->w);
        *n_rows = 2, row[0] = DREAM_L_NO, row[1] = DREAM_L_YES;
    } else *n_text = 1, text[0] = (int16_t)(DREAM_L_GOT + (d->pick >= 0 ? d->pick : 0)), *n_rows = 0, *cursor = -1;
}
// LoK sora_levels.h sl_dream: the lvup column (no pick = sword)
static int drc_col(int pick) { return pick >= 0 && pick <= 2 ? pick : 0; }
static const char *drc_str(int w) { return w >= 0 && w <= 2 ? DREAM_NAME[w] : "-"; }
// LoK sl_json_dream: "<key>":"sword" / "shield" / "staff" / "-" (-1). false = no such member.
static bool drc_json(const char *b, const char *key, int *w) {
    char k[48];
    snprintf(k, sizeof k, "\"%s\"", key);
    const char *p = b ? strstr(b, k) : NULL;
    if (!p || !(p = strchr(p + strlen(k), ':')) || !(p = strchr(p, '"'))) return false;
    *w = -1;
    for (int i = 0; i < 3; i++)
        if (!strncmp(p + 1, DREAM_NAME[i], strlen(DREAM_NAME[i])) && p[1 + strlen(DREAM_NAME[i])] == '"') *w = i;
    return true;
}
// (s321 zipfix, prezip P1) may the picker be up: on = TOTK_SORA_DREAM_READY, st = the exe's sora_hud_dream_ready (1 ready,
// 0 not tried yet, -1 never; -2 = an exe without that export), file_ok = an old exe's dream.bin file test (1 / -1)
static bool drc_panel_ok(int on, int st, int file_ok) { return !on || (st != -2 ? st >= 0 : file_ok > 0); }
// the test aid's presses in LoK names: 'A' (Circle), 'D' (Down)
#define DREAM_TEST_SEQ "ADAADAA"

#ifndef SORA_DREAM_HOST
// =====================================================================================================================
// The game glue (sora_totk.c: dream_init last in the init list, dream_pre before the free-play block, dream_col before
// abt_tick, dream_unload)
#define DR_ENV "SORA_TOTK_DREAM_PICK"
#define DR_OPENING_HASH 0xf08c3ce0u   // murmur3("HavePlayedEvent.DmF_OP_Title"), GameData Bool
#define DR_BLOCK (0xffull | (0xfull << 12) | (0xfull << 16) | 0x300ull)   // A B X Y L3 R3 L R + d-pad + left stick + ZL ZR
static struct {
    int on, auto_on, test, reset;
    double wait;
    DrCore c;
    bool live;                   // this update: free play, Sora drawn, no KH2 menu (the picker may run)
    bool blocked, press_mine;    // the picker's block was in the last update's chain: this update's reads were Sora's
    double stand_s, last_t;
    int life0;
    bool reset_done, said_exe, said_gate, opening;   // opening: TotK's opening events are over
    double gate_at;
    double open_at, test_at;
    int test_i;
    char seq[16];
    int col_seen;
    unsigned opens, picks, heals;
    void (*fn)(const SoraHudDream *);
    int (*gdt)(int, uint32_t, uint32_t *);
    void (*test_press)(uint64_t, int);
    int (*set_life)(int32_t);
    int (*ready)(void);          // (s321 zipfix) the exe's sora_hud_dream_ready (NULL: old exe, file_ok decides)
    int ready_on, file_ok;       // TOTK_SORA_DREAM_READY; old exe: the dream.bin file looked right (1) or not (-1)
    bool said_ready;
} DRG = {.ready_on = 1, .on = 1, .auto_on = 1,   // (s321: ON = LoK, picker verified live)
          .wait = DREAM_WAIT_DEF, .c = {.pick = -1, .giveup = -1}, .col_seen = -99};
static void (*g_dr_prev_filter)(void);
static uint64_t (*g_dr_prev_block)(void);

static void dr_env_save(void) {
    char b[32];
    snprintf(b, sizeof b, "%d,%d", DRG.c.pick, DRG.c.giveup);
    SetEnvironmentVariableA(DR_ENV, DRG.c.pick < 0 && DRG.c.giveup < 0 ? NULL : b);
}
static void dr_env_load(void) {
    char b[32];
    DWORD n = GetEnvironmentVariableA(DR_ENV, b, sizeof b);
    int p = -1, g = -1;
    if (n > 0 && n < sizeof b && sscanf(b, "%d,%d", &p, &g) >= 1) {
        DRG.c.pick = p >= 0 && p <= 2 ? p : -1, DRG.c.giveup = g >= 0 && g <= 2 && g != p ? g : -1;
        LOG("[dream] picked %s, gave up %s (kept across the reload)", drc_str(DRG.c.pick), drc_str(DRG.c.giveup));
    }
}
static void dr_done(const char *how) {
    DRG.c.st = DR_OFF;
    dr_env_save();
    LOG("[dream] picked %s, gave up %s (%s)", drc_str(DRG.c.pick), drc_str(DRG.c.giveup), how);
}
// the levels sidecar (sora_totk_levels.h tl_extra_add): LoK sl_sidecar_write's two members / sl_slot_load's read
static void dr_sc_out(FILE *f) {
    fprintf(f, ",\"dream\":\"%s\",\"dream_giveup\":\"%s\"", drc_str(DRG.c.pick), drc_str(DRG.c.giveup));
    LOG("[dream] sidecar members written: \"dream\":\"%s\",\"dream_giveup\":\"%s\"", drc_str(DRG.c.pick), drc_str(DRG.c.giveup));
}
static void dr_sc_in(const char *json, int found, const char *why) {
    int dw = -1, dg = -1;
    if (found && drc_json(json, "dream", &dw)) {
        drc_json(json, "dream_giveup", &dg);
        DRG.c.pick = dw, DRG.c.giveup = dg != dw ? dg : -1;
        DRG.c.st = DR_OFF, DRG.stand_s = 0;   // (a load: a picker that was up closes; it opens again if still no pick)
        dr_env_save();
        LOG("[dream] %s: sidecar: picked %s, gave up %s", why, drc_str(DRG.c.pick), drc_str(DRG.c.giveup));
    } else if (!found && strstr(why, "New Game")) {   // (LoK sl_slot_saved's New Game: forgotten)
        DRG.c.pick = DRG.c.giveup = -1, DRG.c.st = DR_OFF;
        dr_env_save();
        LOG("[dream] %s: New Game: the Dream Weapon forgotten (the picker opens when he stands)", why);
    } else
        LOG("[dream] %s: %s: kept picked %s, gave up %s (LoK)", why, found ? "no dream member" : "no sidecar",
            drc_str(DRG.c.pick), drc_str(DRG.c.giveup));
}

// combo.h pad_tick, right after the latch (outermost filter: before the menu's / the swing's press checks)
static void dr_pad_filter(void) {
    if (DRG.live && DRG.c.st != DR_OFF) {
        uint64_t p = DRG.press_mine && g_pad_ok ? g_pad.pressed : 0;
        if (p) LOG("[dream] press %#llx (st %d cur %d)", (unsigned long long)p, DRG.c.st, DRG.c.cur);
        int st0 = DRG.c.st;
        const char *se;
        bool done = drc_press(&DRG.c, p, sora_totk_world_s(), &se);
        if (se) sora_sfx_event(se, 1);
        if (DRG.c.changed) {
            DRG.c.changed = 0;
            if (DRG.c.st == DR_GOT) LOG("[dream] picked %s", drc_str(DRG.c.pick)), dr_env_save(), DRG.picks++;
        }
        if (DRG.c.st != st0) LOG("[dream] %s -> %s", DR_STATE[st0], DR_STATE[DRG.c.st]);
        if (done) dr_done(DRG.c.gu_on ? "picker" : "picker, no give-up step");
        if (DRG.c.st != DR_OFF && DRG.fn) {   // the panel (every update while up; the exe hides it 100 ms after the last)
            SoraHudDream d = {.on = true};
            drc_panel(&DRG.c, &d.n_text, d.text, &d.n_rows, d.row, &d.cursor);
            DRG.fn(&d);
        }
        // LoK: the picker owns the pad while it is up: no presses, nothing held, no stick (Sora stands)
        g_pad.pressed = g_pad.held = 0, g_pad.lx = g_pad.ly = 0;
    }
    if (g_dr_prev_filter) g_dr_prev_filter();
}
static uint64_t dr_block_extra(void) {
    DRG.blocked = DRG.live && DRG.c.st != DR_OFF;
    return (g_dr_prev_block ? g_dr_prev_block() : 0) | (DRG.blocked ? DR_BLOCK : 0);
}

static void dream_init(void) {
    const char *e;
    if ((e = sora_totk_cfg("TOTK_SORA_DREAM_PICKER")) && *e) DRG.on = *e == '1';
    if (!DRG.on) { LOG("[dream] off (TOTK_SORA_DREAM_PICKER=1 = KH2's Dream Weapon picker at a new game, LoK)"); return; }
    if (!g_combo_on) { DRG.on = 0; LOG("[dream] off: the combo is off (the picker reads the pad through it)"); return; }
    if ((e = sora_totk_cfg("TOTK_SORA_DREAM_AUTO")) && *e) DRG.auto_on = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_DREAM_GU")) && *e) DRG.c.gu_on = *e == '1';
    if ((e = sora_totk_cfg("TOTK_SORA_DREAM_WAIT")) && *e) DRG.wait = atof(e) < 0 ? 0 : atof(e);
    if ((e = sora_totk_cfg("TOTK_SORA_DREAM_RESET")) && *e) DRG.reset = *e == '1';
    if ((e = sora_totk_cfg("TOTK_SORA_DREAM_TEST")) && *e && *e != '0') {
        DRG.test = 1;
        snprintf(DRG.seq, sizeof DRG.seq, "%s", *e == '1' ? DREAM_TEST_SEQ : e);
    }
    DRG.c.btn_a = MG_A, DRG.c.btn_b = MG_B;   // (KH2's Circle / Cross: Y / X with the KH2 layout, A / B without)
    HMODULE exe = GetModuleHandleA(NULL);
    DRG.fn = (void (*)(const SoraHudDream *))(void *)GetProcAddress(exe, "sora_hud_dream");
    DRG.gdt = (int (*)(int, uint32_t, uint32_t *))(void *)GetProcAddress(exe, "sora_totk_gdt_u32");
    DRG.set_life = (int (*)(int32_t))(void *)GetProcAddress(exe, "sora_totk_link_set_life");
    if (DRG.test) DRG.test_press = (void (*)(uint64_t, int))(void *)GetProcAddress(exe, "sora_totk_test_press");
    if ((e = sora_totk_cfg("TOTK_SORA_DREAM_READY")) && *e) DRG.ready_on = *e != '0';
    DRG.ready = (int (*)(void))(void *)GetProcAddress(exe, "sora_hud_dream_ready");
    if (DRG.ready_on && !DRG.ready) {   // (old exe: the exe's own dream_load test, header only)
        const char *p = sora_totk_cfg("TOTK_SORA_DREAM_BIN");
        if (!p || !*p || !strcmp(p, "1")) p = "D:/SoraBotW/data/hud/dream.bin";
        uint32_t h[2] = {0, 0};
        FILE *f = strcmp(p, "0") ? fopen(p, "rb") : NULL;
        DRG.file_ok = f && fread(h, 4, 2, f) == 2 && !memcmp(h, "SKDM", 4) && h[1] == 1 ? 1 : -1;
        if (f) fclose(f);
    }
    LOG("[dream] panel check %s (TOTK_SORA_DREAM_READY, default 1)", !DRG.ready_on ? "OFF: the picker opens without asking the exe"
        : DRG.ready ? "on: sora_hud_dream_ready" : DRG.file_ok > 0 ? "on (old exe: dream.bin file looks right)" : "on (old exe: NO usable dream.bin file: no picker)");
    dr_env_load();
    tl_extra_add("dream", dr_sc_out, dr_sc_in);
    g_dr_prev_filter = g_pad_filter, g_pad_filter = dr_pad_filter;
    g_dr_prev_block = g_combo_block_extra, g_combo_block_extra = dr_block_extra;
    LOG("[dream] ON: KH2's Dream Weapon picker (LoK): auto %d, give-up step %d, wait %.1f s, sora_hud_dream %s, opening gate %s%s%s%s; "
        "the abilities' column follows the pick%s", DRG.auto_on, DRG.c.gu_on, DRG.wait, DRG.fn ? "found" : "NOT in this exe (no picker)",
        DRG.gdt ? "HavePlayedEvent.DmF_OP_Title" : "none (no sora_totk_gdt_u32)", DRG.reset ? "; TEST AID: forget at the first world" : "",
        DRG.test ? (DRG.test_press ? "; TEST AID: test pad presses " : "; TEST AID presses: no sora_totk_test_press ") : "",
        DRG.test ? DRG.seq : "",
#ifndef SORA_TOTK_NO_ABIL
        sora_totk_cfg("TOTK_SORA_DREAM") && *sora_totk_cfg("TOTK_SORA_DREAM") ? " (TOTK_SORA_DREAM's fixed column is not used)" : ""
#else
        " (no abilities in this driver)"
#endif
    );
}
// TotK's opening events over (Q9): read every 2 s of world time until it reads 1 (then kept)
static bool dr_opening(double t) {
    if (DRG.opening) return true;
    if (DRG.gate_at > 0 && t - DRG.gate_at < 2.0 && t >= DRG.gate_at) return false;
    DRG.gate_at = t;
    uint32_t v = 0;
    int got = DRG.gdt ? DRG.gdt(0 /* SORA_GDT_BOOL */, DR_OPENING_HASH, &v) : 0;
    if (!got || v) {
        DRG.opening = true;
        LOG("[dream] TotK's opening events: %s at world %.2f s", got ? "over (HavePlayedEvent.DmF_OP_Title 1)"
                                                                   : "flag not readable: no gate (LoK's rule)", t);
    } else if (!DRG.said_gate) DRG.said_gate = true, LOG("[dream] TotK's opening events not over yet (DmF_OP_Title 0): the picker waits");
    return DRG.opening;
}
// every update in the world, BEFORE the free-play block (combo_tick runs the filter inside it). live = free play, Sora
// drawn, no KH2 menu; ground_idle = Sora idle on the ground; life = Link's (-1 unknown); t = the world clock.
static void dream_pre(bool live, bool ground_idle, int life, double t) {
    if (!DRG.on) return;
    double dt = DRG.last_t > 0 && t > DRG.last_t && t - DRG.last_t < 0.25 ? t - DRG.last_t : 0;
    DRG.last_t = t;
    DRG.press_mine = DRG.blocked && live;   // (the reads since the last update ran under the picker's block)
    DRG.live = live;
    if (!live) { DRG.blocked = false; DRG.stand_s = 0; return; }
    bool world_ok = TL.first_world_done || !TL.on;   // (the slot's sidecar first: LoK's loader before DREAM_WAIT)
    if (DRG.reset && !DRG.reset_done && world_ok) {
        DRG.reset_done = true, DRG.c.pick = DRG.c.giveup = -1, DRG.c.st = DR_OFF;
        dr_env_save();
        LOG("[dream] TEST AID TOTK_SORA_DREAM_RESET: the Dream Weapon forgotten at the first world");
    }
    if (DRG.c.st == DR_OFF) {
        DRG.stand_s = ground_idle && life > 0 ? DRG.stand_s + dt : 0;
        if (!(DRG.auto_on && DRG.c.pick < 0 && world_ok && DRG.stand_s >= DRG.wait && dr_opening(t))) return;
        if (!DRG.fn) {
            if (!DRG.said_exe) DRG.said_exe = true, LOG("[dream] the picker needs sora_hud_dream (not in this exe): waiting");
            return;
        }
        if (!drc_panel_ok(DRG.ready_on, DRG.ready ? DRG.ready() : -2, DRG.file_ok)) {   // (s321 zipfix: no panel = no picker)
            if (!DRG.said_ready) DRG.said_ready = true, LOG("[dream] no picker: the exe cannot draw its panel (dream.bin / cmd.bin / hud.bin not loaded)");
            return;
        }
        DRG.life0 = life, DRG.open_at = t, DRG.test_at = t + 1.5, DRG.test_i = 0, DRG.opens++;
        drc_open(&DRG.c);
        DRG.press_mine = false;   // (this update's reads were not under the block yet: TotK's)
        sora_sfx_event("page", 1);
        LOG("[dream] picker open at world %.2f s (life %d, stood %.1f s)", t, life, DRG.stand_s);
        return;
    }
    if (DRG.ready && !drc_panel_ok(DRG.ready_on, DRG.ready(), 0)) {   // (s321 zipfix: the exe's first draw found no panel: close)
        DRG.c.st = DR_OFF, DRG.said_ready = true;
        LOG("[dream] picker closed: the exe cannot draw its panel (dream.bin / cmd.bin / hud.bin not loaded); no pick");
        return;
    }
    // kept alive while it is up (LoK: a drop is healed back to the life at opening)
    if (life > DRG.life0) DRG.life0 = life;
    else if (life > 0 && life < DRG.life0 && DRG.set_life) {
        DRG.set_life(DRG.life0), DRG.heals++;
        LOG("[dream] hit while the picker is up: life %d -> %d", life, DRG.life0);
    }
    if (DRG.test && DRG.test_press && t >= DRG.test_at && DRG.seq[DRG.test_i]) {   // (TEST AID, never for players)
        char k = DRG.seq[DRG.test_i++];
        uint64_t m = k == 'A' ? DRG.c.btn_a : k == 'B' ? DRG.c.btn_b : k == 'U' ? DREAM_BTN_UP : DREAM_BTN_DOWN;
        DRG.test_press(m, 4), DRG.test_at = t + 0.7;
        LOG("[dream] TEST AID: test pad %s (%#llx)", k == 'A' ? "A (Circle)" : k == 'B' ? "B (Cross)" : k == 'U' ? "Up" : "Down",
            (unsigned long long)m);
    }
}
// before abt_tick: the level abilities' column = the pick (LoK sl_dream); one line when it changes
static void dream_col(void) {
    if (!DRG.on) return;
    int col = drc_col(DRG.c.pick);
#ifndef SORA_TOTK_NO_ABIL
    ABT.dream = col;
#endif
    int seen = DRG.c.pick * 4 + DRG.c.giveup;
    if (seen != DRG.col_seen) {
        bool first = DRG.col_seen == -99;
        DRG.col_seen = seen;
        LOG("[dream] Dream Weapon %s%s (give up %s): the level abilities' column %d (%s)", first ? "" : "-> ", DREAM_NAME[col],
            drc_str(DRG.c.giveup), col, DRG.c.pick < 0 ? "no pick yet = sword's, LoK" : "the pick");
    }
}
static void dream_unload(void) {
    if (!DRG.on) return;
    dr_env_save();
    LOG("[dream] unload: opened %u, picks %u, heals %u; picked %s, gave up %s", DRG.opens, DRG.picks, DRG.heals,
        drc_str(DRG.c.pick), drc_str(DRG.c.giveup));
}
#endif   // SORA_DREAM_HOST
