// Sora in TotK (Tears of the Keyblade), s321 forms2: Limit Form's own commands, ported EXACTLY from Legend of Kairi
// (D:/SoraBotW/src/sw-a41 runtime/sora_limit.h, sora_limfx.h, sora.c's Limit page + lm_chain / lm_tick_press / lm_frame;
// same names, rules and log words). Included once by sora_totk_form.h (needs FM, the menu hooks, the hit path). Game thread.
//
// LoK (s89 b4-limit): in Limit Form the command menu's Magic slot is "Limit" (cmd 707 SubMenu 12; label 23) with four
// MP-cost Limit commands (cmd 698 Sonic Rave, 701 Last Arcanum, 704 Strike Raid, 683 Infinity; Limit's plrp row order).
// Each is a chain of Limit's own motions (ids in code, Q12): Sonic Rave 211 -> 212 x3 -> 213 (finisher); Last Arcanum
// 221 -> 222..226 -> 227; Strike Raid 231 -> 232 (throw) -> 234 (catch) -> 232 (throw) -> 234 -> 233 (Judgment) -> 234;
// Infinity 241 -> 242..246 -> 247 (17 shots). The follow-ups are the ATTACK button (KH2's Triangle prompts are not drawn):
// a press any time during a step queues the next one; a step that ends with nothing queued ends the Limit (KH2: "Execute
// the attacks quickly, or the limit will be canceled!"). TOTK_SORA_LMAUTO=1 = the whole chain without presses (LoK's live
// "lmauto"). The repeat counts and Impact's 17 shots are LoK's GUESS (KH2 runs them on its 'limi' BDX script).
// MP: the cost (cmd.json Cost by Id, never compiled in) paid at the start (mp_change: below 0 = MP Charge, as a spell); the
// rows grey out in MP Charge / at 0 MP / while one runs and show "can't afford" (state 2) below the cost (LoK GUESS).
// A start needs Limit Form, Sora on the ground, nothing but a swing / guard playing, step 0's motion. While it runs the
// pad's attack / jump / roll go to nobody else; each step snaps his facing to the Limit's target (the lock block's, else
// KH2's auto target within LM_TARGET_R; LoK GUESS = a snap). Limit EXP: +1 per FINISHING move started (ll_finish).
// The hits: Limit's own blade bake (forms/limit_hits.bin, sora_totk_form.h fm_hit_blades: blade 0 in SP_LIMIT too).
// The flights (LoK lm_spawn / lm_frame): Raid / Judgment = the Keyblade thrown at 232's / 233's frame trigger 9 (default
// frame 8 / 27): speed 30 KH cm a frame, homing 0.087266 rad a frame on the Limit's target + 90 cm, hit radius 160 cm,
// dy -50..220, each enemy once a leg, back after 24 frames or at its target, caught within 60 cm (LoK GUESSES, kept); atkp
// 1866 / 1867 Power (atkp.json) x 100 %. Infinity = 247's frame trigger 7 (default frame 2): 17 shots from the Keyblade tip
// in a ring across his facing, speed 16, homing on targets within 1000 cm (the Limit's target first: 3 shots), life 150 +
// rand 30, radius 80, atkp 1862 Power x 40 % (LoK's lmshotdmg default, as Wisdom's shot).
// Effects (LoK sora_limfx.h): the motions' frame trigger 1 (element = param) -> fx + SE "limit_fx_<el>" on LF_EL's bone;
// K435 (slot 984) trigger 9 -> "limit_charge" at the tip; flights: limit_raid_trail (+ its SE), limit_shot, limit_catch.
// The thrown Keyblade is drawn off Limit's body by the exe's sora_draw_actor_weapon_at (an older exe: it stays in his hand).
// Not here (LoK has them): the Limit rows' MP cost column (Tears' SoraHudPage has none: GUESS what the HUD shows), Limit's
// own Dodge Roll (sora_totk_moves.h, rollfix's lane), the duel, live keys (env at start).
// Settings (sora_totk_cfg: env, else totk.ini without TOTK_): TOTK_SORA_LMAUTO=1 (LoK lmauto, default 0),
// TOTK_SORA_LMSHOTDMG=<%> (40), TOTK_SORA_LMRAIDDMG=<%> (100), TOTK_SORA_LMLOG=0 (1).
// TEST AID: TOTK_SORA_LMTEST=<rows> (e.g. 0 or 0123: in Limit Form, a live enemy within 8 m, Sora free on the ground and
// 2 s after the last Limit: the next row of the list is requested as the Limit page's A does; LoK's live "set limit <n>").
// (s321 share4) The rules are LoK's own code now: sw-a41 runtime/sora_limit_core.h through -I (the commands' chains LM_CMDS,
// the page's row states, the flights' start / homing / hits / return / catch, Infinity's ring, the effects' trigger table
// LF_EL + scan; recon/s321/S321_HELPER_SHARE4.md). What stays here is Tears' glue (state, settings, the menu hooks, Tears'
// motion play, the lock block's target + id, the world API's enemies + damage path, fx / SE, logs).
#pragma once
// (SP_LIMIT 6 = A.special: a Limit command's step plays; defined in sora_totk_form.h: combo 1, magic 2, items 3, drive 4, kbthrow 5)
#define LM_SUB 5     // M.sub: the Limit page (magic 1, abilcmd 2, drive 3, items 4)
#define LM_LABEL_MAGIC 1  // the slot's own label (Magic); LM_LABEL_TOP 23 (core) = "Limit" + the rows 24..27 (Tears' SKLX has 75 labels)
#include "sora_limit_core.h"   // (LoK's: LM_N, LM_LABEL_TOP, LM_TARGET_R, LM_SHOTS, LmStep, LMA_*, LmCmd, LM_CMDS, LmShot, LF_EL, LF_N)
static bool lmc_has_motion(int motion) { return mot_of(motion) != NULL; }
int sora_sfx_hit(int atkp_row, float gain, const float pos[3]);   // (sora_totk_sfx.c = BotW's sora_sfx.c)
static const int LM_ATKP[3] = {LMC_ATKP_RAID, LMC_ATKP_JUDGMENT, LMC_ATKP_SHOT};   // Raid, Judgment, Infinity's shot (their Power: atkp.json)

