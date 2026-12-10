// sora_totk_plimit.h (s321 helper l1, job L1 plimit): KH2's PARTY LIMITS, ported by copy from Legend of Kairi's
// runtime/sora_plimit.h (sw-a41, 1735 lines; LoK s133 / s134 / s135 / s149 / s150 / s217 / s293). Comet (Donald), Whirli-Goof
// and Knocksmash (Goofy), Duck Flare (Donald): every table, number, GUESS and flow below is LoK's own; only the glue to Tears is
// new (marked "Tears:"). Report: recon/s321/S321_HELPER_L1.md.
//
// WHAT IS KH2 (LoK, VERIFIED from limit/fm/donald.bar + goofy.bar (+ goofy2.bar / donald2.bar): BDX scripts disassembled, motion
// sets carved and baked, 00battle limt / atkp rows, 03system cmd rows + sys.bar text):
//   limt 5 Comet (cmd 282, Donald + Sora), limt 3 Whirli-Goof (cmd 255, Goofy + Sora), limt 4 Knocksmash (cmd 338, Goofy + Sora),
//   limt 6 Duck Flare (cmd 344, Donald + Sora); Cost 255 = all MP, then MP Charge.
//   Whirli-Goof: the press chain is the script's counter (L104 / L814 / L1219): motion 252 (Sora A930 + Goofy), a Triangle press inside
//     the range-26 window (param 254, GFR 30..80) restarts it; after the 2nd press Whirli-Goofra (256) plays 253 (window 40..80); after
//     3 presses of that Whirli-Goofga (257) = motion 254 (230 frames). Hits = the MOTIONS' range-10 windows (atkp 637 / 640, 638 / 641,
//     710 / 642).
//   Comet: Donald appears 200..250 cm out, 150 cm up; motion 253 (70 frames, trigger 1 at frame 5 = the volley: up to 5 enemies x 3
//     comets 20 frames apart = atkp 664 Power 25 / 50 / 50), then he hovers (252) for the limit time 300 frames ("Comet Rain" 281 may
//     be chosen); the Rain = motion 254 (210 frames), trigger 1 at frame 108 = 31 blasts, one every 6 frames, atkp 665 Power 100.
//   Knocksmash / Duck Flare: LoK recon/S149_HELPER_KNOCK.md, S150_HELPER_DUCK.md (KH2 numbers in the tables below).
// WHAT IS A GUESS (LoK's list, unchanged): the hit volumes, the hit flags (no pull / hold), Donald's hover place, the comet search
//   radius, the blast ring, no camera, the time-out rules, the synthesized rocket, the stick steering of stages 1 + 2, Duck Flare's
//   seat on Sora's hand.
//
// Tears glue (the only new parts):
//   * the menu: page 2's Limit row (sora_totk_summon_menu.h g_smn_limit_open / g_smn_limit_state, LoK summon_menu.h:181 / :74) and
//     page 1's d-pad Right on Attack / Left fallbacks (LoK sora.c:3500 / :3504) through magic.h g_mg_left (chained after the summon
//     menu's); the list = M.sub PL_SUB through g_mg_sub_tick; LoK's CMD_PLIMIT dispatch = PLM.req set here, begun in the pad filter
//   * the presses: g_pad_filter (as sora_totk_limit.h lm_pad_filter): LoK pl_tick_press's press half (start, Triangle window, the held
//     Sora's buttons); BTN_CLIMB = MG_X (Triangle), BTN_ATTACK = PAD_Y, LoK's ATTACK | JUMP | ROLL = PAD_Y | MG_A | MG_B | MG_Y (lm's);
//     the Triangle is blocked from TotK while the prompt is up (g_combo_block_extra, as savept.h)
//   * the frame: plimit_pre (LoK pl_chain, before combo_tick's end check) + plimit_tick (the rest of pl_tick_press) in sora_totk.c's
//     free-play block; plimit_draw after party_update (LoK pl_draw after party_tick); the special root move's stick steering = move.h
//     g_mv_special_move (LoK pl_move in sora.c's ACT_IDLE special-root block)
//   * the hits: Sora's = sora_totk_limit.h lm_hit's Tears path (sl_hit, totk_flinch_damage, kill_watch, the Drive gauge, EXP credit);
//     the members' = party.h party_dmg_cb / party_hit_cb on this update's enemy list (g_pt_en, filled here); LoK f54 15 / 0x11 ->
//     Tears' kind 0 / 1 (party.h's own rule: f54 > F54_PARTY = 1)
//   * invulnerable while a Limit runs (LoK sora_guard.h pl_invuln): the guard's exe drop armed each update (as moves.h moves_post)
//   * the effects: fx_mine / g_fx_gen = the exe's sora_fx_serial; sora_fx_id = sora_fx_find; slots 32 (sora_fx_win.c FX_SLOTS)
//   * the HUD: the list = text rows (sora_hud_menu_text, LoK sub_text_rows' look), the prompt = KH2's RC slot (sora_hud_menu_rc,
//     savept.h's way), else LoK's camp-font box (sora_hud_quads)
//   * NOT in Tears (logged, nothing invented): (s322: the party voices are IN: sora_totk.c sets g_pl_pvoice = partysfx's psfx_voice),
//     Roxas / co-op snapshot (pcap_commit). (s322 lokgaps: Combination Boost IS ported: pab_limit_time_, TOTK_SORA_COMBIBOOST.)
// Keys (read at start; Tears has no live keys): TOTK_SORA_PLIMIT (LoK limitparty; default PL_DEFAULT = 1, 0 = no party Limits), TOTK_SORA_LPSTEER (1),
//   _LPFXFOLLOW (1), _LPROCKET (1), _PLBOX (0), _LPKS / _LPKSSHIELD / _LPKSDIVE / _LPKSSND / _LPKSFX (1), _LPDF / _LPDFFAN /
//   _LPDFHOVER / _LPDFROCKET / _LPDFMEGA / _LPDFSND / _LPDFFX / _LPDFKB (1), _LPDFE5 (0), _LPDFSCALE (100), _LPDFTIME (300),
//   _LPDFHX / _HY / _HZ (-25 / 75 / 20), _LPDIAG (0: every hit / fx logged).
// TEST AIDS: TOTK_SORA_LPFORCE=<limt id> (3 Whirli-Goof, 4 Knocksmash, 5 Comet, 6 Duck Flare: once, at the first free-play update
//   whose gate is open, given up after 30 s), TOTK_SORA_LPAUTO=1 (the prompts pressed for you at the window's start + 2 frames).
//
// Host test: tools/sora/driver/plimit_test.c (SORA_TOTK_PLIMIT_HOST: only the pure part below, no game calls).
#pragma once
// (s325 tcoop05c) the co-op duel's "Duel" text over page 2's slot 2 while a one-row text page leaves it in view (LoK s289 duelmenu,
// sora_meals.h sub_text_rows -> dum_top_text; sora_totk_netfx.h -> sora_totk_netduelmenu.h). Single player: nothing added
#ifndef DUM_TOP_TEXT
#define DUM_TOP_TEXT(q, n, cap, ns) (n)
#endif
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#ifndef PL_DEFAULT
#define PL_DEFAULT 1   // TOTK_SORA_PLIMIT's default = LoK's (limitparty 1): live PASS s321 l1 (the 4 Limits from page 2)
#endif
#define PL_SUB 7       // M.sub of the party Limit list (LoK sora.c PL_SUB; Tears: magic 1, abilcmd 2, drive 3, items 4, limit 5, summon 8)
#define PL_NLIM 4      // (LoK sora.c PL_NLIM)
#define PL_ACT 3       // 0 Sora, 1 Donald, 2 Goofy (a member's party index = actor - 1)
#define PL_MAXH 24     // enemies one hit window remembers
#define PL_COMETS 56
#define PL_FXH 40

// ======== the pure part (LoK's tables + math; the host test compiles only this) ========
enum { PLG_NONE, PLG_VOLLEY, PLG_RAIN, PLG_SHIELD, PLG_DUO, PLG_DIVE };
enum { PSN_SORA_VOICE, PSN_GOOFY_VOICE, PSN_SE };
enum { PLB_FEET = -1, PLB_TIP = -2, PLB_CHEST = -3 };

typedef struct { const char *name; int actor, anchor; float at; bool loop, first_only; } PlFx;
typedef struct { int actor, atkp, power; float a, b, every, r, h; int ehit; } PlHit;
typedef struct { uint8_t kind, actor, vtbl; bool first_only; float at; const char *name; } PlSnd;
typedef struct {
    int slot[PL_ACT];
    float len, win_a, win_b;
    float att[3];
    float push_v, push_k, push_decay;
    int gen;
    float gen_at, tlimit;
    bool loop;
    PlFx fx[8];
    int nfx;
    PlHit hit[2];
    int nhit;
    PlSnd snd[8];
    int nsnd;
    bool sora_free;
} PlStage;
typedef struct { uint8_t stage, auto_next; uint16_t prompt; } PlStep;
typedef struct {
    const char *name;
    int cmd, limt, member;
    const PlStage *st;
    int nst;
    const PlStep *step;
    int nstep;
    bool sora_motion;
    const char *spark;
    bool custom;
} PlDef;

static const struct { int cmd; const char *name; } PL_CMDS[] = {
    {255, "Whirli-Goof"}, {283, "Whirli-Goof"}, {256, "Whirli-Goofra"}, {257, "Whirli-Goofga"}, {282, "Comet"}, {281, "Comet Rain"},
    {338, "Knocksmash"}, {339, "Knocksmash"}, {340, "Duo Raid"}, {341, "Cosmo Boost"},
    {344, "Duck Flare"}, {347, "Rocket Flare"}, {348, "Megaduck Flare"}};
static const char *pl_cmd_name(int cmd) {
    for (size_t i = 0; i < sizeof PL_CMDS / sizeof PL_CMDS[0]; i++)
        if (PL_CMDS[i].cmd == cmd) return PL_CMDS[i].name;
    return "?";
}

// ---- Whirli-Goof (goofy.bar): 252 A930 / 253 A931 / 254 A932; Sora 1200 / 1204 / 1208 (= id 300 / 301 / 302), Goofy the same slots
static const PlStage PLS_WHIRLI[3] = {
    {.slot = {1200, 0, 1200}, .len = 90, .win_a = 30, .win_b = 80, .att = {0, 0, 0},
     .push_v = 50, .push_k = 0.4f, .push_decay = 0.2f,  // L294: speed = min(0.4 x distance, 50), x (1 - 0.2) per frame, toward the target
     .nfx = 3, .fx = {{"lim_goofy_3", 0, PLB_FEET, 0, false, false}, {"lim_goofy_2", 2, PLB_FEET, 0, false, true}},
     .nhit = 2, .hit = {{0, 637, 1, 0, 70, 8, 250, 150, 1}, {2, 640, 1, 0, 70, 8, 250, 150, 2}}},   // GUESS: r 250 / h 150 cm volumes
    {.slot = {1204, 0, 1204}, .len = 100, .win_a = 40, .win_b = 80, .att = {-47.27f, 0, 0},
     .push_v = 5, .push_k = 0, .push_decay = 0.01f,     // L978: 5.0, x (1 - 0.01) per frame
     .nfx = 1, .fx = {{"lim_goofy_4", 0, PLB_CHEST, 0, false, false}},  // PAX bone 85 (a Sora bone): GUESS his chest
     .nhit = 2, .hit = {{0, 638, 20, 0, 70, 12, 250, 150, 1}, {2, 641, 20, 0, 70, 12, 250, 150, 2}}},
    {.slot = {1208, 0, 1208}, .len = 230, .win_a = 0, .win_b = 0, .att = {-46.14f, 0, -57.62f},
     .nfx = 1, .fx = {{"lim_goofy_5", 0, PLB_TIP, 20, false, false}},
     .nhit = 2, .hit = {{0, 710, 65, 22, 190, 20, 250, 150, 1}, {2, 642, 65, 24, 190, 20, 250, 150, 2}}},
};
static const PlStep PLSTEP_WHIRLI[7] = {{0, 0, 283}, {0, 0, 283}, {0, 0, 256}, {1, 0, 256}, {1, 0, 256}, {1, 0, 257}, {2, 0, 0}};

// ---- Comet (donald.bar): 253 A921 = 1304 (intro), 252 A920 = 1300 (hover), 254 A922 = 1308 (Rain)
static const PlStage PLS_COMET[3] = {
    {.slot = {0, 1304, 0}, .len = 70, .gen = PLG_VOLLEY, .gen_at = 5,
     .nfx = 2, .fx = {{"lim_donald_0", 1, PLB_CHEST, 0, true, true}, {"lim_donald_1", 1, PLB_CHEST, 20, false, false}}},
    {.slot = {0, 1300, 0}, .len = 90, .win_a = 0, .win_b = 9999, .tlimit = 300, .loop = true},
    {.slot = {0, 1308, 0}, .len = 210, .gen = PLG_RAIN, .gen_at = 108,
     .nfx = 1, .fx = {{"lim_donald_6", 1, PLB_CHEST, 0, false, false}}},
};
static const PlStep PLSTEP_COMET[3] = {{0, 1, 0}, {1, 0, 281}, {2, 0, 0}};

// ---- (LoK s149) Knocksmash (goofy2.bar, limt 4, cmd 338; Sora + Goofy). KH2 truth: LoK recon/S139_RESEARCH_LIMITS2.md sections 2, 3, 6.
#define KS_K0_WIN_A 30.0f
#define KS_K0_WIN_B 92.0f
#define KS_K1_WIN_A 64.0f
#define KS_K1_WIN_B 94.0f
#define KS_K0_THROW 20.0f   // Goofy's trigger id 9 in 1400 (VERIFIED, S139)
#define KS_K1_THROW 18.0f   // Goofy's trigger id 9 in 1408 (VERIFIED, S139)
static const PlStage PLS_KNOCK[5] = {
    // K0 Knocksmash: Sora 104 f / Goofy 112 f; time frozen (range 45) the whole motion
    {.slot = {1400, 0, 1400}, .len = 104, .win_a = KS_K0_WIN_A, .win_b = KS_K0_WIN_B, .att = {-54.3f, 0.3f, 5.8f}, .gen = PLG_SHIELD, .gen_at = KS_K0_THROW,
     .nfx = 3, .fx = {{"lim_goofy2_0", 0, PLB_FEET, 0, false, true}, {"lim_goofy2_14", 2, PLB_CHEST, 0, false, false}, {"lim_goofy2_1", 0, PLB_FEET, 12, false, false}},
     .nsnd = 6, .snd = {{PSN_SORA_VOICE, 0, 4, false, 17, NULL}, {PSN_GOOFY_VOICE, 2, 4, false, 0, NULL}, {PSN_SE, 0, 0, false, 10, "ks_se500_41"}, {PSN_SE, 2, 0, false, 20, "ks_se500_36"},
                        {PSN_SE, 0, 0, true, 0, "ks_se999_108"}, {PSN_SE, 2, 0, false, 0, "ks_se999_115"}}},
    // K1 Duo Raid: 106 f
    {.slot = {1408, 0, 1408}, .len = 106, .win_a = KS_K1_WIN_A, .win_b = KS_K1_WIN_B, .att = {-50.5f, 0, 0}, .gen = PLG_DUO, .gen_at = KS_K1_THROW,
     .nsnd = 3, .snd = {{PSN_SORA_VOICE, 0, 4, false, 0, NULL}, {PSN_GOOFY_VOICE, 2, 4, false, 0, NULL}, {PSN_SE, 2, 0, false, 1, "ks_se500_37"}}},
    // K2 Cosmo Boost: 160 f, no window; Goofy's weapon window atkp 712 from his frame 100 (range 10 `100..-1`, VERIFIED S139)
    {.slot = {1420, 0, 1420}, .len = 160, .att = {-69.9f, 0, 0},
     .nfx = 7, .fx = {{"lim_goofy2_6", 2, PLB_CHEST, 44, false, false}, {"lim_goofy2_5", 0, PLB_TIP, 56, false, false}, {"lim_goofy2_7", 0, PLB_FEET, 96, false, false},
                      {"lim_goofy2_8", 0, PLB_FEET, 96, false, false}, {"lim_goofy2_11", 2, PLB_CHEST, 98, false, false}, {"lim_goofy2_9", 2, PLB_CHEST, 100, false, false},
                      {"lim_goofy2_10", 2, PLB_FEET, 100, false, false}},
     .nsnd = 5, .snd = {{PSN_SORA_VOICE, 0, 6, false, 0, NULL}, {PSN_GOOFY_VOICE, 2, 6, false, 0, NULL}, {PSN_SE, 2, 0, false, 44, "ks_se999_111"}, {PSN_SE, 0, 0, false, 96, "ks_se999_112"},
                        {PSN_SE, 2, 0, false, 98, "ks_se999_113"}},
     .nhit = 1, .hit = {{2, 712, 200, 100, 159, 16, 250, 150, 1}}},
    // K3a Goofy's solo homing dive (1428, 120 f, Sora FREE): atkp 712 for the whole motion
    {.slot = {0, 0, 1428}, .len = 120, .gen = PLG_DIVE, .gen_at = 0, .sora_free = true,
     .nhit = 1, .hit = {{2, 712, 200, 0, 119, 16, 250, 150, 1}}},
    // K3b Goofy lands (1424, 60 f), then rejoins
    {.slot = {0, 0, 1424}, .len = 60, .sora_free = true},
};
// the press chain = the script's counter (GUESS LoK: it counts our presses): K0[339] x3, K0[340], K1[340], K1[341], then K2 -> K3a -> K3b
static const PlStep PLSTEP_KNOCK[9] = {{0, 0, 339}, {0, 0, 339}, {0, 0, 339}, {0, 0, 340}, {1, 0, 340}, {1, 0, 341}, {2, 1, 0}, {3, 1, 0}, {4, 0, 0}};

// ---- (LoK s150) Duck Flare (donald2.bar): Donald slots 1508 ride-on 46 f / 1500 idle loop 120 f / 1504 Rocket 70 f / 1516 Megaduck 148 f / 1512 dismount 40 f
static const PlStage PLS_DUCK[5] = {
    {.slot = {0, 1508, 0}, .len = 46},
    {.slot = {0, 1500, 0}, .len = 120, .loop = true},
    {.slot = {0, 1504, 0}, .len = 70},
    {.slot = {0, 1516, 0}, .len = 148},
    {.slot = {0, 1512, 0}, .len = 40},
};
static const PlStep PLSTEP_DUCK[5] = {{0, 0, 0}, {1, 0, 0}, {2, 0, 0}, {3, 0, 0}, {4, 0, 0}};

