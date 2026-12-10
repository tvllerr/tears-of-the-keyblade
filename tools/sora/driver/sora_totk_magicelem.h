// Sora in TotK (Tears of the Keyblade), s322 helper `magicelem`: Blizzard freezes and Thunder shocks enemies the way
// Legend of Kairi does (sw-a41 runtime/sora_mgelem.h, the user's s288 "Turn it on": ON there), with TotK's OWN freeze /
// shock. Included once by sora_totk_flinch.h (game thread only). Report: D:/SoraBotW/recon/s322/S322_HELPER_MAGICELEM.md.
//
// LoK (sora.c spell_hit): after a Blizzard / Thunder hit's damage, mgelem_hit sends BotW's own element reaction to the
// enemy (linkpos_enemy_element: react(this, 3 ice / 4 electric) = what an Ice / Shock Arrow does). The damage itself
// carries no element (ah_thunder_dmg f40 = 0). Every enemy BotW never freezes / shocks ignores it (BotW's data decides:
// bosses, big ones), the freeze / shock length and the frozen enemy's next hit (BotW's ice break) are BotW's own. No size
// rule of its own. Fire is not part of mgelem. Thunder's KH2 pop (the lift) is airhold's and stays as it is.
//
// TotK: the same thing through the enemy's own condition unit (VERIFIED static, Ghidra on TotK 1.4.3, scratch
// sb/s322/magicelem/ghidra; VERIFIED live s322 me_thu3 / me_bli2). [[actor +0x228] +0x1a8] = the condition component
// (main+0x19527e0), +0x140 count, +0x148 units of 0x100 B; its update main+0x2ff5d0 runs each unit's main+0x322450:
//   unit +0x20 = REQUEST bits: bit 2 = freeze (main+0x322450 -> unit +0x2c |= 8 Frozen, +0x28 |= 1), bit 1 = electric
//   shock (main+0x325aa4 -> +0x2c |= 2 ElectricShock, +0x28 |= 0x40, +0x38 kind 6). The game takes a request the next
//   update (MEASURED: +0x20 back to 0 one update later) and gates it with the actor's own params ([[unit+0x18]+0x150]
//   ConditionParam: e.g. +0x67d may-shock; already frozen / shocked; Enemy_Base: ElectricShockDuration 60, FrozenDuration
//   900, FrozenBreakDamageRate 3.0, ForbidFrozenBreakDuration 10). The interrupt pick (main+0x616e7c) then plays
//   InterruptParalyze 0xa9 / InterruptFrozen 0xa8 / InterruptFrozenBreak 0xbd when the actor's InterruptSeqParam allows.
//   The same unit state is what TotK's own chemistry (ice / electric contact) sets.
// An attack's element (AttackType 12, info +0x70 element bits) does NOT shock / freeze (MEASURED s322 me_elec1, me_thu2,
// me_bli1: no condition): it only shades the damage. So, as LoK, the hit stays plain and the element goes on its own.
// ORDER (LoK: damage first, then the element): the request goes out only once the hit has LANDED (the enemy's life
// dropped; Sora's hits are queued and delivered by the exe later in the update). Sent before, the queued hit itself
// broke the fresh ice (x3: MEASURED me_bli2 life 15 -> 0 from a 10 hit) - not LoK.
// LIVE s322 (Soldier Construct, life 15; logs sb/s322/magicelem/fights me_dbli / me_dthu, request 0.37 s after the hit):
//   freeze: state 0x8, verb 0xa8 InterruptFrozen, BUT life 14 -> 4 in the same update and the ice breaks the next update
//   (event +0x28 bit 2) - frozen ~0.1 s; shock: state 0x2, BUT life 14 -> 0 at once. That damage is TotK's own condition
//   damage (main+0x327968, run by the damage step main+0x300a30 with the actor's own condition component [lc+0x1908]),
//   not Sora's hit. LoK's BotW react has no such damage that we know of (GUESS) -> the key stays OFF (ME_DEFAULT 0).
//
// Settings (sora_totk_cfg: env, else totk.ini), read once:
//   TOTK_SORA_MAGICELEM=0|1 (default ME_DEFAULT; 0 = exactly the hits before: no request, no reads)
//   TOTK_SORA_ME_LOG=0|1 (default 0, LoK's mgelemlog): one line per request + the enemy's watch (verb, life, the condition
//     unit, the highest point over the hit for Thunder's lift) for TOTK_SORA_ME_FOLLOW updates (default ME_FOLLOW).
//   TOTK_SORA_ME_NODMG=0|1 (default ME_NODMG_DEFAULT, s323): no TotK start damage on our freeze / shock, and Blizzard
//     freezes through TotK's chemistry so the ice lasts (below). 0 = the s322 0.1.0-alpha behaviour.
//   TOTK_SORA_ME_ICEX3=0|1 (default ME_ICEX3_DEFAULT, s324 t013c): Sora's hit on a frozen enemy breaks the ice with TotK's
//     own frozen-hit bonus (FrozenBreakDamageRate, Enemy_Base 3.0), as LoK's hits get BotW's: the exe (runtime/sora_hit_win.c
//     icex3_mark, rules runtime/sora_icex3_core.h) sets TotK's FrozenBreak event right before the enemy's Life update when
//     TotK's own frozen-update rule says the hit breaks the ice; TotK's Life update then adds the bonus itself. Any ice
//     (ours or TotK's own). Armed every player update through sora_totk_icex3_set (an exe without it: logged, nothing).
//     0 = exactly as before (the plain thaw below for our ice, no bonus).
//   TEST AIDS (never for players): TOTK_SORA_ME_TEST_BLADE=ice1|thunder1 = the first blade hit only; TOTK_SORA_ME_DIAG=<updates> - the condition unit's changes word by word after a request; TOTK_SORA_ME_TEST_BLADE=ice|thunder - the blade's hits carry that element too (to watch
//     a frozen enemy's next hit with small blade damage); TOTK_SORA_ME_TEST_DELAY=<updates> between the landing and the
//     request (to tell the request's own effects from the hit's).
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#ifndef ME_DEFAULT
#define ME_DEFAULT 1   // (user s322 7:40 pm: ON as it is, TotK's own condition damage included; tune after the usage reset: block the extra damage + keep the ice, recon/s322/S322_HELPER_MAGICELEM.md)
#endif
#ifndef ME_NODMG_DEFAULT
#define ME_NODMG_DEFAULT 1   // (s323 magicelem2: TOTK_SORA_ME_NODMG, below; ON = the user's s323 call after the live PASS)
#endif
#ifndef ME_ICEX3_DEFAULT
#define ME_ICEX3_DEFAULT 1   // (s324 t013c: TOTK_SORA_ME_ICEX3; ON after the main lab PASS: ice break #1, life 14 -> 11, verb 0xbd)
#endif
#define ME_ICE 1        // Blizzard (LoK BotW element 3)
#define ME_ELECTRIC 2   // Thunder (LoK BotW element 4)
// the flinch "kind" carries the element in bits 24..28 (next to sora_totk_hitreact.h's HR_TAG 0x1000 / HR_TYPE bits 16..20)
#define ME_ELEM(e) (((e) & 0x1f) << 24)
#define ME_ELEM_OF(kind) (((kind) >> 24) & 0x1f)
#define ME_REQ_FREEZE 4u   // condition unit +0x20 request bits (main+0x322450 / main+0x325aa4)
#define ME_REQ_SHOCK 2u
#define ME_LAND_WAIT 45    // updates a request waits for its hit to land (the exe's queue keeps a hit 30: KEEP_UPDATES)
#define ME_TAKE_WAIT 4     // updates the game has to take a request before it is cleared again (MEASURED: it takes 1)