static struct {
    bool on, queued, spawned, face, live;
    int cmd, step, req;
    uint64_t target;
    uint32_t target_id;
} LM = {.req = -1};
static int g_lm_cost[LM_N] = {-1, -1, -1, -1};   // cmd.json Cost (MP)
static int g_lm_pow[3] = {-1, -1, -1};           // atkp.json Power of LM_ATKP
static int g_lm_auto = 0, g_lm_shot_pct = 40, g_lm_raid_pct = 100, g_lm_log = 1;
static bool g_lm_ok;   // costs + powers read
static unsigned g_lm_runs, g_lm_hits, g_lm_fin;
static char g_lm_test[16];   // TEST AID rows
static int g_lm_test_i;
static double g_lm_test_at;
static void (*g_lm_prev_filter)(void);
static void (*g_lm_prev_sub)(uint64_t *press);
static void (*g_lm_prev_page)(SoraHudPage *pg);

static bool lm_in_limit(void) { return FM.st == FM_FORM && FM.form == FORM_LIMIT; }
static int lm_top_state(void) { return lmc_top_state(lm_in_limit(), mp_charging(), MP.mp); }
static int lm_row_state(int i) { return lmc_row_state(i, lm_in_limit(), mp_charging(), MP.mp, LM.on, i >= 0 && i < LM_N ? g_lm_cost[i] : -1); }

// ---- the menu (magic.h hooks; LoK sora.c menu_tick's slot 1 in Limit Form + lm_menu_tick + the HUD's page 3)
static bool lm_magic_open(uint64_t *press) {   // A / Right on slot 1 in Limit Form: the Limit page; false = greyed (error)
    if (lm_top_state() != 0) return false;
    M.sub = LM_SUB, M.sub_cursor = 0, *press &= ~MG_A, MG_SFX("submenu");
    LOG("[limit] menu: Limit page open (MP %.0f)", MP.mp);
    return true;
}
static void lm_request(int i, const char *how) {
    if (i < 0 || i >= LM_N) return;
    LM.req = i;
    LOG("[limit] command %s requested (%s)", LM_CMDS[i].name, how);
}
static void lm_sub_tick(uint64_t *press) {
    if (M.sub != LM_SUB) { if (g_lm_prev_sub) g_lm_prev_sub(press); else M.sub = -1; return; }
    if (!lm_in_limit()) { M.sub = -1, M.cursor = 0; return; }   // (reverted with the page open)
    if (*press & MG_UP) M.sub_cursor = (M.sub_cursor + LM_N - 1) % LM_N, MG_SFX("cursor");
    if (*press & MG_DOWN) M.sub_cursor = (M.sub_cursor + 1) % LM_N, MG_SFX("cursor");
    if (*press & (MG_B | MG_LEFT)) {
        *press &= ~MG_B;
        M.sub = -1, M.cursor = 1;
        MG_SFX("cancel"), LOG("[limit] menu: Limit page closed");
    } else if (*press & MG_A) {
        *press &= ~MG_A;
        int i = M.sub_cursor;
        if (M.dead > 0 || lm_row_state(i) >= 4) {
            MG_SFX("error");
            LOG("[limit] menu: %s greyed (MP %.0f, charge %d, running %d)", LM_CMDS[i].name, MP.mp, mp_charging(), LM.on);
            return;
        }
        lm_request(i, "Limit page");
    }
}
static void lm_page(SoraHudPage *pg) {
    if (g_lm_prev_page) g_lm_prev_page(pg);
    if (!lm_in_limit()) return;
    pg->top_state[1] = (uint8_t)lm_top_state();   // (slot 1 = "Limit" in Limit Form)
    if (M.sub == LM_SUB) {   // (LoK: the Limit page drawn as the Drive page's look: no title; no MP cost column in Tears)
        pg->sub = 2, pg->n_sub = LM_N, pg->sub_cursor = M.sub_cursor;
        for (int i = 0; i < LM_N; i++) pg->sub_label[i] = (uint8_t)LM_CMDS[i].label, pg->sub_state[i] = (uint8_t)lm_row_state(i);
    }
}
static int lm_top_label(void) { return lm_in_limit() ? LM_LABEL_TOP : LM_LABEL_MAGIC; }