static const PlDef PL_LIMS[PL_NLIM] = {
    {"Comet", 282, 5, 0, PLS_COMET, 3, PLSTEP_COMET, 3, false, NULL, false},
    {"Whirli-Goof", 255, 3, 1, PLS_WHIRLI, 3, PLSTEP_WHIRLI, 7, true, NULL, false},
    {"Knocksmash", 338, 4, 1, PLS_KNOCK, 5, PLSTEP_KNOCK, 9, true, "lim_goofy2_0", false},
    {"Duck Flare", 344, 6, 0, PLS_DUCK, 5, PLSTEP_DUCK, 5, false, NULL, true},
};
_Static_assert(PL_NLIM <= 8, "SoraHudPage sub_label[8]");

// math (LoK's, as written there; split out so the host test runs them)
static float plc_wrap(float a) { return atan2f(sinf(a), cosf(a)); }   // (LoK sora.c wrap)
static bool plc_cyl(const float a[3], const float e[3], float r_cm, float h_cm, float to_u) {  // GUESS volumes (LoK pl_cyl)
    float dx = e[0] - a[0], dz = e[2] - a[2], r = r_cm * to_u;
    return dx * dx + dz * dz <= r * r && fabsf(e[1] - a[1]) <= h_cm * to_u + 0.5f;
}
static void plc_root(const float *root, int frames, float t, float r[3]) {   // (LoK pl_proot / mot_root: (frames + 1) x {x y z yaw}, linear)
    r[0] = r[1] = r[2] = 0;
    if (!root || !frames) return;
    if (t < 0) t = 0;
    if (t > frames) t = (float)frames;
    int i = (int)t;
    if (i >= frames) i = frames - 1;
    float u = t - (float)i;
    for (int c = 0; c < 3; c++) r[c] = root[i * 4 + c] + (root[(i + 1) * 4 + c] - root[i * 4 + c]) * u;
}
// goofy.bar L1338: the facing turned toward the stick by at most 12 deg x frametime x magnitude (LoK pl_move)
static float plc_steer(float cur, float want, float kh, float m) {
    float d = plc_wrap(want - cur), cap = 0.20944f * kh * m;
    return plc_wrap(cur + (d > cap ? cap : d < -cap ? -cap : d));
}
static float plc_sv_next(float sv, float kh) { return fmaxf(sv * (1.0f - 0.05f * kh), 8.0f); }   // L2137 (LoK pl_move)
static float df_len3(const float v[3]) { return sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]); }
static float df_to(const float a[3], const float b[3], float u[3]) {
    float d[3] = {b[0] - a[0], b[1] - a[1], b[2] - a[2]}, l = df_len3(d);
    if (l > 1e-5f) u[0] = d[0] / l, u[1] = d[1] / l, u[2] = d[2] / l; else u[0] = u[1] = u[2] = 0;
    return l;
}
static void df_steer(float dir[3], const float to[3], float turn) {
    if (turn <= 0 || df_len3(to) < 0.5f) return;
    float cs = dir[0] * to[0] + dir[1] * to[1] + dir[2] * to[2];
    cs = cs > 1 ? 1 : cs < -1 ? -1 : cs;
    float ang = acosf(cs);
    if (ang < 1e-5f) return;
    float t = ang <= turn ? 1.0f : turn / ang, n[3] = {dir[0] + (to[0] - dir[0]) * t, dir[1] + (to[1] - dir[1]) * t, dir[2] + (to[2] - dir[2]) * t}, nl = df_len3(n);
    if (nl > 1e-5f) for (int c = 0; c < 3; c++) dir[c] = n[c] / nl;
}
static float df_yaw(const float d[3]) { return atan2f(d[0], d[2]); }
// the listed Limits in table order (LoK pl_vis): shown[k] = the member's slot holds his own character (LoK s217 riku)
static int plc_vis(const bool shown[PL_NLIM], int rows[PL_NLIM]) {
    int n = 0;
    for (int k = 0; k < PL_NLIM; k++)
        if (shown[k]) rows[n++] = k;
    return n;
}
// (s322 lokgaps) Combination Boost (KH2 ability 400), LoK sora_abil_use2.h pab_limit_f: KH2 FUN_1403d9130 / FUN_1403d9b90 count
// the Limit timer down by dt x sstm CombinationBoost (0.8) = the Limit's time limit / 0.8 (LoK VERIFIED s293). gate = the key,
// eq = equipped, rate = the bake's sstm CombinationBoost (LoK compiled PAB_COMBI_RATE 0.8)
#define PL_COMBI_RATE_DEF 0.8f
static float plc_combi_f(bool gate, bool eq, float rate, float f) { return gate && eq && f > 0 && rate > 0 ? f / rate : f; }
#ifdef SORA_TOTK_PLIMIT_HOST
// the presses that walk a press-chain Limit to its last step (the steps whose stage has a window, auto_next ones taken alone)
static int plc_chain_presses(const PlDef *d) {
    int n = 0;
    for (int s = 0; s + 1 < d->nstep; s++)
        if (!d->step[s].auto_next) n++;
    return n;
}
#endif

#ifndef SORA_TOTK_PLIMIT_HOST
// ======== the game glue ========
int sora_sfx_id(const char *name);
int sora_sfx_play_at(int id, float gain, const float pos[3]);
int sora_sfx_event(const char *name, float gain);
int sora_sfx_voice(int vtbl);   // (sora_totk_sfx.c = LoK's sora_sfx.c: Sora's own voice rows)
int sora_sfx_hit(int atkp_row, float gain, const float pos[3]);
__declspec(dllimport) int sora_fx_event(const char *name, const float pos[3], float yaw, float scale);

#define PLOG(...) LOG(__VA_ARGS__)
typedef struct { bool on, blast, struck, fxed; float t_hit, pos[3]; uint64_t target; int sub, fx; } PlComet;
typedef struct { bool on; uint64_t target; float delay; int n; int rk; uint32_t rg; } PlThread;

#define PL_TRK 8
static int g_pl_fxfollow = 1;
static int g_plimit = PL_DEFAULT, g_pl_diag = 0, g_pl_auto = 0, g_pl_force = -1, g_pl_steer = 1, g_pl_rocket = 1;
static bool g_plim_said_fx, g_plim_said_slot[8];
static int g_df_on = 1;
static int g_ks_on = 1, g_ks_shield = 1, g_ks_dive = 1, g_ks_snd = 1, g_ks_fx = 1;
#define PL_SHIELDS 6
typedef struct {
    bool on, tok, hit1;
    int kind, phase, atkp, power, fx, nhs, fxe;
    float pos[3], start[3], tpos[3], fdir[3], age, u, D, side, spd, r, every, linger, travel;
    uint64_t target;
    uint32_t fxg;
    struct { uint64_t a; float since; } hs[12];
} PlShield;
static struct {
    bool on, shown, prompt;
    int lim, step, req;
    float t, tp, tstep;
    int plays;
    float clk[PL_ACT];
    int slot[PL_ACT];
    float mpos[2][3], mface[2];
    bool held[2];
    float spawn[3];
    float pv, pdir[2];
    float sv;
    int steered;
    int fxh[PL_FXH], nfx;
    uint32_t fxg[PL_FXH], loop_g;
    int loop_fx[PL_ACT];
    struct { int h, actor, anchor; uint32_t g; } tr[PL_TRK];
    int ntr, ntr_next;
    struct { uint64_t actor[PL_MAXH]; float since[PL_MAXH]; int n; } hs[2];
    PlComet cm[PL_COMETS];
    PlThread th[5], rr[4];
    bool rain; int rain_k; float rain_t, rain_ang, rain_rad; int rain_side;
    bool gen_done;
    unsigned fxdone, sndone;
    uint32_t rnd;
    int nhits;
    float mp0, spk_t;
    PlShield sh[PL_SHIELDS];
    struct { bool on, near_, notgt; uint64_t target; float dir[3], age, near_t; } dv;
} PLM = {.req = -1, .rnd = 12345};

// Tears: the exe's parts + the hooks this file chains, the run's enemy list (u = TotK metres, to_u = KH_SCALE)
static struct {
    bool live;                                  // plimit_pre ran this update (free play): the pad filter may act
    double force_t0;                            // TEST AID LPFORCE: world s of the first try
    int (*find)(const char *);                  // exe sora_fx_find (LoK sora_fx_id)
    int (*count)(void);                         // exe sora_fx_count
    uint32_t (*serial)(int);                    // exe sora_fx_serial (LoK g_fx_gen)
    void (*text)(const TcQuad *, int);          // exe sora_hud_menu_text
    int (*rc)(int, int, const TcQuad *, int);   // exe sora_hud_menu_rc
    void (*quads)(const TcQuad *, int);         // exe sora_hud_quads
    int icon;
    bool text_shown, rc_shown, rc_said, rc_warned, box_shown, voice_said, mp_said;
    void (*prev_filter)(void);
    void (*prev_sub)(uint64_t *press);
    void (*prev_page)(SoraHudPage *pg);
    bool (*prev_left)(uint64_t *press);
    uint64_t (*prev_extra)(void);
    unsigned runs, ends;
#ifndef SORA_TOTK_NO_CAMP
    CampSeq seq;
    uint8_t *seq_buf;
    bool font;
    SoraHudQuad lok[256];
    TcQuad q[256];
#endif
} PLX;
static uint64_t PL_EA[PT_EN_MAX];
static float PL_EP[PT_EN_MAX][3];
static int32_t PL_EL[PT_EN_MAX];
// (LoK psfx_voice: member 0 Donald / 1 Goofy, KH2 vtbl; set by sora_totk.c to plimit_pvoice = partysfx's psfx_voice since s322; NULL = skipped)
static void (*g_pl_pvoice)(int member, int vtbl, const float at[3]);

static int pl_rand(int n) { PLM.rnd = PLM.rnd * 214013u + 2531011u; return n > 0 ? (int)((PLM.rnd >> 16) & 0x7fff) % n : 0; }
static float pl_randf(float lo, float hi) { PLM.rnd = PLM.rnd * 214013u + 2531011u; return lo + (hi - lo) * (float)((PLM.rnd >> 16) & 0x7fff) / 32768.0f; }
static const PlDef *pl_def(void) { return &PL_LIMS[PLM.lim]; }
static const PlStep *pl_step(void) { return &pl_def()->step[PLM.step]; }
static const PlStage *pl_stage(void) { return &pl_def()->st[pl_step()->stage]; }

static bool pl_hold(void) { return PLM.on && pl_def()->sora_motion && !pl_stage()->sora_free; }
static bool pl_invuln(void) { return PLM.on && !pl_stage()->sora_free; }

// ---- effects (Tears: fx_mine / g_fx_gen = the exe's serial; no serial = a live slot counts as ours, as orbs.h)
static uint32_t pl_gen(int h) { return h >= 0 && PLX.serial ? PLX.serial(h) : 0; }
static bool fx_mine_(int h, uint32_t g) { return h >= 0 && (!PLX.serial || PLX.serial(h) == g); }
static void pl_fx_free(int h, uint32_t g) {
    if (fx_mine_(h, g) && dv_fx_alive(h)) dv_fx_kill(h);
}
static void pl_fx_keep(int h) {
    if (h < 0 || h >= 32) return;
    for (int i = 0; i < PLM.nfx; i++) if (PLM.fxh[i] == h) { PLM.fxg[i] = pl_gen(h); return; }
    if (PLM.nfx == PL_FXH) {
        pl_fx_free(PLM.fxh[0], PLM.fxg[0]);
        for (int i = 1; i < PL_FXH; i++) PLM.fxh[i - 1] = PLM.fxh[i], PLM.fxg[i - 1] = PLM.fxg[i];
        PLM.nfx--;
    }
    PLM.fxh[PLM.nfx] = h, PLM.fxg[PLM.nfx++] = pl_gen(h);
}
static int pl_fx_p(const char *name, const float pos[3], float yaw, float to_u, bool keep, bool prio) {
    if (PLX.find && PLX.find(name) < 0) {
        if (!g_plim_said_fx) g_plim_said_fx = true, PLOG("[plimit] effect %s not in fx.bin (the bake's lim_* sets missing?): skipped", name);
        return -1;
    }
    int live = PLX.count ? PLX.count() : 0;
    if (live >= (prio ? 31 : 28)) {  // the 32 slots are shared with spells / orbs: a Limit never starves them
        if (g_pl_diag) PLOG("[plimit] fx %s DROPPED: %d live elements%s", name, live, prio ? " (even the priority cap)" : "");
        return -1;
    }
    int h = sora_fx_event(name, pos, yaw, to_u);
    if (g_pl_diag && prio) PLOG("[plimit] fx %s -> slot %d at %.2f %.2f %.2f (%d live)", name, h, pos[0], pos[1], pos[2], live + 1);
    if (keep) pl_fx_keep(h);
    return h;
}
static int pl_fx(const char *name, const float pos[3], float yaw, float to_u, bool keep) { return pl_fx_p(name, pos, yaw, to_u, keep, false); }

// ---- positions
static void pl_anchor(int actor, int anchor, const float p[3], float to_u, float out[3]) {
    const float *f = actor == 0 ? p : PLM.mpos[actor - 1];
    out[0] = f[0], out[1] = f[1], out[2] = f[2];
    if (anchor == PLB_CHEST) out[1] += 100 * to_u;
    else if (anchor == PLB_TIP && actor == 0) cast_tip(p, out);
}
static void pl_proot(const PMotX *mo, float t, float r[3]) {
    if (!mo) { r[0] = r[1] = r[2] = 0; return; }
    plc_root(mo->root, mo->frames, t, r);
}
// Goofy drawn in Sora's motion frame (trap_obj_attach(Goofy, Sora, 0x4002, 1)): Sora's motion origin = his feet minus his root T(t),
// Goofy's root T(t) (+ his T(0) in that frame) on top.
static void pl_goofy_pos(const PlStage *st, const float p[3], float to_u) {
    float ts[3], tg[3];
    if (S.mot) plc_root(S.mot->root, S.mot->frames, S.clock, ts);
    else ts[0] = ts[1] = ts[2] = 0;
    pl_proot(pmot_find(1, st->slot[2]), PLM.clk[2], tg);
    float rx = st->att[0] + tg[0] - ts[0], ry = st->att[1] + tg[1], rz = st->att[2] + tg[2] - ts[2];
    float fx = sinf(S.face), fz = cosf(S.face);
    PLM.mpos[1][0] = p[0] + (fz * rx + fx * rz) * to_u;
    PLM.mpos[1][2] = p[2] + (-fx * rx + fz * rz) * to_u;
    PLM.mpos[1][1] = p[1] + ry * to_u;
    PLM.mface[1] = S.face;
}

// ---- hits
static void pl_el_set(uint64_t actor, int32_t life) {   // (Tears: a hit this update is seen by the next window of this update)
    for (int i = 0; i < g_pt_nen; i++) if (PL_EA[i] == actor) PL_EL[i] = life;
}
// Tears: Sora's hit = lm_hit's path (sora_totk_limit.h); a member's = party.h party_dmg_cb / party_hit_cb (LoK the same two)
static void pl_hit_one(int actor_idx, int atkp, int power, int ehit, uint64_t actor, int32_t life, const float epos[3], float to_u, bool magic, const char *what) {
    float at[3] = {epos[0], epos[1] + 0.9f, epos[2]};
    int f54 = power <= 25 ? F54_PARTY : 0x11;  // LoK F54_SMALL 15 / 0x11 (GUESS: BotW has no pull / hold reaction; LoK's g_fin_big / ah_small are BotW's)
    int dmg = 0;
    SoraTotkEnemy *e = pt_enemy(actor);
    if (!e || e->life <= 0) return;
    (void)life;
    if (actor_idx == 0) {
        char why[200];
        dmg = sl_hit(e, power, why, (int)sizeof why);
        float hx = e->pos[0] - PLM.spawn[0], hz = e->pos[2] - PLM.spawn[2];
        int kind = hr_kind_f54(f54 > F54_PARTY ? 1 : 0, f54);   // (s322 hitreact: LoK's f54 itself; off = the kind as before)
        int before = e->life, after = totk_flinch_damage(e, dmg, hx, hz, kind);
        if (after < 0) {
            g_hits_refused++;
            if (g_pl_diag) PLOG("[plimit] HIT %s id %u refused by the world API (gone this update)", e->name, e->id);
            return;
        }
        e->life = after;
        pl_el_set(actor, after);
        g_hits_n++;
        sora_sfx_hit(atkp, 1.0f, epos);
        PLOG("[plimit] HIT %s %s id %u: life %d -> %d (damage %d) by Sora, atkp %d power %d (%s)", what, e->name, e->id, before, after, dmg, atkp, power, why);
        if (after == 0) {
            g_kills_n++;
            LOG("KILL %s id %u by Limit's %s (kills %u)", e->name, e->id, pl_def()->name, g_kills_n);
            kill_watch(e);
        }
        if (g_on_blade_hit) g_on_blade_hit(atkp);   // (LoK dg_hit)
        tl_on_hit(e, after);
        if (after == 0) on_kill_hit(e);
        float l = sqrtf(hx * hx + hz * hz), dir[3] = {l > 1e-4f ? hx / l : 0, 0, l > 1e-4f ? hz / l : 1};
        totk_on_hit(e->actor, e->id, dmg, dir, kind, atkp);
    } else {
        int mi = actor_idx - 1, before = e->life;
        dmg = party_dmg_cb(mi, actor, e->life, power, magic ? 1 : 0);
        party_hit_cb(mi, actor, dmg, f54, 0, at, NULL, atkp);
        pl_el_set(actor, e->life);
        if (g_pl_diag || e->life != before)
            PLOG("[plimit] HIT %s %s id %u: life %d -> %d (damage %d) by %s, atkp %d power %d%s", what, e->name, e->id, before, e->life, dmg,
                 PARTY[mi].name, atkp, power, magic ? " (Mag)" : "");
    }
    const char *sp = pl_def()->spark ? pl_def()->spark : ehit == 2 ? "lim_goofy_1" : "lim_goofy_0";
    if (!pl_def()->custom) pl_fx((!PLX.find || PLX.find(sp) >= 0) && !magic ? sp : ehit == 2 ? "hit_finish" : "hit", at, S.face, to_u, false);
    if (pl_def()->spark && g_ks_snd && PLM.t - PLM.spk_t >= 8.0f) {  // element 0 carries SE se999#108 (S139): at most every 8 frames
        int id = sora_sfx_id("ks_se999_108");
        PLM.spk_t = PLM.t;
        if (id >= 0) sora_sfx_play_at(id, 1.0f, at);
    }
    PLM.nhits++;
}