// ---- s323 magicelem2 (user s323: "block TotK's extra freeze/shock damage, keep the ice like LoK"): TOTK_SORA_ME_NODMG.
// LoK sends BotW's react(ice / electric) after Sora's damage and that reaction adds no life loss of its own: Sora's spell
// damage is the only damage; BotW's ice lasts its own time and the next hit breaks it with BotW's own frozen-hit bonus.
// In TotK the condition START adds damage: main+0x327968 (run by the damage step main+0x300a30 when [lc+0x1780] bit 21)
// adds, for a unit whose THIS-update event (+0x28) has bit 0 (became frozen; kind +0x38 0) the actor's own frozen damage
// (FUN main+0x1cb8d04 of a param object; info flag 0x8000), gated by lc+0x1780 BIT 15; and for event bit 6 (became shocked,
// kind 6) a level (+0xee) x rate (+0xb8) amount (info flag 0x400), gated by lc+0x1780 BIT 10 (VERIFIED static, Ghidra
// TotK 1.4.3, sb/s323/magicelem2/ghidra out/c79.c + dstep.c). Both run only on the event update (one-shot).
// lc = the life component [[actor+0x228]+0x2f8] (TOTK_HOOKS_MAP "Life"), its +0x1220 = the actor (checked before a write).
// So: when OUR request goes out, the gate bit of that element is cleared on that enemy's lc, and put back ME_NODMG_HOLD
// updates after the game took the request (or at once when it never takes it). Real TotK ice / shock (chemistry, arrows)
// on the same enemy in that ~0.1 s window would also deal no start damage (accepted). Key 0 = exactly the s322 calls.
// THE ICE (same key): a freeze asked on the condition unit alone thaws the very next update (MEASURED s323 m2_bli1..3:
// event 0x4 thaw, no FrozenBreak, no hit). Its writer (DR0 watch on unit +0x2c, s323 m2_watch1) is the frozen update
// main+0x3004a0 (from the per-actor calc main+0x2f9910): it thaws when the chemistry context (FUN main+0x3257c8, ctx
// +0x290 bit 1 = an element in chemical state 1 = cold) says the actor is not frozen, besides the FrozenDuration (unit
// +0x60 / +0x64 countdown, 900) and the hit break (forbid timer +0x74 / +0x78 = 10, then a damage-type hit -> event bit
// 1 FrozenBreak). LoK's react(ice) is BotW's chemical freeze, so Blizzard now asks the CHEMISTRY to freeze (me_chem
// below: the element's own freeze request byte) and TotK's own condition path freezes from that (VERIFIED live s323
// m2_fonly: state 0x8, +0x64 counting down, still frozen 15 s later, life only Sora's 10). Thunder stays on the unit
// request (a shock has no chemistry check: MEASURED m2_thu1 shocked ~2 s = ElectricShockDuration 60, 0xa9).
#define ME_LC_GATE 0x1780u
#define ME_GATE_FREEZE (1u << 15)
#define ME_GATE_SHOCK (1u << 10)
#define ME_NODMG_HOLD 3    // updates after the take before the gate bit goes back (the damage step runs in the take's update)
static uint32_t me_gate_bit(int elem) { return elem == ME_ICE ? ME_GATE_FREEZE : elem == ME_ELECTRIC ? ME_GATE_SHOCK : 0; }

static int g_me_on = -1;   // -1 = not read yet
// LoK mgelem_hit's rule (pure): spell 1 Blizzard -> ice, 2 Thunder -> electric, else none (Fire / Cure / Magnet / Reflect)
static int me_elem_for(int spell) { return spell == 1 ? ME_ICE : spell == 2 ? ME_ELECTRIC : 0; }
static uint32_t me_req_bit(int elem) { return elem == ME_ICE ? ME_REQ_FREEZE : elem == ME_ELECTRIC ? ME_REQ_SHOCK : 0; }
// (s323 NODMG ice) a freeze sent through the chemistry (me_chem): its "request" for me_req_step = still pending there
static uint32_t me_chem_req(int pending, uint32_t bit) { return pending > 0 ? bit : 0; }
// (s323 NODMG ice, pure) Sora's next landed hit on the ice WE made thaws it, once TotK's own ForbidFrozenBreak timer
// (unit +0x78, 10 updates from the freeze) has run out: 1 = thaw now. See me_tick's "ice break".
static int me_icebreak(int ours, int32_t life_before, int32_t life_now, float forbid_left) {
    return ours && life_now >= 0 && life_now < life_before && forbid_left <= 0.0f;
}

