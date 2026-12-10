// Sora in TotK (Tears of the Keyblade), s328 lwtears2: KH2 FM Lingering Will's command lock, glue side. A port of Legend of Kairi's
// runtime/sora_boss_lw5_glue.h (sw-a41 s327 lwlock; the core side, sora_boss_lw5.h, is LoK's own, compiled here). Included by
// sora_totk_heartless.h before sora_totk_lw.h, whose hl_lw_late calls hl_lw5_late for a lwlock-1 one every tick. Key TOTK_SORA_LWLOCK
// (LoK lwlock, default 0): with it 0 nothing here runs and no lock ever happens (lw4's "NOT BUILT" line, as before). A lock needs the
// ROD phase too (TOTK_SORA_LWROD: the rod acts are his only atkp 2050 / 2051 windows), as LoK.
// What it does for a locked Lingering Will (KH2 facts: sora_boss_lw5.h):
//   - Sora's command menu: his KH2 groups (1 Attack / 2 Magic) go to sora_totk_cmdlock.h every tick (cl_hold; 0 when unlocked / dead):
//     the entries grey (state 5) and refuse (error SE), as KH2's command_disable_group / enable_group(0).
//   - the text: KH2's mission_information line, dc.bar 21627 at the lock / 21628 at the unlock (LoK's VERIFIED text), at the top of the
//     screen through the exe's sora_hud_notice (LoK du_text = Tears' rv_text, the camp font). G: shown 3 s (LoK's GUESS).
//   - the prizes: przt 195..198's orbs (HL_LW_LOCK_PRZT, from the bake's "lock") at his feet, as his kill's (hl_pay).
//   - his effects (30 / 31 on Sora, the orbs 32 / 33, 35 at the unlock) + their PAX sounds: only with LoK's lwfx 1 (o->lw.fxon), which
//     Tears has not got (fxon is always 0): hl_lw5_fx returns at once, as LoK's with lwfx 0. They are not baked in LoK either (the
//     owed add-only fx.bin / sfx.bin rebake: hl_lwill_e30 / e31 / e32 / e33 / e35 + SE 394070 / 394071 / 394073).
// Tears differences (LoK -> Tears): Sora's feet = HL.body (LoK g_body), LOG adds its own line end, the text through mkc_seq + TcQuad.
#pragma once

#define HL_LW5_TEXT_MS 3000  // G (LoK): the information bar's time
#define HL_LW5_NQ 160
static struct {
    int fx_sora[HL_MAX], fx_slot[HL_MAX];     // effect 30 / 31 on Sora (handle, HL.fxh slot) per place, -1 none
    int fx_orb[HL_MAX][2], orb_slot[HL_MAX][2];
    char text[64];
    uint64_t text_t0;
    SoraHudQuad q[HL_LW5_NQ];
    TcQuad tq[HL_LW5_NQ];
    int nq;
    bool notice_sent, init;
    void (*notice)(const TcQuad *, int);
} LW5;

