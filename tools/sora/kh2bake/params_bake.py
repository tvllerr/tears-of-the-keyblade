"""Tears of the Keyblade (s320 bake2): the KH2 NUMBERS Legend of Kairi compiles into its headers, baked as JSON on the player's
PC from their OWN KINGDOM HEARTS II FINAL MIX files (nothing KH2-derived ships; Legend of Kairi is never needed).

  python params_bake.py --kh2 <KH2 extract root> --work <sorabuild work folder> --out <sora-data> [--schema] [table ...]

Rule (user s320, LOKPLAN Q12): every number READ from a KH2 file is baked here; structural ids (motion / mset slot / command /
atkp / ability ids, anim groups) stay in the driver's code and are the KEYS the driver looks up in these files. So the tables
are KH2's own tables, whole (not hand-picked rows): the driver finds e.g. Valor's B300 hit by its atkp id in atkp.json, the
Drive gauge's DriveEnemy in sstm.json, the Limit Form command costs by command id in cmd.json.

Two kinds of source:
  K  read here from kh2_first/original/{00battle.bin, 03system.bin} (the KH2 files sorabuild's kit list already unpacks into
     work/kh2), field names = OpenKH's (OpenKh.Kh2 Battle / SystemData types, the kit's own OpenKh.Kh2.dll).
  H  the C headers the kit's sorabake / partybake write into work/bakes/*/params*.h while baking each body (the same tool and
     the same KH2 files that made Legend of Kairi's runtime/sora_params*.h; Legend of Kairi compiles those, Tears reads this).
     Their numbers come from 03system pref/prty, 00battle ptya, the body's mset triggers, plrp combo rows, and the constants
     sorabake itself carries (the KH2 exe ones, tagged re:0x... in the header comments).
  F  the summon cue tables the fx chain writes into work/fxhdr/*.h (sorabuild fx steps fxsfx_chick / fxsfx_stitch*).

SCHEMA (v1). Every file: {"_meta": {"what", "tool": "tools/sora/kh2bake/params_bake.py", "v": 1, "src"}, ...} with sorted
keys, no paths, no time: the same KH2 gives the same bytes (pinned in expect.json). Floats as KH2 stores them (f32 -> shortest
repr that round-trips to the same f32). sora-data/params/:

  sstm.json   K  03system pref 'sstm'          {"sstm": {<OpenKH Sstm field>: number}}   (DriveEnemy, DriveTime, DriveTimeRelax,
                                               MpDriveRate, ChangeTimeAddRate, BlowUp, BlowSpeed, BlowBrakeXZ, BlowMinXZ,
                                               BlowBrakeUp, HitBackSmall, HitBackToJump, FallMax, AntiFormDriveCount, ... all 97)
  prty.json   K  03system pref 'prty'          {"cols": [13 OpenKH Prty fields], "moveset": [[moveset, row or -1], ...],
                                               "rows": [[13 numbers], ...]}   moveset = objentry NeoMoveset (Sora 1, Valor 2,
                                               Wisdom 3, Master 4, Final 5, Anti 6, Mickey 28, Limit 66, Donald 17, Goofy 20 ...)
  fmab.json   K  03system pref 'fmab'          {"cols": [17 OpenKH Fmab fields], "rows": [[...], ...]}   row = growth level - 1
                                               (HighJumpHeight, AirDodgeHeight, AirDodgeSpeed, Glide*, DodgeRoll*)
  cmd.json    K  03system 'cmd'                {"cols": ["Id", "Execute", "Argument", "SubMenu", "CmdIcon", "MessageId", "Flags",
                                               "Range", "Dir", "DirRange", "Cost", "CmdCamera", "Priority", "CmdReceiver",
                                               "Time", "Require", "Mark", "CmdAction", "ReactionCount", "DistRange", "Score",
                                               "DisableForm", "Group", "Reserve"], "rows": [...]}   (file order; key = Id)
  item.json   K  03system 'item' + stat rows   {"item_cols": ["Id", "Type", "Flag0", "Flag1", "Rank", "StatEntry", "Name",
                                               "Description", "ShopBuy", "ShopSell", "Command", "Slot", "Picture", "Icon1",
                                               "Icon2"], "items": [...], "stat_cols": ["Id", "Ability", "Attack", "Magic",
                                               "Defense", "AbilityPoints", "Unknown08", "FireResistance", "IceResistance",
                                               "LightningResistance", "DarkResistance", "Unknown0d", "GeneralResistance",
                                               "Unknown"], "stats": [...]}   (party weapons' Str / Mag; no names: KH2 text stays out)
  atkp.json   K  00battle 'atkp'               {"cols": ["SubId", "Id", "Type", "CriticalAdjust", "Power", "Team", "Element",
                                               "EnemyReaction", "EffectOnHit", "KnockbackStrength1", "KnockbackStrength2",
                                               "Unknown", "Flags", "RefactSelf", "RefactOther", "ReflectedMotion",
                                               "ReflectHitBack", "ReflectAction", "ReflectHitSound", "ReflectRC", "ReflectRange",
                                               "ReflectAngle", "DamageEffect", "Switch", "Interval", "FloorCheck", "DriveDrain",
                                               "RevengeDamage", "AttackTrReaction", "ComboGroup", "RandomEffect", "Kind",
                                               "HpDrain"], "rows": [...]}   (file order, 2713 rows; key = (Id, SubId); Legend of
                                               Kairi's DG_DRAIN / AH_ATKP / MaBodyWin / Mickey + summon rows are lookups here)
  fmlv.json   K  00battle 'fmlv'               {"cols": ["Form", "Level", "Growth", "Ability", "Exp"], "rows": [...]}   Growth =
                                               the growth-ability level byte (Valor High Jump, Wisdom Quick Run, Limit Dodge Roll,
                                               Master Aerial Dodge, Final Glide); form 6 (Anti) = AntiRate %; Ability = the raw u16
                                               (levels JSON's fmlv has Exp + Ability, not Growth)
  lvup.json   K  00battle 'lvup'               {"cols": ["Exp", "Strength", "Magic", "Defense", "Ap", "SwordAbility",
                                               "ShieldAbility", "StaffAbility"], "chars": {"<lvup character index>": [rows]}}
                                               (1 Sora, 2 Donald, 3 Goofy, 4 Mickey, 5 Auron, 6 Mulan, 7 Aladdin, 8 Jack Sparrow,
                                               13 Riku ...; row L = level L+1's Exp to next, as levels JSON)
  plrp.json   K  00battle 'plrp'               {"cols": ["Id", "Character", "Hp", "Mp", "Ap", "Strength", "Magic", "Defense",
                                               "ArmorSlotMax", "AccessorySlotMax", "ItemSlotMax", "Items"], "rows": [...]}
  limt.json   K  00battle 'limt'               {"cols": ["Id", "Character", "Summon", "Group", "FileName", "SpawnId", "Command",
                                               "Limit", "World"], "rows": [...]}   (FileName = KH2's own bar name, e.g. donald.bar)
  sumn.json   K  00battle 'sumn'               {"cols": ["Command", "Item", "Entity1", "Entity2", "LimitCommand"], "rows": [...]}
  magc.json   K  00battle 'magc'               {"cols": ["Id", "Level", "World", "FileName", "Item", "Command", "GroundMotion",
                                               "GroundBlend", "FinishMotion", "FinishBlend", "AirMotion", "AirBlend", "Voice",
                                               "VoiceFinisher", "VoiceSelf"], "rows": [...]}
  body_<b>.json  H                             {"body", "header", "defines": {NAME: number}, "ptya": {"cols", "rows"},
                                               "turn_lock": {"cols", "rows"}}   NAME = the header's #define with its body prefix
                                               cut (KH_WALK / VALOR_WALK -> "WALK"; VALOR_MSLOT_COMBO1 -> "MSLOT_COMBO1"; the base
                                               header's own KH_G, KH_COMBO_GROUND ... -> "G", "COMBO_GROUND"); ptya cols = KhPtya's
                                               (id type sub combo_offset flag motion next jump jump_max jump_min speed_min speed_max
                                               near_ far_ low high inner_min inner_max blend dist_adjust ability score), turn_lock
                                               cols = KhTurnLock's (slot start end deg). Bodies (BODIES below): sora, valor, wisdom,
                                               limit, master, final (= Legend of Kairi's compiled sora_params_final.h, the old fps
                                               generation), final_s91, anti, mickey, party_<donald goofy riku auron mulan aladdin
                                               sparrow cloud>, summon_<chicken stitch genie peterpan tink> + summon_<n>call.
                                               Drive Form bodies (FORM_PLRP) also: "combo_src" = the plrp row their COMBO_GROUND /
                                               COMBO_AIR / COMBO_FINISHERS were counted from (the form's own row, as Legend of
                                               Kairi's compiled headers; see FORM_PLRP).
  summon_cues.json  F                          {"cols": ["slot", "frame", "who", "kind", "guess", "bone", "name"],
                                               "sets": {"chicken": [...], "stitch": [...]}}   (who / kind as
                                               the header's names SMC_SUMMON / SMC_SFX ...; name = our fx.bin / sfx.bin row name).
                                               (s321 s1) + "genie" / "peterpan" / "tink" sets and "fxse": {"genie": [[fx, se,
                                               wait], ...], ...} (cols "fxse_cols"), made HERE by Legend of Kairi's
                                               tools_s137sumdata/gen_cues.py rules (its sora_summon_fx_gn.h / _pp.h):
                                               a summon's baked motions (<data>/forms/<k>_motion.bin, <k>call_motion.bin:
                                               their mset frame trigger id 1 = an effect element p1) whose element is in
                                               the fx pack (<data>/fx/fx.bin, its bind bone), + LoK's two hand rows of
                                               the leave act (cue slot 900, structural: KH2's bdx act ids); fxse = the
                                               element's own sound (KH2's PAX element SE, se bank 595 / 597) as
                                               sounds/mine/mine_effects.py reads it from the player's KH2
                                               (work/sounds_recipe.json "effects", sorabuild's sounds_mine). Tink: none (her
                                               elements are not in the pack; LoK has no tink cues either).
  party_sfx.json  K  (s321 partysfx)          the party's KH2 voice + swing SE rows (Legend of Kairi's compiled sora_party.h
                                               PSFX_SETS numbers + PSFX_WEAPON rows), for the members PARTY_SFX names
                                               (Donald, Goofy, Riku, Auron, Mulan, Aladdin, Jack Sparrow; Cloud has none):
                                               {"chars": {key: 00battle vtbl character},
                                                "vtbl": {"cols": ["Character", "Id", "Priority", "Vsb0", "Weight0", "Audio0", ...
                                                         "Vsb4", "Weight4", "Audio4"], "rows": [...]}   = EVERY 00battle.bin 'vtbl'
                                                         row of those characters (14-byte rows: u8 char, u8 id, u8 priority,
                                                         u8 -, 5 x (i8 vsb, u8 weight)), file order; vsb -1 = empty, -3 = the
                                                         partner-name pick; Audio = 1 when vsb >= 0 and the member's battle voice
                                                         file (voice/us/battle/<file>.win32.scd) has audio at that cue (the sfx
                                                         pack names only those: <key>_<set>.<k> = the k-th choice with audio),
                                                "play": {"cols": ["Character", "Slot", "Frame", "Se", "Weapon", "Name"], "rows":
                                                         [...]}   = EVERY play_sound frame trigger (type 8, params [bank, cue]) of
                                                         the member's body mset (Weapon 0) and weapon mset (Weapon 1); Slot = mset
                                                         entry, Se = bank * 1000 + cue with bank 500 = the weapon's own Seb bank
                                                         (obj/<a.us> BAR type 31 +8); Name = the sfx.bin name the sound packs give
                                                         it (fx/sfxpack.py PARTY_WEAPON_SE for Donald / Goofy, fx/sfxparty2.py
                                                         <key>_se<Se> for the stand-ins), "" = no pack name (Legend of Kairi plays
                                                         none: Donald's / Goofy's body rows, Goofy's A101 / A110 shield SEs)}
                                               The msets / a.us / voice files are read the sound miner's way (sorabuild
                                               sounds/mine/kh2bin.py: the same rows sfx.bin was packed from).

NOT here (no KH2 file holds them; Legend of Kairi compiles them from its KH2 exe reads or as GUESS): the Drive orb points
(small 1 / big 3), Mickey's rescue chances, the friend AI parameter blocks (re:0x71D850 ...), the projectile numbers (Strike Raid
speed 30 / homing 0.087266 / radius 160), the KH2 exe constants sorabake does not write. The driver keeps those in code (or a later
exe-read bake: a question for the main session).
"""
import argparse
import json
import os
import re
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
V = 1
TOOL = "tools/sora/kh2bake/params_bake.py"

