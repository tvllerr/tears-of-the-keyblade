// Sora in TotK (Tears of the Keyblade), s324 dttears: Dark Thorn's glue past the Heartless' (LoK sw-a41 runtime/sora_heartless.h
// s324 boss1: the dark orbs hl_orb_fx / hl_orbs_late / hl_orbs_drop; runtime/sora_boss_room_glue.h s324 boss3: the ballroom acts'
// chandelier, Sora held on the claw and thrown, the spin's hits and its Guard / Reflect -> chandelier_ref, the LAB lines).
// Included by sora_totk_heartless.h (HL, hl_* of the glue; LoK's core sora_boss_core.h / sora_boss_room.h does the acts).
// bossroom 0 (TOTK_SORA_BOSSROOM, default): hl_room_load loads nothing, every Dark Thorn spawns with dt_room 0, hl_room_late returns
// at once = LoK's boss2 Dark Thorn exactly.
// Tears differences (LoK -> Tears):
//   - Link held on the claw / thrown: LoK moves him with linkpos_move (the goto hold, every 2nd world frame, velocity 0). Tears has no
//     position write: a velocity servo through the exe's sora_totk_set_velocity / _y (the Cct step, as sora_totk_sumlimit.h's root
//     steps): each update the speed that reaches the wanted place in one update (GUESS port, capped HL_ROOM_VMAX). No servo in the exe
//     = he is not moved (the log says so); the hits / acts stay LoK's.
//   - his capture pose: LoK's stand-in = his blow 16 (play + SP_DAMAGE); Tears: sora_totk_hurt.h hurt_start(MOT_BLOW_FRONT), its
//     reaction then plays out as any blow (needs TOTK_SORA_HURT on).
//   - effects through sora_fx_event by name (hl_dthorn_e<el>, the install's fx.bin rows), as the Heartless' hl_fx_start.
#pragma once

// ---- (LoK s324 boss1) Dark Thorn's orbs: the puddle (PAX 1) and the orb (PAX 2) effects follow each orb; its attack (atkp 412) on Sora
static int g_hl_orbfx[HL_MAX][HL_DT_ORBS];   // the effect handle + 1 (0 = none)
static void hl_orb_fx_end(int i, int k) {
    int h = g_hl_orbfx[i][k] - 1;
    if (h >= 0 && hl_fx_alive(h)) hl_fx_fade(h, 8);
    g_hl_orbfx[i][k] = 0;
}
static void hl_orb_fx(int i, int k, int el, float to_u) {
    HlObj *o = &HL.o[i];
    hl_orb_fx_end(i, k);
    float at[3] = {o->orb[k].p[0] * to_u, o->orb[k].p[1] * to_u, o->orb[k].p[2] * to_u};
    const HlbPax *px = hlb_pax(o->kind, el);
    char why[32];
    snprintf(why, sizeof why, "orb %d", k);
    if (px && px->se > 0) hl_kse(o, px->se, at, why);
    if (hl_kname_id(o->kind, -1 - el, true) < 0) return;
    char nm[48];
    snprintf(nm, sizeof nm, "hl_%s_e%d", HL_KINDS[o->kind].file, el);
    int h = sora_fx_event(nm, at, o->face, to_u);
    if (h >= 0) g_hl_orbfx[i][k] = h + 1;
}
static void hl_orbs_late(int i, float to_u, const float tg[3]) {
    HlObj *o = &HL.o[i];
    for (int k = 0; k < HL_DT_ORBS; k++) {
        if (o->orb_ev & (1 << k)) {
            int ph = o->orb[k].ph;
            if (ph == HL_ORB_PUDDLE) hl_orb_fx(i, k, 1, to_u);
            else if (ph == HL_ORB_CHARGE) hl_orb_fx(i, k, 2, to_u);
            else if (ph == HL_ORB_OFF) hl_orb_fx_end(i, k);
            if (g_hl_log) LOG("[heartless] Dark Thorn #%d: orb %d %s at %.0f %.0f %.0f cm", i, k,
                              ph == HL_ORB_PUDDLE ? "puddle (effect 1)" : ph == HL_ORB_CHARGE ? "orb (effect 2, atkp 412 on)" : ph == HL_ORB_RISE ? "rises" : ph == HL_ORB_FLY ? "flies at Sora" : "over",
                              o->orb[k].p[0], o->orb[k].p[1], o->orb[k].p[2]);
        }
        int h = g_hl_orbfx[i][k] - 1;
        if (h >= 0 && o->orb[k].ph >= HL_ORB_CHARGE) {
            if (!hl_fx_alive(h)) g_hl_orbfx[i][k] = 0;
            else if (HL.fx_move) {
                float at[3] = {o->orb[k].p[0] * to_u, o->orb[k].p[1] * to_u, o->orb[k].p[2] * to_u};
                HL.fx_move(h, at, o->face);
            }
        }
        if (o->act != HLA_DEAD && hl_dt_orb_hits(o, k, tg, KH_SORA_PART_H, KH_SORA_PART_R)) {
            hl_atk_hit_ex(i, NULL, hl_atkp(hl_kind(o), 412), "dark orb", to_u, k);
            if (!o->orb[k].ph) hl_orb_fx_end(i, k);
        }
    }
}
static void hl_orbs_drop(int i) {
    for (int k = 0; k < HL_DT_ORBS; k++) if (g_hl_orbfx[i][k]) hl_orb_fx_end(i, k);
}

