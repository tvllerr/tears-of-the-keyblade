// Sora in TotK (Tears of the Keyblade), s325 lwtears: KH2 FM Lingering Will's glue past the Heartless' (LoK sw-a41
// runtime/sora_boss_lw_glue.h, s324 lw1: the log lines of his acts' events (the core's o->lw.ev, sora_boss_lw.h) and the live lines
// "lw spawn | clear | diag | flags | hp <pct> | near <cm> | rv <n> | act <name>", here only through the test aid TOTK_SORA_HL_TEST).
// Included by sora_totk_heartless.h before heartless_late (HL, hl_* of the glue; LoK's core sora_boss_lw.h does the acts).
// Key TOTK_SORA_LW (default 0): with it 0 nothing here runs (no Lingering Will can be out; the lines say so).
// Tears differences (LoK -> Tears): Link's feet = HL.body (LoK g_body), KH units = KH_SCALE (LoK 0.01 * g_k), LOG adds its own line end.
// (s328 lwtears2) + LoK s325 lw4's ROD (key TOTK_SORA_LWROD, glue sora_totk_lw4.h) and s327 lwlock's command lock (TOTK_SORA_LWLOCK,
// glue sora_totk_lw5.h + sora_totk_cmdlock.h): hl_lw_late calls their glue for a lwrod-1 / lwlock-1 one, the lines "lw modes <a> <b>
// <c>", "lw lock attack|magic|off", "lw act" with the ROD acts, and "lw diag"'s ROD / lock parts (LoK sora_boss_lw_glue.h, sw-a41
// 0bdf40f5). Both keys 0 (default): every line below as before.
// (s328 lwsh) + LoK s325 lw2's SUPER_HARD (key TOTK_SORA_LWSH, default 0): hl_lw_late's hl_lw2_late (sora_totk_lw4.h) logs its events,
// "lw act atk_super_sword | atk_knuckle_combo" runs for a lwsh-1 one, "lw diag" names it; the rays below serve its warps too.
#pragma once

static const char *hl_lw_mode_s(int m) { return m >= 0 && m < 4 ? HL_LW_MODE_NAME[m] : m == 4 ? "SUPER_HARD (not built)" : "?"; }

// (s328 lwtears2) the core's hooks for his ROD warps (LoK hl_init: g_hl_lw_ground / g_hl_lw_clear = the seph2 rays; Tears sets them only
// for a lwrod-1 run, as hl_seph_hooks: lwrod 0 = the core's hooks stay NULL, as before; s328 lwsh: or a lwsh-1 run, his desperation's
// air / ground picks + the knuckle combo's warp)
static void hl_lw_hooks(void) { g_hl_lw_ground = hl_sp2_ground_ray, g_hl_lw_clear = hl_sp2_clear_ray; }

static void hl_lw_late(int i, float to_u) {
    HlObj *o = &HL.o[i];
    if (o->lw.sh || o->lw.rod) hl_lw2_late(i);  // (LoK s325 lw2; s325 lw4: the rod's warps / effects / skipped acts use lw2's events)
    if (o->lw.rod) hl_lw4_late(i);               // (s328 lwtears2, LoK s325 lw4)
    if (o->lw.lk) hl_lw5_late(i, to_u);          // (s328 lwtears2, LoK s327 lwlock: the command lock's menu groups, text, prizes, effects)
    int e = o->lw.ev;
    o->lw.ev = 0;
    (void)to_u;
    if (!e) return;
    HlLwVars *w = &o->lw;
    if (e & HLW_MODES)
        LOG("[heartless] Lingering Will #%d: battle_start: weapon modes NORMAL %d %s / HARD %d %s / SUPER_HARD %d %s (KH2 random pick, W160 / "
            "W164 / W168); wait %.0f frames", i, w->mode[0], hl_lw_mode_s(w->mode[0]), w->mode[1], hl_lw_mode_s(w->mode[1]), w->mode[2],
            hl_lw_mode_s(w->mode[2]), o->timer);
    if (e & HLW_PHASE)
        LOG("[heartless] Lingering Will #%d: PHASE W24 %d at HP %d/%d (%.0f%%; KH2 OBJ_DAMAGE: under 70%% hard = W164's mode, under 40%% "
            "super hard; karma limit 5 until the next mode_battle_boss)", i, w->w24, o->hp, o->hp_max, 100.0f * hl_lw_rate(o));
    if (e & HLW_STANDIN)
        LOG("[heartless] Lingering Will #%d: act %s wants %s: NOT BUILT (stage 1), SWORD & KNUCKLE's brain stands in (GUESS)", i,
            hl_act_name(o), hl_lw_mode_s(w->standin));
    if (!g_hl_log) return;
    if (e & HLW_KARMA) LOG("[heartless] Lingering Will #%d: karma limit %.0f -> %.0f", i, w->rv_lim_was, o->rv_lim);
    if (e & HLW_JAB) LOG("[heartless] Lingering Will #%d: the knuckle's jab (atkp 1943) landed: W192 1 (its ranges 2 / 3 chase Sora)", i);
    if (e & HLW_HS_END)
        LOG("[heartless] Lingering Will #%d: %s over (%s), %.0f cm from Sora, %.0f cm up", i, HL_LW_HS[w->hs].name,
            w->stop_why == 1 ? "near him" : w->stop_why == 2 ? "too far" : w->stop_why == 3 ? "time" : "motion", o->tgt_d, o->pos[1] - o->floor_y);
    if (e & HLW_JUMP) LOG("[heartless] Lingering Will #%d: move_jump: obj_hop %.0f cm high, %.0f cm from Sora", i, w->sp, o->tgt_d);
    if (e & HLW_LAND) LOG("[heartless] Lingering Will #%d: move_jump landed, %.0f cm from Sora", i, o->tgt_d);
}

