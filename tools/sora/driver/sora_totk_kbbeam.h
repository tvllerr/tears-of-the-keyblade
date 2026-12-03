// Sora in TotK (Tears of the Keyblade), s320 kbthrow: Legend of Kairi's Sealing Blade beam, ported EXACTLY from Sora in BotW
// (D:/SoraBotW/src/sw-a41 runtime/sora_kbbeam.h, s216 / s217). User wish (LoK): "the Sealing Blade gets the Master Sword's
// effect: at FULL HEALTH a swing sends flying slashes at the enemy". NOT vanilla KH2: the mod's own crescent (LoK default 1,
// verified by the user on the 0.5.3 trial). Included once by sora_totk.c after sora_totk_kbthrow.h. Game thread only.
//
// The rules are LoK's pure part, included UNCHANGED (sora_kbbeam.h above its KBBEAM_HOST #ifndef: kbb_trigger, the gate, the
// pick, the steer, the move, the swing-plane roll). This file is only the glue, LoK's kbbeam_swing / kbb_launch / kbb_hit /
// kbbeam_tick with Tears' calls:
//  - when: the first live hit window (power > 0) of a combo swing (A.special == SP_ATTACK; finishers too), the Sealing Blade
//    (0x7e01) in the main slot (sora_totk_kb.h; TOTK_SORA_KB off = the Kingdom Key = never), Link at full life
//    (sora_totk_link_life: life >= max; Tears has no HUD max above it: hud_max = max, hv unread). One crescent per swing.
//    Hooked from sora_totk_hits.h sora_totk_hit (g_hit_win_hook: the blade's segment now and one update before).
//  - flight: from the blade tip, level (60..150 KH cm above the feet), along Sora's facing, steering 0.10 rad a KH frame toward
//    the lock-on target (sora_totk_target.h g_tl, locked), else the nearest live enemy in a 30 deg cone within 20 m, else
//    straight; 40 m/s (GUESS of LoK), 20 m range, 0.3 m radius + the enemy's body (sora_totk_hits.h enemy_body).
//  - damage: 33 % of the window's KH2 power through sl_hit (KH2's formula) and the game's damage path (totk_flinch_damage,
//    kind 0: LoK's "plain hit" react 3, GUESS), kill credit / EXP (tl_on_hit), the flinch helper's reaction (totk_on_hit).
//  - look: fx "kbs1_beam_r<roll>" (the crescent in the swing's plane, kbbeamroll 1), fallback "kbs1_beam", "wisdom_bullet";
//    impact "kbs1_beam_hit" (fallback the Keyblade's spark sora_fx_hit); sfx "kbs1_beam" (fallback "wisdom_shot") and
//    "kbs1_beam_hit" (fallback the window's atkp hit sound). Tears' fx player has no id lookup (sora_fx_event by name):
//    a name that does not spawn (-1) falls to the next one, logged once.
// NOT here: LoK's world collision (linkpos_raycast: Tears has no raycast for the driver; the crescent flies through walls
//    until its range, logged at start: report question), Anti / Mickey / Roxas / Link's BotW weapon (no such state in Tears
//    yet), multiplayer (Tears is single player), the Drive / Valor gauges (none yet).
// Settings (sora_totk_cfg: env, else totk.ini without TOTK_), LoK's live keys as env read at start:
//   TOTK_SORA_KBBEAM=1 (default 0 until proven in Tears; LoK kbbeam)   _LOG=0 (default 1 here: Tears logs every action)
//   _SPD=<m/s> (40)  _RANGE=<m> (20)  _R=<cm> (30)  _POW=<%> (33)  _CONE=<deg> (30)  _TURN=<mrad a KH frame> (100)
//   _FIN=0 (1)  _ROLL=0|1|2 (1)  _ROLLDEG=<deg> (-1)
//   TOTK_SORA_KBBEAM_TEST=1 (TEST AID, LoK kbbeamtest): one crescent from Sora's chest once a live enemy is within range,
//   any Keyblade / life.   TOTK_SORA_KBBEAM_EQUIP=1 (TEST AID, needs TOTK_SORA_KB=1): the Debug unlock + the Sealing Blade
//   in the main slot at start (sora_totk_kb.h kbt_set_all / kbt_set_v, logged; the Debug unlock is never saved).
#pragma once
#define KBBEAM_HOST
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wunused-function"
#include "sora_kbbeam.h"   // (Sora in BotW runtime/, its pure part only)
#pragma clang diagnostic pop
#undef KBBEAM_HOST

