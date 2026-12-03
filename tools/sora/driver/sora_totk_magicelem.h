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
//   TEST AIDS (never for players): TOTK_SORA_ME_TEST_BLADE=ice|thunder - the blade's hits carry that element too (to watch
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
#define ME_ICE 1        // Blizzard (LoK BotW element 3)
#define ME_ELECTRIC 2   // Thunder (LoK BotW element 4)
// the flinch "kind" carries the element in bits 24..28 (next to sora_totk_hitreact.h's HR_TAG 0x1000 / HR_TYPE bits 16..20)
#define ME_ELEM(e) (((e) & 0x1f) << 24)
#define ME_ELEM_OF(kind) (((kind) >> 24) & 0x1f)
#define ME_REQ_FREEZE 4u   // condition unit +0x20 request bits (main+0x322450 / main+0x325aa4)
#define ME_REQ_SHOCK 2u
#define ME_LAND_WAIT 45    // updates a request waits for its hit to land (the exe's queue keeps a hit 30: KEEP_UPDATES)
#define ME_TAKE_WAIT 4     // updates the game has to take a request before it is cleared again (MEASURED: it takes 1)

static int g_me_on = -1;   // -1 = not read yet
// LoK mgelem_hit's rule (pure): spell 1 Blizzard -> ice, 2 Thunder -> electric, else none (Fire / Cure / Magnet / Reflect)
static int me_elem_for(int spell) { return spell == 1 ? ME_ICE : spell == 2 ? ME_ELECTRIC : 0; }
static uint32_t me_req_bit(int elem) { return elem == ME_ICE ? ME_REQ_FREEZE : elem == ME_ELECTRIC ? ME_REQ_SHOCK : 0; }

