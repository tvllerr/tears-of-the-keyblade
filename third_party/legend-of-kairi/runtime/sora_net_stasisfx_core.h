// sora_net_stasisfx_core.h (s311 stasisfx): the pure parts of "see a friend's Stasis": BotW's own Stasis look on our copy of
// the object a friend stopped (his NET_RUNES NRF_STOP): the stopped look, the chains as it starts, the countdown blinks and the
// end burst. No game, no clock, no socket inside (times come in as ms): host-tested by runtime/test/stasisfx_test.c. The glue:
// sora_net_stasisfx.h. User (s311): "the same way the magnesis visual effect shows, can we have the stasis visual effect show too".
//
// BotW 1.9.0 (Ghidra headless on main190_flat.bin, runtime = Ghidra - 0x100000000), VERIFIED static (sb/s311/stasisfx/gh/out):
//   start (the Stasis rune, 0x7100b3e100..0x7100b3e15c): 0x710124ca00(x0 *(0x7101e43940), x1 the actor's model (+0x4e0), w2 0,
//         s0 *(0x71016a1250) = 0.01): every model unit's uk_special_effect_A = fmod(s0, T), negated when w2 & 1; then +0x710 |= 8.
//   the chains (0x71011f58ac(x0 sub, x1 {inst, id} out, x2 a record), called by 0x7101526374 with sub = *(*0x7101e3f2b0 + 0xa0)
//         while *0x7101e3f2b0 + 0xb0 != 0): ELink emit "BitaLocked_Start" on the record's actor (+0xb8), else on sub+0x38; placed at
//         the record's matrix (+0x00, Matrix34f) scaled by the actor model's largest box extent; xlink property 4 = record +0x54 (0).
//   the countdown (0x7100b3cb60, the rune's per-frame): rem = frames left; below 264 a blink starts each time rem crosses a multiple
//         of the step (24 from 144 on, 12 from 48 on, else 6) and ends half a step later; blink on = message 0x300000a, off = 0x300000b
//         to the stopped actor, whose handler (0x7101523d58) does 0x710124ca00(.., w2 0 / 1, s0 max(0.01, its damage manager's
//         getStasisBlowPowerRatio)) + 0x710124cb38(.., 0 / 1) (the deferred material's const_color2 alpha 0.25 / 0.05).
//   the duration (0x7100b3e054..0x7100b3e0fc): tag StopTimerShort (0x710120c740) -> Player param +0x1b0, StopTimerMiddle
//         (0x710120c720) -> +0x190, else +0x170 = StopTimerShortTime 60 / MiddleTime 150 / LongTime 300 frames
//         (Player_Link.bgparamlist of our romfs; the +0x170/190/1b0 -> Long/Middle/Short order = the param file's order, GUESS).
//   the end (0x7100b3de80..): 0x710124ca00(.., s0 0) + clear +0x710 bit 8 (and 0x10); burst 0x71011f4bd0(x0 sub, x1 actor,
//         x2 Matrix34f*, s0 launch): s0 0 = ELink "BitaLocked_End" on the actor (else sub+0x38) placed + scaled as the chains;
//         s0 != 0 = "BitaLocked_End_FlyOut" (not used here: his launch is not sent, GUESS-free choice).
//   the start sound (s311 stasisfix; 0x7101526510..0x7101526524, right after the chains): 0x71011f1ab4(x0 the manager
//         *0x7101e3f2b0, x1 the same record) with +0x90 = 0x1b and +0xc4 bit 2 cleared. 0x71011f1ab4 = the generic reaction emitter
//         (13 callers): +0xc4 bit 2 -> its effect sub (+0xa0, 0x71011f3708), bit 1 -> its sound sub (+0xa8, 0x71011f5fd8). Bit 2 is
//         cleared because the chains were the effect, so only the sound plays: 0x71011f5fd8 case 0x1b -> 0x71011f7574 = SLink
//         (xlink +0x50; the effects use +0x48) keyword of type 0x1b from the reaction-type enum at 0x71015ea5c1 = "BitaLockStart"
//         (0x1c = "BitaLockEnd"), emitted on *(sound sub + 0x10)'s SLink and placed at the stopped object (its first model unit's
//         +0x50, or its own place without a model), then handed to 0x710138364c. VERIFIED static (Ghidra headless on a copy of
//         proj190, sb/s311/stasisfix/gh/out: ab4.c, f5fd8.c, f7574.c, f17d224.c).
// Not done (the friend's data is not sent, NET_RUNES has no room): the hit arrow (BitaLocked_Vector, his StasisInfo +0x280),
// the blink strength from his hits, the "BitaLock_CountDown1" tick effect (its emit 0x7101395548 needs x8, SwArgs has none).
// Not done (GUESS, not checked): the "BitaLockEnd" sound (type 0x1c) at the end. 0x7101526374's other branch (type 0x1c, no chains)
// plays it through the same emitter, but where the rune's end (0x7100b3de80) reaches that branch was not traced.
// Not done (not needed for map objects): after the start sound 0x7101526374 also calls 0x710158a4fc(the actor's xlink +0x568)
// when it has one: it walks the actor's own playing SLink sounds and fades out each whose name contains "Voice" (0x71015d9734)
// with 0x7100f00e84(-1.0, 0, ..): a stopped enemy goes quiet. A friend's NRF_STOP is a map object (netobjs), not an enemy.
#pragma once
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#define NSFX_FRAME_MS (1000.0f / 30.0f)  // GUESS: the rune's countdown counts 30 fps game frames
#define NSFX_LONG_F 300.0f    // StopTimerLongTime (frames; no tag / StopTimerLong)
#define NSFX_MIDDLE_F 150.0f  // StopTimerMiddleTime (tag StopTimerMiddle)
#define NSFX_SHORT_F 60.0f    // StopTimerShortTime (tag StopTimerShort)
#define NSFX_TICK_FROM 264.0f // the countdown blinks below this many frames left
#define NSFX_A_ON 0.01f       // *(0x71016a1250): uk_special_effect_A's value as Stasis starts / blinks (no hits known here)
#define NSFX_REC_LEN 0xd0     // the chains' record (0x710058194c fills 0xc8 bytes)
#define NSFX_REC_ACTOR 0xb8
#define NSFX_REC_PROP4 0x54

