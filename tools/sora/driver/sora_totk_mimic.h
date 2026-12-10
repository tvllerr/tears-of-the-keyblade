// Sora in TotK (Tears of the Keyblade), s320 "mimic": Sora takes Link's pose bone for bone whenever he has no KH2 motion
// for what Link does (user s320: "can we do the same thing legend of kairi does where sora mimics links animations like
// that for ragdoll, climbing, swimming, cutscenes, etc."). Included by sora_totk.c after the other step headers.
//
// Ported BY COPY from Legend of Kairi (Sora in BotW, D:/SoraBotW/src/sw-a41/runtime/sora.c): the ragdoll / puppet
// retarget (rmask_init, rot_subtree, aim_rot, frame_of, rag_retarget_core :5374, the Link-joints-into-model-space part
// of rag_retarget :5437, link_bones_sane :5124, keyblade_hide_rig :5343, the get-up blend of rag_draw :5715 with
// ortho_rows) and the puppet rule of sora_mod_frame_body :9105 (Sora takes Link's pose on the IDLE motion's frame 0
// whenever Sora does not drive; the Keyblade hidden). The Sora -> Link joint map, the KH2 skeleton numbers and their
// loader are LoK's own runtime/sora_ragmap.h, included unchanged (on the driver's -I list); the KH2 numbers come from
// the player's KH2 files through data/ragmap/sora.bin, as in LoK. Not ported: the Roxas rig (Mickey's: s324 mickey2, g_mimic_rig_pick), Drive Form blades,
// the hand pose (hp_apply), the bow / throw / chest mimics, net (LoK extras).
//
// TotK side: Link's bone world matrices = runtime/sora_bones_win.c (sora_totk_link_bones, his body skeleton found by the
// name "Skl_Root"; the gear attach's own path, main+0x3205b0 / main+0xabec). TotK's bone ORDER may differ from BotW's
// Link.sbfres, so the joints are looked up by NAME (BotW's names, LoK RAGDOLL_RECON.md / link_bones.txt) once per
// skeleton and put in LoK's indices (L[LINK_J_*]). GUESS until the live run: TotK's Link has these names and the Head
// bone's axes are BotW's (x up, z left; checked every start: the head turn is skipped when they are not).
//
// When (Link's verb, sora_totk_verb, names main+0x36370b8; classes below are GUESSES by name, see S320_HELPER_MIMIC.md):
//   climb  verbs WallSlip, JumpToCeiling, JumpOffCeiling, Clamber, DashUp, Climb, ClimbLadder, WaterfallClimbing
//          (replaces step 6's KH2-Fall-held stand-in)
//   swim   Swim, WaterDive, Dive, QuickDive, InterruptDrown
//   down   knockdowns / ragdoll / death / get-up: InterruptHugeHit, Smash, Die, Thrown(ToOnGround), Down, DownDamage,
//          CrashedByObject, (Strong)FallDamage, AbyssFall, Frozen..., StandUp, GetUp ... (LoK: the ragdoll retarget;
//          with TOTK_SORA_MIMIC_BLOW=1 this also takes the draw from KH2's blow reaction while Link is down, LoK's
//          "getup 0" = Sora copies Link through the stand-up, then the blend)
//   ride   Ride, RideRobot, RideDragon, RideJump, GetOff(Robot), Surf (shield surf), Wakeboarding, RideSled, ...
//   power  UseSpecialPower, SageSkill*, SageJump*; (s322 abilpick) and the WHOLE use of an ability (Ultrahand / Fuse /
//          Ascend / Recall / Autobuild: verb 61 sits in AS slot 1, slot 0 shows 40 Wait / 1 Walk; g_mimic_power, VERIFIED live s322 m1/m2)
//   other  verbs KH2 has no motion for: Crouch / CrouchMove / CrouchStep, Slide, Dance, Sleep, Eat, Lift / Carry / Throw,
//          PickUp, Do, Talk, Whistle, UseBow / DrawnBow, UseTool, OpenDoor, Sit / Stand / WakeUp, CampWait ...; (s323 bow) and
//          LoK's bow mode (ZR held) + weapon throw (R held) whatever the verb (g_mimic_bow, sora_totk_bow.h); (s328 holdfix)
//          TotK's material hold: its Carry verb sits in AS slot 1 (slot 0 = 40 Wait / 1 Walk), TOTK_SORA_MIMIC_HOLD (mimic_slot_verb)
//   dive   (s321 skydive) Glide (TotK's R dive), AirDive, GuideDive: ONLY while R1 holds TotK's dive (sora_totk_skydive.h, TOTK_SORA_SKYDIVE=1);
//          else Sora's own KH2 Fall as before
//   event  an event (cutscene) runs (sora_totk_world_flags SORA_WORLD_EVENT, not while loading): Sora drawn in Link's
//          place in Link's pose (own key TOTK_SORA_MIMIC_EVENT)
// Sora's own KH2 motions keep priority: a swing / magic cast (A.special), the Guard (GU.on), the Dodge Roll (RO.on), a hurt flinch (HU.on;
// only its BLOW yields to "down" when TOTK_SORA_MIMIC_BLOW=1). Idle / walk / run / jump / fall / glide are not in any
// class: those verbs never start the mimic.
// Blend (LoK): in = from the pose drawn last into Link's pose over TOTK_SORA_MIMIC_IN KH frames (default 8, GUESS: LoK's
// puppet cut in); out = LoK's get-up blend, the last mimic pose into the KH2 motion over TOTK_SORA_MIMIC_OUT (default
// RAG_BLEND 16) KH frames (smoothstep in LoK's rag_draw; here the driver's pose_draw blend, linear, ortho_rows).
// Bones that fail LoK's sane check (finite, within 3 m of Link's feet, not all on one point) for a few updates in a
// row end it (the last good pose is held until then).
//
// Settings (sora_totk_cfg: env, else totk.ini without "TOTK_"): TOTK_SORA_MIMIC=0|1 (default MIMIC_DEFAULT 1: off =
// exactly the driver before s320 mimic, no bone read at all), TOTK_SORA_MIMIC_EVENT=0|1 (default 1), TOTK_SORA_MIMIC_BLOW
// =0|1 (default 1), TOTK_SORA_MIMIC_HOLD=0|1 (s328 holdfix, default MIMIC_HOLD_DEFAULT), TOTK_SORA_MIMIC_CLASSES=climb,swim,down,ride,power,other,event,dive (default all), TOTK_SORA_MIMIC_IN /
// _OUT=<KH frames>, TOTK_SORA_MIMIC_LOG=0 (no per-start / end lines), TOTK_SORA_RAGMAP=<path> (default
// D:/SoraBotW/data/ragmap/sora.bin). Test aid: TOTK_SORA_MIMIC_OFS=<cm> draws Sora that far to the camera's right of
// Link (LoK "set ragofs"; with TOTK_SORA_HIDE=0 for side-by-side shots).
#pragma once
#include "sora_ragmap.h"   // (Sora in BotW runtime/: the joint map + the data/ragmap loader, unchanged)
// (s321 share5) the retarget math itself is LoK's runtime/sora_retarget_core.h (RagRig, rgc_*), compiled from SORA_BOTW_SRC
// as build_driver.sh: no longer a copy. The mimic_* names below forward to it (mimic_test.c, chestanim's mimic_blend).
#include "sora_retarget_core.h"

