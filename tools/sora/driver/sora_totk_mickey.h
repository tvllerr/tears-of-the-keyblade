// Sora in TotK (Tears of the Keyblade), s321 job M1: KH2's Mickey rescue, a port of Legend of Kairi's (Sora in BotW
// sw-a41) runtime/sora_mickey.h (mk_tick, the gauge, D-Charge / Pearl / Healing Light / Hi-Potion, the Pearl ball, the
// fx triggers), runtime/sora_mkchoice.h (the "I won't give up!" / "It's all over..." screen), sora.c's Mickey pieces
// (mk_ground_fix, g_mk_reach, sfx_slot 80000 + slot, IN_GUEST: no magic / Drive / roll / guard, the HUD's 60 HP /
// 100 MP + face + the 3-row pane) and sora_dbgmenu.h's row 14 (Mickey Rescue: Off / Any Enemy / Now).
// Included LAST by sora_totk.c (it chains the hooks the earlier headers set; mickey_init runs last in the init chain).
// Plan: D:/SoraBotW/recon/s321/S321_HELPER_PARTYPLAN.md job M1; report: recon/s321/S321_HELPER_M1.md.
//
// KH2 (LoK's notes, khwiki King Mickey): when Sora is KO'd in certain boss fights Mickey becomes playable; his Drive gauge
// (3 bars) fills from his hits and D-Charge; at 3 bars Healing Light = Sora's full HP / MP / Drive back; reduced to 1 HP he
// drinks a Hi-Potion (half of Sora's HP). Rescue chance 100 / 80 / 64 / 50 % (50 % from the fourth on).
// Tears mapping (as LoK's BotW one): a counted enemy within MK_R metres = the fight; while armed the exe clamp
// (sora_totk_survive_set mask 4, runtime/sora_hit_win.c survive_clamp: ANY fatal hit leaves 1 quarter heart) keeps Link
// alive and counts it (what 3) = Sora's HP hit 0. The choice screen; "I won't give up!" = the KH2 chance roll; won = Mickey's
// body (forms/mickey_* as its own draw actor, his motions / hits / body_mickey.json ptya + prty) replaces Sora's, Link's
// hits are dropped (sora_totk_guard_set) and charged to Mickey's HP; Healing Light / Hi-Potion heal Link through
// sora_totk_link_set_life. "It's all over..." / a lost roll after the choice = Link's life 0 (TotK's own game over, GUESS).
//
// Data (Q-C ruling, recon/s321 plan): numbers READ from data files: Mickey's HP / MP (params/plrp.json Character 4: 60 /
// 100), his Strength per LV (params/lvup.json chars "4" Strength), Pearl's MP cost (params/cmd.json id 452 Cost), his
// ptya / combo limits / walk / run / jump / turn (params/body_mickey.json), the atkp DriveDrain of his swings
// (params/atkp.json SubId 0). Compiled (KH2-exe-only / LoK's own GUESS numbers, as LoK): the chance table, the slots
// (structural), the gauge size, D-Charge / passive / hit-fill rates, the Pearl ball's flight, MK_R, the timeouts.
// Boss list = the user's s320 Q4 answer (LOKPLAN section 6: LoK's list + temple bosses + Gleeok, Frox, Flux Construct;
// never Ganondorf / the final fight) + the user's s321 Q-A answer (NOT Boss Bokoblin / Master Kohga / Moragia / the Gibdo
// boss; Phantom Ganon never). Actor names from sb/s320/recon2/actors.txt (PictureBook-verified, GUESS until seen live).
//
// Keys (sora_totk_cfg, read once): TOTK_SORA_MICKEY (default 1 since the s321 m1 live PASS; 0 = off), _MKCHOICE 1, _MKROLL 1, _MKONCE 1,
// _MKDMG 50, _MKMENU 1, _MKFACE 1, _MKPAD 1 (PlayStation icons; 2 Xbox), _MKFX 1, _MKBALL 1, _MKHIT 1, _MKSTR 1, _MKLOG 1,
// _MKFLINCH 1, _MKANIM 1. TEST AIDS (logged "TEST AID"): TOTK_SORA_MKANY=1 (any enemy counts), _MKCHANCE=<pct>,
// _MKFILL=<x> (hit fill multiplier, LoK mkfill), _MKFORCE=<world s> (one forced KO, LoK mkforce), _MKLOW=1 (Link's life
// to 1 quarter heart once a counted enemy is near: the next hit is a real clamp KO), _MKPICK=1|2 (the choice answers
// itself after 1.5 s), _MKAUTO=1 (Triangle at a full gauge = Healing Light by itself).
// Not ported (Tears has no twin): Roxas (no rescue as Roxas), the duel / revive / co-op exclusions, BotW's ragdoll mode 2
// (g_mkrag: Tears' guard drop has one mode), the hop stop gap g_mk_stop / mk_keep (TotK keeps the body on the ground: a
// ground swing never leaves it). Ported since s321 (were listed here): his own hit sparks = sora_totk_kbfx.h's LoK
// mk_kbfx_name (TOTK_SORA_MKFX); the party hide = sora_totk_party.h party_mk_off through g_mk_party_off.
// (s324 mickey2, gap audit I1) Mickey's puppet = LoK sora.c s118 mkrig: in Link's own states (the mimic's classes: climb /
// swim / down / ride / power / other / event / dive) Mickey takes Link's pose on HIS rig (LoK runtime/sora_ragmap_mickey.h,
// unchanged; the KH2 numbers from data/ragmap/mickey.bin, baked from the player's KH2 files) through sora_totk_mimic.h's
// g_mimic_rig_pick (LoK RIG_CUR), his pelvis at Link's pelvis height x his root height / Sora's (LoK auto, ~0.39), or
// TOTK_SORA_MKYSC % (LoK mkysc); while Link swims TOTK_SORA_MKSWIM % (LoK mkswim 100; GUESS: Tears' swim class = LoK's
// swim latch). The rescue goes on through those states as in LoK. Keys: TOTK_SORA_MKPUP (LoK mkpup 1; compiled
// MK_PUP_DEFAULT; 0 = before s324: Mickey mode ENDS on any mimic state, the old GUESS fallback), TOTK_SORA_MKYSC (-1 = auto),
// TOTK_SORA_MKSWIM (100), TOTK_SORA_RAGMAP_MICKEY=<path> (default: mickey.bin next to TOTK_SORA_RAGMAP, else
// D:/SoraBotW/data/ragmap/mickey.bin). Its lines ("[mickey] puppet ...") go with TOTK_SORA_MKLOG.
#pragma once
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// ---- the pure part (host test: mickey_test.c defines MK_HOST_TEST and includes only this part)
#define MK_R 35.0f              // metres: a counted enemy this close = "in the fight" (LoK GUESS)
#define MK_FORGET_MS 30000.0    // no counted enemy for this long = the fight is over, the rescue count starts again (LoK)
#define MK_SLOT_ITEM 36         // P_EX200 A110 (ITEM, the Hi-Potion), LoK VERIFIED slot
#define MK_SLOT_CAST 768        // P_EX200 A121 = Healing Light, 204 frames, the heal at frame 138 (LoK)
#define MK_CAST_AT 138.0f
#define MK_SLOT_DCHG 772        // P_EX200 A122 = D-Charge: wind-up 0..60, loop 60..76 while held (LoK)
#define MK_SLOT_PEARL 776       // P_EX200 A370 = Pearl: burst at 40 (LoK)
#define MK_GMAX 300             // his Drive gauge: 3 bars of 100 (LoK, khwiki)
#define MK_PEARL_AT 40.0f
#define MK_PEARL_HITS 5
#define MK_PEARL_GAP 6.0f
#define MK_PEARL_R 25.0f
#define MK_ANIM_WAIT_MS 2500.0
#define MK_KILL_WAIT_MS 10000.0  // (LoK sora_mkchoice.h MC_KILL_WAIT_MS)
#define SP_MICKEY 9             // A.special while one of Mickey's own commands plays (LoK: SP_ITEM)

// the fights (LoK MK_BOSSES + the user's s320 Q4 / s321 Q-A answers). LoK: "Enemy_Giant_", "Enemy_Golem_" minus
// "Enemy_Golem_Little" (Pebblits), "Enemy_Lynel", "Enemy_Sandworm"; LoK's Blights (Enemy_SiteBoss_) -> TotK's temple bosses
static const char *const MK_BOSSES[] = {"Enemy_Lynel", "Enemy_Giant_", "Enemy_Golem_", "Enemy_Sandworm", "Enemy_DungeonBoss_",
                                        "Enemy_Drake", "Enemy_Mogurudo", "Enemy_Zonau_BlockMaster"};
// never a rescue (LoK: never Ganon; s321: Phantom Ganon never), not even with Any Enemy
static const char *const MK_NEVER[] = {"Enemy_Ganondorf", "Enemy_Dragon_Darkness", "Enemy_PhantomGanon"};
static bool mk_pfx(const char *n, const char *p) { return !strncmp(n, p, strlen(p)); }
static bool mk_boss_name(const char *n, bool any) {
    for (size_t i = 0; i < sizeof MK_NEVER / sizeof *MK_NEVER; i++)
        if (mk_pfx(n, MK_NEVER[i])) return false;
    if (any) return true;
    if (mk_pfx(n, "Enemy_Golem_Little")) return false;
    for (size_t i = 0; i < sizeof MK_BOSSES / sizeof *MK_BOSSES; i++)
        if (mk_pfx(n, MK_BOSSES[i])) return true;
    return false;
}
// khwiki / LoK: 100 / 80 / 64 / 50 % then 50 % for all later rescues; force >= 0 = the test aid / live value
static int mk_chance_of(int rescues, int force) {
    if (force >= 0) return force > 100 ? 100 : force;
    static const int tab[] = {100, 80, 64, 50};
    return tab[rescues < 3 ? (rescues < 0 ? 0 : rescues) : 3];
}
static bool mk_roll(unsigned *rng, int pct) {   // (LoK's LCG)
    *rng = *rng * 1664525u + 1013904223u;
    return (int)((*rng >> 8) % 100) < pct;
}
// a dropped hit's cost: the share of Link's max life the hit would have taken, x pct % (LoK, GUESS), at least 1
static int mk_loss(int dmg, int life_max, int hp_max, int pct) {
    int mx = life_max > 0 ? life_max : 12;
    int l = (dmg * hp_max * pct) / (mx * 100);
    return l < 1 ? 1 : l;
}
// LoK mk_survive_mask (sora_mickey.h): the clamp's bit 4 while armed; mkonce: after the fight's first offer, none
static int mk_mask_of(bool on, bool once, int rescues, bool active, bool choosing, bool force, bool doomed, bool nearb) {
    if (once && rescues >= 1 && !active && !choosing && !force) return 0;
    return on && !doomed && (active || nearb || force || choosing) ? 4 : 0;
}
// LoK sora.c mk_ground_fix: his ground combo A330 -> A331 -> A335 by the hit count (motions 181 / 182 / 186)
static int mk_ground_want(int d74) {
    int step = d74 > 0 ? (d74 - 1) % 3 : 0;
    return step == 0 ? 181 : step == 1 ? 182 : 186;
}
// the gauge: x points (fractions kept); 0 nothing new, 1 a new bar, 2 full now
static int mk_gauge_step(int *gauge, float *gfrac, float x, int gmax) {
    if (*gauge >= gmax || x <= 0) return 0;
    int b0 = *gauge / 100;
    *gfrac += x;
    int p = (int)*gfrac;
    *gfrac -= (float)p;
    *gauge += p;
    if (*gauge >= gmax) { *gauge = gmax; return 2; }
    return *gauge / 100 > b0 ? 1 : 0;
}
// (s324 mickey2) LoK sora.c rag_retarget s118: the pelvis height scale on Mickey's rig = his root height / Sora's (bind, cm;
// 1 when Sora's is unknown); mkysc >= 0 = that percent; else while he swims mkswim percent
static float mk_pup_ysc(float mk_root_y, float sora_root_y, int ysc_pct, int swim_pct, bool swim) {
    float y = sora_root_y > 0 ? mk_root_y / sora_root_y : 1;
    if (ysc_pct >= 0) y = (float)ysc_pct / 100;
    else if (swim) y = (float)swim_pct / 100;
    return y;
}
// (s324 mickey2) a mimic state while Mickey is out: true = Mickey mode ends (the pre-s324 fallback: no puppet rig in use)
static bool mk_mimic_ends(bool mimic_on, bool pup_on) { return mimic_on && !pup_on; }
// the choice's cursor / answer (LoK mc_input): up / down toggle, confirm = 1 + cursor, the back button = an error
// sound only; < 250 ms after it opened nothing counts. Returns: -1 none, 0 cursor moved, 1 / 2 the answer, 3 the error
static int mk_choice_press(int *cur, bool up, bool down, bool ok, bool back, double age_ms) {
    if (age_ms <= 250) return -1;
    int r = -1;
    if (up) *cur = 1 - *cur, r = 0;
    if (down) *cur = 1 - *cur, r = 0;
    if (ok) return *cur ? 2 : 1;
    if (back) return 3;
    return r;
}