static int g_kbb_on = 1, g_kbb_log = 1, g_kbb_test = 0, g_kbb_equip = 0;
static float g_kbb_spd = 40.0f, g_kbb_range = 20.0f, g_kbb_r = 0.3f, g_kbb_cone = 30.0f, g_kbb_turn = 0.10f;
static int g_kbb_pct = 33, g_kbb_fin = 1, g_kbb_roll = 1, g_kbb_rolldeg = -1;
#define KBB_ROLL_MOVE_CM 3.0f   // (LoK s217) GUESS: the tip moves >= 3 KH cm across the flight for the sweep rule
#define KBB_ROLL_REL 0.3f       // (LoK s217) GUESS: ... and >= 30 % of its move across it
#define KBB_TEST_ATKP 126       // (LoK) the test crescent's atkp row: A300
static KbbShot g_kbb[KBB_MAX];
static SoraTotkEnemy g_kbb_te[32];   // (the world API's rows behind KbbEnemy: the damage path takes them)
static KbbGate g_kbb_gate = {-(1 << 30), {-(1 << 30), -(1 << 30)}};
static unsigned long long g_kbb_tick_ms;
static char g_kbb_el[KBB_MAX][24];   // the element name each crescent draws (respawned by name)
static unsigned g_kbb_launches, g_kbb_hits;
static void (*g_kbb_prev_hook)(const SoraTotkHit *, const float *, const float *);

static int kbb_enemies(KbbEnemy *e, int max) {
    int n = sora_totk_enemies(g_kbb_te, max < 32 ? max : 32, g_kbb_range * 1.5f + 5);
    for (int i = 0; i < n; i++) {
        if (kt_dead(&g_kbb_te[i])) g_kbb_te[i].life = 0;   // (killed earlier this update: its life reads late)
        e[i].actor = g_kbb_te[i].actor, e[i].life = g_kbb_te[i].life;
        memcpy(e[i].pos, g_kbb_te[i].pos, sizeof e[i].pos);
        enemy_body(g_kbb_te[i].name, &e[i].r, &e[i].h);
    }
    return n < 0 ? 0 : n;
}

// spawn the crescent's element by name, falling back as LoK's kbb_assets did (one log line per missing name)
static int kbb_fx_spawn(KbbShot *b, int k, const char *first, float yaw) {
    static const char *const fb[] = {"kbs1_beam", "wisdom_bullet"};
    static int said;
    const char *nm = first;
    for (int i = -1; i < 2; i++) {
        if (i >= 0) nm = fb[i];
        if (!nm) continue;
        int h = sora_fx_event(nm, b->pos, yaw, KH_SCALE);
        if (h >= 0) { snprintf(g_kbb_el[k], sizeof g_kbb_el[k], "%s", nm); return b->fx = h; }
        if (!(said & (1 << (i + 1)))) said |= 1 << (i + 1), LOG("[kbbeam] fx %s not drawn (fx.bin without it / effects off)", nm);
    }
    g_kbb_el[k][0] = 0;
    return b->fx = -1;
}

