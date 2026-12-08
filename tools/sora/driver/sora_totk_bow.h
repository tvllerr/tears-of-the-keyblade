// Sora in TotK (Tears of the Keyblade), s323 bow (gap audit S322_HELPER_GAPAUDIT.md rows F5 + F6 + F7): Legend of Kairi's bow
// mode, its torch, its Triangle jumps and its weapon throw, ported from Sora in BotW (D:/SoraBotW/src/sw-a41 runtime/sora.c
// :684-733 the keys, :8253-8364 bowmimic / wthrow / the gear show, :5140 + :5160 the hand delta + the torch in Link's hand,
// :2478-2484 the pad rules). Included once by sora_totk.c after sora_totk_mimic.h + sora_totk_gear.h. Game thread only.
//
// LoK's rules, kept:
//   bow mode (LoK bowmimic): while ZR is held (and BW_TAIL 0.7 s after it: the shot + putting the bow away, LoK GUESS) Link
//     has the frame (LoK st = LINK_OTHER): Sora takes Link's pose (sora_totk_mimic.h, class "other"), no swing, Y / the stick /
//     X are Link's (combo.h verb_busy), the KH2 movement lets go (move.h "Link busy"). Starts only on the ground or in the air
//     (LoK LINK_GROUND / LINK_AIR: here a verb of no mimic class, or TotK's own bow verbs); never while swimming (ends it),
//     dead, loading, in a menu; ZR eaten by the lock-on (target.h, only with TOTK_SORA_FLICK=0) does not count (LoK g_eat_zr).
//   bowshow 2 (LoK s251): Link's bow (his EquipmentUser slot whose actor is Weapon_Bow_*) + the nocked arrow (the actor named
//     *Arrow* nearest his left wrist, within BW_ARROW_NEAR; TotK draws NormalArrow while aiming and it takes Link's hidden
//     switch, VERIFIED s323 r2: v0 i1) drawn in Sora's LEFT hand: the game's
//     own place moved by (Sora's left palm, bone 86 - Link's left wrist), through the attach bridge (runtime/sora_attach.h slot
//     BW_SLOT_BOW, SORA_ATTACH_SHOW | SORA_ATTACH_POS: bone 86 + the game's place - Link's Wrist_L). 1 = where TotK holds it
//     (SHOW | KEEP), 0 = hidden. LoK's cap: a delta over 0.6 m on an axis (bad bones) = TotK's own place that update.
//   bowtorch + btvis (LoK s288): in the bow mode, Link's Torch (Weapon_Sword_043, TotK keeps BotW's name: the installer's gear
//     table) within 0.3 m of his right weapon bone (Weapon_R; Wrist_R when TotK has none) = in his hand: the torch is drawn on
//     Sora's grip (game place + grip - Link's bone), the bow is not (on his back). A miss keeps the answer BW_BT_MISS updates
//     (LoK's flicker fix). btvis: Tears' SHOW slot already clears the hidden-switch inheritance of that actor (runtime
//     sora_host_win.c gear_inherit), so there is no separate key: whether TotK draws its fire = a hand check.
//   bowjump / btjump (LoK s288): in the bow mode Triangle = Link's jump, unless R is held. With Tears' KH2 layout Triangle is
//     Switch A (TotK's talk / pick up): A is kept from TotK for the whole mode (sora_input.h RULE) and X (TotK's jump) is
//     injected while Triangle is held. Layout off: Triangle is TotK's X already (nothing to do). Cross is X anyway.
//   wthrow (LoK s261 / s262): R held + Triangle held (TOTK_SORA_WTHROW_TRI=0: R alone) while Sora stands free on the ground
//     with Link's TotK weapon in his hand (sora_totk_gear.h GH.hand) = throw mode: Link has the frame, Sora copies his pose,
//     R reaches TotK (injected: the combo / kbthrow keep R from Link while Sora could swing), Triangle is nothing to TotK.
//     Hold as long as you like; R let go = TotK throws. Ends: the throw seen (TotK's verb BW_THROW_VERB, or the weapon left
//     Link's EquipmentUser) + 0.15 s, or TOTK_SORA_WTHROW_TAIL tenths of a second with no throw (LoK GUESS 0.5 s); at once on
//     death / a load / swimming / the bow taking over. While held the weapon is drawn on Sora's grip (wthrowfit: the game's
//     place + Sora's grip - Link's Weapon_R); after the throw the flying weapon stays drawn where TotK has it (wthrowshow)
//     until it is in Link's gear again, gone, or a load.
//   carry (LoK sora_carry.h, F7): nothing new here. Tears' mimic already makes TotK's carry verbs 42-46 (PreLift, Lift, Carry,
//     PutCarriedObject, Throw) Link's frame (class "other"), the party core hides Donald + Goofy whenever the mimic is not
//     none / down (party.h party_update "driven"), combo.h verb_busy gives Y back to Link and starts no swing in those verbs
//     (LoK's S.fresh: the throw / put-down press is no attack), and gear_hand takes the weapon out of Sora's hand (LoK
//     wpn_tick drawn = false). GUESS: TotK's carry runs on those verbs (names only, never seen live).
// NOT ported (no LoK answer, questions in recon/s323/S323_HELPER_BOW.md): aiming while TotK's skydive runs (dive verbs keep the
// dive mimic / Sora's fall), Fuse arrows / the arrow's own fused material, the hand fit (LoK wthrowfit's palm frames + closed
// fingers: Tears' mimic has no hand pose yet), Roxas / Mickey bodies. (s324 fixups) While Mickey is out (MK.body = LoK IN_MICKEY)
// no weapon throw starts (LoK :8288); the bow mode does (LoK bowmimic: Mickey takes Link's bow pose).
//
// Settings (sora_totk_cfg: env, else totk.ini without TOTK_): TOTK_SORA_BOWMIMIC (default BOW_DEFAULT), TOTK_SORA_BOWSHOW
// 0 / 1 / 2 (2), TOTK_SORA_BOWTORCH (BOW_DEFAULT), TOTK_SORA_BOWJUMP (BOW_DEFAULT), TOTK_SORA_BTJUMP (BOW_DEFAULT),
// TOTK_SORA_WTHROW (BOW_DEFAULT), TOTK_SORA_WTHROW_TRI (1), TOTK_SORA_WTHROW_TAIL (5 = 0.5 s), TOTK_SORA_WTHROW_FIT (1),
// TOTK_SORA_WTHROW_SHOW (1), TOTK_SORA_BT_DIST <cm> (30). Keys off = exactly the driver before s323 (no read, no block, no
// inject, no attach). Logs "[bow] ...", "[bowtorch] ...", "[throw] ...".
// TEST AIDS (never for players): TOTK_SORA_BOW_LOG=1 (Link's 5 AS slot verbs, his gear slots, arrow actors near him while ZR /
// R is held), TOTK_SORA_BOW_TEST_EQUIP=<world s>:<bow pouch index> (TotK's own pouch equip of a bow, sora_totk_pouch_equip
// type 1: a test save with bows but none equipped). Host test: tools/sora/driver/bow_test.c (BW_HOST).
#pragma once
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef BOW_DEFAULT
#define BOW_DEFAULT 1   // the keys' compiled default (LoK: all 1); flipped ON after the s323 live PASS (r2 / f1 / t1 / t2 / tt)
#endif
#define BW_TAIL 0.7          // LoK BOW_TAIL (s)
#define BW_BT_MISS 20        // LoK BT_MISS (here player updates)
#define BW_DELTA_CAP 0.6f    // LoK's cap on the hand delta (m per axis)
#define BW_THROW_VERB 47     // TotK verb ThrowWeapon (main+0x36370b8). VERIFIED s323 t1-t3: R held = action-state slot 1 goes
                             // 57 Drawn -> 47 for the wind-up (slot 0 stays 40 Wait); R let go = slot 0 47 for ~0.9 s (the throw)