// One request's steps (pure; host test): wait for the hit to land, write the bit, see the game take it.
enum { MER_IDLE, MER_LAND, MER_SENT };
enum { MEA_NONE, MEA_SET, MEA_CLEAR, MEA_TAKEN, MEA_NOLAND };
// delay: TEST AID updates after the landing (0 = at once). (s323 NODMG) gate = the lc gate bit WE cleared (0 = none
// pending), hold = updates left before it goes back
typedef struct { int phase, wait, elem, delay; int32_t life0; uint32_t gate; int hold; } MeReq;
static void me_req_start(MeReq *r, int elem, int32_t life_at_hit) {
    r->phase = me_req_bit(elem) ? MER_LAND : MER_IDLE, r->wait = ME_LAND_WAIT, r->elem = elem, r->life0 = life_at_hit, r->delay = 0;
    r->gate = 0, r->hold = 0;
}
// (s323 NODMG, pure) after this update's me_req_step action: 1 = put the cleared gate bit back now. A gate is only
// pending after the driver cleared it at MEA_SET (r->gate). Taken: back ME_NODMG_HOLD updates later; never taken: at once.
static int me_gate_step(MeReq *r, int act) {
    if (!r->gate) return 0;
    if (act == MEA_CLEAR) return 1;
    if (act == MEA_TAKEN) { r->hold = ME_NODMG_HOLD; return 0; }
    if (r->phase == MER_IDLE && r->hold > 0) return --r->hold == 0;
    return 0;
}
// life = the enemy's life now, req = its unit's +0x20 now; returns the action for this update
static int me_req_step(MeReq *r, int32_t life, uint32_t req) {
    uint32_t bit = me_req_bit(r->elem);
    if (r->phase == MER_LAND) {
        if (life < r->life0 && r->delay > 0) return r->delay--, r->life0 = life + 1, MEA_NONE;   // (TEST AID delay)
        if (life < r->life0) return r->phase = MER_SENT, r->wait = ME_TAKE_WAIT, MEA_SET;   // landed: LoK's order
        if (--r->wait <= 0) return r->phase = MER_IDLE, MEA_NOLAND;
        return MEA_NONE;
    }
    if (r->phase == MER_SENT) {
        if (!(req & bit)) return r->phase = MER_IDLE, MEA_TAKEN;
        if (--r->wait <= 0) return r->phase = MER_IDLE, MEA_CLEAR;   // never taken (gone / not an actor that freezes)
        return MEA_NONE;
    }
    return MEA_NONE;
}

#ifndef SORA_ME_HOST
// ---- the driver part
#include <windows.h>

typedef int (*me_read_fn)(uint64_t a, void *out, uint32_t n);
typedef int (*me_write_fn)(uint64_t a, const void *in, uint32_t n);
#define ME_FOLLOW 450   // updates an element hit is watched with TOTK_SORA_ME_LOG (~15 s at TotK's 30)
#define ME_ICE_FOLLOW 960   // (s323) updates our ice is watched for Sora's breaking hit (FrozenDuration 900 + a margin)
#define ME_NW 6
static struct {
    int log, follow, test_blade, test_once, test_delay, nodmg, diag, icex3;
    me_read_fn rd;
    me_write_fn wr;
    void (*ixset)(int);                          // (s324 t013c) the exe's sora_totk_icex3_set / _count, NULL = an older exe
    unsigned (*ixcount)(int32_t *, int32_t *);
    unsigned ixseen;
    unsigned set[2], taken[2], cleared, noland, gated[2], gate_back, gate_no, icebreaks;
    struct {
        uint64_t actor, lc; uint32_t id; int left, dleft, chem, ice; MeReq rq; uint32_t snap[64];
        uint32_t v, cn, u20, u2c; uint64_t cm; int32_t life; float y0, ymax; double t0; char name[40];
    } w[ME_NW];
} MEL;

