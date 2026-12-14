// Sora in TotK (Tears of the Keyblade), s321 s1: the Summon command-menu entry, the owned-summon rule, the HUD (orb plate face,
// page-2 rows), the Debug row "Unlock Summons": a port of Legend of Kairi (sw-a41) runtime/sora_summon_menu.h + sora_sumlv_late.h
// + sora_dbgmenu.h row 3. Included at the end of sora_totk_summon.h.
// KH2 (LoK's notes, recon/S137_HELPER_SMENU.md): the Summon entry sits on KH2's SECOND top page (kind 6, FUN_1403f3860):
// Attack / Summon (cmd 72) / Party (73) / Limit (81); while a summon is out the Summon slot is cmd 316 "Dismiss". Summon opens
// the list of owned summons (cast Cost 3 Drive bars, ground only). The Limit slot is the summon's own Limit while it is out (job S2).
// Here, as LoK: page 2 = d-pad Left on the top page once a summon is owned; rows Attack / Summon-or-Dismiss / (slot 2: the
// abilcmd page = LoK's Slate row, only while TOTK_SORA_ABILCMD's d-pad page is on) / Limit; Party is not Sora's: hidden through
// the exe's sora_hud_menu_rows 0xB (0xF with slot 2). d-pad Right on page 1's Attack row = the abilcmd page (LoK's Slate rule
// once Left is the page toggle).
// Owned (LoK S132 section 6, Tears' places): Chicken Little = the paraglider (TotK IsGet.Parasail), Genie = the Lightning
// Temple (form.h temple bit 3, LoK the 4th beast), Peter Pan = the Wind Temple (bit 0, LoK Vah Medoh); Stitch (Water Temple, bit
// 2) PARKED as LoK (never in the list) but his charm counts for the Summon LV cap. The Debug Menu's "Drive Forms" (FM.fake)
// opens the temples for the rule too. Derived each update, nothing saved.
// TEST AIDS: TOTK_SORA_SOWN / _SOWNST / _SOWNGN / _SOWNPP = -1 (the rule) | 0 | 1 (Chicken Little / Stitch / Genie / Peter Pan).
#pragma once
#ifndef DU_CMD_REFUSED
#define DU_CMD_REFUSED(what) false   // (s325 tcoop05b: the co-op duel refuses summons, sora_totk_netfx.h; single player: never)
#endif
// (s325 tcoop05c) the co-op duel's "Duel" in page 2's slot 2 (LoK s289 duelmenu, sora_duelmenu.h dum_row / dum_slot2 / the slot 2
// pick; sora_totk_netfx.h -> sora_totk_netduelmenu.h). Single player: never (page 2 exactly as before)
#ifndef DUM_ROW
#define DUM_ROW() false
#endif
#ifndef DUM_SLOT2
#define DUM_SLOT2() false
#endif
#ifndef DUM_PICK2
#define DUM_PICK2() false
#endif

#define SMN_SUB 8  // M.sub of the Summon list (magic 1, abilcmd 2, drive 3, items 4, limit 5)
enum { SMN_L_SUMMON = 44, SMN_L_CHICKEN, SMN_L_FPS, SMN_L_BALLS, SMN_L_FIRECRACKER, SMN_L_END, SMN_L_DISMISS, SMN_L_LIMIT = 23,
       SMN_L_STITCH = 51, SMN_L_OHANA, SMN_L_PETER = 57, SMN_L_GENIE = 58 };
static struct {
    int own, own_st, own_x[SM_NDEF];   // -1 = the rule, 0 / 1 = forced (TEST AIDS; the Debug row sets own / own_x)
    bool page2, rows_sent, list_open, glist;   // glist (job S2): Genie's version list is the open sub-list
    int owned_last, owned_mask_last, pick, mask_last, face_last;
    int dbg, dbg_prev[3];              // the Debug row "Unlock Summons" + the overrides it replaced (Chicken / Genie / Peter)
    bool glider;
    unsigned glider_at;
    int (*u32)(int, uint32_t, uint32_t *);
    void (*face)(int);
    void (*rows)(int);
    void (*top)(int, int);
    void (*prev_hud)(void);
    void (*prev_sub)(uint64_t *press);
    void (*prev_page)(SoraHudPage *pg);
    bool (*prev_drive_open)(uint64_t *press);
} SMN = {.own = -1, .own_st = 0, .own_x = {-1, -1, -1, -1}, .owned_last = -1, .owned_mask_last = -1, .mask_last = -1, .face_last = -1};
#define SMN_DBG_ENV "SORA_TOTK_SMN_DBG"