// ---- the flights (LoK's LmShot: Strike Raid's Keyblade, Infinity's shots; KH cm / KH frames, world metres for positions)
static LmShot g_lms[LM_SHOTS];
static void (*g_lm_weapon_at)(int, const float *, float, float);
static bool g_lm_weapon_tried;
static void lm_blade_hand(void) {   // the Keyblade back in Sora's hand (weapon_at pos NULL)
    if (g_lm_weapon_at && FM.actor[FORM_LIMIT] > 0) g_lm_weapon_at(FM.actor[FORM_LIMIT], NULL, 0, 0);
}
static void lm_shots_kill(void) {
    for (int i = 0; i < LM_SHOTS; i++)
        if (g_lms[i].on) { if (g_lms[i].fx >= 0) dv_fx_kill(g_lms[i].fx); g_lms[i].on = false; }
    lm_blade_hand();
}

// ---- the chain (LoK lm_end / lm_abort / lm_play_step / lm_chain)
static void lm_end(const char *why) {
    if (!LM.on) return;
    LOG("[limit] %s ended at step %d/%d (%s)", LM_CMDS[LM.cmd].name, LM.step + 1, LM_CMDS[LM.cmd].n, why);
    LM.on = LM.queued = false;
}
static void lm_abort(const char *why) {   // (fm_revert / death / load: the flights go too)
    LM.req = -1;
    lm_end(why);
    lm_shots_kill();
}
static void lm_play_step(void) {
    const LmStep *s = &LM_CMDS[LM.cmd].st[LM.step];
    const Mot *m = mot_of(s->motion);
    if (!m) return;
    S.motion = s->motion, S.clock = 0, S.mot = m, S.hold = false, g_gblend = -1;   // (LoK play(): a cut to its start)
    A.special = SP_LIMIT, A.air = false, A.after = false, A.swing++, A.win_said = 0;
    LM.spawned = false, LM.face = true;
    sfx_motion(-1, 0);   // (frame-0 triggers, as a swing's)
    if (s->need == 2) g_lm_fin++, ll_finish(LM_CMDS[LM.cmd].name);   // (KH2: 1 Limit EXP per finishing move unleashed)
    if (g_lm_log)
        LOG("[limit] %s step %d/%d: motion %d slot %d (%d frames)%s%s", LM_CMDS[LM.cmd].name, LM.step + 1, LM_CMDS[LM.cmd].n,
            s->motion, m->slot, m->frames, s->need == 2 ? " FINISHER" : s->need ? " (follow-up)" : "",
            s->act == LMA_RAID ? " throw" : s->act == LMA_JUDGMENT ? " Judgment throw" : s->act == LMA_SHOTS ? " shots" : "");
}
// before combo_tick's end check (sora_totk.c limit_pre): the step that just ended -> the next one, or the end of the Limit
static void lm_chain(void) {
    if (!LM.on) return;
    if (A.special != SP_LIMIT) { lm_end("interrupted (hit / fall / revert)"); return; }
    if (!S.mot || S.clock < S.mot->frames) return;
    int nx = 0, r = lmc_next(&LM_CMDS[LM.cmd], LM.step, &LM.queued, g_lm_auto, &nx);   // (a motion missing from the bake: skipped)
    // (LoK: the Limit ends, the motion's own end follows: combo_tick's end check right after = attack_end)
    if (r == LMC_DONE) { lm_end("done"); return; }
    if (r == LMC_CANCEL) { lm_end("no follow-up press: canceled"); return; }
    LM.step = nx;
    lm_play_step();
}

