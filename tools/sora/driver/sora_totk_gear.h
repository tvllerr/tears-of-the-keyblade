// Sora in TotK (Tears of the Keyblade), s321 gear (LOKPLAN W3 / B6): Link's TotK gear on KH2's Equipment page and in
// Sora's hand. Ported from Legend of Kairi (D:/SoraBotW/src/sw-a41 runtime/): sora_wpn.h (Sora swings Link's equipped
// weapon with the KH2 combos: damage = (Attack + Attack up) x the window's power % x wpace 65 %, reach = the weapon's
// grip -> tip, the KH2 Equipment picker's weapons tab, g_wpn_use saved per slot as "wpnuse", a NEW weapon equipped in
// the game switches Sora back to it, base form only), sora_armor.h + the eqarmor rows (Head / Body / Legs = the worn
// piece or "None", its Defense shown and added to the Status Def: TotK lowers the hits by its own armour), sora_shield.h
// (shielddef: Link's equipped shield adds Guard / 10 to Sora's Def) + the eqshield row (the 4th slot, its picker).
// Included once by sora_totk.c after sora_totk_items.h (it uses camp's TC / CpVals / cp_cust_go_, the hits' hooks, the
// Keyblades' g_kbt_form and the levels sidecar hook tl_extra_add). Game thread only, except gear_camp_vals /
// gear_camp_out (the menu: the update or the paused present, never both at once): those read only the snapshot below.
//
// TotK 1.4.3 (VERIFIED s321 gear: the save of tk_enemy_1201 read with spot_save.Save, the names' murmur3 hashes in
// GameData/GameDataList.Product.140, D:/SoraBotW/sb/s321/gear/savegear.py + gdl.py): Link's pouch is GameData, read as
// sora_totk_items.h reads the Food pouch (GameDataMgr [[main+0x395dff0]], the second 0x60-byte table per type, each array
// entry holding two value copies; copy 0 is read):
//   Pouch.Weapon.Content.Name / .Combined.Name (String64Array, 40; Combined = the fused material's actor, "" none),
//   .Life (IntArray: durability left, the same unit as LifeParameters MaxLife: the Decayed Master Sword reads 6 of 6),
//   .Effect.Type (EnumArray: None / AttackUp / AttackUpPlus, the GameDataList RawValues) + .Effect.Value (IntArray),
//   Pouch.Weapon.EquipIndex (IntArray of 2: [0] = the equipped entry, -1 none; GUESS: [1] = not Link's hand);
//   Pouch.Shield.* the same (Effect.Type also GuardUp / GuardUpPlus); Pouch.Armor.Content.Name (String64Array, 300) +
//   Pouch.Armor.EquipIndexes.Head / .Upper / .Bottom (IntArray of 2, [0] = the worn entry, -1 none).
// The numbers come from the player's own romfs, never compiled in (upstream AGENTS.md): the installer's gear step
// (tools/sora/installer/gear.py) writes sora-data/world/totk_gear.txt ("TKGR 1": W / S / A / M rows, see gear.py).
// TotK's shown attack (USER s320 Q6 ruling: "Fuse = the attack TotK shows") = BaseAttack + the fused material's
// AdditionalDamage x the weapon's AttachMulAttackValue (Gerudo weapons 2.0) + the AttackUp(Plus) value.
// GUESS: a shield's guard with a material fused = GuardPower + its AdditionalDamage x AttachMulGuardValue +
// AdditionalGuardPower (TotK's own number for a fused shield not checked in game), + the GuardUp(Plus) value.
// GUESS: the reach = the weapon's own body shape (gear.py zmin / zmax, LoK wpn_len's floors), the fused material not added.
//
// (s323 armour) Wearing / taking off an armour piece from the KH2 menu = LoK eqarmor (sw-a41 sora_camp.h armor_equip_ask(4 +
// slot), sora_camp_equip.h's pickers: "None" first = take it off) through the exe's sora_totk_pouch_equip(4, entry) /
// sora_totk_pouch_unequip(4 + slot) (TotK's own armour equip / per-slot take-off, runtime/sora_equip_win.c), the same ask /
// tick as a weapon (one pending request per row). Key TOTK_SORA_EQ_ARMOR (default GR_EQARM_DEFAULT 1 since the s323 live PASS;
// 0 = LoK's s120 show-only rows, exactly as before s323);
// an exe without sora_totk_pouch_caps (armour) keeps the rows show-only. LoK's armfix (several worn marks per slot) is N/A:
// TotK keeps one EquipIndex per slot. TEST AID TOTK_SORA_GEAR_TEST=<s>:h|b|l<entry> (-1 = None) picks on the Head / Body /
// Legs row. (s321 polish) The Shield row's None = LoK
// linkpos_pouch_unequip through the exe's sora_totk_pouch_unequip (TotK's own pouch unequip, as its pause menu; the same
// ask / tick as an equip; TOTK_SORA_UNEQUIP_HAND=0|1 = also let go of Link's slot-4 actor, default GR_UNHAND_DEFAULT; an exe
// without the export refuses None as before); TEST AID TOTK_SORA_GEAR_TEST=<s>:s-1 picks None; LoK's Roxas / Mickey bodies. (s321 gear2: the weapon in Sora's hand + its wear, below.)
// (s321 bstance) Equipping another pouch weapon (the TotK Weapons tab) or shield (the Shield row) from the KH2 menu = LoK
// sora_wpn.h wpn_equip_ask / wpn_equip_tick through the exe's sora_totk_pouch_equip (runtime/sora_equip_win.c: TotK's own
// pouch equip main+0x20a1128, as its pause menu): tried at once from the menu, else (the paused menu runs off the game
// thread) on the next updates, up to 30 tries; the page shows the pick at once (LoK's marks). An exe without the export =
// refused as before. TOTK_SORA_GEAR_TEST=<world s>:w<entry>|s<entry>[,...] = TEST AID (never for players): that pick
// through the page's own out path (gr_camp_out) at that world second.
//
// Settings (sora_totk_cfg: env, else totk.ini without TOTK_): TOTK_SORA_GEAR=1 (default 1 = ON; 0 = OFF: no reads, the page and the
// hits exactly as before) = the table + the Armor rows + the Shield row; TOTK_SORA_SHIELD_DEF=1 (default 1) = the shield's
// Guard / 10 in Sora's Def (LoK shielddef; shown on the Status / Equipment Def and, since s322 hurtdef, in Link's incoming hits: sora_totk_def.h); TOTK_SORA_WPN=1
// (default 1, LoK g_wpn_on) = the TotK Weapons tab + Sora swings the equipped weapon (LoK wpn); TOTK_SORA_GEAR_FILE=<path> (the launcher's
// sora-data\world\totk_gear.txt; else <exe dir>/sora-data/world/totk_gear.txt, then dev D:/SoraBotW/data/world/totk_gear.txt);
// TOTK_SORA_WPACE=<pct> (65, LoK's GUESS damage pace), TOTK_SORA_WPNFAKE=<W row + 1> (test aid, LoK wpnfake: pretend that
// weapon is equipped), TOTK_SORA_GEAR_LOG=1 (every refresh).
// Logs "gear: ...", "[wpn] ...", "[shield] ...", "[armor] ...". Host test: tools/sora/hosttest/sora_gear_test.c (SORA_GEAR_HOST).
#pragma once
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef SORA_GEAR_HOST
#ifndef GR_LOG
#define GR_LOG(...) ((void)0)
#endif
#else
#define GR_LOG(...) LOG(__VA_ARGS__)
#endif

// ---- the table (gear.py rows; strings point into the loaded file)
typedef struct { const char *actor, *name; int type, attack, life, mul, kb; float zmin, zmax; } GrWpn;   // type 0 one-handed 1 two-handed 2 spear
typedef struct { const char *actor, *name; int guard, life, mul; } GrShd;
typedef struct { const char *actor, *name; int slot, def; } GrArm;   // slot 0 Head 1 Body 2 Legs
typedef struct { const char *actor, *name; int fuse, guard; } GrMat;
static struct {
    char *buf;
    GrWpn *w; int nw;
    GrShd *s; int ns;
    GrArm *a; int na;
    GrMat *m; int nm;
} GT;

static int gr_cmp_w(const void *a, const void *b) { return strcmp(((const GrWpn *)a)->actor, ((const GrWpn *)b)->actor); }
static int gr_cmp_s(const void *a, const void *b) { return strcmp(((const GrShd *)a)->actor, ((const GrShd *)b)->actor); }
static int gr_cmp_a(const void *a, const void *b) { return strcmp(((const GrArm *)a)->actor, ((const GrArm *)b)->actor); }
static int gr_cmp_m(const void *a, const void *b) { return strcmp(((const GrMat *)a)->actor, ((const GrMat *)b)->actor); }
static int gr_key_w(const void *k, const void *e) { return strcmp((const char *)k, ((const GrWpn *)e)->actor); }
static int gr_key_s(const void *k, const void *e) { return strcmp((const char *)k, ((const GrShd *)e)->actor); }
static int gr_key_a(const void *k, const void *e) { return strcmp((const char *)k, ((const GrArm *)e)->actor); }
static int gr_key_m(const void *k, const void *e) { return strcmp((const char *)k, ((const GrMat *)e)->actor); }
static const GrWpn *gr_wpn(const char *a) { return a && *a && GT.nw ? bsearch(a, GT.w, (size_t)GT.nw, sizeof *GT.w, gr_key_w) : NULL; }
static const GrShd *gr_shd(const char *a) { return a && *a && GT.ns ? bsearch(a, GT.s, (size_t)GT.ns, sizeof *GT.s, gr_key_s) : NULL; }
static const GrArm *gr_arm(const char *a) { return a && *a && GT.na ? bsearch(a, GT.a, (size_t)GT.na, sizeof *GT.a, gr_key_a) : NULL; }
static const GrMat *gr_mat(const char *a) { return a && *a && GT.nm ? bsearch(a, GT.m, (size_t)GT.nm, sizeof *GT.m, gr_key_m) : NULL; }