static bool smn_temple(int bit) { return ((FM.temple_bits >> bit) & 1) || FM.fake >= 0; }
static bool smn_rule(int d) {   // the real unlock rule of row d
    const SmDef *D = &SM_DEF[d];
    return D->unlock == SMU_GLIDER ? SMN.glider : smn_temple(D->unlock);
}
static bool smn_owned_def(int d) {
    int forced = d == 0 ? SMN.own : d == 1 ? SMN.own_st : SMN.own_x[d];
    return forced >= 0 ? forced != 0 : smn_rule(d);
}
static int smn_owned_rows(int *rows) {
    int n = 0;
    for (int d = 0; d < SM_NDEF; d++)
        if (smn_owned_def(d)) rows[n++] = d;
    return n;
}
static bool smn_owned(void) { int r[SM_NDEF]; return smn_owned_rows(r) > 0; }
// (LoK sora_sumlv_late.h) the charms for the Summon LV cap: Stitch parked counts by his real rule
static int su_charms_(void) {
    int n = 0;
    for (int d = 0; d < SM_NDEF; d++) n += d == 1 && SMN.own_st == 0 ? smn_rule(d) : smn_owned_def(d);
    return n;
}
static bool su_debug_(void) { return SMN.dbg || FM.fake >= 0; }

static bool smn_summon_ok(void) { return SM.menu && SM.on && smn_owned(); }
static bool smn_menu_ok(void) { return (smn_summon_ok() || DUM_ROW()) && !fm_in_form(); }   // (s325 tcoop05c, LoK s289: "Duel" opens page 2 too)
static bool smn_page2(void) { return SMN.page2 && smn_menu_ok(); }
// (job S2, LoK s139 genielim) slot 2 is KH2's Party slot: while Genie is out it is his version menu (cmd 605, exe FUN_1403f3860)
static bool smn_gl_menu(void) { return g_sml.gl_menu && g_sml.gl_state && g_sml.gl_switch && g_sml.gl_menu(); }
static int smn_gl_state(void) { return smn_gl_menu() ? g_sml.gl_state() : 5; }
static bool smn_ac_row(void) { return g_ac_on && g_ac_left && g_mg_items_open; }   // (LoK: the Slate on page 2's slot 2)
static bool smn_slate_row(void) { return smn_ac_row() || smn_gl_menu() || DUM_ROW(); }   // (s325 tcoop05c, LoK s289 duelmenu: or "Duel")

// KH2 entry states (FUN_140401d60): Summon greyed while one is out, Drive < Cost 3, a member missing / KO'd, airborne
static int smn_state(void) {
    if (SM.st != SM_OFF) return 5;
    int cost = SM_DEF[0].cost > 0 ? SM_DEF[0].cost : 3;
    if (DG.bars < cost || !sm_party_ok() || S.ph != PH_GROUND || (g_sm_skating && g_sm_skating())) return 5;   // (s337 tskate: LoK SKT.riding)
    return 0;
}
static int smn_dismiss_state(void) { return SM.st == SM_ACTIVE && !(g_sml.busy && g_sml.busy()) ? 0 : 5; }
// (s321 l1, sora_totk_plimit.h) page 2's Limit row with no summon out = the party Limits (LoK smn_limit_state / :181); NULL = greyed
static bool (*g_smn_limit_open)(void);
static int (*g_smn_limit_state)(void);
static int smn_limit_state(void) { return sm_out() ? (g_sml.can && g_sml.can() ? 0 : 5) : g_smn_limit_state ? g_smn_limit_state() : 5; }   // (job S2: the summon's Limit; else greyed)
static int smn_limit_label(void) { return !sm_out() ? SMN_L_LIMIT : SMD()->fps ? SMN_L_FPS : smx_limit_label() ? smx_limit_label() : SMN_L_OHANA; }
static int smn_gauge_state(void) { return 2; }   // (KH2's summon plate)

