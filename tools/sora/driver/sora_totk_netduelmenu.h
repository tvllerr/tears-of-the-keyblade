// Sora in TotK (Tears of the Keyblade), co-op STAGE 4 part 2 (s325 tcoop05c, plan D:/SoraBotW/recon/s324/S324_HELPER_TCOOPPLAN.md
// row J2), SLICE (c): the command menu's "Duel", Legend of Kairi's runtime/sora_duelmenu.h (s289 duelmenu, the user's route (a))
// BY COPY, same names, on the Tears hooks. Co-op driver only (SORA_TOTK_NET; included by sora_totk_netduel.h before its keys).
// LoK's pure rows: runtime/sora_duelmenu_core.h (-I, unchanged: du_menu_rows, dum_show, dum_find_ask, dum_settled, the texts).
// Page 2 (d-pad Left: Attack / Summon / slot 2 / Limit) shows "Duel" in KH2's Party slot (slot 2) while a duel-ready friend is in
// the room (g_duel, net_duel_slot_ok; the pretend friend of duelfake 1 counts), or while our own duel is past idle. It opens a text
// list (M.sub DU_SUB, drawn in the Drive page's look): idle = "Ask <name>" per friend, asked = Accept / Decline, asking = Cancel,
// countdown / fight = Forfeit; greyed rows say why. A pick closes the list (the menu goes back to page 1, Attack) and its call
// runs on the next menu frame, because du_gate refuses while a menu is up (du_menu_up): du_ask / du_accept / du_decline / the live
// "duel end" line's END cancel / du_end lose-forfeit, the calls the Triangle prompts and the duelat test aid make. "Ask" uses the
// Triangle prompt's own distance (duelnear, 6 m flat, the 3 m height band, no facing), checked again on that next frame. Page 2
// then opens with no summon owned too (Summon greyed); Genie keeps slot 2 while he is out; the abilities page whose slot 2 Duel
// takes stays on d-pad Right on Attack (summon_menu.h smn_top_tick, as page 1). The Triangle prompts are unchanged.
// Slot 2's label = cmd.bin label 56 (the "-" placeholder, a blank strip; Tears reads LoK's own cmd.bin) with the DLL's text over it
// (sora_hud_menu_text, the camp font); label 2 "Items" goes back on page 1. The list's rows: sub_label 255 + the DLL's text (Tears'
// text-row pages, LoK: label 56 under each row).
// Tears hooks (LoK -> Tears): smn_menu_ok / smn_slate_row / smn_toggle / the slot 2 pick = summon_menu.h DUM_ROW / DUM_SLOT2 /
// DUM_PICK2 (sora_totk_netfx.h); smn_top_tick's dum_pending_tick + the DU_SUB list = magic.h g_mg_top_tick chained over the
// summon menu's; smn_hud's slot label + dum_hud = hud.h g_hud_drive (label) + magic.h g_mg_page_hook (the page's rows / state),
// chained over theirs; sora_meals.h sub_text_rows' dum_top_text = abilcmd.h / items.h / plimit.h DUM_TOP_TEXT; smn_live_set's
// dum_live_set = du_live_key (TOTK_SORA_NET_SET, as every duel key).
// Live: duelmenu 0|1 (default 1, LoK s290; 0 = page 2 exactly as before), duelmenux / duelmenuy = the "Duel" text's offset (PS2 px
// of the menu frame, default 0 0). LoK GUESS: the text's place (x + 10, y - 12 on slot 2's row), the texts, page 1 after a pick.
#pragma once
#include "sora_duelmenu_core.h"

#define DU_SUB 9          // M.sub of the Duel list (LoK's id; Tears: magic 1, abilcmd 2, drive 3, items 4, limit 5, plimit 7, summon 8)
#define DUM_LABEL 56      // cmd.bin label 56 "-" (a space, 5.2 px drawn): slot 2's strip under the DLL's "Duel"
#define DUM_PEND_MS 1000  // a pick's call waits at most this long for the next menu frame

