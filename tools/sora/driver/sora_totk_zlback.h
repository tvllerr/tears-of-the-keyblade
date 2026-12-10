// Sora in TotK (Tears of the Keyblade), s320 zlback: ZL back to TotK while Link uses his own ability or does a shield
// move. Included by sora_totk.c before sora_totk_target.h (whose tgt_block / tgt_pre / tgt_rest call it).
//
// USER decision (s320, review finding #13, recon/s320/S320_HELPER_REVIEW.md): "Give ZL back during Link's abilities".
// ZL stays Sora's KH2 lock-on (Legend of Kairi's route, sora_totk_target.h tgt_block: sw-a41 sora.c:2475 `*b &=
// ~BTN_LOCK`) EXCEPT while Link is
//   - using one of his TotK abilities (Ultrahand, Fuse, Ascend, Recall, Autobuild): the combo's ability busy flag
//     (sora_totk_abilcmd.h ac_busy -> g_verb_busy_extra: the ability object's in-use word, AS slot 1 verb 61, or the
//     command menu's L tap being watched), or Link's own verb 61 UseSpecialPower (seen without abilcmd too)
//   - doing a shield move: shield surf (verb 30 Surf), holding his shield up (TotK's lock-on stance verbs 65 LockOnWait,
//     66 LockOnMove, 209 LockOnFrontMove, 210 LockOnBackMove, 248 GuardKeep), a parry (120 Parry), a hit on the raised
//     shield (160-165 InterruptGuard*). Fusing onto a shield is Fuse in use + ZL held (TotK: ZL raises the shield as
//     the Fuse target), so the ability rule covers it.
// Then TotK gets ZL (its shield / Z-target), Sora's lock-on is released (lock_off sound, as sora.c lock_release) and a
// ZL press toggles nothing of Sora's. It is taken back once none of the above holds AND ZL is let go (a ZL held from
// the give-back keeps Link's shield up until released: the exe's held-on block would else drop it mid-hold).
// This mirrors the combo's Y give-back while Link is busy (sora_totk_combo.h verb_busy, s319 rev2 N2).
//
// LoK has no answer here (BotW's ZL is never TotK's while Sora is on): the rule is the user's own (s320).
// VERIFIED: the verb numbers + names = TotK 1.4.3's name table at main+0x36370b8 (D:/SoraBotW/sb/s318/totk/ghidra/
// verbs143.txt). GUESS: WHICH of those verbs TotK gives Link in each shield move (no save / run has shown a shield move
// with the lock-on route on: ZL never reached TotK); every give-back logs the verb that caused it, so a hand test shows
// the real ones.
// Hold (USER s321, morning answer: "hold zl - totk"; LoK has no rule here): a ZL TAP stays Sora's lock-on (toggled at the
// press, as before); ZL HELD for TOTK_SORA_ZLHOLD ms (default 500) goes to TotK (Sora's lock is let go), so Link can
// raise his shield / start a shield surf (hold ZL, jump, A) from free play; taken back once ZL is let go. GUESS: TotK
// raises the shield from a ZL that was already down when the block lifted (zlback s320 saw a held ZL keep verb 65).
//
// (s324 tfix) MEASURED, that GUESS is wrong: the exe keeps a button blocked while it was held when blocked
// (runtime/sora_input_win.c sora_input_game_read: g_sticky, "a block that ends mid-press never lets the game see a fresh
// press"), so a ZL held from Sora's own press stays kept from TotK until it is let go, give-back or not. Runs s324 z1
// (tk_dl_para) + s321 rollfix z1a: the hold rule fired ("ZL held (shield)") and Link stayed in verb 40 Wait (no 65
// LockOnWait, no shield); a ZL pressed AFTER a give-back (during Fuse / Ultrahand) reached TotK at once (verb 65).
// The pass (TOTK_SORA_ZLBACK_PASS): while ZL is TotK's and the exe's held-on part still keeps the held ZL from it
// (the pad's `blocked` has ZL), ZL is handed to TotK through sora_totk_inject (after the block: a fresh press for TotK,
// it saw ZL up), renewed every update for ZLB_PASS_READS reads, so it lasts while ZL is held and ends <= that many reads
// after ZL is let go. GUESS / edge: sora_totk_inject has ONE pending slot (a new call replaces the old): another module's
// tap in the same updates (abilcmd's L, savept's +, moves' / kh2glide's X) is cut short or cuts the pass for a read.
//
// Settings (sora_totk_cfg: env, else totk.ini without "TOTK_"): TOTK_SORA_ZLBACK=0|1 (default ZLBACK_DEFAULT 1 = the
// user's decision; 0 = ZL always Sora's while the lock-on runs, exactly the driver before this file),
// TOTK_SORA_ZLBACK_LOG=0|1 (default 1: one line per give-back / take-back), TOTK_SORA_ZLHOLD=<ms> (default 500; 0 = no
// hold rule: a held ZL stays Sora's, as s320), TOTK_SORA_ZLBACK_PASS=0|1 (s324 tfix, default ZLPASS_DEFAULT; 0 = no
// inject, exactly the driver before s324: a held ZL given back stays kept from TotK until it is pressed again).
//
// Host test: tools/sora/driver/zlback_test.c (SORA_ZLB_HOST: the pure part only, no game calls).
#pragma once
#include <stdbool.h>
#include <stdint.h>