// ---- input (magic.h menu_tick)
static bool smn_toggle(void) {   // d-pad Left on page 1's top page
    if (!smn_menu_ok()) return false;
    SMN.page2 = true;
    if (M.cursor == 2 && !smn_slate_row()) M.cursor = 1;
    MG_SFX("page");
    if (DUM_SLOT2()) LOG("[summon] menu: page 2 (Attack / Summon%s / Duel / Limit)", smn_summon_ok() ? "" : " greyed");   // (s325 tcoop05c: LoK s289 duelmenu)
    else LOG("[summon] menu: page 2 (Attack / Summon%s / Limit)", smn_gl_menu() ? " / Genie" : smn_slate_row() ? " / abilities" : "");
    return true;
}
static bool smn_left(uint64_t *press) {   // magic.h g_mg_left: page 1's Left / Right (LoK sora.c menu_tick's two lines)
    if ((*press & MG_RIGHT) && M.cursor == 0 && g_mg_items_open && g_mg_items_open(true)) { *press &= ~MG_RIGHT; return true; }
    if ((*press & MG_LEFT) && !(*press & MG_RIGHT) && smn_toggle()) { *press &= ~MG_LEFT; return true; }
    return false;
}
static const char *smn_greyed_why(void) {   // (the log of a greyed Summon row: the gate's words, as the cast would refuse)
    static char b[200];
    int rows[SM_NDEF], nr = smn_owned_rows(rows), d = nr > 0 ? rows[0] : 0;
    SmGateIn g = {.ground = S.ph == PH_GROUND, .idle = true, .bars = DG.bars};
    const char *w = SM.st != SM_OFF ? "a summon is already out" : S.ph != PH_GROUND ? "not on the ground" : sm_gate(false, &g);
    snprintf(b, sizeof b, "cast refused (%s): %s", SM_DEF[d].name, w ? w : "?");
    return b;
}
static void smn_cast_pick(int d) {   // LoK smn_cast CMD_SUMMON_CAST
    M.sub = -1, M.cursor = 0, M.dead = 8, M.sub_cursor = 0, SMN.list_open = false;
    if (DU_CMD_REFUSED("a summon")) return;   // (s325 tcoop05b: LoK du_cast_gate, CMD_SUMMON_CAST in a duel)
    LOG("[summon] menu: %s cast", SM_DEF[d].name);
    sm_request_def(d, false);
}
static bool smn_top_tick(uint64_t *press) {   // magic.h g_mg_top_tick: true = page 2 ran the top page
    if (g_sml.on && g_sml.on() && SM.menu && sm_out()) { M.sub = -1, M.cursor = 0; return true; }   // (job S2: FPS Mode's pane owns the pad)
    if (!smn_page2()) { SMN.page2 = false; return false; }
    if (M.sub >= 0) return false;
    int SL[4] = {0, 1, 3, 0}, n = 3;
    if (smn_slate_row()) SL[2] = 2, SL[3] = 3, n = 4;
    int i = 0;
    for (int k = 0; k < n; k++) if (SL[k] == M.cursor) i = k;
    if (*press & MG_UP) i = (i + n - 1) % n, M.cursor = SL[i], MG_SFX("cursor");
    if (*press & MG_DOWN) i = (i + 1) % n, M.cursor = SL[i], MG_SFX("cursor");
    if (M.cursor != SL[i]) M.cursor = SL[i];
    if ((*press & MG_LEFT) && !(*press & MG_RIGHT)) {
        SMN.page2 = false, MG_SFX("page");
        LOG("[summon] menu: page 1");
        return true;
    }
    bool dec = (*press & MG_A) != 0, go = (*press & MG_RIGHT) || (dec && M.cursor != 0);
    if ((*press & MG_RIGHT) && M.cursor == 0 && g_mg_items_open && g_mg_items_open(true)) { *press &= ~MG_RIGHT; return true; }
    if (!go) return true;
    *press &= ~(MG_A | MG_RIGHT);
    if (M.cursor == 2 && smn_gl_menu()) {   // (job S2, LoK s139 genielim) Genie's version list
        if (smn_gl_state() == 0) M.sub = SMN_SUB, M.sub_cursor = 0, SMN.glist = true, MG_SFX("submenu"), LOG("[summon] menu: Genie version list open");
        else MG_SFX("error"), LOG("[summon] menu: Genie greyed (he is busy / a Limit runs)");
        return true;
    }
    if (M.cursor == 2 && DUM_PICK2()) return true;   // (s325 tcoop05c, LoK s289 duelmenu: the Duel list, A or Right; its error SE inside)
    if (M.cursor == 2) {   // the abilcmd page (A or Right)
        if (!(g_mg_items_open && g_mg_items_open(true))) MG_SFX("error");
        return true;
    }
    if (M.cursor == 1) {
        if (sm_out()) {
            if (!dec) return true;
            if (M.dead > 0 || smn_dismiss_state() != 0) MG_SFX("error");
            else M.sub = -1, M.cursor = 0, M.dead = 8, LOG("[summon] menu: Dismiss"), SM.req = SM.st == SM_ACTIVE ? 3 : SM.req;
        } else if (smn_summon_ok() && smn_state() == 0)
            M.sub = SMN_SUB, M.sub_cursor = 0, SMN.list_open = true, MG_SFX("submenu"), LOG("[summon] menu: Summon list open");
        else MG_SFX("error"), LOG("[summon] menu: Summon greyed (%s)", smn_greyed_why());
    } else if (M.cursor == 3) {
        if (sm_out() && dec && M.dead <= 0 && smn_limit_state() == 0 && g_sml.request) LOG("[summon] menu: %s", SMD()->name), g_sml.request();
        else if (!sm_out() && g_smn_limit_open && g_smn_limit_open()) {}   // (s321 l1: the party Limit list, LoK :181)
        else MG_SFX("error"), LOG("[summon] menu: Limit greyed (%s)", !sm_out() ? "no summon out: the party Limit list is d-pad Left / Right on Attack" : !g_sml.can ? "summon Limits off: TOTK_SORA_SUMLIMIT=0"
                                  : g_sml.why && g_sml.why() ? g_sml.why() : M.dead > 0 ? "the menu is dead for a moment" : "?");
    }
    return true;
}
static void smn_sub_tick(uint64_t *press) {   // magic.h g_mg_sub_tick chain: the Summon list (M.sub SMN_SUB)
    if (M.sub != SMN_SUB) { if (SMN.prev_sub) SMN.prev_sub(press); else M.sub = -1; return; }
    if (!smn_menu_ok() || !smn_summon_ok()) { M.sub = -1, M.cursor = 0, SMN.list_open = SMN.glist = false; return; }
    if (*press & (MG_B | MG_LEFT)) {
        *press &= ~MG_B;
        M.sub = -1, M.cursor = SMN.glist ? 2 : 1, SMN.list_open = SMN.glist = false;
        MG_SFX("cancel");
        return;
    }
    if (SMN.glist) {   // (job S2, LoK s139 genielim) Genie's version list: one row per OWNED form (exe FUN_1403de370; the current one stays)
        int vs[4], nv = 0;
        for (int v = 1; v <= 4; v++) if (smx_ver_owned(v)) vs[nv++] = v;
        if (nv < 1 || !smn_gl_menu()) { M.sub = -1, M.cursor = 1, SMN.glist = false; return; }
        if (M.sub_cursor < 0 || M.sub_cursor >= nv) M.sub_cursor = 0;
        if (*press & MG_UP) M.sub_cursor = (M.sub_cursor + nv - 1) % nv, MG_SFX("cursor");
        if (*press & MG_DOWN) M.sub_cursor = (M.sub_cursor + 1) % nv, MG_SFX("cursor");
        if (*press & MG_A) {
            *press &= ~MG_A;
            LOG("[summon] menu: Genie version %d (%s Genie) picked", vs[M.sub_cursor], SMX_VER_NAME[vs[M.sub_cursor] - 1]);
            if (M.dead > 0 || smn_gl_state() != 0 || !g_sml.gl_switch(vs[M.sub_cursor])) { MG_SFX("error"); return; }
            M.sub = -1, M.cursor = 0, M.dead = 8, SMN.glist = false;
        }
        return;
    }
    int rows[SM_NDEF], nr = smn_owned_rows(rows);
    if (nr < 1) { M.sub = -1, M.cursor = 1, SMN.list_open = false; return; }
    if (M.sub_cursor < 0 || M.sub_cursor >= nr) M.sub_cursor = 0;
    if (*press & MG_UP) M.sub_cursor = (M.sub_cursor + nr - 1) % nr, MG_SFX("cursor");
    if (*press & MG_DOWN) M.sub_cursor = (M.sub_cursor + 1) % nr, MG_SFX("cursor");
    if (*press & MG_A) {
        *press &= ~MG_A;
        if (M.dead > 0 || smn_state() != 0) { MG_SFX("error"); LOG("[summon] menu: %s greyed (%s)", SM_DEF[rows[M.sub_cursor]].name, smn_greyed_why()); return; }
        smn_cast_pick(rows[M.sub_cursor]);
    }
}
static bool smn_drive_open(uint64_t *press) {   // (LoK fm_top_state 5 while a summon is out: no Drive Form then)
    if (sm_out()) return false;
    return SMN.prev_drive_open ? SMN.prev_drive_open(press) : false;
}

