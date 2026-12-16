// Host test of the Tears Melty Net glue (s341 tmeltynet, co-op plan stage 8): tools/sora/driver/sora_totk_netcore.h built as the
// MELTY driver builds it (SORA_MELTY_FAKE here = Legend of Kairi's runtime/test/net_melty_test.c way: a fake room stands in for
// runtime/melty/sora_melty.cpp and records what the glue asks). Checks the Tears side only (LoK's own glue, sora_net.h, is
// net_melty_test.c's in Legend of Kairi, byte for byte the vendored copy):
//   G1  Melty is asked ONLY when Melty started the game: TOTK_SORA_MELTY=1 in the ENVIRONMENT (never totk.ini), or MELTY_NET_DIR;
//       TOTK_SORA_MELTY=0 = never; TOTK_SORA_NET=0 keeps the copy out
//   the room: Tears' contract folder TearsOfTheKeyblade (Melty's answer, recon/s340), room game tears-of-the-keyblade, the HELLO
//       note's add-on totk-recomp/tears-of-the-keyblade, version = the game folder's .melty-ready.json id (SORA_ROOT = totk.exe's)
//   in the room: no UDP socket, SNAPs to the room, never a HELLO / BYE; a refused / closed room = solo (no pins: no UDP port)
// NO SOCKET is ever opened (no TOTK_SORA_NET=1 without Melty, no pins). Build + run: sh tools/sora/driver/tmelty_test.sh
#include <math.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <winsock2.h>
#include <windows.h>

// ---- the fake exe: cfg (totk.ini / environment as the exe reads them) + log
static const char *g_cfg[16][2];
static int g_ncfg;
static void cfg_set(const char *k, const char *v) {
    for (int i = 0; i < g_ncfg; i++)
        if (!strcmp(g_cfg[i][0], k)) { g_cfg[i][1] = v; return; }
    g_cfg[g_ncfg][0] = k, g_cfg[g_ncfg++][1] = v;
}
static const char *sora_totk_cfg(const char *k) {
    for (int i = 0; i < g_ncfg; i++)
        if (!strcmp(g_cfg[i][0], k)) return g_cfg[i][1];
    return NULL;
}
static char g_log[65536];
static void LOG(const char *fmt, ...) {
    size_t n = strlen(g_log);
    if (n > sizeof g_log - 2048) g_log[0] = 0, n = 0;
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(g_log + n, sizeof g_log - n - 1, fmt, ap);
    va_end(ap);
    n = strlen(g_log);
    if (n && g_log[n - 1] != '\n' && n < sizeof g_log - 1) g_log[n] = '\n', g_log[n + 1] = 0;
}

#pragma clang diagnostic ignored "-Wunused-function"
#pragma clang diagnostic ignored "-Wunused-parameter"
#pragma clang diagnostic ignored "-Wunneeded-internal-declaration"
#include "sora_totk_netcore.h"
#include "sora_totk_meltynote.h"   // (round 2: the Melty driver's notes + autopilot, as sora_totk_net.h includes it)
static NetSnap g_fill;
static void net_fill(NetSnap *s) { *s = g_fill; }
static void avatar_diag(void) {}
static void avatar_off(void) {}
static void avatar_slot_off(int k) { (void)k; }
static void av_drop_events(void) { for (int k = 0; k < NET_MAX_PEERS; k++) net_slot_drop(k); }

// ---- the fake Melty room (LoK net_melty_test.c's FK, cut to what the Tears glue reaches)
static struct {
    int start_ret, start_n; char folder[64], game[64], name[64];
    int connected, self, state, frame_n, stop_n, nout, hello_bye, snaps, where_n;
    int ad_setup_n; char ad_addon[64], ad_ver[64], ad_pay[32]; float ad_m;
} FK;
static int sora_melty_start(const char *folder, const char *game, const char *name) {
    FK.start_n++;
    snprintf(FK.folder, sizeof FK.folder, "%s", folder ? folder : "");
    snprintf(FK.game, sizeof FK.game, "%s", game ? game : "");
    snprintf(FK.name, sizeof FK.name, "%s", name ? name : "");
    return FK.start_ret;
}
static void sora_melty_frame(void) { FK.frame_n++; }
static void sora_melty_where(float x, float y, float z, float yaw, const char *area) { FK.where_n++; }
static int sora_melty_send(int peer, const void *packet, int len) {
    const uint8_t *p = (const uint8_t *)packet;
    FK.nout++;
    int type = len > 3 ? p[3] : -1;
    if (type == NET_HELLO || type == NET_BYE) FK.hello_bye++;
    if (type == NET_SNAP) FK.snaps++;
    return len;
}
static int sora_melty_recv(uint16_t *from, void *buffer, int capacity) { return 0; }
static int sora_melty_peer(sora_melty_peer_event *out) { return 0; }
static int sora_melty_self(void) { return FK.self; }
static int sora_melty_connected(void) { return FK.connected; }
static int sora_melty_state(void) { return FK.state; }
static int sora_melty_log_next(char *line, int capacity) { return 0; }
static void sora_melty_stop(void) { FK.stop_n++; }
static double sora_melty_now_ms(void) { return 0; }
static int sora_melty_story_ready(void) { return 0; }
static int sora_melty_story_leader(void) { return 0; }
static int sora_melty_story_set(const char *key, const void *value, int len) { return 0; }
static int sora_melty_story_clear(const char *prefix) { return 0; }
static int sora_melty_story_get(const char *key, void *buffer, int capacity) { return -1; }
static int sora_melty_story_trigger(const char *key, const void *args, int len) { return 0; }
static int sora_melty_story_next(char *key, int key_capacity, void *value, int value_capacity, int *value_len, int *deleted) { return 0; }
static int sora_melty_trigger_next(uint16_t *from, char *key, int key_capacity, void *args, int args_capacity, int *args_len) { return 0; }
static void sora_melty_addon_setup(const char *addon, const char *version, const char *payload_format, float metres_per_unit) {
    FK.ad_setup_n++, FK.ad_m = metres_per_unit;
    snprintf(FK.ad_addon, sizeof FK.ad_addon, "%s", addon ? addon : "");
    snprintf(FK.ad_ver, sizeof FK.ad_ver, "%s", version ? version : "");
    snprintf(FK.ad_pay, sizeof FK.ad_pay, "%s", payload_format ? payload_format : "");
}
static void sora_melty_addon_frame(float dt, int flags, int on_screen, int drawn, int animated, int room_drawn) {}
static void sora_melty_addon_puppet(int peer, float x, float y, float z, int moving, float behind_ms, float delay_ms) {}
static void sora_melty_addon_forget(int peer) {}
// (round 2) the notes as they happen, each one line in NT ("act attack 0 m300", "played 5 attack 1 no motion m300 here", "hurt 0 4
// quarter hearts", "beat death "), and the autopilot's room side (a command queue, its reports, a steering stand-in)
static struct { char l[64][96]; int n; } NT;
static void note(const char *fmt, ...) {
    if (NT.n >= 64) return;
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(NT.l[NT.n++], sizeof NT.l[0], fmt, ap);
    va_end(ap);
}
static bool noted(const char *line) {
    for (int i = 0; i < NT.n; i++)
        if (!strcmp(NT.l[i], line)) return true;
    return false;
}
static struct {
    int on; sora_melty_pilot q[16]; int nq, rq;   // (room for every command below; pilot_cmd refuses past it)
    int rep_num[64], rep_state[64], nrep;
    int target_n, stop_n; float tx, ty, tz, tr;
    sora_melty_steer steer;   // what steer_update answers
} PL;
static void sora_melty_addon_act(const char *action, int phase, const char *detail) { note("act %s %d %s", action, phase, detail); }
static void sora_melty_addon_played(int peer, const char *action, int result, const char *what) { note("played %d %s %d %s", peer, action, result, what); }
static void sora_melty_addon_hurt(int from, float amount, const char *how) { note("hurt %d %g %s", from, amount, how); }
static void sora_melty_addon_beat(const char *what, int value, const char *detail) { note("beat %s %d %s", what, value, detail); }
static int sora_melty_addon_pilot_on(void) { return PL.on; }
static int sora_melty_addon_take_pilot(sora_melty_pilot *out) {
    if (PL.rq >= PL.nq) return 0;
    *out = PL.q[PL.rq++];
    return 1;
}
static void sora_melty_addon_report_pilot(int number, int state, float distance) {
    if (PL.nrep < 64) PL.rep_num[PL.nrep] = number, PL.rep_state[PL.nrep++] = state;
}
static void sora_melty_addon_steer_target(float x, float y, float z, float arrive_radius) { PL.target_n++, PL.tx = x, PL.ty = y, PL.tz = z, PL.tr = arrive_radius; }
static void sora_melty_addon_steer_stop(void) { PL.stop_n++; }
static void sora_melty_addon_steer_update(float dt, float x, float y, float z, sora_melty_steer *out) { *out = PL.steer; }
static int last_report(int number) {   // the last PILOT state said for that command (-1 none)
    for (int i = PL.nrep - 1; i >= 0; i--)
        if (PL.rep_num[i] == number) return PL.rep_state[i];
    return -1;
}
static void pilot_cmd(int number, int kind, const char *action) {
    sora_melty_pilot c;
    memset(&c, 0, sizeof c);
    c.number = number, c.kind = kind;
    if (action) snprintf(c.action, sizeof c.action, "%s", action);
    if (PL.nq >= (int)(sizeof PL.q / sizeof PL.q[0])) { printf("tmelty_test: the fake pilot queue is full\n"); exit(2); }
    PL.q[PL.nq++] = c;
}