// LoK lm_tick_press, in the pad latch (g_pad_filter: before the swing's / the menu's press checks): start a requested
// command; while one runs, the attack press = the follow-up and attack / jump / roll go to nobody else; each step's facing
static void lm_pad_filter(void) {
    if (LM.live) {
        uint64_t *press = &g_pad.pressed;
        if (LM.req >= 0) {
            int i = LM.req;
            LM.req = -1;
            bool ground = S.ph == PH_GROUND && !S.hold && !hurt_owns() && !roll_owns();
            bool busy = A.special && A.special != SP_ATTACK;   // (LoK: + SP_GUARD = Tears' GU, not an A.special)
            const LmCmd *c = &LM_CMDS[i];
            if (!lm_in_limit() || LM.on || lm_row_state(i) >= 4 || !ground || busy || !mot_of(c->st[0].motion)) {
                sora_sfx_event("error", 1);
                LOG("[limit] %s refused (in Limit %d, running %d, state %d, ground %d, special %d, motion %d %s)", c->name,
                    lm_in_limit(), LM.on, lm_row_state(i), ground, A.special, c->st[0].motion, mot_of(c->st[0].motion) ? "ok" : "MISSING");
            } else {
                float mp0 = MP.mp;
                mp_change(-g_lm_cost[i]);
                const Target *t = g_tl.actor ? target_of(g_tg, g_ntg, g_tl.actor) : NULL;
                if (!t || t->life <= 0) t = target_auto(g_tg, g_ntg, S.face, LM_TARGET_R);
                LM.on = true, LM.cmd = i, LM.step = 0, LM.queued = false, LM.target = t ? t->actor : 0, LM.target_id = t ? t->id : 0;
                menu_executed();   // (re:0x3B21D0: executed)
                g_lm_runs++;
                LOG("[limit] LIMIT %s (cmd %d): MP %.0f -> %.0f%s, target %llx", c->name, c->cmd, mp0, MP.mp,
                    mp_charging() ? " (MP Charge)" : "", (unsigned long long)LM.target);
                lm_play_step();
            }
        }
        if (LM.on) {
            if (*press & PAD_Y) {
                if (!LM.queued && g_lm_log) LOG("[limit] follow-up press at step %d (clock %.1f)", LM.step + 1, S.clock);
                LM.queued = true;
            }
            *press &= ~(PAD_Y | MG_A | MG_B | MG_Y);   // (LoK: BTN_ATTACK | BTN_JUMP | BTN_ROLL)
            if (LM.face) {   // (each step turns to the Limit's target: KH2's Limit motions home on it; LoK GUESS = a snap)
                LM.face = false;
                const Target *t = LM.target ? target_of(g_tg, g_ntg, LM.target) : NULL;
                if (!t || t->life <= 0) {
                    t = target_auto(g_tg, g_ntg, S.face, LM_TARGET_R);
                    LM.target = t ? t->actor : 0, LM.target_id = t ? t->id : 0;
                }
                if (t && t->hd > 1) {
                    S.face = atan2f(t->d[0], t->d[1]);
                    g_tf.own = true, g_tf.face = S.face;   // (sora_totk_target.h: kept through the step, as the kbthrow's)
                }
            }
        }
    }
    if (g_lm_prev_filter) g_lm_prev_filter();
}