#define BW_PAD_A (1ull << 0)
#define BW_PAD_X (1ull << 2)
#define BW_PAD_R (1ull << 7)
#define BW_PAD_ZR (1ull << 9)
#define BW_SORA_LPALM 86     // LoK RAG_KB2_PARENT / the bow's bone: Sora's left palm
#define BW_SLOT_BOW 3        // attach slots (sora_attach.h): 0 = gear's weapon, 1 = padhip, 2 = the torch / thrown weapon, 3 = bow,
#define BW_SLOT_HAND 2       // 4 = the nocked arrow
#define BW_SLOT_ARROW 4
#define BW_ARROW_NEAR 0.8f   // m: the arrow actor nearest Link's left wrist within this = the nocked one (GUESS; the quiver's is ~0.7 m off his feet)

// ================================================================== the pure part (host test: bow_test.c)
// LoK bowmimic's latch: zr held (allowed to start, or already on) = on until now + tail; off at the tail's end or at once
// (off_now: swimming, death, a load, the key off). Returns 1 on, 2 off, 0 no change.
typedef struct { double until; } BwLatch;
static int bw_latch_step(BwLatch *b, bool zr, bool can_start, bool off_now, double now, double tail) {
    if (off_now) {
        if (b->until == 0) return 0;
        b->until = 0;
        return 2;
    }
    if (zr && (can_start || b->until != 0)) {
        bool was = b->until != 0;
        b->until = now + tail;
        return was ? 0 : 1;
    }
    if (b->until != 0 && now >= b->until) {
        b->until = 0;
        return 2;
    }
    return 0;
}

// LoK wthrow's state machine (sora.c :8280): until 0 = off; rel_at = R let go then; saw = the throw came after the release
typedef struct { double until, t0, rel_at; bool saw; } ThrSm;
typedef struct {
    bool key, r, tri, need_tri, can_start, menu, seen;
    const char *off_why;   // a reason to end at once (death, load, swimming, the bow took over), NULL none
    double now, tail;      // world s; the no-throw tail (s)
} ThrIn;
enum { THR_NONE, THR_ON, THR_REL, THR_SAW, THR_OFF };
static int thr_step(ThrSm *m, const ThrIn *in, const char **why) {
    *why = NULL;
    if (m->until == 0) {
        if (in->key && in->r && (in->tri || !in->need_tri) && !in->menu && in->can_start) {
            m->until = in->now + in->tail, m->t0 = in->now, m->rel_at = 0, m->saw = false;
            return THR_ON;
        }
        return THR_NONE;
    }
    const char *w = !in->key ? "wthrow 0" : in->off_why;
    int ev = THR_NONE;
    if (!w && !in->menu) {
        if (in->r && m->rel_at == 0) m->until = in->now + in->tail;   // (held: ready as long as he likes)
        else {
            if (m->rel_at == 0) m->rel_at = in->now, ev = THR_REL;
            if (in->seen) {
                if (!m->saw) m->saw = true, ev = THR_SAW;
                m->until = in->now + 0.15;   // (LoK: a short bridge after Link's throw)
            } else if (in->now >= m->until) w = m->saw ? "thrown" : "no throw seen (put away)";
        }
    } else if (!w) m->until = in->now + in->tail;   // (a menu over it: the clock waits)
    if (w) {
        m->until = 0;
        *why = w;
        return THR_OFF;
    }
    return ev;
}