# ---------------------------------------------------------------- the schema (file -> columns); the bake must write exactly these
SSTM = ("MagicCode:i Unknown:i CeilingStop CeilingDisableCommandTime HangRangeH HangRangeL HangRangeXZ FallMax BlowBrakeXZ BlowMinXZ "
        "BlowBrakeUp BlowUp BlowSpeed BlowToHitBack HitBack HitBackSmall HitBackToJump FlyBlowBrake FlyBlowStop FlyBlowUpAdjust "
        "MagicJump LockOnRange LockOnReleaseRange StunRecovery StunRecoveryHp StunRelax DriveEnemy ChangeTimeEnemy DriveTime "
        "DriveTimeRelax ChangeTimeAddRate ChangeTimeSubRate MpDriveRate MpToMpDrive SummonTimeRelax SummonPrayTime SummonPrayTimeSkip "
        "AntiFormDriveCount:i AntiFormSubCount:i AntiFormDamageRate FinalFormRate FinalFormMulRate FinalFormMaxRate FinalFormSubCount:i "
        "AttackDistanceToSpeed AlCarpetDashInner AlCarpetDashDelay AlCarpetDashAcceleration AlCarpetDashBrake LkDashDriftInner "
        "LkDashDriftTime LkDashAccelerationDrift LkDashAccelerationStop LkDashDriftSpeed LkMagicJump MickeyChargeWait MickeyDownRate "
        "MickeyMinRate LmSwimSpeed LmSwimControl LmSwimAcceleration LmDolphinAcceleration LmDolphinSpeedMax LmDolphinSpeedMin "
        "LmDolphinSpeedMaxDistance LmDolphinSpeedMinDistance LmDolphinRotationMax LmDolphinRotationDistance "
        "LmDolphinRotationMaxDistance LmDolphinDistanceToTime LmDolphinTimeMax LmDolphinTimeMin LmDolphinNearSpeed "
        "DriveBerserkAttack:i MpHaste MpHastera MpHastega DrawRange ComboDamageUp:i ReactionDamageUp:i DamageDrive DriveBoost FormBoost "
        "ExpChance Defender:i ElementUp:i DamageAspir HyperHeal CombinationBoost PrizeUp LuckUp ItemUp:i AutoHeal SummonBoost "
        "DriveConvert DefenseMaster DefenseMasterRatio:i").split()   # OpenKh.Kh2.SystemData.Sstm, 97 x 4 bytes (":i" = Int32)