static void gt_free(void) {
    free(GT.buf), free(GT.w), free(GT.s), free(GT.a), free(GT.m);
    memset(&GT, 0, sizeof GT);
}
// the file's text (owned from here on: kept for the strings) -> rows read; -1 = not a "TKGR 1" file (nothing kept)
static int gt_parse(char *buf) {
    gt_free();
    if (!buf || strncmp(buf, "# TKGR 1", 8)) { free(buf); return -1; }
    int lines = 1;
    for (const char *p = buf; *p; p++) lines += *p == '\n';
    GT.buf = buf;
    GT.w = calloc((size_t)lines, sizeof *GT.w), GT.s = calloc((size_t)lines, sizeof *GT.s);
    GT.a = calloc((size_t)lines, sizeof *GT.a), GT.m = calloc((size_t)lines, sizeof *GT.m);
    if (!GT.w || !GT.s || !GT.a || !GT.m) { gt_free(); return -1; }
    for (char *ln = buf, *nx; ln && *ln; ln = nx) {
        nx = strchr(ln, '\n');
        if (nx) *nx++ = 0;
        size_t l = strlen(ln);
        if (l && ln[l - 1] == '\r') ln[l - 1] = 0;
        if (ln[0] == '#' || !ln[0] || ln[1] != '\t') continue;
        char *f[12];
        int n = 0;
        for (char *p = ln; n < 12;) {
            f[n++] = p;
            char *t = strchr(p, '\t');
            if (!t) break;
            *t = 0, p = t + 1;
        }
        if (ln[0] == 'W' && n >= 10)
            GT.w[GT.nw++] = (GrWpn){f[1], f[9], atoi(f[2]), atoi(f[3]), atoi(f[4]), atoi(f[5]), atoi(f[8]), (float)atoi(f[6]) / 1000.0f, (float)atoi(f[7]) / 1000.0f};
        else if (ln[0] == 'S' && n >= 6) GT.s[GT.ns++] = (GrShd){f[1], f[5], atoi(f[2]), atoi(f[3]), atoi(f[4])};
        else if (ln[0] == 'A' && n >= 5 && atoi(f[2]) >= 0 && atoi(f[2]) < 3) GT.a[GT.na++] = (GrArm){f[1], f[4], atoi(f[2]), atoi(f[3])};
        else if (ln[0] == 'M' && n >= 5) GT.m[GT.nm++] = (GrMat){f[1], f[4], atoi(f[2]), atoi(f[3])};
    }
    qsort(GT.w, (size_t)GT.nw, sizeof *GT.w, gr_cmp_w), qsort(GT.s, (size_t)GT.ns, sizeof *GT.s, gr_cmp_s);
    qsort(GT.a, (size_t)GT.na, sizeof *GT.a, gr_cmp_a), qsort(GT.m, (size_t)GT.nm, sizeof *GT.m, gr_cmp_m);
    return GT.nw + GT.ns + GT.na + GT.nm;
}

// ---- the pouch, behind an access table (the glue: GameData; the host test: arrays)
enum { GP_WNAME, GP_WLIFE, GP_WFUSE, GP_WETYPE, GP_WEVAL, GP_WEQ, GP_SNAME, GP_SLIFE, GP_SFUSE, GP_SETYPE, GP_SEVAL, GP_SEQ,
       GP_ANAME, GP_AHEAD, GP_AUPPER, GP_ABOTTOM, GP_N };
typedef struct {
    bool (*geti)(int m, int i, int32_t *v);    // int / enum member m, element i
    bool (*gets)(int m, int i, char out[64]);  // String64 member m, element i
    int (*count)(int m);                       // the array's elements (0 = not bound)
} GrIO;
#define GR_ATTACKUP 0xa9384c6cu       // Effect.Type "AttackUp" (murmur3; GameDataList RawValues, VERIFIED s321)
#define GR_ATTACKUPPLUS 0xdad10617u   // "AttackUpPlus"
#define GR_GUARDUP 0x37eae30fu        // "GuardUp"
#define GR_GUARDUPPLUS 0x0b3c94e5u    // "GuardUpPlus"
#define GR_WMAX 40                    // weapon / shield pouch entries (GameData array size 40)
#define GR_AMAX 48                    // (s323 armour) pieces listed per armour slot (LoK CP_AR_MAX)
#define GR_ATOTAL 300                 // Pouch.Armor.Content entries (GameData array size 300)
#ifndef GR_EQARM_DEFAULT
#define GR_EQARM_DEFAULT 1            // (s323 armour) TOTK_SORA_EQ_ARMOR: 1 = LoK eqarmor 1 (s323 live PASS on tk_dl_100); 0 = the s120 show-only rows
#endif
#ifndef GR_UNHAND_DEFAULT
#define GR_UNHAND_DEFAULT 0           // (s321 polish) sora_totk_pouch_unequip's hand argument
#endif

// one pouch entry of the weapon or shield pouch, as TotK shows it
typedef struct {
    int idx;                 // pouch entry
    const GrWpn *w;          // (weapon pouch) its table row, NULL = not in the table
    const GrShd *s;          // (shield pouch)
    const GrMat *fuse;       // the fused material's row (NULL = none / not in the table)
    char actor[48], fuse_actor[48];
    int life, life_max, up;  // durability left / max; the AttackUp / GuardUp value (0 none)
    int value;               // the shown number: Attack (weapon) or Guard (shield), fused material + modifier included
    bool eq;                 // the equipped entry
} GrItem;

static int gr_equip_index(const GrIO *io, int m) { int32_t v = -1; return io->geti(m, 0, &v) ? v : -1; }
// pouch entry i of the weapon (shield = false) or shield pouch -> 1 = read (a name), 0 = empty / unreadable
static int gr_item(const GrIO *io, bool shield, int i, int eq_idx, GrItem *o) {
    memset(o, 0, sizeof *o);
    char b[64];
    int mn = shield ? GP_SNAME : GP_WNAME;
    if (!io->gets(mn, i, b) || !b[0]) return 0;
    o->idx = i, o->eq = i == eq_idx;
    snprintf(o->actor, sizeof o->actor, "%s", b);
    if (io->gets(mn + 2, i, b) && b[0]) snprintf(o->fuse_actor, sizeof o->fuse_actor, "%s", b), o->fuse = gr_mat(b);
    int32_t life = 0, ty = 0, val = 0;
    if (!io->geti(mn + 1, i, &life)) life = 0;
    o->life = life;
    uint32_t t = io->geti(mn + 3, i, &ty) ? (uint32_t)ty : 0;
    if (!io->geti(mn + 4, i, &val) || val < 0) val = 0;
    int fuse = o->fuse ? o->fuse->fuse : 0, fguard = o->fuse ? o->fuse->guard : 0;
    if (!shield) {
        o->w = gr_wpn(o->actor);
        o->up = t == GR_ATTACKUP || t == GR_ATTACKUPPLUS ? val : 0;
        if (o->w) o->life_max = o->w->life, o->value = o->w->attack + (fuse * o->w->mul + 50) / 100 + o->up;
    } else {
        o->s = gr_shd(o->actor);
        o->up = t == GR_GUARDUP || t == GR_GUARDUPPLUS ? val : 0;
        if (o->s) o->life_max = o->s->life, o->value = o->s->guard + (fuse * o->s->mul + 50) / 100 + fguard + o->up;   // (GUESS: the fused part)
    }
    return 1;
}
// LoK wpn_kb_only (wpnboom 1: boomerangs and the Lizalfos Arm are swung): a table row Sora keeps the Keyblade for
static bool gr_kb_only(const GrWpn *w) { return !w || w->kb; }
// the pouch's used entries (TotK keeps them packed: the first empty name ends it) -> count; out may be NULL
static int gr_pouch(const GrIO *io, bool shield, GrItem *out, int max) {
    int n = 0, cnt = io->count(shield ? GP_SNAME : GP_WNAME), eq = gr_equip_index(io, shield ? GP_SEQ : GP_WEQ);
    if (cnt > GR_WMAX) cnt = GR_WMAX;
    for (int i = 0; i < cnt && n < max; i++) {
        GrItem it;
        if (!gr_item(io, shield, i, eq, &it)) break;
        if (out) out[n] = it;
        n++;
    }
    return n;
}
// the equipped weapon / shield (1 = one is equipped and read)
static int gr_equipped(const GrIO *io, bool shield, GrItem *o) {
    int eq = gr_equip_index(io, shield ? GP_SEQ : GP_WEQ);
    if (eq < 0 || eq >= GR_WMAX || eq >= io->count(shield ? GP_SNAME : GP_WNAME)) { memset(o, 0, sizeof *o); return 0; }
    return gr_item(io, shield, eq, eq, o);
}
// the three worn armour pieces (LoK eqarmor rows: Head / Body / Legs, "None" + 0 when nothing / not in the table).
// unk[slot] = 1: a piece is worn that the table does not know (its name shown as the actor name, Def 0). -> pieces worn
static int gr_armor(const GrIO *io, char name[3][24], int def[3], char actor[3][48], uint8_t unk[3]) {
    int n = 0, cnt = io->count(GP_ANAME);
    for (int a = 0; a < 3; a++) {
        snprintf(name[a], 24, "None"), def[a] = 0, actor[a][0] = 0, unk[a] = 0;
        int i = gr_equip_index(io, GP_AHEAD + a);
        char b[64];
        if (i < 0 || i >= cnt || !io->gets(GP_ANAME, i, b) || !b[0]) continue;
        const GrArm *r = gr_arm(b);
        snprintf(actor[a], 48, "%s", b), n++;
        if (!r) { snprintf(name[a], 24, "%s", b), unk[a] = 1; continue; }
        snprintf(name[a], 24, "%s", r->name[0] ? r->name : r->actor), def[a] = r->def;
    }
    return n;
}

// ---- LoK sora_wpn.h numbers
// LoK's three monster arms (sora_wpn.h g_warm: scale %, grip cm along the arm, claw tip xmax m; s131 / s260 GUESS values):
// their reach = (xmax - grip) x scale. TotK keeps BotW's actor names for them (gear.py: Bokoblin / Lizalfos / Moblin Arm).
static const struct { const char *actor; int s_pct, gx_cm; float xmax; } GR_ARM[3] = {
    {"Weapon_Sword_019", 70, 25, 1.688f}, {"Weapon_Sword_020", 70, 30, 1.79f}, {"Weapon_Lsword_019", 100, 45, 1.85f}};
