// Sora in TotK (Tears of the Keyblade), co-op stage 0 (s324 tcoop01): Legend of Kairi's net core compiled with the Tears
// clang + -DSORA_TOTK: the env shim (B3), the sora.c stubs LoK's runtime/test/net_glue_test.c uses (B1), sora_net.h itself
// (D:/SoraBotW/src/sw-a41 through -I) and the two Savage Wind exe functions it links. Needs only the exe's sora_totk_cfg,
// LOG, <winsock2.h> before <windows.h> and the C library: tools/sora/driver/tnet_test.c compiles it alone (no game, no
// socket). Included by sora_totk_net.h (the co-op driver, SORA_TOTK_NET). The LoK files stay unchanged.
#pragma once
// ---- B3: LoK's env names -> the exe's cfg (environment, else totk.ini without "TOTK_")
// (s334 trcfix, review334b F2) a value's room: was 96 (a PEERS line of three full MagicDNS names, typed into the Multiplayer .bat
// by hand, lost its last friend silently). 1024 = totk.ini's own line limit (runtime/cfg.c cfg_load's t[1024], key included) and
// more than LoK's pin list takes (NET_MAX_PEERS 3 items of at most 263 letters each, sora_net.h net_pin_list's item[264]); the
// environment (the .bat's set lines) has no limit of its own: a longer value is cut and logged once, by its name only (no value:
// the friends list stays out of bug reports)
#define TNET_ENV_MAX 1024
static const char *tnet_env(const char *k) {
    static char vals[8][TNET_ENV_MAX];   // (a few names are asked at once by one caller: a small ring of copies)
    static bool cut_said;
    static int vi;
    if (!k) return NULL;
#if defined(SORA_MELTY) || defined(SORA_MELTY_FAKE)
    // (s341 tmeltynet, co-op stage 8) the MELTY driver only (build_driver.sh SORA_TOTK_MELTY=1; tmelty_test.c): LoK's G1 names.
    //   SAVAGEWIND_SORA_MELTY -> TOTK_SORA_MELTY from the ENVIRONMENT only (LoK: never kairi_env.txt; here never totk.ini): Melty's
    //                            play.py sets 1 ("Melty started this copy"), 0 = never; a leftover melty.properties alone does nothing
    //   MELTY_NET_DIR          -> itself (Melty's lab / two-copy test sets it: each copy its own contract folder)
    //   SORA_ROOT              -> the folder of totk.exe (its .melty-ready.json = the HELLO note's release id, LoK net_note_setup)
    // Every other build (single player, the GitHub multiplayer driver) keeps the names unset, exactly as before.
    if (!strcmp(k, "SAVAGEWIND_SORA_MELTY")) return getenv("TOTK_SORA_MELTY");
    if (!strcmp(k, "MELTY_NET_DIR")) return getenv("MELTY_NET_DIR");
    if (!strcmp(k, "SORA_ROOT")) {
        static char root[600];
        DWORD n = GetModuleFileNameA(NULL, root, (DWORD)sizeof root);
        if (!n || n >= sizeof root) return NULL;
        while (n && root[n - 1] != 0x5c && root[n - 1] != '/') n--;   // (0x5c: a backslash; keeps the separator)
        root[n] = 0;
        return n ? root : NULL;
    }
#endif
    if (!strncmp(k, "SAVAGEWIND_SORA_", 16)) {
        const char *rest = k + 16;
        if (!strcmp(rest, "MELTY") || !strcmp(rest, "MODEL") || !strcmp(rest, "POSE")) return NULL;   // (Melty: stage 8; the bodies: netav)
        char name[96];
        snprintf(name, sizeof name, "TOTK_SORA_%s", rest);
        const char *v = sora_totk_cfg(name);
        if ((!v || !*v) && !strcmp(rest, "NET_PORT")) v = "7792";             // (GUESS pick, see the top)
        if ((!v || !*v) && !strcmp(rest, "NET_RELEASE")) v = "tears-dev";     // (no manifest.json in Tears: never LoK's "dev")
        if (!v) return NULL;
        char *o = vals[vi++ & 7];
        if ((size_t)snprintf(o, sizeof vals[0], "%s", v) >= sizeof vals[0] && !cut_said)
            cut_said = true, LOG("[net] %s is longer than %d letters: cut (keep it shorter)", name, TNET_ENV_MAX - 1);
        return o;
    }
    return NULL;   // (MELTY_NET_DIR, SORA_ROOT, SAVAGEWIND_LINK_*, SAVAGEWIND_ROMFS_OVERLAY: none in Tears)
}