#ifndef MIMIC_DEFAULT
#define MIMIC_DEFAULT 1   // ON since s320 (helper runs mi3/mi4 PASS + the user saw the climb: "climb now works on the tree i can see")
#endif
#define MIMIC_LINK_MAX 256    // Link's bones read (BotW 121; TotK: the run's log)
#define MIMIC_SANE_M 3.0f     // LoK BONES_SANE_U: every bone within 3 m (BotW units = metres) of the feet
#define MIMIC_RAG_BLEND 16.0f // LoK RAG_BLEND
#define MIMIC_BAD_MAX 6       // updates in a row with bad bones before the mimic lets go (GUESS)
#define MIMIC_J_N 121         // LoK's Link joint indices (BotW Link.sbfres order) used by sora_ragmap.h

// ================================================================== the pure part (host test: mimic_test.c)
// LoK's math (sora_retarget_core.h) used here as it is: rgc_retarget (rag_retarget_core: the mask, rot_subtree, aim_rot,
// frame_of; with a Form the blade on bone 86 = rag_follow_bone), rgc_pos (rpos)
typedef RagRig MimicRig;   // (LoK's rig; Tears fills map / nmap / parent / nbones / nbody / kb_parent / head_mesh / ok)
static MimicRig g_mrig = {.map = sora_ragmap, .nmap = SORA_RAGMAP_N, .parent = sora_rag_parent, .nbones = SORA_RAG_BONES,
                          .nbody = SORA_RAG_SORA_BONES, .kb_parent = SORA_RAG_KB_PARENT, .head_mesh = 140};
// (LoK SORA_J_HEAD_MESH 140: "138's axes lean 0.16 rad with the neck; 139 straightens them: 140 = bind x up, y fwd, z left")

// LoK keyblade_hide_rig: no Keyblade in Link's own states (its bones shrink to a point at the right palm)
static void mimic_keyblade_hide(float *bones, const MimicRig *rg) { rgc_kb_hide(bones, rg); }

// (s320 drive2; LoK sora.c s69 / s70, RAG_KB2_PARENT, rag_follow_bone, keyblade2_hide) a Drive Form body's bones past
// Sora's 240 (Valor 252: its left blade 240..251 on the left hand, bone 86) ride rigidly on that bone: after the retarget
// moved it from old[] to its new rows, bones lo..hi-1 get the same move (rows = x, y, z axes + position, v' = v R)
#define MIMIC_KB2_PARENT RGC_KB2_PARENT   // (86; the follow itself = rgc_retarget's form step, rgc_follow_bone)
// LoK keyblade2_hide: a form's second blade (bones lo..hi-1) shrinks to a point at bone 86's palm (the puppet in Valor)
static void mimic_keyblade2_hide(float *bones, int lo, int hi) { rgc_hide_bones(bones, MIMIC_KB2_PARENT, lo, hi); }

// LoK link_bones_sane: every translation finite and within MIMIC_SANE_M of the feet, not all on one point; *maxd = the
// farthest bone from the feet (m), INFINITY for a non-finite one
static bool mimic_bones_sane(const float *lb, int n, const float feet[3], float *maxd) { return rgc_bones_sane(lb, n, feet, MIMIC_SANE_M, maxd); }

// LoK rag_retarget's first half: Link's joints (world, the 16-float bones of sora_totk_link_bones; idx[j] = TotK's bone
// of LoK joint j, -1 = not used) into Sora's model space the way sora_draw_world places it back (feet, RotY(face), KH cm
// = metres / scale), plus ofs (model space, cm: x / z, LoK's; ofs[1] is not read, Tears' is always 0); his Head axes
// (row 0 = x = up, row 2 = z = left) into hu / hl (head -1: 0 0 0)
static void mimic_link_model(const float *lb, const int *idx, const float feet[3], float face, float scale, const float ofs[3],
                             float (*L)[3], int head, float hu[3], float hl[3]) {
    rgc_link_model(lb, idx, MIMIC_J_N, feet, face, scale, ofs, L, head, hu, hl);
}

