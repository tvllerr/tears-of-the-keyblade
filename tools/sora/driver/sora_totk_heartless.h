// Sora in TotK (Tears of the Keyblade), s324 hltears: the KH2 Heartless of Legend of Kairi (Shadow, Soldier, Large Body) in
// TotK. A port of LoK's glue (sw-a41 runtime/sora_heartless.h, s324 heartless / heartless2 / heartless3) on LoK's own core
// (runtime/sora_heartless_core.h: the AI, damage formulas, windows, guard, shockwave), compiled here with SORA_HL_HOST_TABLES:
// every KH2 data-file number is filled from the install's bake of the player's own KH2 (sora_totk_hlbake.h; the KH2FREE rule).
// (s324 dttears) + LoK's first KH2 boss, Dark Thorn (B_BB110: sw-a41 s324 boss1 / boss2 / boss3, runtime/sora_boss_core.h,
// sora_boss_room.h, sora_bosssave.h, the glue sora_heartless.h + sora_boss_room_glue.h), behind its OWN keys (default 0 = none, as
// before): TOTK_SORA_BOSS (LoK boss: the Debug row "Spawn Dark Thorn", backend 24; one at a time, 8 m ahead, KH2 level max(KH2's
// Beast's Castle, world level + 5), no EXP, its HP on the KH2 enemy gauge while it is out, the first kill's KH2 Get Bonus once a
// save: the levels sidecar "bossdone" key), TOTK_SORA_BOSSROOM (LoK bossroom, its spawns from then: KH2's ballroom acts, the claw
// carry + throw, the chandelier ride, Guard / Reflect knock it off). Its numbers come from the same bake (hlb_dthorn).
// (s325 lwtears) + LoK's KH2 FM Lingering Will stage 1 (B_EX420: sw-a41 s324 lw1, runtime/sora_boss_lw.h + sora_boss_lw_kind.h +
// sora_boss_lw_vars.h, the glue sora_boss_lw_glue.h -> sora_totk_lw.h), behind his OWN key TOTK_SORA_LW (LoK lw, default 0 = none, as
// before): the Debug row "Spawn Lingering Will" (backend 26), one boss at a time, 8 m ahead, KH2's own LV99 (enmp 244), no EXP, KH2's
// random weapon modes (SWORD & KNUCKLE built; the other modes' picks: its brain stands in), phases W24 1 / 2 at 70 / 40 % HP, magic at
// enmp 244's element rates, his HP on the KH2 enemy gauge, the first kill's Get Bonus once a save (bons 70: Drive gauge +1, through
// sora_totk_drive.h g_dg_boss_ups; "bossdone" lw=1). His numbers come from the same bake (hlb_lwill).
// Single player only: with TOTK_SORA_NET on (co-op), nothing spawns and every Heartless goes (LoK party_mp_live).
// (s325 sephtears) + KH2 Final Mix's Sephiroth (N_HB630: sw-a41 s324 seph1 + seph2, runtime/sora_boss_seph*.h + their glue, ported in
// sora_totk_seph.h) behind its OWN key TOTK_SORA_SEPH (LoK seph: 0 = none, as before; 1 = stage 1, 2 = stage 2's magic + effects /
// sounds / voices): the Debug row "Spawn Sephiroth" (backend 25), one boss at a time, 8 m ahead, KH2's own LV80 (his fight's
// BattleLevel, from the bake), no EXP, his first kill's Get Bonus (Drive gauge +1: dg_max + KH2's "Drive Gauge Powered Up!" panel
// line, lvup.bin label drv) saved in the same "bossdone" sidecar key. God Mode (Debug Menu) stops every boss / Heartless hit (LoK
// seph2's rule in hl_atk_hit_ex).
//
// Keys (totk.ini / env, read at the start; LoK's live keys): TOTK_SORA_HEARTLESS (LoK heartless, default 0 = nothing at all),
// TOTK_SORA_HLLOG (hllog: the per-event lines), TOTK_SORA_HLCLAW (hlclaw, default 1: their attacks hurt Link), TOTK_SORA_HLGROUP
// (hlgroup, default 3: Shadows a spawn makes). TOTK_SORA_HL_DIR = the bake (default <totk.exe folder>/sora-data/heartless, the
// installer's heartless step; dev: point at a bake, tools/sora/kh2bake/hl_bake.py).
// The Debug Menu rows "Spawn Shadow" / "Clear Heartless" / "Spawn Soldier" / "Spawn Large Body" (LoK backend rows 20 / 21 / 22 /
// 23, sora_dbgmenu.h DBM_R_HL*): queued, run on the next driven update after the menu closed (LoK hl_dbm). (s324 dttears) + "Spawn
// Dark Thorn" (backend 24, shown with TOTK_SORA_BOSS=1); (s325 lwtears) + "Spawn Lingering Will" (backend 26, shown with TOTK_SORA_LW=1).
// TEST AID TOTK_SORA_HL_TEST="<s>:<line>;<s>:<line>..." (never for players, never in the launcher): LoK's live lines
// ("heartless spawn [N] | spawn soldier [N] | spawn lbody [N] | spawn dthorn | clear | hold <n> | turn <deg> | diag", s324 dttears
// + "boss spawn | clear | diag | flags | hp <pct> | near <cm> | rv <n> | unstealth | forget | act <name> | room <cm> | roomdiag")
// (s325 sephtears) + "seph spawn | clear | diag | flags | hp <pct> | near <cm> | rv <n> | act <name>", (s325 lwtears) + "lw spawn | clear |
// diag | flags | hp <pct> | near <cm> | rv <n> | act <name>", and "dbm <row 20..26>" (a
// Debug row's set, as the menu does), each <s> world seconds after the first free-play update with Sora drawn. With it the
// seek test aid (sora_totk_seek.h) also lists the Heartless (as "Enemy_Heartless_<kind>").
//
// Tears glue (LoK's call sites -> Tears'): hl_blade = sora_totk_hits.h g_hit_extra (after the enemy loop, as LoK's sweep),
// hl_spell = sora_totk_magic.h g_mg_extra, hl_thunder_aim = g_mg_aim, hl_targets = sora_totk_target.h g_tgt_extra, hl_front =
// sora_totk_hurt.h g_hurt_ext (a fresh claw hit = a hit + its side, LoK sora.c's flinch), hl_late after sm_late, hl_frame's off
// rules in hl_late / hl_rest, the draw through the exe's sora_draw_actor_* (48 actors, the outfit's reserve kept free).
#pragma once
#define SORA_HL_HOST_TABLES 1
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wunused-function"   // (Dark Thorn's core parts + the plain hl_take_hit: Tears does not call them)
#include "sora_heartless_core.h"
#pragma clang diagnostic pop
#ifndef SORA_HL_HOST_TABLES_OK
#error "sora_heartless_core.h has no SORA_HL_HOST_TABLES switch: merge sw-a41's s324 hltears into SORA_BOTW_SRC"
#endif
#include "sora_totk_hlbake.h"
#include "sora_totk_hlgo.h"   // (s328 hlgo: TotK's Game Over -> Continue edge, LoK's load after Continue; key TOTK_SORA_HLGO)
#include "sora_totk_netbossbrain_core.h"   // (s334 tbossbrain: the pay queue + the blow floor's pure rules; filled only by the co-op key)

#define HL_MAX 8
#define HL_GROUP_DEF 3
static const int HL_GROUP_KIND[HL_NKINDS] = {HL_GROUP_DEF, 3, 1, 1, 1, 1};   // (LoK: one boss; s325 sephtears + lwtears: one Sephiroth, one Lingering Will)
#define HL_GROUP_GAP 250.0f    // GUESS layout (LoK): KH2's 3-groups stand ~200-350 cm apart
#define HL_TAG 0xEA70000000004000ull  // its lock-on / hit key (not an actor: the exe's actor_ok refuses it)
#define HL_MAXB 400   // (s325 lwtears, LoK s324 seph1: 200 -> 400; Lingering Will B_EX420 = 225 bones)
#define HL_FRONT_MS 400
#define HL_KILL_WAIT_MS 3000
#define HL_OFF_ALPHA 0.35f     // GUESS look (LoK): no alpha draw, so a KH2 fade below this = not drawn
#define HL_FXN 16     // (s325 sephtears: LoK seph2's 6 -> 16 slots; the other kinds still use 6: HL_FXN_OF)
#define HL_FXN_OF(kind) ((kind) == HL_SEPH ? HL_FXN : 6)
#define HL_DIFF_DEALT 100      // (LoK SL_DIFF_DEALT / SL_DIFF_TAKEN at Standard, index 1: Tears has Standard only)
#define HL_DIFF_TAKEN 100

static int g_heartless = 0, g_hl_log = 0, g_hl_claw = 1, g_hl_group = HL_GROUP_DEF, g_hl_net = 0;
static int g_boss = 0;   // (s324 dttears) TOTK_SORA_BOSS: Dark Thorn (LoK's live key boss, default 0)
static int g_seph = 0;   // (s325 sephtears) TOTK_SORA_SEPH: KH2 FM Sephiroth (LoK's live key seph, default 0; 2 = stage 2)
// (s325 tcoopboss) co-op bosses: sora_totk_netboss.h (co-op driver + TOTK_SORA_NETBOSS=1 only) sets these; NULL (the single
// player driver, or the key 0) = every call below exactly as before
static bool (*g_hl_nb_spawn_ok)(int kind);                // may this kind be out while co-op is on (Dark Thorn, no friend's boss out)
static int (*g_hl_nb_tick)(int i, float kh, float tg[3]);  // 1 = a friend's boss here (a puppet: its state is the owner's); else tg = the brain's target
static bool (*g_hl_nb_hit)(int i, int dmg, int react, int element, int atkp, const float from_u[3]);   // true = the hit went to its owner
static void (*g_hl_nb_killed)(int i);                     // its HP reached 0 here (the owner tells the friends)
static bool g_hl_nb_common;   // (s327 hlcoop) sora_totk_nethl.h, TOTK_SORA_NETHL=1: the common Heartless may be out in co-op too (false = removed)
// (s334 tbossbrain) the co-op boss keeps fighting behind our menu: sora_totk_netbossbrain.h (co-op driver, TOTK_SORA_NETBOSS_MENUHITS=1)
// sets these; false / NULL (the single player driver, or the key 0) = every call below exactly as before (sora_totk_netbossbrain_core.h)
static bool g_hl_behind;                 // heartless_late runs from sora_mod_frame's body-off branch this call (hlb_behind_tick)
static bool g_hl_menu_draw = true;       // TOTK_SORA_NETBOSS_MENUDRAW: 0 = behind the menu the boss + chandelier are hidden (hl_hide), not drawn
static bool (*g_hl_pay_waits)(void);     // true = a kill's owner half waits for the close (the key 1 and the body off)
static struct {
    HlbPayQ r;          // the owner halves waiting for the close (sora_totk_netbossbrain_core.h)
    bool hurt_armed;    // a blow landed behind the menu: the first body tick takes a new hurt baseline (hurt_rest(false))
    unsigned blows, floored;   // blows behind the menu that landed / that did nothing at life 1
} HLQ;
static int g_lw = 0;     // (s325 lwtears) TOTK_SORA_LW: KH2 FM Lingering Will (LoK's live key lw, default 0)
#ifndef HL_GO_DEFAULT
#define HL_GO_DEFAULT 1   // (s328 hlgo) TOTK_SORA_HLGO: they go at TotK's Game Over -> Continue (LoK: BotW's Continue is a load; LoK has no key for it); 0 = as before. 1 after the lab PASS (sb/s328/hlgo/runs/go1.log)
#endif
static int g_hl_go = HL_GO_DEFAULT;
static HlGoEdge HLGO;
// (LoK s324 boss1) any of it on (boss 0 = exactly heartless's old test) / the key of one kind (LoK seph1: + seph; lw1: + lw)
static inline bool hl_on(void) { return g_heartless || g_boss || g_seph || g_lw; }
static inline bool hl_kind_on(int kind) { return kind == HL_DTHORN ? g_boss != 0 : kind == HL_SEPH ? g_seph != 0 : kind == HL_LWILL ? g_lw != 0 : g_heartless != 0; }
static void hl_seph_hooks(void);   // (s325 sephtears, sora_totk_seph.h)
static void hl_lw_hooks(void);     // (s328 lwtears2, sora_totk_lw.h: the core's ground rays for his ROD warps)
static void cl_install(void);      // (s328 lwtears2, sora_totk_cmdlock.h: KH2's command groups on the menu)
static void cl_drop(const char *why);   // (s328 hlgo, sora_totk_cmdlock.h: the holder removed = every group back now; no lock = nothing)
static bool hl_god(void);
static inline const char *hl_key_of(int kind) { return kind == HL_DTHORN ? "TOTK_SORA_BOSS" : kind == HL_SEPH ? "TOTK_SORA_SEPH" : kind == HL_LWILL ? "TOTK_SORA_LW" : "TOTK_SORA_HEARTLESS"; }
static struct {
    HlObj o[HL_MAX];
    bool init, loaded, baked, bake_read;   // (s325 lwtears: bake_read = hlb_load ran)
    bool kloaded[HL_NKINDS];
    int actor[HL_NKINDS][HL_MAX];
    Mot mots[HL_NKINDS][64];
    int nmots[HL_NKINDS];
    char dir[400];
    int (*load)(const char *, const char *);
    void (*pose)(int, int, float, const float *, float, float);
    void (*off)(int);
    void (*shadow)(int, float, float);
    void (*shape)(int, float, float, float, float);
    void (*world)(int, const float *, const float *, float, float);
    int (*bones)(int);
    int (*cap)(void);
    bool (*slot_pose)(int, int, float, float *);
    int (*ray)(const float *, const float *, float *, float *);
    int (*fx_alive)(int);
    void (*fx_move)(int, const float *, float);
    void (*fx_kill)(int);
    void (*fx_fadeout)(int, float);
    int (*fx_find)(const char *);
    void (*setvel)(int, float, float);   // (s324 dttears: sora_totk_set_velocity / _y, the ballroom carry + throw; NULL = no carry)
    void (*setvel_y)(int, float);
    unsigned drawn_up;         // sora_totk_updates() of the last hl_late draw
    bool shown[HL_MAX];
    int shown_actor[HL_MAX];
    float blend_t[HL_MAX];
    int said_slot[HL_MAX];
    float said_clock[HL_MAX];
    float front_from[3];       // the last claw hit's origin (m), for Sora's flinch side
    uint64_t front_at;
    int hit_swing[HL_MAX], hit_win[HL_MAX], hit_blade[HL_MAX];
    uint64_t kill_ms;
    unsigned ray_up, ray_at[HL_MAX];
    float ray_y[HL_MAX];
    bool ray_ok[HL_MAX];
    int nhits_in, nhits_out, nblocked, nkills, nguarded;
    int dbm_q;
    int fxh[HL_MAX][HL_FXN], fxel[HL_MAX][HL_FXN], fxbone[HL_MAX][HL_FXN], fxslot[HL_MAX][HL_FXN];
    bool fxbound[HL_MAX][HL_FXN], fxmotion[HL_MAX][HL_FXN];
    bool rp_on;
    int rp_atkp;
    float rp_at[3];
    unsigned pose_up[HL_MAX];
    int pose_i;
    int lab_hold;
    float body[3];             // Link's feet this update (m): LoK g_body
    // the test aid
    char test[600];
    const char *test_next;
    double test_t0;
    int (*seek_prev)(SoraTotkEnemy *, int, float);
} HL;
static float g_hl_cur[HL_MAXB * 12], g_hl_from[HL_MAXB * 12];

static const Mot *hl_kmot(int kind, int slot) {
    if (kind < 0 || kind >= HL_NKINDS) return NULL;
    return mot_find(HL.mots[kind], HL.nmots[kind], slot);
}
static void hl_mot_root(const Mot *m, float t, float r[3]) {   // (LoK sora.c mot_root: linear between the baked frames)
    r[0] = r[1] = r[2] = 0;
    if (!m || !m->root || !m->frames) return;
    if (t < 0) t = 0;
    if (t > m->frames) t = m->frames;
    int i = (int)t;
    if (i >= m->frames) i = m->frames - 1;
    float u = t - (float)i;
    for (int c = 0; c < 3; c++) r[c] = m->root[i * 4 + c] + (m->root[(i + 1) * 4 + c] - m->root[i * 4 + c]) * u;
}
static int hl_mi_frames(void *c, int slot) { const Mot *m = hl_kmot((int)(intptr_t)c, slot); return m ? m->frames : 0; }
static int hl_mi_loop(void *c, int slot) { const Mot *m = hl_kmot((int)(intptr_t)c, slot); return m ? m->loop : 0; }
static bool hl_mi_root(void *c, int slot, float c0, float c1, float d[3]) {
    const Mot *m = hl_kmot((int)(intptr_t)c, slot);
    if (!m || !m->root) return false;
    float a[3], b[3];
    hl_mot_root(m, c0, a), hl_mot_root(m, c1, b);
    d[0] = b[0] - a[0], d[1] = b[1] - a[1], d[2] = b[2] - a[2];
    return true;
}
static bool hl_mi_root_at(void *c, int slot, float t, float p[3]) {
    const Mot *m = hl_kmot((int)(intptr_t)c, slot);
    if (!m || !m->root) return false;
    hl_mot_root(m, t, p);
    return true;
}
static const HlMotIf HL_MIK[HL_NKINDS] = {
    {(void *)(intptr_t)HL_SHADOW, hl_mi_frames, hl_mi_loop, hl_mi_root, hl_mi_root_at},
    {(void *)(intptr_t)HL_SOLDIER, hl_mi_frames, hl_mi_loop, hl_mi_root, hl_mi_root_at},
    {(void *)(intptr_t)HL_LBODY, hl_mi_frames, hl_mi_loop, hl_mi_root, hl_mi_root_at},
    {(void *)(intptr_t)HL_DTHORN, hl_mi_frames, hl_mi_loop, hl_mi_root, hl_mi_root_at},
    {(void *)(intptr_t)HL_SEPH, hl_mi_frames, hl_mi_loop, hl_mi_root, hl_mi_root_at},    // (s325 sephtears)
    {(void *)(intptr_t)HL_LWILL, hl_mi_frames, hl_mi_loop, hl_mi_root, hl_mi_root_at},   // (s325 lwtears, LoK lw1)
};
#define HL_MI_OF(o) (&HL_MIK[(o)->kind >= 0 && (o)->kind < HL_NKINDS ? (o)->kind : 0])
static int hl_aid(int i) { const HlObj *o = &HL.o[i]; return o->kind >= 0 && o->kind < HL_NKINDS ? HL.actor[o->kind][i] : 0; }
static unsigned hl_up(void) { return sora_totk_updates(); }

