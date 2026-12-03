// Sora in TotK (Tears of the Keyblade), s321 s2: the SUMMON LIMITS, a port of Legend of Kairi (sw-a41) runtime/sora_summon_fps.h
// (Chicken Little's FPS Mode, its shared sm_fps_* API), sora_summon_ohana.h (Stitch's Ohana!), sora_summon_nl.h (Peter Pan's
// Never Land) and sora_summon_gl.h (Genie's Limits, one per Drive-Form version, + his version menu). This file = the shared part
// (LoK sora_summon_fps.h's API, the gate, the pad, the pane, the hit, the bake rows, the start keys); the four Limits are
// sora_totk_sumlimit_fps.h / _ohana.h / _nl.h / _gl.h, included at its end. Notes: recon/s321/S321_HELPER_S2.md.
// Included by sora_totk.c AFTER sora_totk_party.h (it needs the summon, the menu, the HUD, the camp font, the airhold, the orbs);
// sumlimit_init (after summon_init) answers job S1's g_sml hooks (sora_totk_summon.h): NULL there = the Limit row greyed.
//
// What LoK does (and this does the same), the Limit row on page 2 of the command menu while a summon is out:
//   * Chicken Little: FPS Mode (cmd 529): his 241 + Sora's 253 intro, then KH2's first-person view (the camera through the exe's
//     sora_totk_camera_set, job e1; needs the exe start switch TOTK_SORA_CAMSET=1, else TotK's camera + one line, LoK's fpscam
//     fallback), the button pane Firecracker (Triangle) / End (Square) / Balls (Circle), ZL cycles the targets, the right stick aims.
//   * Stitch: Ohana! (cmd 519), PARKED as LoK: Stitch is never in the Summon list (TOTK_SORA_SOWNST=1 reaches it, as LoK sownst).
//   * Peter Pan: Never Land (cmd 468): Sora flies with Peter round the target (the flight through Link's velocity, the lift drawn
//     on the call actor as LoK), The Flying Boy / Tiny Fairy, Journey's End after 8 moves, Stop.
//   * Genie: the version's Limit (Sonic / Strike / Arcana / Infinity, cmd 542 / 544 / 546 / 548) and its follow-up in the
//     Triangle slot (Rave / Judgment / Bash / Impact, 543 / 545 / 547 / 549); page 2's slot 2 = his version menu (cmd 605).
//   * Each costs cmd Cost x sstm ChangeTimeAddRate of the summon gauge, holds the summon's end (no dismiss / gauge end while it
//     runs), and ends on its Time, its End / Stop / last command, a hit (not Never Land's), or Link's own state.
// Q-C (s321): the KH2 DATA numbers come from the bake: cmd.json Cost / Time (529, 519, 468, 542-548), atkp.json Power /
// EnemyReaction / KnockbackStrength1 / 2 / Interval of every row used, sstm.json ChangeTimeAddRate (S1's SU.add_rate). In code:
// structural ids (cmd / atkp ids, mset slots, cmd.bin labels), the hit windows' FRAMES (LoK's, from the mset range-10 triggers;
// the host test checks each against the motion bake's RB_ATTACK runs), KH2 EXE facts and the object-script (bdx) numbers LoK
// read from the mdlx files (ball speed / homing, firecracker counts, Never Land's orbit, Genie's emitters), and LoK's GUESSes.
//
// Keys: TOTK_SORA_SUMLIMIT (default 1 = LoK since the s321 s2 live PASS of all four Limits; 0 = off: the Limit row greyed, exactly as before),
//   TOTK_SORA_SUMLIMIT_LOG 0|1 (LoK fpslog / ohlog / nllog / gllog together), TOTK_SORA_FPSCAM 1|0 (LoK fpscam: 1 = KH2's first
//   person), TOTK_SORA_FPSCL 1|0 (LoK fpscl: Chicken Little drawn in FPS Mode), TOTK_SORA_FPSREACT 1|0 (LoK fpsreact),
//   TOTK_SORA_FPSYAW / _FPSPITCH = 1|-1 (LoK fpsyaw / fpspitch: the right stick's signs).
// TEST AIDS (LoK's one-shot live keys as start keys): TOTK_SORA_SFPS=1 / _SOHANA=1 / _SNL=1 / _SGL=1 (start that Limit once, the
//   first update the gate allows it), TOTK_SORA_SFCMD / _SOCMD / _SNLCMD / _SGLCMD=<cmd>[,<cmd>...] (the commands, in order, one
//   each time the Limit accepts it, at least 20 KH frames apart). The real path is the menu (page 2, the Limit row).
#pragma once

// ======================================================================================== the bake rows (cmd / atkp)
static const int SL_ATKP_ID[] = {1444, 1261, 883, 1210, 1573, 855, 1225, 860, 1227, 1733, 1574, 988, 996, 999, 1555, 1478, 1373, 1629, 1631};
#define SL_NATKP ((int)(sizeof SL_ATKP_ID / sizeof *SL_ATKP_ID))
typedef struct { int power, react, kb1, kb2, intv; bool ok; } SlRow;
static SlRow g_sl_row[SL_NATKP];
static const int SL_CMD_ID[] = {529, 519, 468, 542, 544, 546, 548};
#define SL_NCMD ((int)(sizeof SL_CMD_ID / sizeof *SL_CMD_ID))
static int g_sl_cost[SL_NCMD], g_sl_time[SL_NCMD];