#ifndef MK_HOST_TEST
// ---- (s324 mickey2) Mickey's puppet rig: LoK's own joint map (runtime/sora_ragmap_mickey.h, on the driver's -I list; a vendored
// tree without it = no puppet, the old fallback) + LoK's RagRig g_rig_mk
#ifndef MK_PUP_DEFAULT
#define MK_PUP_DEFAULT 1   // (s324 mickey2: ON after the live PASS mk2_pup1 / mk2_pup2 = LoK's mkpup 1)
#endif
#if defined(__has_include)
#if __has_include("sora_ragmap_mickey.h")
#include "sora_ragmap_mickey.h"
#define MK_HAVE_RIG 1
#endif
#endif
static int g_mkpup = MK_PUP_DEFAULT, g_mkysc = -1, g_mkswim = 100;   // (LoK s118 mkpup / mkysc / mkswim)
#ifdef MK_HAVE_RIG
static RagRig g_rig_mk = {.map = sora_ragmap_mickey, .nmap = MICKEY_RAGMAP_N, .parent = mk_rag_parent, .nbones = MICKEY_RAG_BONES,
                          .nbody = MICKEY_RAG_BODY_BONES, .kb_parent = MICKEY_RAG_KB_PARENT, .head_mesh = MICKEY_J_HEAD_MESH,
                          .root = MICKEY_J_ROOT, .head = MICKEY_J_HEAD, .ankle_l = MICKEY_J_ANKLE_L, .palm_l = MICKEY_J_PALM_L,
                          .palm_r = MICKEY_J_PALM_R, .mid_l = MICKEY_J_FINGER_MID_L, .mid_r = MICKEY_J_FINGER_MID_R, .bind = mk_rag_bind_pos};
_Static_assert(MICKEY_RAG_BONES <= RAG_MASKW && MICKEY_RAG_BONES <= POSE_BUF_BONES && MICKEY_RAGMAP_N <= RAG_MAXMAP, "Mickey's rig fits");
#endif
// ---- keys (LoK's live keys and defaults; TOTK_SORA_MICKEY ON after the s321 m1 live PASS, memory "Verified = default ON")
static int g_mickey = 1, g_mk_any, g_mk_chance = -1, g_mk_dmg = 50, g_mk_log = 1, g_mk_anim = 1, g_mkflinch = 1, g_mkstr = 1;
static int g_mk_hitmul = 4, g_mk_passive = 2, g_mkball = 1, g_mk_dchg = 75, g_mk_pearl_pow = 40, g_mk_mpregen = 5, g_mkfx = 1;
static int g_mk_once = 1, g_mkchoice = 1, g_mkroll = 1, g_mkmenu = 1, g_mkface = 1, g_mkhit = 1, g_mkpad = 1;
static float g_mk_reach = 0.35f;   // (LoK sora.c g_mk_reach: metres added to his blade's sweep radius)
static double g_mkt_force = -1;    // TEST AID: world s of a forced KO
static int g_mkt_low, g_mkt_pick, g_mkt_auto;   // TEST AIDS
// (P1, NULL until the party merges) Donald + Goofy off while Mickey is out / back after; LoK P.on / party_all_off
static void (*g_mk_party_off)(bool off);

typedef int (*mk_guard_set_fn)(int on);
typedef unsigned (*mk_guard_blocks_fn)(int32_t *last_damage);
static struct {
    bool inited, bound, warned;
    void (*surv_set)(int);
    int (*surv_count)(int *);
    mk_guard_set_fn guard_set;
    mk_guard_blocks_fn guard_blocks;
    int guard_drop;          // the exe drops hits (guard_set returned 1)
    int (*fx_alive)(int);
    void (*fx_move)(int, const float *, float);
    void (*fx_kill)(int);
    void (*fx_fadeout)(int, float);
    void (*hud_drive)(int, int, int, int);
    void (*hud_face)(int);
    int (*hud_pad)(int, const int8_t *, const int8_t *, const uint8_t *);
    // the data (read once at mickey_init; the body files at the first rescue)
    char forms[400], params[400];
    int hp_max, mp_max, pearl_mp;
    int str[99];
    bool str_ok;
    KhPtya ptya[64];
    int nptya, cg, ca, cf;
    MvBody mv;
    bool mv_ok;
    bool assets_tried;
    int actor, nmots, nhits;
    Mot mots[160];
    HitSlot hits[64];
    bool se_ok;
    // the state (LoK MK)
    bool active, body, party_was;
    int hp;
    double t0;
    int phase;               // 0 free, 1 waiting for the cast, 2 cast playing, 3 D-Charge held, 4 Pearl playing
    double t_ready;
    int gauge;
    float mp, gfrac;
    bool tri_prev, sq_prev;
    double t_tick;
    int dch_h[2], bfx_h[6];
    bool bfx_tip[6];
    int pearl_swing, pearl_n;
    uint64_t pearl_target;
    struct { bool on; int fx, hits, mode, swing; float t, next, speed, pos[3], dir[3]; uint64_t target; } ball;
    double force_t;
    float fx_last;
    int fx_swing, fx_slot;
    bool potion, healed;
    double t_phase;
    int seen_surv;
    unsigned seen_blocks;
    int rescues;
    double boss_t;
    bool choosing, nearb, doomed;
    char boss[48];
    bool force, heal, sure;
    unsigned rng;
    bool can_act;            // (last update) Triangle / Square are Mickey's: the block
    float feet[3];           // (this update) Link's position, for the Pearl hits' direction
    // the swapped tables (restored when Sora is back)
    const KhPtya *sv_ptya;
    int sv_nptya, sv_cg, sv_ca, sv_cf;
    float sv_pad;
    int face_last, pane_last;
    bool pane;               // the exe drew his pane last update (LoK g_mkpane)
    bool face_said, pane_said;
    unsigned rescues_n, heals_n, potions_n, pearls_n, dcharges_n, hits_n;   // (summary)
    TlkTab tl;               // (s322 lokgaps) body_mickey.json turn_lock (LoK mickey_turn_lock)
    int pup_said;            // (s324 mickey2) the mimic class last logged on his rig
    double pup_t;
    unsigned pups_n;
} MK = {.face_last = -1, .pane_last = -1, .dch_h = {-1, -1}, .bfx_h = {-1, -1, -1, -1, -1, -1}};
// the hooks this file chains (the previous holder is called when Mickey is not out)
static const KhPtya *(*g_mk_prev_select)(uint32_t bits, bool air);
static int (*g_mk_prev_blades)(int slot, const HitSlot *hs[2]);
static void (*g_mk_prev_blade_hit)(int atkp);
static int (*g_mk_prev_sfx_slot)(int slot);
static bool (*g_mk_prev_no_magic)(void);
static bool (*g_mk_prev_drive_open)(uint64_t *press);
static bool (*g_mk_prev_guard_ab)(void);
static bool (*g_mk_prev_roll_ab)(void);
static bool (*g_mk_prev_veto)(void);
static const KhTurnLock *(*g_mk_prev_turn)(size_t *n, const char **who);   // (s322 lokgaps)
static uint64_t (*g_mk_prev_block)(void);
static void (*g_mk_prev_filter)(void);
static void (*g_mk_prev_hud_drive)(void);
static int (*g_mk_prev_surv)(void);
// (s324 tcoop04, co-op stage 4 revive: LoK sora_mickey.h's three revive hooks; the co-op driver defines them in sora_totk_netfx.h,
// the single-player driver gets these: the same code as before)
#ifndef MK_KO_VETO
#define MK_KO_VETO() false           // (LoK: && !rv_ko_mine(): revive's clamp KO is not Mickey's)
#endif
#ifndef MK_TAKE_KO
#define MK_TAKE_KO(why) false        // (LoK: rv_take_ko(why) before mc_kill_link: a live friend in the room = DOWNED instead)
#endif
#define MK_LOG(...) do { if (g_mk_log) LOG(__VA_ARGS__); } while (0)

// ---- the data files (Q-C: read, never compiled)
// lvup.json: {"cols": [...], "chars": {"4": [[row], ...]}} -> Mickey's Strength per LV (LoK MK_STR, 00battle lvup row 4)
static bool mk_load_str(void) {
    char w[200] = "", *t = pj_read(MK.params, "lvup.json", w, sizeof w);
    if (!t) { LOG("[mickey] lvup.json: %s: Mickey's Strength = Sora's", w); return false; }
    const char *c = kd_member(t, "cols"), *ch = kd_member(t, "chars"), *r = ch ? kd_member(ch, "4") : NULL;
    int col = -1, k = 0;
    if (c && *kd_ws(c) == '[') {
        const char *p = kd_ws(kd_ws(c) + 1);
        while (*p == '"') {
            const char *e = kd_skip_str(p);
            if (!e) break;
            if ((size_t)(e - 1 - (p + 1)) == 8 && !strncmp(p + 1, "Strength", 8)) col = k;
            k++, p = kd_ws(e);
            if (*p == ',') p = kd_ws(p + 1);
        }
    }
    int n = 0;
    if (col >= 0 && r && *kd_ws(r) == '[') {
        const char *p = kd_ws(kd_ws(r) + 1);
        while (*p == '[' && n < 99) {
            const char *q = kd_ws(p + 1), *e;
            double v = NAN;
            for (int i = 0; i <= col && q && *q != ']'; i++) {
                double d = pj_num_at(q, &e);
                if (!e) { q = NULL; break; }
                if (i == col) v = d;
                q = kd_ws(e);
                if (*q == ',') q = kd_ws(q + 1);
            }
            if (isnan(v)) break;
            MK.str[n++] = (int)v;
            if (!(p = kd_skip_val(p, 1))) break;
            p = kd_ws(p);
            if (*p == ',') p = kd_ws(p + 1);
        }
    }
    free(t);
    if (n < 99) { LOG("[mickey] lvup.json: chars \"4\" Strength: %d of 99 levels read: Mickey's Strength = Sora's", n); return false; }
    return true;
}
// plrp.json Character 4 (Mickey): Hp / Mp; cmd.json id 452 (Pearl): Cost
static void mk_load_params(void) {
    PjTab t;
    char w[240] = "";
    MK.hp_max = MK.mp_max = MK.pearl_mp = 0;
    if (pj_load_table(MK.params, "plrp.json", &t, w, sizeof w)) {
        int cc = pj_col(&t, "Character"), ch = pj_col(&t, "Hp"), cm = pj_col(&t, "Mp");
        int r = cc >= 0 ? pj_find(&t, cc, 4, -1, 0, 0) : -1;
        if (r >= 0 && ch >= 0 && cm >= 0) MK.hp_max = (int)pj_at(&t, r, ch), MK.mp_max = (int)pj_at(&t, r, cm);
        pj_free(&t);
    } else LOG("[mickey] plrp.json: %s", w);
    if (pj_load_table(MK.params, "cmd.json", &t, w, sizeof w)) {
        int ci = pj_col(&t, "Id"), cc = pj_col(&t, "Cost");
        int r = ci >= 0 ? pj_find(&t, ci, 452, -1, 0, 0) : -1;
        if (r >= 0 && cc >= 0) MK.pearl_mp = (int)pj_at(&t, r, cc);
        pj_free(&t);
    } else LOG("[mickey] cmd.json: %s", w);
    MK.str_ok = g_mkstr && mk_load_str();
    // body_mickey.json: ptya + combo limits (as drive.h dv_body_load) and the prty row (as move.h mv_params)
    char *b = pj_read(MK.params, "body_mickey.json", w, sizeof w);
    if (!b) { LOG("[mickey] body_mickey.json: %s", w); return; }
    const char *def = kd_member(b, "defines"), *pt = kd_member(b, "ptya");
    double cg, ca, cf;
    PjTab p;
    if (def && pt && pj_member_num(def, "COMBO_GROUND", &cg) && pj_member_num(def, "COMBO_AIR", &ca) &&
        pj_member_num(def, "COMBO_FINISHERS", &cf) && pj_table(pt, &p, w, sizeof w)) {
        static const char *const C[] = {"id", "type", "sub", "combo_offset", "flag", "motion", "next", "jump", "jump_max", "jump_min",
                                        "speed_min", "speed_max", "near_", "far_", "low", "high", "inner_min", "inner_max", "blend",
                                        "dist_adjust", "ability", "score"};
        int ci[22], ok = 1;
        for (int k = 0; k < 22; k++)
            if ((ci[k] = pj_col(&p, C[k])) < 0) ok = 0;
        MK.nptya = ok ? (p.nrow > 64 ? 64 : p.nrow) : 0;
        for (int i = 0; i < MK.nptya; i++) {
#define PV(k) pj_at(&p, i, ci[k])
            MK.ptya[i] = (KhPtya){(uint8_t)PV(0), (uint8_t)PV(1), (int8_t)PV(2), (int8_t)PV(3), (uint32_t)PV(4), (uint16_t)PV(5), (uint16_t)PV(6),
                                  (float)PV(7), (float)PV(8), (float)PV(9), (float)PV(10), (float)PV(11), (float)PV(12), (float)PV(13),
                                  (float)PV(14), (float)PV(15), (float)PV(16), (float)PV(17), (float)PV(18), (float)PV(19),
                                  (uint16_t)PV(20), (uint16_t)PV(21)};
#undef PV
        }
        MK.cg = (int)cg, MK.ca = (int)ca, MK.cf = (int)cf;
        pj_free(&p);
    } else LOG("[mickey] body_mickey.json: defines / ptya missing (%s)", w);
    if (!tlk_load(b, &MK.tl, w, sizeof w)) LOG("[mickey] body_mickey.json: %s: his turn_to_lock = base Sora's windows", w);   // (s322 lokgaps)
    MK.mv = MVP.base;
    MK.mv_ok = mv_define(b, "RUN", &MK.mv.run) && mv_define(b, "WALK", &MK.mv.walk);
    mv_define(b, "JUMP_H", &MK.mv.jump_h), mv_define(b, "TURN", &MK.mv.turn);
    mv_define(b, "ACCEL", &MK.mv.accel), mv_define(b, "BRAKE", &MK.mv.brake);
    free(b);
}
// LoK mk_str_delta: Mickey's Str minus Sora's at this LV (hits.h sl_hit adds it through g_hit_str_hook while he is out)
static int mk_str_delta(void) {
    if (!MK.active || !MK.body || !g_mkstr || !MK.str_ok) return 0;
    int l = TL.on ? tl_rule_lv() : 1;   // (s323 growth: LoK sl_lv, the Debug Sora Level)
    l = l < 1 ? 1 : l > 99 ? 99 : l;
    return MK.str[l - 1] - tl_sora_str();
}

