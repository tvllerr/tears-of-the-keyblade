// Sora in TotK (Tears of the Keyblade), s321 bstance helper: the pouch-equip bridge for the KH2 Equipment page (Legend of
// Kairi's linkpos_weapon_equip / linkpos_pouch_equip, sw-a41 runtime/linkpos.c pouch_equip_: "equip one weapon-pouch item
// the way BotW's own quick weapon selector does"). Declared in sora_world.h, exported into totk.dll.a for the driver
// (tools/sora/driver/sora_totk_gear.h, looked up by name: an older exe has no export and the page keeps refusing).
//
// TotK 1.4.3 (main = MOD_MAIN_BASE), read with Ghidra headless on the user's exefs (project copy
// D:/SoraBotW/sb/s321/bstance/gh; report recon/s321/S321_HELPER_BSTANCE.md):
//   [[main+0x39601e8]] = the pouch manager (the "this" of every pouch call below; the BSA node
//     OneShotEquipActiveEquipmentFromPouch main+0x252343c loads it from there, so does OneShotChangeEquipmentForPouch).
//   main+0x20a1128 (mgr, type, index, copy) = TotK's own pouch equip, the call TotK's pause menu (main+0x2173d18 ..), its
//     equipment sync (main+0x20ac7cc) and OneShotEquipActiveEquipmentFromPouch make (copy -1 = the live pouch copy,
//     mgr+0x188). type 0 weapon -> main+0x20a837c, 3 shield -> main+0x20a8ad0: each reads the pouch entry (GameData
//     Pouch.<Weapon|Shield>.Content[index]), refuses an empty entry or the one already equipped (returns 0), caches its
//     name / life / fuse, writes Pouch.<..>.EquipIndex = index (GameData set main+0x16fdcc) and marks the pouch dirty;
//     then, when mgr+0x480 (Link's EquipmentUser) is set, main+0x1b72ec4(eu, slot 0 weapon / 4 shield) lets go of the
//     actor in that slot (only when one is there and its state allows it: main+0x31cf00) so the EquipmentUser builds the
//     newly equipped one from the pouch. Returns 1 when the pouch took it.
//   Pouch types (main+0xd61a80 / main+0x20c0750): 0 weapon, 1 bow, 2 arrow, 3 shield, 4 armour, ... Only 0, 1, 3 and (s323)
//     4 are taken here (Legend of Kairi's Equipment page: a weapon tab, a Shield row and the Head / Body / Legs armour rows).
//     (s323 bow) 1 = the bow: main+0x20a1128's case 1 calls main+0x20a871c, then lets go of EquipmentUser slot 3 (VERIFIED
//     static, the s321 bstance decompile sb/s321/bstance/gh/out/n3.c). Only the driver's TEST AID uses it (TOTK_SORA_BOW_TEST_EQUIP:
//     a test save with bows but none equipped); no menu row (Legend of Kairi has no bow row).
//     (s323 armour) 4 = armour (LoK eqarmor: sw-a41 sora_camp.h armor_equip_ask(4 + slot), sora_armfix.h armfix_equip):
//     main+0x20a1128's case 4 returns main+0x20a8e54(mgr, index, copy) and lets go of NO EquipmentUser slot (VERIFIED
//     static, sb/s323/worldrecon/ghidra/out/pequip.c + parmor.c). 0x20a8e54 reads Pouch.Armor.Content[index] (300 entries),
//     takes a conflicting worn piece off (main+0x20a9a28(mgr, 4, worn, copy, 0, 1)), finds the slot from the piece's
//     PouchSort tag (PouchSort_Armor_Head / _Upper / _Lower), writes Pouch.Armor.EquipIndexes.<slot> = index and marks the
//     pouch dirty. TotK keeps one EquipIndex per slot, so LoK's armfix (several worn marks per slot) has nothing to repair.
// Safety: game thread only (inside the player update: kern_cpu() is that thread's guest Cpu, else -1 "not now", as LoK's
// "outside linkpos_frame"); the manager must be a game object and its EquipmentUser must be Link's own ([[Link + 0x228] +
// 0x230], sora_world_win.c's player) or empty; the Cpu is saved and put back around the call (sora_totk_set_life's way),
// with sp lowered 0x400 below the live one.
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <windows.h>

#include "host.h"
#include "layout.h"
#include "sora_host.h"
#include "sora_world.h"

#define SORA_API __declspec(dllexport)