static int g_wgz[3] = {10, 20, 15}, g_wpace = 65;   // (LoK: cm past the grip per type; the damage pace %, GUESS)
// LoK wpn_len: grip -> tip (m), never shorter than the type's floor (Keyblade 0.78, two-hander 1.2, spear 1.8)
static float gr_len(const GrWpn *w) {
    static const float floor_m[3] = {0.78f, 1.2f, 1.8f};
    int t = w->type >= 0 && w->type < 3 ? w->type : 0;
    for (int i = 0; i < 3; i++)
        if (!strcmp(w->actor, GR_ARM[i].actor)) return (GR_ARM[i].xmax - (float)GR_ARM[i].gx_cm / 100.0f) * (float)GR_ARM[i].s_pct / 100.0f;
    float z = w->zmax > -w->zmin ? w->zmax : -w->zmin, l = z + (float)g_wgz[t] / 100.0f;
    return l < floor_m[t] ? floor_m[t] : l;
}
// LoK wpn_dmg: (Attack + Attack up) x the KH2 window's power % x wpace % (here the attack TotK shows: fuse included)
static int gr_dmg(int attack, int power_pct) {
    float d = (float)attack * (float)power_pct / 100.0f * (float)g_wpace / 100.0f;
    int n = (int)lroundf(d);
    return n < 1 ? 1 : n;
}
// LoK wpn_reach: the swept blade (grip xyz, tip xyz) stretched from its length to len, from the grip
static void gr_reach(float seg[6], float len) {
    float d[3] = {seg[3] - seg[0], seg[4] - seg[1], seg[5] - seg[2]}, l = sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
    if (l < 1e-4f) return;
    float k = len / l;
    for (int i = 0; i < 3; i++) seg[3 + i] = seg[i] + d[i] * k;
}
// LoK shield_def_bonus: Guard / 10
static int gr_shield_def(int guard) { return guard > 0 ? guard / 10 : 0; }

// ---- state (keys, the snapshot the menu reads)
static int g_gr_on = 1, g_gr_shdef = 1, g_wpn_on = 1,   // (s321: gear rows + shield Def ON; WPN ON = LoK g_wpn_on 1 after gear2: weapon in hand + wear verified live)
            g_wpn_use = 1, g_wpn_fake = 0, g_gr_log = 0;
static struct {
    bool ok;                     // a refresh read the pouch
    GrItem wpn, shd;             // equipped (wpn.w / shd.s NULL = none usable)
    bool has_wpn, has_shd;
    int nw, ns;                  // the pouch lists
    GrItem wl[GR_WMAX], sl[GR_WMAX];
    char arm_name[3][24], arm_actor[3][48];
    int arm_def[3], arm_n;
    uint8_t arm_unk[3];
    // (s323 armour, TOTK_SORA_EQ_ARMOR) each slot's pieces the table knows, pouch order (LoK sora_camp.h armor_pouch_list);
    // aunk[slot] = 1: the worn piece is not in the list (unknown / past GR_AMAX / the pouch unread): None refused there
    int an[3];
    struct { int idx, def; uint8_t eq; char name[24], actor[24]; } al[3][GR_AMAX];
    uint8_t aunk[3];
} GS;
static char g_wpn_last[48];   // the last equipped weapon's actor (a NEW one switches g_wpn_use back to 1, LoK s128)
// (s321 bstance) LoK sora_wpn.h g_wpn_ask: one pending equip from the KH2 menu (type 0 weapon / 3 shield, the pouch entry)
typedef int (*GrEquipFn)(int type, int index);
static GrEquipFn g_gr_equip;    // the exe's sora_totk_pouch_equip (NULL: an older exe, the page refuses as before)
// (s321 polish) the exe's sora_totk_pouch_unequip (LoK linkpos_pouch_unequip: the Shield row's None; NULL: an older exe,
// None is refused as before); g_gr_unhand = its hand argument (TOTK_SORA_UNEQUIP_HAND: also let go of Link's slot-4 actor)
typedef int (*GrUnequipFn)(int type, int hand);
static GrUnequipFn g_gr_unequip;
static int g_gr_unhand = GR_UNHAND_DEFAULT;
static const GrIO *g_gr_io;     // the pouch reads for the request's check (the glue's GameData reads)
typedef struct { bool on; int type, idx, tries; char actor[48], name[48]; } GrReq;
static GrReq GQ;       // the weapon / shield request
static GrReq GQA[3];   // (s323 armour) one per armour row (type 4 + slot): Head and Body picked in one menu visit both apply
static struct { int widx, sidx, aidx[3]; } GO = {-1, -1, {-1, -1, -1}};   // shown as equipped on the page while the request is pending (LoK's marks)
static int g_gr_eqarm = GR_EQARM_DEFAULT;   // (s323 armour) TOTK_SORA_EQ_ARMOR
// (s323 armour) the exe's sora_totk_pouch_caps (bit t = equip takes pouch type t, bit 8 + t = unequip takes t); an exe without it:
// equip 0 / 1 / 3, unequip 3 (the armour rows stay show-only)
static int g_gr_caps = 0x0b | 0x08 << 8;
// the armour rows pick (LoK cp_eq_has_ar's v->ar_on): the key on and the exe can wear (type 4) and take off (4..6) armour
static bool gr_arm_can(void) { return g_gr_eqarm && g_gr_equip && g_gr_unequip && (g_gr_caps & 0x10) && (g_gr_caps & 0x70 << 8) == 0x70 << 8; }
static const char *const GR_ASLOT[3] = {"Head", "Body", "Legs"};
static bool g_gr_refresh_now;   // a request was taken: the next gear_tick reads the pouch at once
static int g_gr_hits;         // (s321 gear2) landed weapon hits not worn yet (LoK wpn_wear(1) per enemy hit; gear_hand wears them)

// (s323 armour) LoK sora_camp.h armor_pouch_list for the three slots: Pouch.Armor.Content in pouch order, the pieces the table
// knows (empty entries skipped; 32 empty in a row end it: TotK keeps the pouch packed), worn = that slot's EquipIndex
static void gr_armor_lists(const GrIO *io) {
    int cnt = io->count(GP_ANAME), weq[3], empty = 0;
    if (cnt > GR_ATOTAL) cnt = GR_ATOTAL;
    for (int a = 0; a < 3; a++) GS.an[a] = 0, GS.aunk[a] = 0, weq[a] = gr_equip_index(io, GP_AHEAD + a);
    for (int i = 0; i < cnt && empty < 32; i++) {
        char b[64];
        if (!io->gets(GP_ANAME, i, b) || !b[0]) { empty++; continue; }
        empty = 0;
        const GrArm *r = gr_arm(b);
        if (!r || r->slot < 0 || r->slot > 2 || GS.an[r->slot] >= GR_AMAX) continue;
        int a = r->slot, n = GS.an[a]++;
        GS.al[a][n].idx = i, GS.al[a][n].def = r->def, GS.al[a][n].eq = i == weq[a];
        snprintf(GS.al[a][n].name, sizeof GS.al[a][n].name, "%s", r->name[0] ? r->name : r->actor);
        snprintf(GS.al[a][n].actor, sizeof GS.al[a][n].actor, "%s", r->actor);
    }
    for (int a = 0; a < 3; a++) {   // (LoK s288: a worn piece not in the list = its None is refused)
        bool in = weq[a] < 0;
        for (int k = 0; k < GS.an[a] && !in; k++) in = GS.al[a][k].idx == weq[a];
        GS.aunk[a] = !in || cnt <= 0;
    }
}
// one refresh of the snapshot from the pouch (LoK: wpn_equipped / shield_def_bonus / armor_worn / the pouch lists)
static void gr_refresh(const GrIO *io) {
    GS.nw = gr_pouch(io, false, GS.wl, GR_WMAX);
    GS.ns = gr_pouch(io, true, GS.sl, GR_WMAX);
    GS.has_wpn = gr_equipped(io, false, &GS.wpn) && GS.wpn.w && !gr_kb_only(GS.wpn.w) && GS.wpn.life > 0;
    if (g_wpn_fake > 0 && g_wpn_fake <= GT.nw) {   // (LoK wpnfake: test aid)
        memset(&GS.wpn, 0, sizeof GS.wpn);
        GS.wpn.w = &GT.w[g_wpn_fake - 1], GS.wpn.life = GS.wpn.life_max = GS.wpn.w->life, GS.wpn.value = GS.wpn.w->attack, GS.wpn.eq = true;
        snprintf(GS.wpn.actor, sizeof GS.wpn.actor, "%s", GS.wpn.w->actor);
        GS.has_wpn = !gr_kb_only(GS.wpn.w);
    }
    GS.has_shd = gr_equipped(io, true, &GS.shd) && GS.shd.s;
    GS.arm_n = gr_armor(io, GS.arm_name, GS.arm_def, GS.arm_actor, GS.arm_unk);
    if (g_gr_eqarm) gr_armor_lists(io);   // (s323 armour: key off = no extra reads)
    GS.ok = true;
    if (!GQ.on) GO.widx = GO.sidx = -1;   // (s321 bstance: no request pending, the pouch's own marks are the truth again)
    for (int a = 0; a < 3; a++) if (!GQA[a].on) GO.aidx[a] = -1;   // (s323 armour)
    if (GS.has_wpn && strcmp(g_wpn_last, GS.wpn.actor)) {   // (LoK s128 user: equipping a NEW weapon in the game switches Sora to it)
        if (g_wpn_last[0]) g_wpn_use = 1;
        snprintf(g_wpn_last, sizeof g_wpn_last, "%s", GS.wpn.actor);
    }
}
static int gr_shield_bonus(void) { return g_gr_on && g_gr_shdef && GS.has_shd ? gr_shield_def(GS.shd.value) : 0; }
static bool g_gr_base = true;   // Sora's base form (the glue: no Drive Form)
// LoK wpn_active: Sora swings the weapon now (key on, picked, base form, a usable weapon equipped)
static bool gr_wpn_active(void) { return g_gr_on && g_wpn_on && g_wpn_use && g_gr_base && GS.has_wpn; }

