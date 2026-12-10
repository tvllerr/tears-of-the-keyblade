// Sora in TotK (Tears of the Keyblade), s325 sephtears: KH2 Final Mix's Sephiroth (obj N_HB630, enmp 140) as Legend of Kairi has
// him (sw-a41 s324 seph1 + seph2, c391d3bf): LoK's glue runtime/sora_boss_seph_glue.h (his events' log lines, the LAB lines
// "seph spawn | clear | diag | flags | hp <pct> | near <cm> | rv <n> | act <name>") + runtime/sora_boss_seph2_glue.h (stage 2: his
// effects / sounds / voices from the install's packs, the shots' effects and hits on Link, a sent-back orb's hit on him, the fire
// wall's pull, the Heartless Angel's strike, KH2's ground rays for his warps). His acts are LoK's core (sora_boss_seph.h /
// sora_boss_seph2.h), compiled here with SORA_HL_HOST_TABLES: every KH2 data-file number comes from the install's bake
// (sora_totk_hlbake.h hlb_seph: his level, element bytes, Get Bonus, mset frames, revenge slots; the kind rows as the others').
// Included by sora_totk_heartless.h (HL, hl_* of the glue) before heartless_late.
// Key TOTK_SORA_SEPH (LoK live key `seph`, default 0 = none of this runs: no Debug row, nothing spawns, the hooks below are never
// set): 1 = stage 1 (seph1: silent, no effects), 2 = stage 2 (seph2). The Debug row "Spawn Sephiroth" (LoK backend 25) only with it.
// Tears differences (LoK -> Tears):
//   - the fire wall's pull: LoK moves Link with linkpos_move (every 2nd world frame). Tears has no position write: the pull is ADDED
//     to the KH2 movement servo's velocity (sora_totk_move.h g_mv_add, this update's cm per KH frame -> m/s), so it moves Link only
//     while Sora's KH2 movement drives him (GUESS port; a hurt reaction / a swim / the move off = no pull that update, logged once).
//     The water / drop hold is LoK's (GUESS BotW rule there too): Link's water depth = his Cct + 0x398 (sora_totk_ghost.h's read,
//     VERIFIED s321), the drop = LoK s325 seph2fix's core rule hl_sp2_pull_ground_ok (the exe's ray 50 / 100 / 150 cm ahead along the
//     pull, KH2's ground ray 200 cm over .. 1200 under: none or more than 100 cm down = held).
//   - the Heartless Angel's "HP to 1": LoK writes Link's life 1 = one quarter heart (LoK's rule: 1 KH2 HP = 1 quarter heart, s270);
//     Tears' sora_totk_link_set_life is in quarter hearts too (sora_totk_heartless.h's hits use the same rule): life -> 1 = one
//     quarter heart, the same mapping. MP 0 + MP Charge (sora_totk_magic.h MP, MpChargeTime) unless Debug Infinite MP.
//   - god mode: Tears' Debug Menu God Mode (sora_totk_camp.h g_tc_god) stops every boss / Heartless hit (hl_atk_hit_ex) and the
//     Angel, as LoK's g_dbm_god.
//   - effects through sora_fx_event by name (hl_seph_e<el>), as the Heartless' hl_fx_start.
#pragma once

static float g_sp2_kh = 1;                       // this update's KH frames (heartless_late sets it)
static int g_sp2_fx[HL_MAX][HL_SP_SHOTS];        // a shot's effect handle + 1 (0 = none)
static uint8_t g_sp2_kind[HL_MAX][HL_SP_SHOTS];  // the shot kind that effect belongs to
static float g_sp2_pv[2];                        // the fire wall's pull this update (cm per KH frame), for the move servo
static unsigned g_sp2_pv_up;                     // (the update it was set in: older = none)
static unsigned g_sp2_pull_n, g_sp2_pull_said, g_sp2_pull_nodrive;
static float g_sp2_pull_sum;                     // (the pull's log line: cm asked since the last one)
static unsigned g_sp2_pull_held;                 // (the pull stopped at water / a drop: logged once until it moves again)
static int g_sp2_vid[64];                        // voice id -> sfx row (-2 = not looked up)
static int (*g_sp2_rd)(uint64_t, void *, uint32_t);   // the exe's sora_totk_mem_read (Link's water depth)