// one flight hits one enemy (LoK lm_hit: power x pct, KH2's formula through sl_hit, the game's damage path)
static void lm_hit(LmShot *o, SoraTotkEnemy *e, const float feet[3]) {
    char why[200];
    int dmg = sl_hit(e, lmc_power(o->power, o->pct), why, (int)sizeof why);
    float hx = e->pos[0] - feet[0], hz = e->pos[2] - feet[2];
    int kind = o->kind == LMA_JUDGMENT ? 1 : 0;   // (GUESS: Judgment's atkp react 11 = a blow = a finisher's fling, LoK ah_class)
    int react = 3, kb1 = 0x7fff, kb2 = 0, hk = kind;   // (s321 airhold: LoK lm_hit's row)
    if (g_ah_pre) hk = g_ah_pre(e, hk, o->atkp, &react, &kb1, &kb2);
    int before = e->life, after = totk_flinch_damage(e, dmg, hx, hz, hk);
    if (after < 0) {
        g_hits_refused++;
        LOG("[limit] HIT %s id %u refused by the world API (gone this update)", e->name, e->id);
        return;
    }
    e->life = after;
    if (g_ah_post) g_ah_post(e, o->pos, react, kb1, kb2, "limit");   // (s321 airhold: LoK ah_hit)
    g_hits_n++, g_lm_hits++;
    sora_fx_event(o->kind == LMA_SHOTS ? "hit" : "hit_finish", o->pos, 0, KH_SCALE);
    sora_sfx_hit(o->atkp, 1.0f, e->pos);
    LOG("[limit] HIT %s id %u: life %d -> %d (damage %d) by %s: atkp %d power %d x %d%%, %.2f m from Sora; %s", e->name, e->id,
        before, after, dmg, o->kind == LMA_RAID ? "Raid" : o->kind == LMA_JUDGMENT ? "Judgment" : "Infinity shot", o->atkp, o->power,
        o->pct, sqrtf(hx * hx + hz * hz), why);
    if (after == 0) {
        g_kills_n++;
        LOG("KILL %s id %u by Limit's %s (kills %u)", e->name, e->id, o->kind == LMA_SHOTS ? "Infinity" : "Strike Raid", g_kills_n);
        kill_watch(e);
    }
    if (g_on_blade_hit) g_on_blade_hit(o->atkp);   // (LoK lm_hit dg_hit)
    tl_on_hit(e, after);
    if (after == 0) on_kill_hit(e);
    float l = sqrtf(o->dir[0] * o->dir[0] + o->dir[2] * o->dir[2]), dir[3] = {l > 1e-4f ? o->dir[0] / l : 0, 0, l > 1e-4f ? o->dir[2] / l : 1};
    totk_on_hit(e->actor, e->id, dmg, dir, kind, o->atkp);
}
static LmShot *lm_shot_new(void) { return lmc_new(g_lms, LM_SHOTS); }
static bool lm_dead(const SoraTotkEnemy *e) {   // (killed earlier this update: the world API still reads its old life)
    for (int i = 0; i < 8; i++)
        if (g_dead[i].actor == e->actor && g_dead[i].id == e->id) return true;
    return false;
}

// the step's flight starts at its trigger frame: Raid / Judgment = frame trigger 9 (the release), the shots = trigger 7
static void lm_spawn(const float feet[3]) {
    const LmStep *s = &LM_CMDS[LM.cmd].st[LM.step];
    if (LM.spawned || s->act == LMA_NONE || !S.mot || A.special != SP_LIMIT) return;
    if (S.clock < lmc_spawn_at(s->act, S.mot->ft, S.mot->nft)) return;
    LM.spawned = true;
    float tip[3];
    cast_tip(feet, tip);
    if (s->act == LMA_RAID || s->act == LMA_JUDGMENT) {
        for (int i = 0; i < LM_SHOTS; i++)
            if (g_lms[i].on && (g_lms[i].kind == LMA_RAID || g_lms[i].kind == LMA_JUDGMENT)) {   // (one blade)
                if (g_lms[i].fx >= 0) dv_fx_kill(g_lms[i].fx);
                g_lms[i].on = false;
            }
        LmShot *o = lm_shot_new();
        if (!o) return;
        bool j = s->act == LMA_JUDGMENT;
        lmc_raid(o, s->act, g_lm_pow[j ? 1 : 0], g_lm_raid_pct, LM.target, tip, S.face);   // (projectiles_kh2 THROW_*)
        o->target_id = LM.target_id;
        o->fx = sora_fx_event("limit_raid_trail", tip, S.face, KH_SCALE);
        int se = sora_sfx_event("limit_raid_trail", 1.0f);   // (LoK s91: limit.32's SE, se999 #50)
        LOG("[limit] %s: the Keyblade flies (atkp %d power %d x %d%%, target %llx, fx %d, SE %d)", j ? "Judgment" : "Raid", o->atkp,
            o->power, o->pct, (unsigned long long)o->target, o->fx, se);
    } else {
        // Infinity's shots (projectiles_kh2 INFINITY_*): from the Keyblade tip (LoK GUESS cast_tip), first out in a ring about
        // his facing, speed 16, homing 0.087266 on targets within 1000 cm (the Limit's target first: 3 shots), life 150 +
        // rand 30, hit radius 80, atkp 1862
        SoraTotkEnemy es[32];
        int ne = sora_totk_enemies(es, 32, LM_TARGET_R * KH_SCALE), nt = 0;
        int ti[32];
        for (int i = 0; i < ne; i++) {
            float dx = (es[i].pos[0] - feet[0]) / KH_SCALE, dz = (es[i].pos[2] - feet[2]) / KH_SCALE;
            if (lmc_shot_cand(es[i].life, dx, dz)) ti[nt++] = i;
        }
        int n = 17, made = 0;   // (Impact: INFINITY_SHOTS 685 = 17)
        for (int k = 0; k < n; k++) {
            LmShot *o = lm_shot_new();
            if (!o) break;
            lmc_shot(o, k, n, g_lm_pow[2], g_lm_shot_pct, rand() % 31, tip, S.face);   // (the ring across his facing)
            int pick = lmc_shot_pick(k, LM.target != 0, nt);
            if (pick == -1) o->target = LM.target, o->target_id = LM.target_id;
            else if (pick >= 0) o->target = es[ti[pick]].actor, o->target_id = es[ti[pick]].id;
            o->fx = sora_fx_event("limit_shot", tip, S.face, KH_SCALE);
            made++;
        }
        LOG("[limit] Infinity: %d shots (%d targets in 1000 cm, atkp %d power %d x %d%%)", made, nt, LM_ATKP[2], g_lm_pow[2], g_lm_shot_pct);
    }
}