// ---- (LoK s324 boss3, sora_boss_room_glue.h) the ballroom acts
#define HL_ROOM_THROW_MAX 120.0f    // GUESS (LoK): KH frames Sora flies at the throw point before he is let go without the wall hit
#define HL_ROOM_THROW_STUCK 300.0f  // GUESS (LoK): his body this far (cm) behind the flight's place = he hit something (the ground): the hit
#define HL_ROOM_VMAX 40.0f          // GUESS (Tears): the servo's top speed, m/s (LoK's hold has none: a position write)

static struct {
    bool tried;
    int id;                 // the chandelier's draw actor (0 = none, -1 = refused / failed)
    Mot mots[24];
    int nmots;
    bool shown;
    bool said_novel;        // (Tears: "no velocity servo" said once)
    bool said_behind;       // (s334 tbossbrain: "not carried behind our menu" said once)
    float fly[3];           // the throw: the flight's place now (cm)
    float fly_t;            // its KH frames so far
    int cw_was;
    float ch_pose[64 * 12]; // the chandelier's bones (the spin's bone 12)
} HLRM;

static const Mot *hr_mot(int slot) { return mot_find(HLRM.mots, HLRM.nmots, slot); }
static int hr_mi_frames(void *c, int slot) { (void)c; const Mot *m = hr_mot(slot); return m ? m->frames : 0; }
static int hr_mi_loop(void *c, int slot) { (void)c; const Mot *m = hr_mot(slot); return m ? m->loop : 0; }
static bool hr_mi_root(void *c, int slot, float c0, float c1, float d[3]) {
    (void)c;
    const Mot *m = hr_mot(slot);
    if (!m || !m->root) return false;
    float a[3], b[3];
    hl_mot_root(m, c0, a), hl_mot_root(m, c1, b);
    d[0] = b[0] - a[0], d[1] = b[1] - a[1], d[2] = b[2] - a[2];
    return true;
}
static bool hr_mi_root_at(void *c, int slot, float t, float p[3]) {
    (void)c;
    const Mot *m = hr_mot(slot);
    if (!m || !m->root) return false;
    hl_mot_root(m, t, p);
    return true;
}
static const HlMotIf HLRM_MI = {NULL, hr_mi_frames, hr_mi_loop, hr_mi_root, hr_mi_root_at};