PRTY = ("WalkSpeed RunSpeed JumpHeight TurnSpeed HangHeight HangMargin StunTime MpChargeTime UpDownSpeed DashSpeed Acceleration "
        "Brake Subjective").split()   # OpenKh.Kh2.SystemData.Prty, 13 x f32
FMAB = ("HighJumpHeight AirDodgeHeight AirDodgeSpeed AirSlideTime AirSlideSpeed AirSlideBrake AirSlideStopBrake "
        "AirSlideInvulnerableFrames GlideSpeed GlideFallRatio GlideFallHeight GlideFallMax GlideAcceleration GlideStartHeight "
        "GlideEndHeight GlideTurnSpeed DodgeRollInvulnerableFrames").split()   # OpenKh.Kh2.SystemData.Fmab, 17 x f32
# (name, struct format) in file order: OpenKh.Kh2.SystemData.Cmd, 48 bytes
CMD = (("Id", "H"), ("Execute", "H"), ("Argument", "h"), ("SubMenu", "b"), ("CmdIcon", "B"), ("MessageId", "i"), ("Flags", "I"),
       ("Range", "f"), ("Dir", "f"), ("DirRange", "f"), ("Cost", "B"), ("CmdCamera", "B"), ("Priority", "B"), ("CmdReceiver", "B"),
       ("Time", "H"), ("Require", "H"), ("Mark", "B"), ("CmdAction", "B"), ("ReactionCount", "H"), ("DistRange", "H"),
       ("Score", "H"), ("DisableForm", "H"), ("Group", "B"), ("Reserve", "B"))
# 03system 'item': 24-byte rows (kb_bake.py / kh2_levels.py layout), then the stat table (16-byte rows)
ITEM = (("Id", "H"), ("Type", "B"), ("Flag0", "B"), ("Flag1", "B"), ("Rank", "B"), ("StatEntry", "H"), ("Name", "H"),
        ("Description", "H"), ("ShopBuy", "H"), ("ShopSell", "H"), ("Command", "H"), ("Slot", "H"), ("Picture", "h"),
        ("Icon1", "B"), ("Icon2", "B"))
STAT = (("Id", "H"), ("Ability", "H"), ("Attack", "B"), ("Magic", "B"), ("Defense", "B"), ("AbilityPoints", "B"),
        ("Unknown08", "B"), ("FireResistance", "B"), ("IceResistance", "B"), ("LightningResistance", "B"), ("DarkResistance", "B"),
        ("Unknown0d", "B"), ("GeneralResistance", "B"), ("Unknown", "B"))
# OpenKh.Kh2.Battle.Atkp, 48 bytes
ATKP = (("SubId", "H"), ("Id", "H"), ("Type", "B"), ("CriticalAdjust", "B"), ("Power", "H"), ("Team", "B"), ("Element", "B"),
        ("EnemyReaction", "B"), ("EffectOnHit", "B"), ("KnockbackStrength1", "h"), ("KnockbackStrength2", "h"), ("Unknown", "h"),
        ("Flags", "B"), ("RefactSelf", "B"), ("RefactOther", "B"), ("ReflectedMotion", "B"), ("ReflectHitBack", "h"),
        ("ReflectAction", "i"), ("ReflectHitSound", "i"), ("ReflectRC", "H"), ("ReflectRange", "B"), ("ReflectAngle", "b"),
        ("DamageEffect", "B"), ("Switch", "B"), ("Interval", "H"), ("FloorCheck", "B"), ("DriveDrain", "B"), ("RevengeDamage", "B"),
        ("AttackTrReaction", "B"), ("ComboGroup", "B"), ("RandomEffect", "B"), ("Kind", "B"), ("HpDrain", "B"))
FMLV = ("Form", "Level", "Growth", "Ability", "Exp")
LVUP = (("Exp", "I"), ("Strength", "B"), ("Magic", "B"), ("Defense", "B"), ("Ap", "B"), ("SwordAbility", "H"),
        ("ShieldAbility", "H"), ("StaffAbility", "H"))   # + u16 padding: 16 bytes
PLRP = (("Id", "H"), ("Character", "B"), ("Hp", "B"), ("Mp", "B"), ("Ap", "B"), ("Strength", "B"), ("Magic", "B"), ("Defense", "B"),
        ("ArmorSlotMax", "B"), ("AccessorySlotMax", "B"), ("ItemSlotMax", "B"))   # + Items u16[58]: 128 bytes
LIMT = (("Id", "B"), ("Character", "B"), ("Summon", "B"), ("Group", "B"), ("FileName", "32s"), ("SpawnId", "I"), ("Command", "H"),
        ("Limit", "H"), ("World", "H"))   # + padding: 64 bytes
SUMN = (("Command", "H"), ("Item", "H"), ("Entity1", "I"), ("Entity2", "I"), ("LimitCommand", "H"))   # + padding
MAGC = (("Id", "B"), ("Level", "B"), ("World", "B"), ("Padding", "B"), ("FileName", "32s"), ("Item", "H"), ("Command", "H"),
        ("GroundMotion", "h"), ("GroundBlend", "h"), ("FinishMotion", "H"), ("FinishBlend", "h"), ("AirMotion", "h"),
        ("AirBlend", "h"), ("Voice", "b"), ("VoiceFinisher", "b"), ("VoiceSelf", "b"), ("Padding2", "B"))
PTYA_COLS = ("id type sub combo_offset flag motion next jump jump_max jump_min speed_min speed_max near_ far_ low high inner_min "
             "inner_max blend dist_adjust ability score").split()
