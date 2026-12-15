// Sora in TotK (Tears of the Keyblade), step 8: KH2's Keyblade combo for the puppet driver (included by sora_totk.c
// after its motion layer). Ported from Sora in BotW's runtime/sora.c (same names): the attack press of
// sora_mod_frame_body step 3 (re:0x3D78D0), combo_gate (re:0x3D6CA0), finisher_ok (re:0x3D7780), combo_over
// (re:0x3D7850), ptya_eligible / ptya_pick / ptya_select_t (re:0x402750 / 0x402C50 / 0x4028D0) with only what TotK has
// today: no targets (no lock-on, no enemy-type entries), no abilities, no wall probe. So base Sora's ground combo is
// KH2's no-target chain A300 -> A302 -> A304 (finisher), the air one A330 -> A331 -> A332 (finisher) (sora.c line 2620).
// (s321 share6) The rules themselves (finisher_ok, combo_over, ptya_eligible / index / pick / select, combo_gate, the hit
// slot lookup + HitWin / HitSlot) are no longer a copy: LoK's runtime/sora_combo_core.h, compiled from SORA_BOTW_SRC.
// Tears' differences stay here: its limits hook (combo_lim), the ability rule (g_ptya_ab_hook); Berserk Charge (s322 cust)
// and the Type 0 abilities (s322 cust) come in through hooks (sora_totk_cust.h, sora_totk_t0.h).
//
// KH2 data (VERIFIED: sorabake from KH2's files; sora_params.h kh_ptya = 00battle ptya set 1, KH_COMBO_* = re:0x4016B0
// limits 3 / 3 / 1; the windows = sora_motion.bin range triggers of P_EX100.mset):
//   A300 motion 151 slot 604, 48 frames, ALLOW_COMBO 23-47      A330 motion 181 slot 724, 60 frames, ALLOW_COMBO 22-59
//   A302 motion 153 slot 612, 72 frames, ALLOW_COMBO 44-71      A331 motion 182 slot 728, 60 frames, ALLOW_COMBO 20-59
//   A304 motion 155 slot 620, 80 frames, ALLOW_FINISHER 35-64   A332 motion 183 slot 732, 66 frames, ALLOW_FINISHER 21-50
//   No attack frame is free (no GROUNDED / AIR / BLEND_TO_IDLE bit): a press outside the window is dropped, a swing
//   plays to its end, and the next press after the end starts a new combo (KH2's reset). KH2 has no input buffer.
// The hit windows (sora_hits.bin, W_EX010.mset attack_hitbox; for step 9): A300 15-23, A302 20-32 + 38-47, A304 29-39,
// A330 12-23, A331 8-22, A332 12-23. Each live window calls sora_totk_hit (step 9: sora_totk_hits.h).
//
// TotK-side choices (GUESS, marked):
//   - Combo Master OFF by default since s320 fixrev (review #7: LoK sora.c g_combo_master false = KH2's base Sora rule; the
//     ability itself through TOTK_SORA_ABIL's hook). KH2 continues a combo only when the last swing connected or Combo
//     Master is equipped. (s319 had it ON as a GUESS: TotK had no hits before step 9, so every press would have been A300;
//     step 9's sora_totk_hit reports real hits now.) TOTK_SORA_COMBO_MASTER=1 = the old always-on (test aid).
//   - Air: Link's Jump / Fall verbs = KH2's air (ACT_AIR). Puppet mode: TotK's physics keeps the body, so an air swing
//     does NOT do KH2's small jump start (attack_start_t's arc) and the KH2 one-air-combo-per-jump rule (aironce) holds.
//     (s322 aircombo: with the KH2 movement servo, sora_totk_aircombo.h does LoK's jump start, KH2's ACTION decides air /
//     ground and its landing cuts the air swing: TOTK_SORA_AIRCOMBO)
//   - Link lands during an air swing: KH2's Land at once; Link leaves the ground during a ground swing: the swing ends
//     (jump / fall take over). KH2 keeps NO_FALL_OFF swings on the ledge; TotK's body cannot be held here.
//   - The swing's end blends into idle / walk / run over KH_LOOP_BLEND (sora.c cuts; the field variant would pop).
//   - While Sora swings, Link's left stick and jump (X) are blocked too (KH2: no move / jump in a swing's non-free
//     frames); TOTK_SORA_ATK_LOCK=0 = only Y is blocked.
// Not here yet: root motion (the swing's lunge: the body is TotK's), turn_to_lock (no targets), fx / ribbon (step 8 fx),
// abilities, Square / Triangle, magic.
//
// Sounds: only the swings' triggers (jump / land / footsteps stay Link's own TotK sounds; KH2's would double them).
// Env (read once): TOTK_SORA_COMBO=0 (no combo: exactly the step 6 driver, Y not blocked), TOTK_SORA_COMBO_MASTER=0|1,
// TOTK_SORA_ATK_LOCK=0|1, TOTK_SORA_HITS=<path> (default D:/SoraBotW/data/sora_hits.bin), TOTK_SORA_HITLOG=0 (no
// per-window hook line); the sound env is in sora_totk_sfx.c.
#pragma once