// LoK pad_tap btjump / bowjump: in the bow mode Triangle = TotK's jump unless R is held. tri = Triangle's Switch bit (A with
// Tears' layout); layout off = nothing (Triangle is TotK's X already). *block = kept from TotK, *inject = given to TotK.
static void bw_jump_masks(bool on, bool jump, bool layout, uint64_t held, uint64_t tri, uint64_t *block, uint64_t *inject) {
    *block = *inject = 0;
    if (!on || !jump || !layout || (held & BW_PAD_R)) return;
    *block = tri;
    if (held & tri) *inject = BW_PAD_X;
}

// The attach offset (sora_attach.h SORA_ATTACH_POS, off[5..7] in Sora's facing frame: +x his left, y up, z forward) that puts
// the model at (TotK's place - Link's bone) from Sora's bone: LoK's g_bow_delta / g_thr_delta route (the model drawn where the
// game has it, moved by Sora's bone - Link's). false = a delta over BW_DELTA_CAP on an axis (LoK: bad bones, not used).
static bool bw_pos_off(const float game[3], const float lbone[3], float face, float off[8]) {
    float d[3] = {game[0] - lbone[0], game[1] - lbone[1], game[2] - lbone[2]}, s = sinf(face), c = cosf(face);
    memset(off, 0, sizeof(float) * 8);
    off[4] = 1;
    if (!(fabsf(d[0]) < BW_DELTA_CAP && fabsf(d[1]) < BW_DELTA_CAP && fabsf(d[2]) < BW_DELTA_CAP)) return false;
    off[5] = c * d[0] - s * d[2], off[6] = d[1], off[7] = s * d[0] + c * d[2];   // (the inverse of sora_attach_win.c's turn)
    return true;
}

// LoK's torch-in-hand rule with its flicker fix: a seen distance decides, a miss keeps the last answer BW_BT_MISS times
static bool bw_torch_step(bool was, int *miss, bool mode, bool have, float dist, float lim) {
    if (!mode) { *miss = 0; return false; }
    if (have) { *miss = 0; return dist < lim; }
    return ++*miss > BW_BT_MISS ? false : was;
}

#ifndef BW_HOST
// ================================================================== the game side
typedef int (*BwAttachFn)(int, uint64_t, uint32_t, int, const float *, int);
typedef int (*BwGearFn)(int, uint64_t *, uint32_t *, char *, int);
static struct {
    bool bound;
    BwAttachFn attach;
    void (*detach)(int);
    int (*game)(int, float *);
    BwGearFn gear;
    int (*mtx)(uint64_t, uint32_t, float *);
    int (*find)(const char *, uint64_t *, uint32_t *, char (*)[48], int);
    int (*vis)(uint64_t, uint32_t, int *, int *);
    int (*rd)(uint64_t, void *, uint32_t);
    void (*inject)(uint64_t, int);
    int (*equip)(int, int);
} BWX;
static int g_bw_mimic = BOW_DEFAULT, g_bw_show = 2, g_bw_torch = BOW_DEFAULT, g_bw_jump = BOW_DEFAULT, g_bt_jump = BOW_DEFAULT;
static int g_wthrow = BOW_DEFAULT, g_wthrow_tri = 1, g_wthrow_tail = 5, g_wthrow_fit = 1, g_wthrow_show = 1, g_bw_log;
static float g_bt_dist = 0.3f;
static double g_bw_equip_at = -1;
static int g_bw_equip_idx = -1, g_bw_equip_wpn = -1, g_bw_equip_tries;
static char g_bw_torch_name[48] = "Weapon_Sword_043";   // (TotK's Torch, the installer's gear table; TEST AID TOTK_SORA_BOWTORCH_TEST_NAME)
static struct {
    BwLatch bow;
    ThrSm thr;
    bool bow_on, thr_on, torch;   // the modes now; the torch is in Link's hand (LoK g_bt_hand)
    int torch_miss;
    uint64_t block, inject;       // this update's block / inject (bw_block_extra / the filter)
    uint64_t bow_actor, hand_actor, thr_actor, arrow_actor;   // attached now (0 none)
    uint32_t bow_id, hand_id, thr_id, arrow_id;
    bool arrow_pos;
    int arrow_scan;               // updates until the next arrow scan
    int thr_eu;                   // the thrown weapon's EquipmentUser slot at the start
    bool thr_gone;                // it left Link's gear slots (thrown)
    bool flying;                  // the thrown weapon is drawn where TotK has it (LoK g_thr_name)
    bool hand_pos, bow_pos;       // the slot is on Sora's bone now (else KEEP: the first update)
    unsigned shots, throws, jumps;
} BW;