// the blend of two poses (LoK rag_draw's get-up blend): rows lerped at w, then made orthogonal again with their lengths
// lerped (s52: not the lerped rows' own lengths); out may be b
static void mimic_blend(const float *a, const float *b, float w, int nb, float *out) {
    for (int k = 0; k < nb; k++) {
        float len[3];
        rgc_blend_bone(a + k * 12, b + k * 12, w, out + k * 12, len);
        rgc_ortho_rows(out + k * 12, len);
    }
}

// Link's verb -> the mimic class (GUESS by the verb names, main+0x36370b8; the run logs list what was seen)
enum { MC_NONE, MC_CLIMB, MC_SWIM, MC_DOWN, MC_RIDE, MC_POWER, MC_OTHER, MC_EVENT, MC_DIVE, MC_N };
static const char *const MC_NAME[MC_N] = {"none", "climb", "swim", "down", "ride", "power", "other", "event", "dive"};
// (s321 skydive) "dive" = TotK's AirDive / GuideDive, only while sora_totk_skydive.h says R1 holds the dive (g_mimic_dive);
// else those verbs stay Sora's own (his KH2 Fall), as before
static bool g_mimic_dive;
// (s328 fix328e, review328e L2) Link's knockdown (class down) = LoK's ragdoll: LoK's rag_draw (sora.c rag_retarget) never hides
// the Keyblade and never sets S.puppet, so it stays in his hand there AND on the wire (net_fill: (!S.puppet || g_puppet_kb) &&
// !g_kbf_hidden); the field rule (kbf_set / Tears' weapon line) still hides it as anywhere. Every other class = LoK's puppet
// (keyblade_hide_rig). TOTK_SORA_MIMIC_DOWNKB=0|1 (default MIMIC_DOWNKB_DEFAULT 1 = LoK; 0 = hidden in every class, as before)
#ifndef MIMIC_DOWNKB_DEFAULT
#define MIMIC_DOWNKB_DEFAULT 1
#endif
static int g_mimic_downkb = MIMIC_DOWNKB_DEFAULT;
// (s328 fix328e, review328f T1) only while Link's weapon is NOT in use: with a TotK weapon picked for Sora's hand (gear2,
// gr_wpn_active() && !g_wpn_fake, set by sora_totk.c before mimic_tick) the knockdown keeps the old empty hand. LoK keeps Link's
// weapon in Sora's hand in a ragdoll (sora.c wpn_tick has no ragdoll term) and hides the Keyblade there (linkpos_weapon_shown);
// Tears' gear_hand lets go of it in every mimic class, so the Keyblade must not pop in instead.
static bool g_mimic_wpn_busy;
static inline bool mimic_kb_kept(int cls, int downkb, bool wpn_busy) { return downkb && cls == MC_DOWN && !wpn_busy; }
static int mimic_verb_class(int v) {
    switch (v) {
    case 14: case 16: case 17: case 68: case 69: case 70: case 71: case 96:
        return MC_CLIMB;   // WallSlip, JumpToCeiling, JumpOffCeiling, Clamber, DashUp, Climb, ClimbLadder, WaterfallClimbing
    case 18: case 97: case 106: case 107: case 177:
        return MC_SWIM;    // WaterDive, Swim, Dive, QuickDive, InterruptDrown
    case 34: case 98: case 103: case 153: case 154: case 159: case 168: case 169: case 175: case 176: case 178: case 181:
    case 183: case 184: case 187: case 188: case 189: case 207: case 208: case 222: case 227: case 228: case 237: case 238:
    case 256: case 260: case 265: case 274:
        return MC_DOWN;    // SlippingDown, StandUp, GetUp, InterruptHugeHit, Smash, Die, Frozen, Paralyze, FallDamage,
                           // AbyssFall, Struggle, Eaten, Thrown, ThrownToOnGround, StrongFallDamage, Down, FrozenBreak,
                           // Struggle, ForceDismount, FallFromRidable, FrozenInIce, DeathDisappear, SightDown, Slip,
                           // CrashedByObject, MiasmaDown, DownDamage, Grabbed
    case 24: case 25: case 26: case 27: case 28: case 29: case 30: case 31: case 199: case 257:
        return MC_RIDE;    // Ride, RideRobot, RideDragon, RideJump, GetOff, GetOffRobot, Surf, Wakeboarding, RideSled,
                           // RideTelescopeBase
    case 61: case 110: case 111: case 112: case 113: case 180: case 276: case 281:
        return MC_POWER;   // UseSpecialPower, SageSkillAwake / Use, SageJumpSuper(End), InterruptSpecialPower,
                           // SageJumpPrepare, SageJumpSuperStart
    case 12: case 35: case 36: case 37: case 38: case 39: case 42: case 43: case 44: case 45: case 46: case 47: case 48:
    case 49: case 50: case 51: case 52: case 53: case 54: case 55: case 56: case 59: case 60: case 63: case 64: case 88:
    case 89: case 90: case 104: case 122: case 125: case 196: case 205: case 214: case 215: case 216: case 229: case 230:
    case 231: case 239: case 240: case 264: case 270:
        return MC_OTHER;   // Crouch, Slide, SlideLand, Dance, Sleep, Eat, PreLift .. PickUp, HangingFlight, UseBow, UseTool,
                           // CrouchMove, CrouchStep, Talk, Listen, Whistle, JumpOut, OpenDoor, Inhale, ThrowAwayShield,
                           // DrawnBow, Sit, Stand, WakeUp, ThrowMaterial, LookSkySquat, FeelCold, CampWait, CampEat,
                           // EatCarriedItem, Dig
    case 5: case 19: case 20:
        return MC_DIVE;    // Glide (TotK's R dive), AirDive, GuideDive (s321 skydive: only with g_mimic_dive, mimic_want)
    default:
        return MC_NONE;
    }
}
// (s328 holdfix) TotK's material hold (pouch > material > Hold, then back to the game) runs in action-state SLOT 1:
// MEASURED s328 selftest m6 (recon/s328/S328_HELPER_SELFTEST.md 9b): "verbs 40 44 0 -1 -1" = slot 0 40 Wait, slot 1 44
// Carry (verb names = the exe's table main+0x36370b8, sb/s318/totk/ghidra/verbs143.txt), the same pattern as the abilities'
// verb 61 (g_mimic_power). sora_totk_verb reads slot 0 only, so the class "other" (PreLift .. Throw) never fired.
// LoK: runtime/sora.c hold_tick (holdinv) + sora_carry.h: an inventory hold / a carry = LINK_OTHER, Sora takes Link's
// hold pose (= the class "other" here). The family read from slot 1: 42 PreLift, 43 Lift, 44 Carry, 45 PutCarriedObject,
// 46 Throw (GUESS: TotK's put-down / throw of the held items run in slot 1 too; only 44 seen live)
static bool mimic_hold_verb(int v) { return v >= 42 && v <= 46; }
// the verb that picks the class: slot 0's (v0), unless it has no class and slot 1 (v1) holds TotK's carry (hold = the
// key TOTK_SORA_MIMIC_HOLD on); hold off = v0, exactly as before
static int mimic_slot_verb(int v0, int v1, bool hold) { return hold && mimic_verb_class(v0) == MC_NONE && mimic_hold_verb(v1) ? v1 : v0; }
// the class names list ("climb,swim,...") -> bit mask (1 << MC_*); unknown names are ignored
static unsigned mimic_class_mask(const char *s) {
    unsigned m = 0;
    for (int c = 1; c < MC_N; c++) {
        size_t n = strlen(MC_NAME[c]);
        for (const char *p = s; p && *p;) {
            if (!strncmp(p, MC_NAME[c], n) && (p[n] == 0 || p[n] == ',' || p[n] == ' ')) { m |= 1u << c; break; }
            p = strchr(p, ',');
            if (p) p++;
        }
    }
    return m;
}

