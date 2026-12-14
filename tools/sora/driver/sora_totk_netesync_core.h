// Sora in TotK (Tears of the Keyblade), co-op stage 3c groundwork (s324 tcoop03c): the pure parts of sora_totk_netesync.h
// (no game, no net), host-tested by tnet_test.c.
//   tes_servo: the puppet move's velocity (LoK moves a puppet with setMtx; TotK has no teleport call yet, so the Cct lift
//     sora_totk_enemy_vel gets a velocity that closes the gap to the owner's position in about TES_SERVO_S).
//   tes_yaw: the yaw LoK's EsState carries, from TotK's actor rotation (row-major 3x3 at actor+0x2c0; forward = column 2).
#pragma once
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TES_SERVO_S 0.15f    // GUESS: seconds to close the gap to the owner's (interpolated) position
#define TES_VMAX 12.0f       // GUESS: m/s, a running enemy
#define TES_SNAP_VMAX 40.0f  // GUESS: m/s past LoK's ES_SNAP_M (LoK teleports there; a TotK teleport is a GAP)
#define TES_DY_MIN 0.3f      // a height gap smaller than this is left to the ground step (no vertical push)
#define TES_VY_MAX 6.0f

// v = the velocity for this update; returns the distance to the target (NaN in: 0 velocity, returns -1)
static float tes_servo(const float pos[3], const float tgt[3], int snap, float v[3]) {
    v[0] = v[1] = v[2] = 0;
    for (int i = 0; i < 3; i++)
        if (!(pos[i] == pos[i]) || !(tgt[i] == tgt[i])) return -1;
    float d[3] = {tgt[0] - pos[0], tgt[1] - pos[1], tgt[2] - pos[2]};
    float h = sqrtf(d[0] * d[0] + d[2] * d[2]), vmax = snap ? TES_SNAP_VMAX : TES_VMAX;
    float vh = h / TES_SERVO_S;
    v[0] = d[0] / TES_SERVO_S, v[2] = d[2] / TES_SERVO_S;
    if (vh > vmax) v[0] *= vmax / vh, v[2] *= vmax / vh;
    if (fabsf(d[1]) > TES_DY_MIN) v[1] = fmaxf(-TES_VY_MAX, fminf(TES_VY_MAX, d[1] / TES_SERVO_S));
    return sqrtf(h * h + d[1] * d[1]);
}
static float tes_yaw(const float rot[9]) { return atan2f(rot[2], rot[8]); }   // (m02 +0x2c8, m22 +0x2e0)

// ---- (s324 tcoop03d) the owner's action verb on the puppet (LoK puppet_apply: the owner's AS by anim_hash / anim_chg).
// A brain-verb layer holds two verb words: +0x28 (0x11c = none; a verb there wins) and +0x4c (TES_VERB_NONE + the
// verb the game's own callers set). Both travel in one anim_hash word: +0x28 low 16 bits, +0x4c high 16 bits (verbs are
// < 0x11c, 284 names). 0 = the owner has no such layer (nothing is started on the puppet).
#define TES_VERB_NONE 0x11cu
static uint32_t tes_pack(uint32_t v28, uint32_t v4c) { return (v28 & 0xffffu) | (v4c & 0xffffu) << 16; }
static int tes_unpack(uint32_t h, uint32_t *v28, uint32_t *v4c) {
    *v28 = h & 0xffffu, *v4c = h >> 16;
    return h != 0 && *v28 <= TES_VERB_NONE && *v4c <= TES_VERB_NONE;   // (garbage from a torn read: never sent to the exe)
}
// the owner restarted its verb: the layer's frames-in-verb counter (+0x60, measured s324 vprobe: 1 at the start, +1
// per frame) went down (GUESS: a drop of more than half a frame is a new start, not float noise)
static int tes_restarted(float prev_t, float t) { return prev_t == prev_t && t == t && t < prev_t - 0.5f; }
// should the puppet start the owner's verb now? (hash, chg) = the owner's, (ah, ac) = what we last started (ah
// 0xffffffff = nothing yet). *again = it is the same verb started once more (the owner restarted it).
static int tes_verb_due(uint32_t ah, uint8_t ac, uint32_t h, uint8_t c, int *again) {
    uint32_t a, b;
    *again = 0;
    if (!tes_unpack(h, &a, &b)) return 0;
    if (h != ah) return 1;
    if (c != ac) return *again = 1, 1;
    return 0;
}