static void kbb_launch(int atkp, int power, int item, const float tip[3], const float feet[3], float face, const char *why, float roll,
                       int rule) {
    KbbShot *b = NULL;
    int k = 0;
    for (int i = 0; i < KBB_MAX && !b; i++) if (!g_kbb[i].on) b = &g_kbb[i], k = i;
    if (!b) {   // full: the oldest gives way
        b = &g_kbb[0], k = 0;
        for (int i = 1; i < KBB_MAX; i++) if (g_kbb[i].t > b->t) b = &g_kbb[i], k = i;
        if (b->fx >= 0) fx_kill(b->fx);
    }
    memset(b, 0, sizeof *b);
    b->on = true, b->blade = 0, b->atkp = atkp, b->power = power, b->item = item, b->fx = -1, b->roll = roll, b->rule = rule;
    b->pos[0] = tip[0], b->pos[2] = tip[2];
    b->pos[1] = kbb_launch_y(tip[1], feet[1], 60 * KH_SCALE, 150 * KH_SCALE);   // GUESS heights (LoK)
    b->dir[0] = sinf(face), b->dir[1] = cosf(face);
    KbbEnemy e[32];
    int n = kbb_enemies(e, 32);
    int pick = kbb_pick(b->pos, b->dir, g_tl.locked ? g_tl.actor : 0, e, n, g_kbb_range, cosf(g_kbb_cone * 3.14159265f / 180));
    b->target = pick >= 0 ? e[pick].actor : 0;
    char el[24] = "";
    if (roll >= 0) snprintf(el, sizeof el, "kbs1_beam_r%03d", kbb_roll_slot(roll) * KBB_ROLL_STEP);
    kbb_fx_spawn(b, k, el[0] ? el : NULL, face);
    int se = sora_sfx_event("kbs1_beam", 1.0f);
    if (se < 0) se = sora_sfx_event("wisdom_shot", 1.0f);
    g_kbb_launches++;
    if (g_kbb_log)
        LOG("[kbbeam] launch (%s) blade 0, item 0x%x, atkp %d power %d -> beam power %d%%, at %.2f %.2f %.2f yaw %.0f, target %llx%s, "
            "roll %.0f (%s) -> %s (fx %d, SE %d), world %.2f s",
            why, item, atkp, power, g_kbb_pct, b->pos[0], b->pos[1], b->pos[2], face * 180 / 3.14159265f, (unsigned long long)b->target,
            !b->target ? " (straight)" : g_tl.locked && b->target == g_tl.actor ? " (lock-on)" : " (cone)", roll, KBB_RULE[rule],
            g_kbb_el[k][0] ? g_kbb_el[k] : "none", b->fx, se, sora_totk_world_s());
}

// the Keyblade in the main slot (sora_totk_kb.h; off = LoK's default, the Kingdom Key)
static int kbb_item(void) {
    int kb[KB_SLOTS];
    uint32_t own;
    kbt_vals(kb, &own);
    return kb[KB_MAIN];
}

// (LoK kbbeam_swing) sora_totk_hits.h g_hit_win_hook: every update of a live window (power > 0); decides once per swing
static void kbbeam_swing(const SoraTotkHit *c, const float *prev, const float *now) {
    if (g_kbb_prev_hook) g_kbb_prev_hook(c, prev, now);
    if (!g_kbb_on || !kbb_gate_ask(&g_kbb_gate, c->swing, 0)) return;
    int32_t life = 0, max = 0;
    KbbIn in = {.on = true, .item = kbb_item(), .attack = A.special == SP_ATTACK, .finisher = c->win->kind != 0,
                .allow_fin = g_kbb_fin != 0, .power = c->win->power,
                .link_weapon = GH.hand,    // (s321 gear2, LoK: Link's weapon in his hand = no beam, KBB_LINKWPN)
                .anti = fm_in_anti()};     // (s321 anti, LoK .anti = IN_ANTI: KBB_BODY, no beam)
    int why = kbb_trigger(&in);
    if (why == KBB_HURT || why == KBB_GO) {   // (the life reads only when everything else says yes)
        if (!sora_totk_link_life(&life, &max)) life = max = 0;
        in.life = life, in.hud_max = max, in.hv = 0;
        why = kbb_trigger(&in);
    }
    if (why != KBB_GO) {
        if (g_kbb_log && in.item == KBB_SEALING)
            LOG("[kbbeam] swing %d: no beam (%s; life %d, full = %d)", c->swing, KBB_REASON[why], in.life, kbb_full_max(in.hud_max, in.hv));
        return;
    }
    kbb_gate_fired(&g_kbb_gate, c->swing);
    int rule;
    float roll = kbb_roll_pick(g_kbb_roll, g_kbb_rolldeg, false, prev, now, c->face, KBB_ROLL_MOVE_CM * KH_SCALE, KBB_ROLL_REL, &rule);
    kbb_launch(c->win->atkp, c->win->power, in.item, now + 3, c->feet, c->face, in.finisher ? "finisher" : "swing", roll, rule);
}