// LoK's joint names (BotW Link.sbfres; RAGDOLL_RECON.md, link_bones.txt) for every LINK_J_* sora_ragmap.h uses
static const struct { int16_t j; bool need; const char *name; } MIMIC_JNAMES[] = {
    {LINK_J_ROOT, false, "Root"}, {LINK_J_SKL_ROOT, true, "Skl_Root"}, {LINK_J_SPINE_1, true, "Spine_1"},
    {LINK_J_SPINE_2, true, "Spine_2"}, {LINK_J_CLAVICLE_L, true, "Clavicle_L"}, {LINK_J_ARM_1_L, true, "Arm_1_L"},
    {LINK_J_ARM_2_L, true, "Arm_2_L"}, {LINK_J_WRIST_L, true, "Wrist_L"}, {LINK_J_FINGER_C_1_L, false, "Finger_C_1_L"},
    {LINK_J_CLAVICLE_R, true, "Clavicle_R"}, {LINK_J_ARM_1_R, true, "Arm_1_R"}, {LINK_J_ARM_2_R, true, "Arm_2_R"},
    {LINK_J_WRIST_R, true, "Wrist_R"}, {LINK_J_FINGER_C_1_R, false, "Finger_C_1_R"}, {LINK_J_NECK, true, "Neck"},
    {LINK_J_HEAD, true, "Head"}, {LINK_J_HAIR_ROOT, false, "Hair_Root"}, {LINK_J_WAIST, false, "Waist"},
    {LINK_J_LEG_1_L, true, "Leg_1_L"}, {LINK_J_LEG_2_L, true, "Leg_2_L"}, {LINK_J_ANKLE_L, true, "Ankle_L"},
    {LINK_J_TOE_L, true, "Toe_L"}, {LINK_J_LEG_1_R, true, "Leg_1_R"}, {LINK_J_LEG_2_R, true, "Leg_2_R"},
    {LINK_J_ANKLE_R, true, "Ankle_R"}, {LINK_J_TOE_R, true, "Toe_R"}};
#define MIMIC_NJNAMES ((int)(sizeof MIMIC_JNAMES / sizeof *MIMIC_JNAMES))
// the stand-ins for the optional joints a skeleton lacks (L[] filled after mimic_link_model): a missing middle finger
// base = the forearm's line carried 8 cm past the wrist, a missing Hair_Root = the Head (its pair is unused by the HEAD
// step, which takes the frame)
static void mimic_fill_missing(float (*L)[3], const int *idx) {
    static const int fing[2][3] = {{LINK_J_FINGER_C_1_L, LINK_J_WRIST_L, LINK_J_ARM_2_L}, {LINK_J_FINGER_C_1_R, LINK_J_WRIST_R, LINK_J_ARM_2_R}};
    for (int h = 0; h < 2; h++)
        if (idx[fing[h][0]] < 0) {
            float d[3] = {L[fing[h][1]][0] - L[fing[h][2]][0], L[fing[h][1]][1] - L[fing[h][2]][1], L[fing[h][1]][2] - L[fing[h][2]][2]};
            if (!v3norm(d)) d[1] = -1;
            for (int j = 0; j < 3; j++) L[fing[h][0]][j] = L[fing[h][1]][j] + d[j] * 8;
        }
    if (idx[LINK_J_HAIR_ROOT] < 0) memcpy(L[LINK_J_HAIR_ROOT], L[LINK_J_HEAD], sizeof L[0]);
}