// ---- B1: the sora.c parts of LoK's net glue (runtime/test/net_glue_test.c's stubs, as no-ops)
// (s324 tcoop02) TNET_STAGE2 = the co-op driver: fx_mine + the remote party are real there (sora_totk_net.h /
// sora_totk_netparty.h define them, sora_net.h declares them); tnet_test.c keeps the stage-1 stubs
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wunused-function"   // (stubs sora_net.h declares; some of its callers are LoK sora.c only)
#ifndef TNET_STAGE2
static inline bool fx_mine(int h, uint32_t gen) { (void)h, (void)gen; return false; }   // (no remote fx copies in stage 1)
#endif
static void avatar_diag(void);
static void avatar_off(void);
static void avatar_slot_off(int k);
static void av_drop_events(void);
#ifndef TNET_STAGE2
static void net_party_slot_off(int k) { (void)k; }   // (stage 2: the friend's Donald + Goofy)
static void net_party_off(void) {}
static void net_party_diag(void) {}
static bool net_party_local_pose(int who, float feet[3], float *face) { (void)who, (void)feet, (void)face; return false; }
static bool net_party_remote_pose(int k, int who, float feet[3], float *face) { (void)k, (void)who, (void)feet, (void)face; return false; }
#endif
#ifndef TNET_STAGE2   // (s332 tfirefar: the co-op driver's real one is sora_totk_netfire.h; tnet_test.c keeps this stub)
static int fire_world_remote(const float c[3], bool last, bool burst, float r, float h, int who, int res[3]) {   // (stage 3)
    (void)c, (void)last, (void)burst, (void)r, (void)h, (void)who;
    res[0] = res[1] = res[2] = 0;
    return 0;
}
#endif
#ifndef TNOP_REAL   // (s332 tnopause: the co-op driver defines these in sora_totk_netnopause.h; host tests keep the stubs)
static bool np_frame(uint64_t now, float feet[3]) { (void)now, (void)feet; return false; }   // (stage 4: menus don't pause)
static bool np_live_set(const char *key, int v) { (void)key, (void)v; return false; }
static void np_unload(void) {}
#endif
#pragma clang diagnostic pop
// sora_net.h's fx / sfx calls on a friend's copies (sora_fx_kill / _alive / _fadeout / _move / _spawn in LoK): the Tears
// exe's fx are by name, so stage 1 replays no fx events (counted, stage 2); these keep LoK's names for the core
// (s324 tcoop02, TNET_STAGE2: the exe's own sora_fx_kill / sora_fx_alive, runtime/sora_fx.h; his fx are replayed by id
// through sora_fx_spawn_id, sora_totk_netav.h)
#ifdef TNET_STAGE2
__declspec(dllimport) void sora_fx_kill(int h);
__declspec(dllimport) int sora_fx_alive(int h);
#else
#define sora_fx_kill tnet_fx_kill
#define sora_fx_alive tnet_fx_alive
static void tnet_fx_kill(int h) { (void)h; }
static bool tnet_fx_alive(int h) { (void)h; return false; }
#endif