static void me_init(void) {
    if (g_me_on >= 0) return;
    const char *e = sora_totk_cfg("TOTK_SORA_MAGICELEM");
    g_me_on = e && *e ? *e != '0' : ME_DEFAULT;
    e = sora_totk_cfg("TOTK_SORA_ME_LOG");
    MEL.log = e && *e && *e != '0';
    e = sora_totk_cfg("TOTK_SORA_ME_FOLLOW");
    MEL.follow = e && *e ? atoi(e) : ME_FOLLOW;
    if (MEL.follow < ME_LAND_WAIT + ME_TAKE_WAIT) MEL.follow = ME_LAND_WAIT + ME_TAKE_WAIT;
    e = sora_totk_cfg("TOTK_SORA_ME_TEST_BLADE");
    MEL.test_blade = !e || !*e ? 0 : (*e == 'i' || *e == 'I') ? ME_ICE : (*e == 't' || *e == 'T' || *e == 'e' || *e == 'E') ? ME_ELECTRIC : 0;
    MEL.test_once = MEL.test_blade && strchr(e, '1') != NULL;   // (ice1 / thunder1: the first blade hit only, s323: the next hit plain)
    e = sora_totk_cfg("TOTK_SORA_ME_TEST_DELAY");   // (TEST AID: updates between the landing and the request)
    MEL.test_delay = e && *e ? atoi(e) : 0;
    e = sora_totk_cfg("TOTK_SORA_ME_NODMG");   // (s323: no TotK start damage on our freeze / shock)
    MEL.nodmg = e && *e ? *e != '0' : ME_NODMG_DEFAULT;
    e = sora_totk_cfg("TOTK_SORA_ME_DIAG");   // (TEST AID: per-update word diff of the condition unit after a request)
    MEL.diag = e && *e ? atoi(e) : 0;
    HMODULE exe = GetModuleHandleA(NULL);
    MEL.rd = (me_read_fn)(void *)GetProcAddress(exe, "sora_totk_mem_read");
    MEL.wr = (me_write_fn)(void *)GetProcAddress(exe, "sora_totk_mem_write");
    e = sora_totk_cfg("TOTK_SORA_ME_ICEX3");   // (s324 t013c: TotK's frozen-hit bonus on Sora's breaking hit)
    MEL.icex3 = e && *e ? *e != '0' : ME_ICEX3_DEFAULT;
    MEL.ixset = (void (*)(int))(void *)GetProcAddress(exe, "sora_totk_icex3_set");
    MEL.ixcount = (unsigned (*)(int32_t *, int32_t *))(void *)GetProcAddress(exe, "sora_totk_icex3_count");
    if (MEL.icex3 && !MEL.ixset) LOG("magicelem: icex3 off: the exe lacks sora_totk_icex3_set (an exe before s324 t013c)");
    else LOG("magicelem: icex3 %s (TOTK_SORA_ME_ICEX3): %s", MEL.icex3 ? "ON" : "off",
             MEL.icex3 ? "Sora's hit on a frozen enemy breaks the ice with TotK's own frozen-hit bonus (Legend of Kairi: BotW's)"
                       : "no frozen-hit bonus (our ice: the plain thaw on Sora's next hit)");
    if (!MEL.ixset) MEL.icex3 = 0;
    if (g_me_on && (!MEL.rd || !MEL.wr)) {
        LOG("magicelem: off: the exe lacks %s%s", MEL.rd ? "" : "sora_totk_mem_read ", MEL.wr ? "" : "sora_totk_mem_write");
        g_me_on = 0;
        return;
    }
    if (g_me_on)
        LOG("magicelem: ON (TOTK_SORA_MAGICELEM, Legend of Kairi's mgelem): a landed Blizzard hit asks the enemy's own condition "
            "unit to freeze, a Thunder hit to shock (TotK's own rules: who can, how long, the frozen enemy's next hit)%s%s",
            MEL.log ? "; per-hit watch on (TOTK_SORA_ME_LOG)" : "",
            MEL.test_blade ? (MEL.test_blade == ME_ICE ? "; TEST AID: blade hits freeze too" : "; TEST AID: blade hits shock too") : "");
    if (g_me_on)
        LOG("magicelem: nodmg %s (TOTK_SORA_ME_NODMG): %s", MEL.nodmg ? "ON" : "off",
            MEL.nodmg ? "our freeze / shock adds no TotK start damage (Legend of Kairi: Sora's spell damage is the only damage; the ice "
                        "lasts TotK's own time through TotK's chemical freeze, Sora's next landed hit thaws it; no frozen-hit bonus yet)"
                      : "TotK adds its own freeze / shock start damage (Tears 0.1.0-alpha)");
    else LOG("magicelem: off (TOTK_SORA_MAGICELEM=0): Blizzard / Thunder hits freeze / shock nothing (Tears before s322)");
}
// (magic.h spell_hit, after airhold's pre hook) the flinch kind of a spell's hit with its element (key off: kind as is)
static int me_spell_kind(int spell, int kind) {
    me_init();
    int el = me_elem_for(spell);
    return g_me_on > 0 && el ? kind | ME_ELEM(el) : kind;
}