// ---- (s325 tcoop03e, main session s325) esync's compiled default in the TEARS co-op build: ON (LoK's own
// sora_net_esync.h keeps g_net_esync = 0). tes_init sets it before tnet_set_keys reads TOTK_SORA_NET_SET, so
// TOTK_SORA_NET_SET=esync=0 still turns it off. The exe side also needs the soraai patch set (TOTK_SORA_AI; s325 tcoop06: on by
// default in a start with TOTK_SORA_NET=1, runtime/patches.c); without it LoK logs "no linkpos_esync_* exports: enemy sync is
// OFF" and nothing else happens.
#define TES_ESYNC_DEFAULT 1
// (s325 tcoop03f) TOTK_SORA_NET_ESNOREACT's compiled default (sora_totk_netesync.h tes_init): 1 = a puppet plays no hit
// reaction of its own (LoK brain off; the exe's sora_totk_ai_noreact). s327: 1 after the main session's two-copy lab m1 PASS
// (B refused 11 own reactions, let through 0, owner's hit verbs 11, EDMG kill + 0x9f, 0 Exception; sb/s327/coop/m1_*.log).
#define TES_NOREACT_DEFAULT 1
// (s327 flinchclass) TOTK_SORA_NET_ESNOELEM's compiled default (sora_totk_netesync.h tes_init): 1 = a puppet plays no
// ELEMENTAL reaction of its own (0xa7 Combust / 0xa8 Frozen / 0xa9 Paralyze: the exe's sora_totk_ai_noelem) and a Sora
// Blizzard / Thunder on a puppet asks no TotK freeze / shock there (sora_totk_magicelem.h, LoK sora_mgelem.h mgelem_puppet_).
// 0 = today's calls exactly.
#define TES_NOELEM_DEFAULT 1   // (s328: ON after 5b F4 PASS: puppet freeze verbs 14 key off (F3) -> 0 key on, 0 Exception)
// the esync value after a TOTK_SORA_NET_SET string (the same token rules as sora_totk_net.h tnet_set_keys: comma list,
// "key=v" with atoi, a bare "key" = 1, the last one wins), starting from TES_ESYNC_DEFAULT
static int tes_esync_start(const char *set) {
    int on = TES_ESYNC_DEFAULT;
    for (const char *p = set; p && *p;) {
        const char *end = strchr(p, ',');
        size_t n = end ? (size_t)(end - p) : strlen(p);
        if (n >= 5 && !strncmp(p, "esync", 5) && (n == 5 || p[5] == '=')) on = n == 5 ? 1 : atoi(p + 6) != 0;
        p = end ? end + 1 : p + n;
    }
    return on;
}

// ---- (s325 tcoop03e) did the asked verb start? LoK marks the owner's AS applied only once it started (sw-a41
// linkpos_esync_block.inc puppet_apply: esx_pup_done right after as_start; a start that could not run keeps `need`
// and is tried again next update). Tears only QUEUES the verb (sora_totk_ai_verb); the exe runs ExecuteActionVerb
// (main+0x50ad74) at the puppet's next AI calc, and that returns 3 = nothing done when the layer's +0x7c bit 1 is set:
// a verb already ran on that layer since the per-actor calc cleared the bit (main+0x41c0a0, all five layers, before the
// AI calc). So the driver reads the puppet's layer back: the asked verb there = started; else it may ask again (the same
// verb, not "again"), at most TES_VERB_TRIES times, and gives up once the owner moved on (its new verb is asked anyway).
// s325 lab L1 measured the two kinds of refusal: (1) the owner's InterruptMediumHit (0x98) while this copy's own
// InterruptSmallHit (0x97, its reaction to the shared hit applied here) holds the layer; (2) a far Keese whose layer
// holds ModelOnlyLOD (0x11a). All 16 asks again (3 updates apart) were refused too: the layer stays busy for the whole
// reaction / LOD. So TES_VERB_TRIES is 0: read back + count + one log line only.
// A restart ("again") of the verb already there cannot be read back: not checked.
#define TES_VERB_WAIT 3      // GUESS: updates to wait for the readback (the exe runs it at the puppet's next AI calc)
#define TES_VERB_TRIES 0     // (s325 L1: asking again never helped; > 0 = ask again that often)
enum { TES_VC_NONE, TES_VC_OK, TES_VC_WAIT, TES_VC_RETRY, TES_VC_LOST };
static uint32_t tes_eff(uint32_t h) { return (h & 0xffffu) != TES_VERB_NONE ? (h & 0xffffu) : h >> 16; }   // (the verb that plays)
// want = the packed verb asked (0 = nothing to check), now = the puppet's layer as read now (0 = unreadable), owner = the
// owner's packed verb now; *wait / *tries = the row's counters (updated here). Returns a TES_VC_*.
static int tes_verb_check(uint32_t want, uint32_t now, uint32_t owner, uint8_t *wait, uint8_t *tries) {
    if (!want) return TES_VC_NONE;
    if (now && tes_eff(now) == tes_eff(want)) return TES_VC_OK;
    if (++*wait < TES_VERB_WAIT) return TES_VC_WAIT;
    *wait = 0;
    if (owner != want || *tries >= TES_VERB_TRIES) return TES_VC_LOST;
    ++*tries;
    return TES_VC_RETRY;
}

