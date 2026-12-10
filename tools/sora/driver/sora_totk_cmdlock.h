// Sora in TotK (Tears of the Keyblade), s328 lwtears2: KH2's command groups ("command lock") on Sora's command menu. A port of Legend
// of Kairi's runtime/sora_cmdlock.h (sw-a41 s327 lwlock), its sora.c call sites -> Tears' menu (sora_totk_magic.h M + menu_tick in the
// pad filter, the pages of abilcmd / items / drive / limit / plimit / summon through magic's hooks). Today only Lingering Will's lock
// sets a group (LoK sora_boss_lw5.h, glue sora_totk_lw5.h, key TOTK_SORA_LWLOCK, default 0): cl_install runs only with that key, so
// with it 0 no hook here is in the chains (menu, presses and HUD exactly as before); with it 1 and no lock held, cl_mask() is 0 and
// every hook here passes straight through.
//
// KH2 (VERIFIED in LoK s327 lwlock, KH2 FM exe by Ghidra headless; LoK sora_cmdlock.h has the addresses): command_disable_group(g) =
// mask |= 1 << g, command_enable_group(0) = mask 0; an entry whose cmd row's group byte (03system.bin cmd +0x2E) has its bit set is
// state 5 (greyed, can't run). GROUP 1 = Attack (cmd 1) + every party Limit (Execute 81); GROUP 2 = Magic (2), Items (3), every
// spell and Limit Form's limits (Execute 707); GROUP 0 (never locked): Drive, Revert, the forms, Summon, the "Limit" pages
// themselves, the Slate / abilities, Duel.
// LoK -> Tears mapping (as LoK's): group 1 = the Attack row + the attack press it runs (the combo's Square / KH2 Circle, PAD_Y), the
// party Limits list's rows (PL_SUB); group 2 = the Magic row, the spells (Magic page + L shortcuts: magic's MG.pending), the Items
// row / page (Link's dishes = KH2 items, only when items owns that slot: g_it_on, LoK meal_owns_items), Limit Form's Limit page rows
// (LM_SUB). Tears' Limit / party Limit / Items pages run their A in their own page tick (LoK returns them as cast codes): refused at
// the press, before magic's menu_tick (LoK cl_pre) instead of after it (LoK cl_cast): the same press, the same refusal.
// GUESS (LoK's): a press on a greyed entry plays the "error" SE; a page already open when the lock lands stays open (its rows grey and
// refuse). Tears' own: the party Limits' list greys through pl_state (plimit draws its own rows), the others through the HUD page.
#pragma once

static struct {
    unsigned mask;     // KH2's +0xBE4 mask the lock holders asked for this frame (bit 1 Attack, bit 2 Magic)
    uint64_t at;       // GetTickCount64 of the last cl_hold
    unsigned last;     // the mask the log last named
    int refused;       // presses refused since the lock (log)
    bool installed;
    void (*prev_filter)(void);
    void (*prev_page)(SoraHudPage *pg);
} CL;
#define CL_LEASE_MS 500  // a holder that stops calling cl_hold (gone, paused, the DLL reloaded) lets every group back after this

// a lock holder (Lingering Will's glue) every frame: the KH2 groups it holds disabled (0 = none). The groups follow the holders: KH2's
// command_enable_group(0) at the unlock = the holder sending 0 (or stopping)
static void cl_hold(unsigned mask, const char *who) {
    uint64_t now = GetTickCount64();
    CL.mask = mask, CL.at = now;  // (one holder today; a second would OR its mask into the same frame's call)
    if (mask != CL.last) {
        LOG("[cmdlock] %s: KH2 command groups 0x%X: %s (command_%s_group)", who, mask,
            mask == 0 ? "every command back" : (mask & 6) == 6 ? "Attack + Magic / Items locked" : (mask & 2) ? "Attack locked (the combo, party Limits)"
                                                                                     : "Magic + Items locked (spells, shortcuts, dishes, Limit Form's limits)",
            mask ? "disable" : "enable");
        CL.last = mask, CL.refused = 0;
    }
}
// a paused frame (the player update is not called, only sora_mod_present: sora_totk.c): the lease does not run out while TotK is paused, so
// the first update back (cl_pad_filter / cl_page run before the holder's heartless_late) still sees the lock. No lock held = nothing.
// (s328 review L2, LoK sora_cmdlock.h cl_paused) Also every update sora_mod_frame returns at gameover_frame() (s328 tclhole, review328b
// L1): TotK's Continue reloads the save inside that stretch without the driver's load branch, so a Lingering Will lives on and holds
// again on the first free-play update, after the pad filter. Not on the !g_ready return: g_ready is set once (init_once), never a holder.
static void cl_paused(void) {
    if (CL.mask) CL.at = GetTickCount64();
}
// (s328 hlgo) the holder was removed (a load, TotK's Game Over -> Continue, a clear / its key 0: sora_totk_heartless.h hl_remove_all /
// hl_remove_kind): every group back now. Without it the lease ran on and cl_paused (the paused tick, the Game Over return above) kept
// renewing a lock whose Will was gone: Attack / Magic greyed until 500 ms into free play, then "the lock holder stopped". LoK's removal
// has no cl_ call (sora_heartless.h hl_remove_all) and relies on the lease, but in LoK no lock is left by the time BotW's Continue loads:
// while Link is dead the holder is not reached (sora.c: the not-driving branch returns before hl_late) and nothing renews the lease
// (Game Over is not a pause: no cl_paused), so it ran out 500 ms after the death. Here the end state is LoK's: no lock after a removal.
// No lock held = nothing (TOTK_SORA_LWLOCK 0: CL.mask is always 0).
static void cl_drop(const char *why) {
    if (!CL.mask) return;
    LOG("[cmdlock] the lock holder was removed (%s): every command back (command_enable_group)", why);
    CL.mask = 0, CL.last = 0, CL.at = GetTickCount64();
}
static unsigned cl_mask(void) {
    if (!CL.mask) return 0;
    if (GetTickCount64() - CL.at > CL_LEASE_MS) {
        LOG("[cmdlock] the lock holder stopped (%u ms): every command back", (unsigned)(GetTickCount64() - CL.at));
        CL.mask = 0, CL.last = 0;
        return 0;
    }
    return CL.mask;
}
static void cl_refuse(const char *what) {
    sora_sfx_event("error", 1.0f);
    CL.refused++;
    LOG("[cmdlock] %s: locked (KH2 state 5), refused (%d so far)", what, CL.refused);
}