static void hl_lw5_init(void) {
    if (LW5.init) return;
    LW5.init = true;
    for (int i = 0; i < HL_MAX; i++) LW5.fx_sora[i] = LW5.fx_slot[i] = -1, LW5.fx_orb[i][0] = LW5.fx_orb[i][1] = LW5.orb_slot[i][0] = LW5.orb_slot[i][1] = -1;
}
// an effect we place ourselves, kept in one of his HL.fxh slots (not bound: hl_fx_follow leaves it; hl_fx_drop kills it with him)
static int hl_lw5_fx(int i, int el, const float at[3], float to_u, int *slot, const char *why) {
    HlObj *o = &HL.o[i];
    *slot = -1;
    if (!o->lw.fxon) return -1;  // (Tears: always; LoK lwfx 0)
    const HlbPax *px = hlb_pax(HL_LWILL, el);
    if (px && px->se > 0) hl_kse(o, px->se, at, why);
    if (hl_kname_id(HL_LWILL, -1 - el, true) < 0) {
        LOG("[heartless] Lingering Will effect %d (%s): not in this fx.bin (the s327 lock effects are not baked yet)", el, why);
        return -1;
    }
    char nm[48];
    snprintf(nm, sizeof nm, "hl_%s_e%d", HL_KINDS[HL_LWILL].file, el);
    int h = sora_fx_event(nm, at, o->face, to_u);
    if (h < 0) return -1;
    for (int f = 0; f < HL_FXN_OF(HL_LWILL); f++)
        if (HL.fxh[i][f] < 0 || !hl_fx_alive(HL.fxh[i][f])) {
            HL.fxh[i][f] = h, HL.fxel[i][f] = el, HL.fxbone[i][f] = -1, HL.fxbound[i][f] = false, HL.fxslot[i][f] = -1, HL.fxmotion[i][f] = false;
            *slot = f;
            break;
        }
    if (g_hl_log) LOG("[heartless] Lingering Will effect %s (%s)", nm, why);
    return h;
}
static bool hl_lw5_fx_ok(int i, int h, int slot) { return h >= 0 && slot >= 0 && HL.fxh[i][slot] == h && hl_fx_alive(h); }
static void hl_lw5_fx_end(int i, int *h, int *slot) {
    if (hl_lw5_fx_ok(i, *h, *slot)) hl_fx_fade(*h, 8), HL.fxh[i][*slot] = -1;
    *h = -1, *slot = -1;
}
static void hl_lw5_fx_move(int h, const float p[3], float yaw) { if (h >= 0 && HL.fx_move) HL.fx_move(h, p, yaw); }
// orb k's point (u): his root + (+-100 cm to the side, 250 cm up) (V L4937 offsets; G: no chase / bob)
static void hl_lw5_orb_at(const HlObj *o, int k, float to_u, float out[3]) {
    float side = k ? -100.0f : 100.0f;
    out[0] = (o->pos[0] + cosf(o->face) * side) * to_u, out[1] = (o->pos[1] + 250.0f) * to_u, out[2] = (o->pos[2] - sinf(o->face) * side) * to_u;
}
static void hl_lw5_say(const char *t) {
    snprintf(LW5.text, sizeof LW5.text, "%s", t);
    LW5.text_t0 = GetTickCount64();
}
#ifndef SORA_TOTK_NO_CAMP
// LoK sora_duel.h du_text (Tears: sora_totk_netrevive.h rv_text, which only the co-op driver has): a centred camp-font line, a box
static void hl_lw5_dutext(CsOut *o, const CampSeq *seq, const char *txt, float cx, float y, float scale, float alpha, bool box) {
    uint8_t m[64];
    int n = 0;
    for (int i = 0; txt[i] && n < 63; i++) {
        uint8_t b = txt[i] == ' ' ? 0x01 : cs_ascii(seq, txt[i]);
        if (b) m[n++] = b;
    }
    if (!n || o->n + n + 1 > o->cap) return;
    float w = 0, h = 0;
    cs_text(seq, NULL, m, n, 0, 0, scale, NULL, &w, &h);
    float x0 = cx - w * 0.5f;
    if (box) {
        SoraHudQuad *b = &o->q[o->n++];
        memset(b, 0, sizeof *b);
        const float bx0 = x0 - 6, bx1 = x0 + w + 6, by0 = y - 3, by1 = y + h + 2;
        b->x[0] = bx0, b->y[0] = by0, b->x[1] = bx1, b->y[1] = by0, b->x[2] = bx0, b->y[2] = by1, b->x[3] = bx1, b->y[3] = by1;
        uint32_t ba = (uint32_t)(0x60 * alpha + 0.5f);
        for (int k = 0; k < 4; k++) b->col[k] = ba << 24;
        b->tex = 2;
    }
    const float tc[4] = {1, 1, 1, alpha};
    cs_text(seq, o, m, n, x0, y, scale, tc, NULL, NULL);
}
#endif
// the information line (sora_hud_notice: one slot; kairi-diag's notice wins, as the revive's / duel's)
static void hl_lw5_text(void) {
    uint64_t now = GetTickCount64();
    bool want = false;
    if (LW5.text_t0 && now < LW5.text_t0 + HL_LW5_TEXT_MS && LW5.text[0]) {
#ifndef SORA_TOTK_NO_CAMP
        if (!LW5.notice) LW5.notice = (void (*)(const TcQuad *, int))(void *)GetProcAddress(GetModuleHandleA(NULL), "sora_hud_notice");
        const CampSeq *seq = LW5.notice && !KDG.shown_kind ? mkc_seq() : NULL;
        if (seq) {
            uint64_t left = LW5.text_t0 + HL_LW5_TEXT_MS - now;
            CsOut q = {LW5.q, 0, HL_LW5_NQ};
            hl_lw5_dutext(&q, seq, LW5.text, 256, 34, 0.5f, left >= 500 ? 1.0f : (float)left / 500.0f, true);
            for (int k = 0; k < q.n; k++) tc_quad_from_lok(&LW5.tq[k], &LW5.q[k]);
            LW5.nq = q.n, want = q.n > 0;
        }
#endif
    } else LW5.text_t0 = 0;
    if (want) {
        if (!LW5.notice_sent) LOG("[heartless] Lingering Will: the information line on screen (%d quads): %s", LW5.nq, LW5.text);
        LW5.notice(LW5.tq, LW5.nq), LW5.notice_sent = true;
    } else if (LW5.notice_sent) {
        if (LW5.notice && !KDG.shown_kind) LW5.notice(NULL, 0);
        LW5.notice_sent = false;
    }
}
static void hl_lw5_prizes(int i, int rows, float to_u) {
    const HlObj *o = &HL.o[i];
    float at[3] = {o->pos[0] * to_u, o->pos[1] * to_u + 0.3f, o->pos[2] * to_u};
    for (int r = 0; r < 4; r++) {
        if (!(rows & (1 << r))) continue;
        const uint8_t *pz = HL_LW_LOCK_PRZT[r];
        LOG("[heartless] Lingering Will #%d: obj_scatter_prize(%d): HP %d small + %d big, MP %d small + %d big orb(s)%s", i, HL_LW5_PRZT0 + r,
            pz[0], pz[1], pz[5], pz[6], !ORB.on ? " (orbs off: none dropped)" : "");
        if (!ORB.on) continue;  // (LoK orb_off_now: Tears has no Roxas)
        for (int n = 0; n < pz[0]; n++) orb_spawn(ORB_HP, 0, 0, at);
        for (int n = 0; n < pz[1]; n++) orb_spawn(ORB_HP, 1, 0, at);
        for (int n = 0; n < pz[5]; n++) orb_spawn(ORB_MP, 0, 0, at);
        for (int n = 0; n < pz[6]; n++) orb_spawn(ORB_MP, 1, 0, at);
    }
}
// Sora's KH2 command groups from every lwlock-1 Lingering Will out (V: the mask the lock threads hold)
static void hl_lw5_hold(void) {
    unsigned m = 0;
    bool any = false;
    for (int j = 0; j < HL_MAX; j++)
        if (HL.o[j].used && HL.o[j].kind == HL_LWILL && HL.o[j].lw.lk) any = true, m |= hl_lw5_groups(&HL.o[j]);
    if (any) cl_hold(m, "Lingering Will");
}

