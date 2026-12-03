// sora_kbthrow_core.h (s321 share4): the aimed Keyblade throw in base form (LoK s261 / s262, the user's own move, NOT vanilla
// KH2): the PURE rules, shared by Legend of Kairi (runtime/sora_kbthrow.h = BotW's glue) and Tears of the Keyblade
// (tools/sora/driver/sora_totk_kbthrow.h, through -I). The flight is Strike Raid's (sora_limit_core.h lmc_raid / lmc_fly /
// lmc_touch / lmc_first_hit / lmc_hit_done / lmc_tail). No LOG, no live keys, no game calls; settings come in as values.
// GUESSES (LoK's): motion 231 as the aim pose, the 30 degree cone, the reach, kbthrowdmg 50 % (the glue's setting).
#pragma once
#include "sora_limit_core.h"

enum { KT_OFF, KT_AIM, KT_THROW, KT_CATCH };
#define KT_HOLD_EPS 0.01f  // the aim holds 231 this far before its end (no frame trigger of its last frame fires again)

// what the blade can reach on its way out (the auto target's search range, KH cm): out frames x 30 cm + the 160 cm hit radius
static float ktc_reach(int out) { return (float)out * 30.0f + 160.0f; }
// (s262) an auto target is kept only inside cone degrees of the aim (dir unit, y up); v = the target from Sora's chest (x, up,
// z; cm: the caller passes {d[0], -dy - 100, d[1]}). cone 0 = any.
static bool ktc_cone_keep(const float dir[3], const float v[3], int cone) {
    if (cone <= 0) return true;
    float vl = sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
    return !(vl > 1 && (v[0] * dir[0] + v[1] * dir[1] + v[2] * dir[2]) / vl < cosf((float)cone * 0.0174533f));
}

// the steps (sora.c step 2, before the motion-end check): what to do with the playing motion
enum { KTC_WAIT, KTC_HOLD, KTC_THROW, KTC_CATCH, KTC_DONE };
// ph = KT_*, rel = R1 let go, clock / frames = the playing motion's, has_catch = motion 234 is there.
// KTC_HOLD: keep the aim pose (clock = frames - KT_HOLD_EPS); KTC_THROW: pay + play 232; KTC_CATCH: play 234; KTC_DONE: the end.
static int ktc_chain(int ph, bool rel, float clock, int frames, bool has_catch) {
    if (ph == KT_AIM) {
        if (clock < (float)frames - KT_HOLD_EPS) return KTC_WAIT;
        return rel ? KTC_THROW : KTC_HOLD;
    }
    if (clock >= (float)frames) return ph == KT_THROW && has_catch ? KTC_CATCH : KTC_DONE;
    return KTC_WAIT;
}
// the release (232's frame trigger 9, default frame 8): Strike Raid's Keyblade, base Sora's own (atkp 1866), back after `out`
// frames; level along his facing, or along aim3d (unit, the camera's line up / down too: s262) when given
static void ktc_shot(LmShot *o, int power, int pct, int out, uint64_t target, const float tip[3], float face, const float *aim3d) {
    lmc_raid(o, LMA_RAID, power, pct, target, tip, face);
    o->base = true, o->out = out;
    if (aim3d) memcpy(o->dir, aim3d, sizeof o->dir);
}
