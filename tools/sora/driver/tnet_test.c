// Host test of tools/sora/driver/sora_totk_netcore.h (s324 tcoop01, co-op stage 0): Legend of Kairi's net core
// (D:/SoraBotW/src/sw-a41 runtime/sora_net.h and everything it includes) compiled with the TotK kit's clang + -DSORA_TOTK,
// the env shim (TOTK_SORA_NET* -> LoK's SAVAGEWIND_SORA_NET*), the SNAP the co-op driver sends, the swing-seen rule.
// NO SOCKET is ever opened here (TOTK_SORA_NET stays unset: no firewall prompt); the socket path is LoK's own tests'.
// Build + run: sh tools/sora/driver/tnet_test.sh
#include <math.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <winsock2.h>
#include <windows.h>

// ---- the fake exe: cfg + log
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
    va_list ap;
    va_start(ap, fmt);
    if (n < sizeof g_log - 2) vsnprintf(g_log + n, sizeof g_log - n - 1, fmt, ap);
    va_end(ap);
    n = strlen(g_log);
    if (n && g_log[n - 1] != '\n' && n < sizeof g_log - 1) g_log[n] = '\n', g_log[n + 1] = 0;
}

#define NET_UDP_TEST_HOOKS  // (s336 osrand: g_nudp_no_os_random below; g_nudp_raw stays false = the framed path, as the game)
#include "sora_totk_netcore.h"
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wunused-function"
#pragma clang diagnostic ignored "-Wunneeded-internal-declaration"
#include "sora_net_act.h"
#include "sora_net_plate.h"   // (LoK's KH2 sys font page: only plate_quads is used here)
#include "sora_pchar.h"        // (s324 tcoop02: the party characters PCH_*)
#include "sora_net_pcap.h"    // (s324 tcoop02, stage 2: the party block's sender side, as sora_totk_netfx.h includes it)
#include "linkpos_edmg.h"             // (s324 tcoop03, stage 3: LoK's pure exe-side parts, as sora_totk_netedmg.h includes them)
#include "sora_totk_netedmg_core.h"   // (s324 tcoop03: the Tears parts)
#include "sora_totk_networld_core.h"  // (s324 tcoop03b: the Blood Moon count + the scene check)
#include "sora_totk_netrevive_core.h"  // (s324 tcoop04, stage 4: the revive's room scan + heal + pad eat; LoK sora_revive_core.h)
#include "sora_totk_netdownspec_core.h"  // (s328 tdownspec: the downed arrow + spectate camera's Tears parts; LoK sora_downspec_core.h)
#include "sora_totk_netesync_core.h"  // (s324 tcoop03c: the puppet move servo + yaw)
#include "sora_totk_netduel_core.h"   // (s325 tcoop05a, stage 4: the duel's timed test aids + the flat enemy pick)
#include "sora_duel_reflect.h"         // (s325 tcoop05c, slice (c): LoK's pure Reflect burst / Magnet pull / Duel menu rules, as
#include "sora_duel_magnet.h"          //  sora_totk_netduel.h + sora_totk_netduelmenu.h include them; here in Tears' units: metres,
#include "sora_duelmenu_core.h"       //  to_u = KH_SCALE 0.01)
#pragma clang diagnostic pop
static NetSnap g_fill;
// (s324 tcoop03) the stage 3 hook: LoK's GetProcAddress("linkpos_edmg_*") answered by the co-op driver
static int fake_take(NetExEdmg *out, int max, int size) { (void)out, (void)max; return size == (int)sizeof(NetExEdmg) ? 0 : -1; }
static int g_fake_apply_n, g_fake_apply_dealt, g_fake_apply_kill;
static uint32_t g_fake_apply_hid;
static int fake_apply(uint32_t hid, int dealt, int after, int f54, int f40, int kill) {
    (void)after, (void)f54, (void)f40;
    g_fake_apply_n++, g_fake_apply_hid = hid, g_fake_apply_dealt = dealt, g_fake_apply_kill = kill;
    return 1;
}
static FARPROC fake_exe_fn(const char *n) {
    if (!strcmp(n, "linkpos_edmg_take")) return (FARPROC)(void *)fake_take;
    if (!strcmp(n, "linkpos_edmg_apply")) return (FARPROC)(void *)fake_apply;
    return NULL;
}
static void net_fill(NetSnap *s) { *s = g_fill; }
static void avatar_diag(void) {}
__attribute__((unused)) static void avatar_off(void) {}
static void avatar_slot_off(int k) { (void)k; }
static void av_drop_events(void) { for (int k = 0; k < NET_MAX_PEERS; k++) net_slot_drop(k); }

static int g_fail, g_n;
#define CHECK(c, ...) do { g_n++; if (!(c)) { g_fail++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)
static bool streq(const char *a, const char *b) { return a && b && !strcmp(a, b); }
#ifdef HPS_PCT_MAX
// (s336 hpskeep, review J2 #3) a fake game for LoK's hpscale glue (net_hpscale_io): the enemies loaded here, listed and written
// as sora_totk_nethps.h does it (the actor = a made-up pointer per hid); one net tick with the friend (player 9) just heard
static uint32_t g_hpsf_hid[64];
static int32_t g_hpsf_life[64];
static int g_hpsf_n;
static int hpsf_list(uint32_t *hid, uint64_t *actor, int32_t *life, int max) {
    int n = g_hpsf_n < max ? g_hpsf_n : max;
    for (int i = 0; i < n; i++) hid[i] = g_hpsf_hid[i], actor[i] = 0x100000000ull + g_hpsf_hid[i], life[i] = g_hpsf_life[i];
    return n;
}
static int hpsf_set(uint32_t hid, uint64_t actor, int32_t cur, int32_t v) {
    for (int i = 0; i < g_hpsf_n; i++)
        if (g_hpsf_hid[i] == hid && actor == 0x100000000ull + hid && g_hpsf_life[i] == cur) { g_hpsf_life[i] = v; return 1; }
    return 0;   // (not loaded / its life changed under the caller)
}
static int32_t hpsf_life(uint32_t hid) {
    for (int i = 0; i < g_hpsf_n; i++) if (g_hpsf_hid[i] == hid) return g_hpsf_life[i];
    return -1;
}
static void hpsf_tick(uint64_t now) {
    static const float lp[3] = {0, 0, 0};
    hps_peer_hello(&HPS, 9, 100, now);
    net_hpscale_tick(lp, now);
}
#endif

