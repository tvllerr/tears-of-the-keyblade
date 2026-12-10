// Sora in TotK (Tears of the Keyblade), step 11 part 1: KH2's hurt reaction when Link takes damage (included by
// sora_totk.c after sora_totk_combo.h + sora_totk_hits.h). Ported from Sora in BotW's runtime/sora.c step 0 of
// sora_mod_frame_body (sw-a41 cf0948e lines 9417-9461: the flinch / air flinch / blow pick, front / back from the nearest
// enemy, the blow held until Link is up, then its landing motion). PUPPET mode: TotK's own hit reaction moves Link's
// body (knockback, knockdown); Sora only plays KH2's motion on top of it.
//
// KH2 facts (VERIFIED, KH2 FM PC exe sha1 2548F119, Ghidra headless, sb/s319/hurt/gh/flinch.c + peek.py):
//   reaction dispatcher re:0x3D2FE0; ground flinch re:0x3D43B0 plays a motion id from the u16 table re:0x74C390 =
//   {10, 11, 12, 13}: base 0 (10) when the hit direction . Sora's facing < 0 (hit from the front), 2 (12) otherwise
//   (from behind), +1 for the "low" reaction kinds (not used here: TotK gives no reaction kind, sora.c uses 10 / 12 too);
//   air flinch re:0x3D3840 from the table re:0x5C63F8 = {14, 15} by the same test; BLOW (class 4) plays 0x10 (16) from the
//   front, 0x12 (18) from behind (re:0x3D2FE0 case 4), and the blow's landing is the next id (sora.c play(S.motion + 1)).
//   mset slot = id * 4 + 2 (P_EX100.mset BAR names, KH2Extract kh2_sixth/original/obj; the other three variants are DUMM):
//     id 10 A200 slot 42  ground flinch, front   70 frames, free (BLEND_TO_IDLE) from frame 50
//     id 12 A202 slot 50  ground flinch, back    70 frames, free from 64
//     id 14 A204 slot 58  air flinch, front      36 frames (no free frame: plays out, then Fall)
//     id 15 A205 slot 62  air flinch, back       36 frames
//     id 16 A210 slot 66  blow, front            28 frames, loops from 8 (in the air)
//     id 17 A211 slot 70  blow landing + get up  50 frames, free from 40
//     id 18 A213 slot 74  blow, back             26 frames, loops from 6
//     id 19 A214 slot 78  blow landing (back)    52 frames, free from 40
//   (frames / loops / free ranges: D:/SoraBotW/data/sora_motion.bin, sb/s319/hurt/motinfo.py)
//   KH2 ends the combo on a hit (sora.c: the reaction replaces the swing, d74 / d75 start again with the next press).
//
// TotK side (GUESS unless marked):
//   hit          = Link's life (sora_totk_link_life, quarter hearts) DROPPED since the last update (VERIFIED life read,
//                  s319 hits). A rise (food, a fairy, a heart container) = a heal: no reaction, one log line.
//   front / back = the nearest enemy within HURT_ENEMY_R metres in front of Sora's facing (or none) = front, as sora.c.
//   air          = Link's phase jump / fall / glide (his verb, sora_totk.c verb_phase) = KH2's air flinch.
//   big hit      = Link's own knockdown verb (hurt_big_verb, verb names of main+0x36370b8; which ones TotK uses for which
//                  attack: from live verb logs, see the header of that function) or a drop of >= TOTK_SORA_HURT_BIG
//                  quarter hearts (default 0 = off, user s320: only his knockdown verbs blow; 8 = two hearts) -> KH2's blow, looped while Link is down / in the air,
//                  then its landing + get-up when Link's verb says he is up again.
//   gates        = only while Sora is drawn (rev2 N5: Link shown = nothing) and in free play (no event / load): a life
//                  change while the gate is shut is taken as the new baseline (not Sora's, sora.c "hits while Link had
//                  the pad"). A load resets the baseline (no hurt from a save's different life).
// Settings (sora_totk_cfg: env, else totk.ini): TOTK_SORA_HURT=0|1 (default HURT_DEFAULT; 0 = exactly the step 10
// driver: no life watch at all), TOTK_SORA_HURT_BIG=<quarter hearts> (0 = drops never blow, verbs still do),
// TOTK_SORA_HURTLOG=0 (no per-event lines; the summary line keeps the counts). (s324 kbA300) TOTK_SORA_HURT_LANDWAIT=0|1
// (sora_totk_kbland.h: the blow's landing waits for Link's Cct ground step, LoK; default 1), TOTK_SORA_HURT_TRACE=1 (TEST AID log). Test aid: TOTK_SORA_HURT_HEAL_AT=<world s>
// (once, at that world second: Link's life is set to his max through sora_totk_link_set_life, a heal with no food, to
// prove a heal plays nothing; default off).
#pragma once
// (s325 tcoop05c) the co-op duel's Magnet pull on Sora holds KH2's air flinch (LoK s289 duelmagnet du_mag_pose, SP_DAMAGE held at
// frame 8): true = the pose is the duel's this update (hurt_tick still takes the life drops, its own clock does not end it).
// sora_totk_netfx.h -> sora_totk_netduel.h. Single player: never
#ifndef HURT_HELD
#define HURT_HELD() false
#endif
__declspec(dllimport) int sora_totk_link_set_life(int32_t life);
#include "sora_totk_dot.h"   // (s321 zipfix: damage over time / a max-hearts drop = no flinch, LoK malnoflinch)
#include "sora_totk_kbland.h"   // (s324 kbA300: the blow's landing waits for Link's body on the ground, LoK LINK_GROUND)
// (s321 zipfix, LoK 1f161c4a) true while the exe still retries Sora's bake read (sora_draw_state 0): sora_mod_frame waits
// with its start-up (an exe without sora_draw_state: no wait, as before). One line when the wait ends.
static bool sora_totk_draw_wait(void) {
    static int (*fn)(void);
    static int tried, waited;
    if (!tried) tried = 1, fn = (int (*)(void))(void *)GetProcAddress(GetModuleHandleA(NULL), "sora_draw_state");
    int st = fn ? fn() : 1;
    if (st == 0) return waited++, true;
    if (waited) LOG("start-up waited %d updates for the exe's bake read retry (sora_draw_state %d)", waited, st), waited = 0;
    return false;
}

