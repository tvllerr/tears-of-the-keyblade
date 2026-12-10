// Sora in TotK (Tears of the Keyblade), s321 kbtog: Legend of Kairi's L3 Keyblade toggle (kbtoggle) and its draw /
// sheathe flash (kbdrawfx), ported EXACTLY from Sora in BotW (D:/SoraBotW/src/sw-a41/runtime/sora.c). Included by
// sora_totk.c after sora_totk_move.h (it uses the combo's pad + block chain, swing_ok / verb_hurt, HU, g_fm_mots).
//
// What LoK does (sw-a41 sora.c, the lines named here):
//   kbtoggle (:246-254, the press :9638-9647, the pad :2476, keys :6716 + :8331-8334): user "a toggle to have sora's
//     keyblade appear and disappear ... the left stick button". L3 (Switch LSTICK, button bit 4) flips g_kb_drawn. Drawn,
//     out of battle: the FIELD stance with the Keyblade = KH2's variant 3 (field + weapon: walk 7, run 11; idle has none,
//     so the field idle 2 with the Keyblade shown); put away = the field no-weapon variant 2, Keyblade hidden (kbfield).
//     The press swaps the playing idle / walk / run variant at once, the cycle's phase kept. While Sora drives (not in a
//     menu, not in Link's own states) L3 never reaches BotW (it was BotW's crouch under him). Only while kbfield is on
//     (KB_L3_MINE = kbtoggle && kbfield). No sound (LoK: "No sound: no KH2 draw sound is in the extracted tables").
//     g_kb_drawn is not saved (a new start = put away). Default ON (s288: the user played it).
//   kbf_set (:258-270): the Keyblade hidden while the drawn motion is a field no-weapon variant (slot & 3 == 2), out of
//     battle, with no special or the roll, and not drawn by L3 (:10052); one log line per change.
//   kbdrawfx (:7438-7449, kbdfx_tick :7554-7575): KH2's own Keyblade appear flash (fx.bin "keyblade_appear" = W_EX010
//     element 0) whenever the Keyblade's visibility flips while Sora drives (kbfield / kbtoggle / the battle stance):
//     shown = draw, hidden = sheathe. At the Keyblade's grip of the pose playing (kbdfxbone -3), then moved with it while
//     it lives (90 updates at most). Not in Link's own states (the puppet resets the edge: no flash on the way back), not
//     for guests / forms. Default 1 (user: flash on sheathe too); 2 = draw only, 0 = off.
//
// Tears (this file): the same rules on TotK's pad tap (runtime/sora_input.h: L3 = HidNpadButton bit 4, the same bit).
//   "Sora drives" = the combo's free-play block runs (Sora drawn, no event / load, KH2's menu closed) and Y is Sora's
//   (sora_totk_combo.h combo_tick "mine": a swing plays, or Link's verb lets him swing, or Link's hurt verbs). Link busy
//   with his own things (riding, abilities, bow, swim, climb, glide: verb_busy / verb_phase) = Link's states: L3 is
//   TotK's there, as LoK's g_link_owns. The block follows the RULE of sora_input.h (blocked for as long as Sora could use
//   it, never as a reaction to a press): kbtog_block_extra in the combo's block chain. A press counts only when the reads
//   that saw it ran under an L3 block (the last update's), else TotK got it too (no double use).
//   kbfield: Tears' kbfield is always on (sora_totk.c mot_st / the weapon line; no TOTK_SORA_KB_FIELD key), so KB_L3_MINE =
//   the kbtoggle key. (s321 bstance) LoK's battle stance is sora_totk_bstance.h: kbtog_weapon_hidden never hides it while on.
//   The flash: Tears' exe has no sora_fx_orient and no sora_draw_grip_world (runtime/sora_fx_win.c: "left out for now"),
//   so this is LoK's path for an exe without them: kbdfx_blade_mid's bones branch (the grip bone of the pose playing,
//   sora_draw_slot_pose) and the flash turned with his facing only (LoK logs "NEEDS EXE RELINK" there; here once:
//   "turn: facing only"). (s324 t013c) TOTK_SORA_KBDFX_ORIENT=0|1 (default KBDFX_ORIENT_DEFAULT 1 since s328, was 0, LoK g_kbdfx_orient = 1;
//   OFF until its live check): 1 = LoK's turn along the drawn blade (kbdfx_from_grip, sora.c:7121-7146): the grip bone's
//   +Y axis as drawn (here from the same pose the flash's place comes from, sora_draw_slot_pose, turned by the draw's
//   face = LoK's sora_draw_grip_world column 1), the element's model +x along it, handed to the exe's sora_fx_orient
//   (runtime/sora_fx_win.c, s324 t013c port) at the spawn and at every move; an exe without sora_fx_orient = facing only.
//   0 = exactly the flash before (no sora_fx_orient call). LoK's live tuning knobs (kbdfxbone / fwd / up / side / orient / dir / len) stay at their
//   defaults (-3, 0, 0, 0, 1, 1, 100): no live file in Tears.
//
// Settings (sora_totk_cfg: env, else totk.ini without "TOTK_"; LoK's live keys as env read at start):
//   TOTK_SORA_KB_TOGGLE=0|1 (default KBTOG_DEFAULT 1 = LoK SAVAGEWIND_SORA_KB_TOGGLE; 0 = L3 is TotK's, no toggle),
//   TOTK_SORA_KB_DRAWFX=0|1|2 (default KBDRAWFX_DEFAULT 1 = LoK SAVAGEWIND_SORA_KB_DRAWFX; 0 = no flash; it flashes on
//     every flip of the field rule, with or without the toggle, as LoK). Both 0 = the driver before this file (same draw
//     calls; only the new "kbfield:" log lines), TOTK_SORA_KBTOG_TEST=<world s>[,<world s>...] (TEST AID, never for
//     players: an L3 press through sora_totk_test_press at each of those world seconds, max 8; default off).
// Logs (LoK's words): "kbtoggle on: L3 draws / puts away the Keyblade", "kbtoggle: L3 -> Keyblade drawn (field stance +
//   Keyblade) (motion m slot s)", "kbfield: Keyblade hidden (field motion)" / "shown", "kbdrawfx: draw|sheathe flash ...".
//
// Host test: tools/sora/driver/kbtog_test.c (SORA_KBTOG_HOST: the pure part only, no game calls).
#pragma once
#include <math.h>
#include <stdbool.h>
#include <stdint.h>