static void kbb_end(KbbShot *b, const char *how, bool fade) {
    if (b->fx >= 0 && fx_alive(b->fx)) {
        if (fade) fx_fadeout(b->fx, 6);
        else fx_kill(b->fx);
    }
    b->on = false;
    if (g_kbb_log) LOG("[kbbeam] end (%s) at %.2f %.2f %.2f after %.2f m, %.0f KH frames", how, b->pos[0], b->pos[1], b->pos[2], b->flown, b->t);
}

static void kbb_impact(KbbShot *b) {
    if (sora_fx_event("kbs1_beam_hit", b->pos, atan2f(b->dir[0], b->dir[1]), KH_SCALE) < 0) sora_fx_hit(b->pos, 0);
}

static void kbb_hit(KbbShot *b, SoraTotkEnemy *e) {
    int pw = (int)lroundf((float)b->power * (float)g_kbb_pct / 100.0f);
    if (pw < 1) pw = 1;
    char why[200];
    int dmg = sl_hit(e, pw, why, (int)sizeof why);
    float hx = e->pos[0] - b->pos[0], hz = e->pos[2] - b->pos[2];
    int react = 3, kb1 = 0x7fff, kb2 = 0, hk = 0;   // (s321 airhold: LoK kbb_hit's plain hit, no atkp row)
    if (g_ah_pre) hk = g_ah_pre(e, hk, 0, &react, &kb1, &kb2);
    int before = e->life, after = totk_flinch_damage(e, dmg, hx, hz, hk);   // GUESS: LoK's plain hit (react 3)
    kbb_impact(b);
    if (sora_sfx_event("kbs1_beam_hit", 1.0f) < 0) sora_sfx_hit(b->atkp, 1.0f, e->pos);
    if (after < 0) {
        g_hits_refused++;
        LOG("[kbbeam] HIT %s id %u refused by the world API (gone this update)", e->name, e->id);
        return;
    }
    e->life = after;
    g_hits_n++, g_kbb_hits++;
    if (g_ah_post) g_ah_post(e, b->pos, react, kb1, kb2, "kbbeam");   // (s321 airhold: LoK ah_hit)
    if (g_kbb_log)
        LOG("[kbbeam] HIT %s id %u (%llx): life %d -> %d at %.2f %.2f %.2f: power %d x %d%% = %d -> damage %d, after %.2f m; %s", e->name,
            e->id, (unsigned long long)e->actor, before, after, e->pos[0], e->pos[1], e->pos[2], b->power, g_kbb_pct, pw, dmg, b->flown, why);
    if (after == 0) {
        g_kills_n++;
        LOG("KILL %s id %u by the Sealing Blade's beam (kills %u)", e->name, e->id, g_kills_n);
        kill_watch(e);
    }
    if (g_on_blade_hit) g_on_blade_hit(b->atkp);   // (LoK kbb_hit dg_hit: the Drive gauge, s320 drive)
    tl_on_hit(e, after);
    if (after == 0) on_kill_hit(e);
    float dir[3] = {b->dir[0], 0, b->dir[1]};
    totk_on_hit(e->actor, e->id, dmg, dir, 0, b->atkp);
}

// TEST AID (TOTK_SORA_KBBEAM_EQUIP=1): the Sealing Blade in the main slot, in free play (after the save's Keyblades were
// read: sora_totk_kb.h sets the save's own set at its load), again whenever another Keyblade is in the main slot (3 times)
static void kbb_test_equip(void) {
    static int tries;
    if (!g_kbb_equip || kbb_item() == KBB_SEALING || tries >= 3) return;
    tries++;
    kbt_set_all(1, "kbbeam test equip");
    int r = kbt_set_v(KB_MAIN, KBB_SEALING, "kbbeam test equip");
    LOG("[kbbeam] TEST AID equip %d: the Sealing Blade (0x%x) in the main slot -> %d, main now 0x%x", tries, KBB_SEALING, r, kbb_item());
}