static const SlRow *sl_row(int atkp) {
    for (int i = 0; i < SL_NATKP; i++) if (SL_ATKP_ID[i] == atkp) return g_sl_row[i].ok ? &g_sl_row[i] : NULL;
    return NULL;
}
static int sl_cmd_i(int cmd) { for (int i = 0; i < SL_NCMD; i++) if (SL_CMD_ID[i] == cmd) return i; return -1; }
static int sl_cost(int cmd) { int i = sl_cmd_i(cmd); return i >= 0 ? g_sl_cost[i] : -1; }
static int sl_time(int cmd) { int i = sl_cmd_i(cmd); return i >= 0 ? g_sl_time[i] : -1; }
// the tables -> the rows; false + why when a row / column is missing (host-tested)
static bool sl_rows_from(const PjTab *cmd, const PjTab *atkp, char *why, size_t n) {
    memset(g_sl_row, 0, sizeof g_sl_row);
    for (int i = 0; i < SL_NCMD; i++) g_sl_cost[i] = g_sl_time[i] = -1;
    int ci = pj_col(cmd, "Id"), cc = pj_col(cmd, "Cost"), ct = pj_col(cmd, "Time");
    if (ci < 0 || cc < 0 || ct < 0) { snprintf(why, n, "cmd.json without Id / Cost / Time"); return false; }
    for (int i = 0; i < SL_NCMD; i++) {
        int r = pj_find(cmd, ci, SL_CMD_ID[i], -1, 0, 0);
        if (r < 0) { snprintf(why, n, "cmd.json has no row %d", SL_CMD_ID[i]); return false; }
        g_sl_cost[i] = (int)pj_at(cmd, r, cc), g_sl_time[i] = (int)pj_at(cmd, r, ct);
    }
    int ai = pj_col(atkp, "Id"), ap = pj_col(atkp, "Power"), ar = pj_col(atkp, "EnemyReaction"), a1 = pj_col(atkp, "KnockbackStrength1"),
        a2 = pj_col(atkp, "KnockbackStrength2"), av = pj_col(atkp, "Interval");
    if (ai < 0 || ap < 0 || ar < 0 || a1 < 0 || a2 < 0 || av < 0) { snprintf(why, n, "atkp.json without its columns"); return false; }
    for (int i = 0; i < SL_NATKP; i++) {
        int r = pj_find(atkp, ai, SL_ATKP_ID[i], -1, 0, 0);
        if (r < 0) { snprintf(why, n, "atkp.json has no row %d", SL_ATKP_ID[i]); return false; }
        SlRow *R = &g_sl_row[i];
        R->power = (int)pj_at(atkp, r, ap), R->react = (int)pj_at(atkp, r, ar), R->kb1 = (int)pj_at(atkp, r, a1), R->kb2 = (int)pj_at(atkp, r, a2);
        R->intv = (int)pj_at(atkp, r, av), R->ok = true;
    }
    return true;
}

// ======================================================================================== Genie's / Never Land's windows
// (LoK sora_summon_gl.h GLV / sora_summon_nl.h NL_W_*: the FRAMES of each hit window, VERIFIED by LoK from the mset range-10
// triggers; the atkp row's numbers come from atkp.json at the hit). The host test checks them against the motion bakes.
typedef struct { float a, b; int atkp; } SlW;
typedef struct {
    int sora_slot;                // Sora's capture slot; Genie plays slot + 1 (VERIFIED pairing rule, LoK L430)
    float reach, dy;              // LoK GUESS: the hit volume round Genie (cm)
    int nwin;
    SlW w[12];
    int ne;                       // projectile emitters (Wisdom / Master): ranges a..b, period, atkp, radius (bdx; GUESS speed / homing)
    float e_a[3], e_b[3], e_period, e_rad;
    int e_atkp;
} GlStage;
typedef struct {
    const char *name1, *name2;    // Sonic / Rave ...
    int cmd1, cmd2;               // Cost / Time of cmd1 = cmd.json
    float f26;                    // the follow-up window opens (range 26 / the end of range 45 in Sora's stage-1 motion, mset)
    GlStage st[2];
} GlVer;
static const GlVer GLV[4] = {
    {"Sonic", "Rave", 542, 543, 96.0f, {
        {253, 420.0f, 500.0f, 4, {{6, 18, 988}, {28, 41, 988}, {52, 69, 988}, {73, 85, 988}}, 0, {0}, {0}, 0, 0, 0},
        {255, 450.0f, 700.0f, 2, {{10, 18, 988}, {33, 60, 996}}, 0, {0}, {0}, 0, 0, 0}}},
    {"Strike", "Judgment", 544, 545, 140.0f, {
        {257, 0, 0, 0, {{0}}, 3, {28, 36, 16}, {150, 150, 150}, 8.0f, 80.0f, 999},
        {259, 0, 0, 0, {{0}}, 3, {19, 26, 19}, {132, 132, 132}, 14.0f, 80.0f, 1555}}},
    {"Arcana", "Bash", 546, 547, 174.0f, {
        {261, 600.0f, 700.0f, 1, {{0, 234, 1478}}, 0, {0}, {0}, 0, 0, 0},
        {263, 0, 0, 0, {{0}}, 1, {14, 0, 0}, {199, 0, 0}, 12.0f, 60.0f, 1373}}},
    {"Infinity", "Impact", 548, 549, 320.0f, {
        {265, 450.0f, 600.0f, 11, {{6, 24, 1629}, {42, 53, 1629}, {90, 99, 1629}, {104, 110, 1629}, {113, 125, 1629}, {133, 139, 1629},
                                   {146, 158, 1629}, {163, 169, 1629}, {172, 184, 1629}, {188, 197, 1629}, {204, 337, 1629}}, 0, {0}, {0}, 0, 0, 0},
        {267, 700.0f, 800.0f, 1, {{150, 220, 1631}}, 0, {0}, {0}, 0, 0, 0}}},
};
// Never Land: 212 (44 f): 0..30 re-hits every Interval 12 f -> 3 windows, then 35..40; 213 (76 f): 0..60 atkp 1227 (Interval 8)
// -> 8 windows, then 60..76 atkp 1733. Group 4 = 1225 / 860 (470), group 2 = 1573 / 855 (471) (LoK s139 review: bdx 322-367)
static const SlW NL_W_G4[] = {{0, 11.99f, 1225}, {12, 23.99f, 1225}, {24, 30, 1225}, {35, 40, 860}};
static const SlW NL_W_G2[] = {{0, 11.99f, 1573}, {12, 23.99f, 1573}, {24, 30, 1573}, {35, 40, 855}};
static const SlW NL_W_END[] = {{0, 7.99f, 1227}, {8, 15.99f, 1227}, {16, 23.99f, 1227}, {24, 31.99f, 1227}, {32, 39.99f, 1227},
                               {40, 47.99f, 1227}, {48, 55.99f, 1227}, {56, 59.99f, 1227}, {60, 76, 1733}};

