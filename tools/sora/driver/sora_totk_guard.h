// Sora in TotK (Tears of the Keyblade), s320: KH2's Guard for the puppet driver (included by sora_totk.c after
// sora_totk_combo.h, sora_totk_hits.h, sora_totk_hurt.h and sora_totk_target.h). Ported from Legend of Kairi (Sora in
// BotW) runtime/sora_guard.h (sw-a41: guard_press :186, guard_window_kh :161, guard_front :180, guard_block :204,
// guard_frame :319): a press with the stick neutral plays KH2's Guard; a hit that comes in its window is dropped before
// it lands (the exe's drop, runtime/sora_hit_win.c sora_totk_guard_set, as LoK's linkpos_guard_set; or, without it, the
// life is refunded), Sora plays the guard reflect with the Keyblade's guard spark + clang, KH2's invulnerable frames
// run, and the attacker is repelled.
//
// KH2 facts (VERIFIED):
//   Guard        motion 173 = A322, P_EX100.mset slot 692, 60 frames; attack_hitbox atkp 161 (00battle: Type Guard,
//                RefactOther Reflect, ReflectRange 120 cm, Power 0) over GFR 6..37 (sora_hits.bin slot 692: 6..37 atkp 161,
//                read s320 from D:/SoraBotW/data/sora_hits.bin)
//   Guard hit    motion 42 = A321 "AUTO_GUARD", slot 168, 71 frames; atkp 162 (ReflectRange 180 cm, Power 0) over GFR 0..40
//                (sora_hits.bin slot 168: 0..40 atkp 162)
//   the block    KH2 FM exe re:0x3D61D0 (D:/SoraBotW/recon/ghidra/out/repel1.c :198): plays motion 0x2a (42) on Sora
//                (FUN_1403c86a0(+0x158, 0x2a)), writes +0xD70 = 0x42a00000 = 80.0 (LoK reads it as 80 invulnerable
//                frames: the MEANING is a GUESS, the value is KH2's), and hands the attacker a reaction 0xb / 0xc
//                (FUN_1403d0f00(attacker, .., (~(+0x6c8 >> 7) & 1) + 0xb, ..)): the attacker is repelled. Its other
//                call FUN_1403d4960 pushes Sora back (not here: the body is TotK's, puppet mode).
//   Ability 0x52 "Guard" is a story ability: Sora has it from the start (as LoK).
// TotK side / LoK choices (GUESS unless marked):
//   button       TOTK_SORA_GUARD_BTN (default X) with the stick neutral = LoK's Guard button: LoK's Guard is Square, the
//                LEFT face button (Xbox X / PlayStation Square; Switch Y in Savage Wind's by-position layout). TotK's
//                default pad_layout (auto = xbox for an Xbox or PlayStation pad, totk.ini [input]) reads that same left
//                button as Switch X = TotK's JUMP. So Guard = X with the stick neutral, and X with the stick pushed stays
//                TotK's jump (LoK: Square + stick = Dodge Roll, not in TotK yet). The cost: no STANDING jump while Sora
//                can guard = USER DECISION (S320_HELPER_GUARD.md). With pad_layout = nintendo the left button is Switch Y =
//                Sora's attack (sora_totk_combo.h); Y is refused (guard off, one log line).
//   stick        neutral = both axes within GUARD_STICK_DEAD (~25 % of the throw)
//   front        a hit counts as in front when the nearest enemy within GUARD_ENEMY_R is in Sora's front half plane, or
//                there is none (a shot) - LoK guard_front. TOTK_SORA_GUARD_FRONT=0 = every side.
//   inv frames   after a window block, 80 KH frames during which hits are dropped too, only with an enemy within
//                GUARD_ENEMY_R (LoK guardinv 1: lava / fall damage with no enemy near still lands); no reflect motion /
//                spark for those (LoK by_win false)
//   repel        the nearest live enemy in front within GUARD_ENEMY_R gets a hit through the game's own damage path
//                (sora_totk_hit, flinch2's export): damage 1 (sora_totk_hit refuses 0; KH2's Power is 0, LoK sends 1 too),
//                type 2, intensity TOTK_SORA_GUARD_REPEL (default 1 = the small hit reaction 0x97 seen live s319;
//                0 = no repel). An enemy in its own attack keeps its super armour (flinch2: verb 0x81 stays).
//   sound        the Keyblade clang "wall_hit" (GUESS as LoK: KH2's guard hit se not found); the Guard motions' own
//                frame triggers play as the swings' do
//   no hurt      a dropped / refunded hit plays no KH2 hurt reaction (life does not drop; a knockdown verb within
//                GUARD_HURT_QUIET s of a block does not start a blow: sora_totk_hurt.h g_hurt_quiet_until)
// Settings (sora_totk_cfg: env, else totk.ini without "TOTK_"): TOTK_SORA_GUARD=0|1 (default GUARD_DEFAULT 1; 0 = exactly
// the driver without this file: no button blocked, no exe call), TOTK_SORA_GUARD_BTN=A|B|X|L|R|ZL|ZR|LS|RS|<bit>,
// TOTK_SORA_GUARD_FRONT=0|1, TOTK_SORA_GUARD_REPEL=<intensity 0..4>, TOTK_SORA_GUARDLOG=0|1 (per-event lines).
// Test aid: TOTK_SORA_GUARD_AUTO=<from>-<to> (world seconds: the guard is pressed every update it can start, as if the
// button were tapped, and restarted as soon as its window closes; for scripted proofs only, never KH2's timing).
// The exe's drop is its own start switch TOTK_SORA_GUARD_DROP=1 (runtime/sora_hit_win.c, default 0, needs the sorahit
// site, TOTK_SORA_HIT default 1); without it this file refunds the life (TotK's own knockback still plays).
#pragma once
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifndef GUARD_DEFAULT
#define GUARD_DEFAULT 1   // ON since s320 (check PASS; user: square standing = guard, as vanilla KH2)
#endif
enum { MOT_GUARD = 173, MOT_GUARD_REFLECT = 42 };
#define GUARD_WIN_A 6            // atkp 161 window (sora_hits.bin slot 692), used if the hit bake has no row
#define GUARD_WIN_B 37
#define GUARD_REFL_B 40          // atkp 162 window end (slot 168)
#define GUARD_INVULN_KH 80.0f    // re:0x3D61D0 +0xD70 = 80.0
#define GUARD_ENEMY_R 4.0f       // metres (LoK: nearest_enemy's 4 u)
#define GUARD_STICK_DEAD 8000    // of 32767 (GUESS)
#define GUARD_HURT_QUIET 1.0     // s after a block with no knockdown-verb blow (GUESS: TotK's knockdown verb comes later)

