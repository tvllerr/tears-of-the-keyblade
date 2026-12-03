// Sora in TotK (Tears of the Keyblade), s322 helper `abilfx`: KH2's own effects + sounds of the combo-ability attacks, ported
// from Legend of Kairi's D:/SoraBotW/src/sw-a41/runtime/sora_abilfx.h (s107 b19-abilfx, same table, same rules, same names).
// Included once by sora_totk.c after sora_totk_form.h (it uses magic.h's cast_tip and drive.h's dv_fx_*). Game thread only.
//
// The bug (user s322: "Magnet Burst's motion plays but the magnet sphere / pull effect is not drawn"): the mset slots of these
// attacks carry KH2's frame trigger id 1 with a P_EX100.a.us element number as param (VERIFIED again s322 in the bake Tears
// loads, D:/SoraBotW/data/sora_motion.bin: slot 660 A314 Guard Break @28/24/30 -> 30/31/32, 664 A315 Explosion @0 -> 44..47 and
// @34 -> 48, 668 A316 Finishing Leap @2/28 -> 33/34, 676 A318 Flash Step @8 -> 53, @18 -> 54/55/56, 680 A319 Vicinity Break
// @14 -> 49/50, 684 A317 Counterguard @18 -> 40/41, 688 A344 Retaliating Slash @0 -> 39, 776 A343 Aerial Finish
// @18/32/48/80 -> 35/36/37/38, 788 A346 Magnet Burst @10/60 -> 51/52). fx.bin (fxbake.py FXBAKE_S107) and sfx.bin
// (sfxadd_s107.py) already hold them as abil_fx_<N> (the same files LoK uses), but nothing in the Tears driver fired a base
// Sora element trigger (only the forms' players: sora_totk_form.h ft_tick, the Limit's: sora_totk_limit.h).
// LoK af_tick, ported 1:1: while base Sora swings (no Drive Form / Mickey motions: LoK !g_fmots_on = Tears !g_fm_mots), each
// id-1 trigger of the playing slot whose element is in AF_EL fires once when the swing clock passes its frame (a new swing:
// its frame-0 triggers too): sora_fx_event("abil_fx_<N>") at the element's bind (-1 the feet, -2 the Keyblade tip =
// cast_tip, else that skeleton bone of this frame's pose), moved with that bone every update while it plays, plus the
// element's own SE (sfx.bin row abil_fx_<N>; elements with no KH2 SE have none). KH2 plays an element's own SE when the
// element starts (LoK GUESS, as the Drive sphere s87c and Limit s91). Bind per element = the recording's bone (LoK LF_EL
// convention). Nothing else of the attacks differs from LoK in this file: the hit windows (sora_hits.bin + the shared
// sora_combo_core.h, Interval re-hits + the window radius: sora_totk_hits.h), the swing ribbon (fx.bin's trail table, the
// exe's sora_fx_swing) and the reactions (Magnet Burst's pull = atkp 1901 react 9 kb 20 / -2, Explosion 911 / 912:
// sora_totk_airhold.h AH_ATKP, LoK's rows) were already LoK's.
//
// Settings (sora_totk_cfg: env, else totk.ini without TOTK_): TOTK_SORA_ABILFX=0|1 (LoK live "abilfx", default 1 as LoK's
// g_af_on; 0 = no call of this file but the start line: exactly the driver before it), TOTK_SORA_ABILFX_LOG=0|1 (default 1 =
// LoK: up to 8 "[abilfx]" lines per swing, one per fired element).
// TEST AID (never for players, never in the launcher / totk.ini): TOTK_SORA_ABILFX_TEST=<ptya id>[,<ptya id>...] (base Sora's
// kh_ptya ids, e.g. 49 Magnet Burst A346, 26 Explosion A315, 27 Guard Break A314, 51 Vicinity Break A319, 46 Flash Step A318,
// 37 Finishing Leap A316, 29 Aerial Finish A343, 39 Counterguard A317, 40 Retaliating Slash A344): every swing pick takes the
// next listed entry instead (if its motion is baked; ability, type, target and air flag ignored: an air attack plays as a
// ground swing, so its whole motion runs without the landing cut), so a scripted fight (sb/s320/seek/fight.sh) shows each
// attack's effects. Unset = the pick is never touched. (ptya ids, not A-numbers: combo.h's atk_name formula names motion 171 /
// 172 = KH2's A317 / A344 "A320" / "A321".)
// Log: "[abilfx] ON|off ...", "[abilfx] abil_fx_<N> A<n> slot <s> @<f> bone <b> -> fx <h>, SE <v>", "[abilfx] <n> fx faded (<why>)",
// "[abilfx] TEST AID pick A<n> ...".
// Host test: tools/sora/driver/abilfx_test.c (AF_HOST_TEST: the pure part only).
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// ---- the pure part (host test)
// LoK AF_EL: element -> bind (-1 feet 0x4000, -2 the Keyblade tip 0x4003, else a skeleton bone). 25 rows, LoK's AF_N 24 live
// handles (LoK's numbers).
typedef struct { int16_t el, bone; } AfEl;
static const AfEl AF_EL[] = {
    {30, -1}, {31, -1}, {32, -1}, {33, -2}, {34, -1}, {35, -1}, {36, -1}, {37, -1}, {38, -1}, {39, -1}, {40, -1}, {41, 0x43},
    {44, -2}, {45, 0x43}, {46, 0xaa}, {47, 0x4e}, {48, -1}, {49, -1}, {50, -1}, {51, -1}, {52, -1}, {53, 0x12}, {54, 0x12},
    {55, 0x2f}, {56, -1}};