// (LoK kbbeam_tick) every free-play update after the hits
static void kbbeam_tick(float kh, const float feet[3], float face) {
    kbb_test_equip();
    if (!g_kbb_on && !g_kbb_test) return;
    unsigned long long nowms = GetTickCount64();
    bool gap = g_kbb_tick_ms && nowms - g_kbb_tick_ms > 1000;   // (not driven for a while: event, menu, load)
    g_kbb_tick_ms = nowms;
    KbbEnemy e[32];
    int n = -1;
    if (g_kbb_test) {   // TEST AID: one crescent once a live enemy is within range (LoK kbbeamtest: at once)
        n = kbb_enemies(e, 32);
        int close = -1;
        for (int i = 0; i < n && close < 0; i++) {
            float dx = e[i].pos[0] - feet[0], dz = e[i].pos[2] - feet[2];
            if (e[i].life > 0 && dx * dx + dz * dz < g_kbb_range * g_kbb_range) close = i;
        }
        if (close >= 0) {
            g_kbb_test = 0;
            float tip[3] = {feet[0] + sinf(face) * 0.5f, feet[1] + 100 * KH_SCALE, feet[2] + cosf(face) * 0.5f};
            int rule;
            float roll = kbb_roll_pick(g_kbb_roll, g_kbb_rolldeg, true, NULL, NULL, face, 0, 0, &rule);
            kbb_launch(KBB_TEST_ATKP, 100, kbb_item(), tip, feet, face, "TEST AID kbbeamtest", roll, rule);
            n = -1;
        }
    }
    for (int k = 0; k < KBB_MAX; k++) {
        KbbShot *b = &g_kbb[k];
        if (!b->on) continue;
        if (gap) { kbb_end(b, "not driven", false); continue; }
        if (n < 0) n = kbb_enemies(e, 32);
        b->t += kh;
        int ti = -1;
        for (int i = 0; i < n && b->target; i++) if (e[i].actor == b->target && e[i].life > 0) ti = i;
        if (b->target && ti < 0) b->target = 0;   // (gone / dead: straight on)
        if (ti >= 0) kbb_steer(b->dir, b->pos, e[ti].pos, g_kbb_turn * kh);
        float dist = g_kbb_spd * kh * KBB_FRAME_S, left = g_kbb_range - b->flown;
        if (dist > left) dist = left;
        int hi;
        int r = kbb_move(b, dist, e, n, g_kbb_r, g_kbb_range, 0.25f, &hi);
        float yaw = atan2f(b->dir[0], b->dir[1]);
        if (r == KBB_HIT) {
            kbb_hit(b, &g_kbb_te[hi]);
            kbb_end(b, "hit", false);
            continue;
        }
        if (r == KBB_RANGE) { kbb_end(b, "range", true); continue; }
        if (b->t > g_kbb_range / (g_kbb_spd > 1 ? g_kbb_spd : 1) / KBB_FRAME_S * 2 + 30) { kbb_end(b, "time", true); continue; }
        if (b->fx >= 0 && fx_alive(b->fx)) fx_move(b->fx, b->pos, yaw);
        else if (g_kbb_el[k][0] && b->respawns < 3) b->respawns++, kbb_fx_spawn(b, k, g_kbb_el[k], yaw);   // (a one-shot element ended mid-flight)
    }
}
// a rest (event, load, not drawn): every crescent ends
static void kbbeam_rest(void) {
    for (int k = 0; k < KBB_MAX; k++)
        if (g_kbb[k].on) kbb_end(&g_kbb[k], "rest", false);
}