// ---- the pure rules (no game: tools/sora/driver/guard_test.c)
// a button name (Switch HidNpadButton bits, sora_input.h) or bit number 1..15 -> its mask, 0 = unknown
static uint64_t guard_btn_parse(const char *s, const char **name) {
    static const char *const nm[] = {"A", "B", "X", "Y", "LS", "RS", "L", "R", "ZL", "ZR"};
    for (int i = 0; i < 10; i++)
        if (!_stricmp(s, nm[i])) return *name = nm[i], 1ull << i;
    int b = atoi(s);
    return b > 0 && b < 16 ? (*name = s, 1ull << b) : 0;
}
static bool guard_stick_neutral(int32_t lx, int32_t ly) { return abs(lx) < GUARD_STICK_DEAD && abs(ly) < GUARD_STICK_DEAD; }
// KH2's window of a guard motion at clock: the hit bake's atkp 161 (Guard) / 162 (its block) rows (start, end, atkp
// triples), or the fallback numbers when the bake has none for the slot (LoK guard_window_kh)
static bool guard_window_at(int motion, float clock, const uint16_t (*rows)[3], int nrows) {
    if (motion != MOT_GUARD && motion != MOT_GUARD_REFLECT) return false;
    if (!rows || nrows <= 0) return motion == MOT_GUARD ? clock >= GUARD_WIN_A && clock <= GUARD_WIN_B : clock >= 0 && clock <= GUARD_REFL_B;
    for (int i = 0; i < nrows; i++)
        if ((rows[i][2] == 161 || rows[i][2] == 162) && clock >= rows[i][0] && clock <= rows[i][1]) return true;
    return false;
}
// the hit comes from the front: the enemy (dx, dz from Sora's feet) in the half plane Sora faces, or no enemy (a shot)
static bool guard_front_of(bool have_enemy, float dx, float dz, float face) {
    return !have_enemy || dx * sinf(face) + dz * cosf(face) >= 0;
}
// the drop is asked for: the window with a front hit, or the invulnerable frames with an enemy near (LoK guardinv 1)
static bool guard_arm(bool window, bool front, bool front_rule, float inv, bool enemy_near) {
    return (window && (front || !front_rule)) || (inv > 0 && enemy_near);
}
// a life drop that the DLL gives back: armed last update, a baseline, same max (no heart container), not dead
static bool guard_refund_ok(bool armed_prev, int32_t base, int32_t base_max, int32_t life, int32_t max) {
    return armed_prev && base > 0 && life > 0 && max == base_max && life < base;
}