static void bw_bind(void) {
    if (BWX.bound) return;
    BWX.bound = true;
    HMODULE exe = GetModuleHandleA(NULL);
    BWX.attach = (BwAttachFn)(void *)GetProcAddress(exe, "sora_totk_attach");
    BWX.detach = (void (*)(int))(void *)GetProcAddress(exe, "sora_totk_detach");
    BWX.game = (int (*)(int, float *))(void *)GetProcAddress(exe, "sora_totk_attach_game");
    BWX.gear = (BwGearFn)(void *)GetProcAddress(exe, "sora_totk_link_gear");
    BWX.mtx = (int (*)(uint64_t, uint32_t, float *))(void *)GetProcAddress(exe, "sora_totk_actor_mtx");
    BWX.find = (int (*)(const char *, uint64_t *, uint32_t *, char (*)[48], int))(void *)GetProcAddress(exe, "sora_totk_find_actors");
    BWX.vis = (int (*)(uint64_t, uint32_t, int *, int *))(void *)GetProcAddress(exe, "sora_totk_actor_vis");
    BWX.rd = (int (*)(uint64_t, void *, uint32_t))(void *)GetProcAddress(exe, "sora_totk_mem_read");
    BWX.inject = (void (*)(uint64_t, int))(void *)GetProcAddress(exe, "sora_totk_inject");
    BWX.equip = (int (*)(int, int))(void *)GetProcAddress(exe, "sora_totk_pouch_equip");
}
static bool bw_any(void) { return g_bw_mimic || g_wthrow; }
// Link's verb in action-state slot i (0..4; sora_totk_verb reads slot 0 only; TotK's aim verb UseBow and the throw's wind-up
// ThrowWeapon sit in slot 1, VERIFIED s323 r1 / t3): [[[actor+0x228]+0x158]+0x1f0+8i]+0x28 (+0x4c when 0x11c), checked reads; -1 = none
static int bw_as_verb(int i) {
    uint64_t actor = 0, comps = 0, asc = 0, s = 0;
    uint32_t w = 0;
    if (!BWX.rd || !sora_totk_player(NULL, &actor) || !actor || !BWX.rd(actor + 0x228, &comps, 8) || !BWX.rd(comps + 0x158, &asc, 8) ||
        !BWX.rd(asc + 0x1f0 + 8 * (uint64_t)i, &s, 8) || !s || !BWX.rd(s + 0x28, &w, 4))
        return -1;
    if (w == 0x11c && !BWX.rd(s + 0x4c, &w, 4)) return -1;
    return (int)w;
}
static uint64_t bw_tri(void) { return kh2_layout() ? BW_PAD_A : BW_PAD_X; }   // Triangle's Switch bit (sora_totk_layout.h)

static void bow_init(void) {
    const char *e;
    if ((e = sora_totk_cfg("TOTK_SORA_BOWMIMIC")) && *e) g_bw_mimic = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_BOWSHOW")) && *e) g_bw_show = atoi(e) < 0 ? 0 : atoi(e) > 2 ? 2 : atoi(e);
    if ((e = sora_totk_cfg("TOTK_SORA_BOWTORCH")) && *e) g_bw_torch = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_BOWJUMP")) && *e) g_bw_jump = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_BTJUMP")) && *e) g_bt_jump = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_WTHROW")) && *e) g_wthrow = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_WTHROW_TRI")) && *e) g_wthrow_tri = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_WTHROW_TAIL")) && *e) g_wthrow_tail = atoi(e) < 1 ? 1 : atoi(e);
    if ((e = sora_totk_cfg("TOTK_SORA_WTHROW_FIT")) && *e) g_wthrow_fit = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_WTHROW_SHOW")) && *e) g_wthrow_show = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_BT_DIST")) && *e && atof(e) > 0) g_bt_dist = (float)atof(e) / 100.0f;
    if ((e = sora_totk_cfg("TOTK_SORA_BOW_LOG")) && *e) g_bw_log = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_BOW_TEST_EQUIP")) && *e && strchr(e, ':')) {
        g_bw_equip_at = atof(e), g_bw_equip_idx = atoi(strchr(e, ':') + 1);
        if (strstr(e, ",w")) g_bw_equip_wpn = atoi(strstr(e, ",w") + 2);
    }
    if ((e = sora_totk_cfg("TOTK_SORA_BOWTORCH_TEST_NAME")) && *e) snprintf(g_bw_torch_name, sizeof g_bw_torch_name, "%s", e);
    if (!g_combo_on || g_mimic <= 0) {   // (the modes hand the frame to Link through the mimic + the combo's verb rule)
        if (bw_any()) LOG("[bow] off: needs the combo + the mimic (TOTK_SORA_COMBO / TOTK_SORA_MIMIC)");
        g_bw_mimic = g_wthrow = 0;
    }
    if (!g_bw_mimic) g_bw_torch = g_bw_jump = g_bt_jump = 0;
    if (bw_any() || g_bw_log || g_bw_equip_at >= 0) bw_bind();
    LOG("[bow] bowmimic %d (ZR held = Sora takes Link's pose, %.1f s tail), bowshow %d (%s), bowtorch %d (%.0f cm), bowjump %d, btjump %d; "
        "wthrow %d (R%s held with Link's weapon in Sora's hand = his throw, tail %.1f s, fit %d, show %d); default %d%s%s",
        g_bw_mimic, BW_TAIL, g_bw_show, g_bw_show == 2 ? "Link's bow in Sora's left hand" : g_bw_show ? "where TotK holds it" : "hidden", g_bw_torch,
        g_bt_dist * 100, g_bw_jump, g_bt_jump, g_wthrow, g_wthrow_tri ? " + Triangle" : "", g_wthrow_tail * 0.1, g_wthrow_fit, g_wthrow_show, BOW_DEFAULT,
        g_bw_log ? "; TEST AID log on" : "", g_bw_equip_at >= 0 ? "; TEST AID bow equip on" : "");
    if (bw_any() && (!BWX.attach || !BWX.gear || !BWX.inject))
        LOG("[bow] exe exports: attach %s, link_gear %s, inject %s (missing = no bow / weapon drawn, no throw press: NEEDS EXE RELINK)",
            BWX.attach ? "ok" : "MISSING", BWX.gear ? "ok" : "MISSING", BWX.inject ? "ok" : "MISSING");
}