static uint32_t me_verb(uint64_t actor) {   // (sora_totk_hitreact.h hr_verb's read)
    uint64_t a = 0, b = 0, as = 0;
    uint32_t v = ~0u;
    if (!MEL.rd(actor + 0x228, &a, 8) || !a || !MEL.rd(a + 0x158, &b, 8) || !b || !MEL.rd(b + 0x1f0, &as, 8) || !as ||
        !MEL.rd(as + 0x28, &v, 4))
        return ~0u;
    if (v == 0x11c && !MEL.rd(as + 0x4c, &v, 4)) return ~0u;
    return v;
}
static const char *me_verb_name(uint32_t v) {   // (D:/SoraBotW/sb/s318/totk/ghidra/verbs143.txt)
    switch (v) {
    case 0x63: return "BreakFrozen"; case 0xa7: return "InterruptCombust"; case 0xa8: return "InterruptFrozen";
    case 0xa9: return "InterruptParalyze"; case 0xbd: return "InterruptFrozenBreak"; case 0xe3: return "FrozenInIce";
    case 0x105: return "InterruptShock"; case 0x109: return "InterruptDownDamage";
    default: return hr_verb_name(v);
    }
}
// the actor's condition unit 0 (0 = none) + the unit count; and the OR of the units' this-update event masks (+0x28)
static uint64_t me_unit(uint64_t actor, uint32_t *count, uint64_t *mask) {
    uint64_t c = 0, arr = 0, m = 0;
    uint32_t n = 0;
    *count = 0, *mask = 0;
    if (!MEL.rd(actor + 0x228, &c, 8) || !c || !MEL.rd(c + 0x1a8, &c, 8) || !c || !MEL.rd(c + 0x140, &n, 4) || !n || n > 16 ||
        !MEL.rd(c + 0x148, &arr, 8) || !arr)
        return 0;
    *count = n;
    for (uint32_t i = 0; i < n; i++)
        if (MEL.rd(arr + 0x100ull * i + 0x28, &m, 8)) *mask |= m;
    return arr;
}
static float me_y(uint64_t actor) {
    float y = 0;
    return MEL.rd(actor + 0x2b4 + 4, &y, 4) ? y : 0;
}
static const char *me_el_name(int el) { return el == ME_ICE ? "Blizzard (freeze)" : el == ME_ELECTRIC ? "Thunder (shock)" : "?"; }
// (s323 NODMG) the actor's life component, 0 = none or not this actor's ([[actor+0x228]+0x2f8], its +0x1220 = the actor)
static uint64_t me_lc(uint64_t actor) {
    uint64_t c = 0, lc = 0, back = 0;
    if (!MEL.rd(actor + 0x228, &c, 8) || !c || !MEL.rd(c + 0x2f8, &lc, 8) || !lc || !MEL.rd(lc + 0x1220, &back, 8) || back != actor)
        return 0;
    return lc;
}
// (s323 NODMG) MEA_SET with the key on: clear this element's start-damage gate on the enemy's lc (remembered in rq.gate)
static void me_gate_clear(int i) {
    MeReq *r = &MEL.w[i].rq;
    uint32_t bit = me_gate_bit(r->elem), g = 0;
    uint64_t lc = me_lc(MEL.w[i].actor);
    r->gate = 0;
    if (!lc || !MEL.rd(lc + ME_LC_GATE, &g, 4)) {
        MEL.gate_no++;
        LOG("magicelem: %s id %u: nodmg: no life component found: TotK's start damage NOT blocked", MEL.w[i].name, MEL.w[i].id);
        return;
    }
    if (!(g & bit)) {   // (this actor takes no such start damage anyway: nothing to block, nothing to put back)
        if (MEL.log) LOG("magicelem: %s id %u: nodmg: lc +0x1780 = %#x has no bit %#x: no start damage to block", MEL.w[i].name, MEL.w[i].id, g, bit);
        return;
    }
    uint32_t v = g & ~bit;
    if (!MEL.wr(lc + ME_LC_GATE, &v, 4)) {
        MEL.gate_no++;
        LOG("magicelem: %s id %u: nodmg: lc +0x1780 not written: TotK's start damage NOT blocked", MEL.w[i].name, MEL.w[i].id);
        return;
    }
    r->gate = bit, r->hold = 0, MEL.w[i].lc = lc, MEL.gated[r->elem == ME_ICE ? 0 : 1]++;
    if (MEL.log) LOG("magicelem: %s id %u: nodmg: lc +0x1780 %#x -> %#x (start damage gate %#x off until the take)", MEL.w[i].name, MEL.w[i].id, g, v, bit);
}
// (s323 NODMG) put the cleared gate bit back (the same lc of the same actor only; an enemy that is gone keeps nothing)
static void me_gate_back(int i, const char *why) {
    MeReq *r = &MEL.w[i].rq;
    uint32_t g = 0;
    if (!r->gate) return;
    uint32_t bit = r->gate;
    r->gate = 0, r->hold = 0;
    if (me_lc(MEL.w[i].actor) != MEL.w[i].lc || !MEL.rd(MEL.w[i].lc + ME_LC_GATE, &g, 4)) {
        LOG("magicelem: %s id %u: nodmg: gate %#x not put back (%s): its life component is gone", MEL.w[i].name, MEL.w[i].id, bit, why);
        return;
    }
    uint32_t v = g | bit;
    if (MEL.wr(MEL.w[i].lc + ME_LC_GATE, &v, 4)) MEL.gate_back++;
    else LOG("magicelem: %s id %u: nodmg: gate %#x NOT put back (%s): write failed", MEL.w[i].name, MEL.w[i].id, bit, why);
    if (MEL.log) LOG("magicelem: %s id %u: nodmg: lc +0x1780 %#x -> %#x (gate back: %s)", MEL.w[i].name, MEL.w[i].id, g, v, why);
}
// (s323, TOTK_SORA_ME_LOG) the condition unit's timer words +0x58..+0x7c as floats (freeze / shock timers: GUESS which)
static void me_log_timers(int i, uint64_t u, const char *when) {
    float t[10] = {0};
    if (!u || !MEL.rd(u + 0x58, t, sizeof t)) return;
    LOG("magicelem: %s id %u: unit timers %s: +58 %.2f +5c %.2f +60 %.2f +64 %.2f +68 %.2f +6c %.2f +70 %.2f +74 %.2f +78 %.2f +7c %.2f",
        MEL.w[i].name, MEL.w[i].id, when, t[0], t[1], t[2], t[3], t[4], t[5], t[6], t[7], t[8], t[9]);
}