// every tick for a lwlock-1 Lingering Will (from hl_lw_late)
static void hl_lw5_late(int i, float to_u) {
    hl_lw5_init();
    HlObj *o = &HL.o[i];
    HlLwVars *w = &o->lw;
    int e = w->ev5;
    w->ev5 = 0;
    bool atk = w->w12 != 0;
    if (e & HLW5_LOCK) {
        LOG("[heartless] Lingering Will #%d: %s (atkp %d) landed on Sora: COMMAND LOCK %d: %s locked (KH2 %s: W%d 1, command_disable_group(%d)); "
            "gauge 1 %d / %d (enmp 244 health[1] %d %%), hits go to it (collision 23), his HP stays %d / %d", i,
            atk ? "atk_rod_attack" : "atk_rod_magic", atk ? 2050 : 2051, w->lk_n, atk ? "Attack" : "Magic + Items", atk ? "L4680" : "L5856",
            atk ? 12 : 16, atk ? 1 : 2, w->g1, w->g1_max, HL_LW_G1_PCT[0], o->hp, o->hp_max);
        hl_lw5_say("Some commands have been locked. Something must be done.");  // V dc.bar 21627
        float at[3] = {HL.body[0], HL.body[1], HL.body[2]};
        hl_lw5_fx_end(i, &LW5.fx_sora[i], &LW5.fx_slot[i]);
        LW5.fx_sora[i] = hl_lw5_fx(i, atk ? 30 : 31, at, to_u, &LW5.fx_slot[i], "the lock, on Sora");
        for (int k = 0; k < 2; k++) {
            float p[3];
            hl_lw5_orb_at(o, k, to_u, p);
            hl_lw5_fx_end(i, &LW5.fx_orb[i][k], &LW5.orb_slot[i][k]);
            LW5.fx_orb[i][k] = hl_lw5_fx(i, atk ? 32 : 33, p, to_u, &LW5.orb_slot[i][k], "a lock orb");
        }
    }
    if ((e & HLW5_G1) && g_hl_log) LOG("[heartless] Lingering Will #%d: locked: the hit went to gauge 1: %d / %d (his HP stays %d)", i, w->g1, w->g1_max, o->hp);
    if (e & HLW5_REACT)
        LOG("[heartless] Lingering Will #%d: locked: a reaction hit: W20 %d, mode_revenge_boss (KH2 L6854)", i, w->w20);
    if (e & HLW5_ORB)
        LOG("[heartless] Lingering Will #%d: lock orbs left: %s (KH2 L5057: orb 1 goes at half gauge 1, orb 0 at empty)", i,
            w->lk_orbs == 3 ? "both" : w->lk_orbs == 1 ? "orb 0" : w->lk_orbs == 2 ? "orb 1" : "none");
    if (w->lk_prz) hl_lw5_prizes(i, w->lk_prz, to_u), w->lk_prz = 0;
    if (e & HLW5_EMPTY) LOG("[heartless] Lingering Will #%d: gauge 1 empty: W16 0, W20 0 (KH2 L6960)", i);
    if (e & HLW5_UNLOCK) {
        LOG("[heartless] Lingering Will #%d: commands UNLOCKED (KH2 L7421: dc.bar 21628, W12 / W16 0, collision 22 back; "
            "command_enable_group(0)), his HP %d / %d", i, o->hp, o->hp_max);
        hl_lw5_say("All commands have been unlocked.");  // V dc.bar 21628
        float at[3] = {HL.body[0], HL.body[1], HL.body[2]};
        if (LW5.fx_sora[i] >= 0) hl_lw5_fx(i, 35, at, to_u, &(int){-1}, "the unlock, on Sora");
    }
    // the effects follow (or end once he is not locked / dead)
    bool on = hl_lw5_locked(o) && o->act != HLA_DEAD;
    if (!on) {
        hl_lw5_fx_end(i, &LW5.fx_sora[i], &LW5.fx_slot[i]);
        for (int k = 0; k < 2; k++) hl_lw5_fx_end(i, &LW5.fx_orb[i][k], &LW5.orb_slot[i][k]);
    } else {
        float at[3] = {HL.body[0], HL.body[1], HL.body[2]};
        if (hl_lw5_fx_ok(i, LW5.fx_sora[i], LW5.fx_slot[i])) hl_lw5_fx_move(LW5.fx_sora[i], at, o->face);
        for (int k = 0; k < 2; k++) {
            if (!(w->lk_orbs & (1 << k))) { hl_lw5_fx_end(i, &LW5.fx_orb[i][k], &LW5.orb_slot[i][k]); continue; }
            float p[3];
            hl_lw5_orb_at(o, k, to_u, p);
            if (hl_lw5_fx_ok(i, LW5.fx_orb[i][k], LW5.orb_slot[i][k])) hl_lw5_fx_move(LW5.fx_orb[i][k], p, o->face);
        }
    }
    hl_lw5_hold();
    hl_lw5_text();
}
// lab line "lw lock attack | magic | off" (LAB ONLY): the lock as his rod hit would start it / the unlock as gauge 1's end would
static void hl_lw5_line(int li, const char *arg) {
    if (li < 0) { LOG("[heartless] lw lock: no Lingering Will out"); return; }
    HlObj *o = &HL.o[li];
    if (!o->lw.lk) { LOG("[heartless] lw lock: this Lingering Will was made with lwlock 0"); return; }
    if (!strcmp(arg, "off")) {
        if (!hl_lw5_locked(o)) LOG("[heartless] lw lock off: not locked");
        else hl_lw5_unlock(o), LOG("[heartless] lw lock off (LAB): unlocked as gauge 1's end would (no prize)");
        return;
    }
    bool magic = !strcmp(arg, "magic");
    if (!magic && strcmp(arg, "attack")) { LOG("[heartless] lw lock: attack | magic | off"); return; }
    if (!hl_lw5_lock(o, magic)) { LOG("[heartless] lw lock: already locked (KH2 L4593: no second lock while one holds)"); return; }
    o->lw.w216 = !magic, o->lw.w220 = magic;  // (as the rod act that would have landed: V L16792 / L17207)
    LOG("[heartless] lw lock %s (LAB): as atk_rod_%s's hit on Sora", arg, magic ? "magic" : "attack");
}