// ---- Limit's KH2 effects + sounds at the motions' frame triggers (LoK sora_limfx.h; the table LF_EL + scan: the core)
static struct { int h, bone; } g_lf[LF_N] = {[0 ... LF_N - 1] = {-1, 0}};
static float g_lf_pose[POSE_BUF_BONES * 12];
static struct { int slot, swing; float clock, frames; bool act; int logged; unsigned spawned; } LF = {.slot = -1, .swing = -1};
static bool g_lf_said_fx, g_lf_said_se;
static void lf_drop(const char *why) {
    int n = 0;
    for (int i = 0; i < LF_N; i++)
        if (g_lf[i].h >= 0) { if (dv_fx_alive(g_lf[i].h)) dv_fx_fadeout(g_lf[i].h, 8), n++; g_lf[i].h = -1; }
    if (n && g_lm_log) LOG("[limit] limfx: %d fx faded (%s)", n, why);
}
// a trigger element's place: -2 the Keyblade tip, -1 his feet, else that bone of the playing pose (as form.h's fx sets)
static void lf_pos(int bone, bool pose_ok, const float *pose, const float feet[3], float out[3]) {
    if (bone == -2) { cast_tip(feet, out); return; }
    lfc_pos(bone, pose_ok, pose, sora_draw_bone_count(), S.face, feet, KH_SCALE, out);
}
static void lf_spawn_el(const char *name, int bone, bool pose_ok, const float feet[3], float at) {
    float p[3];
    lf_pos(bone, pose_ok, g_lf_pose, feet, p);
    int h = sora_fx_event(name, p, S.face, KH_SCALE), j = 0;
    if (h < 0 && !g_lf_said_fx) g_lf_said_fx = true, LOG("[limit] limfx: %s not in fx.bin", name);
    if (h >= 0) {
        while (j < LF_N && g_lf[j].h >= 0) j++;
        if (j < LF_N) g_lf[j].h = h, g_lf[j].bone = bone;
    }
    int v = sora_sfx_id(name) >= 0 ? sora_sfx_event(name, 1.0f) : -1;
    if (v < 0 && !g_lf_said_se) g_lf_said_se = true, LOG("[limit] limfx: no SE '%s' in sfx.bin (elements without a KH2 SE are silent too)", name);
    LF.spawned++;
    if ((h >= 0 || v >= 0) && LF.logged++ < 8)
        LOG("[limit] limfx: %s slot %d @%.0f bone %d -> fx %d, SE %d", name, S.mot ? S.mot->slot : -1, at, bone, h, v);
}
static void lf_tick(const float feet[3]) {
    if (!lm_in_limit()) {
        lf_drop("out of Limit Form");
        LF.act = false, LF.slot = -1;
        return;
    }
    bool act = (A.special == SP_LIMIT || A.special == SP_ATTACK) && S.mot;
    bool pose_ok = act && sora_draw_bone_count() <= POSE_BUF_BONES && sora_draw_slot_pose(S.mot->slot, S.clock, g_lf_pose);
    for (int i = 0; i < LF_N; i++) {
        if (g_lf[i].h < 0) continue;
        if (!dv_fx_alive(g_lf[i].h)) { g_lf[i].h = -1; continue; }
        float p[3];
        lf_pos(g_lf[i].bone, pose_ok, g_lf_pose, feet, p);
        dv_fx_move(g_lf[i].h, p, S.face);
    }
    if (!act) {
        if (LF.act && LF.clock + 2 < LF.frames) lf_drop("the move was cut short");
        LF.act = false;
        return;
    }
    float from = LF.clock;
    if (lfc_restart(LF.act, LF.slot, LF.swing, LF.clock, S.mot->slot, A.swing, S.clock)) from = -1, LF.logged = 0;   // (a new step: its frame-0 triggers too)
    LF.act = true, LF.slot = S.mot->slot, LF.swing = A.swing, LF.clock = S.clock, LF.frames = (float)S.mot->frames;
    char nm[24];
    int k = 0, bone;
    float at;
    while (lfc_next(S.mot->ft, S.mot->nft, S.mot->slot, from, S.clock, &k, nm, &bone, &at))   // (K435's charge: trigger 9 = limit.20 at the tip)
        lf_spawn_el(nm, bone, pose_ok, feet, at);
}