// (s346 tdie) the game's side of die / the respawn (sora_totk_meltynote.h TMX)
static struct { int set_n, last_set, set_ret, leader_n, leader_n0, place_n, place_k; bool have, menu; unsigned warps; float lead[3]; } FL;
static int fake_set_life(int32_t life) { FL.set_n++, FL.last_set = life; return FL.set_ret; }
static bool fake_leader(const float feet[3], int *slot, float out[3], const char **name) {
    FL.leader_n++;
    if (!FL.have) return false;
    *slot = 1, memcpy(out, FL.lead, sizeof FL.lead), *name = "Kairi";
    return true;
}
static bool fake_place(int slot) { FL.place_n++, FL.place_k = slot; return true; }
static unsigned fake_warps(void) { return FL.warps; }
static bool fake_menu(void) { return FL.menu; }

static int g_fail, g_n;
#define CHECK(c, ...) do { g_n++; if (!(c)) { g_fail++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)
static bool streq(const char *a, const char *b) { return a && b && !strcmp(a, b); }
static void env(const char *k, const char *v) { _putenv_s(k, v ? v : ""); }   // ("" = unset, as Windows' CRT has it)
// a fresh game start: NET as at DLL load (net_init_from_env runs again), the fake room empty
static void reset(int start_ret) {
    memset(&NET, 0, sizeof NET);
    memset(&FK, 0, sizeof FK);
    FK.start_ret = start_ret, g_log[0] = 0;
}