// ---- HUD: the page (top states, the list) + the labels / rows / face (after form.h's labels, every update)
static void smn_page(SoraHudPage *pg) {
    if (SMN.prev_page) SMN.prev_page(pg);
    if (sm_out() && !smn_page2()) pg->top_state[3] = 5;   // (page 1's Drive greyed while a summon is out, LoK fm_top_state)
    if (!smn_page2()) return;
    bool out = sm_out();
    pg->top_state[0] = 0, pg->top_state[1] = (uint8_t)(out ? smn_dismiss_state() : smn_summon_ok() ? smn_state() : 5);
    if (smn_gl_menu()) pg->top_state[2] = (uint8_t)smn_gl_state();
    else if (smn_slate_row()) pg->top_state[2] = (uint8_t)ac_top_state();
    pg->top_state[3] = (uint8_t)smn_limit_state();
    if (M.sub == SMN_SUB && SMN.glist) {   // (job S2) the versions as cmd.bin labels 64..67 = KH2's own "Valor Genie" .. "Final Genie" (LoK s139)
        int nv = 0;
        for (int v = 1; v <= 4; v++) if (smx_ver_owned(v)) pg->sub_label[nv] = (uint8_t)(63 + v), pg->sub_state[nv] = (uint8_t)smn_gl_state(), nv++;
        pg->sub = 2, pg->n_sub = nv, pg->sub_cursor = M.sub_cursor;
    } else if (M.sub == SMN_SUB) {
        int rows[SM_NDEF], nr = smn_owned_rows(rows);
        pg->sub = 2, pg->n_sub = nr, pg->sub_cursor = M.sub_cursor;
        for (int i = 0; i < nr; i++) pg->sub_label[i] = (uint8_t)SM_DEF[rows[i]].label, pg->sub_state[i] = (uint8_t)smn_state();
    }
}
static void smn_face_sync(void) {
    int id = SM.st == SM_CALL || SM.st == SM_ACTIVE ? g_sm_def + 1 : 0;
    if (id == SMN.face_last) return;
    SMN.face_last = id;
    LOG("[summon] hud face id %d%s", id, SMN.face ? "" : " (sora_hud_summon_face MISSING in this exe: no orb plate)");
    if (SMN.face) SMN.face(id);
}
static void smn_glider_tick(void) {   // IsGet.Parasail every 300 updates (LoK g_ab_glider / UL.st.glider); chestabil's copy without a reader
    unsigned now = sora_totk_updates();
    if (SMN.glider_at && now - SMN.glider_at < 300) return;
    SMN.glider_at = now ? now : 1;
    uint32_t v = 0;
    bool g = SMN.u32 && SMN.u32(0 /* SORA_GDT_BOOL */, 0x3ab92852u /* IsGet.Parasail */, &v) == 1 ? v != 0 : g_ab_glider != 0;
    if (g != SMN.glider) SMN.glider = g, LOG("[summon] unlock: the paraglider %s (Chicken Little's charm)", g ? "owned" : "not owned");
}
static void smn_hud(void) {   // hud.h g_hud_drive chain: after form.h's (Drive / Revert label, the gauge plate)
    if (SMN.prev_hud) SMN.prev_hud();
    if (!SM.on) return;
    smn_glider_tick();
    smn_face_sync();
    int mask = 0;
    for (int d = 0; d < SM_NDEF; d++) mask |= smn_owned_def(d) << d;
    if (mask != SMN.owned_mask_last) {
        SMN.owned_mask_last = mask;
        for (int d = 0; d < SM_NDEF; d++) {
            int forced = d == 0 ? SMN.own : d == 1 ? SMN.own_st : SMN.own_x[d];
            LOG("[summon] unlock: %s %s (%s)", SM_DEF[d].name, (mask >> d) & 1 ? "OWNED" : "not owned",
                d == 1 && SMN.own_st == 0 ? "parked, as LoK" : forced >= 0 ? "override" : SM_DEF[d].unlock == SMU_GLIDER ? "the paraglider"
                : SM_DEF[d].unlock == 0 ? "the Wind Temple" : SM_DEF[d].unlock == 3 ? "the Lightning Temple" : "the Water Temple");
        }
    }
    if (!smn_menu_ok() && SMN.page2) SMN.page2 = false;
    bool p2 = smn_page2();
    int rmask = !SM.menu ? -1 : p2 ? (smn_slate_row() ? 0xF : 0xB) : 0xF;
    if (rmask >= 0 && rmask != SMN.mask_last) {
        if (SMN.rows) SMN.rows(rmask);
        LOG("[summon] command menu rows mask 0x%X%s", rmask, SMN.rows ? "" : " (sora_hud_menu_rows MISSING in this exe: Party / slot 2 rows stay drawn)");
        SMN.mask_last = rmask;
    }
    if (!p2) {
        if (M.sub == SMN_SUB) M.sub = -1, SMN.list_open = SMN.glist = false;
        if (SMN.rows_sent && SMN.top) {   // back to page 1: the slots' own labels, then form.h's again
            SMN.top(0, 0), SMN.top(1, 1), SMN.top(2, 2), SMN.top(3, 3), SMN.rows_sent = false;
            if (SMN.prev_hud) SMN.prev_hud();
        }
        return;
    }
    if (!SMN.top) return;
    SMN.top(0, 0), SMN.top(1, sm_out() ? SMN_L_DISMISS : SMN_L_SUMMON), SMN.top(3, smn_limit_label());
    if (smn_gl_menu()) SMN.top(2, SMN_L_GENIE);   // (job S2, LoK) cmd.bin label 58 "Genie" (cmd 605's slot)
    else if (smn_slate_row()) SMN.top(2, 2);
    SMN.rows_sent = true;
}

