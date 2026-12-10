// Sora in TotK (Tears of the Keyblade), co-op STAGE 4 part 2 (s325 tcoop05a, plan row J2, slice (a)): the pure Tears parts of
// the duel port (tools/sora/driver/sora_totk_netduel.h), host-tested by tnet_test.c. LoK's own pure duel rules are
// runtime/sora_duel_core.h (through -I, unchanged, already in the co-op core through sora_net_duel.h).
//   - the timed TEST AIDS: Tears has no live file, so LoK's lab lines "duel ask <slot>" / "duel accept" / "duel decline" /
//     "duel end" / "duel diag" are given at start as TOTK_SORA_NET_DUELAT=<world s>:<line>[;<world s>:<line>...]
//     (e.g. "12:ask 1;40:diag"). Each fires once, at the first world update at or after its second; "ask" and "accept" wait
//     there (up to TDU_AID_WAIT_S more) until they can go (a live friend drawn in that slot / an ASK came in), then fire
//     anyway (the refusal is LoK's own log line).
//   - the enemy scan's flat pick around a point (LoK du_scan: Link's list, then the nearest live one to the ring centre / us).
//   - (s325 tcoop05b, slice (b): the hits) a HIT's "from" (tdu_hit_from: LoK du_hit_out's swing start / body), the live
//     Thunder object behind magic.h's g_mg_aim (tdu_thunder_is) and LoK du_thunder_aim's range + ahead test (tdu_aim_ok).
#pragma once
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define TDU_AID_MAX 8
#define TDU_AID_WAIT_S 60.0
enum { TDA_NONE = 0, TDA_ASK, TDA_ACCEPT, TDA_DECLINE, TDA_END, TDA_DIAG, TDA_N };
static const char *const TDA_NAME[TDA_N] = {"?", "ask", "accept", "decline", "end", "diag"};
typedef struct { double at; int op, arg; bool done; } TduAid;

// "<s>:<line>;..." -> the aids (sorted as given); returns how many were read (bad entries are skipped)
static inline int tdu_aid_parse(const char *s, TduAid *out, int max) {
    int n = 0;
    while (s && *s && n < max) {
        char *end = NULL;
        double at = strtod(s, &end);
        const char *semi = strchr(s, ';');
        size_t len = semi ? (size_t)(semi - s) : strlen(s);
        if (end && end != s && *end == ':' && (size_t)(end - s) < len && at >= 0) {
            const char *v = end + 1;
            while (*v == ' ') v++;
            size_t vl = len - (size_t)(v - s);
            TduAid a = {at, TDA_NONE, 0, false};
            if (vl >= 3 && !strncmp(v, "ask", 3)) a.op = TDA_ASK, a.arg = vl > 3 ? atoi(v + 3) : 1;
            else if (vl == 6 && !strncmp(v, "accept", 6)) a.op = TDA_ACCEPT;
            else if (vl == 7 && !strncmp(v, "decline", 7)) a.op = TDA_DECLINE;
            else if (vl == 3 && !strncmp(v, "end", 3)) a.op = TDA_END;
            else if (vl == 4 && !strncmp(v, "diag", 4)) a.op = TDA_DIAG;
            if (a.op == TDA_ASK && a.arg < 0) a.op = TDA_NONE;
            if (a.op) out[n++] = a;
        }
        s = semi ? semi + 1 : NULL;
    }
    return n;
}
// one aid now: 0 = not yet / done, 1 = fire, 2 = it waited TDU_AID_WAIT_S and fires anyway. ready = it can go now (ask: a
// friend in the slot drawn here; accept: an ASK came in; the others: always)
static inline int tdu_aid_due(const TduAid *a, double t, bool ready) {
    if (a->done || a->op == TDA_NONE || t < a->at) return 0;
    if (ready) return 1;
    return t >= a->at + TDU_AID_WAIT_S ? 2 : 0;
}
// ---- (s325 tcoop05b) slice (b), the hits: the Tears-only pure parts (LoK's own rules: du_dmg / du_block_why / du_seen_add ...)
#define TDU_KH_DIFF 1            // KH2's difficulty in du_dmg: Standard (Tears has Standard only, as sora_totk_heartless.h HL_DIFF_TAKEN)
#define TDU_THUNDER_AHEAD_M 3.0f // magic.h's Thunder with no target: 300 cm ahead of the cast (KH2), TotK metres
// a HIT's "from" (LoK du_hit_out): the caster's body; a blade hit (src 0) with a swing start known: that start's x / z (LoK s285:
// the lunge ends at / past the victim's centre, so where the swing STARTED says which side it came from; the height stays)
static inline void tdu_hit_from(int src, bool swing_set, const float swing_from[3], const float body[3], float out[3]) {
    out[0] = body[0], out[1] = body[1], out[2] = body[2];
    if (src == 0 && swing_set) out[0] = swing_from[0], out[2] = swing_from[2];
}
// Tears' magic.h hands its aim hook (target, at) only: the Thunder object it came from is the live one whose no-target aim
// (pos + dir x 3 m, its own height) is at (eps: the same float sums, 1 mm)
static inline bool tdu_thunder_is(const float pos[3], const float dir[2], const float at[3]) {
    return fabsf(pos[0] + dir[0] * TDU_THUNDER_AHEAD_M - at[0]) < 1e-3f && fabsf(pos[2] + dir[1] * TDU_THUNDER_AHEAD_M - at[2]) < 1e-3f &&
           fabsf(pos[1] - at[1]) < 1e-3f;
}
// LoK du_thunder_aim's rule: the opponent within KH2's LockOnRange flat (range_m) and not behind the cast's direction
static inline bool tdu_aim_ok(const float pos[3], const float dir[2], const float e[3], float range_m) {
    float dx = e[0] - pos[0], dz = e[2] - pos[2];
    return dx * dx + dz * dz <= range_m * range_m && dx * dir[0] + dz * dir[1] >= 0;
}