#ifndef SORA_GUARD_HOST
typedef int (*guard_set_fn)(int on);
typedef unsigned (*guard_blocks_fn)(int32_t *last_damage);
static int g_guard_on = -1, g_guardlog = 1, g_guard_front = 1, g_guard_repel = 1;
static bool (*g_guard_ab_hook)(void);   // (s320 menuc, sora_totk_abil.h: TOTK_SORA_GUARD_GATE=1 = Guard only while equipped, LoK guardgate; NULL = always)
// (s322 magic2, sora_totk_magic2.h; NULL = as before) LoK sora_guard.h guard_frame / guard_block: while Reflect's barrier is
// up every hit is dropped like the guard window's (all sides), and a hit it swallowed is Reflect's block (mg_block)
static bool (*g_guard_reflect_up)(void);
static void (*g_guard_reflect_block)(int32_t dmg, const char *how);
static uint64_t g_guard_btn = 1ull << 2;   // Switch X (LoK's left face button under TotK's xbox pad_layout)
static const char *g_guard_btn_name = "X";
static double g_guard_auto_a = -1, g_guard_auto_b = -1;
static uint64_t (*g_guard_prev_extra)(void);   // the block hook guard_init found (target's), chained
static unsigned g_guard_n, g_guard_blocks_n, g_guard_inv_n, g_guard_refunds;
int sora_sfx_id(const char *name);   // (sora_totk_sfx.c = BotW's sora_sfx.c)
int sora_sfx_play(int id, float gain);
__declspec(dllimport) int sora_fx_event(const char *name, const float pos[3], float yaw, float scale);

static struct {
    bool on;            // the Guard (173) or its block (42) owns Sora's motion
    bool after;         // it just ended: the next locomotion pick blends from it
    bool can;           // last update: Sora could start a guard (ground, not busy, no swing / hurt) - the block hook
    bool win, win_prev; // the window was live this / last update (a drop counts as the window's when either was)
    bool armed, armed_prev;   // the drop was asked for this / last update (the refund's reason)
    bool exe;           // the exe drops (sora_totk_guard_set said 1)
    float inv;          // KH frames left of the invulnerable frames after a block
    int32_t life, max;  // Link's life as last seen (-1: no baseline)
    unsigned blocks_seen;
    unsigned block_at;  // sora_totk_updates() of the last block event (one event per hit)
    double at;          // world s of the press
    guard_set_fn set;
    guard_blocks_fn blocks;
    totk_hit_fn hit;
    totk_hit_jobs_fn jobs;
} GU = {.life = -1};