#ifndef SORA_SL_HOST
// ======================================================================================== the game part
static bool sm_fps_late(float kh);
static void sl_test_tick(float kh);
static int oh_st(void);
static int nl_st(void);
static int gl_st(void);
static int fp_st(void);
static bool (*g_sl_plimit_busy)(void);   // (job L1's party Limit running, LoK pl_hold_party; NULL = none; wired in sumlimit_init)
#ifndef SORA_SL_HOST
static bool sl_pl_hold_party(void) { return PLM.on && pl_def()->sora_motion; }   // (LoK sora_plimit.h pl_hold_party)
#endif

static struct {
    int on, log, loaded;           // loaded: 0 not tried, 1 read, -1 not read (no Limit starts)
    char why[200];
    float last_feet[3];            // (LoK FP.last_feet: the abort puts the summon back beside Sora)
    bool have_feet, ground;        // ground = Sora free on the ground this update (LoK FP.last_st == LINK_GROUND && idle)
    uint64_t pr;                   // this update's face presses (taken from the pad, sl_pad_filter): MG_A / MG_X / MG_Y / ZL / R3
    float rsx, rsy;                // the right stick, -1..1
    float vel[2];                  // cm this update for Link's velocity (Never Land's flight, Genie's root travel)
    bool vel_on;
    // the exe (GetProcAddress: an older exe lacks them = that part off, one line)
    void (*camset)(int, const double *, const double *, float);
    int (*camstate)(void);
    void (*hudtgt)(int, const float *);
    int (*pad)(int, const int8_t *, const int8_t *, const uint8_t *);
    void (*setvel)(int, float, float);
    void (*fadeout)(int, float);
    bool pane_on;
    uint64_t (*prev_block)(void);
    void (*prev_filter)(void);
    void (*prev_hud)(void);
    // the start keys (TEST AIDS)
    int t_start[4];                // FPS / Ohana! / Never Land / Genie: 1 = start once the gate allows
    int t_cmd[4][8], t_ncmd[4], t_icmd[4];
    float t_gap;
} SL = {.on = 1};   // (TOTK_SORA_SUMLIMIT default 1 = LoK, s321 s2 live PASS)
#define SLOG(...) do { if (SL.log) LOG(__VA_ARGS__); } while (0)
enum { SLT_FPS, SLT_OH, SLT_NL, SLT_GL };

static bool sl_free_ground(void) {   // (LoK: st == LINK_GROUND && S.act == ACT_IDLE && S.special == SP_NONE)
    return S.ph == PH_GROUND && !A.special && !hurt_owns() && !guard_owns() && !roll_owns();
}
static void sl_fadeout(int h, float f) { if (h < 0) return; if (SL.fadeout) SL.fadeout(h, f); else if (SM.fx_kill) SM.fx_kill(h); }
static bool sl_plimit(void) { return g_sl_plimit_busy && g_sl_plimit_busy(); }
static float sl_rnd(void) { return (float)(rand() & 0x7fff) / 32768.0f; }
static float sl_rr(float a, float b) { return a + (b - a) * sl_rnd(); }