static bool hl_god(void) {   // Tears' Debug Menu God Mode (LoK g_dbm_god)
#ifndef SORA_TOTK_NO_CAMP
    return g_tc_god != 0;
#else
    return false;
#endif
}
static bool hl_inf_mp(void) { return gw_inf_mp(); }   // Debug Menu Infinite MP (LoK dbm_inf_mp)

// (LoK seph1 / seph2 hl_init) the core's ground tests for his warps: the exe's ray down (cm in / out)
static bool hl_sp_ray_down(float x, float z, float top, float bottom, float *y) {
    float to_u = KH_SCALE, a[3] = {x * to_u, top * to_u, z * to_u}, b[3] = {x * to_u, bottom * to_u, z * to_u}, h[3] = {0}, n[3] = {0};
    if (!HL.ray || !HL.ray(a, b, h, n) || n[1] <= 0.3f) return false;
    *y = h[1] / to_u;
    return true;
}
// LoK hl_ground_ray: from 3 u above y_hint to 6 u below it (the spawn's ray rule)
static bool hl_ground_ray(float x, float z, float y_hint, float *y) { return hl_sp_ray_down(x, z, y_hint + 3.0f / KH_SCALE, y_hint - 6.0f / KH_SCALE, y); }
// LoK hl_sp2_ground_ray: KH2's ground ray for bg_get_random_pos (V FUN_1403f4180: from 200 cm over y_hint to 1200 cm under it)
static bool hl_sp2_ground_ray(float x, float z, float y_hint, float *y) { return hl_sp_ray_down(x, z, y_hint + 200.0f, y_hint - 1200.0f, y); }
// LoK hl_sp2_clear_ray: a line between two points (cm) meets nothing (V the sector's line check; G: the game's ray = KH2's bg line)
static bool hl_sp2_clear_ray(const float a_cm[3], const float b_cm[3]) {
    float to_u = KH_SCALE, a[3] = {a_cm[0] * to_u, a_cm[1] * to_u, a_cm[2] * to_u}, b[3] = {b_cm[0] * to_u, b_cm[1] * to_u, b_cm[2] * to_u}, h[3], n[3];
    return !(HL.ray && HL.ray(a, b, h, n));
}
static void hl_seph_hooks(void) {   // (hl_init, seph >= 1 only: the core's hooks stay NULL otherwise, as before)
    g_hl_ground = hl_ground_ray;
    g_hl_ground_kh = hl_sp2_ground_ray, g_hl_clear = hl_sp2_clear_ray;
    g_sp2_rd = (int (*)(uint64_t, void *, uint32_t))(void *)GetProcAddress(GetModuleHandleA(NULL), "sora_totk_mem_read");
}

// Link's water depth (m; 0 dry / unread): his Cct + 0x398 (sora_totk_ghost.h's chain, VERIFIED s321 ghost; LoK link_water_depth)
static uint64_t hl_sp2_q(uint64_t a) {
    uint64_t v = 0;
    return a && g_sp2_rd && g_sp2_rd(a, &v, 8) ? v : 0;
}
static float hl_sp2_water(void) {
    uint64_t st = 0, actor = 0;
    if (!g_sp2_rd || sora_totk_player(&st, &actor) != 1 || !actor) return 0;
    uint64_t cct = hl_sp2_q(hl_sp2_q(hl_sp2_q(hl_sp2_q(hl_sp2_q(actor + 0x228) + 0x50) + 0x20) + 0x10) + 8);
    float d = 0;
    if (!cct || !g_sp2_rd(cct + GH_CCT_DEPTH, &d, 4) || !(d > -10 && d < 100)) return 0;
    return d > 0 ? d : 0;
}
static int hl_link_life(void) {
    int32_t life = -1, mx = -1;
    return sora_totk_link_life(&life, &mx) == 1 ? life : -1;
}