// runtime/sora_input.h gives the struct; its two prototypes are the exe's dllexport side, so they are renamed away here
// and declared again as the DLL's imports (totk.dll.a)
#define sora_totk_pad sora_totk_pad_exe_side_
#define sora_totk_block sora_totk_block_exe_side_
#include "sora_input.h"
#undef sora_totk_pad
#undef sora_totk_block
__declspec(dllimport) int sora_totk_pad(SoraTotkPad *out);
__declspec(dllimport) void sora_totk_block(uint64_t mask);

int sora_sfx_motion(int slot, float prev_clock, float clock, const float pos[3]);  // (sora_totk_sfx.c = BotW's sora_sfx.c)
void sora_totk_sfx_setup(void);
void sora_totk_sfx_shutdown(void);
bool sora_sfx_ready(void);
// sfx.bin is 33 MB + an SDL device open (run1: a 242 ms update when the first swing loaded it): loaded on a worker
// thread at the driver's start; until it is ready sora_sfx_* see state -1 and stay silent (no wait on the game thread)
static HANDLE g_sfx_thread;
static DWORD WINAPI sfx_load(LPVOID u) {
    (void)u;
    double t0 = qpc_ms();
    bool ok = sora_sfx_ready();
    LOG("sfx: KH2 sounds %s (%.0f ms, worker thread)", ok ? "ready" : "off", qpc_ms() - t0);
    return 0;
}

enum { SP_NONE, SP_ATTACK };
#define PAD_Y (1ull << 3)
#define PAD_X (1ull << 2)
#define PAD_LSTICK (0xfull << 16)
// (s320 drive) the swing table + combo limits in use: base Sora's (sora_params.h) unless a Drive Form swapped in its own
// (sora_totk_form.h fm_tables: the body_<form>.json bake, LoK sora.c's PTYA / F_COMBO_*_ per form)
#define PTYA_MAX 64
static const KhPtya *g_ptya = kh_ptya;
static int g_nptya = (int)(sizeof kh_ptya / sizeof *kh_ptya) < PTYA_MAX ? (int)(sizeof kh_ptya / sizeof *kh_ptya) : PTYA_MAX;
static int g_combo_ground = KH_COMBO_GROUND, g_combo_air = KH_COMBO_AIR, g_combo_fin = KH_COMBO_FINISHERS;
#define NPTYA g_nptya
#define PTYA g_ptya
// (s320 menuc) the abilities' hooks (sora_totk_abil.h sets them with TOTK_SORA_ABIL=1; NULL = exactly as before): the
// combo limits (Negative Combo / Finishing Plus / the Keyblade's Combo Plus / Air Combo Plus, LoK ab_combo_lim), Combo
// Master (LoK combo_gate: cont = hit || Combo Master), and the ability-gated ptya entries (LoK ptya_ability_ok)
static void (*g_combo_lim_hook)(int *ground, int *air, int *fin);
static void (*g_combo_kb_hook)(int *ground, int *air);   // (s320 fixrev #8: the Keyblade's own Combo Plus / Air Combo Plus, sora_totk_kb.h, always)
static bool (*g_combo_master_hook)(void);
static bool (*g_ptya_ab_hook)(const KhPtya *e);
static int combo_lim(int which) {   // (LoK ab_combo_lim: the form's own limits first (F_COMBO_*_), then the abilities)
    int g = g_combo_ground, a = g_combo_air, f = g_combo_fin;
    if (g_combo_lim_hook) g_combo_lim_hook(&g, &a, &f);
    if (g_combo_kb_hook) g_combo_kb_hook(&g, &a);   // (LoK: after ab_limits)
    return which == 0 ? g : which == 1 ? a : f;
}
#define F_COMBO_GROUND combo_lim(0)
#define F_COMBO_AIR combo_lim(1)
#define F_COMBO_FINISHERS combo_lim(2)