#define AF_N 24
#define AF_TEST_MAX 24
// the bind of element el, false = not an ability element (LoK: the loop over AF_EL)
static bool af_el_bone(int el, int *bone) {
    for (size_t m = 0; m < sizeof AF_EL / sizeof *AF_EL; m++)
        if (AF_EL[m].el == el) { *bone = AF_EL[m].bone; return true; }
    return false;
}
// the next id-1 trigger with an ability element in (from, clock] after index *k (start *k = -1): ft = {u16 frame, u8 id,
// u8 n, i16 p1, i16 p2} x nft (sora_motion.bin). -> true with *k, *el, *bone, *at
static bool af_next(const uint8_t *ft, int nft, float from, float clock, int *k, int *el, int *bone, float *at) {
    for (int i = *k + 1; ft && i < nft; i++) {
        const uint8_t *t = ft + i * 8;
        uint16_t f;
        int16_t p1;
        memcpy(&f, t, 2), memcpy(&p1, t + 4, 2);
        if (t[2] != 1 || (float)f <= from || (float)f > clock || !af_el_bone(p1, bone)) continue;
        *k = i, *el = p1, *at = (float)f;
        return true;
    }
    return false;
}
// TEST AID list: "49,26" -> ptya ids (0..255), n
static int af_test_parse(const char *s, int *out, int cap) {
    int n = 0;
    while (s && *s && n < cap) {
        while (*s == ',' || *s == ' ') s++;
        char *e;
        long v = strtol(s, &e, 10);
        if (e == s) break;
        if (v >= 0 && v <= 255) out[n++] = (int)v;
        s = e;
    }
    return n;
}

#ifndef AF_HOST_TEST
static struct {
    int on, log;
    int h[AF_N], bone[AF_N];
    int slot, swing, logged;
    float clock;
    bool act, init, said_fx, said_se;
    unsigned fired, se;
    int test[AF_TEST_MAX], ntest, ti;   // TEST AID
    const KhPtya *(*prev_select)(uint32_t bits, bool air);
} AF = {.on = 1, .log = 1, .slot = -1, .swing = -1};
static float g_af_pose[POSE_BUF_BONES * 12];

static void af_pos(int bone, bool pose_ok, const float feet[3], float out[3]) {   // (LoK af_pos; KH cm -> m by KH_SCALE)
    if (bone == -2) { cast_tip(feet, out); return; }
    int nb = sora_draw_bone_count();
    if (bone < 0 || !pose_ok || bone >= nb) { memcpy(out, feet, 12); return; }
    const float *q = g_af_pose + bone * 12 + 9;   // (as ft_bone_pos / lf_pos)
    float s = sinf(S.face), c = cosf(S.face);
    out[0] = feet[0] + (c * q[0] + s * q[2]) * KH_SCALE, out[1] = feet[1] + q[1] * KH_SCALE, out[2] = feet[2] + (-s * q[0] + c * q[2]) * KH_SCALE;
}
static void af_drop(const char *why) {
    int n = 0;
    for (int i = 0; i < AF_N; i++)
        if (AF.h[i] >= 0) { if (dv_fx_alive(AF.h[i])) dv_fx_fadeout(AF.h[i], 8), n++; AF.h[i] = -1; }
    if (n) LOG("[abilfx] %d fx faded (%s)", n, why);
}
static void af_spawn(int el, int bone, bool pose_ok, const float feet[3], float at) {
    char nm[24];
    float p[3];
    snprintf(nm, sizeof nm, "abil_fx_%d", el);
    af_pos(bone, pose_ok, feet, p);
    int h = sora_fx_event(nm, p, S.face, KH_SCALE), j = 0;
    if (h < 0 && !AF.said_fx) AF.said_fx = true, LOG("[abilfx] %s not in fx.bin (an fx.bin without fxbake's FXBAKE_S107 rows?)", nm);
    if (h >= 0) {
        while (j < AF_N && AF.h[j] >= 0) j++;
        if (j < AF_N) AF.h[j] = h, AF.bone[j] = bone;
        AF.fired++;
    }
    int id = sora_sfx_id(nm), v = id >= 0 ? sora_sfx_play(id, 1.0f) : -1;
    if (v >= 0) AF.se++;
    if (id < 0 && !AF.said_se && h >= 0) AF.said_se = true, LOG("[abilfx] no SE row %s in sfx.bin (some elements have no KH2 SE; an sfx.bin without sfxadd_s107?)", nm);
    if ((h >= 0 || v >= 0) && AF.log && AF.logged++ < 8)
        LOG("[abilfx] %s A%d slot %d @%.0f bone %d -> fx %d, SE %d", nm, atk_name(S.motion), S.mot ? S.mot->slot : -1, at, bone, h, v);
}