static int g_dum = 1, g_dum_dx = 0, g_dum_dy = 0;  // duelmenu / duelmenux / duelmenuy (LoK s290: default ON)
static struct {
    struct { int act, k, phase; uint32_t id; uint64_t at; } pend;  // the pick waiting for the next menu frame (act DUM_NONE = none)
    int ph;          // the phase the open list showed last frame
    uint64_t ph_at;  // when that phase changed under the open list (dum_settled; 0 = not since it opened)
    bool lab;        // label 56 went on slot 2 (2 "Items" goes back on page 1)
    bool txt;        // this file sent the menu text last (the "Duel" text / the list's rows): cleared at once when it goes
    bool inited;
    bool (*prev_top)(uint64_t *press);   // magic.h g_mg_top_tick (the summon menu's smn_top_tick)
    void (*prev_page)(SoraHudPage *pg);  // magic.h g_mg_page_hook
    void (*prev_hud)(void);              // hud.h g_hud_drive
    void (*text)(const TcQuad *, int);   // exe sora_hud_menu_text
    bool text_tried;
#ifndef SORA_TOTK_NO_CAMP
    SoraHudQuad lok[256];
    TcQuad q[256];
#endif
} DUM;

static const char *dum_ph(int ph) { return ph >= 0 && ph < DU_NPH ? DU_PH_NAME[ph] : "?"; }
static bool dum_any_friend(void) {
    if (DU.fake_mode == 1 && DU.fk.on) return true;
    for (int k = 0; k < NET_MAX_PEERS; k++)
        if (net_duel_slot_ok(k)) return true;
    return false;
}
// page 2 shows "Duel" (dum_show: the key, duels on, a friend in the room or our duel past idle). (LoK g_on = Sora mode: Tears' net on)
static bool dum_row(void) { return g_dum && dum_show(true, g_duel && NET.on, DU.sm.phase, dum_any_friend() ? 1 : 0); }
// Duel has page 2's slot 2 now (Genie keeps it while he is out)
static bool dum_slot2(void) { return dum_row() && smn_page2() && !smn_gl_menu(); }

// the friends in the room as the Triangle prompt sees them (du_prompt_tick): net slot order, the pretend friend last
static int dum_friends(DuMenuFriend *f, int cap, uint64_t now) {
    int n = 0;
    const float *me = g_tnet_body;
    for (int k = 0; k < NET_MAX_PEERS && n < cap; k++) {
        if (!net_duel_slot_ok(k)) continue;
        float ft[3];
        bool pose = du_peer_feet(k, ft, now);
        uint16_t fl = du_peer_flags(k);
        f[n++] = (DuMenuFriend){.k = k, .name = NET.slot[k].p.name, .pose = pose, .in_duel = (fl & NF_DUEL) != 0,
                                .away = (fl & (NF_DEAD | NF_LOADING | NF_DOWNED)) != 0, .dist = pose ? du_hdist(ft, me) : -1.0f, .dy = pose ? ft[1] - me[1] : 0.0f};
    }
    if (DU.fake_mode == 1 && DU.fk.on && n < cap)  // (the prompt's pretend friend has no height band)
        f[n++] = (DuMenuFriend){.k = DU_FAKE_K, .name = "Pretend", .pose = true, .dist = du_hdist(DU.fk.feet, me), .dy = 0.0f};
    return n;
}
// the rows now. Our gate = du_ask's / du_accept's strict one, taken with the list itself closed (it closes before the call); the
// other phases' rows need none (no scan then)
static int dum_rows_now(DuMenuRow *r, uint64_t now) {
    DuMenuFriend f[NET_MAX_PEERS + 1];
    int nf = dum_friends(f, NET_MAX_PEERS + 1, now), ph = DU.sm.phase, gate = DUG_OK;
    if (ph == DU_IDLE || ph == DU_OVER || ph == DU_ASKED) {
        int sub = M.sub;
        M.sub = -1;
        gate = du_gate_now(now, true, ph == DU_OVER);
        M.sub = sub;
    }
    return du_menu_rows(ph, gate, f, nf, g_du_near_m, r, DUM_MAX);
}
static void dum_rows_log(const char *what, const DuMenuRow *r, int n) {
    char b[320];
    int o = 0;
    b[0] = 0;
    for (int i = 0; i < n && o < (int)sizeof b - 1; i++) {
        o += snprintf(b + o, sizeof b - (size_t)o, "%s%s%s", i ? " | " : "", r[i].text, r[i].grey ? " (greyed)" : "");
        if (o > (int)sizeof b - 1) o = (int)sizeof b - 1;
    }
    LOG("[duel] menu: %s (%s): %s", what, dum_ph(DU.sm.phase), b);
}