// ---- the body (LoK fm_load_actor's FORM_MICKEY part + mk_enter_body / mk_leave_body)
#define MK_ENV "SORA_TOTK_MICKEY"
static bool mk_assets_ok(void) {
    if (!MK.assets_tried) {
        MK.assets_tried = true;
        double t0 = qpc_ms();
        char mp[700], pp[700], tp[700], hp[700];
        snprintf(mp, sizeof mp, "%s/mickey_model.bin", MK.forms), snprintf(pp, sizeof pp, "%s/mickey_pose.bin", MK.forms);
        snprintf(tp, sizeof tp, "%s/mickey_motion.bin", MK.forms), snprintf(hp, sizeof hp, "%s/mickey_hits.bin", MK.forms);
#ifdef _WIN32
        char env[32];   // (a hot reload: the exe keeps the actor; the env says which one, as LoK's draw actor stays loaded)
        int id = 0;
        DWORD n = GetEnvironmentVariableA(MK_ENV, env, sizeof env);
        if (n && n < sizeof env && sscanf(env, "actor=%d", &id) == 1 && id > 0 && sora_draw_actor_slot_frames(id, 0) > 0) MK.actor = id;
#endif
        bool kept = MK.actor > 0;
        if (!kept) MK.actor = sora_draw_actor_load(mp, pp);
#ifdef _WIN32
        if (MK.actor > 0 && !kept) {
            snprintf(env, sizeof env, "actor=%d", MK.actor);
            SetEnvironmentVariableA(MK_ENV, env);
        }
#endif
        MK.nmots = MK.actor > 0 ? mot_file_load(tp, MK.mots, (int)(sizeof MK.mots / sizeof *MK.mots)) : 0;
        MK.nhits = hits_load_into(hp, MK.hits, 64);
        LOG("[mickey] body files: actor %d%s, %d motion slots, %d hit slots, ptya %d rows (%.0f ms; %s)", MK.actor,
            kept ? " (kept over the hot reload)" : "", MK.nmots, MK.nhits, MK.nptya, qpc_ms() - t0, MK.forms);
    }
    return MK.actor > 0 && MK.nmots > 0 && MK.nhits > 0 && MK.nptya > 0;
}
static bool mk_pup_on(void);
static void mk_motion_reset(void) {   // (LoK rox_motion_reset: the next pick starts fresh on the new skeleton)
    A.special = SP_NONE, A.after = false, A.d74 = A.d75 = 0, A.hit = false;
    HU.on = HU.blow = HU.landing = HU.after = false;
    S.motion = -1, S.clock = 0, S.mot = NULL, S.hold = false;
    g_gblend = -1, g_glast_ok = false;
    if (mk_pup_on()) MI.have = false;   // (s324 mickey2: a mimic pose held from the other skeleton is never drawn on this one)
}
static void mk_enter_body(void) {
    if (!mk_assets_ok()) {
        if (!MK.warned) MK.warned = true, LOG("[mickey] no Mickey body (draw actor %d, motions %d, hits %d, ptya %d; %s/mickey_*.bin + "
                                               "body_mickey.json installed?): the rescue runs with Sora's body", MK.actor, MK.nmots, MK.nhits, MK.nptya, MK.forms);
        return;
    }
    if (fm_in_form()) fm_revert("mickey rescue");
    guard_rest(false), moves_rest();   // (no guard / roll motion of Sora's carried onto his skeleton)
    sora_draw_set_body(MK.actor);
    g_fm_body = MK.actor, g_fm_mots = MK.mots, g_fm_nmots = MK.nmots;
    MK.sv_ptya = g_ptya, MK.sv_nptya = g_nptya, MK.sv_cg = g_combo_ground, MK.sv_ca = g_combo_air, MK.sv_cf = g_combo_fin;
    g_ptya = MK.ptya, g_nptya = MK.nptya, g_combo_ground = MK.cg, g_combo_air = MK.ca, g_combo_fin = MK.cf;
    MK.sv_pad = g_hit_pad;
    if (g_mkhit) g_hit_pad += g_mk_reach;   // (LoK sora.c blade sweep: + g_mk_reach while Mickey, mkhit)
    mk_motion_reset();
    MK.body = true, MK.party_was = false;
    if (g_mk_party_off) g_mk_party_off(true), MK.party_was = true;
    LOG("[mickey] MICKEY: body actor %d, %d motion slots, %d hit slots, ptya %d (combo %d / %d / %d), party %s", MK.actor, MK.nmots,
        MK.nhits, MK.nptya, MK.cg, MK.ca, MK.cf, g_mk_party_off ? "off" : "not in this driver (P1)");
}
static void mk_leave_body(void) {
    if (!MK.body) return;
    int id = 0;
    if (g_fm_body_pick) { int o = g_fm_body_pick(-1); if (o > 0) id = o; }   // (LoK ofx_actor_base: the outfit's body)
    sora_draw_set_body(id);
    g_fm_body = id, g_fm_mots = NULL, g_fm_nmots = 0;
    g_ptya = MK.sv_ptya, g_nptya = MK.sv_nptya, g_combo_ground = MK.sv_cg, g_combo_air = MK.sv_ca, g_combo_fin = MK.sv_cf;
    g_hit_pad = MK.sv_pad;
    mk_motion_reset();
    MK.body = false;
    if (MK.party_was && g_mk_party_off) g_mk_party_off(false);
    LOG("[mickey] SORA: base body back (actor %d)%s", id, MK.party_was ? ", party back" : "");
}

// ---- fx / sounds
static void mk_aura_fade(void) {
    for (int k = 0; k < 2; k++) {
        if (MK.dch_h[k] >= 0 && MK.fx_alive && MK.fx_alive(MK.dch_h[k]) && MK.fx_fadeout) MK.fx_fadeout(MK.dch_h[k], 8);
        MK.dch_h[k] = -1;
    }
}
static void mk_ball_kill(bool fade) {
    if (MK.ball.on) {
        if (fade && MK.fx_fadeout) MK.fx_fadeout(MK.ball.fx, 6);
        else if (MK.fx_kill) MK.fx_kill(MK.ball.fx);
    }
    MK.ball.on = false;
}
static void mk_end(const char *why) {
    if (!MK.active) return;
    MK.active = false;
    mk_aura_fade();
    mk_ball_kill(false);
    for (int k = 0; k < 6; k++) {
        if (MK.bfx_h[k] >= 0 && MK.fx_alive && MK.fx_alive(MK.bfx_h[k]) && MK.fx_fadeout) MK.fx_fadeout(MK.bfx_h[k], 8);
        MK.bfx_h[k] = -1;
    }
    MK.phase = 0, MK.gauge = 0, MK.gfrac = 0;
    if (MK.guard_set) MK.guard_set(0);
    mk_leave_body();
    LOG("[mickey] Mickey mode over after %.0f ms (%s)", qpc_ms() - MK.t0, why);
}
static void mk_gauge_add(float x, const char *why) {
    if (!MK.active) return;
    int r = mk_gauge_step(&MK.gauge, &MK.gfrac, x, MK_GMAX);
    if (r == 2) sora_sfx_event("drive_full", 1.0f), LOG("[mickey] Drive gauge FULL (%s): Triangle = Healing Light", why);
    else if (r == 1) sora_sfx_event("drive_bar", 1.0f), LOG("[mickey] Drive gauge %d bar(s) (%s)", MK.gauge / 100, why);
}
// his blade's hit (combo.h g_on_blade_hit): atkp DriveDrain x the fill x 0.75 (LoK: x1 on a named boss; Tears' credit has
// no boss flag: always the common-enemy 0.75, exact as LoK's non-named path). The drain is READ from atkp.json.
static PjTab g_mk_atkp;
static int g_mk_atkp_id = -1, g_mk_atkp_sub = -1, g_mk_atkp_dd = -1;
static void mk_hit(int atkp) {
    if (!MK.active) return;
    MK.hits_n++;
    int r = g_mk_atkp_id >= 0 ? pj_find(&g_mk_atkp, g_mk_atkp_id, atkp, g_mk_atkp_sub, 0, 0) : -1;
    double dd = r >= 0 ? pj_at(&g_mk_atkp, r, g_mk_atkp_dd) : NAN;
    if (isnan(dd) || dd <= 0) return;
    char why[40];
    snprintf(why, sizeof why, "hit atkp %d", atkp);
    mk_gauge_add((float)(dd * g_mk_hitmul) * 0.75f, why);
}
static float mk_frame_trigger(const Mot *m, int type, float dflt) {   // (LoK mot_frame_trigger)
    for (int i = 0; m && m->ft && i < m->nft; i++)
        if (m->ft[i * 8 + 2] == type) { uint16_t fr; memcpy(&fr, m->ft + i * 8, 2); return fr; }
    return dflt;
}
static bool mk_play_slot(int slot) {   // one of Mickey's own mset slots as an owning motion (LoK mk_play_slot, SP_ITEM)
    const Mot *m = mot_find(MK.mots, MK.nmots, slot);
    if (!m || sora_draw_actor_slot_frames(MK.actor, slot) <= 0) return false;
    S.motion = slot / 4, S.clock = 0, S.mot = m, S.hold = false, g_gblend = -1;
    A.special = SP_MICKEY, A.air = false, A.after = false, A.swing++, A.win_said = 0;
    HU.on = false;
    if (g_mkfx) sfx_motion(-1, 0);   // (frame-0 triggers: his voice)
    MK_LOG("[mickey] playing slot %d (%d frames = %.2f s)", slot, m->frames, m->frames / 60.0);
    return true;
}
static void mk_finish(void) {   // the heal (LoK mk_finish; Link's life through the exe)
    int32_t life = -1, mx = -1;
    int v = -1, q = 0;
    if (sora_totk_link_life(&life, &mx) == 1 && mx > 0 && life > 0) {
        q = MK.potion ? mx / 2 : mx;
        v = sora_totk_link_set_life(life + q > mx ? mx : life + q);
    }
    LOG("[mickey] %s: Sora healed +%d (life %d -> %d / %d, set %d)", MK.potion ? "Hi-Potion" : "Healing Light", q, life,
        life + q > mx ? mx : life + q, mx, v);
    if (!MK.potion) {   // KH2: Healing Light restores Sora's HP, MP and Drive gauge
        MP.mp = MP.mp_max, MP.charge = MP.charge_total = 0;
        if (dv_on()) dg_add(dg_max() * 100, "Healing Light");
        MK.heals_n++;
    } else MK.potions_n++;
    MK.heal = false;
}