// ---- (s324 tcoop03d) the puppet at rest: an enemy whose Cct velocity is replaced lands no attack (s324 probe p5: the
// owner's BasicAttack started on a lifted puppet 2.2 m from Link never hit; the same verb without the lift hit twice,
// life 12 -> 10 -> 8). So once the puppet stands on its owner's spot the velocity goes back to the game's own step (its
// animation's own motion) and only the facing is kept; it moves again when the gap opens. GUESS: the two distances.
#define TES_REST_M 0.35f     // closer than this: rest
#define TES_MOVE_M 0.8f      // farther than this: the servo again (between the two: as before)
static int tes_rest(int was, float gap, int snap) {
    if (snap || !(gap == gap) || gap > TES_MOVE_M) return 0;
    if (gap < TES_REST_M) return 1;
    return was;
}

// ---- (s326 handover) LoK's ownhyst ATTACK rule (sora_net_eshyst.h): the owner's sample says "mid-attack" with NESF_SENSOR
// (bit 0 of EsState.flags). LoK's exe sets it while an attack sensor is on; TotK's attack sensors ride the verb (tcoop03d p4),
// so Tears sets it while the owner's verb is an attack verb (only with `ownhyst` on: off = the flags as before). The verb
// numbers are TotK 1.4.3's own table (sb/s318/totk/ghidra/verbs143.txt, main+0x36370b8: VERIFIED names); that an attack verb
// = "mid-attack" for the hand-over is a GUESS.
static int tes_attack_verb(uint32_t v) {
    return (v >= 0x81 && v <= 0x96) || v == 0xb9 || v == 0xc3 || v == 0xcc || v == 0xfa || v == 0xfb || v == 0x103 || v == 0x116;
}
// a packed layer word (tes_pack) whose playing verb (+0x28 unless it is TES_VERB_NONE, else +0x4c) is an attack
static int tes_attack_packed(uint32_t h) {
    uint32_t a, b;
    if (!tes_unpack(h, &a, &b)) return 0;
    return tes_attack_verb(a != TES_VERB_NONE ? a : b);
}
// ---- (s326 handover) LoK's netsmooth no_extrap hook: puppets that fly, hop or roll are never extrapolated (held at the
// owner's newest sample instead). GUESS by actor name prefix (TOTK_HOOKS_MAP: Enemy_Keese seen; Enemy_Drake = Gleeok and
// Enemy_Golem_Little = Pebblit from RECON2 / the driver's tables; the others GUESS from the names the driver uses).
static int tes_no_extrap_name(const char *n) {
    static const char *const P[] = {"Enemy_Keese", "Enemy_AirOctarock", "Enemy_Drake", "Enemy_Golem_Little", "Enemy_Chuchu", "Enemy_Octarock", "Enemy_Wizzrobe"};
    if (!n) return 0;
    for (unsigned i = 0; i < sizeof P / sizeof P[0]; i++)
        if (!strncmp(n, P[i], strlen(P[i]))) return 1;
    return 0;
}
// ---- (s325 tcoop03f) the 1 s line's part for TOTK_SORA_NET_ESNOREACT=1 (sora_totk_ai_noreact's counters: own hit
// reactions refused on puppets, let through (dying / life unread), the owner's hit verbs seen on puppets); "" when off
static const char *tes_noreact_txt(int on, const unsigned nr[3]) {
    static char b[128];
    if (!on || !nr) return "";
    snprintf(b, sizeof b, "; own hit reactions refused %u (let through %u, owner's hit verbs %u)", nr[0], nr[1], nr[2]);
    return b;
}
// (s327 flinchclass) the same for TOTK_SORA_NET_ESNOELEM=1 (sora_totk_ai_noelem's counters); "" when off
static const char *tes_noelem_txt(int on, const unsigned ne[3]) {
    static char b[128];
    if (!on || !ne) return "";
    snprintf(b, sizeof b, "; own elemental reactions refused %u (let through %u, owner's elemental verbs %u)", ne[0], ne[1], ne[2]);
    return b;
}