// ---- input (LoK smn_top_tick's lines; Tears: magic.h g_mg_top_tick, chained)
// page 2, slot 2, A or Right: the list
static bool dum_open(void) {
    DuMenuRow r[DUM_MAX];
    int n = dum_rows_now(r, GetTickCount64());
    if (n < 1) return false;
    M.sub = DU_SUB, M.sub_cursor = 0, DUM.ph = DU.sm.phase, DUM.ph_at = 0;
    MG_SFX("submenu");
    dum_rows_log("Duel list open", r, n);
    return true;
}
// summon_menu.h DUM_PICK2 (smn_top_tick, slot 2 picked after Genie's): the Duel list or its error SE -> true = Duel had the slot
static bool dum_pick2(void) {
    if (!dum_slot2()) return false;
    if (!dum_open()) MG_SFX("error");
    return true;
}
// a row taken: the list closes (back to page 1, Attack), the call waits for the next menu frame (dum_pending_tick)
static void dum_pick(const DuMenuRow *p, uint64_t now) {
    DUM.pend.act = p->act, DUM.pend.k = p->k, DUM.pend.phase = DU.sm.phase, DUM.pend.id = DU.sm.id, DUM.pend.at = now ? now : 1;
    M.sub = -1, M.cursor = 0, M.sub_cursor = 0, M.dead = 8, SMN.page2 = false;
    if (p->act == DUM_DECLINE || p->act == DUM_CANCEL) MG_SFX("decide");  // (du_ask / du_go_live / du_end play their own)
    LOG("[duel] menu: \"%s\" picked: the list closes, the call is next frame", p->text);
}
// M.sub DU_SUB: -> 1 = handled (LoK: Cross / Left back, Up / Down, Circle = A here)
static int dum_sub_tick(uint64_t *press) {
    uint64_t now = GetTickCount64();
    DuMenuRow r[DUM_MAX];
    int n = dum_slot2() ? dum_rows_now(r, now) : 0;
    if (n < 1) {  // (the row went: duelmenu 0, the friend left, page 2 gone, Genie out)
        M.sub = -1, M.cursor = 0;
        LOG("[duel] menu: Duel list closed (%s)", !g_dum ? "duelmenu 0" : !dum_slot2() ? "no Duel in slot 2 now" : "no rows");
        return 1;
    }
    if (DU.sm.phase != DUM.ph) {  // (his ASK / ANSWER / END, a time-out: new rows under the cursor)
        DUM.ph = DU.sm.phase, DUM.ph_at = now ? now : 1, M.sub_cursor = 0;
        dum_rows_log("Duel list changed", r, n);
    }
    if (M.sub_cursor < 0 || M.sub_cursor >= n) M.sub_cursor = 0;
    if (*press & (MG_B | MG_LEFT)) {
        *press &= ~(MG_B | MG_LEFT);
        M.sub = -1, M.cursor = 2;
        MG_SFX("cancel");
        LOG("[duel] menu: Duel list closed");
        return 1;
    }
    if (*press & MG_UP) M.sub_cursor = (M.sub_cursor + n - 1) % n, MG_SFX("cursor");
    if (*press & MG_DOWN) M.sub_cursor = (M.sub_cursor + 1) % n, MG_SFX("cursor");
    if (*press & MG_A) {
        *press &= ~MG_A;
        const DuMenuRow *p = &r[M.sub_cursor];
        if (!dum_settled(DUM.ph_at, now)) {
            MG_SFX("error");
            LOG("[duel] menu: \"%s\" not taken: the list just changed (press again)", p->text);
        } else if (M.dead > 0 || p->grey || p->act == DUM_NONE) {
            MG_SFX("error");
            LOG("[duel] menu: \"%s\" greyed (%s)", p->text, M.dead > 0 ? "the menu's pause after a command" : p->act == DUM_NONE ? "the reason row" : dum_why_long(p->why));
        } else dum_pick(p, now);
    }
    return 1;
}
// the start of every menu frame (LoK smn_top_tick's first line): last frame's pick makes its call now, with the list closed (the same
// calls as the Triangle prompts / the duelat test aid)
static void dum_pending_tick(void) {
    if (DUM.pend.act == DUM_NONE) return;
    int act = DUM.pend.act, k = DUM.pend.k, ph = DUM.pend.phase;
    uint32_t id = DUM.pend.id;
    uint64_t at = DUM.pend.at, now = GetTickCount64();
    DUM.pend.act = DUM_NONE;
    const char *an = act > 0 && act < DUM_NACT ? DUM_ACT_NAME[act] : "?";
    if (now > at + DUM_PEND_MS) { LOG("[duel] menu: %s dropped: no menu frame for %llu ms after the pick", an, (unsigned long long)(now - at)); return; }
    if (!g_dum || !g_duel || !NET.on) { LOG("[duel] menu: %s dropped: %s", an, !g_dum ? "duelmenu 0" : "duel 0 / net off"); return; }
    if (DU.sm.phase != ph || DU.sm.id != id) {
        MG_SFX("error");
        LOG("[duel] menu: %s dropped: the duel moved on (%s -> %s)", an, dum_ph(ph), dum_ph(DU.sm.phase));
        return;
    }
    switch (act) {
    case DUM_ASK: {  // (the Triangle prompt's distance once more: he may have walked off in that frame)
        DuMenuRow r[DUM_MAX];
        int n = dum_rows_now(r, now), i = dum_find_ask(r, n, k);
        if (i < 0 || r[i].grey) {
            MG_SFX("error");
            LOG("[duel] menu: Ask refused here: %s", i < 0 ? "that friend is not in the room now" : dum_why_long(r[i].why));
            return;
        }
        LOG("[duel] menu: %s (%s)", r[i].text, k == DU_FAKE_K ? "the pretend friend" : k == 0 ? "slot 1" : k == 1 ? "slot 2" : "slot 3");
        du_ask(k, now);
        return;
    }
    case DUM_ACCEPT:
        LOG("[duel] menu: Accept");
        du_accept(now);
        return;
    case DUM_DECLINE: du_decline(DUA_DECLINE, 0, "Decline in the command menu", now); return;
    case DUM_CANCEL: {  // (the live "duel end" line's asking branch, as it is)
        LOG("[duel] menu: Cancel: your ask to %s is called off", du_who());
        NetDuelMsg m = {.op = NDO_END, .id = DU.sm.id, .reason = DUE_CANCEL};
        du_send(&m, now);
        du_drop("Duel cancelled", now);
        return;
    }
    case DUM_FORFEIT:
        if (du_sm_live(&DU.sm)) {
            LOG("[duel] menu: Forfeit");
            du_end(DUR_LOSE, DUE_GAVEUP, true, now);  // (LoK s289 lab: was DUE_FORFEIT = "you left the ring" on both banners)
        }
        return;
    }
}
// magic.h g_mg_top_tick (over the summon menu's smn_top_tick): LoK smn_top_tick's order = the pending call, FPS Mode's pane (the
// summon menu's), the Duel list, then page 2
static bool dum_top_tick(uint64_t *press) {
    dum_pending_tick();
    if (M.sub == DU_SUB && !(g_sml.on && g_sml.on() && SM.menu && sm_out())) return dum_sub_tick(press) != 0;
    return DUM.prev_top ? DUM.prev_top(press) : false;
}