// a voice line of his (V voice/us/battle/sephiroth.win32.scd entry v; the mset trigger 13 / his script's voice calls)
static void hl_seph_voice(int i, int v, const char *why) {
    if (v < 0 || v >= (int)(sizeof g_sp2_vid / sizeof *g_sp2_vid) || !sora_sfx_ready()) return;
    static bool init;
    if (!init) { init = true; for (size_t k = 0; k < sizeof g_sp2_vid / sizeof *g_sp2_vid; k++) g_sp2_vid[k] = -2; }
    if (g_sp2_vid[v] == -2) {
        char nm[24];
        snprintf(nm, sizeof nm, "hl_seph_v%d", v);
        g_sp2_vid[v] = sora_sfx_id(nm);
    }
    const HlObj *o = &HL.o[i];
    if (g_sp2_vid[v] < 0) {
        if (g_hl_log) LOG("[heartless] Sephiroth #%d: voice %d (%s): not in this sfx.bin", i, v, why);
        return;
    }
    float to_u = KH_SCALE, at[3] = {o->pos[0] * to_u, (o->pos[1] + 150.0f) * to_u, o->pos[2] * to_u};
    sora_sfx_play_at(g_sp2_vid[v], 1.0f, at);
    if (g_hl_log) LOG("[heartless] Sephiroth #%d: voice hl_seph_v%d (%s)", i, v, why);
}

// an effect of his PAX at a given point (m), with its record's SE: the Angel's three on Sora, the shots'
static int hl_sp2_fx_at(int i, int el, const float at[3], const char *why) {
    HlObj *o = &HL.o[i];
    const HlbPax *px = hlb_pax(o->kind, el);
    if (px && px->se > 0) hl_kse(o, px->se, at, why);
    if (hl_kname_id(o->kind, -1 - el, true) < 0) {
        if (g_hl_log) LOG("[heartless] Sephiroth effect %d (%s): not in this fx.bin", el, why);
        return -1;
    }
    char nm[48];
    snprintf(nm, sizeof nm, "hl_seph_e%d", el);
    if (g_hl_log) LOG("[heartless] Sephiroth effect %s (%s)", nm, why);
    return sora_fx_event(nm, at, o->face, KH_SCALE);
}
static void hl_sp2_shot_fx_end(int i, int k) {
    int h = g_sp2_fx[i][k] - 1;
    if (h >= 0 && hl_fx_alive(h)) hl_fx_fade(h, 8);
    g_sp2_fx[i][k] = 0, g_sp2_kind[i][k] = 0;
}
static void hl_sp2_fx_drop(int i) {   // (hl_fx_drop / gone: every shot's effect goes with him)
    if (i < 0 || i >= HL_MAX) return;
    for (int k = 0; k < HL_SP_SHOTS; k++) if (g_sp2_fx[i][k]) hl_sp2_shot_fx_end(i, k);
}
// the PAX element of a shot kind (V: the orb = 2 (L6201), the rock = 33 (L7893), its impact = 34 (L8170), a pillar = 4 (L8772))
static int hl_sp2_shot_el(int kind) { return kind == HLSH_FLARE ? 2 : kind == HLSH_ROCK ? 33 : kind == HLSH_IMPACT ? 34 : kind == HLSH_PILLAR ? 4 : -1; }
static const char *hl_sp2_shot_name(int kind) {
    return kind == HLSH_FLARE ? "Shadow Flare orb" : kind == HLSH_ROCK ? "Meteor rock" : kind == HLSH_IMPACT ? "Meteor impact" : kind == HLSH_PILLAR ? "fire wall pillar" : "?";
}
static int hl_sp2_shot_atkp(int kind) { return kind == HLSH_FLARE ? 1170 : kind == HLSH_ROCK ? 1635 : kind == HLSH_IMPACT ? 1637 : kind == HLSH_PILLAR ? 1182 : 0; }