static struct {
    int special;     // SP_*
    int d74, d75;    // combo hit index, finisher index (KH2 actor +0xD74 / +0xD75)
    bool hit;        // the last swing connected (sora_totk_hit)
    bool air;        // the playing swing is an air one
    bool air_done;   // an air combo started in this jump (sora.c aironce)
    bool after;      // a swing just ended: the next locomotion pick blends from it
    int swing;       // swings started (one hook line per window per swing)
    uint64_t win_said;   // bit w (+ 32 per blade): window w of this swing already logged
} A;
static int g_combo_on = 1, g_combo_master = 0, g_atk_lock = 1, g_hitlog = 1;   // (Combo Master 0 = LoK sora.c g_combo_master false, s320 fixrev #7)
static unsigned g_atk_n, g_atk_drop, g_sfx_n, g_atk_steps[8];   // (summary line) swings, dropped presses, sounds, swings by d74

// ---- the attack button: ONE place (the pad tap of runtime/sora_input_win.c, merged s319 5672e22)
static SoraTotkPad g_pad;
static bool g_pad_ok;
static void (*g_pad_filter)(void);   // (s320 magic, sora_totk_magic.h: KH2's command menu eats its presses before the swing's)
static void pad_tick(void) {   // once per sora_mod_frame (sora_totk_pad latches "pressed since the last call")
    memset(&g_pad, 0, sizeof g_pad);
    g_pad.size = sizeof g_pad;
    g_pad_ok = sora_totk_pad(&g_pad) != 0;
    kh2_layout_pad(&g_pad.pressed);   // (s320 layout: a press made in TotK's menu is not Sora's; layout off = nothing)
    if (g_pad_filter) g_pad_filter();
}
static bool attack_pressed(void) { return g_pad_ok && (g_pad.pressed & PAD_Y); }

// ---- KH2's combo rules (s321 share6: LoK's own, runtime/sora_combo_core.h from SORA_BOTW_SRC; same names here as
// sora.c's forwards). The core's host API: the limits in use, the ability-gated entries, no-finisher (LoK's Berserk
// Charge: g_combo_no_fin_hook, s322 cust)
#include "sora_combo_core.h"
static int cbc_lim(int which) { return combo_lim(which); }   // (F_COMBO_GROUND / _AIR / _FINISHERS)
// (TotK: no abilities equipped = every ability-gated entry is out, as sora.c ptya_ability_ok with none on; s320 menuc:
// g_ptya_ab_hook = the equipped ability's entry, its motion + hit windows baked)
static bool cbc_ability_ok(const KhPtya *e) { return g_ptya == kh_ptya && g_ptya_ab_hook && g_ptya_ab_hook(e); }   // (LoK ptya_ability_ok: base Sora only, none in a form)
// (s322 cust, sora_totk_cust.h: LoK's Berserk Charge, cbc_no_finisher = berserk_on; NULL = never, as before)
static bool (*g_combo_no_fin_hook)(void);
static bool cbc_no_finisher(void) { return g_combo_no_fin_hook && g_combo_no_fin_hook(); }
static bool finisher_ok(uint32_t bits, int offset, bool air) { return cbc_finisher_ok(A.d74, bits, offset, air); }   // re:0x3D7780 (combo_over / ptya_index: nothing here calls them any more; cbc_combo_over / cbc_index)
static bool ptya_eligible(const KhPtya *e, uint32_t bits, bool air) { return cbc_eligible(e, A.d74, A.d75, bits, air); }
// (s321 share7: ptya_pick is gone too - the target pick is sora_target_core.h tgc_select, which calls cbc_pick itself)
// sora.c ptya_select_t with no targets and no wall: the Type 3 "always" entries, else the default entry
static const KhPtya *ptya_select(uint32_t bits, bool air) {
    bool marks[PTYA_MAX];
    return cbc_select(PTYA, NPTYA, marks, A.d74, A.d75, S.motion, bits, air);
}
// (s320 target) the swing's pick and extra blocked buttons: sora_totk_target.h swaps in KH2's target-aware pick and the
// lock-on's right stick when TOTK_SORA_TARGET=1 (else ptya_select and 0: exactly as before)
static const KhPtya *(*g_ptya_select)(uint32_t bits, bool air) = ptya_select;
static uint64_t (*g_combo_block_extra)(void);
// (s322 cust, sora_totk_t0.h: LoK's Type 0 combo abilities, sora.c t0_*; all NULL = the press exactly as before)
//   g_t0_square(verb, bits, is_free, air): this update's Square press is a Type 0 ability's (LoK t0sq + t0_square_fires):
//                    true = it is the attack press (the hook takes Square out of g_pad.pressed: no Guard / roll / glide)
//   g_t0_reaction(sq, verb): Counterguard / Retaliating Slash for a press now (LoK t0_reaction), NULL = none; a reaction
//                    starts in the Guard's / the hurt reaction's own frames (LoK: its own window, no combo gate)
//   g_t0_override(e, air, sq): LoK t0_override over the combo's pick
static bool (*g_t0_square)(int verb, uint32_t bits, bool is_free, bool air);
static const KhPtya *(*g_t0_reaction)(bool sq, int verb);
static const KhPtya *(*g_t0_override)(const KhPtya *e, bool air, bool sq);
// (s322 aircombo, sora_totk_aircombo.h; NULL = exactly as before) LoK's air combo on the servo: g_combo_act_hook = KH2's
// own ACTION while the servo drives (-1 = not driving: Link's verb decides as before, 0 ground, 1 air; *press_ok false =
// LoK's take-off / walk-off gate drops the press); g_combo_start_hook = LoK attack_start_t (the jump start of an entry
// with Jump > 0) right after a swing starts
static int (*g_combo_act_hook)(bool *press_ok);
static void (*g_combo_start_hook)(const KhPtya *e, bool air, const float feet[3]);
#ifdef SORA_MELTY
static void tmn_attack(int motion);   // (s341 tmeltynet: Melty's ACT note at each swing, LoK note_act_attack; sora_totk_meltynote.h, Melty driver only)
#endif
static bool combo_gate(uint32_t bits, bool free) {   // re:0x3D6CA0: continue, restart from a free frame, or drop
    bool cont = A.hit || g_combo_master || (g_combo_master_hook && g_combo_master_hook());
    return cbc_gate(&A.d74, &A.d75, &A.hit, cont, bits, free);
}
// KH2's name of an attack motion (sora.c combo_plan_log): A3xx. (s322 cust) motions 171 / 172 are KH2's A317 Counterguard /
// A344 Retaliating Slash (sora_params.h kh_ptya ids 39 / 40, the bake's P_EX100.mset names), not A320 / A321
static int atk_name(int motion) { return motion == 171 ? 317 : motion == 172 ? 344 : motion >= 191 ? 340 + motion - 191 : 310 + motion - 161; }