// ---- HUD (LoK smn_hud's slot 2 + dum_hud + sub_text_rows' dum_top_text; Tears: hud.h g_hud_drive + magic.h g_mg_page_hook)
#ifndef SORA_TOTK_NO_CAMP
static bool dum_text_ok(void) {   // (LoK dum_text_fn: the export + the camp font, one line when either is missing)
    if (!DUM.text_tried) {
        DUM.text_tried = true, DUM.text = (void (*)(const TcQuad *, int))(void *)GetProcAddress(GetModuleHandleA(NULL), "sora_hud_menu_text");
        if (!DUM.text || !mkc_seq()) LOG("[duel] menu: %s: the Duel slot and list have no text (blank rows)", !DUM.text ? "sora_hud_menu_text not in this exe" : "camp_seq.bin not loaded");
    }
    return DUM.text && mkc_seq();
}
// one text in the menu frame (PS2 px), the text rows' font and scale (Tears' pl_rows_text / LoK sub_text_rows)
static int dum_quads(SoraHudQuad *q, int n, int cap, const char *txt, float x, float y, uint32_t col) {
    const CampSeq *seq = mkc_seq();
    if (!seq) return n;
    uint8_t msg[64];
    int len = 0;
    for (int c = 0; txt[c] && len < 63; c++) {
        uint8_t b = txt[c] == ' ' ? 0x01 : cs_ascii(seq, txt[c]);
        if (b) msg[len++] = b;
    }
    CsOut o = {q, n, cap};
    static const float W[4] = {1, 1, 1, 1};
    cs_text(seq, &o, msg, len, x, y, 0.8f, W, NULL, NULL);
    for (int i = n; i < o.n; i++) for (int c = 0; c < 4; c++) q[i].col[c] = col;
    return o.n;
}
// slot 2's "Duel" on the 4-row page (row y = 410 - 22 * 4 + 22 * 2 = 366; the label's place x + 10, y - 12 as the text rows; the
// selected row sits 8 px right, KH2's SEL_ST / COL_ST state 0 colours)
static int dum_top_quads(SoraHudQuad *q, int n, int cap) {
    bool sel = M.cursor == 2;
    float x = 28.0f + (sel ? 8.0f : 0.0f) + 10.0f + (float)g_dum_dx, y = 366.0f - 12.0f + (float)g_dum_dy;
    return dum_quads(q, n, cap, "Duel", x, y, sel ? 0x80E6E6E6 : 0x80B4B4B4);
}
#endif
// DUM_TOP_TEXT (abilcmd / items / plimit text rows): a page of ns rows (bottom-aligned) leaves slot 2 in view when it has one row
static int dum_top_text(void *q, int n, int cap, int ns) {
#ifndef SORA_TOTK_NO_CAMP
    if (ns >= 2 || M.shortcut || !dum_slot2()) return n;
    return dum_top_quads((SoraHudQuad *)q, n, cap);
#else
    (void)q, (void)cap, (void)ns;
    return n;
#endif
}
// the exe keeps a menu text set: when ours goes (page 1, a pick, the friend left), an empty set at once, so "Duel" / the list's rows
// are not drawn over slot 2's next label. Only with no other page open (M.sub < 0) or ours: then no other page sends menu text
// this frame (abilcmd's / items' / plimit's pages send theirs only while their own M.sub is open). Key off: DUM.txt is never set.
static void dum_text_gone(void) {
    if (!DUM.txt) return;
    DUM.txt = false;
    if ((M.sub < 0 || M.sub == DU_SUB) && DUM.text) DUM.text(NULL, 0);
}
static void dum_hud_off(void) {   // (LoK dum_hud_off: the list closed, slot 2's label back to 2 "Items", our text gone)
    if (M.sub == DU_SUB) M.sub = -1, M.cursor = 0;
    if (DUM.lab && SMN.top) SMN.top(2, 2);
    DUM.lab = false;
    dum_text_gone();
}
// hud.h g_hud_drive, after the summon menu's (its smn_hud put label 2 on slot 2 for the abilities row): Duel's label 56 + the text
static void dum_hud(void) {
    if (DUM.prev_hud) DUM.prev_hud();
    if (!dum_slot2()) {  // (LoK: the label goes back only with page 1; on page 2 Genie's / the abilities' own label is already there)
        if (!smn_page2()) dum_hud_off();
        else DUM.lab = false, dum_text_gone();
        return;
    }
    if (SMN.top) SMN.top(2, DUM_LABEL), DUM.lab = true;
#ifndef SORA_TOTK_NO_CAMP
    if (M.sub == DU_SUB) {  // (the list's rows: the text rows' look, + "Duel" when one row leaves slot 2 in view)
        DuMenuRow r[DUM_MAX];
        int n = dum_rows_now(r, GetTickCount64());
        if (n < 1 || !dum_text_ok()) { dum_text_gone(); return; }  // (dum_sub_tick closes it)
        int cur = M.sub_cursor >= 0 && M.sub_cursor < n ? M.sub_cursor : 0, nq = 0;
        for (int i = 0; i < n; i++) {
            bool sel = i == cur;
            float y = 410.0f - 22.0f * (float)n + 22.0f * (float)i, x = 28.0f + 16.0f + (sel ? 8.0f : 0.0f) + 10.0f;
            nq = dum_quads(DUM.lok, nq, 256, r[i].text, x, y - 12.0f, r[i].grey ? 0x80787878u : sel ? 0x80E6E6E6u : 0x80B4B4B4u);
        }
        nq = dum_top_text(DUM.lok, nq, 256, n);
        for (int i = 0; i < nq; i++) tc_quad_from_lok(&DUM.q[i], &DUM.lok[i]);
        DUM.text(DUM.q, nq), DUM.txt = true;
        return;
    }
    if (M.sub >= 0) return;  // (another page: its text rows add the "Duel" text while slot 2 shows)
    if (!dum_text_ok()) return;
    int nq = dum_top_quads(DUM.lok, 0, 8);
    for (int i = 0; i < nq; i++) tc_quad_from_lok(&DUM.q[i], &DUM.lok[i]);
    DUM.text(DUM.q, nq), DUM.txt = true;
#endif
}
// magic.h g_mg_page_hook, after the summon menu's smn_page (its slot 2 state = the abilities row's): Duel's slot usable (LoK
// dum_hud_slot) + the list's rows (LoK dum_hud: m->sub 2, the rows' states; Tears' text rows take sub_label 255)
static void dum_page(SoraHudPage *pg) {
    if (DUM.prev_page) DUM.prev_page(pg);
    if (!dum_slot2()) return;
    pg->top_state[2] = 0;
    if (M.sub != DU_SUB) return;
    DuMenuRow r[DUM_MAX];
    int n = dum_rows_now(r, GetTickCount64());
    if (n < 1) { pg->sub = -1, pg->n_sub = 0; return; }  // (dum_sub_tick closes it)
    pg->sub = 2, pg->n_sub = n, pg->sub_cursor = M.sub_cursor >= 0 && M.sub_cursor < n ? M.sub_cursor : 0;
    for (int i = 0; i < n; i++) pg->sub_label[i] = 255, pg->sub_state[i] = r[i].grey ? 5 : 0;
}