// the Heartless Angel's strike (V L5513: s4 = Sora's HP - 1; attack 1697 (Power 0) strikes; only if s4 > 0: obj_add_hp(-s4) = HP to 1
// and obj_start_mpdrive(1.0) = MP 0 + MP Charge of 1.0 x MpChargeTime, set even over a running charge (V FUN_1403d4a20 ->
// FUN_1403c20a0: charge = total = time, MP = 0). God mode (Debug Menu) / hlclaw 0 = no strike. G: a Guard does not stop it (its
// attack_strike is direct; KH2's answer is Reaction Command 664 Block, skipped by the user's pick). Debug Menu Infinite MP keeps MP.
// Tears: life 1 = one quarter heart (the header's note: LoK's 1 KH2 HP = 1 quarter heart).
static void hl_sp2_angel_hit(int i, float to_u) {
    HlObj *o = &HL.o[i];
    int life = hl_link_life();
    if (life <= 0) return;
    if (hl_god()) { LOG("[heartless] Sephiroth #%d: Heartless Angel strikes: god mode (Debug Menu): no effect on Link", i); return; }
    if (!g_hl_claw) { LOG("[heartless] Sephiroth #%d: Heartless Angel strikes: hlclaw 0 (lab): no effect on Link", i); return; }
    bool wrote = life > 1 && sora_totk_link_set_life(1) >= 0;
    int mp0 = (int)MP.mp;
    bool charge = false;
    if (life > 1 && !hl_inf_mp()) MP.mp = 0, MP.charge = MP.charge_total = g_mp_charge_time, charge = true;
    float from[3] = {o->pos[0] * to_u, o->pos[1] * to_u, o->pos[2] * to_u};
    memcpy(HL.front_from, from, sizeof from), HL.front_at = GetTickCount64();   // (Sora's flinch, as a claw hit)
    HL.nhits_out++;
    LOG("[heartless] Sephiroth #%d: Heartless Angel strikes Link (atkp 1697): life %d -> %d quarter heart(s)%s, MP %d -> %s", i, life, wrote ? 1 : life,
        life <= 1 ? " (already 1: no HP / MP change, V)" : wrote ? "" : " (life write refused)", mp0,
        charge ? "0 + MP Charge" : hl_inf_mp() ? "kept (Debug Menu Infinite MP)" : "kept (Link's life was 1 already: KH2 skips the MP Charge)");
}

// sora_totk_move.h g_mv_add: the fire wall's pull this update (cm per KH frame) on top of the KH2 movement's velocity
static bool hl_sp2_mv_add(float add[2]) {
    if (g_sp2_pv_up + 1 < hl_up() || (!g_sp2_pv[0] && !g_sp2_pv[1])) return false;
    add[0] = g_sp2_pv[0], add[1] = g_sp2_pv[1];
    g_sp2_pull_n++;
    return true;
}

