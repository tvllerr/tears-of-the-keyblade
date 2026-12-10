// Sora in TotK (Tears of the Keyblade), co-op STAGE 2 (s324 tcoop02, plan D:/SoraBotW/recon/s324/S324_HELPER_TCOOPPLAN.md
// row E1 / G2): the CO-OP driver's early part, included by sora_totk.c right after LOG / KH_SCALE and BEFORE the feature
// headers (only with SORA_TOTK_NET: the single-player driver never sees this file).
//   - LoK's net core (sora_totk_netcore.h, TNET_STAGE2: fx_mine + the remote party are this driver's own, not stubs) and LoK's
//     party-capture core (sora_net_pcap.h, pure: what the party draw drew this update -> the SNAP's party block)
//   - E1, LoK sora.c fx_event_g / fx_move_g / fx_kill_g / fx_fadeout_g BY COPY (same names): every KH2 effect this game
//     plays goes to the friends as an event (anchored to Sora / Donald / Goofy when it sits within NET_ANCHOR_CM of one),
//     its moves / kill / fade after it. Tears calls the exe's fx two ways, both caught here:
//       sora_fx_event(name, ...) called directly (a dllimport): the macro below (LoK's own way, sora.c:226-232). Many
//         feature headers declare the import again after it; that later declaration names the static wrapper, and clang's
//         "attribute declaration must precede definition" (-Wignored-attributes) is silenced over the feature headers ONLY
//         in this build (sora_totk.c pushes / pops it).
//       sora_fx_move / _kill / _fadeout / _event looked up by name (GetProcAddress, 16 headers): tnet_gpa below hands
//         back the wrappers for those four names (every other name: the exe's own, as before).
//     The friend's game plays the element by its fx.bin id (sora_fx_find here, the exe's new sora_fx_spawn_id there, s324
//     tcoop02 exe), as LoK's net_note_fx(sora_fx_id(name), ...).
//   - the sound events: sora_totk_sfx.c (co-op build) sends every sora_sfx_event / sora_sfx_play_at through the hook
//     g_tnet_sfx_note (LoK sfx_event_g / sfx_play_at_g: menu / HUD names stay local, net_ui_sfx); its own internal calls
//     (motion sounds, a friend's sounds) stay local as in LoK, where sora_sfx.c is its own unit.
//   - the bone block's capture (LoK g_rcap, sora.c :5225): the mimic's Link joints in LoK's joint numbers (mimic_map_joints
//     looks TotK's bones up by BotW's names, so LoK's NET_BONE_LINK picks the same 24 joints) -> net_fill's NF_BONES block.
#pragma once
#define TNET_STAGE2
#include "sora_totk_netcore.h"   // (stage 0: the env shim, the stubs, LoK's sora_net.h)
#include "sora_net_pcap.h"       // (LoK slice 3: the party block's sender side, pure)

__declspec(dllimport) int sora_fx_event(const char *name, const float pos[3], float yaw, float scale);
__declspec(dllimport) void sora_fx_move(int h, const float pos[3], float yaw);
__declspec(dllimport) void sora_fx_fadeout(int h, float frames);
__declspec(dllimport) uint32_t sora_fx_serial(int h);
__declspec(dllimport) int sora_fx_find(const char *name);

static unsigned g_tnet_upd;   // driver updates (the bone capture's stamp, LoK g_drv_frame)

// (LoK g_fx_gen / fx_mine) the exe keeps a spawn serial per fx slot (sora_fx_serial, s320 orbs): a slot still holds the
// element with that serial = ours / that copy (0 = the slot is empty)
static bool fx_mine(int h, uint32_t gen) { return h >= 0 && h < 32 && gen && sora_fx_serial(h) == gen; }
static uint32_t fx_gen(int h) { return h >= 0 && h < 32 ? sora_fx_serial(h) : 0; }

// (LoK sora.c, slice 3; defined in sora_totk_net.h after the party) the fx anchors: the nearest of Sora / Donald / Goofy
static int net_anchor_event(const float pos[3], float yaw, float apos[3], float *ayaw);
static int net_anchor_move(int anchor, const float pos[3], float yaw, float apos[3], float *ayaw);
static float net_anchor_eps_u(void);