static void pl_hits(const float p[3], float to_u, const uint64_t *ea, float (*ep)[3], const int32_t *el, int ne, float kh) {
    const PlStage *st = pl_stage();
    for (int j = 0; j < st->nhit && j < 2; j++) {
        const PlHit *h = &st->hit[j];
        for (int k = 0; k < PLM.hs[j].n; k++) PLM.hs[j].since[k] += kh;
        if (PLM.tstep < h->a || PLM.tstep > h->b) continue;
        const float *a = h->actor == 0 ? p : PLM.mpos[h->actor - 1];
        for (int i = 0; i < ne; i++) {
            if (el[i] <= 0 || !plc_cyl(a, ep[i], h->r, h->h, to_u)) continue;
            int slot = -1;
            for (int k = 0; k < PLM.hs[j].n; k++) if (PLM.hs[j].actor[k] == ea[i]) slot = k;
            if (slot >= 0 && PLM.hs[j].since[slot] < h->every) continue;
            if (slot < 0 && PLM.hs[j].n < PL_MAXH) slot = PLM.hs[j].n++, PLM.hs[j].actor[slot] = ea[i];
            if (slot < 0) continue;
            PLM.hs[j].since[slot] = 0;
            pl_hit_one(h->actor, h->atkp, h->power, h->ehit, ea[i], el[i], ep[i], to_u, false, "window");
        }
    }
}

// ---- Comet: the volley and the Rain
static PlComet *pl_comet_new(void) {
    for (int i = 0; i < PL_COMETS; i++) if (!PLM.cm[i].on) { memset(&PLM.cm[i], 0, sizeof PLM.cm[i]); PLM.cm[i].fx = -1; return &PLM.cm[i]; }
    return NULL;
}
static void pl_volley(const float p[3], float to_u, const uint64_t *ea, float (*ep)[3], const int32_t *el, int ne) {
    int order[PL_MAXH], n = 0;
    float dist[PL_MAXH];
    for (int i = 0; i < ne && n < PL_MAXH; i++) {  // GUESS: radius 1000 cm
        float dx = ep[i][0] - p[0], dz = ep[i][2] - p[2], d = sqrtf(dx * dx + dz * dz) / to_u;
        if (el[i] > 0 && d <= 1000) order[n] = i, dist[n] = d, n++;
    }
    for (int a = 0; a < n; a++) for (int b = a + 1; b < n; b++) if (dist[b] < dist[a]) { float t = dist[a]; dist[a] = dist[b]; dist[b] = t; int o = order[a]; order[a] = order[b]; order[b] = o; }
    int m = n < 5 ? n : 5;
    for (int k = 0; k < 5; k++) PLM.th[k].on = false;
    for (int k = 0; k < m; k++) PLM.th[k] = (PlThread){true, ea[order[k]], 16.0f + 2.0f * (float)k, 0, 0, 0};
    PLOG("[plimit] Comet volley: %d target(s) (each 3 comets, atkp 664 Power 25 / 50 / 50)%s", m, m ? "" : ", none in range: 3 scattered comets (look only)");
    if (!m) {
        for (int k = 0; k < 3; k++) {
            PlComet *c = pl_comet_new();
            if (!c) break;
            float ang = S.face + pl_randf(-0.8f, 0.8f), r = (400 + pl_randf(-100, 100)) * to_u;
            c->on = true, c->t_hit = 6 + 20.0f * (float)k, c->struck = true, c->sub = k;
            c->pos[0] = p[0] + sinf(ang) * r, c->pos[1] = p[1], c->pos[2] = p[2] + cosf(ang) * r;
            c->fxed = false;
        }
    }
}
static void pl_rain_start(void) {
    PLM.rain = true, PLM.rain_k = 0, PLM.rain_t = 0, PLM.rain_side = pl_rand(2) ? 1 : -1;
    PLM.rain_ang = S.face - (float)PLM.rain_side * 2.094395f, PLM.rain_rad = 250.0f;
    PLOG("[plimit] Comet Rain: 31 blasts, atkp 665 Power 100, one every 6 frames, from %.0f cm out, side %d (GUESS: the ring)", PLM.rain_rad, PLM.rain_side);
}
// (LoK s135) the Comet rocket: GUESS, synthesized (the KH2 data has no flying rocket); lprocket 0 = off
#define PL_RFLIGHT 16.0f
static bool g_pl_rsaid;
static void pl_rocket_end(PlThread *t) {
    if (t->rk) { pl_fx_free(t->rk - 1, t->rg); t->rk = 0; }
}
static void pl_rocket(PlThread *t, const float p[3], const float tgt[3], float to_u) {
    (void)p;
    if (t->delay > PL_RFLIGHT || t->delay <= 0) return;
    float u = 1.0f - t->delay / PL_RFLIGHT;
    u = u * u * (3.0f - 2.0f * u) * 0.5f + u * 0.5f;
    float a[3] = {PLM.mpos[0][0], PLM.mpos[0][1] + 60 * to_u, PLM.mpos[0][2]};
    float b[3] = {tgt[0], tgt[1] + 143 * to_u, tgt[2]};
    float q[3] = {a[0] + (b[0] - a[0]) * u, a[1] + (b[1] - a[1]) * u + sinf(u * 3.14159f) * 80 * to_u, a[2] + (b[2] - a[2]) * u};
    if (!t->rk) {
        int h = pl_fx_p("lim_donald_1", q, 0, to_u, false, true);
        if (h < 0) return;
        t->rk = h + 1, t->rg = pl_gen(h);
        if (!g_pl_rsaid) {
            g_pl_rsaid = true;
            PLOG("[plimit] Comet rocket: lim_donald_1 flown staff -> 143 cm above each target over %.0f frames before its burst (slot %d; GUESS, the KH2 data has no rocket; LPROCKET 0 = off)", PL_RFLIGHT, h);
        }
        return;
    }
    if (fx_mine_(t->rk - 1, t->rg) && dv_fx_alive(t->rk - 1)) dv_fx_move(t->rk - 1, q, 0);
}
static void pl_comets(const float p[3], float to_u, const uint64_t *ea, float (*ep)[3], const int32_t *el, int ne, float kh) {
    for (int k = 0; k < 5; k++) {
        PlThread *t = &PLM.th[k];
        if (!t->on) continue;
        int ti = -1;
        for (int i = 0; i < ne; i++) if (ea[i] == t->target && el[i] > 0) ti = i;
        if (ti < 0) { pl_rocket_end(t); t->on = false; continue; }
        t->delay -= kh;
        if (g_pl_rocket) pl_rocket(t, p, ep[ti], to_u);
        if (t->delay > 0) continue;
        pl_rocket_end(t);
        PlComet *c = pl_comet_new();
        if (!c) continue;
        c->on = true, c->t_hit = 6, c->target = t->target, c->sub = t->n;
        memcpy(c->pos, ep[ti], sizeof c->pos);
        static const char *const CN[3] = {"lim_donald_2", "lim_donald_3", "lim_donald_4"};
        c->fx = pl_fx_p(CN[pl_rand(3)], c->pos, 0, to_u, false, true), c->fxed = true;
        t->n++, t->delay = 20;
        if (t->n >= 3) t->on = false;
    }
    if (PLM.rain && PLM.rain_k < 31) {
        PLM.rain_t -= kh;
        for (int j = 0; g_pl_rocket && j < 4; j++) {
            int b = PLM.rain_k + j;
            float rem = PLM.rain_t + 6.0f * (float)j;
            if (b >= 31 || rem <= 0 || rem > PL_RFLIGHT) continue;
            PlThread *t = NULL, *fr = NULL;
            for (int i = 0; i < 4; i++) {
                if (PLM.rr[i].on && PLM.rr[i].n == b) t = &PLM.rr[i];
                else if (!PLM.rr[i].on && !fr) fr = &PLM.rr[i];
            }
            if (!t && fr) t = fr, *t = (PlThread){true, 0, 0, b, 0, 0};
            if (!t) continue;
            t->delay = rem;
            float a = PLM.rain_ang + (float)PLM.rain_side * 0.628319f * (float)j, r = (PLM.rain_rad + 10.0f * (float)j) * to_u;
            float tg[3] = {p[0] + sinf(a) * r, p[1], p[2] + cosf(a) * r};
            pl_rocket(t, p, tg, to_u);
        }
        while (PLM.rain_t <= 0 && PLM.rain_k < 31) {
            for (int i = 0; i < 4; i++) if (PLM.rr[i].on && PLM.rr[i].n == PLM.rain_k) pl_rocket_end(&PLM.rr[i]), PLM.rr[i].on = false;
            PlComet *c = pl_comet_new();
            if (!c) break;
            c->on = true, c->blast = true, c->t_hit = 6, c->sub = 0;
            c->pos[0] = p[0] + sinf(PLM.rain_ang) * PLM.rain_rad * to_u, c->pos[1] = p[1], c->pos[2] = p[2] + cosf(PLM.rain_ang) * PLM.rain_rad * to_u;
            static const char *const CR[4] = {"lim_donald_2", "lim_donald_3", "lim_donald_4", "lim_donald_5"};
            c->fx = pl_fx_p(CR[pl_rand(4)], c->pos, 0, to_u, false, true), c->fxed = true;
            PLM.rain_ang += (float)PLM.rain_side * 0.628319f, PLM.rain_rad += 10, PLM.rain_k++, PLM.rain_t += 6;
        }
        if (PLM.rain_k >= 31) PLM.rain = false;
    }
    for (int i = 0; i < PL_COMETS; i++) {
        PlComet *c = &PLM.cm[i];
        if (!c->on) continue;
        if (!c->fxed && c->t_hit <= 6) c->fxed = true, c->fx = pl_fx_p("lim_donald_2", c->pos, 0, to_u, false, true);
        if ((c->t_hit -= kh) > 0) continue;
        if (c->blast) {  // L3473: atkp 665, radius 300, height 200, Power 100
            for (int e = 0; e < ne; e++)
                if (el[e] > 0 && plc_cyl(c->pos, ep[e], 300, 200, to_u) && ep[e][1] >= c->pos[1] - 0.5f - 50 * to_u)
                    pl_hit_one(1, 665, 100, 1, ea[e], el[e], ep[e], to_u, true, "Comet Rain blast");
        } else if (!c->struck) {  // L1426: atkp 664 on the target
            for (int e = 0; e < ne; e++)
                if (ea[e] == c->target && el[e] > 0) pl_hit_one(1, 664, c->sub == 0 ? 25 : 50, 1, ea[e], el[e], ep[e], to_u, true, "Comet");
        }
        c->on = false;
    }
}
static bool pl_comets_busy(void) {
    if (PLM.rain) return true;
    for (int k = 0; k < 5; k++) if (PLM.th[k].on) return true;
    for (int i = 0; i < PL_COMETS; i++) if (PLM.cm[i].on) return true;
    return false;
}

// ---- (LoK s149) Knocksmash: Goofy's thrown shields, his solo dive, the stage sounds
#define KS_SEARCH_R 1000.0f
#define KS_DUO_SEARCH_R 2000.0f
#define KS_SH_SPD 18.0f
#define KS_SH_RET 14.0f
#define KS_SH_R 60.0f
#define KS_NOTGT_DIST 400.0f
#define KS_DUO_R_A 60.0f
#define KS_DUO_R_B 80.0f
#define KS_DUO_SPD_A 6.0f
#define KS_DUO_SPD_B 10.0f
#define KS_DUO_ARC 0.5236f
#define KS_DUO_LINGER 8.0f
#define KS_DIVE_V0 90.0f
#define KS_DIVE_V1 70.0f
#define KS_DIVE_T0 0.2618f
#define KS_DIVE_TD 0.0349f
#define KS_DIVE_TM 0.7854f
#define KS_DIVE_NEAR 200.0f
#define KS_DIVE_TAIL 2.857f
#define KS_DIVE_NOTGT 30.0f
static bool g_ks_said_pull, g_ks_said_snd[16];