// every update of a stage-2 Sephiroth (after hl_tick): events, script effects, shots, the pull
static void hl_seph2_late(int i, float to_u, int se) {
    HlObj *o = &HL.o[i];
    int e2 = o->sp_ev2;
    o->sp_ev2 = 0;
    float tg[3] = {HL.body[0] / to_u, HL.body[1] / to_u, HL.body[2] / to_u};
    // voices of his script (V: 24 battle_start, 28 walk, 29 phase 1, 32 dead)
    if (se & HLS_VOICE) hl_seph_voice(i, o->sp_voice, "script");
    // the warp's own effect (V PAX 1, flags 7 = bound to bone 161 + its SE 363016; G: both ends of a warp start it)
    if (se & HLS_WARP_OUT) hl_fx_start(i, 1, false, to_u, "warp out");
    if (se & HLS_WARP_IN) hl_fx_start(i, 1, false, to_u, "warp in");
    // his script's effects this tick
    for (int n = 0; n < o->sp_nfx; n++) {
        if (o->sp_fx_sora) {
            float sb[3] = {HL.body[0], HL.body[1], HL.body[2]};
            hl_sp2_fx_at(i, o->sp_fx[n], sb, "Heartless Angel on Sora");
        } else
            hl_fx_start(i, o->sp_fx[n], false, to_u, "script");
    }
    o->sp_nfx = 0, o->sp_fx_sora = false;
    if (e2 & HLS2_ANGEL_HIT) hl_sp2_angel_hit(i, to_u);
    if (e2 & HLS2_PHASE2) LOG("[heartless] Sephiroth #%d: SUPER HARD (W24 2, HP %d/%d): power_up at once (KH2 OBJ_DAMAGE)", i, o->hp, o->hp_max);
    if (e2 & HLS2_POWER_DONE) LOG("[heartless] Sephiroth #%d: power_up over (W68 1): the super hard picks from now on", i);
    if (e2 & HLS2_PICK_FB) LOG("[heartless] Sephiroth #%d: no floor in any sector round Sora: KH2's fallback = the floor under Sora", i);
    if (g_hl_log) {
        if (e2 & HLS2_POWER) LOG("[heartless] Sephiroth #%d: power_up starts (warp out; aura 23..32 at motion 231 frame %.0f)", i, HL_SP_M(POW_T, 160));
        if (e2 & HLS2_ANGEL_FX) LOG("[heartless] Sephiroth #%d: Heartless Angel: effects 20 / 21 / 22 on Sora, the strike in 60 frames", i);
        if (e2 & HLS2_FLARE) LOG("[heartless] Sephiroth #%d: Shadow Flare: %d orbs round Sora", i, o->fl_n);
        if (e2 & HLS2_METEOR) LOG("[heartless] Sephiroth #%d: Meteor: cast point %.0f %.0f %.0f cm (60 rocks from motion 208 frame %.0f)", i, o->pos[0], o->pos[1], o->pos[2], HL_SP_M(MET_T, 104));
        if (e2 & HLS2_METEOR_END) LOG("[heartless] Sephiroth #%d: Meteor over: back at %.0f %.0f %.0f cm", i, o->pos[0], o->pos[1], o->pos[2]);
        if (e2 & HLS2_VAC_ON) LOG("[heartless] Sephiroth #%d: fire wall: the pull is ON (6 cm a frame toward him from 350 cm, out inside 250, within 2000)", i);
        if (e2 & HLS2_VAC_OFF) LOG("[heartless] Sephiroth #%d: fire wall: the pull is off", i);
    }
    // the shots: their effects follow them; new / gone ones
    for (int k = 0; k < HL_SP_SHOTS; k++) {
        HlShot *s = &o->shot[k];
        if (!s->kind) { if (g_sp2_fx[i][k]) hl_sp2_shot_fx_end(i, k); continue; }
        float at[3] = {s->p[0] * to_u, s->p[1] * to_u, s->p[2] * to_u};
        if (g_sp2_kind[i][k] != s->kind) {
            if (g_sp2_fx[i][k]) hl_sp2_shot_fx_end(i, k);
            int h = hl_sp2_fx_at(i, hl_sp2_shot_el(s->kind), at, hl_sp2_shot_name(s->kind));
            g_sp2_kind[i][k] = s->kind, g_sp2_fx[i][k] = h + 1;
        } else if (g_sp2_fx[i][k] && (s->kind == HLSH_FLARE || s->kind == HLSH_ROCK)) {
            int h = g_sp2_fx[i][k] - 1;
            if (!hl_fx_alive(h)) g_sp2_fx[i][k] = 0;
            else if (HL.fx_move) HL.fx_move(h, at, o->face);
        }
    }
    o->shot_ev = 0;
    // their hits on Link (each shot's own atkp; a Guard / Reflect sends a flare orb back at him, V L6686)
    for (int k = 0; k < HL_SP_SHOTS; k++) {
        HlShot *s = &o->shot[k];
        if (!s->kind || !hl_sp2_shot_hits(o, k, tg, KH_SORA_PART_H, KH_SORA_PART_R)) continue;
        int kind = s->kind;
        memcpy(g_hl_room_from, s->p, sizeof g_hl_room_from);
        int r = hl_atk_hit_ex(i, NULL, hl_atkp(hl_kind(o), hl_sp2_shot_atkp(kind)), hl_sp2_shot_name(kind), to_u, HL_HIT_ROOM);
        if (r < 0) continue;   // (no Link / no row: nothing happened)
        if (kind == HLSH_FLARE && (r == HLB_GUARD || r == HLB_REFLECT)) {
            hl_sp2_flare_back(o, k);
            LOG("[heartless] Sephiroth #%d: Shadow Flare orb %d sent back at him (%s)", i, k, hl_block_name(r));
        } else
            hl_sp2_shot_landed(o, k);
    }
    // a sent-back orb on him (V attack 1636 Power 100 Pierce, element 5; G: Sora's Str as his blade's)
    for (int k = 0; k < HL_SP_SHOTS; k++) {
        if (!hl_sp2_back_hits(o, k) || !hl_hittable(o)) continue;
        float from[3] = {o->shot[k].p[0] * to_u, o->shot[k].p[1] * to_u, o->shot[k].p[2] * to_u};
        hl_sp2_shot_end(o, k);
        hl_sp2_shot_fx_end(i, k);
        hl_hit_obj(i, tl_sora_str() + kbt_key_str(), 100, 0, 3, 5, 1636, from, to_u, "his own Shadow Flare orb (sent back)");
        if (!o->used) return;
    }
    // the fire wall's pull (V FUN_1403f9130, per KH frame): this update's velocity add for the move servo (Tears: g_mv_add)
    float mv[2];
    bool pull = hl_sp2_vac_pull(o, tg, mv) && hl_link_life() > 0;
    if (pull) {   // (GUESS adaptation, LoK's: KH2's arena has no water or ledge. The pull stops at water (Link would swim, Sora is not
        // driven, the fight stands still, and the pull would drag him back in each time he climbs out) and at a drop / no floor within
        // 150 cm ahead (LoK s325 seph2fix: the core's hl_sp2_pull_ground_ok, 3 rays 50 / 100 / 150 cm, 100 cm drop)
        const char *why = NULL;
        if (hl_sp2_water() > GH_WET_DEPTH) why = "water";
        else if (!hl_sp2_pull_ground_ok(tg, mv)) why = "a drop or no floor (deep water)";
        if (why) {
            pull = false;
            if (g_hl_log && !g_sp2_pull_held++)
                LOG("[heartless] Sephiroth #%d: fire wall pull held: %s ahead of Link (GUESS rule, LoK's; KH2's arena has none)", i, why);
        } else
            g_sp2_pull_held = 0;
    }
    if (pull) {
        g_sp2_pv[0] = mv[0], g_sp2_pv[1] = mv[1], g_sp2_pv_up = hl_up();
        g_sp2_pull_sum += hypotf(mv[0], mv[1]) * g_sp2_kh;
        if (!MV.drove && !g_sp2_pull_nodrive++)   // (Tears: the pull rides the KH2 movement servo)
            LOG("[heartless] Sephiroth #%d: fire wall pull: Sora's KH2 movement is not driving Link (a reaction / a swim / TOTK_SORA_MOVE 0): no pull "
                "while it is not (Tears GUESS port)", i);
        if (MV.drove) g_sp2_pull_nodrive = 0;
        if (g_hl_log && hl_up() >= g_sp2_pull_said + 60) {   // (about once a second: what the pull asked)
            float dx = o->vac_p[0] - tg[0], dz = o->vac_p[2] - tg[2];
            LOG("[heartless] Sephiroth #%d: fire wall pull: %.0f cm asked in the last %u updates (%u through the move servo), %.0f cm from the vacuum now", i,
                g_sp2_pull_sum, hl_up() - g_sp2_pull_said, g_sp2_pull_n, sqrtf(dx * dx + dz * dz));
            g_sp2_pull_sum = 0, g_sp2_pull_said = hl_up(), g_sp2_pull_n = 0;
        }
    } else
        g_sp2_pv[0] = g_sp2_pv[1] = 0;
}