#define POUCH_MGR_GOT 0x39601e8ull   // [[main + X]] = the pouch manager
#define POUCH_EQUIP 0x20a1128ull     // TotK's pouch equip (mgr, type, index, copy)
enum { PM_EU = 0x480, ACT_COMPS = 0x228, COMP_EU = 0x230 };

static int ok(uint64_t a, uint64_t n) { return a >= 0x10000 && a < (1ull << 47) && mem_guest_readable(a, n); }
static uint64_t q(uint64_t a) { return ok(a, 8) ? *(volatile const uint64_t *)(uintptr_t)a : 0; }
static int in_main(uint64_t v) { return v >= MOD_MAIN_BASE && v < MOD_MAIN_BASE + MOD_MAIN_SIZE; }
static int game_object(uint64_t p, uint64_t n) { return !(p & 7) && ok(p, n) && in_main(q(p)); }

static uint8_t g_pq_save[sizeof(Cpu)];   // game thread only
static unsigned g_pq_n;

SORA_API int sora_totk_pouch_equip(int type, int index) {
    if (rt_game_version != 143 || (type != 0 && type != 1 && type != 3 && type != 4) || index < 0 || index >= (type == 4 ? 300 : 40))
        return -3;   // (s323 armour: Pouch.Armor.Content holds 300 entries, the others 40)
    Cpu *c = kern_cpu();
    if (!c) return -1;   // (not the game thread: the driver tries again in the next update)
    uint64_t pp = q(MOD_MAIN_BASE + POUCH_MGR_GOT), mgr = q(pp), player = sora_world_player();
    if (!game_object(mgr, PM_EU + 8) || !game_object(player, ACT_COMPS + 8)) return -2;
    uint64_t eu = q(mgr + PM_EU), link_eu = q(q(player + ACT_COMPS) + COMP_EU);
    if (eu && eu != link_eu) {
        static unsigned said;
        if (!said++) rt_logf("[sora-equip] refused: the pouch manager's EquipmentUser %llx is not Link's (%llx)\n",
                             (unsigned long long)eu, (unsigned long long)link_eu);
        return -2;
    }
    memcpy(g_pq_save, c, sizeof(Cpu));
    uint64_t s = (c->sp - 0x400) & ~15ull;
    if (!ok(s - 0x100, 0x200)) return -1;
    c->sp = s;
    uint64_t r = rt_call(c, MOD_MAIN_BASE + POUCH_EQUIP, 4, mgr, (uint64_t)(uint32_t)type, (uint64_t)(uint32_t)index, (uint64_t)0xffffffffu);
    memcpy(c, g_pq_save, sizeof(Cpu));
    g_pq_n++;
    rt_logf("[sora-equip] #%u: type %d (%s) index %d -> %s (pouch manager %llx, Link's EquipmentUser %llx%s)\n", g_pq_n,
            type, type == 4 ? "armour" : type == 3 ? "shield" : type == 1 ? "bow" : "weapon", index, (r & 1) ? "taken" : "refused by TotK (empty / already equipped)",
            (unsigned long long)mgr, (unsigned long long)link_eu, eu ? "" : ", none in the manager: the pouch only");
    return (int)(r & 1);
}