// ---- E1: LoK sora.c :170-232 by copy (fx_spawn_g has no caller in Tears: every spawn is by name)
static void net_fxo_spawned(int h, int ev) { net_fxo_reuse(NET.fxo, h, ev); }
static int fx_event_g(const char *name, const float pos[3], float yaw, float scale) {
    int h = sora_fx_event(name, pos, yaw, scale);
    int ev = -1, anc = NANC_WORLD;
    if (NET.on) {  // (mp: the remote plays it too)
        float ap[3], ay = yaw;
        if (g_net_anchor && pos) anc = net_anchor_event(pos, yaw, ap, &ay);
        NET.st.anc_ev[anc]++;
        ev = net_note_fx(sora_fx_find(name), anc ? ap : pos, anc ? ay : yaw, scale, anc);
        net_fxo_spawned(h, ev);
        if (ev >= 0 && h >= 0 && h < 32 && (anc || pos)) net_fxo_base(&NET.fxo[h], anc, anc ? ap : pos, anc ? ay : yaw);
    } else net_fxo_spawned(h, ev);
    return h;
}
static NetFxOut *net_fxo_live(int h) { return h >= 0 && h < 32 && NET.on && NET.fxo[h].on && !NET.fxo[h].rep ? &NET.fxo[h] : NULL; }
static void fx_move_g(int h, const float pos[3], float yaw) {
    sora_fx_move(h, pos, yaw);
    NetFxOut *o = net_fxo_live(h);
    if (!o || !pos) return;
    float ap[3], ay = yaw;
    int anc = g_net_anchor ? net_anchor_move(o->anchor, pos, yaw, ap, &ay) : NANC_WORLD;
    if (!net_fxo_place(o, anc, anc ? ap : pos, anc ? ay : yaw, net_anchor_eps_u(), 0.0175f, !g_net_anchor)) NET.st.mv_skip++;
}
static void fx_kill_g(int h) {
    sora_fx_kill(h);
    NetFxOut *o = net_fxo_live(h);
    if (o) o->rep = NET_EVENT_REPEAT, o->flags = NMV_KILL;
}
static void fx_fadeout_g(int h, float frames) {
    sora_fx_fadeout(h, frames);
    NetFxOut *o = net_fxo_live(h);
    if (o) o->rep = NET_EVENT_REPEAT, o->flags = NMV_FADE, o->fade = frames;
}

// (s324 tcoop03, stage 3) Sora's hits on enemies: every header that queues one looks the exe's sora_totk_hit up by name
// (sora_totk_flinch.h ...). tnet_gpa hands back this wrapper: the real call, then (queued) sora_totk_netedmg.h notes the hit's
// intensity + element for that enemy (the shared-HP capture's f54 / f40, LoK edmg_args_note). Same arguments, same return.
typedef int (*tnet_hit_fn)(uint64_t actor, uint32_t id, int damage, int type, int intensity, const float pos[3], const float dir[3]);
static tnet_hit_fn g_tnet_hit_real;
static tnet_hit_fn tnet_hit_real(void) {   // (the exe's own; NULL in an exe without it)
    if (!g_tnet_hit_real) g_tnet_hit_real = (tnet_hit_fn)(void *)GetProcAddress(GetModuleHandleA(NULL), "sora_totk_hit");
    return g_tnet_hit_real;
}
static void te_note_hit(uint64_t actor, uint32_t id, int damage, int type, int intensity);   // (sora_totk_netedmg.h)
static int tnet_hit_g(uint64_t actor, uint32_t id, int damage, int type, int intensity, const float pos[3], const float dir[3]) {
    int r = g_tnet_hit_real ? g_tnet_hit_real(actor, id, damage, type, intensity, pos, dir) : 0;
    if (r) te_note_hit(actor, id, damage, type, intensity);
    return r;
}
// (s324 tcoop03) a save was loaded (sora_totk_levels.h tl_load_slot): LoK sora_levels.h's exe reset + kill list + loot (netedmg.h)
static void te_on_load(const char *slot);
#define TL_LOAD_HOOK(slot) te_on_load(slot)