static bool hl_lw_line(const char *b) {
    int li = hl_kind_out(HL_LWILL);
    if (!strcmp(b, "spawn")) hl_spawn_live(HL_LWILL, 1);
    else if (!strcmp(b, "clear")) hl_remove_kind(HL_LWILL, "lw clear");
    else if (!strncmp(b, "hp ", 3)) {   // (LAB ONLY) his HP to <pct> % of max (the phases at 70 / 40 %, a kill)
        if (li < 0) LOG("[heartless] lw hp: no Lingering Will out");
        else {
            int was = HL.o[li].hp;
            hl_dt_set_pct(&HL.o[li], (float)atof(b + 3));
            LOG("[heartless] lw hp (LAB): Lingering Will HP %d -> %d / %d (%.0f%%; the phase moves on his next hit)", was, HL.o[li].hp,
                HL.o[li].hp_max, 100.0f * hl_lw_rate(&HL.o[li]));
        }
    } else if (!strncmp(b, "near ", 5)) {   // (LAB ONLY) put him <cm> ahead of Sora, on Sora's floor, facing him (Link is never moved)
        if (li < 0) LOG("[heartless] lw near: no Lingering Will out");
        else {
            HlObj *o = &HL.o[li];
            float to_u = KH_SCALE, cm = (float)atof(b + 5);
            o->pos[0] = HL.body[0] / to_u + sinf(S.face) * cm, o->pos[2] = HL.body[2] / to_u + cosf(S.face) * cm;
            o->pos[1] = HL.body[1] / to_u, o->aloft = false, o->air = false, HL.ray_y[li] = HL.body[1], HL.ray_ok[li] = false;
            o->face = hl_wrap(S.face + HL_PI);
            LOG("[heartless] lw near (LAB): Lingering Will %.0f cm ahead of Sora, facing him", cm);
        }
    } else if (!strncmp(b, "modes ", 6)) {  // (s328 lwtears2, LoK s325 lw4, LAB ONLY) his three weapon modes (NORMAL / HARD / SUPER_HARD's
        // W160 / W164 / W168, 0 S&K, 1 B&B, 2 ROD, 3 WAVE; three different, as KH2's pick), so a lab meets a ROD phase without re-rolling spawns
        int m[3] = {-1, -1, -1};
        if (li < 0) LOG("[heartless] lw modes: no Lingering Will out");
        else if (sscanf(b + 6, "%d %d %d", &m[0], &m[1], &m[2]) != 3 || m[0] < 0 || m[0] > 3 || m[1] < 0 || m[1] > 3 || m[2] < 0 ||
                 m[2] > 3 || m[0] == m[1] || m[1] == m[2] || m[0] == m[2])
            LOG("[heartless] lw modes: three DIFFERENT modes 0..3 (0 S&K, 1 B&B, 2 ROD, 3 WAVE)");
        else {
            HlObj *o = &HL.o[li];
            for (int k = 0; k < 3; k++) o->lw.mode[k] = m[k];
            LOG("[heartless] lw modes (LAB): NORMAL %s / HARD %s / SUPER_HARD %s (his next brain pick)", hl_lw_mode_s(m[0]), hl_lw_mode_s(m[1]),
                hl_lw_mode_s(m[2]));
        }
    } else if (!strncmp(b, "lock ", 5)) {  // (s328 lwtears2, LoK s327 lwlock, LAB ONLY) lock / unlock as his rod hit / gauge 1's end would
        hl_lw5_line(li, b + 5);
    } else if (!strncmp(b, "rv ", 3)) {   // (LAB ONLY) his revenge count (limit 200)
        if (li < 0) LOG("[heartless] lw rv: no Lingering Will out");
        else hl_dt_set_rv(&HL.o[li], (float)atof(b + 3)), LOG("[heartless] lw rv (LAB): revenge count %.0f / limit %.0f", HL.o[li].rv, HL.o[li].rv_lim);
    } else if (!strncmp(b, "act ", 4)) {   // (LAB ONLY) start one of his acts now by its KH2 name (the brain picks again after it)
        if (li < 0) LOG("[heartless] lw act: no Lingering Will out");
        else {
            int a = -1;
            for (int k = HLA_LW_SWORD; k <= HLA_LW_IDLE_WAIT; k++) if (!strcmp(HL_ACT_NAME[k], b + 4)) a = k;
            if (!strcmp(b + 4, "move_target")) a = HLA_MOVE_TARGET;
            bool sh_act = !strcmp(b + 4, "atk_super_sword") || !strcmp(b + 4, "atk_knuckle_combo");  // (LoK s325 lw2)
            if (sh_act) a = !strcmp(b + 4, "atk_super_sword") ? HLA_LW_SUPER_SWORD : HLA_LW_KNUCKLE_C;
            int rod_a = -1;  // (s328 lwtears2, LoK s325 lw4) the ROD mode's acts
            for (int k = HLA_LW_HS4; k <= HLA_LW_HS5_C; k++) if (!strcmp(HL_ACT_NAME[k], b + 4)) rod_a = k;
            if (!strcmp(b + 4, "atk_rod_attack")) rod_a = HL_LW4_ATK;
            if (!strcmp(b + 4, "atk_rod_magic")) rod_a = HL_LW4_MAGIC;
            if (rod_a >= 0) a = rod_a;
            if (rod_a >= 0 && !HL.o[li].lw.rod) LOG("[heartless] lw act: %s is the ROD mode's: this Lingering Will was made with lwrod 0", b + 4);
            else if (sh_act && !HL.o[li].lw.sh) LOG("[heartless] lw act: %s is SUPER_HARD's (stage 2): this Lingering Will was made with lwsh 0", b + 4);
            else if (a < 0) LOG("[heartless] lw act: \"%s\"? (atk_sword | atk_sword_end | atk_whip | atk_knuckle | highspeed_move[2|3][_combo] | move_target | move_jump | idle_wait | atk_super_sword | atk_knuckle_combo | atk_rod_attack | atk_rod_magic | highspeed_move4|5[_combo])", b + 4);
            else {
                float to_u = KH_SCALE, tg[3] = {HL.body[0] / to_u, HL.body[1] / to_u, HL.body[2] / to_u};
                HlObj *o = &HL.o[li];
                hl_act_clear(o);
                hl_act_start(o, HL_MI_OF(o), tg, a);
                LOG("[heartless] lw act (LAB): Lingering Will starts %s now", HL_ACT_NAME[a]);
            }
        }
    } else if (!strcmp(b, "flags")) {
        LOG("[heartless] lw flags: bossdone 0x%x (Lingering Will %s), Drive max %d bars (boss Drive ups %d)", BS.done,
            BS.done & bss_bit(BSS_LW) ? "beaten: no Get Bonus again" : "not beaten", dg_max(), bss_drive_ups(BS.done));
    } else if (!strcmp(b, "diag")) {
        if (li < 0) LOG("[heartless] lw diag: lw %d, no Lingering Will out", g_lw);
        else {
            const HlObj *o = &HL.o[li];
            LOG("[heartless] lw diag #%d: Lingering Will act %s (queue %d), motion %d frame %.0f, HP %d/%d (%.0f%%), LV%d, %.0f cm from Sora, "
                "%.0f cm up%s, W16 %d W20 %d W24 %d, modes %d/%d/%d, revenge %.0f / %.0f (%d so far)%s%s", li, hl_act_name(o), o->nq, o->slot,
                o->clock, o->hp, o->hp_max, 100.0f * hl_lw_rate(o), o->level, o->tgt_d, o->pos[1] - o->floor_y, o->aloft ? ", flying" : o->air ? ", falling" : "",
                o->lw.w16, o->lw.w20, o->lw.w24, o->lw.mode[0], o->lw.mode[1], o->lw.mode[2], o->rv, o->rv_lim, o->rv_n,
                o->lw.sh ? ", SUPER_HARD built (lwsh 1)" : "", o->lw.rod ? ", ROD built (lwrod 1)" : "");  // (s328 lwtears2, LoK s325 lw2 / lw4)
            if (o->lw.lk)  // (s328 lwtears2, LoK s327 lwlock)
                LOG("[heartless] lw diag #%d: command lock (lwlock 1): %s, gauge 1 %d / %d, orbs 0x%x, %d lock(s), Sora's groups 0x%X", li,
                    o->lw.w12 ? "Attack LOCKED (W12)" : o->lw.wg16 ? "Magic LOCKED (W16)" : "not locked", o->lw.g1, o->lw.g1_max, o->lw.lk_orbs,
                    o->lw.lk_n, cl_mask());
        }
    } else LOG("[heartless] live: \"lw %s\"? (lw spawn | clear | diag | flags | hp <pct> | near <cm> | rv <n> | act <name> | modes <a> <b> <c> | lock attack|magic|off)", b);
    return true;
}