enum { NSFX_CLASS_LONG = 0, NSFX_CLASS_MIDDLE = 1, NSFX_CLASS_SHORT = 2 };
static inline float nsfx_class_frames(int cls) {
    return cls == NSFX_CLASS_SHORT ? NSFX_SHORT_F : cls == NSFX_CLASS_MIDDLE ? NSFX_MIDDLE_F : NSFX_LONG_F;
}
// frames left: total - elapsed (ms since we first heard his stop), not below 0
static inline float nsfx_rem(float total_f, uint64_t start_ms, uint64_t now_ms) {
    if (!start_ms || now_ms <= start_ms) return total_f;
    float r = total_f - (float)(now_ms - start_ms) / NSFX_FRAME_MS;
    return r > 0 ? r : 0;
}

// the countdown's step (frames between two blinks) and the blink-off margin (0x7100b3cb60: fVar12 / fVar11)
static inline void nsfx_steps(float rem, float *step, float *off) {
    float s_hi = rem >= 144.0f ? 12.0f : 6.0f, l_hi = rem >= 144.0f ? 24.0f : 12.0f;
    *step = rem >= 48.0f ? l_hi : 6.0f;
    *off = rem >= 48.0f ? s_hi : 3.0f;
}
// one countdown frame (prev -> rem frames left of total, *blink = a blink is on): 1 = a blink starts (0x300000a), 2 = it ends
// (0x300000b), 0 = nothing. rem <= 0, not below NSFX_TICK_FROM, or the first frame (prev = total: the game's +0x50 test): nothing
// (the end is the caller's). Same tests as the game's.
static inline int nsfx_tick(float total, float prev, float rem, bool *blink) {
    if (!(rem > 0) || !(rem < NSFX_TICK_FROM) || prev == rem || (int)prev == (int)total) return 0;
    float step, off;
    nsfx_steps(rem, &step, &off);
    if ((int)(prev / step) == (int)(rem / step)) {
        if (!*blink || off + step * (float)(int)(prev / step) <= rem) return 0;
        *blink = false;
        return 2;
    }
    if (*blink) return 0;
    *blink = true;
    return 1;
}