// the four fx calls the feature headers look up by name: the wrappers above (every other name: the exe's own)
static FARPROC tnet_gpa(HMODULE m, LPCSTR n) {
    if (n && ((uintptr_t)n >> 16) && m && m == GetModuleHandleA(NULL)) {   // (by name, the exe: an ordinal never matches)
        if (!strcmp(n, "sora_totk_hit")) return tnet_hit_real() ? (FARPROC)(void *)tnet_hit_g : NULL;   // (s324 tcoop03)
        if (!strcmp(n, "sora_fx_move")) return (FARPROC)(void *)fx_move_g;
        if (!strcmp(n, "sora_fx_kill")) return (FARPROC)(void *)fx_kill_g;
        if (!strcmp(n, "sora_fx_fadeout")) return (FARPROC)(void *)fx_fadeout_g;
        if (!strcmp(n, "sora_fx_event")) return (FARPROC)(void *)fx_event_g;
    }
    return GetProcAddress(m, n);
}
#define GetProcAddress tnet_gpa
#define sora_fx_event fx_event_g

// ---- the sound events (sora_totk_sfx.c, co-op build: sora_sfx_event / sora_sfx_play_at call this after playing)
extern void (*g_tnet_sfx_note)(int id, float gain, const float *pos, const char *name);
extern int g_tnet_sfx_listener;   // (sora_totk_sfx.c: 1 = a friend's sound: LoK's pan / 1/d by Link + the camera)
int sora_sfx_id(const char *name);
static void tnet_sfx_note(int id, float gain, const float *pos, const char *name) {
    if (!NET.on) return;
    if (name) {   // (LoK sfx_event_g: Sora's world sounds go to the friends; menu / HUD sounds stay local)
        if (!net_ui_sfx(name)) net_note_sfx(sora_sfx_id(name), gain, NULL);
    } else net_note_sfx(id, gain, pos);   // (LoK sfx_play_at_g)
}

// ---- the bone block's capture (LoK sora.c :5222-5228 g_rcap, here in model space already: the mimic's L / hu / hl are
// LoK rag_retarget's own, rgc_link_model: KH cm, RotY(face) at the feet), called by sora_totk_mimic.h MIMIC_NET_CAP
static struct { bool ok; unsigned upd; uint16_t slot; float clock, j[NET_BONE_J][3], hu[3], hl[3]; } g_tbcap;
static void tnet_bone_cap(const float (*L)[3], const float hu[3], const float hl[3], int slot) {
    for (int i = 0; i < NET_BONE_J; i++) memcpy(g_tbcap.j[i], L[NET_BONE_LINK[i]], sizeof g_tbcap.j[i]);
    memcpy(g_tbcap.hu, hu, sizeof g_tbcap.hu), memcpy(g_tbcap.hl, hl, sizeof g_tbcap.hl);
    g_tbcap.slot = (uint16_t)slot, g_tbcap.clock = 0, g_tbcap.upd = g_tnet_upd, g_tbcap.ok = true;   // (the mimic's base = idle frame 0)
}
#define MIMIC_NET_CAP(L, hu, hl, slot) tnet_bone_cap((const float (*)[3])(L), (hu), (hl), (slot))

// ---- the party hooks (sora_totk_party.h / sora_totk_plimit.h: empty in the single-player driver)
static int party_mp_scale(int d);   // (LoK pmpdmg, sora_totk_netparty.h)
#define PT_MP_SCALE(d) party_mp_scale(d)
#define PT_PCAP_COMMIT(i, chr, pos, face, slot, clock, floor_y, ghost, blend, from_slot, from_clock, w, sh) \
    pcap_commit((i), (chr), (pos), (face), (slot), (clock), (floor_y), (ghost), (blend), (from_slot), (from_clock), (w), (sh))