// (s321 bstance) LoK wpn_equip_ask / armor_equip_ask(3, ...): the menu picked pouch entry idx of type 0 (weapon) / 3 (shield)
static void gr_equip_ask(int type, int idx, const char *actor, const char *name) {
    GrReq *q = type >= 4 && type <= 6 ? &GQA[type - 4] : &GQ;   // (s323 armour: its own request per row)
    q->on = true, q->type = type, q->idx = idx, q->tries = 0;
    snprintf(q->actor, sizeof q->actor, "%s", actor ? actor : "");
    snprintf(q->name, sizeof q->name, "%s", name ? name : q->actor);
    if (type >= 4 && type <= 6) {   // (s323 armour: LoK armor_equip_ask(4 + slot, ...))
        GO.aidx[type - 4] = idx < 0 ? -2 : idx;
        if (idx < 0) GR_LOG("[armor] eqarmor: None picked in the KH2 menu for the %s row (take the piece off)", GR_ASLOT[type - 4]);
        else GR_LOG("[armor] eqarmor: %s (%s, pouch entry %d) picked in the KH2 menu for the %s row", q->name, q->actor, idx, GR_ASLOT[type - 4]);
        return;
    }
    if (type == 0) GO.widx = idx;
    else GO.sidx = idx < 0 ? -2 : idx;   // (s321 polish: -2 = None picked, shown at once)
    if (idx < 0) GR_LOG("[shield] eqshield: None picked in the KH2 menu (take the shield off)");
    else GR_LOG("%s: %s (%s, pouch entry %d) picked in the KH2 menu", type ? "[shield] eqshield" : "[wpn] eqtabs", GQ.name, GQ.actor, idx);
}
// LoK wpn_equip_tick: now = the menu's own try; else the update's (gear_tick). The entry must still hold that actor (LoK -3).
// -> the exe's answer: 1 taken, 0 TotK said no, -1 not now (kept for the next updates, 30 tries), -2 no pouch / Link, -3 the
// item is not in the pouch any more, -9 no exe export; 0 = nothing pending
static int gr_req_tick(GrReq *q, bool now) {
    if (!q->on) return 0;
    bool ar = q->type >= 4 && q->type <= 6;   // (s323 armour: an armour row, slot q->type - 4)
    const char *tag = ar ? "[armor] eqarmor" : q->type ? "[shield] eqshield" : "[wpn] eqtabs";
    char b[64];
    int r = q->idx < 0 ? (g_gr_unequip ? g_gr_unequip(q->type, g_gr_unhand) : -9)   // (s321 polish: None = LoK linkpos_pouch_unequip; armour: 4 + slot)
          : !g_gr_equip ? -9
          : g_gr_io && (!g_gr_io->gets(ar ? GP_ANAME : q->type ? GP_SNAME : GP_WNAME, q->idx, b) || strcmp(b, q->actor)) ? -3
          : g_gr_equip(ar ? 4 : q->type, q->idx);
    if (r == -1 && now) { GR_LOG("%s: not now (paused menu): TotK applies it when the game runs again", tag); return r; }
    if (r == -1 && ++q->tries < 30) return r;   // (not on the game thread yet: try again)
    GR_LOG("%s: %s %s -> %s", tag, q->idx < 0 ? "unequip" : "equip", q->idx < 0 ? "(None)" : q->actor, r == 1 ? "done (TotK's own calls)" : r == 0 ? "TotK said no (an empty entry / already equipped)"
           : r == -2 ? "no pouch manager / Link" : r == -3 ? "the item is not in the pouch any more" : r == -9 ? "no exe export" : "refused by the exe");
    if (r == 1 && q->type == 0) g_wpn_use = 1;
    if (r == 1) g_gr_refresh_now = true;
    else if (ar) GO.aidx[q->type - 4] = -1;
    else if (q->type == 0) GO.widx = -1;
    else GO.sidx = -1;
    q->on = false;
    return r;
}
static int gr_equip_tick(bool now) { return gr_req_tick(&GQ, now); }
// (s323 armour) the update's tries of every pending request (gear_tick)
static bool gr_reqs_on(void) { return GQ.on || GQA[0].on || GQA[1].on || GQA[2].on; }
static void gr_reqs_tick(void) {
    gr_equip_tick(false);
    for (int a = 0; a < 3; a++) gr_req_tick(&GQA[a], false);
}