int main(void) {
    char exe_dir[600];
    {   // SORA_ROOT = totk.exe's folder (here this test's), with its separator
        DWORD n = GetModuleFileNameA(NULL, exe_dir, sizeof exe_dir);
        while (n && exe_dir[n - 1] != 0x5c && exe_dir[n - 1] != '/') n--;
        exe_dir[n] = 0;
    }
    cfg_set("TOTK_SORA_NET_NAME", "Kairi");
    env("TOTK_SORA_MELTY", NULL), env("MELTY_NET_DIR", NULL);

    // ---- the env shim's Melty names (the Melty driver only)
    CHECK(!tnet_env("SAVAGEWIND_SORA_MELTY") && !tnet_env("MELTY_NET_DIR"), "nothing set: no Melty name answers");
    cfg_set("TOTK_SORA_MELTY", "1");   // (a totk.ini line: never "started by Melty", LoK's kairi_env.txt rule)
    CHECK(!tnet_env("SAVAGEWIND_SORA_MELTY"), "TOTK_SORA_MELTY in totk.ini is NOT read (environment only)");
    cfg_set("TOTK_SORA_MELTY", NULL);
    env("TOTK_SORA_MELTY", "1");
    CHECK(streq(tnet_env("SAVAGEWIND_SORA_MELTY"), "1"), "TOTK_SORA_MELTY from the environment = LoK's SAVAGEWIND_SORA_MELTY");
    env("TOTK_SORA_MELTY", NULL), env("MELTY_NET_DIR", "D:/lab/copyA");
    CHECK(streq(tnet_env("MELTY_NET_DIR"), "D:/lab/copyA"), "MELTY_NET_DIR passed through");
    env("MELTY_NET_DIR", NULL);
    CHECK(streq(tnet_env("SORA_ROOT"), exe_dir), "SORA_ROOT = totk.exe's folder (%s)", tnet_env("SORA_ROOT"));
    CHECK(streq(tnet_env("SAVAGEWIND_SORA_NET_NAME"), "Kairi"), "the other names as before");

    // ---- G1: not started by Melty: the room is never asked (a GitHub-style start of this DLL)
    reset(1);
    net_init_from_env();
    CHECK(FK.start_n == 0 && !NET.melty && !NET.on && !NET.sock.ok, "no TOTK_SORA_MELTY / MELTY_NET_DIR: Melty not asked, net off");
    CHECK(!strstr(g_log, "melty"), "no Melty line in the log");
    // a leftover %LOCALAPPDATA%\TearsOfTheKeyblade\melty.properties alone does nothing: the fake would say yes (start_ret 1) and
    // was not asked above

    // ---- started by Melty (play.py: TOTK_SORA_MELTY=1): Tears' folder, game, add-on; the room carries the packets
    {   // the game folder's setup marker (tools/sora/melty/build.py), for the HELLO note's version
        char p[700];
        snprintf(p, sizeof p, "%s.melty-ready.json", exe_dir);
        FILE *f = fopen(p, "wb");
        if (f) fputs("{\n \"ready\": \"tears-keyblade-melty-v1:0123456789ABCDEF\",\n \"version\": \"0.1.5-alpha\"\n}\n", f), fclose(f);
        reset(1);
        env("TOTK_SORA_MELTY", "1");
        FK.self = 3, FK.connected = 1, FK.state = 2;
        net_init_from_env();
        remove(p);
    }
    CHECK(FK.start_n == 1, "Melty asked once (%d)", FK.start_n);
    CHECK(streq(FK.folder, "TearsOfTheKeyblade"), "Tears' contract folder (%s), never LoK's LegendOfKairi", FK.folder);
    CHECK(streq(FK.game, "tears-of-the-keyblade"), "Tears' room game id (%s)", FK.game);
    CHECK(streq(FK.name, "Kairi"), "the player's name (%s)", FK.name);
    CHECK(FK.ad_setup_n == 1 && streq(FK.ad_addon, "totk-recomp/tears-of-the-keyblade"), "HELLO's add-on = Tears' (%s)", FK.ad_addon);
    {
        char want[64], pay[32];
        snprintf(want, sizeof want, "0123456789abcdef+net%d", NET_VERSION);
        snprintf(pay, sizeof pay, "kairi-sn%d", NET_VERSION);
        CHECK(streq(FK.ad_ver, want), "HELLO's version from .melty-ready.json (%s, want %s)", FK.ad_ver, want);
        CHECK(streq(FK.ad_pay, pay) && FK.ad_m == 1.0f, "payload format = LoK's packets (%s), 1 m a unit", FK.ad_pay);
    }
    CHECK(NET.melty && NET.on && !NET.sock.ok, "in the room: net on, NO UDP socket");
    CHECK(strstr(g_log, "[tnet] melty: started by Melty: asking Melty Net (contract folder %LOCALAPPDATA%") &&
          strstr(g_log, "room game tears-of-the-keyblade") && strstr(g_log, "LoK's would be LegendOfKairi / legend-of-kairi"),
          "the Tears start line");
    CHECK(strstr(g_log, "[net] on: Melty Net room (no UDP port)"), "LoK's room line");
    {
        float feet[3] = {-2350.5f, 120.25f, 1500.75f};
        memset(&g_fill, 0, sizeof g_fill);
        for (int i = 0; i < 10; i++) NET.driven = true, net_frame(feet, 100000 + 50 * (uint64_t)i);
    }
    CHECK(FK.frame_n >= 10 && FK.snaps > 0 && FK.where_n > 0, "frames pump the room, SNAPs go to it (%d frames, %d snaps)", FK.frame_n, FK.snaps);
    CHECK(FK.hello_bye == 0 && !NET.sock.ok, "never a HELLO / BYE to the room, still no socket");
    net_melty_unload();   // (tnet_unload's call in the Melty driver)
    CHECK(FK.stop_n == 1 && !NET.melty, "unload: out of the room, the client ended");
    net_set_on(false);
    env("TOTK_SORA_MELTY", NULL);

    // ---- MELTY_NET_DIR alone (Melty's lab / two-copy test) also starts; no marker = "dev" version
    reset(1);
    env("MELTY_NET_DIR", "D:/lab/copyB");
    net_init_from_env();
    CHECK(FK.start_n == 1 && NET.melty && strstr(g_log, "contract folder MELTY_NET_DIR D:/lab/copyB"), "MELTY_NET_DIR: started, its folder said");
    {
        char want[64];
        snprintf(want, sizeof want, "dev+net%d", NET_VERSION);
        CHECK(streq(FK.ad_ver, want), "no .melty-ready.json: version %s", FK.ad_ver);
    }
    net_set_on(false), net_melty_unload();

    // ---- TOTK_SORA_MELTY=0 = never, even with MELTY_NET_DIR; TOTK_SORA_NET=0 keeps the copy out
    reset(1);
    env("TOTK_SORA_MELTY", "0");
    net_init_from_env();
    CHECK(FK.start_n == 0 && !NET.melty && !NET.on, "TOTK_SORA_MELTY=0: never asked");
    env("TOTK_SORA_MELTY", "1");
    reset(1);
    cfg_set("TOTK_SORA_NET", "0");
    net_init_from_env();
    CHECK(FK.start_n == 0 && !NET.melty && !NET.on, "TOTK_SORA_NET=0: solo, Melty not asked");
    cfg_set("TOTK_SORA_NET", NULL), env("MELTY_NET_DIR", NULL);

    // ---- Melty started us but its client did not (no melty.properties): solo, no UDP port (no pin list)
    reset(0);
    cfg_set("TOTK_SORA_NET", "1");   // (play.py sets it, as LoK's play.py sets SAVAGEWIND_SORA_NET=1)
    net_init_from_env();
    CHECK(FK.start_n == 1 && FK.stop_n == 1 && !NET.melty && !NET.on && !NET.sock.ok, "client did not start: stopped, solo, no socket");
    CHECK(strstr(g_log, "Melty Net did not start") && strstr(g_log, "playing solo (no UDP port opened)"), "LoK's fallback line");

    // ---- the room refuses / closes: back to solo (no pins), never a UDP port behind the player's back
    reset(1);
    FK.self = 2, FK.connected = 1, FK.state = 2;
    net_init_from_env();
    {
        float feet[3] = {0, 0, 0};
        NET.driven = true, net_frame(feet, 200000);
        FK.state = -1;
        NET.driven = true, net_frame(feet, 200050);
    }
    CHECK(!NET.melty && !NET.on && !NET.sock.ok && FK.stop_n >= 1, "a closed room: client stopped, solo, no socket");
    CHECK(strstr(g_log, "the room refused us or closed") && strstr(g_log, "playing solo"), "LoK's drop line");
    cfg_set("TOTK_SORA_NET", NULL), env("TOTK_SORA_MELTY", NULL);

    // ======== (s341 round 2) LoK's notes as they happen + the autopilot (sora_totk_meltynote.h)
    memset(&NET, 0, sizeof NET), memset(&NT, 0, sizeof NT);
    // ---- ACT: attack (LoK note_act_attack / note_act_tick)
    tmn_attack(300), tmn_act_tick(false), tmn_jump_tick(true, false), tmn_hurt(12, false), tmn_hurt(8, false), tmn_life(0, true, 1);
    CHECK(NT.n == 0, "Melty off: no note at all (%d)", NT.n);
    memset(&TMN, 0, sizeof TMN), TMN.hurt_prev = -1;
    NET.melty = true;
    tmn_attack(300);
    CHECK(NT.n == 1 && streq(NT.l[0], "act attack 0 m300"), "a swing: ACT start m300 (%s)", NT.l[0]);
    tmn_act_tick(true);
    CHECK(NT.n == 1, "still swinging: nothing");
    tmn_attack(301);
    CHECK(NT.n == 3 && streq(NT.l[1], "act attack 1 ") && streq(NT.l[2], "act attack 0 m301"), "the next swing: the first ends, the next starts");
    tmn_act_tick(false);
    CHECK(NT.n == 4 && streq(NT.l[3], "act attack 1 "), "the swing stops: ACT end");
    tmn_act_tick(false);
    CHECK(NT.n == 4, "one end only");
    // ---- ACT: jump ("m3", "m201" for the High Jump), on the jump's start only
    NT.n = 0;
    tmn_jump_tick(true, false), tmn_jump_tick(true, false), tmn_jump_tick(false, false), tmn_jump_tick(true, true);
    CHECK(NT.n == 2 && streq(NT.l[0], "act jump 0 m3") && streq(NT.l[1], "act jump 0 m201"), "jumps: m3, then the High Jump m201 (%d)", NT.n);
    // ---- HURT (LoK note_hurt: raw life drops, quarter hearts; a skip forgets the last life)
    NT.n = 0;
    tmn_hurt(12, false), tmn_hurt(8, false), tmn_hurt(8, false), tmn_hurt(10, false), tmn_hurt(9, false);
    CHECK(NT.n == 2 && streq(NT.l[0], "hurt 0 4 quarter hearts") && streq(NT.l[1], "hurt 0 1 quarter hearts"), "drops of 4 and 1, a heal says nothing");
    tmn_hurt(9, true), tmn_hurt(3, false);
    CHECK(NT.n == 2, "a load / dead / Mickey's rescue in between: the next life is a new start");
    tmn_hurt(-1, false), tmn_hurt(2, false);
    CHECK(NT.n == 2, "no life read: forgotten too");
    // ---- BEAT death / revive (LoK sora.c: life 0; back = life with Link on the ground for DEAD_HOLD frames)
    NT.n = 0;
    tmn_life(12, true, 1), tmn_life(0, false, 2), tmn_life(0, false, 3);
    CHECK(NT.n == 1 && streq(NT.l[0], "beat death 0 "), "death once");
    tmn_life(4, false, 4);
    for (uint64_t f = 5; f < 5 + TMN_DEAD_HOLD; f++) tmn_life(4, true, f);
    CHECK(NT.n == 1, "not back before %d frames on the ground", TMN_DEAD_HOLD);
    tmn_life(4, false, 70);   // (off the ground: the count starts again)
    for (uint64_t f = 71; f < 71 + TMN_DEAD_HOLD; f++) tmn_life(4, true, f);
    CHECK(NT.n == 1, "the count starts again after leaving the ground");
    tmn_life(4, true, 71 + TMN_DEAD_HOLD);
    CHECK(NT.n == 2 && streq(NT.l[1], "beat revive 0 "), "revive after %d frames on the ground", TMN_DEAD_HOLD);
    tmn_life(-1, true, 200), tmn_life(4, true, 201);
    CHECK(NT.n == 2, "nothing more");
    // ---- PLAYED (LoK av_note_played)
    {
        const int n = (int)(sizeof kh_ptya / sizeof kh_ptya[0]), atk = kh_ptya[0].motion * 4 + 3, idle = 0;
        NT.n = 0;
        memset(TMN.act_slot, 0, sizeof TMN.act_slot);
        tmn_played(1, 5, kh_ptya, n, atk, false, true, true);
        CHECK(NT.n == 0, "the frame he appears: nothing");
        tmn_played(1, 5, kh_ptya, n, atk, false, false, true);
        CHECK(NT.n == 0, "the same slot: nothing");
        tmn_played(1, 5, kh_ptya, n, idle, false, false, true);
        CHECK(NT.n == 0, "not an attack: nothing");
        int kind = tmn_played(1, 5, kh_ptya, n, atk, false, false, true);
        char want[96];
        snprintf(want, sizeof want, "played 5 attack 0 m%d", kh_ptya[0].motion);
        CHECK(kind == NACT_ATTACK && NT.n == 1 && streq(NT.l[0], want), "his swing played: %s", NT.l[0]);
        tmn_played(1, 5, kh_ptya, n, idle, false, false, true), tmn_played(1, 5, kh_ptya, n, atk, false, false, false);
        snprintf(want, sizeof want, "played 5 attack 1 no motion m%d here", kh_ptya[0].motion);
        CHECK(NT.n == 2 && streq(NT.l[1], want), "no motion here: refused (%s)", NT.l[1]);
        tmn_played(1, 5, kh_ptya, n, 3 * 4 + 2, false, false, true);
        CHECK(NT.n == 3 && streq(NT.l[2], "played 5 jump 0 m3"), "his jump: %s", NT.l[2]);
        tmn_played(1, 5, kh_ptya, n, 201 * 4, false, false, true);
        CHECK(NT.n == 4 && streq(NT.l[3], "played 5 jump 0 m201"), "his High Jump: %s", NT.l[3]);
        tmn_played(1, 5, kh_ptya, n, atk, true, false, true);
        CHECK(NT.n == 4 && TMN.act_slot[1] == -1, "a board / bone pose: nothing, forgotten");
        tmn_played(1, -1, kh_ptya, n, idle, false, false, true), tmn_played(1, -1, kh_ptya, n, atk, false, false, true);
        CHECK(NT.n == 4, "not a room peer: nothing");
        tmn_played(2, 6, NULL, 0, idle, false, false, true), tmn_played(2, 6, NULL, 0, atk, false, false, true);
        CHECK(NT.n == 4, "no table for his body (a form this copy did not read): no attack PLAYED");
        NET.melty = false;
        tmn_played(3, 7, kh_ptya, n, idle, false, false, true), tmn_played(3, 7, kh_ptya, n, atk, false, false, true);
        CHECK(NT.n == 4, "Melty off: nothing");
        CHECK(tmn_played(NET_MAX_PEERS, 7, kh_ptya, n, atk, false, false, true) == 0 && tmn_played(-1, 7, kh_ptya, n, atk, false, false, true) == 0,
              "a slot out of range: nothing (no write)");
        NET.melty = true;
    }
    // ---- FRAME flags (LoK note_flags): no AIR / CUTSCENE / COMBAT ever (LoK sets none)
    {
        const int F = ~SORA_MELTY_FRAME_FOCUSED;
        CHECK((tmn_flags(false, false, false, false, false) & F) == 0, "playing: no flag");
        CHECK((tmn_flags(true, false, false, false, false) & F) == (SORA_MELTY_FRAME_MENU | SORA_MELTY_FRAME_PAUSED), "the KH2 camp: MENU + PAUSED");
        CHECK((tmn_flags(false, true, false, false, false) & F) == SORA_MELTY_FRAME_MENU, "the title: MENU");
        CHECK((tmn_flags(false, false, true, false, false) & F) == SORA_MELTY_FRAME_PAUSED, "the paused tick: PAUSED");
        CHECK((tmn_flags(false, false, false, true, true) & F) == (SORA_MELTY_FRAME_LOADING | SORA_MELTY_FRAME_DEAD), "loading + dead");
        CHECK(!(tmn_flags(true, true, true, true, true) & (SORA_MELTY_FRAME_AIR | SORA_MELTY_FRAME_CUTSCENE | SORA_MELTY_FRAME_COMBAT)),
              "never AIR / CUTSCENE / COMBAT (LoK sets none)");
    }
    // ---- on screen (LoK av_note_drawn: a 1 m ball at his chest in the view), the view from TotK's look-at camera
    {
        double eye[3] = {0, 2, 0}, tg[3] = {0, 2, 10}, down[3] = {0, -5, 0};
        float a[3] = {0, 1, 10}, behind[3] = {0, 1, -10}, side[3] = {60, 1, 10}, beyond[3] = {0, 1, 2000}, edge[3] = {9, 1, 10};
        TMN.cam_ok = tmn_cam(eye, tg, 1.0f, TMN.view, TMN.proj);
        CHECK(TMN.cam_ok && tmn_on_screen(a), "in front: on screen");
        CHECK(!tmn_on_screen(behind) && !tmn_on_screen(side) && !tmn_on_screen(beyond), "behind / far aside / past far: not");
        CHECK(tmn_on_screen(edge), "aside but in the 16:9 view (x 9 at 10 m: tan 0.5 * 16/9 = 0.97)");
        CHECK(!tmn_cam(eye, down, 1.0f, TMN.view, TMN.proj) && !tmn_cam(eye, eye, 1.0f, TMN.view, TMN.proj) && !tmn_cam(eye, tg, 0, TMN.view, TMN.proj),
              "straight down / no direction / no fovy: no camera");
        TMN.cam_ok = false;
        CHECK(!tmn_on_screen(a), "no camera: not counted on screen (LoK)");
    }
    // ---- the autopilot (LoK sora_net_pilot.h bound to Tears: the test pad's stick on the camera, X = jump, Y = attack)
    {
        float feet[3] = {0, 0, 0}, cfz[2] = {0, 1}, cfx[2] = {1, 0};
        uint64_t t = 1000000;
        memset(&PL, 0, sizeof PL), g_log[0] = 0;
        TmnPad o = tmn_pilot(true, 0.016f, feet, 0, cfz, t);
        CHECK(!o.stick && !o.press && g_tmn_np.cmds == 0, "autopilot off (pilot not on): nothing driven");
        PL.on = 1;
        pilot_cmd(1, SORA_MELTY_PILOT_GOTO, NULL);
        PL.q[0].x = 0, PL.q[0].y = 0, PL.q[0].z = 10;
        PL.steer.heading = 0, PL.steer.distance = 10;
        o = tmn_pilot(true, 0.016f, feet, 0, cfz, t += 16);
        CHECK(PL.target_n == 1 && PL.tz == 10 && PL.tr == NP_ARRIVE_M && strstr(g_log, "took its first command"), "goto: the kit's target, first command said");
        CHECK(o.stick && fabsf(o.lx) < 1e-4f && fabsf(o.ly - 1) < 1e-4f && last_report(1) == SORA_MELTY_PILOT_MOVING, "goto north, camera north: stick up, moving");
        o = tmn_pilot(true, 0.016f, feet, 0, cfx, t += 16);
        CHECK(o.stick && fabsf(o.lx - 1) < 1e-4f && fabsf(o.ly) < 1e-4f, "camera east: stick right (the seek aid's x = -sin(rel)) %.2f %.2f", o.lx, o.ly);
        o = tmn_pilot(false, 0.016f, feet, 0, cfz, t += 16);
        CHECK(!o.stick, "not driving: no stick");
        PL.steer.arrived = 1, PL.steer.distance = 0.5f;
        o = tmn_pilot(true, 0.016f, feet, 0, cfz, t += 16);
        CHECK(!o.stick && last_report(1) == SORA_MELTY_PILOT_ARRIVED, "arrived: said, stick let go");
        memset(&PL.steer, 0, sizeof PL.steer);
        // act jump: one X press on a driven update
        pilot_cmd(2, SORA_MELTY_PILOT_ACT, "jump");
        o = tmn_pilot(false, 0.016f, feet, 0, cfz, t += 16);
        CHECK(o.press == 0 && last_report(2) == SORA_MELTY_PILOT_ARRIVED, "act jump taken; not driving: no press yet");
        o = tmn_pilot(true, 0.016f, feet, 0, cfz, t += 16);
        CHECK(o.press == TMN_BTN_JUMP, "the jump press: X");
        o = tmn_pilot(true, 0.016f, feet, 0, cfz, t += 16);
        CHECK(o.press == 0, "one press only");
        // act attack 1 s: 4 presses of Y, one each 300 ms (LoK atk_cmd_press)
        pilot_cmd(3, SORA_MELTY_PILOT_ACT, "attack");
        PL.q[PL.nq - 1].has_seconds = 1, PL.q[PL.nq - 1].seconds = 1.0f;
        int presses = 0;
        for (int i = 0; i < 120; i++) {
            o = tmn_pilot(true, 0.016f, feet, 0, cfz, t += 16);
            if (o.press & TMN_BTN_ATTACK) presses++;
        }
        CHECK(presses == 4 && last_report(3) == SORA_MELTY_PILOT_ARRIVED, "act attack 1 s: 4 Y presses (%d), then done", presses);
        // presses never fired for 15 s (no driven update): dropped, the command failed
        pilot_cmd(4, SORA_MELTY_PILOT_ACT, "attack");
        tmn_pilot(false, 0.016f, feet, 0, cfz, t += 16);
        o = tmn_pilot(false, 0.016f, feet, 0, cfz, t += TMN_ATK_EXPIRE_MS + 1);
        o = tmn_pilot(false, 0.016f, feet, 0, cfz, t += 16);
        CHECK(TMN.atk_dropped == 1 && last_report(4) == SORA_MELTY_PILOT_FAILED, "unfired 15 s: dropped, failed");
        // face: a light push towards the heading until Link faces it
        pilot_cmd(5, SORA_MELTY_PILOT_FACE, NULL);
        PL.q[PL.nq - 1].yaw = 1.5707963f;
        o = tmn_pilot(true, 0.016f, feet, 0, cfz, t += 16);
        CHECK(last_report(5) == SORA_MELTY_PILOT_ARRIVED && o.stick && fabsf(o.lx + TMN_FACE_PUSH) < 1e-3f && fabsf(o.ly) < 1e-3f,
              "face east (camera north): a light push %.2f %.2f", o.lx, o.ly);
        o = tmn_pilot(true, 0.016f, feet, 1.5f, cfz, t += 16);
        CHECK(!o.stick && TMN.face_left == 0, "faced: no more push");
        // (review341m F4) autopilot off in the middle of a face: the push stops at once, and stays stopped when it is back
        pilot_cmd(51, SORA_MELTY_PILOT_FACE, NULL);
        PL.q[PL.nq - 1].yaw = 1.5707963f;
        o = tmn_pilot(true, 0.016f, feet, 0, cfz, t += 16);
        CHECK(o.stick && TMN.face_left > 0, "face again: pushing");
        PL.on = 0;
        o = tmn_pilot(true, 0.016f, feet, 0, cfz, t += 16);
        CHECK(!o.stick && TMN.face_left == 0, "autopilot off mid-face: the push let go");
        PL.on = 1;
        o = tmn_pilot(true, 0.016f, feet, 0, cfz, t += 16);
        CHECK(!o.stick, "autopilot back: no leftover face push");
        // attack <peer> not drawn here: failed; autopilot off with a goto running: let go
        pilot_cmd(6, SORA_MELTY_PILOT_ATTACK, NULL);
        PL.q[PL.nq - 1].peer = 9;
        tmn_pilot(true, 0.016f, feet, 0, cfz, t += 16);
        CHECK(last_report(6) == SORA_MELTY_PILOT_FAILED, "attack a player not drawn here: failed");
        pilot_cmd(7, SORA_MELTY_PILOT_GOTO, NULL);
        PL.q[PL.nq - 1].z = 5;
        PL.steer.heading = 0, PL.steer.distance = 5;
        o = tmn_pilot(true, 0.016f, feet, 0, cfz, t += 16);
        PL.on = 0;
        o = tmn_pilot(true, 0.016f, feet, 0, cfz, t += 16);
        CHECK(!o.stick && PL.stop_n >= 1, "autopilot off: the goto let go");
        PL.on = 1;
        tmn_pilot(true, 0.016f, feet, 0, cfz, t += 16);
        CHECK(last_report(7) == SORA_MELTY_PILOT_FAILED, "back on: the command the blip let go is answered failed");
        pilot_cmd(8, SORA_MELTY_PILOT_LEVEL, NULL);
        tmn_pilot(true, 0.016f, feet, 0, cfz, t += 16);
        CHECK(last_report(8) == SORA_MELTY_PILOT_FAILED, "level: not done (LoK), failed");
        NET.melty = false;
        pilot_cmd(9, SORA_MELTY_PILOT_ACT, "jump");
        o = tmn_pilot(true, 0.016f, feet, 0, cfz, t += 16);
        CHECK(!o.press && last_report(9) == -1, "Melty off: no command taken");
    }
    // ---- (s346 tdie + review347) act pause = one + press (arrived at the press); die = life 0 once, TotK's own death, nothing
    // written back; the Continue press; the respawn placement after TotK's own reload only; act <other> still failed
    {
        float feet[3] = {0, 0, 0}, cfz[2] = {0, 1};
        uint64_t t = 5000000;
        memset(&PL, 0, sizeof PL), memset(&FL, 0, sizeof FL), g_log[0] = 0;
        NET.melty = true, PL.on = 1;
        TMX.set_life = fake_set_life, TMX.leader = fake_leader, TMX.place = fake_place, TMX.warps = fake_warps, TMX.menu_open = fake_menu;
        TmnLife in = {.world = true, .loading = false, .free = true, .life = 12, .gameover = false};
        // act pause: moving, one + press on the next driven update, arrived then, never again
        pilot_cmd(20, SORA_MELTY_PILOT_ACT, "pause");
        tmn_respawn_tick(&in, t);
        TmnPad o = tmn_pilot(false, 0.016f, feet, 0, cfz, t);
        CHECK(last_report(20) == SORA_MELTY_PILOT_MOVING && !(o.press & TMN_BTN_PLUS), "act pause: moving; not driving, no camp: no press yet");
        o = tmn_pilot(true, 0.016f, feet, 0, cfz, t += 16);
        CHECK(o.press == TMN_BTN_PLUS && last_report(20) == SORA_MELTY_PILOT_ARRIVED, "act pause: the + press (bit 10), arrived %llx", (unsigned long long)o.press);
        o = tmn_pilot(true, 0.016f, feet, 0, cfz, t += 16);
        CHECK(o.press == 0, "act pause: one press only");
        // M2: the camp is open (no driven update): a second pause presses + at once (it closes the camp)
        FL.menu = true;
        pilot_cmd(30, SORA_MELTY_PILOT_ACT, "pause");
        o = tmn_pilot(false, 0.016f, feet, 0, cfz, t += 16);
        CHECK(o.press == TMN_BTN_PLUS && last_report(30) == SORA_MELTY_PILOT_ARRIVED, "pause while the camp is open: + at once, arrived");
        // M2: a goto behind the camp (never driven): failed after 15 s, not stuck
        pilot_cmd(31, SORA_MELTY_PILOT_GOTO, NULL);
        PL.q[PL.nq - 1].z = 5;
        tmn_pilot(false, 0.016f, feet, 0, cfz, t += 16);
        CHECK(last_report(31) == SORA_MELTY_PILOT_MOVING, "goto behind the camp: moving");
        for (int i = 0; i < 1000; i++) tmn_pilot(false, 0.016f, feet, 0, cfz, t += 16);
        CHECK(last_report(31) == SORA_MELTY_PILOT_FAILED && g_tmn_np.mode == NP_NONE, "goto not driven for 15 s: failed, let go");
        FL.menu = false;
        // M2: a pause never pressed (no driven update, no camp) fails after 15 s; a newer command ends a pending pause idle
        pilot_cmd(32, SORA_MELTY_PILOT_ACT, "pause");
        tmn_pilot(false, 0.016f, feet, 0, cfz, t += 16);
        for (int i = 0; i < 1000; i++) o = tmn_pilot(false, 0.016f, feet, 0, cfz, t += 16);
        o = tmn_pilot(true, 0.016f, feet, 0, cfz, t += 16);
        CHECK(last_report(32) == SORA_MELTY_PILOT_FAILED && !(o.press & TMN_BTN_PLUS), "pause unpressed 15 s: failed, never pressed later");
        pilot_cmd(33, SORA_MELTY_PILOT_ACT, "pause");
        tmn_pilot(false, 0.016f, feet, 0, cfz, t += 16);
        pilot_cmd(34, SORA_MELTY_PILOT_STAY, NULL);
        tmn_pilot(false, 0.016f, feet, 0, cfz, t += 16);
        o = tmn_pilot(true, 0.016f, feet, 0, cfz, t += 16);
        CHECK(last_report(33) == SORA_MELTY_PILOT_IDLE && !(o.press & TMN_BTN_PLUS), "a newer command ends the pending pause idle: no press");
        // act <other>: still NetPilot's "failed"
        unsigned f0 = g_tmn_np.failed;
        pilot_cmd(21, SORA_MELTY_PILOT_ACT, "dance");
        tmn_pilot(true, 0.016f, feet, 0, cfz, t += 16);
        CHECK(last_report(21) == SORA_MELTY_PILOT_FAILED && g_tmn_np.failed == f0 + 1, "act dance: failed (LoK's NetPilot answer)");
        // M3: die while TotK is not in free play (an event / screen): waits, no write
        in.free = false;
        pilot_cmd(22, SORA_MELTY_PILOT_DIE, NULL);
        tmn_respawn_tick(&in, t += 16), tmn_pilot(false, 0.016f, feet, 0, cfz, t);
        tmn_respawn_tick(&in, t += 16), tmn_pilot(false, 0.016f, feet, 0, cfz, t);
        CHECK(last_report(22) == SORA_MELTY_PILOT_MOVING && FL.set_n == 0 && TMN.die_want == 22, "die taken: moving, nothing written outside free play");
        in.free = true;
        tmn_respawn_tick(&in, t += 16), tmn_pilot(true, 0.016f, feet, 0, cfz, t);
        CHECK(FL.set_n == 1 && FL.last_set == 0 && TMN.die_num == 22, "free play: life 0 written once (sora_totk_link_set_life(0))");
        // TotK's own death: life reads 0 -> arrived; the BEAT death note from tmn_life; nothing written while dead / Game Over / loading
        in.life = 0;
        tmn_life(in.life, true, 1);
        tmn_respawn_tick(&in, t += 16), tmn_pilot(false, 0.016f, feet, 0, cfz, t);
        CHECK(last_report(22) == SORA_MELTY_PILOT_ARRIVED && noted("beat death 0 ") && TMN.rs == TMN_RS_DEAD, "die arrived, BEAT death, respawn waits");
        int presses = 0;
        in.gameover = true;
        for (int i = 0; i < 600; i++) {   // 9.6 s of the Game Over screen
            tmn_respawn_tick(&in, t += 16);
            o = tmn_pilot(false, 0.016f, feet, 0, cfz, t);
            if (o.press & TMN_BTN_A) presses++;
        }
        CHECK(presses == 3 && strstr(g_log, "FALLBACK PRESS A"), "Game Over: the logged Continue press after 3 s, again each 3 s (%d)", presses);
        in.gameover = false, in.loading = true, in.free = false, in.world = false, in.life = -1;   // TotK's own load
        for (int i = 0; i < 100; i++) tmn_respawn_tick(&in, t += 16), tmn_pilot(false, 0.016f, feet, 0, cfz, t);
        CHECK(FL.set_n == 1 && FL.place_n == 0 && FL.leader_n == 0, "dead / Game Over / loading: no write back, no placement asked");
        // M3: back in the world but an event runs (no free play): not the death's end yet
        in.world = true, in.loading = false, in.life = 12;
        for (int i = 0; i < 100; i++) tmn_respawn_tick(&in, t += 16);
        CHECK(!TMN.rs_end && FL.place_n == 0, "the reload's event: not the death's end");
        // the reload is over: settle, then the placement asked (the friend 12 m away: the warp to a friend)
        in.free = true;
        FL.lead[0] = 12, FL.lead[1] = 0, FL.lead[2] = 0, FL.have = true;
        tmn_respawn_tick(&in, t += 16);
        CHECK(TMN.rs_end && FL.place_n == 0, "the death's end seen; settling");
        for (int i = 0; i < 100; i++) tmn_respawn_tick(&in, t += 16);
        CHECK(FL.place_n == 1 && FL.place_k == 1 && TMN.rs == TMN_RS_WARP && strstr(g_log, "12.00 m away: asked the warp"), "placement asked, beside slot 1 (%d)", FL.place_n);
        // M3: the warp never starts (refused): asked again after 4 s, at most 3 asks inside 10 s; an unrelated later load is not "placed"
        for (int i = 0; i < 900; i++) tmn_respawn_tick(&in, t += 16);   // 14.4 s
        CHECK(FL.place_n == 3 && TMN.rs == TMN_RS_NONE && strstr(g_log, "the warp never started (3 ask(s)"), "refused warp: 3 asks in 10 s, then Link stays (%d)", FL.place_n);
        unsigned placed0 = TMN.placed;
        in.loading = true, in.world = false;
        tmn_respawn_tick(&in, t += 16);
        in.loading = false, in.world = true;
        for (int i = 0; i < 100; i++) tmn_respawn_tick(&in, t += 16);
        CHECK(TMN.placed == placed0, "a later load of his own is not counted as placed");
        // the warp that starts: its own load, then the distance said
        FL.place_n = 0, g_log[0] = 0;
        in.life = 0, in.gameover = true;
        tmn_respawn_tick(&in, t += 16);
        in.gameover = false, in.life = 12;
        for (int i = 0; i < 100; i++) tmn_respawn_tick(&in, t += 16);
        FL.warps++;   // (twp_fire: TotK's fast travel taken)
        tmn_respawn_tick(&in, t += 16);
        CHECK(FL.place_n == 1 && strstr(g_log, "the warp started"), "a warp that starts: said");
        in.loading = true, in.world = false, in.free = false;
        tmn_respawn_tick(&in, t += 16);
        in.loading = false, in.world = true, in.free = true, feet[0] = in.feet[0] = 11;
        tmn_respawn_tick(&in, t += 16);
        CHECK(FL.place_n == 1 && TMN.rs == TMN_RS_NONE && strstr(g_log, "after the warp: Kairi 1.00 m away"), "after the warp: the distance said, asked once");
        CHECK(FL.set_n == 1, "life written once in all");
        // M1: life 0 and back without TotK's Game Over or a reload (Heartless / Mickey write life back): no placement
        g_log[0] = 0, FL.place_n = 0, FL.leader_n0 = FL.leader_n, feet[0] = in.feet[0] = 0;
        in.life = 0;
        tmn_respawn_tick(&in, t += 16);
        in.life = 1;
        for (int i = 0; i < 100; i++) tmn_respawn_tick(&in, t += 16);
        CHECK(FL.leader_n == FL.leader_n0 && FL.place_n == 0 && TMN.rs == TMN_RS_NONE && strstr(g_log, "without TotK's Game Over or reload: not a death"),
              "life back without TotK's death: no placement");
        // a player's own death (no die, autopilot off) with the friend 2 m away: no press, no move, "beside already"
        PL.on = 0, g_log[0] = 0, TMN.die_driven = false;
        in.life = 0, FL.lead[0] = 2;
        tmn_respawn_tick(&in, t += 16);
        in.gameover = true, presses = 0;
        for (int i = 0; i < 600; i++) {
            tmn_respawn_tick(&in, t += 16);
            if (tmn_pilot(false, 0.016f, feet, 0, cfz, t).press & TMN_BTN_A) presses++;
        }
        CHECK(presses == 0, "a player's own death, autopilot off: no Continue press (he presses it)");
        in.gameover = false, in.life = 12;
        for (int i = 0; i < 100; i++) tmn_respawn_tick(&in, t += 16);
        CHECK(FL.place_n == 0 && strstr(g_log, "beside Kairi already: 2.00 m"), "friend within 4 m: no move, distance said");
        // L4: Game Over presses restart per death (3 s wait again), and running out is said once
        PL.on = 1, g_log[0] = 0;
        in.life = 0, in.gameover = true, presses = 0;
        for (int i = 0; i < 1300; i++) {   // 20.8 s: 5 presses (3, 6, 9, 12, 15 s), then "no more presses"
            tmn_respawn_tick(&in, t += 16);
            if (tmn_pilot(false, 0.016f, feet, 0, cfz, t).press & TMN_BTN_A) presses++;
        }
        CHECK(presses == TMN_GO_PRESS_MAX && strstr(g_log, "no more presses"), "5 presses at most, then said once (%d)", presses);
        in.gameover = false, in.loading = true, in.world = false, in.free = false;   // the reload, then a 2nd death inside the settle
        tmn_respawn_tick(&in, t += 16);
        in.loading = false, in.world = true, in.free = true, in.life = 12;
        tmn_respawn_tick(&in, t += 16);
        in.life = 0, in.gameover = true, presses = 0;
        unsigned d0 = TMN.deaths;
        for (int i = 0; i < 200; i++) {   // 3.2 s
            tmn_respawn_tick(&in, t += 16);
            if (tmn_pilot(false, 0.016f, feet, 0, cfz, t).press & TMN_BTN_A) presses++;
        }
        CHECK(TMN.deaths == d0 + 1 && presses == 1, "a 2nd death in the settle: counted, the 3 s wait again (%d presses)", presses);
        in.gameover = false, in.life = 12;
        // L5: out of the room in the middle of a death: dropped
        in.life = 0;
        tmn_respawn_tick(&in, t += 16);
        NET.melty = false;
        tmn_respawn_tick(&in, t += 16);
        CHECK(TMN.rs == TMN_RS_NONE && !TMN.die_driven, "out of the room: the respawn state dropped");
        NET.melty = true, in.life = 12;
        tmn_respawn_tick(&in, t += 16);
        // die refused by the exe: failed at once
        FL.set_ret = -1;
        pilot_cmd(23, SORA_MELTY_PILOT_DIE, NULL);
        tmn_pilot(true, 0.016f, feet, 0, cfz, t += 16);
        tmn_respawn_tick(&in, t += 16);
        CHECK(last_report(23) == SORA_MELTY_PILOT_FAILED, "die refused by the exe: failed");
        // die written but no death (life stays): failed after 5 s, nothing written back
        FL.set_ret = 12;
        int sets = FL.set_n;
        pilot_cmd(24, SORA_MELTY_PILOT_DIE, NULL);
        tmn_pilot(true, 0.016f, feet, 0, cfz, t += 16);
        for (int i = 0; i < 400; i++) tmn_respawn_tick(&in, t += 16), tmn_pilot(true, 0.016f, feet, 0, cfz, t);
        CHECK(last_report(24) == SORA_MELTY_PILOT_FAILED && FL.set_n == sets + 1 && FL.last_set == 0, "no death in 5 s: failed, no write back");
        // L1: a die taken, autopilot off before its write: failed, nothing written
        sets = FL.set_n, in.free = false;
        pilot_cmd(25, SORA_MELTY_PILOT_DIE, NULL);
        tmn_pilot(true, 0.016f, feet, 0, cfz, t += 16);
        PL.on = 0;
        tmn_pilot(true, 0.016f, feet, 0, cfz, t += 16);
        in.free = true;
        tmn_respawn_tick(&in, t += 16);
        CHECK(last_report(25) == SORA_MELTY_PILOT_FAILED && FL.set_n == sets, "autopilot off before the write: failed, nothing written");
        PL.on = 1;
        // L2: a die taken behind a menu (paused ticks only) for 6 s: failed there, never written later
        pilot_cmd(26, SORA_MELTY_PILOT_DIE, NULL);
        for (int i = 0; i < 380; i++) tmn_pilot(false, 0.016f, feet, 0, cfz, t += 16);
        tmn_respawn_tick(&in, t += 16);
        CHECK(last_report(26) == SORA_MELTY_PILOT_FAILED && FL.set_n == sets, "die 6 s old: failed in the paused tick, no late write");
        // L3: a die written, a newer command next: the die ends (idle: its death not read yet)
        pilot_cmd(27, SORA_MELTY_PILOT_DIE, NULL);
        tmn_pilot(true, 0.016f, feet, 0, cfz, t += 16);
        tmn_respawn_tick(&in, t += 16);
        pilot_cmd(28, SORA_MELTY_PILOT_STAY, NULL);
        tmn_pilot(true, 0.016f, feet, 0, cfz, t += 16);
        CHECK(last_report(27) == SORA_MELTY_PILOT_IDLE && TMN.die_num == 0, "a written die ended by a newer command: idle");
        // the key off: the death is still the game's, no placement
        TMN.respawn_key = 1, g_log[0] = 0, FL.leader_n0 = FL.leader_n;
        in.life = 0, in.gameover = true;
        tmn_respawn_tick(&in, t += 16);
        in.gameover = false, in.life = 12;
        for (int i = 0; i < 100; i++) tmn_respawn_tick(&in, t += 16);
        CHECK(FL.leader_n == FL.leader_n0 && !strstr(g_log, "beside"), "TOTK_SORA_MELTY_RESPAWN=0: no placement");
    }

    printf("tmelty_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
