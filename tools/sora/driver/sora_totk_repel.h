// Sora in TotK (Tears of the Keyblade), s323 wall (gap audit rows B3 + B4): the Keyblade repels off walls with KH2's wall
// clank, and no hits through walls. Ported from Legend of Kairi (D:/SoraBotW/src/sw-a41 runtime/sora.c, same names and rules):
//   B3 repel_try (:1546) / blade_in_wall (:1517) / blade_ray (:1507) / repel_row (:1496) / contact_in_enemy (:1033), the
//      push in section 5 (:9601). KH2 (WALL_REPEL_RECON.md): an attack whose atkp Flags bit 0x01 = BGHit (base Sora's
//      A300 atkp 126, A302 atkp 128, A330 atkp 131; the finishers go through walls) tests the BG; on contact re:0x3D54B0
//      marks the swing connected (+0x120 bit 25), +0xD74-- and re:0x3D4650 cuts to motion 41 (ground) / 43 (air), one
//      repel per attack (the 0x40 latch), a push along -facing 5 cm per KH frame x0.9 per frame (re:0x3D4960), the fixed
//      se 500010 at the Keyblade (re:0x3D1960: sfx.bin "wall_hit", or the Keyblade's own "kbwl<set>" bank,
//      sora_totk_kbfx.h kf_wall_play) and the guarded-hit spark w_ex010.3 ("hit_guard", the Keyblade's own via kf_name).
//      The BG test = the world ray (LoK linkpos_raycast; Tears' sora_totk_raycast, VERIFIED s321 rollfix / s322: Link's own
//      ground probe's layer 0x26) grip -> tip and the tip's own path since the last update; a hit whose |n.y| < 0.5 is a
//      wall (floors and gentle slopes do not bounce). A swing that already hit an enemy skips the test (re:0x3D0BB0). A ray
//      contact inside a big enemy's body + 0.5 m (LoK's Guardian shell rule: only bodies wider than the default cylinder)
//      is that enemy, not a wall. LoK's fallback plane (RW, "set rwfall 1"; off by default there) is ported, off.
//   B4 wall_hides (:1468): an enemy past the wall Sora walked into (move.h's MW = LoK W: his own ground step blocked 3
//      updates running, no enemy in the way; holds within 0.3 m) by more than 0.45 m (his body + a bit), and not standing
//      0.8 m or more above his feet, takes no blade hit. NOT a ray in LoK either (only a wall he walked into counts).
// Tears' differences (all GUESS-free: the same calls on Tears' state): S.special = A.special (SP_REPEL below), S.swing =
// A.swing, S.hit = A.hit, S.d74 = A.d74, ACT_AIR(S.act) = A.air, play() = the combo's cut (S.motion / S.clock / S.mot,
// a new swing, frame-0 sounds); the push only while the KH2 movement servo drives (sora_totk_move.h, LoK's section 5 =
// Tears' g_mv_push hook in the grounded step: TotK's body is not Sora's to push otherwise). The breakables / trees / log
// chop / barrels / switches that LoK hits before the repel = sora_totk_world.h through sora_totk_hits.h g_hit_world, called
// before g_hit_repel (s323 / s324 worldobj). (s324 t013) LoK's logchop_at (a repel contact on a felled trunk = a chop, no repel,
// sw-a41 sora.c:1559) = sora_totk_world.h wo_logchop_at, right after the enemy-shell test (TOTK_SORA_LOGCHOP_AT; off = false).
// Motions VERIFIED in D:/SoraBotW/data/sora_motion.bin (s323): 41 -> slot 164 (60 frames), 43 -> slot 172 (40 frames)
// (LoK "TODO verify" answered: both baked). mot_of() also asks the draw bake (sora_pose.bin): logged at init.
// Keys (start-time env, read at the driver's init; a hot reload reads them again; LoK's live keys, LoK's defaults ON):
//   TOTK_SORA_REPEL=0|1      B3, the Keyblade's wall repel (default REPEL_DEFAULT; LoK "set repel", 1)
//   TOTK_SORA_WALLHIDE=0|1   B4, no blade hits on an enemy behind the wall Sora walked into (default WALLHIDE_DEFAULT;
//                            LoK: always with its wall plane on, "set wall")
//   TOTK_SORA_RRAY=0|1       the ray test (LoK "set rray", 1); TOTK_SORA_RWNY=<x100> wall normal limit (LoK "set rwny", 50)
//   TOTK_SORA_RWFALL=0|1     LoK's walked-wall plane as the fallback (LoK "set rwfall", 0); TOTK_SORA_RGAP=<x100> (40),
//                            TOTK_SORA_RSTAY=<x100> (150): LoK "set rgap" / "set rstay"
//   TOTK_SORA_REPEL_LOG=1    TEST AID: the blade ray of each live BGHit window once per (swing, window) (capped)
//   TOTK_SORA_REPEL_SCAN=<m> TEST AID: once, 24 wall rays around Link at 1.0 / 1.6 m out to <m> metres (rp_scan)
// Log: "[repel] ..." one init line; LoK's "repel at ..." line per repel, "push done", "behind the wall: no hit" once per enemy.
// Included by sora_totk.c after sora_totk_move.h (MW, g_mv_push), sora_totk_hits.h (H, enemy_body, g_hit_repel /
// g_hit_wall_hides) and sora_totk_kbfx.h (kf_refresh / kf_name / kf_wall_play).
#pragma once

