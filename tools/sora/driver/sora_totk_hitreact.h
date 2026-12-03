// Sora in TotK (Tears of the Keyblade), s322 helper `hitreact`: the enemy's hit reaction per hit = Legend of Kairi's,
// played with TotK's OWN reactions. Included once by sora_totk_flinch.h (game thread only).
//
// The user (s322 play): "enemies don't always react like they're getting hit by the Keyblade"; decision: SAME AS LEGEND
// OF KAIRI. Report: D:/SoraBotW/recon/s322/S322_HELPER_HITREACT.md.
//
// LoK (sw-a41 runtime/sora.c blade_hits_one, sora_airhold.h ah_hit_f54 / ah_f54 / ah_thunder_dmg, spell_hit, sora_limit.h,
// sora_master.h, the party) picks ONE BotW reaction size per hit, the damage record's f54:
//   0xf  small flinch (a normal hit; big enemies' normal hits = BotW's own resistance)
//   0x11 middle (a finisher on a BIG enemy: "big KH2 enemies resist blow", s65 audit #12; Blizzard; Thunder on a big one)
//   0x14 BlownOff (a finisher on a small enemy with no controller lift; Fire's last wave; held in the air off the lift)
//   7    Shock = an upright stagger that INTERRUPTS (s66 audit #5, user: "Bokoblins kept swinging through combos"; s60b
//        USER VERIFIED ahcchit 2: every small enemy's grounded combo hit and its finisher's blow go out as Shock while KH2's
//        own hit-back / blow arc moves it on the controller lift; Tears ports that lift as sora_totk_airhold.h)
// Tears before this (sora_totk_flinch.h): every hit SmallWeapon Weak, a finisher kind SmallWeapon Strong. MEASURED s322
// (sb/s322/hitreact/fights base_enemy, TOTK_SORA_HIT_LOG=1): a Soldier Construct in BasicAttack (verb 0x81) kept attacking
// through two Weak hits, verb unchanged. TotK's data says why (romfs System/CombinationDataTableData
// game__life__ExternalDamageReactionTable_*, BSA/InterruptSeqParam of each actor; read s322 with the installer's BYML
// reader, sb/s322/hitreact/drt): SmallWeapon Weak / Moderate have no reaction verb of their own for Bokoblins / EnemyBase
// (the AI's small hit), and Bokoblin_Junior's OverrideReactionVerbSettings turn InterruptSmallHit into NO reaction while it
// is in BasicAttack / JumpAttack / LargeAttack / RangedAttack / SpinAttack / HornAttack / FallAttack / OrderAttack. The
// LargeWeapon row gives InterruptMediumHit for Weak and Moderate (EnemyBase, Bokoblin, Horablin, Lizalfos), which no
// override silences; big ones keep their own resistance in the same rows (Bokoblin Boss / Moblin: LargeWeapon Weak None,
// Moderate MediumHit, SmallWeapon Strong SmallHit; Lynel: SmallHit at most; Constructs II+ table Zonau_Golem_Junior: Weak None).
// So this file sends each LoK size as the TotK attack type + intensity whose table row is TotK's version of it:
//   Shock  -> LargeWeapon (3) Weak (1)       = InterruptMediumHit, interrupts attacks (the LoK s66 fix)   (VERIFIED: see report)
//   small  -> SmallWeapon (2) Weak (1)       = TotK's own small hit, big ones shrug it off (= Tears before)
//   middle -> LargeWeapon (3) Moderate (2)   = MediumHit; Lynel SmallHit; GUESS: BotW 0x11 "middle" (S55_HELPER_AIRHOLD)
//   large  -> SmallWeapon (2) Strong (3)     = InterruptSmash (knocked down); big ones SmallHit (= Tears' finisher before)
//   huge   -> SmallWeapon (2) Smash (4)      = InterruptSmash (0x16 / 0x1b: no LoK hit sends these today)
// The hit's damage is unchanged (KH2's formula); type and intensity only pick TotK's reaction (GUESS: TotK reads no other
// effect of a LargeWeapon type for a damage record we build: no durability, no guard break seen in the s322 runs).
//
// How the size gets here: the callers that LoK runs through ah_hit_f54 / spell_hit (blade, Master, Wisdom, Limits, the
// Keyblade beam, summons, spells) go through sora_totk_airhold.h's pre hooks, which (this key on) hand back HR_TAG | LoK's
// f54 (ah_f54_rule / ah_spell_f54_rule, LoK's exact steps); the party (party.h / plimit.h) passes its LoK f54 the same way
// (hr_kind_f54). Any other kind (0 normal, 1 / 2 finisher, or airhold off) = LoK's base rule: 0 -> 0xf, a finisher ->
// 0x14 on a small enemy, 0x11 on a big one (LoK blade_hits_one; small = sora_totk_airhold.h ah_small_name, LoK ah_small).
//
// Settings (sora_totk_cfg: env, else totk.ini), read once:
//   TOTK_SORA_HITREACT=0|1 (default HR_DEFAULT; 0 = exactly Tears before: SmallWeapon, Weak / a finisher kind Strong)
//   TOTK_SORA_HR_SHOCK / _SMALL / _MIDDLE / _LARGE / _HUGE = "<type>:<intensity>" (tests: another TotK row for a size)
//   TOTK_SORA_HR_LOG=1: per hit, the size, the type / intensity sent and the enemy's action verb before and in the next
//     HR_FOLLOW updates ("hitreact: <enemy> ... verb 0x81 BasicAttack -> 0x98 InterruptMediumHit after 1 update"),
//     read through the exe's sora_totk_mem_read (no line when that export is missing).
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef HR_DEFAULT
#define HR_DEFAULT 1   // (s322 hitreact: ON after the live proof in the report)
#endif