#ifndef KBTOG_DEFAULT
#define KBTOG_DEFAULT 1     // (LoK sora.c:253 g_kbtoggle = 1, s288: the user played it)
#endif
#ifndef KBDRAWFX_DEFAULT
#define KBDRAWFX_DEFAULT 1  // (LoK sora.c:257 g_kbdrawfx = 1, s288: the user played it)
#endif
#define PAD_L3 (1ull << 4)  // HidNpadButton L-stick click (runtime/sora_input.h), LoK BTN_L3 (Switch LSTICK)
#define KBDFX_LEFT 90       // (LoK g_kbdfx_left = 90: the flash follows the blade this many updates at most)
#ifndef KBDFX_ORIENT_DEFAULT
#define KBDFX_ORIENT_DEFAULT 1  // (s328: ON = LoK, the user verified it in his s327 play-test; s324 t013c had it OFF until its live check)
#endif

// ---- the pure rules (no game: kbtog_test.c)
typedef struct {
    bool drawn;          // LoK g_kb_drawn: L3 drew the Keyblade (the field stance + Keyblade)
    bool blocked;        // L3 was in this update's block (Sora's): the reads up to the next update run under it
    bool press_mine;     // the reads latched this update ran under an L3 block (last update's): a press there is Sora's
    unsigned toggles, totk_presses;
} KbTog;