int main(void) {
    // ---- B3: the env shim
    cfg_set("TOTK_SORA_NET_NAME", "Kairi");
    CHECK(streq(tnet_env("SAVAGEWIND_SORA_NET_NAME"), "Kairi"), "TOTK_SORA_NET_NAME read as LoK's SAVAGEWIND_SORA_NET_NAME");
    CHECK(streq(tnet_env("SAVAGEWIND_SORA_NET_PORT"), "7792"), "Tears' default port 7792 (unset)");
    CHECK(streq(tnet_env("SAVAGEWIND_SORA_NET_RELEASE"), "tears-dev"), "Tears' default release id");
    cfg_set("TOTK_SORA_NET_RELEASE", "tears-0.2.0");
    CHECK(streq(tnet_env("SAVAGEWIND_SORA_NET_RELEASE"), "tears-0.2.0"), "a set release id wins");
    cfg_set("TOTK_SORA_MELTY", "1");
    cfg_set("TOTK_SORA_MODEL", "x");
    CHECK(!tnet_env("SAVAGEWIND_SORA_MELTY") && !tnet_env("SAVAGEWIND_SORA_MODEL") && !tnet_env("SAVAGEWIND_SORA_POSE"),
          "Melty / the bodies are never LoK's names in Tears");
    CHECK(!tnet_env("MELTY_NET_DIR") && !tnet_env("SORA_ROOT") && !tnet_env("SAVAGEWIND_LINK_ESYNC") && !tnet_env(NULL),
          "non-SAVAGEWIND_SORA_ names = unset");
    CHECK(!tnet_env("SAVAGEWIND_SORA_NET"), "TOTK_SORA_NET unset = LoK's net switch unset (off)");
    {   // the ring of copies: 8 values held at once stay intact
        const char *v[8];
        for (int i = 0; i < 8; i++) v[i] = tnet_env("SAVAGEWIND_SORA_NET_NAME");
        bool ok = true;
        for (int i = 0; i < 8; i++) ok = ok && streq(v[i], "Kairi");
        CHECK(ok, "8 reads in a row keep their own copies");
    }
    {   // (s334 trcfix, review334b F2) long friends lists: kept whole up to TNET_ENV_MAX - 1, longer = cut + one line by name only
        static char three[160], full[1024], huge[1600];
        snprintf(three, sizeof three, "%s", "friend-pc.tailnet-abcd.ts.net:7792,second-pc.tailnet-abcd.ts.net:7792,third-pcx.tailnet-abcd.ts.net:7792");
        cfg_set("TOTK_SORA_NET_PEERS", three);
        CHECK(strlen(three) > 95 && streq(tnet_env("SAVAGEWIND_SORA_NET_PEERS"), three), "F2: three MagicDNS friends (%zu letters, was cut at 95) kept whole", strlen(three));
        for (int i = 0; i < 3; i++) {   // NET_MAX_PEERS items of LoK's longest (263 letters each)
            size_t at = strlen(full);
            if (i) full[at++] = ',';
            memset(full + at, 'a' + i, 263), full[at + 263] = 0;
        }
        cfg_set("TOTK_SORA_NET_PEERS", full);
        size_t before = strlen(g_log);
        CHECK(strlen(full) == 791 && streq(tnet_env("SAVAGEWIND_SORA_NET_PEERS"), full) && strlen(g_log) == before,
              "F2: three of LoK's longest pin items (%zu letters) kept whole, no line", strlen(full));
        memset(huge, 'z', sizeof huge - 1), huge[sizeof huge - 1] = 0;
        cfg_set("TOTK_SORA_NET_PEERS", huge);
        const char *h = tnet_env("SAVAGEWIND_SORA_NET_PEERS");
        CHECK(h && strlen(h) == TNET_ENV_MAX - 1 && strstr(g_log + before, "TOTK_SORA_NET_PEERS is longer than 1023 letters: cut") &&
              !strstr(g_log + before, "zzzz"), "F2: a 1599-letter value: cut to 1023, one line by name, no value in the log");
        size_t after = strlen(g_log);
        tnet_env("SAVAGEWIND_SORA_NET_PEERS");
        CHECK(strlen(g_log) == after, "F2: the cut line once only");
        cfg_set("TOTK_SORA_NET_PEERS", NULL);   // (unset again for the net tests below)
    }

    // ---- net on from the env: TOTK_SORA_NET unset -> no socket, port / name / bind as given
    cfg_set("TOTK_SORA_NET_PORT", "7793");
    cfg_set("TOTK_SORA_NET_BIND", "127.0.0.1");
    net_init_from_env();
    CHECK(NET.inited && !NET.on && !NET.sock.ok, "TOTK_SORA_NET unset: net stays off, no socket");
    CHECK(NET.port == 7793, "TOTK_SORA_NET_PORT read (%u)", NET.port);
    CHECK(!strcmp(NET.name, "Kairi"), "TOTK_SORA_NET_NAME read (%s)", NET.name);
    CHECK(g_nsock_lo_only, "TOTK_SORA_NET_BIND=127.0.0.1: the lab's loopback-only bind");
    CHECK(!strstr(g_log, "melty"), "no Melty path asked");
    CHECK(streq(nudp_release(), "tears-0.2.0"), "the HELLO's release id from TOTK_SORA_NET_RELEASE (%s)", nudp_release());
    cfg_set("TOTK_SORA_NET_KEY", "tears-lab-key-s324");
    CHECK(nudp_keyed(), "TOTK_SORA_NET_KEY = the room key (Noise PSK)");

    // ---- D2: the SNAP the co-op driver sends, packed and read back as a friend gets it
    memset(&g_fill, 0, sizeof g_fill);
    g_fill.body = 0, g_fill.kb_chain = 1, g_fill.kb_alt = 1, g_fill.slot = 604, g_fill.clock = 12.5f, g_fill.yaw = 1.25f;
    g_fill.flags = net_flags(true, false, false, false, false, false, false);
    g_fill.hp = 75, g_fill.mp = 100;
    NetSnap s;
    memset(&s, 0, sizeof s);
    net_fill(&s);
    s.player = 7, s.seq = 3, s.feet[0] = -2350.5f, s.feet[1] = 120.25f, s.feet[2] = 1500.75f;   // (TotK metres, any layer)
    uint8_t b[NET_PKT_MAX];
    int n = net_pack_snap(&s, b, sizeof b);
    int type = -1;
    uint8_t player = 0;
    uint16_t seq = 0;
    NetSnap r;
    char name[NET_NAME_MAX + 1];
    CHECK(n > 0 && net_unpack(b, n, &type, &player, &seq, &r, name), "SNAP packs + unpacks (%d bytes)", n);
    CHECK(player == 7 && seq == 3 && r.body == 0 && r.slot == 604 && fabsf(r.clock - 12.5f) < 0.01f && fabsf(r.yaw - 1.25f) < 0.01f,
          "body / slot / clock / yaw kept");
    CHECK(fabsf(r.feet[0] + 2350.5f) < 0.05f && fabsf(r.feet[1] - 120.25f) < 0.05f && fabsf(r.feet[2] - 1500.75f) < 0.05f,
          "TotK feet kept (%.2f %.2f %.2f)", r.feet[0], r.feet[1], r.feet[2]);
    CHECK((r.flags & NF_WEAPON) && !(r.flags & NF_LOADING) && r.kb_chain == 1 && r.hp == 75, "flags / Keyblade / hp kept");
    // (s328 holdnet) LoK net_fill's NF_WEAPON = (!S.puppet || g_puppet_kb) && !g_kbf_hidden: the mimic (Link's pose) sends none
    CHECK(TNET_PUPKB_DEFAULT == 1, "pupkb default 1 = LoK (g_puppet_kb 0: no Keyblade on a puppet)");
    CHECK(tnet_weapon_flag(true, false, 1) && tnet_weapon_flag(true, false, 0), "KH2 motion, Keyblade shown: NF_WEAPON either way");
    CHECK(!tnet_weapon_flag(true, true, 1), "mimic (hold / climb), Keyblade drawn by L3 / battle stance: NF_WEAPON off (LoK)");
    CHECK(tnet_weapon_flag(true, true, 0), "key 0: the mimic keeps the KH2 motion's NF_WEAPON, as before");
    CHECK(!tnet_weapon_flag(false, true, 1) && !tnet_weapon_flag(false, true, 0) && !tnet_weapon_flag(false, false, 1),
          "a hidden Keyblade stays off the wire in every case");
    {
        NetSnap h = s;
        h.flags = net_flags(tnet_weapon_flag(true, true, TNET_PUPKB_DEFAULT), false, false, false, false, false, true);
        NetSnap hr;
        int hn = net_pack_snap(&h, b, sizeof b);
        CHECK(hn > 0 && net_unpack(b, hn, &type, &player, &seq, &hr, name) && (hr.flags & NF_BONEPOSE) && !(hr.flags & NF_WEAPON),
              "a hold SNAP reads back as a bone pose with no Keyblade (the friend's av_bone_draw hides it)");
        // (s328 fix328e, review328e L2) a knockdown (mimic class down) = LoK's ragdoll, not a puppet: sora_totk_net.h passes
        // mimic = bone && !mimic_kb_kept(MI.cls, ...) = false there, so NF_WEAPON stays with the bone pose
        h.flags = net_flags(tnet_weapon_flag(true, false, TNET_PUPKB_DEFAULT), false, false, false, false, false, true);
        hn = net_pack_snap(&h, b, sizeof b);
        CHECK(hn > 0 && net_unpack(b, hn, &type, &player, &seq, &hr, name) && (hr.flags & NF_BONEPOSE) && (hr.flags & NF_WEAPON),
              "a knockdown SNAP reads back as a bone pose WITH the Keyblade (the friend's av_bone_draw keeps it, LoK ragdoll)");
    }

    // ---- the friend's side: two SNAPs 50 ms apart, sampled 120 ms behind (sora_net_peer.h)
    NetPeer p;
    memset(&p, 0, sizeof p);
    peer_on_hello(&p, 7, "A", 1000);
    NetSnap a = r, c = r;
    c.seq = 4, c.feet[0] += 1.0f, c.clock += 3;
    peer_on_snap(&p, &a, 1000), peer_on_snap(&p, &c, 1050);
    PeerPose q = peer_sample(&p, 1145);   // render time 1025 = halfway
    CHECK(q.valid && fabsf(q.feet[0] - (r.feet[0] + 0.5f)) < 0.05f && q.alpha == 1, "interpolated halfway (%.2f)", q.feet[0]);

    // ---- the [tnet] swing-seen rule: base Sora's attack slots (sora_params.h ptya) vs walk / jump
    int mot = -1, nt = (int)(sizeof kh_ptya / sizeof kh_ptya[0]);
    CHECK(nact_kind(604, kh_ptya, nt, &mot) == NACT_ATTACK && mot == 151, "slot 604 (A300) = an attack");
    CHECK(nact_kind(7, kh_ptya, nt, &mot) == NACT_NONE, "walk (slot 7) is no attack");
    CHECK(nact_kind(12, kh_ptya, nt, &mot) == NACT_JUMP, "jump (slot 12) is the jump");
    CHECK(plate_quads(NULL, "A", 1, NULL, 0) == 0, "no font table = no plate");

    // ---- (s324 tcoop02, stage 2) G1: Donald as party_draw_member commits him (PT_PCAP_COMMIT) -> the SNAP's party block -> the friend
    pcap_begin();
    pcap_weapon(0, false);
    float dfeet[3] = {-2349.0f, 120.5f, 1501.0f}, gsh[5] = {-2348.0f, 121.0f, 1502.0f, 0.5f, 7.0f};
    pcap_commit(0, PCH_DONALD, dfeet, 0.75f, 100, 4.5f, 120.25f, false, true, 96, 2.0f, 0.5f, NULL);
    pcap_commit(1, PCH_RIKU, dfeet, 0.25f, 604, 1.0f, 120.25f, true, false, 0, 0, 0, gsh);
    NetSnap ps = s;
    ps.npm = (uint8_t)pcap_fill(ps.pm);
    CHECK(ps.npm == 2, "both members drawn this update are in the block (%d)", ps.npm);
    float lf[3], ly;
    CHECK(pcap_get(0, lf, &ly) && fabsf(lf[0] + 2349.0f) < 0.01f && fabsf(ly - 0.75f) < 0.01f, "the fx anchors' Donald (pcap_get)");
    n = net_pack_snap(&ps, b, sizeof b);
    CHECK(n > 0 && net_unpack(b, n, &type, &player, &seq, &r, name) && r.npm == 2, "a SNAP with the party block packs + unpacks (%d bytes)", n);
    CHECK(r.pm[0].chr == PCH_DONALD + 1 && r.pm[0].slot == 100 && (r.pm[0].flags & NPM_BLEND) && !(r.pm[0].flags & NPM_WEAPON) &&
          r.pm[0].from_slot == 96 && fabsf(r.pm[0].blend - 0.5f) < 0.01f, "Donald: chr / slot / blend / weapon hidden kept");
    CHECK(r.pm[1].chr == PCH_RIKU + 1 && (r.pm[1].flags & NPM_GHOST) && (r.pm[1].flags & NPM_SHIELD) && fabsf(r.pm[1].shield_t - 7.0f) < 0.05f &&
          fabsf(r.pm[1].feet[0] + 2349.0f) < 0.05f, "Riku in Goofy's place: wet ghost + flying shield + TotK feet kept");
    pcap_begin(), pcap_begin();
    CHECK(pcap_fill(ps.pm) == 0 && !pcap_get(0, lf, &ly), "an update without the party draw sends no block (2 updates on: no anchor)");

    // ---- F2: the bone block (net_fill's NF_BONES: the mimic's 24 Link joints in KH cm, unit Head axes) on the wire
    NetSnap bs = s;
    bs.flags |= NF_BONEPOSE | NF_BONES;
    bs.bones.slot = 0, bs.bones.clock = 0;
    for (int i = 0; i < NET_BONE_J; i++) bs.bones.j[i][0] = (float)i * 3.5f - 40, bs.bones.j[i][1] = 90.0f + (float)i, bs.bones.j[i][2] = -(float)i;
    bs.bones.hu[1] = 1, bs.bones.hl[2] = 1;
    n = net_pack_snap(&bs, b, sizeof b);
    CHECK(n > 0 && net_unpack(b, n, &type, &player, &seq, &r, name) && (r.flags & NF_BONES), "a SNAP with the bone block packs + unpacks (%d bytes)", n);
    bool bok = true;
    for (int i = 0; i < NET_BONE_J; i++)
        for (int c2 = 0; c2 < 3; c2++) bok = bok && fabsf(r.bones.j[i][c2] - bs.bones.j[i][c2]) < 0.6f;
    CHECK(bok && fabsf(r.bones.hu[1] - 1) < 0.02f && fabsf(r.bones.hl[2] - 1) < 0.02f, "the 24 joints (KH cm) + the Head axes kept");
    CHECK(NET_BONE_LINK[13] == 52 && NET_BONE_LINK[14] == 53 && NET_BONE_LINK[4] == 5 && NET_BONE_LINK[9] == 29,
          "neck / head / both upper arms are in the block (the friend's head-turn check, netav av_bone_draw)");

    // ---- E1: an fx anchored on Sora (TotK metres, KH_SCALE 0.01 = LoK's 0.01 * g_k), placed on the friend's drawn Sora
    NetBody bd[3] = {{true, {10, 2, 20}, 0.5f}, {false, {0, 0, 0}, 0}, {false, {0, 0, 0}, 0}};
    float fp[3] = {11, 3, 21}, ap[3], ay, wp[3], wy;
    int ai = net_anchor_pick(bd, 3, fp, 500 * 0.01f);
    CHECK(ai == 0, "an fx 1.7 m from Sora is anchored on him (%d)", ai);
    net_anchor_enc(&bd[0], fp, 1.0f, ap, &ay);
    NetBody fr = {true, {110, 2, -40}, 2.0f};
    net_anchor_dec(&fr, ap, ay, wp, &wy);
    float dx = wp[0] - fr.feet[0], dz = wp[2] - fr.feet[2], ox = fp[0] - bd[0].feet[0], oz = fp[2] - bd[0].feet[2];
    CHECK(fabsf(dx * dx + dz * dz - (ox * ox + oz * oz)) < 0.01f && fabsf(wp[1] - 3) < 0.01f && fabsf(wy - 2.5f) < 0.01f,
          "it lands at the same offset on his drawn Sora (turned with him)");
    float farp[3] = {16, 2, 20};
    CHECK(net_anchor_pick(bd, 3, farp, 500 * 0.01f) < 0, "an fx 6 m away stays world-placed (NET_ANCHOR_CM 500)");

    // ---- (s324 tcoop03) stage 3: the enemy id fold, the f54 / f40 <-> TotK hit mapping, the echo guard's window, the exe hook
    CHECK(te_fold(0x07968c797c8b158aull) == (0x7c8b158au ^ 0x07968c79u), "the instance Hash folds to lo ^ hi (%08x)", te_fold(0x07968c797c8b158aull));
    CHECK(te_fold(0) == 0 && te_fold(0x0000000100000001ull) == 1, "Hash 0 = no id (spawned); a fold to 0 becomes 1 (0 stays 'none' on the wire)");
    CHECK(te_elem_of_type(10) == 1 && te_elem_of_type(11) == 2 && te_elem_of_type(12) == 3 && te_elem_of_type(2) == 0 && te_elem_of_type(3) == 0,
          "TotK Fire / Ice / Electric -> LoK's f40 1 / 2 / 3, blade types -> 0");
    CHECK(te_type_of_elem(1) == 10 && te_type_of_elem(2) == 11 && te_type_of_elem(3) == 12 && te_type_of_elem(0) == 2 && te_type_of_elem(5) == 2,
          "a ride's TotK AttackType from f40 (none / unknown = 2 SmallWeapon)");
    CHECK(te_intensity(3) == 3 && te_intensity(15) == 1 && te_intensity(0) == 1 && te_intensity(edmg_ride_f54(EDMG_RIDE_F54_NONE)) == 1,
          "a ride's intensity: 1..4 kept, LoK's 'small' 15 / none = 1 Weak");
    EdmgEchoTab et;
    memset(&et, 0, sizeof et);
    te_echo_add(&et, 0x1000, 5, 100);
    int32_t e1 = te_echo_take(&et, 0x1000, 3, 110), e2 = te_echo_take(&et, 0x1000, 9, 112), e3 = te_echo_take(&et, 0x1000, 9, 113);
    CHECK(e1 == 3 && e2 == 2 && e3 == 0, "the echo of a 5-damage ride is taken over two drops (3 + 2), then nothing (%d %d %d)", e1, e2, e3);
    te_echo_add(&et, 0x2000, 4, 200);
    CHECK(te_echo_take(&et, 0x2000, 4, 200 + TE_ECHO + 1) == 0 && et.n == 0, "an echo older than TE_ECHO frames is dropped, never subtracted");
    te_echo_add(&et, 0x3000, 4, 300);
    CHECK(te_echo_take(&et, 0x4000, 4, 301) == 0 && te_echo_take(&et, 0x3000, 2, 300 + TE_ECHO) == 2, "an echo is per actor, kept TE_ECHO frames");
    NETED.bound = false, NETED.take = NULL, NETED.apply = NULL;
    net_edmg_bind();
    CHECK(!NETED.take && !NETED.apply, "no hook (the single-player-like state): LoK's lookup finds no linkpos_edmg_* in this exe");
    g_tnet_exe_fn = fake_exe_fn;
    NETED.bound = false;
    g_log[0] = 0;
    net_edmg_bind();
    CHECK(NETED.take == fake_take && NETED.apply == fake_apply && strstr(g_log, "edmg: exe exports found"),
          "with the co-op driver's hook LoK's bind takes the Tears exe side (log: %s)", g_log);
    NetEdEnt ee = {0x7c8b158au ^ 0x07968c79u, 7, 0, 1, 0, NEDF_KILL}, eo[NET_EDMG_MAX];
    uint8_t eb[NET_EDMG_PKT], epl = 0;
    uint16_t esq = 0;
    int el = net_pack_edmg(2, 77, &ee, 1, eb, (int)sizeof eb), ec = el > 0 ? net_unpack_edmg(eb, el, &epl, &esq, eo) : -1;
    CHECK(ec == 1 && eo[0].hid == ee.hid && eo[0].dealt == 7 && (eo[0].flags & NEDF_KILL) && esq == 77, "a NET_EDMG kill of a folded id packs + unpacks");
    CHECK(NETED.apply(eo[0].hid, eo[0].dealt, eo[0].after, eo[0].f54, eo[0].f40, 1) == 1 && g_fake_apply_hid == ee.hid && g_fake_apply_kill == 1 && g_fake_apply_n == 1 && g_fake_apply_dealt == 7,
          "the received kill reaches the Tears apply with its id");
    g_tnet_exe_fn = NULL;
    NETED.bound = false, NETED.take = NULL, NETED.apply = NULL;
    {   // ---- (s336 sxnear, security review J3 #3) shared EXP: "near" is measured in THIS game (the dead enemy here to our own
        // player), never from the feet the killer reports; + a cap on one friend's payouts (sora_totk_netedmg_core.h)
        const float me[3] = {100, 20, -50}, his[3] = {101, 20, -50};   // (the killer REPORTS himself 1 m from us)
        float en[3] = {100 + 300.0f, 20, -50}, d0 = 0, d = 0;
        CHECK(TE_SX_REACH_M == 20.0f && TE_SX_BURST == 16 && TE_SX_PER_S == 2, "shared EXP: sharexpr + 20 m from us; per friend 16 at once + 2 a second");
        CHECK(sx_near(me, his, 50.0f, &d0) && d0 < 2 && !te_sx_near(me, en, 50.0f, &d) && d > 299 && d < 301,
              "LoK's note believes the killer's own feet (%.0f m); the enemy he killed is %.0f m from us here: not paid", d0, d);
        en[0] = 100 + 69.0f;
        CHECK(te_sx_near(me, en, 50.0f, &d) && d > 68 && d < 70, "an enemy that died 69 m from us: paid (sharexpr 50 + a friend's reach 20)");
        en[0] = 100 + 71.0f;
        CHECK(!te_sx_near(me, en, 50.0f, NULL), "71 m: not paid");
        en[0] = 100, en[1] = 20 + 71.0f;
        CHECK(!te_sx_near(me, en, 50.0f, NULL) && te_sx_near(me, en, 60.0f, NULL), "71 m straight above: not paid (3D, as LoK sx_near); with sharexpr 60: paid (the live key counts)");
        en[1] = NAN, d = 5;
        CHECK(!te_sx_near(me, en, 50.0f, &d) && d == -1 && !te_sx_near(en, me, 50.0f, NULL), "a position that is not a number: not paid");
        TeSxCap cp, c2;
        int paid = 0;
        memset(&cp, 0, sizeof cp), memset(&c2, 0, sizeof c2);
        for (int i = 0; i < 40; i++) paid += te_sx_cap_take(&cp, 5000);
        CHECK(paid == TE_SX_BURST, "40 kills of one friend's in the same instant: 16 pay (%d)", paid);
        CHECK(te_sx_cap_take(&c2, 5000), "another friend's kill in that instant pays (a cap per friend)");
        CHECK(!te_sx_cap_take(&cp, 5499) && te_sx_cap_take(&cp, 5500) && !te_sx_cap_take(&cp, 5500), "then one more each half second (2 a second)");
        CHECK(!te_sx_cap_take(&cp, 2500), "a clock that went back gives nothing");
        paid = 0;
        for (int i = 0; i < 40; i++) paid += te_sx_cap_take(&cp, 2500 + 60000);
        CHECK(paid == TE_SX_BURST, "a minute later: full again, never more than 16 (%d)", paid);
        memset(&cp, 0, sizeof cp);
        paid = 0;
        for (int i = 0; i < 10; i++) paid += te_sx_cap_take(&cp, 1000);
        for (int i = 0; i < 10; i++) paid += te_sx_cap_take(&cp, 6000);
        CHECK(paid == 20, "an honest friend: a camp of 10 at once and 10 more 5 s later all pay (%d)", paid);
    }

    // ---- (s324 tcoop03b) the Blood Moon count (LoK sora_world_bloodmoon_count) + the scene check (LoK sora_world_open / area text)
    TwMoon tm = {.count = -1, .ev = -1};
    CHECK(tw_moon_step(&tm, false, -1, false, 0, 0, false, 1000) == TWM_NONE && tm.count == -1, "no WorldMgr yet: count not known (-1)");
    CHECK(tw_moon_step(&tm, true, 0, true, 0x45c16000, 0, false, 2000) == TWM_NONE && tm.count == 0, "WorldMgr there: count 0 (LoK: known once TimeMgr is)");
    CHECK(tw_moon_step(&tm, true, 1, true, 0x45f07000, 0, false, 3000) == TWM_NONE && tm.count == 0, "the event on: nothing counted yet");
    CHECK(tw_moon_step(&tm, true, 0, true, 0, 0, false, 9000) == TWM_EVENT && tm.count == 1, "the event bit 1 -> 0 (OneShotDone) = a Blood Moon played: count 1");
    CHECK(tw_moon_step(&tm, true, 0, true, 0x43c8ffff, 0, false, 10000) == TWM_NONE && tm.count == 1, "the timer counting again: nothing");
    (void)tw_moon_step(&tm, true, 1, true, 0x40000000, 0, false, 20000);
    CHECK(tw_moon_step(&tm, true, 0, true, 0, 0, false, 21000) == TWM_NONE && tm.count == 1, "a second end within 60 s = the same Blood Moon (LoK world_played)");
    (void)tw_moon_step(&tm, true, 1, true, 0x40000000, 0, false, 90000);
    CHECK(tw_moon_step(&tm, true, 0, true, 0, 0, false, 91000) == TWM_EVENT && tm.count == 2, "a later one counts again: 2");
    (void)tw_moon_step(&tm, false, -1, false, 0, 0, false, 92000);
    CHECK(tm.count == 2 && tm.ev == -1, "a load (no WorldMgr for a moment) keeps the count, forgets the last bit");
    CHECK(tw_moon_step(&tm, true, 0, true, 0, 0, false, 200000) == TWM_NONE && tm.count == 2, "after the load the bit reads 0: no edge, nothing counted");
    TwMoon tt = {.count = -1, .ev = -1};
    (void)tw_moon_step(&tt, true, 0, true, 0x45000000, 0, false, 1000);
    CHECK(tw_moon_step(&tt, true, 0, true, 0, 0, false, 2000) == TWM_NONE && tt.count == 0, "the timer reset alone counts nothing while BMTIMER is off");
    (void)tw_moon_step(&tt, true, 0, true, 0x45000000, 0, true, 3000);
    CHECK(tw_moon_step(&tt, true, 0, true, 0, 0, true, 4000) == TWM_TIMER && tt.count == 1, "BMTIMER on: the timer back at 0 (no Blood Moon day) counts");
    (void)tw_moon_step(&tt, true, 0, true, 0x45000000, 0, true, 100000);
    CHECK(tw_moon_step(&tt, true, 0, false, 0, 0, true, 101000) == TWM_NONE && tw_moon_step(&tt, true, 0, true, 0, 0, true, 102000) == TWM_NONE && tt.count == 1,
          "a load between two reads (tm_ok false) forgets the timer: the save's 0 is not a Blood Moon");
    (void)tw_moon_step(&tt, true, 0, true, 0x45000000, 1, true, 200000);
    CHECK(tw_moon_step(&tt, true, 0, true, 0, 1, true, 201000) == TWM_NONE, "a 0 timer on a Blood Moon day is not the end of one");
    KsMoon km;
    memset(&km, 0, sizeof km);
    KsMoonEv kev;
    int kf0 = ks_moon_step(&km, 0, -1, true, &kev), kf1 = ks_moon_step(&km, 1, -1, true, &kev);
    CHECK((kf0 & KSM_ADOPT) && (kf1 & KSM_CLEAR), "LoK's kill list takes the Tears count: 0 adopted, 0 -> 1 clears the list (no room count = this game's own)");
    char sc[48], ar[32];
    tw_scene_of_bake("Bake/Scene/MainField_%s_%u_%u.bkres", sc, (int)sizeof sc);
    CHECK(!strcmp(sc, "MainField"), "bake name -> scene MainField (%s)", sc);
    tw_scene_of_bake("Bake/Scene/Dungeon062.bkres", sc, (int)sizeof sc);
    CHECK(!strcmp(sc, "Dungeon062"), "bake name -> scene Dungeon062 (%s)", sc);
    tw_scene_of_bake("Bake/Other/MainField.bkres", sc, (int)sizeof sc);
    CHECK(!sc[0], "another bake path -> not known");
    tw_scene_of_bake("Bake/Scene/MainField", sc, (int)sizeof sc);
    CHECK(!sc[0], "a cut name -> not known");
    CHECK(tw_open_of("MainField", 0) == 1 && tw_open_of("MainField", 1) == 0 && tw_open_of("Dungeon062", 0) == 0 && tw_open_of("LargeDungeonWind", 0) == 0,
          "open = MainField with no shrine; a shrine / any other scene = not open");
    CHECK(tw_open_of("", 0) == -1 && tw_open_of(NULL, 0) == -1 && tw_open_of("MainField", -1) == -1, "scene or shrine slot not known = not known (-1: LoK, never open)");
    tw_area_of("MainField", 0, "", ar, (int)sizeof ar);
    CHECK(!strcmp(ar, "MainField"), "area in the open world = MainField");
    tw_area_of("Dungeon062", 1, "Dungeon062", ar, (int)sizeof ar);
    CHECK(!strcmp(ar, "Dungeon062"), "area in a shrine = its name (LoK: the shrine's name)");
    tw_area_of("Dungeon062", -1, "", ar, (int)sizeof ar);
    CHECK(!ar[0], "area not known = empty (LoK: never hidden)");
    tw_area_of("Dungeon 062", 1, "Dungeon 062", ar, (int)sizeof ar);
    CHECK(!ar[0], "a name with other characters = empty (LoK area_text)");

    // ---- (s324 tcoop04, stage 4) the revive: LoK's room rule (rv_room) on the Tears net core, the heal, the pad eat, the core
    {
        static NetPeerSlot keep[NET_MAX_PEERS];
        memcpy(keep, NET.slot, sizeof keep);
        bool on0 = NET.on, loop0 = g_net_loop;
        memset(NET.slot, 0, sizeof NET.slot);
        float me[3] = {10, 100, 20};
        NET.on = false;
        RvRoom r0 = rv_room_of(me, 5000);
        CHECK(r0.nlive == 0 && r0.near_k < 0 && r0.down_k < 0, "net off: nobody in the room (LoK)");
        NET.on = true;
        NetPeerSlot *a = &NET.slot[0], *b = &NET.slot[2];
        a->used = true, a->p.st = PEER_LIVE, a->p.n = 1, a->p.at[0] = 1000, snprintf(a->p.name, sizeof a->p.name, "A");
        a->p.ring[0].feet[0] = 11.5f, a->p.ring[0].feet[1] = 100, a->p.ring[0].feet[2] = 20;   // 1.5 m away
        RvRoom r1 = rv_room_of(me, 5000);
        CHECK(r1.nlive == 1 && r1.near_k == 0 && fabsf(r1.near_m - 1.5f) < 1e-3f, "one live friend 1.5 m away (%d, %d, %.2f)", r1.nlive, r1.near_k, r1.near_m);
        b->used = true, b->p.st = PEER_LIVE, b->p.n = 1, b->p.at[0] = 1000, snprintf(b->p.name, sizeof b->p.name, "B");
        b->p.ring[0].feet[0] = 10, b->p.ring[0].feet[1] = 101, b->p.ring[0].feet[2] = 20, b->p.ring[0].flags = NF_DOWNED;   // 1 m up, DOWNED
        RvRoom r2 = rv_room_of(me, 5000);
        CHECK(r2.nlive == 1 && r2.down_k == 2 && fabsf(r2.down_m - 1.0f) < 1e-3f, "a DOWNED friend is not live, he is the downed one (3D metres: the height counts)");
        b->p.ring[0].flags = NF_DOWNED | NF_LOADING;
        RvRoom r3 = rv_room_of(me, 5000);
        CHECK(r3.nlive == 1 && r3.down_k < 0, "DOWNED + loading: neither live nor downed (LoK)");
        a->p.ring[0].flags = NF_DEAD, b->p.ring[0].flags = 0, b->hidden = true;
        RvRoom r4 = rv_room_of(me, 5000);
        CHECK(r4.nlive == 0 && r4.down_k < 0, "a dead friend + a friend on another map: no live friend");
        a->p.ring[0].flags = 0, a->p.st = PEER_FADING;
        CHECK(rv_room_of(me, 5000).nlive == 0, "a fading (leaving) friend is not live");
        a->p.st = PEER_LIVE, g_net_loop = true;
        CHECK(rv_room_of(me, 5000).nlive == 0, "loopback (netloop): nobody (LoK)");
        g_net_loop = loop0, NET.on = on0;
        memcpy(NET.slot, keep, sizeof keep);
    }
    CHECK(rv_heal_to(1, 40, rvc_heal_q(40, 50)) == 21 && rv_heal_to(1, 12, rvc_heal_q(12, 50)) == 7 && rv_heal_to(30, 32, 16) == 32,
          "the revive's heal: half of the max life (KH2 Hi-Potion), capped at the max");
    CHECK((RV_PAD_EAT & 0xf) == 0xf && (RV_PAD_EAT & (1ull << 4)) && (RV_PAD_EAT & (0xfull << 6)) == (0xfull << 6) && (RV_PAD_EAT & (0xfull << 12)) == (0xfull << 12)
          && (RV_PAD_EAT & (0xfull << 16)) == (0xfull << 16) && !(RV_PAD_EAT & (1ull << 5)) && !(RV_PAD_EAT & (3ull << 10)) && !(RV_PAD_EAT & (0xfull << 20)),
          "DOWNED eats A B X Y, L3, L R ZL ZR, the d-pad, the left stick; + / - / R3 / the camera stick stay TotK's (LoK pad_tap)");
    {   // LoK's rules as Tears runs them (sora_revive_core.h through -I): arm, KO owner, the 3 s count, the Game Over
        RvCore c;
        memset(&c, 0, sizeof c);
        RvCfg g = {2, 3, 30};
        CHECK(rvc_mask(&c, rvc_can_arm(true, 12, 0, false, 1)) == 4 && rvc_mask(&c, rvc_can_arm(true, 12, 4, false, 1)) == 0 && c.own_prev,
              "armed with a live friend; Mickey's mask first (KH2); last update's mask owns the KO");
        rvc_go_down(&c);
        RvIn in = {0.1f, 1, 1, 1.5f, false, false, true};
        int e = RVE_NONE;
        for (int i = 0; i < 29 && !e; i++) e = rvc_step(&c, &g, &in);
        CHECK(e == RVE_NONE && c.down, "a friend within 2 m: not up before 3 s (%d)", e);
        for (int i = 0; i < 3 && !e; i++) e = rvc_step(&c, &g, &in);
        CHECK(e == RVE_REVIVED && !c.down && rvc_drops_hits(&c), "3 s close = revived, then 3 s of no hits");
        rvc_go_down(&c);
        RvIn away = {0.2f, 1, 1, 5.0f, false, false, true};
        e = RVE_NONE;
        for (int i = 0; i < 200 && !e; i++) e = rvc_step(&c, &g, &away);
        CHECK(e == RVE_TIMEOUT && c.doomed && rvc_mask(&c, true) == 0, "nobody close for 30 s = the Game Over, doomed (mask 0) until healed / a load");
        rvc_undoom(&c, 1, true);
        CHECK(!c.doomed, "a load arms it again");
    }
    // ---- (s324 tcoop03c) the enemy sync puppet move (sora_totk_netesync_core.h)
    {
        float v[3], p0[3] = {10, 5, 10};
        float t1[3] = {10.6f, 5.1f, 10};   // 0.6 m off: 4 m/s, no vertical push (0.1 < TES_DY_MIN)
        CHECK(fabsf(tes_servo(p0, t1, 0, v) - sqrtf(0.37f)) < 1e-4f && fabsf(v[0] - 4.0f) < 1e-3f && v[1] == 0 && v[2] == 0, "a small gap: v = gap / 0.15 s, no lift for 0.1 m");
        float t2[3] = {40, 5, 10};          // 30 m off: capped at TES_VMAX, or TES_SNAP_VMAX past ES_SNAP_M
        tes_servo(p0, t2, 0, v);
        CHECK(fabsf(v[0] - TES_VMAX) < 1e-3f && v[2] == 0, "a far gap walks at TES_VMAX (%.2f)", v[0]);
        tes_servo(p0, t2, 1, v);
        CHECK(fabsf(v[0] - TES_SNAP_VMAX) < 1e-3f, "a snap gap at TES_SNAP_VMAX (%.2f)", v[0]);
        float t3[3] = {13, 5, 14};          // diagonal 5 m: the cap keeps the direction
        tes_servo(p0, t3, 0, v);
        CHECK(fabsf(sqrtf(v[0] * v[0] + v[2] * v[2]) - TES_VMAX) < 1e-3f && fabsf(v[0] / v[2] - 0.75f) < 1e-4f, "the cap keeps the direction");
        float t4[3] = {10, 9, 10};          // 4 m up: vertical capped at TES_VY_MAX
        tes_servo(p0, t4, 0, v);
        CHECK(v[1] == TES_VY_MAX && v[0] == 0, "a height gap pushes up, capped");
        float t5[3] = {NAN, 5, 10};
        CHECK(tes_servo(p0, t5, 0, v) < 0 && v[0] == 0 && v[1] == 0 && v[2] == 0, "a NaN target: no move");
        float rot_id[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1}, rot_90[9] = {0, 0, 1, 0, 1, 0, -1, 0, 0};
        CHECK(fabsf(tes_yaw(rot_id)) < 1e-6f && fabsf(tes_yaw(rot_90) - 1.5707964f) < 1e-5f, "yaw from the rotation's forward column");
    }
    {   // (s334 trcfix, review334b F1 = LoK s311 duelprompt / s312 duelatt) TotK's action prompt screen keeps Triangle
        CHECK(TDU_ATT_DEFAULT == 1, "F1: duelatt default 1 (= LoK since s312)");
        CHECK(tdu_att_open("AttentionBalloon_00 BalloonMessage_00 EnemyInfo_00 PlayerStatus3D_00 DoCommand_00 PlayerStatus_00"),
              "F1: DoCommand_00 among the open screens (s320 levels run4's list after the Construct's drops) = TotK's A action up");
        CHECK(tdu_att_open("DoCommand_01") && tdu_att_open(" DoCommand_00"), "F1: any DoCommand_NN, leading space ok");
        CHECK(!tdu_att_open("BalloonMessage_00 EnemyInfo_00 PlayerStatus3D_00 PlayerStatus_00") && !tdu_att_open("") && !tdu_att_open(NULL),
              "F1: no DoCommand (s320 levels run4 mid-fight list) / empty / NULL = none");
        CHECK(!tdu_att_open("XDoCommand_00 MyDoCommand_00") && !tdu_att_open("DoComman"), "F1: matched at a name's start only");
        uint64_t seen = 0;
        CHECK(!tdu_att_yield(0, true, 1000, &seen) && seen == 0, "F1: duelatt 0 = never yields, nothing kept (the s333 prompts)");
        CHECK(!tdu_att_yield(1, false, 1000, &seen), "F1: no prompt seen yet: the duel prompt shows (as before)");
        CHECK(tdu_att_yield(1, true, 1000, &seen) && seen == 1000, "F1: TotK's prompt up: yields");
        CHECK(tdu_att_yield(1, false, 1000 + TDU_ATT_HOLD_MS - 1, &seen), "F1: one update without it (the screen flickers): still yields within the 300 ms hold");
        CHECK(!tdu_att_yield(1, false, 1000 + TDU_ATT_HOLD_MS, &seen), "F1: gone for 300 ms: the duel prompt is back");
        uint64_t s0 = 0;
        tdu_att_yield(1, true, 0, &s0);
        CHECK(s0 == 1 && tdu_att_yield(1, false, 1, &s0), "F1: a clock of 0 is kept as 1 (LoK's du_att_hold; GetTickCount64 is never 0 in a game)");
    }
    {   // (s325 tcoop05a) the duel, slice (a): the timed TEST AID lines + the flat enemy pick; LoK's pure duel rules (sora_duel_core.h)
        TduAid a[TDU_AID_MAX];
        int n = tdu_aid_parse("12:ask 1;20.5:accept; bad;30:decline;40:end;45:diag;50:ask;55:hello", a, TDU_AID_MAX);
        CHECK(n == 6 && a[0].op == TDA_ASK && a[0].arg == 1 && a[0].at == 12 && a[1].op == TDA_ACCEPT && a[1].at == 20.5 && a[2].op == TDA_DECLINE &&
              a[3].op == TDA_END && a[4].op == TDA_DIAG && a[5].op == TDA_ASK && a[5].arg == 1, "duelat: 6 lines read, the bad ones skipped (%d)", n);
        CHECK(tdu_aid_parse("", a, TDU_AID_MAX) == 0 && tdu_aid_parse(NULL, a, TDU_AID_MAX) == 0 && tdu_aid_parse("5:ask 0", a, 1) == 1 && a[0].arg == 0,
              "duelat: empty / NULL = none; ask 0 = the pretend friend");
        CHECK(tdu_aid_parse("1:end;2:end;3:end", a, 2) == 2, "duelat: at most max lines");
        TduAid w = {10, TDA_ACCEPT, 0, false};
        CHECK(tdu_aid_due(&w, 9.9, true) == 0 && tdu_aid_due(&w, 10, true) == 1 && tdu_aid_due(&w, 30, false) == 0 && tdu_aid_due(&w, 70, false) == 2,
              "duelat: not before its second; waits for ready up to 60 s, then goes anyway");
        w.done = true;
        CHECK(tdu_aid_due(&w, 70, true) == 0, "duelat: once");
        float pos[4][3] = {{10, 0, 0}, {0, 50, 5}, {40, 0, 0}, {3, 0, 4}}, at[3] = {0, 0, 0};
        int32_t life[4] = {5, 5, 5, 0};
        bool pick[4] = {true, true, true, true};
        CHECK(fabsf(tdu_flat_pick((const float (*)[3])pos, life, pick, 4, at, 30.0f) - 5.0f) < 1e-4f, "flat pick: the height does not count, life 0 skipped (5 m)");
        pick[1] = false;
        CHECK(fabsf(tdu_flat_pick((const float (*)[3])pos, life, pick, 4, at, 30.0f) - 10.0f) < 1e-4f, "flat pick: only the picked names");
        CHECK(tdu_flat_pick((const float (*)[3])pos, life, pick, 4, at, 5.0f) < 0 && fabsf(tdu_flat_pick((const float (*)[3])pos, life, pick, 4, at, -1) - 10.0f) < 1e-4f,
              "flat pick: none within max; max < 0 = any");
        // LoK's own rules as Tears uses them (the shared core, unchanged)
        DuSm m;
        memset(&m, 0, sizeof m);
        m.limit_ms = 20000;
        CHECK(du_sm_ask(&m, 0x1234, 1000) && m.phase == DU_ASKING && du_sm_step(&m, 1000 + DU_ACCEPT_MS + DU_ASK_SLACK_MS) == DUS_ASK_TIMEOUT,
              "duel: an ask with no answer times out after 12.5 s");
        du_sm_reset(&m);
        CHECK(du_sm_asked(&m, 0x99, 1000) && du_sm_count(&m, 2000) && du_sm_step(&m, 2000 + DU_COUNT_MS) == DUS_FIGHT && du_sm_live(&m) &&
              du_sm_step(&m, 2000 + DU_COUNT_MS + 20000) == DUS_TIMEUP, "duel: accept -> 3-2-1 -> fight -> dueltime 20 s -> time up");
        CHECK(du_count_digit(2000, 2000) == 3 && du_count_digit(2000, 4999) == 1 && du_count_digit(2000, 5000) == 0 && du_count_digit(2000, 5800) == -1,
              "duel: 3-2-1 then Go! for 0.8 s");
        float c[3] = {0, 0, 0}, in[3] = {19, 0, 0}, out_[3] = {21, 0, 0};
        DuOut o = {0};
        CHECK(du_inside(c, DU_RING_M, in) && !du_inside(c, DU_RING_M, out_) && !du_out_step(&o, true, 100) && du_out_step(&o, true, 100 + DU_OUT_MS),
              "duel: the 20 m ring, 0.5 s outside = forfeit");
        DuGateIn g = {.on = true, .driven = true, .ground = true, .now = 50000, .enemy_m = 29.0f, .chase_m = -1};
        CHECK(du_gate(&g, true) == DUG_ENEMY, "duel gate: an enemy within 30 m");
        g.enemy_m = -1, g.last_hit_ms = 45000;
        CHECK(du_gate(&g, true) == DUG_HIT, "duel gate: hit in the last 10 s");
        g.last_hit_ms = 0, g.ground = false;
        CHECK(du_gate(&g, true) == DUG_AIR && du_gate(&g, false) == DUG_OK, "duel gate: the air only blocks a press (strict)");
    }
    {   // (s325 tcoop05b) the duel, slice (b): the hits. LoK's victim rules as Tears calls them + the Tears-only pure parts
        int v = 0;
        // KH2's formula at Tears' Standard (TDU_KH_DIFF), dueldmg 50: S 13 (Str 10 + the Kingdom Key's 3) - Def 4 = V 9, Power 100 -> 9 -> 5
        CHECK(du_dmg(13, 4, 100, 0, TDU_KH_DIFF, &v) == 9 && v == 9 && du_dmg_scale(9, 50) == 5, "duel hit: S 13 - Def 4 = V 9 x Power 100 = 9, x 50 %% = 5");
        CHECK(du_dmg(3, 9, 100, 0, TDU_KH_DIFF, &v) == 1 && v == 1 && du_dmg_scale(1, 50) == 1, "duel hit: V never below 1, at least 1 after dueldmg");
        CHECK(du_dmg(13, 4, 100, 10, TDU_KH_DIFF, &v) == 9 + 1, "duel hit: a 10 %% boost (Combo Boost) adds ceil(0.9) = 1");
        bool ko = false;
        CHECK(du_life_after(20, 5, &ko) == 15 && !ko && du_life_after(5, 5, &ko) == 1 && ko && du_life_after(2, 1, &ko) == 1 && ko,
              "duel hit: life never below 1; landing on 1 = KO");
        CHECK(du_block_why(true, true, true, true, true, true) == DUB_NONE && du_block_why(false, true, true, false, false, false) == DUB_GUARD &&
              du_block_why(false, false, true, true, false, false) == DUB_REFLECT && du_block_why(false, false, false, true, true, false) == DUB_INV &&
              du_block_why(false, false, false, false, true, true) == DUB_ADODGE && du_block_why(false, false, false, false, false, true) == DUB_LIMIT,
              "duel block: a paused player takes it; Guard > Reflect > invulnerable > Aerial Dodge > Limit");
        float me[3] = {0, 0, 0}, ahead[3] = {0, 0, 2}, behind[3] = {0, 0, -2};
        CHECK(du_from_front(me, 0, ahead) && !du_from_front(me, 0, behind), "duel block: the Guard counts a hit from in front (yaw 0 = +z)");
        DuSeen sn;
        memset(&sn, 0, sizeof sn);
        CHECK(du_seen_add(&sn, 7) && !du_seen_add(&sn, 7) && du_seen_add(&sn, 8), "duel HIT: a UDP copy of the same seq is dropped");
        float sw[3] = {5, 1, 5}, body[3] = {1, 2, 3}, f[3];
        tdu_hit_from(0, true, sw, body, f);
        CHECK(f[0] == 5 && f[1] == 2 && f[2] == 5, "HIT from: a blade hit comes from where its swing started (x / z), the body's height");
        tdu_hit_from(1, true, sw, body, f);
        CHECK(f[0] == 1 && f[2] == 3, "HIT from: a spell comes from the caster's body");
        tdu_hit_from(0, false, sw, body, f);
        CHECK(f[0] == 1 && f[2] == 3, "HIT from: no swing start known = the body");
        float pos[3] = {10, 4, 20}, dir[2] = {0.6f, 0.8f}, at[3] = {10 + 0.6f * 300 * 0.01f, 4, 20 + 0.8f * 300 * 0.01f};   // (magic.h's own sum)
        CHECK(tdu_thunder_is(pos, dir, at), "Thunder aim: the object whose 300 cm-ahead aim is the hook's at");
        at[0] += 0.5f;
        CHECK(!tdu_thunder_is(pos, dir, at), "Thunder aim: another object's aim is not this one");
        float e1[3] = {10 + 0.6f * 11, 4, 20 + 0.8f * 11}, e2[3] = {10 - 0.6f * 2, 4, 20 - 0.8f * 2}, e3[3] = {10 + 0.6f * 13, 4, 20 + 0.8f * 13};
        CHECK(tdu_aim_ok(pos, dir, e1, 12.0f) && !tdu_aim_ok(pos, dir, e2, 12.0f) && !tdu_aim_ok(pos, dir, e3, 12.0f),
              "Thunder aim: the opponent within KH2's 12 m LockOnRange and ahead, not behind, not past 12 m");
    }
    // ---- (s324 tcoop03d) the owner's verb on the puppet (sora_totk_netesync_core.h)
    {
        uint32_t a, b;
        uint32_t h = tes_pack(TES_VERB_NONE, 0x81);
        CHECK(h == 0x0081011cu && tes_unpack(h, &a, &b) && a == TES_VERB_NONE && b == 0x81, "pack / unpack: +0x28 low, +0x4c high");
        CHECK(!tes_unpack(0, &a, &b), "0 = no layer: nothing to start");
        CHECK(!tes_unpack(tes_pack(0x200, 0x28), &a, &b) && !tes_unpack(tes_pack(TES_VERB_NONE, 0x11d), &a, &b), "a verb past the name table is never sent to the exe");
        CHECK(tes_unpack(tes_pack(TES_VERB_NONE, 0), &a, &b) && b == 0, "a layer with verb 0 (None) is still a layer");
        int again = 9;
        CHECK(tes_verb_due(0xffffffffu, 0, h, 3, &again) && !again, "a new puppet starts the owner's verb at once");
        CHECK(!tes_verb_due(h, 3, h, 3, &again) && !again, "the same verb + counter: nothing");
        CHECK(tes_verb_due(h, 3, h, 4, &again) && again, "the same verb, a new counter: start it again");
        CHECK(tes_verb_due(h, 3, tes_pack(TES_VERB_NONE, 0x28), 4, &again) && !again, "another verb: start it (not 'again')");
        CHECK(!tes_verb_due(h, 3, 0, 4, &again), "the owner lost the layer: nothing");
        CHECK(tes_restarted(61.0f, 1.0f) && !tes_restarted(1.0f, 2.0f) && !tes_restarted(5.0f, 4.8f), "frames-in-verb going down = a restart");
        CHECK(!tes_restarted(NAN, 1.0f) && !tes_restarted(5.0f, NAN), "an unknown count is never a restart");
        CHECK(tes_rest(0, 0.2f, 0) && !tes_rest(0, 0.5f, 0) && tes_rest(1, 0.5f, 0), "rest below TES_REST_M; between the two it keeps what it was");
        CHECK(!tes_rest(1, 1.0f, 0) && !tes_rest(1, 0.1f, 1) && !tes_rest(1, NAN, 0), "the gap opens / a snap / no gap: the servo again");
    }
    // ---- (s325 tcoop03e) esync's compiled default in the Tears co-op build: ON; TOTK_SORA_NET_SET=esync=0 turns it off
    CHECK(TES_ESYNC_DEFAULT == 1 && tes_esync_start(NULL) == 1 && tes_esync_start("") == 1, "esync defaults ON in the Tears co-op build");
    // ---- (s336 esleak, review336j "old") the 48 esync rows are freed when their enemy leaves (sora_totk_netesync_core.h
    // tes_row_free_due; the glue tes_sweep / tes_row in sora_totk_netesync.h is a copy of the model below)
    {
        unsigned short ms = 0;
        CHECK(!tes_row_free_due(1, 0, 0, &ms) && ms == 0 && !tes_row_free_due(1, 1, 1, &ms) && ms == 0,
              "esleak: a loaded living enemy, and a loaded dying puppet, keep their row");
        int fr = 0, at = 0;
        for (int k = 1; k <= TES_FREE_MISS + 5 && !fr; k++) fr = tes_row_free_due(0, 0, 1, &ms), at = k;
        CHECK(fr && at == TES_FREE_MISS, "esleak: away -> freed at exactly TES_FREE_MISS looks (%d)", at);
        ms = 0;
        for (int k = 0; k < TES_FREE_MISS - 1; k++) tes_row_free_due(0, 0, 0, &ms);
        CHECK(!tes_row_free_due(1, 0, 0, &ms) && ms == 0 && !tes_row_free_due(0, 0, 0, &ms) && ms == 1,
              "esleak: a hitch (away TES_FREE_MISS - 1 looks, then seen) keeps the row and starts the count again");
        ms = 0;
        for (int k = 1; k <= TES_FREE_MISS && !(fr = tes_row_free_due(1, 1, 0, &ms)); k++) {}
        CHECK(fr, "esleak: a dead enemy that is not a puppet here is freed while still loaded");
        ms = 0xffff;
        CHECK(tes_row_free_due(0, 0, 0, &ms) && ms == 0xffff, "esleak: the count stops at its top (no wrap)");
        // the table model: 60 enemies, each loaded 100 looks then gone for good, a new one every 50 looks; a row made at its first
        // look (tes_row(hid, true)). Before (never freed): enemies 49..60 get none. Now: every one gets a row.
        struct { int used, hid; unsigned short miss; } rw[48];
        int got_old = 0, got_new = 0;
        for (int pass = 0; pass < 2; pass++) {
            memset(rw, 0, sizeof rw);
            int got = 0, refused = 0;
            for (int t = 0; t < 60 * 50 + 100 + TES_FREE_MISS; t++) {
                for (int i = 0; i < 48; i++) {   // the sweep (tes_sweep)
                    if (!rw[i].used || !pass) continue;
                    int e = rw[i].hid, here = t >= (e - 1) * 50 && t < (e - 1) * 50 + 100;
                    if (tes_row_free_due(here, 0, 0, &rw[i].miss)) memset(&rw[i], 0, sizeof rw[i]);
                }
                if (t % 50 == 0 && t / 50 < 60) {   // enemy t / 50 + 1 loads: tes_row(hid, true)
                    int e = t / 50 + 1, f = -1;
                    for (int i = 0; i < 48 && f < 0; i++) if (!rw[i].used) f = i;
                    if (f >= 0) rw[f].used = 1, rw[f].hid = e, rw[f].miss = 0, got++;
                    else refused++;
                }
            }
            if (pass) got_new = got; else got_old = got;
            CHECK(got + refused == 60, "esleak model pass %d: 60 enemies looked at (%d + %d)", pass, got, refused);
        }
        CHECK(got_old == 48 && got_new == 60, "esleak: never freed = 48 of 60 enemies get a row (%d); freed = all 60 (%d)", got_old, got_new);
        CHECK(!strcmp(tes_rows_txt(5, 0, 0), "") && !strcmp(tes_rows_txt(47, 12, 0), "; rows 47 of 48 (freed 12, none free 0)"),
              "esleak: the 1 s line part is empty until a row was freed or refused");
    }
    CHECK(tes_esync_start("esync=0") == 0 && tes_esync_start("edmglog=1,esync=0,killslog=1") == 0, "TOTK_SORA_NET_SET=esync=0 turns it off");
    CHECK(tes_esync_start("esynclog=1,edmglog=1") == 1 && tes_esync_start("esynclog=0") == 1, "other keys (esynclog=0) leave it on");
    CHECK(tes_esync_start("esync=0,esync=1") == 1 && tes_esync_start("esync") == 1, "the last one wins; a bare key = 1");
    // ---- (s325 tcoop03e) the asked verb read back (sora_totk_netesync_core.h tes_verb_check)
    {
        uint32_t w2 = tes_pack(TES_VERB_NONE, 0x02), h98 = tes_pack(TES_VERB_NONE, 0x98), o2 = tes_pack(0x02, 0x28);
        uint8_t wait = 0, tries = 0;
        CHECK(tes_eff(w2) == 0x02 && tes_eff(o2) == 0x02 && tes_eff(tes_pack(TES_VERB_NONE, TES_VERB_NONE)) == TES_VERB_NONE, "the verb that plays: +0x28 wins unless none");
        CHECK(tes_verb_check(0, h98, w2, &wait, &tries) == TES_VC_NONE && wait == 0, "nothing asked: nothing to check");
        CHECK(tes_verb_check(w2, w2, w2, &wait, &tries) == TES_VC_OK, "the layer shows it: started");
        CHECK(tes_verb_check(w2, o2, w2, &wait, &tries) == TES_VC_OK, "the same verb through the override word: started");
        int r1 = tes_verb_check(w2, h98, w2, &wait, &tries), r2 = tes_verb_check(w2, h98, w2, &wait, &tries), r3 = tes_verb_check(w2, h98, w2, &wait, &tries);
        CHECK(r1 == TES_VC_WAIT && r2 == TES_VC_WAIT && r3 == (TES_VERB_TRIES > 0 ? TES_VC_RETRY : TES_VC_LOST) && wait == 0, "another verb there: wait TES_VERB_WAIT updates, then ask again / give up");
        for (int i = 0; i < 3 * (TES_VERB_TRIES + 1) * TES_VERB_WAIT; i++) tes_verb_check(w2, h98, w2, &wait, &tries);
        CHECK(tries == TES_VERB_TRIES, "at most TES_VERB_TRIES asks again");
        int last = TES_VC_NONE;
        for (int i = 0; i < TES_VERB_WAIT; i++) last = tes_verb_check(w2, h98, w2, &wait, &tries);
        CHECK(last == TES_VC_LOST && tries == TES_VERB_TRIES, "then given up");
        wait = tries = 0;
        for (int i = 0; i < TES_VERB_WAIT; i++) last = tes_verb_check(w2, h98, h98, &wait, &tries);
        CHECK(last == TES_VC_LOST && tries == 0, "the owner moved on: no ask again (its new verb is asked anyway)");
        wait = tries = 0;
        for (int i = 0; i < TES_VERB_WAIT; i++) last = tes_verb_check(w2, 0, w2, &wait, &tries);
        CHECK(last != TES_VC_OK, "an unreadable layer is not 'started'");
    }
#ifdef HPS_PCT_MAX
    // ---- (s326 hpscale) LoK's enemy HP scaling compiles AS-IS here (sora_net_hpscale.h through sora_net.h): the key, the
    // default, the packet (its rules: LoK runtime/test/hpscale_test.c)
    {
        CHECK(g_hpscale == 0, "hpscale defaults to 0 (nothing sent, decided or written)");
        CHECK(net_live_set("hpscale", 150) && g_hpscale == 100, "hpscale is a LoK net key (TOTK_SORA_NET_SET), clamped to 100");
        CHECK(net_live_set("hpscale", 0) && g_hpscale == 0, "hpscale 0 = off again");
        CHECK(hps_scaled(15, 100, 2) == 23 && hps_scaled(15, 100, 1) == 15 && hps_scaled(15, 0, 4) == 15, "Soldier Construct I 15 -> 23 with two players at 100");
        HpsWire w = {0x1234, 15, 23, 2, 100, 0}, o[NET_ESHP_MAX];
        uint8_t b[64], pl = 0;
        int len = hps_pack(5, 9, 100, &w, 1, b, (int)sizeof b), pct = 0, ne = 0, type = 0;
        uint16_t seq = 0;
        CHECK(len > 0 && net_unpack_ex(b, len, &type, &pl, &seq, NULL, NULL, NULL, NULL) && type == NET_ESHP, "NET_ESHP passes the receive check");
        CHECK(hps_unpack(b, len, &pl, &pct, o, &ne) && ne == 1 && o[0].max == 23 && pct == 100, "and reads back");
    }
    // ---- (s336 hpskeep, review J2 #3) the 64 records (HPS_MAX) full: the record of an enemy loaded here stays while another is
    // left. LoK's glue (net_hpscale_tick) on the fake game above, with a friend (player 9, hpscale 100) in the room. Before: an
    // owner's record is stamped once, so it was the oldest, went, and the next look decided the enemy again from its raised life
    {
        static NetPeerSlot keep[NET_MAX_PEERS];
        static EsCtx es0;
        memcpy(keep, NET.slot, sizeof keep);
        es0 = NETES.c;
        bool on0 = NET.on, loop0 = g_net_loop, load0 = NET.loading, esync0 = g_net_esync, act0 = NETES.active;
        int ntg0 = NET.ntg;
        memset(NET.slot, 0, sizeof NET.slot);
        memset(&NETES.c, 0, sizeof NETES.c);
        memset(&HPS, 0, sizeof HPS);
        NET.on = true, g_net_loop = false, NET.loading = false, NET.ntg = 0;   // (no address anywhere: nothing is sent)
        g_net_esync = true, NETES.active = true;
        net_live_set("hpscale", 100), net_live_set("hpscalelog", 0);
        net_hpscale_io(hpsf_list, hpsf_set);
        NetPeerSlot *a = &NET.slot[1];
        a->used = true, a->p.st = PEER_LIVE, a->p.player = 9, a->p.n = 1, a->p.at[0] = 1000;
        EsCtx *c = &NETES.c;
        c->me = 5, c->np = 2, c->pl[0].id = 5, c->pl[1].id = 9, c->pl[1].pos[0] = 10;   // (the two of us, 10 m apart)
        EsEnt *e = &c->e[0], *g = &c->e[1];
        e->used = e->local = e->have_pos = true, e->hid = 0xE001, e->owner = 5, e->pos[0] = 5;   // ours, between us
        g->used = g->local = g->have_pos = true, g->hid = 0xE002, g->owner = 9, g->pos[0] = 6;   // the friend's
        uint64_t now = 10000;
        g_hpsf_n = 1, g_hpsf_hid[0] = 0xE001, g_hpsf_life[0] = 100;
        hpsf_tick(now);
        CHECK(hpsf_life(0xE001) == 150 && HPS.st.decided == 1 && HPS.st.applies == 1, "our enemy: decided once, two players at 100: 100 -> 150 (%d, decided %u)",
              hpsf_life(0xE001), HPS.st.decided);
        for (int i = 0; i < HPS_MAX; i++) {   // 64 records of the friend's enemies elsewhere (not loaded here): one too many
            HpsWire w = {0xF000u + (uint32_t)i, 20, 30, 2, 100, 0};
            now += 1000;
            hps_on_rec(&HPS, 9, &w, true, now);
            hpsf_tick(now);
        }
        CHECK(HPS.st.evicted == 1 && !hps_find(&HPS, 0xF000) && hps_find(&HPS, 0xF000 + HPS_MAX - 1), "the table was full once: the oldest record of an enemy NOT loaded here went (evicted %u)",
              HPS.st.evicted);
        CHECK(hps_find(&HPS, 0xE001) && HPS.st.decided == 1, "... not ours (the oldest of all): never decided again (decided %u)", HPS.st.decided);
        CHECK(hpsf_life(0xE001) == 150, "its life stays 150: the extra once (was 225 = twice) (%d)", hpsf_life(0xE001));
        // the receiving copy: the friend's enemy loaded here, raised by his record, then hurt; 64 more records; his record again
        HpsWire wg = {0xE002, 20, 30, 2, 100, 0};
        g_hpsf_n = 2, g_hpsf_hid[1] = 0xE002, g_hpsf_life[1] = 20;
        now += 1000;
        hps_on_rec(&HPS, 9, &wg, true, now);
        hpsf_tick(now);
        CHECK(hpsf_life(0xE002) == 30, "the friend's enemy here: 20 -> 30 by his record (%d)", hpsf_life(0xE002));
        g_hpsf_life[1] = 15;   // (hurt)
        for (int i = 0; i < HPS_MAX; i++) {
            HpsWire w = {0xF100u + (uint32_t)i, 20, 30, 2, 100, 0};
            now += 1000;
            hps_on_rec(&HPS, 9, &w, true, now);
            hpsf_tick(now);
        }
        now += 1000;
        int same = hps_on_rec(&HPS, 9, &wg, true, now);
        hpsf_tick(now);
        CHECK(same == 1 && hpsf_life(0xE002) == 15, "64 records later his record is the one we still have: the hurt enemy keeps its 15 (was 25: the extra again) (%d, %d)",
              same, hpsf_life(0xE002));
        CHECK(hps_find(&HPS, 0xE001) && HPS.st.decided == 1 && hpsf_life(0xE001) == 150, "ours too: still one decision, 150 (%d)", hpsf_life(0xE001));
        // not kept for good: an enemy that unloaded is the oldest record again
        memset(&HPS, 0, sizeof HPS);
        g_hpsf_n = 1, g_hpsf_life[0] = 100;
        now += 1000;
        hpsf_tick(now);
        g_hpsf_n = 0;   // (we walked away: it unloads)
        now += 1000;
        hpsf_tick(now);
        for (int i = 0; i < HPS_MAX; i++) {
            HpsWire w = {0xF200u + (uint32_t)i, 20, 30, 2, 100, 0};
            hps_on_rec(&HPS, 9, &w, true, now + 1 + (uint64_t)i);
        }
        CHECK(HPS.st.decided == 1 && HPS.st.evicted == 1 && !hps_find(&HPS, 0xE001) && hps_find(&HPS, 0xF200), "an unloaded enemy's record goes as before (the oldest)");
        // all 64 records of enemies loaded here (64 listed at once): the oldest goes, as before (nothing better is left)
        memset(&HPS, 0, sizeof HPS);
        g_hpsf_n = 64;
        for (int i = 0; i < 64; i++) {
            HpsWire w = {0xA000u + (uint32_t)i, 20, 30, 2, 100, 0};
            g_hpsf_hid[i] = w.hid, g_hpsf_life[i] = 20;
            hps_on_rec(&HPS, 9, &w, true, now + 100 + (uint64_t)i);
        }
        now += 1000;
        hpsf_tick(now);
        HpsWire wx = {0xB000, 20, 30, 2, 100, 0};
        hps_on_rec(&HPS, 9, &wx, true, now);
        CHECK(HPS.st.applies == 64 && hpsf_life(0xA001) == 30 && HPS.st.evicted == 1 && hps_find(&HPS, 0xB000) && !hps_find(&HPS, 0xA000),
              "64 loaded enemies with a record + one more record: still taken, the oldest of all goes (applies %u, evicted %u)", HPS.st.applies, HPS.st.evicted);
        memset(&HPS, 0, sizeof HPS);
        g_hpsf_n = 0;
        net_hpscale_io(NULL, NULL);
        net_live_set("hpscalelog", 1), net_live_set("hpscale", 0);
        NETHPS.next_send = NETHPS.next_apply = 0, NETHPS.dirty = false;
        NETES.c = es0, NETES.active = act0, g_net_esync = esync0;
        NET.ntg = ntg0, NET.loading = load0, g_net_loop = loop0, NET.on = on0;
        memcpy(NET.slot, keep, sizeof keep);
    }
#endif
    // ---- (s326 handover) ownhyst ATTACK from the owner's verb; netsmooth no_extrap by name (sora_totk_netesync_core.h)
    {
        CHECK(tes_attack_verb(0x81) && tes_attack_verb(0x96) && tes_attack_verb(0x103) && !tes_attack_verb(0x80) && !tes_attack_verb(0x97) && !tes_attack_verb(0x28), "attack verbs: 0x81..0x96 + the named ones, never Wait / a hit reaction");
        CHECK(tes_attack_packed(tes_pack(TES_VERB_NONE, 0x81)) && tes_attack_packed(tes_pack(0x85, 0x28)) && !tes_attack_packed(tes_pack(0x28, 0x81)), "the playing verb decides (+0x28 unless none, else +0x4c)");
        CHECK(!tes_attack_packed(0) && !tes_attack_packed(tes_pack(0x200, 0x81)), "no layer / a torn word: not attacking");
        CHECK(tes_no_extrap_name("Enemy_Keese_Fire") && tes_no_extrap_name("Enemy_Drake_Electric") && tes_no_extrap_name("Enemy_Golem_Little"), "flyers / rollers: never extrapolated");
        CHECK(!tes_no_extrap_name("Enemy_Zonau_Robot_Junior") && !tes_no_extrap_name("Enemy_Bokoblin_Junior") && !tes_no_extrap_name("Enemy_Golem") && !tes_no_extrap_name(NULL), "walkers (and the big Golem) are");
    }
#ifdef RJ_ROWS_MAX
    // ---- (s327 rejoin) LoK's enemy-life catch-up compiles AS-IS here (sora_net_rejoin.h through sora_net.h): the key, the default,
    // the packet (its rules: LoK runtime/test/rejoin_test.c)
    {
        CHECK(g_rejoin == 1, "rejoin defaults to 1 (s328: 5b PASS)");
        CHECK(net_live_set("rejoin", 0) && g_rejoin == 0 && net_live_set("rejoin", 1) && g_rejoin == 1, "rejoin is a LoK net key (TOTK_SORA_NET_SET)");
        CHECK(net_live_set("rejoin", 0) && g_rejoin == 0, "rejoin 0 = off again");
        RjWire w = {0x1234, 9, 15}, o[RJ_ANSWER_MAX];
        uint8_t b[64], pl = 0;
        int len = rj_pack(5, 9, RJO_ROWS, 77, &w, 1, b, (int)sizeof b), op = 0, ne = 0, type = 0;
        uint16_t seq = 0, nc = 0;
        CHECK(len > 0 && net_unpack_ex(b, len, &type, &pl, &seq, NULL, NULL, NULL, NULL) && type == NET_ELIFE, "NET_ELIFE passes the receive check");
        CHECK(rj_unpack(b, len, &pl, &op, &nc, o, &ne) && ne == 1 && o[0].life == 9 && o[0].max == 15 && nc == 77, "and reads back");
        int32_t v = 0;
        RjTab *t = &RJ;
        rj_on_row(t, 5, true, &w, 1000, 1100);
        CHECK(rj_plan(rj_find(t, 0x1234), 15, 15, 2000, 2000, &v) == RJA_SET && v == 9, "a Soldier Construct I at 15 here, his at 9: -> 9");
        rj_clear(t);
    }
    // ---- (s336 rjblip, review J2 #9) the same friend (player 9) back after a dropout: 10 s quiet, his slot freed, his id in a new
    // slot. Default (rejoinblip 0): not asked again, exactly as before. rejoinblip 1: asked again. LoK's glue (net_rejoin_tick,
    // peer_tick, net_slot_free) on a slot without an address. No ask packet leaves: gave_up is set by hand before each tick, so
    // the ask is counted (RJ.st.asks) and its send is skipped (no socket here)
    {
        static NetPeerSlot keep[NET_MAX_PEERS];
        memcpy(keep, NET.slot, sizeof keep);
        bool on0 = NET.on, loop0 = g_net_loop;
        memset(NET.slot, 0, sizeof NET.slot);
        memset(NETRJ.asked, 0, sizeof NETRJ.asked), memset(NETRJ.k, 0, sizeof NETRJ.k);
        NET.on = true, g_net_loop = false;
        net_live_set("rejoin", 1), net_live_set("rejoinlog", 0);
        NetPeerSlot *a = &NET.slot[1];
        for (int blip = 0; blip < 2; blip++) {
            bool key = blip ? net_live_set("rejoinblip", 1) : true;   // (round 0 = the compiled default; false = this LoK has no such key)
            uint64_t t = 100000 + 100000 * (uint64_t)blip;
            uint32_t asks0 = RJ.st.asks;
            a->used = true, a->joined_ms = t, a->p.st = PEER_LIVE, a->p.player = 9, a->p.last_ms = t;   // he joins
            NETRJ.k[1].joined = a->joined_ms + 1, NETRJ.k[1].nonce = 0, NETRJ.k[1].gave_up = true;
            net_rejoin_tick(NULL, t);
            CHECK(RJ.st.asks == asks0 + 1 && rj_asked(9) && NETRJ.k[1].nonce, "a friend new in the room is asked once (round %d)", blip);
            peer_tick(&a->p, t + 3000);   // 3 s quiet: fading, then live again in the same slot
            net_rejoin_tick(NULL, t + 3000);
            a->p.st = PEER_LIVE, a->p.last_ms = t + 4000;
            net_rejoin_tick(NULL, t + 4000);
            CHECK(RJ.st.asks == asks0 + 1, "a short stall (fading, the same slot) never asks again (round %d)", blip);
            peer_tick(&a->p, t + 15000);   // 11 s quiet: the drop, as net_tick does it
            CHECK(a->p.st == PEER_NONE && a->p.player == 9, "10 s quiet: peer_tick reset him, his id kept for net_slot_free");
            net_slot_free(1);
            net_rejoin_tick(NULL, t + 15000);
            a->used = true, a->joined_ms = t + 30000, a->p.st = PEER_LIVE, a->p.player = 9, a->p.last_ms = t + 30000;   // back
            NETRJ.k[1].joined = a->joined_ms + 1, NETRJ.k[1].nonce = 0, NETRJ.k[1].answered = false, NETRJ.k[1].gave_up = true;
            net_rejoin_tick(NULL, t + 30000);
            if (!blip) CHECK(RJ.st.asks == asks0 + 1 && !NETRJ.k[1].nonce, "default (rejoinblip 0): the same id back in a new slot is not asked again, as before");
            else CHECK(key && RJ.st.asks == asks0 + 2 && NETRJ.k[1].nonce, "rejoinblip 1: back after the dropout = asked again (key %d, asks %u, were %u)", key, RJ.st.asks, asks0);
            net_slot_free(1);
            net_rejoin_tick(NULL, t + 31000);
            memset(NETRJ.asked, 0, sizeof NETRJ.asked), memset(NETRJ.k, 0, sizeof NETRJ.k);
        }
        net_live_set("rejoinblip", 0), net_live_set("rejoinlog", 1), net_live_set("rejoin", 0);
        g_net_loop = loop0, NET.on = on0;
        memcpy(NET.slot, keep, sizeof keep);
    }
#endif
    {   // ---- (s325 tcoop03f) the 1 s line's no-reaction part (sora_totk_netesync_core.h tes_noreact_txt)
        unsigned nr[3] = {7, 1, 4};
        CHECK(!strcmp(tes_noreact_txt(0, nr), "") && !strcmp(tes_noreact_txt(1, NULL), ""), "key off / no exe: the 1 s line is unchanged");
        CHECK(!strcmp(tes_noreact_txt(1, nr), "; own hit reactions refused 7 (let through 1, owner's hit verbs 4)"), "key on: the counters");
    }
    {   // ---- (s327 flinchclass) the 1 s line's no-elemental-reaction part + its compiled default (0 = today's calls)
        const unsigned ne[3] = {3, 0, 2};
        CHECK(TES_NOELEM_DEFAULT == 1, "TOTK_SORA_NET_ESNOELEM compiled default 1 (s328 F4 PASS)");
        CHECK(!strcmp(tes_noelem_txt(0, ne), "") && !strcmp(tes_noelem_txt(1, NULL), ""), "noelem key off / no exe: the 1 s line is unchanged");
        CHECK(!strcmp(tes_noelem_txt(1, ne), "; own elemental reactions refused 3 (let through 0, owner's elemental verbs 2)"), "noelem key on: the counters");
    }
    {   // ---- (s336 esguard, security review J3 #1) a puppet next to our OWN player keeps its own brain (tes_guard): the
        // distance is this game's own (the enemy where this game has it, our player's feet), never one a packet reports
        const float me[3] = {100, 20, -50};
        float e[3] = {100 + 5.9f, 20, -50};
        CHECK(TES_GUARD_DEFAULT == 1 && TES_GUARD_IN_M == 6.0f && TES_GUARD_OUT_M == 8.0f, "TOTK_SORA_NET_ESGUARD compiled default 1: held inside 6 m, a puppet again past 8 m");
        CHECK(tes_guard(0, e, me, 1) == 1 && tes_guard(1, e, me, 1) == 1, "an enemy 5.9 m from our player: its own brain here, whatever its owner sends");
        e[0] = 100 + 6.1f;
        CHECK(tes_guard(0, e, me, 1) == 0 && tes_guard(1, e, me, 1) == 1, "6.1 m: a puppet stays one, a held one stays held (no flip at the edge)");
        e[0] = 100 + 8.1f;
        CHECK(tes_guard(1, e, me, 1) == 0 && tes_guard(0, e, me, 1) == 0, "8.1 m: a puppet again (an owner's enemy across the camp is never held)");
        e[0] = 100, e[1] = 20 + 5.9f;
        CHECK(tes_guard(0, e, me, 1) == 1, "5.9 m straight above our player: held (the height counts)");
        e[0] = 100 + 4.5f, e[1] = 20 + 4.5f;
        CHECK(tes_guard(0, e, me, 1) == 0, "4.5 m off and 4.5 m up = 6.4 m: not held (3D, not the flat distance)");
        e[0] = 100 + 1.0f, e[1] = 20;
        CHECK(tes_guard(1, e, me, 0) == 0 && tes_guard(0, e, me, 0) == 0, "key off / our player dead or DOWNED: never held, even 1 m away (the puppet as before)");
        e[0] = NAN;
        CHECK(tes_guard(1, e, me, 1) == 0 && tes_guard(1, me, e, 1) == 0, "a position that is not a number: not held");
        const unsigned gd[3] = {2, 5, 40};
        CHECK(!strcmp(tes_guard_txt(0, gd), "") && !strcmp(tes_guard_txt(1, NULL), ""), "guard key off: the 1 s line is unchanged");
        CHECK(!strcmp(tes_guard_txt(1, gd), "; next to you on their own brain 2 (brain-off refused 5, puppet frames skipped 40)"), "guard key on: the counters");
    }
    // ---- (s325 tcoop05c, slice (c)) LoK's pure duel parts in Tears' units (metres: to_u = KH_SCALE 0.01 m per KH cm)
    {
        const float U = 0.01f;   // (sora_totk.c KH_SCALE)
        // Magnet's grab: the sphere (Magnet Lv1 250 cm) + KH2's Sora part (55 cm, centre 70 cm above his feet) = 3.05 m
        float feet[3] = {10, 2, 10}, c_in[3] = {10 + 3.0f, 2 + 0.7f, 10}, c_out[3] = {10 + 3.1f, 2 + 0.7f, 10};
        CHECK(du_mag_grab(c_in, feet, 250, U) && !du_mag_grab(c_out, feet, 250, U), "Magnet grab: sum of radii 3.05 m in metres");
        // KH2's step (cm per KH frame) toward a centre 5 m off, hold 100 cm: clamp((500 - 100) x 0.1) = 20; Lv1 swirl -3 sideways
        float v[3], c5[3] = {feet[0] + 5, feet[1], feet[2]};
        float d = du_mag_step(feet, c5, 100, -3, true, U, v);
        CHECK(fabsf(d - 500) < 0.01f && fabsf(v[0] - 20) < 1e-3f && fabsf(v[1]) < 1e-4f && fabsf(fabsf(v[2]) - 3) < 1e-3f, "Magnet step: 20 cm/frame in, 3 across, in cm from metres");
        CHECK(fabsf(v[0] * 60 * U - 12.0f) < 1e-3f, "Magnet step: 20 cm per KH frame = 12 m/s for the velocity servo (x KH_FPS x KH_SCALE)");
        float c_up[3] = {feet[0], feet[1] + 2, feet[2]};
        du_mag_step(feet, c_up, 50, 0, false, U, v);
        CHECK(v[0] == 0 && v[1] == 0 && v[2] == 0, "Magnet step: duelmagnetlift 0 = the ground plane (a centre straight up: no move)");
        du_mag_step(feet, c_up, 50, 0, true, U, v);
        CHECK(fabsf(v[1] - 15) < 1e-3f, "Magnet step: lift 1 = KH2's 3D pull ((200 - 50) x 0.1 = 15 up)");
        // the victim's rules: a PULL only after its HIT was TAKEN, once; then 3 s immune after the end
        DuMagPull P;
        du_mag_reset(&P);
        NetDuelMsg q;
        du_mag_pull_msg(&q, 77, 5, c5, 800, 80, -3, 150, 2);   // (Lv3: 8 m sphere: 5 m off is inside its warp failsafe)
        CHECK(du_mag_accept(&P, &q, 77, true, true, true, 1000) == DUMP_NO_HIT, "PULL before its HIT: not marked (its copy after the HIT counts)");
        du_mag_note_hit(&P, 5, true);
        CHECK(du_mag_accept(&P, &q, 77, true, true, true, 1000) == DUMP_OK && P.on && P.lift, "PULL after its taken HIT: the pull starts");
        CHECK(du_mag_accept(&P, &q, 77, true, true, true, 1001) == DUMP_REPEAT, "its UDP copy: a repeat");
        int r = du_mag_tick(&P, 2.0f, feet, U, 1100, v);
        CHECK(r == DUM_END_NONE && fabsf(P.dist - 500) < 0.1f && P.nframes == 1, "a driven frame: 5.00 m from the centre (cm from metres)");
        float far_feet[3] = {feet[0] - 30, feet[1], feet[2]};
        CHECK(du_mag_tick(&P, 2.0f, far_feet, U, 1200, v) == DUM_END_WARP && !P.on && P.immune_until == 1200 + DU_MAG_IMMUNE_MS, "35 m off: the warp failsafe ends it, 3 s immune");
        NetDuelMsg q2;
        du_mag_pull_msg(&q2, 77, 6, c5, 800, 80, -3, 150, 2);
        du_mag_note_hit(&P, 6, true);
        CHECK(du_mag_accept(&P, &q2, 77, true, true, true, 2000) == DUMP_IMMUNE, "a new pull within 3 s: immune");
        du_mag_note_hit(&P, 7, false);
        q2.hseq = 7;
        CHECK(du_mag_accept(&P, &q2, 77, true, true, true, 9000) == DUMP_BLOCKED, "its HIT blocked: no pull");
        CHECK(du_mag_stale(&P, false, 9000) == false, "no pull: never stale");
        CHECK(du_mag_break(true, false, false, false, true, true) == DUM_BRK_GUARD && du_mag_break(true, false, false, true, true, true) == DUM_BRK_ROLL &&
              du_mag_break(true, false, false, true, false, true) == DUM_BRK_QRUN && du_mag_break(false, true, true, false, true, true) == DUM_BRK_ADODGE &&
              du_mag_break(false, true, false, false, true, true) == DUM_BRK_NONE, "break free: Square = Guard / Roll / Quick Run by the stick, Cross only in the air");
        // the thrown Keyblade: flat 160 cm (1.6 m), -50..220 cm above his feet; one hit out, one back
        uint8_t legs = 0;
        float b1[3] = {feet[0] + 1.5f, feet[1] + 1.0f, feet[2]}, b2[3] = {feet[0] + 1.7f, feet[1] + 1.0f, feet[2]}, b3[3] = {feet[0], feet[1] + 2.5f, feet[2]};
        CHECK(du_throw_step(&legs, false, feet, b2, DU_THROW_R_CM, U) == DUT_NONE && du_throw_step(&legs, false, feet, b3, DU_THROW_R_CM, U) == DUT_NONE,
              "throw: 1.7 m flat / 2.5 m up = no hit (metres)");
        CHECK(du_throw_step(&legs, false, feet, b1, DU_THROW_R_CM, U) == DUT_OUT && du_throw_step(&legs, false, feet, b1, DU_THROW_R_CM, U) == DUT_NONE,
              "throw: 1.5 m flat = the hit on the way out, once");
        CHECK(du_throw_step(&legs, true, feet, b1, DU_THROW_R_CM, U) == DUT_BACK && legs == 3, "throw: and one on the way back");
        CHECK(du_throw_power(200, 50) == 100 && du_throw_power(1, 10) == 1, "throw: Power x kbthrowdmg %%, at least 1");
        // Reflect's burst: A at bt 0, again after the Interval (Lv1 10 KH frames), B once at the end
        DuRefl R;
        memset(&R, 0, sizeof R);
        CHECK(du_refl_step(&R, 0, false, 10, true) == DU_REFL_A && du_refl_step(&R, 4, false, 10, true) == DU_REFL_NONE &&
              du_refl_step(&R, 10, false, 10, true) == DU_REFL_A && du_refl_step(&R, 28, true, 10, true) == DU_REFL_B &&
              du_refl_step(&R, 28, true, 10, true) == DU_REFL_NONE && R.na == 2 && R.nb == 1, "Reflect burst: A, A on the Interval, B once");
        CHECK(du_refl_step(&R, 0, false, 10, false) == DU_REFL_NONE && R.na == 0, "Reflect burst: a new burst resets, him outside = nothing");
        NetDuelMsg h;
        memset(&h, 0, sizeof h);
        du_refl_hit(&h, true, 550, 667, 6, 12);
        CHECK(h.src == DU_SRC_REFLECT && (h.flags & NDH_FINISH) && (h.flags & NDH_SPELL) && h.power == 550 && h.stat == 12, "Reflect's B = a spell finisher, src 7");
        // the Duel menu rows (idle: one friend near / far; asked; fight)
        DuMenuFriend f[2] = {{.k = 0, .name = "Riku", .pose = true, .dist = 4.0f, .dy = 0.5f}, {.k = 1, .name = "Far", .pose = true, .dist = 9.0f}};
        DuMenuRow rows[DUM_MAX];
        int n = du_menu_rows(DU_IDLE, DUG_OK, f, 2, 6.0f, rows, DUM_MAX);
        CHECK(n == 2 && streq(rows[0].text, "Ask Riku") && !rows[0].grey && rows[0].act == DUM_ASK && rows[0].k == 0 && rows[1].grey,
              "menu idle: Ask <near friend>; the far one greyed (duelnear 6 m)");
        CHECK(dum_find_ask(rows, n, 0) == 0 && dum_find_ask(rows, n, 5) < 0, "menu: the Ask row is found again by slot");
        n = du_menu_rows(DU_ASKED, DUG_OK, f, 2, 6.0f, rows, DUM_MAX);
        CHECK(n == 2 && rows[0].act == DUM_ACCEPT && rows[1].act == DUM_DECLINE, "menu asked: Accept / Decline");
        n = du_menu_rows(DU_FIGHT, DUG_OK, f, 2, 6.0f, rows, DUM_MAX);
        CHECK(n == 1 && rows[0].act == DUM_FORFEIT, "menu fight: Forfeit");
        CHECK(!dum_show(true, true, DU_IDLE, 0) && dum_show(true, true, DU_IDLE, 1) && dum_show(true, true, DU_FIGHT, 0) && !dum_show(false, true, DU_IDLE, 1),
              "menu: Duel shows with a friend in the room or our duel past idle; duelmenu 0 = never");
        CHECK(!dum_settled(1000, 1200) && dum_settled(1000, 1400) && dum_settled(0, 5), "menu: a press 400 ms after the list changed counts");
    }
    // ---- (s328 tdownspec) the downed arrow + spectate camera: the Tears glue's pure parts on the Tears net core, then LoK's
    // ds_frame fed by them (LoK's own downspec_test.c covers the core: tools/sora/hosttest/test_downspec.sh)
    {
        static NetPeerSlot keep[NET_MAX_PEERS];
        memcpy(keep, NET.slot, sizeof keep);
        bool on0 = NET.on, loop0 = g_net_loop;
        memset(NET.slot, 0, sizeof NET.slot);
        DsCand c[DS_MAX_CAND];
        NET.on = false;
        int n = ds_cands_of(c, 5000);
        bool any = false;
        for (int k = 0; k < n; k++) any |= c[k].live;
        CHECK(n == (NET_MAX_PEERS < DS_MAX_CAND ? NET_MAX_PEERS : DS_MAX_CAND) && !any, "ds_cands_of: net off = no live friend (LoK ds_cands)");
        NET.on = true;
        NetPeerSlot *a = &NET.slot[1];
        a->used = true, a->p.st = PEER_LIVE, a->p.n = 1, a->p.at[0] = 1000, snprintf(a->p.name, sizeof a->p.name, "B");
        a->p.ring[0].feet[0] = 18, a->p.ring[0].feet[1] = 100, a->p.ring[0].feet[2] = 20, a->p.ring[0].yaw = 1.5f;   // 8 m east of me
        ds_cands_of(c, 5000);
        CHECK(!c[0].live && c[1].live && fabsf(c[1].feet[0] - 18) < 1e-3f && fabsf(c[1].yaw - 1.5f) < 1e-3f, "ds_cands_of: a live friend with his feet + yaw, index = slot");
        static const uint16_t NOTLIVE[3] = {NF_DOWNED, NF_LOADING, NF_DEAD};
        for (int i = 0; i < 3; i++) {
            a->p.ring[0].flags = NOTLIVE[i];
            ds_cands_of(c, 5000);
            CHECK(!c[1].live, "ds_cands_of: a friend with flag 0x%x is not live (down too / loading / dead)", NOTLIVE[i]);
        }
        a->p.ring[0].flags = 0, a->hidden = true;
        ds_cands_of(c, 5000);
        CHECK(!c[1].live, "ds_cands_of: a friend on another map is not live");
        a->hidden = false, a->p.st = PEER_FADING;
        ds_cands_of(c, 5000);
        CHECK(!c[1].live, "ds_cands_of: a leaving (fading) friend is not live");
        a->p.st = PEER_LIVE, a->p.ring[0].feet[2] = NAN;
        ds_cands_of(c, 5000);
        CHECK(!c[1].live, "ds_cands_of: a NaN pose is not live");
        a->p.ring[0].feet[2] = 20, g_net_loop = true;
        ds_cands_of(c, 5000);
        CHECK(!c[1].live, "ds_cands_of: loopback (netloop) = nobody (LoK)");
        g_net_loop = false;
        n = ds_cands_of(c, 5000);
        // LoK's ds_frame fed the Tears way: me = g_tnet_body, the camera forward from sora_totk_camera's eye -> target
        DsCore core;
        ds_reset(&core);
        DsOut o;
        double eye[3] = {10, 102, 25}, tg[3] = {10, 101, 15};   // (the camera looks north: -z)
        DsIn in;
        memset(&in, 0, sizeof in);
        in.down = true, in.can_cam = true, in.dt = 1.0f / 30, in.me[0] = 10, in.me[1] = 100, in.me[2] = 20, in.c = c, in.n = n;
        in.fwd_ok = ds_fwd_of(1, eye, tg, &in.fx, &in.fz);
        CHECK(in.fwd_ok && fabsf(in.fx) < 1e-6f && in.fz < 0, "ds_fwd_of: eye -> target flattened (north = -z)");
        ds_frame(&core, &in, NULL, NULL, &o);
        CHECK(!o.arrow && !o.cam && !o.cam_off && o.k == -1 && o.why == DSW_KEY, "both keys 0: ds_frame does nothing (no arrow, no camera, no pick)");
        in.arrow_key = true;
        ds_frame(&core, &in, NULL, NULL, &o);
        CHECK(o.arrow && o.k == 1 && fabsf(o.ux - 1) < 1e-3f && fabsf(o.uy) < 1e-3f && !o.cam, "downarrow: the friend 8 m east, camera north -> the arrow points right (%.2f %.2f)", o.ux, o.uy);
        SoraHudQuad q[4];
        CHECK(ds_arrow_quads(q, 4, o.ux, o.uy, mm_colour(o.k), 1) == 2 && q[1].tex == 2 && q[1].x[0] > DS_AR_CX, "the arrow: 2 solid quads, the tip right of the pivot");
        int st = 0, wait = 0;
        in.spec_key = true, in.cam_state = ds_exe_state(st, core.cam, &wait);
        ds_frame(&core, &in, NULL, NULL, &o);
        CHECK(o.cam && !o.arrow && o.why == DSW_ON && fabsf(o.at[0] - 18) < 1e-3f && fabsf(o.at[1] - (100 + DS_AT_H)) < 1e-3f,
              "downspec: the camera on him (his chest), the arrow hidden");
        CHECK(fabsf(o.pos[0] - (18 - sinf(1.5f) * DS_CAM_BACK)) < 1e-3f && fabsf(o.pos[2] - (20 - cosf(1.5f) * DS_CAM_BACK)) < 1e-3f, "... behind him (his yaw 1.5)");
        CHECK(ds_rs_eat(o.cam, 2) && !ds_rs_eat(o.cam, 1) && !ds_rs_eat(false, 2), "the right stick: eaten only while our camera is on AND taken (state 2)");
        CHECK(DS_RS_EAT == (0xfull << 20) && !(DS_RS_EAT & RV_PAD_EAT), "the stick eat = the right stick's bits only (not DOWNED's own eat)");
        // the exe never takes it (TOTK_SORA_CAMSET=0 on a copy that still says can_cam, or the free camera): LOST after DS_CAM_WAIT
        st = 1;
        int lost_at = -1;
        for (int i = 1; i <= DS_CAM_WAIT + 2 && lost_at < 0; i++) {
            in.cam_state = ds_exe_state(st, core.cam, &wait);
            ds_frame(&core, &in, NULL, NULL, &o);
            if (o.why == DSW_LOST) lost_at = i;
        }
        CHECK(lost_at == DS_CAM_WAIT + 1 && o.cam_off && !o.cam, "an untaken write: LOST after %d updates, our camera off (%d)", DS_CAM_WAIT, lost_at);
        in.cam_state = ds_exe_state(0, core.cam, &wait);
        ds_frame(&core, &in, NULL, NULL, &o);
        CHECK(!o.cam && o.why == DSW_LOST && wait == 0 && o.arrow, "LOST stays for this KO (own camera; the arrow is back)");
        in.down = false;
        ds_frame(&core, &in, NULL, NULL, &o);
        in.down = true, in.cam_state = ds_exe_state(2, core.cam, &wait);
        ds_frame(&core, &in, NULL, NULL, &o);
        CHECK(o.cam && o.why == DSW_ON, "a new KO tries the camera again");
        in.cam_state = ds_exe_state(2, core.cam, &wait);
        ds_frame(&core, &in, NULL, NULL, &o);
        CHECK(o.cam && wait == 0, "taken (state 2): no LOST count");
        in.busy = true;   // (TotK's event flag / a summon Limit)
        ds_frame(&core, &in, NULL, NULL, &o);
        CHECK(!o.cam && o.cam_off && o.why == DSW_BUSY, "an event: own camera at once");
        in.busy = false;
        ds_frame(&core, &in, NULL, NULL, &o);
        in.down = false;
        ds_frame(&core, &in, NULL, NULL, &o);
        CHECK(!o.cam && o.cam_off && o.why == DSW_UP && !o.arrow, "up again: own camera the same update, no arrow");
        in.arrow_key = in.spec_key = false;
        ds_frame(&core, &in, NULL, NULL, &o);
        CHECK(!o.cam && !o.cam_off && !o.arrow && core.k == -1, "keys back to 0: nothing");
        g_net_loop = loop0, NET.on = on0;
        memcpy(NET.slot, keep, sizeof keep);
    }
    {   // ds_exe_state on its own + ds_fwd_of's refusals
        int w = 0;
        CHECK(ds_exe_state(1, false, &w) == 1 && w == 0 && ds_exe_state(0, true, &w) == 0 && w == 1 && ds_exe_state(2, true, &w) == 2 && w == 0,
              "ds_exe_state: not ours = as is; untaken counts; taken resets");
        double e[3] = {1, 2, 3}, t1[3] = {1, 5, 3}, t2[3] = {NAN, 0, 0};
        float fx = 9, fz = 9;
        CHECK(!ds_fwd_of(0, e, e, &fx, &fz) && !ds_fwd_of(1, e, t1, &fx, &fz) && !ds_fwd_of(1, e, t2, &fx, &fz) && fx == 9 && fz == 9,
              "ds_fwd_of: no camera / straight up / NaN = no forward (no arrow)");
    }
    // ---- (s336 osrand, security review J3 #8) no random bytes from the OS = no room, refused as a too-short room key is.
    // Before: one-time keys, the static key and the cookie key were made from clock bits and play went on (one log line).
    {
        static uint8_t or_nu[sizeof NU];  // (this block leaves the net state and the log as it found them)
        static char or_logkeep[sizeof g_log];
        memcpy(or_nu, &NU, sizeof NU), memcpy(or_logkeep, g_log, sizeof g_log);
        g_log[0] = 0;  // (room for this block's lines)
        bool or_on = NET.on;
        void (*or_hud)(const char *) = g_nudp_hud;
        const uint32_t or_ip = 0xc6336407u;  // (any address with no slot: nothing leaves this process)
        const uint16_t or_port = 7799;
        uint8_t or_a[NNS_DH], or_b[NNS_DH], or_hello[NET_PKT_MAX];
        int or_hn = net_pack_hello_peers(7, 1, "A", NULL, 0, or_hello, (int)sizeof or_hello);
        cfg_set("TOTK_SORA_NET_KEY", "tears-lab-key-s324");
        g_nudp_hud = NULL, NET.on = true;
        // with the OS's bytes: as before
        memset(&NU, 0, sizeof NU), g_nudp_no_os_random = false;
        nudp_random(or_a, NNS_DH), nudp_random(or_b, NNS_DH);
        CHECK(nudp_keyed() && !NU.rnd_none && NU.st.rnd_fallback == 0 && memcmp(or_a, or_b, NNS_DH) != 0 && nudp_static() && NU.sk_set,
              "osrand: with the OS's random bytes: the room key taken, two draws differ, the static key made (as before)");
        // the OS stops giving bytes while net is on: the next handshake needs a one-time key and is not started; the room key goes
        memset(&NU, 0, sizeof NU);
        CHECK(or_hn > 0 && nudp_keyed() && net_slot_at(or_ip, or_port) < 0, "osrand: a fresh copy with a room key");
        NU.now = 1000, g_nudp_no_os_random = true;
        int or_r = nudp_send(or_ip, or_port, or_hello, or_hn);
        const NudpPeer *or_e = nudp_find(or_ip, or_port);
        int or_said = 0;
        for (const char *q = g_log; (q = strstr(q, "NO RANDOM BYTES FROM THE OS (BCryptGenRandom")) != NULL; q++) or_said++;
        CHECK(or_r == -1 && or_e && !or_e->hi_on && !or_e->tx_ok, "osrand: no OS random: the handshake towards a new address is not started (before: started, with a clock-bits key)");
        CHECK(NU.rnd_none && !NU.key.set && !nudp_keyed() && !NU.key_short && !NU.sk_set && NU.st.rnd_fallback >= 1,
              "osrand: refused: the room key is gone, no static key is kept (%u draws without OS bytes)", NU.st.rnd_fallback);
        CHECK(or_said == 1 && strstr(NU.hud_pend, "No secure random numbers: multiplayer is off"), "osrand: said once in the log (%d) and on the HUD (%s)", or_said, NU.hud_pend);
        uint32_t or_nk = NU.st.nokey_tx;
        CHECK(nudp_send(or_ip, or_port, or_hello, or_hn) == -1 && NU.st.nokey_tx == or_nk + 1, "osrand: after that a packet out is refused as with no room key (counted)");
        // ... and stays refused for this run, also when the OS answers again and the key is read / typed again
        g_nudp_no_os_random = false, NU.key_read = false;
        nudp_key_line("another-long-room-key");
        CHECK(!nudp_keyed() && NU.rnd_none && strstr(g_log, "live room key refused: no random bytes from the OS"),
              "osrand: refused for the rest of the run (the env key read again, a live key line)");
        // at the start: asked before the room key is made; net off = the log only, net on says why (log + HUD once)
        g_log[0] = 0;
        memset(&NU, 0, sizeof NU), g_nudp_no_os_random = true, NET.on = false;
        CHECK(!nudp_keyed() && NU.rnd_none && !NU.key.set && !NU.key_short && !NU.hud_pend[0] &&
              strstr(g_log, "NO RANDOM BYTES FROM THE OS (BCryptGenRandom"), "osrand: at the start: refused when the room key is read, no HUD line while net is off");
        NET.on = true;
        nudp_on_log(), nudp_on_log();
        CHECK(strstr(g_log, "NO RANDOM BYTES FROM THE OS: this copy joins nobody") && !strstr(g_log, "NO ROOM KEY") &&
              strstr(NU.hud_pend, "No secure random numbers") && NU.nokey_hud, "osrand: net on says why: its own log line (not \"NO ROOM KEY\") and the HUD line");
        g_nudp_no_os_random = false, g_nudp_hud = or_hud, NET.on = or_on;
        memcpy(&NU, or_nu, sizeof NU), memcpy(g_log, or_logkeep, sizeof g_log);
    }
    printf("tnet_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