static void sl_load(void) {
    if (SL.loaded) return;
    const char *e = sora_totk_cfg("TOTK_SORA_PARAMS_DIR");
    char dir[600];
    snprintf(dir, sizeof dir, "%s", e && *e ? e : PJ_PARAMS_DEF);
    PjTab c, a;
    bool cok = pj_load_table(dir, "cmd.json", &c, SL.why, sizeof SL.why), aok = cok && pj_load_table(dir, "atkp.json", &a, SL.why, sizeof SL.why);
    bool ok = cok && aok && sl_rows_from(&c, &a, SL.why, sizeof SL.why);
    if (cok) pj_free(&c);
    if (aok) pj_free(&a);
    if (ok && !(SU.add_rate > 0)) ok = false, snprintf(SL.why, sizeof SL.why, "no sstm ChangeTimeAddRate (sstm.json)");
    SL.loaded = ok ? 1 : -1;
    if (!ok) { LOG("[summon] limits: the bake was not read (%s/%s): no summon Limit starts", dir, SL.why); return; }
    LOG("[summon] limits bake %s: Cost / Time FPS Mode %d / %d, Ohana! %d / %d, Never Land %d / %d, Genie %d / %d, %d / %d, %d / %d, %d / %d "
        "(x ChangeTimeAddRate %.0f); %d atkp rows (Balls 1444 power %d, Firecracker 1261 power %d interval %d)", dir,
        g_sl_cost[0], g_sl_time[0], g_sl_cost[1], g_sl_time[1], g_sl_cost[2], g_sl_time[2], g_sl_cost[3], g_sl_time[3], g_sl_cost[4], g_sl_time[4],
        g_sl_cost[5], g_sl_time[5], g_sl_cost[6], g_sl_time[6], SU.add_rate, SL_NATKP, sl_row(1444)->power, sl_row(1261)->power, sl_row(1261)->intv);
}
// a Limit's start: its cmd Cost x ChangeTimeAddRate off the summon gauge (LoK fp_start / oh_start / nl_start / gl_start)
static float sl_pay(int cmd, float *before) {
    float cost = (float)sl_cost(cmd) * SU.add_rate;
    *before = SM.t;
    SM.t -= cost;
    if (SM.t < 0) SM.t = 0;
    return cost;
}

// ---- one landed hit of a summon Limit (S1's sm_hit_window per-hit part: KH2 damage on the enemy's credit, the flinch, the
// airhold reaction (LoK ah_hit), the spark + "hit" sound, the kill bookkeeping). power 0 = the reaction alone (LoK: ah_hit only)
static int slm_hit(SoraTotkEnemy *e, int power, int react, int kb1, int kb2, const float from[3], const char *what) {
    if (power <= 0) { ah_hit(e, from, react, kb1, kb2, what); return 0; }
    char why[200];
    int dmg = sm_damage(e, power, why, (int)sizeof why), hkind = 0;
    if (SM.log) LOG("[summon] dmg %llx %s: Str %d: %s -> %d (sdmg %d%%)", (unsigned long long)e->actor, e->name, tl_sora_str(), why, dmg, SM.dmg_pct);
    if (g_ah_pre) hkind = g_ah_pre(e, 0, 0, &react, &kb1, &kb2);
    int before = e->life, after = totk_flinch_damage(e, dmg, e->pos[0] - from[0], e->pos[2] - from[2], hkind);
    if (after < 0) { LOG("[summon] %s HIT %s id %u refused by the world API (gone this update)", what, e->name, e->id); return -1; }
    e->life = after;
    if (g_ah_post) g_ah_post(e, from, react, kb1, kb2, "summon");
    float at[3] = {e->pos[0], e->pos[1] + 0.9f, e->pos[2]};
    sora_fx_hit(at, 0);
    int hit_se = sora_sfx_id("hit");
    if (hit_se >= 0) sora_sfx_play_at(hit_se, 1.0f, at);
    SM.hits++;
    LOG("[summon] %s HIT %s id %u: life %d -> %d, power %d react %d: damage %d", what, e->name, e->id, before, after, power, react, dmg);
    if (after == 0) {
        g_kills_n++;
        LOG("KILL %s id %u by %s (kills %u)", e->name, e->id, what, g_kills_n);
        kill_watch(e);
    }
    tl_on_hit(e, after);
    if (after == 0) on_kill_hit(e);
    return dmg;
}
// an atkp row's hit (LoK's per-Limit hit helpers: the row's Power / reaction / knock-back from the bake). kb_def = the knock-back
// used when the row has KH2's "default" 0x7fff (LoK: Never Land's table wrote 0 there, FPS Mode kept 0x7fff = the sstm default)
static int slm_hit_row(SoraTotkEnemy *e, int atkp, const float from[3], const char *what, int kb_def) {
    const SlRow *R = sl_row(atkp);
    if (!R) return -1;
    int react = R->react, kb1 = R->kb1 == 0x7fff ? kb_def : R->kb1, kb2 = R->kb1 == 0x7fff && kb_def != 0x7fff ? 0 : R->kb2;
    ah_atkp(atkp, &react, &kb1, &kb2);   // (LoK: the airhold's own override for its listed ids, as every Limit's hit)
    return slm_hit(e, R->power, react, kb1, kb2, from, what);
}