// LoK sora.c:657 mot_st: the variant order for idle / walk / run, out of battle (kbfield on)
static const int *kbg_var(bool drawn) {
    static const int nowpn[] = {2, 3, 0, 1}, wpn[] = {3, 2, 0, 1};
    return drawn ? wpn : nowpn;
}
// one update, BEFORE combo_tick's block (kbtog_pre): mine = L3 is Sora's for the reads until the next update
static void kbg_pre(KbTog *k, bool on, bool drives) {
    k->press_mine = k->blocked;
    k->blocked = on && drives;
}
// AFTER combo_tick's pad read (kbtog_post): pressed = this update's latched presses. Returns true = toggle now.
static bool kbg_press(KbTog *k, bool on, bool drives, uint64_t pressed) {
    if (!(pressed & PAD_L3) || !on) return false;
    if (!drives || !k->press_mine) return k->totk_presses++, false;   // (TotK saw it: Link's, never also Sora's)
    k->drawn = !k->drawn, k->toggles++;
    return true;
}
// a rest (event, load, menu, Sora not drawn): no L3 block; drawn is kept (LoK: only the key off puts it away)
static void kbg_rest(KbTog *k) { k->blocked = k->press_mine = false; }
// LoK sora.c:10052 kb_hid with kbfield on and no battle stance: hidden while the field no-weapon variant (slot & 3 == 2)
// plays, unless a reaction plays (LoK: special other than the roll; Tears: HU.on, its reactions have only variant 2)
// or L3 drew it
static bool kbg_hidden(int slot, bool have_mot, bool reaction, bool drawn) {
    return have_mot && (slot & 3) == 2 && !reaction && !drawn;
}
// (s324 t013c) LoK kbdfx_from_grip's turn (sora.c:7121-7146, kbdfxdir 1, kbdfxlen 100): row1 = the grip bone's +Y row
// of the pose (model space, the bake's rows), dface = the draw's face (it turns the body), face = the flash's yaw (S.face,
// fx_move's). The world axis w = RotY(dface) row1 (= LoK's grip column 1), back into the flash's model space (its yaw
// undone), = model +x; y = world up made square to it (his forward when the blade is near vertical); z = x cross y.
// rot = 3 rows (column 0 = x, 1 = y, 2 = z), sora_fx_orient's. false = no turn (a zero axis).
static bool kbg_orient_rot(const float row1[3], float dface, float face, float rot[9]) {
    float ds = sinf(dface), dc = cosf(dface);
    float w[3] = {dc * row1[0] + ds * row1[2], row1[1], -ds * row1[0] + dc * row1[2]};
    float l = sqrtf(w[0] * w[0] + w[1] * w[1] + w[2] * w[2]);
    if (l < 1e-4f) return false;
    float sn = sinf(face), c = cosf(face);
    float x[3] = {(c * w[0] - sn * w[2]) / l, w[1] / l, (sn * w[0] + c * w[2]) / l};  // (world -> model: the fx's own yaw undone)
    float ref[3] = {0, 1, 0};
    if (fabsf(x[1]) > 0.9f) ref[1] = 0, ref[2] = 1;
    float dt = ref[0] * x[0] + ref[1] * x[1] + ref[2] * x[2], y[3] = {ref[0] - dt * x[0], ref[1] - dt * x[1], ref[2] - dt * x[2]};
    float yl = sqrtf(y[0] * y[0] + y[1] * y[1] + y[2] * y[2]);
    if (yl < 1e-4f) return false;
    y[0] /= yl, y[1] /= yl, y[2] /= yl;
    float z[3] = {x[1] * y[2] - x[2] * y[1], x[2] * y[0] - x[0] * y[2], x[0] * y[1] - x[1] * y[0]};
    for (int r = 0; r < 3; r++) rot[r * 3 + 0] = x[r], rot[r * 3 + 1] = y[r], rot[r * 3 + 2] = z[r];
    return true;
}
// LoK kbdfx_tick's edge: *last = the last hidden state while Sora drove (-1 = none: Link's states reset it).
// Returns 0 = no flash, 1 = draw flash, 2 = sheathe flash.
static int kbg_flash_edge(int *last, bool hidden, bool drives, int mode) {
    if (!drives) { *last = -1; return 0; }
    int f = *last >= 0 && (int)hidden != *last && (mode == 1 || (mode == 2 && !hidden)) ? (hidden ? 2 : 1) : 0;
    *last = hidden;
    return f;
}