static bool hl_fx_alive(int h) { return h >= 0 && HL.fx_alive && HL.fx_alive(h); }
static void hl_fx_kill(int h) { if (h >= 0 && HL.fx_kill) HL.fx_kill(h); }
static void hl_fx_fade(int h, float f) { if (h >= 0 && HL.fx_fadeout) HL.fx_fadeout(h, f); else hl_fx_kill(h); }

// ---- the keys + the bake's numbers (once; a DLL reload starts again)
static void hl_init(void) {
    if (HL.init) return;
    HL.init = true;
    const char *e;
    if ((e = sora_totk_cfg("TOTK_SORA_HEARTLESS")) && *e) g_heartless = atoi(e) != 0;
    if ((e = sora_totk_cfg("TOTK_SORA_HLLOG")) && *e) g_hl_log = atoi(e) != 0;
    if ((e = sora_totk_cfg("TOTK_SORA_HLCLAW")) && *e) g_hl_claw = atoi(e) != 0;
    if ((e = sora_totk_cfg("TOTK_SORA_HLGROUP")) && *e) { int v = atoi(e); g_hl_group = v < 1 ? 1 : v > HL_MAX ? HL_MAX : v; }
    if ((e = sora_totk_cfg("TOTK_SORA_NET")) && *e) g_hl_net = atoi(e) != 0;
    if ((e = sora_totk_cfg("TOTK_SORA_BOSS")) && *e) g_boss = atoi(e) != 0;            // (s324 dttears)
    if ((e = sora_totk_cfg("TOTK_SORA_LW")) && *e) g_lw = atoi(e) != 0;                // (s325 lwtears)
    if ((e = sora_totk_cfg("TOTK_SORA_LWROD")) && *e) g_hl_lw_rod = atoi(e) != 0;      // (s328 lwtears2: LoK lwrod, the core's key)
    if ((e = sora_totk_cfg("TOTK_SORA_LWLOCK")) && *e) g_hl_lw_lock = atoi(e) != 0;    // (s328 lwtears2: LoK lwlock, the core's key)
    if ((e = sora_totk_cfg("TOTK_SORA_LWSH")) && *e) g_hl_lw_sh = atoi(e) != 0;        // (s328 lwsh: LoK lwsh, the core's key)
    if ((e = sora_totk_cfg("TOTK_SORA_BOSSROOM")) && *e) g_hl_dt_room = atoi(e) != 0;  // (the core's key, LoK bossroom)
    if ((e = sora_totk_cfg("TOTK_SORA_HLGO")) && *e) g_hl_go = atoi(e) != 0;            // (s328 hlgo)
    if ((e = sora_totk_cfg("TOTK_SORA_SEPH")) && *e) { int v = atoi(e); g_seph = v <= 0 ? 0 : v >= 2 ? 2 : 1; }   // (s325 sephtears)
    g_hl_sp_stage = g_seph >= 2 ? 2 : 1;   // (LoK: the key's stage; a Sephiroth keeps the one he spawned with)
    if ((e = sora_totk_cfg("TOTK_SORA_HL_DIR")) && *e) snprintf(HL.dir, sizeof HL.dir, "%s", e);
    else {   // (the install's: <totk.exe folder>/sora-data/heartless, the installer's heartless step)
        char exe[400] = "";
        DWORD n = GetModuleFileNameA(NULL, exe, (DWORD)sizeof exe);
        char *s = n > 0 && n < sizeof exe ? strrchr(exe, '\\') : NULL;
        if (s) *s = 0;
        snprintf(HL.dir, sizeof HL.dir, "%s/sora-data/heartless", s ? exe : ".");
    }
    if ((e = sora_totk_cfg("TOTK_SORA_HL_TEST")) && *e) snprintf(HL.test, sizeof HL.test, "%s", e), HL.test_next = HL.test, HL.test_t0 = -1;
    HMODULE exe = GetModuleHandleA(NULL);
    HL.load = (int (*)(const char *, const char *))(void *)GetProcAddress(exe, "sora_draw_actor_load");
    HL.pose = (void (*)(int, int, float, const float *, float, float))(void *)GetProcAddress(exe, "sora_draw_actor_pose");
    HL.off = (void (*)(int))(void *)GetProcAddress(exe, "sora_draw_actor_off");
    HL.shadow = (void (*)(int, float, float))(void *)GetProcAddress(exe, "sora_draw_actor_shadow");
    HL.shape = (void (*)(int, float, float, float, float))(void *)GetProcAddress(exe, "sora_draw_actor_shadow_shape");
    HL.world = (void (*)(int, const float *, const float *, float, float))(void *)GetProcAddress(exe, "sora_draw_actor_world");
    HL.bones = (int (*)(int))(void *)GetProcAddress(exe, "sora_draw_actor_bone_count");
    HL.slot_pose = (bool (*)(int, int, float, float *))(void *)GetProcAddress(exe, "sora_draw_actor_slot_pose");
    HL.cap = (int (*)(void))(void *)GetProcAddress(exe, "sora_draw_actor_capacity");
    HL.ray = (int (*)(const float *, const float *, float *, float *))(void *)GetProcAddress(exe, "sora_totk_raycast");
    HL.fx_alive = (int (*)(int))(void *)GetProcAddress(exe, "sora_fx_alive");
    HL.fx_move = (void (*)(int, const float *, float))(void *)GetProcAddress(exe, "sora_fx_move");
    HL.fx_kill = (void (*)(int))(void *)GetProcAddress(exe, "sora_fx_kill");
    HL.fx_fadeout = (void (*)(int, float))(void *)GetProcAddress(exe, "sora_fx_fadeout");
    HL.fx_find = (int (*)(const char *))(void *)GetProcAddress(exe, "sora_fx_find");
    HL.setvel = (void (*)(int, float, float))(void *)GetProcAddress(exe, "sora_totk_set_velocity");
    HL.setvel_y = (void (*)(int, float))(void *)GetProcAddress(exe, "sora_totk_set_velocity_y");
    for (int i = 0; i < HL_MAX; i++) {
        HL.hit_swing[i] = -1, HL.blend_t[i] = -1, HL.said_slot[i] = -1, HL.said_clock[i] = -1, HL.shown_actor[i] = 0;
        for (int f = 0; f < HL_FXN; f++) HL.fxh[i][f] = -1;
    }
    if (g_seph) hl_seph_hooks();   // (s325 sephtears: LoK's ground rays for his warps; seph 0 = the core's hooks stay NULL)
    if (!hl_on()) { LOG("[heartless] heartless 0 (TOTK_SORA_HEARTLESS), boss 0 (TOTK_SORA_BOSS), seph 0 (TOTK_SORA_SEPH), lw 0 (TOTK_SORA_LW): no KH2 Heartless, no KH2 boss"); return; }
    char p[480];
    snprintf(p, sizeof p, "%s/kh2_heartless.json", HL.dir);
    int good = hlb_load(p);
    HL.baked = good == HLB_NWANT, HL.bake_read = true;   // (s325 lwtears; s327: HLB_NWANT = all 6 kinds)
    LOG("[heartless] heartless %d: the KH2 Heartless (the Debug Menu's Spawn rows%s); bake %s: %d of %d kinds%s%s%s%s%s%s%s%s%s%s%s%s%s; hllog %d, "
        "hlclaw %d, hlgroup %d", g_heartless, HL.test[0] ? " + the test aid TOTK_SORA_HL_TEST" : "", p, good, HLB_NWANT,
        HLB.ok[0] ? "" : ", Shadow: ", HLB.ok[0] ? "" : HLB.why[0], HLB.ok[1] ? "" : ", Soldier: ", HLB.ok[1] ? "" : HLB.why[1],
        HLB.ok[2] ? "" : ", Large Body: ", HLB.ok[2] ? "" : HLB.why[2], HLB.ok[3] ? "" : ", Dark Thorn: ", HLB.ok[3] ? "" : HLB.why[3],
        HLB.ok[HL_SEPH] ? "" : ", Sephiroth: ", HLB.ok[HL_SEPH] ? "" : HLB.why[HL_SEPH],
        HLB.ok[HL_LWILL] ? "" : ", Lingering Will: ", HLB.ok[HL_LWILL] ? "" : HLB.why[HL_LWILL],
        good < HLB_NWANT ? " (run the installer's heartless step)" : "", g_hl_log, g_hl_claw, g_hl_group);
    // (s324 dttears) LoK's boss line
    LOG("[heartless] boss %d (%s), bossroom %d (%s)%s", g_boss, g_boss ? "KH2 boss Dark Thorn: the Debug Menu row Spawn Dark Thorn makes it" : "off: none",
        g_hl_dt_room, g_hl_dt_room ? "KH2's ballroom acts for each Dark Thorn: atk_craw_hit (carry + throw), down_shock_start + the chandelier, chandelier_ref"
                                   : "off: Dark Thorn as LoK's boss2",
        g_hl_net ? "; TOTK_SORA_NET on: single player only, none will spawn" : "");
    // (s325 sephtears) LoK's seph line
    LOG("[heartless] seph %d (%s)", g_seph, g_seph == 2 ? "KH2 FM boss Sephiroth STAGE 2 (his magic, KH2's phase picks, his effects / sounds / voice): the Debug Menu row Spawn Sephiroth makes him"
        : g_seph ? "KH2 FM boss Sephiroth (stage 1): the Debug Menu row Spawn Sephiroth makes him" : "off: none");
    // (s325 lwtears) LoK lw1's key line
    LOG("[heartless] lw %d (%s)", g_lw, g_lw ? "KH2 FM boss Lingering Will (stage 1: SWORD & KNUCKLE): the Debug Menu row Spawn Lingering Will makes him" : "off: none");
    // (s328 lwtears2) LoK s325 lw4's lwrod + s327 lwlock's key lines; a bake without his "rod" / "lock" rows refuses the key (never a
    // ROD on 0 frames / a lock with a 0 gauge)
    if (g_hl_lw_rod && (!HLB.ok[HL_LWILL] || !HLB.lw_rod))
        LOG("[heartless] lwrod 1 REFUSED: %s (run the installer's heartless step): his ROD phases stay SWORD & KNUCKLE's", HLB.ok[HL_LWILL] ? HLB.lw_rod_why : HLB.why[HL_LWILL]),
            g_hl_lw_rod = 0;
    if (g_hl_lw_lock && (!HLB.ok[HL_LWILL] || !HLB.lw_lock))
        LOG("[heartless] lwlock 1 REFUSED: %s (run the installer's heartless step)", HLB.ok[HL_LWILL] ? HLB.lw_lock_why : HLB.why[HL_LWILL]), g_hl_lw_lock = 0;
    // (s328 lwsh) LoK s325 lw2's lwsh key line; a bake without his "sh" / "sh_turn" rows refuses the key (never a desperation on 0 frames)
    if (g_hl_lw_sh && (!HLB.ok[HL_LWILL] || !HLB.lw_sh))
        LOG("[heartless] lwsh 1 REFUSED: %s (run the installer's heartless step): he stays stage 1", HLB.ok[HL_LWILL] ? HLB.lw_sh_why : HLB.why[HL_LWILL]),
            g_hl_lw_sh = 0;
    if (g_lw)
        LOG("[heartless] lwsh %d (%s)", g_hl_lw_sh, g_hl_lw_sh ? "Lingering Will stage 2: one made from now on runs KH2's SUPER_HARD under 40 % (btl / rvg_super_hard, atk_super_sword, atk_knuckle_combo)" : "off: one made from now on = stage 1");
    if (g_lw)
        LOG("[heartless] lwrod %d (%s)", g_hl_lw_rod, g_hl_lw_rod ? "Lingering Will's ROD weapon mode: one made from now on runs KH2's ROD brains (btl / rvg / revenge), atk_rod_attack / atk_rod_magic, highspeed_move4 / 5" : "off: one made from now on fights a ROD phase as SWORD & KNUCKLE");
    if (g_lw)
        LOG("[heartless] lwlock %d (%s)", g_hl_lw_lock, g_hl_lw_lock ? "Lingering Will's command lock: one made from now on locks Sora's Attack (atk_rod_attack) / Magic + Items (atk_rod_magic) when his rod hit lands (needs lwrod 1); empty his gauge 1 to unlock" : "off: one made from now on logs the lock as NOT BUILT");
    if (g_lw && (g_hl_lw_rod || g_hl_lw_sh)) hl_lw_hooks();   // (s328 lwsh: + SUPER_HARD's warps, LoK hl_init's rays)
    if (g_lw && g_hl_lw_lock) cl_install();
    LOG("[heartless] hlgo %d (%s)", g_hl_go, g_hl_go ? "TotK's Game Over -> Continue removes every Heartless / boss out, as LoK's load after BotW's Continue (TOTK_SORA_HLGO)"
                                                      : "off: they stay over TotK's Game Over -> Continue (TOTK_SORA_HLGO 0)");
}
static bool hl_kind_ok(int kind) { return kind >= 0 && kind < HLB_NKINDS && HLB.ok[kind]; }

static void hl_dot_path(const char *p, char *out, size_t n, int dots) {   // (LoK: a path the exe's loader does not dedupe)
    const char *s = strrchr(p, '/'), *b = strrchr(p, '\\');
    if (b > s) s = b;
    char sep = s ? *s : '/', mid[24] = {0};
    for (int i = 0; i < dots && i < 10; i++) mid[2 * i] = '.', mid[2 * i + 1] = sep;
    if (!s) snprintf(out, n, "%s%s", mid, p);
    else snprintf(out, n, "%.*s%c%s%s", (int)(s - p), p, sep, mid, s + 1);
}
static int hl_actors_used(void) {
    int cap = HL.cap ? HL.cap() : 0, n = 0;
    for (int i = 0; i < cap && HL.bones && HL.bones(i) > 0; i++) n++;
    return n;
}
// (s328 dtslide) a load-time log only (no behaviour): the pose bake must hold idle, the run and every attack window's motion. A
// slot it lacks draws the last pose (idle: the run "slides", runtime/sora_draw_win.c sora_draw_actor_pose) and hl_pose_now fails
// there (that window's claws never hit). s327's play bundle had a scratch Dark Thorn pose bake of slot 0 only (s325 sephtears
// bake_dt_models.py) and showed exactly that.
static void hl_pose_bake_check(int kind, int id) {
    const HlKind *k = &HL_KINDS[kind];
    int want[64], n = 0;
    want[n++] = HLM_IDLE, want[n++] = k->run_slot;
    for (int w = 0; w < k->nwin && n < 64; w++) want[n++] = k->win[w].slot;
    char miss[256] = {0};
    size_t at = 0;
    int nmiss = 0;
    for (int j = 0; j < n; j++) {
        bool dup = false;
        for (int q = 0; q < j; q++) dup |= want[q] == want[j];
        if (dup || HL.slot_pose(id, want[j], 0, g_hl_cur)) continue;
        nmiss++;
        if (at < sizeof miss - 8) at += (size_t)snprintf(miss + at, sizeof miss - at, " %d", want[j]);
    }
    if (nmiss)
        LOG("[heartless] %s bake: its pose bake (%s/%s_pose.bin) has no motion%s: it draws its last pose there (moves slide) and those "
            "attacks never hit (an incomplete bake; run the installer's heartless step)", k->name, HL.dir, k->file, miss);
}
static bool hl_data(int kind) {
    hl_init();
    if (kind < 0 || kind >= HLB_NKINDS) return false;
    if (HL.kloaded[kind]) return true;
    const HlKind *k = &HL_KINDS[kind];
    if (!hl_kind_ok(kind)) { LOG("[heartless] no %s: its KH2 numbers are not baked (%s)", k->name, HLB.why[kind]); return false; }
    if (!HL.load || !HL.pose || !HL.off || !HL.shadow || !HL.slot_pose || !HL.bones) {
        LOG("[heartless] no %s: sora_draw_actor_* not in this exe", k->name);
        return false;
    }
    char mp[512], pp[512], mo[512];
    snprintf(mp, sizeof mp, "%s/%s_model.bin", HL.dir, k->file);
    snprintf(pp, sizeof pp, "%s/%s_pose.bin", HL.dir, k->file);
    snprintf(mo, sizeof mo, "%s/%s_motion.bin", HL.dir, k->file);
    int id = HL.load(mp, pp);
    if (id <= 0) { LOG("[heartless] no %s: its bake did not load (%s + %s; run the installer's heartless step)", k->name, mp, pp); return false; }
    HL.nmots[kind] = mot_file_load(mo, HL.mots[kind], (int)(sizeof HL.mots[kind] / sizeof HL.mots[kind][0]));
    if (HL.nmots[kind] <= 0) { LOG("[heartless] no %s: no motion bake %s", k->name, mo); return false; }
    HL.actor[kind][0] = id;
    if (HL.shape) HL.shape(id, 0.40f, 0, 0, 0);
    int nb = HL.bones(id);
    LOG("[heartless] %s bake: draw actor %d, %d bones, %d motion slots (%s)", k->name, id, nb, HL.nmots[kind], HL.dir);
    if (nb > HL_MAXB) LOG("[heartless] %s: %d bones > %d: no motion blend, no claw spheres", k->name, nb, HL_MAXB);
    else hl_pose_bake_check(kind, id);
    HL.kloaded[kind] = HL.loaded = true;
    return true;
}
static int hl_actor(int kind, int i) {
    if (i < 0 || i >= HL_MAX || !hl_data(kind)) return -1;
    if (HL.actor[kind][i]) return HL.actor[kind][i];
    const HlKind *k = &HL_KINDS[kind];
    int cap = HL.cap ? HL.cap() : 0, used = hl_actors_used();
    if (cap && cap - used <= g_of_reserve) {   // (the outfit's free actors stay free: LoK's rule, the exe's 48)
        HL.actor[kind][i] = -1;
        LOG("[heartless] %s %d: %d of %d draw actors in use (%d stay free): not loaded", k->name, i, used, cap, g_of_reserve);
        return -1;
    }
    char mp[512], pp[512], m0[512], p0[512];
    snprintf(m0, sizeof m0, "%s/%s_model.bin", HL.dir, k->file);
    snprintf(p0, sizeof p0, "%s/%s_pose.bin", HL.dir, k->file);
    hl_dot_path(m0, mp, sizeof mp, i), hl_dot_path(p0, pp, sizeof pp, i);
    uint64_t t0 = GetTickCount64();
    int id = HL.load(mp, pp);
    if (id <= 0 || id == HL.actor[kind][0]) {
        HL.actor[kind][i] = -1;
        LOG("[heartless] %s %d: its draw actor did not load (%s, id %d)", k->name, i, mp, id);
        return -1;
    }
    if (HL.shape) HL.shape(id, 0.40f, 0, 0, 0);
    HL.actor[kind][i] = id;
    LOG("[heartless] %s %d: draw actor %d (%llu ms)", k->name, i, id, (unsigned long long)(GetTickCount64() - t0));
    return id;
}