// before magic's menu_tick (LoK cl_pre + the page rows LoK refuses in cl_cast): the presses that would OPEN a group-2 page, eat a
// dish, or run a locked page's row
static void cl_pre(uint64_t *press, unsigned g) {
    if (!*press) return;
    if ((g & 2) && M.sub == PL_SUB && (*press & MG_A)) { *press &= ~MG_A; cl_refuse("party Limit"); return; }  // (Execute 81's rows: group 1)
    if (!(g & 4)) return;
    if (M.sub == IT_SUB && (*press & MG_A)) { *press &= ~MG_A; cl_refuse("Items (a dish)"); return; }       // (cmd 3's rows: group 2)
    if (M.sub == LM_SUB && (*press & MG_A)) { *press &= ~MG_A; cl_refuse("Limit Form's limit"); return; }  // (Execute 707's rows: group 2)
    if (M.sub >= 0 || M.shortcut || smn_page2() || !(*press & (MG_A | MG_RIGHT))) return;
    if (M.cursor == 1 && !lm_in_limit()) { *press &= ~(MG_A | MG_RIGHT); cl_refuse("Magic"); }  // (cmd 2; Limit Form's 707 page: group 0)
    else if (M.cursor == 2 && g_it_on) { *press &= ~(MG_A | MG_RIGHT); cl_refuse("Items"); }   // (cmd 3)
}
// after magic's menu_tick (LoK cl_cast): the spell it picked (Magic page / shortcut), and the attack press it left for the combo
static void cl_post(uint64_t *press, unsigned g) {
    if ((g & 4) && MG.pending >= 0 && MG.pending < NSPELL) { cl_refuse(KH_SPELLS[MG.pending].name); MG.pending = -1; }
    // (menu_tick leaves Square = the swing when no page is open: the top page's Attack = cmd 1)
    if ((g & 2) && (*press & PAD_Y) && M.sub < 0 && !M.shortcut) { *press &= ~PAD_Y; cl_refuse("Attack"); }
}
// combo.h g_pad_filter, outermost (installed last): the lock's presses around the menu's
static void cl_pad_filter(void) {
    unsigned g = g_pad_ok ? cl_mask() : 0;
    if (g) cl_pre(&g_pad.pressed, g);
    if (CL.prev_filter) CL.prev_filter();
    if (g) cl_post(&g_pad.pressed, g);
}
// magic_hud's page hook, outermost (LoK cl_hud right before sora_hud_menu): the locked entries greyed (state 5)
static void cl_page(SoraHudPage *pg) {
    if (CL.prev_page) CL.prev_page(pg);
    unsigned g = cl_mask();
    if (!g) return;
    if (g & 2) {
        pg->top_state[0] = 5;  // Attack (both pages' slot 0)
        if (M.sub == PL_SUB) for (int i = 0; i < pg->n_sub && i < 8; i++) pg->sub_state[i] = 5;  // the party Limits (Execute 81)
    }
    if (g & 4) {
        if (!smn_page2()) {
            if (!lm_in_limit()) pg->top_state[1] = 5;  // Magic (Limit Form's "Limit" 707 is group 0)
            if (g_it_on) pg->top_state[2] = 5;         // Items
        }
        if (M.sub == 1 || M.sub == LM_SUB || M.sub == IT_SUB) for (int i = 0; i < pg->n_sub && i < 8; i++) pg->sub_state[i] = 5;  // spells / limits / items
        for (int i = 0; i < 4; i++) if (pg->sc_label[i] >= 0) pg->sc_state[i] = 5;  // the shortcuts (spells)
    }
}
static unsigned cl_pl_grey(void) { return cl_mask() & 2; }   // (plimit's own rows: pl_state)
// (heartless_init, TOTK_SORA_LWLOCK=1 only; the last init, so these hooks wrap every other module's)
static void cl_install(void) {
    if (CL.installed) return;
    CL.installed = true;
    CL.prev_filter = g_pad_filter, g_pad_filter = cl_pad_filter;
    CL.prev_page = g_mg_page_hook, g_mg_page_hook = cl_page;
    g_pl_grey = cl_pl_grey;
    LOG("[cmdlock] on (TOTK_SORA_LWLOCK): KH2's command groups on the command menu (the pad filter + the HUD page; party Limits via plimit)%s",
        g_mg_on ? "" : " (magic off: only the attack press can be locked)");
}
