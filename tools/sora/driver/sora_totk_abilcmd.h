// Sora in TotK (Tears of the Keyblade), s320 abilcmd: Link's TotK abilities in KH2's command menu, the way Legend of
// Kairi put Link's runes there (user s320: "we will do what legend of kairi does where we add links abilities into the
// command menu so lets have L = KH2 shortcuts"). Included once by sora_totk.c after sora_totk_camp.h (it uses magic's
// command menu M + its hooks, the combo's verb_busy, camp's KH2 font). Game thread only.
//
// Ported from Sora in BotW, D:/SoraBotW/src/sw-a41 runtime/sora_slate.h (LoK's Slate row, plan
// docs/plans/2026-11-01-sheikah-slate-runes.md): the row on the top page's Items slot (SK_TOP_SLOT 2, its "Items" label
// kept as LoK's placeholder), A / Right on it or d-pad Left on any top row (slateleft) opens the page (LoK's Drive / Slate
// look: no title, KH2 sys-font names as LoK's sub_text_rows, sora_meals.h), one row per ability the save has
// unlocked (sk_unlocked: IsGet flags), A picks (sk_request: choose the ability in the game first, then one L tap once the
// game took it, slaterune), the A that picked stays Sora's until it is let go (slate_eat_a: here runtime/sora_input_win.c's
// held-on block does it), B / Left back to the row it was opened from. Not ported: Slate mode's Link-pad latch (LoK's
// st = LINK_OTHER: here Link always keeps his own update; the menu and the combo only rest, below), slatekeep (bombs).
//
// TotK (runtime/sora_ability.h: offsets, VERIFIED / GUESS): the abilities are Ultrahand, Fuse, Ascend, Recall, Autobuild
// and the Purah Pad camera (the ability wheel's six). A row shows only when its item flag IsGet.Obj_<item> reads 1 (GUESS:
// the wheel's own rule; a flag GameData does not have = shown, logged). Picking one writes the SpecialPower component's
// requested field (+0x68, GUESS: weeping's mRequestedSpecialPower; TOTK_SORA_ABILCMD_SET=cur|both writes the current
// field +0x6c too), waits until the current field (+0x6c, the one TotK's L uses) has it (at most TOTK_SORA_ABILCMD_WAIT
// updates), then injects one L tap (sora_totk_inject, TOTK_SORA_ABILCMD_TAP reads): TotK's own "L = use the selected
// ability". While an ability is in use (its object +0xc == 1, or verb 61 UseSpecialPower in AS slot 1, or for
// TOTK_SORA_ABILCMD_START updates after the tap) the combo's verb_busy says busy: the command menu, the L shortcut page,
// the combo's Y and the Guard rest, so every button (A grab, B cancel, the d-pad's rotate, L, X, Y) is TotK's.
// (s322 abilpick) The pick = select AND use (user s322, as LoK's Slate row used a rune). ROOT CAUSE of "always the last
// used one" (user s322 userplayall.log), MEASURED s322 (sb/s322/abilpick runs d2-d4, tk_dl_para): TotK puts the
// GameData Enum PlayerStatus.CurrentSpecialPower (murmur3 0xf6e7eacd; values = murmur3 of the SpecialPowerType names)
// back into the component every update: +0x68 / +0x6c take the pick for ONE update, then both read the GameData value
// again, with or without our L tap (d4: tap held back 60 updates, reverted at the second update). So the pick also writes
// that GameData value (the record TotK's own wheel keeps, LoK's slaterune wrote BotW's PlayerEquipItemType the same way):
// TOTK_SORA_ABILCMD_GD=1 (default; 0 = only +0x68, the s320 behaviour). VERIFIED d3: Ultrahand, Fuse, Ascend, Recall
// each picked -> that ability's object in use (+0xc bit 1 / 2 / 3 / 4). The entry's +0x20 word (the value the save loaded,
// GUESS) is not touched. TotK's own select function was not found (not needed: the GameData value is what it follows).
// (s322 abilpick) While an ability is in use (the game's word, ac_in_use) g_mimic_power tells sora_totk_mimic.h: Sora
// takes Link's pose for the whole use (LoK: Slate mode = the puppet).
//
// Settings (sora_totk_cfg: env, else totk.ini without TOTK_): TOTK_SORA_ABILCMD=0 (default 1 = ON; 0 = OFF: Items greyed, no
// reads, exactly the driver before it), TOTK_SORA_ABILCMD_FORCE=1 (every row shown, flags ignored),
// TOTK_SORA_ABILCMD_ITEMS=1 (s320 items: the page ALSO opens from the Items slot, the first s320 entry; default 0 = d-pad
// Left only, as Legend of Kairi shipped it: its Items slot was the meals page, sora_meals.h meal_owns_items, and the
// Slate page sat on d-pad Left, sora_slate.h slateleft; Tears' Items slot is the cooked dishes page now,
// sora_totk_items.h, whose hook passes d-pad Left on to this page), TOTK_SORA_ABILCMD_LEFT=0
// (d-pad Left does not open the page), TOTK_SORA_ABILCMD_SET=req|cur|both, TOTK_SORA_ABILCMD_WAIT=<updates> (20),
// TOTK_SORA_ABILCMD_TAP=<reads> (4), TOTK_SORA_ABILCMD_START=<updates> (45), TOTK_SORA_ABILCMD_V61=0 (slot 1's verb 61
// does not count as in use), TOTK_SORA_ABILCMD_LOG=0 (no per-change state lines), TOTK_SORA_ABILCMD_GD=0 (s322: the pick
// does not write GameData CurrentSpecialPower: TotK undoes it, the s320 bug), TOTK_SORA_ABILCMD_TAPAFTER=<updates> (s322
// TEST AID, default 0: the L tap no sooner than that after the pick; d4 used 60).
// Needs magic (TOTK_SORA_MAGIC, its command menu) and the exe's sora_totk_ability / sora_totk_ability_select /
// sora_hud_menu_text / sora_totk_inject (looked up by name: an older exe = off, logged).
//
// Host test: tools/sora/hosttest/sora_abilcmd_test.c (SORA_AB_HOST: the pure part, no game calls).
#pragma once
// (s325 tcoop05c) the co-op duel's "Duel" text over page 2's slot 2 while a one-row text page leaves it in view (LoK s289 duelmenu,
// sora_meals.h sub_text_rows -> dum_top_text; sora_totk_netfx.h -> sora_totk_netduelmenu.h). Single player: nothing added
#ifndef DUM_TOP_TEXT
#define DUM_TOP_TEXT(q, n, cap, ns) (n)
#endif
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#ifndef SORA_ABIL_API
#define SORA_ABIL_API   // (the exe's prototypes are not used: the driver binds them by name, AcX below)
#endif
#include "../../../runtime/sora_ability.h"