// every world update (drive_tick): the step's flight start, the flights, the thrown Keyblade's draw (LoK lm_frame)
static void lm_frame(float kh, const float feet[3]) {
    if (!g_lm_weapon_tried) {
        g_lm_weapon_tried = true;
        g_lm_weapon_at = (void (*)(int, const float *, float, float))(void *)GetProcAddress(GetModuleHandleA(NULL), "sora_draw_actor_weapon_at");
        LOG("[limit] thrown Keyblade draw: sora_draw_actor_weapon_at %s", g_lm_weapon_at ? "found" : "not in this exe (it stays in his hand)");
    }
    if (LM.on && A.special != SP_LIMIT) lm_end("interrupted (hit / fall / revert)");
    lf_tick(feet);
    if (LM.on && lm_in_limit()) lm_spawn(feet);
    SoraTotkEnemy es[32];
    int n = -1;
    bool blade_out = false;
    for (int si = 0; si < LM_SHOTS; si++) {
        LmShot *o = &g_lms[si];
        if (!o->on) continue;
        if (n < 0) n = sora_totk_enemies(es, 32, 30.0f);
        bool blade = lmc_blade(o);
        const float *tp = NULL;   // (the target alive, same id: the blade / shot homes on it + 90 cm)
        for (int i = 0; i < n && o->target && !(blade && o->back); i++)
            if (es[i].actor == o->target && es[i].id == o->target_id && es[i].life > 0) tp = es[i].pos;
        if (lmc_fly(o, kh, feet, tp, KH_SCALE)) {   // (back to his chest; caught within 60 cm: GUESS)
            if (o->fx >= 0) dv_fx_kill(o->fx);
            sora_fx_event("limit_catch", o->pos, S.face, KH_SCALE);
            if (g_lm_log) LOG("[limit] the Keyblade is caught (%.0f KH frames)", o->t);
            continue;
        }
        if (o->fx >= 0) dv_fx_move(o->fx, o->pos, atan2f(o->dir[0], o->dir[2]));
        for (int i = 0; i < n && o->on; i++) {
            SoraTotkEnemy *e = &es[i];
            if (e->life <= 0 || lm_dead(e) || !lmc_touch(o, e->pos, KH_SCALE) || !lmc_first_hit(o, e->actor)) continue;
            lm_hit(o, e, feet);
            if (lmc_hit_done(o, e->actor) && o->fx >= 0) dv_fx_kill(o->fx);   // (a shot ends at its hit; the Keyblade turns back at its target)
        }
        if (!o->on) continue;
        if (lmc_tail(o, kh)) { if (o->fx >= 0) dv_fx_kill(o->fx); continue; }   // (no target reached: back after 24 frames; a shot's life)
        if (blade) {
            blade_out = true;
            if (g_lm_weapon_at && FM.actor[FORM_LIMIT] > 0) g_lm_weapon_at(FM.actor[FORM_LIMIT], o->pos, o->spin, KH_SCALE);
        }
    }
    static bool was_out;
    if (was_out && !blade_out) lm_blade_hand();
    was_out = blade_out;
}

// TEST AID TOTK_SORA_LMTEST: the next row of the list, in Limit Form, Sora free on the ground, a live enemy within 8 m
static void lm_test_tick(const float feet[3], double t) {
    static bool was;
    if (LM.on) was = true;
    else if (was) was = false, g_lm_test_at = t + 2.0;   // (2 s after the last Limit ended)
    if (!g_lm_test[0] || !lm_in_limit() || LM.on || LM.req >= 0 || A.special || S.ph != PH_GROUND || t < g_lm_test_at) return;
    SoraTotkEnemy es[8];
    int n = sora_totk_enemies(es, 8, 8.0f), ok = 0;
    for (int i = 0; i < n && !ok; i++) {
        float dx = es[i].pos[0] - feet[0], dz = es[i].pos[2] - feet[2];
        ok = es[i].life > 0 && dx * dx + dz * dz < 64 && !strstr(es[i].name, "Keese");
    }
    if (!ok) return;
    int row = g_lm_test[g_lm_test_i % (int)strlen(g_lm_test)] - '0';
    g_lm_test_i++, g_lm_test_at = t + 2.0;
    if (row >= 0 && row < LM_N) lm_request(row, "TEST AID TOTK_SORA_LMTEST");
}