static int hl_lv(void) {   // KH2 enmp level 0 = the world's battle level (LoK SW.lv; Tears sora_totk_worldlv.h, else 1)
    int lv = g_worldlv;
    return lv < 1 ? 1 : lv > 99 ? 99 : lv;
}
static bool hl_any(void) {
    for (int i = 0; i < HL_MAX; i++) if (HL.o[i].used) return true;
    return false;
}
static int hl_count(void) {
    int n = 0;
    for (int i = 0; i < HL_MAX; i++) n += HL.o[i].used;
    return n;
}
static void hl_room_off(void);   // (s324 dttears, LoK boss3: the chandelier goes with Dark Thorn; below)
static bool hl_room_load(void);
static void hl_hide(int i) {
    if (HL.shown[i] && HL.shown_actor[i] > 0 && HL.off) HL.off(HL.shown_actor[i]);
    HL.shown[i] = false;
    if (HL.o[i].kind == HL_DTHORN && (!HL.o[i].used || HL.drawn_up != hl_up())) hl_room_off();   // (not its fade: gone / no update drawn)
}
static void hl_orbs_drop(int i);
static void hl_sp2_fx_drop(int i);   // (s325 sephtears, sora_totk_seph.h)
static void hl_fx_drop(int i) {   // (LoK s324 boss1: + Dark Thorn's orbs; seph2: + Sephiroth's shots)
    hl_orbs_drop(i);
    hl_sp2_fx_drop(i);
    for (int f = 0; f < HL_FXN; f++)
        if (HL.fxh[i][f] >= 0) {
            if (hl_fx_alive(HL.fxh[i][f])) hl_fx_kill(HL.fxh[i][f]);
            HL.fxh[i][f] = -1;
        }
}
static void hl_remove_all(const char *why) {
    int had = hl_count();
    for (int i = 0; i < HL_MAX; i++) HL.o[i].used = false, hl_hide(i), hl_fx_drop(i);
    if (had) LOG("[heartless] removed %d (%s)", had, why);
    if (had) cl_drop(why);   // (s328 hlgo: a Lingering Will holding the command lock went with them; no lock held = nothing)
}
// (LoK s324 boss1) only the boss (boss_only) or only the Heartless (!boss_only): one key off while the other stays on
static void hl_remove_some(bool boss_only, const char *why) {
    int had = 0;
    for (int i = 0; i < HL_MAX; i++)   // (LoK seph1: !boss_only = the Heartless only, not any boss)
        if (HL.o[i].used && (boss_only ? HL.o[i].kind == HL_DTHORN : !hl_boss_of(HL.o[i].kind))) HL.o[i].used = false, hl_hide(i), hl_fx_drop(i), had++;
    if (had) LOG("[heartless] removed %d (%s)", had, why);
}
static void hl_remove_kind(int kind, const char *why) {   // (LoK s324 seph1) one kind (Sephiroth: seph 0 / "seph clear"; Lingering Will: lw 0 / "lw clear")
    int had = 0;
    for (int i = 0; i < HL_MAX; i++)
        if (HL.o[i].used && HL.o[i].kind == kind) HL.o[i].used = false, hl_hide(i), hl_fx_drop(i), had++;
    if (had) LOG("[heartless] removed %d (%s)", had, why);
    if (had && kind == HL_LWILL) cl_drop(why);   // (s328 hlgo: the lock's only holder went; no lock held = nothing)
}
static int hl_boss_out(void) {   // (LoK s324 boss1) the place of the Dark Thorn out (one at a time), -1 none
    for (int i = 0; i < HL_MAX; i++) if (HL.o[i].used && HL.o[i].kind == HL_DTHORN) return i;
    return -1;
}
static int hl_kind_out(int kind) {   // (s325 lwtears, LoK seph1) the place of the first one of that kind out, -1 none
    for (int i = 0; i < HL_MAX; i++) if (HL.o[i].used && HL.o[i].kind == kind) return i;
    return -1;
}
static int hl_any_boss_out(void) {   // (s325 lwtears, LoK seph1) the place of the boss out (any boss: one at a time), -1 none
    for (int i = 0; i < HL_MAX; i++) if (HL.o[i].used && hl_boss_of(HL.o[i].kind)) return i;
    return -1;
}

static float hl_floor_at(float x, float y, float z, bool *ok) {   // the exe's ray down (m); *ok false = none
    float a[3] = {x, y + 3.0f, z}, b[3] = {x, y - 6.0f, z}, h[3] = {0}, n[3] = {0};
    *ok = HL.ray && HL.ray(a, b, h, n) && n[1] > 0.3f;
    return *ok ? h[1] : y;
}
static void hl_spawn_live(int kind, int n) {
    hl_init();
    if (kind < 0 || kind >= HLB_NKINDS) return;
    const HlKind *kk = &HL_KINDS[kind];
    if (!hl_kind_on(kind)) {   // (LoK s324 boss1: the boss has its own key; seph1: + seph; lw1: + lw)
        LOG("[heartless] spawn ignored: %s is 0 (%s=1)", kind == HL_DTHORN ? "boss" : kind == HL_SEPH ? "seph" : kind == HL_LWILL ? "lw" : "heartless", hl_key_of(kind));
        return;
    }
    if (g_hl_net && !(g_hl_nb_spawn_ok && g_hl_nb_spawn_ok(kind))) { LOG("[heartless] spawn refused: co-op (TOTK_SORA_NET) is on (single player only)"); return; }   // (s325 tcoopboss: + TOTK_SORA_NETBOSS)
    if (!kh2data_ensure()) { LOG("[heartless] spawn refused: no KH2 level table (lvpm) read"); return; }
    if (hl_boss_of(kind)) {   // (LoK s324 boss1) one boss at a time (LoK seph1: any boss)
        int bo = hl_any_boss_out();
        if (bo >= 0) {
            LOG("[heartless] spawn refused: %s is out already (%s clear first)", hl_kind(&HL.o[bo])->name,
                HL.o[bo].kind == HL_SEPH ? "seph" : HL.o[bo].kind == HL_LWILL ? "lw" : "boss");
            return;
        }
        n = 1;
    }
    n = n < 1 ? 1 : n > HL_MAX ? HL_MAX : n;
    int fr = HL_MAX - hl_count();
    if (fr <= 0) { LOG("[heartless] spawn refused: %d Heartless are out already (the most at once)", HL_MAX); return; }
    if (n > fr) n = fr;
    if (kind == HL_DTHORN) hl_room_load();   // (LoK s324 boss3: the chandelier's bake, bossroom 1 only)
    if (!hl_data(kind)) return;
    float to_u = KH_SCALE, ft[3] = {HL.body[0], HL.body[1], HL.body[2]};
    float fx = sinf(S.face), fz = cosf(S.face);
    float tg[3] = {ft[0] / to_u, ft[1] / to_u, ft[2] / to_u};
    int wl = hl_lv(), lv = kind == HL_DTHORN ? hl_dt_level(wl) : kind == HL_SEPH ? HL_SP_LV : kind == HL_LWILL ? HL_LW_LV : wl, made = 0;   // (LoK s324 boss2: the boss's own level rule; seph1 / lw1: KH2's own)
    if (kind == HL_SEPH)
        LOG("[heartless] boss level: Sephiroth KH LV%d = his fight's own level (hb01 HB01_MS601 BattleLevel, from the bake; LoK: KH2's own level, not scaled "
            "with the world level %d)", lv, wl);
    if (kind == HL_LWILL)
        LOG("[heartless] boss level: Lingering Will KH LV%d = enmp 244's own level (V; user s324: KH2's own level, not scaled with the world level %d)", lv, wl);
    if (kind == HL_DTHORN)
        LOG("[heartless] boss level: Dark Thorn KH LV%d = max(KH2's Beast's Castle %d, world level %d + %d) (btlv row 0, V; the +%d GUESS: "
            "KH2's Hollow Bastion %d -> Beast's Castle %d step on the world level)", lv, HL_DT_KH2_LV, wl, HL_DT_KH2_LV - HL_DT_KH2_FIRST,
            HL_DT_KH2_LV - HL_DT_KH2_FIRST, HL_DT_KH2_FIRST, HL_DT_KH2_LV);
    uint32_t seed = (uint32_t)GetTickCount64() * 2654435761u;
    float gap = HL_GROUP_GAP + 2.0f * (HLB.obj_r[kind] - HLB.obj_r[HL_SHADOW]);   // (GUESS, LoK: bigger bodies stand further apart)
    for (int k = 0; k < n; k++) {
        int i = 0;
        while (i < HL_MAX && HL.o[i].used) i++;
        if (i >= HL_MAX || hl_actor(kind, i) <= 0) break;
        hl_hide(i), hl_fx_drop(i);
        float side, ahead;
        hl_group_place(k, n, gap, &side, &ahead);
        ahead += hl_boss_of(kind) ? 800.0f : 500.0f;   // (LoK s324 boss1, GUESS: the boss 8 m away, beyond its 600 cm attack range; any boss)
        float sp[3] = {ft[0] + (fx * ahead + fz * side) * to_u, ft[1], ft[2] + (fz * ahead - fx * side) * to_u};
        bool ok;
        sp[1] = hl_floor_at(sp[0], sp[1], sp[2], &ok);
        float cm[3] = {sp[0] / to_u, sp[1] / to_u, sp[2] / to_u};
        HlObj *o = &HL.o[i];
        seed = seed * 1664525u + 1013904223u;
        hl_spawn(o, kind, cm, S.face + HL_PI, lv, (int)SL_LVPM[lv - 1].hp_mul, seed, &HL_MIK[kind], tg);
        HL.ray_y[i] = sp[1], HL.ray_ok[i] = true, HL.ray_at[i] = 0, HL.hit_swing[i] = -1, HL.blend_t[i] = -1, HL.said_slot[i] = -1;
        LOG("[heartless] spawn #%d: KH2 %s (obj %s, enmp %d, przt %d) at %.2f %.2f %.2f, KH LV%d: HP %d (%d%% of lvpm hp_mul %u), "
            "EXP %d, act %s, draw actor %d", i, kk->name, kk->obj, kk->enmp, kk->przt, sp[0], sp[1], sp[2], lv, o->hp_max, kk->hp_pct,
            (unsigned)SL_LVPM[lv - 1].hp_mul, hl_boss_of(kind) ? 0 : hl_exp_of(kk->exp_pct, (int)SL_LVPM[lv - 1].exp), hl_act_name(o), HL.actor[kind][i]);
        made++;
    }
    LOG("[heartless] spawn: %d of %d %s(s) made, %d out now", made, n, kk->name, hl_count());
}

// ---- sounds + effects (LoK: the install's sfx.bin / fx.bin rows hl_<file>_se<id> / hl_<file>_e<el>, markers hl_<file>_sfx_v1;
// the Shadow's own hl_shadow_se<id> + hl_shadow_dead). Rows not in this install's packs = silent / the stage-1 spark, as LoK.
static int g_hl_se_mark[HL_NKINDS] = {-2, -2, -2, -2, -2, -2};   // (s325 sephtears: + Sephiroth, LoK)
static struct { int kind, key, id; } g_hl_kid[320];   // (LoK s324 boss1: 96 -> 160, Dark Thorn's 31 effects + 17 sounds; seph2: 320, Sephiroth's 53 effects + 24 sounds)
static int g_hl_nkid;
static int hl_kname_id(int kind, int key, bool fx) {   // key = SE id, or -1 - element id for an effect
    for (int i = 0; i < g_hl_nkid; i++) if (g_hl_kid[i].kind == kind && g_hl_kid[i].key == key) return g_hl_kid[i].id;
    char nm[48];
    const char *f = HL_KINDS[kind].file;
    if (fx) snprintf(nm, sizeof nm, "hl_%s_e%d", f, -1 - key);
    else snprintf(nm, sizeof nm, "hl_%s_se%d", f, key);
    if (fx && !HL.fx_find) return -1;
    int id = fx ? HL.fx_find(nm) : sora_sfx_id(nm);
    if (fx && id < 0) return -1;   // (fx: not cached, the pack may come later)
    if (g_hl_nkid < (int)(sizeof g_hl_kid / sizeof *g_hl_kid)) g_hl_kid[g_hl_nkid].kind = kind, g_hl_kid[g_hl_nkid].key = key, g_hl_kid[g_hl_nkid++].id = id;
    return id;
}
static void hl_kse(const HlObj *o, int se, const float at[3], const char *why) {   // a kind's SE by its KH2 id (LoK hl_kse + hl_se_play)
    int kind = o->kind;
    if (se <= 0 || !sora_sfx_ready()) return;
    if (g_hl_se_mark[kind] == -2) {
        char mk[40];
        snprintf(mk, sizeof mk, "hl_%s_sfx_v1", HL_KINDS[kind].file);
        g_hl_se_mark[kind] = sora_sfx_id(mk);
        LOG("[heartless] %s sounds: %s (%s)", HL_KINDS[kind].name, g_hl_se_mark[kind] >= 0 ? "KH2 sounds in sfx.bin" : "not in this sfx.bin (no install step sfx_heartless): silent", mk);
    }
    if (g_hl_se_mark[kind] < 0) return;
    int id = hl_kname_id(kind, se, false);
    if (id < 0) return;
    sora_sfx_play_at(id, 1.0f, at);
    if (g_hl_log) LOG("[heartless] sound hl_%s_se%d (%s)", HL_KINDS[kind].file, se, why);
}
static void hl_se_motion(const HlObj *o, int prev_slot, float prev_clock, float to_u) {   // the Shadow's play-SE triggers (LoK HL_SE_TRIG)
    for (int t = 0; t < HLB.nse_trig; t++)
        if (HLB.se_trig[t].slot == o->slot && hl_trig_crossed(prev_slot, prev_clock, o, HLB.se_trig[t].frame)) {
            float at[3] = {o->pos[0] * to_u, o->pos[1] * to_u, o->pos[2] * to_u};
            char why[40];
            snprintf(why, sizeof why, "motion %d frame %d", o->slot, HLB.se_trig[t].frame);
            hl_kse(o, HLB.se_trig[t].se, at, why);
        }
}
static bool hl_pose_now(int i);
static void hl_bone_u(int i, int bone, float to_u, float out[3]) {
    const HlObj *o = &HL.o[i];
    out[0] = o->pos[0] * to_u, out[1] = (o->pos[1] + o->root_y) * to_u, out[2] = o->pos[2] * to_u;
    if (bone == 0x4000 || bone < 0 || !hl_pose_now(i)) return;
    int nb = HL.bones(hl_aid(i));
    if (bone >= nb) return;
    HlSph s = {0, (int16_t)bone, {0, 0, 0}, 0};
    float c[3];
    hl_sph_world(g_hl_cur + bone * 12, &s, o->pos, o->face, c);
    out[0] = c[0] * to_u, out[1] = (c[1] + o->root_y) * to_u, out[2] = c[2] * to_u;
}
static bool hl_fx_start(int i, int el, bool motion, float to_u, const char *why) {
    HlObj *o = &HL.o[i];
    if (o->kind == HL_SEPH && o->sp_stage < 2) return false;   // (LoK s324 seph2: a stage-1 Sephiroth stays as seph1 made him)
    if (o->kind == HL_LWILL && !o->lw.fxon) return false;      // (s327 seplw, LoK s325 lw3: lwfx 0 = no effect / sound of his; Tears has
                                                               // no lwfx key yet: his PAX rows are in the bake, never started)
    const HlbPax *px = hlb_pax(o->kind, el);
    if (!px) return false;
    float at[3];
    hl_bone_u(i, px->bone, to_u, at);
    if (px->se > 0) hl_kse(o, px->se, at, why);
    if (hl_kname_id(o->kind, -1 - el, true) < 0) {
        if (g_hl_log) LOG("[heartless] %s effect %d (%s): not in this fx.bin", HL_KINDS[o->kind].name, el, why);
        return false;
    }
    char nm[48];
    snprintf(nm, sizeof nm, "hl_%s_e%d", HL_KINDS[o->kind].file, el);
    int f = 0;
    while (f < HL_FXN_OF(o->kind) && HL.fxh[i][f] >= 0 && hl_fx_alive(HL.fxh[i][f])) f++;
    int h = sora_fx_event(nm, at, o->face, to_u);
    if (f < HL_FXN_OF(o->kind)) HL.fxh[i][f] = h, HL.fxel[i][f] = el, HL.fxbone[i][f] = px->bone, HL.fxbound[i][f] = (px->flags & 1) != 0,
                    HL.fxslot[i][f] = o->slot, HL.fxmotion[i][f] = motion && (px->flags & 0x200);
    if (g_hl_log) LOG("[heartless] %s effect %s (%s)", HL_KINDS[o->kind].name, nm, why);
    return h >= 0;
}
static void hl_fx_follow(int i, float to_u) {
    HlObj *o = &HL.o[i];
    for (int f = 0; f < HL_FXN; f++) {
        int h = HL.fxh[i][f];
        if (h < 0) continue;
        if (!hl_fx_alive(h)) { HL.fxh[i][f] = -1; continue; }
        if (HL.fxmotion[i][f] && o->slot != HL.fxslot[i][f]) {
            hl_fx_fade(h, 8);
            HL.fxmotion[i][f] = false, HL.fxbound[i][f] = false;
        }
        if (HL.fxbound[i][f] && HL.fx_move) {
            float at[3];
            hl_bone_u(i, HL.fxbone[i][f], to_u, at);
            HL.fx_move(h, at, o->face);
        }
    }
}
// (LoK s324 seph2) + 13 = voice p1 (Sephiroth stage 2 only; a stage-1 Sephiroth: none of these, as seph1)
static void hl_seph_voice(int i, int v, const char *why);
static void hl_ft_motion(int i, int prev_slot, float prev_clock, float to_u) {   // the bake's own SE (8) / effect (1) triggers
    HlObj *o = &HL.o[i];
    const Mot *m = hl_kmot(o->kind, o->slot);
    if (!m || !m->ft || o->kind == HL_SHADOW) return;
    if (o->kind == HL_SEPH && o->sp_stage < 2) return;
    if (o->kind == HL_LWILL && !o->lw.fxon) return;   // (s327 seplw, LoK s325 lw3: lwfx 0 = his triggers stay silent, as before)
    for (int t = 0; t < m->nft; t++) {
        const uint8_t *e = m->ft + 8 * t;
        uint16_t fr;
        int16_t p1, p2;
        memcpy(&fr, e, 2), memcpy(&p1, e + 4, 2), memcpy(&p2, e + 6, 2);
        if ((e[2] != 8 && e[2] != 1 && !(e[2] == 13 && o->kind == HL_SEPH)) || !hl_trig_crossed(prev_slot, prev_clock, o, fr)) continue;
        char why[40];
        snprintf(why, sizeof why, "motion %d frame %u", o->slot, fr);
        if (e[2] == 13) hl_seph_voice(i, p1, why);
        else if (e[2] == 8) {
            float at[3] = {o->pos[0] * to_u, o->pos[1] * to_u, o->pos[2] * to_u};
            hl_kse(o, p1 * 1000 + p2, at, why);
        } else
            hl_fx_start(i, p1, true, to_u, why);
    }
}
static void hl_death_fx(int i, const float at[3], float to_u) {
    const HlObj *o = &HL.o[i];
    float feet[3] = {o->pos[0] * to_u, o->pos[1] * to_u, o->pos[2] * to_u};
    if (hl_boss_of(o->kind)) {   // (LoK s324 boss1) its dead act starts no effect (V L11975; KH2's event follows): the mod's finish spark (any boss)
        sora_fx_event("hit_finish", at, 0, to_u);
        if (g_hl_log) LOG("[heartless] death effect: hit_finish (%s's dead act has no KH2 effect)", HL_KINDS[o->kind].name);
        return;
    }
    if (o->kind != HL_SHADOW) {   // (LoK heartless3: the dead act's element 2 + its record's SE)
        if (!hl_fx_start(i, 2, false, to_u, "death")) sora_fx_event("hit_finish", at, 0, to_u);
        return;
    }
    bool have = HL.fx_find && HL.fx_find("hl_shadow_dead") >= 0;
    if (have) sora_fx_event("hl_shadow_dead", feet, o->face, to_u);   // (bound to its feet: it stands still while it fades)
    else sora_fx_event("hit_finish", at, 0, to_u);
    hl_kse(o, HL_KINDS[HL_SHADOW].death_se, feet, "death");
    if (g_hl_log) LOG("[heartless] death effect: %s", have ? "KH2 hl_shadow_dead (M_EX020 PAX id 2)" : "hit_finish (no hl_shadow_dead in fx.bin)");
}