// ---- the Pearl ball (LoK s117 pearl: GUESS speeds / turn, fx.bin mk_pearl_ball / _hit / _pop)
#define MK_BALL_SPEED0 24.0f
#define MK_BALL_SPEEDMAX 56.0f
#define MK_BALL_TURN 0.07f
#define MK_BALL_ARRIVE 70.0f
static bool mk_ball_ok(void) { return g_mkball && g_mkfx && MK.fx_alive && MK.fx_move; }
static void mk_pearl_strike(int k, SoraTotkEnemy *e) {
    char why[200];
    int dmg = sl_hit(e, g_mk_pearl_pow, why, (int)sizeof why);
    float hx = e->pos[0] - MK.feet[0], hz = e->pos[2] - MK.feet[2];
    int before = e->life, after = totk_flinch_damage(e, dmg, hx, hz, 0);
    float spark[3] = {e->pos[0], e->pos[1] + 1.0f, e->pos[2]};
    const char *nm = "mk_hit";
    if (MK.ball.on && mk_ball_ok()) nm = k == 0 ? "mk_pearl_hit" : k == MK_PEARL_HITS - 1 ? "mk_pearl_pop" : nm;
    if (g_mkfx) sora_fx_event(nm, spark, S.face, KH_SCALE);
    sora_sfx_hit(1090, 1.0f, e->pos);
    mk_gauge_add(k == 0 ? 4.5f : 0.75f, "Pearl hit");
    if (after < 0) { LOG("[mickey] Pearl hit %d/%d on %s id %u refused by the world API", k + 1, MK_PEARL_HITS, e->name, e->id); return; }
    e->life = after;
    g_hits_n++;
    LOG("[mickey] Pearl hit %d/%d on %s id %u: life %d -> %d (damage %d); %s", k + 1, MK_PEARL_HITS, e->name, e->id, before, after, dmg, why);
    if (after == 0) {
        g_kills_n++;
        LOG("KILL %s id %u by Mickey's Pearl (kills %u)", e->name, e->id, g_kills_n);
        kill_watch(e);
    }
    tl_on_hit(e, after);
    if (after == 0) on_kill_hit(e);
    float d = sqrtf(hx * hx + hz * hz), dir[3] = {d > 1e-4f ? hx / d : sinf(S.face), 0, d > 1e-4f ? hz / d : cosf(S.face)};
    totk_on_hit(e->actor, e->id, dmg, dir, 0, 1151);
}
static int mk_find(SoraTotkEnemy *en, int n, uint64_t actor) {
    for (int i = 0; i < n && actor; i++)
        if (en[i].actor == actor && en[i].life > 0) return i;
    return -1;
}
static uint64_t mk_pick_target(const SoraTotkEnemy *en, int n) {   // the locked one, else the nearest living enemy in reach
    uint64_t t = 0;
    float best = MK_PEARL_R;
    for (int i = 0; i < n; i++) {
        if (en[i].life <= 0) continue;
        float d = en[i].dist;
        if (g_tl.locked && en[i].actor == g_tl.actor) d = 0;
        if (d < best) best = d, t = en[i].actor;
    }
    return t;
}
static void mk_ball_launch(const float tp[3], const SoraTotkEnemy *en, int n) {
    mk_ball_kill(true);
    memset(&MK.ball, 0, sizeof MK.ball);
    MK.ball.target = mk_pick_target(en, n);
    memcpy(MK.ball.pos, tp, sizeof MK.ball.pos);
    MK.ball.dir[0] = sinf(S.face), MK.ball.dir[1] = 0, MK.ball.dir[2] = cosf(S.face);
    MK.ball.speed = MK_BALL_SPEED0;
    MK.ball.fx = sora_fx_event("mk_pearl_ball", tp, S.face, KH_SCALE);
    MK.ball.on = MK.ball.fx >= 0;
    if (MK.ball.on) MK.ball.swing = A.swing;
    LOG("[mickey] Pearl ball launched (fx %d) at %.2f %.2f %.2f, target %llx%s", MK.ball.fx, tp[0], tp[1], tp[2],
        (unsigned long long)MK.ball.target, MK.ball.target ? "" : " (none in reach: straight ahead, fades)");
}
static void mk_ball_tick(float kh, SoraTotkEnemy *en, int n) {
    if (!MK.ball.on) return;
    if (!MK.body || !MK.active || !MK.fx_alive(MK.ball.fx)) { mk_ball_kill(false); return; }
    int ti = mk_find(en, n, MK.ball.target);
    float to_u = KH_SCALE;
    MK.ball.t += kh;
    if (MK.ball.mode == 0) {
        if (MK.ball.target && ti < 0) MK.ball.target = 0, LOG("[mickey] Pearl ball: the target is gone, straight on");
        if (ti >= 0) {
            float aim[3] = {en[ti].pos[0] - MK.ball.pos[0], en[ti].pos[1] + 90 * to_u - MK.ball.pos[1], en[ti].pos[2] - MK.ball.pos[2]};
            float d = sqrtf(aim[0] * aim[0] + aim[1] * aim[1] + aim[2] * aim[2]);
            if (d <= MK_BALL_ARRIVE * to_u + MK.ball.speed * kh * to_u * 0.5f) {
                MK.ball.mode = 1, MK.ball.next = MK.ball.t;
                LOG("[mickey] Pearl ball reached %llx after %.0f frames", (unsigned long long)MK.ball.target, MK.ball.t);
            } else {
                for (int c = 0; c < 3; c++) aim[c] /= d;
                float dot = MK.ball.dir[0] * aim[0] + MK.ball.dir[1] * aim[1] + MK.ball.dir[2] * aim[2];
                float ang = acosf(dot > 1 ? 1 : dot < -1 ? -1 : dot), lim = MK_BALL_TURN * kh;
                if (ang <= lim) memcpy(MK.ball.dir, aim, sizeof MK.ball.dir);
                else if (ang > 3.0f && sinf(ang) < 1e-3f) {
                    float c = cosf(lim), s = sinf(lim), x = MK.ball.dir[0], z = MK.ball.dir[2];
                    if (x * x + z * z < 1e-12f) x = sinf(S.face), z = cosf(S.face);
                    MK.ball.dir[0] = x * c + z * s, MK.ball.dir[2] = -x * s + z * c;
                    float l = sqrtf(MK.ball.dir[0] * MK.ball.dir[0] + MK.ball.dir[1] * MK.ball.dir[1] + MK.ball.dir[2] * MK.ball.dir[2]);
                    for (int c2 = 0; c2 < 3; c2++) MK.ball.dir[c2] /= l;
                } else if (ang > 1e-5f) {
                    float u = lim / ang, sa = sinf(ang), a = sinf((1 - u) * ang) / sa, b = sinf(u * ang) / sa, l = 0;
                    for (int c = 0; c < 3; c++) MK.ball.dir[c] = a * MK.ball.dir[c] + b * aim[c], l += MK.ball.dir[c] * MK.ball.dir[c];
                    l = sqrtf(l);
                    for (int c = 0; c < 3; c++) MK.ball.dir[c] /= l;
                }
            }
        }
        if (MK.ball.mode == 0) {
            MK.ball.speed = fminf(MK_BALL_SPEEDMAX, MK.ball.speed + 2 * kh);
            for (int c = 0; c < 3; c++) MK.ball.pos[c] += MK.ball.dir[c] * MK.ball.speed * kh * to_u;
            MK.fx_move(MK.ball.fx, MK.ball.pos, atan2f(MK.ball.dir[0], MK.ball.dir[2]));
            if (MK.ball.t >= 120.0f || (!MK.ball.target && MK.ball.t >= 50.0f)) {
                LOG("[mickey] Pearl ball fades (%s)", MK.ball.target ? "never arrived" : "no target");
                mk_ball_kill(true);
            }
        }
    }
    if (MK.ball.on && MK.ball.mode == 1) {
        if (ti < 0) { LOG("[mickey] Pearl ball: the target died after %d hits", MK.ball.hits); mk_ball_kill(true); return; }
        float aim[3] = {en[ti].pos[0], en[ti].pos[1] + 90 * to_u, en[ti].pos[2]};
        memcpy(MK.ball.pos, aim, sizeof aim);
        MK.fx_move(MK.ball.fx, aim, S.face);
        while (MK.ball.hits < MK_PEARL_HITS && MK.ball.t >= MK.ball.next && en[ti].life > 0) {
            mk_pearl_strike(MK.ball.hits, &en[ti]);
            MK.ball.hits++, MK.ball.next += MK_PEARL_GAP;
        }
        if (MK.ball.hits >= MK_PEARL_HITS || en[ti].life <= 0) mk_ball_kill(true);
    }
}
// the playing motion's effect_caster triggers (8-byte rows: frame u16, type byte 1, element i16 at +4) -> fx.bin mk_*
static void mk_fx_tick(const float feet[3], SoraTotkEnemy *en, int n) {
    if (!MK.body || !S.mot || !g_mkfx || !MK.fx_alive || !MK.fx_move) { MK.fx_swing = -1; return; }
    float tp[3];
    cast_tip(feet, tp);
    for (int b = 0; b < 6; b++)
        if (MK.bfx_h[b] >= 0) { if (MK.fx_alive(MK.bfx_h[b])) MK.fx_move(MK.bfx_h[b], MK.bfx_tip[b] ? tp : feet, S.face); else MK.bfx_h[b] = -1; }
    for (int k = 0; k < 2; k++) if (MK.dch_h[k] >= 0 && MK.fx_alive(MK.dch_h[k])) MK.fx_move(MK.dch_h[k], feet, S.face);
    float prev = MK.fx_swing != A.swing || MK.fx_slot != S.mot->slot ? -1.0f : MK.fx_last;
    MK.fx_swing = A.swing, MK.fx_slot = S.mot->slot, MK.fx_last = S.clock;
    if (S.clock < prev) return;   // (D-Charge's loop: no re-trigger of the wind-up's frames)
    static const struct { int8_t el; const char *name; bool tip; } EL[] = {
        {0, "mk_pearl_cast", true}, {1, "mk_pearl_burst", true}, {5, "mk_heal_a", true}, {6, "mk_heal_b", true},
        {8, "mk_dcharge_a", false}, {9, "mk_dcharge_b", false}, {22, "mk_swing_b", false}, {23, "mk_swing_a", true}};
    for (int i = 0; S.mot->ft && i < S.mot->nft; i++) {
        uint16_t fr;
        int16_t el;
        memcpy(&fr, S.mot->ft + i * 8, 2), memcpy(&el, S.mot->ft + i * 8 + 4, 2);
        if (S.mot->ft[i * 8 + 2] != 1 || !(prev < (float)fr && (float)fr <= S.clock)) continue;
        for (size_t k = 0; k < sizeof EL / sizeof *EL; k++) {
            if (EL[k].el != el) continue;
            const char *fxn = el == 0 && mk_ball_ok() ? "mk_pearl_cast2" : EL[k].name;   // (s117: the cast glow with its loop frames)
            int h = sora_fx_event(fxn, EL[k].tip ? tp : feet, S.face, KH_SCALE);
            if (el == 1 && S.mot->slot == MK_SLOT_PEARL && mk_ball_ok()) mk_ball_launch(tp, en, n);
            if (el == 8 || el == 9) MK.dch_h[el - 8] = h;
            else if (h >= 0)
                for (int b = 0; b < 6; b++)
                    if (MK.bfx_h[b] < 0 || !MK.fx_alive(MK.bfx_h[b])) { MK.bfx_h[b] = h, MK.bfx_tip[b] = EL[k].tip; break; }
            MK_LOG("[mickey] fx element %d (%s) at frame %u of slot %d -> fx %d", el, fxn, fr, S.mot->slot, h);
        }
    }
    if (MK.phase == 3 && S.clock >= 60.0f && MK.dch_h[0] >= 0 && !MK.fx_alive(MK.dch_h[0]) && (MK.dch_h[1] < 0 || !MK.fx_alive(MK.dch_h[1]))) {
        MK.dch_h[0] = sora_fx_event("mk_dcharge_a", feet, S.face, KH_SCALE);
        MK.dch_h[1] = sora_fx_event("mk_dcharge_b", feet, S.face, KH_SCALE);
    }
}
// Pearl without the ball (LoK mk_pearl_hits: the hits at frame 40 + 6 k on the target picked at the first hit)
static void mk_pearl_hits(SoraTotkEnemy *en, int n) {
    if (mk_ball_ok() || MK.ball.swing == MK.pearl_swing) return;
    if (MK.pearl_n == 0 && !MK.pearl_target) {
        MK.pearl_target = mk_pick_target(en, n);
        if (!MK.pearl_target) { LOG("[mickey] Pearl: no enemy within %.0f m, the shot fizzles", MK_PEARL_R); MK.pearl_n = MK_PEARL_HITS; return; }
    }
    while (MK.pearl_n < MK_PEARL_HITS && S.clock >= MK_PEARL_AT + (float)MK.pearl_n * MK_PEARL_GAP) {
        int i = mk_find(en, n, MK.pearl_target);
        if (i < 0) { MK.pearl_n = MK_PEARL_HITS; break; }
        mk_pearl_strike(MK.pearl_n, &en[i]);
        MK.pearl_n++;
    }
}