static uint64_t guard_block_extra(void);
static void guard_init(void) {
    const char *e;
    g_guard_on = GUARD_DEFAULT;
    if ((e = sora_totk_cfg("TOTK_SORA_GUARD")) && *e) g_guard_on = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_GUARDLOG")) && *e) g_guardlog = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_GUARD_FRONT")) && *e) g_guard_front = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_GUARD_REPEL")) && *e) g_guard_repel = atoi(e);
    if ((e = sora_totk_cfg("TOTK_SORA_GUARD_AUTO")) && *e && sscanf(e, "%lf-%lf", &g_guard_auto_a, &g_guard_auto_b) != 2)
        g_guard_auto_a = g_guard_auto_b = -1;
    if (kh2_layout()) g_guard_btn = 1ull << 1, g_guard_btn_name = "B";   // (s320 layout: Square = B, sora_totk_layout.h)
    if ((e = sora_totk_cfg("TOTK_SORA_GUARD_BTN")) && *e) {
        const char *n = g_guard_btn_name;
        uint64_t b = guard_btn_parse(e, &n);
        if (b) g_guard_btn = b, g_guard_btn_name = n;
        else LOG("guard: TOTK_SORA_GUARD_BTN=%s unknown: %s", e, g_guard_btn_name);
    }
    if (!g_guard_on) { LOG("guard off (TOTK_SORA_GUARD, default %d)", GUARD_DEFAULT); return; }
    if (!g_combo_on) { LOG("guard: off (the combo is off: no pad)"); g_guard_on = 0; return; }
    if (g_guard_btn == PAD_Y) {
        LOG("guard: off: TOTK_SORA_GUARD_BTN=Y is Sora's attack button (LoK's Square; user decision, see S320_HELPER_GUARD.md)");
        g_guard_on = 0;
        return;
    }
    const Mot *g = mot_of(MOT_GUARD), *r = mot_of(MOT_GUARD_REFLECT);
    if (!g) { LOG("guard: off: no Guard motion (slot 692) in the bakes"); g_guard_on = 0; return; }
    HMODULE exe = GetModuleHandleA(NULL);   // (looked up, not imported: an older exe must still load this driver)
    GU.set = (guard_set_fn)(void *)GetProcAddress(exe, "sora_totk_guard_set");
    GU.blocks = (guard_blocks_fn)(void *)GetProcAddress(exe, "sora_totk_guard_blocks");
    GU.hit = (totk_hit_fn)(void *)GetProcAddress(exe, "sora_totk_hit");
    GU.jobs = (totk_hit_jobs_fn)(void *)GetProcAddress(exe, "sora_totk_hit_jobs");
    if (!GU.set || !GU.blocks) GU.set = NULL, GU.blocks = NULL;
    if (GU.blocks) GU.blocks_seen = GU.blocks(NULL);
    g_guard_prev_extra = g_combo_block_extra, g_combo_block_extra = guard_block_extra;
    const HitSlot *h = hit_slot(g->slot);
    LOG("guard ON: %s with the stick neutral; Guard slot %d (%d frames, %d hit-bake windows), block slot %d (%d frames); "
        "front %d, repel intensity %d, exe %s%s",
        g_guard_btn_name, g->slot, g->frames, h ? h->nwin : 0, r ? r->slot : -1, r ? r->frames : 0, g_guard_front, g_guard_repel,
        GU.set ? "has sora_totk_guard_set (drop when TOTK_SORA_GUARD_DROP=1, else refund)" : "has NO guard drop: refund",
        g_guard_auto_a >= 0 ? " (test: auto guard)" : "");
}

static bool guard_owns(void) { return GU.on && !(mot_bits(S.mot, S.clock) & RB_FREE); }

// the KH2 window of the playing guard motion: atkp 161 (Guard) / 162 (its block), from the hit bake (LoK guard_window_kh)
static bool guard_window(void) {
    if (!GU.on || !S.mot) return false;
    const HitSlot *h = hit_slot(S.mot->slot);
    uint16_t rows[8][3];
    int n = 0;
    for (int i = 0; h && i < h->nwin && n < 8; i++) rows[n][0] = h->win[i].start, rows[n][1] = h->win[i].end, rows[n++][2] = h->win[i].atkp;
    return guard_window_at(S.motion, S.clock, n ? (const uint16_t (*)[3])rows : NULL, n);
}

// the nearest enemy within GUARD_ENEMY_R (1) and whether it is in front of Sora's facing
static int guard_enemy(SoraTotkEnemy *e, bool *front) {
    *front = true;
    if (sora_totk_enemies(e, 1, GUARD_ENEMY_R) < 1) return 0;
    float p[3];
    if (sora_totk_link_pos(p)) *front = guard_front_of(true, e->pos[0] - p[0], e->pos[2] - p[2], S.face);
    return 1;
}