#ifndef REPEL_DEFAULT
#define REPEL_DEFAULT 1     // (s323 wall: ON after its live PASS (tk_enemy_1201 rim: 2 repels, clank + spark + push); LoK g_repel 1)
#endif
#ifndef WALLHIDE_DEFAULT
#define WALLHIDE_DEFAULT 1  // (s323 wall: ON with the repel (unit test + fight PASS with it on; no live wall-between-enemy case yet); LoK: on)
#endif
#define SP_REPEL 11            // A.special: the wall repel plays (combo 1, magic 2, items 3, drive 4, kbthrow 5, limit 6, summon 7, mickey 9)
#define REPEL_GROUND_MOT 41    // LoK REPEL_GROUND_MOT (P_EX100 slot 164)
#define REPEL_AIR_MOT 43       // LoK REPEL_AIR_MOT (slot 172)
#define REPEL_WALL_GAP 0.45f   // LoK g_wall_gap (m)
#define REPEL_WALL_COS 0.5f    // LoK g_wall_cos

typedef int (*RpRayFn)(const float *, const float *, float *, float *);
static struct {
    int on, wallhide, rray, rwfall, log;
    float gap, stay, wny;
    int swing;            // LoK R.swing: the swing that already bounced (KH2's 0x40 latch)
    float push;           // LoK R.push (cm per KH frame)
    struct { float dir[2], pos[3]; bool on; } rw;   // LoK RW: the repel's copy of the last walked-into wall
    struct { float pos[3], n[3]; bool ray; } rc;    // LoK RC: the blade's last BG contact
    RpRayFn ray;
    uint64_t hid_said;    // (log) the last enemy "behind the wall"
    int logs, trace_swing; uint32_t trace_win;   // (TEST AID log)
    unsigned tries, repels, enemy_contacts, hidden;
} RP = {.swing = -1, .gap = 0.40f, .stay = 1.5f, .wny = 0.5f, .trace_swing = -1};

static bool repel_row(int atkp) { return atkp == 126 || atkp == 128 || atkp == 131; }   // (atkp Flags & 1, base Sora)