// ---- the choice screen (LoK sora_mkchoice.h: the camp sys font + the exe's sora_hud_quads; LoK look, GUESS layout)
#ifndef SORA_TOTK_NO_CAMP
static struct {
    bool on, tried, ok;
    int cur, res;
    double t0, kill_t;
    uint8_t *buf;
    CampSeq seq;
    void (*quads)(const TcQuad *, int);
    bool drew;
    SoraHudQuad q[96];
    TcQuad tq[96];
} MKC;
static const uint8_t MKC_T0[] = {0x36, 0x01, 0xb0, 0xa8, 0xa7, 0xec, 0xad, 0x01, 0xa0, 0xa2, 0xaf, 0x9e, 0x01, 0xae, 0xa9, 0x48};   // sys.bar 2741 "I won't give up!"
static const uint8_t MKC_T1[] = {0x36, 0xad, 0xec, 0xac, 0x01, 0x9a, 0xa5, 0xa5, 0x01, 0xa8, 0xaf, 0x9e, 0xab, 0x4f, 0x4f, 0x4f};   // 2742 "It's all over..."
static const CampSeq *mkc_seq(void) {   // the camp's own copy when it loaded, else ours (camp off = TOTK_SORA_CAMP default 0)
    if (TC.ok) return &TC.seq;
    if (!MKC.tried) {
        MKC.tried = true;
        const char *e = sora_totk_cfg("TOTK_SORA_CAMPSEQ");
        char path[400];
        snprintf(path, sizeof path, "%s", e && *e ? e : "D:/SoraBotW/data/hud/camp_seq.bin");
        FILE *f = fopen(path, "rb");
        if (f) {
            fseek(f, 0, SEEK_END);
            long n = ftell(f);
            fseek(f, 0, SEEK_SET);
            MKC.buf = n > 0 ? malloc((size_t)n) : NULL;
            MKC.ok = MKC.buf && fread(MKC.buf, 1, (size_t)n, f) == (size_t)n && cs_load(&MKC.seq, MKC.buf, (size_t)n);
            fclose(f);
        }
        if (!MKC.ok) free(MKC.buf), MKC.buf = NULL;
        LOG("[mickey] choice font: %s %s", path, MKC.ok ? "loaded" : "MISSING / bad (the automatic roll instead)");
    }
    return MKC.ok ? &MKC.seq : NULL;
}
static bool mkc_open(void) {
    if (!MKC.quads) MKC.quads = (void (*)(const TcQuad *, int))(void *)GetProcAddress(GetModuleHandleA(NULL), "sora_hud_quads");
    if (!MKC.quads || !mkc_seq()) { LOG("[mickey] choice: camp font / sora_hud_quads missing -> the automatic roll"); return false; }
    MKC.on = true, MKC.cur = 0, MKC.res = 0, MKC.t0 = qpc_ms();
    sora_sfx_event("page", 1);
    return true;
}
static void mkc_close(void) {
    if (MKC.drew && MKC.quads && !TC.drew) MKC.quads(NULL, 0);
    MKC.on = false, MKC.drew = false;
}
static void mkc_input(uint64_t pressed) {   // (combo.h pad_tick's filter while the screen is up) LoK mc_input
    if (!MKC.on || MKC.res) return;
    double age = qpc_ms() - MKC.t0;
    // TEST AID MKPICK: the aid alone answers (the seek's own attack presses = Circle would confirm the cursor first)
    if (g_mkt_pick) pressed = 0;
    bool ok = (pressed & MG_A) != 0, back = (pressed & MG_B) != 0;
    if (g_mkt_pick && age > 1500) ok = true, MKC.cur = g_mkt_pick == 2, LOG("[mickey] TEST AID TOTK_SORA_MKPICK=%d: the choice answers itself", g_mkt_pick);
    int r = mk_choice_press(&MKC.cur, (pressed & MG_UP) != 0, (pressed & MG_DOWN) != 0, ok, back, age);
    if (r == 0) sora_sfx_event("cursor", 1);
    else if (r == 1 || r == 2) MKC.res = r, sora_sfx_event("decide", 1);
    else if (r == 3) sora_sfx_event("error", 1);
}
static void mkc_draw(void) {   // every update while it is up (sora_hud_quads: 3 presents without a call = gone)
    if (!MKC.on || !MKC.quads) return;
    const CampSeq *seq = mkc_seq();
    if (!seq) return;
    double age = qpc_ms() - MKC.t0;
    CsOut o = {MKC.q, 0, 96};
    float fade = age < 300 ? (float)(age / 300.0) : 1.0f;
    {
        SoraHudQuad *q = &MKC.q[o.n++];
        memset(q, 0, sizeof *q);
        q->x[0] = q->x[2] = -2048, q->x[1] = q->x[3] = 2560, q->y[0] = q->y[1] = -1024, q->y[2] = q->y[3] = 1440;
        const float c[4] = {0, 0, 0, 0.62f * fade};
        for (int k = 0; k < 4; k++) q->col[k] = cs_pack_(c);
        q->tex = 2;
    }
    const uint8_t *tx[2] = {MKC_T0, MKC_T1};
    const int tl[2] = {(int)sizeof MKC_T0, (int)sizeof MKC_T1};
    for (int i = 0; i < 2; i++) {
        float w, h, y = 188.0f + 44.0f * (float)i;
        cs_text(seq, NULL, tx[i], tl[i], 0, 0, 1.0f, NULL, &w, &h);
        float x = 256.0f - w / 2;
        bool sel = i == MKC.cur;
        if (sel) {
            SoraHudQuad *q = &MKC.q[o.n++];
            memset(q, 0, sizeof *q);
            q->x[0] = q->x[2] = x - 22, q->x[1] = q->x[3] = x + w + 22, q->y[0] = q->y[1] = y - 4, q->y[2] = q->y[3] = y + h + 2;
            const float c[4] = {0.30f, 0.30f, 0.34f, 0.55f * fade};
            for (int k = 0; k < 4; k++) q->col[k] = cs_pack_(c);
            q->tex = 2;
        }
        const float sh[4] = {0, 0, 0, 0.75f * fade}, col[4] = {sel ? 1.0f : 0.55f, sel ? 1.0f : 0.55f, sel ? 1.0f : 0.55f, fade};
        cs_text(seq, &o, tx[i], tl[i], x + 1.5f, y + 1.5f, 1.0f, sh, NULL, NULL);
        cs_text(seq, &o, tx[i], tl[i], x, y, 1.0f, col, NULL, NULL);
    }
    if (TC.drew) return;   // (never over the KH2 pause menu's own quads)
    for (int i = 0; i < o.n; i++) tc_quad_from_lok(&MKC.tq[i], &MKC.q[i]);
    MKC.quads(MKC.tq, o.n), MKC.drew = true;
}
// "It's all over...": Link's life 0 = TotK's own death -> its Game Over screen (Continue / Quit; seen live s321 m1, shot
// recon/s321/S321_M1_gameover.png). mkc_kill_watch (LoK mc_kill_watch: no death in 10 s = life 1 back): Tears' Game Over
// waits for a press with life 0, so the watch ends as soon as free play stops after the write (the death took over).
static void mkc_kill_link(void) {
    int32_t life = -1, mx = -1;
    if (sora_totk_link_life(&life, &mx) == 1 && life > 0) {
        int v = sora_totk_link_set_life(0);
        MKC.kill_t = qpc_ms();
        LOG("[mickey] choice: Link's life %d -> 0 (set %d: TotK's own death -> its Game Over screen, seen s321)", life, v);
    } else LOG("[mickey] choice: could not write Link's life (life %d): the next hit kills him", life);
}
static void mkc_kill_watch(bool world, bool fp) {
    if (!MKC.kill_t) return;
    int32_t life = -1, mx = -1;
    bool have = world && sora_totk_link_life(&life, &mx) == 1;
    if (!have || life != 0 || !fp) {
        LOG("[mickey] choice: the life write %s", !have ? "led to a load / no Link (TotK's death ran)" : life != 0 ? "is over (life back)"
            : "took effect: free play stopped at life 0 (TotK's death + Game Over screen; no life written back)");
        MKC.kill_t = 0;
        return;
    }
    if (qpc_ms() - MKC.kill_t < MK_KILL_WAIT_MS) return;
    MKC.kill_t = 0;
    LOG("[mickey] choice: life 0 for %.0f ms and no death -> life 1 back (the next hit kills him): set %d", MK_KILL_WAIT_MS, sora_totk_link_set_life(1));
}
#else
static struct { bool on; int res; } MKC;
static bool mkc_open(void) { LOG("[mickey] choice: no camp in this driver -> the automatic roll"); return false; }
static void mkc_close(void) { MKC.on = false; }
static void mkc_input(uint64_t pressed) { (void)pressed; }
static void mkc_draw(void) {}
static void mkc_kill_link(void) {}
static void mkc_kill_watch(bool world, bool fp) { (void)world, (void)fp; }
#endif

// ---- the Debug Menu row 14 Mickey Rescue (LoK sora_dbgmenu.h DMK): 0 Off, 1 Any Enemy, 2 Now
#define MK_ROW 14
#define MK_DBG_ENV "SORA_TOTK_DBG_MICKEY"
enum { DMK_NONE, DMK_WAIT, DMK_KO, DMK_RUN };
static struct { int any, any_prev, now; double t; } DMK;
static void dmk_persist(void) {
#ifdef _WIN32
    char b[32];
    snprintf(b, sizeof b, "mk=1 mp=%d", DMK.any_prev);
    SetEnvironmentVariableA(MK_DBG_ENV, DMK.any ? b : NULL);
#endif
}
static void dmk_done(const char *why) {
    DMK.now = DMK_NONE, DMK.t = 0, MK.sure = false;
    LOG("[dbgmenu] mickey: Now over (%s): row back to %s", why, DMK.any ? "Any Enemy" : "Off");
}
static void dmk_tick(void) {   // every world update, right after mk_tick (LoK dbm_mk_tick_)
    if (!DMK.now) return;
    double now = qpc_ms();
    if (!DMK.t) DMK.t = now;
    if (DMK.now == DMK_WAIT) {
        if (!g_mickey) { dmk_done("Mickey's rescue is off (TOTK_SORA_MICKEY=1)"); return; }
        if (MK.active || MK.choosing) { dmk_done("a rescue started by itself"); return; }
        MK.force = true, MK.force_t = now, MK.sure = true, DMK.now = DMK_KO, DMK.t = now;
        LOG("[dbgmenu] mickey: KO forced now (mkforce): the KH2 choice screen, then Mickey for sure (100 %%, not counted in the fight's chance steps)");
        return;
    }
    if (DMK.now == DMK_KO) {
        if (MK.active || MK.choosing) { DMK.now = DMK_RUN, LOG("[dbgmenu] mickey: rescue running (%s)", MK.choosing ? "choice screen" : "Mickey is out"); return; }
        if (!MK.force) dmk_done("the forced KO started no rescue (timed out / Mickey off)");
        return;
    }
    if (!MK.active && !MK.choosing) dmk_done("Mickey mode over / the choice closed");
}
static int dmk_state(void) { return DMK.now ? 2 : DMK.any; }
static int dmk_set(int val, const char *why) {
    val = val < 0 ? 0 : val > 2 ? 2 : val;
    int cur = dmk_state();
    if (val == cur) return cur;
    if (DMK.now >= DMK_KO) {
        LOG("[dbgmenu] mickey: refused (%s): the forced rescue is running; the row goes back to %s by itself after it", why, DMK.any ? "Any Enemy" : "Off");
        return 2;
    }
    if (DMK.now) dmk_done("cancelled before it fired");
    if (val == 2) {
        int32_t life = -1, mx = -1;
        const char *no = !g_mickey ? "Mickey's rescue is off (TOTK_SORA_MICKEY=1)" : MK.active || MK.choosing ? "a rescue is already running"
                       : sora_totk_link_life(&life, &mx) == 1 && life <= 0 ? "Sora is KO'd" : NULL;
        if (no) { LOG("[dbgmenu] mickey: Now refused (%s): %s", why, no); return DMK.any; }
        if (DMK.any) g_mk_any = DMK.any_prev, DMK.any = 0, dmk_persist();
        DMK.now = DMK_WAIT, DMK.t = 0;
        LOG("[dbgmenu] mickey: Now (%s): Sora's KO is forced on the next world update", why);
        return 2;
    }
    if (val && !DMK.any) DMK.any_prev = g_mk_any, g_mk_any = 1, DMK.any = 1;
    else if (!val && DMK.any) g_mk_any = DMK.any_prev, DMK.any = 0;
    LOG("[dbgmenu] mickey: %s (%s) (mkany now %d)", DMK.any ? "Any Enemy: a KO by any enemy can call Mickey (KH2 chance table)" : "Off", why, g_mk_any);
    dmk_persist();
    return dmk_state();
}