// (LoK seph1 hl_seph_late) his events' log lines; stage 2 first
static int g_sp_lab_act = -1;   // (LAB ONLY) "seph act <name>": started at his next frame that is not a warp
static void hl_seph_late(int i, float to_u) {
    HlObj *o = &HL.o[i];
    if (g_sp_lab_act >= 0 && !o->nocoll && o->wp_ph != 1 && o->act != HLA_DEAD) {   // (from idle, so no old motion's window / trigger runs on)
        float tg[3] = {HL.body[0] / to_u, HL.body[1] / to_u, HL.body[2] / to_u};
        hl_act_clear(o);
        o->aloft = false, o->air = o->pos[1] > o->floor_y;
        hl_motion(o, HL_MI_OF(o), HLM_IDLE, 0, true);
        hl_act_start(o, HL_MI_OF(o), tg, g_sp_lab_act);
        g_sp_lab_act = -1;
        LOG("[heartless] seph act (LAB): Sephiroth #%d -> act %s", i, hl_act_name(o));
    }
    int se = o->sp_ev;
    o->sp_ev = 0;
    if (o->sp_stage >= 2) {   // stage 2: his effects / sounds / shots / pull / Angel
        hl_seph2_late(i, to_u, se);
        if (!o->used) return;
    }
    if (!se) return;
    if (se & HLS_PHASE)
        LOG("[heartless] Sephiroth #%d: PHASE W24 %d at HP %d/%d (%.0f%%; KH2 OBJ_DAMAGE: under 70%% hard, under 30%% super hard%s; %s)", i,
            o->sp_w24, o->hp, o->hp_max, 100.0f * hl_sp_rate(o), o->sp_w24 == 2 ? " + power_up (stage 2)" : "",
            o->sp_stage >= 2 ? (o->sp_w24 == 2 ? "stage 2: btl_super_hard / rvg_super_hard" : "stage 2: btl_hard / rvg_hard")
                             : "stage 1: btl_normal's picks stand in, GUESS");
    if ((se & HLS_WARP_FAIL))
        LOG("[heartless] Sephiroth #%d: warp found no floor in 8 tries round Sora: he comes back where he was (GUESS)", i);
    if (!g_hl_log) return;
    if ((se & HLS_VOICE) && o->sp_stage < 2) LOG("[heartless] Sephiroth #%d: voice %d (KH2 script; no sound in stage 1)", i, o->sp_voice);
    if (se & HLS_WARP_OUT) LOG("[heartless] Sephiroth #%d: warp out (act %s; no hits / no lock for %.0f frames)", i, hl_act_name(o), HL_SP_WARP_T);
    if (se & HLS_WARP_IN)
        LOG("[heartless] Sephiroth #%d: warp in at %.0f %.0f %.0f cm, %.0f cm from Sora%s, %+.0f cm vs Sora's feet (act %s)", i, o->pos[0],
            o->pos[1], o->pos[2], o->tgt_d, o->aloft ? ", flying (KH2 air pick: 100 cm under Sora's feet, kept over the floor)" : "",
            o->pos[1] - HL.body[1] / to_u, hl_act_name(o));   // (LoK s325 lw3: KH2 y points down; was "100 cm up in the air")
    if (se & HLS_AIR) LOG("[heartless] Sephiroth #%d: the upper hit Sora (OBJ_ATTACK atkp 1145): atk_air_slash, up to %d repeats while he is in the air",
                          i, o->sp_air_n);
    if (se & HLS_LIGHT) LOG("[heartless] Sephiroth #%d: atk_split_flash's light (KH2 effect: stage 2)", i);
}