// ---- the hit frame hook (step 9 fills sora_totk_hit: enemies + damage). sora_hits.bin = sorabake hitbake (sora.c
// hits_file): per slot its attack_hitbox windows (+ the blade's grip / tip per frame for the sweep test): HitWin / HitSlot =
// sora_combo_core.h's (LoK's)
static HitSlot g_hslots[64];
static int g_nhslots;
// (s320 drive: also a Drive Form's blade bakes, sora_totk_form.h) path -> out[] (max), returns the slots read
static int hits_load_into(const char *path, HitSlot *out, int max) {
    int got = 0;
    FILE *f = fopen(path, "rb");
    if (!f) { LOG("no hit bake at %s: no hit windows", path); return 0; }
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    uint8_t *b = n > 16 ? malloc((size_t)n) : NULL;
    if (!b || fread(b, 1, (size_t)n, f) != (size_t)n || memcmp(b, "SKRH", 4)) {
        LOG("bad hit bake %s", path);
        fclose(f), free(b);
        return 0;
    }
    fclose(f);
    uint32_t count;
    memcpy(&count, b + 8, 4);
    int bad = 0;
    for (uint32_t i = 0; i < count && got < max && 16 + (uint64_t)(i + 1) * 16 <= (uint64_t)n; i++) {
        const uint8_t *d = b + 16 + i * 16;
        HitSlot h;
        uint32_t off[2];
        memcpy(&h.slot, d, 6), memcpy(off, d + 8, 8);
        // (s319 rev2 N8) the slot's windows (16 B each) and blade segments (6 floats a frame) must lie inside the file:
        // a short or damaged bake skips that slot instead of reading past the buffer
        if (off[0] < 16 || off[1] < 16 || (uint64_t)off[0] + (uint64_t)h.nwin * sizeof(HitWin) > (uint64_t)n ||
            (uint64_t)off[1] + (uint64_t)h.nseg * 6 * sizeof(float) > (uint64_t)n) {
            bad++;
            continue;
        }
        h.win = (const HitWin *)(b + off[0]), h.seg = (const float *)(b + off[1]);
        out[got++] = h;
    }
    LOG("hit bake %s: %d slots", path, got);
    if (bad) LOG("hit bake %s: %d slot(s) skipped (windows / blade segments past the end of the %ld-byte file)", path, bad, n);
    return got;
}
static void hits_load(const char *path) { g_nhslots = hits_load_into(path, g_hslots, 64); }
static const HitSlot *hit_slot(int slot) { return cbc_hit_slot(g_hslots, g_nhslots, slot); }
// What step 9 gets each update a window is live: the swing, its window (KH2 frames, atkp row, Power, Kind 1 / 2 =
// ground / air finisher), the clock span of this update and Sora's feet + facing (the blade: h->seg, sora.c blade_world).
typedef struct {
    int slot, motion, window, swing, d74, d75;
    const HitWin *win;
    const HitSlot *h;
    float clock_old, clock, face;
    float feet[3];   // TotK metres (Link's position)
} SoraTotkHit;
// Step 9 (s319): find the enemies the blade swept this update, damage them, return how many it hit
// (tools/sora/driver/sora_totk_hits.h, included after this file). A return > 0 sets the combo gate's "connected" flag
// (KH2 re:0x3D54B0 +0x120 bit 25), as sora.c blade_hits_one does. One hit per (swing, window, enemy).
static int sora_totk_hit(const SoraTotkHit *c);
static bool hurt_owns(void);   // (step 11, sora_totk_hurt.h: a hurt reaction owns Sora, no swing starts)
static bool guard_owns(void);  // (s320, sora_totk_guard.h: the Guard's non-free frames, no swing starts)
static bool roll_owns(void);   // (s320 moves, sora_totk_moves.h: the Dodge Roll's non-free frames, no swing starts)
static bool (*g_swing_veto)(void);   // (s320 drive, sora_totk_form.h: the Drive's CHANGEFORM, the pad dead; NULL = none)
// (s320 drive, sora_totk_form.h) a Drive Form's blades: fills hs[0..] with the playing slot's hit slot per blade and
// returns how many (Valor 2: its right + left blade bakes; Wisdom 0: its shots hit instead); < 0 = base Sora (hit_slot)
static int (*g_hit_blades)(int slot, const HitSlot *hs[2]);
static void hit_windows(float clock_old, const float feet[3]) {
    if (!S.mot) return;
    const HitSlot *hs[2] = {NULL, NULL};
    int nb = g_hit_blades ? g_hit_blades(S.mot->slot, hs) : -1;
    if (nb < 0) nb = 1, hs[0] = hit_slot(S.mot->slot);
    for (int b = 0; b < nb && b < 2; b++) {
        const HitSlot *h = hs[b];
        if (!h) continue;
        for (int w = 0; w < h->nwin && w < 32; w++) {
            const HitWin *win = &h->win[w];
            if (!win->power || S.clock < win->start || clock_old > win->end) continue;   // (sora.c: power 0 = no damage)
            int wid = w + 32 * b;   // (one hit per (swing, window, enemy): a second blade's windows are other windows, LoK hit_slot_form)
            SoraTotkHit c = {S.mot->slot, S.motion, wid, A.swing, A.d74, A.d75, win, h, clock_old, S.clock, S.face,
                             {feet[0], feet[1], feet[2]}};
            int n = sora_totk_hit(&c);
            if (n > 0) A.hit = true;
            if (g_hitlog && !(A.win_said & (1ull << wid))) {
                A.win_said |= 1ull << wid;
                LOG("hit frame: A%d slot %d %swindow %d (KH2 frames %d-%d, atkp %d, power %d, kind %d) live at clock %.1f -> "
                    "sora_totk_hit: %d hits", atk_name(S.motion), S.mot->slot, nb > 1 ? (b ? "left blade " : "right blade ") : "", w,
                    win->start, win->end, win->atkp, win->power, win->kind, S.clock, n);
            }
        }
    }
}