// ---- Link's velocity for this update: a flight / root step in cm (LoK nl_move / gl_move through sora.c's ground step; Tears:
// sora_totk_set_velocity after move.h's own call this update, so the step goes through the Cct: walls / ledges stay TotK's)
static void sl_vel_add(float dx_cm, float dz_cm) { SL.vel[0] += dx_cm, SL.vel[1] += dz_cm, SL.vel_on = true; }
static void sl_vel_apply(float kh) {
    if (!SL.vel_on) return;
    if (SL.setvel && kh > 0 && S.ph == PH_GROUND) {
        float dt = kh / 60.0f;
        SL.setvel(1, SL.vel[0] * 0.01f / dt, SL.vel[1] * 0.01f / dt);
    }
    SL.vel[0] = SL.vel[1] = 0, SL.vel_on = false;
}

// ---- the camp font for Genie's follow-up in KH2's Reaction Command slot (LoK rcs_show; savept.h's sv_rcs_show, own copy)
#ifndef SORA_TOTK_NO_CAMP
static struct {
    int tried;
    bool font, said;
    CampSeq seq;
    uint8_t *buf;
    int (*rc)(int, int, const TcQuad *, int);
    int icon;
    SoraHudQuad lok[32];
    TcQuad q[32];
    bool shown;
} SLR;
static bool sl_rcs_show(const char *name) {
    if (!SLR.tried) {
        SLR.tried = 1;
        char path[400];
        const char *e = sora_totk_cfg("TOTK_SORA_CAMPSEQ");
        snprintf(path, sizeof path, "%s", e && *e ? e : "D:/SoraBotW/data/hud/camp_seq.bin");
        FILE *f = fopen(path, "rb");
        long n = 0;
        if (f) fseek(f, 0, SEEK_END), n = ftell(f), fseek(f, 0, SEEK_SET);
        SLR.buf = f && n > 0 ? malloc((size_t)n) : NULL;
        SLR.font = SLR.buf && fread(SLR.buf, 1, (size_t)n, f) == (size_t)n && cs_load(&SLR.seq, SLR.buf, (size_t)n);
        if (f) fclose(f);
        if (!SLR.font) free(SLR.buf), SLR.buf = NULL;
        SLR.rc = (int (*)(int, int, const TcQuad *, int))(void *)GetProcAddress(GetModuleHandleA(NULL), "sora_hud_menu_rc");
        e = sora_totk_cfg("TOTK_PROMPTS");
        SLR.icon = e && !strcmp(e, "xbox") ? 43 : 42;   // (LoK: g_mkpad 2 = the Xbox pad's Y, else Triangle)
        LOG("[summon] gl prompt: %s", SLR.font && SLR.rc ? "KH2's reaction command slot (sora_hud_menu_rc + camp_seq.bin)" : "NOT drawn (no sora_hud_menu_rc / camp_seq.bin)");
    }
    if (!SLR.font || !SLR.rc) return false;
    if (!name) { if (SLR.shown) SLR.rc(0, SLR.icon, NULL, 0), SLR.shown = false; return true; }
    CsOut o = {SLR.lok, 0, 32};
    uint8_t msg[32];
    int len = 0;
    for (int c = 0; name[c] && len < 31; c++) {
        uint8_t b = name[c] == ' ' ? 0x01 : cs_ascii(&SLR.seq, name[c]);
        if (b) msg[len++] = b;
    }
    static const float W[4] = {1, 1, 1, 1};
    cs_text(&SLR.seq, &o, msg, len, 36.0f + 10.0f + 2.0f, 377.0f - 22.0f * 4 - 12.0f, 0.8f, W, NULL, NULL);
    for (int i = 0; i < o.n; i++) {
        for (int c = 0; c < 4; c++) SLR.lok[i].col[c] = 0x80E6E6E6;
        tc_quad_from_lok(&SLR.q[i], &SLR.lok[i]);
    }
    int ok = SLR.rc(1, SLR.icon, SLR.q, o.n);
    if (ok > 0 && !SLR.said) SLR.said = true, LOG("[summon] gl prompt \"%s\" in KH2's reaction command slot (label %d)", name, SLR.icon);
    SLR.shown = ok > 0;
    return ok > 0;
}
#else
static bool sl_rcs_show(const char *name) { (void)name; return false; }
#endif

#include "sora_totk_sumlimit_fps.h"    // Chicken Little's FPS Mode (LoK sora_summon_fps.h)
#include "sora_totk_sumlimit_ohana.h"  // Stitch's Ohana! (LoK sora_summon_ohana.h)
#include "sora_totk_sumlimit_nl.h"     // Peter Pan's Never Land (LoK sora_summon_nl.h)
#include "sora_totk_sumlimit_gl.h"     // Genie's Limits + his version menu (LoK sora_summon_gl.h)