// ---- the rows (the ability wheel's order)
#define AC_N 6
static const struct { int type; const char *name; } AC_ROWS[AC_N] = {
    {SORA_AB_ULTRAHAND, "Ultrahand"}, {SORA_AB_FUSE, "Fuse"}, {SORA_AB_ASCEND, "Ascend"},
    {SORA_AB_RECALL, "Recall"}, {SORA_AB_AUTOBUILD, "Autobuild"}, {SORA_AB_CAMERA, "Camera"}};
#define AC_TOP_SLOT 2   // the top page slot (Items), LoK SK_TOP_SLOT
#define AC_SUB 2        // M.sub of the page (magic's Magic page is 1); the exe draws sub 2 without a title

static int g_ac_on = 1, g_ac_force = 0, g_ac_items = 0, g_ac_left = 1, g_ac_how = 1, g_ac_wait = 20, g_ac_tap = 4, g_ac_start = 45, g_ac_v61 = 1;
static int g_ac_tapafter = 0;   // (s322 abilpick TEST: the L tap no sooner than this many updates after the pick)

// the page (LoK sk_* state)
static struct {
    int rows[AC_N], n;   // the shown rows (AC_ROWS indexes), unlocked only
    bool via_left;       // opened by d-pad Left (sk_via_left): back = the row it was opened on (ret)
    int ret;
    int pick;            // a row's ability type picked this update (0 none): the glue chooses it in the game
    bool blocked;        // no new pick (an ability being started / in use, TotK says no ability now)
} ACP;