// ---- (s324 dttears, LoK s324 boss2) a KH2 boss's first kill: its fight's Get Bonus (sora_bosssave.h BSS_REW, Dark Thorn = bons 3,
// Sora's row, from the bake), given once a save. The flag BS.done goes into the levels sidecar ("bossdone": only once a boss is
// beaten: none = the old sidecar byte for byte) at TotK's next save, and over a hot reload (HL_BS_ENV). LoK keeps it in sora_levels.h,
// read / written whatever the keys: here the sidecar hook + the abilities hook are set at the start whatever the keys too.
// The ability joins the learned list (sora_totk_abil.h abt_order, g_abt_boss_ids: after the chest ones, as LoK ab_order). LoK's story
// rule (Retaliating Slash at LV 2) usually taught it already: then the reward only says so. Max HP +5: NOT applied (LoK: its Max HP
// is BotW's hearts and it has no setter; Tears: TotK's hearts, the same), logged. KH2's own Get Bonus panel: the level-up panel's
// ability line instead (LoK, GUESS look).
#define HL_BS_ENV "SORA_TOTK_BOSS_STATE"
static struct { uint32_t done; bool hooked; } BS;
static void hl_bs_env_save(void) {
    char b[48];
    bss_env_write(b, sizeof b, BS.done);
    SetEnvironmentVariableA(HL_BS_ENV, b);
}
static void hl_bs_out(FILE *f) {   // (the levels sidecar: ,"bossdone":"dthorn=1"; nothing while none is beaten)
    uint32_t d = BS.done & bss_known();
    if (!d) return;
    fprintf(f, ",\"bossdone\":\"");
    bool first = true;
    for (int r = 0; r < BSS_N; r++)
        if (d & bss_bit(r)) fprintf(f, "%s%s=1", first ? "" : ",", BSS_REW[r].name), first = false;
    fprintf(f, "\"");
}
static void hl_bs_in(const char *json, int found, const char *why) {
    uint32_t was = BS.done;
    int bad = 0, r = found ? bss_parse(json, &BS.done, &bad) : -1;
    if (r < 0) BS.done = 0;
#ifndef SORA_TOTK_NO_ABIL
    if (BS.done != was) ABT.gen++, ABT.key = -1;   // (the learned list again at the next abilities tick; none beaten = as before)
#endif
    hl_bs_env_save();
    if (r != -1 || BS.done) LOG("[heartless] %s: bossdone 0x%x (%d name(s)%s)", why, BS.done, r < 0 ? 0 : r, r == -2 ? ", BROKEN line: none used" : bad ? ", some not understood" : "");
}
static int hl_bs_abilities(uint16_t *ids, int max) { return bss_abilities(BS.done, ids, max); }
// (s325 lwtears) sora_totk_drive.h g_dg_boss_ups: the beaten bosses' Drive ups (LoK dg_max: bss_drive_ups(BS.done), whatever the keys).
// LoK compiles BSS_REW; Tears fills it from the bake, read at the start only with a key on: a save that beat Lingering Will with every
// key off now reads the bake once here (no Lingering Will / Sephiroth beaten = never: exactly as before; s327 seplw: + Sephiroth)
static int hl_dg_boss_ups(void) {
    if (!BS.done) return 0;
    if (!HL.bake_read && (BS.done & (bss_bit(BSS_LW) | bss_bit(BSS_SEPH)))) {
        HL.bake_read = true;
        char p[480];
        snprintf(p, sizeof p, "%s/kh2_heartless.json", HL.dir);
        int good = hlb_load(p);
        LOG("[heartless] bossdone 0x%x with every key off: the bake's Get Bonus rows read (%s: %d of %d kinds; Sephiroth %s, Lingering Will %s)", BS.done, p,
            good, HLB_NWANT, HLB.ok[HL_SEPH] ? "Drive +1" : HLB.why[HL_SEPH], HLB.ok[HL_LWILL] ? "Drive +1" : HLB.why[HL_LWILL]);
    }
    return bss_drive_ups(BS.done);
}
static void hl_bs_hook(void) {   // (once: the sidecar key + the abilities hook + the hot reload's value)
    if (BS.hooked) return;
    BS.hooked = true;
    char b[48];
    DWORD n = GetEnvironmentVariableA(HL_BS_ENV, b, sizeof b);
    if (n && n < sizeof b && bss_env_read(b, &BS.done) && BS.done) LOG("[heartless] hot reload: bossdone 0x%x kept", BS.done);
    tl_extra_add("bossdone", hl_bs_out, hl_bs_in);
#ifndef SORA_TOTK_NO_ABIL
    g_abt_boss_ids = hl_bs_abilities;
#endif
}
static void hl_boss_reward(int row) {
    if (row < 0 || row >= BSS_N) return;
    const BssReward *r = &BSS_REW[row];
    if (BS.done & bss_bit(row)) {
        LOG("[heartless] boss reward: %s beaten before in this save (bossdone %s=1): no Get Bonus again", r->kh2, r->name);
        return;
    }
    char ab[96] = "";
    int fresh = 0;
#ifndef SORA_TOTK_NO_ABIL
    uint16_t o0[AB_CAP];
    abm_t had = ab_mask(o0, abt_order(o0));
    for (int k = 0; k < 2; k++) {
        int id = k ? r->item2 : r->item1;
        if (!id) continue;
        bool old = (had & ab_bit(id)) != 0;
        if (!old) fresh = id;
        snprintf(ab + strlen(ab), sizeof ab - strlen(ab), "%s%s (%s)", ab[0] ? ", " : "", abt_name(id), old ? "known already: LoK's story level" : "LEARNED");
    }
#endif
    BS.done |= bss_bit(row);
    hl_bs_env_save();
    if (r->hp)
        LOG("[heartless] boss reward: FIRST KILL of %s = KH2 Get Bonus (bons %d, Sora's row): Max HP +%d (NOT applied: Tears' Max HP is TotK's "
            "hearts), %s; saved flag bossdone %s=1 (the sidecar at TotK's next save)", r->kh2, r->bons, r->hp, ab[0] ? ab : "no ability", r->name);
    else   // (LoK s324 seph1 / lw1: Sephiroth's bons 35, Lingering Will's bons 70 = Drive gauge +1 only, sora_totk_drive.h dg_max through g_dg_boss_ups;
           // the "Drive Gauge Powered Up!" panel line below, LoK seph2)
        LOG("[heartless] boss reward: FIRST KILL of %s = KH2 Get Bonus (bons %d, Sora's row): Drive gauge +%d -> max %d bars, %s; "
            "saved flag bossdone %s=1 (the sidecar at TotK's next save)", r->kh2, r->bons, r->drive, dg_max(), ab[0] ? ab : "no ability", r->name);
#ifndef SORA_TOTK_NO_ABIL
    if (abt_on()) abt_sync("boss reward"), abt_changed();
    else if (TL.on) tl_persist_change();
    if (fresh || r->drive) {   // (LoK: KH2's level-up panel with the ability's line + "bonus_up", as the chest abilities' ch_popup; LoK s324
        // seph2: + KH2's "Drive Gauge Powered Up!" line (sys.bar 0xae4, lvup.bin key drv) for a Drive up, the stat line first)
        bool dl = r->drive && g_tl_lvup_fn && tl_lvup_has_label(TL_LVUP_DRIVE), al = fresh && g_tl_lvup_fn && tl_lvup_has_label(TL_LVUP_ABILITY(fresh));
        if (dl || al) {
            TlLevelUp u = {.level = TL.lv < 1 ? 1 : TL.lv > 99 ? 99 : TL.lv, .n_lines = 0, .name = TL_LVUP_NAME_SORA};
            if (dl) u.line[u.n_lines++] = TL_LVUP_DRIVE;
            if (al) u.line[u.n_lines++] = TL_LVUP_ABILITY(fresh);
            g_tl_lvup_fn(&u);
            int se = sora_sfx_id("bonus_up") >= 0 ? sora_sfx_event("bonus_up", 1.0f) : -1;
            if (dl) LOG("[heartless] boss reward: panel line Drive Gauge Powered Up! (lvup.bin drv)");
            if (al) LOG("[heartless] boss reward: panel shown for %s (SE %d)", abt_name(fresh), se);
            else LOG("[heartless] boss reward: panel SE %d", se);
        }
        if (r->drive && !dl)
            LOG("[heartless] boss reward: no Drive line (%s): log line only", !g_tl_lvup_fn ? "sora_hud_levelup not in this exe" : "no lvup.bin label drv (a Tears bake from s325 sephtears on has it)");
        if (fresh && !al)
            LOG("[heartless] boss reward: no panel (%s): log line only", !g_tl_lvup_fn ? "sora_hud_levelup not in this exe" : "no lvup.bin label");
    }
#else
    if (TL.on) tl_persist_change();
#endif
}

// ---- (s334 tbossbrain) a kill's owner half: Wisdom's kill count, the boss reward, the EXP credit. Only the queued values
// (review334n 1: the place q->i may be empty or reused by the close). Called by hl_pay at once (as before), or at the close.
static void hl_pay_owner(const HlbPay *q) {
    char name[48];
    snprintf(name, sizeof name, "Heartless_%s", q->kname);
    int lv = q->lv;
    unsigned exp = q->exp;
    wl_kill(0);   // (LoK: Wisdom's kill count; no dg_kill / Master / Final: LoK's hl_pay has none; review334n 6: the owner's progress)
    if (q->kind == HL_DTHORN) hl_boss_reward(BSS_DTHORN);   // (LoK s324 boss2)
    if (q->kind == HL_SEPH) hl_boss_reward(BSS_SEPH);       // (LoK s324 seph1)
    if (q->kind == HL_LWILL) hl_boss_reward(BSS_LW);        // (s325 lwtears, LoK lw1)
    if (!TL.on) { LOG("[heartless] KILL %s: no EXP (levels off)", q->kname); return; }
    int x = -1;   // (a one-kill table credit: tl_gain reads its EXP; LoK sl_gain(&c))
    for (int c = 0; c < TL_NC && x < 0; c++) if (!TL.c[c].used) x = c;
    uint32_t id = 0xEA700000u | (uint32_t)q->i;
    if (x >= 0) {
        memset(&TL.c[x], 0, sizeof TL.c[x]);
        TL.c[x].used = TL.c[x].paid = true, TL.c[x].actor = HL_TAG + (uint64_t)q->i, TL.c[x].id = id, TL.c[x].max_life = q->hp_max;
        TL.c[x].kh = (uint8_t)lv, TL.c[x].tab = 1, TL.c[x].pct = (uint8_t)q->hp_pct, TL.c[x].flags = q->boss ? 1 : 0, TL.c[x].exp = (uint16_t)exp;
        snprintf(TL.c[x].name, sizeof TL.c[x].name, "%s", name);
    } else if (!exp) {   // (LoK s324 boss2: a boss = a kill, no EXP; tl_gain's table credit says so, without one: here)
        TL.kills++, tl_persist_change();
        LOG("[heartless] KILL %s: no EXP (boss: a Get Bonus in LoK)", q->kname);
        return;
    } else LOG("[heartless] KILL %s: no free credit slot: lvpm EXP instead (GUESS)", q->kname);
    void (*ok)(int, int) = g_on_kill;
    g_on_kill = NULL;   // (LoK hl_pay: wl_kill above only, no Drive orbs from the kill)
    tl_gain(lv, name, id, q->hp_max, "Heartless");
    g_on_kill = ok;
    if (x >= 0) TL.c[x].used = false;
}
static void hl_pay_wait(const HlbPay *q) {   // (s334 tbossbrain) behind our menu: the owner half waits (16 places; full = the newest dropped)
    HlbPay w = *q;
    w.at_ms = GetTickCount64();
    if (!hlb_payq_push(&HLQ.r, &w)) {
        LOG("[bossbrain] kill pay queue full (%d): %s's owner half (Get Bonus / EXP) DROPPED, not paid over the menu (full drops %u)", HLB_PAYQ_N,
            q->kname, HLQ.r.full_drops);
        return;
    }
    LOG("[bossbrain] pay waits: %s #%d killed behind our menu: its Get Bonus / EXP / Wisdom count wait for the close (%d waiting)", q->kname, q->i, HLQ.r.n);
}
static void hl_payq_drop(const char *why) {
    if (!HLQ.r.n) return;
    int n = hlb_payq_drop(&HLQ.r);
    LOG("[bossbrain] %d waiting kill pay(s) DROPPED: %s (not paid: a boss is not marked beaten and can be won again; all dropped %u)", n, why, HLQ.r.dropped);
}
// ---- the kill: KH2's prize orbs + EXP (LoK hl_pay; Tears: the levels' tl_gain with a table credit = LoK's SlCredit exp)
static void hl_pay(HlObj *o, int i, float to_u) {
    if (g_hl_nb_killed) g_hl_nb_killed(i);   // (s325 tcoopboss: the owner's KILL to the friends)
    const HlKind *k = hl_kind(o);
    int lv = o->level < 1 ? 1 : o->level > 99 ? 99 : o->level;
    unsigned exp = (unsigned)hl_exp_of(k->exp_pct, (int)SL_LVPM[lv - 1].exp);
    if (hl_boss_of(o->kind)) exp = 0;   // (LoK s324 boss2: V enmp 22 EXP 0, not hl_exp_of's 1 minimum; lw1: enmp 244 EXP 0)
    HL.nkills++;
    float at[3] = {o->pos[0] * to_u, o->pos[1] * to_u + 0.3f, o->pos[2] * to_u};
    const uint8_t *pz = k->prize;
    LOG("[heartless] KILL %s: przt %d -> HP %d small + %d big, MP %d + %d, Drive %d + %d, munny %d small + %d medium + %d big orb(s), "
        "EXP %u (lvpm LV%d exp %u x %d%%: GUESS formula)", k->name, k->przt, pz[0], pz[1], pz[5], pz[6], pz[7], pz[8], pz[4], pz[3], pz[2],
        exp, lv, (unsigned)SL_LVPM[lv - 1].exp, k->exp_pct);
    hl_death_fx(i, at, to_u);
    if (ORB.on) {
        for (int n = 0; n < pz[0]; n++) orb_spawn(ORB_HP, 0, 0, at);
        for (int n = 0; n < pz[1]; n++) orb_spawn(ORB_HP, 1, 0, at);
        if (ORB.munny_mode) {   // (GUESS amount, LoK: the mod's small / medium / big orb tiers)
            for (int n = 0; n < pz[4]; n++) orb_spawn(ORB_MUNNY, 0, orb_munny_amt(0), at);
            for (int n = 0; n < pz[3]; n++) orb_spawn(ORB_MUNNY, 0, orb_munny_amt(1), at);
            for (int n = 0; n < pz[2]; n++) orb_spawn(ORB_MUNNY, 1, orb_munny_amt(2), at);
        }
        for (int n = 0; n < pz[5]; n++) orb_spawn(ORB_MP, 0, 0, at);
        for (int n = 0; n < pz[6]; n++) orb_spawn(ORB_MP, 1, 0, at);
        for (int n = 0; n < pz[7]; n++) orb_spawn(ORB_DRIVE, 0, 0, at);
        for (int n = 0; n < pz[8]; n++) orb_spawn(ORB_DRIVE, 1, 0, at);
    }
    // (s334 tbossbrain) the OWNER half (Wisdom's count, the Get Bonus, the EXP) from these values only: behind our menu with
    // TOTK_SORA_NETBOSS_MENUHITS 1 it waits for the close (LoK sora.c:8120: the camp skips the body's pay); else now, as before
    HlbPay q = {.kind = o->kind, .i = i, .lv = lv, .hp_max = o->hp_max, .hp_pct = k->hp_pct, .exp = exp, .boss = hl_boss_of(o->kind)};
    snprintf(q.kname, sizeof q.kname, "%s", k->name);
    if (g_hl_pay_waits && g_hl_pay_waits()) { hl_pay_wait(&q); return; }
    hl_pay_owner(&q);
}