// One request's steps (pure; host test): wait for the hit to land, write the bit, see the game take it.
enum { MER_IDLE, MER_LAND, MER_SENT };
enum { MEA_NONE, MEA_SET, MEA_CLEAR, MEA_TAKEN, MEA_NOLAND };
typedef struct { int phase, wait, elem, delay; int32_t life0; } MeReq;   // delay: TEST AID updates after the landing (0 = at once)
static void me_req_start(MeReq *r, int elem, int32_t life_at_hit) {
    r->phase = me_req_bit(elem) ? MER_LAND : MER_IDLE, r->wait = ME_LAND_WAIT, r->elem = elem, r->life0 = life_at_hit, r->delay = 0;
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
#define ME_NW 6
static struct {
    int log, follow, test_blade, test_delay;
    me_read_fn rd;
    me_write_fn wr;
    unsigned set[2], taken[2], cleared, noland;
    struct {
        uint64_t actor; uint32_t id; int left; MeReq rq;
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
    e = sora_totk_cfg("TOTK_SORA_ME_TEST_DELAY");   // (TEST AID: updates between the landing and the request)
    MEL.test_delay = e && *e ? atoi(e) : 0;
    HMODULE exe = GetModuleHandleA(NULL);
    MEL.rd = (me_read_fn)(void *)GetProcAddress(exe, "sora_totk_mem_read");
    MEL.wr = (me_write_fn)(void *)GetProcAddress(exe, "sora_totk_mem_write");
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

// totk_flinch_damage, after the hit went out: start the element's request (key off / no element: returns at once)
static void me_after_hit(const SoraTotkEnemy *e, int elem) {
    if (g_me_on < 0) me_init();
    if (g_me_on <= 0) return;
    if (!elem) elem = MEL.test_blade;   // (TEST AID only; 0 for players)
    if (!elem) return;
    int k = 0;
    for (int i = 0; i < ME_NW; i++) {
        if (MEL.w[i].left && MEL.w[i].actor == e->actor && MEL.w[i].id == e->id) { k = i; break; }   // (a new hit restarts it)
        if (!MEL.w[i].left || MEL.w[i].left < MEL.w[k].left) k = i;
    }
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
// every update (hits_tick): the requests, and with TOTK_SORA_ME_LOG the watched enemies' verb / life / unit changes
static void me_tick(void) {
    if (g_me_on <= 0) return;
    for (int i = 0; i < ME_NW; i++) {
        if (!MEL.w[i].left) continue;
        int32_t life = -1, mx = -1;
        if (sora_totk_enemy_life(MEL.w[i].actor, MEL.w[i].id, &life, &mx) < 0) {
            if (MEL.log || MEL.w[i].rq.phase != MER_IDLE)
                LOG("magicelem: %s id %u gone (watch over%s), highest %.2f m over the hit", MEL.w[i].name, MEL.w[i].id,
                    MEL.w[i].rq.phase == MER_LAND ? ", its hit never landed: no request" : MEL.w[i].rq.phase == MER_SENT ? ", request out" : "",
                    MEL.w[i].ymax - MEL.w[i].y0);
            MEL.w[i].left = 0, MEL.w[i].rq.phase = MER_IDLE;
            continue;
        }
        uint32_t cn = 0, u20 = 0, u2c = 0;
        uint64_t cm = 0, u = me_unit(MEL.w[i].actor, &cn, &cm);
        if (u) MEL.rd(u + 0x20, &u20, 4), MEL.rd(u + 0x2c, &u2c, 4);
        double dt = sora_totk_world_s() - MEL.w[i].t0;
        int el = MEL.w[i].rq.elem, ci = el == ME_ICE ? 0 : 1;
        uint32_t bit = me_req_bit(el);
        int act = me_req_step(&MEL.w[i].rq, life, u20);
        if (act == MEA_SET) {
            uint32_t v = u20 | bit;
            if (!u || !MEL.wr(u + 0x20, &v, 4)) {
                MEL.w[i].rq.phase = MER_IDLE;
                LOG("magicelem: %s id %u: %s request NOT written (no condition unit)", MEL.w[i].name, MEL.w[i].id, me_el_name(el));
            } else {
                MEL.set[ci]++, u20 = v;
                if (MEL.log)
                    LOG("magicelem: %s id %u: hit landed (life %d -> %d, +%.2f s): %s request (unit +0x20 |= %#x)", MEL.w[i].name, MEL.w[i].id,
                        MEL.w[i].rq.life0, life, dt, me_el_name(el), bit);
            }
        } else if (act == MEA_TAKEN) {
            MEL.taken[ci]++;
            if (MEL.log)
                LOG("magicelem: %s id %u: request taken (+%.2f s): state %#x%s", MEL.w[i].name, MEL.w[i].id, dt, u2c,
                    (u2c & (el == ME_ICE ? 8u : 2u)) ? (el == ME_ICE ? " = FROZEN" : " = SHOCKED") : " (not frozen / shocked: its own rules said no)");
        } else if (act == MEA_CLEAR) {
            uint32_t v = u20 & ~bit;
            MEL.wr(u + 0x20, &v, 4), u20 = v, MEL.cleared++;
            LOG("magicelem: %s id %u: %s request never taken in %d updates: cleared", MEL.w[i].name, MEL.w[i].id, me_el_name(el), ME_TAKE_WAIT);
        } else if (act == MEA_NOLAND) {
            MEL.noland++;
            if (MEL.log) LOG("magicelem: %s id %u: its hit never landed in %d updates: no request", MEL.w[i].name, MEL.w[i].id, ME_LAND_WAIT);
        }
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
        }
        MEL.w[i].life = life, MEL.w[i].u20 = u20, MEL.w[i].u2c = u2c, MEL.w[i].cm = cm, MEL.w[i].cn = cn;
        if (--MEL.w[i].left <= 0) {
            if (MEL.log) LOG("magicelem: %s id %u watch over after %.2f s: life %d, state %#x", MEL.w[i].name, MEL.w[i].id, dt, life, u2c);
            MEL.w[i].left = 0;
        } else if (!MEL.log && MEL.w[i].rq.phase == MER_IDLE) MEL.w[i].left = 0;   // (no watch: done with the request)
    }
}
#endif