#define HR_TAG 0x1000           // a flinch "kind" that carries LoK's f54: HR_TAG | f54
// (for the next job, magicelem) HR_TAG | f54 | HR_TYPE(t): send TotK AttackType t (10 Fire, 11 Ice, 12 Electric ...) instead
// of the size row's type, the size's intensity kept. 0 = the row's type.
#define HR_TYPE(t) (((t) & 0x1f) << 16)
#define HR_TYPE_OF(kind) (((kind) >> 16) & 0x1f)
#define HR_F54_SHOCK 7
#define HR_F54_SMALL 0xf
#define HR_F54_MIDDLE 0x11
#define HR_F54_LARGE 0x14

enum { HRC_SHOCK, HRC_SMALL, HRC_MIDDLE, HRC_LARGE, HRC_HUGE, HRC_N };
static const char *const HRC_NAME[HRC_N] = {"Shock", "small", "middle", "large", "huge"};
// the TotK row per LoK size: AttackType (2 SmallWeapon, 3 LargeWeapon), intensity (1 Weak 2 Moderate 3 Strong 4 Smash)
static int g_hr_type[HRC_N] = {3, 2, 3, 2, 2};
static int g_hr_int[HRC_N] = {1, 1, 2, 3, 4};
static int g_hr_on = -1;   // -1 = not read yet

// LoK's BotW f54 -> its size (S55_HELPER_AIRHOLD.md: 0xf small, 0x11 middle, 0x14 / 0x17 large, 0x16 / 0x1b huge,
// 10 = a full BlownOff; 7 = Shock)
static int hr_class(int f54) {
    if (f54 == HR_F54_SHOCK) return HRC_SHOCK;
    if (f54 == 10) return HRC_LARGE;
    if (f54 <= 0x10) return HRC_SMALL;
    if (f54 <= 0x13) return HRC_MIDDLE;
    if (f54 == 0x16 || f54 >= 0x1b) return HRC_HUGE;
    return HRC_LARGE;
}
// LoK's base f54 for a plain kind (blade_hits_one: normal = F54_SMALL; a finisher = g_fin_f54 0x14 on a small enemy,
// 0x11 on a big one, finbig 0)
static int hr_base_f54(int kind, bool small) { return !kind ? HR_F54_SMALL : small ? HR_F54_LARGE : HR_F54_MIDDLE; }
// the f54 a flinch kind stands for (HR_TAG | f54, else the base rule)
static int hr_f54_of(int kind, bool small) { return kind & HR_TAG ? kind & 0xff : hr_base_f54(kind, small); }
// (brief s322: "finishers knock down") A finisher window (kind 1 / 2) whose KH2 row is a BLOW (class 4) on a small enemy on the
// ground: LoK sends Shock with KH2's blow arc on the lift (s60b: BotW's BlownOff ragdoll flew too far and shook). TotK has an
// animated knockdown of its own (InterruptSmash: the enemy falls and gets up, no ragdoll fling), which is KH2's class-4 blow
// (the enemy is blown down), so with TOTK_SORA_HR_FINBLOW=1 (user s322: OFF, LoK exact) such a hit is sent as "large" while airhold still
// plays KH2's arc; 0 = LoK's Shock exactly. Hits in the air / on big enemies / spells / combo hits are never changed.
static int g_hr_finblow = 0;   // (user s322: finishers = LoK's exact rule, Shock + KH2 blow arc; 1 = TotK knockdown)
static int hr_finblow(int f54, int kind, int cls, bool air, bool small) {
    return g_hr_finblow && kind && cls == 4 && !air && small && f54 == HR_F54_SHOCK ? HR_F54_LARGE : f54;
}
// "<type>:<intensity>" -> the row (false = not that form; the row is left alone)
static bool hr_parse_row(const char *s, int *type, int *in) {
    int t = -1, i = -1;
    if (!s || sscanf(s, "%d:%d", &t, &i) != 2 || t < 1 || t > 20 || i < 0 || i > 4) return false;
    *type = t, *in = i;
    return true;
}