// rows from the game's flags: shown = unlocked (bit set), or its flag unknown (not in GameData), or forced
static int ac_rows_from(uint32_t unlocked, uint32_t known, bool force, int *rows) {
    int n = 0;
    for (int i = 0; i < AC_N; i++) {
        uint32_t b = 1u << AC_ROWS[i].type;
        if (force || (unlocked & b) || !(known & b)) rows[n++] = i;
    }
    return n;
}
static int ac_top_state(void) { return g_ac_on && ACP.n > 0 && !ACP.blocked ? 0 : 5; }
// (s320 items) the page sits on the Items slot only with TOTK_SORA_ABILCMD_ITEMS=1; else d-pad Left alone opens it (LoK)
static bool ac_on_items(void) { return g_ac_on && g_ac_items; }

// magic menu_tick, top page: A / Right on the Items slot (left = false: only with TOTK_SORA_ABILCMD_ITEMS=1), d-pad Left on
// any row (left = true)
static bool ac_items_open(bool left) {
    if (!g_ac_on || (left && !g_ac_left) || (!left && !ac_on_items()) || ac_top_state() != 0) return false;   // (greyed: magic's error path / nothing)
    ACP.via_left = left, ACP.ret = left ? M.cursor : AC_TOP_SLOT;
    M.sub = AC_SUB, M.sub_cursor = 0, MG_SFX("submenu");
    MG_LOG("abilcmd: menu: page open (%s, %d abilities)", left ? "d-pad Left" : "Items", ACP.n);
    return true;
}
// magic menu_tick, M.sub == AC_SUB (LoK sk_menu_tick): Up / Down, B / Left back, A picks
static void ac_sub_tick(uint64_t *press) {
    if (!g_ac_on || ACP.n <= 0) { M.sub = -1, M.cursor = ACP.via_left ? ACP.ret : AC_TOP_SLOT, ACP.via_left = false; return; }
    if (M.sub_cursor < 0 || M.sub_cursor >= ACP.n) M.sub_cursor = 0;
    if (*press & MG_UP) M.sub_cursor = (M.sub_cursor + ACP.n - 1) % ACP.n, MG_SFX("cursor");
    if (*press & MG_DOWN) M.sub_cursor = (M.sub_cursor + 1) % ACP.n, MG_SFX("cursor");
    if (*press & (MG_B | MG_LEFT)) {
        *press &= ~MG_B;
        M.sub = -1, M.cursor = ACP.via_left ? ACP.ret : AC_TOP_SLOT, ACP.via_left = false;
        MG_SFX("cancel"), MG_LOG("abilcmd: menu: page closed");
    } else if (*press & MG_A) {
        *press &= ~MG_A;
        const int r = ACP.rows[M.sub_cursor];
        if (ACP.blocked || M.dead > 0) { MG_SFX("error"); MG_LOG("abilcmd: menu: %s refused (an ability is busy)", AC_ROWS[r].name); return; }
        ACP.pick = AC_ROWS[r].type;
        // the menu closes with the cursor on Attack (magic menu_executed): A is TotK's again for the ability (grab, use)
        M.sub = -1, M.cursor = 0, ACP.via_left = false;
        MG_SFX("submenu"), MG_LOG("abilcmd: menu: %s picked", AC_ROWS[r].name);
    }
}

// (s322 abilpick) GameData PlayerStatus.CurrentSpecialPower (Enum, murmur3 of its name 0xf6e7eacd; its values = murmur3 of
// the SpecialPowerType names, GameDataList): read for the state line, written with the pick (TOTK_SORA_ABILCMD_GD)
#define AC_GD_HASH 0xf6e7eacdu
static const uint32_t AC_GD_VAL[SORA_AB_TYPES] = {3069107721u /* None */, 3351623274u /* UltraHand */, 1539898299u /* OneTouchBond */,
    3998349380u /* CeilingClipper */, 2583291556u /* ReverseRecorder */, 2217905382u /* AutoBuilder */, 911336024u /* SheikahCamera */,
    1142698207u /* Map */, 4238714961u /* Amiibo */};