// ---- the KH2 Equipment page values (LoK camp_vals' gear part; CpVals = sora_camp_page.h's)
#ifdef CP_BW_MAX
static void gr_fill_vals(CpVals *v) {
    if (!g_gr_on) return;
    int sum = 0;
    v->ar_on = 0, v->arm_n = 3;   // (eqarmor's three rows; shown only unless TOTK_SORA_EQ_ARMOR + the exe can, s323 armour)
    for (int a = 0; a < 3; a++) snprintf(v->arm_name[a], sizeof v->arm_name[a], "%s", GS.arm_name[a]), v->arm_def[a] = GS.arm_def[a];
    if (gr_arm_can()) {   // (s323 armour: LoK camp_vals' eqarmor block: each slot's pieces, the worn one marked; the pick pending shown)
        v->ar_on = 1;
        for (int a = 0; a < 3; a++) {
            int n = GS.an[a] < CP_AR_MAX ? GS.an[a] : CP_AR_MAX;
            v->ar_n[a] = n, v->ar_unk[a] = GS.aunk[a];
            for (int k = 0; k < n; k++) {
                v->ar_item[a][k] = (uint64_t)GS.al[a][k].idx, v->ar_def[a][k] = (uint8_t)(GS.al[a][k].def > 255 ? 255 : GS.al[a][k].def);
                v->ar_eq[a][k] = GS.al[a][k].eq;
                snprintf(v->ar_name[a][k], sizeof v->ar_name[a][k], "%s", GS.al[a][k].name);
                snprintf(v->ar_actor[a][k], sizeof v->ar_actor[a][k], "%s", GS.al[a][k].actor);
            }
            if (GO.aidx[a] == -2) snprintf(v->arm_name[a], sizeof v->arm_name[a], "None"), v->arm_def[a] = 0;
            for (int k = 0; GO.aidx[a] != -1 && k < n; k++) {
                v->ar_eq[a][k] = v->ar_item[a][k] == (uint64_t)GO.aidx[a];
                if (v->ar_eq[a][k]) snprintf(v->arm_name[a], sizeof v->arm_name[a], "%s", v->ar_name[a][k]), v->arm_def[a] = v->ar_def[a][k];
            }
        }
    }
    for (int a = 0; a < 3; a++) sum += v->arm_def[a];
    v->st[0].def += sum + gr_shield_bonus();   // (LoK: level Def + the worn armour (shown: TotK applies it) + shielddef)
    v->wpn_on = g_wpn_on && g_gr_base && GS.has_wpn, v->wpn_use = g_wpn_use != 0;
    v->wpn_name[0] = v->wpn_actor[0] = 0, v->wpn_atk = v->wpn_life = v->wpn_life_max = 0;
    if (v->wpn_on) {
        snprintf(v->wpn_name, sizeof v->wpn_name, "%s", GS.wpn.w->name[0] ? GS.wpn.w->name : GS.wpn.w->actor);
        snprintf(v->wpn_actor, sizeof v->wpn_actor, "%s", GS.wpn.actor);
        v->wpn_atk = GS.wpn.value, v->wpn_life = GS.wpn.life, v->wpn_life_max = GS.wpn.life_max;
    }
    v->bw_base = g_wpn_on && g_gr_base && kbt_on(), v->bw_n = 0;   // (eqtabs) the TotK Weapons tab: the pouch weapons he can swing
    // (no Keyblade rows = TOTK_SORA_KB off: no tab, LoK's single "weapon" entry over the Keyblades; an empty Keyblades tab has no pick)
    if (v->bw_base)
        for (int k = 0; k < GS.nw && v->bw_n < CP_BW_MAX; k++) {
            const GrItem *it = &GS.wl[k];
            if (!it->w || gr_kb_only(it->w) || it->life <= 0) continue;
            int n = v->bw_n++;
            v->bw_item[n] = (uint64_t)it->idx, v->bw_atk[n] = it->value, v->bw_life[n] = it->life, v->bw_life_max[n] = it->life_max;
            v->bw_eq[n] = it->eq;
            snprintf(v->bw_name[n], sizeof v->bw_name[n], "%s", it->w->name[0] ? it->w->name : it->actor);
            snprintf(v->bw_actor[n], sizeof v->bw_actor[n], "%s", it->actor);
        }
    v->sh_on = 1, v->sh_n = 0, v->sh_cur = -1, v->sh_def_on = g_gr_shdef, v->sh_unk = 0;   // (eqshield) the Shield row
    for (int k = 0; k < GS.ns && v->sh_n < CP_SH_MAX; k++) {
        const GrItem *it = &GS.sl[k];
        if (!it->s) { if (it->eq) v->sh_unk = 1; continue; }
        int n = v->sh_n++;
        v->sh_item[n] = (uint64_t)it->idx, v->sh_guard[n] = it->value;
        const char *nm = it->s->name[0] ? it->s->name : it->actor;
        snprintf(v->sh_name[n], sizeof v->sh_name[n], "%s", strlen(nm) > 23 && !strncmp(nm, "Shield of the ", 14) ? nm + 14 : nm);
        snprintf(v->sh_actor[n], sizeof v->sh_actor[n], "%s", it->actor);
        if (it->eq) v->sh_cur = n;
    }
    // (s321 bstance) a pick still pending shows as equipped (LoK camp_frame sets the marks at once)
    for (int n = 0; GO.widx >= 0 && n < v->bw_n; n++) {
        v->bw_eq[n] = v->bw_item[n] == (uint64_t)GO.widx;
        if (!v->bw_eq[n]) continue;
        v->wpn_on = 1, v->wpn_use = 1;
        snprintf(v->wpn_name, sizeof v->wpn_name, "%s", v->bw_name[n]), snprintf(v->wpn_actor, sizeof v->wpn_actor, "%s", v->bw_actor[n]);
        v->wpn_atk = v->bw_atk[n], v->wpn_life = v->bw_life[n], v->wpn_life_max = v->bw_life_max[n];
    }
    if (GO.sidx == -2 && v->sh_cur >= 0) v->st[0].def -= gr_shield_bonus(), v->sh_cur = -1;   // (s321 polish: None pending)
    for (int n = 0; GO.sidx >= 0 && n < v->sh_n; n++)
        if (v->sh_item[n] == (uint64_t)GO.sidx) {
            v->st[0].def += (g_gr_shdef ? gr_shield_def(v->sh_guard[n]) : 0) - gr_shield_bonus();   // (LoK: += new - old shield Def)
            v->sh_cur = n;
        }
    GR_LOG("[gear] camp: Equipment rows: armor 3 (Head %s Def %d, Body %s Def %d, Legs %s Def %d), shield 1 (%s, Guard %d, Def +%d), "
           "TotK Weapons tab %d weapon%s%s; Status Def %d", v->arm_name[0], v->arm_def[0], v->arm_name[1], v->arm_def[1], v->arm_name[2],
           v->arm_def[2], v->sh_cur >= 0 ? v->sh_name[v->sh_cur] : "None", v->sh_cur >= 0 ? v->sh_guard[v->sh_cur] : 0,
           v->sh_cur >= 0 ? cp_eq_sh_def(v, v->sh_cur) : 0, v->bw_n, v->bw_n == 1 ? "" : "s",
           !g_wpn_on ? " (TOTK_SORA_WPN off: no tab)" : !g_gr_base ? " (a Drive Form: no tab)" : "", v->st[0].def);
}
// the page's picks (LoK camp_frame's wpn_set / bw_pick / sh_set / ar_set blocks). -> 0 = taken as asked, 1 = refused (the
// game cannot be told yet: the caller shows the error and rebuilds the page from the real values)
static int gr_pick(CpOut *out, CpVals *v) {
    int refused = 0;
    if (out->wpn_set) {
        int k = out->bw_pick - 1;
        if (out->wpn_set == 1 && k >= 0 && k < v->bw_n && !v->bw_eq[k] && g_gr_equip) {   // (s321 bstance: LoK eqtabs)
            g_wpn_use = 1;   // (LoK wpn_menu_pick(wpn_set == 1) first)
            gr_equip_ask(0, (int)v->bw_item[k], v->bw_actor[k], v->bw_name[k]);
            int r = gr_equip_tick(true);   // (at once, from the menu)
            if (r != 1 && r != -1) refused = 1;   // (TotK said no: the page back to the real values)
            else GR_LOG("[wpn] camp: Weapons slot -> TotK weapon %s", v->bw_name[k]);
        } else if (out->wpn_set == 1 && k >= 0 && k < v->bw_n && !v->bw_eq[k]) {
            refused = 1;
            GR_LOG("[wpn] camp: %s is not equipped: equip it in TotK's own menu (Tears cannot equip from the KH2 menu yet); "
                   "the Weapons slot stays %s", v->bw_name[k], g_wpn_use ? "the TotK weapon" : "the Keyblade");
        } else {
            g_wpn_use = out->wpn_set == 1;
            GR_LOG("[wpn] camp: Weapons slot -> %s", g_wpn_use ? "TotK weapon" : "Keyblade");
        }
        out->wpn_set = 0, out->bw_pick = 0;
    }
    if (out->sh_set) {
        int k = out->sh_idx;
        if (k != v->sh_cur && k >= 0 && k < v->sh_n && g_gr_equip) {   // (s321 bstance: LoK eqshield, armor_equip_ask(3, ...))
            gr_equip_ask(3, (int)v->sh_item[k], v->sh_actor[k], v->sh_name[k]);
            int r = gr_equip_tick(true);
            if (r != 1 && r != -1) refused = 1;
            else GR_LOG("[shield] camp: Shield -> %s (Guard %d)", v->sh_name[k], v->sh_guard[k]);
        } else if (k != v->sh_cur && k < 0 && g_gr_unequip) {   // (s321 polish: LoK eqshield None, linkpos_pouch_unequip(3))
            gr_equip_ask(3, -1, "", "None");
            int r = gr_equip_tick(true);
            if (r != 1 && r != -1) refused = 1;
            else GR_LOG("[shield] camp: Shield -> None (taken off)");
        } else if (k != v->sh_cur && k < 0 && g_gr_equip) {
            refused = 1;
            GR_LOG("[shield] camp: Shield None refused: this exe has no sora_totk_pouch_unequip (NEEDS EXE RELINK)");
        } else if (k != v->sh_cur) {
            refused = 1;
            GR_LOG("[shield] camp: Shield %s refused: change it in TotK's own menu (Tears cannot equip from the KH2 menu yet)",
                   k >= 0 && k < v->sh_n ? v->sh_name[k] : "None");
        } else GR_LOG("[shield] camp: Shield -> %s (already equipped)", k >= 0 ? v->sh_name[k] : "None");
        out->sh_set = 0;
    }
    if (out->ar_set > 0 && out->ar_set <= 3 && v->ar_on) {   // (s323 armour: LoK camp_frame's eqarmor block, armor_equip_ask(4 + slot, ...))
        int a = out->ar_set - 1, k = out->ar_idx, cur = -1;
        for (int j = 0; j < v->ar_n[a]; j++) if (v->ar_eq[a][j]) cur = j;
        bool worn = strcmp(v->arm_name[a], "None") != 0;
        if (k >= v->ar_n[a] || k < -1) refused = 1, GR_LOG("[armor] camp: %s row: a bad entry %d refused", GR_ASLOT[a], k);
        else if (k >= 0 && k == cur) GR_LOG("[armor] camp: %s -> %s (already worn)", GR_ASLOT[a], v->ar_name[a][k]);
        else if (k < 0 && !worn) GR_LOG("[armor] camp: %s -> None (nothing worn)", GR_ASLOT[a]);
        else if (k < 0 && v->ar_unk[a]) {   // (LoK s288: the page refuses it first)
            refused = 1;
            GR_LOG("[armor] camp: %s None refused: the worn piece is not in the list (take it off in TotK's own menu)", GR_ASLOT[a]);
        } else {
            if (k >= 0) gr_equip_ask(4 + a, (int)v->ar_item[a][k], v->ar_actor[a][k], v->ar_name[a][k]);
            else gr_equip_ask(4 + a, -1, "", "None");
            int r = gr_req_tick(&GQA[a], true);
            if (r != 1 && r != -1) refused = 1;
            else GR_LOG("[armor] camp: %s -> %s (Defense %d)", GR_ASLOT[a], k >= 0 ? v->ar_name[a][k] : "None", k >= 0 ? v->ar_def[a][k] : 0);
        }
        out->ar_set = 0;
    }
    if (out->ar_set) GR_LOG("[armor] camp: armor slot %d refused (shown only)", out->ar_set - 1), out->ar_set = 0, refused = 1;
    return refused;
}
// (camp hooks, sora_totk_camp.h: TC / tc_vals / cp_cust_go_)
static bool gr_camp_on(void) { return g_gr_on && GT.nw; }
static void gr_camp_vals(CpVals *v) { gr_fill_vals(v); }
static bool gr_camp_out(CpOut *out) {
    if (!out->wpn_set && !out->sh_set && !out->ar_set) return false;
    if (gr_pick(out, &TC.v)) {
        out->se = CP_SE_ERROR;
        tc_vals(&TC.v, &TC.snap);
        if (TC.page.page == 4 && TC.page.sub == 1) cp_cust_go_(&TC.page, &TC.seq, &TC.v, 1, false);   // (the rows as they really are)
    } else tc_vals(&TC.v, &TC.snap);
    return true;
}
// the camp hooks on (gear_init; the host test): the Shield row, the Armor rows (CpVals.arm_n), the tab with TOTK_SORA_WPN
static void gr_camp_hooks(void) {
    g_eqshield = 1, g_eqarmor = g_gr_eqarm != 0;   // (camp_init set the BotW parts off; eqarmor 0 = LoK's s120 show-only rows; s323 armour:
                                                   // 1 = the pickers, but only when gr_arm_can(): CpVals.ar_on)
    g_eqtabs = g_wpn_on;
    g_tc_gear_on = gr_camp_on, g_tc_gear_vals = gr_camp_vals, g_tc_gear_out = gr_camp_out;
}
#endif

// (hits hooks, sora_totk_hits.h) the main hand's segment stretched to the weapon (true = the weapon is in use)
static bool gr_hit_reach(float seg[6]) {
    if (!gr_wpn_active()) return false;
    gr_reach(seg, gr_len(GS.wpn.w));
    return true;
}
static int gr_hit_dmg(int power, char *why, int n) {
    if (!gr_wpn_active()) return 0;
    int d = gr_dmg(GS.wpn.value, power);
    g_gr_hits++;   // (s321 gear2: called once per landed hit with the weapon -> one durability point, LoK wpn_wear(1))
    snprintf(why, (size_t)n, "[wpn] %s: Attack %d (base %d, fused %s %+d, up %+d) x power %d%% x wpace %d%% = %d", GS.wpn.w->name[0] ? GS.wpn.w->name : GS.wpn.actor,
             GS.wpn.value, GS.wpn.w->attack, GS.wpn.fuse_actor[0] ? GS.wpn.fuse_actor : "none", GS.wpn.value - GS.wpn.w->attack - GS.wpn.up, GS.wpn.up, power, g_wpace, d);
    return d;
}
// levels sidecar "wpnuse" (LoK sora_levels.h: 1 = the weapon, 0 = the Keyblade; missing = 1)
static void gr_sc_out(FILE *f) { fprintf(f, ",\"wpnuse\":%d", g_wpn_use != 0); }
static void gr_sc_in(const char *json, int found, const char *why) {
    const char *k = found ? strstr(json, "\"wpnuse\":") : NULL;
    g_wpn_use = k ? atoi(k + 9) != 0 : 1, g_wpn_last[0] = 0;
    GR_LOG("[wpn] %s: wpnuse %d (%s)", why, g_wpn_use, k ? "sidecar" : "no key: the TotK weapon");
}