// the nearest flat distance from at among n positions whose life > 0 and whose flag is set (an Enemy_* / a horse name:
// the caller tests the name); max_m < 0 = any. -1 = none
static inline float tdu_flat_pick(const float (*pos)[3], const int32_t *life, const bool *pick, int n, const float at[3], float max_m) {
    float best = -1;
    for (int i = 0; i < n; i++) {
        if (!pick[i] || (life && life[i] <= 0)) continue;
        float d = hypotf(pos[i][0] - at[0], pos[i][2] - at[2]);
        if (!isfinite(d) || (max_m >= 0 && d > max_m)) continue;
        if (best < 0 || d < best) best = d;
    }
    return best;
}

// ---- (s334 trcfix, review334b F1 = LoK s311 duelprompt / s312 duelatt) TotK's own A action keeps Triangle. LoK reads BotW's
// chosen Action list (sora_duel_att.h); the Tears read = TotK's action prompt screen DoCommand_00 ("A Open / Talk / Pick up ...",
// docs/controls.md) open in the screen manager (exe sora_totk_screens: the names of the screens whose state byte is 2).
// VERIFIED / GUESS: see the report (S334_HELPER_TRCFIX.md) and the lab lines "[duel] TotK's own A prompt".
// duelatt 1 (LoK's default since s312) = the "Duel" / "Accept Duel" prompts yield while it is up; 0 = they never do (s333 Tears).
#ifndef TDU_ATT_DEFAULT
#define TDU_ATT_DEFAULT 1
#endif
#define TDU_ATT_SCREEN "DoCommand_"   // (any _NN: matched by prefix, as sora_world_screens.h's deny list)
#define TDU_ATT_HOLD_MS 300           // LoK DU_ATT_HOLD_MS: a seen prompt holds the yield this long (GUESS value, LoK's)
// screens = sora_totk_screens' text (names, space separated) -> TotK's action prompt screen is open
static inline bool tdu_att_open(const char *screens) {
    const size_t n = sizeof TDU_ATT_SCREEN - 1;
    for (const char *p = screens; p && *p;) {
        while (*p == ' ') p++;
        if (!strncmp(p, TDU_ATT_SCREEN, n)) return true;
        while (*p && *p != ' ') p++;
    }
    return false;
}
// LoK du_att_hold / du_att_yield: up = the prompt is open now; *seen_at = when it was last seen (0 = never). on 0 = false and
// nothing kept (exactly the s333 prompts). -> true = the duel prompt yields now
static inline bool tdu_att_yield(int on, bool up, uint64_t now, uint64_t *seen_at) {
    if (!on) return false;
    if (up) *seen_at = now ? now : 1;
    return *seen_at && now >= *seen_at && now - *seen_at < TDU_ATT_HOLD_MS;
}