// (s321 polish) Legend of Kairi's linkpos_pouch_unequip for the Shield row's "None" (LoK eqshield). TotK 1.4.3, read with
// Ghidra headless (project copy D:/SoraBotW/sb/s321/polish/gh; recon/s321/S321_HELPER_POLISH.md):
//   main+0x20a9a28 (mgr, type, armour index, copy, b, write) = TotK's own pouch unequip. TotK's pause menu calls it at
//     main+0x2126bc8 (and main+0x2175698) as (mgr, type, the EquipIndex it read, -1, 0, 1). For type 3 (its default
//     branch) the third argument is not read: it reads Pouch.Shield.EquipIndex itself (GameData get main+0x19f9d4, member
//     0x90b81999), returns 1 when it is < 0 (nothing on), else starts the manager's release request (mgr+0x200), writes
//     EquipIndex -1 (write = 1, GameData set main+0x16fdcc), marks the pouch dirty (mgr+0x1fcb4) and returns 1.
//   main+0x1b70a04 (eu, slot, 0, 0, 0, 0, 1) = Link's EquipmentUser lets go of the actor in that slot: what the BSA node
//     OneShotChangeEquipmentForPouch (main+0x2508804) does when the pouch's EquipIndex is < 0 (slot 4 = shield, 0 weapon,
//     3 bow). Only with hand = 1, and only for the manager's own EquipmentUser (= Link's, checked as in the equip).
// (s323 armour) LoK linkpos_pouch_unequip(4..6) for the eqarmor rows' "None": types 4 / 5 / 6 here = armour slot Head /
//   Upper / Lower (LoK's BotW pouch types; TotK has ONE armour pouch type, 4). Each calls TotK's own per-slot take-off
//   main+0x20aa9d4 (Head) / 0x20aaae4 (Upper) / 0x20aabf4 (Lower) (mgr, copy, write): it reads Pouch.Armor.EquipIndexes.<slot>
//   (member 0x5777012 / 0xedb97ebf / 0xeecbbe92) and, when >= 0, calls main+0x20a9a28(mgr, 4, that index, copy, 0, write);
//   it returns nothing (void). TotK's equipment sync main+0x20ac7cc calls the same three (VERIFIED static,
//   sb/s323/worldrecon/ghidra/out/aunq.c + esync.c; the Upper / Lower bodies by disassembly, s323 armour). hand is not used:
//   no EquipmentUser slot holds armour (case 4 of the equip lets go of none either).
#define POUCH_UNEQUIP 0x20a9a28ull
#define EU_RELEASE 0x1b70a04ull
static const uint64_t ARMOUR_OFF[3] = {0x20aa9d4ull, 0x20aaae4ull, 0x20aabf4ull};
SORA_API int sora_totk_pouch_caps(void) { return (1 | 2 | 8 | 16) | ((8 | 16 | 32 | 64) << 8); }
SORA_API int sora_totk_pouch_unequip(int type, int hand) {
    if (rt_game_version != 143 || type < 3 || type > 6) return -3;
    Cpu *c = kern_cpu();
    if (!c) return -1;
    uint64_t pp = q(MOD_MAIN_BASE + POUCH_MGR_GOT), mgr = q(pp), player = sora_world_player();
    if (!game_object(mgr, PM_EU + 8) || !game_object(player, ACT_COMPS + 8)) return -2;
    uint64_t eu = q(mgr + PM_EU), link_eu = q(q(player + ACT_COMPS) + COMP_EU);
    if (eu && eu != link_eu) return -2;
    memcpy(g_pq_save, c, sizeof(Cpu));
    uint64_t s = (c->sp - 0x400) & ~15ull;
    if (!ok(s - 0x100, 0x200)) return -1;
    c->sp = s;
    if (type >= 4) {   // (s323 armour)
        rt_call(c, MOD_MAIN_BASE + ARMOUR_OFF[type - 4], 3, mgr, (uint64_t)0xffffffffu, (uint64_t)1);
        memcpy(c, g_pq_save, sizeof(Cpu));
        g_pq_n++;
        rt_logf("[sora-equip] #%u: unequip type %d (armour %s) -> called TotK's take-off main+%#llx (pouch manager %llx)\n", g_pq_n, type,
                type == 4 ? "Head" : type == 5 ? "Upper" : "Lower", (unsigned long long)ARMOUR_OFF[type - 4], (unsigned long long)mgr);
        return 1;
    }
    uint64_t r = rt_call(c, MOD_MAIN_BASE + POUCH_UNEQUIP, 6, mgr, (uint64_t)(uint32_t)type, (uint64_t)0, (uint64_t)0xffffffffu,
                         (uint64_t)0, (uint64_t)1);
    memcpy(c, g_pq_save, sizeof(Cpu));
    int handed = 0;
    if ((r & 1) && hand && eu && game_object(eu, 8)) {
        c->sp = s;
        rt_call(c, MOD_MAIN_BASE + EU_RELEASE, 7, eu, (uint64_t)4, (uint64_t)0, (uint64_t)0, (uint64_t)0, (uint64_t)0, (uint64_t)1);
        memcpy(c, g_pq_save, sizeof(Cpu));
        handed = 1;
    }
    g_pq_n++;
    rt_logf("[sora-equip] #%u: unequip type %d (shield) -> %s%s (pouch manager %llx, Link's EquipmentUser %llx)\n", g_pq_n, type,
            (r & 1) ? "taken (Pouch.Shield.EquipIndex -1, TotK's pause-menu call)" : "refused by TotK",
            handed ? " + the EquipmentUser let go of slot 4" : "", (unsigned long long)mgr, (unsigned long long)link_eu);
    return (int)(r & 1);
}