// ---- the chained hooks
static const KhPtya *mk_ptya_select(uint32_t bits, bool air) {
    const KhPtya *e = g_mk_prev_select ? g_mk_prev_select(bits, air) : ptya_select(bits, air);
    if (!e || !MK.body || !g_mkhit || air) return e;
    int want = mk_ground_want(A.d74);   // (LoK mk_ground_fix: the gate's hit count, d74 already stepped)
    if (e->motion == want) return e;
    const KhPtya *best = NULL;
    for (int i = 0; i < NPTYA; i++) {
        const KhPtya *p = &PTYA[i];
        if (p->motion != want || (p->flag & PTYA_AIR) || !mot_of(want)) continue;
        if (!best || (p->type == e->type && best->type != e->type) || (best->jump <= 0 && p->jump > 0)) best = p;
    }
    if (best) LOG("[mkhit] ground combo step %d: ptya id %d (motion %d) -> id %d (motion %d)", (A.d74 > 0 ? (A.d74 - 1) % 3 : 0) + 1, e->id, e->motion, best->id, best->motion);
    return best ? best : e;
}
static int mk_hit_blades(int slot, const HitSlot *hs[2]) {
    if (!MK.body) return g_mk_prev_blades ? g_mk_prev_blades(slot, hs) : -1;
    if (A.special != SP_ATTACK) return 0;   // (his commands: Pearl hits through the ball / mk_pearl_hits; GUESS: no blade hits in a cast)
    for (int i = 0; i < MK.nhits; i++)
        if (MK.hits[i].slot == slot) { hs[0] = &MK.hits[i]; return 1; }
    return 0;
}
static void mk_on_blade_hit(int atkp) {
    if (MK.body) { mk_hit(atkp); return; }   // (LoK: his hits fill his own gauge only)
    if (g_mk_prev_blade_hit) g_mk_prev_blade_hit(atkp);
}
static int mk_sfx_slot(int slot) {   // (LoK sfx_slot: his rows at 80000 + slot (mkse_v1); no pack / mkfx 0 = silent)
    if (MK.body) {
        if (!MK.se_ok && g_mkfx) MK.se_ok = sora_sfx_id("mkse_v1") >= 0;   // (sfx.bin loads on a worker: asked until it answers)
        return g_mkfx && MK.se_ok ? slot + 80000 : -1;
    }
    return g_mk_prev_sfx_slot ? g_mk_prev_sfx_slot(slot) : slot;
}
// (s322 lokgaps) LoK sora.c turn_to_lock: IN_MICKEY (his motions on) -> mickey_turn_lock, before any form's
static const KhTurnLock *mk_turn_pick(size_t *n, const char **who) {
    if (MK.body && g_fm_mots == MK.mots && MK.tl.n > 0) { *n = (size_t)MK.tl.n, *who = "Mickey"; return MK.tl.r; }
    return g_mk_prev_turn ? g_mk_prev_turn(n, who) : NULL;
}
static bool mk_no_magic(void) { return MK.body || (g_mk_prev_no_magic && g_mk_prev_no_magic()); }   // (LoK IN_GUEST: fm_no_magic)
static bool mk_drive_open(uint64_t *press) { return MK.body ? false : g_mk_prev_drive_open ? g_mk_prev_drive_open(press) : false; }   // (IN_GUEST: no Drive)
static bool mk_guard_ab(void) { return !MK.body && (!g_mk_prev_guard_ab || g_mk_prev_guard_ab()); }   // (Mickey has no Guard)
static bool mk_roll_ab(void) { return !MK.body && (!g_mk_prev_roll_ab || g_mk_prev_roll_ab()); }      // (IN_GUEST: no roll)
static bool mk_veto(void) {   // (GUESS: his own commands play to their end; the choice owns the pad)
    if (MKC.on || (MK.body && A.special == SP_MICKEY)) return true;
    return g_mk_prev_veto && g_mk_prev_veto();
}
static uint64_t mk_block_extra(void) {
    uint64_t m = g_mk_prev_block ? g_mk_prev_block() : 0;
    if (MKC.on) m |= MG_UP | MG_DOWN | MG_A | MG_B | MG_X | MG_Y | PAD_Y | PAD_X;   // (LoK pad_tap: the screen's pad)
    if (MK.body && MK.can_act) m |= MG_X | MG_Y;   // (LoK mk_eat_x: Triangle = D-Charge / Healing Light; Square = Pearl, GUESS)
    return m;
}
static void mk_pad_filter(void) {
    if (MKC.on) {   // (LoK mc_input: the screen eats every press)
        mkc_input(g_pad_ok ? g_pad.pressed : 0);
        g_pad.pressed = 0;
        return;
    }
    if (MK.body && g_mkmenu && MK.pane) {   // (LoK menu_tick: Mickey's pane has no pages / cursor / shortcuts)
        if (M.shortcut) M.shortcut = false;
        M.sub = -1, M.cursor = 0, M.sub_cursor = 0;
        return;
    }
    if (g_mk_prev_filter) g_mk_prev_filter();
}
static int mk_survive_mask(void) {
    int m = mk_mask_of(g_mickey != 0, g_mk_once != 0, MK.rescues, MK.active, MK.choosing, MK.force, MK.doomed, MK.nearb);
    static int said = -1;
    if (g_mk_once && MK.rescues >= 1 && !m && said != MK.rescues)
        said = MK.rescues, LOG("[mickey] mkonce: this fight's rescue was used (%d): the next fatal hit is a plain death, no prompt", MK.rescues);
    return m;
}
static int mk_surv_or(void) { return mk_survive_mask() | (g_mk_prev_surv ? g_mk_prev_surv() : 0); }
// hud.h hud_tick: his 60 HP / 100 MP on the ring, his face, his pane (exe exports from job e1; missing = Sora's, LoK's fallback)
static void mk_hud_guest(float *hp, float *hpm, float *mp, float *mpm) {
    bool on = MK.active && MK.body;
    if (on) *hp = (float)MK.hp, *hpm = (float)MK.hp_max, *mp = MK.mp, *mpm = (float)MK.mp_max;
    int face = on && g_mkface ? 2 : 0;
    if (face != MK.face_last) {
        if (MK.hud_face) MK.hud_face(face);
        else if (face && !MK.face_said) MK.face_said = true, LOG("[mickey] HUD face: sora_hud_face_id MISSING in this exe (job e1): Sora's face stays");
        MK.face_last = face;
    }
    if (on && g_mkmenu) {
        if (MK.hud_pad) {
            const int8_t lab[3] = {28, 29, 0};   // Jump, Pearl, Attack (cmd.bin labels, LoK)
            const int8_t btn[3] = {(int8_t)(g_mkpad == 2 ? 35 : 32), (int8_t)(g_mkpad == 2 ? 34 : 31), (int8_t)(g_mkpad == 2 ? 33 : 30)};
            const uint8_t st[3] = {0, (uint8_t)(MK.mp < (float)MK.pearl_mp ? 2 : 0), 0};
            MK.pane = MK.hud_pad(3, lab, btn, st) != 0;
        } else {
            MK.pane = false;
            if (!MK.pane_said) MK.pane_said = true, LOG("[mkmenu] sora_hud_menu_pad MISSING in this exe (job e1): Mickey keeps Sora's command menu");
        }
        int s = MK.pane ? 1 : 2;
        if (s != MK.pane_last) LOG(s == 1 ? "[mkmenu] Mickey command pane on (Jump / Pearl / Attack)" : "[mkmenu] Mickey command pane not drawn: Sora's menu stays");
        MK.pane_last = s;
    } else {
        if (MK.pane && MK.hud_pad) MK.hud_pad(0, NULL, NULL, NULL), LOG("[mkmenu] Mickey command pane off");
        MK.pane = false, MK.pane_last = 0;
    }
}
static void mk_hud_drive(void) {   // (LoK sora_drive.h dg_hud: his gauge in place of Sora's while he is out)
    if (MK.active && MK.body && MK.hud_drive) {
        int bars = MK.gauge / 100, fill = MK.gauge % 100;
        if (MK.gauge >= MK_GMAX) bars = MK_GMAX / 100, fill = 100;
        MK.hud_drive(1, bars, fill, MK_GMAX / 100);
        return;
    }
    if (g_mk_prev_hud_drive) g_mk_prev_hud_drive();
}
// (move.h mv_body) his prty row while he is out
static const MvBody *mk_mv_body(void) { return MK.body && MK.mv_ok ? &MK.mv : NULL; }

// sora_totk.c right after clock_tick: the held D-Charge loops 60..76 (LoK mk_dchg_loop)
static void mk_dchg_loop(void) {
    if (MK.phase != 3 || !MK.body || A.special != SP_MICKEY || !S.mot || S.mot->slot != MK_SLOT_DCHG || !(g_pad_ok && (g_pad.held & MG_X))) return;
    float lo = S.mot->loop > 0 && S.mot->loop < S.mot->frames ? (float)S.mot->loop : 60.0f, hi = (float)S.mot->frames;
    if (S.clock >= hi - 0.01f && hi > lo) S.clock = lo + fmodf(S.clock - lo, hi - lo);
}

// (s324 mickey2) sora_totk_mimic.h g_mimic_rig_pick: Mickey's rig + LoK's pelvis scale while his body is out (LoK RIG_CUR)
static RagRig *mk_rig_pick(int cls, float *ysc) {
#ifdef MK_HAVE_RIG
    if (!MK.body || !g_mkpup || !g_rig_mk.ok) return NULL;
    *ysc = mk_pup_ysc(mk_rag_bind_pos[MICKEY_J_ROOT][1], sora_rag_bind_pos[SORA_J_ROOT][1], g_mkysc, g_mkswim, cls == MC_SWIM);
    double now = qpc_ms();
    if (cls != MK.pup_said || (MI.cls == MC_NONE && now - MK.pup_t > 2000)) {
        MK.pup_said = cls, MK.pup_t = now, MK.pups_n++;
        MK_LOG("[mickey] puppet: Link's pose on Mickey's rig (class %s, verb %d), pelvis height x%.2f (%s)", cls > 0 && cls < MC_N ? MC_NAME[cls] : "?",
               sora_totk_verb(), *ysc, g_mkysc >= 0 ? "mkysc" : cls == MC_SWIM ? "mkswim" : "auto: his root / Sora's");
    }
    return &g_rig_mk;
#else
    (void)cls, (void)ysc, (void)mk_pup_ysc;
    return NULL;
#endif
}
static bool mk_pup_on(void) {
#ifdef MK_HAVE_RIG
    return g_mkpup && g_rig_mk.ok && g_mimic_rig_pick == mk_rig_pick;
#else
    return false;
#endif
}

static void mk_bind(void) {
    if (MK.bound) return;
    MK.bound = true;
    HMODULE x = GetModuleHandleA(NULL);
    MK.surv_set = (void (*)(int))(void *)GetProcAddress(x, "sora_totk_survive_set");
    MK.surv_count = (int (*)(int *))(void *)GetProcAddress(x, "sora_totk_survive_count");
    MK.guard_set = (mk_guard_set_fn)(void *)GetProcAddress(x, "sora_totk_guard_set");
    MK.guard_blocks = (mk_guard_blocks_fn)(void *)GetProcAddress(x, "sora_totk_guard_blocks");
    MK.fx_alive = (int (*)(int))(void *)GetProcAddress(x, "sora_fx_alive");
    MK.fx_move = (void (*)(int, const float *, float))(void *)GetProcAddress(x, "sora_fx_move");
    MK.fx_kill = (void (*)(int))(void *)GetProcAddress(x, "sora_fx_kill");
    MK.fx_fadeout = (void (*)(int, float))(void *)GetProcAddress(x, "sora_fx_fadeout");
    MK.hud_drive = (void (*)(int, int, int, int))(void *)GetProcAddress(x, "sora_hud_drive");
    MK.hud_face = (void (*)(int))(void *)GetProcAddress(x, "sora_hud_face_id");
    MK.hud_pad = (int (*)(int, const int8_t *, const int8_t *, const uint8_t *))(void *)GetProcAddress(x, "sora_hud_menu_pad");
    if (MK.surv_count) MK.seen_surv = MK.surv_count(NULL);
    if (MK.guard_blocks) MK.seen_blocks = MK.guard_blocks(NULL);
    MK.rng = (unsigned)GetTickCount64() | 1;
    LOG("[mickey] exe exports: survive %s, guard %s, fx move %s, HUD drive %s, face %s, pane %s",
        MK.surv_set && MK.surv_count ? "found" : "MISSING (no rescue)", MK.guard_set && MK.guard_blocks ? "found" : "MISSING (Mickey takes no hits)",
        MK.fx_alive && MK.fx_move ? "found" : "MISSING (no Pearl ball)", MK.hud_drive ? "found" : "MISSING", MK.hud_face ? "found" : "MISSING (job e1)",
        MK.hud_pad ? "found" : "MISSING (job e1)");
}