// ---- KH2's swing sounds: the mset frame triggers of the playing slot (sora.c play() + step 2: kbsw_motion with the
// Kingdom Key = sora_sfx_motion of the slot; whooshes, grunts through KH2's voice table)
static int (*g_sfx_slot)(int slot);   // (s321 forms2, sora_totk_form.h, LoK sfx_slot: a form's own triggers; NULL = the raw slot)
// (s321 kbfx, sora_totk_kbfx.h, LoK sora_kbfx.h; all NULL with TOTK_SORA_KBFX=0 = today's calls exactly)
//   g_kbfx_motion      every frame trigger of Sora's own motions (LoK kbsw_motion: each hand's own Keyblade whooshes)
//   g_kbfx_hit         the blade hit's spark + sound (LoK blade_hits_one: kbfx_name + kbse_hit; NULL = sora_fx_hit, no sound)
//   g_kbfx_spark_name  a block spark's element (LoK kbfx_name("hit_guard"); NULL = the plain name)
static int (*g_kbfx_motion)(int slot, float prev, float clock, const float pos[3]);
static void (*g_kbfx_hit)(const float tip[3], const float epos[3], int kind, int atkp, int blade);
static const char *(*g_kbfx_spark_name)(const char *kind);
static void sfx_motion(float prev, float clock) {
    if (!S.mot || !A.special) return;
    int sl = g_sfx_slot ? g_sfx_slot(S.mot->slot) : S.mot->slot;
    int n = g_kbfx_motion ? g_kbfx_motion(sl, prev, clock, NULL) : sora_sfx_motion(sl, prev, clock, NULL);
    if (n > 0) {
        g_sfx_n += (unsigned)n;
        if (g_motlog) LOG("sfx: slot %d frames %.1f..%.1f: %d sound(s)", S.mot->slot, prev, clock, n);
    }
}