static bool rp_blade_ray(const float a[3], const float b[3]) {   // LoK blade_ray
    float h[3], n[3];
    if (!RP.ray || RP.ray(a, b, h, n) != 1 || fabsf(n[1]) >= RP.wny) return false;
    memcpy(RP.rc.pos, h, sizeof h), memcpy(RP.rc.n, n, sizeof n), RP.rc.ray = true;
    return true;
}
// LoK blade_in_wall: grip seg[0..2], tip seg[3..5] (prev = last update's), p = his feet
static bool rp_blade_in_wall(const float seg[6], const float prev[6], const float p[3]) {
    RP.rc.ray = false;
    if (RP.rray && (rp_blade_ray(seg, seg + 3) || rp_blade_ray(prev + 3, seg + 3))) return true;
    if (RP.rray && !RP.rwfall) return false;
    if (MW.on) RP.rw.on = true, memcpy(RP.rw.dir, MW.dir, sizeof RP.rw.dir), memcpy(RP.rw.pos, MW.pos, sizeof RP.rw.pos);   // (LoK wall_tick's RW copy)
    if (!RP.rw.on || hypotf(p[0] - RP.rw.pos[0], p[2] - RP.rw.pos[2]) > RP.stay) return RP.rw.on = false;
    if (sinf(S.face) * RP.rw.dir[0] + cosf(S.face) * RP.rw.dir[1] <= REPEL_WALL_COS) return false;   // (facing into it)
    float tip = (seg[3] - RP.rw.pos[0]) * RP.rw.dir[0] + (seg[5] - RP.rw.pos[2]) * RP.rw.dir[1];
    memcpy(RP.rc.pos, seg + 3, sizeof RP.rc.pos), RP.rc.n[0] = -RP.rw.dir[0], RP.rc.n[1] = 0, RP.rc.n[2] = -RP.rw.dir[1];
    return tip > RP.gap && seg[4] < RP.rw.pos[1] + 2.0f;   // (LoK TODO: the wall's height is unknown; 2 m = Sora-ish)
}
static bool rp_contact_in_enemy(const float c[3]) {   // LoK contact_in_enemy: a BG ray contact inside a live big enemy's body
    for (int i = 0; i < H.n; i++) {
        const SoraTotkEnemy *e = &H.e[i];
        if (e->life <= 0) continue;
        float r, h, dx = c[0] - e->pos[0], dz = c[2] - e->pos[2];
        enemy_body(e->name, &r, &h);
        if (r <= g_hit_r) continue;   // (small enemies: a wall behind a Bokoblin still bounces)
        if (dx * dx + dz * dz <= (r + 0.5f) * (r + 0.5f) && c[1] >= e->pos[1] - 0.5f && c[1] <= e->pos[1] + h + 0.5f) return true;
    }
    return false;
}

// TEST AID (TOTK_SORA_REPEL_LOG=1): what the blade ray met, once per (swing, window)
static void rp_trace(const SoraTotkHit *c, const float now[6], bool wall) {
    if (!RP.log || RP.logs >= 60) return;
    if (RP.trace_swing != c->swing) RP.trace_swing = c->swing, RP.trace_win = 0;
    uint32_t bit = 1u << (c->window & 31);
    if (RP.trace_win & bit) return;
    RP.trace_win |= bit, RP.logs++;
    LOG("[repel] TEST AID ray: A%d swing %d window %d (atkp %d) clock %.1f grip %.2f %.2f %.2f tip %.2f %.2f %.2f: %s", atk_name(c->motion),
        c->swing, c->window, c->win->atkp, c->clock, now[0], now[1], now[2], now[3], now[4], now[5],
        wall ? (RP.rc.ray ? "WALL (ray)" : "WALL (plane)") : A.hit ? "skipped (this swing hit)" : "no wall");
}