// Link's bone (by TotK name, world) from the mimic's last read (sora_totk_mimic.h g_mlb, read this update when the mimic ran)
static bool bw_link_bone(const char *name, const char *alt, float out[3]) {
    int n = g_mjn;
    int b = sora_totk_link_bone_index(name);
    if ((b < 0 || b >= n) && alt) b = sora_totk_link_bone_index(alt);
    if (b < 0 || b >= n || n <= 0 || n > MIMIC_LINK_MAX) return false;
    for (int i = 0; i < 3; i++) out[i] = g_mlb[b * 16 + 12 + i];
    return isfinite(out[0]) && isfinite(out[1]) && isfinite(out[2]);
}
// Link's gear slot whose actor name starts with pre (0..7), -1 none
static int bw_gear_find(const char *pre, uint64_t *a, uint32_t *id, char *nm, int cap) {
    if (!BWX.gear) return -1;
    for (int k = 0; k < 8; k++)
        if (BWX.gear(k, a, id, nm, cap) && !strncmp(nm, pre, strlen(pre))) return k;
    return -1;
}
static bool bw_in_gear(uint64_t actor, uint32_t id) {
    char nm[64];
    uint64_t a;
    uint32_t i;
    for (int k = 0; k < 8 && BWX.gear; k++)
        if (BWX.gear(k, &a, &i, nm, sizeof nm) && a == actor && i == id) return true;
    return false;
}

// the pad filter (sora_totk_combo.h pad_tick, chained after kbthrow's): the modes from this update's pad, before the swing's
// press check (combo_tick: swing_ok reads g_verb_busy_bow)
static void (*g_bw_prev_filter)(void);
static void bw_pad_filter(void) {
    if (g_bw_prev_filter) g_bw_prev_filter();
    BW.block = BW.inject = 0;
    if (!bw_any()) return;
    int v = g_verb;
    unsigned wf = g_wflags;
    double now = sora_totk_world_s();
    uint64_t held = g_pad_ok ? g_pad.held : 0, tri = bw_tri();
    int32_t life = 1, lmax = 1;
    bool dead = sora_totk_link_life(&life, &lmax) == 1 && life <= 0;
    bool loading = (wf & 2) != 0 || now < 0, menu = (wf & 5) != 0 || !g_sora_shown || camp_busy();
    int cls = mimic_verb_class(v);
    bool swim = cls == MC_SWIM;
    // ---- bow mode (LoK bowmimic)
    if (g_bw_mimic) {
        bool eaten = g_tgt_on && g_tgt_lockon && g_tl.locked && !g_tgt_flick_on;   // (target.h tgt_block keeps ZR from TotK then)
        bool zr = (held & BW_PAD_ZR) && !eaten && !dead && !loading && !menu;
        bool bow_verb = v == 59 || v == 205;   // (UseBow, DrawnBow: TotK's own aim verbs)
        bool can = !verb_hurt(v) && (cls == MC_NONE || bow_verb) && v != 5 && v != 19 && v != 20 && verb_phase(v) != PH_GLIDE && verb_phase(v) != PH_CLIMB;   // (LoK LINK_GROUND / LINK_AIR; no dive / paraglider)
        int ev = bw_latch_step(&BW.bow, zr, can, swim || dead || loading, now, BW_TAIL);
        if (ev == 1) BW.shots++, LOG("[bow] bowmimic on: ZR held, Sora takes Link's pose (verb %d %s), world %.2f s", v, verb_name(v), now);
        else if (ev == 2) LOG("[bow] bowmimic off%s (verb %d %s), world %.2f s", swim ? " (swimming)" : dead ? " (death)" : loading ? " (load)" : "", v, verb_name(v), now);
        BW.bow_on = BW.bow.until != 0;
    }
    // ---- throw mode (LoK wthrow)
    if (g_wthrow) {
        bool r = (held & BW_PAD_R) != 0;
        bool can = S.ph == PH_GROUND && verb_phase(v) == PH_GROUND && swing_ok(v) && !A.special && !hurt_owns() && !guard_owns() && !roll_owns() &&
                   !BW.bow_on && GH.hand && GH.actor && !g_wpn_fake && !(KT.ph) &&
                   !kbfx_mickey_body();   // (s324 fixups, LoK sora.c :8288 "!IN_MICKEY": no weapon throw starts while Mickey is out; the bow pose stays allowed, LoK bowmimic has no such check)
        int v1 = BW.thr_on ? bw_as_verb(1) : -1;
        bool seen = v == BW_THROW_VERB || v1 == BW_THROW_VERB;
        if (BW.thr_on && !BW.thr_gone && BW.thr_actor && !bw_in_gear(BW.thr_actor, BW.thr_id)) BW.thr_gone = true, seen = true;
        ThrIn in = {.key = g_wthrow != 0, .r = r && !menu, .tri = (held & tri) != 0, .need_tri = g_wthrow_tri != 0, .can_start = can, .menu = menu && !loading,
                    .seen = seen, .now = now, .tail = 0.1 * g_wthrow_tail,
                    .off_why = dead ? "death" : loading ? "load" : swim ? "swimming" : BW.bow_on ? "the bow took over" : NULL};
        const char *why;
        if (g_bw_log && BW.thr_on) {   // (TEST AID TOTK_SORA_BOW_LOG) the state machine's inputs when they change
            static int lk = -1;
            int k = in.r | in.tri << 1 | in.menu << 2 | seen << 3 | (in.off_why != NULL) << 4 | menu << 5 | ((held & BW_PAD_R) != 0) << 6;
            if (k != lk) LOG("[throw] TEST AID in: r %d tri %d menu %d (wf %#x shown %d) seen %d off %s, raw R %d, verb %d / slot 1 %d, world %.2f s", in.r, in.tri, in.menu, wf,
                             g_sora_shown, seen, in.off_why ? in.off_why : "-", (held & BW_PAD_R) != 0, v, v1, now), lk = k;
        }
        int ev = thr_step(&BW.thr, &in, &why);
        if (ev == THR_ON) {
            BW.thr_actor = GH.actor, BW.thr_id = GH.id, BW.thr_eu = GH.eu, BW.thr_gone = false, BW.throws++;
            BW.flying = false;
            LOG("[throw] on: R held%s, Link gets the pad, Sora takes his pose (%s, gear slot %d, verb %d %s), world %.2f s", in.tri ? " + Triangle" : "",
                GS.wpn.actor, GH.eu, v, verb_name(v), now);
        } else if (ev == THR_REL) LOG("[throw] R let go after %.2f s (verb %d %s): Link throws", now - BW.thr.t0, v, verb_name(v));
        else if (ev == THR_SAW) {
            if (BW.thr.rel_at == now) LOG("[throw] R let go after %.2f s (verb %d %s): Link throws", now - BW.thr.t0, v, verb_name(v));
            LOG("[throw] Link's throw seen %.2f s after the release (%s)", now - BW.thr.rel_at, v == BW_THROW_VERB || v1 == BW_THROW_VERB ? "verb ThrowWeapon" : "the weapon left his gear");
            if (g_wthrow_show && BW.thr_gone) BW.flying = true;
        } else if (ev == THR_OFF) LOG("[throw] off (%s) after %.2f s, verb %d %s, the weapon %s", why, now - BW.thr.t0, v, verb_name(v), BW.thr_gone ? "thrown" : "still Link's");
        BW.thr_on = BW.thr.until != 0;
        if (BW.thr_on && !BW.flying && BW.thr_gone && g_wthrow_show) BW.flying = true;
    }
    g_verb_busy_bow = BW.bow_on || BW.thr_on;   // (combo.h verb_busy: Link's frame, LoK st = LINK_OTHER)
    g_mimic_bow = BW.bow_on || BW.thr_on;       // (mimic.h: class "other")
    // ---- the pad: Triangle in the bow mode (bowjump / btjump), R + Triangle in the throw mode
    uint64_t jb = 0, ji = 0;
    bw_jump_masks(BW.bow_on && !menu, BW.torch ? g_bt_jump : g_bw_jump, kh2_layout(), held, tri, &jb, &ji);
    BW.block = jb, BW.inject = ji;
    if (BW.thr_on) {
        BW.block |= tri | BW_PAD_R;                                  // (LoK: the held Triangle of the combo is nothing to TotK)
        if ((held & BW_PAD_R) && BW.thr.rel_at == 0) BW.inject |= BW_PAD_R;   // (TotK's own hold-R throw stance)
    }
    if (BW.inject && BWX.inject) {
        BWX.inject(BW.inject, 4);
        if ((BW.inject & BW_PAD_X) && (g_pad.pressed & tri)) {
            BW.jumps++;
            LOG("[bow] Triangle = Link's jump (%s mode)", BW.torch ? "torch" : "bow");
        }
    }
    if (BW.bow_on || BW.thr_on) g_pad.pressed &= ~(tri | PAD_Y);   // (Sora's own presses: no command / swing under it)
}
static uint64_t (*g_bw_prev_block)(void);
static uint64_t bw_block_extra(void) { return (g_bw_prev_block ? g_bw_prev_block() : 0) | BW.block; }
static void bow_chain(void) {   // (sora_totk.c init list, after kbthrow_chain)
    if (!bw_any()) return;
    g_bw_prev_filter = g_pad_filter, g_pad_filter = bw_pad_filter;
    g_bw_prev_block = g_combo_block_extra, g_combo_block_extra = bw_block_extra;
}

