// Sora in TotK (s320 abilcmd): Link's TotK abilities (the ability wheel on L: Ultrahand, Fuse, Ascend, Recall,
// Autobuild, the Purah Pad camera) for the driver's KH2 command-menu page (tools/sora/driver/sora_totk_abilcmd.h).
// TotK 1.4.3 only (every call returns 0 on other game versions). Game-thread calls: the driver calls them from the
// player update (runtime/sora_host_win.c sora_player_hook), which is where TotK's own player code runs.
//
// What is read (runtime/sora_ability_win.c, guest reads through mem_guest_readable only):
//   the Player actor's components +0x228 -> +0x478 = the SpecialPower component: +0x6c the current ability (the one L
//   uses), +0x68 the requested one (GUESS, weeping-of-the-empire's 1.0.0 field "mRequestedSpecialPower", which the
//   actor's update copies to the current one; checked live in the s320 abilcmd runs), +0x20 + 8 * type = each
//   ability's object, its +0xc == 1 while that ability is in use (main+0x1d018a0, main+0xc7f440 read it, VERIFIED
//   Ghidra 1.4.3); the components' AS component +0x158: its slot i at +0x1f0 + 8 * i, the verb at +0x28 (or +0x4c when
//   +0x28 is 0x11c), slot 1 carries verb 61 UseSpecialPower (main+0x1d018a0's check, VERIFIED Ghidra 1.4.3).
//   GameData Bool flags: [[main+0x395dff0]] = GameDataMgr, the getter main+0x4561c (its static table: key/index map
//   +0x20 of size +0x2c, linear probe from hash % size, entries +0x18 x 0x18 B, value byte +0x16, index < count +0x10).
//   Ability types (SpecialPowerType, weeping + GameDataList's PlayerStatus.CurrentSpecialPower values): 0 none,
//   1 UltraHand, 2 OneTouchBond (Fuse), 3 CeilingClipper (Ascend), 4 ReverseRecorder (Recall), 5 AutoBuilder,
//   6 SheikahCamera, 7 Map, 8 Amiibo. Unlocked = the item flag IsGet.Obj_<item> (GUESS: the wheel's own rule):
//   UltraHand, OneTouchBond, Tooreroof (Ascend), ReverseRecorder, AutoBuilder, Camera.
#pragma once
#include <stdint.h>

#ifndef SORA_ABIL_API
#define SORA_ABIL_API __declspec(dllexport)   // in totk.dll.a for the driver DLL
#endif

enum { SORA_AB_NONE, SORA_AB_ULTRAHAND, SORA_AB_FUSE, SORA_AB_ASCEND, SORA_AB_RECALL, SORA_AB_AUTOBUILD,
       SORA_AB_CAMERA, SORA_AB_MAP, SORA_AB_AMIIBO, SORA_AB_TYPES };

typedef struct SoraTotkAbility {
    uint32_t size;       // sizeof(SoraTotkAbility) of the caller
    int32_t current;     // SpecialPower +0x6c (-1 = not read)
    int32_t requested;   // SpecialPower +0x68 (GUESS field)
    uint32_t in_use;     // bit t = ability t's object +0xc == 1 (t 1..8)
    int32_t verb[5];     // the AS component's five slots' verbs (-1 = not read); slot 0 = sora_totk_verb
    uint32_t unlocked;   // bit t = its IsGet.Obj_* flag reads 1 (t 1..6)
    uint32_t known;      // bit t = its flag was found in GameData (0 = the GameData table was not readable)
    int32_t force_off;   // PlayerStatus.IsForceDisableUseSpecialPower: 1 / 0, -1 = not read
} SoraTotkAbility;

// 1 = Link's SpecialPower component read (out filled; the flag bits are read even when it is not)
SORA_ABIL_API int sora_totk_ability(SoraTotkAbility *out);
// Choose ability `type` (1..6) the way the wheel does: how bit 0 = write the requested field (+0x68, GUESS), bit 1 =
// write the current field (+0x6c). 1 = written. Nothing else is changed (no event flag, no save data).
SORA_ABIL_API int sora_totk_ability_select(int type, int how);
// One GameData Bool by its name's murmur3 hash (seed 0): 1 = found (*v = 0 / 1)
SORA_ABIL_API int sora_totk_gdt_bool(uint32_t hash, int *v);
// (s320 kbmile) One GameData flag of a type by its name's murmur3 hash (seed 0): Bool (*v 0 / 1), Int (*v = the s32's
// bits), Enum (*v = murmur3 of the value's name, e.g. murmur3("Clear"), as GameDataList's Values). 1 = found. Read only,
// GameDataMgr's static tables (where GameDataList's flags live; the getters' second, dynamic part is not read).
enum { SORA_GDT_BOOL, SORA_GDT_INT, SORA_GDT_ENUM };
SORA_ABIL_API int sora_totk_gdt_u32(int type, uint32_t hash, uint32_t *v);
// (s320 chestabil) One GameData Bool64bitKey entry by its 64-bit key (a map object's instance Hash: every field chest
// TBox_* of Banc/MainField, MinusField, LargeDungeon, recon/s320 S320_HELPER_RECON2 R7): 1 = found (*v = 0 / 1).
// Read only, a plain binary search of GameDataMgr's sorted array (the getter main+0x2ab6d34's own walk). Any thread.
SORA_ABIL_API int sora_totk_gdt_b64(uint64_t key, int *v);