static void kbbeam_init(void) {
    const char *v;
#define KBB_I(name, var, lo, hi) if ((v = sora_totk_cfg(name)) && *v) var = atoi(v) < (lo) ? (lo) : atoi(v) > (hi) ? (hi) : atoi(v)
    KBB_I("TOTK_SORA_KBBEAM", g_kbb_on, 0, 1);
    KBB_I("TOTK_SORA_KBBEAM_LOG", g_kbb_log, 0, 1);
    KBB_I("TOTK_SORA_KBBEAM_TEST", g_kbb_test, 0, 1);
    KBB_I("TOTK_SORA_KBBEAM_EQUIP", g_kbb_equip, 0, 1);
    KBB_I("TOTK_SORA_KBBEAM_POW", g_kbb_pct, 0, 1000);
    KBB_I("TOTK_SORA_KBBEAM_FIN", g_kbb_fin, 0, 1);
    KBB_I("TOTK_SORA_KBBEAM_ROLL", g_kbb_roll, 0, 2);
    KBB_I("TOTK_SORA_KBBEAM_ROLLDEG", g_kbb_rolldeg, -1, 1000);
#undef KBB_I
    if ((v = sora_totk_cfg("TOTK_SORA_KBBEAM_SPD")) && *v) g_kbb_spd = atoi(v) < 1 ? 1.0f : (float)atoi(v);
    if ((v = sora_totk_cfg("TOTK_SORA_KBBEAM_RANGE")) && *v) g_kbb_range = atoi(v) < 1 ? 1.0f : (float)atoi(v);
    if ((v = sora_totk_cfg("TOTK_SORA_KBBEAM_R")) && *v) g_kbb_r = (atoi(v) < 0 ? 0 : atoi(v)) * 0.01f;
    if ((v = sora_totk_cfg("TOTK_SORA_KBBEAM_CONE")) && *v) g_kbb_cone = (float)(atoi(v) < 0 ? 0 : atoi(v) > 180 ? 180 : atoi(v));
    if ((v = sora_totk_cfg("TOTK_SORA_KBBEAM_TURN")) && *v) g_kbb_turn = (atoi(v) < 0 ? 0 : atoi(v)) * 0.001f;
    if (g_kbb_equip && !kbt_on()) LOG("[kbbeam] TEST AID equip: refused (TOTK_SORA_KB is off)"), g_kbb_equip = 0;
    if (!g_kbb_on) { LOG("[kbbeam] off (TOTK_SORA_KBBEAM=1 = LoK's Sealing Blade beam at full life)%s", g_kbb_test ? "; TEST AID crescent queued" : ""); return; }
    if (!g_combo_on) { LOG("[kbbeam] off: the combo is off"); g_kbb_on = 0; return; }
    if (!MGX.alive) {   // (magic off: magic_init left its fx handles unread; the crescent moves through them too)
        HMODULE exe = GetModuleHandleA(NULL);
        MGX.alive = (int (*)(int))(void *)GetProcAddress(exe, "sora_fx_alive");
        MGX.move = (void (*)(int, const float *, float))(void *)GetProcAddress(exe, "sora_fx_move");
        MGX.kill = (void (*)(int))(void *)GetProcAddress(exe, "sora_fx_kill");
        MGX.fadeout = (void (*)(int, float))(void *)GetProcAddress(exe, "sora_fx_fadeout");
    }
    g_kbb_prev_hook = g_hit_win_hook, g_hit_win_hook = kbbeam_swing;
    LOG("[kbbeam] ON: a Sealing Blade swing at full life sends a crescent (LoK); main Keyblade now 0x%x%s; speed %.0f m/s, range %.0f m, "
        "radius %.2f m, power %d%%, cone %.0f deg, turn %.3f, finishers %s, roll %d / %d; NO world collision in Tears (flies to its range)%s",
        kbb_item(), kbb_item() == KBB_SEALING ? " (the Sealing Blade)" : "", g_kbb_spd, g_kbb_range, g_kbb_r, g_kbb_pct, g_kbb_cone,
        g_kbb_turn, g_kbb_fin ? "too" : "none", g_kbb_roll, g_kbb_rolldeg, g_kbb_test ? "; TEST AID crescent queued" : "");
}
static void kbbeam_unload(void) {
    for (int k = 0; k < KBB_MAX; k++)
        if (g_kbb[k].on && g_kbb[k].fx >= 0) fx_kill(g_kbb[k].fx), g_kbb[k].on = false;
}