// LoK repel_try, called by sora_totk_hits.h sora_totk_hit for each live window before the enemy loop (g_hit_repel):
// true = the blade met the wall first (no enemy hits this update; S.mot is now the repel)
static bool repel_try(const SoraTotkHit *c, const float prev[6], const float now[6]) {
    if (A.special == SP_REPEL) return true;   // (a later window of this update: LoK returns from blade_hits_one at once)
    const HitWin *win = c->win;
    if (!repel_row(win->atkp) || RP.swing == A.swing) return false;
    if (A.hit) { rp_trace(c, now, false); return false; }   // (re:0x3D0BB0: this swing already hit an enemy)
    RP.tries++;
    bool wall = rp_blade_in_wall(now, prev, c->feet);
    rp_trace(c, now, wall);
    if (!wall) return false;
    if (RP.rc.ray && rp_contact_in_enemy(RP.rc.pos)) {   // (LoK s87: the ray met a big enemy's shell, not the BG)
        if (!(RP.enemy_contacts++ % 20)) LOG("[repel] blade ray hit an enemy body at %.2f %.2f %.2f: no repel", RP.rc.pos[0], RP.rc.pos[1], RP.rc.pos[2]);
        return false;
    }
    if (wo_logchop_at(c, RP.rc.pos, now)) return false;   // (s324 t013, LoK :1559: the blade met a felled log: chopped, no repel)
    bool air = A.air;
    int from = S.motion, slot = S.mot ? S.mot->slot : -1, blade = c->window >= 32;
    float fclock = S.clock;
    RP.swing = A.swing + 1;   // (the cut below counts the repel as the next swing: the latch holds through it)
    A.hit = true;             // re:0x3D54B0: +0x120 bit 25, the combo gate's "connected"
    if (A.d74 > 0) A.d74--;   // re:0x3D54B0: +0xD74-- (GUESS in LoK: the next press re-does this step)
    int m = air ? REPEL_AIR_MOT : REPEL_GROUND_MOT;
    const Mot *mo = mot_of(m);
    if (mo) {   // LoK play(m): a cut (blend 0) to the motion's start, a new swing, its frame-0 sounds; then Fall / idle (attack_end)
        S.motion = m, S.clock = 0, S.mot = mo, S.hold = false, g_gblend = -1;
        A.special = SP_REPEL, A.swing++, A.win_said = 0;
        sfx_motion(-1, 0);
    } else {
        A.special = SP_NONE, A.after = true;   // (not baked: drop the swing, the push still runs)
    }
    RP.push = 5.0f;   // re:0x3D4960 power 50 x 0.1 cm per KH frame; air: LoK TODO re:0x3D4800's hop back
    // the wall clank at the contact (LoK kbwall_play, the blade's own Keyblade's bank cue 10, else "wall_hit") + the
    // guarded-hit spark (LoK sora_fx_event(kbfx_name("hit_guard"), RC.pos, S.face, to_u): w_ex010.3, the Keyblade's own)
    kf_refresh();
    KF.blade = blade;
    const char *nm = KF.on ? kf_name("hit_guard") : "hit_guard";
    int se = kf_wall_play(win->atkp, RP.rc.pos, KF.botw);
    KF.blade = 0;
    int fx = sora_fx_event(nm, RP.rc.pos, S.face, KH_SCALE);
    RP.repels++;
    LOG("[repel] repel at %.3f %.3f %.3f: A%d slot %d (motion %d) window %d atkp %d clock %.1f, tip %.2f %.2f %.2f, %s contact %.2f %.2f %.2f "
        "n %.2f %.2f %.2f, %s motion %d%s, d74 %d; clank voice %d, spark %s fx %d (repels %u)", c->feet[0], c->feet[1], c->feet[2],
        atk_name(from), slot, from, c->window, win->atkp, fclock, now[3], now[4], now[5], RP.rc.ray ? "ray" : "plane (RW)", RP.rc.pos[0],
        RP.rc.pos[1], RP.rc.pos[2], RP.rc.n[0], RP.rc.n[1], RP.rc.n[2], air ? "air" : "ground", m, mo ? "" : " (no motion)", A.d74, se, nm,
        fx, RP.repels);
    return true;
}
// TEST AID (TOTK_SORA_REPEL_SCAN=<m>): once, on the 45th grounded servo update, 24 rays at 1.0 / 1.6 m above Link's feet out to
// <m> metres: where the walls are (a save + direction for a scripted repel run). Off by default, never for players.
static int g_rp_scan, g_rp_scan_n;
static void rp_scan(void) {
    float p[3];
    if (!g_rp_scan || ++g_rp_scan_n != 45 || !RP.ray || !sora_totk_link_pos(p)) return;
    LOG("[repel] TEST AID scan around %.3f %.3f %.3f, face %.0f deg (0 = +z, 90 = +x)", p[0], p[1], p[2], S.face * 57.2958f);
    for (int i = 0; i < 24; i++) {
        float ang = i * 2 * 3.14159265f / 24;
        char out[2][32];
        for (int k = 0; k < 2; k++) {
            float a[3] = {p[0], p[1] + (k ? 1.6f : 1.0f), p[2]}, b[3] = {a[0] + sinf(ang) * g_rp_scan, a[1], a[2] + cosf(ang) * g_rp_scan}, h[3], n[3];
            int r = RP.ray(a, b, h, n);
            if (r == 1) snprintf(out[k], sizeof out[k], "%.2f m n.y %.2f", hypotf(h[0] - p[0], h[2] - p[2]), n[1]);
            else snprintf(out[k], sizeof out[k], "--");
        }
        LOG("[repel] TEST AID scan %3.0f deg: 1.0 m %s | 1.6 m %s", ang * 57.2958f, out[0], out[1]);
    }
}
// sora_totk_move.h's grounded step (g_mv_push, LoK section 5): the repel push along -facing, 5 cm per KH frame x0.9 per frame
static bool repel_push(float move[2], float kh, float face) {
    rp_scan();
    if (RP.push < 1.0f) return false;
    move[0] -= sinf(face) * RP.push * kh, move[1] -= cosf(face) * RP.push * kh;
    RP.push *= powf(0.9f, kh);   // (x0.9 per KH frame at any frame pace)
    if (RP.push < 1.0f) RP.push = 0, LOG("[repel] push done");
    return true;
}
// LoK wall_hides (sora_totk_hits.h's enemy loop, g_hit_wall_hides): an enemy past the walked-into wall's plane
static bool repel_wall_hides(const SoraTotkEnemy *e) {
    // (one standing on top of a low wall - feet 0.8 m or more above his - is what A330's hop up the wall reaches)
    if (!(MW.on && (e->pos[0] - MW.pos[0]) * MW.dir[0] + (e->pos[2] - MW.pos[2]) * MW.dir[1] > REPEL_WALL_GAP && e->pos[1] < MW.pos[1] + 0.8f))
        return false;
    RP.hidden++;
    if (RP.hid_said != e->actor)
        RP.hid_said = e->actor, LOG("[repel] enemy %s id %u at %.2f %.2f %.2f is behind the wall: no hit", e->name, e->id, e->pos[0], e->pos[1], e->pos[2]);
    return true;
}