#ifndef HURT_DEFAULT
#define HURT_DEFAULT 1   // (s319 hurt: flipped ON after live proof, sb/s319/hurt/run*.log + shots)
#endif
enum { MOT_FLINCH_FRONT = 10, MOT_FLINCH_BACK = 12, MOT_AIR_FLINCH_FRONT = 14, MOT_AIR_FLINCH_BACK = 15,
       MOT_BLOW_FRONT = 16, MOT_BLOW_BACK = 18 };
#define HURT_ENEMY_R 12.0f   // metres: the enemy that hit Link is looked for this near (GUESS; hits use 12 m too)

static int g_hurt_on = -1, g_hurt_big = 0, g_hurtlog = 1;  // big 0 = user s320: only Link knocked down blows (KH2: the attack type decides)
static double g_hurt_heal_at = -1;   // (test aid) world s of the one heal, < 0 = off
static double g_hurt_quiet_until = -1;   // (s320 guard) world s: no knockdown-verb blow before it (a guarded hit)
// (s322 magic2, sora_totk_magic2.h: Leaf Bracer, LoK pab_cure_hit_kept; NULL = as before) true = this hit plays no
// reaction (the Cure cast goes on); big = Link's knockdown verb / the big line (LoK: a ragdoll still knocks him down)
static bool (*g_hurt_keep_cast)(bool big);
static unsigned g_hurt_n, g_hurt_blows, g_heals_n;
static int g_dot_on = DOT_DEFAULT;                          // (s321 zipfix) TOTK_SORA_DOT_NOFLINCH
static unsigned g_dot_n, g_dot_max_n, g_dot_test_left;      // ticks / max-hearts drops taken with no flinch; test aid
static double g_dot_test_at = -1, g_dot_test_every;
static struct {
    bool on;            // a reaction owns Sora's motion (pick_motion and new swings wait)
    bool blow;          // the playing reaction is a blow (16 / 18) or its landing (17 / 19)
    bool landing;       // the blow's landing + get-up plays
    bool after;         // a reaction just ended: the next locomotion pick blends from it
    int32_t life, max;  // Link's life as last seen (-1: no baseline)
    double at;          // world s the reaction started (log)
    double big_until;   // world s: a big verb this soon after a small flinch upgrades it to a blow (sora.c rag_s21a)
    bool front;         // the side of the last hit (the blow upgrade keeps it)
    bool down_seen;     // the blow saw Link's knockdown / air verbs (Link up again after it = landing)
} HU = {.life = -1};