static PlShield *pl_sh_new(void) {
    for (int i = 0; i < PL_SHIELDS; i++) if (!PLM.sh[i].on) { memset(&PLM.sh[i], 0, sizeof PLM.sh[i]); PLM.sh[i].fx = -1; return &PLM.sh[i]; }
    return NULL;
}
static void pl_sh_off(PlShield *s) {
    if (s->fx >= 0) pl_fx_free(s->fx, s->fxg);
    s->fx = -1, s->on = false;
}
static bool pl_sh_busy(void) {
    for (int i = 0; i < PL_SHIELDS; i++) if (PLM.sh[i].on) return true;
    return false;
}
static void pl_goofy_chest(float to_u, float out[3]) { out[0] = PLM.mpos[1][0], out[1] = PLM.mpos[1][1] + 100 * to_u, out[2] = PLM.mpos[1][2]; }
static int pl_ks_target(const float p[3], float to_u, const uint64_t *ea, float (*ep)[3], const int32_t *el, int ne, float r_cm, bool cone) {
    int best = -1;
    float bd = 0;
    for (int i = 0; i < ne; i++) {
        if (el[i] <= 0) continue;
        if (g_tl.actor && ea[i] == g_tl.actor) return i;
        float dx = ep[i][0] - p[0], dz = ep[i][2] - p[2], d = sqrtf(dx * dx + dz * dz) / to_u;
        if (d > r_cm) continue;
        if (cone && dx * sinf(S.face) + dz * cosf(S.face) < 0) continue;
        if (best < 0 || d < bd) best = i, bd = d;
    }
    return best;
}
static void pl_sh_throw(int kind, const float p[3], float to_u, const uint64_t *ea, float (*ep)[3], const int32_t *el, int ne) {
    if (!g_ks_shield) { PLOG("[plimit] Knocksmash: shield throw skipped (LPKSSHIELD 0)"); return; }
    PlShield *s = pl_sh_new();
    if (!s) { PLOG("[plimit] Knocksmash: shield pool full, throw skipped"); return; }
    int ti = pl_ks_target(p, to_u, ea, ep, el, ne, kind ? KS_DUO_SEARCH_R : KS_SEARCH_R, kind != 0);
    s->on = true, s->kind = kind, s->phase = 0;
    pl_goofy_chest(to_u, s->start);
    memcpy(s->pos, s->start, sizeof s->pos);
    if (kind == 0) s->atkp = 711, s->power = 100, s->r = KS_SH_R, s->every = 0, s->spd = KS_SH_SPD;
    else if (kind == 1) s->atkp = 769, s->power = 25, s->r = KS_DUO_R_A, s->every = 10, s->spd = KS_DUO_SPD_A, s->side = 1;
    else s->atkp = 768, s->power = 25, s->r = KS_DUO_R_B, s->every = 10, s->spd = KS_DUO_SPD_B, s->side = -1;
    if (ti >= 0) {
        s->tok = true, s->target = ea[ti];
        memcpy(s->tpos, ep[ti], sizeof s->tpos), s->tpos[1] += 0.9f;
        float dx = s->tpos[0] - s->pos[0], dy = s->tpos[1] - s->pos[1], dz = s->tpos[2] - s->pos[2];
        s->D = sqrtf(dx * dx + dy * dy + dz * dz) / to_u;
        if (s->D < 30) s->D = 30;
    } else {
        s->fdir[0] = sinf(S.face), s->fdir[2] = cosf(S.face);
        s->D = KS_NOTGT_DIST;
    }
    if (g_ks_fx) {
        static const char *const FN[3] = {"lim_goofy2_2", "lim_goofy2_3", "lim_goofy2_4"};
        s->fx = pl_fx_p(FN[kind], s->pos, S.face, to_u, false, true);
        if (s->fx >= 0) s->fxg = pl_gen(s->fx);
    }
    if (kind && g_ks_snd) {
        int id = sora_sfx_id(kind == 1 ? "ks_se999_109" : "ks_se999_110");
        if (id >= 0) sora_sfx_play_at(id, 1.0f, s->pos);
    }
    if (kind == 1 && !g_ks_said_pull)
        g_ks_said_pull = true, PLOG("[plimit] Knocksmash: Duo Raid's pull ring (atkp 760, Power 0, r 150) is skipped: no pull / hold (GUESS, LoK)");
    PLOG("[plimit] Knocksmash: shield %d thrown (atkp %d, %s, D %.0f cm)", kind, s->atkp, s->tok ? "target" : "no target: straight", s->D);
}
static void pl_sh_hit(PlShield *s, float to_u, const uint64_t *ea, float (*ep)[3], const int32_t *el, int ne) {
    for (int i = 0; i < ne; i++) {
        if (el[i] <= 0 || !plc_cyl(s->pos, ep[i], s->r, 150, to_u)) continue;
        int slot = -1;
        for (int k = 0; k < s->nhs; k++) if (s->hs[k].a == ea[i]) slot = k;
        if (slot >= 0 && (s->every <= 0 || s->hs[slot].since < s->every)) continue;
        if (slot < 0 && s->nhs < 12) slot = s->nhs++, s->hs[slot].a = ea[i];
        if (slot < 0) continue;
        s->hs[slot].since = 0;
        pl_hit_one(2, s->atkp, s->power, 1, ea[i], el[i], ep[i], to_u, false, "Knocksmash shield");
        if (s->kind == 0) s->hit1 = true;
    }
}
static void pl_sh_tick(const float p[3], float to_u, const uint64_t *ea, float (*ep)[3], const int32_t *el, int ne, float kh) {
    (void)p;
    for (int n = 0; n < PL_SHIELDS; n++) {
        PlShield *s = &PLM.sh[n];
        if (!s->on) continue;
        s->age += kh;
        for (int k = 0; k < s->nhs; k++) s->hs[k].since += kh;
        int ti = -1;
        for (int i = 0; i < ne; i++) if (s->tok && ea[i] == s->target && el[i] > 0) ti = i;
        if (s->tok && ti >= 0) memcpy(s->tpos, ep[ti], sizeof s->tpos), s->tpos[1] += 0.9f;
        float goal[3];
        pl_goofy_chest(to_u, goal);
        if (s->phase == 0) {
            if (s->tok && ti < 0) s->phase = 1;
            else if (s->kind == 0) {
                if (s->tok) {
                    float dx = s->tpos[0] - s->pos[0], dy = s->tpos[1] - s->pos[1], dz = s->tpos[2] - s->pos[2], d = sqrtf(dx * dx + dy * dy + dz * dz), st = s->spd * kh * to_u;
                    if (d > st) s->pos[0] += dx / d * st, s->pos[1] += dy / d * st, s->pos[2] += dz / d * st;
                    else memcpy(s->pos, s->tpos, sizeof s->pos);
                } else {
                    float st = s->spd * kh;
                    s->pos[0] += s->fdir[0] * st * to_u, s->pos[2] += s->fdir[2] * st * to_u, s->travel += st;
                    if (s->travel >= s->D) s->phase = 1;
                }
                pl_sh_hit(s, to_u, ea, ep, el, ne);
                if (s->hit1) s->phase = 1;
            } else {
                s->u += s->spd * kh / s->D;
                float uu = s->u > 1 ? 1 : s->u;
                if (s->tok) {
                    float dx = s->tpos[0] - s->start[0], dz = s->tpos[2] - s->start[2], hl = sqrtf(dx * dx + dz * dz);
                    float px = hl > 1e-4f ? dz / hl : 0, pz = hl > 1e-4f ? -dx / hl : 0;
                    float bow = s->side * sinf(3.14159265f * uu) * s->D * tanf(KS_DUO_ARC) / 3.14159265f * to_u;
                    for (int c = 0; c < 3; c++) s->pos[c] = s->start[c] + (s->tpos[c] - s->start[c]) * uu;
                    s->pos[0] += px * bow, s->pos[2] += pz * bow;
                    if (s->u >= 1 && (s->linger += kh) >= KS_DUO_LINGER) s->phase = 1;
                } else {
                    s->pos[0] = s->start[0] + s->fdir[0] * uu * s->D * to_u, s->pos[2] = s->start[2] + s->fdir[2] * uu * s->D * to_u;
                    if (s->u >= 1) s->phase = 1;
                }
                pl_sh_hit(s, to_u, ea, ep, el, ne);
            }
            if (s->age > 150) s->phase = 1;
        }
        if (s->phase == 1) {
            float dx = goal[0] - s->pos[0], dy = goal[1] - s->pos[1], dz = goal[2] - s->pos[2], d = sqrtf(dx * dx + dy * dy + dz * dz), st = KS_SH_RET * kh * to_u;
            if (d > st) s->pos[0] += dx / d * st, s->pos[1] += dy / d * st, s->pos[2] += dz / d * st;
            if (s->kind) pl_sh_hit(s, to_u, ea, ep, el, ne);
            if (d <= st || d < 40 * to_u || s->age > 320) {
                if (g_ks_fx) pl_fx_p(s->kind ? "lim_goofy2_15" : "lim_goofy2_13", goal, PLM.mface[1], to_u, false, false);
                PLOG("[plimit] Knocksmash: shield %d caught after %.0f frames", s->kind, s->age);
                pl_sh_off(s);
                continue;
            }
        }
        if (s->fx >= 0) {
            if (fx_mine_(s->fx, s->fxg) && dv_fx_alive(s->fx)) dv_fx_move(s->fx, s->pos, S.face);
            else s->fx = -1;
        }
    }
}
static void pl_dive_start(const float p[3], float to_u, const uint64_t *ea, float (*ep)[3], const int32_t *el, int ne) {
    memset(&PLM.dv, 0, sizeof PLM.dv);
    PLM.dv.on = true;
    int ti = pl_ks_target(p, to_u, ea, ep, el, ne, 2500.0f, false);
    if (ti >= 0) {
        PLM.dv.target = ea[ti];
        PLM.dv.dir[0] = sinf(S.face), PLM.dv.dir[2] = cosf(S.face);
    } else {
        float dx = PLM.mpos[1][0] - p[0], dz = PLM.mpos[1][2] - p[2], l = sqrtf(dx * dx + dz * dz), a = 80.0f * 3.14159265f / 180.0f;
        if (l < 1e-4f) dx = sinf(S.face), dz = cosf(S.face), l = 1;
        dx /= l, dz /= l;
        PLM.dv.dir[0] = dx * cosf(a) + dz * sinf(a), PLM.dv.dir[2] = -dx * sinf(a) + dz * cosf(a);
        PLM.dv.notgt = true;
    }
    PLOG("[plimit] Knocksmash: Goofy's dive starts (%s; speed %.0f -> %.0f, turn %.4f +%.4f/frame up to %.4f)", ti >= 0 ? "homing" : "no target: 80 deg heading", KS_DIVE_V0, KS_DIVE_V1, KS_DIVE_T0, KS_DIVE_TD, KS_DIVE_TM);
}
static void pl_dive_tick(float to_u, const uint64_t *ea, float (*ep)[3], const int32_t *el, int ne, float kh) {
    if (!PLM.dv.on) return;
    PLM.dv.age += kh;
    float v = KS_DIVE_V0 - 0.1f * PLM.dv.age;
    if (v < KS_DIVE_V1) v = KS_DIVE_V1;
    float turn = KS_DIVE_T0 + (PLM.dv.age > 2 ? KS_DIVE_TD * (PLM.dv.age - 2) : 0);
    if (turn > KS_DIVE_TM) turn = KS_DIVE_TM;
    turn *= kh;
    int ti = -1;
    for (int i = 0; i < ne; i++) if (PLM.dv.target && ea[i] == PLM.dv.target && el[i] > 0) ti = i;
    if (!PLM.dv.notgt && ti < 0) { PLM.dv.on = false, PLM.tstep = pl_stage()->len; return; }
    if (ti >= 0) {
        float a[3] = {ep[ti][0], ep[ti][1] + (PLM.dv.near_ ? 0.9f : 0.4f), ep[ti][2]};
        float d[3] = {a[0] - PLM.mpos[1][0], a[1] - PLM.mpos[1][1], a[2] - PLM.mpos[1][2]};
        float l = sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
        if (l > 1e-5f) {
            for (int c = 0; c < 3; c++) d[c] /= l;
            float cs = PLM.dv.dir[0] * d[0] + PLM.dv.dir[1] * d[1] + PLM.dv.dir[2] * d[2];
            cs = cs > 1 ? 1 : cs < -1 ? -1 : cs;
            float ang = acosf(cs), t = ang <= turn ? 1.0f : turn / ang;
            float n[3] = {PLM.dv.dir[0] + (d[0] - PLM.dv.dir[0]) * t, PLM.dv.dir[1] + (d[1] - PLM.dv.dir[1]) * t, PLM.dv.dir[2] + (d[2] - PLM.dv.dir[2]) * t};
            float nl = sqrtf(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]);
            if (nl > 1e-5f) for (int c = 0; c < 3; c++) PLM.dv.dir[c] = n[c] / nl;
        }
        if (!PLM.dv.near_ && l <= KS_DIVE_NEAR * to_u) PLM.dv.near_ = true, PLOG("[plimit] Knocksmash: dive within %.0f cm of the target", KS_DIVE_NEAR);
    }
    if (PLM.dv.near_ && (PLM.dv.near_t += kh) > KS_DIVE_TAIL) {
        PLM.dv.on = false, PLM.tstep = pl_stage()->len;
        PLOG("[plimit] Knocksmash: dive ends on the target (-> landing)");
        return;
    }
    if (PLM.dv.notgt && PLM.dv.age > KS_DIVE_NOTGT) {
        PLM.dv.on = false, PLM.tstep = pl_stage()->len;
        PLOG("[plimit] Knocksmash: dive ends (no target, GUESS)");
        return;
    }
    float st = v * kh * to_u;
    for (int c = 0; c < 3; c++) PLM.mpos[1][c] += PLM.dv.dir[c] * st;
    PLM.mface[1] = atan2f(PLM.dv.dir[0], PLM.dv.dir[2]);
}
// a member's voice (LoK psfx_voice) through g_pl_pvoice (s322: partysfx); a driver without the hook: one log line, then nothing
static void pl_member_voice(int member, int vtbl, const float at[3]) {
    if (g_pl_pvoice) { g_pl_pvoice(member, vtbl, at); return; }
    if (!PLX.voice_said) PLX.voice_said = true, PLOG("[plimit] %s voice vtbl %d skipped: the party voices are not in Tears yet (job partysfx; LoK psfx_voice)", member ? "Goofy's" : "Donald's", vtbl);
}
static void pl_snd_tick(const float p[3]) {
    const PlStage *st = pl_stage();
    for (int i = 0; i < st->nsnd && i < 8; i++) {
        const PlSnd *s = &st->snd[i];
        if ((PLM.sndone >> i & 1) || PLM.tstep < s->at) continue;
        PLM.sndone |= 1u << i;
        if ((s->first_only && PLM.plays > 1) || !g_ks_snd) continue;
        const float *at = s->actor ? PLM.mpos[s->actor - 1] : p;
        if (s->kind == PSN_SORA_VOICE) {
            static bool said;
            if (sora_sfx_voice(s->vtbl) < 0 && !said) said = true, PLOG("[plimit] Sora voice vtbl %d gave no sound (row missing in sfx.bin, or a line is still playing)", s->vtbl);
        } else if (s->kind == PSN_GOOFY_VOICE) pl_member_voice(1, s->vtbl, at);
        else if (s->name) {
            int id = sora_sfx_id(s->name);
            if (id < 0) {
                if (!g_ks_said_snd[i]) g_ks_said_snd[i] = true, PLOG("[plimit] sound %s not in sfx.bin (the bake's ks_se* set missing?): skipped", s->name);
            } else sora_sfx_play_at(id, 1.0f, at);
        }
        if (g_pl_diag) PLOG("[plimit] snd %d (kind %d vtbl %d %s) at stage frame %.0f", i, s->kind, s->vtbl, s->name ? s->name : "-", PLM.tstep);
    }
}

// ---- (LoK s150) Duck Flare state (the flow is below pl_play_step)
static int g_df_fxs = 100;
static int g_df_fan = 1, g_df_hover = 1, g_df_rocket = 1, g_df_mega = 1, g_df_snd = 1, g_df_fx = 1, g_df_e5 = 0, g_df_time = 300, g_df_kb = 1;
static int g_df_hand[3] = {-25, 75, 20};  // GUESS: Donald's feet on Sora's right hand: cm left (negative = right) / up / forward
#define DF_N 48
#define DF_HOVER_MAX 16
#define DF_EN_R 50.0f
#define DF_RAD(d) ((d) * 0.017453293f)
enum { DFK_HOVER, DFK_FAN, DFK_ROCKET, DFK_BOMB };
enum { DFS_FREE, DFS_HOVER, DFS_APPEAR, DFS_FLY, DFS_FADE };
typedef struct {
    uint8_t st, kind, mode, leg;
    bool near_, tok, arrived;
    int fx, atkp, power;
    uint32_t fxg;
    float pos[3], dir[3], v, vmax, vacc, r, age, t, life, hoff, leash[2], h[2], leg_t, ldur;
    uint64_t target;
} DfFl;
static struct {
    DfFl fl[DF_N];
    bool live, attached, kb_hidden, timed, mega, fan_pending, bb_on, bb_pend;
    int rockets, nmode, nbomb, aura, offer;
    uint32_t aurag;
    float spawn_acc, offer_age, floor_y, base[3], pp[3], dface, endwait, bb_t, bb_acc, bb_c[3], se_t[6];
    struct { bool on; float acc; } rk;
} DF;
static bool g_df_said_se[6];
static const char *const DF_FXN[6] = {"lim_donald2_0", "lim_donald2_1", "lim_donald2_2", "lim_donald2_3", "lim_donald2_4", "lim_donald2_5"};
static const char *const DF_SEN[6] = {"df_se999_125", "df_se999_126", "df_se999_127", "df_se999_128", "df_se999_129", "df_se999_130"};

// ---- start / end
static void pl_df_cleanup(void);
static void pl_hud_clear(void);
static void pl_cleanup(void) {
    for (int i = 0; i < PLM.nfx; i++) pl_fx_free(PLM.fxh[i], PLM.fxg[i]);
    PLM.nfx = 0;
    for (int i = 0; i < PL_COMETS; i++) PLM.cm[i].on = false;
    for (int k = 0; k < 5; k++) pl_rocket_end(&PLM.th[k]), PLM.th[k].on = false;
    for (int k = 0; k < 4; k++) pl_rocket_end(&PLM.rr[k]), PLM.rr[k].on = false;
    PLM.rain = false;
    for (int i = 0; i < PL_SHIELDS; i++) if (PLM.sh[i].on) pl_sh_off(&PLM.sh[i]);
    PLM.dv.on = false;
    pl_df_cleanup();
}
static void pl_end(const char *why) {
    if (!PLM.on) return;
    const PlDef *d = pl_def();
    PLOG("[plimit] %s ended at step %d/%d (%s): %d hits, %.0f frames; members back beside Sora", d->name, PLM.step + 1, d->nstep, why, PLM.nhits, PLM.t);
    pl_cleanup();
    for (int i = 0; i < 2; i++) {
        if (!PLM.held[i]) continue;
        PLM.held[i] = false, g_plim_hold[i] = false;
        P.m[i].placed = false, P.m[i].blend = -1, P.m[i].act = PACT_NONE;  // party_core_tick places him beside Sora
        if (g_party_id[i] > 0 && PD.off) PD.off(g_party_id[i]);
    }
    PLM.on = false, PLM.prompt = false;
    PLX.ends++;
    pl_hud_clear();
    // (LoK: S.special = SP_NONE, S.motion = -1; Tears: the special ends as a swing's end on the ground does, attack_end)
    if (A.special == SP_LIMIT && !LM.on) A.special = SP_NONE, A.after = true;
}
static void pl_cancel(const char *why) {
    if (PLM.on) pl_end(why);
    PLM.req = -1;
}

static bool pl_shown(int k) { return k >= 0 && k < PL_NLIM && pchar_limit_ok(g_pchar, PL_LIMS[k].member); }
static int pl_vis(int rows[PL_NLIM]) {
    bool sh[PL_NLIM];
    for (int k = 0; k < PL_NLIM; k++) sh[k] = pl_shown(k);
    return plc_vis(sh, rows);
}
static bool pl_guest(void) { return MK.body; }   // (LoK IN_GUEST: Roxas / Mickey; Tears: Mickey's body)
static const char *pl_sora_busy(void) {   // (LoK: S.act != ACT_IDLE || S.takeoff > 0 || S.air_frames || (S.special && S.special != SP_ATTACK))
    bool air = S.ph != PH_GROUND || (g_move_on && MV.drove && (MV.act != MV_IDLE || MV.takeoff > 0 || MV.air_frames));
    return air ? "Sora is in the air" : S.hold ? "Sora holds a pose" : hurt_owns() ? "Sora is hurt (a hit reaction)" : roll_owns() ? "Sora rolls"
         : guard_owns() ? "Sora guards" : A.special && A.special != SP_ATTACK ? "Sora is busy (a special)" : NULL;
}
static const char *pl_gate(int k) {
    const PlDef *d = &PL_LIMS[k];
    int mi = d->member;
    static char msg[64];
    if (!g_plimit) return "TOTK_SORA_PLIMIT 0";
    if (!pl_shown(k)) return mi ? "Goofy is not in the party (a stand-in has his place)" : "Donald is not in the party (a stand-in has his place)";
    if (d->spark && !g_ks_on) return "TOTK_SORA_LPKS 0";
    if (d->custom && !g_df_on) return "TOTK_SORA_LPDF 0";
    if (PLM.on) return "a Limit is running";
    if (pl_guest() || fm_in_form()) return "not in base Sora";
    if (!P.on || g_party_id[mi] <= 0 || !PD.pose || !PD.slot_pose) return "the member is not drawn";
    if (g_pslot_off[mi]) return "the member is off (Debug Menu Party row None)";
    if (g_party_absorbed[mi]) return "the member is absorbed by a Drive Form";
    if (P.m[mi].hp <= 0 || P.m[mi].kd != KD_NONE) return "the member is down";
    if (mp_charging() || MP.mp <= 0) return "MP Charge";
    const char *busy = pl_sora_busy();
    if (busy) return busy;
    for (int s = 0; s < d->nst; s++)
        for (int a = 0; a < PL_ACT; a++) {
            int slot = d->st[s].slot[a];
            if (!slot) continue;
            bool ok;
            if (a == 0) {
                static float buf[POSE_BUF_BONES * 12];
                ok = mot_of(slot / 4) && sora_draw_slot_pose(slot, 0, buf);
            } else {
                static float buf[PARTY_MAX_BONES * 12];
                ok = pmot_find(a - 1, slot) && PD.slot_pose(g_party_id[a - 1], slot, 0, buf);
            }
            if (!ok) {
                if (k < 8 && !g_plim_said_slot[k])
                    g_plim_said_slot[k] = true, PLOG("[plimit] %s refused: %s motion slot %d is not in the bakes", d->name, a == 0 ? "Sora's" : PARTY[a - 1].name, slot);
                snprintf(msg, sizeof msg, "motion slot %d missing", slot);
                return msg;
            }
        }
    return NULL;
}
static unsigned (*g_pl_grey)(void);   // (s328 lwtears2, sora_totk_cmdlock.h: KH2's command group 1 locked; NULL = never, as before)
static int pl_state(int k) { return k >= 0 && k < PL_NLIM && !pl_gate(k) && !(g_pl_grey && g_pl_grey()) ? 0 : 5; }

static void pl_play_step(const Target *tg, int ntg, const float p[3], float to_u) {
    const PlDef *d = pl_def();
    const PlStage *st = pl_stage();
    PLM.tstep = 0, PLM.tp = 0, PLM.plays++;
    memset(PLM.hs, 0, sizeof PLM.hs);
    for (int a = 0; a < PL_ACT; a++) PLM.slot[a] = st->slot[a], PLM.clk[a] = 0;
    g_pl_rsaid = false;
    PLM.gen_done = false, PLM.fxdone = 0, PLM.sndone = 0, PLM.sv = 10.0f, PLM.steered = 0;
    PLM.dv.on = false;
    if (d->sora_motion && st->slot[0]) {
        const Target *t = g_tl.actor ? target_of(tg, ntg, g_tl.actor) : NULL;
        if (!t) t = target_auto(tg, ntg, S.face, 1000);
        if (t && t->hd > 1) S.face = atan2f(t->d[0], t->d[1]), PLM.pdir[0] = t->d[0] / t->hd, PLM.pdir[1] = t->d[1] / t->hd;
        else PLM.pdir[0] = sinf(S.face), PLM.pdir[1] = cosf(S.face);
        PLM.pv = st->push_k > 0 && t ? fminf(st->push_k * t->hd, st->push_v) : (st->push_k > 0 ? 0.0f : st->push_v);
        // (LoK play(id), S.special = SP_LIMIT; Tears: lm_play_step's cut + the facing kept by the target code, as lm's)
        const Mot *m = mot_of(st->slot[0] / 4);
        if (m) {
            S.motion = st->slot[0] / 4, S.clock = 0, S.mot = m, S.hold = false, g_gblend = -1;
            A.special = SP_LIMIT, A.air = false, A.after = false, A.swing++, A.win_said = 0;
            A.d74 = A.d75 = 0;
            g_tf.own = true, g_tf.face = S.face;
            sfx_motion(-1, 0);
        }
    }
    if (d->sora_motion && st->sora_free) {
        if (A.special == SP_LIMIT && !LM.on) A.special = SP_NONE, A.after = true;
        PLOG("[plimit] %s: Sora is free for this stage (special %d)", d->name, (int)A.special);
    }
    PLOG("[plimit] %s step %d/%d: stage %d, slots %d/%d/%d, %.0f frames%s, prompt \"%s\"", d->name, PLM.step + 1, d->nstep, pl_step()->stage, st->slot[0], st->slot[1], st->slot[2],
         st->len, st->loop ? " (loops)" : "", pl_step()->prompt ? pl_cmd_name(pl_step()->prompt) : "-");
    (void)p, (void)to_u;
}