#ifndef ZLBACK_DEFAULT
#define ZLBACK_DEFAULT 1   // (user s320: "Give ZL back during Link's abilities")
#endif
#ifndef ZLPASS_DEFAULT
#define ZLPASS_DEFAULT 1   // (s324 tfix: the held ZL handed to TotK by inject; new, OFF until the main session's lab)
#endif
#define ZLB_PASS_READS 4   // game pad reads per renewal (~2 per update, s319): 2 updates of margin

// ---- the pure rules (no game: zlback_test.c)
// a shield move of Link's own (TotK 1.4.3 verb numbers, main+0x36370b8; which ones each move uses = GUESS)
static const char *zlb_shield_verb(int v) {
    switch (v) {
    case 30: return "Surf";
    case 65: return "LockOnWait";
    case 66: return "LockOnMove";
    case 120: return "Parry";
    case 160: return "InterruptGuard";
    case 161: return "InterruptGuardAndRiposte";
    case 162: return "InterruptGuardBreak";
    case 163: return "InterruptGuardBreakShieldDrop";
    case 164: return "InterruptGuardJustRepelled";
    case 165: return "InterruptGuardJustRepelledWeaponDrop";
    case 209: return "LockOnFrontMove";
    case 210: return "LockOnBackMove";
    case 248: return "GuardKeep";
    default: return NULL;
    }
}
#define ZLB_VERB_ABILITY 61   // UseSpecialPower

typedef struct {
    bool given;          // ZL is TotK's now (this update's block leaves it out)
    bool press_totk;     // the gate in force while the latest pad read was made: a ZL press in it was TotK's, not Sora's
    const char *why;     // what gave it back (the ability / the verb's name / "ZL still held")
    unsigned gives, takes;
} ZlBack;

// one update, after this update's pad read. on = the key, ability = Link's ability busy flag (abilcmd), verb = Link's
// action verb, zl_held = ZL held on the pad now. Returns +1 on a give-back, -1 on a take-back, 0 no change.
// hold_s = how long ZL has been held without a break, hold_min = the hold rule's threshold (s; <= 0 = no hold rule).
static int zlb_step(ZlBack *z, bool on, bool ability, int verb, bool zl_held, float hold_s, float hold_min) {
    z->press_totk = z->given;   // (the read just made ran under last update's block)
    const char *sv = zlb_shield_verb(verb);
    const char *why = !on ? NULL : ability ? "Link's ability in use" : verb == ZLB_VERB_ABILITY ? "UseSpecialPower" : sv;
    if (!why && on && zl_held && hold_min > 0 && hold_s >= hold_min) why = "ZL held (shield)";   // (user s321)
    if (!why && on && z->given && zl_held) why = "ZL still held";   // (hold: taken back only once ZL is let go)
    bool was = z->given;
    z->given = why != NULL;
    if (z->given) z->why = why;
    if (z->given && !was) return z->gives++, 1;
    if (!z->given && was) return z->takes++, -1;
    return 0;
}
// a rest (event, load, menu, Sora not drawn): no block at all then, the gate starts over
static void zlb_reset(ZlBack *z) { z->given = z->press_totk = false, z->why = NULL; }
// (s324 tfix) hand ZL to TotK this update? on = the pass key, given = after this update's zlb_step, zl_held = ZL down
// in the newest read, zl_kept = the newest read kept ZL from the game (the pad's `blocked`: the exe's held-on part, since
// a given ZL is not in the driver's mask)
static bool zlb_pass(bool on, bool given, bool zl_held, bool zl_kept) { return on && given && zl_held && zl_kept; }

#ifndef SORA_ZLB_HOST
// =====================================================================================================================
// The game glue (sora_totk_target.h calls these; g_pad / g_verb / g_verb_busy_extra are sora_totk.c's + the combo's)
static int g_zlb_on = ZLBACK_DEFAULT, g_zlb_log = 1, g_zlb_hold_ms = 500;
static ZlBack g_zlb;
static double g_zlb_down_t = -1;   // world s when ZL went down (-1 = up)
static int g_zlb_pass_on = ZLPASS_DEFAULT;   // (s324 tfix) TOTK_SORA_ZLBACK_PASS
static void (*g_zlb_inject)(uint64_t, int);  // exe sora_totk_inject (NULL: an older exe = no pass, logged)
static unsigned g_zlb_pass_n, g_zlb_passes;  // updates of the pass in progress (0 = none), passes started