static void hurt_init(void) {
    const char *e;
    g_hurt_on = HURT_DEFAULT;
    if ((e = sora_totk_cfg("TOTK_SORA_HURT")) && *e) g_hurt_on = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_HURT_BIG")) && *e) g_hurt_big = atoi(e);
    if ((e = sora_totk_cfg("TOTK_SORA_HURTLOG")) && *e) g_hurtlog = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_HURT_HEAL_AT")) && *e) g_hurt_heal_at = atof(e);
    if ((e = sora_totk_cfg("TOTK_SORA_DOT_NOFLINCH")) && *e) g_dot_on = *e != '0';
    kbl_init();
    int dn = 0;
    if (dot_test_parse(sora_totk_cfg("TOTK_SORA_HURT_DOT_AT"), &g_dot_test_at, &g_dot_test_every, &dn)) g_dot_test_left = (unsigned)dn;
    LOG("hurt: damage over time %s (TOTK_SORA_DOT_NOFLINCH, default %d, LoK malnoflinch)%s", g_dot_on ? "takes life with no flinch, a max-hearts drop is no hit"
        : "flinches like a hit", DOT_DEFAULT, g_dot_test_left ? "; TEST AID TOTK_SORA_HURT_DOT_AT: life ticks with no TotK reaction" : "");
    static const int ids[] = {MOT_FLINCH_FRONT, MOT_FLINCH_BACK, MOT_AIR_FLINCH_FRONT, MOT_AIR_FLINCH_BACK, MOT_BLOW_FRONT,
                              MOT_BLOW_FRONT + 1, MOT_BLOW_BACK, MOT_BLOW_BACK + 1};
    char out[300];
    int n = 0;
    for (int i = 0; i < 8; i++) {
        const Mot *m = mot_of(ids[i]);
        n += snprintf(out + n, sizeof out - (size_t)n, "%s%d slot %d (%d frames, loop %d)", i ? ", " : "", ids[i], m ? m->slot : -1,
                      m ? m->frames : 0, m ? m->loop : 0);
    }
    LOG("hurt %s (TOTK_SORA_HURT, default %d): big hit = Link's knockdown verb or a drop of >= %d quarter hearts%s; motions %s",
        g_hurt_on ? "on" : "OFF", HURT_DEFAULT, g_hurt_big, g_hurt_big > 0 ? "" : " (drops off)", out);
}

// Link's own knockdown / blown-away verbs (verb names table main+0x36370b8, D:/SoraBotW/sb/s318/totk/ghidra/verbs143.txt).
// GUESS by name, unless the live column says otherwise (sb/s319/hurt/run*.log "hurt: verb" lines):
//   153 InterruptHugeHit, 154 InterruptSmash, 183 InterruptThrown, 184 InterruptThrownToOnGround, 188 InterruptDown,
//   256 InterruptCrashedByObject, 265 InterruptDownDamage
static bool hurt_big_verb(int v) {
    return v == 153 || v == 154 || v == 183 || v == 184 || v == 188 || v == 256 || v == 265;
}
// Link is up again (the blow's landing may start): a plain ground verb, or TotK's get-up verbs 103 GetUp / 98 StandUp /
// 216 WakeUp / 215 Stand (GUESS by name)
static bool hurt_up_verb(int v) {
    if (v == 103 || v == 98 || v == 216 || v == 215) return true;
    return verb_phase(v) == PH_GROUND && !verb_hurt(v) && !verb_busy(v);
}