// ---- (LoK s150) Duck Flare's flow
static void df_sefx(int i, const float at[3]) {
    if (!g_df_snd || i < 0 || i > 5 || PLM.t - DF.se_t[i] < 3.0f) return;
    int id = sora_sfx_id(DF_SEN[i]);
    if (id < 0) {
        if (!g_df_said_se[i]) g_df_said_se[i] = true, PLOG("[plimit] sound %s not in sfx.bin (the bake's df_se* set missing?): skipped", DF_SEN[i]);
        return;
    }
    DF.se_t[i] = PLM.t;
    sora_sfx_play_at(id, 1.0f, at);
}
// (LoK df_kb: Sora's Keyblade hidden while Donald rides; Tears: sora_totk.c hides it after its own weapon line, pl_kb_hidden)
static void df_kb(bool hidden) {
    if (hidden == DF.kb_hidden) return;
    if (hidden && !g_df_kb) return;
    DF.kb_hidden = hidden;
}
static bool pl_kb_hidden(void) { return PLM.on && DF.live && DF.kb_hidden; }
static void df_fx_kill(DfFl *f, float fade) {
    if (f->fx >= 0 && fx_mine_(f->fx, f->fxg) && dv_fx_alive(f->fx)) {
        if (fade > 0) dv_fx_fadeout(f->fx, fade); else dv_fx_kill(f->fx);
    }
    f->fx = -1;
}
static void df_fx_start(DfFl *f, int el, float to_u) {
    df_fx_kill(f, 0);
    if (!g_df_fx) return;
    int h = pl_fx_p(DF_FXN[el], f->pos, df_yaw(f->dir), to_u * (float)g_df_fxs * 0.01f, false, true);
    if (h >= 0) f->fx = h, f->fxg = pl_gen(h);
    df_sefx(el, f->pos);
}
static void df_off(DfFl *f) { df_fx_kill(f, 0); f->st = DFS_FREE; }
static DfFl *df_new(void) {
    for (int i = 0; i < DF_N; i++) if (DF.fl[i].st == DFS_FREE) { memset(&DF.fl[i], 0, sizeof DF.fl[i]); DF.fl[i].fx = -1; return &DF.fl[i]; }
    return NULL;
}
static int df_count(int kind, int st) {
    int n = 0;
    for (int i = 0; i < DF_N; i++) if (DF.fl[i].st == st && DF.fl[i].kind == kind) n++;
    return n;
}
static bool df_busy(void) {
    for (int i = 0; i < DF_N; i++) if (DF.fl[i].st != DFS_FREE) return true;
    return false;
}
static void df_fade_hovers(void) {
    for (int i = 0; i < DF_N; i++) {
        DfFl *f = &DF.fl[i];
        if (f->st != DFS_HOVER) continue;
        if (f->fx >= 0 && fx_mine_(f->fx, f->fxg) && dv_fx_alive(f->fx)) dv_fx_fadeout(f->fx, 8);
        f->st = DFS_FADE, f->t = 8;
    }
}
static int df_find(const uint64_t *ea, const int32_t *el, int ne, uint64_t actor) {
    for (int i = 0; i < ne; i++) if (actor && ea[i] == actor && el[i] > 0) return i;
    return -1;
}
static int df_search(const float c[3], float to_u, const float (*ep)[3], const int32_t *el, int ne, int out[20]) {
    int n = 0;
    for (int i = 0; i < ne && n < 20; i++) {
        if (el[i] <= 0) continue;
        float d[3] = {ep[i][0] - c[0], ep[i][1] - c[1], ep[i][2] - c[2]};
        if (df_len3(d) / to_u <= 1000.0f) out[n++] = i;
    }
    return n;
}
static int df_nearest(const float c[3], float to_u, float r_cm, const float (*ep)[3], const int32_t *el, int ne) {
    int b = -1;
    float bd = 0;
    for (int i = 0; i < ne; i++) {
        if (el[i] <= 0) continue;
        float d[3] = {ep[i][0] - c[0], ep[i][1] - c[1], ep[i][2] - c[2]}, l = df_len3(d) / to_u;
        if (l <= r_cm && (b < 0 || l < bd)) b = i, bd = l;
    }
    return b;
}
static bool df_hit(DfFl *f, float to_u, const uint64_t *ea, float (*ep)[3], const int32_t *el, int ne) {
    for (int i = 0; i < ne; i++) {
        if (el[i] <= 0) continue;
        float dx = ep[i][0] - f->pos[0], dz = ep[i][2] - f->pos[2], hr = (f->r + DF_EN_R) * to_u;
        if (dx * dx + dz * dz > hr * hr) continue;
        if (f->pos[1] < ep[i][1] - f->r * to_u || f->pos[1] > ep[i][1] + (180.0f + f->r) * to_u) continue;
        pl_hit_one(1, f->atkp, f->power, 1, ea[i], el[i], ep[i], to_u, true, "Duck Flare");
        if (g_df_e5) {
            pl_fx_p(DF_FXN[5], f->pos, 0, to_u, false, false);
            df_sefx(5, f->pos);
        }
        return true;
    }
    return false;
}
static void df_spawn_hover(const float p[3], float to_u) {
    DfFl *f = df_new();
    if (!f) return;
    float a = PLM.mface[0] + DF_RAD(pl_randf(-60, 60)), r = pl_randf(50, 150) * to_u;
    f->kind = DFK_HOVER, f->st = DFS_HOVER, f->mode = (uint8_t)(DF.nmode++ & 1);
    f->pos[0] = PLM.mpos[0][0] + sinf(a) * r, f->pos[1] = PLM.mpos[0][1] + 200.0f * to_u, f->pos[2] = PLM.mpos[0][2] + cosf(a) * r;
    f->hoff = pl_randf(50, 250);
    float aim[3] = {p[0], p[1] + f->hoff * to_u, p[2]};
    df_to(f->pos, aim, f->dir);
    if (df_len3(f->dir) < 0.5f) f->dir[1] = 1;
    f->v = 4, f->vmax = 8, f->vacc = 0.01f;
    df_fx_start(f, f->mode ? 2 : 0, to_u);
    if (g_pl_diag) PLOG("[plimit] Duck Flare: hover flare mode %d at %.2f %.2f %.2f (%d hovering)", f->mode, f->pos[0], f->pos[1], f->pos[2], df_count(DFK_HOVER, DFS_HOVER));
}
static void df_hover_tick(DfFl *f, const float p[3], float to_u, float kh) {
    float aim[3] = {p[0], p[1] + f->hoff * to_u, p[2]}, u[3];
    float d = df_to(f->pos, aim, u) / to_u;
    if (d < 200.0f) f->arrived = true;
    if (!f->arrived) df_steer(f->dir, u, 0.0872665f * kh);
    if (!f->near_) {
        if (d < 500.0f) f->near_ = true, f->v *= powf(0.96f, kh);
        else f->v = fminf(f->vmax, f->v + f->vacc * kh);
    } else if (d > 300.0f) {
        f->near_ = false, f->arrived = false, f->vacc = 1.0f, f->vmax = 10.0f;
        f->v = fminf(f->vmax, f->v + f->vacc * kh);
    } else f->v *= powf(0.96f, kh);
    for (int c = 0; c < 3; c++) f->pos[c] += f->dir[c] * f->v * to_u * kh;
}
static void df_fan(const float p[3], float to_u, const uint64_t *ea, float (*ep)[3], const int32_t *el, int ne) {
    int li = df_find(ea, el, ne, g_tl.actor);
    if (li < 0) li = df_nearest(p, to_u, 1500.0f, (const float (*)[3])ep, el, ne);
    float base = li >= 0 ? atan2f(ep[li][0] - p[0], ep[li][2] - p[2]) : S.face;
    base += 3.14159265f;
    static const float ROW[3] = {30.0f, 100.0f, 170.0f};
    int k = 0;
    for (int row = 0; row < 3; row++)
        for (int i = 0; i < 7; i++, k++) {
            DfFl *f = df_new();
            if (!f) continue;
            float a = base + (float)i * DF_RAD(30);
            f->kind = DFK_FAN, f->st = DFS_APPEAR, f->mode = (uint8_t)(k & 1);
            f->pos[0] = p[0] + sinf(a) * 200.0f * to_u - sinf(S.face) * 120.0f * to_u;
            f->pos[1] = p[1] + ROW[row] * to_u;
            f->pos[2] = p[2] + cosf(a) * 200.0f * to_u - cosf(S.face) * 120.0f * to_u;
            f->t = pl_randf(20, 50), f->atkp = 744, f->power = 1, f->r = 60;
            if (li >= 0) f->tok = true, f->target = ea[li];
            float tp[3] = {li >= 0 ? ep[li][0] : f->pos[0] + sinf(S.face), li >= 0 ? ep[li][1] + 0.9f : f->pos[1], li >= 0 ? ep[li][2] : f->pos[2] + cosf(S.face)};
            df_to(f->pos, tp, f->dir);
            df_fx_start(f, f->mode ? 2 : 0, to_u);
        }
    PLOG("[plimit] Duck Flare: intro fan volley, %d flares (atkp 744 radius 60), %s", k, li >= 0 ? "at the target" : "no target: straight ahead");
}
static void df_appear_tick(DfFl *f, float to_u, float kh, const uint64_t *ea, float (*ep)[3], const int32_t *el, int ne) {
    int ti = f->tok ? df_find(ea, el, ne, f->target) : -1;
    if (ti >= 0) {
        float tp[3] = {ep[ti][0], ep[ti][1] + 0.9f, ep[ti][2]}, u[3];
        if (df_to(f->pos, tp, u) > 0) memcpy(f->dir, u, sizeof u);
    }
    if (f->fx >= 0 && fx_mine_(f->fx, f->fxg) && dv_fx_alive(f->fx)) dv_fx_move(f->fx, f->pos, df_yaw(f->dir));
    f->t -= kh;
    if (f->t > 0) return;
    if (f->kind == DFK_FAN) {
        if (ti < 0) f->dir[0] = sinf(S.face), f->dir[1] = 0, f->dir[2] = cosf(S.face);
        f->v = pl_randf(30, 70), f->vmax = f->v, f->vacc = 0, f->life = 45;
    } else {
        f->v = 60, f->vmax = 70, f->vacc = 1, f->life = 20;
    }
    f->st = DFS_FLY, f->age = 0;
    df_fx_start(f, f->mode ? 3 : 1, to_u);
}
static void df_fly_tick(DfFl *f, float to_u, float kh, const uint64_t *ea, float (*ep)[3], const int32_t *el, int ne) {
    if (f->kind == DFK_BOMB && f->tok) {
        int ti = df_find(ea, el, ne, f->target);
        if (ti >= 0) {
            float tp[3] = {ep[ti][0], ep[ti][1] + 0.9f, ep[ti][2]}, u[3];
            df_to(f->pos, tp, u);
            df_steer(f->dir, u, 0.6981f * kh);
        }
    }
    f->v = fminf(f->vmax, f->v + f->vacc * kh);
    for (int c = 0; c < 3; c++) f->pos[c] += f->dir[c] * f->v * to_u * kh;
    f->age += kh, f->life -= kh;
    if (df_hit(f, to_u, ea, ep, el, ne) || f->life <= 0) { df_off(f); return; }
    if (f->fx >= 0 && fx_mine_(f->fx, f->fxg) && dv_fx_alive(f->fx)) dv_fx_move(f->fx, f->pos, df_yaw(f->dir));
}
static void df_rocket_fire(DfFl *f, int ti, float to_u, const uint64_t *ea) {
    f->kind = DFK_ROCKET, f->st = DFS_FLY, f->leg = 1, f->age = 0, f->leg_t = 0;
    f->v = 5, f->vmax = 20, f->vacc = 0.5f, f->atkp = 744, f->power = 1, f->r = 60;
    if (ti >= 0) {
        float ya = pl_randf(0, 6.2831853f), ll = pl_randf(400, 800);
        f->tok = true, f->target = ea[ti], f->life = 600;
        f->leash[0] = sinf(ya) * ll, f->leash[1] = cosf(ya) * ll;
        f->h[0] = pl_randf(100, 800), f->h[1] = pl_randf(100, 800), f->ldur = pl_randf(8, 16);
    } else f->life = 30;
    df_fx_start(f, f->mode ? 3 : 1, to_u);
    if (g_pl_diag) PLOG("[plimit] Duck Flare: rocket missile mode %d %s", f->mode, ti >= 0 ? "with a target" : "no target (30 f)");
}
static void df_rocket_tick(DfFl *f, float to_u, float kh, const uint64_t *ea, float (*ep)[3], const int32_t *el, int ne) {
    int ti = f->tok ? df_find(ea, el, ne, f->target) : -1;
    if (f->tok && ti < 0) f->tok = false, f->life = fminf(f->life, 30.0f);
    f->age += kh, f->leg_t += kh;
    if (f->tok) {
        float tp[3] = {ep[ti][0], ep[ti][1] + 0.9f, ep[ti][2]}, goal[3] = {tp[0], tp[1], tp[2]};
        if (f->leg == 1) goal[0] -= f->leash[0] * to_u, goal[2] -= f->leash[1] * to_u, goal[1] = ep[ti][1] + f->h[0] * to_u;
        else if (f->leg == 2) goal[0] += f->leash[0] * to_u, goal[2] += f->leash[1] * to_u, goal[1] = ep[ti][1] + f->h[1] * to_u;
        float u[3], d = df_to(f->pos, goal, u) / to_u;
        float turn = f->leg == 3 ? DF_RAD(10) : fminf(DF_RAD(10), DF_RAD(3) + DF_RAD(0.1f) * f->leg_t);
        if (f->leg_t > (f->leg == 1 ? 2.0f : f->leg == 2 ? 0.0f : 4.0f)) df_steer(f->dir, u, turn * kh);
        if (f->leg == 1 && (d <= 300.0f || f->leg_t >= f->ldur)) f->leg = 2, f->leg_t = 0, f->vacc = 5, f->vmax = 40;
        else if (f->leg == 2 && (d <= 300.0f || f->leg_t >= 60.0f)) f->leg = 3, f->leg_t = 0;
    }
    f->v = fminf(f->vmax, f->v + f->vacc * kh);
    for (int c = 0; c < 3; c++) f->pos[c] += f->dir[c] * f->v * to_u * kh;
    f->life -= kh;
    if (df_hit(f, to_u, ea, ep, el, ne) || f->life <= 0) { df_off(f); return; }
    if (f->fx >= 0 && fx_mine_(f->fx, f->fxg) && dv_fx_alive(f->fx)) dv_fx_move(f->fx, f->pos, df_yaw(f->dir));
}
static void df_rocket_thread(float to_u, const uint64_t *ea, float (*ep)[3], const int32_t *el, int ne, float kh) {
    if (!DF.rk.on) return;
    if (PLM.step != 2) { DF.rk.on = false; return; }
    DF.rk.acc += kh;
    for (int guard = 0; DF.rk.acc >= 2.0f && guard < 4; guard++) {
        DF.rk.acc -= 2.0f;
        int li = df_find(ea, el, ne, g_tl.actor), idx[20];
        const float *c = li >= 0 ? ep[li] : PLM.mpos[0];
        int n = df_search(c, to_u, (const float (*)[3])ep, el, ne, idx), fired = 0;
        for (int i = 0; i < DF_N && fired < 3; i++) {
            DfFl *f = &DF.fl[i];
            if (f->st != DFS_HOVER) continue;
            df_rocket_fire(f, n ? idx[pl_rand(n)] : -1, to_u, ea);
            fired++;
        }
    }
}
static void df_bomb_spawn(float to_u, const uint64_t *ea, const float (*ep)[3], const int idx[20], int n) {
    DfFl *f = df_new();
    if (!f) return;
    float a = pl_randf(0, 6.2831853f), r = pl_randf(100, 400) * to_u;
    f->kind = DFK_BOMB, f->st = DFS_APPEAR, f->mode = (uint8_t)(DF.nbomb++ & 1);
    f->pos[0] = DF.bb_c[0] + sinf(a) * r, f->pos[1] = DF.bb_c[1] + pl_randf(200, 300) * to_u, f->pos[2] = DF.bb_c[2] + cosf(a) * r;
    f->t = pl_randf(15, 20), f->atkp = f->mode ? 991 : 745, f->power = f->mode ? 0 : 1, f->r = 100;
    if (n > 0) {
        int ti = idx[pl_rand(n)];
        float tp[3] = {ep[ti][0], ep[ti][1] + 0.9f, ep[ti][2]};
        f->tok = true, f->target = ea[ti];
        df_to(f->pos, tp, f->dir);
    } else {
        float ya = pl_randf(0, 6.2831853f), v[3] = {cosf(ya), -pl_randf(0, 5), sinf(ya)}, l = df_len3(v);
        for (int c = 0; c < 3; c++) f->dir[c] = v[c] / (l > 1e-5f ? l : 1);
    }
    df_fx_start(f, f->mode ? 2 : 0, to_u);
}
static void df_bomb_thread(float to_u, const uint64_t *ea, float (*ep)[3], const int32_t *el, int ne, float kh) {
    if (!DF.bb_on) return;
    DF.bb_t += kh, DF.bb_acc += kh;
    for (int guard = 0; DF.bb_acc >= 6.0f && guard < 3; guard++) {
        DF.bb_acc -= 6.0f;
        int idx[20], n = df_search(DF.bb_c, to_u, (const float (*)[3])ep, el, ne, idx);
        for (int k = 0; k < 2; k++) df_bomb_spawn(to_u, ea, (const float (*)[3])ep, idx, n);
    }
    if (DF.bb_t >= 180.0f) DF.bb_on = false, PLOG("[plimit] Duck Flare: Megaduck bombs done (180 frames)");
}
static void df_donald(const float p[3], float to_u) {
    float *m = PLM.mpos[0];
    DF.floor_y = p[1];
    if (DF.attached) {
        float fx = sinf(S.face), fz = cosf(S.face), L = (float)g_df_hand[0], U = (float)g_df_hand[1], F = (float)g_df_hand[2];
        m[0] = p[0] + (fz * L + fx * F) * to_u, m[1] = p[1] + U * to_u, m[2] = p[2] + (-fx * L + fz * F) * to_u;
        PLM.mface[0] = S.face;
    } else if (PLM.step >= 3) {
        if (PLM.step == 3) for (int c = 0; c < 3; c++) DF.base[c] += p[c] - DF.pp[c];
        float r[3], fx = sinf(DF.dface), fz = cosf(DF.dface);
        pl_proot(pmot_find(0, PLM.slot[1]), PLM.clk[1], r);
        m[0] = DF.base[0] + (fz * r[0] + fx * r[2]) * to_u, m[1] = DF.base[1] + r[1] * to_u, m[2] = DF.base[2] + (-fx * r[0] + fz * r[2]) * to_u;
        if (m[1] < p[1]) m[1] = p[1];
        PLM.mface[0] = DF.dface;
    }
    memcpy(DF.pp, p, sizeof DF.pp);
}
static void df_stage(int s, const float p[3], float to_u) { PLM.step = s; pl_play_step(NULL, 0, p, to_u); }
static void df_detach(const float p[3], float to_u) {
    DF.attached = false;
    DF.base[0] = PLM.mpos[0][0], DF.base[1] = p[1] + 10.0f * to_u, DF.base[2] = PLM.mpos[0][2], DF.dface = S.face;
    memcpy(DF.pp, p, sizeof DF.pp);
}
static void pl_df_begin(const float p[3], float to_u) {
    memset(&DF, 0, sizeof DF);
    for (int i = 0; i < DF_N; i++) DF.fl[i].fx = -1;
    DF.aura = -1, DF.attached = true, DF.live = true;
    for (int i = 0; i < 6; i++) DF.se_t[i] = -100.0f;
    memcpy(DF.pp, p, sizeof DF.pp);
    df_donald(p, to_u);
    df_kb(true);
    if (g_df_fx) {
        float at[3] = {PLM.mpos[0][0], PLM.mpos[0][1] + 40.0f * to_u, PLM.mpos[0][2]};
        int h = pl_fx_p(DF_FXN[4], at, S.face, to_u, false, true);
        if (h >= 0) DF.aura = h, DF.aurag = pl_gen(h);
        df_sefx(4, at);
    }
    PLOG("[plimit] Duck Flare: Donald rides Sora's hand (seat %d/%d/%d cm), Keyblade %s, aura %d", g_df_hand[0], g_df_hand[1], g_df_hand[2], DF.kb_hidden ? "hidden" : "shown", DF.aura);
}
static void pl_df_cleanup(void) {
    if (!DF.live) return;
    DF.live = false;
    for (int i = 0; i < DF_N; i++) { df_fx_kill(&DF.fl[i], 0); DF.fl[i].st = DFS_FREE; }
    if (DF.aura >= 0 && fx_mine_(DF.aura, DF.aurag) && dv_fx_alive(DF.aura)) dv_fx_kill(DF.aura);
    DF.aura = -1, DF.rk.on = false, DF.bb_on = false, DF.bb_pend = false, DF.attached = false, DF.fan_pending = false;
    if (DF.kb_hidden) df_kb(false);
}
// (s322 lokgaps) LoK pab_limit_time = Combination Boost: the party Limits' time limit (Comet's / Whirli-Goof's / Knocksmash's
// tlimit, Duck Flare's lpdftime) / sstm CombinationBoost while it is equipped (LoK pab2_has: not as Mickey; pab_has = All
// Abilities or equipped). TOTK_SORA_COMBIBOOST (PL_COMBIBOOST_DEF; LoK combiboost 1), 0 = the limit time as is (the s321 call).
#ifndef PL_COMBIBOOST_DEF
#define PL_COMBIBOOST_DEF 1   // (s322 lokgaps: LoK combiboost 1; ON after the live PASS cb1 / cb0: Duck Flare 300 -> 375, 488 vs 386 frames)
#endif
#define PAB_COMBINATION_BOOST_ID 400   // (KH2 ability id, LoK PAB_COMBINATION_BOOST)
static int g_pl_combiboost = PL_COMBIBOOST_DEF;
static float g_pl_combi_rate = PL_COMBI_RATE_DEF;
static bool pl_combi_eq(void) {
#ifdef SORA_TOTK_NO_ABIL
    return false;
#else
    return !MK.body && abt_on() && (abt_all() || ab_on(ABT.m_on, PAB_COMBINATION_BOOST_ID));
#endif
}
static float pab_limit_time_(float f) {
    if (!g_pl_combiboost) return f;
    static int said = -1;
    bool eq = pl_combi_eq();
    float r = plc_combi_f(true, eq, g_pl_combi_rate, f);
    if ((int)eq != said) said = eq, LOG("[abil] combination boost: Limit time %.0f -> %.0f frames (%s)", f, r, eq ? "equipped" : "not equipped");
    return r;
}
static void pl_df_press(uint64_t *press, const float p[3], float to_u) {
    int offer = 0;
    bool left = PLM.t < pab_limit_time_((float)g_df_time);
    if ((PLM.step == 1 || PLM.step == 2) && !DF.timed && !DF.mega && left) {
        if (DF.rockets >= 3) offer = g_df_mega ? 348 : 0;
        else if (g_df_rocket && !DF.rk.on && PLM.step == 1 && df_count(DFK_HOVER, DFS_HOVER) >= 10) offer = 347;
    }
    DF.offer_age = offer && offer == DF.offer ? DF.offer_age + 1 : 0;
    DF.offer = offer, PLM.prompt = offer != 0;
    if (!offer) return;
    bool hit = (*press & MG_X) || (g_pl_auto && DF.offer_age >= 2);
    if (!hit) return;
    *press &= ~MG_X;
    sora_sfx_event("decide", 1.0f);
    PLOG("[plimit] press \"%s\" at limit frame %.0f (%d hover flares)%s", pl_cmd_name(offer), PLM.t, df_count(DFK_HOVER, DFS_HOVER), g_pl_auto ? " (LPAUTO)" : "");
    PLM.prompt = false, DF.offer = 0;
    if (offer == 347) {
        DF.rockets++, DF.rk.on = true, DF.rk.acc = 0;
        if (g_df_snd) pl_member_voice(0, 4, PLM.mpos[0]);   // Donald vtbl4 @0 (donald_attack.N)
        df_stage(2, p, to_u);
    } else {
        DF.mega = true, DF.rk.on = false;
        df_fade_hovers();
        df_detach(p, to_u);
        DF.bb_on = true, DF.bb_t = 0, DF.bb_acc = 6.0f, DF.bb_pend = true;
        memcpy(DF.bb_c, p, sizeof DF.bb_c);
        if (g_df_snd) pl_member_voice(0, 16, PLM.mpos[0]);   // Donald vtbl16 @0 (donald_megaduck.0)
        df_stage(3, p, to_u);
    }
}
static void pl_df_timeout(const float p[3], float to_u) {
    PLOG("[plimit] Duck Flare: limit time over (%.0f frames): flares fade, Donald dismounts", PLM.t);
    DF.timed = true, DF.rk.on = false;
    df_fade_hovers();
    df_kb(false);
    df_detach(p, to_u);
    df_stage(4, p, to_u);
}
static void pl_df_chain(const float p[3], float to_u, float kh) {
    const PlStage *st = pl_stage();
    switch (PLM.step) {
    case 0:
        if (PLM.tstep >= st->len) DF.fan_pending = g_df_fan != 0, df_stage(1, p, to_u);
        break;
    case 1:
        if (PLM.t >= pab_limit_time_((float)g_df_time)) pl_df_timeout(p, to_u);
        break;
    case 2:
        if (PLM.tstep >= st->len) DF.rk.on = false, df_stage(1, p, to_u);
        break;
    case 3:
        if (PLM.tstep >= st->len) df_kb(false);
        if (PLM.tstep >= st->len && !DF.bb_on && !df_busy()) pl_end("done");
        else if (PLM.tstep > 520.0f) pl_end("Megaduck timeout");
        break;
    case 4:
        if (PLM.tstep >= st->len) {
            DF.endwait += kh;
            if (!df_busy() || DF.endwait > 120.0f) pl_end("limit time over");
        }
        break;
    default: break;
    }
}
static void pl_df_tick(const float p[3], float to_u, const uint64_t *ea, float (*ep)[3], const int32_t *el, int ne, float kh) {
    df_donald(p, to_u);
    if (DF.aura >= 0) {
        if (fx_mine_(DF.aura, DF.aurag) && dv_fx_alive(DF.aura)) {
            float at[3] = {PLM.mpos[0][0], PLM.mpos[0][1] + 40.0f * to_u, PLM.mpos[0][2]};
            dv_fx_move(DF.aura, at, PLM.mface[0]);
        } else DF.aura = -1;
    }
    if (DF.fan_pending) DF.fan_pending = false, df_fan(p, to_u, ea, ep, el, ne);
    if (DF.bb_pend) {
        DF.bb_pend = false;
        int li = df_find(ea, el, ne, g_tl.actor);
        if (li < 0) {
            float bd = 0;
            for (int i = 0; i < ne; i++) {
                float dx = ep[i][0] - p[0], dz = ep[i][2] - p[2], d = sqrtf(dx * dx + dz * dz) / to_u;
                if (el[i] <= 0 || d > 1000.0f || dx * sinf(S.face) + dz * cosf(S.face) < 0) continue;
                if (li < 0 || d < bd) li = i, bd = d;
            }
        }
        if (li >= 0) memcpy(DF.bb_c, ep[li], sizeof DF.bb_c);
        DF.bb_c[1] += 100.0f * to_u;
        PLOG("[plimit] Duck Flare: Megaduck bombs centre %.2f %.2f %.2f (%s)", DF.bb_c[0], DF.bb_c[1], DF.bb_c[2], li >= 0 ? "target" : "Sora");
    }
    if ((PLM.step == 1 || PLM.step == 2) && g_df_hover && !DF.timed && !DF.mega && DF.rockets < 3 && PLM.t < pab_limit_time_((float)g_df_time) && !df_count(DFK_FAN, DFS_APPEAR) &&
        !df_count(DFK_FAN, DFS_FLY) && !df_count(DFK_ROCKET, DFS_FLY)) {
        DF.spawn_acc += kh;
        for (int guard = 0; DF.spawn_acc >= 2.0f && guard < 2; guard++) {
            DF.spawn_acc -= 2.0f;
            if (df_count(DFK_HOVER, DFS_HOVER) < DF_HOVER_MAX) df_spawn_hover(p, to_u);
        }
    } else DF.spawn_acc = 0;
    df_rocket_thread(to_u, ea, ep, el, ne, kh);
    df_bomb_thread(to_u, ea, ep, el, ne, kh);
    for (int i = 0; i < DF_N; i++) {
        DfFl *f = &DF.fl[i];
        if (f->st == DFS_HOVER) {
            df_hover_tick(f, p, to_u, kh);
            f->age += kh;
            if (f->age > 600.0f) df_off(f);
        } else if (f->st == DFS_APPEAR) df_appear_tick(f, to_u, kh, ea, ep, el, ne);
        else if (f->st == DFS_FLY) {
            if (f->kind == DFK_ROCKET) df_rocket_tick(f, to_u, kh, ea, ep, el, ne);
            else df_fly_tick(f, to_u, kh, ea, ep, el, ne);
        } else if (f->st == DFS_FADE && (f->t -= kh) <= 0) df_off(f);
    }
    for (int i = 0; i < DF_N; i++) {
        if (DF.fl[i].st != DFS_HOVER) continue;
        for (int j = i + 1; j < DF_N; j++) {
            if (DF.fl[j].st != DFS_HOVER) continue;
            DfFl *a = &DF.fl[i], *b = &DF.fl[j];
            float d[3] = {b->pos[0] - a->pos[0], b->pos[1] - a->pos[1], b->pos[2] - a->pos[2]}, l = df_len3(d), min = 60.0f * to_u;
            if (l >= min) continue;
            if (l < 1e-5f) d[0] = 1, l = 1;
            float push = (min - (l < min ? l : min)) * 0.5f;
            for (int c = 0; c < 3; c++) a->pos[c] -= d[c] / l * push, b->pos[c] += d[c] / l * push;
        }
    }
    for (int i = 0; i < DF_N; i++) {
        DfFl *f = &DF.fl[i];
        if (f->st == DFS_HOVER && f->fx >= 0) {
            if (fx_mine_(f->fx, f->fxg) && dv_fx_alive(f->fx)) dv_fx_move(f->fx, f->pos, df_yaw(f->dir));
            else f->fx = -1;
        }
    }
}