// the record 0x71011f58ac takes (as 0x710058194c + 0x7101526374 fill it for a Stasis'd actor): the actor's matrix at +0, the defaults,
// the type 0x1b at +0x90 (set before the chains; 0x71011f58ac does not read it, the start sound does), the actor at +0xb8. Its
// +0x54 (xlink property 4) stays 0 (the Stasis branch leaves 0x710058194c's 0). Left 0 here (vanilla: two small objects of
// 0x71011d36b8 at +0x60 / +0x78, vtable 0x7101d31248 + value 0): neither the chains nor the start sound path reads their vtables;
// the sound path reads +0x80 (the value, 0 in both).
#define NSFX_REC_TYPE 0x90
#define NSFX_TYPE_START 0x1bu  // "BitaLockStart" (the reaction-type enum at 0x71015ea5c1)
#define NSFX_REC_FLAGS 0xc4    // bit 2 = the emitter's effect sub, bit 1 = its sound sub
static inline void nsfx_rec_fill(uint8_t rec[NSFX_REC_LEN], const float m12[12], uint64_t actor) {
    memset(rec, 0, NSFX_REC_LEN);
    memcpy(rec, m12, 48);
    const uint64_t d30 = 0x3f80000000000000ull, d40 = 0x3f8000003f800000ull;
    memcpy(rec + 0x30, &d30, 8), memcpy(rec + 0x38, &d30, 8), memcpy(rec + 0x40, &d40, 8);
    const uint32_t k2 = 2, ty = NSFX_TYPE_START;
    memcpy(rec + 0xc0, &k2, 4), rec[NSFX_REC_FLAGS] = 6;
    memcpy(rec + NSFX_REC_TYPE, &ty, 4);
    memcpy(rec + NSFX_REC_ACTOR, &actor, 8);
}
// the same record for the start sound: the game clears +0xc4 bit 2 after the chains (0x7101526518), so 0x71011f1ab4 plays only
// its sound sub
static inline void nsfx_rec_sound(uint8_t rec[NSFX_REC_LEN]) { rec[NSFX_REC_FLAGS] &= (uint8_t)~4u; }

// s311 stasisfix (review NIT-2 / NIT-5; our own choices, not the game's):
#define NSFX_GRACE_MS 2000u    // not hearing him this long (far / hidden / stale / gone) ends it; a shorter gap keeps it as it is
#define NSFX_RESTART_MS 500u   // at most one start per slot per this long (a peer flipping his stop every packet)
#define NSFX_POS_M 10.0f       // his object's place (his runes record) this far from our copy: not lit (not the same object here)
// a slot not told anything now (no fresh record): keep it (true) while the key is on and we heard him within NSFX_GRACE_MS
static inline bool nsfx_keep(bool key_on, uint64_t seen_ms, uint64_t now_ms) {
    return key_on && seen_ms && now_ms >= seen_ms && now_ms - seen_ms <= NSFX_GRACE_MS;
}
// his object's place vs our copy's matrix (translation at m[3] / m[7] / m[11]): too far = not ours to light
static inline bool nsfx_far(const float his[3], const float m12[12]) {
    float dx = his[0] - m12[3], dy = his[1] - m12[7], dz = his[2] - m12[11], d2 = dx * dx + dy * dy + dz * dz;
    return !(d2 <= NSFX_POS_M * NSFX_POS_M);  // (NaN: far)
}

// the chains' translation in the effect (inst +0xc0 Matrix34f: +0xcc x, +0xdc y, +0xec z), as 0x71011f58ac writes it; the glue
// rewrites only these each frame (our copy may drift a little while netobjs holds it where his is)
#define NSFX_FX_MTX 0xc0
static inline uint32_t nsfx_fx_t_off(int axis) { return NSFX_FX_MTX + 12u + 16u * (uint32_t)axis; }