#ifdef SORA_TOTK_NET
#include "sora_totk_netesync_core.h"   // (TES_NOELEM_DEFAULT)
// (s327 flinchclass, co-op build) TOTK_SORA_NET_ESNOELEM=1: LoK sora_mgelem.h mgelem_puppet_ (s289 COOPCHECK): an enemy that
// is a PUPPET here (another game owns its brain: the exe's sora_totk_ai_puppet, the table sora_totk_netesync.h keeps) gets no
// element reaction here, and none is sent to its owner (LoK adds no net message: friends see the damage, not the ice / shock).
// Tears has no hit claim (LoK's mgelemclaim), so a puppet hit is always a puppet hit. Off (default) / single player = no call.
static int me_puppet_skip(const SoraTotkEnemy *e, int elem) {
    static int on = -1;
    static int (*pup)(uint64_t);
    if (on < 0) {
        const char *k = sora_totk_cfg("TOTK_SORA_NET_ESNOELEM");
        on = k && *k ? *k == '1' : TES_NOELEM_DEFAULT;
        if (on) pup = (int (*)(uint64_t))(void *)GetProcAddress(GetModuleHandleA(NULL), "sora_totk_ai_puppet");
        if (on) LOG("magicelem: co-op: no TotK freeze / shock on a puppet (TOTK_SORA_NET_ESNOELEM, LoK mgelem_puppet_): %s",
                    pup ? "on (sora_totk_ai_puppet)" : "OFF: this totk.exe has no sora_totk_ai_puppet");
    }
    if (!on || !pup || pup(e->actor) < 1) return 0;
    LOG("magicelem: %s hit %s id %u: puppet here (another game owns it): no TotK %s reaction (TOTK_SORA_NET_ESNOELEM)", me_el_name(elem),
        e->name, e->id, elem == ME_ICE ? "freeze" : "shock");
    return 1;
}
#endif
// totk_flinch_damage, after the hit went out: start the element's request (key off / no element: returns at once)
static void me_after_hit(const SoraTotkEnemy *e, int elem) {
    if (g_me_on < 0) me_init();
    if (g_me_on <= 0) return;
    if (!elem) elem = MEL.test_blade;   // (TEST AID only; 0 for players)
    if (MEL.test_once && elem == MEL.test_blade) MEL.test_blade = 0;
    if (!elem) return;
#ifdef SORA_TOTK_NET
    if (me_puppet_skip(e, elem)) return;   // (s327 flinchclass; key off = returns 0 at once)
#endif
    int k = 0;
    for (int i = 0; i < ME_NW; i++) {
        if (MEL.w[i].left && MEL.w[i].actor == e->actor && MEL.w[i].id == e->id) { k = i; break; }   // (a new hit restarts it)
        if (!MEL.w[i].left || MEL.w[i].left < MEL.w[k].left) k = i;
    }
    if (MEL.w[k].left) me_gate_back(k, "a new hit restarts this watch");   // (s323 NODMG: nothing pending = returns)
    if (!MEL.w[k].left || MEL.w[k].actor != e->actor || MEL.w[k].id != e->id) MEL.w[k].ice = 0;   // (s323: our ice is per enemy)
    me_req_start(&MEL.w[k].rq, elem, e->life);
    MEL.w[k].rq.delay = MEL.test_delay;
    MEL.w[k].actor = e->actor, MEL.w[k].id = e->id, MEL.w[k].left = MEL.follow, MEL.w[k].life = e->life;
    MEL.w[k].v = me_verb(e->actor), MEL.w[k].y0 = MEL.w[k].ymax = me_y(e->actor), MEL.w[k].t0 = sora_totk_world_s();
    uint64_t u = me_unit(e->actor, &MEL.w[k].cn, &MEL.w[k].cm);
    MEL.w[k].u20 = MEL.w[k].u2c = 0;
    if (u) MEL.rd(u + 0x20, &MEL.w[k].u20, 4), MEL.rd(u + 0x2c, &MEL.w[k].u2c, 4);
    snprintf(MEL.w[k].name, sizeof MEL.w[k].name, "%s", e->name);
    if (MEL.log)
        LOG("magicelem: %s hit %s id %u (life %d): asks once it lands; verb %#x %s, condition units %u state %#x", me_el_name(elem),
            e->name, e->id, e->life, MEL.w[k].v, me_verb_name(MEL.w[k].v), MEL.w[k].cn, MEL.w[k].u2c);
}
// (s323 ICEHOLD) the actor's chemical elements: [[actor+0x228]+0x180] = the chemical component (runtime/sora_chem_win.c),
// its element list +0x40 (first node +0x48, count +0x50, link offset +0x54), element = [node - offset + 0x10]. Each element's
// state machine main+0x3267d4(element+0x50) reads element+0x8a (its +0x3a) as a FREEZE REQUEST (0xff = none): with a
// request and the owner's own vt+0x168 check passing it returns state 1 = frozen (its debug reason strings: "fire out
// (freeze request)", else "freeze request, but does not freeze"); element+0x7d = the element's current state (1 = frozen).
// GUESS: TotK's own ice arrows / ice weapons ask the same way (this is the request byte, not its writer: not traced).
// The condition update then freezes the enemy through TotK's own chemistry path (main+0x322450, context +0x290 bit 1) and
// the frozen update main+0x3004a0 keeps the ice while the chemistry says frozen, until FrozenDuration (unit +0x60/+0x64)
// runs out or a hit breaks it (VERIFIED static + live s323 m2_fonly / m2_freq1: element state 0 -> 1, request consumed
// (0xff again) the next update, unit +0x64 counting down from 900 one per update, still frozen 15 s later).
// mode: 0 = read only (n pending back in *pending), 1 = write the request on every element, 2 = take back our own
// request where it is still pending. Returns the number of elements seen (0 = no chemical component).
#define ME_CHEM_MAXEL 16
#define ME_FREEZE_REQ 1   // the request value written (GUESS: a freeze level; 0xff = none; 1 measured to freeze, s323)
static int me_chem(uint64_t actor, int mode, int *pending) {
    uint64_t comps = 0, chem = 0, node = 0, el = 0;
    int32_t off = 0;
    uint32_t n = 0;
    int k = 0, pend = 0;
    if (pending) *pending = 0;
    if (!MEL.rd(actor + 0x228, &comps, 8) || !comps || !MEL.rd(comps + 0x180, &chem, 8) || !chem || !MEL.rd(chem + 0x50, &n, 4) ||
        !MEL.rd(chem + 0x54, &off, 4) || !MEL.rd(chem + 0x48, &node, 8))
        return 0;
    for (; k < ME_CHEM_MAXEL && (uint32_t)k < n && node && node != chem + 0x40; k++) {
        uint64_t ent = node - (uint64_t)(int64_t)off;
        uint8_t req = 0xff;
        if (!MEL.rd(ent + 0x10, &el, 8) || !el || !MEL.rd(el + 0x8a, &req, 1)) break;
        if (mode == 1) { uint8_t x = ME_FREEZE_REQ; MEL.wr(el + 0x8a, &x, 1); req = x; }
        else if (mode == 2 && req == ME_FREEZE_REQ) { uint8_t x = 0xff; MEL.wr(el + 0x8a, &x, 1); req = x; }
        pend += req != 0xff;
        if (!MEL.rd(ent + (uint64_t)(int64_t)off + 8, &node, 8)) { k++; break; }
    }
    if (pending) *pending = pend;
    return k;
}
// every update (hits_tick): the requests, and with TOTK_SORA_ME_LOG the watched enemies' verb / life / unit changes
// (s323 review S3) hot reload / unload inside a gate window: put every cleared start-damage gate back
static void me_unload(void) { for (int i = 0; i < ME_NW; i++) me_gate_back(i, "hot reload"); }
static void me_tick(void) {
    me_init();
    if (MEL.icex3) {   // (s324 t013c) armed every player update; the exe lapses it 3 updates after the last arm
        MEL.ixset(1);
        int32_t sum = 0, extra = 0;
        unsigned n = MEL.ixcount ? MEL.ixcount(&sum, &extra) : 0;
        if (n != MEL.ixseen) {
            MEL.ixseen = n;
            if (extra < 0) LOG("magicelem: icex3: ice break #%u by Sora's hit: pending %d, TotK's frozen-hit bonus at TotK's inherited rate", n, sum);
            else LOG("magicelem: icex3: ice break #%u by Sora's hit: pending %d, TotK's frozen-hit bonus +%d", n, sum, extra);
        }
    }
    if (g_me_on <= 0) return;
    for (int i = 0; i < ME_NW; i++) {
        if (!MEL.w[i].left) continue;
        int32_t life = -1, mx = -1;
        if (sora_totk_enemy_life(MEL.w[i].actor, MEL.w[i].id, &life, &mx) < 0) {
            if (MEL.log || MEL.w[i].rq.phase != MER_IDLE)
                LOG("magicelem: %s id %u gone (watch over%s), highest %.2f m over the hit", MEL.w[i].name, MEL.w[i].id,
                    MEL.w[i].rq.phase == MER_LAND ? ", its hit never landed: no request" : MEL.w[i].rq.phase == MER_SENT ? ", request out" : "",
                    MEL.w[i].ymax - MEL.w[i].y0);
            me_gate_back(i, "the enemy is gone");   // (s323 review S2: checks the lc + back pointer first; a real death = no write)
            MEL.w[i].left = 0, MEL.w[i].rq.phase = MER_IDLE;
            continue;
        }
        uint32_t cn = 0, u20 = 0, u2c = 0;
        uint64_t cm = 0, u = me_unit(MEL.w[i].actor, &cn, &cm);
        if (u) MEL.rd(u + 0x20, &u20, 4), MEL.rd(u + 0x2c, &u2c, 4);
        double dt = sora_totk_world_s() - MEL.w[i].t0;
        int el = MEL.w[i].rq.elem, ci = el == ME_ICE ? 0 : 1;
        uint32_t bit = me_req_bit(el), req = u20;
        if (MEL.w[i].chem && MEL.w[i].rq.phase == MER_SENT) {   // (s323 ICEHOLD: "pending" = a chemical request not taken yet)
            int pend = 0;
            me_chem(MEL.w[i].actor, 0, &pend);
            req = me_chem_req(pend, bit);
        }
        int act = me_req_step(&MEL.w[i].rq, life, req);
        if (act == MEA_SET) {
            int nel = 0;
            MEL.w[i].chem = 0;
            if (MEL.nodmg) me_gate_clear(i);   // (s323 review S1: the gate off BEFORE the request goes out, in case the enemy's calc runs on another worker)
            if (el == ME_ICE && MEL.nodmg) {   // (s323: TotK's own chemical freeze request, LoK's react(ice) = chemical frozen)
                int pend = 0;
                nel = me_chem(MEL.w[i].actor, 1, &pend);
                MEL.w[i].chem = pend > 0;
                if (!MEL.w[i].chem)
                    LOG("magicelem: %s id %u: icehold: no chemical element (%d seen): the condition unit's request instead", MEL.w[i].name,
                        MEL.w[i].id, nel);
            }
            uint32_t v = u20 | bit;
            if (MEL.w[i].chem) {
                MEL.set[ci]++;
                if (MEL.log)
                    LOG("magicelem: %s id %u: hit landed (life %d -> %d, +%.2f s): %s: TotK's chemical freeze request on %d element(s)",
                        MEL.w[i].name, MEL.w[i].id, MEL.w[i].rq.life0, life, dt, me_el_name(el), nel);
            } else if (!u || !MEL.wr(u + 0x20, &v, 4)) {
                MEL.w[i].rq.phase = MER_IDLE;
                LOG("magicelem: %s id %u: %s request NOT written (no condition unit)", MEL.w[i].name, MEL.w[i].id, me_el_name(el));
            } else {
                MEL.set[ci]++, u20 = v;
                if (MEL.log)
                    LOG("magicelem: %s id %u: hit landed (life %d -> %d, +%.2f s): %s request (unit +0x20 |= %#x)", MEL.w[i].name, MEL.w[i].id,
                        MEL.w[i].rq.life0, life, dt, me_el_name(el), bit);
            }
            if (MEL.w[i].rq.phase != MER_SENT) me_gate_back(i, "request not written");   // (s323 review S1)
            else {
                if (MEL.diag > 0 && u) MEL.w[i].dleft = MEL.diag, MEL.rd(u, MEL.w[i].snap, sizeof MEL.w[i].snap);
            }
        } else if (act == MEA_TAKEN) {
            MEL.taken[ci]++;
            if (MEL.w[i].chem && (u2c & 8u)) {   // (s323: our ice is on: watch it for Sora's breaking hit)
                MEL.w[i].ice = 1;
                if (MEL.w[i].left < ME_ICE_FOLLOW) MEL.w[i].left = ME_ICE_FOLLOW;
            }
            if (MEL.log)
                LOG("magicelem: %s id %u: request taken (+%.2f s): state %#x%s", MEL.w[i].name, MEL.w[i].id, dt, u2c,
                    (u2c & (el == ME_ICE ? 8u : 2u)) ? (el == ME_ICE ? " = FROZEN" : " = SHOCKED") : " (not frozen / shocked: its own rules said no)");
            if (MEL.log) me_log_timers(i, u, "at the take");
        } else if (act == MEA_CLEAR) {
            if (MEL.w[i].chem) me_chem(MEL.w[i].actor, 2, NULL);   // (our own request still pending: taken back)
            else {
                uint32_t v = u20 & ~bit;
                MEL.wr(u + 0x20, &v, 4), u20 = v;
            }
            MEL.cleared++;
            LOG("magicelem: %s id %u: %s request never taken in %d updates: cleared", MEL.w[i].name, MEL.w[i].id, me_el_name(el), ME_TAKE_WAIT);
        } else if (act == MEA_NOLAND) {
            MEL.noland++;
            if (MEL.log) LOG("magicelem: %s id %u: its hit never landed in %d updates: no request", MEL.w[i].name, MEL.w[i].id, ME_LAND_WAIT);
        }
        if (MEL.w[i].dleft > 0 && u) {   // (TEST AID TOTK_SORA_ME_DIAG=<updates>: what changed in the unit, word by word)
            uint32_t now[64];
            char b[1400];
            int o = 0, pend = 0;
            MEL.w[i].dleft--;
            if (MEL.rd(u, now, sizeof now)) {
                for (int k = 0; k < 64 && o < (int)sizeof b - 40; k++)
                    if (now[k] != MEL.w[i].snap[k] && k != 0x28 / 4 && k != 0x2c / 4)
                        o += snprintf(b + o, sizeof b - o, " +%02x %x>%x", k * 4, MEL.w[i].snap[k], now[k]);
                int nel = me_chem(MEL.w[i].actor, 0, &pend);
                LOG("magicelem: diag %s id %u +%.2f s: events %#x state %#x req %#x, chemical elements %d (freeze requests pending %d);%s",
                    MEL.w[i].name, MEL.w[i].id, dt, now[0x28 / 4], now[0x2c / 4], now[0x20 / 4], nel, pend, o ? b : " (no other change)");
                memcpy(MEL.w[i].snap, now, sizeof now);
            }
        }
        // (s323 NODMG) ICE BREAK. LoK: Sora's hits go through BotW's own damage, so BotW breaks its ice on the next hit
        // (and adds its own frozen-hit bonus, GUESS s289 COOPCHECK G3). Tears: Sora's hits reach TotK's apply-damage
        // main+0x31dbc0 through the exe's sora_hit_hook from main+0x2f1554, and the per-actor calc main+0x2f9910 zeroes
        // lc +0x240 / +0x1240 (the hit kinds the frozen update main+0x3004a0 breaks on: & 0x443fe / & 0x40080) before
        // its hit receiver main+0x315dd4 and the frozen update run (VERIFIED static + DR0 watch s323 m2_wbrk: our 0x8
        // written there, zeroed at main+0x2f9910 each update), so TotK never sees Sora's hit on the ice: no break, no
        // FrozenBreakDamageRate. Here: Sora's next landed hit after TotK's ForbidFrozenBreak window sets unit +0x24 bit 5,
        // which main+0x3004a0 reads as a thaw (iVar23 0: its own thaw + the chemistry told to thaw; no FrozenBreak event,
        // no x3: an exe question, recon/s323/S323_HELPER_MAGICELEM2.md). Any life loss counts (GUESS: Sora's hit is what
        // takes life from a frozen enemy here; TotK's own hits break it themselves).
        if (MEL.w[i].ice) {
            float forbid = 1.0f;
            uint32_t f24 = 0;
            if (!(u2c & 8u)) MEL.w[i].ice = 0;   // (thawed on its own: duration / TotK's own break)
            else if (u && MEL.rd(u + 0x78, &forbid, 4) && me_icebreak(1, MEL.w[i].life, life, forbid) && MEL.rd(u + 0x24, &f24, 4)) {
                f24 |= 0x20u;
                MEL.wr(u + 0x24, &f24, 4);
                MEL.w[i].ice = 0, MEL.icebreaks++;
                if (MEL.log) LOG("magicelem: %s id %u: ice break: Sora's hit (life %d -> %d, +%.2f s): unit +0x24 |= 0x20 (TotK's own thaw)",
                                 MEL.w[i].name, MEL.w[i].id, MEL.w[i].life, life, dt);
            }
        }
        if (me_gate_step(&MEL.w[i].rq, act))   // (s323 NODMG: the gate bit back after the take / a request never taken)
            me_gate_back(i, act == MEA_CLEAR ? "request never taken" : "the take's damage step is over");
        if (MEL.log) {
            uint32_t v = me_verb(MEL.w[i].actor);
            float y = me_y(MEL.w[i].actor);
            if (y > MEL.w[i].ymax) MEL.w[i].ymax = y;
            if (v != MEL.w[i].v || life != MEL.w[i].life || u2c != MEL.w[i].u2c || cm != MEL.w[i].cm)
                LOG("magicelem: %s id %u (%s +%.2f s): verb %#x %s -> %#x %s, life %d -> %d, state %#x -> %#x (events %#llx), "
                    "%.2f m over the hit (highest %.2f m)", MEL.w[i].name, MEL.w[i].id, me_el_name(el), dt, MEL.w[i].v,
                    me_verb_name(MEL.w[i].v), v, me_verb_name(v), MEL.w[i].life, life, MEL.w[i].u2c, u2c, (unsigned long long)cm,
                    y - MEL.w[i].y0, MEL.w[i].ymax - MEL.w[i].y0);
            MEL.w[i].v = v;
            if (u2c != MEL.w[i].u2c) me_log_timers(i, u, "at a state change");
        }
        MEL.w[i].life = life, MEL.w[i].u20 = u20, MEL.w[i].u2c = u2c, MEL.w[i].cm = cm, MEL.w[i].cn = cn;
        if (--MEL.w[i].left <= 0) {
            if (MEL.log) LOG("magicelem: %s id %u watch over after %.2f s: life %d, state %#x", MEL.w[i].name, MEL.w[i].id, dt, life, u2c);
            me_gate_back(i, "watch over");   // (s323 NODMG: never left off; nothing pending = returns)
            MEL.w[i].left = 0;
        } else if (!MEL.log && MEL.w[i].rq.phase == MER_IDLE && !MEL.w[i].rq.gate && !MEL.w[i].ice) MEL.w[i].left = 0;   // (no watch: done with the request)
    }
}
#endif