static void combo_init(void) {
    const char *e;
    if ((e = getenv("TOTK_SORA_COMBO")) && *e) g_combo_on = *e != '0';
    if ((e = getenv("TOTK_SORA_COMBO_MASTER")) && *e) g_combo_master = *e != '0';
    if ((e = getenv("TOTK_SORA_ATK_LOCK")) && *e) g_atk_lock = *e != '0';
    if ((e = getenv("TOTK_SORA_HITLOG")) && *e) g_hitlog = *e != '0';
    if (!g_combo_on) { LOG("combo off (TOTK_SORA_COMBO=0)"); return; }
    sora_totk_sfx_setup();
    g_sfx_thread = CreateThread(NULL, 0, sfx_load, NULL, 0, NULL);
    e = getenv("TOTK_SORA_HITS");
    hits_load(e && *e ? e : "D:/SoraBotW/data/sora_hits.bin");
    static const int m[] = {151, 153, 155, 181, 182, 183};
    char out[200];
    int n = 0;
    for (int i = 0; i < 6; i++) {
        const Mot *mt = mot_of(m[i]);
        n += snprintf(out + n, sizeof out - (size_t)n, "%sA%d slot %d (%d frames)", i ? ", " : "", atk_name(m[i]),
                      mt ? mt->slot : -1, mt ? mt->frames : 0);
    }
    LOG("combo on: KH2 limits ground %d air %d finishers %d, Combo Master %d%s, lock %d; %s", F_COMBO_GROUND, F_COMBO_AIR,
        F_COMBO_FINISHERS, g_combo_master, g_combo_master ? " (TOTK_SORA_COMBO_MASTER=1: a combo goes on without a hit, not LoK)" : " (LoK / KH2: a hit or the Combo Master ability)",
        g_atk_lock, out);
}

// (s319 rev2 N2) Y is Sora's only while he could swing: Link on the ground / in a jump or fall, and not busy with
// something of his own where Y may mean something else in TotK (riding, carrying, Ultrahand / Fuse / other Zonai
// abilities, a bow or tool, talking, swimming, the sages: verb names of main+0x36370b8). Those verbs give Y back to
// Link and start no swing. Link's hit reactions (Interrupt*) start no swing either but keep Y blocked (a Y pressed in
// a flinch must not become Link's own swing after it). GUESS: an ability that is selected but leaves Link's verb at
// Walk / Wait is not seen here (no ability-state read yet).
static bool g_verb_busy_extra;   // (s320 abilcmd, sora_totk_abilcmd.h: one of Link's TotK abilities is in use)
static bool g_verb_busy_bow;     // (s323 bow, sora_totk_bow.h: LoK's bow / throw mode = Link's frame, st LINK_OTHER; false = as before)
static bool verb_busy(int v) {
    return g_verb_busy_extra || g_verb_busy_bow || (v >= 23 && v <= 31) || v == 38 || v == 39 || (v >= 42 && v <= 56) || (v >= 59 && v <= 61) || v == 88 || v == 89 ||
           v == 97 || v == 106 || v == 107 || (v >= 110 && v <= 113) || v == 199 || v == 205 || v == 214 || v == 229 ||
           v == 239 || v == 240;
}
static bool verb_hurt(int v) {
    return (v >= 151 && v <= 181) || v == 183 || v == 184 || v == 187 || v == 188 || v == 189 || v == 213 ||
           (v >= 222 && v <= 225) || v == 237 || v == 238 || v == 256 || v == 260 || v == 261 || v == 265 || v == 267 ||
           v == 268 || v == 269;
}
static bool swing_ok(int v) {
    int ph = verb_phase(v);
    return (ph == PH_GROUND || ph == PH_JUMP || ph == PH_FALL) && !verb_busy(v) && !verb_hurt(v);
}