// (s327 hpscale2) the max HP KH2's per-hit Cap / Min read (enmp Max / Min damage per 10000 of max HP): Dark Thorn's OWN KH2 HP
// (both spawns, hl_spawn_live + sora_totk_netboss.h nb_make_puppet: hl_hp_of(enmp HP %, lvpm[level] hp_mul)), never the co-op
// HP scaling extra (sora_totk_netboss.h nb_hpscale_spawn; LoK hpscale: Sora's KH2 damage unchanged). Without that extra it is
// o->hp_max exactly (the lab "boss hp" cut changes hp only); every other kind: o->hp_max, as before.
static int hl_hp_max_dmg(const HlObj *o, int lv) {
    if (o->kind != HL_DTHORN && hl_boss_of(o->kind)) return o->hp_max;   // (s327 hlcoop: + the common Heartless, co-op HP scaling; unscaled = o->hp_max)
    int b = hl_hp_of(hl_kind(o)->hp_pct, (int)SL_LVPM[lv - 1].hp_mul);
    return b > 0 && b < o->hp_max ? b : o->hp_max;
}
// ---- Sora's hit on it (blade / spell): KH2 damage (core hl_dmg_in), the reaction, the death
static void hl_hit_obj(int i, int S_, int power, int boost_pct, int react, int element, int atkp, const float from_u[3], float to_u, const char *src) {
    HlObj *o = &HL.o[i];
    const HlKind *k = hl_kind(o);
    int lv = o->level < 1 ? 1 : o->level > 99 ? 99 : o->level, v = 0;
    int def = SL_LVPM2[lv - 1].def;
    int dmg = hl_dmg_in(S_, def, power, hl_hp_max_dmg(o, lv), k->max_dmg, k->min_dmg, HL_DIFF_DEALT, &v);   // (s327 hpscale2: was o->hp_max)
    if (boost_pct > 0) dmg += (boost_pct * dmg + 99) / 100;
    if (dmg < 1) dmg = 1;
    if (o->kind == HL_SEPH && hl_sp_elem_rate(element) != 100) {   // (LoK s324 seph1) enmp 140's element rates (V bytes; order GUESS)
        int er = hl_sp_elem_rate(element);
        if (er <= 0) {
            LOG("[heartless] HIT %s #%d by %s: element %d does nothing to him (enmp 140 rate 0): no damage, no reaction", k->name, i, src, element);
            return;
        }
        dmg = (dmg * er + 99) / 100;
    }
    if (o->kind == HL_LWILL && hl_lw_elem_rate(element) != 100) {   // (s325 lwtears, LoK lw1) enmp 244's element rates (V bytes: magic 50 %; order GUESS)
        int was = dmg;
        dmg = (dmg * hl_lw_elem_rate(element) + 99) / 100;
        if (dmg < 1) dmg = 1;
        if (g_hl_log) LOG("[heartless] HIT %s #%d by %s: element %d x %d%% (enmp 244): %d -> %d", k->name, i, src, element, hl_lw_elem_rate(element), was, dmg);
    }
    if (g_hl_nb_hit && g_hl_nb_hit(i, dmg, react, element, atkp, from_u)) return;   // (s325 tcoopboss: a friend's boss: its owner applies it)
    float from[3] = {from_u[0] / to_u, from_u[1] / to_u, from_u[2] / to_u}, tg[3] = {HL.body[0] / to_u, HL.body[1] / to_u, HL.body[2] / to_u};
    int before = o->hp;
    hl_take_hit_ex(o, HL_MI_OF(o), dmg, react, element, atkp, from, tg);
    int ev = o->ev;
    HL.nhits_in++;
    if (g_hl_log)
        LOG("[heartless] HIT %s #%d by %s: S %d - Def %d = V %d (Cap %d%%, Min %d%% of max HP) x Power %d%s = KH %d: HP %d -> %d / %d, "
            "reaction %d (class %d), element %d%s%s", k->name, i, src, S_, def, v, k->max_dmg / 100, k->min_dmg / 100, power, boost_pct ? " +boost" : "", dmg,
            before, o->hp, o->hp_max, react, hl_react_class(react), element,
            ev & HLE_HURT ? o->slot == HLM_BLOW_F || o->slot == HLM_BLOW_B ? ": blow" : ": flinch" : ev & HLE_HITBACK ? ": hitback (pushed, keeps its act)" : "",
            ev & HLE_FX ? ", ANGRY (HP under 40%: act angry, effect 10)" : "");
    if (ev & HLE_FX) hl_fx_start(i, o->fx_req, false, to_u, "angry");
    if (ev & HLE_KILLED) hl_pay(o, i, to_u);
}

// its GUARD stopped Sora's blade: KH2 bounces the blade as off a wall (Tears: sora_totk_repel.h repel_try's motion / push /
// clank / spark, LoK hl_repel_do), in hl_late
static void hl_repel_do(void) {
    if (!HL.rp_on) return;
    HL.rp_on = false;
    if (A.special == SP_REPEL) return;
    bool air = A.air;
    RP.swing = A.swing + 1;
    A.hit = true;
    if (A.d74 > 0) A.d74--;
    int m = air ? REPEL_AIR_MOT : REPEL_GROUND_MOT;
    const Mot *mo = mot_of(m);
    if (mo) {
        S.motion = m, S.clock = 0, S.mot = mo, S.hold = false, g_gblend = -1;
        A.special = SP_REPEL, A.swing++, A.win_said = 0;
        sfx_motion(-1, 0);
    } else A.special = SP_NONE, A.after = true;
    RP.push = 5.0f;
    kf_refresh();
    KF.blade = 0;
    const char *nm = KF.on ? kf_name("hit_guard") : "hit_guard";
    int se = kf_wall_play(HL.rp_atkp, HL.rp_at, KF.botw);
    int fx = sora_fx_event(nm, HL.rp_at, S.face, KH_SCALE);
    LOG("[heartless] Sora's blade deflected (atkp %d): repel motion %d%s, push 5, clank voice %d, spark %s fx %d", HL.rp_atkp, m,
        mo ? "" : " (not baked: push only)", se, nm, fx);
}

// sora_totk_hits.h g_hit_extra: the Heartless the blade swept this update (LoK hl_blade, after the enemy loop)
static int hl_blade(const SoraTotkHit *c, const float prev[6], const float now[6], bool wpn) {
    const HitWin *win = c->win;
    if (!hl_on() || !win || !win->power || !hl_any()) return 0;
    float to_u = KH_SCALE;
    int blade = c->window >= 32, w = c->window, hits = 0;
    for (int i = 0; i < HL_MAX; i++) {
        HlObj *o = &HL.o[i];
        if (!hl_hittable(o)) continue;
        if (HL.hit_swing[i] == c->swing && HL.hit_win[i] == w && HL.hit_blade[i] == blade) continue;   // (one hit per window)
        const HlKind *k = hl_kind(o);
        float e[3] = {o->pos[0] * to_u, o->pos[1] * to_u, o->pos[2] * to_u}, wrad = win->pad[0] * 2.0f * to_u;
        float hx = e[0] - c->feet[0], hz = e[2] - c->feet[2];
        float reach = 6 + wrad + (k->body_r - HL_KINDS[HL_SHADOW].body_r) * to_u;
        if (hx * hx + hz * hz > reach * reach) continue;
        if (g_hit_wall_hides) {   // (LoK wall_hides)
            SoraTotkEnemy fe;
            memset(&fe, 0, sizeof fe);
            fe.actor = HL_TAG + (uint64_t)i, memcpy(fe.pos, e, sizeof fe.pos), snprintf(fe.name, sizeof fe.name, "Heartless_%s", k->name);
            if (g_hit_wall_hides(&fe)) continue;
        }
        bool hit = wpn ? sweep_hits_rh(prev, now, e, k->body_r * to_u, k->body_h * to_u) : kbt_reach_hit(win, blade, prev, now, e, k->body_r * to_u, k->body_h * to_u, wrad);
        if (!hit) continue;
        HL.hit_swing[i] = c->swing, HL.hit_win[i] = w, HL.hit_blade[i] = blade;
        float from[3] = {c->feet[0], c->feet[1], c->feet[2]};
        const float *at = now + 3;
        float fcm[3] = {from[0] / to_u, from[1] / to_u, from[2] / to_u};
        int gd = hl_guard_blocks(o, fcm, HL_AT_NORMAL);   // (its GUARD first: Sora's blade rows = Type 0, guarded)
        if (gd) {
            HL.nguarded++;
            if (!HL.rp_on && blade == 0) HL.rp_on = true, HL.rp_atkp = win->atkp, memcpy(HL.rp_at, at, sizeof HL.rp_at);
            LOG("[heartless] %s #%d GUARD (atkp %d): Sora's blade (atkp %d) from its %s deflected, no damage%s", k->name, i, gd, win->atkp,
                hl_guard_window(o) ? "spin wind-up (any side)" : "front", blade == 0 ? ": Sora repels" : "");
            continue;
        }
        int S_ = tl_sora_str() + kbt_key_str() + (g_hit_str_hook ? g_hit_str_hook() : 0);   // (KH2 S: Str + Keyblade Str + Berserk / Mickey)
        int b = g_hit_dmg_hook ? g_hit_dmg_hook(win->kind, 1000) : 1000;   // (Combo Boost / Air Combo Boost as a percent over 100)
        int boost = b > 1000 ? (b - 1000 + 9) / 10 : 0;
        if (g_kbfx_hit) g_kbfx_hit(at, e, win->kind, win->atkp, blade);   // (the Keyblade's own spark + hit sound, LoK kbfx_name + kbse_hit)
        else sora_fx_hit(at, win->kind != 0);
        dg_hit(win->atkp);   // (KH2 hit_dealt: Drive; LoK hl_blade: no Valor EXP)
        hits++;
        char src[48];
        snprintf(src, sizeof src, "blade (slot %d window %d atkp %d)", c->slot, w, win->atkp);
        o->in_finish = win->kind != 0;
        hl_hit_obj(i, S_, win->power, boost, win->reaction, 0, win->atkp, from, to_u, src);
        o->in_finish = false;
    }
    return hits;
}
// sora_totk_magic.h g_mg_extra: Fire / Blizzard / Thunder (kind 0..2) on a cylinder r around c, its feet between lo and hi (m)
static bool hl_spell(int kind, int power, const float c[3], float r, float lo, float hi) {
    if (!hl_on() || kind < 0 || kind > 2 || !hl_any()) return false;
    float to_u = KH_SCALE;
    bool any = false;
    for (int i = 0; i < HL_MAX; i++) {
        HlObj *o = &HL.o[i];
        if (!hl_hittable(o)) continue;
        float e[3] = {o->pos[0] * to_u, o->pos[1] * to_u, o->pos[2] * to_u};
        float rr = r + (hl_kind(o)->body_r - HL_KINDS[HL_SHADOW].body_r) * to_u;
        float dx = e[0] - c[0], dz = e[2] - c[2], dy = e[1] - c[1];
        if (dx * dx + dz * dz > rr * rr || dy < lo || dy > hi) continue;   // (LoK du_body_near)
        static const int ROW[3] = {502, 248, 250};
        int react = 3, kb1 = 0, kb2 = 0;
        ah_atkp(ROW[kind], &react, &kb1, &kb2);
        int b = g_spell_dmg_hook ? g_spell_dmg_hook(kind, 1000) : 1000;   // (the element Boosts, LoK AB_ELEMENT_UP)
        int boost = b > 1000 ? (b - 1000 + 9) / 10 : 0;
        static const char *const FX[3] = {"fire_hit", "blizzard_hit", "thunder_hit"};
        float at[3] = {e[0], e[1] + 0.6f, e[2]};
        sora_fx_event(FX[kind], at, 0, to_u);
        static const char *const NM[3] = {"Fire", "Blizzard", "Thunder"};
        hl_hit_obj(i, mg_mag() + kbt_key_mag(), power, boost, react, kind + 1, ROW[kind], c, to_u, NM[kind]);   // (PierceArmor: no guard)
        any = true;
    }
    return any;
}
static bool hl_thunder_aim(uint64_t target, float at[3]) {   // (g_mg_aim) the bolt goes where the locked Heartless stands
    if (!hl_on() || target < HL_TAG || target >= HL_TAG + HL_MAX) return false;
    HlObj *o = &HL.o[target - HL_TAG];
    if (!hl_hittable(o)) return false;
    at[0] = o->pos[0] * KH_SCALE, at[1] = o->pos[1] * KH_SCALE, at[2] = o->pos[2] * KH_SCALE;
    return true;
}
// sora_totk_target.h g_tgt_extra: a Heartless is a target like LoK's duel opponent (Target.duel; its HP as a percent)
static int hl_targets(const float p[3], Target *out, int32_t *mx, int max) {
    if (!hl_on() || !hl_any()) return 0;
    float to_u = KH_SCALE;
    int m = 0;
    for (int i = 0; i < HL_MAX && m < max; i++) {
        HlObj *o = &HL.o[i];
        if (!hl_hittable(o)) continue;
        const HlKind *k = hl_kind(o);
        Target *t = &out[m];
        memset(t, 0, sizeof *t);
        int pct = o->hp_max > 0 ? (100 * o->hp + o->hp_max - 1) / o->hp_max : 0;
        t->actor = HL_TAG + (uint64_t)i, t->id = 0xEA700000u | (uint32_t)i, t->life = pct < 1 ? 1 : pct > 100 ? 100 : pct, t->duel = true;
        t->d[0] = (o->pos[0] * to_u - p[0]) / to_u, t->d[1] = (o->pos[2] * to_u - p[2]) / to_u;
        t->dy = -((o->pos[1] * to_u - p[1]) / to_u + (hl_boss_of(o->kind) ? k->part_h : KH_SORA_PART_H));   // (LoK s324 boss1: its TARGET part height, GUESS; seph1: any boss)
        t->hd = sqrtf(t->d[0] * t->d[0] + t->d[1] * t->d[1]);
        t->radius = k->part_r, t->height = k->part_r;
        mx[m++] = 100;
    }
    return m;
}
// sora_totk_hurt.h g_hurt_ext: a fresh claw hit (<= 400 ms) = a hit (not a damage-over-time tick) from the Heartless' side
static bool hl_hurt_ext(const float feet[3], char *who, int n, bool *front) {
    if (!hl_on() || !HL.front_at || GetTickCount64() > HL.front_at + HL_FRONT_MS) return false;
    float d = (HL.front_from[0] - feet[0]) * sinf(S.face) + (HL.front_from[2] - feet[2]) * cosf(S.face);
    *front = d >= 0;   // (LoK du_from_front)
    snprintf(who, (size_t)n, "a Heartless' attack: %s", *front ? "in front" : "behind");
    return true;
}