#ifndef SORA_HR_HOST
// ---- the driver part
#include <windows.h>

static bool ah_small_name(const char *name);   // (sora_totk_airhold.h, included later by sora_totk.c: LoK ah_small)
typedef int (*hr_read_fn)(uint64_t a, void *out, uint32_t n);
#define HR_FOLLOW 20   // updates a hit's reaction is watched (TOTK_SORA_HR_LOG)
#define HR_NW 8
static struct {
    int log;
    hr_read_fn rd;
    unsigned sent[HRC_N];
    struct { uint64_t actor; uint32_t id; int left, cls, type, in, f54; uint32_t v0, v; char name[40]; } w[HR_NW];
} HR;

static void hr_init(void) {
    if (g_hr_on >= 0) return;
    const char *e = sora_totk_cfg("TOTK_SORA_HITREACT");
    g_hr_on = e && *e ? *e != '0' : HR_DEFAULT;
    e = sora_totk_cfg("TOTK_SORA_HR_LOG");
    HR.log = e && *e == '1';
    if ((e = sora_totk_cfg("TOTK_SORA_HR_FINBLOW")) && *e) g_hr_finblow = *e != '0';
    static const char *const KEY[HRC_N] = {"TOTK_SORA_HR_SHOCK", "TOTK_SORA_HR_SMALL", "TOTK_SORA_HR_MIDDLE", "TOTK_SORA_HR_LARGE", "TOTK_SORA_HR_HUGE"};
    for (int c = 0; c < HRC_N; c++) hr_parse_row(sora_totk_cfg(KEY[c]), &g_hr_type[c], &g_hr_int[c]);
    HR.rd = (hr_read_fn)(void *)GetProcAddress(GetModuleHandleA(NULL), "sora_totk_mem_read");
    if (g_hr_on)
        LOG("hitreact: ON (TOTK_SORA_HITREACT, Legend of Kairi's reaction per hit on TotK's own rows): Shock %d:%d, small %d:%d, middle %d:%d, "
            "large %d:%d, huge %d:%d (AttackType:intensity); finisher blows on small enemies %s%s", g_hr_type[0], g_hr_int[0], g_hr_type[1], g_hr_int[1], g_hr_type[2], g_hr_int[2],
            g_hr_type[3], g_hr_int[3], g_hr_type[4], g_hr_int[4], g_hr_finblow ? "knock down (HR_FINBLOW 1)" : "= LoK's Shock (HR_FINBLOW 0)", HR.log ? (HR.rd ? "; per-hit log on" : "; per-hit log: NO sora_totk_mem_read in this exe") : "");
    else LOG("hitreact: off (TOTK_SORA_HITREACT=0): every hit SmallWeapon Weak, a finisher kind Strong (Tears before s322)");
}
static bool hr_on(void) { hr_init(); return g_hr_on > 0; }
// party.h / plimit.h: their LoK f54 as the flinch kind (key off: their kind, as before)
static int hr_kind_f54(int kind, int f54) { return hr_on() ? HR_TAG | (f54 & 0xff) : kind; }