TURN_COLS = ("slot", "start", "end", "deg")
CUE_COLS = ("slot", "frame", "who", "kind", "guess", "bone", "name")
# body -> (work header, the sorabuild step that writes it)
BODIES = {
    "sora": ("bakes/sora_base/params.h", "sora_base"),
    "valor": ("bakes/form_valor/params.h", "form_valor"), "wisdom": ("bakes/form_wisdom/params.h", "form_wisdom"),
    "limit": ("bakes/form_limit/params.h", "form_limit"), "master": ("bakes/form_master/params.h", "form_master"),
    "final": ("bakes/form_final/params_old.h", "form_final"), "final_s91": ("bakes/form_final/params_s91.h", "form_final_s91"),
    "anti": ("bakes/form_anti/params.h", "form_anti"), "mickey": ("bakes/mickey/params.h", "form_mickey"),
}
for _p in ("donald", "goofy", "riku", "auron", "mulan", "aladdin", "sparrow", "cloud"):
    BODIES["party_" + _p] = ("bakes/party_%s/params.h" % _p, "party_" + _p)
for _s in ("chicken", "stitch", "genie", "peterpan", "tink"):
    BODIES["summon_" + _s] = ("bakes/summon_%s/params.h" % _s, "summon_" + _s)
    BODIES["summon_%scall" % _s] = ("bakes/summon_%s/params_call.h" % _s, "summon_" + _s)
# Drive Form body -> its plrp row (Character byte, Id 0) for the combo limits. sorabuild's form steps pass SORABAKE_PLRP only for
# limit / master / final / anti, so its Wisdom header counts Valor's row 0x81 (4 / 4); Legend of Kairi's COMPILED
# sora_params_wisdom.h was made with 0x82 (3 / 3, its live wis44 0 = default). Recomputed here from plrp.json for every form, so
# each body file carries what Legend of Kairi compiles (cmp_lok.py checks it). Mickey keeps his header's (0x81, as Legend of Kairi).
FORM_PLRP = {"valor": 0x81, "wisdom": 0x82, "limit": 0x83, "master": 0x84, "final": 0x85, "final_s91": 0x85, "anti": 0x86}
# summon cue set -> the fx chain's header (work/fxhdr; = Legend of Kairi's compiled runtime/sora_summon_fx.h / _st.h)
CUES = {"chicken": "fxhdr/sora_summon_fx.h", "stitch": "fxhdr/sora_summon_fx_st.h"}
# (s321 s1) the cue sets made here (LoK tools_s137sumdata/gen_cues.py): set -> (fx name prefix, KH2 effect file prefix of
# mine_effects / fxrec, Sora's call slots in <k>call_motion.bin), + LoK's hand rows (sora_summon_fx_gn.h / _pp.h s138 review:
# cue slot 900 = the leave act, KH2 bdx 6232 / 5948: obj_effect_start_bind + obj_voice ids; structural)
GEN_CUES = {"genie": ("gn", "al010", (252, 253, 255, 257, 259, 261, 263, 265, 267)),
            "peterpan": ("pp", "ex330", (252, 253, 255, 256)),
            "tink": ("tb", "ex340", (252,))}
GEN_HAND = {"genie": [[900, 0, "SMC_SUMMON", "SMC_FX", 0, 0x4000, "gn_fx_80"], [900, 0, "SMC_SUMMON", "SMC_VOICE", 0, 0, "gn_v19"]],
            "peterpan": [[900, 0, "SMC_SUMMON", "SMC_FX", 0, 0x4000, "pp_fx_11"], [900, 0, "SMC_SUMMON", "SMC_VOICE", 0, 0, "pp_v18"]]}
FXSE_COLS = ("fx", "se", "wait")
CUE_STEPS = ("fxsfx_chick", "fxsfx_stitch")
TABLES = ("sstm", "prty", "fmab", "cmd", "item", "atkp", "fmlv", "lvup", "plrp", "limt", "sumn", "magc")
# (s321 partysfx) OUR table (which KH2 objects each party member is; = sorabuild sounds/mine/mine_actors.py ACTORS / STANDINS,
# the sound miner the sfx pack is built from): key (sora_pchar.h) -> (00battle vtbl character, battle voice file, body mset,
# weapon mset, the a.us whose Seb names the weapon's SE bank). Sparrow's drawn blade's a.us = W_CA000_HUMAN (as the miner).
PARTY_SFX = (("donald", 2, "hb0_donald", "P_EX020", "W_EX020", "W_EX020"),
             ("goofy", 3, "hb0_goofy", "P_EX030", "W_EX030", "W_EX030"),
             ("riku", 13, "eh0_riku", "P_EH000", "W_EH000", "W_EH000"),
             ("auron", 5, "he0_auron", "P_HE000", "W_HE000", "W_HE000"),
             ("mulan", 6, "mu0_mulan", "P_MU000", "W_MU000", "W_MU000"),
             ("aladdin", 7, "al0_aladdin", "P_AL000", "W_AL000", "W_AL000"),
             ("sparrow", 8, "ca0_sparrow", "P_CA000", "W_CA000", "W_CA000_HUMAN"))
# the sfx pack's names of Donald's / Goofy's play_sound SEs (fx/sfxpack.py PARTY_WEAPON_SE: by KH2 sound id; the stand-ins'
# are <key>_se<id>, fx/sfxparty2.py); any other sound of theirs has no pack name
PARTY_SE_NAMES = {"donald": {535034: "donald_swing", 535035: "donald_air_swing"},
                  "goofy": {560034: "goofy_swing1", 560035: "goofy_swing2", 560038: "goofy_tornado"}}
VTBL_COLS = ["Character", "Id", "Priority"] + ["%s%d" % (c, k) for k in range(5) for c in ("Vsb", "Weight", "Audio")]
PLAY_COLS = ("Character", "Slot", "Frame", "Se", "Weapon", "Name")
# every file this tool writes (sora-data relative) -> its kind
FILES = dict([("params/%s.json" % t, "K") for t in TABLES] + [("params/body_%s.json" % b, "H") for b in BODIES] +
             [("params/summon_cues.json", "F"), ("params/party_sfx.json", "K")])


def schema():
    """the column lists per file (what the driver may rely on), for --schema and the tests"""
    names = lambda spec: [n for n, _ in spec]
    return {
        "sstm.json": {"sstm": [s.split(":")[0] for s in SSTM]},
        "prty.json": {"cols": list(PRTY), "moveset": ["moveset", "row"]},
        "fmab.json": {"cols": list(FMAB)},
        "cmd.json": {"cols": names(CMD)},
        "item.json": {"item_cols": names(ITEM), "stat_cols": names(STAT)},
        "atkp.json": {"cols": names(ATKP)},
        "fmlv.json": {"cols": list(FMLV)},
        "lvup.json": {"cols": names(LVUP), "chars": "lvup character index (str) -> rows"},
        "plrp.json": {"cols": names(PLRP) + ["Items"]},
        "limt.json": {"cols": names(LIMT)},
        "sumn.json": {"cols": names(SUMN)},
        "magc.json": {"cols": [n for n, _ in MAGC if not n.startswith("Padding")]},
        "body_<b>.json": {"bodies": sorted(BODIES), "keys": ["body", "defines", "header", "ptya", "turn_lock"],
                          "forms_also": ["combo_src"],
                          "ptya": list(PTYA_COLS), "turn_lock": list(TURN_COLS)},
        "summon_cues.json": {"cols": list(CUE_COLS), "sets": sorted(set(CUES) | set(GEN_CUES)), "fxse_cols": list(FXSE_COLS),
                             "fxse": sorted(GEN_CUES)},
        "party_sfx.json": {"chars": [p[0] for p in PARTY_SFX], "vtbl": list(VTBL_COLS), "play": list(PLAY_COLS)},
    }