#ifndef SORA_GEAR_HOST
// ---- the game side: GameData (sora_totk_items.h's walk, its own copy: items may be off)
static struct {
    uint64_t (*gdm)(void);
    int (*rd)(uint64_t, void *, uint32_t);
} GX;
static const struct { uint32_t hash, tab, stride, off; int str; const char *name; } GM[GP_N] = {
    [GP_WNAME] = {0x65efd0beu, 0x668, 0x90, 0x70, 1, "Pouch.Weapon.Content.Name"},
    [GP_WLIFE] = {0x8b12d062u, 0x128, 0x40, 0x20, 0, "Pouch.Weapon.Content.Life"},
    [GP_WFUSE] = {0x80707cadu, 0x668, 0x90, 0x70, 1, "Pouch.Weapon.Content.Combined.Name"},
    [GP_WETYPE] = {0xdd846288u, 0x2a8, 0x50, 0x20, 0, "Pouch.Weapon.Content.Effect.Type"},
    [GP_WEVAL] = {0xfda1d214u, 0x128, 0x40, 0x20, 0, "Pouch.Weapon.Content.Effect.Value"},
    [GP_WEQ] = {0xb80e3dbbu, 0x128, 0x40, 0x20, 0, "Pouch.Weapon.EquipIndex"},
    [GP_SNAME] = {0x273190f4u, 0x668, 0x90, 0x70, 1, "Pouch.Shield.Content.Name"},
    [GP_SLIFE] = {0xc3416d19u, 0x128, 0x40, 0x20, 0, "Pouch.Shield.Content.Life"},
    [GP_SFUSE] = {0xc95833d9u, 0x668, 0x90, 0x70, 1, "Pouch.Shield.Content.Combined.Name"},
    [GP_SETYPE] = {0x464b410cu, 0x2a8, 0x50, 0x20, 0, "Pouch.Shield.Content.Effect.Type"},
    [GP_SEVAL] = {0xa6a38304u, 0x128, 0x40, 0x20, 0, "Pouch.Shield.Content.Effect.Value"},
    [GP_SEQ] = {0x350ad90eu, 0x128, 0x40, 0x20, 0, "Pouch.Shield.EquipIndex"},
    [GP_ANAME] = {0x754e8549u, 0x668, 0x90, 0x70, 1, "Pouch.Armor.Content.Name"},
    [GP_AHEAD] = {0xc88d0a1eu, 0x128, 0x40, 0x20, 0, "Pouch.Armor.EquipIndexes.Head"},
    [GP_AUPPER] = {0x632017b5u, 0x128, 0x40, 0x20, 0, "Pouch.Armor.EquipIndexes.Upper"},
    [GP_ABOTTOM] = {0x94ce9bbfu, 0x128, 0x40, 0x20, 0, "Pouch.Armor.EquipIndexes.Bottom"},
};
static uint64_t g_gm_arr[GP_N], g_gm_gdm;
static int g_gm_cnt[GP_N];
static bool g_gm_said;
static uint64_t gx_q(uint64_t a) { uint64_t v = 0; return GX.rd && GX.rd(a, &v, 8) ? v : 0; }
static uint32_t gx_d(uint64_t a) { uint32_t v = 0; return GX.rd && GX.rd(a, &v, 4) ? v : 0; }
static uint64_t gx_entry(uint64_t g, uint32_t tab, uint32_t stride, uint32_t h) {   // (items it_entry)
    uint64_t b = g + tab, ent = gx_q(b + 0x10), map = gx_q(b + 0x18);
    uint32_t n = gx_d(b + 0x24), cnt = gx_d(b + 8);
    if (!ent || !map || !n || n > (1u << 22)) return 0;
    uint32_t i = h % n;
    for (uint32_t s = 0; s < n && s < 4096; s++) {
        uint32_t kv[2] = {0, 0};
        if (!GX.rd(map + 8ull * i, kv, 8) || !kv[0]) return 0;
        if (kv[0] == h) return kv[1] < cnt ? ent + (uint64_t)kv[1] * stride : 0;
        i = i + 1 < n ? i + 1 : 0;
    }
    return 0;
}
static bool gx_bind(void) {
    uint64_t g = GX.gdm ? GX.gdm() : 0;
    if (!g) return false;
    if (g == g_gm_gdm && g_gm_cnt[GP_WNAME] && g_gm_cnt[GP_ANAME]) return true;
    g_gm_gdm = g;
    char miss[600];
    int k = 0;
    miss[0] = 0;
    for (int m = 0; m < GP_N; m++) {
        uint64_t e = gx_entry(g, GM[m].tab, GM[m].stride, GM[m].hash);
        uint32_t c0 = e ? gx_d(e + GM[m].off) : 0, c1 = e ? gx_d(e + GM[m].off + 16) : 0;
        g_gm_arr[m] = e ? gx_q(e + GM[m].off + 8) : 0;
        g_gm_cnt[m] = e && c0 == c1 && c0 > 0 && c0 <= 512 && g_gm_arr[m] ? (int)c0 : 0;
        if (!g_gm_cnt[m] && k < (int)sizeof miss - 100)
            k += snprintf(miss + k, sizeof miss - (size_t)k, "%s%s NOT bound (entry %#llx, counts %u %u)", k ? ", " : "", GM[m].name, (unsigned long long)e, c0, c1);
    }
    if (!g_gm_said || miss[0]) {
        g_gm_said = true;
        LOG("gear: pouch bound (GameDataMgr %#llx): %s; arrays weapon %d shield %d armour %d", (unsigned long long)g,
            miss[0] ? miss : "every member", g_gm_cnt[GP_WNAME], g_gm_cnt[GP_SNAME], g_gm_cnt[GP_ANAME]);
    }
    return g_gm_cnt[GP_WNAME] && g_gm_cnt[GP_ANAME];
}
static bool gx_geti(int m, int i, int32_t *v) {
    if (m < 0 || m >= GP_N || GM[m].str || i < 0 || i >= g_gm_cnt[m]) return false;
    return GX.rd(g_gm_arr[m] + 4ull * (unsigned)i, v, 4) == 1;
}
static bool gx_gets(int m, int i, char out[64]) {   // a String64 element: {char *p = elem + 0xc; u32 cap 0x40; char text[64]}
    if (m < 0 || m >= GP_N || !GM[m].str || i < 0 || i >= g_gm_cnt[m]) return false;
    uint64_t el = g_gm_arr[m] + 0x50ull * (unsigned)i, p = gx_q(el);
    if (p != el + 0xc || gx_d(el + 8) != 0x40 || GX.rd(p, out, 64) != 1) return false;
    out[63] = 0;
    return true;
}
static int gx_count(int m) { return m >= 0 && m < GP_N ? g_gm_cnt[m] : 0; }
static const GrIO g_gx_io = {gx_geti, gx_gets, gx_count};

// the table file: TOTK_SORA_GEAR_FILE, else <exe dir>/sora-data/world/totk_gear.txt, else the dev copy
static const char *gt_load(void) {
    static char used[420];
    char cand[3][400];
    int nc = 0;
    const char *e = sora_totk_cfg("TOTK_SORA_GEAR_FILE");
    if (e && *e) snprintf(cand[nc++], sizeof cand[0], "%s", e);
    char exe[MAX_PATH];
    DWORD k = GetModuleFileNameA(NULL, exe, sizeof exe);
    if (k > 0 && k < sizeof exe) {
        char *s = strrchr(exe, '\\'), *s2 = strrchr(exe, '/');
        if (s2 > s) s = s2;
        if (s) *s = 0, snprintf(cand[nc++], sizeof cand[0], "%s/sora-data/world/totk_gear.txt", exe);
    }
    snprintf(cand[nc++], sizeof cand[0], "D:/SoraBotW/data/world/totk_gear.txt");
    for (int c = 0; c < nc; c++) {
        FILE *f = fopen(cand[c], "rb");
        if (!f) continue;
        fseek(f, 0, SEEK_END);
        long n = ftell(f);
        fseek(f, 0, SEEK_SET);
        char *buf = n > 0 && n < (8l << 20) ? malloc((size_t)n + 1) : NULL;
        size_t got = buf ? fread(buf, 1, (size_t)n, f) : 0;
        fclose(f);
        if (buf) buf[got] = 0;
        int rows = gt_parse(buf);   // (owns buf)
        if (rows > 0 && GT.nw && GT.ns && GT.na) {
            snprintf(used, sizeof used, "%s", cand[c]);
            return used;
        }
        LOG("gear: %s: %s", cand[c], rows < 0 ? "not a gear file (TKGR 1)" : "no weapon / shield / armour rows in it");
        gt_free();
    }
    return NULL;
}