#ifndef SORA_MIMIC_HOST
// ================================================================== the game side
__declspec(dllimport) int sora_totk_link_bones(float *out, int max);
__declspec(dllimport) int sora_totk_link_bone_index(const char *name);

static int g_mimic = -1, g_mimic_log = 1, g_mimic_blow = 1;
// (s322 abilpick) one of Link's TotK abilities is in use (sora_totk_abilcmd.h sets it from the game's word: an ability
// object's +0xc == 1 or verb 61 UseSpecialPower in AS slot 1, which sora_totk_verb's slot 0 never shows: there Link walks /
// stands, 40 / 1 / 13). With TOTK_SORA_MIMIC_ABIL (default 1) the whole use is the power class (LoK: Slate mode = the
// puppet, sora_slate.h st = LINK_OTHER); 0 = only the slot-0 verbs above, exactly as before.
static bool g_mimic_power;
static int g_mimic_abil = 1;
// (s328 holdfix) Link's verb in AS slot 1 (sora_totk_abilcmd.h abilcmd_pre sets it from the ability read's verb[1] each
// free-play update, abilcmd_rest = -1); with TOTK_SORA_MIMIC_HOLD (default MIMIC_HOLD_DEFAULT) a carry verb there picks the
// class when slot 0's has none (mimic_slot_verb), and abilcmd's verb_busy flag says busy (LoK LINK_OTHER: Link's frame)
#ifndef MIMIC_HOLD_DEFAULT
#define MIMIC_HOLD_DEFAULT 1   // (s328 holdfix: ON after the lab PASS, sb/s328/holdfix runs h1 + h2: "mimic: on other (verb 44 Carry)"; 0 = slot 0 only, as before)
#endif
static int g_mimic_hold = MIMIC_HOLD_DEFAULT, g_mimic_verb1 = -1;
// (s324 mickey2) a guest body's own rig (sora_totk_mickey.h mk_rig_pick: Mickey's, LoK sora.c RIG_CUR + rag_retarget's ysc) for the class
// wanted; NULL, or a NULL return = Sora's g_mrig with ysc 1, exactly as before
static RagRig *(*g_mimic_rig_pick)(int cls, float *ysc);
static bool g_mimic_bow;   // (s323 bow, sora_totk_bow.h: LoK's bow / throw mode = the puppet, LINK_OTHER: class "other"; false = as before)
static bool (*g_mimic_chest)(float *pose, int nb);   // (s320 world: sora_totk_chestanim.h cxp_blend while TOTK_SORA_CHESTANIM=1; NULL = as before)
static unsigned g_mimic_classes;
static float g_mimic_in = 8, g_mimic_out = MIMIC_RAG_BLEND, g_mimic_ofs;
static float g_mlb[MIMIC_LINK_MAX * 16];            // Link's bones as read
static float g_mpose[POSE_BUF_BONES * 12], g_mfrom[POSE_BUF_BONES * 12], g_mdraw[POSE_BUF_BONES * 12];
static int g_mjidx[MIMIC_J_N];                      // TotK bone of each LoK joint (-1 none)
static int g_mjn = -1;                              // the bone count g_mjidx was built for (-1: not yet)
static bool g_mj_ok;                                // every needed joint was found
static unsigned g_mimic_starts[MC_N], g_mimic_bad_n, g_mimic_frames;
static struct {
    int cls;          // MC_* now (MC_NONE: off)
    double t0;        // world s of the start
    float in;         // KH frames into the blend in (< 0: none)
    int bad;          // updates in a row with bad bones
    bool have;        // g_mpose holds a good retarget (the last one)
    bool head_on;     // TotK's Head axes look like BotW's (checked each start)
    bool blow;        // it took the draw from KH2's blow (hurt): the reaction ends with it
    int verb0;
    float err, turn, maxd;
    unsigned n;
} MI = {.cls = MC_NONE, .in = -1};