// the chandelier's bake: once, at a Dark Thorn spawn with bossroom 1 (~1.6 MB). None = down_shock_start keeps boss1's stand-in.
static bool hl_room_load(void) {
    if (!g_hl_dt_room) return false;
    if (HLRM.tried) return HLRM.id > 0;
    HLRM.tried = true;
    hl_init();
    if (!HL.load || !HL.pose || !HL.off || !HL.bones || !HL.slot_pose) { HLRM.id = -1; return false; }
    // Dark Thorn's own pose bake must hold the ride's motions (LoK's s324 boss3 dthorn_pose.bin: + 159 160 161 162 206 207)
    if (!hl_data(HL_DTHORN)) { HLRM.tried = false; return false; }   // (no Dark Thorn either: its spawn says why; try again next spawn)
    if (!HL.slot_pose(HL.actor[HL_DTHORN][0], 207, 0, g_hl_cur)) {
        HLRM.id = -1;
        LOG("[heartless] bossroom: Dark Thorn's pose bake has no motion 207 (an older bake; run the installer's heartless step): no chandelier, down_shock_start = atk_rip");
        return false;
    }
    int cap = HL.cap ? HL.cap() : 0, used = hl_actors_used();
    if (cap && cap - used <= g_of_reserve + 1) {   // (+1: Dark Thorn's own actor comes next)
        HLRM.id = -1;
        LOG("[heartless] bossroom: %d of %d draw actors in use (%d stay free): no chandelier (down_shock_start = atk_rip)", used, cap, g_of_reserve);
        return false;
    }
    char mp[512], pp[512], mo[512];
    snprintf(mp, sizeof mp, "%s/chand_model.bin", HL.dir);
    snprintf(pp, sizeof pp, "%s/chand_pose.bin", HL.dir);
    snprintf(mo, sizeof mo, "%s/chand_motion.bin", HL.dir);
    HLRM.nmots = mot_file_load(mo, HLRM.mots, (int)(sizeof HLRM.mots / sizeof HLRM.mots[0]));
    int id = HLRM.nmots > 0 ? HL.load(mp, pp) : 0;
    if (id <= 0) {
        HLRM.id = -1;
        LOG("[heartless] bossroom: no chandelier bake (%s, %d motion slots; run the installer's heartless step): down_shock_start = atk_rip", mp, HLRM.nmots);
        return false;
    }
    HLRM.id = id;
    if (HL.shape) HL.shape(id, 0.40f, 0, 0, 0);
    g_hl_ch_mi = &HLRM_MI;
    LOG("[heartless] bossroom: chandelier F_BB050 bake: draw actor %d, %d bones, %d motion slots (%s)", id, HL.bones(id), HLRM.nmots, HL.dir);
    return true;
}
static void hl_room_off(void) {
    if (HLRM.shown && HLRM.id > 0 && HL.off) HL.off(HLRM.id);
    HLRM.shown = false;
}
static void hl_room_unload(void) {   // (the driver unloads: its actor off)
    hl_room_off();
    if (HLRM.id > 0 && HL.off) HL.off(HLRM.id);
}

// Link to want (m) this update: LoK's goto hold (linkpos_move every 2nd world frame, velocity 0) as Tears' velocity servo (GUESS port)
static void hl_room_hold(const float want[3], float kh) {
    if (g_hl_behind) {   // (s334 tbossbrain, review334n 3: no servo on a Link frozen behind his menu = the no-setvel path: not carried / thrown, the hits stay)
        if (!HLRM.said_behind) HLRM.said_behind = true, LOG("[bossbrain] bossroom: behind our menu Sora is not carried / thrown (the hits stay; floor rule)");
        return;
    }
    if (!HL.setvel || !HL.setvel_y) {
        if (!HLRM.said_novel) HLRM.said_novel = true, LOG("[heartless] bossroom: no sora_totk_set_velocity in this exe: Sora is not carried / thrown (the hits stay)");
        return;
    }
    float dt = (kh > 0 ? kh : 1.0f) / 60.0f, v[3];
    for (int a = 0; a < 3; a++) v[a] = (want[a] - HL.body[a]) / dt;
    float sp = sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
    if (sp > HL_ROOM_VMAX) for (int a = 0; a < 3; a++) v[a] *= HL_ROOM_VMAX / sp;
    HL.setvel(1, v[0], v[2]), HL.setvel_y(1, v[1]);
}
// Sora's capture pose: KH2 plays his AM50 (held) / AM51 (thrown) capture motions (V L5695 capture 252 / 253: not in Sora's bake).
// GUESS stand-in (LoK): his own blow (MOT_BLOW_FRONT = KH2's 16), landing when TotK puts Link on the ground
static void hl_room_sora_blow(void) {
    if (g_hl_behind) return;   // (s334 tbossbrain, review334n 3: no hurt_start on a Sora whose body is off: nothing would tick it)
    if (g_hurt_on <= 0 || (HU.on && (S.motion == MOT_BLOW_FRONT || S.motion == MOT_BLOW_FRONT + 1))) return;
    if (!mot_of(MOT_BLOW_FRONT)) return;
    HU.front = true;
    hurt_start(MOT_BLOW_FRONT, "Dark Thorn's claw (atk_craw_hit: KH2's capture, GUESS pose)", HU.life, HU.life, 0, "Dark Thorn");
}