// (s321 bstance) TEST AID, never for players: TOTK_SORA_GEAR_TEST=<world s>:w<pouch entry>|s<pouch entry>[,...] = that pick
// (the TotK Weapons tab's / the Shield row's) through the page's own out path at that world second (max 4)
static struct { double t; char kind; int idx; } g_grt[4];
static int g_ngrt;
static double g_grt_dump_at = -1;   // (s321 polish) Link's gear slots logged at this world second (2 s after a pick)
static void gr_test_init(void) {
    const char *e = sora_totk_cfg("TOTK_SORA_GEAR_TEST");
    for (const char *p = e; p && *p && g_ngrt < 4;) {
        char *end;
        double t = strtod(p, &end);
        if (end == p || *end != ':' || !end[1] || !strchr("wshbl", end[1])) break;   // (s323 armour: h / b / l = Head / Body / Legs)
        g_grt[g_ngrt].t = t, g_grt[g_ngrt].kind = end[1], g_grt[g_ngrt].idx = (int)strtol(end + 2, &end, 10), g_ngrt++;
        p = *end == ',' ? end + 1 : end;
    }
    if (g_ngrt) LOG("gear TEST AID: %d KH2 menu pick(s) from world %.1f s", g_ngrt, g_grt[0].t);
}
static void gr_test_tick(void) {
#ifdef CP_BW_MAX
    double t = g_ngrt ? sora_totk_world_s() : -1;
    for (int i = 0; i < g_ngrt; i++) {
        if (g_grt[i].t < 0 || t < g_grt[i].t) continue;
        g_grt[i].t = -1;
        tc_vals(&TC.v, &TC.snap);
        CpOut out;
        memset(&out, 0, sizeof out);
        int n = -1;
        if (g_grt[i].kind == 'w') {
            for (int k = 0; k < TC.v.bw_n && n < 0; k++) n = TC.v.bw_item[k] == (uint64_t)g_grt[i].idx ? k : -1;
            out.wpn_set = 1, out.bw_pick = n + 1;
        } else if (g_grt[i].kind == 's') {
            for (int k = 0; k < TC.v.sh_n && n < 0; k++) n = TC.v.sh_item[k] == (uint64_t)g_grt[i].idx ? k : -1;
            out.sh_set = 1, out.sh_idx = n;
        } else {   // (s323 armour)
            int a = g_grt[i].kind == 'h' ? 0 : g_grt[i].kind == 'b' ? 1 : 2;
            for (int k = 0; k < TC.v.ar_n[a] && n < 0; k++) n = TC.v.ar_item[a][k] == (uint64_t)g_grt[i].idx ? k : -1;
            out.ar_set = a + 1, out.ar_idx = n;
        }
        char rows[400];
        int k = 0;
        rows[0] = 0;
        for (int j = 0; !out.ar_set && j < TC.v.bw_n && k < 300; j++)   // (s323 armour: an armour pick lists only its slot's rows)
            k += snprintf(rows + k, sizeof rows - (size_t)k, " w%d %s%s", (int)TC.v.bw_item[j], TC.v.bw_actor[j], TC.v.bw_eq[j] ? "*" : "");
        for (int j = 0; !out.ar_set && j < TC.v.sh_n && k < 300; j++)
            k += snprintf(rows + k, sizeof rows - (size_t)k, " s%d %s%s", (int)TC.v.sh_item[j], TC.v.sh_actor[j], j == TC.v.sh_cur ? "*" : "");
        if (out.ar_set)
            for (int j = 0; j < TC.v.ar_n[out.ar_set - 1] && k < 300; j++)
                k += snprintf(rows + k, sizeof rows - (size_t)k, " %c%d %s%s", g_grt[i].kind, (int)TC.v.ar_item[out.ar_set - 1][j], TC.v.ar_actor[out.ar_set - 1][j],
                              TC.v.ar_eq[out.ar_set - 1][j] ? "*" : "");
        LOG("gear TEST AID: world %.2f s: the KH2 page picks %s pouch entry %d (row %d of %d); rows (* = equipped):%s%s", t,
            g_grt[i].kind == 'w' ? "TotK Weapons tab" : g_grt[i].kind == 's' ? "Shield row" : out.ar_set == 1 ? "Head row" : out.ar_set == 2 ? "Body row" : "Legs row",
            g_grt[i].idx, n, g_grt[i].kind == 'w' ? TC.v.bw_n : g_grt[i].kind == 's' ? TC.v.sh_n : TC.v.ar_n[out.ar_set - 1], rows,
            out.ar_set && !TC.v.ar_on ? " (the armour rows are show only: TOTK_SORA_EQ_ARMOR=0 or an old exe)" : "");
        bool armour = out.ar_set != 0;   // (s323 armour: no gear-slot dump after an armour pick; the "[armor] worn" line shows it)
        if (n >= 0 || (g_grt[i].kind != 'w' && g_grt[i].idx < 0)) gr_camp_out(&out), g_grt_dump_at = armour ? -1 : t + 2;   // (s321 polish: s-1 = None; s323: h/b/l-1)
        break;
    }
#endif
}
static void gear_init(void) {
    const char *e;
    if ((e = sora_totk_cfg("TOTK_SORA_GEAR")) && *e) g_gr_on = *e == '1';
    if ((e = sora_totk_cfg("TOTK_SORA_SHIELD_DEF")) && *e) g_gr_shdef = *e == '1';
    if ((e = sora_totk_cfg("TOTK_SORA_WPN")) && *e) g_wpn_on = *e == '1';
    if ((e = sora_totk_cfg("TOTK_SORA_WPACE")) && *e) g_wpace = atoi(e) < 1 ? 1 : atoi(e) > 400 ? 400 : atoi(e);
    if ((e = sora_totk_cfg("TOTK_SORA_WPNFAKE")) && *e) g_wpn_fake = atoi(e);
    if ((e = sora_totk_cfg("TOTK_SORA_GEAR_LOG")) && *e) g_gr_log = *e == '1';
    if ((e = sora_totk_cfg("TOTK_SORA_EQ_ARMOR")) && *e) g_gr_eqarm = *e == '1';   // (s323 armour)
    if (!g_gr_on) { LOG("gear off (TOTK_SORA_GEAR=1 = Link's TotK armour / shield / weapons on KH2's Equipment page)"); return; }
    HMODULE exe = GetModuleHandleA(NULL);
    GX.gdm = (uint64_t (*)(void))(void *)GetProcAddress(exe, "sora_totk_gdm");
    GX.rd = (int (*)(uint64_t, void *, uint32_t))(void *)GetProcAddress(exe, "sora_totk_mem_read");
    if (!GX.gdm || !GX.rd) { LOG("gear: off: the exe lacks %s%s", GX.gdm ? "" : "sora_totk_gdm ", GX.rd ? "" : "sora_totk_mem_read"); g_gr_on = 0; return; }
    const char *used = gt_load();
    if (!used) { LOG("gear: off: no gear table (the installer's sora-data/world/totk_gear.txt; TOTK_SORA_GEAR_FILE)"); g_gr_on = 0; return; }
#ifdef CP_BW_MAX
    gr_camp_hooks();
#endif
    if (g_wpn_on) g_hit_wpn_reach = gr_hit_reach, g_hit_wpn_dmg = gr_hit_dmg, tl_extra_add("wpnuse", gr_sc_out, gr_sc_in);
    g_gr_equip = (GrEquipFn)(void *)GetProcAddress(exe, "sora_totk_pouch_equip"), g_gr_io = &g_gx_io;   // (s321 bstance)
    g_gr_unequip = (GrUnequipFn)(void *)GetProcAddress(exe, "sora_totk_pouch_unequip");   // (s321 polish)
    int (*caps)(void) = (int (*)(void))(void *)GetProcAddress(exe, "sora_totk_pouch_caps");   // (s323 armour)
    if (caps) g_gr_caps = caps();
    if ((e = sora_totk_cfg("TOTK_SORA_UNEQUIP_HAND")) && *e) g_gr_unhand = *e != '0';
    gr_test_init();
    LOG("gear ON: %s (%d weapons, %d shields, %d armour pieces, %d fuse materials); Armor rows + Shield row, shield Def %s, "
        "TotK Weapons tab + Sora swings the weapon %s (wpace %d%%)%s", used, GT.nw, GT.ns, GT.na, GT.nm,
        g_gr_shdef ? "ON (Guard / 10)" : "off (TOTK_SORA_SHIELD_DEF=1)", g_wpn_on ? "ON" : "off (TOTK_SORA_WPN=1)", g_wpace,
        g_wpn_fake ? " (TOTK_SORA_WPNFAKE test weapon)" : "");
    LOG("[wpn] equip from the KH2 menu: %s", g_gr_equip ? "ON (the TotK Weapons tab + the Shield row equip through TotK's own pouch equip, sora_totk_pouch_equip)"
                                                        : "off: this exe has no sora_totk_pouch_equip (NEEDS EXE RELINK): picks of another weapon / shield are refused");
    LOG("[shield] Shield row None from the KH2 menu: %s", g_gr_unequip ? (g_gr_unhand ? "ON (TotK's own pouch unequip + Link's EquipmentUser lets go of slot 4)"
                                                                       : "ON (TotK's own pouch unequip, as its pause menu)")
                                                         : "off: this exe has no sora_totk_pouch_unequip (NEEDS EXE RELINK): None is refused");
    LOG("[armor] wear / take off from the KH2 menu (LoK eqarmor): %s", gr_arm_can() ? "ON (the Head / Body / Legs pickers, None first; TotK's own armour equip + per-slot take-off)"
                                                                     : !g_gr_eqarm ? "off (TOTK_SORA_EQ_ARMOR=1): the Armor rows are show only"
                                                                                   : "off: this exe has no armour equip (sora_totk_pouch_caps, NEEDS EXE RELINK): the Armor rows are show only");
}

// every player update in the world (game thread): the snapshot every 250 ms, the change lines
static void gear_tick(bool world) {
    if (!g_gr_on || !world) return;
    static double next;
    if (gr_reqs_on() && gx_bind()) gr_reqs_tick();   // (s321 bstance: a KH2 menu pick the paused menu could not equip yet, LoK wpn_tick; s323: + the armour rows)
    gr_test_tick();                                  // (s321 bstance: TEST AID, off by default)
    if (g_gr_refresh_now) g_gr_refresh_now = false, next = 0;
    double now = qpc_ms();
    if (now < next) return;
    next = now + 250;
    g_gr_base = !g_kbt_form || g_kbt_form() < 0;
    if (!gx_bind()) { if (GS.ok) LOG("gear: pouch not readable"); GS.ok = false; return; }
    static char last_w[100] = "?", last_s[100] = "?", last_a[160] = "?";
    static int last_life = -1;
    gr_refresh(&g_gx_io);
    char b[160];
    snprintf(b, sizeof b, "%s+%s/%d", GS.has_wpn ? GS.wpn.actor : "", GS.wpn.fuse_actor, GS.wpn.value);
    if (strcmp(b, last_w) || g_gr_log) {
        if (GS.has_wpn)
            LOG("[wpn] Link's TotK weapon: %s (%s, %s, Attack %d = base %d + fused %s %+d + up %+d, life %d/%d, reach %.2f m)%s",
                GS.wpn.w->name[0] ? GS.wpn.w->name : "?", GS.wpn.actor, GS.wpn.w->type == 1 ? "two-handed" : GS.wpn.w->type == 2 ? "spear" : "one-handed",
                GS.wpn.value, GS.wpn.w->attack, GS.wpn.fuse_actor[0] ? GS.wpn.fuse_actor : "none", GS.wpn.value - GS.wpn.w->attack - GS.wpn.up, GS.wpn.up,
                GS.wpn.life, GS.wpn.life_max, gr_len(GS.wpn.w), gr_wpn_active() ? ": Sora swings it" : g_wpn_on ? (g_wpn_use ? ": not now (a Drive Form)" : ": the Keyblade is picked") : "");
        else LOG("[wpn] Link has no TotK weapon Sora can swing%s%s", GS.wpn.actor[0] ? ": " : "", GS.wpn.actor[0] ? GS.wpn.actor : "");
        snprintf(last_w, sizeof last_w, "%s", b), last_life = GS.wpn.life;
    } else if (GS.has_wpn && GS.wpn.life != last_life) LOG("[wpn] %s life %d/%d", GS.wpn.actor, GS.wpn.life, GS.wpn.life_max), last_life = GS.wpn.life;
    snprintf(b, sizeof b, "%s+%s/%d", GS.has_shd ? GS.shd.actor : GS.shd.actor[0] ? "?" : "", GS.shd.fuse_actor, GS.shd.value);
    if (strcmp(b, last_s) || g_gr_log) {   // (LoK "[shield] equipped X: Guard G (modifier value V ...) -> Def +N")
        if (GS.has_shd)
            LOG("[shield] equipped %s (%s): Guard %d (base %d, fused %s, up %+d) -> Def +%d%s", GS.shd.s->name, GS.shd.actor, GS.shd.value, GS.shd.s->guard,
                GS.shd.fuse_actor[0] ? GS.shd.fuse_actor : "none", GS.shd.up, gr_shield_def(GS.shd.value), g_gr_shdef ? "" : " (TOTK_SORA_SHIELD_DEF off: not added)");
        else LOG("[shield] equipped %s: Def +0", GS.shd.actor[0] ? GS.shd.actor : "(none)");
        snprintf(last_s, sizeof last_s, "%s", b);
    }
    snprintf(b, sizeof b, "%s/%s/%s", GS.arm_actor[0], GS.arm_actor[1], GS.arm_actor[2]);
    if (strcmp(b, last_a) || g_gr_log) {
        LOG("[armor] worn: Head %s (Def %d), Body %s (Def %d), Legs %s (Def %d)%s", GS.arm_name[0], GS.arm_def[0], GS.arm_name[1], GS.arm_def[1],
            GS.arm_name[2], GS.arm_def[2], GS.arm_unk[0] | GS.arm_unk[1] | GS.arm_unk[2] ? " (a piece not in the table: Def 0)" : "");
        snprintf(last_a, sizeof last_a, "%s", b);
    }
}