static void guard_play(int m) {   // sora.c play(): a cut to frame 0
    const Mot *mt = mot_of(m);
    if (!mt) return;
    S.motion = m, S.clock = 0, S.mot = mt, S.hold = false, g_gblend = -1;
}

static void guard_end(const char *why, bool blend) {
    if (g_guardlog) LOG("guard: motion %d ended (%s) at clock %.1f, world %.2f s", S.motion, why, S.clock, sora_totk_world_s());
    GU.on = false, GU.after = blend;
    if (S.ph == PH_JUMP || S.ph == PH_FALL) fall_motion(8), GU.after = false;
}

// a hit was dropped (exe) or refunded (DLL): KH2's block (re:0x3D61D0), once per hit
static void guard_block(int32_t dmg, const char *how, bool by_win) {
    unsigned now = sora_totk_updates();
    if (GU.block_at && now - GU.block_at <= 2) return;   // (the exe drop + a late refund of the same hit = one block)
    GU.block_at = now;
    g_hurt_quiet_until = sora_totk_world_s() + GUARD_HURT_QUIET;
    if (!by_win && g_guard_reflect_up && g_guard_reflect_up()) {   // (s322 magic2, LoK: Reflect's barrier swallowed it)
        if (g_guard_reflect_block) g_guard_reflect_block(dmg, how);
        return;
    }
    if (!by_win) {
        g_guard_inv_n++;
        if (g_guardlog && g_guard_inv_n % 8 == 1)
            LOG("guard: hit (damage %d, %s) swallowed by the invulnerable frames (%.0f left; #%u)", dmg, how, GU.inv, g_guard_inv_n);
        return;
    }
    g_guard_blocks_n++;
    GU.inv = GUARD_INVULN_KH;
    float p[3] = {0, 0, 0};
    sora_totk_link_pos(p);
    float c[3] = {p[0] + sinf(S.face) * 0.7f, p[1] + 1.0f, p[2] + cosf(S.face) * 0.7f};
    int fx = sora_fx_event(g_kbfx_spark_name ? g_kbfx_spark_name("hit_guard") : "hit_guard", c, S.face, KH_SCALE);   // w_ex010.3 (LoK: the Keyblade's guarded-hit spark; s321 kbfx: kbfx_name)
    static int se = -2;
    if (se == -2) se = sora_sfx_id("wall_hit");   // GUESS (LoK): the Keyblade clang
    int sh = se >= 0 ? sora_sfx_play(se, 1.0f) : -1;
    float gclk = S.clock;
    int from = S.motion;
    if (S.motion != MOT_GUARD_REFLECT) guard_play(MOT_GUARD_REFLECT);
    else S.clock = 0;   // (a second block in the block motion: it starts again, as KH2's play of 0x2a)
    char rep[160] = "no repel (TOTK_SORA_GUARD_REPEL=0)";
    if (g_guard_repel > 0) {
        SoraTotkEnemy e;
        bool front;
        if (!guard_enemy(&e, &front) || !front || e.life <= 0) snprintf(rep, sizeof rep, "no live enemy in front within %.0f m", GUARD_ENEMY_R);
        else if (!GU.hit || !GU.jobs || !GU.jobs()) snprintf(rep, sizeof rep, "no repel: the exe's sorahit is off / missing");
        else {
            float dx = e.pos[0] - p[0], dz = e.pos[2] - p[2], d = sqrtf(dx * dx + dz * dz);
            float dir[3] = {d > 1e-4f ? dx / d : 0, 0, d > 1e-4f ? dz / d : 0};
            int ok = GU.hit(e.actor, e.id, 1, 2, g_guard_repel, e.pos, dir);
            snprintf(rep, sizeof rep, "%s %s %.1f m (life %d): repel hit %s (1 damage, intensity %d)", ok ? "repels" : "could not repel",
                     e.name, e.dist, e.life, ok ? "queued" : "refused", g_guard_repel);
        }
    }
    LOG("GUARD blocked a hit (damage %d, %s) at world %.2f s: guard clock %.1f in motion %d -> block motion %d, %.0f invulnerable "
        "frames, spark %d, clang %d; %s", dmg, how, sora_totk_world_s(), gclk, from, S.motion, GU.inv, fx, sh, rep);
}