// the spin's attack point now: the chandelier's bone 12 x (412.02, 0, 0) (V L9775 attack_set_bone; the bake's bones), else 165 cm
// over its origin (the same place in its pose, V bake)
static void hl_room_spin_c(HlObj *o, float c[3]) {
    float org[3];
    hl_dt_ch_origin(o, org);
    if (HLRM.id > 0 && HL.slot_pose && HL.bones && HL.bones(HLRM.id) > 12 && HL.bones(HLRM.id) <= 64 &&
        HL.slot_pose(HLRM.id, o->ch_slot, o->ch_clock, HLRM.ch_pose)) {
        static const HlSph B12 = {0, 12, {412.02f, 0, 0}, 0};
        hl_sph_world(HLRM.ch_pose + 12 * 12, &B12, org, o->ch_face, c);
        return;
    }
    hl_dt_spin_at(o, c);
}

static void hl_room_late(int i, float kh, float to_u, const float tg[3]) {
    HlObj *o = &HL.o[i];
    if (!o->dt_room) return;
    const HlKind *kk = hl_kind(o);
    int ev = o->room_ev;
    o->room_ev = 0;
    if (g_hl_log && (ev & HLR_CH))
        LOG("[heartless] %s #%d: chandelier %s (motion %d), %.0f cm over its place", kk->name, i, HL_CH_NAME[o->ch_act], o->ch_slot, o->ch_y);
    if (ev & HLR_DOWN)
        LOG("[heartless] %s #%d: down_shock_start: on the chandelier (V hold: down_shock_ride), %.0f cm from Sora", kk->name, i, hl_flat(o->pos, tg));
    if (ev & (HLR_SPIN_ON | HLR_SPIN_OFF))
        LOG("[heartless] %s #%d: the spin's attack (atkp %d) %s", kk->name, i, HL_DT_ROOM_ATKP[1].id, ev & HLR_SPIN_ON ? "ON (207 trigger 1)" : "off");
    if (ev & HLR_REF)
        LOG("[heartless] %s #%d: chandelier_ref: knocked off the chandelier, stealth broken (W4512 %d), blow 16", kk->name, i, o->dt_stealth);

    // the chandelier: drawn at its place (the room's origin, 15 m up + its motion's height)
    if (o->dt_chand && HLRM.id > 0 && g_hl_behind && !g_hl_menu_draw) hl_room_off();   // (s334 tbossbrain, MENUDRAW 0: hidden behind the menu with its boss)
    else if (o->dt_chand && HLRM.id > 0) {
        float org[3];
        hl_dt_ch_origin(o, org);
        float at[3] = {org[0] * to_u, org[1] * to_u, org[2] * to_u};
        HL.pose(HLRM.id, o->ch_slot, o->ch_clock, at, o->ch_face, to_u);
        if (HL.shadow) HL.shadow(HLRM.id, HL.ray_y[i], 0);   // (GUESS: no ground blob under a ceiling lamp)
        HLRM.shown = true;
    }

    // atk_craw_hit: held on the claw (bone 71's grab sphere, V g3 (50, 0, 0)), then thrown at its point
    if (o->cw_ph == 1) {
        if (HLRM.cw_was != 1) LOG("[heartless] %s #%d: atk_craw_hit: Sora caught (V capture 252 on bone 71; GUESS pose: his blow 16), carried to the room's origin", kk->name, i);
        if (hl_pose_now(i) && HL.bones(hl_aid(i)) > 71) {
            static const HlSph CLAW = {3, 71, {50, 0, 0}, 140};
            float body[3] = {o->pos[0], o->pos[1] + o->root_y, o->pos[2]}, c[3];
            hl_sph_world(g_hl_cur + 71 * 12, &CLAW, body, o->face, c);
            float want[3] = {c[0] * to_u, (c[1] - KH_SORA_PART_H) * to_u, c[2] * to_u};
            hl_room_hold(want, kh);
        }
        hl_room_sora_blow();
        HLRM.fly[0] = HL.body[0] / to_u, HLRM.fly[1] = HL.body[1] / to_u, HLRM.fly[2] = HL.body[2] / to_u, HLRM.fly_t = 0;
    } else if (o->cw_ph == 2) {
        if (HLRM.cw_was != 2)
            LOG("[heartless] %s #%d: atk_craw_hit: Sora thrown at %.0f %.0f %.0f cm (V point (-297, -250, -2250); GUESS speed %.0f cm/frame)", kk->name, i,
                o->cw_pt[0], o->cw_pt[1], o->cw_pt[2], HL_DT_THROW_SPD);
        float d[3] = {o->cw_pt[0] - HLRM.fly[0], o->cw_pt[1] - HLRM.fly[1], o->cw_pt[2] - HLRM.fly[2]};
        float dl = sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]), step = HL_DT_THROW_SPD * kh;
        if (dl > step && dl > 1e-3f) for (int a = 0; a < 3; a++) HLRM.fly[a] += d[a] / dl * step;
        HLRM.fly_t += kh;
        float me[3] = {HL.body[0] / to_u, HL.body[1] / to_u, HL.body[2] / to_u};
        float lag = sqrtf((HLRM.fly[0] - me[0]) * (HLRM.fly[0] - me[0]) + (HLRM.fly[1] - me[1]) * (HLRM.fly[1] - me[1]) + (HLRM.fly[2] - me[2]) * (HLRM.fly[2] - me[2]));
        float near_pt = sqrtf((o->cw_pt[0] - me[0]) * (o->cw_pt[0] - me[0]) + (o->cw_pt[1] - me[1]) * (o->cw_pt[1] - me[1]) + (o->cw_pt[2] - me[2]) * (o->cw_pt[2] - me[2]));
        bool stuck = HLRM.fly_t > 4 && lag > HL_ROOM_THROW_STUCK;
        if (near_pt < HL_DT_THROW_HIT || stuck) {   // V L6378: nearer than 220 -> attack_new 535 on Sora (GUESS: or the ground stopped him)
            memcpy(g_hl_room_from, o->cw_pt, sizeof g_hl_room_from);
            LOG("[heartless] %s #%d: atk_craw_hit: Sora %s after %.0f frames: atkp %d", kk->name, i,
                stuck ? "stopped by the ground (GUESS: the wall hit)" : "reached the throw point", HLRM.fly_t, HL_DT_ROOM_ATKP[0].id);
            hl_atk_hit_ex(i, NULL, &HL_DT_ROOM_ATKP[0], "throw (wall hit)", to_u, HL_HIT_ROOM);
            o->cw_ph = 3;
        } else if (HLRM.fly_t >= HL_ROOM_THROW_MAX) {
            LOG("[heartless] %s #%d: atk_craw_hit: Sora let go after %.0f frames, %.0f cm from the point (no wall hit)", kk->name, i, HLRM.fly_t, near_pt);
            o->cw_ph = 3;
        } else {
            float want[3] = {HLRM.fly[0] * to_u, HLRM.fly[1] * to_u, HLRM.fly[2] * to_u};
            hl_room_hold(want, kh);
            hl_room_sora_blow();
        }
    }
    if (HLRM.cw_was == 1 && o->cw_ph == 3) LOG("[heartless] %s #%d: atk_craw_hit: Sora let go (it left the act: %s)", kk->name, i, hl_act_name(o));
    HLRM.cw_was = o->cw_ph;

    // down_shock_start's spin: atkp 536 (Interval 60) round the chandelier's bone 12; a Guard / Reflect while it rides = chandelier_ref
    if (hl_dt_spin_live(o) && o->spin_cool <= 0 && o->cw_ph != 1 && o->cw_ph != 2) {
        float c[3];
        hl_room_spin_c(o, c);
        if (hl_dt_spin_hits(c, tg, KH_SORA_PART_H, KH_SORA_PART_R)) {
            memcpy(g_hl_room_from, c, sizeof g_hl_room_from);
            o->spin_cool = HL_DT_SPIN_IV;
            int why = hl_atk_hit_ex(i, NULL, &HL_DT_ROOM_ATKP[1], "chandelier spin", to_u, HL_HIT_ROOM);
            if (why == HLB_GUARD || why == HLB_REFLECT) {
                int a0 = o->act;
                hl_dt_chand_ref(o, HL_MI_OF(o));
                LOG("[heartless] %s #%d: the spin was %s while it rides the chandelier (V attack_is_reflect + obj_is_attach): act %s -> %s", kk->name, i,
                    hl_block_name(why), HL_ACT_NAME[a0], hl_act_name(o));
                if (o->room_ev & HLR_REF) {
                    o->room_ev &= ~HLR_REF;
                    LOG("[heartless] %s #%d: chandelier_ref: knocked off the chandelier, stealth broken (W4512 %d), blow 16", kk->name, i, o->dt_stealth);
                }
            }
        }
    }
}