static bool pl_begin(int k, const Target *tg, int ntg, const float p[3], float to_u) {
    const char *why = pl_gate(k);
    if (why) {
        sora_sfx_event("error", 1);
        PLOG("[plimit] %s refused: %s", PL_LIMS[k].name, why);
        return false;
    }
    const PlDef *d = &PL_LIMS[k];
    memset(&PLM.cm, 0, sizeof PLM.cm);
    PLM.on = true, PLM.lim = k, PLM.step = 0, PLM.t = 0, PLM.plays = 0, PLM.nhits = 0, PLM.nfx = 0, PLM.rain = false, PLM.prompt = false;
    PLM.mp0 = MP.mp, PLM.spk_t = -100.0f;
    memcpy(PLM.spawn, p, sizeof PLM.spawn);
    memset(&PLM.sh, 0, sizeof PLM.sh), memset(&PLM.dv, 0, sizeof PLM.dv);
    for (int i = 0; i < PL_SHIELDS; i++) PLM.sh[i].fx = -1;
    for (int a = 0; a < PL_ACT; a++) PLM.loop_fx[a] = -1;
    PLM.ntr = 0, PLM.ntr_next = 0;
    mp_change(-(int)ceilf(MP.mp) - 1);  // Cost 255 = all MP, then MP Charge (the Cure rule)
    for (int i = 0; i < PL_COMETS; i++) PLM.cm[i].fx = -1;
    int mi = d->member;
    PLM.held[mi] = true, g_plim_hold[mi] = true;
    memcpy(PLM.mpos[mi], P.m[mi].pos, sizeof PLM.mpos[mi]);
    PLM.mface[mi] = P.m[mi].face;
    if (k == 0) {  // Comet: Donald appears 200..250 cm from Sora, 150 cm up
        float ang = pl_randf(0, 6.2831853f), r = pl_randf(200, 250) * to_u;
        PLM.mpos[0][0] = p[0] + sinf(ang) * r, PLM.mpos[0][1] = p[1] + 150 * to_u, PLM.mpos[0][2] = p[2] + cosf(ang) * r;
        PLM.mface[0] = atan2f(p[0] - PLM.mpos[0][0], p[2] - PLM.mpos[0][2]);
    }
    menu_executed();   // (LoK: M.dead = 8, M.sub = -1, M.cursor = 0, M.sub_cursor = 0)
    PLX.runs++;
    PLOG("[plimit] LIMIT %s (limt %d, cmd %d): MP %.0f -> %.0f%s, with %s", d->name, d->limt, d->cmd, PLM.mp0, MP.mp, mp_charging() ? " (MP Charge)" : "", PARTY[mi].name);
    if (d->custom) pl_df_begin(p, to_u);
    pl_play_step(tg, ntg, p, to_u);
    return true;
}
static void pl_request(int k, const char *how) { if (k >= 0 && k < PL_NLIM) PLM.req = k, PLOG("[plimit] %s requested (%s)", PL_LIMS[k].name, how); }
static void pl_next_step(const Target *tg, int ntg, const float p[3], float to_u, const char *how) {
    PLM.step++;
    PLOG("[plimit] %s -> step %d/%d (%s)", pl_def()->name, PLM.step + 1, pl_def()->nstep, how);
    if (pl_stage()->gen == PLG_DIVE && !g_ks_dive) { pl_end("LPKSDIVE 0 (no solo dive)"); return; }
    pl_play_step(tg, ntg, p, to_u);
}

// LoK pl_chain (sora.c step 2, before the motion-end check): the clocks, the step's end, the next step
static void pl_chain(const float p[3], float kh, float to_u) {
    if (!PLM.on) return;
    int32_t life = -1, mx = -1;
    if (sora_totk_link_life(&life, &mx) == 1 && life <= 0) { pl_cancel("Sora KO"); return; }
    if (fm_in_form()) { pl_cancel("Drive Form"); return; }
    if (!g_plimit) { pl_cancel("TOTK_SORA_PLIMIT 0"); return; }
    const PlDef *d = pl_def();
    if (g_party_absorbed[d->member]) { pl_cancel("the member was absorbed"); return; }
    if (pl_guest()) { pl_cancel("the body is a guest (Mickey)"); return; }
    if (g_party_id[d->member] <= 0) { pl_cancel("the member is gone (party off)"); return; }
    const PlStage *st = pl_stage();
    PLM.tp = PLM.tstep;
    PLM.tstep += kh, PLM.t += kh;
    for (int a = 1; a < PL_ACT; a++) {
        if (!PLM.slot[a]) continue;
        const PMotX *mo = pmot_find(a - 1, PLM.slot[a]);
        PLM.clk[a] += kh;
        if (mo && PLM.clk[a] >= mo->frames) PLM.clk[a] = st->loop ? fmodf(PLM.clk[a], (float)mo->frames) : (float)mo->frames - 0.01f;
    }
    if (d->custom) { pl_df_chain(p, to_u, kh); return; }
    if (st->tlimit > 0 && PLM.tstep >= pab_limit_time_(st->tlimit)) { pl_end("limit time over (no follow-up)"); return; }
    if (PLM.tstep >= st->len && !st->loop) {
        const PlStep *sp = pl_step();
        if (PLM.step + 1 < d->nstep && sp->auto_next) pl_next_step(NULL, 0, p, to_u, "motion ended");
        else if (PLM.step + 1 >= d->nstep) {
            if (!pl_comets_busy() && !pl_sh_busy()) pl_end("done");
        } else pl_end("no follow-up press");
    }
}