static int ac_gd_type(uint32_t v) {
    for (int t = 0; t < SORA_AB_TYPES; t++)
        if (AC_GD_VAL[t] == v) return t;
    return -1;
}
// ---- starting an ability (LoK sk_request / sk_tick's slaterune wait + L tap), then watching it
enum { AC_IDLE, AC_WAIT, AC_TAPPED, AC_USE };
static const char *const AC_PHASE[4] = {"idle", "wait", "tapped", "in use"};
typedef struct {
    int phase, want, age, quiet;
    unsigned picks, taps, starts, nostart, ends, timeouts;
} AcRun;
#define AC_END_QUIET 10   // updates without the ability in use before its use counts as ended (GUESS)

// in use now (the game's word): any ability object's +0xc, or verb 61 in AS slot 1 (TOTK_SORA_ABILCMD_V61)
static bool ac_in_use(const SoraTotkAbility *st, bool st_ok) {
    return st_ok && (st->in_use != 0 || (g_ac_v61 && st->verb[1] == 61));
}
// a pick was written to the game: wait for it (the tap goes once the current field has it, or after `wait` updates)
static void ac_start(AcRun *r, int type) { r->phase = AC_WAIT, r->want = type, r->age = 0, r->quiet = 0, r->picks++; }
// one update after the read; returns 1 when the L tap is to be sent now. *ev = what changed (a log line's words) or NULL
static int ac_step(AcRun *r, const SoraTotkAbility *st, bool st_ok, const char **ev) {
    *ev = NULL;
    bool use = ac_in_use(st, st_ok);
    r->age++;
    switch (r->phase) {
    case AC_WAIT:
        if (((st_ok && st->current == r->want) && r->age >= g_ac_tapafter) || r->age >= g_ac_wait + g_ac_tapafter) {
            *ev = st_ok && st->current == r->want ? "the game took the choice: L tap" : "the choice NOT taken in time: L tap anyway";
            if (!(st_ok && st->current == r->want)) r->timeouts++;
            r->phase = AC_TAPPED, r->age = 0, r->taps++;
            return 1;
        }
        return 0;
    case AC_TAPPED:
        if (use) { r->phase = AC_USE, r->quiet = 0, r->starts++, *ev = "in use (started)"; return 0; }
        if (r->age >= g_ac_start) r->phase = AC_IDLE, r->nostart++, *ev = "no use seen after the tap";
        return 0;
    case AC_USE:
        r->quiet = use ? 0 : r->quiet + 1;
        if (r->quiet >= AC_END_QUIET) r->phase = AC_IDLE, r->ends++, *ev = "ended";
        return 0;
    default:   // idle: the player's own use (TotK's wheel with TOTK_SORA_MAGIC_L=0) is watched too
        if (use) r->phase = AC_USE, r->quiet = 0, *ev = "in use (not from the menu)";
        return 0;
    }
}
// Link busy with an ability: the menu, the shortcut page, Y and the Guard rest (verb_busy)
static bool ac_busy(const AcRun *r, const SoraTotkAbility *st, bool st_ok) {
    return r->phase == AC_TAPPED || r->phase == AC_USE || ac_in_use(st, st_ok);
}