static bool hl_room_line(const char *b, int bi) {
    float to_u = KH_SCALE;
    if (!strncmp(b, "act ", 4)) {
        if (bi < 0) { LOG("[heartless] boss act: no Dark Thorn out"); return true; }
        HlObj *o = &HL.o[bi];
        int a = -1;
        for (int k = 1; k < HLA_N; k++) if (HL_ACT_NAME[k] && !strcmp(HL_ACT_NAME[k], b + 4)) a = k;
        if (a < 0 || a == HLA_DT_CRAW_HIT || a == HLA_DT_CHAND_REF) { LOG("[heartless] boss act: \"%s\"? (an act name; atk_craw_hit / chandelier_ref start only from the game)", b + 4); return true; }
        if (a == HLA_DT_DOWN_SHOCK && !o->dt_chand) { LOG("[heartless] boss act down_shock_start: refused (bossroom %d at its spawn, chandelier bake %s)", o->dt_room, HLRM.id > 0 ? "loaded" : "missing"); return true; }
        float tg[3] = {HL.body[0] / to_u, HL.body[1] / to_u, HL.body[2] / to_u};
        const char *was = hl_act_name(o);
        hl_act_clear(o);
        hl_act_start(o, HL_MI_OF(o), tg, a);
        hl_act_push(o, HLA_MODE_BATTLE);
        LOG("[heartless] boss act (LAB): Dark Thorn %s -> %s (then mode_battle)", was, hl_act_name(o));
        return true;
    }
    if (!strncmp(b, "room ", 5)) {
        if (bi < 0) { LOG("[heartless] boss room: no Dark Thorn out"); return true; }
        HlObj *o = &HL.o[bi];
        if (!o->dt_room) { LOG("[heartless] boss room: its room acts are off (bossroom 0 at its spawn)"); return true; }
        float cm = (float)atof(b + 5);
        o->center[0] = HL.body[0] / to_u + sinf(S.face) * cm, o->center[2] = HL.body[2] / to_u + cosf(S.face) * cm;
        o->center[1] = HL.body[1] / to_u;
        o->room_yaw = hl_yaw_to(o->pos, o->center);   // (KH2: its spawn side = the room's -z)
        LOG("[heartless] boss room (LAB): the room's origin %.0f cm ahead of Sora (%.0f %.0f %.0f cm), +z %.0f deg", cm, o->center[0], o->center[1],
            o->center[2], o->room_yaw * 180.0f / HL_PI);
        return true;
    }
    if (!strcmp(b, "roomdiag")) {
        if (bi < 0) { LOG("[heartless] boss roomdiag: bossroom %d, chandelier bake %d, no Dark Thorn out", g_hl_dt_room, HLRM.id); return true; }
        const HlObj *o = &HL.o[bi];
        float me[3] = {HL.body[0] / to_u, 0, HL.body[2] / to_u};
        LOG("[heartless] boss roomdiag: bossroom %d (its spawn: room %d chandelier %d, actor %d), act %s ph %d, origin %.0f %.0f %.0f cm (%.0f cm from Sora), "
            "chandelier %s motion %d frame %.0f, %.0f cm over its place, nocoll %d aloft %d, carry %d, spin %s", g_hl_dt_room, o->dt_room, o->dt_chand, HLRM.id,
            hl_act_name(o), o->ph, o->center[0], o->center[1], o->center[2], hl_flat(o->center, me), HL_CH_NAME[o->ch_act], o->ch_slot, o->ch_clock,
            o->ch_y, o->nocoll, o->aloft, o->cw_ph, hl_dt_spin_live(o) ? "live" : "off");
        return true;
    }
    return false;
}