// ---- the Debug Menu row 3 "Unlock Summons" (LoK dbm_set row 3: Chicken Little, Genie, Peter Pan forced; Stitch untouched)
static void smn_dbg_env(void) {
    char b[64];
    snprintf(b, sizeof b, "v1 on=%d o=%d g=%d p=%d", SMN.dbg, SMN.dbg_prev[0], SMN.dbg_prev[1], SMN.dbg_prev[2]);
    SetEnvironmentVariableA(SMN_DBG_ENV, SMN.dbg ? b : NULL);
}
static int smn_row_state(void) { return SMN.dbg; }
static int smn_row_set(int val, const char *why) {
    val = val != 0;
    if (val == SMN.dbg) return val;
    if (val) SMN.dbg_prev[0] = SMN.own, SMN.dbg_prev[1] = SMN.own_x[2], SMN.dbg_prev[2] = SMN.own_x[3], SMN.own = SMN.own_x[2] = SMN.own_x[3] = 1;
    else SMN.own = SMN.dbg_prev[0], SMN.own_x[2] = SMN.dbg_prev[1], SMN.own_x[3] = SMN.dbg_prev[2];
    SMN.dbg = val, SMN.owned_mask_last = -1;
    smn_dbg_env();
    LOG("[dbgmenu] summons: %s (Chicken Little %d, Genie %d, Peter Pan %d, Stitch %d; before %d/%d/%d) (%s)", val ? "ON" : "OFF",
        smn_owned_def(0), smn_owned_def(2), smn_owned_def(3), smn_owned_def(1), SMN.dbg_prev[0], SMN.dbg_prev[1], SMN.dbg_prev[2], why);
    return val;
}