// ======================================================================================== the API (LoK sm_fps_*)
// every update (sl_late, the top of S1's sm_late): the running summon's Limit. true = his draw is handled here
static bool sm_fps_late(float kh) {
    float f[3];
    if (SM.st != SM_OFF && sm_feet(f)) memcpy(SL.last_feet, f, sizeof f), SL.have_feet = true;
    if (SM.st == SM_ACTIVE) sl_test_tick(kh);
    if (SMD()->genie) return gl_late(kh);
    if (SMD()->ohana) return oh_late(kh);
    if (SMD()->neverland) return nl_late(kh);
    return sm_fps_late_fp(kh, SM.u);
}
static bool sm_fps_on(void) { return fp_st() == 2 || oh_st() == 2 || nl_st() == 2; }
static bool sm_fps_busy(void) { return fp_st() != 0 || oh_st() != 0 || nl_st() != 0 || gl_st() != 0; }   // (KH2: the Limit holds the summon end cmd)
static bool sm_fps_can(void) { return SMD()->genie ? gl_can() : SMD()->ohana ? oh_can() : SMD()->neverland ? nl_can() : fp_can(); }
static void sm_fps_request(void) { if (SMD()->genie) gl_request(); else if (SMD()->ohana) oh_request(); else if (SMD()->neverland) nl_request(); else fp_request(); }
static const char *sm_fps_name(void) { return SMD()->genie ? GLV[(SMX.ver >= 1 && SMX.ver <= 4 ? SMX.ver : 1) - 1].name1 : SMD()->ohana ? "Ohana!" : SMD()->neverland ? "Never Land" : "FPS Mode"; }
static void sm_fps_abort(const char *why) {
    oh_abort(why), nl_abort(why), gl_abort(why), fp_abort(why);
    gl_aura_kill();
    sl_rcs_show(NULL);
}
// (LoK review M1 / S3) Link's own state while the summon stays out: the Limit ends now and the summon is left as its end leaves it
static void sm_fps_leave(const char *why) {
    bool busy = sm_fps_busy();
    sm_fps_abort(why);
    if (!busy || SM.st == SM_OFF) return;
    SM.hold = SM.call_on = false;
    sm_hold_end();
    if (SM.acall > 0 && SM.off) SM.off(SM.acall);
    SM.slot = -1, SM.atk = false;
    if (SL.have_feet) sm_place_beside(SL.last_feet, "the summon Limit aborted");
    sm_play(SMS_IDLE);
    SM.band = SM_PBAND_STAND, SM.pause = 30;
}
static bool sl_call_clock(float kh) {   // sm_tick: the Limit drives Sora's call-actor clock (LoK sm_tick's three lines)
    if (gl_st()) { gl_call_clock(kh); return true; }
    if (oh_st() >= 2) { oh_call_clock(kh); return true; }
    if (nl_st() >= 1) { nl_call_clock(kh); return true; }
    return false;
}
static bool sl_call_adj(float feet[3], float *face) {
    if (gl_st()) { *face = GL.face; return false; }   // (LoK gl_stage_begin: S.face = GL.face; Tears' facing is move.h's, so the call actor takes it here)
    return nl_call_adj(feet, face);
}
static const char *sl_why(void) {   // the menu's log of a greyed Limit row (S1's g_sml.why)
    sl_load();
    return SMD()->genie ? gl_gate() : SMD()->ohana ? oh_gate() : SMD()->neverland ? nl_gate() : fp_gate();
}
static bool sl_hit_keeps(void) { return nl_st() != 0; }   // (LoK s139: carried by Peter, a hit does not break the Limit: GUESS)
static bool sl_late(float kh, float u) {
    (void)u;
    SL.ground = sl_free_ground();
    bool r = sm_fps_late(kh);
    sl_vel_apply(kh);
    SL.pr = 0, SL.rsx = SL.rsy = 0;
    return r;
}

// ---- the pad (combo.h pad_tick's filter chain: before the menu's / the swing's press checks) + the block from Link
static void sl_pad_filter(void) {
    if (SM.on && SM.st != SM_OFF && g_pad_ok) {
        uint64_t take = 0;   // (LoK sm_fps_input: the pane's three in FPS Mode / Ohana! / Never Land, Triangle alone in Genie's)
        if (fp_st() == 2 || oh_st() == 2 || nl_st() == 2) take |= MG_A | MG_X | MG_Y;
        else if (gl_st()) take |= MG_X;
        if (fp_st() == 2) take |= PAD_ZL | (1ull << 5);   // (LoK: R1 cycles the targets in FPS Mode, no lock; R3 = re-aim GUESS)
        SL.pr |= g_pad.pressed & take;
        if (fp_st() == 2) SL.rsx = g_pad.rx / 32767.0f, SL.rsy = g_pad.ry / 32767.0f;
        if (SL.pr && SL.log) LOG("[summon] limit pad: press 0x%llx (taken 0x%llx)", (unsigned long long)g_pad.pressed, (unsigned long long)(g_pad.pressed & take));
        g_pad.pressed &= ~take;
    }
    if (SL.prev_filter) SL.prev_filter();
}
static uint64_t sl_block_extra(void) {
    uint64_t m = SL.prev_block ? SL.prev_block() : 0;
    if (SM.on && SM.st != SM_OFF && (fp_st() == 2 || oh_st() == 2 || nl_st() == 2)) m |= MG_A | MG_X | MG_Y;
    else if (SM.on && SM.st != SM_OFF && gl_st()) m |= MG_X;   // (LoK sm_fps_eat_x: TotK gets no Triangle)
    if (SM.on && fp_st() == 2) m |= PAD_ZL;
    if (SM.on && fp_eat_rs()) m |= PAD_RSTICK;   // (s322 lokgaps: LoK sm_fps_eat_rs, TOTK_SORA_FPSVIEW)
    return m;
}