// ---- (s336 esguard, security review J3 #1) a friend's game moves a puppet to any point and starts any verb on it (tes_puppet),
// and a claim in one of his samples always makes the enemy his (LoK es_on_recv). LoK's near check (es_near_ok) measures from
// the feet the SENDER reports for himself, so a changed copy passes it from anywhere and can walk every enemy onto our player
// and start its attacks there (the owner's attack hits the local player: sora_totk_netesync.h's top, p4). The one distance this
// game knows for sure is its own: where IT has the enemy and where ITS player stands. So a puppet closer than TES_GUARD_IN_M
// to our own player (alive, not DOWNED: a downed player takes no hit) runs its OWN brain here: no brain off, no move, no
// facing, no owner's verb. It is a puppet again once it is farther than TES_GUARD_OUT_M (two distances, as tes_rest: no flip
// at the edge). Inside that circle the enemy fights by the game's own AI, as with esync off; everywhere else it still follows
// its owner. GUESS: the two distances (6 m = past a spear's reach plus one update of the servo at TES_SNAP_VMAX, 40 m/s / 30 =
// 1.3 m; an arrow shot from farther away is NOT covered). TOTK_SORA_NET_ESGUARD=0 = off (the puppets exactly as before).
#define TES_GUARD_DEFAULT 1
#define TES_GUARD_IN_M 6.0f
#define TES_GUARD_OUT_M 8.0f
// was = held at the last look; pos = the enemy where THIS game has it; me = our player's feet; on = the key is on and our
// player can be hit. 1 = held (its own brain). A position that is not a number = not held (the puppet as before).
static int tes_guard(int was, const float pos[3], const float me[3], int on) {
    float d[3] = {pos[0] - me[0], pos[1] - me[1], pos[2] - me[2]};
    float m = sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
    if (!on || !(m == m)) return 0;
    if (m < TES_GUARD_IN_M) return 1;
    if (m > TES_GUARD_OUT_M) return 0;
    return was;
}
// (s336 esleak, review336j "old": since s324 the 48 rows of sora_totk_netesync.h TES.r were made per enemy id and never freed:
// after 48 different enemies in one run tes_row found no row, and enemy 49 on was never a puppet / never sent its verbs, with no
// count and no line.) A row is freed once its enemy is not loaded here (te_row_by_hid: not seen for TE_SEEN frames), or is
// dead and not a puppet here, for TES_FREE_MISS looks in a row (tes_tick, every update with the world up). A puppet's brain-off
// lapses in the exe by itself when its actor goes (the exe's "lapsed" count); LoK tells brain(0) again if it loads again, and
// that makes a new row. GUESS: 90 looks (~3 s at 30 updates a second): a short TE_SEEN gap (a hitch) must not free a row.
#define TES_FREE_MISS 90
// one row at one look: here = its enemy is loaded here, dead = its life reads 0 here, off = it is a puppet here (brain off).
// *miss = the row's own count. 1 = free it now. A loaded living enemy, or a loaded dying puppet (tes_tick gives its brain back
// first), keeps its row.
static int tes_row_free_due(int here, int dead, int off, unsigned short *miss) {
    if (here && (!dead || off)) { *miss = 0; return 0; }
    if (*miss < 0xffff) ++*miss;
    return *miss >= TES_FREE_MISS;
}
// the 1 s line's part for the row table (freed / refused because full); "" while both are 0 (the line as before)
static const char *tes_rows_txt(int used, unsigned freed, unsigned full) {
    static char b[96];
    if (!freed && !full) return "";
    snprintf(b, sizeof b, "; rows %d of 48 (freed %u, none free %u)", used, freed, full);
    return b;
}
// the 1 s line's part for the guard (holds started, brain-off asks refused, puppet frames not applied); "" when the key is off
static const char *tes_guard_txt(int on, const unsigned g[3]) {
    static char b[128];
    if (!on || !g) return "";
    snprintf(b, sizeof b, "; next to you on their own brain %u (brain-off refused %u, puppet frames skipped %u)", g[0], g[1], g[2]);
    return b;
}