// the gate is shut (not drawn, event, load) or no world: no guard, the exe's drop disarmed
static void guard_rest(bool no_world) {
    if (g_guard_on <= 0) return;
    if (GU.on) {
        if (g_guardlog) LOG("guard: motion %d stopped (%s) at world %.2f s", S.motion, no_world ? "no world" : "the gate shut", sora_totk_world_s());
        GU.on = false, GU.after = !no_world;
    }
    if (GU.armed && GU.set) GU.set(0);
    GU.armed = GU.armed_prev = GU.win = GU.win_prev = GU.can = false, GU.inv = 0;
    GU.life = -1;
}

// once per update BEFORE hurt_tick (LoK guard_frame's hit half): the exe's drops since the last update, else the refund
// of a hit that landed while the drop was asked for. Keeps the hurt reaction away from a guarded hit.
static void guard_hit_tick(void) {
    if (g_guard_on <= 0) return;
    if (GU.blocks) {
        int32_t dmg = 0;
        unsigned n = GU.blocks(&dmg);
        if (n != GU.blocks_seen) {
            GU.blocks_seen = n;
            guard_block(dmg, "exe drop", GU.win_prev || GU.win);
        }
    }
    int32_t life = -1, mx = -1;
    bool have = sora_totk_link_life(&life, &mx) == 1 && mx > 0;
    if (have && guard_refund_ok(GU.armed, GU.life, GU.max, life, mx)) {   // (GU.armed = last update's; life 0 = TotK's death ran: no over-heal, LoK)
        int32_t dmg = GU.life - life;
        sora_totk_link_set_life(GU.life);
        g_guard_refunds++;
        if (g_guardlog) LOG("guard: refund %d quarter hearts (%d -> %d)%s", dmg, life, GU.life, GU.exe ? " (the exe drop missed it)" : "");
        guard_block(dmg, "refund", GU.win_prev || GU.win);
        life = GU.life;
        HU.life = life, HU.max = mx;   // (hurt_tick, next: no drop seen)
    }
    if (have) GU.life = life, GU.max = mx;
}