// every update (sora_totk.c, after the swing ribbon): follow the live fx, fire the playing motion's element triggers
// (LoK af_tick; base Sora only)
static void af_tick(const float feet[3]) {
    if (!AF.init) {
        AF.init = true;
        for (int i = 0; i < AF_N; i++) AF.h[i] = -1;
    }
    bool act = AF.on && !g_fm_mots && A.special == SP_ATTACK && S.mot && S.mot->ft && S.mot->nft;
    bool any = false;
    for (int i = 0; i < AF_N; i++) any |= AF.h[i] >= 0;
    if (!AF.on && any) af_drop("abilfx off");
    if (!any && !act) { AF.act = false; return; }
    bool pose_ok = act && sora_draw_bone_count() <= POSE_BUF_BONES && sora_draw_slot_pose(S.mot->slot, S.clock, g_af_pose);
    for (int i = 0; i < AF_N; i++) {
        if (AF.h[i] < 0) continue;
        if (!dv_fx_alive(AF.h[i])) { AF.h[i] = -1; continue; }
        float p[3];
        af_pos(AF.bone[i], pose_ok, feet, p);
        dv_fx_move(AF.h[i], p, S.face);
    }
    if (!act) { AF.act = false; return; }
    float from = AF.clock;
    if (!AF.act || AF.slot != S.mot->slot || AF.swing != A.swing || S.clock < AF.clock) from = -1, AF.logged = 0;   // (a new swing: its frame-0 triggers too)
    AF.act = true, AF.slot = S.mot->slot, AF.swing = A.swing, AF.clock = S.clock;
    int k = -1, el, bone;
    float at;
    while (af_next(S.mot->ft, S.mot->nft, from, S.clock, &k, &el, &bone, &at)) af_spawn(el, bone, pose_ok, feet, at);
}

// TEST AID TOTK_SORA_ABILFX_TEST: the next listed attack's first baked ptya entry, whatever the pick would be
static const KhPtya *af_test_select(uint32_t bits, bool air) {
    const KhPtya *dflt = AF.prev_select(bits, air);
    for (int tries = 0; tries < AF.ntest; tries++) {
        int want = AF.test[AF.ti++ % AF.ntest];
        for (int i = 0; i < NPTYA; i++)
            if (PTYA[i].id == want && mot_of(PTYA[i].motion)) {
                LOG("[abilfx] TEST AID pick ptya id %d (motion %d, A%d, type %d%s) in place of %s%d, %s press", want, PTYA[i].motion, atk_name(PTYA[i].motion), PTYA[i].type,
                    (PTYA[i].flag & PTYA_AIR) ? ", an air entry" : "", dflt ? "A" : "none ", dflt ? atk_name(dflt->motion) : 0, air ? "air" : "ground");
                return &PTYA[i];
            }
    }
    return dflt;
}

// start (after every other init: the TEST AID chains the pick last, over target.h's and mickey.h's)
static void abilfx_init(void) {
    const char *e;
    if ((e = sora_totk_cfg("TOTK_SORA_ABILFX")) && *e) AF.on = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_ABILFX_LOG")) && *e) AF.log = *e != '0';
    LOG("[abilfx] %s: KH2's combo-ability effects + their SE (abil_fx_30..56: Guard Break, Explosion, Finishing Leap, Counterguard, Flash Step, "
        "Vicinity Break, Retaliating Slash, Aerial Finish, Magnet Burst; LoK sora_abilfx.h)%s",
        AF.on ? "ON" : "off (TOTK_SORA_ABILFX=0)", AF.log ? "" : ", no per-element lines");
    e = getenv("TOTK_SORA_ABILFX_TEST");
    if (e && *e && (AF.ntest = af_test_parse(e, AF.test, AF_TEST_MAX)) > 0) {
        AF.prev_select = g_ptya_select, g_ptya_select = af_test_select;
        LOG("[abilfx] TEST AID TOTK_SORA_ABILFX_TEST=%s: %d attack(s) forced in turn at each swing pick (never for players)", e, AF.ntest);
    }
}
static void abilfx_unload(void) {
    if (AF.fired || AF.se) LOG("[abilfx] %u fx, %u SE fired", AF.fired, AF.se);
    if (AF.prev_select && g_ptya_select == af_test_select) g_ptya_select = AF.prev_select;
}
#endif   // AF_HOST_TEST