#include "sora_net_proto.h"
static void net_fill(NetSnap *s);
// (s328 holdnet) the SNAP's NF_WEAPON while the mimic draws Link's pose (climb, swim, ride, the material hold ...): LoK
// sora.c net_fill sends (!S.puppet || g_puppet_kb) && !g_kbf_hidden, g_puppet_kb 0 by default (sora.c:4842, live "set kb 1"
// only): a puppet's Keyblade is never on the wire, as its local draw hides it (keyblade_hide_rig, sora.c:8797). Tears' mimic
// hides it locally every time (sora_totk_mimic.h mimic_draw: mimic_keyblade_hide), but sent NF_WEAPON from the KH2 motion's
// rule only: after a fight (battle stance) or with L3's drawn Keyblade the friend saw it in the hand of the hold / climb pose.
// TOTK_SORA_NET_PUPKB=0|1 (default TNET_PUPKB_DEFAULT 1 = LoK, no key there; 0 = the KH2 motion's rule only, as before)
#ifndef TNET_PUPKB_DEFAULT
#define TNET_PUPKB_DEFAULT 1
#endif
static inline bool tnet_weapon_flag(bool kb_shown, bool mimic, int pupkb) { return kb_shown && !(mimic && pupkb); }
// LoK's sampling profiler header (sora_esa_samp.h, inside the esync files) calls this Windows 8 function; the kit's
// windows.h hides it below _WIN32_WINNT 0x0602 (declared here instead of changing the whole driver's Windows version)
WINBASEAPI VOID WINAPI GetCurrentThreadStackLimits(PULONG_PTR LowLimit, PULONG_PTR HighLimit);
// Monocypher (inside LoK's sora_noise.h, as a .c) has a file-scope table named A, the combo's state in this driver: the
// net files see it under another name (every A of theirs is Monocypher's; none of them reads the combo)
#define A tnet_monocypher_A
#define getenv(name) tnet_env(name)
// (s324 tcoop03, stage 3) LoK's net files look the Savage Wind exe's exports up by name (GetProcAddress(exe, "linkpos_edmg_take")
// ...). Tears has that exe side in the co-op driver (sora_totk_netedmg.h): its te_init sets g_tnet_exe_fn, which answers those
// names; every other name (and every name while it is NULL: tnet_test.c, before te_init) is the exe's own lookup, as before
static FARPROC (*g_tnet_exe_fn)(const char *name);
static FARPROC tnet_exe_gpa(HMODULE m, LPCSTR n) {
    if (g_tnet_exe_fn && n && ((uintptr_t)n >> 16) && m && m == GetModuleHandleA(NULL)) {   // (by name, the exe)
        FARPROC f = g_tnet_exe_fn(n);
        if (f) return f;
    }
    return GetProcAddress(m, n);
}
#define GetProcAddress tnet_exe_gpa
// (s341 tmeltynet, co-op stage 8) The Melty driver: LoK's sora_net.h asks the connector for LoK's room (net_init_from_env:
// sora_melty_start("LegendOfKairi", "legend-of-kairi", ...)) and names LoK's add-on in the HELLO note (net_note_setup:
// NNOTE_ADDON). The LoK files stay unchanged: both calls are renamed here to the Tears wrappers below, which pass Tears' contract
// folder (Melty's setup_multiplayer answer for Tears, recon/s340/S340_MELTY_SETUP_MULTIPLAYER.json: %LOCALAPPDATA%\TearsOfTheKeyblade,
// or MELTY_NET_DIR), Tears' room game id (its Melty slug, as LoK's is its own) and Tears' add-on name. Not in any other build.
#if defined(SORA_MELTY) || defined(SORA_MELTY_FAKE)
#ifdef SORA_MELTY
#include "melty/sora_melty.h"   // (the real prototypes under their own names first; sora_net_sock.h's include of it is then a no-op)
#endif
#define TNET_MELTY_FOLDER "TearsOfTheKeyblade"                  // (Melty's answer: the recipe's {localappdata}/TearsOfTheKeyblade)
#define TNET_MELTY_GAME "tears-of-the-keyblade"                 // (the Melty slug, tools/sora/melty/play.py SLUG; LoK: its slug)
#define TNET_MELTY_ADDON "totk-recomp/tears-of-the-keyblade"    // (HELLO's add-on; LoK "savage-wind/legend-of-kairi": host + mod)
#define sora_melty_start tnet_lok_melty_start
#define sora_melty_addon_setup tnet_lok_melty_addon_setup
static int tnet_lok_melty_start(const char *folder, const char *game, const char *name);
static void tnet_lok_melty_addon_setup(const char *addon, const char *version, const char *payload_format, float metres_per_unit);
#endif
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wunused-function"
#pragma clang diagnostic ignored "-Wunused-parameter"
#pragma clang diagnostic ignored "-Wunused-variable"
#pragma clang diagnostic ignored "-Wunused-but-set-variable"
#include "sora_totk_netboss_rx.h"   // (s325 tcoopboss: NET_BOSS packets out of LoK's receive loop, LoK files unchanged; the macro is for sora_net.h only)
#include "sora_net.h"
#undef net_unpack_ex
#pragma clang diagnostic pop
#undef GetProcAddress
#undef getenv
#undef A
#if defined(SORA_MELTY) || defined(SORA_MELTY_FAKE)
#undef sora_melty_start
#undef sora_melty_addon_setup
#ifdef SORA_MELTY_FAKE   // (tmelty_test.c brings these, as LoK's net_melty_test.c)
static int sora_melty_start(const char *folder, const char *game, const char *name);
static void sora_melty_addon_setup(const char *addon, const char *version, const char *payload_format, float metres_per_unit);
#endif
// (s341) LoK net_init_from_env's call (only when Melty started this copy, LoK G1: tnet_env above), with Tears' folder + game id
static int tnet_lok_melty_start(const char *folder, const char *game, const char *name) {
    const char *d = getenv("MELTY_NET_DIR");
    while (d && (*d == ' ' || *d == '\t')) d++;
    LOG("[tnet] melty: started by Melty: asking Melty Net (contract folder %s%s, room game %s; LoK's would be %s / %s)",
        d && *d ? "MELTY_NET_DIR " : "%LOCALAPPDATA%\\", d && *d ? d : TNET_MELTY_FOLDER, TNET_MELTY_GAME,
        folder ? folder : "-", game ? game : "-");
    return sora_melty_start(TNET_MELTY_FOLDER, TNET_MELTY_GAME, name);
}
// (s341) LoK net_note_setup's call: the version (Tears' .melty-ready.json id + "+net<v>") and payload format (LoK's packets: the
// same wire) as LoK made them, Tears' add-on name; TotK's world units are metres too (LoK 1.0; GUESS from the shared net core's use)
static void tnet_lok_melty_addon_setup(const char *addon, const char *version, const char *payload_format, float metres_per_unit) {
    (void)addon;
    sora_melty_addon_setup(TNET_MELTY_ADDON, version, payload_format, metres_per_unit);
}
#endif
// two Savage Wind exe functions LoK's DLL links directly (LoK sora_sites.h / gamelib.h; the esync attack runner and its
// sampler read them, both NULL-checked): totk.exe has neither, so they are NULL here (stage 3 decides the enemy hooks)
const SoraSites *sora_sites(void) { return NULL; }
const GameLibTables *gamelib_tables(void) { return NULL; }
#ifndef TNET_STAGE2
#undef sora_fx_kill
#undef sora_fx_alive
#endif