// LoK pl_steering / pl_move (sora.c's ACT_IDLE special-root block; Tears: move.h step 5 through g_mv_special_move). sdir = the
// stick's world direction (x, z), mag its magnitude; face = move.h's MV.face (Sora's drawn facing while it drives)
static bool pl_steering(void) {
    if (!pl_hold() || !g_pl_steer) return false;
    const PlStage *st = pl_stage();
    if (st->slot[0] == 1208) return true;                  // stage 3: VERIFIED script
    return g_pl_steer == 1 && (st->slot[0] == 1204 || st->slot[0] == 1200);  // stages 1 + 2: GUESS (LoK s135 user)
}
static void pl_face_set(float f, float *face) { S.face = f, g_tf.own = true, g_tf.face = f; if (face) *face = f; }
static void pl_move(float move[2], float kh, const float sdir[2], float mag, float *face) {
    if (!pl_hold()) return;
    if (pl_steering() && pl_stage()->slot[0] == 1200) {
        move[0] += PLM.pdir[0] * PLM.pv * kh, move[1] += PLM.pdir[1] * PLM.pv * kh;
        PLM.pv *= powf(1.0f - pl_stage()->push_decay, kh);
        if (mag >= 0.1f && (sdir[0] != 0 || sdir[1] != 0)) {
            float m = mag > 1 ? 1 : mag;
            pl_face_set(plc_steer(S.face, atan2f(sdir[0], sdir[1]), kh, m), face);
            move[0] += sdir[0] * 5.0f * m * kh, move[1] += sdir[1] * 5.0f * m * kh;
            if (PLM.steered++ == 0)
                PLOG("[plimit] %s: the stick moves Sora in stage 1 (LPSTEER %d, GUESS, 5 cm per frame x mag %.2f)", pl_def()->name, g_pl_steer, m);
        }
        return;
    }
    if (!pl_steering()) {
        move[0] += PLM.pdir[0] * PLM.pv * kh, move[1] += PLM.pdir[1] * PLM.pv * kh;
        PLM.pv *= powf(1.0f - pl_stage()->push_decay, kh);
        return;
    }
    const PlStage *st = pl_stage();
    float m = mag < 0.1f ? 0.1f : mag > 1 ? 1 : mag;
    if (mag >= 0.1f && (sdir[0] != 0 || sdir[1] != 0)) {
        float cur = plc_steer(atan2f(PLM.pdir[0], PLM.pdir[1]), atan2f(sdir[0], sdir[1]), kh, m);
        PLM.pdir[0] = sinf(cur), PLM.pdir[1] = cosf(cur);
        pl_face_set(cur, face);
    }
    float v;
    if (st->slot[0] == 1208) v = PLM.sv, PLM.sv = plc_sv_next(PLM.sv, kh);
    else v = PLM.pv, PLM.pv *= powf(1.0f - st->push_decay, kh);
    v *= (st->slot[0] == 1208 || mag >= 0.1f) ? m : 1.0f;
    move[0] += PLM.pdir[0] * v * kh, move[1] += PLM.pdir[1] * v * kh;
    if (PLM.steered++ == 0)
        PLOG("[plimit] %s: the stick steers the spin (LPSTEER %d, %s, %.1f cm per frame at mag %.2f)", pl_def()->name, g_pl_steer, st->slot[0] == 1208 ? "L1338 VERIFIED" : "GUESS", v, m);
}

// LoK pl_tick_press, the press half (Tears: the pad filter, before the swing's / the menu's press checks)
static void pl_press(uint64_t *press, const float p[3], float to_u) {
    if (g_pl_force >= 0) {   // TEST AID LPFORCE: once, at the first update whose gate is open (given up after 30 s)
        int k = -1;
        for (int i = 0; i < PL_NLIM; i++) if (PL_LIMS[i].limt == g_pl_force) k = i;
        double t = sora_totk_world_s();
        if (k < 0) PLOG("[plimit] TEST AID LPFORCE: limt id must be 3 (Whirli-Goof), 4 (Knocksmash), 5 (Comet) or 6 (Duck Flare)"), g_pl_force = -1;
        else if (!PLM.on && !pl_gate(k)) PLOG("[plimit] TEST AID LPFORCE %d fired at world %.2f s", g_pl_force, t), g_pl_force = -1, PLM.req = k;
        else if (PLX.force_t0 <= 0) PLX.force_t0 = t, PLOG("[plimit] TEST AID LPFORCE %d waits (%s)", g_pl_force, PLM.on ? "a Limit runs" : pl_gate(k));
        else if (t - PLX.force_t0 > 30) PLOG("[plimit] TEST AID LPFORCE %d given up (%s)", g_pl_force, PLM.on ? "a Limit runs" : pl_gate(k)), g_pl_force = -1;
    }
    if (PLM.req >= 0 && !PLM.on) {
        int k = PLM.req;
        PLM.req = -1;
        pl_begin(k, g_tg, g_ntg, p, to_u);
    }
    if (!PLM.on) { PLM.prompt = false; return; }
    const PlDef *d = pl_def();
    const PlStage *st = pl_stage();
    const PlStep *sp = pl_step();
    bool atk = (*press & PAD_Y) != 0;
    if (pl_hold()) *press &= ~(PAD_Y | MG_A | MG_B | MG_Y);   // (LoK BTN_JUMP | BTN_ROLL | BTN_ATTACK = lm_pad_filter's set)
    bool in_win = !d->custom && sp->prompt && st->win_b > 0 && PLM.tstep >= st->win_a && PLM.tstep <= st->win_b;
    PLM.prompt = in_win;
    if (d->custom) pl_df_press(press, p, to_u), st = pl_stage(), sp = pl_step();
    if (in_win) {
        bool hit = (*press & MG_X) || (d->sora_motion && atk) || (g_pl_auto && PLM.tstep >= st->win_a + 2);
        if (hit && PLM.step + 1 < d->nstep) {
            *press &= ~MG_X;
            sora_sfx_event("decide", 1.0f);
            PLOG("[plimit] press \"%s\" at stage frame %.0f%s", pl_cmd_name(sp->prompt), PLM.tstep, g_pl_auto ? " (LPAUTO)" : "");
            pl_next_step(g_tg, g_ntg, p, to_u, pl_cmd_name(sp->prompt));
        }
    }
    if (PLM.on && PLM.prompt) *press &= ~MG_X;   // (LoK pl_eat_x: the Triangle belongs to the prompt)
}

// LoK pl_tick_press, the frame half: the members' places, the stage's effects, generators, sounds, shields, dive, comets, hits
static void pl_frame(const float p[3], float to_u, float kh) {
    if (!PLM.on) return;
    const PlDef *d = pl_def();
    const PlStage *st = pl_stage();
    // the enemies (Tears: this update's list into party.h's g_pt_en, so party_dmg_cb / party_hit_cb find them; metres)
    int n = sora_totk_enemies(g_pt_en, PT_EN_MAX, PT_EN_RADIUS);
    g_pt_nen = n < 0 ? 0 : n;
    for (int k = 0; k < g_pt_nen; k++) {
        g_pt_pe[k].actor = g_pt_en[k].actor, memcpy(g_pt_pe[k].pos, g_pt_en[k].pos, sizeof g_pt_pe[k].pos), g_pt_pe[k].life = g_pt_en[k].life;
        PL_EA[k] = g_pt_en[k].actor, memcpy(PL_EP[k], g_pt_en[k].pos, sizeof PL_EP[k]), PL_EL[k] = g_pt_en[k].life;
    }
    int ne = g_pt_nen;
    memcpy(PLM.spawn, p, sizeof PLM.spawn);   // (Tears: Sora's feet this update, the hit direction of his own hits)
    uint64_t *ea = PL_EA;
    float (*ep)[3] = PL_EP;
    int32_t *el = PL_EL;
    if (d->member == 1 && st->slot[2] && !st->sora_free) pl_goofy_pos(st, p, to_u);
    if (d->member == 0 && !d->custom) {  // Comet: Donald eases to 120 cm from Sora at 30 cm up and hovers facing him (GUESS: PHH CometMove)
        float dx = PLM.mpos[0][0] - p[0], dz = PLM.mpos[0][2] - p[2], r = sqrtf(dx * dx + dz * dz) / to_u;
        float a = r > 1 ? atan2f(dx, dz) : S.face;
        float gr = 120 * to_u, k = 1.0f - powf(0.93f, kh);
        float gx = p[0] + sinf(a) * gr, gz = p[2] + cosf(a) * gr, gy = p[1] + 30 * to_u;
        if (PLM.step >= 1) PLM.mpos[0][0] += (gx - PLM.mpos[0][0]) * k, PLM.mpos[0][2] += (gz - PLM.mpos[0][2]) * k;
        PLM.mpos[0][1] += (gy - PLM.mpos[0][1]) * (1.0f - powf(0.97f, kh));
        PLM.mface[0] = atan2f(p[0] - PLM.mpos[0][0], p[2] - PLM.mpos[0][2]);
    }
    for (int i = 0; i < st->nfx; i++) {
        const PlFx *f = &st->fx[i];
        if (!f->name || (PLM.fxdone >> i & 1) || PLM.tstep < f->at) continue;
        PLM.fxdone |= 1u << i;
        if (f->first_only && PLM.plays > 1) continue;
        if (f->first_only && !d->sora_motion && PLM.step > 0) continue;
        float pos[3];
        pl_anchor(f->actor, f->anchor, p, to_u, pos);
        int h = pl_fx(f->name, pos, f->actor == 0 ? S.face : PLM.mface[f->actor - 1], to_u, true);
        if (f->loop && h >= 0) PLM.loop_fx[f->actor] = h, PLM.loop_g = pl_gen(h);
        else if (h >= 0 && g_pl_fxfollow) {
            int k = PLM.ntr < PL_TRK ? PLM.ntr++ : (PLM.ntr_next++ % PL_TRK);
            PLM.tr[k].h = h, PLM.tr[k].g = pl_gen(h), PLM.tr[k].actor = f->actor, PLM.tr[k].anchor = f->anchor;
        }
        PLOG("[plimit] fx %s at stage frame %.0f -> %d", f->name, f->at, h);
    }
    for (int k = 0; k < PLM.ntr; k++) {
        if (PLM.tr[k].h < 0 || !fx_mine_(PLM.tr[k].h, PLM.tr[k].g) || !dv_fx_alive(PLM.tr[k].h)) { PLM.tr[k].h = -1; continue; }
        float pos[3];
        pl_anchor(PLM.tr[k].actor, PLM.tr[k].anchor, p, to_u, pos);
        dv_fx_move(PLM.tr[k].h, pos, PLM.tr[k].actor == 0 ? S.face : PLM.mface[PLM.tr[k].actor - 1]);
    }
    if (PLM.loop_fx[1] >= 0 && d->member == 0 && fx_mine_(PLM.loop_fx[1], PLM.loop_g) && dv_fx_alive(PLM.loop_fx[1])) {
        float pos[3];
        pl_anchor(1, PLB_CHEST, p, to_u, pos);
        dv_fx_move(PLM.loop_fx[1], pos, PLM.mface[0]);
    }
    if (st->gen && !PLM.gen_done && PLM.tstep >= st->gen_at) {
        PLM.gen_done = true;
        if (st->gen == PLG_VOLLEY) pl_volley(p, to_u, ea, ep, el, ne);
        else if (st->gen == PLG_RAIN) pl_rain_start();
        else if (st->gen == PLG_SHIELD) pl_sh_throw(0, p, to_u, ea, ep, el, ne);
        else if (st->gen == PLG_DUO) pl_sh_throw(1, p, to_u, ea, ep, el, ne), pl_sh_throw(2, p, to_u, ea, ep, el, ne);
        else if (st->gen == PLG_DIVE) pl_dive_start(p, to_u, ea, ep, el, ne);
    }
    pl_snd_tick(p);
    pl_dive_tick(to_u, ea, ep, el, ne, kh);
    pl_sh_tick(p, to_u, ea, ep, el, ne, kh);
    pl_comets(p, to_u, ea, ep, el, ne, kh);
    pl_hits(p, to_u, ea, ep, el, ne, kh);
    if (d->custom) pl_df_tick(p, to_u, ea, ep, el, ne, kh);
}

// LoK pl_draw (after party_tick): the held members
static void pl_draw(float to_u) {
    if (!PLM.on) return;
    const PlStage *st = pl_stage();
    for (int i = 0; i < 2; i++) {
        if (!PLM.held[i] || g_party_id[i] <= 0 || !PD.pose) continue;
        int a = i + 1, slot = st->slot[a];
        if (!slot) {  // no motion this step: the last pose stays (not drawn: GUESS)
#ifdef SORA_TOTK_NET   // (s324 tcoop02, co-op driver only: LoK mp3 review M2, the friend keeps him too)
            if (PCAP.stamp[i] && PCAP.stamp[i] + 1 == PCAP.frame) PCAP.stamp[i] = PCAP.frame;
#endif
            continue;
        }
        if (pl_def()->custom) PD.shadow(g_party_id[i], DF.floor_y, DF.attached ? 0.0f : 0.55f);   // (LoK blob_str(0.55): party.h's GUESS base strength)
        else PD.shadow(g_party_id[i], PLM.mpos[i][1], 0.55f);
        PD.pose(g_party_id[i], slot, PLM.clk[a], PLM.mpos[i], PLM.mface[i], to_u);
        PT_PCAP_COMMIT(i, g_pchar[i], PLM.mpos[i], PLM.mface[i], slot, PLM.clk[a], pl_def()->custom ? DF.floor_y : PLM.mpos[i][1], false, false, 0, 0, 0, NULL);   // (s324 tcoop02: LoK slice 3, the SNAP's party block; co-op driver only)
    }
}

// ---- the menu: KH2 lists party Limits under the "Limit" entry of its SECOND top page (greyed in MP Charge / MP 0, the member absent /
// KO'd / absorbed). Opens from page 2's Limit row; d-pad Right on page 1's Attack row and d-pad Left when nothing else takes them.
static bool pl_any_member(void) { return g_plimit && P.on && (g_party_id[0] > 0 || g_party_id[1] > 0); }
static bool pl_open_left(void) {
    int vis[PL_NLIM];
    if (!pl_any_member() || PLM.on || !pl_vis(vis)) return false;
    M.sub = PL_SUB, M.sub_cursor = 0;
    sora_sfx_event("submenu", 1);
    PLOG("[plimit] menu: Limit page open (Comet %s, Whirli-Goof %s, Knocksmash %s, Duck Flare %s)", pl_gate(0) ? pl_gate(0) : "ready", pl_gate(1) ? pl_gate(1) : "ready",
         pl_gate(2) ? pl_gate(2) : "ready", pl_gate(3) ? pl_gate(3) : "ready");
    return true;
}
static int pl_limit_row_state(void) { return pl_any_member() && !mp_charging() && MP.mp > 0 ? 0 : 5; }   // (LoK summon_menu.h smn_limit_state, no summon out)
// magic.h g_mg_sub_tick chain: LoK pl_menu_tick (its CMD_PLIMIT + k = pl_request here)
static void pl_sub_tick(uint64_t *press) {
    if (M.sub != PL_SUB) { if (PLX.prev_sub) PLX.prev_sub(press); else M.sub = -1; return; }
    int vis[PL_NLIM], nv = pl_vis(vis);
    if (!pl_any_member() || PLM.on || !nv) { M.sub = -1, M.cursor = 0; return; }
    if (M.sub_cursor >= nv) M.sub_cursor = nv - 1;
    if (*press & MG_UP) M.sub_cursor = (M.sub_cursor + nv - 1) % nv, MG_SFX("cursor");
    if (*press & MG_DOWN) M.sub_cursor = (M.sub_cursor + 1) % nv, MG_SFX("cursor");
    if (*press & (MG_B | MG_LEFT | MG_RIGHT)) {
        *press &= ~(MG_B | MG_LEFT | MG_RIGHT);
        M.sub = -1, M.cursor = 0;
        MG_SFX("cancel");
        PLOG("[plimit] menu: Limit page closed");
        return;
    }
    if (*press & MG_A) {
        *press &= ~MG_A;
        int k = vis[M.sub_cursor];
        const char *why = pl_gate(k);
        if (M.dead > 0 || why) {
            MG_SFX("error");
            PLOG("[plimit] menu: %s greyed (%s)", PL_LIMS[k].name, why ? why : "menu dead");
            return;
        }
        pl_request(k, "the Limit page");
    }
}
// magic.h g_mg_left chain (after the summon menu's): LoK sora.c:3500 / :3504, the party Limits when nothing before took the press
static bool pl_left(uint64_t *press) {
    if (PLX.prev_left && PLX.prev_left(press)) return true;
    if ((*press & MG_RIGHT) && M.cursor == 0) {
        if (g_mg_items_open && g_mg_items_open(true)) { *press &= ~MG_RIGHT; return true; }   // (LoK sk_open_left first)
        if (pl_open_left()) { *press &= ~MG_RIGHT; return true; }
    }
    if ((*press & MG_LEFT) && !(*press & MG_RIGHT)) {
        if (g_mg_items_open && g_mg_items_open(true)) { *press &= ~MG_LEFT; return true; }    // (LoK sk_open_left before pl_open_left)
        if (pl_open_left()) { *press &= ~MG_LEFT; return true; }
    }
    return false;
}
// summon_menu.h hooks (page 2's Limit row with no summon out)
static bool pl_smn_open(void) { return pl_open_left(); }
static int pl_smn_state(void) { return pl_limit_row_state(); }