// (LoK seph1 / seph2 hl_seph_line) the LAB lines "seph ..." (Tears: through the test aid TOTK_SORA_HL_TEST only)
static bool hl_seph_line(const char *b) {
    int si = hl_kind_out(HL_SEPH);
    if (!strcmp(b, "spawn")) hl_spawn_live(HL_SEPH, 1);
    else if (!strcmp(b, "clear")) hl_remove_kind(HL_SEPH, "seph clear");
    else if (!strncmp(b, "hp ", 3)) {   // (LAB ONLY) his HP to <pct> % of max (the phases at 70 / 30 %, a kill)
        if (si < 0) LOG("[heartless] seph hp: no Sephiroth out");
        else {
            int was = HL.o[si].hp;
            hl_dt_set_pct(&HL.o[si], (float)atof(b + 3));
            LOG("[heartless] seph hp (LAB): Sephiroth HP %d -> %d / %d (%.0f%%; the phase moves on his next hit)", was, HL.o[si].hp, HL.o[si].hp_max,
                100.0f * hl_sp_rate(&HL.o[si]));
        }
    } else if (!strncmp(b, "act ", 4)) {   // (LAB ONLY) start one of his acts now by its KH2 name (stage 2's magic in a lab)
        int a = -1;
        for (int k = 0; k < HLA_LW_SWORD && a < 0; k++) if (HL_ACT_NAME[k] && !strcmp(HL_ACT_NAME[k], b + 4)) a = k;   // (his names only: Lingering Will's come after)
        if (si < 0) LOG("[heartless] seph act: no Sephiroth out");
        else if (a < 0) LOG("[heartless] seph act: no act \"%s\" (e.g. atk_hless_angel, atk_shadow_flare_s / _l, atk_meteor, atk_faiga_wall, power_up)", b + 4);
        else if (a >= HLA_SP_RVG_HARD && HL.o[si].sp_stage < 2) LOG("[heartless] seph act: %s is stage 2's (this Sephiroth is stage %d)", b + 4, HL.o[si].sp_stage);
        else g_sp_lab_act = a, LOG("[heartless] seph act (LAB): Sephiroth #%d: act %s next (once he is not warping)", si, b + 4);
    } else if (!strncmp(b, "near ", 5)) {   // (LAB ONLY) put him <cm> ahead of Sora, facing him
        if (si < 0) LOG("[heartless] seph near: no Sephiroth out");
        else {
            HlObj *o = &HL.o[si];
            float to_u = KH_SCALE, cm = (float)atof(b + 5);
            o->pos[0] = HL.body[0] / to_u + sinf(S.face) * cm, o->pos[2] = HL.body[2] / to_u + cosf(S.face) * cm;
            o->pos[1] = HL.body[1] / to_u, o->aloft = false, HL.ray_y[si] = HL.body[1], HL.ray_ok[si] = false;
            o->face = hl_wrap(S.face + HL_PI);
            LOG("[heartless] seph near (LAB): Sephiroth %.0f cm ahead of Sora, facing him", cm);
        }
    } else if (!strncmp(b, "rv ", 3)) {   // (LAB ONLY) his revenge count (limit 100)
        if (si < 0) LOG("[heartless] seph rv: no Sephiroth out");
        else hl_dt_set_rv(&HL.o[si], (float)atof(b + 3)), LOG("[heartless] seph rv (LAB): revenge count %.0f / limit %.0f", HL.o[si].rv, HL.o[si].rv_lim);
    } else if (!strcmp(b, "flags")) {
        LOG("[heartless] seph flags: bossdone 0x%x (Sephiroth %s), Drive max %d bars (boss Drive ups %d)", BS.done,
            BS.done & bss_bit(BSS_SEPH) ? "beaten: no Get Bonus again" : "not beaten", dg_max(), bss_drive_ups(BS.done));
    } else if (!strcmp(b, "diag")) {
        if (si < 0) LOG("[heartless] seph diag: seph %d, no Sephiroth out", g_seph);
        else {
            const HlObj *o = &HL.o[si];
            LOG("[heartless] seph diag #%d: Sephiroth act %s (queue %d), motion %d frame %.0f, HP %d/%d (%.0f%%), LV%d, %.0f cm from Sora%s%s, "
                "W16 %d W20 %d W24 %d, revenge %.0f / %.0f (%d so far), alpha %.2f; stage %d (W60 %d W68 %d, %d shots out%s)", si,
                hl_act_name(o), o->nq, o->slot, o->clock, o->hp, o->hp_max, 100.0f * hl_sp_rate(o), o->level, o->tgt_d,
                o->aloft ? ", in the air" : "", o->nocoll ? ", warping" : "", o->sp_w16, o->sp_w20, o->sp_w24, o->rv, o->rv_lim, o->rv_n,
                o->alpha, o->sp_stage, o->sp_w60, o->sp_w68, hl_sp2_shots_live(o, 0), o->vac ? ", fire wall pull ON" : "");
        }
    } else LOG("[heartless] live: \"seph %s\"? (seph spawn | clear | diag | flags | hp <pct> | near <cm> | rv <n> | act <name>)", b);
    return true;
}