static void mimic_init(void) {
    const char *e;
    g_mimic = MIMIC_DEFAULT;
    if ((e = sora_totk_cfg("TOTK_SORA_MIMIC")) && *e) g_mimic = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_MIMIC_HOLD")) && *e) g_mimic_hold = *e != '0';   // (s328 holdfix)
    // (s328 savepic2, review328b L5) only the ability command's slot-1 read feeds the hold (sora_totk_abilcmd.h
    // abilcmd_pre sets g_mimic_verb1); with it off g_mimic_verb1 stays -1: no mimic, Link never busy. Said here, no change.
#ifdef SORA_TOTK_NO_CAMP
    const char *fed = " BUT it does nothing in this driver: no ability command (SORA_TOTK_NO_CAMP), the only reader of slot 1";
#else
    const char *ac = sora_totk_cfg("TOTK_SORA_ABILCMD");
    const char *fed = ac && *ac == '0' ? " BUT it does nothing: TOTK_SORA_ABILCMD=0 (the ability command is the only reader of slot 1)"
                                       : " (fed by the ability command's slot-1 read: an \"abilcmd: off\" line below = it does nothing)";
#endif
    LOG("mimic: TotK's hold in AS slot 1 (verbs 42-46, PreLift .. Throw) %s (TOTK_SORA_MIMIC_HOLD, default %d)%s%s", g_mimic_hold
        ? "ON: class other (Link's pose) + Link busy, as LoK's holdinv" : "OFF: slot 0's verb only, as before", MIMIC_HOLD_DEFAULT,
        g_mimic_hold && !g_mimic ? " (the busy part only: the mimic is off)" : "", g_mimic_hold ? fed : "");
    if (!g_mimic) { LOG("mimic off (TOTK_SORA_MIMIC, default %d): climb = the KH2 Fall stand-in, no bone reads", MIMIC_DEFAULT); return; }
    g_mimic_classes = mimic_class_mask("climb,swim,down,ride,power,other,event,dive");
    if ((e = sora_totk_cfg("TOTK_SORA_MIMIC_CLASSES")) && *e) g_mimic_classes = mimic_class_mask(e);
    if ((e = sora_totk_cfg("TOTK_SORA_MIMIC_EVENT")) && *e && *e == '0') g_mimic_classes &= ~(1u << MC_EVENT);
    if ((e = sora_totk_cfg("TOTK_SORA_MIMIC_BLOW")) && *e) g_mimic_blow = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_MIMIC_LOG")) && *e) g_mimic_log = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_MIMIC_IN")) && *e) g_mimic_in = (float)atof(e);
    if ((e = sora_totk_cfg("TOTK_SORA_MIMIC_OUT")) && *e) g_mimic_out = (float)atof(e);
    if ((e = sora_totk_cfg("TOTK_SORA_MIMIC_OFS")) && *e) g_mimic_ofs = (float)atof(e);
    if ((e = sora_totk_cfg("TOTK_SORA_MIMIC_ABIL")) && *e) g_mimic_abil = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_MIMIC_DOWNKB")) && *e) g_mimic_downkb = *e != '0';   // (s328 fix328e L2)
    LOG("mimic: Link's knockdown (class down) %s (TOTK_SORA_MIMIC_DOWNKB, default %d)", g_mimic_downkb
        ? "keeps the Keyblade in Sora's hand and on the wire, as LoK's ragdoll" : "hides the Keyblade, as every other class (before s328)", MIMIC_DOWNKB_DEFAULT);
    const char *why = "";
    e = sora_totk_cfg("TOTK_SORA_RAGMAP");
    const char *path = e && *e ? e : "D:/SoraBotW/data/ragmap/sora.bin";
    g_mrig.ok = sora_ragmap_load(path, SORA_RAG_BONES, sora_rag_parent, sora_rag_bind_pos, sora_ragmap, SORA_RAGMAP_N, &why) != 0;
    char cl[80];
    int n = 0;
    cl[0] = 0;
    for (int c = 1; c < MC_N; c++)
        if (g_mimic_classes & (1u << c)) n += snprintf(cl + n, sizeof cl - (size_t)n, "%s%s", n ? "," : "", MC_NAME[c]);
    LOG("mimic on (TOTK_SORA_MIMIC): classes %s, blow %d, blend in %.0f / out %.0f KH frames, ofs %.0f cm; ragmap %s: %s; Sora bake bones %d; abilities in use %s",
        cl, g_mimic_blow, g_mimic_in, g_mimic_out, g_mimic_ofs, path, g_mrig.ok ? "loaded" : why, sora_draw_bone_count(),
        g_mimic_abil ? "= power (TOTK_SORA_MIMIC_ABIL=1: Link's pose for the whole use)" : "by the slot-0 verb only (TOTK_SORA_MIMIC_ABIL=0)");
    if (!g_mrig.ok) LOG("mimic: no ragmap, Sora never takes Link's pose (the KH2 motions as before)");
}

// TotK's bone of each LoK joint, by name, once per skeleton (its bone count)
static void mimic_map_joints(int n) {
    if (n == g_mjn) return;
    g_mjn = n, g_mj_ok = true;
    char miss[200];
    int mn = 0;
    miss[0] = 0;
    for (int j = 0; j < MIMIC_J_N; j++) g_mjidx[j] = -1;
    for (int i = 0; i < MIMIC_NJNAMES; i++) {
        int b = sora_totk_link_bone_index(MIMIC_JNAMES[i].name);
        g_mjidx[MIMIC_JNAMES[i].j] = b >= 0 && b < n ? b : -1;
        if (b < 0 || b >= n) {
            if (MIMIC_JNAMES[i].need) g_mj_ok = false;
            mn += snprintf(miss + mn, sizeof miss - (size_t)mn, "%s%s%s", mn ? ", " : "", MIMIC_JNAMES[i].name, MIMIC_JNAMES[i].need ? "" : " (optional)");
        }
    }
    LOG("mimic: Link's skeleton has %d bones; LoK joints: Skl_Root %d Spine_1 %d Neck %d Head %d Wrist_R %d Ankle_L %d Toe_R %d; missing: %s -> %s",
        n, g_mjidx[LINK_J_SKL_ROOT], g_mjidx[LINK_J_SPINE_1], g_mjidx[LINK_J_NECK], g_mjidx[LINK_J_HEAD], g_mjidx[LINK_J_WRIST_R],
        g_mjidx[LINK_J_ANKLE_L], g_mjidx[LINK_J_TOE_R], mn ? miss : "none", g_mj_ok ? "usable" : "NOT usable (a needed joint is missing)");
}