// ---- the HUD (hud.h g_hud_drive chain, after the summon menu's): the pane (LoK smn_pane), Genie's prompt (gl_hud_prompt)
static void sl_hud(void) {
    if (SL.prev_hud) SL.prev_hud();
    if (!SM.on) return;
    bool on = SM.menu && sm_out() && sm_fps_on();
    if (on && SL.pad) {
        // (LoK) FPS Mode: Firecracker (Triangle) / End (Square) / Balls (decide); Ohana!: Blast / Ukulele / Shoot; Never Land: slot 1 / Stop / slot 0
        const bool oh = SMD()->ohana != 0;
        int8_t lab[3] = {oh ? 55 : SMN_L_FIRECRACKER, oh ? 54 : SMN_L_END, oh ? 53 : SMN_L_BALLS};
        const int8_t btn[3] = {(int8_t)(g_mkpad == 2 ? 43 : 42), (int8_t)(g_mkpad == 2 ? 34 : 31), (int8_t)(g_mkpad == 2 ? 33 : 30)};
        uint8_t st[3] = {(uint8_t)(sm_fps_cmd_ok(oh ? 527 : 531) ? 0 : 5), (uint8_t)(sm_fps_cmd_ok(oh ? 526 : 532) ? 0 : 5), (uint8_t)(sm_fps_cmd_ok(oh ? 525 : 530) ? 0 : 5)};
        if (SMD()->neverland) {
            lab[0] = (int8_t)nl_label(nl_slot_cmd(1)), lab[1] = (int8_t)nl_label(482), lab[2] = (int8_t)nl_label(nl_slot_cmd(0));
            st[0] = (uint8_t)(nl_cmd_ok(nl_slot_cmd(1)) ? 0 : 5), st[1] = (uint8_t)(nl_cmd_ok(482) ? 0 : 5), st[2] = (uint8_t)(nl_cmd_ok(nl_slot_cmd(0)) ? 0 : 5);
        }
        int r = SL.pad(3, lab, btn, st);
        if (!SL.pane_on) LOG("[summon] menu: %s pane %s", oh ? "Ohana!" : SMD()->neverland ? "Never Land" : "FPS", !r ? "NOT drawn by the exe (cmd.bin without the labels?)"
                             : oh ? "on (Blast / Ukulele / Shoot)" : SMD()->neverland ? "on (The Flying Boy / Stop / Tiny Fairy)" : "on (Firecracker / End / Balls)");
        SL.pane_on = true;
    } else if (SL.pane_on) {
        SL.pane_on = false;
        if (SL.pad) SL.pad(0, NULL, NULL, NULL);
        LOG("[summon] menu: Limit pane off");
    }
    if (on && !SL.pad) {
        static bool said;
        if (!said) said = true, LOG("[summon] menu: sora_hud_menu_pad MISSING in this exe: no Limit pane (the buttons still work)");
    }
    gl_hud_prompt();
}

// ---- the start keys (TEST AIDS), every update from sm_fps_late
static void sl_test_tick(float kh) {
    int w = SMD()->genie ? SLT_GL : SMD()->ohana ? SLT_OH : SMD()->neverland ? SLT_NL : SLT_FPS;
    static const char *const NM[4] = {"TOTK_SORA_SFPS", "TOTK_SORA_SOHANA", "TOTK_SORA_SNL", "TOTK_SORA_SGL"};
    if (SM.st == SM_ACTIVE && SL.t_start[w] == 1 && !sm_fps_busy() && sm_fps_can()) {
        SL.t_start[w] = 2;
        LOG("[summon] TEST AID %s=1: %s now", NM[w], sm_fps_name());
        sm_fps_request();
        return;
    }
    if (!sm_fps_busy() || SL.t_icmd[w] >= SL.t_ncmd[w]) return;
    if ((SL.t_gap -= kh) > 0) return;
    int c = SL.t_cmd[w][SL.t_icmd[w]];
    bool ok = w == SLT_GL ? gl_cmd_ok(c) : w == SLT_NL ? nl_cmd_ok(c) : sm_fps_cmd_ok(c);
    if (!ok) return;
    SL.t_icmd[w]++, SL.t_gap = 20.0f;
    LOG("[summon] TEST AID command %d (%d of %d)", c, SL.t_icmd[w], SL.t_ncmd[w]);
    if (w == SLT_GL) GL.cmd_req = c;
    else if (w == SLT_NL) NL.cmd_req = c;
    else if (w == SLT_OH) OH.cmd_req = c;
    else FP.cmd_req = c;
}
static void sl_parse_cmds(const char *key, int w) {
    const char *e = sora_totk_cfg(key);
    SL.t_ncmd[w] = 0;
    for (const char *p = e; p && *p && SL.t_ncmd[w] < 8;) {
        char *q;
        long v = strtol(p, &q, 10);
        if (q == p) break;
        SL.t_cmd[w][SL.t_ncmd[w]++] = (int)v;
        p = *q == ',' ? q + 1 : q;
    }
}