#ifndef SORA_AB_HOST
// =====================================================================================================================
// The game glue
#ifdef SORA_TOTK_NO_CAMP
static void abilcmd_init(void) { LOG("abilcmd: not in this driver (no camp font: a Sora in BotW tree without the s320 camp hooks)"); }
static void abilcmd_pre(double t) { (void)t; }
static void abilcmd_rest(void) {}
#else
static struct {
    int (*get)(SoraTotkAbility *);
    int (*sel)(int, int);
    void (*text)(const TcQuad *, int);
    void (*inject)(uint64_t, int);
} AcX;
static int g_ac_log = 1;
static int g_ac_gd = 1;   // (s322 abilpick: default ON, VERIFIED d3)
static struct {
    uint64_t (*gdm)(void);
    int (*rd)(uint64_t, void *, uint32_t);
    int (*wr)(uint64_t, const void *, uint32_t);
    int (*u32)(int, uint32_t, uint32_t *);
} AcG;
// the GameData Enum static table entry of `hash` (runtime/sora_ability_win.c GD_TABS[ENUM]: T 0x250, count T+0, entries
// [T+8] x 0x38, map [T+0x10] of size T+0x1c, linear probe from hash % size), its address; 0 = not found
static uint64_t ac_gd_entry(uint32_t hash) {
    if (!AcG.gdm || !AcG.rd) return 0;
    uint64_t g = AcG.gdm();
    struct { uint32_t cnt, pad; uint64_t ent, map; uint32_t x, n; } T;
    if (!g || !AcG.rd(g + 0x250, &T, sizeof T) || !T.ent || !T.map || !T.n || T.n > (1u << 24) || !T.cnt) return 0;
    uint32_t start = hash % T.n, i = start;
    for (int k = 0; k < 4096; k++) {
        uint32_t kv[2];
        if (!AcG.rd(T.map + 8ull * i, kv, 8)) return 0;
        if (kv[0] == hash) return kv[1] < T.cnt ? T.ent + (uint64_t)kv[1] * 0x38 : 0;
        if (!kv[0]) return 0;
        i = i + 1 < T.n ? i + 1 : 0;
        if (i == start) return 0;
    }
    return 0;
}
static int ac_gd_now(void) {
    uint32_t v = 0;
    return AcG.u32 && AcG.u32(SORA_GDT_ENUM, AC_GD_HASH, &v) ? ac_gd_type(v) : -2;
}
static AcRun ACR;
static int g_ac_gd_seen = -2, g_ac_gd_said = -2;   // (s322 abilpick) CurrentSpecialPower's type this update / at the last state line
static SoraTotkAbility g_ac_st, g_ac_said;
static bool g_ac_st_ok, g_ac_said_ok, g_ac_text_shown, g_ac_flags_said;
static CampSeq g_ac_seq;
static uint8_t *g_ac_seq_buf;
static SoraHudQuad g_ac_lok[256];
static TcQuad g_ac_q[256];

static void ac_page(SoraHudPage *pg);

static void ac_state_log(double t, const char *why) {
    const SoraTotkAbility *s = &g_ac_st;
    LOG("abilcmd: state%s%s at world %.2f s: current %d requested %d gamedata %d in use %#x verbs %d %d %d %d %d; phase %s (want %d)", why ? " " : "",
        why ? why : "", t, s->current, s->requested, g_ac_gd_seen, s->in_use, s->verb[0], s->verb[1], s->verb[2], s->verb[3], s->verb[4],
        AC_PHASE[ACR.phase], ACR.want);
}