// one retarget into g_mpose: Link's pose on the idle motion's frame 0 (LoK puppet); false = no usable bones this update
static bool mimic_retarget(const float feet[3], float face, bool start, int cls) {
    const Mot *idle = mot_of(MOT_IDLE);   // (a form's own idle while in one: its motion table goes first)
    int nb = sora_draw_bone_count();
    float ysc = 1.0f;
    RagRig *rg = g_mimic_rig_pick ? g_mimic_rig_pick(cls, &ysc) : NULL;   // (s324 mickey2: LoK RIG_CUR)
    bool guest = rg != NULL;
    if (!guest) rg = &g_mrig, ysc = 1.0f;
    bool form = !guest && g_fm_mots && nb > SORA_RAG_BONES && nb <= POSE_BUF_BONES;   // (s320 drive2; LoK rag_retarget s69: a form's 252; LoK !IN_GUEST)
    if (!rg->ok || !idle || (nb != rg->nbones && !form)) return false;
    int n = sora_totk_link_bones(g_mlb, MIMIC_LINK_MAX);
    if (n <= 0) return false;
    if (n > MIMIC_LINK_MAX) n = MIMIC_LINK_MAX;
    mimic_map_joints(n);
    if (!g_mj_ok) return false;
    float maxd;
    bool sane = mimic_bones_sane(g_mlb, n, feet, &maxd);
    MI.maxd = maxd;
    if (!sane) return false;
    if (!sora_draw_slot_pose(idle->slot, 0, g_mpose)) return false;
    static float L[MIMIC_J_N][3];
    float hu[3], hl[3], ofs[3] = {0, 0, 0};
    if (g_mimic_ofs != 0) {   // (LoK ragofs) the camera's right in world -> model space
        double eye[3], tg[3];
        float fov, s = sinf(face), c = cosf(face);
        if (sora_totk_camera(eye, tg, &fov)) {
            float fx = (float)(tg[0] - eye[0]), fz = (float)(tg[2] - eye[2]), l = sqrtf(fx * fx + fz * fz);
            if (l > 1e-4f) {
                float ox = -fz / l * g_mimic_ofs, oz = fx / l * g_mimic_ofs;
                ofs[0] = c * ox - s * oz, ofs[2] = s * ox + c * oz;
            }
        }
    }
    mimic_link_model(g_mlb, g_mjidx, feet, face, KH_SCALE, ofs, L, g_mjidx[LINK_J_HEAD], hu, hl);
    mimic_fill_missing(L, g_mjidx);
#ifdef MIMIC_NET_CAP
    MIMIC_NET_CAP(L, hu, hl, idle->slot);   // (s324 tcoop02, co-op driver only: LoK g_rcap, the SNAP's bone block; sora_totk_netfx.h)
#endif
    if (start) {   // TotK's Head axes vs BotW's (x up along the neck, z = Link's left): the head turn only when they agree
        float nk[3] = {L[LINK_J_HEAD][0] - L[LINK_J_NECK][0], L[LINK_J_HEAD][1] - L[LINK_J_NECK][1], L[LINK_J_HEAD][2] - L[LINK_J_NECK][2]};
        float lf[3] = {L[LINK_J_ARM_1_L][0] - L[LINK_J_ARM_1_R][0], L[LINK_J_ARM_1_L][1] - L[LINK_J_ARM_1_R][1], L[LINK_J_ARM_1_L][2] - L[LINK_J_ARM_1_R][2]};
        float u[3] = {hu[0], hu[1], hu[2]}, l[3] = {hl[0], hl[1], hl[2]};
        bool ok = v3norm(nk) && v3norm(lf) && v3norm(u) && v3norm(l);
        float du = ok ? v3dot(u, nk) : 0, dl = ok ? v3dot(l, lf) : 0;
        MI.head_on = ok && du > 0.5f && dl > 0.3f;
        if (g_mimic_log)
            LOG("mimic: Link's Head axes: x . neck->head %.2f, z . his left %.2f -> head turn %s", du, dl, MI.head_on ? "on (BotW's axes)" : "OFF (the neck carries the head)");
    }
    rgc_retarget(rg, (const float (*)[3])L, hu, hl, g_mpose, nb, form, ysc, MI.head_on, &MI.err, &MI.turn);   // (LoK rag_retarget_core, form: the blade on 86; s324 mickey2: a guest's rig + ysc)
    if (!mimic_kb_kept(cls, g_mimic_downkb, g_mimic_wpn_busy)) {   // (s328 fix328e L2: a knockdown = LoK's ragdoll keeps both blades; else LoK's puppet)
        mimic_keyblade_hide(g_mpose, rg);
        if (form) mimic_keyblade2_hide(g_mpose, SORA_RAG_BONES, nb);   // (LoK keyblade2_hide)
    }
    return true;
}

// the class wanted now (MC_NONE: Sora's own motion), Sora's KH2 motions first
static int mimic_want(int verb, unsigned wf, bool *blow) {
    *blow = false;
    int c = g_mimic_abil && g_mimic_power ? MC_POWER : g_mimic_bow ? MC_OTHER : mimic_verb_class(verb);   // (s322 abilpick: an ability in use = power; s323 bow)
    if (c == MC_DIVE && !g_mimic_dive) c = MC_NONE;   // (s321 skydive: R1 not held = Sora's KH2 Fall)
    if ((wf & SORA_WORLD_EVENT) && !(wf & SORA_WORLD_LOADING) && (g_mimic_classes & (1u << MC_EVENT))) c = MC_EVENT;
    else if (c != MC_NONE && !(g_mimic_classes & (1u << c))) c = MC_NONE;   // (events off: the verb's class)
    if (c == MC_NONE) return MC_NONE;
    if (A.special || GU.on || RO.on) return MC_NONE;   // a swing / cast / the Guard / the Dodge Roll (s320 moves): KH2's
    if (HU.on) {                               // a hurt reaction: KH2's, but its blow yields to Link's knockdown (LoK ragdoll)
        if (!(HU.blow && g_mimic_blow && c == MC_DOWN)) return MC_NONE;
        *blow = true;
    }
    return c;
}

static void mimic_rest(void) {
    if (MI.cls != MC_NONE && g_mimic_log) LOG("mimic: off (no world) after %.2f s", sora_totk_world_s() - MI.t0);
    MI.cls = MC_NONE, MI.in = -1, MI.bad = 0, MI.have = false, MI.blow = false;
}