static void bw_let(int slot, uint64_t *actor, const char *what, const char *why) {
    if (*actor && BWX.detach) BWX.detach(slot), LOG("[bow] %s back to TotK (%s)", what, why);
    *actor = 0;
}
// put actor on Sora's bone through POS (game place + Sora's bone - Link's bone); the first update (no game place yet) KEEP
static void bw_put(int slot, uint64_t a, uint32_t id, int sbone, const char *lname, const char *lalt, bool pos, bool *on_pos, float face) {
    float off[8] = {0, 0, 0, 0, 1, 0, 0, 0}, g[12], lb[3];
    int fl = 1 /* SHOW */ | 2 /* KEEP */;
    if (pos && BWX.game && BWX.game(slot, g) && bw_link_bone(lname, lalt, lb)) {
        float gp[3] = {g[3], g[7], g[11]};
        if (bw_pos_off(gp, lb, face, off)) fl = 1 | 4 /* POS */;
    }
    if (*on_pos != (fl == 5)) {
        static unsigned said;
        if (said++ < 12) LOG("[bow] slot %d: %s (bone %d, offset %.3f %.3f %.3f m)", slot, fl == 5 ? "on Sora's bone" : "TotK's own place", sbone, off[5], off[6], off[7]);
        *on_pos = fl == 5;
    }
    BWX.attach(slot, a, id, sbone, off, fl);
}