// once per update AFTER combo_tick (+ the target turn), free play only: the press, the guard motion, the window and the
// exe's drop (LoK guard_press + guard_frame's window half)
static void guard_tick(int verb, float clock_old, float kh) {
    if (g_guard_on <= 0) return;
    double t = sora_totk_world_s();
    if (GU.inv > 0 && (GU.inv -= kh) < 0) GU.inv = 0;
    int ph = verb_phase(verb);
    // a swing (its free frames) or a hurt reaction took the motion over
    if (GU.on && (A.special || HU.on)) {
        if (g_guardlog) LOG("guard: %s takes over at clock %.1f, world %.2f s", A.special ? "a swing" : "a hurt reaction", S.clock, t);
        GU.on = false;
    }
    if (GU.on) {
        if (S.mot) {   // the Guard motions' own frame triggers (sora_totk_combo.h sfx_motion plays only swings')
            int n = g_kbfx_motion ? g_kbfx_motion(S.mot->slot, clock_old, S.clock, NULL) : sora_sfx_motion(S.mot->slot, clock_old, S.clock, NULL);   // (s321 kbfx: LoK kbsw_motion)
            if (n > 0) g_sfx_n += (unsigned)n;
        }
        if (ph != PH_GROUND && !((ph == PH_JUMP || ph == PH_FALL) && move_keeps_special())) guard_end(ph == PH_CLIMB ? "Link climbs" : ph == PH_GLIDE ? "Link glides" : "Link left the ground", false);
        else if (!S.mot || S.clock >= S.mot->frames) guard_end("its end", true);
        else if ((mot_bits(S.mot, S.clock) & RB_FREE) && V.hs > 0.4f) guard_end("free frames, Link moves", true);
    }
    bool stick0 = g_pad_ok && guard_stick_neutral(g_pad.lx, g_pad.ly);
    bool swing_free = !A.special || (mot_bits(S.mot, S.clock) & RB_FREE);
    GU.can = ph == PH_GROUND && swing_ok(verb) && !S.hold && swing_free && !hurt_owns() && !guard_owns() && !roll_owns() &&
             (!g_guard_ab_hook || g_guard_ab_hook());   // (s320 menuc: LoK guardgate, sora_totk_abil.h; NULL = always)   // (s320 moves: not in the Dodge Roll's non-free frames)
    bool autop = g_guard_auto_a >= 0 && t >= g_guard_auto_a && t <= g_guard_auto_b;
    bool press = g_pad_ok && (g_pad.pressed & g_guard_btn);
    // (test aid only: the auto press also restarts the Guard once its window closed, so a scripted proof run keeps it open
    // most of the time; a real press never does)
    bool retest = autop && GU.on && S.motion == MOT_GUARD && S.clock > GUARD_WIN_B && ph == PH_GROUND && !A.special && !HU.on;
    if (((press || autop) && GU.can && stick0) || retest) {
        if (A.special) A.special = SP_NONE, A.after = false, A.d74 = A.d75 = 0, A.hit = false;   // (from a swing's free frames: KH2's reset)
        if (HU.on) HU.on = HU.blow = HU.landing = false;   // (from a reaction's free frames)
        guard_play(MOT_GUARD);
        GU.on = true, GU.after = false, GU.at = t;
        g_guard_n++;
        if (g_guardlog) LOG("guard #%u: %s at world %.2f s, verb %d %s, face %.0f deg (Guard slot %d, window GFR %d..%d)", g_guard_n,
                            press ? g_guard_btn_name : "auto (test)", t, verb, verb_name(verb), S.face * 57.2958f, S.mot ? S.mot->slot : -1,
                            GUARD_WIN_A, GUARD_WIN_B);
    } else if (press && g_guardlog && GU.can) {
        LOG("guard: %s with the stick pushed (%d, %d): TotK's own (no guard), world %.2f s", g_guard_btn_name, g_pad.lx, g_pad.ly, t);
    }
    // the window + the invulnerable frames -> the exe's drop (renewed every update; it lapses by itself)
    SoraTotkEnemy e;
    bool front = true;
    int close_by = guard_enemy(&e, &front);
    GU.win_prev = GU.win, GU.win = guard_window() && (!g_guard_front || front);
    GU.armed_prev = GU.armed, GU.armed = guard_arm(guard_window(), front, g_guard_front, GU.inv, close_by) ||
                                         (g_guard_reflect_up && g_guard_reflect_up());   // (s322 magic2: LoK rf)
    if (GU.set && (GU.armed || GU.armed_prev)) {
        bool exe = GU.set(GU.armed ? 1 : 0) != 0;
        if (exe != GU.exe && GU.armed) {
            GU.exe = exe;
            LOG("guard: %s", exe ? "the exe drops guarded hits (TOTK_SORA_GUARD_DROP=1)" : "the exe does not drop (TOTK_SORA_GUARD_DROP=0 or sorahit off): refund");
        }
    }
}

// the buttons Sora takes from Link (sora_totk_combo.h combo_tick, renewed every update): the guard button while Sora
// could guard with the stick neutral, and in the Guard's non-free frames the guard button + the stick + X (KH2: no move /
// jump), as a swing does
static uint64_t guard_block_extra(void) {
    uint64_t m = g_guard_prev_extra ? g_guard_prev_extra() : 0;
    if (g_guard_on <= 0) return m;
    bool stick0 = g_pad_ok && guard_stick_neutral(g_pad.lx, g_pad.ly);
    if (guard_owns()) m |= g_guard_btn | (g_atk_lock ? PAD_LSTICK | PAD_X : 0);   // (non-free Guard frames)
    else if (GU.can && stick0) m |= g_guard_btn;   // (could guard now; in the Guard's free frames: a new press)
    return m;
}
#endif  // SORA_GUARD_HOST