// the side of the hit (sora.c: front unless the nearest enemy is behind Sora's facing)
// (s324 hltears, sora_totk_heartless.h with TOTK_SORA_HEARTLESS=1; NULL = as before) LoK sora.c's hl_front: a fresh Heartless
// hit (true) is a hit, never a damage-over-time tick, from its side (*front; who = the log's words)
static bool (*g_hurt_ext)(const float feet[3], char *who, int n, bool *front);
static bool hurt_front(const float feet[3], char *who, int n) {
    SoraTotkEnemy e[1];
    *who = 0;
    if (sora_totk_enemies(e, 1, HURT_ENEMY_R) < 1) { snprintf(who, (size_t)n, "no enemy within %.0f m", HURT_ENEMY_R); return true; }
    float d = (e[0].pos[0] - feet[0]) * sinf(S.face) + (e[0].pos[2] - feet[2]) * cosf(S.face);
    float b = atan2f(e[0].pos[0] - feet[0], e[0].pos[2] - feet[2]);
    snprintf(who, (size_t)n, "%s %.1f m, bearing %.0f deg, Sora faces %.0f deg: %s", e[0].name, e[0].dist, b * 57.2958f,
             S.face * 57.2958f, d >= 0 ? "in front" : "behind");
    return d >= 0;
}

// sora.c play() for a reaction: a cut to its frame 0 (KH2 starts a reaction at once, no blend)
static void hurt_play(int m) {
    const Mot *mt = mot_of(m);
    if (!mt) return;
    S.motion = m, S.clock = 0, S.mot = mt, S.hold = false, g_gblend = -1;
}

// a swing in progress ends: KH2's reaction replaces it and the combo starts again (sora.c: S.special = SP_DAMAGE)
static void hurt_end_swing(void) {
    if (!A.special) return;
    if (g_hurtlog) LOG("hurt: the hit ends swing A%d at clock %.1f (combo step %d): the next press starts a new combo", atk_name(S.motion), S.clock, A.d74);
    A.special = SP_NONE, A.after = false, A.d74 = A.d75 = 0, A.hit = false;
}

static void hurt_start(int m, const char *why, int32_t from, int32_t to, int verb, const char *who) {
    hurt_end_swing();
    hurt_play(m);
    HU.on = true, HU.blow = m == MOT_BLOW_FRONT || m == MOT_BLOW_BACK, HU.landing = false, HU.after = false, HU.down_seen = false;
    HU.at = sora_totk_world_s();
    if (HU.blow) g_hurt_blows++;
    else g_hurt_n++;
    if (g_hurtlog)
        LOG("hurt: %s: life %d -> %d, motion %d slot %d (%s, %s) at world %.2f s, verb %d %s, %s", why, from, to, m, S.mot ? S.mot->slot : -1,
            m == MOT_FLINCH_FRONT || m == MOT_FLINCH_BACK ? "flinch" : m == MOT_AIR_FLINCH_FRONT || m == MOT_AIR_FLINCH_BACK ? "air flinch" : "blow",
            HU.front ? "front" : "back", HU.at, verb, verb_name(verb), who);
}

// a reaction ends: ground = pick_motion blends into idle / walk / run (HU.after); air = Fall from it
static void hurt_finish(const char *why) {
    if (g_hurtlog) LOG("hurt: motion %d ended (%s) at clock %.1f, world %.2f s (%.2f s after the hit)", S.motion, why, S.clock,
                       sora_totk_world_s(), sora_totk_world_s() - HU.at);
    HU.on = HU.blow = HU.landing = false;
    if (S.ph == PH_JUMP || S.ph == PH_FALL) fall_motion(8);
    else HU.after = true;
}

// Sora's free frames in a reaction (KH2: BLEND_TO_IDLE / GROUNDED / AIR bits): a swing may start, Link's move takes over
static bool hurt_free(void) {
    return HU.on && !HURT_HELD() && (mot_bits(S.mot, S.clock) & RB_FREE);   // (s325 tcoop05c: a duel Magnet hold is never free, LoK SP_DAMAGE)
}
// true while a reaction owns the motion and no swing may start (combo_tick)
static bool hurt_owns(void) { return HU.on && !hurt_free(); }

// the gate is shut (Sora not drawn, an event, a load) or no world: no reaction; a playing one ends at once
static void hurt_rest(bool no_world) {
    if (g_hurt_on <= 0) return;
    if (HU.on) {
        if (g_hurtlog) LOG("hurt: motion %d stopped (%s) at world %.2f s", S.motion, no_world ? "no world" : "the gate shut", sora_totk_world_s());
        HU.on = HU.blow = HU.landing = false, HU.after = !no_world;
    }
    if (no_world) HU.life = -1;   // (a load: a new baseline)
    else sora_totk_link_life(&HU.life, &HU.max);   // (life changes while Link had the pad are not Sora's)
}