// ---- every world update, after cht_tick (LoK: right after ca_survive). fp = the free-play block ran (the pad latched)
static bool mk_ch_arms(void);
static void mk_tick(double t, unsigned wf, bool fp, int verb, const float feet[3], float kh) {
    mkc_kill_watch(true, fp);
    if (!g_mickey) return;
    mk_bind();
    memcpy(MK.feet, feet, sizeof MK.feet);
    double now = qpc_ms();
    int32_t life = -1, lmx = -1;
    if (sora_totk_link_life(&life, &lmx) != 1) life = lmx = -1;
    // the fight: a counted enemy alive within MK_R (nearest first)
    SoraTotkEnemy en[32];
    int ne = life > 0 ? sora_totk_enemies(en, 32, MK_R) : 0;
    MK.nearb = false;
    for (int i = 0; i < ne; i++)
        if (en[i].life > 0 && en[i].dist < MK_R && mk_boss_name(en[i].name, g_mk_any != 0)) {
            MK.nearb = true, snprintf(MK.boss, sizeof MK.boss, "%s", en[i].name);
            break;
        }
    if (MK.nearb) MK.boss_t = now;
    else if (MK.boss_t > 0 && now - MK.boss_t > MK_FORGET_MS && !MK.active) {
        if (MK.rescues) LOG("[mickey] fight over: rescue count %d -> 0", MK.rescues);
        MK.rescues = 0, MK.boss_t = 0, MK.doomed = false;
    }
    if (MK.doomed && life > 1) MK.doomed = false;   // (healed / new life: armed again)
    if (MK.force && now - MK.force_t > 5000) MK.force = false, LOG("[mickey] forced KO timed out");
    // TEST AIDS
    if (g_mkt_force >= 0 && t >= g_mkt_force && !MK.active && !MK.choosing && life > 0) {
        g_mkt_force = -1, MK.force = true, MK.force_t = now;
        LOG("[mickey] TEST AID TOTK_SORA_MKFORCE: forced KO at world %.2f s (boss %s)", t, MK.nearb ? MK.boss : "none");
    }
    if (g_mkt_low == 1 && MK.nearb && !MK.active && !MK.choosing && !MK.doomed && life > 1) {
        g_mkt_low = 2;
        LOG("[mickey] TEST AID TOTK_SORA_MKLOW: Link's life %d -> 1 with %s near (set %d): the next hit is a clamp KO", life, MK.boss, sora_totk_link_set_life(1));
    }
    // the clamp (when chestabil arms it, its ch_survive ORs mk_surv_or in; else here)
    if (MK.surv_set && !mk_ch_arms()) MK.surv_set(mk_survive_mask());
    // the KO: the clamp saved a fatal hit while armed (what 3), or a forced one
    bool ko = false, chose = false;
    if (MK.surv_count) {
        int what = 0, n = MK.surv_count(&what);
        if (n != MK.seen_surv) MK.seen_surv = n, ko = what == 3 && !MK.active && !MK_KO_VETO();   // (s324 tcoop04: LoK && !rv_ko_mine())
    }
    if (MK.force && !MK.active) ko = true;
    MK.force = false;
    if (MK.choosing) {   // the screen is up: hits dropped, the clamp holds, the pad is the screen's
        if (MK.guard_set) MK.guard_set(1);
        if (g_mkt_pick) mkc_input(0);   // (TEST AID: answers with no pad filter call too)
        mkc_draw();
        int r = life <= 0 ? 3 : MKC.res;
        if (r == 0 && (!g_mkchoice || (wf & 2))) r = 3;
        if (!r) return;
        MK.choosing = false;
        mkc_close();
        if (MK.guard_set) MK.guard_set(0);
        if (r == 3) { LOG("[mickey] choice aborted (life %d, load or key)", life); return; }
        if (r == 2) {
            LOG("[mickey] choice: \"It's all over...\" -> KH2 Game Over");
            MK.rescues++, MK.doomed = true;
            if (!MK_TAKE_KO("Mickey: \"It's all over...\"")) mkc_kill_link();   // (s324 tcoop04: LoK, a live friend in the room = DOWNED instead)
            return;
        }
        LOG("[mickey] choice: \"I won't give up!\"");
        ko = chose = true;
    } else if (ko && g_mkchoice && !MK.active && mkc_open()) {
        MK.choosing = true;
        if (MK.guard_set) MK.guard_set(1);
        if (MK.guard_blocks) MK.seen_blocks = MK.guard_blocks(NULL);
        LOG("[mickey] choice open (boss %s, life %d, rescue #%d, chance %d%%): up / down + Circle", MK.nearb ? MK.boss : "none/forced", life,
            MK.rescues + 1, mk_chance_of(MK.rescues, g_mk_chance));
        mkc_draw();
        return;
    }
    if (ko) {
        int pct = (chose && !g_mkroll) || MK.sure ? 100 : mk_chance_of(MK.rescues, g_mk_chance);
        bool ok = mk_roll(&MK.rng, pct);
        LOG("[mickey] Sora's HP hit 0 (boss %s, life %d): rescue #%d, %d%% -> %s%s", MK.nearb ? MK.boss : "none/forced", life, MK.rescues + 1, pct,
            ok ? "I won't give up! Mickey comes" : "It's all over... (the clamp is off: the next hit kills him)", MK.sure ? " (Debug Menu Now: not counted)" : "");
        if (!MK.sure) MK.rescues++;
        MK.sure = false;
        if (ok) {
            MK.active = true, MK.hp = MK.hp_max, MK.t0 = now, MK.phase = 0, MK.potion = MK.healed = false;
            MK.gauge = 0, MK.gfrac = 0, MK.mp = (float)MK.mp_max, MK.t_tick = now, MK.pearl_n = 0, MK.pearl_target = 0;
            MK.tri_prev = g_pad_ok && (g_pad.held & MG_X), MK.sq_prev = g_pad_ok && (g_pad.held & MG_Y);
            MK.dch_h[0] = MK.dch_h[1] = -1;
            for (int k = 0; k < 6; k++) MK.bfx_h[k] = -1;
            if (MK.guard_blocks) MK.seen_blocks = MK.guard_blocks(NULL);
            MK.rescues_n++;
            mk_enter_body();
            LOG("[mickey] KH2 rule: hit enemies / HOLD Triangle (D-Charge) to fill the Drive gauge (3 bars), then Triangle = Healing Light; Square = Pearl (%d MP)", MK.pearl_mp);
        } else {
            MK.doomed = true;
            if (!MK_TAKE_KO(chose ? "Mickey's roll lost" : "Mickey's roll lost, no choice screen") && chose) mkc_kill_link();   // (s324 tcoop04: LoK)
        }
    }
    if (!MK.active) return;
    float dt = MK.t_tick > 0 ? (float)((now - MK.t_tick) / 1000.0) : 0.0f;
    if (dt > 0.2f) dt = 0.2f;
    MK.t_tick = now;
    if (g_mk_passive > 0 && MK.body) mk_gauge_add((float)g_mk_passive * dt, "passive");
    if (MK.gauge >= MK_GMAX && MK.phase == 0 && now - MK.t_ready > 6000) MK.t_ready = now, sora_sfx_event("drive_bar", 1.0f);
    // Link's hits dropped and charged to Mickey's HP (floor 1: at 1 HP he drinks a Hi-Potion)
    if (MK.guard_set) {
        int r = MK.guard_set(1);
        if (r != MK.guard_drop) MK.guard_drop = r, LOG("[mickey] exe guard drop %s", r ? "ON (Link's hits go to Mickey)" : "OFF (TOTK_SORA_GUARD_DROP=0: Link takes the hits)");
    }
    if (MK.guard_blocks) {
        int32_t dmg = 0;
        unsigned b = MK.guard_blocks(&dmg);
        if (b != MK.seen_blocks) {
            MK.seen_blocks = b;
            int hp0 = MK.hp, loss = mk_loss(dmg, lmx, MK.hp_max, g_mk_dmg);
            MK.hp -= loss;
            if (MK.hp < 1) MK.hp = 1;
            MK_LOG("[mickey] hit %d quarter hearts -> Mickey -%d HP (%d left)", dmg, loss, MK.hp);
            if (g_mkflinch && MK.body && MK.phase != 2) {   // (LoK s119: KH2's flinch on a hit charged to him)
                char who[160];
                HU.front = hurt_front(feet, who, sizeof who);
                bool air = S.ph == PH_JUMP || S.ph == PH_FALL || S.ph == PH_GLIDE;
                int m = air ? (HU.front ? MOT_AIR_FLINCH_FRONT : MOT_AIR_FLINCH_BACK) : (HU.front ? MOT_FLINCH_FRONT : MOT_FLINCH_BACK);
                if (mot_of(m)) hurt_start(m, "Mickey hit", hp0, MK.hp, verb, who);
            }
        }
    }
    if (life <= 0 || (wf & 2)) { mk_end("Link died / loading"); return; }
    if (mk_mimic_ends(MI.cls != MC_NONE, mk_pup_on())) { mk_end("a mimic state (climb / swim / ride ...): no puppet rig (TOTK_SORA_MKPUP=0 or no mickey.bin), the pre-s324 GUESS fallback"); return; }
    bool tri = fp && g_pad_ok && (g_pad.held & MG_X), sq = fp && g_pad_ok && (g_pad.held & MG_Y);
    bool tri_press = tri && !MK.tri_prev, sq_press = sq && !MK.sq_prev;
    MK.tri_prev = tri, MK.sq_prev = sq;
    bool free_ = fp && S.ph == PH_GROUND && !A.special && !hurt_owns() && swing_ok(verb);
    MK.can_act = fp && swing_ok(verb);   // (LoK s118: Triangle / Square stay Link's while he swims / climbs)
    if (g_mkt_auto && MK.gauge >= MK_GMAX && MK.phase == 0 && free_) tri_press = true, LOG("[mickey] TEST AID TOTK_SORA_MKAUTO: Triangle at a full gauge");
    if (MK.phase != 4 && MK.mp < (float)MK.mp_max) MK.mp = fminf((float)MK.mp_max, MK.mp + (float)g_mk_mpregen * dt);
    if (MK.phase == 0) {
        if (MK.hp <= 1) MK.potion = true, MK.phase = 1, MK.t_phase = now, LOG("[mickey] 1 HP: Hi-Potion");
        else if (MK.heal) MK.potion = false, MK.phase = 1, MK.t_phase = now, LOG("[mickey] Healing Light by the heal key");
        else if (!MK.body) MK.potion = false, MK.phase = 1, MK.t_phase = now, LOG("[mickey] Healing Light at once (no Mickey body: no gauge)");
        else if (tri_press && free_) {
            if (MK.gauge >= MK_GMAX) MK.potion = false, MK.phase = 1, MK.t_phase = now, LOG("[mickey] Triangle at a full gauge: Healing Light");
            else if (mk_play_slot(MK_SLOT_DCHG)) MK.phase = 3, MK.dcharges_n++, LOG("[mickey] D-Charge (gauge %d/%d)", MK.gauge, MK_GMAX);
        } else if (sq_press && free_ && MK.mp >= (float)MK.pearl_mp && mk_play_slot(MK_SLOT_PEARL)) {
            MK.mp -= (float)MK.pearl_mp, MK.phase = 4, MK.pearl_n = 0, MK.pearl_target = 0, MK.pearl_swing = A.swing, MK.pearls_n++;
            LOG("[mickey] Pearl (MP left %.0f)", MK.mp);
        }
    }
    if (MK.phase == 3) {   // D-Charge: the wind-up to 60, then 60..76 loops while Triangle is held; the gauge fills
        bool over = A.special != SP_MICKEY || !S.mot || S.mot->slot != MK_SLOT_DCHG;
        const char *why = over ? (A.special != SP_MICKEY ? "motion cut (special)" : "motion changed") : NULL;
        if (!over) {
            if (tri || S.clock < 60.0f) mk_gauge_add((float)g_mk_dchg * dt, "D-Charge");
            if ((!tri && S.clock >= 60.0f) || MK.gauge >= MK_GMAX) over = true, A.special = SP_NONE, A.after = true, why = !tri ? "Triangle not held" : "gauge full";
        }
        if (over) {
            mk_aura_fade();
            MK.phase = 0;
            LOG("[mickey] D-Charge over: gauge %d/%d (%s at clock %.1f)", MK.gauge, MK_GMAX, why, S.clock);
        }
    }
    if (MK.phase == 4) {   // Pearl: the hits at frame 40 + 6 k
        bool over = A.special != SP_MICKEY || !S.mot || S.mot->slot != MK_SLOT_PEARL || A.swing != MK.pearl_swing;
        if (!over) mk_pearl_hits(en, ne);
        if (over) MK.phase = 0;
    }
    if (MK.phase == 1) {   // the cast on a free ground moment, else after MK_ANIM_WAIT_MS the heal comes alone
        if (!MK.body || !g_mk_anim) mk_finish(), mk_end(MK.potion ? "Hi-Potion" : "Healing Light");
        else if (free_ && mk_play_slot(MK.potion ? MK_SLOT_ITEM : MK_SLOT_CAST)) MK.phase = 2, MK.t_phase = now;
        else if (now - MK.t_phase > MK_ANIM_WAIT_MS) mk_finish(), mk_end(MK.potion ? "Hi-Potion (no free moment for the motion)" : "Healing Light (no free moment for the motion)");
    } else if (MK.phase == 2) {
        float at = MK.potion ? mk_frame_trigger(S.mot, 6, 18) : MK_CAST_AT;
        bool done = A.special != SP_MICKEY || now - MK.t_phase > 6000;
        if (!MK.healed && (S.clock >= at || done)) mk_finish(), MK.healed = true;
        if (done) mk_end(MK.potion ? "Hi-Potion" : "Healing Light");
    }
    if (MK.active) mk_fx_tick(feet, en, ne), mk_ball_tick(kh, en, ne);
}
static void mickey_rest(void) {   // (sora_totk.c, no world: the title / a load)
    if (MKC.on) MK.choosing = false, mkc_close(), LOG("[mickey] choice aborted (no world)");
    if (MK.active) mk_end("loading");
    mkc_kill_watch(false, false);
    MK.nearb = false, MK.can_act = false;
}
static bool mk_ch_arms(void) {
#ifndef SORA_TOTK_NO_ABIL
    return CH.on && CH.surv_set;
#else
    return false;
#endif
}