// the enemy's action verb (runtime/sora_hit_win.c actor_verb's read: [[[actor+0x228]+0x158]+0x1f0] +0x28, or +0x4c while
// +0x28 holds 0x11c); ~0u = not readable
static uint32_t hr_verb(uint64_t actor) {
    uint64_t a = 0, b = 0, as = 0;
    uint32_t v = ~0u;
    if (!HR.rd || !HR.rd(actor + 0x228, &a, 8) || !a || !HR.rd(a + 0x158, &b, 8) || !b || !HR.rd(b + 0x1f0, &as, 8) || !as ||
        !HR.rd(as + 0x28, &v, 4))
        return ~0u;
    if (v == 0x11c && !HR.rd(as + 0x4c, &v, 4)) return ~0u;
    return v;
}
static const char *hr_verb_name(uint32_t v) {   // (D:/SoraBotW/sb/s318/totk/ghidra/verbs143.txt, the ones a fight shows)
    switch (v) {
    case 0: return "None"; case 1: return "Walk"; case 2: return "WalkBackwards"; case 3: return "Strafe"; case 4: return "Run";
    case 0x28: return "Wait"; case 0x81: return "BasicAttack"; case 0x82: return "LargeAttack"; case 0x83: return "JumpAttack";
    case 0x85: return "RushAttack"; case 0x86: return "SpinAttack"; case 0x88: return "ChargeAttack"; case 0x8a: return "RangedAttack";
    case 0x97: return "InterruptSmallHit"; case 0x98: return "InterruptMediumHit"; case 0x99: return "InterruptHugeHit";
    case 0x9a: return "InterruptSmash"; case 0x9d: return "InterruptCriticalHit"; case 0x9f: return "InterruptDie";
    case 0xa0: return "InterruptGuard"; case 0xa2: return "InterruptGuardBreak";
    default: return v == ~0u ? "unreadable" : "?";
    }
}
static bool hr_reaction(uint32_t v) { return v >= 0x97 && v <= 0xa3; }

// the type + intensity for one hit (key on), counted; the per-hit watch when TOTK_SORA_HR_LOG=1
static void hr_pick(const SoraTotkEnemy *e, int kind, int *type, int *in) {
    int f54 = hr_f54_of(kind, ah_small_name(e->name)), c = hr_class(f54);
    *type = kind & HR_TAG && HR_TYPE_OF(kind) ? HR_TYPE_OF(kind) : g_hr_type[c], *in = g_hr_int[c];
    HR.sent[c]++;
    if (!HR.log || !HR.rd) return;
    int k = 0;
    for (int i = 0; i < HR_NW; i++) {
        if (HR.w[i].left && HR.w[i].actor == e->actor && HR.w[i].id == e->id) { k = i; break; }   // (a new hit restarts its watch)
        if (!HR.w[i].left || HR.w[i].left < HR.w[k].left) k = i;
    }
    uint32_t v = hr_verb(e->actor);
    HR.w[k].actor = e->actor, HR.w[k].id = e->id, HR.w[k].left = HR_FOLLOW, HR.w[k].cls = c, HR.w[k].type = *type, HR.w[k].in = *in;
    HR.w[k].f54 = f54, HR.w[k].v0 = HR.w[k].v = v;
    snprintf(HR.w[k].name, sizeof HR.w[k].name, "%s", e->name);
    LOG("hitreact: %s id %u hit: LoK f54 %#x (%s%s) -> AttackType %d intensity %d; verb now %#x %s", e->name, e->id, f54, HRC_NAME[c],
        kind & HR_TAG ? "" : ", base rule", *type, *in, v, hr_verb_name(v));
}
// every update (hits_tick): the watched hits' verbs (the first reaction verb, or none within HR_FOLLOW updates)
static void hr_tick(void) {
    if (g_hr_on <= 0 || !HR.log || !HR.rd) return;
    for (int i = 0; i < HR_NW; i++) {
        if (!HR.w[i].left) continue;
        int32_t life = -1, mx = -1;
        if (sora_totk_enemy_life(HR.w[i].actor, HR.w[i].id, &life, &mx) < 0) { HR.w[i].left = 0; continue; }
        uint32_t v = hr_verb(HR.w[i].actor);
        int after = HR_FOLLOW - HR.w[i].left + 1;
        if (v != HR.w[i].v && hr_reaction(v)) {
            LOG("hitreact: %s id %u REACTED: verb %#x %s -> %#x %s %d update(s) after the hit (%s, AttackType %d intensity %d), life %d, world %.2f s",
                HR.w[i].name, HR.w[i].id, HR.w[i].v0, hr_verb_name(HR.w[i].v0), v, hr_verb_name(v), after, HRC_NAME[HR.w[i].cls],
                HR.w[i].type, HR.w[i].in, life, sora_totk_world_s());
            HR.w[i].left = 0;
            continue;
        }
        HR.w[i].v = v;
        if (!--HR.w[i].left)
            LOG("hitreact: %s id %u %s within %d updates (%s, AttackType %d intensity %d): verb %#x %s -> %#x %s, life %d",
                HR.w[i].name, HR.w[i].id, hr_reaction(HR.w[i].v0) && v == HR.w[i].v0 ? "hit DURING its reaction, verb kept" : "NO reaction",
                HR_FOLLOW, HRC_NAME[HR.w[i].cls], HR.w[i].type, HR.w[i].in, HR.w[i].v0, hr_verb_name(HR.w[i].v0), v, hr_verb_name(v), life);
    }
}
#endif