// after mimic_tick (Link's bones read this update): the bow / torch / thrown weapon drawn
static void bow_tick(void) {
    if (g_bw_equip_at >= 0 && sora_totk_world_s() >= g_bw_equip_at && BWX.equip) {   // (TEST AID)
        int r = BWX.equip(1, g_bw_equip_idx), rw = g_bw_equip_wpn >= 0 && r != -1 ? BWX.equip(0, g_bw_equip_wpn) : 0;
        if (r != -1 || ++g_bw_equip_tries > 30) {
            LOG("[bow] TEST AID: TotK's pouch equip of bow %d -> %d, weapon %d -> %d", g_bw_equip_idx, r, g_bw_equip_wpn, rw);
            g_bw_equip_at = -1;
        }
    }
    if (g_bw_log) {   // (TEST AID) Link's AS slots, his gear slots, arrows near him
        static int last[5] = {-9, -9, -9, -9, -9};
        static char lgear[400];
        static double next;
        int vs[5];
        for (int i = 0; i < 5; i++) vs[i] = bw_as_verb(i);
        if (memcmp(vs, last, sizeof vs)) {
            LOG("[bow] TEST AID AS slots: %d %s | %d %s | %d %s | %d %s | %d %s (held %#llx), world %.2f s", vs[0], verb_name(vs[0]), vs[1], verb_name(vs[1]),
                vs[2], verb_name(vs[2]), vs[3], verb_name(vs[3]), vs[4], verb_name(vs[4]), (unsigned long long)(g_pad_ok ? g_pad.held : 0), sora_totk_world_s());
            memcpy(last, vs, sizeof vs);
        }
        char all[400], nm[64];
        int k2 = 0;
        all[0] = 0;
        for (int k = 0; k < 8 && BWX.gear && k2 < 340; k++) {
            uint64_t a;
            uint32_t id;
            int vis = -1, inh = -1;
            if (BWX.gear(k, &a, &id, nm, sizeof nm)) {
                if (BWX.vis) BWX.vis(a, id, &vis, &inh);
                k2 += snprintf(all + k2, sizeof all - (size_t)k2, " [%d] %s v%d i%d", k, nm, vis, inh);
            }
        }
        if (strcmp(all, lgear)) LOG("[bow] TEST AID gear slots:%s", all[0] ? all : " (none)"), snprintf(lgear, sizeof lgear, "%s", all);
        double t = sora_totk_world_s();
        float p[3];
        if (g_pad_ok && (g_pad.held & (BW_PAD_ZR | BW_PAD_R)) && t >= next && BWX.find && BWX.mtx && sora_totk_link_pos(p)) {
            next = t + 0.5;
            static uint64_t fa[48];
            static uint32_t fi[48];
            static char fn[48][48];
            int n = BWX.find("Arrow", fa, fi, fn, 48), m = 0;
            char out[600];
            int o = 0;
            out[0] = 0;
            for (int i = 0; i < n && o < 520; i++) {
                float mt[12];
                int vis = -1, inh = -1;
                if (!BWX.mtx(fa[i], fi[i], mt)) continue;
                float d = sqrtf((mt[3] - p[0]) * (mt[3] - p[0]) + (mt[7] - p[1]) * (mt[7] - p[1]) + (mt[11] - p[2]) * (mt[11] - p[2]));
                if (d > 4) continue;
                if (BWX.vis) BWX.vis(fa[i], fi[i], &vis, &inh);
                o += snprintf(out + o, sizeof out - (size_t)o, " %s %.2fm v%d i%d;", fn[i], d, vis, inh), m++;
            }
            LOG("[bow] TEST AID arrow actors within 4 m: %d of %d%s", m, n, out);
        }
    }
    if (!bw_any()) return;
    bw_bind();
    if (!BWX.attach || !BWX.gear) return;
    float face = S.face;
    sora_totk_link_face(&face);
    bool mim = MI.cls != MC_NONE;   // (Sora is in Link's pose: the bones below are this update's)
    // ---- the torch in Link's hand (LoK bowtorch)
    if (g_bw_torch) {
        bool was = BW.torch, have = false;
        float dist = -1;
        char nm[64];
        uint64_t a = 0;
        uint32_t id = 0;
        int eu = BW.bow_on && mim ? bw_gear_find(g_bw_torch_name, &a, &id, nm, sizeof nm) : -1;
        float m[12], wr[3];
        if (eu >= 0 && BWX.mtx && BWX.mtx(a, id, m) && bw_link_bone("Weapon_R", "Wrist_R", wr)) {
            float gp[3] = {m[3], m[7], m[11]};
            if (BW.hand_actor == a && BWX.game && BWX.game(BW_SLOT_HAND, m)) gp[0] = m[3], gp[1] = m[7], gp[2] = m[11];   // (the game's own while we move it)
            dist = sqrtf((gp[0] - wr[0]) * (gp[0] - wr[0]) + (gp[1] - wr[1]) * (gp[1] - wr[1]) + (gp[2] - wr[2]) * (gp[2] - wr[2]));
            have = true;
        }
        BW.torch = bw_torch_step(BW.torch, &BW.torch_miss, BW.bow_on && mim, have, dist, g_bt_dist);
        if (BW.torch != was) LOG("[bowtorch] the torch (%s) %s Link's hand (%.2f m from his weapon bone)", g_bw_torch_name, BW.torch ? "is in" : "left", dist);
        if (BW.torch && eu >= 0) {
            if (BW.hand_actor != a) BW.hand_actor = a, BW.hand_id = id, BW.hand_pos = false;
            bw_put(BW_SLOT_HAND, a, id, -1 /* SORA_ATTACH_GRIP */, "Weapon_R", "Wrist_R", true, &BW.hand_pos, face);
        }
    }
    // ---- the thrown weapon (LoK wthrow fit / show)
    if (g_wthrow && !BW.torch) {
        if (BW.thr_on && !BW.thr_gone && mim && BW.thr_actor) {   // (still in his hand: on Sora's grip)
            if (BW.hand_actor != BW.thr_actor) BW.hand_actor = BW.thr_actor, BW.hand_id = BW.thr_id, BW.hand_pos = false;
            bw_put(BW_SLOT_HAND, BW.thr_actor, BW.thr_id, -1, "Weapon_R", "Wrist_R", g_wthrow_fit != 0, &BW.hand_pos, face);
        } else if (BW.flying && BW.thr_actor) {   // (flying / on the ground: where TotK has it, drawn)
            const char *end = NULL;
            if (bw_in_gear(BW.thr_actor, BW.thr_id)) end = "in Link's gear again";
            else if (!g_wthrow_show) end = "wthrowshow 0";
            if (!end) {
                if (BW.hand_actor != BW.thr_actor) BW.hand_actor = BW.thr_actor, BW.hand_id = BW.thr_id, BW.hand_pos = false;
                float off[8] = {0, 0, 0, 0, 1, 0, 0, 0};
                if (!BWX.attach(BW_SLOT_HAND, BW.thr_actor, BW.thr_id, -1, off, 1 | 2)) end = "gone";
            }
            if (end) {
                LOG("[throw] %s: no longer drawn as thrown gear (%s)", GS.wpn.actor[0] ? GS.wpn.actor : "the weapon", end);
                BW.flying = false, BW.thr_actor = 0;
                bw_let(BW_SLOT_HAND, &BW.hand_actor, "the thrown weapon", end);
            }
        } else if (BW.hand_actor && !BW.torch) bw_let(BW_SLOT_HAND, &BW.hand_actor, "the weapon", "throw over");
    } else if (BW.hand_actor && !BW.torch) bw_let(BW_SLOT_HAND, &BW.hand_actor, "the weapon", "throw off");
    // ---- the bow (LoK bowshow)
    if (g_bw_mimic && BW.bow_on && mim && g_bw_show && !BW.torch) {
        char nm[64];
        uint64_t a = 0;
        uint32_t id = 0;
        if (bw_gear_find("Weapon_Bow_", &a, &id, nm, sizeof nm) >= 0) {
            if (BW.bow_actor != a) {
                LOG("[bow] %s drawn %s", nm, g_bw_show == 2 ? "in Sora's left hand" : "where TotK holds it");
                BW.bow_actor = a, BW.bow_id = id, BW.bow_pos = false;
            }
            bw_put(BW_SLOT_BOW, a, id, BW_SORA_LPALM, "Wrist_L", NULL, g_bw_show == 2, &BW.bow_pos, face);
            // the nocked arrow (LoK bowshow's arrow names, TotK's NormalArrow): the nearest to Link's left wrist, same delta
            float wl[3];
            if (BW.arrow_actor && !(BWX.mtx && BWX.mtx(BW.arrow_actor, BW.arrow_id, (float[12]){0}))) BW.arrow_actor = 0, BW.arrow_scan = 0;
            if (!BW.arrow_actor && --BW.arrow_scan <= 0 && BWX.find && BWX.mtx && bw_link_bone("Wrist_L", NULL, wl)) {
                static uint64_t fa[48];
                static uint32_t fi[48];
                static char fn[48][48];
                int n = BWX.find("Arrow", fa, fi, fn, 48), best = -1;
                float bd = BW_ARROW_NEAR;
                for (int i = 0; i < n; i++) {
                    float mt[12];
                    if (!BWX.mtx(fa[i], fi[i], mt)) continue;
                    float d = sqrtf((mt[3] - wl[0]) * (mt[3] - wl[0]) + (mt[7] - wl[1]) * (mt[7] - wl[1]) + (mt[11] - wl[2]) * (mt[11] - wl[2]));
                    if (d < bd) bd = d, best = i;
                }
                BW.arrow_scan = 5;
                if (best >= 0) {
                    BW.arrow_actor = fa[best], BW.arrow_id = fi[best], BW.arrow_pos = false;
                    LOG("[bow] %s (%.2f m from Link's left wrist) drawn with the bow", fn[best], bd);
                }
            }
            if (BW.arrow_actor) bw_put(BW_SLOT_ARROW, BW.arrow_actor, BW.arrow_id, BW_SORA_LPALM, "Wrist_L", NULL, g_bw_show == 2, &BW.arrow_pos, face);
        } else if (BW.bow_actor) bw_let(BW_SLOT_BOW, &BW.bow_actor, "the bow", "not in Link's gear");
        else {
            static double said;
            if (sora_totk_world_s() - said > 5) said = sora_totk_world_s(), LOG("[bow] no Weapon_Bow_* in Link's gear slots: nothing drawn");
        }
    } else if (BW.bow_actor) bw_let(BW_SLOT_BOW, &BW.bow_actor, "the bow", BW.torch ? "the torch is out" : "bow mode over");
    if (BW.arrow_actor && !BW.bow_actor) bw_let(BW_SLOT_ARROW, &BW.arrow_actor, "the arrow", "bow mode over"), BW.arrow_scan = 0;
}
static void bow_rest(void) {   // (a load / no world: every mode off, the slots let go)
    if (!bw_any()) return;
    if (BW.bow_on) LOG("[bow] bowmimic off (no world)");
    if (BW.thr_on) LOG("[throw] off (load) after %.2f s", sora_totk_world_s() - BW.thr.t0);
    BW.bow.until = 0, BW.thr.until = 0, BW.bow_on = BW.thr_on = BW.torch = BW.flying = false, BW.thr_actor = 0;
    BW.block = BW.inject = 0;
    g_verb_busy_bow = g_mimic_bow = false;
    bw_let(BW_SLOT_HAND, &BW.hand_actor, "the weapon", "load");
    bw_let(BW_SLOT_BOW, &BW.bow_actor, "the bow", "load");
    bw_let(BW_SLOT_ARROW, &BW.arrow_actor, "the arrow", "load");
}
static void bow_unload(void) {
    if (!bw_any()) return;
    LOG("[bow] unload: %u bow modes, %u throws, %u Triangle jumps", BW.shots, BW.throws, BW.jumps);
    bw_let(BW_SLOT_HAND, &BW.hand_actor, "the weapon", "unload");
    bw_let(BW_SLOT_BOW, &BW.bow_actor, "the bow", "unload");
    bw_let(BW_SLOT_ARROW, &BW.arrow_actor, "the arrow", "unload");
}
#endif   // BW_HOST