// the block of Link's buttons: sent every update while it is not 0 (sora_input.h: it lapses after a few game reads
// without a renewal), and 0 once when it ends (Link gets the pad back at once)
static uint64_t g_blocked;
static const char *g_rest_why;   // combo_rest's reason while the combo rests (log once), NULL while it runs
static bool g_y_mine = true;     // (log) Y was Sora's last update
static void combo_block(uint64_t mask) {
    if (!mask && !g_blocked) return;
    sora_totk_block(mask);
    g_blocked = mask;
}

static bool move_keeps_special(void);   // (s321 rollfix, sora_totk_move.h: the servo's walk-off ends a ground special, LoK)
// a swing ends (sora.c step 2: its NextMotionId 0 = idle, the air entries' 4 = Fall)
static void attack_end(const char *why, int ph) {
    LOG("attack A%d ended (%s) at clock %.1f, world %.2f s", atk_name(S.motion), why, S.clock, sora_totk_world_s());
    A.special = SP_NONE;
    if (ph == PH_JUMP || ph == PH_FALL) fall_motion(8);                  // (air: Fall from the swing)
    else if (A.air) change_motion(MOT_LAND, 0), S.ph = PH_GROUND;        // (GUESS: an air swing that met the ground lands)
    else A.after = true;                                                 // (ground: pick_motion blends into idle / walk / run)
}