// ---- its attack on Link: the victim rules (Guard window facing it, Reflect, invulnerable frames, Aerial Dodge, a party Limit:
// LoK du_victim_why -> Tears guard.h), KH2's enemy damage (lvpm Str at its level vs Sora's Defense, atkp Power), 1 KH2 HP = 1
// quarter heart (LoK, s270). Damage >= life: life 0 = TotK's own death -> its GameOver (a watch puts 1 back if none follows).
enum { HLB_NONE, HLB_GUARD, HLB_REFLECT, HLB_INV, HLB_ADODGE, HLB_LIMIT };
static int hl_victim_why(const float from[3], bool *front) {
    *front = (from[0] - HL.body[0]) * sinf(S.face) + (from[2] - HL.body[2]) * cosf(S.face) >= 0;
    bool reflect = g_guard_reflect_up && g_guard_reflect_up();
    bool adodge = g_bdodge > 0 && g_adblock && g_guard_on > 0 && S.motion == MOT_AIR_DODGE;
    return GU.on && guard_window() && *front ? HLB_GUARD : reflect ? HLB_REFLECT : GU.inv > 0 || RO.inv > 0 ? HLB_INV : adodge ? HLB_ADODGE
         : pl_invuln() ? HLB_LIMIT : HLB_NONE;
}
static const char *hl_block_name(int why) {
    return why == HLB_GUARD ? "Guard" : why == HLB_REFLECT ? "Reflect" : why == HLB_INV ? "invulnerable frames"
         : why == HLB_ADODGE ? "invulnerable frames (Aerial Dodge block)" : why == HLB_LIMIT ? "Limit" : "none";
}
// (LoK s324 boss1) orb >= 0: Dark Thorn's dark orb k (w NULL; from = the orb, the orb ends, the slam's state untouched)
// (LoK s324 boss3) orb == HL_HIT_ROOM: a ballroom act's hit (w NULL; from = g_hl_room_from cm). Returns the block (HLB_*; HLB_NONE =
// it landed or nothing happened, -1 = no hit at all)
#define HL_HIT_ROOM (-2)
static float g_hl_room_from[3];
static int hl_atk_hit_ex(int i, const HlWin *w, const HlAtkp *ap, const char *what, float to_u, int orb);
static void hl_atk_hit(int i, const HlWin *w, const HlAtkp *ap, const char *what, float to_u) { hl_atk_hit_ex(i, w, ap, what, to_u, -1); }
static int hl_atk_hit_ex(int i, const HlWin *w, const HlAtkp *ap, const char *what, float to_u, int orb) {
    HlObj *o = &HL.o[i];
    const HlKind *k = hl_kind(o);
    if (!ap || !ap->id) return -1;   // (LoK boss3: + a 0 row = an unfilled host table)
    uint64_t now = GetTickCount64();
    int32_t life = -1, lmax = -1;
    if (sora_totk_link_life(&life, &lmax) != 1 || life <= 0) return -1;
    float from[3] = {o->pos[0] * to_u, o->pos[1] * to_u, o->pos[2] * to_u};
    if (!w && orb == -1) from[0] = o->shock_c[0] * to_u, from[1] = o->shock_c[1] * to_u, from[2] = o->shock_c[2] * to_u;
    if (orb == HL_HIT_ROOM) from[0] = g_hl_room_from[0] * to_u, from[1] = g_hl_room_from[1] * to_u, from[2] = g_hl_room_from[2] * to_u;
    if (orb >= 0) from[0] = o->orb[orb].p[0] * to_u, from[1] = o->orb[orb].p[1] * to_u, from[2] = o->orb[orb].p[2] * to_u;
    bool front;
    int lv = o->level < 1 ? 1 : o->level > 99 ? 99 : o->level, v = 0;
    const SlLvpm2 *e = &SL_LVPM2[lv - 1];
    int slv = TL.on && tl_rule_lv() >= 1 && tl_rule_lv() <= 99 ? tl_rule_lv() : 1;   // (LoK sl_lv)
    int def = TL_LV[slv - 1].def + gr_shield_bonus() + (g_hd_defender ? hd_def_add(hd_has(HD_DEFENDER_ID), life, lmax) : 0);
    int dmg = hl_dmg_out(e->str, e->min_str, e->max_str, def, ap->power, HL_DIFF_TAKEN, &v);
    int dc = g_hd_dmgctl ? hd_dmgctl(hd_has(HD_DMGCTL_ID), life, lmax, 100) : 100;   // (Damage Control: 100 = unchanged)
    if (dc != 100) dmg = (dmg * dc + 99) / 100, dmg = dmg < 1 ? 1 : dmg;
    int why = hl_victim_why(from, &front);
    if (g_hl_behind) why = HLB_NONE;   // (s334 tbossbrain, LoK sora_nopause.h:33-38: behind his menu Link has no pad: no Guard / Reflect / i-frames / Limit; no guard_block)
    if (w) hl_attack_hit(o, w);
    else if (orb >= 0) hl_dt_orb_end(o, orb);   // (LoK s324 boss1: its hit ends it, V; GUESS: a block too)
    else if (orb == -1) o->shock_hit = true;
    if (why == HLB_GUARD && ap->type == HL_AT_PIERCE) why = HLB_NONE;   // (GUESS, LoK: a PierceArmor attack goes through Guard)
    if (why != HLB_NONE) {
        guard_block(dmg, "Heartless attack", why == HLB_GUARD);   // (LoK du_victim_block: the block's spark + clang / Reflect / the swallow)
        HL.nblocked++;
        bool refl = w && (why == HLB_GUARD || why == HLB_REFLECT);
        if (refl) hl_reflected(o, HL_MI_OF(o), w);
        LOG("[heartless] %s's %s (atkp %d) blocked: %s%s", k->name, what, ap->id, hl_block_name(why),
            refl && ap->refl > 0 ? ": it recoils (ReflectedMotion)" : refl ? " (no recoil: ReflectedMotion 0)" : "");
        return why;
    }
    if (!g_hl_claw) { if (g_hl_log) LOG("[heartless] %s's %s (atkp %d) reached Link: hlclaw 0, no damage", k->name, what, ap->id); return HLB_NONE; }
    if (hl_god()) { if (g_hl_log) LOG("[heartless] %s's %s (atkp %d) reached Link: god mode (Debug Menu), no damage", k->name, what, ap->id); return HLB_NONE; }   // (LoK s324 seph2)
    bool kill = dmg >= life;
    if (g_hl_behind) {   // (s334 tbossbrain, LoK sora_nopause.h:37-38: a blow behind the menu never takes the last quarter heart)
        int nl = hlb_floor_life(life, dmg);
        if (nl >= life) {   // (life 1: nothing written, no front / hit count / landed callback (no capture), no kill time)
            HLQ.floored++;
            LOG("[bossbrain] %s's %s (atkp %d) reached Link behind his menu at life %d: nothing (never the last quarter heart; %u so far)", k->name,
                what, ap->id, life, HLQ.floored);
            return HLB_NONE;
        }
        kill = false, dmg = life - nl;
        HLQ.blows++, HLQ.hurt_armed = true;
    }
    int set = sora_totk_link_set_life(kill ? 0 : life - dmg);
    if (set < 0) { LOG("[heartless] %s hit: the life write was refused (life %d)", what, life); return HLB_NONE; }
    // (s325 tcoop03f, tcoop05b's duel fix) LoK sora_guard.h refunds a drop only when BotW's own hit counter moved: never this
    // write. Tears' guard_hit_tick gives back any drop while the Guard is armed (a claw from behind / PierceArmor with the
    // window open): move its baseline, or the claw that got through is refunded at the next update
    if (GU.life > 0) GU.life = kill ? 0 : life - dmg;
    memcpy(HL.front_from, from, sizeof from), HL.front_at = now;
    HL.nhits_out++;
    if (orb >= 0)
        LOG("[heartless] %s HIT Link (%s #%d, atkp %d element %d, orb %d): Str %d - Def %d = V %d [%d, %d] x Power %d = %d -> life %d -> %d%s",
            what, k->name, i, ap->id, ap->element, orb, e->str, def, v, e->min_str > 1 ? e->min_str : 1, e->max_str, ap->power,
            dmg, life, kill ? 0 : life - dmg, kill ? ": KILLED (TotK's death -> its GameOver)" : "");
    else if (w)
        LOG("[heartless] %s HIT Link (%s #%d, atkp %d, window %d..%d of motion %d): Str %d - Def %d = V %d [%d, %d] x Power %d = %d -> life %d -> %d%s",
            what, k->name, i, ap->id, w->f0, w->f1, w->slot, e->str, def, v, e->min_str > 1 ? e->min_str : 1, e->max_str, ap->power,
            dmg, life, kill ? 0 : life - dmg, kill ? ": KILLED (TotK's death -> its GameOver)" : front ? " (front)" : " (back)");
    else if (orb == HL_HIT_ROOM)   // (LoK s324 boss3)
        LOG("[heartless] %s HIT Link (%s #%d, atkp %d, from %.0f %.0f %.0f cm): Str %d - Def %d = V %d [%d, %d] x Power %d = %d -> life %d -> %d%s",
            what, k->name, i, ap->id, g_hl_room_from[0], g_hl_room_from[1], g_hl_room_from[2], e->str, def, v, e->min_str > 1 ? e->min_str : 1,
            e->max_str, ap->power, dmg, life, kill ? 0 : life - dmg, kill ? ": KILLED (TotK's death -> its GameOver)" : "");
    else
        LOG("[heartless] %s HIT Link (%s #%d, atkp %d Type PierceArmor, ring r %.0f cm): Str %d - Def %d = V %d [%d, %d] x Power %d = %d -> life %d -> %d%s",
            what, k->name, i, ap->id, hl_shock_r(o), e->str, def, v, e->min_str > 1 ? e->min_str : 1, e->max_str, ap->power,
            dmg, life, kill ? 0 : life - dmg, kill ? ": KILLED (TotK's death -> its GameOver)" : "");
    if (kill) HL.kill_ms = now;
    if (w) {   // its act's "my attack hit" callback (the Large Body's dash / curl, V)
        int a0 = o->act;
        float tg[3] = {HL.body[0] / to_u, HL.body[1] / to_u, HL.body[2] / to_u};
        hl_attack_landed(o, HL_MI_OF(o), tg);
        if (o->act != a0) LOG("[heartless] %s #%d: its %s landed: act %s -> %s (V act callback)", k->name, i, what, HL_ACT_NAME[a0], hl_act_name(o));
    }
    return HLB_NONE;
}
static void hl_kill_watch(void) {
    if (!HL.kill_ms) return;
    int32_t life = -1, mx = -1;
    sora_totk_link_life(&life, &mx);
    // (LoK: life back / g_go_screen / g_loading / BotW's death ragdoll 2. TotK's death plays as an event first (hlA run: world
    // flags 0 -> 1 "event" at once, its GameOver_00 screen only after > 3 s), so the event stands in for the ragdoll: GUESS)
    if (life != 0 || GOV.screen || (sora_totk_world_flags() & (SORA_WORLD_LOADING | SORA_WORLD_EVENT))) {
        LOG("[heartless] Link's life write: %s", life != 0 ? "over (life back / no Link)" : "led to TotK's death");
        HL.kill_ms = 0;
        return;
    }
    if (GetTickCount64() - HL.kill_ms < HL_KILL_WAIT_MS) return;
    HL.kill_ms = 0;
    if (sora_totk_link_set_life(1) >= 0) LOG("[heartless] life 0 for %d ms and no TotK death -> life 1 back", HL_KILL_WAIT_MS);
}

// ---- its bones this update (once per update a place: the claw spheres + bound effects share it), before hl_draw reuses g_hl_cur
static bool hl_pose_now(int i) {
    if (HL.pose_up[i] == hl_up() && HL.pose_i == i) return true;
    HlObj *o = &HL.o[i];
    int id = hl_aid(i), nb = id > 0 ? HL.bones(id) : 0;
    if (nb <= 0 || nb > HL_MAXB || o->slot < 0 || !HL.slot_pose(id, o->slot, o->clock, g_hl_cur)) return false;
    HL.pose_up[i] = hl_up(), HL.pose_i = i;
    return true;
}
static bool hl_claw_reaches(int i, const HlWin *w, float to_u, float *best_d) {
    HlObj *o = &HL.o[i];
    const HlKind *k = hl_kind(o);
    *best_d = -1;
    if (!hl_pose_now(i)) return false;
    int nb = HL.bones(hl_aid(i));
    float feet[3] = {HL.body[0] / to_u, HL.body[1] / to_u, HL.body[2] / to_u};
    float body[3] = {o->pos[0], o->pos[1] + o->root_y, o->pos[2]};
    bool hit = false;
    for (int s = 0; s < k->nsph; s++) {
        const HlSph *sp = &k->sph[s];
        if (sp->group != w->group) continue;
        float c[3];
        if (sp->bone == 0x4000 && hl_boss_of(o->kind)) {   // (LoK s324 boss1) a sphere on the obj origin (LoK seph1: any boss)
            hl_sph_origin(sp, body, o->face, c);
            float dx = c[0] - feet[0], dy = c[1] - (feet[1] + KH_SORA_PART_H), dz = c[2] - feet[2], d = sqrtf(dx * dx + dy * dy + dz * dz);
            if (*best_d < 0 || d < *best_d) *best_d = d;
            if (hl_sph_hits(c, sp->r, feet, KH_SORA_PART_H, KH_SORA_PART_R)) hit = true;
            continue;
        }
        if (sp->bone >= nb) continue;
        hl_sph_world(g_hl_cur + sp->bone * 12, sp, body, o->face, c);
        float dx = c[0] - feet[0], dy = c[1] - (feet[1] + KH_SORA_PART_H), dz = c[2] - feet[2], d = sqrtf(dx * dx + dy * dy + dz * dz);
        if (*best_d < 0 || d < *best_d) *best_d = d;
        if (hl_sph_hits(c, sp->r, feet, KH_SORA_PART_H, KH_SORA_PART_R)) hit = true;
    }
    if (o->kind == HL_DTHORN)   // (LoK s324 boss1) its cylinder (the round 210, group 2)
        for (size_t s = 0; s < sizeof HL_DTHORN_CYL / sizeof *HL_DTHORN_CYL; s++) {
            if (HL_DTHORN_CYL[s].group != w->group) continue;
            float d;
            if (hl_cyl_hits(&HL_DTHORN_CYL[s], body, feet, KH_SORA_PART_H, KH_SORA_PART_R, &d)) hit = true;
            if (*best_d < 0 || d < *best_d) *best_d = d;
        }
    if (o->kind == HL_LWILL)   // (s328 lwsh, LoK s325 lw2) his cylinder (B_EX420.mdlx coll: group 29 = 214's wind-up, atkp 2021; the bake's "cyl")
        for (size_t s = 0; s < sizeof HL_LW_CYL / sizeof *HL_LW_CYL; s++) {
            if (HL_LW_CYL[s].group != w->group) continue;
            float d;
            if (hl_cyl_hits(&HL_LW_CYL[s], body, feet, KH_SORA_PART_H, KH_SORA_PART_R, &d)) hit = true;
            if (*best_d < 0 || d < *best_d) *best_d = d;
        }
    (void)to_u;
    return hit;
}
// the floor under it: the exe's ray (one per update for all of them; each moving every 3 updates, standing every 30)
static void hl_floor(int i, float to_u) {
    HlObj *o = &HL.o[i];
    unsigned up = hl_up();
    bool moving = o->slot == HLM_RUN || o->shadow_move || o->slot == HLM_CRAW_R || o->slot == HLM_CRAW_L || o->nocontrol;
    if (o->kind != HL_SHADOW) moving = o->nocontrol || o->dive || o->push > 0 || (o->slot != HLM_IDLE && o->slot != HLM_FOOTWORK);
    if (HL.ray_ok[i] && up - HL.ray_at[i] < (moving ? 3u : 30u)) return;
    if (HL.ray_up == up && HL.ray_ok[i]) return;
    HL.ray_up = up, HL.ray_at[i] = up;
    float x = o->pos[0] * to_u, z = o->pos[2] * to_u, y = HL.ray_y[i];
    bool ok;
    float fy = hl_floor_at(x, y - 1.0f, z, &ok);   // (LoK: from 2 m above to 6 m below its last floor)
    if (ok) HL.ray_y[i] = fy;
    else if (hypotf(x - HL.body[0], z - HL.body[2]) < 8.0f) HL.ray_y[i] = HL.body[1];   // (no hit: Sora's floor near him)
    HL.ray_ok[i] = true;
}
static void hl_draw(HlObj *o, int i, float kh, float to_u) {
    int id = hl_aid(i), nb = id > 0 ? HL.bones(id) : 0;
    if (id <= 0) return;
    if (HL.shown[i] && HL.shown_actor[i] != id) hl_hide(i);
    if (o->hidden || o->alpha < HL_OFF_ALPHA) { hl_hide(i); return; }
    float at[3] = {o->pos[0] * to_u, (o->pos[1] + o->root_y) * to_u, o->pos[2] * to_u};
    HL.shadow(id, HL.ray_y[i], 0.55f);   // (LoK blob_str(0.55), as sora_totk_party.h)
    HL.shown_actor[i] = id;
    bool can = nb > 0 && nb <= HL_MAXB && HL.world && o->blend_n > 0 && o->from_slot >= 0;
    if (can && o->mot_new) can = HL.slot_pose(id, o->from_slot, o->from_clock, g_hl_from);
    float *bt = &HL.blend_t[i];
    if (o->mot_new) *bt = can ? 0 : -1;
    if (*bt >= 0 && can && HL.slot_pose(id, o->slot, o->clock, g_hl_cur)) {
        HL.pose_up[i] = 0;
        *bt += kh;
        float w = *bt / o->blend_n;
        if (w >= 1.0f) *bt = -1;
        else {
            for (int k = 0; k < nb; k++) {
                float *d = g_hl_cur + k * 12, *a2 = g_hl_from + k * 12, len[3];
                for (int r = 0; r < 3; r++) {
                    float la = sqrtf(v3dot(a2 + 3 * r, a2 + 3 * r)), lb = sqrtf(v3dot(d + 3 * r, d + 3 * r));
                    len[r] = la + (lb - la) * w;
                }
                for (int j = 0; j < 12; j++) d[j] = a2[j] + (d[j] - a2[j]) * w;
                ortho_rows(d, len);
            }
            HL.world(id, g_hl_cur, at, o->face, to_u);
            HL.shown[i] = true;
            return;
        }
    }
    HL.pose(id, o->slot, o->clock, at, o->face, to_u);
    HL.shown[i] = true;
}