#ifndef SORA_KBTOG_HOST
// =====================================================================================================================
// The game glue (sora_totk.c: kbtog_init in the init list after move_init, kbtog_pre / _post around combo_tick in the
// free-play block, kbtog_rest in the other branches, kbtog_weapon for the weapon line, kbtog_fx after mimic_tick)
static int g_kbt_on = KBTOG_DEFAULT, g_kbdrawfx = KBDRAWFX_DEFAULT;
static KbTog g_kbtg;
static uint64_t (*g_kbtg_prev_block)(void);
static int g_kbdfx_last = -1, g_kbdfx_h = -1, g_kbdfx_left;
static uint32_t g_kbdfx_serial;
static float g_kbdfx_pose[POSE_BUF_BONES * 12];
static struct {
    int (*alive)(int);
    void (*move)(int, const float *, float);
    uint32_t (*serial)(int);
    void (*test_press)(uint64_t, int);
    void (*orient)(int, const float *);   // (s324 t013c) the exe's sora_fx_orient (NULL = an older exe: facing only)
} KGX;
static int g_kbdfx_orient = KBDFX_ORIENT_DEFAULT;
static float g_kbdfx_rot[9];
static bool g_kbdfx_rot_ok;
static double g_kbtg_test[8];
static int g_kbtg_ntest;