static void abilcmd_init(void) {
    const char *e;
    if ((e = sora_totk_cfg("TOTK_SORA_ABILCMD")) && *e) g_ac_on = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_ABILCMD_FORCE")) && *e) g_ac_force = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_ABILCMD_ITEMS")) && *e) g_ac_items = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_ABILCMD_LEFT")) && *e) g_ac_left = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_ABILCMD_SET")) && *e) g_ac_how = !strcmp(e, "cur") ? 2 : !strcmp(e, "both") ? 3 : 1;
    if ((e = sora_totk_cfg("TOTK_SORA_ABILCMD_WAIT")) && *e) g_ac_wait = atoi(e);
    if ((e = sora_totk_cfg("TOTK_SORA_ABILCMD_TAP")) && *e) g_ac_tap = atoi(e);
    if ((e = sora_totk_cfg("TOTK_SORA_ABILCMD_START")) && *e) g_ac_start = atoi(e);
    if ((e = sora_totk_cfg("TOTK_SORA_ABILCMD_V61")) && *e) g_ac_v61 = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_ABILCMD_LOG")) && *e) g_ac_log = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_ABILCMD_GD")) && *e) g_ac_gd = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_ABILCMD_TAPAFTER")) && *e) g_ac_tapafter = atoi(e);
    if (g_ac_wait < 1) g_ac_wait = 1;
    if (g_ac_tap < 1) g_ac_tap = 1;
    if (g_ac_start < 1) g_ac_start = 1;
    if (!g_ac_on) { LOG("abilcmd off (TOTK_SORA_ABILCMD=1 = Link's TotK abilities on the command menu's d-pad Left page)"); return; }
    if (!g_mg_on) { LOG("abilcmd: off (magic is off: no command menu)"); g_ac_on = 0; return; }
    HMODULE exe = GetModuleHandleA(NULL);
    AcX.get = (int (*)(SoraTotkAbility *))(void *)GetProcAddress(exe, "sora_totk_ability");
    AcX.sel = (int (*)(int, int))(void *)GetProcAddress(exe, "sora_totk_ability_select");
    AcX.text = (void (*)(const TcQuad *, int))(void *)GetProcAddress(exe, "sora_hud_menu_text");
    AcX.inject = (void (*)(uint64_t, int))(void *)GetProcAddress(exe, "sora_totk_inject");
    AcG.gdm = (uint64_t (*)(void))(void *)GetProcAddress(exe, "sora_totk_gdm");
    AcG.rd = (int (*)(uint64_t, void *, uint32_t))(void *)GetProcAddress(exe, "sora_totk_mem_read");
    AcG.wr = (int (*)(uint64_t, const void *, uint32_t))(void *)GetProcAddress(exe, "sora_totk_mem_write");
    AcG.u32 = (int (*)(int, uint32_t, uint32_t *))(void *)GetProcAddress(exe, "sora_totk_gdt_u32");
    if (!AcX.get || !AcX.sel || !AcX.text || !AcX.inject || !MGX.page) {
        LOG("abilcmd: off: the exe lacks %s%s%s%s%s", AcX.get ? "" : "sora_totk_ability ", AcX.sel ? "" : "sora_totk_ability_select ",
            AcX.text ? "" : "sora_hud_menu_text ", AcX.inject ? "" : "sora_totk_inject ", MGX.page ? "" : "sora_hud_menu_page");
        g_ac_on = 0;
        return;
    }
    char path[400];
    e = sora_totk_cfg("TOTK_SORA_CAMPSEQ");
    snprintf(path, sizeof path, "%s", e && *e ? e : "D:/SoraBotW/data/hud/camp_seq.bin");
    FILE *f = fopen(path, "rb");
    long n = 0;
    if (f) fseek(f, 0, SEEK_END), n = ftell(f), fseek(f, 0, SEEK_SET);
    g_ac_seq_buf = f && n > 0 ? malloc((size_t)n) : NULL;
    bool ok = g_ac_seq_buf && fread(g_ac_seq_buf, 1, (size_t)n, f) == (size_t)n && cs_load(&g_ac_seq, g_ac_seq_buf, (size_t)n);
    if (f) fclose(f);
    if (!ok) { free(g_ac_seq_buf), g_ac_seq_buf = NULL; LOG("abilcmd: off: %s missing or bad (the KH2 font for the names)", path); g_ac_on = 0; return; }
    g_mg_items_open = ac_items_open, g_mg_sub_tick = ac_sub_tick, g_mg_page_hook = ac_page;
    LOG("abilcmd: pick writes GameData CurrentSpecialPower %s (TOTK_SORA_ABILCMD_GD); sora_totk_gdm / mem_read / mem_write / gdt_u32 %s%s",
        g_ac_gd ? "ON" : "OFF (only +0x68: TotK undoes it next update)", AcG.gdm && AcG.rd && AcG.wr ? "found" : "MISSING (no GameData write)",
        AcG.u32 ? "" : " (no gdt_u32: gamedata -2 in the state lines)");
    if (g_ac_tapafter) LOG("abilcmd: TEST AID TOTK_SORA_ABILCMD_TAPAFTER=%d: the L tap no sooner than %d updates after a pick", g_ac_tapafter, g_ac_tapafter);
    LOG("abilcmd ON: Link's abilities on d-pad Left%s%s, choose %s, L tap %d reads after <= %d updates, use watch %d updates%s%s",
        g_ac_left ? "" : " (OFF: TOTK_SORA_ABILCMD_LEFT=0)", g_ac_items ? " + the Items slot (TOTK_SORA_ABILCMD_ITEMS=1, while TOTK_SORA_ITEMS is off)" : "", g_ac_how == 1 ? "requested +0x68" : g_ac_how == 2 ? "current +0x6c" : "both",
        g_ac_tap, g_ac_wait, g_ac_start, g_ac_v61 ? ", slot 1 verb 61 = in use" : "", g_ac_force ? "; FORCE: every row" : "");
}