// ---- live (du_live_key's chain; LoK smn_live_set's)
static bool dum_live_set(const char *key, int v) {
    if (!strcmp(key, "duelmenu")) {
        if (g_dum == (v != 0)) return true;  // (LoK s290: a rewrite re-applies every line: one line only when it changes)
        g_dum = v != 0;
        if (!g_dum) DUM.pend.act = DUM_NONE;
        LOG("[duel] duelmenu %d (%s)", g_dum, g_dum ? "page 2 (d-pad Left) shows \"Duel\" in slot 2 while a friend is in the room: Ask / Accept / Decline / Cancel / Forfeit"
                                                   : "off: page 2 as before");
    } else if (!strcmp(key, "duelmenux")) g_dum_dx = v < -200 ? -200 : v > 200 ? 200 : v, LOG("[duel] menu: the \"Duel\" text %+d px across", g_dum_dx);
    else if (!strcmp(key, "duelmenuy")) g_dum_dy = v < -200 ? -200 : v > 200 ? 200 : v, LOG("[duel] menu: the \"Duel\" text %+d px down", g_dum_dy);
    else return false;
    return true;
}
// du_init (tnet_frame's first call: summon_init ran at the driver's first update): the chains over the summon menu's. Page 2 is the
// summon menu's (TOTK_SORA_SUMMON_MENU): without it no page 2, no "Duel" (logged)
static void dum_init(void) {
    if (DUM.inited) return;
    DUM.inited = true;
    if (!g_mg_top_tick) { LOG("[duel] menu: no page 2 here (the summon menu is off): no \"Duel\" row"); return; }
    DUM.prev_top = g_mg_top_tick, g_mg_top_tick = dum_top_tick;
    DUM.prev_page = g_mg_page_hook, g_mg_page_hook = dum_page;
    DUM.prev_hud = g_hud_drive, g_hud_drive = dum_hud;
    LOG("[duel] menu: duelmenu %d (page 2's slot 2 \"Duel\" while a friend is in the room; label %d, list M.sub %d); slot labels %s",
        g_dum, DUM_LABEL, DU_SUB, SMN.top ? "found" : "MISSING (sora_hud_menu_top)");
}