// ---- init (sora_totk.c, after summon_init) / unload
static void sumlimit_init(void) {
    const char *e;
    if ((e = sora_totk_cfg("TOTK_SORA_SUMLIMIT")) && *e) SL.on = *e != '0';
    if (!SM.on) return;
    if (!SL.on) { LOG("[summon] limits off (TOTK_SORA_SUMLIMIT=0): the Limit row stays greyed while a summon is out"); return; }
    if ((e = sora_totk_cfg("TOTK_SORA_SUMLIMIT_LOG")) && *e) SL.log = atoi(e) != 0;
    FP.log = OH.log = NL.log = GL.log = SL.log;
    if ((e = sora_totk_cfg("TOTK_SORA_FPSCAM")) && *e) FP.cam = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_FPSCL")) && *e) g_fp_showcl = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_FPSREACT")) && *e) g_fp_react = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_FPSYAW")) && *e) FP.yawdir = atoi(e) < 0 ? -1 : 1;
    if ((e = sora_totk_cfg("TOTK_SORA_FPSPITCH")) && *e) FP.pitchdir = atoi(e) < 0 ? -1 : 1;
    if ((e = sora_totk_cfg("TOTK_SORA_FPSVIEW")) && *e) g_fp_view = *e != '0';   // (s322 lokgaps: LoK sm_fps_eat_rs + sm_fps_view)
    if (g_fp_view) g_mv_view = fp_view;
    static const char *const ST[4] = {"TOTK_SORA_SFPS", "TOTK_SORA_SOHANA", "TOTK_SORA_SNL", "TOTK_SORA_SGL"};
    static const char *const SC[4] = {"TOTK_SORA_SFCMD", "TOTK_SORA_SOCMD", "TOTK_SORA_SNLCMD", "TOTK_SORA_SGLCMD"};
    for (int w = 0; w < 4; w++) {
        SL.t_start[w] = (e = sora_totk_cfg(ST[w])) && *e == '1';
        sl_parse_cmds(SC[w], w);
    }
    HMODULE exe = GetModuleHandleA(NULL);
    SL.camset = (void (*)(int, const double *, const double *, float))(void *)GetProcAddress(exe, "sora_totk_camera_set");
    SL.camstate = (int (*)(void))(void *)GetProcAddress(exe, "sora_totk_camera_override_state");
    SL.hudtgt = (void (*)(int, const float *))(void *)GetProcAddress(exe, "sora_hud_target");
    SL.pad = (int (*)(int, const int8_t *, const int8_t *, const uint8_t *))(void *)GetProcAddress(exe, "sora_hud_menu_pad");
    SL.setvel = (void (*)(int, float, float))(void *)GetProcAddress(exe, "sora_totk_set_velocity");
    SL.fadeout = (void (*)(int, float))(void *)GetProcAddress(exe, "sora_fx_fadeout");
    // (s321 merge with l1) LoK sora_plimit.h pl_hold_party = PLM.on && pl_def()->sora_motion (sora_totk_plimit.h is included first)
    g_sl_plimit_busy = sl_pl_hold_party;
    // job S1's hooks (sora_totk_summon.h g_sml)
    g_sml.busy = sm_fps_busy, g_sml.on = sm_fps_on, g_sml.hide_sora = fp_hide_sora, g_sml.abort = sm_fps_abort, g_sml.leave = sm_fps_leave;
    g_sml.late = sl_late, g_sml.call_clock = sl_call_clock, g_sml.call_adj = sl_call_adj, g_sml.yoff_cm = gl_yoff_cm, g_sml.hit_keeps = sl_hit_keeps;
    g_sml.can = sm_fps_can, g_sml.request = sm_fps_request, g_sml.gl_menu = gl_menu, g_sml.gl_state = gl_switch_state, g_sml.gl_switch = gl_switch, g_sml.why = sl_why;
    SL.prev_filter = g_pad_filter, g_pad_filter = sl_pad_filter;
    SL.prev_block = g_combo_block_extra, g_combo_block_extra = sl_block_extra;
    SL.prev_hud = g_hud_drive, g_hud_drive = sl_hud;
    LOG("[summon] limits ON (LoK): FPS Mode, Never Land, Genie's Limits%s; exe: camera %s%s, pane %s, reticle %s, velocity %s; FPS camera %s%s%s%s",
        SMN.own_st == 0 ? ", Ohana! (Stitch parked: TOTK_SORA_SOWNST=1)" : ", Ohana!", SL.camset ? "sora_totk_camera_set" : "MISSING",
        SL.camstate ? "" : " (no state)", SL.pad ? "found" : "MISSING", SL.hudtgt ? "found" : "MISSING", SL.setvel ? "found" : "MISSING",
        FP.cam ? (g_fp_view ? "KH2 first person (needs TOTK_SORA_CAMSET=1), right stick its own + walk by its view (TOTK_SORA_FPSVIEW=1)"
                            : "KH2 first person (needs TOTK_SORA_CAMSET=1), TotK's camera keeps the right stick + the walk (TOTK_SORA_FPSVIEW=0)")
               : "TotK's (TOTK_SORA_FPSCAM=0)", SL.t_start[0] ? "; TEST AID SFPS" : "",
        SL.t_start[2] ? "; TEST AID SNL" : "", SL.t_start[3] ? "; TEST AID SGL" : "");
}
static void sumlimit_unload(void) {
    if (!SM.on || !SL.on) return;
    if (sm_fps_busy()) sm_fps_abort("unload");
    if (SL.pane_on && SL.pad) SL.pad(0, NULL, NULL, NULL), SL.pane_on = false;
}
#endif