static void smn_init(void) {
    const char *e;
    if ((e = sora_totk_cfg("TOTK_SORA_SOWN")) && *e) SMN.own = atoi(e) < 0 ? -1 : atoi(e) != 0;
    if ((e = sora_totk_cfg("TOTK_SORA_SOWNST")) && *e) SMN.own_st = atoi(e) < 0 ? -1 : atoi(e) != 0;
    if ((e = sora_totk_cfg("TOTK_SORA_SOWNGN")) && *e) SMN.own_x[2] = atoi(e) < 0 ? -1 : atoi(e) != 0;
    if ((e = sora_totk_cfg("TOTK_SORA_SOWNPP")) && *e) SMN.own_x[3] = atoi(e) < 0 ? -1 : atoi(e) != 0;
    char b[64];
    int on, o, g, p;
    if (GetEnvironmentVariableA(SMN_DBG_ENV, b, sizeof b) && sscanf(b, "v1 on=%d o=%d g=%d p=%d", &on, &o, &g, &p) == 4 && on)
        SMN.dbg = 1, SMN.dbg_prev[0] = o, SMN.dbg_prev[1] = g, SMN.dbg_prev[2] = p, SMN.own = SMN.own_x[2] = SMN.own_x[3] = 1,
        LOG("[dbgmenu] hot reload: Unlock Summons still ON");
    HMODULE exe = GetModuleHandleA(NULL);
    SMN.u32 = (int (*)(int, uint32_t, uint32_t *))(void *)GetProcAddress(exe, "sora_totk_gdt_u32");
    SMN.face = (void (*)(int))(void *)GetProcAddress(exe, "sora_hud_summon_face");
    SMN.rows = (void (*)(int))(void *)GetProcAddress(exe, "sora_hud_menu_rows");
    SMN.top = (void (*)(int, int))(void *)GetProcAddress(exe, "sora_hud_menu_top");
    TK.serial = (uint32_t (*)(int))(void *)GetProcAddress(exe, "sora_fx_serial");
    if (SM.menu) {
        g_mg_top_tick = smn_top_tick, g_mg_left = smn_left;
        SMN.prev_sub = g_mg_sub_tick, g_mg_sub_tick = smn_sub_tick;
        SMN.prev_page = g_mg_page_hook, g_mg_page_hook = smn_page;
        SMN.prev_drive_open = g_mg_drive_open, g_mg_drive_open = smn_drive_open;
    }
    SMN.prev_hud = g_hud_drive, g_hud_drive = smn_hud;
#ifndef SORA_TOTK_NO_CAMP
    g_tc_row_state[3] = smn_row_state, g_tc_row_set[3] = smn_row_set;
#endif
    LOG("[summon] menu: %s; HUD exports: summon face %s, menu rows %s, menu labels %s; paraglider reader %s; Debug row 3 Unlock Summons; "
        "owned overrides Chicken %d Stitch %d Genie %d Peter %d",
        SM.menu ? "page 2 on d-pad Left (Right on Attack = the abilcmd page)" : "OFF (TOTK_SORA_SUMMON_MENU=0)", SMN.face ? "found" : "MISSING",
        SMN.rows ? "found" : "MISSING", SMN.top ? "found" : "MISSING", SMN.u32 ? "sora_totk_gdt_u32" : "none (chestabil's flag)",
        SMN.own, SMN.own_st, SMN.own_x[2], SMN.own_x[3]);
}
static void smn_rest(void) { SMN.page2 = false, SMN.list_open = false, SMN.glist = false; }
static void smn_unload(void) {
    if (SMN.face && SMN.face_last > 0) SMN.face(0);
    if (SMN.rows && SMN.mask_last != 0xF) SMN.rows(0xF);
    if (SMN.top && SMN.rows_sent) SMN.top(0, 0), SMN.top(1, 1), SMN.top(2, 2), SMN.top(3, 3);
}