static void zlb_init(bool lok_route) {
    const char *e;
    if ((e = sora_totk_cfg("TOTK_SORA_ZLBACK")) && *e) g_zlb_on = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_ZLBACK_LOG")) && *e) g_zlb_log = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_ZLHOLD")) && *e) g_zlb_hold_ms = atoi(e) < 0 ? 0 : atoi(e) > 5000 ? 5000 : atoi(e);
    if ((e = sora_totk_cfg("TOTK_SORA_ZLBACK_PASS")) && *e) g_zlb_pass_on = *e != '0';
    if (!lok_route) return;   // (ZL is never blocked on the other routes: nothing to give back)
    LOG("zlback %s: %s", g_zlb_on ? "ON" : "off",
        g_zlb_on ? "ZL goes to TotK while Link uses an ability (verb 61 / the ability busy flag) or does a shield move "
                   "(Surf, LockOn*, GuardKeep, Parry, InterruptGuard*) or ZL is held (shield), back to Sora's lock-on once that ends and ZL is let go"
                 : "ZL is Sora's lock-on whenever it runs (TOTK_SORA_ZLBACK=1 = TotK's during Link's abilities / shield moves)");
    if (g_zlb_on && g_zlb_pass_on) {   // (s324 tfix)
        g_zlb_inject = (void (*)(uint64_t, int))(void *)GetProcAddress(GetModuleHandleA(NULL), "sora_totk_inject");
        if (!g_zlb_inject) g_zlb_pass_on = 0;
        LOG("zlback pass %s", g_zlb_inject ? "ON: a held ZL given to TotK is handed over by inject while the exe's held-on block still keeps it"
                                           : "off: this exe has no sora_totk_inject");
    } else if (g_zlb_on)
        LOG("zlback pass off (TOTK_SORA_ZLBACK_PASS=1 = hand a held ZL to TotK when it is given back mid-hold)");
}
// the step (tgt_block, inside combo_tick after its pad read). Returns true while ZL is TotK's. *release = Sora's lock
// is to be let go now (a give-back)
static bool zlb_tick(bool *release) {
    *release = false;
    bool zl = g_pad_ok && (g_pad.held & (1ull << 8));
    double now = sora_totk_world_s();
    if (!zl) g_zlb_down_t = -1;
    else if (g_zlb_down_t < 0 || now < g_zlb_down_t) g_zlb_down_t = now;
    int ev = zlb_step(&g_zlb, g_zlb_on != 0, g_verb_busy_extra, g_verb, zl, zl ? (float)(now - g_zlb_down_t) : 0.0f, g_zlb_hold_ms / 1000.0f);
    if (ev > 0) *release = true;
    if (ev && g_zlb_log)
        LOG("zlback: ZL %s (%s; verb %d, ZL %s) at world %.2f s [gives %u takes %u]", ev > 0 ? "to TotK" : "back to Sora's lock-on",
            ev > 0 ? g_zlb.why : "ability / shield move over", g_verb, g_pad_ok && (g_pad.held & (1ull << 8)) ? "held" : "up",
            sora_totk_world_s(), g_zlb.gives, g_zlb.takes);
    // (s324 tfix) the pass: the exe still keeps the held ZL from TotK (its held-on part) -> inject it for TotK
    if (zlb_pass(g_zlb_pass_on != 0, g_zlb.given, zl, g_pad_ok && (g_pad.blocked & (1ull << 8)))) {
        g_zlb_inject(1ull << 8, ZLB_PASS_READS);
        if (!g_zlb_pass_n++ && g_zlb_log)
            LOG("zlback: pass: ZL handed to TotK (held, kept by the exe's held-on block; %s; verb %d) at world %.2f s [passes %u]",
                g_zlb.why ? g_zlb.why : "?", g_verb, now, ++g_zlb_passes);
    } else if (g_zlb_pass_n) {
        if (g_zlb_log) LOG("zlback: pass over after %u updates (ZL %s; verb %d) at world %.2f s", g_zlb_pass_n, zl ? "held" : "up", g_verb, now);
        g_zlb_pass_n = 0;
    }
    return g_zlb.given;
}
static void zlb_rest(void) {
    if (g_zlb.given && g_zlb_log) LOG("zlback: reset (combo resting: no block at all), world %.2f s", sora_totk_world_s());
    zlb_reset(&g_zlb);
    g_zlb_down_t = -1;
    g_zlb_pass_n = 0;   // (s324 tfix: no renewal in a rest; a pending inject ends by itself within ZLB_PASS_READS reads)
}
#endif