// once per update, after clock_tick, before combo_tick (sora.c order: step 0 before the presses of step 3)
static void hurt_tick(int verb, const float feet[3]) {
    if (g_hurt_on <= 0) return;
    int32_t life = -1, mx = -1;
    double t = sora_totk_world_s();
    if (g_hurt_heal_at >= 0 && t >= g_hurt_heal_at) {   // (test aid: one heal, as food would do)
        g_hurt_heal_at = -1;
        if (sora_totk_link_life(&life, &mx) == 1 && mx > 0)
            LOG("hurt: test heal at world %.2f s: Link's life %d -> %d / %d (sora_totk_link_set_life: %d)", t, life, mx, mx, sora_totk_link_set_life(mx));
    }
    if (g_dot_test_left && t >= g_dot_test_at && HU.life > 1) {   // (s321 zipfix test aid: a life tick with no TotK reaction)
        g_dot_test_left--, g_dot_test_at = t + g_dot_test_every;
        if (sora_totk_link_life(&life, &mx) == 1 && life > 1)
            LOG("hurt: test tick at world %.2f s: Link's life %d -> %d (sora_totk_link_set_life: %d), verb %d %s", t, life, life - 1,
                sora_totk_link_set_life(life - 1), verb, verb_name(verb));
    }
    bool have = sora_totk_link_life(&life, &mx) == 1 && mx > 0;
    // a swing that started in a reaction's free frames (combo_tick, last update) owns the motion now
    if (HU.on && A.special) HU.on = HU.blow = HU.landing = false;
    bool air = S.ph == PH_JUMP || S.ph == PH_FALL || S.ph == PH_GLIDE;
    static int prev_verb = -2;
    bool big_verb = hurt_big_verb(verb), big_edge = big_verb && !hurt_big_verb(prev_verb);   // (the edge: once per knockdown)
    prev_verb = verb;
    if (have && HU.life >= 0 && mx == HU.max && life != HU.life) {
        char xwho[160];
        bool xfront = true, xhit = life < HU.life && g_hurt_ext && g_hurt_ext(feet, xwho, (int)sizeof xwho, &xfront);   // (s324 hltears)
        int dk = !xhit && g_dot_on && life < HU.life ? dot_kind(HU.life, life, HU.max, mx, dot_reaction_verb(verb, verb_hurt(verb), big_verb)) : DOT_HIT;
        if (dk != DOT_HIT) {   // (s321 zipfix, LoK malnoflinch: the life is gone, no reaction)
            if (dk == DOT_TICK) g_dot_n++;
            else g_dot_max_n++;
            if (g_hurtlog) LOG("hurt: %s: life %d -> %d / %d taken, no flinch (verb %d %s%s) at world %.2f s", dk == DOT_TICK ? "damage over time"
                               : "max hearts drop", HU.life, life, mx, verb, verb_name(verb), dk == DOT_TICK ? ": TotK played no hit reaction" : "", t);
        } else if (life < HU.life) {
            char who[160];
            if (xhit) HU.front = xfront, snprintf(who, sizeof who, "%s", xwho);
            else HU.front = hurt_front(feet, who, sizeof who);
            int32_t drop = HU.life - life;
            bool big = big_verb || (g_hurt_big > 0 && drop >= g_hurt_big);
            int m = big ? (HU.front ? MOT_BLOW_FRONT : MOT_BLOW_BACK)
                  : air ? (HU.front ? MOT_AIR_FLINCH_FRONT : MOT_AIR_FLINCH_BACK)
                        : (HU.front ? MOT_FLINCH_FRONT : MOT_FLINCH_BACK);
            if (mot_of(m) && !(g_hurt_keep_cast && g_hurt_keep_cast(big))) {   // (s322 magic2: Leaf Bracer keeps Cure)
                char why[64];
                snprintf(why, sizeof why, "%s (drop %d%s)", big ? "big hit" : "hit", drop,
                         big_verb ? ", knockdown verb" : big ? " >= the big line" : "");
                hurt_start(m, why, HU.life, life, verb, who);
                HU.big_until = big ? 0 : t + 0.5;   // (a knockdown verb that comes a little after the drop: sora.c rag_s21a)
            }
        } else {
            g_heals_n++;
            if (g_hurtlog) LOG("hurt: heal: life %d -> %d / %d at world %.2f s: no reaction", HU.life, life, mx, t);
        }
    }
    if (have) HU.life = life, HU.max = mx;
    // a knockdown verb shortly after a small hit (or one with no life drop: sora.c "a ragdoll without a hit"): the blow
    if (big_edge && !HU.blow && (!HU.on || t <= HU.big_until) && !A.special && t >= g_hurt_quiet_until) {
        bool back = HU.on && (S.motion == MOT_FLINCH_BACK || S.motion == MOT_AIR_FLINCH_BACK);
        if (!HU.on) { char who[160]; HU.front = hurt_front(feet, who, sizeof who), back = !HU.front; }
        int m = back ? MOT_BLOW_BACK : MOT_BLOW_FRONT;
        if (mot_of(m)) {
            HU.front = !back;
            hurt_start(m, HU.on ? "knockdown verb after the hit" : "knockdown verb (no life drop)", HU.life, HU.life, verb, back ? "behind" : "front");
        }
    }
    if (HURT_HELD()) return;   // (s325 tcoop05c: a duel Magnet pull holds the pose, LoK du_mag_pose; single player: never)
    int cct = kbl_cct_mode();   // (s324 kbA300: Link's Cct step mode, 1 = his body in the air)
    kbl_trace(verb, feet, cct, HU.on, HU.blow, HU.landing, S.motion, S.clock, A.special != SP_NONE);
    if (!HU.on) return;
    // the blow (sora.c): its loop plays while Link is knocked down or in the air; once Link's verb says he is up (or on
    // the ground with a plain verb), the landing + get-up (motion + 1) plays out
    if (HU.blow && !HU.landing) {
        bool bair = kbl_blow_air(air, cct, g_kbl_on > 0);   // (s324 kbA300: key on = also while his Cct step flies, LoK LINK_GROUND)
        if (big_verb || verb_hurt(verb) || bair) HU.down_seen = true;
        bool up = hurt_up_verb(verb) && !bair && (HU.down_seen || t - HU.at > 0.3);
        if (!up && bair && !air && hurt_up_verb(verb)) {   // (s324 kbA300: the verb says up, the body still flies: one line per blow)
            static double said = -1;
            if (said != HU.at) said = HU.at, g_kbl_waits++, LOG("hurt: blow landing waits: verb %d %s is up but Link's Cct step is in the air (mode %d, feet y %.3f) at world %.2f s (%.2f s after the hit)",
                                                                verb, verb_name(verb), cct, feet[1], t, t - HU.at);
        }
        if (up && mot_of(S.motion + 1)) {
            int m = S.motion + 1;
            if (g_hurtlog) LOG("hurt: blow landing %d -> %d at world %.2f s (%.2f s after the hit), verb %d %s", S.motion, m, t, t - HU.at, verb, verb_name(verb));
            hurt_play(m);
            HU.landing = true;
        } else if (t - HU.at > 6.0) {   // (a stuck knockdown verb: let go, GUESS)
            hurt_finish("blow longer than 6 s");
        }
        return;
    }
    // the flinches and the landing: they play to their end (KH2: NextMotionId idle); an air flinch that meets the
    // ground lands (KH2's Land, as an air swing does in the combo); a ground flinch whose Link leaves the ground falls
    bool air_m = S.motion == MOT_AIR_FLINCH_FRONT || S.motion == MOT_AIR_FLINCH_BACK;
    if (S.mot && S.clock >= S.mot->frames) hurt_finish("its end");
    else if (air_m && !air) {
        hurt_finish("Link landed");
        change_motion(MOT_LAND, 0), HU.after = false;
    } else if (!air_m && !HU.blow && air && (S.ph == PH_FALL || S.ph == PH_JUMP) && t - HU.at > 0.1) {
        hurt_finish("Link left the ground");
    } else if (hurt_free() && verb_phase(verb) == PH_GROUND && !verb_hurt(verb) && V.hs > 0.4f) {
        hurt_finish("free frames, Link moves");   // (KH2: BLEND_TO_IDLE + a stick = locomotion takes over)
    }
}