#include "sora_totk_bossroom.h"   // (s324 dttears: Dark Thorn's orbs + LoK's sora_boss_room_glue.h, the ballroom acts)
#include "sora_totk_seph.h"       // (s325 sephtears: Sephiroth's glue, LoK's sora_boss_seph_glue.h + sora_boss_seph2_glue.h)

// ---- the Debug Menu rows (LoK hl_dbm / hl_dbm_run): which 0 Shadow, 1 Clear, 2 Soldier, 3 Large Body, (s324 dttears) 4 Dark Thorn
// (its own key boss; Clear Heartless works with either key, LoK boss1), (s325 sephtears) 5 Sephiroth (its own key seph, LoK seph1),
// (s325 lwtears) 6 Lingering Will (its own key lw, LoK lw1); -1 refused, 0 Go, 1 queued
static const char *const HL_DBM_NAME[7] = {"Spawn Shadow", "Clear Heartless", "Spawn Soldier", "Spawn Large Body", "Spawn Dark Thorn", "Spawn Sephiroth",
                                           "Spawn Lingering Will"};
static int hl_dbm(int which, int val, bool set, const char *why) {
    if (which < 0 || which > 6) return 0;
    hl_init();
    int q = which + 1;
    bool on = which == 6 ? g_lw != 0 : which == 5 ? g_seph != 0 : which == 4 ? g_boss != 0 : which == 1 ? hl_on() : g_heartless != 0;   // (boss 0: exactly the old rule)
    if (set) {
        if (!on && val > 0) {
            LOG("[heartless] Debug Menu %s: refused, %s is 0 (%s)", HL_DBM_NAME[which], which == 6 ? "lw" : which == 5 ? "seph" : which == 4 ? "boss" : "heartless", why);
            return -1;
        }
        if (val > 0) HL.dbm_q = q, LOG("[heartless] Debug Menu %s: on the menu's close (%s)", HL_DBM_NAME[which], why);
        else if (HL.dbm_q == q) HL.dbm_q = 0, LOG("[heartless] Debug Menu %s: called off (%s)", HL_DBM_NAME[which], why);
    }
    return !on ? -1 : HL.dbm_q == q;
}
static void hl_dbm_run(void) {
    int q = HL.dbm_q;
    HL.dbm_q = 0;
    if (q == 1) LOG("[heartless] Debug Menu Spawn Shadow: a group of %d", g_hl_group), hl_spawn_live(HL_SHADOW, g_hl_group);
    else if (q == 2) hl_remove_all("Debug Menu Clear Heartless");
    else if (q == 3) LOG("[heartless] Debug Menu Spawn Soldier: a group of %d", HL_GROUP_KIND[HL_SOLDIER]), hl_spawn_live(HL_SOLDIER, HL_GROUP_KIND[HL_SOLDIER]);
    else if (q == 4) LOG("[heartless] Debug Menu Spawn Large Body: a group of %d", HL_GROUP_KIND[HL_LBODY]), hl_spawn_live(HL_LBODY, HL_GROUP_KIND[HL_LBODY]);
    else if (q == 5) LOG("[heartless] Debug Menu Spawn Dark Thorn"), hl_spawn_live(HL_DTHORN, 1);   // (LoK s324 boss1)
    else if (q == 6) LOG("[heartless] Debug Menu Spawn Sephiroth"), hl_spawn_live(HL_SEPH, 1);      // (LoK s324 seph1)
    else if (q == 7) LOG("[heartless] Debug Menu Spawn Lingering Will"), hl_spawn_live(HL_LWILL, 1);   // (s325 lwtears, LoK lw1)
}
static int hl_row20_st(void) { return hl_dbm(0, 0, false, ""); }
static int hl_row21_st(void) { return hl_dbm(1, 0, false, ""); }
static int hl_row22_st(void) { return hl_dbm(2, 0, false, ""); }
static int hl_row23_st(void) { return hl_dbm(3, 0, false, ""); }
static int hl_row20_set(int v, const char *why) { return hl_dbm(0, v, true, why); }
static int hl_row21_set(int v, const char *why) { return hl_dbm(1, v, true, why); }
static int hl_row22_set(int v, const char *why) { return hl_dbm(2, v, true, why); }
static int hl_row23_set(int v, const char *why) { return hl_dbm(3, v, true, why); }
static int hl_row24_st(void) { return hl_dbm(4, 0, false, ""); }
static int hl_row24_set(int v, const char *why) { return hl_dbm(4, v, true, why); }
static int hl_row25_st(void) { return hl_dbm(5, 0, false, ""); }   // (s325 sephtears)
static int hl_row25_set(int v, const char *why) { return hl_dbm(5, v, true, why); }
static int hl_row26_st(void) { return hl_dbm(6, 0, false, ""); }   // (s325 lwtears: "Spawn Lingering Will")
static int hl_row26_set(int v, const char *why) { return hl_dbm(6, v, true, why); }
// (LoK s324 boss1) the KH2 enemy gauge while a Dark Thorn is out: its KH2 HP / max, locked on or not (GUESS: KH2 shows a boss's gauge
// all fight); sora_totk_target.h g_tgt_boss_gauge. -> false = no boss (the locked enemy's, as before)
static bool hl_boss_gauge(float out[2]) {
    if (!g_boss && !g_seph && !g_lw) return false;   // (s325 sephtears / lwtears, LoK seph1 / lw1: + seph, + lw)
    int i = hl_any_boss_out();   // (LoK s324 seph1: any boss; seph 0 + lw 0 = only Dark Thorn can be out = as before)
    if (i < 0 || HL.o[i].act == HLA_DEAD) return false;
    out[0] = (float)HL.o[i].hp, out[1] = (float)HL.o[i].hp_max;
    return true;
}

// ---- LoK's live lines (Tears: only through the test aid TOTK_SORA_HL_TEST)
static bool hl_room_line(const char *b, int bi);
#include "sora_totk_cmdlock.h"   // (s328 lwtears2: KH2's command groups on the menu, LoK sora_cmdlock.h; key TOTK_SORA_LWLOCK)
#include "sora_totk_lw4.h"   // (s328 lwtears2: Lingering Will's ROD, its log lines, LoK sora_boss_lw4_glue.h + lw2's; key TOTK_SORA_LWROD)
#include "sora_totk_lw5.h"   // (s328 lwtears2: Lingering Will's command lock, LoK sora_boss_lw5_glue.h; key TOTK_SORA_LWLOCK)
#include "sora_totk_lw.h"   // (s325 lwtears: Lingering Will's glue, LoK sora_boss_lw_glue.h)
static void hl_live_line(const char *ln) {
    if (!strncmp(ln, "dbm ", 4)) {   // (test aid: a Debug row's set, as the menu does; run on the next update = the menu closed)
        int row = atoi(ln + 4);
        if (row >= 20 && row <= 26) hl_dbm(row - 20, 1, true, "test aid");   // (s325 sephtears + lwtears: + 25, 26)
        else LOG("[heartless] test aid: \"%s\"? (dbm 20..26)", ln);
        return;
    }
    if (!strncmp(ln, "seph ", 5)) { hl_seph_line(ln + 5); return; }   // (s325 sephtears, LoK seph1)
    if (!strncmp(ln, "lw ", 3)) { hl_lw_line(ln + 3); return; }   // (s325 lwtears, LoK lw1)
    if (!strncmp(ln, "boss ", 5)) {   // (LoK s324 boss1-3) boss spawn | clear | diag | flags | hp <pct> | near <cm> | rv <n> | unstealth | forget | act | room | roomdiag
        const char *b = ln + 5;
        int bi = hl_boss_out();
        float to_u = KH_SCALE;
        if (!strcmp(b, "spawn")) hl_spawn_live(HL_DTHORN, 1);
        else if (!strcmp(b, "clear")) hl_remove_some(true, "boss clear");
        else if (!strncmp(b, "hp ", 3)) {   // (LAB ONLY) its HP to pct % of its max (the < 66 % phase / a kill without a long fight)
            if (bi < 0) LOG("[heartless] boss hp: no Dark Thorn out");
            else {
                int was = HL.o[bi].hp;
                hl_dt_set_pct(&HL.o[bi], (float)atof(b + 3));
                LOG("[heartless] boss hp (LAB): Dark Thorn HP %d -> %d / %d (%.0f%%; its < 66%% phase: %s)", was, HL.o[bi].hp, HL.o[bi].hp_max,
                    hl_dt_pct(&HL.o[bi]), hl_dt_pct(&HL.o[bi]) < HL_DT_PHASE ? "on" : "not yet");
            }
        } else if (!strncmp(b, "near ", 5)) {   // (LAB ONLY) put it <cm> ahead of Sora, facing him (a blade test without a chase)
            if (bi < 0) LOG("[heartless] boss near: no Dark Thorn out");
            else {
                HlObj *o = &HL.o[bi];
                float cm = (float)atof(b + 5);
                o->pos[0] = HL.body[0] / to_u + sinf(S.face) * cm, o->pos[2] = HL.body[2] / to_u + cosf(S.face) * cm;
                o->pos[1] = HL.body[1] / to_u, HL.ray_y[bi] = HL.body[1], HL.ray_ok[bi] = false;
                o->face = hl_wrap(S.face + HL_PI);
                LOG("[heartless] boss near (LAB): Dark Thorn %.0f cm ahead of Sora, facing him", cm);
            }
        } else if (!strncmp(b, "rv ", 3)) {   // (LAB ONLY) its revenge count (KH2's limit is 100)
            if (bi < 0) LOG("[heartless] boss rv: no Dark Thorn out");
            else hl_dt_set_rv(&HL.o[bi], (float)atof(b + 3)), LOG("[heartless] boss rv (LAB): revenge count %.0f / limit %.0f", HL.o[bi].rv, HL.o[bi].rv_lim);
        } else if (!strcmp(b, "unstealth")) {   // (LAB ONLY) break its stealth as KH2's ballroom does (W4512 = 1)
            if (bi < 0) LOG("[heartless] boss unstealth: no Dark Thorn out");
            else hl_dt_unstealth(&HL.o[bi]), LOG("[heartless] boss unstealth (LAB): stealth broken (W4512 1): back to it after %d mode_battle runs",
                                               hl_dt_pct(&HL.o[bi]) > HL_DT_PHASE ? 5 : 4);
        } else if (!strcmp(b, "flags")) {   // the bosses this save beat
            LOG("[heartless] boss flags: bossdone 0x%x (Dark Thorn %s)", BS.done, BS.done & bss_bit(BSS_DTHORN) ? "beaten: no Get Bonus again" : "not beaten");
        } else if (!strcmp(b, "forget")) {   // (LAB ONLY) forget the beaten bosses (the next kill gives the reward again)
            LOG("[heartless] boss forget (LAB): bossdone 0x%x -> 0 (not saved until TotK's next save)", BS.done);
            BS.done = 0, hl_bs_env_save();
#ifndef SORA_TOTK_NO_ABIL
            if (abt_on()) abt_sync("boss forget"), abt_changed();
#endif
        } else if (hl_room_line(b, bi)) {   // (LoK s324 boss3: act <name> | room <cm> | roomdiag)
        } else if (!strcmp(b, "diag")) {
            if (bi < 0) LOG("[heartless] boss diag: boss %d, no Dark Thorn out", g_boss);
            else {
                const HlObj *o = &HL.o[bi];
                LOG("[heartless] boss diag #%d: Dark Thorn act %s (queue %d), motion %d frame %.0f, HP %d/%d (%.0f%%), %.0f cm from Sora, %.0f cm from "
                    "its centre, W4508 %d W4524 %d, zako %s, %d orb(s) out, LV%d, stealth W4512 %d W4516 %d, revenge %.0f / %.0f (%d so far)", bi,
                    hl_act_name(o), o->nq, o->slot, o->clock, o->hp, o->hp_max, hl_dt_pct(o), o->tgt_d, hl_flat(o->pos, o->center), o->dt_btl,
                    o->dt_rip, o->zk_on ? "on" : "off", hl_dt_orbs_live(o), o->level, o->dt_stealth, o->dt_nost, o->rv, o->rv_lim, o->rv_n);
            }
        } else LOG("[heartless] live: \"%s\"? (boss spawn | clear | diag | flags | hp <pct> | near <cm> | rv <n> | unstealth | forget | act <name> | room <cm> | roomdiag)", ln);
        return;
    }
    if (strncmp(ln, "heartless ", 10)) { LOG("[heartless] test aid: \"%s\"? (heartless ... | boss ... | seph ... | lw ... | dbm <row>)", ln); return; }
    const char *a = ln + 10;
    if (!strcmp(a, "spawn")) hl_spawn_live(HL_SHADOW, g_hl_group);
    else if (!strcmp(a, "spawn dthorn")) hl_spawn_live(HL_DTHORN, 1);   // (LoK s324 boss1)
    else if (!strncmp(a, "spawn soldier", 13)) hl_spawn_live(HL_SOLDIER, a[13] == ' ' ? atoi(a + 14) : HL_GROUP_KIND[HL_SOLDIER]);
    else if (!strncmp(a, "spawn lbody", 11)) hl_spawn_live(HL_LBODY, a[11] == ' ' ? atoi(a + 12) : HL_GROUP_KIND[HL_LBODY]);
    else if (!strncmp(a, "spawn ", 6)) hl_spawn_live(HL_SHADOW, atoi(a + 6));
    else if (!strcmp(a, "clear")) hl_remove_all("heartless clear");
    else if (!strncmp(a, "hold ", 5)) {
        HL.lab_hold = atoi(a + 5) > 0 ? atoi(a + 5) : 0;
        LOG("[heartless] lab hold %d driven frames (their acts stand still, hits land as always)", HL.lab_hold);
    } else if (!strncmp(a, "turn ", 5)) {
        float d = (float)atof(a + 5) * HL_PI / 180.0f;
        for (int i = 0; i < HL_MAX; i++)
            if (HL.o[i].used) HL.o[i].face = hl_wrap(HL.o[i].face + d), HL.o[i].wish_on = false;
        LOG("[heartless] lab turn %.0f deg (all of them)", d * 180.0f / HL_PI);
    } else if (!strcmp(a, "diag")) {
        for (int i = 0; i < HL_MAX; i++) {
            const HlObj *o = &HL.o[i];
            if (!o->used) continue;
            LOG("[heartless] diag #%d: %s at %.0f %.0f %.0f cm, act %s (queue %d), motion %d frame %.0f, HP %d/%d, LV%d, %.0f cm from Sora, faces %.0f deg off him%s%s%s", i,
                hl_kind(o)->name, o->pos[0], o->pos[1], o->pos[2], hl_act_name(o), o->nq, o->slot, o->clock, o->hp, o->hp_max, o->level,
                o->tgt_d, fabsf(hl_wrap(o->face - o->tgt_yaw)) * 180.0f / HL_PI, o->shadow_move ? ", sunk" : "", o->nocontrol ? ", reacting" : "", o->angry ? ", ANGRY" : "");
        }
        LOG("[heartless] diag: boss %d", g_boss);   // (LoK s324 boss1)
        if (g_seph) LOG("[heartless] diag: seph %d", g_seph);   // (LoK s324 seph1)
        if (g_lw) LOG("[heartless] diag: lw %d", g_lw);   // (s325 lwtears, LoK lw1)
        LOG("[heartless] diag: heartless %d, %d out (group %d), hits on them %d, their hits %d, blocked %d, guarded %d, kills %d",
            g_heartless, hl_count(), g_hl_group, HL.nhits_in, HL.nhits_out, HL.nblocked, HL.nguarded, HL.nkills);
    } else LOG("[heartless] live: \"%s\"? (heartless spawn [N] | spawn soldier [N] | spawn lbody [N] | clear | diag | hold <frames> | turn <deg>)", ln);
}
static void hl_test_tick(double t, bool free_play) {
    if (!HL.test_next || !*HL.test_next) return;
    if (HL.test_t0 < 0) {
        if (!free_play) return;
        HL.test_t0 = t;
        LOG("[heartless] TEST AID TOTK_SORA_HL_TEST: \"%s\" from world %.2f s", HL.test, t);
    }
    char ln[160];
    const char *p = HL.test_next, *colon = strchr(p, ':');
    if (!colon) { HL.test_next = NULL; return; }
    double at = atof(p);
    if (t - HL.test_t0 < at) return;
    size_t n = strcspn(colon + 1, ";");
    snprintf(ln, sizeof ln, "%.*s", (int)n, colon + 1);
    HL.test_next = colon[1 + n] ? colon + 2 + n : colon + 1 + n;
    LOG("[heartless] test aid at +%.1f s: \"%s\"", t - HL.test_t0, ln);
    hl_live_line(ln);
}
// (test aid) the seek's list + the Heartless as "Enemy_Heartless_<kind>" (life = KH2 HP), sora_totk_seek.h g_sk_list
static int hl_seek_list(SoraTotkEnemy *l, int max, float radius) {
    int n = HL.seek_prev ? HL.seek_prev(l, max, radius) : sora_totk_enemies(l, max, radius);
    for (int i = 0; i < HL_MAX && n < max; i++) {
        const HlObj *o = &HL.o[i];
        if (!o->used || o->hp <= 0 || o->act == HLA_DEAD) continue;
        SoraTotkEnemy *e = &l[n++];
        memset(e, 0, sizeof *e);
        e->actor = HL_TAG + (uint64_t)i, e->id = 0xEA700000u | (uint32_t)i, e->state = 4, e->life = o->hp, e->max_life = o->hp_max;
        e->pos[0] = o->pos[0] * KH_SCALE, e->pos[1] = o->pos[1] * KH_SCALE, e->pos[2] = o->pos[2] * KH_SCALE;
        e->dist = sqrtf((e->pos[0] - HL.body[0]) * (e->pos[0] - HL.body[0]) + (e->pos[2] - HL.body[2]) * (e->pos[2] - HL.body[2]));
        snprintf(e->name, sizeof e->name, "Enemy_Heartless_%s", hl_kind(o)->name);
    }
    return n;
}