#define PT_PCAP_WEAPON(i, shown) pcap_weapon((i), (shown))
static void tnp_coop_row(int slot, bool none, int c, int val, const char *why);   // (LoK s267 one member per player, netparty.h)
#define PT_COOP_ROW(slot, none, c, val, why) tnp_coop_row((slot), (none), (c), (val), (why))

// ---- (s324 tcoop04, stage 4) the revive's Mickey hooks (sora_totk_mickey.h: false in the single-player driver; LoK
// sora_mickey.h's && !rv_ko_mine() and rv_take_ko before mc_kill_link; sora_totk_netrevive.h)
static bool rv_ko_mine(void);
static bool rv_take_ko(const char *why);
#define MK_KO_VETO() (rv_ko_mine() || du_floor_on())   // (s325 tcoop05a: LoK && !du_floor_on(): the duel's KO floor is not a Mickey KO)
#define MK_TAKE_KO(why) rv_take_ko(why)

// ---- (s325 tcoop05b, stage 4) the duel's refusals in the single-player headers (each one false there; LoK sora.c
// du_cast_gate after menu_tick, sora_meals.h du_no_items, sora_dbgmenu.h's God Mode wait; sora_totk_netduel.h)
static bool du_cmd_refused(const char *what);    // a Drive Form / Limit / party Limit / summon command in a duel: error SE + log
static bool du_items_refused(void);              // the Items page's use in a duel: logged
static bool du_god_wait_tick(int life, int max); // God Mode's life refill waits while a duel runs here (duelgod)
#define DU_CMD_REFUSED(what) du_cmd_refused(what)
#define DU_NO_ITEMS() du_items_refused()
#define TC_GOD_WAITS(life, max) du_god_wait_tick((life), (max))

// ---- (s325 tcoop05c, stage 4) the duel's slice (c) in the single-player headers (each one nothing there; LoK sora_magic2.h's
// du_magnet_lock / du_magnet_pull / du_reflect_burst, sora_limit.h's du_throw, sora.c's held pose (du_mag_pose), sora_summon_menu.h's
// dum_row / dum_slot2 / the slot 2 pick; sora_totk_netduel.h + sora_totk_netduelmenu.h)
static bool du_magnet_lock(uint64_t target, float p[3]);                              // magic2.h mg_magnet_spawn: locked on him = his feet
static void du_magnet_pull(const float c[3], int tier, float left);                   // magic2.h mg_magnet_tick: the sphere grabs him once a cast
static void du_reflect_burst(float bt, bool second, int btier, int tier, const float feet[3], float R, float H);   // magic2.h: the burst on him
static bool du_throw_hook(const float prev[3], const float pos[3], bool back, uint8_t *legs, int power, int pct, int atkp);   // kbthrow.h: true = out-hit
static bool du_mag_held(void);                                                        // hurt.h: a Magnet pull on us holds the pose
static bool dum_row(void);                                                            // summon_menu.h: page 2 shows "Duel"
static bool dum_slot2(void);                                                          // summon_menu.h: "Duel" has slot 2 now
static bool dum_pick2(void);                                                          // summon_menu.h: slot 2 picked: the Duel list
static int dum_top_text(void *q, int n, int cap, int ns);                              // abilcmd / items / plimit text rows (SoraHudQuad): + "Duel" (one row)
#define DU_MAGNET_LOCK(target, p) du_magnet_lock((target), (p))
#define DU_MAGNET_PULL(c, tier, left) du_magnet_pull((c), (tier), (left))
#define DU_REFLECT_BURST(bt, second, btier, tier, feet, R, H) du_reflect_burst((bt), (second), (btier), (tier), (feet), (R), (H))
#define DU_THROW(prev, o) du_throw_hook((prev), (o)->pos, (o)->back, &(o)->du_legs, (o)->power, (o)->pct, (o)->atkp)
#define HURT_HELD() du_mag_held()
#define DUM_ROW() dum_row()
#define DUM_SLOT2() dum_slot2()
#define DUM_PICK2() dum_pick2()
#define DUM_TOP_TEXT(q, n, cap, ns) dum_top_text((q), (n), (cap), (ns))