static int rp_env(const char *k, int def) {
    const char *e = getenv(k);
    return e && *e ? atoi(e) : def;
}
static void repel_init(void) {
    RP.on = rp_env("TOTK_SORA_REPEL", REPEL_DEFAULT) != 0, RP.wallhide = rp_env("TOTK_SORA_WALLHIDE", WALLHIDE_DEFAULT) != 0;
    RP.rray = rp_env("TOTK_SORA_RRAY", 1) != 0, RP.rwfall = rp_env("TOTK_SORA_RWFALL", 0) != 0, RP.log = rp_env("TOTK_SORA_REPEL_LOG", 0) != 0;
    RP.wny = rp_env("TOTK_SORA_RWNY", 50) / 100.0f, RP.gap = rp_env("TOTK_SORA_RGAP", 40) / 100.0f, RP.stay = rp_env("TOTK_SORA_RSTAY", 150) / 100.0f;
    RP.swing = -1, RP.push = 0, RP.rw.on = false, RP.hid_said = 0, RP.logs = 0, RP.trace_swing = -1;
    RP.tries = RP.repels = RP.enemy_contacts = RP.hidden = 0;
    g_rp_scan = rp_env("TOTK_SORA_REPEL_SCAN", 0), g_rp_scan_n = 0;
    RP.ray = (RpRayFn)(void *)GetProcAddress(GetModuleHandleA(NULL), "sora_totk_raycast");
    g_hit_repel = RP.on ? repel_try : NULL;
    g_hit_wall_hides = RP.wallhide ? repel_wall_hides : NULL;
    g_mv_push = RP.on ? repel_push : NULL;
    const Mot *g = mot_of(REPEL_GROUND_MOT), *a = mot_of(REPEL_AIR_MOT);
    LOG("[repel] wall repel %s (LoK repel_try: A300 / A302 / A330's BGHit rows, ray %s%s, |n.y| < %.2f, fallback plane %s; motions 41 slot %d "
        "(%d frames) / 43 slot %d (%d frames); push %s); no hits through walls %s (LoK wall_hides: the walked-into wall, %s)",
        RP.on ? "ON" : "off (TOTK_SORA_REPEL=0)", RP.rray ? "on" : "OFF", RP.rray && !RP.ray ? " but this totk.exe has no sora_totk_raycast (NEEDS EXE RELINK)" : "",
        RP.wny, RP.rwfall ? "on" : "off", g ? g->slot : -1, g ? g->frames : 0, a ? a->slot : -1, a ? a->frames : 0,
        move_drives() || g_move_on ? "with the KH2 movement servo" : "NONE (TOTK_SORA_MOVE=0: TotK's body)",
        RP.wallhide ? "ON" : "off (TOTK_SORA_WALLHIDE=0)", g_move_on && g_move_edge ? "move.h's wall" : "NO WALL: needs TOTK_SORA_MOVE + _MOVE_EDGE");
}