def die(m):
    raise SystemExit("[params_bake] " + m)


def f32(x):
    """the shortest decimal that is the same f32 (0.49 stays 0.49, not 0.49000000953674316)"""
    want = struct.pack("<f", x)
    for p in range(1, 10):
        v = float("%.*g" % (p, x))
        if struct.pack("<f", v) == want:
            return v
    return x


def kh2_read(kh2, rel):
    """the last KH2 package that has <pkg>/original/<rel> (kb_bake.py's rule; 00battle / 03system are in kh2_first only)"""
    import kb_bake
    return kb_bake.read(kh2, rel)


def bar(d, base=0, what="file"):
    """BAR entries {name: (absolute offset, size)} (first of a name wins, as kh2_levels.bar)"""
    if d[base:base + 4] != b"BAR\x01":
        die("%s is not a BAR file" % what)
    out = {}
    for i in range(struct.unpack_from("<I", d, base + 4)[0]):
        _t, _dup, name, off, size = struct.unpack_from("<HH4sII", d, base + 16 + 16 * i)
        if base + off + size > len(d):
            die("%s: entry %r runs past the end" % (what, name))
        out.setdefault(name.rstrip(b"\0").decode("latin1"), (base + off, size))
    return out


def entry(B, name, what):
    if name not in B:
        die("%s has no '%s' entry" % (what, name))
    return B[name]


def fmt(spec):
    return "<" + "".join(f for _, f in spec)


def val(v):
    if isinstance(v, bytes):
        return v.split(b"\0")[0].decode("latin1")
    if isinstance(v, float):
        return f32(v)
    return v


def table(d, off, size, spec, row_size, what, skip=()):
    """KH2's usual table: u32 version, u32 count, count rows of row_size bytes (spec = the leading fields)"""
    if size < 8:
        die("%s: entry too small" % what)
    n = struct.unpack_from("<I", d, off + 4)[0]
    if not 0 < n < 100000 or 8 + n * row_size > size:
        die("%s: %d rows of %d bytes do not fit its %d bytes" % (what, n, row_size, size))
    f = fmt(spec)
    if struct.calcsize(f) > row_size:
        die("%s: row layout %d bytes > row size %d" % (what, struct.calcsize(f), row_size))
    keep = [i for i, (nm, _) in enumerate(spec) if nm not in skip]
    rows = []
    for k in range(n):
        r = struct.unpack_from(f, d, off + 8 + row_size * k)
        rows.append([val(r[i]) for i in keep])
    return rows