// ---- the start (sora_totk.c's init chain): the hooks (each NULL / untouched with heartless 0 = exactly as before)
static void heartless_init(void) {
    hl_init();
    g_dg_boss_ups = hl_dg_boss_ups;   // (s325 lwtears: 0 while no boss with a Drive up is beaten = as before)
    if (TL.on) hl_bs_hook();   // (s324 dttears: the "bossdone" sidecar key + its abilities, whatever the keys, as LoK's sora_levels.h)
    if (!hl_on()) return;
    g_hit_extra = hl_blade, g_mg_extra = hl_spell, g_mg_aim = hl_thunder_aim, g_tgt_extra = hl_targets, g_hurt_ext = hl_hurt_ext;
#if !defined(SORA_TOTK_NO_CAMP) && CP_DB_BASE_ROWS >= 24
    g_tc_row_state[20] = hl_row20_st, g_tc_row_set[20] = hl_row20_set;
    g_tc_row_state[21] = hl_row21_st, g_tc_row_set[21] = hl_row21_set;
    g_tc_row_state[22] = hl_row22_st, g_tc_row_set[22] = hl_row22_set;
    g_tc_row_state[23] = hl_row23_st, g_tc_row_set[23] = hl_row23_set;
#endif
#if !defined(SORA_TOTK_NO_CAMP) && CP_DB_BASE_ROWS >= 25
    if (g_boss) g_tc_row_state[24] = hl_row24_st, g_tc_row_set[24] = hl_row24_set;   // (s324 dttears: "Spawn Dark Thorn", boss 1 only)
#endif
#if !defined(SORA_TOTK_NO_CAMP) && CP_DB_BASE_ROWS >= 26
    if (g_seph) g_tc_row_state[25] = hl_row25_st, g_tc_row_set[25] = hl_row25_set;   // (s325 sephtears: "Spawn Sephiroth", seph 1 / 2 only)
#endif
#if !defined(SORA_TOTK_NO_CAMP) && CP_DB_BASE_ROWS >= 27
    if (g_lw) g_tc_row_state[26] = hl_row26_st, g_tc_row_set[26] = hl_row26_set;   // (s325 lwtears: "Spawn Lingering Will", lw 1 only)
#endif
    if (g_boss || g_seph || g_lw) g_tgt_boss_gauge = hl_boss_gauge;   // (s325 sephtears + lwtears: + seph, + lw)
    if (g_seph) g_mv_add = hl_sp2_mv_add;   // (s325 sephtears: the fire wall's pull on the KH2 movement servo)
}
// no world (a load / the title): they go (LoK hl_frame's load rule), the kill watch ends
static void heartless_rest(void) {
    if (!hl_on()) return;
    hl_kill_watch();
    if (hl_any()) hl_remove_all("a load");
    HL.rp_on = false;
}
// (s328 hlgo) every update before gameover_frame (sora_totk.c sora_mod_frame): TotK's Continue reloads with no load flag, so the load
// branch above never runs; LoK's Continue is a BotW load and hl_frame's "a load" rule removes them (sora_totk_hlgo.h). Here: the
// GameOver_* screen gone after it was seen up = they go, as heartless_rest. Key 0 / none out = nothing read.
static void heartless_gameover(void) {
    if (!g_hl_go || !hl_on() || !hl_any()) { HLGO.armed = false; return; }
    bool open = false;
    if (sora_totk_world_flags() & SORA_WORLD_SCREEN) {
        char scr[512] = "";
        open = sora_totk_screens(scr, sizeof scr) > 0 && go_screen_open(scr);
    }
    if (!hlgo_edge(&HLGO, true, true, open)) return;
    hl_kill_watch();
    hl_remove_all("Game Over -> Continue: LoK's load after BotW's Continue");
    HL.rp_on = false;
}
// (s334 tbossbrain, review334n 1) every body tick, at the body's top (sora_totk.c sora_mod_frame_body, after g_ready): what
// waited behind our menu. First the DROPS (no world / a load / TotK's Game Over: never paid into a reloaded save), not behind
// hl_any() / hl_on() / the key / the net (the boss is gone after its kill, the friend may have left); then the flush, only
// with the KH2 camp closed. The hurt baseline: a blow behind the menu was taken seconds ago, no flinch for it at the close.
// Nothing waiting (always with the key 0) = nothing read.
static void hlb_body_top(void) {
    if (!HLQ.r.n && !HLQ.hurt_armed) return;
    float p[3];
    double t = sora_totk_world_s();
    bool world = sora_totk_link_pos(p) && t >= 0;
    unsigned wf = world ? sora_totk_world_flags() : 0;
    bool go = false;
    if (wf & SORA_WORLD_SCREEN) {
        char scr[512] = "";
        go = sora_totk_screens(scr, sizeof scr) > 0 && go_screen_open(scr);
    }
    if (HLQ.hurt_armed) {
        HLQ.hurt_armed = false;
        if (world && !(wf & SORA_WORLD_LOADING)) {
            hurt_rest(false);
            LOG("[bossbrain] the close: a new hurt baseline (blows behind the menu %u, at life 1 %u): no flinch for them now", HLQ.blows, HLQ.floored);
        }
    }
    HlbTopIn in = {.queued = HLQ.r.n, .world = world, .loading = (wf & SORA_WORLD_LOADING) != 0, .gameover = go, .camp = camp_busy()};
    int r = hlb_top_rule(&in);
    if (r == HLB_TOP_DROP) hl_payq_drop(hlb_top_why(&in));
    if (r != HLB_TOP_FLUSH) return;
    uint64_t now = GetTickCount64();
    HlbPay q;
    while (hlb_payq_pop(&HLQ.r, &q)) {
        LOG("[bossbrain] pay for %s #%d after the menu (waited %llu ms; paid so far %u)", q.kname, q.i, (unsigned long long)(now - q.at_ms), HLQ.r.paid);
        hl_pay_owner(&q);
    }
}
// once an update after Sora's physics (sora_totk.c, after sm_late; LoK hl_frame + hl_late): the off rules, the AI, the claws, the draw
static void heartless_late(float kh, const float feet[3], unsigned wf, double t) {
    if (!hl_on()) return;
    memcpy(HL.body, feet, sizeof HL.body);
    hl_kill_watch();
    if (HL.test[0] && !HL.seek_prev && g_sk_list != hl_seek_list) HL.seek_prev = g_sk_list, g_sk_list = hl_seek_list;
    if (HL.test[0]) hl_test_tick(t, wf == 0 && g_sora_shown);
    if (g_hl_net && !g_hl_nb_spawn_ok) { if (hl_any()) hl_remove_all("co-op (TOTK_SORA_NET) is on: single player only"); HL.dbm_q = 0; return; }
    if (g_hl_net && hl_any()) {   // (s325 tcoopboss: the Heartless stay single player; s327 merge: + the other bosses (Lingering Will))
        if (!g_hl_nb_common) hl_remove_some(false, "co-op: only Dark Thorn with TOTK_SORA_NETBOSS");   // (s327 hlcoop: kept with TOTK_SORA_NETHL)
        for (int kd = 0; kd < HL_NKINDS; kd++) if (kd != HL_DTHORN && hl_boss_of(kd)) hl_remove_kind(kd, "co-op: only Dark Thorn with TOTK_SORA_NETBOSS");
    }
    if (wf & SORA_WORLD_LOADING) { if (hl_any()) hl_remove_all("a load"); return; }
    if (hl_any() && (!g_heartless || !g_boss)) hl_remove_some(!g_boss, !g_boss ? "boss 0" : "heartless 0");   // (LoK boss1: one key on, the other's kinds go)
    if (hl_any() && !g_seph) hl_remove_kind(HL_SEPH, "seph 0");   // (LoK s324 seph1)
    if (hl_any() && !g_lw) hl_remove_kind(HL_LWILL, "lw 0");   // (s325 lwtears, LoK lw1)
    if (HL.dbm_q && !(wf & SORA_WORLD_SCREEN) && !g_hl_behind) hl_dbm_run();   // (s334 tbossbrain: a Debug-menu spawn waits for the close, as before)
    if (!HL.loaded || !hl_any()) { HL.rp_on = false; return; }
    if (!g_hl_behind) hl_repel_do();   // (s334 tbossbrain: needs Sora's swing; behind our menu there is none, A.special may be stale)
    if (HL.lab_hold > 0 && !--HL.lab_hold) LOG("[heartless] lab hold over");
    HL.drawn_up = hl_up();
    g_sp2_kh = kh;   // (LoK s324 seph2: the fire wall's pull is per KH frame)
    float to_u = KH_SCALE;
    float tg[3] = {HL.body[0] / to_u, HL.body[1] / to_u, HL.body[2] / to_u};
    for (int i = 0; i < HL_MAX; i++) {
        HlObj *o = &HL.o[i];
        if (!o->used) continue;
        const HlKind *kk = hl_kind(o);
        int act0 = o->act, slot0 = o->slot;
        float clock0 = o->clock;
        int rv0 = o->rv_n;
        float rvc = o->rv, btg[3] = {tg[0], tg[1], tg[2]};
        if (o->kind == HL_SEPH) o->tgt_life = hl_link_life() > 0 ? hl_link_life() : 0;   // (LoK s324 seph1: atk_air_slash's "his HP > 1")
        bool pup = g_hl_nb_tick && g_hl_nb_tick(i, kh, btg) == 1;   // (s325 tcoopboss: a puppet's state = its owner's; an owner's brain chases btg)
        if (!pup) hl_floor(i, to_u), hl_tick(o, HL_MI_OF(o), btg, HL.ray_y[i] / to_u, HL.lab_hold > 0 && o->hp > 0 ? 0 : kh);
        int ev = o->ev;
        if (ev & HLE_WARP)   // (LoK s324 seph1) it warped: its floor = the ground the warp found (the ray goes on from there)
            HL.ray_y[i] = (o->aloft ? o->pos[1] - 100.0f : o->pos[1]) * to_u, HL.ray_ok[i] = true, HL.ray_at[i] = hl_up();
        if (o->kind == HL_SEPH) hl_seph_late(i, to_u);   // (LoK s324 seph1: its events' log lines; seph2: stage 2's glue)
        if (o->kind == HL_LWILL) hl_lw_late(i, to_u);   // (s325 lwtears, LoK lw1: his events' log lines)
        if (o->rv_n != rv0)   // (LoK s324 boss2) the engine's revenge (trigger 28 of a reaction motion)
            LOG("[heartless] %s #%d: REVENGE (count %.0f >= limit %.0f at frame 20 of motion %d): act revenge -> %s, motion %d, %.0f cm from Sora",
                kk->name, i, rvc, o->rv_lim, slot0, hl_act_name(o), o->slot, o->tgt_d);
        if (o->used && o->kind == HL_SHADOW) hl_se_motion(o, slot0, clock0, to_u);
        if (o->used && o->kind != HL_SHADOW) hl_ft_motion(i, slot0, clock0, to_u);
        if (ev & HLE_GONE) {
            LOG("[heartless] %s #%d gone (%s over), %d out", kk->name, i, act0 == HLA_LEAVE ? "leave" : "dead", hl_count());
            hl_hide(i);
            if (o->kind == HL_DTHORN) hl_orbs_drop(i);   // (LoK s324 boss1)
            if (o->kind == HL_SEPH) hl_sp2_fx_drop(i);   // (LoK s324 seph2)
            continue;
        }
        if (ev & HLE_LEFT) {
            LOG("[heartless] %s leaves: %.0f cm from Sora (KH2's leave distance %.0f)", kk->name, o->tgt_d, kk->leave_r);
            if (o->kind != HL_SHADOW) hl_fx_start(i, 1, false, to_u, "leave");
        }
        if (ev & HLE_FX) hl_fx_start(i, o->fx_req, false, to_u, "act");
        // KH2 pushes bodies apart (GUESS distance, LoK): not through Sora (its own OBJ radius + Sora's ~40), and from each other
        float pc = HLB.obj_r[o->kind] + 40.0f;
        float dx = o->pos[0] - tg[0], dz = o->pos[2] - tg[2], d = hypotf(dx, dz);
        if (!pup && !o->shadow_move && d < pc && d > 1e-3f) o->pos[0] = tg[0] + dx / d * pc, o->pos[2] = tg[2] + dz / d * pc;
        for (int j = 0; j < HL_MAX; j++) {
            HlObj *q = &HL.o[j];
            if (j == i || !q->used || o->shadow_move || q->shadow_move || o->hidden || q->hidden) continue;
            float pq = HLB.obj_r[o->kind] + HLB.obj_r[q->kind];
            float ex = o->pos[0] - q->pos[0], ez = o->pos[2] - q->pos[2], e = hypotf(ex, ez);
            if (e >= pq || e < 1e-3f) continue;
            float m = (pq - e) * 0.5f / e;
            o->pos[0] += ex * m, o->pos[2] += ez * m, q->pos[0] -= ex * m, q->pos[2] -= ez * m;
        }
        if (g_hl_log && (ev & (HLE_ACT | HLE_ATK | HLE_SINK | HLE_EMERGE | HLE_LANDED)))
            LOG("[heartless] %s #%d: act %s%s%s%s%s, motion %d, %.0f cm from Sora, HP %d/%d", kk->name, i, hl_act_name(o),
                ev & HLE_ATK ? " (attack starts)" : "", ev & HLE_SINK ? " (sank: shadow move)" : "", ev & HLE_EMERGE ? " (emerges)" : "",
                ev & HLE_LANDED ? " (landed)" : "", o->slot, o->tgt_d, o->hp, o->hp_max);
        for (int wn = 0;; wn++) {   // (LoK s324 boss1: each open window; the other kinds never have two open at once = the old single test)
            const HlWin *w = hl_attack_window_n(o, wn);
            if (!w) break;
            float bd;
            bool reach = hl_claw_reaches(i, w, to_u, &bd);
            if (g_hl_log && (HL.said_slot[i] != o->slot || o->clock < HL.said_clock[i])) {
                HL.said_slot[i] = o->slot;
                LOG("[heartless] %s #%d: %s window open (motion %d frame %.0f, atkp %d, group %d): nearest sphere %.0f cm from Sora's part%s",
                    kk->name, i, o->kind == HL_SHADOW ? "claw" : "attack", o->slot, o->clock, w->atkp, w->group, bd, reach ? ": REACHES" : "");
            }
            HL.said_clock[i] = o->clock;
            if (reach) { hl_atk_hit(i, w, hl_win_atkp(kk, w), o->kind == HL_SHADOW ? "claw" : "attack", to_u); break; }
            if (!hl_boss_of(o->kind)) break;   // (LoK seph1: any boss tries each)
        }
        if (o->used && o->kind == HL_DTHORN) hl_orbs_late(i, to_u, tg);       // (LoK s324 boss1: call_dark_zako's orbs: effects + hits)
        if (o->used && o->kind == HL_DTHORN) hl_room_late(i, kh, to_u, tg);   // (LoK s324 boss3: dt_room 0 = nothing)
        if (ev & HLE_SHOCK && g_hl_log) LOG("[heartless] %s #%d: the slam's shockwave starts (atkp %d, r %.0f -> %.0f cm over %.0f f, h %.0f: GUESS)",
                                             kk->name, i, kk->shock[0].atkp, kk->shock[0].r2, kk->shock[0].r, kk->shock[0].t, kk->shock[0].h);
        if (o->used && hl_shock_hits(o, tg)) hl_atk_hit(i, NULL, hl_atkp(kk, kk->shock[0].atkp), "shockwave", to_u);
        hl_fx_follow(i, to_u);
        if (!g_hl_behind || g_hl_menu_draw) hl_draw(o, i, kh, to_u);
        else hl_hide(i);   // (s334 tbossbrain, TOTK_SORA_NETBOSS_MENUDRAW 0: not seen behind the menu; drawn again by the first hl_draw after it)
    }
}
static void heartless_unload(void) {
    if (!HL.init) return;
    if (hl_any()) hl_remove_all("the driver unloads");
    hl_payq_drop("the driver unloads");   // (s334 tbossbrain: nothing waiting = nothing)
    for (int k = 0; k < HL_NKINDS; k++)
        for (int i = 0; i < HL_MAX; i++)
            if (HL.actor[k][i] > 0 && HL.off) HL.off(HL.actor[k][i]);
    hl_room_unload();   // (s324 dttears: the chandelier's actor)
    if (hl_on())
        LOG("[heartless] summary: hits on them %d, their hits %d, blocked %d, guarded %d, kills %d", HL.nhits_in, HL.nhits_out, HL.nblocked,
            HL.nguarded, HL.nkills);
}