// sora_totk.c, free play, before magic_pre / combo_tick: the chain (before combo_tick's end check); presses this update
static void limit_pre(void) {
    if (!g_lm_ok) return;
    LM.live = true;
    lm_chain();
}
// drive_tick (after the free-play block): the flights, the fx, the test aid
static void limit_tick(float kh, const float feet[3], double t, bool driven) {
    if (!g_lm_ok) return;
    LM.live = false;
    lm_frame(kh, feet);
    if (driven) lm_test_tick(feet, t);
}
static void limit_init(void) {
    const char *e;
    if ((e = sora_totk_cfg("TOTK_SORA_LMAUTO")) && *e) g_lm_auto = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_LMSHOTDMG")) && *e) g_lm_shot_pct = atoi(e) < 1 ? 1 : atoi(e) > 400 ? 400 : atoi(e);
    if ((e = sora_totk_cfg("TOTK_SORA_LMRAIDDMG")) && *e) g_lm_raid_pct = atoi(e) < 1 ? 1 : atoi(e) > 400 ? 400 : atoi(e);
    if ((e = sora_totk_cfg("TOTK_SORA_LMLOG")) && *e) g_lm_log = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_LMTEST")) && *e) snprintf(g_lm_test, sizeof g_lm_test, "%s", e);
    // the costs (cmd.json Cost by Id) + the flights' Power (atkp.json): never compiled in
    PjTab c;
    char why[240] = "";
    bool ok = pj_load_table(DV.dir, "cmd.json", &c, why, sizeof why);
    int ci = ok ? pj_col(&c, "Id") : -1, cc = ok ? pj_col(&c, "Cost") : -1;
    for (int i = 0; i < LM_N; i++) {
        double v = ci >= 0 && cc >= 0 ? pj_at(&c, pj_find(&c, ci, LM_CMDS[i].cmd, -1, 0, 0), cc) : NAN;
        g_lm_cost[i] = isnan(v) ? -1 : (int)v;
    }
    if (ok) pj_free(&c);
    for (int i = 0; i < 3; i++) g_lm_pow[i] = dv_atkp(LM_ATKP[i], 0, 0, DV.c_power);
    g_lm_ok = g_lm_cost[0] >= 0 && g_lm_cost[1] >= 0 && g_lm_cost[2] >= 0 && g_lm_cost[3] >= 0 && g_lm_pow[0] >= 0 && g_lm_pow[1] >= 0 && g_lm_pow[2] >= 0;
    if (!g_lm_ok) {
        LOG("[limit] OFF: cmd.json Cost of 698 / 701 / 704 / 683 (%d %d %d %d) or atkp.json Power of 1866 / 1867 / 1862 (%d %d %d) missing (%s): "
            "Limit Form has no Limit commands", g_lm_cost[0], g_lm_cost[1], g_lm_cost[2], g_lm_cost[3], g_lm_pow[0], g_lm_pow[1], g_lm_pow[2], why);
        return;
    }
    // the hooks (chained: drive_init runs after magic_init, before kbthrow_chain)
    g_lm_prev_filter = g_pad_filter, g_pad_filter = lm_pad_filter;
    g_lm_prev_sub = g_mg_sub_tick, g_mg_sub_tick = lm_sub_tick;
    g_lm_prev_page = g_mg_page_hook, g_mg_page_hook = lm_page;
    g_mg_magic_open = lm_magic_open;
    LOG("[limit] ON: Sonic Rave MP %d, Last Arcanum MP %d, Strike Raid MP %d, Infinity MP %d (cmd.json); Raid / Judgment / shot power "
        "%d / %d / %d x %d%% / %d%% / %d%% (atkp.json); follow-ups %s%s%s",
        g_lm_cost[0], g_lm_cost[1], g_lm_cost[2], g_lm_cost[3], g_lm_pow[0], g_lm_pow[1], g_lm_pow[2], g_lm_raid_pct, g_lm_raid_pct,
        g_lm_shot_pct, g_lm_auto ? "AUTOMATIC (TOTK_SORA_LMAUTO=1: the whole chain)" : "on the attack press (KH2)",
        g_lm_test[0] ? "; TEST AID TOTK_SORA_LMTEST rows " : "", g_lm_test);
}
static void limit_rest(const char *why) {
    if (!g_lm_ok) return;
    LM.live = false;
    lm_abort(why);
    lf_drop(why);
}