// ---- (s321 gear2) Link's weapon IN Sora's hand + its wear, LoK sora_wpn.h wpn_tick / wpn_hand_off / wpn_wear, through the
// exe's general attach bridge (runtime/sora_attach.h: TotK draws its own weapon actor, fused material included, on Sora's grip).
typedef int (*GrAttachFn)(int, uint64_t, uint32_t, int, const float *, int);
typedef int (*GrGearFn)(int, uint64_t *, uint32_t *, char *, int);
typedef int (*GrLifeFn)(uint64_t, uint32_t, int *);
typedef int (*GrHitFn)(uint64_t, uint32_t, int, int, int, const float *, const float *);
static struct {
    GrAttachFn attach;
    void (*detach)(int), (*lead)(int);
    int (*shown)(int);
    GrGearFn gear;
    GrLifeFn life;
    GrHitFn hit;
    bool bound;
    uint64_t actor;   // Link's weapon actor in Sora's hand now (0 = none)
    uint32_t id;
    int eu;           // its EquipmentUser slot
    bool hand;        // this update's "in his hand" as told to the exe (LoK g_wpn_hand)
} GH = {.eu = -1};
#define GR_SLOT 0     // the attach slot of the weapon (sora_attach.h; the next users take 1..)
static void gr_hand_bind(void) {
    if (GH.bound) return;
    GH.bound = true;
    HMODULE exe = GetModuleHandleA(NULL);
    GH.attach = (GrAttachFn)(void *)GetProcAddress(exe, "sora_totk_attach");
    GH.detach = (void (*)(int))(void *)GetProcAddress(exe, "sora_totk_detach");
    GH.lead = (void (*)(int))(void *)GetProcAddress(exe, "sora_totk_attach_lead");
    GH.shown = (int (*)(int))(void *)GetProcAddress(exe, "sora_totk_attach_shown");
    GH.gear = (GrGearFn)(void *)GetProcAddress(exe, "sora_totk_link_gear");
    GH.life = (GrLifeFn)(void *)GetProcAddress(exe, "sora_totk_actor_life");
    GH.hit = (GrHitFn)(void *)GetProcAddress(exe, "sora_totk_hit");
    LOG("[wpn] exe exports: sora_totk_attach %s, sora_totk_link_gear %s, sora_totk_actor_life %s, sora_totk_hit %s",
        GH.attach && GH.detach && GH.shown ? "found" : "MISSING (Sora keeps drawing the Keyblade: NEEDS EXE RELINK)",
        GH.gear ? "found" : "MISSING", GH.life ? "found" : "MISSING", GH.hit ? "found" : "MISSING (no wear)");
}
// LoK's hand numbers (sora_wpn.h): wgz cm the model origin sits past the grip per type, wroll 180 (s130 user: the axe's edge
// leads), wpitch / wyaw 0; the monster arms: yaw -90, their scale and grip point (g_warm, s131 / s260 GUESS values)
static int g_wroll = 180, g_wpitch = 0, g_wyaw = 0, g_wyaw_arm = -90, g_wlead = 17, g_wpn_wear = 1;
static const float GR_ARM_GYZ[3][2] = {{-0.02f, 0.03f}, {-0.013f, -0.006f}, {0.004f, 0.048f}};
static void gr_hand_off(const GrWpn *w, float off[8]) {   // LoK wpn_hand_off (rx = false: Tears has no Roxas)
    int a = -1;
    for (int i = 0; i < 3 && w; i++) if (!strcmp(w->actor, GR_ARM[i].actor)) a = i;
    int t = w && w->type >= 0 && w->type < 3 ? w->type : 0;
    off[0] = w && a < 0 ? -(float)g_wgz[t] / 100.0f : 0;   // (minus: the exe puts the origin at grip - Z*off; LoK wants grip + Z*wgz)
    off[1] = (float)g_wroll, off[2] = (float)g_wpitch, off[3] = (float)(g_wyaw + (a >= 0 ? g_wyaw_arm : 0));
    off[4] = a >= 0 ? (float)GR_ARM[a].s_pct / 100.0f : 1.0f;
    off[5] = a >= 0 ? (float)GR_ARM[a].gx_cm / 100.0f : 0, off[6] = a >= 0 ? GR_ARM_GYZ[a][0] : 0, off[7] = a >= 0 ? GR_ARM_GYZ[a][1] : 0;
}
// Link's EquipmentUser slot holding the equipped weapon (its actor name = the pouch's); -1 none
static int gr_find_weapon(uint64_t *actor, uint32_t *id) {
    char nm[64];
    for (int eu = 0; eu < 8; eu++)
        if (GH.gear(eu, actor, id, nm, sizeof nm) && !strcmp(nm, GS.wpn.actor)) return eu;
    return -1;
}
// every player update in the world (LoK wpn_tick(drawn)): drawn = Sora is drawn and holds things (not in a mimic: his
// Keyblade is hidden there too, LoK's bow / carry rule, user s251 "disappear the same way the keyblade does")
static void gear_hand(bool drawn) {
    if (g_grt_dump_at >= 0 && sora_totk_world_s() >= g_grt_dump_at) {   // (s321 polish, TEST AID: Link's EquipmentUser slots after a pick)
        g_grt_dump_at = -1;
        gr_hand_bind();
        char nm[64], all[400];
        int k2 = 0;
        all[0] = 0;
        uint64_t a = 0;
        uint32_t id = 0;
        for (int k = 0; k < 8 && GH.gear && k2 < 340; k++)
            if (GH.gear(k, &a, &id, nm, sizeof nm)) k2 += snprintf(all + k2, sizeof all - (size_t)k2, " [%d] %s", k, nm);
        LOG("gear TEST AID: Link's gear slots 2 s after the pick:%s", all[0] ? all : " (none)");
    }
    bool on = drawn && gr_wpn_active() && !g_wpn_fake;
    if (on || GH.actor) gr_hand_bind();
    if (!GH.attach) return;
    if (on) {
        uint64_t a = 0;
        uint32_t id = 0;
        int eu = gr_find_weapon(&a, &id);
        static int said;
        if (eu < 0) {
            if (!said++) {   // (once: which gear Link has, to see why)
                char nm[64];
                for (int k = 0; k < 8; k++) if (GH.gear(k, &a, &id, nm, sizeof nm)) LOG("[wpn] Link's gear slot %d: %s", k, nm);
                LOG("[wpn] %s not found in Link's gear slots: Sora keeps the Keyblade", GS.wpn.actor);
            }
            on = false;
        } else {
            if (a != GH.actor || id != GH.id) {
                int al = -1;
                bool ok = GH.life && GH.life(a, id, &al);
                LOG("[wpn] %s (gear slot %d, actor %llx) goes to Sora's hand; its Life component %s %d, the pouch's life %d/%d", GS.wpn.actor, eu,
                    (unsigned long long)a, ok ? "life" : "NONE", al, GS.wpn.life, GS.wpn.life_max);
                g_gr_hits = 0;
            }
            GH.actor = a, GH.id = id, GH.eu = eu;
            float off[8];
            gr_hand_off(GS.wpn.w, off);
            if (GH.lead) GH.lead(g_wlead);
            GH.attach(GR_SLOT, a, id, -1 /* SORA_ATTACH_GRIP */, off, 1 /* SORA_ATTACH_SHOW */);
            said = 0;
        }
    }
    if (!on && GH.actor) {
        GH.detach(GR_SLOT);
        LOG("[wpn] %s back to Link's hidden gear (%s)", GS.wpn.actor[0] ? GS.wpn.actor : "the weapon", !drawn ? "Sora not drawn / in a mimic" : "not in use");
        GH.actor = 0;
    }
    GH.hand = on;
    // LoK wpn_wear: one durability point per enemy hit, through TotK's own damage on the weapon (AttackType 13 Durability on
    // its Life component, delivered in its Life update by the sorahit set: the game lowers it, syncs the pouch and breaks it)
    if (g_gr_hits > 0 && GH.actor && GH.hit && g_wpn_wear) {
        int before = -1, n = g_gr_hits > 20 ? 20 : g_gr_hits;
        bool lc = GH.life && GH.life(GH.actor, GH.id, &before);
        int q = lc ? GH.hit(GH.actor, GH.id, n, 13, 0, NULL, NULL) : 0;
        static unsigned nw;
        if (nw++ < 8 || nw % 100 == 0)
            LOG("[wpn] wear #%u: %d hit(s) on %s (its life %d, pouch %d/%d) -> %s", nw, n, GS.wpn.actor, before, GS.wpn.life, GS.wpn.life_max,
                !lc ? "no Life component: NOT worn" : q ? "queued for its Life update" : "refused by the exe");
    }
    g_gr_hits = 0;
}
static bool gear_hand_shown(void) { return GH.actor && GH.shown && GH.shown(GR_SLOT); }   // (LoK linkpos_weapon_shown: hide the Keyblade)
static void gear_unload(void) {
    if (GH.actor && GH.detach) GH.detach(GR_SLOT);
    GH.actor = 0;
    gt_free();
}
#endif   // SORA_GEAR_HOST