// ---- the HUD (LoK pl_hud): the list = text rows on a command-menu page (LoK sub_text_rows), the prompt = KH2's RC slot, else the
// camp-font box (LoK plbox / rc_draw look)
static bool g_plbox = false;
static int pl_prompt_cmd(void) { return pl_def()->custom ? DF.offer : pl_step()->prompt; }
#ifndef SORA_TOTK_NO_CAMP
static int pl_msg(const char *txt, uint8_t *msg, int max, bool sp) {
    int len = 0;
    for (int c = 0; txt[c] && len < max - 1; c++) {
        uint8_t b = sp && txt[c] == ' ' ? 0x01 : cs_ascii(&PLX.seq, txt[c]);
        if (b) msg[len++] = b;
    }
    return len;
}
static void pl_quad_box(CsOut *o, float x0, float y0, float w, float h, const float c[4]) {
    SoraHudQuad *q = &o->q[o->n++];
    memset(q, 0, sizeof *q);
    q->x[0] = q->x[2] = x0, q->x[1] = q->x[3] = x0 + w, q->y[0] = q->y[1] = y0, q->y[2] = q->y[3] = y0 + h;
    for (int k = 0; k < 4; k++) q->col[k] = cs_pack_(c);
    q->tex = 2;
}
static void pl_text(CsOut *o, const char *txt, float x, float y, const float col[4]) {
    uint8_t msg[32];
    int len = pl_msg(txt, msg, 32, false);
    const float sh[4] = {0, 0, 0, 0.75f * col[3]};
    cs_text(&PLX.seq, o, msg, len, x + 1.5f, y + 1.5f, 1.0f, sh, NULL, NULL);
    cs_text(&PLX.seq, o, msg, len, x, y, 1.0f, col, NULL, NULL);
}
static int pl_rows_text(SoraHudPage *pg, const int *vis, int nv) {   // (LoK sub_text_rows: rows 22 px apart above y 410, KH2's row colours)
    CsOut o = {PLX.lok, 0, 256};
    for (int i = 0; i < nv; i++) {
        uint8_t msg[64];
        int len = pl_msg(PL_LIMS[vis[i]].name, msg, 64, true);
        bool sel = i == M.sub_cursor;
        float y = 410.0f - 22.0f * (float)nv + 22.0f * (float)i, x = 28.0f + 16.0f + (sel ? 8.0f : 0.0f) + 10.0f;
        int q0 = o.n;
        static const float W[4] = {1, 1, 1, 1};
        cs_text(&PLX.seq, &o, msg, len, x, y - 12.0f, 0.8f, W, NULL, NULL);
        uint32_t col = pg->sub_state[i] >= 4 ? 0x80787878u : sel ? 0x80E6E6E6u : 0x80B4B4B4u;
        for (int q = q0; q < o.n; q++) for (int c = 0; c < 4; c++) PLX.lok[q].col[c] = col;
    }
    o.n = DUM_TOP_TEXT(PLX.lok, o.n, 256, nv);   // (s325 tcoop05c, LoK sub_text_rows' dum_top_text: page 2's "Duel" while one row leaves slot 2 in view)
    for (int i = 0; i < o.n; i++) tc_quad_from_lok(&PLX.q[i], &PLX.lok[i]);
    return o.n;
}
static bool pl_rcs_show(const char *name) {   // (LoK rcs_show = savept.h sv_rcs_show)
    if (!PLX.rc || !PLX.font) return false;
    CsOut o = {PLX.lok, 0, 48};
    uint8_t msg[32];
    int len = pl_msg(name, msg, 32, true);
    static const float W[4] = {1, 1, 1, 1};
    cs_text(&PLX.seq, &o, msg, len, 36.0f + 10.0f + 2.0f, 377.0f - 22.0f * 4 - 12.0f, 0.8f, W, NULL, NULL);
    for (int i = 0; i < o.n; i++) {
        for (int c = 0; c < 4; c++) PLX.lok[i].col[c] = 0x80E6E6E6;
        tc_quad_from_lok(&PLX.q[i], &PLX.lok[i]);
    }
    int ok = PLX.rc(1, PLX.icon, PLX.q, o.n);
    if (ok == 0 && !PLX.rc_warned) PLX.rc_warned = true, PLOG("[plimit] cmd.bin has no RC slot art (group 2 / label %d): the camp-font box", PLX.icon);
    if (ok > 0 && !PLX.rc_said) PLX.rc_said = true, PLOG("[plimit] prompt in KH2's reaction command slot (label %d)", PLX.icon);
    if (ok > 0) PLX.rc_shown = true;
    return ok > 0;
}
#endif
static void pl_hud_clear(void) {
    if (PLX.rc_shown && PLX.rc) PLX.rc(0, PLX.icon, NULL, 0);
    PLX.rc_shown = false;
    if (PLX.box_shown && PLX.quads) PLX.quads(NULL, 0);
    PLX.box_shown = false;
}
static void pl_hud(SoraHudPage *pg) {
    int vis[PL_NLIM], nv = pl_vis(vis);
    bool list = M.sub == PL_SUB && pl_any_member() && nv, prompt = PLM.on && PLM.prompt;
    int nt = 0;
#ifndef SORA_TOTK_NO_CAMP
    if (list && !g_plbox && PLX.text && PLX.font) {   // (LoK s134 rcslot: the Limit list = a real command-menu page, the Drive page's look)
        pg->sub = 2, pg->n_sub = nv, pg->sub_cursor = M.sub_cursor;
        for (int j = 0; j < nv; j++) pg->sub_label[j] = 255, pg->sub_state[j] = (uint8_t)pl_state(vis[j]);
        nt = pl_rows_text(pg, vis, nv);
        list = false;
    } else if (M.sub == PL_SUB) pg->sub = -1;   // (PLBOX 1: the exe draws the top page only; the list is ours)
#else
    if (M.sub == PL_SUB) pg->sub = -1;
    list = false, prompt = false;
#endif
    if (nt > 0) PLX.text(PLX.q, nt), PLX.text_shown = true;
    else if (PLX.text_shown && PLX.text) PLX.text(NULL, 0), PLX.text_shown = false;
#ifndef SORA_TOTK_NO_CAMP
    if (prompt && pl_rcs_show(pl_cmd_name(pl_prompt_cmd()))) {
        if (PLX.box_shown && PLX.quads) PLX.quads(NULL, 0), PLX.box_shown = false;
        prompt = false;
    } else if (!prompt && PLX.rc_shown && PLX.rc) PLX.rc(0, PLX.icon, NULL, 0), PLX.rc_shown = false;
    if (!list && !prompt) {
        if (PLX.box_shown && PLX.quads) PLX.quads(NULL, 0);
        PLX.box_shown = false;
        return;
    }
    if (!PLX.font || !PLX.quads || camp_busy() || SVP.up) return;
    CsOut o = {PLX.lok, 0, 96};
    if (list) {
        const float box[4] = {0.05f, 0.05f, 0.08f, 0.75f};
        pl_quad_box(&o, 150, 292, 190, 24.0f * nv + 16, box);
        for (int j = 0; j < nv; j++) {
            bool ok = pl_state(vis[j]) == 0;
            const float on[4] = {1, 1, 1, 1}, off[4] = {0.55f, 0.55f, 0.55f, 1}, cur[4] = {1, 0.9f, 0.4f, 1};
            pl_text(&o, PL_LIMS[vis[j]].name, 176, 300.0f + 24.0f * (float)j, !ok ? off : j == M.sub_cursor ? cur : on);
            if (j == M.sub_cursor) pl_text(&o, ">", 158, 300.0f + 24.0f * (float)j, cur);
        }
    }
    if (prompt) {
        const float bc[4] = {0.05f, 0.05f, 0.08f, 0.7f};
        pl_quad_box(&o, 28, 318, 58 + 120, 30, bc);
        SoraHudQuad *q = &o.q[o.n++];
        memset(q, 0, sizeof *q);
        float cx = 50, cy = 333, r = 11;
        q->x[0] = q->x[1] = cx, q->y[0] = q->y[1] = cy - r;
        q->x[2] = cx - r, q->x[3] = cx + r, q->y[2] = q->y[3] = cy + r * 0.8f;
        const float tc[4] = {0.35f, 0.9f, 0.55f, 1};
        for (int k = 0; k < 4; k++) q->col[k] = cs_pack_(tc);
        q->tex = 2;
        const float w[4] = {1, 1, 1, 1};
        pl_text(&o, pl_cmd_name(pl_prompt_cmd()), 74, 324, w);
    }
    for (int i = 0; i < o.n; i++) tc_quad_from_lok(&PLX.q[i], &PLX.lok[i]);
    PLX.quads(PLX.q, o.n);
    PLX.box_shown = true;
#endif
}
static void pl_page(SoraHudPage *pg) {
    if (PLX.prev_page) PLX.prev_page(pg);   // (page 2's Limit row state: summon_menu.h smn_limit_state through g_smn_limit_state)
    pl_hud(pg);
}

// ---- the pad filter, the block, the per-update calls (sora_totk.c)
static void pl_pad_filter(void) {
    if (PLX.live && g_pad_ok) {
        float p[3];
        if (sora_totk_link_pos(p)) pl_press(&g_pad.pressed, p, KH_SCALE);
    }
    if (PLX.prev_filter) PLX.prev_filter();
}
static uint64_t pl_block_extra(void) { return (PLX.prev_extra ? PLX.prev_extra() : 0) | (PLM.on && PLM.prompt ? MG_X : 0); }   // (the prompt's Triangle is not TotK's)
// move.h g_mv_special_move: LoK pl_move inside the special root block
static void pl_mv_hook(float move[2], float kh, const float dir[2], float mag, float *face) { pl_move(move, kh, dir, mag, face); }

// before combo_tick's end check, free play only (sora_totk.c, after limit_pre): LoK pl_chain
static void plimit_pre(const float p[3], float kh) {
    if (!g_plimit) return;
    PLX.live = true;
    pl_chain(p, kh, KH_SCALE);
}
// after the free-play block's guard / roll arms (sora_totk.c): the frame half + LoK pl_invuln (the guard's exe drop armed)
static void plimit_tick(const float p[3], float kh) {
    if (!g_plimit) return;
    PLX.live = false;
    if (PLM.on && (MI.cls != MC_NONE || S.ph == PH_CLIMB)) { pl_cancel("Link's own state (climb / swim / mimic)"); return; }
    pl_frame(p, KH_SCALE, kh);
    if (pl_invuln() && g_guard_on > 0) {
        GU.armed = true;   // (the refund's reason in guard_hit_tick when the exe does not drop)
        if (GU.set) GU.set(1);
    }
}
// the free-play block did not run (sora_totk.c): not drawn / event / load = LoK's "Link's own state" cancel; KH2's pause menu = hold
static void plimit_other(bool camp) {
    if (!g_plimit) return;
    PLX.live = false;
    if (!camp) pl_cancel("Link's own state (not drawn / event / load)");
}
// after party_update (sora_totk.c): LoK pl_draw
static void plimit_draw(void) {
    if (!g_plimit) return;
    pl_draw(KH_SCALE);
}
static void plimit_rest(const char *why) {   // (no world: LoK pl_cancel("load / no Link"))
    if (!g_plimit) return;
    PLX.live = false;
    pl_cancel(why);
    pl_hud_clear();
    if (PLX.text_shown && PLX.text) PLX.text(NULL, 0), PLX.text_shown = false;
    if (M.sub == PL_SUB) M.sub = -1, M.cursor = 0;
}
static void plimit_unload(void) {
    if (!g_plimit) return;
    plimit_rest("unload");
    PLOG("[plimit] unload: %u Limit(s) run, %u ended", PLX.runs, PLX.ends);
}

static int pl_key(const char *name, int dflt) {
    const char *e = sora_totk_cfg(name);
    return e && *e ? atoi(e) : dflt;
}
static void plimit_init(void) {
    g_plimit = pl_key("TOTK_SORA_PLIMIT", PL_DEFAULT) != 0;
    if (!g_plimit) { LOG("[plimit] off (TOTK_SORA_PLIMIT=1 = KH2's party Limits: Comet, Whirli-Goof, Knocksmash, Duck Flare, LoK)"); return; }
    if (!g_mg_on || !PT.on) { LOG("[plimit] off: %s (the party Limits need the command menu and Donald + Goofy)", !g_mg_on ? "magic is off" : "the party is off"); g_plimit = 0; return; }
    g_pl_diag = pl_key("TOTK_SORA_LPDIAG", 0) != 0;
    g_pl_auto = pl_key("TOTK_SORA_LPAUTO", 0) != 0;
    g_pl_force = pl_key("TOTK_SORA_LPFORCE", -1);
    g_pl_steer = pl_key("TOTK_SORA_LPSTEER", 1);
    g_pl_fxfollow = pl_key("TOTK_SORA_LPFXFOLLOW", 1) != 0;
    g_pl_rocket = pl_key("TOTK_SORA_LPROCKET", 1) != 0;
    g_plbox = pl_key("TOTK_SORA_PLBOX", 0) != 0;
    g_ks_on = pl_key("TOTK_SORA_LPKS", 1) != 0, g_ks_shield = pl_key("TOTK_SORA_LPKSSHIELD", 1) != 0, g_ks_dive = pl_key("TOTK_SORA_LPKSDIVE", 1) != 0;
    g_ks_snd = pl_key("TOTK_SORA_LPKSSND", 1) != 0, g_ks_fx = pl_key("TOTK_SORA_LPKSFX", 1) != 0;
    g_df_on = pl_key("TOTK_SORA_LPDF", 1) != 0, g_df_fan = pl_key("TOTK_SORA_LPDFFAN", 1) != 0, g_df_hover = pl_key("TOTK_SORA_LPDFHOVER", 1) != 0;
    g_df_rocket = pl_key("TOTK_SORA_LPDFROCKET", 1) != 0, g_df_mega = pl_key("TOTK_SORA_LPDFMEGA", 1) != 0, g_df_snd = pl_key("TOTK_SORA_LPDFSND", 1) != 0;
    g_df_fx = pl_key("TOTK_SORA_LPDFFX", 1) != 0, g_df_e5 = pl_key("TOTK_SORA_LPDFE5", 0) != 0, g_df_kb = pl_key("TOTK_SORA_LPDFKB", 1) != 0;
    int v = pl_key("TOTK_SORA_LPDFSCALE", 100);
    g_df_fxs = v < 10 ? 10 : v > 1000 ? 1000 : v;
    v = pl_key("TOTK_SORA_LPDFTIME", 300);
    g_df_time = v < 60 ? 60 : v > 3000 ? 3000 : v;
    g_pl_combiboost = pl_key("TOTK_SORA_COMBIBOOST", PL_COMBIBOOST_DEF) != 0;   // (s322 lokgaps, LoK "set combiboost")
    if (g_pl_combiboost) {
        g_pl_combi_rate = (float)pj_sstm("CombinationBoost", PL_COMBI_RATE_DEF, "Combination Boost");
        if (!(g_pl_combi_rate > 0 && g_pl_combi_rate <= 1)) g_pl_combi_rate = PL_COMBI_RATE_DEF;
#ifndef SORA_TOTK_NO_ABIL
        for (int r = 0; r < AB_N; r++)   // (the start line's "rows that do something": Combination Boost's row)
            if (AB_TAB[r].id == PAB_COMBINATION_BOOST_ID) g_abt_row_works |= (abm_t)1 << r;
#endif
    }
    LOG("[plimit] Combination Boost %s (TOTK_SORA_COMBIBOOST=%d, sstm CombinationBoost %.2f: party Limits last x%.2f while equipped)",
        g_pl_combiboost ? "ON" : "off: the Limit times as is", g_pl_combiboost, g_pl_combi_rate, 1 / g_pl_combi_rate);
    g_df_hand[0] = pl_key("TOTK_SORA_LPDFHX", -25), g_df_hand[1] = pl_key("TOTK_SORA_LPDFHY", 75), g_df_hand[2] = pl_key("TOTK_SORA_LPDFHZ", 20);
    HMODULE exe = GetModuleHandleA(NULL);
    PLX.find = (int (*)(const char *))(void *)GetProcAddress(exe, "sora_fx_find");
    PLX.count = (int (*)(void))(void *)GetProcAddress(exe, "sora_fx_count");
    PLX.serial = (uint32_t (*)(int))(void *)GetProcAddress(exe, "sora_fx_serial");
    PLX.text = (void (*)(const TcQuad *, int))(void *)GetProcAddress(exe, "sora_hud_menu_text");
    PLX.rc = (int (*)(int, int, const TcQuad *, int))(void *)GetProcAddress(exe, "sora_hud_menu_rc");
    PLX.quads = (void (*)(const TcQuad *, int))(void *)GetProcAddress(exe, "sora_hud_quads");
    const char *e = sora_totk_cfg("TOTK_PROMPTS");
    PLX.icon = e && !strcmp(e, "xbox") ? 43 : 42;   // (LoK: g_mkpad 2 = the Xbox pad's Y, else Triangle; savept.h's)
#ifndef SORA_TOTK_NO_CAMP
    {
        char path[400];
        e = sora_totk_cfg("TOTK_SORA_CAMPSEQ");
        snprintf(path, sizeof path, "%s", e && *e ? e : "D:/SoraBotW/data/hud/camp_seq.bin");
        FILE *f = fopen(path, "rb");
        long n = 0;
        if (f) fseek(f, 0, SEEK_END), n = ftell(f), fseek(f, 0, SEEK_SET);
        PLX.seq_buf = f && n > 0 ? malloc((size_t)n) : NULL;
        PLX.font = PLX.seq_buf && fread(PLX.seq_buf, 1, (size_t)n, f) == (size_t)n && cs_load(&PLX.seq, PLX.seq_buf, (size_t)n);
        if (f) fclose(f);
        if (!PLX.font) free(PLX.seq_buf), PLX.seq_buf = NULL, LOG("[plimit] %s missing or bad (KH2's font for the names): no list rows, no prompt", path);
    }
#endif
    // the hooks (after summon_init: its g_mg_left is chained, not replaced)
    PLX.prev_filter = g_pad_filter, g_pad_filter = pl_pad_filter;
    PLX.prev_sub = g_mg_sub_tick, g_mg_sub_tick = pl_sub_tick;
    PLX.prev_page = g_mg_page_hook, g_mg_page_hook = pl_page;
    PLX.prev_left = g_mg_left, g_mg_left = pl_left;
    PLX.prev_extra = g_combo_block_extra, g_combo_block_extra = pl_block_extra;
    g_smn_limit_open = pl_smn_open, g_smn_limit_state = pl_smn_state;
    g_mv_special_move = pl_mv_hook;
    LOG("[plimit] ON: Comet, Whirli-Goof, Knocksmash%s, Duck Flare%s (LoK sora_plimit.h); steer %d, fx follow %d, rocket %d, %s; exe %s%s%s%s%s%s%s%s",
        g_ks_on ? "" : " (LPKS 0: greyed)", g_df_on ? "" : " (LPDF 0: greyed)", g_pl_steer, g_pl_fxfollow, g_pl_rocket, g_plbox ? "list box (PLBOX 1)" : "list = menu page rows",
        PLX.find ? "sora_fx_find" : "NO sora_fx_find", PLX.count ? "" : ", no sora_fx_count", PLX.serial ? "" : ", no sora_fx_serial",
        PLX.text ? "" : ", no sora_hud_menu_text", PLX.rc ? "" : ", no sora_hud_menu_rc (camp-font box)", PLX.quads ? "" : ", no sora_hud_quads",
        g_pl_auto ? "; TEST AID LPAUTO (prompts pressed for you)" : "", g_pl_force >= 0 ? "; TEST AID LPFORCE" : "");
}
#endif   // SORA_TOTK_PLIMIT_HOST