// (s324 mickey2) LoK rag_load_all's Mickey part: data/ragmap/mickey.bin into his rig; the mimic's rig hook on success
static void mk_pup_init(void) {
    MK.pup_said = -1;
#ifdef MK_HAVE_RIG
    if (!g_mkpup) { LOG("[mickey] puppet off (TOTK_SORA_MKPUP=0, compiled %d; LoK mkpup 1): a mimic state ends Mickey mode (pre-s324)", MK_PUP_DEFAULT); return; }
    char path[520];
    const char *e = sora_totk_cfg("TOTK_SORA_RAGMAP_MICKEY"), *why = "";
    if (e && *e) snprintf(path, sizeof path, "%s", e);
    else if ((e = sora_totk_cfg("TOTK_SORA_RAGMAP")) && *e) {   // (the launcher's ragmap\sora.bin: mickey.bin sits next to it, kh2bake ragmap_build)
        snprintf(path, sizeof path, "%s", e);
        char *sl = strrchr(path, '/'), *bs = strrchr(path, '\\');
        if (bs && (!sl || bs > sl)) sl = bs;
        snprintf(sl ? sl + 1 : path, sizeof path - (size_t)(sl ? sl + 1 - path : 0), "mickey.bin");
    } else snprintf(path, sizeof path, "D:/SoraBotW/data/ragmap/mickey.bin");
    g_rig_mk.ok = sora_ragmap_load(path, MICKEY_RAG_BONES, mk_rag_parent, mk_rag_bind_pos, sora_ragmap_mickey, MICKEY_RAGMAP_N, &why) != 0;
    if (g_rig_mk.ok && g_mimic > 0) g_mimic_rig_pick = mk_rig_pick;
    float y0 = mk_pup_ysc(mk_rag_bind_pos[MICKEY_J_ROOT][1], sora_rag_bind_pos[SORA_J_ROOT][1], -1, g_mkswim, false);
    LOG("[mickey] puppet %s (TOTK_SORA_MKPUP, LoK mkpup): ragmap %s: %s; pelvis x%.2f (%s), swim %d%%; mimic %s", mk_pup_on() ? "ON" : "OFF", path,
        g_rig_mk.ok ? "loaded" : why, g_mkysc >= 0 ? (float)g_mkysc / 100 : y0, g_mkysc >= 0 ? "mkysc" : "auto: his root / Sora's", g_mkswim,
        g_mimic > 0 ? "on" : "OFF (TOTK_SORA_MIMIC=0: no puppet)");
#else
    if (g_mkpup) LOG("[mickey] puppet OFF: this driver was built without LoK's sora_ragmap_mickey.h (vendored tree too old: run tools/sora/sync_lok.sh)");
#endif
}

static void mickey_init(void) {
    if (MK.inited) return;
    MK.inited = true;
    const char *e;
    if ((e = sora_totk_cfg("TOTK_SORA_MICKEY")) && *e) g_mickey = *e == '1';
    if (!g_mickey) { LOG("[mickey] off (TOTK_SORA_MICKEY=0; 1 = KH2's Mickey rescue in the boss fights, LoK sora_mickey.h)"); return; }
    if (!g_combo_on) { LOG("[mickey] off: the combo is off (no pad)"); g_mickey = 0; return; }
#define MK_KEY(name, var) if ((e = sora_totk_cfg(name)) && *e) var = atoi(e)
    MK_KEY("TOTK_SORA_MKCHOICE", g_mkchoice);
    MK_KEY("TOTK_SORA_MKROLL", g_mkroll);
    MK_KEY("TOTK_SORA_MKONCE", g_mk_once);
    MK_KEY("TOTK_SORA_MKDMG", g_mk_dmg);
    MK_KEY("TOTK_SORA_MKMENU", g_mkmenu);
    MK_KEY("TOTK_SORA_MKFACE", g_mkface);
    MK_KEY("TOTK_SORA_MKPAD", g_mkpad);
    MK_KEY("TOTK_SORA_MKFX", g_mkfx);
    MK_KEY("TOTK_SORA_MKBALL", g_mkball);
    MK_KEY("TOTK_SORA_MKHIT", g_mkhit);
    MK_KEY("TOTK_SORA_MKSTR", g_mkstr);
    MK_KEY("TOTK_SORA_MKLOG", g_mk_log);
    MK_KEY("TOTK_SORA_MKFLINCH", g_mkflinch);
    MK_KEY("TOTK_SORA_MKANIM", g_mk_anim);
    MK_KEY("TOTK_SORA_MKPUP", g_mkpup);     // (s324 mickey2, LoK mkpup)
    MK_KEY("TOTK_SORA_MKYSC", g_mkysc);     // (LoK mkysc: -1 auto)
    MK_KEY("TOTK_SORA_MKSWIM", g_mkswim);   // (LoK mkswim)
    char aids[200] = "";
    int na = 0;
#define MK_AID(name, var) if ((e = sora_totk_cfg(name)) && *e) var = atoi(e), na += snprintf(aids + na, sizeof aids - (size_t)na, " %s=%s", &(name)[10], e)
    MK_AID("TOTK_SORA_MKANY", g_mk_any);
    MK_AID("TOTK_SORA_MKCHANCE", g_mk_chance);
    MK_AID("TOTK_SORA_MKFILL", g_mk_hitmul);
    MK_AID("TOTK_SORA_MKLOW", g_mkt_low);
    MK_AID("TOTK_SORA_MKPICK", g_mkt_pick);
    MK_AID("TOTK_SORA_MKAUTO", g_mkt_auto);
    if ((e = sora_totk_cfg("TOTK_SORA_MKFORCE")) && *e) g_mkt_force = atof(e), na += snprintf(aids + na, sizeof aids - (size_t)na, " MKFORCE=%s", e);
    if (g_mk_hitmul < 1) g_mk_hitmul = 1;
    e = sora_totk_cfg("TOTK_SORA_FORMS_DIR");
    snprintf(MK.forms, sizeof MK.forms, "%s", e && *e ? e : "D:/SoraBotW/data/forms");
    e = sora_totk_cfg("TOTK_SORA_PARAMS_DIR");
    snprintf(MK.params, sizeof MK.params, "%s", e && *e ? e : "D:/SoraBotW/data/params");
    mk_load_params();
    char w[240] = "";
    if (pj_load_table(MK.params, "atkp.json", &g_mk_atkp, w, sizeof w))
        g_mk_atkp_id = pj_col(&g_mk_atkp, "Id"), g_mk_atkp_sub = pj_col(&g_mk_atkp, "SubId"), g_mk_atkp_dd = pj_col(&g_mk_atkp, "DriveDrain");
    if (g_mk_atkp_id < 0 || g_mk_atkp_sub < 0 || g_mk_atkp_dd < 0) g_mk_atkp_id = -1, LOG("[mickey] atkp.json DriveDrain not read (%s): his hits fill nothing", w);
    if (MK.hp_max <= 0 || MK.mp_max <= 0 || MK.pearl_mp <= 0 || MK.nptya <= 0) {
        LOG("[mickey] OFF: %s/plrp.json (HP %d MP %d), cmd.json (Pearl %d MP) or body_mickey.json (ptya %d) not read", MK.params,
            MK.hp_max, MK.mp_max, MK.pearl_mp, MK.nptya);
        g_mickey = 0;
        return;
    }
    mg_face_layout(kh2_layout());   // (Circle / Cross / Triangle / Square = MG_A / MG_B / MG_X / MG_Y, as the command menu)
#ifdef _WIN32
    char b[32];
    int a = 0, c = 0;
    if (GetEnvironmentVariableA(MK_DBG_ENV, b, sizeof b) && sscanf(b, "mk=%d mp=%d", &a, &c) == 2 && a)
        DMK.any = 1, DMK.any_prev = c != 0, g_mk_any = 1, LOG("[dbgmenu] hot reload: mickey any enemy 1");
#endif
    mk_pup_init();   // (s324 mickey2: his puppet rig, TOTK_SORA_MKPUP)
    // the hooks (chained: the earlier holders keep working while Mickey is not out)
    g_mk_prev_select = g_ptya_select, g_ptya_select = mk_ptya_select;
    g_mk_prev_blades = g_hit_blades, g_hit_blades = mk_hit_blades;
    g_mk_prev_blade_hit = g_on_blade_hit, g_on_blade_hit = mk_on_blade_hit;
    g_mk_prev_sfx_slot = g_sfx_slot, g_sfx_slot = mk_sfx_slot;
    g_mk_prev_no_magic = g_mg_no_magic, g_mg_no_magic = mk_no_magic;
    g_mk_prev_drive_open = g_mg_drive_open, g_mg_drive_open = mk_drive_open;
    g_mk_prev_guard_ab = g_guard_ab_hook, g_guard_ab_hook = mk_guard_ab;
    g_mk_prev_roll_ab = g_roll_ab_hook, g_roll_ab_hook = mk_roll_ab;
    g_mk_prev_veto = g_swing_veto, g_swing_veto = mk_veto;
    g_mk_prev_turn = g_tgt_turn_pick, g_tgt_turn_pick = mk_turn_pick;   // (s322 lokgaps: LoK IN_MICKEY ? mickey_turn_lock first)
    g_mk_prev_block = g_combo_block_extra, g_combo_block_extra = mk_block_extra;
    g_mk_prev_filter = g_pad_filter, g_pad_filter = mk_pad_filter;
    g_mk_prev_hud_drive = g_hud_drive, g_hud_drive = mk_hud_drive;
    g_mk_prev_surv = g_ca_surv_or, g_ca_surv_or = mk_surv_or;
    g_hud_guest = mk_hud_guest;
    g_mv_body_hook = mk_mv_body;
    g_hit_str_hook = mk_str_delta;
#ifndef SORA_TOTK_NO_CAMP
    g_tc_row_state[MK_ROW] = dmk_state, g_tc_row_set[MK_ROW] = dmk_set;
#endif
    LOG("[mickey] ON: rescue in the fights of %s (+ temple bosses, Gleeok, Frox, Flux Construct; never Ganondorf / Demon Dragon / "
        "Phantom Ganon) within %.0f m; HP %d MP %d (plrp), Pearl %d MP (cmd 452), Str %s (lvup chars 4), ptya %d rows, walk %.1f run %.1f "
        "jump %.0f (body_mickey%s); choice %d roll %d once %d dmg %d%% fill x%d menu %d face %d%s%s",
        g_mk_any ? "ANY enemy (TEST AID / Debug row)" : "Lynels, Hinoxes, Taluses, Moldugas", MK_R, MK.hp_max, MK.mp_max, MK.pearl_mp,
        MK.str_ok ? "read" : "= Sora's", MK.nptya, MK.mv.walk, MK.mv.run, MK.mv.jump_h, MK.mv_ok ? "" : ": prty NOT read, Sora's",
        g_mkchoice, g_mkroll, g_mk_once, g_mk_dmg, g_mk_hitmul, g_mkmenu, g_mkface, na ? "; TEST AIDS:" : "", aids);
}
static void mickey_unload(void) {
    if (!g_mickey) return;
    if (MKC.on) mkc_close();
    if (MK.body) {   // (the exe keeps the drawn body over a hot reload: Sora's back, as form.h fm_body_reset)
        sora_draw_set_body(0);
        LOG("[mickey] unload while Mickey is out: body back to base Sora");
    }
    if (MK.guard_set && MK.active) MK.guard_set(0);
    pj_free(&g_mk_atkp);
    if (g_mimic_rig_pick == mk_rig_pick) g_mimic_rig_pick = NULL;   // (s324 mickey2)
    LOG("[mickey] rescues %u, Healing Lights %u, Hi-Potions %u, Pearls %u, D-Charges %u, his hits %u, puppet starts %u", MK.rescues_n, MK.heals_n,
        MK.potions_n, MK.pearls_n, MK.dcharges_n, MK.hits_n, MK.pups_n);
}
#endif   // MK_HOST_TEST