def kh2_tables(kh2):
    """{table: doc} for TABLES, from 00battle.bin + 03system.bin"""
    by, sy = kh2_read(kh2, "00battle.bin"), kh2_read(kh2, "03system.bin")
    B, S = bar(by, what="00battle.bin"), bar(sy, what="03system.bin")
    po, _ps = entry(S, "pref", "03system.bin")
    P = bar(sy, po, "03system.bin pref")
    out = {}

    o, n = entry(P, "sstm", "pref")
    names = [s.split(":") for s in SSTM]
    if n < 4 * len(names):
        die("pref sstm: %d bytes < %d" % (n, 4 * len(names)))
    out["sstm"] = {"sstm": {nm[0]: (struct.unpack_from("<i", sy, o + 4 * i)[0] if len(nm) > 1
                                    else f32(struct.unpack_from("<f", sy, o + 4 * i)[0])) for i, nm in enumerate(names)}}

    o, n = entry(P, "prty", "pref")
    c = struct.unpack_from("<i", sy, o)[0]
    first = 4 + 4 * c
    if not 0 < c < 1000 or first > n or (n - first) % 52:
        die("pref prty: %d movesets do not fit its %d bytes" % (c, n))
    offs = struct.unpack_from("<%di" % c, sy, o + 4)
    for x in offs:
        if x and (x < first or x + 52 > n or (x - first) % 52):
            die("pref prty: moveset offset %d is not a row" % x)
    out["prty"] = {"cols": list(PRTY), "moveset": [[i, (x - first) // 52 if x else -1] for i, x in enumerate(offs)],
                   "rows": [[f32(v) for v in struct.unpack_from("<13f", sy, o + first + 52 * k)] for k in range((n - first) // 52)]}

    o, n = entry(P, "fmab", "pref")
    c = struct.unpack_from("<i", sy, o)[0]
    if not 0 < c < 64 or 4 + 4 * c > n:
        die("pref fmab: %d rows do not fit its %d bytes" % (c, n))
    rows = []
    for x in struct.unpack_from("<%di" % c, sy, o + 4):
        if x + 0x44 > n or x < 4 + 4 * c:
            die("pref fmab: row offset %d out of the entry" % x)
        rows.append([f32(v) for v in struct.unpack_from("<17f", sy, o + x)])
    out["fmab"] = {"cols": list(FMAB), "rows": rows}

    o, n = entry(S, "cmd", "03system.bin")
    out["cmd"] = {"cols": [nm for nm, _ in CMD], "rows": table(sy, o, n, CMD, 48, "03system cmd")}

    o, n = entry(S, "item", "03system.bin")
    items = table(sy, o, n, ITEM, 24, "03system item")
    so = o + 8 + 24 * len(items)
    if so + 8 > o + n:
        die("03system item: no stat table after the %d items" % len(items))
    stats = table(sy, so, o + n - so, STAT, 16, "03system item stats")
    out["item"] = {"item_cols": [nm for nm, _ in ITEM], "items": items, "stat_cols": [nm for nm, _ in STAT], "stats": stats}

    o, n = entry(B, "atkp", "00battle.bin")
    out["atkp"] = {"cols": [nm for nm, _ in ATKP], "rows": table(by, o, n, ATKP, 48, "00battle atkp")}

    o, n = entry(B, "fmlv", "00battle.bin")
    out["fmlv"] = {"cols": list(FMLV), "rows": [[r[0] >> 4, r[0] & 15, r[1], r[2], r[3]] for r in
                                                table(by, o, n, (("Id", "B"), ("Growth", "B"), ("Ability", "H"), ("Exp", "I")),
                                                      8, "00battle fmlv")]}

    o, n = entry(B, "lvup", "00battle.bin")
    _ver, nch = struct.unpack_from("<II", by, o)
    if not 0 < nch < 64 or 8 + 4 * nch > n:
        die("00battle lvup: %d characters do not fit" % nch)
    chars = {}
    for ci, x in enumerate(struct.unpack_from("<%dI" % nch, by, o + 8)):
        if not x:
            continue
        p = o + 4 * x
        if p + 4 > o + n:
            die("00battle lvup: character %d offset out of the entry" % ci)
        nl = struct.unpack_from("<I", by, p)[0]
        if not 0 < nl <= 99 or p + 4 + 16 * nl > o + n:
            die("00battle lvup: character %d has %d levels" % (ci, nl))
        chars[str(ci)] = [list(struct.unpack_from(fmt(LVUP), by, p + 4 + 16 * k)) for k in range(nl)]
    if "1" not in chars:
        die("00battle lvup: no Sora (character 1)")
    out["lvup"] = {"cols": [nm for nm, _ in LVUP], "chars": chars}

    o, n = entry(B, "plrp", "00battle.bin")
    rows = []
    for k, r in enumerate(table(by, o, n, PLRP, 128, "00battle plrp")):
        rows.append(r + [list(struct.unpack_from("<58H", by, o + 8 + 128 * k + 12))])
    out["plrp"] = {"cols": [nm for nm, _ in PLRP] + ["Items"], "rows": rows}

    o, n = entry(B, "limt", "00battle.bin")
    out["limt"] = {"cols": [nm for nm, _ in LIMT], "rows": table(by, o, n, LIMT, 64, "00battle limt")}

    for nm, spec, skip in (("sumn", SUMN, ()), ("magc", MAGC, ("Padding", "Padding2"))):
        o, n = entry(B, nm, "00battle.bin")
        c = struct.unpack_from("<I", by, o + 4)[0]
        if not 0 < c < 10000 or (n - 8) // c < struct.calcsize(fmt(spec)):
            die("00battle %s: %d rows do not fit its %d bytes" % (nm, c, n))
        out[nm] = {"cols": [x for x, _ in spec if x not in skip], "rows": table(by, o, n, spec, (n - 8) // c, "00battle " + nm, skip)}
    return out


# ---------------------------------------------------------------- the generated C headers (sorabake / partybake / fx chain)
_INT = re.compile(r"^-?(0x[0-9a-fA-F]+|[0-9]+)[uU]?$")
_FLT = re.compile(r"^-?([0-9]+\.?[0-9]*|\.[0-9]+)([eE][-+]?[0-9]+)?[fF]?$")


def num(tok):
    tok = tok.strip()
    if _INT.match(tok):
        return int(tok.rstrip("uU"), 0)
    if _FLT.match(tok):
        return f32(float(tok.rstrip("fF")))
    return None


def parse_header(text, what, known=None):
    """#defines with a plain number, typedef struct field names, static const arrays of {...} rows (a row's name = a #define
    of this header or of known)"""
    text = re.sub(r"//[^\n]*", "", text)
    defines = dict(known or {})
    for m in re.finditer(r"^[ \t]*#define[ \t]+(\w+)[ \t]+([^\s]+)[ \t]*$", text, re.M):
        v = num(m.group(2))
        if v is not None:
            defines[m.group(1)] = v
    types = {}
    for m in re.finditer(r"typedef struct \{(.*?)\}\s*(\w+)\s*;", text, re.S):
        cols = []
        for decl in m.group(1).split(";"):
            decl = decl.strip()
            if decl:
                cols += [x.strip().split("[")[0] for x in decl.split(None, 1)[1].split(",")]
        types[m.group(2)] = cols
    arrays = {}
    for m in re.finditer(r"static const (\w+) (\w+)\s*\[[^\]]*\]\s*=\s*\{(.*?)\};", text, re.S):
        rows = []
        for body in re.findall(r"\{([^{}]*)\}", m.group(3)):
            row = []
            for tok in [t.strip() for t in body.split(",") if t.strip()]:
                if tok.startswith('"'):
                    row.append(tok.strip('"'))
                elif num(tok) is not None:
                    row.append(num(tok))
                elif tok in defines:
                    row.append(defines[tok])
                elif re.match(r"^\w+$", tok):
                    row.append(tok)
                else:
                    die("%s: %s row value %r not understood" % (what, m.group(2), tok))
            rows.append(row)
        arrays[m.group(2)] = (m.group(1), rows)
    return defines, types, arrays


def body_doc(work, name):
    rel = BODIES[name][0]
    p = os.path.join(work, *rel.split("/"))
    if not os.path.isfile(p):
        die("body %s: %s missing (the step %s did not run?)" % (name, rel, BODIES[name][1]))
    with open(p, encoding="utf-8", errors="replace") as f:
        defines, types, arrays = parse_header(f.read(), rel)
    ptya = [k for k in arrays if k.endswith("_ptya")]
    turn = [k for k in arrays if k.endswith("_turn_lock")]
    if len(ptya) != 1 or len(turn) != 1:
        die("body %s: %s has %d ptya / %d turn_lock tables (1 each expected)" % (name, rel, len(ptya), len(turn)))
    pre = ptya[0][:-len("_ptya")]
    if turn[0] != pre + "_turn_lock" or arrays[ptya[0]][0] != "KhPtya" or arrays[turn[0]][0] != "KhTurnLock":
        die("body %s: %s's tables are not <x>_ptya (KhPtya) + <x>_turn_lock (KhTurnLock)" % (name, rel))
    for t, cols in (("KhPtya", PTYA_COLS), ("KhTurnLock", TURN_COLS)):
        if t in types and list(types[t]) != list(cols):
            die("body %s: %s's %s fields changed: %s" % (name, rel, t, " ".join(types[t])))
    P = pre.upper() + "_"
    out = {}
    for k, v in defines.items():
        out[k[len(P):] if k.startswith(P) else k] = v
    doc = {"body": name, "header": rel, "defines": out}
    for key, arr, cols in (("ptya", ptya[0], PTYA_COLS), ("turn_lock", turn[0], TURN_COLS)):
        rows = arrays[arr][1]
        for r in rows:
            if len(r) != len(cols) or any(not isinstance(x, (int, float)) for x in r):
                die("body %s: %s row %r is not %d numbers" % (name, arr, r, len(cols)))
        doc[key] = {"cols": list(cols), "rows": rows}
    if not doc["ptya"]["rows"]:
        die("body %s: no ptya rows" % name)
    return doc


def cues_doc(work):
    sets, known = {}, {}
    for nm, rel in sorted(CUES.items()):   # (chicken first: sora_summon_fx.h defines SM_BONE_ROOT / _NONE for the others)
        p = os.path.join(work, *rel.split("/"))
        if not os.path.isfile(p):
            die("summon cues %s: %s missing (the fx chain's %s did not run?)" % (nm, rel, " / ".join(CUE_STEPS)))
        with open(p, encoding="utf-8", errors="replace") as f:
            known, _t, arrays = parse_header(f.read(), rel, known)
        a = [v for v in arrays.values() if v[0] == "SmCue"]
        if len(a) != 1:
            die("summon cues %s: %s has %d SmCue tables" % (nm, rel, len(a)))
        rows = []
        for r in a[0][1]:   # SmCue {slot, frame, who, kind, guess, pad, bone, name}
            if len(r) != 8 or not isinstance(r[7], str) or not all(isinstance(x, int) for x in (r[0], r[1], r[4], r[6])):
                die("summon cues %s: row %r is not an SmCue" % (nm, r))
            rows.append([r[0], r[1], r[2], r[3], r[4], r[6], r[7]])
        sets[nm] = rows
    return {"cols": list(CUE_COLS), "sets": sets}


def read_motion(path, what):
    """SKRM (the kit's motion bake): {slot: frame triggers [(frame, id, n, p1, p2)]}"""
    if not os.path.isfile(path):
        die("summon cues: %s missing (%s)" % (path, what))
    d = open(path, "rb").read()
    if len(d) < 16 or d[:4] != b"SKRM":
        die("summon cues: %s is not a motion bake" % path)
    n = struct.unpack_from("<I", d, 8)[0]
    if 16 + 24 * n > len(d):
        die("summon cues: %s: %d slots do not fit" % (path, n))
    out = {}
    for i in range(n):
        slot, _fr, _lp, _fl, _or, _ob, off_ft, nft, _st = struct.unpack_from("<HHHHIIIHH", d, 16 + 24 * i)
        if off_ft + 8 * nft > len(d):
            die("summon cues: %s slot %d: triggers out of the file" % (path, slot))
        out[slot] = [struct.unpack_from("<HBBhh", d, off_ft + 8 * k) for k in range(nft)]
    return out


def fx_bones(path):
    """the fx pack's effect elements: {name: bind bone} (SKFX header <4s15I>: [3] effects, [9] their table; rows <32sIIIIiIII>)"""
    if not os.path.isfile(path):
        die("summon cues: %s missing (the fx chain's fx_final did not run?)" % path)
    d = open(path, "rb").read()
    h = struct.unpack_from("<4s15I", d, 0) if len(d) >= 64 else None
    es = struct.calcsize("<32sIIIIiIII")
    if not h or h[9] + h[3] * es > len(d):
        die("summon cues: %s: no effect table" % path)
    out = {}
    for i in range(h[3]):
        r = struct.unpack_from("<32sIIIIiIII", d, h[9] + i * es)
        out.setdefault(r[0].split(b"\0")[0].decode("ascii", "replace"), r[5])
    return out


def gen_cues(data, effects):
    """(s321 s1) LoK tools_s137sumdata/gen_cues.py's rows: ({set: rows}, {set: fxse rows}). data = the sora-data tree the steps
    wrote (forms/, fx/fx.bin); effects = mine_effects' {"<file prefix>.<element>": {"sounds": [key], "wait"}}"""
    bones = fx_bones(os.path.join(data, "fx", "fx.bin"))
    sets, fxse = {}, {}
    for k, (pre, a, call) in sorted(GEN_CUES.items()):
        body = read_motion(os.path.join(data, "forms", k + "_motion.bin"), "the step summon_" + k)
        cm = read_motion(os.path.join(data, "forms", k + "call_motion.bin"), "the step summon_" + k)
        cues = []
        for who, mm in ((0, body), (1, cm)):
            for slot in sorted(mm):
                if (slot in call) != (who == 1):
                    continue
                for f, t, _n, p1, _p2 in mm[slot]:
                    nm = "%s_fx_%d" % (pre, p1)
                    if t == 1 and nm in bones:
                        cues.append([slot, f, "SMC_SORA" if who else "SMC_SUMMON", "SMC_FX", 0, bones[nm], nm])
        cues.sort(key=lambda c: (c[2] == "SMC_SORA", c[0], c[1]))   # (stable: LoK's sorted by (who, slot, frame))
        sets[k] = cues + [list(r) for r in GEN_HAND.get(k, [])]
        rows = []
        for n in range(100):
            e = effects.get("%s.%d" % (a, n))
            m = re.match(r"se/se(\d+)\.win32\.scd#(\d+)$", e["sounds"][0]) if e and e.get("sounds") else None
            if m and int(m.group(1)) in (595, 597):
                rows.append(["%s_fx_%d" % (pre, n), "%s_se%s" % (pre, m.group(2)), round(float(e.get("wait", 0)), 1)])
        fxse[k] = rows
    return sets, fxse


def work_effects(work):
    """the effect elements' own sounds: work/sounds_recipe.json "effects" (sorabuild's sounds_mine step: mine_recipe.py runs
    sounds/mine/mine_effects.py on the player's KH2; the sfx_final chain Tears bakes needs it, so it is there)"""
    p = os.path.join(work, "sounds_recipe.json")
    if not os.path.isfile(p):
        die("summon cues: %s missing (sorabuild's sounds_mine did not run? config sounds must be \"recipe\")" % p)
    try:
        eff = json.load(open(p, encoding="utf-8"))["effects"]
    except (ValueError, KeyError, TypeError) as e:
        die("summon cues: %s has no effects table (%s)" % (p, e))
    if not isinstance(eff, dict):
        die("summon cues: %s: effects is not a table" % p)
    return eff


def party_sfx_doc(kh2):
    """(s321 partysfx) params/party_sfx.json (see the docstring): 00battle vtbl rows + the msets' play_sound rows of PARTY_SFX,
    read with the sound miner's readers (kh2bin: its package order, its trigger / SCD decoding)"""
    import importlib.util   # (kh2bin by its path: sorabuild/sounds/mine is not on kh2bake's sys.path, as in the release copy)
    kp = os.path.join(HERE, "sorabuild", "sounds", "mine", "kh2bin.py")
    if not os.path.isfile(kp):
        die("party sfx: %s missing (the sorabuild copy)" % kp)
    spec = importlib.util.spec_from_file_location("params_bake_kh2bin", kp)
    kh2bin = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(kh2bin)
    k = kh2bin.Kh2(kh2)

    def read(rel):
        if not k.exists(rel):
            die("party sfx: no %s in the KH2 files %s" % (rel, kh2))
        return k.read(rel)
    by = read("00battle.bin")
    o, n = entry(bar(by, what="00battle.bin"), "vtbl", "00battle.bin")
    c = struct.unpack_from("<I", by, o + 4)[0] if n >= 8 else 0
    if not 0 < c < 10000 or 8 + 14 * c > n:
        die("00battle vtbl: %d rows of 14 bytes do not fit its %d bytes" % (c, n))
    vrows = [struct.unpack_from("<BBBB10b", by, o + 8 + 14 * i) for i in range(c)]
    chars, vt, play = {}, [], []
    for key, ch, voice, body, weapon, aus in PARTY_SFX:
        chars[key] = ch
        try:
            cues = kh2bin.scd_cues(read("voice/us/battle/%s.win32.scd" % voice))
        except (struct.error, IndexError) as e:
            die("party sfx: voice/us/battle/%s.win32.scd is not a voice SCD (%s)" % (voice, e))
        mine = [r for r in vrows if r[0] == ch]
        if not mine:
            die("00battle vtbl: no row of character %d (%s)" % (ch, key))
        for r in mine:
            row = [r[0], r[1], r[2]]
            for j in range(5):
                vsb, w = r[4 + 2 * j], r[5 + 2 * j] & 0xff
                row += [vsb, w, 1 if vsb >= 0 and cues.get(vsb) is not None else 0]
            vt.append(row)
        bank = None
        for t, _nm, e in kh2bin.bar(read("obj/%s.a.us" % aus)):
            if t == 31 and len(e) >= 10:
                bank = struct.unpack_from("<H", e, 8)[0]
                break
        if bank is None:
            die("party sfx: obj/%s.a.us has no Seb (type 31): no weapon SE bank for %s" % (aus, key))
        names = PARTY_SE_NAMES.get(key)
        rows = []
        for wflag, ms in ((0, body), (1, weapon)):
            try:
                ents = kh2bin.mset(read("obj/%s.mset" % ms))
            except (ValueError, struct.error) as e:
                die("party sfx: obj/%s.mset is not an mset (%s)" % (ms, e))
            for i, _nm, _mo, tr in ents:
                if not tr:
                    continue
                for ty, f, p in kh2bin.triggers(tr)[1]:
                    if ty != 8 or len(p) < 2:
                        continue
                    se = (bank if p[0] == 500 else p[0]) * 1000 + p[1]
                    nm = names.get(se, "") if names is not None else "%s_se%d" % (key, se)
                    rows.append([ch, i, f, se, wflag, nm])
        rows.sort(key=lambda r: (r[1], r[2], r[4]))
        play += rows
    return {"chars": chars, "vtbl": {"cols": list(VTBL_COLS), "rows": vt}, "play": {"cols": list(PLAY_COLS), "rows": play}}


# ---------------------------------------------------------------- writing
def dumps(o, ind=0):
    """sorted keys, a row (list of scalars) per line: diffable, the same bytes for the same KH2"""
    pad = " " * (ind + 1)
    if isinstance(o, dict):
        if not o:
            return "{}"
        return "{\n" + ",\n".join(pad + json.dumps(k) + ": " + dumps(o[k], ind + 1) for k in sorted(o)) + "\n" + " " * ind + "}"
    if isinstance(o, list) and o and all(isinstance(x, list) for x in o):
        return "[\n" + ",\n".join(pad + dumps(x, ind + 1) for x in o) + "\n" + " " * ind + "]"
    return json.dumps(o, ensure_ascii=True)


def write(out_dir, rel, doc):
    p = os.path.join(out_dir, *rel.split("/"))
    os.makedirs(os.path.dirname(p), exist_ok=True)
    with open(p + ".tmp", "w", encoding="utf-8", newline="\n") as f:
        f.write(dumps(doc) + "\n")
    os.replace(p + ".tmp", p)


def meta(what, src):
    return {"what": what, "tool": TOOL, "v": V, "src": src}


def form_combo(plrp, ch):
    """sorabake FormCombo's rule (cs/sorabake/Program.cs): base 3 / 3 / 1 (re:0x4016B0) + 1 ground per Combo Plus (item 162),
    + 1 air per Air Combo Plus (163) in the plrp row Character ch, Id 0 (bit 15 = equipped, masked)"""
    C = {c: i for i, c in enumerate(plrp["cols"])}
    row = next((r for r in plrp["rows"] if r[C["Character"]] == ch and r[C["Id"]] == 0), None)
    if row is None:
        die("plrp: no row Character 0x%X Id 0" % ch)
    items = [v & 0x7FFF for v in row[C["Items"]] if v]
    return 3 + items.count(162), 3 + items.count(163), 1


def bake(kh2, work, only=None, data=None, effects=None):
    """{sora-data relative path: doc}; nothing is written here (a refusal leaves the old files). data = the sora-data tree the
    sorabuild steps wrote (the summon motions + fx pack the generated cue sets read; None = no generated sets); effects =
    mine_effects' table (None = work/sounds_recipe.json's)"""
    def want(rel):
        return not only or os.path.splitext(os.path.basename(rel))[0] in only
    docs = {}
    tabs = kh2_tables(kh2)
    for t, d in tabs.items():
        if not want("params/%s.json" % t):
            continue
        d["_meta"] = meta("KH2's %s table from the player's own KH2 FM files" % t,
                          ("03system.bin pref " if t in ("sstm", "prty", "fmab") else
                           "03system.bin " if t in ("cmd", "item") else "00battle.bin ") + t)
        docs["params/%s.json" % t] = d
    for b in BODIES:
        rel = "params/body_%s.json" % b
        if want(rel):
            d = body_doc(work, b)
            if b in FORM_PLRP:   # (see FORM_PLRP) the form's own plrp row, as Legend of Kairi's compiled headers
                g, a, f = form_combo(tabs["plrp"], FORM_PLRP[b])
                d["defines"].update(COMBO_GROUND=g, COMBO_AIR=a, COMBO_FINISHERS=f)
                d["combo_src"] = "plrp Character 0x%X Id 0" % FORM_PLRP[b]
            d["_meta"] = meta("%s's numbers (prty / ptya / turn_lock / combo limits) from the kit's bake of the player's KH2" % b,
                              "work/" + BODIES[b][0])
            docs[rel] = d
    if want("params/summon_cues.json"):
        d = cues_doc(work)
        if data:   # (s321 s1) Genie / Peter Pan / Tink, LoK gen_cues.py's rules
            gs, fs = gen_cues(data, work_effects(work) if effects is None else effects)
            d["sets"].update(gs)
            d["fxse"], d["fxse_cols"] = fs, list(FXSE_COLS)
        d["_meta"] = meta("the summons' sound / effect cues (motion slot, frame) from the fx chain's bake"
                          + (" + the summons' motion triggers / fx pack / KH2 effect sounds (Genie, Peter Pan, Tink)" if data else ""),
                          "work/fxhdr" + (" + forms/*_motion.bin, fx/fx.bin, KH2 effect files" if data else ""))
        docs["params/summon_cues.json"] = d
    if want("params/party_sfx.json"):   # (s321 partysfx)
        d = party_sfx_doc(kh2)
        d["_meta"] = meta("the party's KH2 voice rows (00battle vtbl + their voice files' audio) and play_sound SE rows (body + "
                          "weapon msets) from the player's own KH2 FM files",
                          "00battle.bin vtbl, obj/<P_ / W_ msets, a.us Seb>, voice/us/battle/<file>.win32.scd")
        docs["params/party_sfx.json"] = d
    for rel in docs:
        if rel not in FILES:
            die("%s is not in FILES" % rel)
    return docs


def main(argv=None):
    ap = argparse.ArgumentParser()
    ap.add_argument("--schema", action="store_true", help="print the schema (file -> columns) and exit")
    ap.add_argument("--kh2", help="KH2 extract root (kh2_first..kh2_sixth/original)")
    ap.add_argument("--work", help="sorabuild's work folder (bakes/*/params*.h, fxhdr/*.h)")
    ap.add_argument("--out", help="sora-data (writes params/*.json)")
    ap.add_argument("--data", help="(s321 s1) the sora-data tree the sorabuild steps wrote (forms/*_motion.bin, fx/fx.bin) for the "
                    "Genie / Peter Pan / Tink cues (default: --out)")
    ap.add_argument("only", nargs="*", help="file names without .json (sstm, body_valor, summon_cues ...): only these")
    a = ap.parse_args(argv)
    if a.schema:
        print(json.dumps(schema(), indent=1))
        return 0
    if not (a.kh2 and a.work and a.out):
        ap.error("--kh2, --work and --out are needed")
    docs = bake(a.kh2, a.work, set(a.only), a.data or a.out)
    for rel, d in sorted(docs.items()):
        write(a.out, rel, d)
    print("[params_bake] %d files -> %s" % (len(docs), os.path.join(a.out, "params")))
    return 0


if __name__ == "__main__":
    sys.exit(main())