// before magic_pre (free play, Sora drawn): the read, the pick, the tap, the busy flag for this update's verb_busy
static void abilcmd_pre(double t) {
    if (!g_ac_on) return;
    memset(&g_ac_st, 0, sizeof g_ac_st);
    g_ac_st.size = sizeof g_ac_st;
    g_ac_st_ok = AcX.get(&g_ac_st) == 1;
    ACP.n = ac_rows_from(g_ac_st.unlocked, g_ac_st.known, g_ac_force, ACP.rows);
    if (!g_ac_flags_said && g_ac_st_ok) {
        g_ac_flags_said = true;
        char b[200];
        int k = 0;
        for (int i = 0; i < AC_N; i++) {
            uint32_t bit = 1u << AC_ROWS[i].type;
            k += snprintf(b + k, sizeof b - (size_t)k, "%s%s %s", i ? ", " : "", AC_ROWS[i].name,
                          !(g_ac_st.known & bit) ? "flag NOT FOUND (shown)" : g_ac_st.unlocked & bit ? "1" : "0");
        }
        LOG("abilcmd: unlock flags (IsGet.Obj_*): %s; IsForceDisableUseSpecialPower %d; %d rows", b, g_ac_st.force_off, ACP.n);
    }
    if (ACP.pick) {
        int type = ACP.pick, rc = AcX.sel(type, g_ac_how);
        ACP.pick = 0;
        LOG("abilcmd: pick %d (%s): current %d requested %d -> select rc %d, world %.2f s", type, AC_ROWS[type - 1].name,
            g_ac_st.current, g_ac_st.requested, rc, t);
        if (g_ac_gd) {   // (s322 abilpick) TotK's own record of the wheel's choice too
            uint64_t e = ac_gd_entry(AC_GD_HASH);
            uint8_t raw[0x38];
            int r = e && AcG.rd(e, raw, sizeof raw);
            uint32_t v = AC_GD_VAL[type];
            int w = r && AcG.wr && AcG.wr(e + 0x1c, &v, 4);
            LOG("abilcmd: gamedata CurrentSpecialPower entry %#llx: %s; was %d -> %s", (unsigned long long)e, r ? "read" : "NOT read",
                r ? ac_gd_type(*(uint32_t *)(raw + 0x1c)) : -2, w ? "written" : "NOT written");
            static bool dumped;
            if (r && !dumped) {
                dumped = true;
                char hx[0x38 * 3 + 1];
                for (int i = 0; i < 0x38; i++) snprintf(hx + i * 3, 4, "%02x ", raw[i]);
                LOG("abilcmd: gamedata entry bytes: %s", hx);
            }
        }
        if (rc == 1) ac_start(&ACR, type);
        else MG_SFX("error");
    }
    const char *ev;
    if (ac_step(&ACR, &g_ac_st, g_ac_st_ok, &ev)) AcX.inject(MG_L, g_ac_tap);
    g_ac_gd_seen = ac_gd_now();
    bool ch = g_ac_gd_seen != g_ac_gd_said || g_ac_st_ok != g_ac_said_ok || g_ac_st.current != g_ac_said.current || g_ac_st.requested != g_ac_said.requested ||
              g_ac_st.in_use != g_ac_said.in_use || memcmp(g_ac_st.verb, g_ac_said.verb, sizeof g_ac_st.verb);
    if (ev || (ch && g_ac_log)) ac_state_log(t, ev);
    g_ac_said = g_ac_st, g_ac_said_ok = g_ac_st_ok, g_ac_gd_said = g_ac_gd_seen;
    g_verb_busy_extra = ac_busy(&ACR, &g_ac_st, g_ac_st_ok);
    g_mimic_power = ac_in_use(&g_ac_st, g_ac_st_ok);   // (s322 abilpick: Sora in Link's pose for the whole use, sora_totk_mimic.h)
    ACP.blocked = g_verb_busy_extra || ACR.phase != AC_IDLE || g_ac_st.force_off == 1;
    // (s328 holdfix, sora_totk_mimic.h mimic_slot_verb) Link's slot-1 verb for the mimic; TotK's hold there = Link busy (LoK
    // holdinv: LINK_OTHER, no swing / menu, his pad), only with TOTK_SORA_MIMIC_HOLD (off = as before: the line above alone)
    g_mimic_verb1 = g_ac_st_ok ? g_ac_st.verb[1] : -1;
    if (g_mimic_hold > 0 && mimic_hold_verb(g_mimic_verb1)) g_verb_busy_extra = true;
}
// a rest (event, load, Sora not drawn): no busy flag, no page text; an ability start being watched is dropped
static void abilcmd_rest(void) {
    if (!g_ac_on) return;
    if (ACR.phase != AC_IDLE) LOG("abilcmd: %s dropped (a rest: event / load / Sora not drawn)", AC_PHASE[ACR.phase]);
    ACR.phase = AC_IDLE, ACP.pick = 0, g_verb_busy_extra = false, g_mimic_power = false, g_mimic_verb1 = -1;
    if (M.sub == AC_SUB) M.sub = -1, M.cursor = 0, ACP.via_left = false;
}