// After pick_motion, before the draw: true = Sora was drawn in Link's pose this update (skip pose_draw). When it ends,
// LoK's get-up blend from the last mimic pose runs through pose_draw (g_glast, g_gblend).
static bool mimic_tick(int verb, unsigned wf, float kh, const float feet[3]) {
    if (g_mimic <= 0) return false;
    verb = mimic_slot_verb(verb, g_mimic_verb1, g_mimic_hold > 0);   // (s328 holdfix: TotK's hold in slot 1; key off = verb as before)
    bool blow;
    int want = mimic_want(verb, wf, &blow);
    float face = S.face;
    sora_totk_link_face(&face);
    double t = sora_totk_world_s();
    bool start = want != MC_NONE && MI.cls == MC_NONE;
    bool got = want != MC_NONE && mimic_retarget(feet, face, start || !MI.have, want);
    if (want != MC_NONE && !got) {
        if (MI.cls == MC_NONE) {   // (never started: Sora's motion)
            static double said;
            if (g_mimic_log && t - said > 2)
                said = t, LOG("mimic: %s wanted (verb %d %s) but no usable bones (max dist %.2f m, joints %s, ragmap %d): KH2 motion",
                              MC_NAME[want], verb, verb_name(verb), MI.maxd, g_mj_ok ? "ok" : "missing", g_mrig.ok);
            return false;
        }
        if (++MI.bad <= MIMIC_BAD_MAX && MI.have) got = true, g_mimic_bad_n++;   // (hold the last good pose a moment)
        else want = MC_NONE;
    } else if (got) MI.bad = 0;
    if (want == MC_NONE) {
        if (MI.cls == MC_NONE) return false;
        // the end: LoK's get-up blend from the last mimic pose (g_glast holds it) into the KH2 motion
        if (MI.blow && HU.on) {   // (LoK getup 0: Sora copied Link through the stand-up; KH2's blow landing is not played after it)
            HU.on = HU.blow = HU.landing = false, HU.after = true;
            if (g_mimic_log) LOG("mimic: the blow reaction ends with it (Link is up)");
        }
        if (g_glast_ok && g_mimic_out > 0) g_gblend = 0, g_glen = g_mimic_out;
        if (g_mimic_log)
            LOG("mimic: off after %.2f s (%s, %u updates, verb now %d %s%s) -> motion %d %s, blend %.0f KH frames%s", t - MI.t0, MC_NAME[MI.cls], MI.n,
                verb, verb_name(verb), wf & SORA_WORLD_EVENT ? ", event" : "", S.motion, mot_name(S.motion), g_glast_ok ? g_mimic_out : 0.0f,
                MI.bad > MIMIC_BAD_MAX ? " (bad bones)" : "");
        MI.cls = MC_NONE, MI.in = -1, MI.bad = 0, MI.have = false, MI.blow = false;
        return false;
    }
    int nb = sora_draw_bone_count();
    if (start || want != MI.cls) {
        if (start) {
            g_mimic_starts[want]++;
            MI.t0 = t, MI.n = 0, MI.verb0 = verb;
            MI.in = g_glast_ok && g_mimic_in > 0 ? 0 : -1;   // (from the KH2 pose drawn last)
            if (MI.in >= 0) memcpy(g_mfrom, g_glast, sizeof(float) * 12 * (size_t)nb);
        }
        if (g_mimic_log)
            LOG("mimic: %s %s (verb %d %s%s) at world %.2f s: Sora takes Link's pose; Link bones max %.2f m from the feet, worst limb %.1f deg, head turn %.1f deg, blend in %s",
                start ? "on" : "now", MC_NAME[want], verb, verb_name(verb), blow ? ", over KH2's blow" : "", t, MI.maxd, MI.err * 180 / PI, MI.turn * 180 / PI,
                MI.in >= 0 ? "yes" : "no (nothing drawn before)");
        MI.cls = want;
    }
    MI.blow = MI.blow || blow;
    if (got && MI.bad == 0) MI.have = true;
    MI.n++, g_mimic_frames++;
    const float *draw = g_mpose;
    if (MI.in >= 0) {   // the blend in (smoothstep, as LoK's get-up blend)
        MI.in += kh;
        if (MI.in < g_mimic_in) {
            float u = MI.in / g_mimic_in, w = u * u * (3 - 2 * u);
            mimic_blend(g_mfrom, g_mpose, w, nb, g_mdraw);
            draw = g_mdraw;
        } else MI.in = -1;
    }
    if (g_mimic_log && MI.n % 240 == 0)
        LOG("mimic: %s for %.1f s (verb %d %s): worst limb %.1f deg, head turn %.1f deg, bones max %.2f m, held %u", MC_NAME[MI.cls], t - MI.t0,
            verb, verb_name(verb), MI.err * 180 / PI, MI.turn * 180 / PI, MI.maxd, g_mimic_bad_n);
    bool kb = false;
    if (g_mimic_chest) {   // (s320 world: KH2's chest-open motion over the event pose, sora_totk_chestanim.h cxp_blend)
        if (draw != g_mdraw) memcpy(g_mdraw, draw, sizeof(float) * 12 * (size_t)nb), draw = g_mdraw;
        kb = g_mimic_chest(g_mdraw, nb);
    }
    // what pose_draw's blends start from next (the get-up blend at the end, a motion change right after it)
    memcpy(g_glast, draw, sizeof(float) * 12 * (size_t)nb), g_glast_ok = true, g_gblend = -1;
    sora_draw_actor_weapon(g_fm_body, kb);   // (s320 drive2: the body drawn, a Drive Form's too: was actor 0 only)
    sora_draw_world(draw, face, KH_SCALE);
    return true;
}
#endif