// Before pick_motion, after clock_tick (sora.c order: clock + end, presses, ACTION tick). Returns true while a swing owns
// Sora's motion (pick_motion only follows Link's phase then).
static bool combo_tick(int verb, float clock_old, const float feet[3]) {
    if (!g_combo_on) return false;
    pad_tick();
    int ph = verb_phase(verb);
    // (s322 aircombo) while the servo drives, KH2's own ACTION is the phase (LoK ACT_AIR(S.act)); its landing cuts the
    // air swing itself (sora_totk_aircombo.h, LoK section 1), so no verb-based "Link landed" then
    bool press_ok = true;
    int act = g_combo_act_hook ? g_combo_act_hook(&press_ok) : -1;
    if (act >= 0 && ph != PH_CLIMB && ph != PH_GLIDE) ph = act ? (ph == PH_JUMP ? PH_JUMP : PH_FALL) : PH_GROUND;
    bool air = ph == PH_JUMP || ph == PH_FALL;
    if (act >= 0 ? !air : (ph == PH_GROUND || ph == PH_CLIMB || ph == PH_GLIDE)) A.air_done = false;   // (aironce: a new jump allows one again; LoK: grounded only)
    if (A.special) {
        sfx_motion(clock_old, S.clock);   // (this update's triggers, before the end check: the last frames count too)
        hit_windows(clock_old, feet);
        if (S.clock >= (S.mot ? S.mot->frames : 0)) attack_end("its end", ph);
        else if (A.air && ph == PH_GROUND && act < 0) attack_end("Link landed", ph);
        else if (!A.air && ph != PH_GROUND && !((ph == PH_JUMP || ph == PH_FALL) && move_keeps_special())) attack_end(ph == PH_CLIMB ? "Link climbs" : ph == PH_GLIDE ? "Link glides" : "Link left the ground", ph);
        else if (ph == PH_CLIMB || ph == PH_GLIDE) attack_end(ph == PH_CLIMB ? "Link climbs" : "Link glides", ph);
    }
    uint32_t bits = A.special ? mot_bits(S.mot, S.clock) : RB_FREE;
    bool is_free = !A.special || (bits & RB_FREE);
    bool can = swing_ok(verb);
    bool t0sq = press_ok && g_t0_square && g_t0_square(verb, bits, is_free, air);   // (s322 cust: LoK t0sq, Square = a Type 0 ability's press; LoK: after the take-off gate)
    bool atk = attack_pressed() || t0sq;
    const KhPtya *t0r = atk && press_ok && g_t0_reaction ? g_t0_reaction(t0sq, verb) : NULL;   // (s322 cust: Counterguard / Retaliating Slash)
    if (atk && press_ok && (t0r || (can && !S.hold && !hurt_owns() && !guard_owns() && !roll_owns() && !(g_swing_veto && g_swing_veto())))) {   // (step 11: not in a hurt reaction's non-free frames)
        int d74 = A.d74, d75 = A.d75;
        bool new_combo = A.special != SP_ATTACK, cont = A.hit || g_combo_master || (g_combo_master_hook && g_combo_master_hook());
        bool restart = !new_combo && !((bits & (RB_ALLOW_FINISHER | RB_ALLOW_COMBO)) && cont);
        bool once = air && (new_combo || restart) && A.air_done;   // (sora.c aironce, default 1)
        const KhPtya *e = !once ? t0r : NULL;   // (LoK sora.c: t0_reaction first; a reaction starts a new combo)
        if (e) new_combo = true, A.d74 = A.d75 = 1, A.hit = false;
        else {
            e = !once && combo_gate(bits, is_free) ? g_ptya_select(bits, air) : NULL;
            if (g_t0_override && !once) e = g_t0_override(e, air, t0sq);   // (LoK: t0_override over ptya_select_t's pick)
        }
        const Mot *m = e ? mot_of(e->motion) : NULL;
        if (m) {
            int from = S.motion;
            float fclock = S.clock;
            // sora.c play(): a cut to the swing's start, also when the same motion plays (the next swing)
            S.motion = e->motion, S.clock = 0, S.mot = m, S.hold = false, g_gblend = -1;
            A.special = SP_ATTACK, A.air = air, A.after = false, A.swing++, A.win_said = 0;
            if (air && new_combo) A.air_done = true;
            if (g_combo_start_hook) g_combo_start_hook(e, air, feet);   // (s322 aircombo: LoK attack_start_t's jump start; may set A.air)
#ifdef SORA_MELTY
            tmn_attack(e->motion);   // (s341 tmeltynet: LoK sora.c :9513 note_act_attack, Melty's ACT note, each swing)
#endif
            g_atk_n++, g_atk_steps[A.d74 < 8 ? A.d74 : 7]++;
            LOG("combo step %d%s: A%d (motion %d slot %d, %d frames, ptya id %d type %d%s) %s, press at %s %d clock %.1f bits %#x, world %.2f s",
                A.d74, A.d75 > 1 ? " (finisher)" : "", atk_name(e->motion), e->motion, m->slot, m->frames, e->id, e->type,
                (e->flag & PTYA_FINISHER) ? ", finisher entry" : "", air ? "air" : "ground", new_combo ? "motion" : "swing",
                new_combo ? from : atk_name(from), fclock, bits, sora_totk_world_s());
            sfx_motion(-1, 0);   // (frame-0 triggers: the grunt / first whoosh)
        } else {
            A.d74 = d74, A.d75 = d75;
            g_atk_drop++;
            LOG("attack press dropped (%s): %s A%d clock %.1f bits %#x, world %.2f s", once ? "air combo done" : e ? "motion not baked" : "gate",
                A.special ? "swing" : "motion", A.special ? atk_name(S.motion) : S.motion, S.clock, bits, sora_totk_world_s());
        }
    }
    // Sora owns Y while he can swing or swings (Link never swings then); in a swing also the stick + jump (GUESS, KH2:
    // no move / jump in a swing); Link busy with his own things (verb_busy) has Y (rev2 N2)
    bool mine = A.special || can || verb_hurt(verb);
    if (mine != g_y_mine) {
        g_y_mine = mine;
        LOG("Y %s (verb %d %s), world %.2f s", mine ? "is Sora's" : "back to Link", verb, verb_name(verb), sora_totk_world_s());
    }
    combo_block((mine ? PAD_Y | (A.special && g_atk_lock ? PAD_LSTICK | PAD_X : 0) : 0) | (g_combo_block_extra ? g_combo_block_extra() : 0));
    g_rest_why = NULL;
    return A.special != SP_NONE;
}

// (s319 rev2 F2) Sora cannot fight now (not drawn: Link is shown again, sora_totk.c NODRAW_SHOW): no combo at all. A
// swing that plays ends, presses are drained (a Y pressed now never swings later), and the pad goes back to Link at once
// (one sora_totk_block(0), then no block calls while this lasts). One log line when it starts.
static void combo_rest(const char *why, int verb) {
    if (!g_combo_on) return;
    pad_tick();
    if (A.special) attack_end(why, verb_phase(verb));
    combo_block(0);
    g_y_mine = false;
    if (g_rest_why != why) LOG("combo resting (%s): no swing, Link has the pad, world %.2f s", why, sora_totk_world_s());
    g_rest_why = why;
}