// magic_hud's hook: the Items slot's state; the page with its names (camp's KH2 font, LoK sub_text_rows)
static void ac_page(SoraHudPage *pg) {
    if (!g_ac_on) return;
    if (ac_on_items()) pg->top_state[AC_TOP_SLOT] = (uint8_t)ac_top_state();   // (s320 items: else the Items slot is not this page's)
    int n = 0;
    if (M.sub == AC_SUB && ACP.n > 0) {
        int ns = ACP.n > 8 ? 8 : ACP.n;
        pg->sub = AC_SUB, pg->n_sub = ns;
        CsOut o = {g_ac_lok, 0, 256};
        for (int i = 0; i < ns; i++) {
            pg->sub_label[i] = 255, pg->sub_state[i] = 0;
            const char *name = AC_ROWS[ACP.rows[i]].name;
            uint8_t msg[32];
            int len = 0;
            for (int c = 0; name[c] && len < 31; c++) {
                uint8_t b = name[c] == ' ' ? 0x01 : cs_ascii(&g_ac_seq, name[c]);
                if (b) msg[len++] = b;
            }
            bool sel = i == M.sub_cursor;
            float y = 410.0f - 22.0f * (float)ns + 22.0f * (float)i, x = 28.0f + 16.0f + (sel ? 8.0f : 0.0f) + 10.0f;
            int q0 = o.n;
            static const float W[4] = {1, 1, 1, 1};
            cs_text(&g_ac_seq, &o, msg, len, x, y - 12.0f, 0.8f, W, NULL, NULL);
            uint32_t col = sel ? 0x80E6E6E6u : 0x80B4B4B4u;   // KH2's selected / plain row text (sora_hud.c SEL_ST / COL_ST 0)
            for (int q = q0; q < o.n; q++)
                for (int c = 0; c < 4; c++) g_ac_lok[q].col[c] = col;
        }
        o.n = DUM_TOP_TEXT(g_ac_lok, o.n, 256, ns);   // (s325 tcoop05c, LoK sub_text_rows' dum_top_text: page 2's "Duel" while one row leaves slot 2 in view)
        n = o.n;
        for (int i = 0; i < n; i++) tc_quad_from_lok(&g_ac_q[i], &g_ac_lok[i]);
    }
    if (n > 0) AcX.text(g_ac_q, n), g_ac_text_shown = true;
    else if (g_ac_text_shown) AcX.text(NULL, 0), g_ac_text_shown = false;
}
#endif
#endif