static uint64_t kbtog_block_extra(void) {
    return (g_kbtg_prev_block ? g_kbtg_prev_block() : 0) | (g_kbtg.blocked ? PAD_L3 : 0);
}
static void kbtog_init(void) {
    const char *e;
    if ((e = sora_totk_cfg("TOTK_SORA_KB_TOGGLE")) && *e) g_kbt_on = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_KB_DRAWFX")) && *e) g_kbdrawfx = atoi(e) < 0 ? 0 : atoi(e) > 2 ? 2 : atoi(e);
    if ((e = sora_totk_cfg("TOTK_SORA_KBTOG_TEST")) && *e)
        for (const char *s = e; *s && g_kbtg_ntest < 8;) {
            char *end;
            double v = strtod(s, &end);
            if (end == s) break;
            g_kbtg_test[g_kbtg_ntest++] = v;
            s = *end == ',' ? end + 1 : end;
        }
    HMODULE exe = GetModuleHandleA(NULL);
    KGX.alive = (int (*)(int))(void *)GetProcAddress(exe, "sora_fx_alive");
    KGX.move = (void (*)(int, const float *, float))(void *)GetProcAddress(exe, "sora_fx_move");
    KGX.serial = (uint32_t (*)(int))(void *)GetProcAddress(exe, "sora_fx_serial");
    KGX.test_press = (void (*)(uint64_t, int))(void *)GetProcAddress(exe, "sora_totk_test_press");
    KGX.orient = (void (*)(int, const float *))(void *)GetProcAddress(exe, "sora_fx_orient");
    if ((e = sora_totk_cfg("TOTK_SORA_KBDFX_ORIENT")) && *e) g_kbdfx_orient = *e != '0';
    if (g_kbdrawfx)
        LOG("kbdrawfx turn %d (TOTK_SORA_KBDFX_ORIENT): %s", g_kbdfx_orient, !g_kbdfx_orient ? "his facing only (as before)"
            : KGX.orient ? "along the drawn blade (grip +Y, Legend of Kairi's kbdfx_from_grip)"
                         : "this exe has no sora_fx_orient (NEEDS EXE RELINK): his facing only");
    if (g_kbt_on && !g_combo_on) LOG("kbtoggle on but the combo is off: L3 stays TotK's (the block runs in the combo)");
    else if (g_kbt_on) LOG("kbtoggle on: L3 draws / puts away the Keyblade (L3 never reaches TotK while Sora drives)");
    else LOG("kbtoggle off: L3 is TotK's (TOTK_SORA_KB_TOGGLE=1 = LoK's Keyblade toggle)");
    LOG("kbdrawfx %d (%s)%s", g_kbdrawfx, g_kbdrawfx == 1 ? "KH2's appear flash on a draw + sheathe" : g_kbdrawfx == 2 ? "draw only" : "off",
        g_kbdrawfx && (!KGX.alive || !KGX.move) ? ": this exe has no sora_fx_alive / sora_fx_move, the flash stays where it starts" : "");
    if (g_kbtg_ntest)
        LOG("kbtoggle TEST AID: %d L3 press(es) from world %.1f s%s", g_kbtg_ntest, g_kbtg_test[0],
            KGX.test_press ? "" : " (this exe has no sora_totk_test_press: none)");
    if (g_kbt_on && g_combo_on) g_kbtg_prev_block = g_combo_block_extra, g_combo_block_extra = kbtog_block_extra;
}
// free play, before combo_tick (its block): L3 is Sora's while he drives (combo_tick's Y "mine" rule)
static void kbtog_pre(int verb) {
    if (!g_kbt_on || !g_combo_on) return;
    kbg_pre(&g_kbtg, true, A.special || swing_ok(verb) || verb_hurt(verb));
}
// free play, after combo_tick (its pad_tick latched this update's presses): the toggle (LoK sora.c:9638-9647)
static void kbtog_post(int verb) {
    if (g_kbtg_ntest && KGX.test_press) {   // (TEST AID: one press at each listed world second; with the key off too = the control)
        double t = sora_totk_world_s();
        for (int i = 0; i < g_kbtg_ntest; i++)
            if (g_kbtg_test[i] >= 0 && t >= g_kbtg_test[i]) {
                g_kbtg_test[i] = -1, KGX.test_press(PAD_L3, 4);
                LOG("kbtoggle TEST AID: L3 pressed at world %.2f s (verb %d %s)", t, verb, verb_name(verb));
                break;
            }
        if (!g_kbt_on && g_pad_ok && (g_pad.pressed & PAD_L3)) LOG("kbtoggle off: L3 press is TotK's (verb %d %s)", verb, verb_name(verb));
    }
    if (!g_kbt_on || !g_combo_on || !g_pad_ok) return;
    bool drives = A.special || swing_ok(verb) || verb_hurt(verb);
    if (!kbg_press(&g_kbtg, true, drives, g_pad.pressed)) {
        if (g_pad.pressed & PAD_L3)
            LOG("kbtoggle: L3 press was TotK's (%s; verb %d %s) [TotK presses %u]", drives ? "pressed before the block" : "Link's own state",
                verb, verb_name(verb), g_kbtg.totk_presses);
        return;
    }
    const Mot *nm = S.mot && S.motion >= MOT_IDLE && S.motion <= MOT_RUN ? mot_st(S.motion) : NULL;
    if (nm && nm != S.mot && S.mot->frames > 0 && nm->frames > 0) {   // (the field variant swaps now, the cycle's phase kept)
        float ph = S.clock / (float)S.mot->frames;
        S.mot = nm, S.clock = (ph < 0 ? 0 : ph > 1 ? 1 : ph) * (float)nm->frames;
    }
    LOG("kbtoggle: L3 -> Keyblade %s (motion %d slot %d) verb %d %s, world %.2f s [toggles %u]",
        g_kbtg.drawn ? "drawn (field stance + Keyblade)" : "put away (field stance)", S.motion, S.mot ? S.mot->slot : -1, verb,
        verb_name(verb), sora_totk_world_s(), g_kbtg.toggles);
}
static void kbtog_rest(void) { kbg_rest(&g_kbtg); }
static bool kbtog_drawn(void) { return g_kbt_on && g_kbtg.drawn; }   // (sora_totk.c mot_st)
// the weapon line (LoK kbf_set): hidden by the field rule; one log line per change
static bool kbtog_weapon_hidden(void) {
    static int last = -1;
    bool hid = !bstance_on() && kbg_hidden(S.mot ? S.mot->slot : 0, S.mot != NULL, HU.on, g_kbt_on && g_kbtg.drawn);   // (s321 bstance: LoK kb_hid !g_bs_on)
    if (last != (int)hid && (last >= 0 || hid)) LOG("kbfield: Keyblade %s", hid ? "hidden (field motion)" : "shown");
    last = hid;
    return hid;
}
// LoK kbdfx_blade_mid, the bones branch with kbdfxbone -3 (the grip bone 228 = the first Keyblade bone) and no knobs;
// model -> world as the form fx (sora_totk_form.h fm_fx_bone_world). Not for forms (LoK: g_fmots_on)
static bool kbdfx_grip(const float feet[3], float out[3], float *h_cm) {
    int nb = sora_draw_bone_count();
    if (!S.mot || g_fm_mots || nb <= SORA_RAG_SORA_BONES || nb > POSE_BUF_BONES || !sora_draw_slot_pose(S.mot->slot, S.clock, g_kbdfx_pose)) return false;
    const float *q = g_kbdfx_pose + SORA_RAG_SORA_BONES * 12 + 9;
    float face = S.face + rootyaw_at(S.clock), s = sinf(face), c = cosf(face);   // (s323 wall: LoK kbdfx_blade_mid's rootyaw)
    // (s324 t013c) LoK kbdfx_from_grip's turn, from the same grip bone (row 1 = its +Y); key off = not computed
    g_kbdfx_rot_ok = g_kbdfx_orient && KGX.orient && kbg_orient_rot(g_kbdfx_pose + SORA_RAG_SORA_BONES * 12 + 3, face, S.face, g_kbdfx_rot);
    out[0] = feet[0] + (c * q[0] + s * q[2]) * KH_SCALE, out[1] = feet[1] + q[1] * KH_SCALE, out[2] = feet[2] + (-s * q[0] + c * q[2]) * KH_SCALE;
    if (h_cm) *h_cm = q[1];
    return true;
}
// LoK kbdfx_tick (after the weapon line; drives = Sora drove this update and his own motion was drawn, not Link's pose)
static void kbtog_fx(bool hidden, bool drives, const float feet[3]) {
    float m[3], h = 0;
    if (g_kbdfx_h >= 0) {
        if (g_kbdfx_left-- > 0 && KGX.alive && KGX.alive(g_kbdfx_h) && (!KGX.serial || KGX.serial(g_kbdfx_h) == g_kbdfx_serial)) {
            if (KGX.move && kbdfx_grip(feet, m, NULL)) {
                KGX.move(g_kbdfx_h, m, S.face);
                if (g_kbdfx_orient && KGX.orient) KGX.orient(g_kbdfx_h, g_kbdfx_rot_ok ? g_kbdfx_rot : NULL);   // (LoK kbdfx_orient)
            }
        } else g_kbdfx_h = -1;
    }
    int f = kbg_flash_edge(&g_kbdfx_last, hidden, drives, g_kbdrawfx);
    if (!f || !kbdfx_grip(feet, m, &h)) return;
    g_kbdfx_h = sora_fx_event("keyblade_appear", m, S.face, KH_SCALE), g_kbdfx_left = KBDFX_LEFT;
    g_kbdfx_serial = g_kbdfx_h >= 0 && KGX.serial ? KGX.serial(g_kbdfx_h) : 0;
    if (g_kbdfx_orient && KGX.orient && g_kbdfx_h >= 0) KGX.orient(g_kbdfx_h, g_kbdfx_rot_ok ? g_kbdfx_rot : NULL);   // (s324 t013c, LoK kbdfx_orient)
    if (g_kbdfx_orient)   // (s324 t013c) LoK's words for the turn
        LOG("kbdrawfx: %s flash (handle %d, slot %d, %.0f cm above his feet; anchor -3 the grip; turn %s: model +x %+.2f %+.2f %+.2f)%s",
            f == 1 ? "draw" : "sheathe", g_kbdfx_h, S.mot ? S.mot->slot : -1, h,
            !KGX.orient ? "facing only (this exe has no sora_fx_orient)" : !g_kbdfx_rot_ok ? "none (no blade)" : "along the drawn blade (grip -Y)",
            g_kbdfx_rot[0], g_kbdfx_rot[3], g_kbdfx_rot[6], g_kbdfx_h < 0 ? " (fx.bin without keyblade_appear?)" : "");
    else
        LOG("kbdrawfx: %s flash (handle %d, slot %d, %.0f cm above his feet; anchor -3 the grip; turn: facing only, this exe has no sora_fx_orient)%s",
            f == 1 ? "draw" : "sheathe", g_kbdfx_h, S.mot ? S.mot->slot : -1, h, g_kbdfx_h < 0 ? " (fx.bin without keyblade_appear?)" : "");
}
#endif  // SORA_KBTOG_HOST
