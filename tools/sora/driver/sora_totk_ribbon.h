// Sora in TotK (Tears of the Keyblade), s321 polish: the Drive Forms' own swing ribbons. Ported from Legend of Kairi
// (D:/SoraBotW/src/sw-a41 runtime, same rules and names):
//   sora.c blade_hits / blade_hits_one: in a swing (SP_ATTACK) or a Limit step (SP_LIMIT) each blade of the FORM's own hit
//     bake (hit_slot_form: Valor r / l, Limit one, Master r / l, Final r / l; Wisdom none = no ribbon at all) gives the
//     ribbon's grip / tip (blade_world); the 2nd blade only in a swing (IN_VALOR || IN_MASTER || IN_FINAL, SP_ATTACK);
//     kbfx_trail(blade, ...) = sora_fx_trail_ex(blade, ...).
//   sora_ffx.h ffx_trail_win_form: the ribbon is drawn inside KH2's weapon_trail window of the slot; Final (ffx 1) and
//     Limit (lafx 1) use their OWN rows at slot + 10000 x (form + 1) when fx.bin has the s93 rows ("final_fx_20", LoK
//     ffx_pack); Valor / Master use the raw slot (base Sora's rows of that number, exactly as LoK: fx.bin also carries
//     Valor's 10000+ and Master's 40000+ rows, which LoK never reads).
//   sora_ffx.h ffx_air_trail (fairfx 1): in Final with no special playing (jump / fall / land / glide), a motion whose slot
//     has a blade bake = both ribbons with Final's own windows; only with Final's own rows (ffx 1 + the s93 rows).
// (s323 wall) kbspan (the Keyblade's own length) + the finisher's root yaw: sora_totk_kbspan.h (kbspan_seg / rootyaw_at).
// Each Keyblade's own look and the shed: sora_totk_kbribbon.h / sora_totk_kbfx.h.
// The exe draws: runtime/sora_fx_win.c sora_fx_swing_blades / sora_fx_trail_open / sora_fx_find (s321 polish exports,
// found by GetProcAddress: an older exe = sora_fx_swing as before, one log line). Base Sora (no form) = sora_fx_swing,
// exactly the s319 call.
// Keys (start-time env, read at the driver's init; a hot reload reads them again):
//   TOTK_SORA_FMRIBBON=0|1   the forms' own ribbons (default RB_DEFAULT = 1, lab-verified s321 polish; 0 = the s319 call in every form: base Sora's
//                            bake + windows of the form's raw slot)
//   TOTK_SORA_FFX=0          Final: base Sora's windows of the raw slot (LoK "set ffx 0"; also no air ribbons)
//   TOTK_SORA_LAFX=0         Limit: base Sora's windows of the raw slot (LoK "set lafx 0")
//   TOTK_SORA_FAIRFX=0       Final: no ribbons on jump / fall / glide (LoK "set fairfx 0")
//   TOTK_SORA_RIBBON_LOG=1   one line per (form, slot, window open / closed) change (capped)
// Included by sora_totk.c after sora_totk_form.h (FM, fm_hit_blades) and sora_totk_hits.h (blade_world).
#pragma once
static float kbspan_seg(int blade, float seg[6]);   // (s323 wall, sora_totk_kbspan.h: LoK kbspan_seg; key off = unchanged)

#ifndef RB_DEFAULT
#define RB_DEFAULT 1
#endif

typedef void (*RbSwingFn)(int, float, float, float, int, const float *, const int *);
typedef int (*RbOpenFn)(int, float);
typedef int (*RbFindFn)(const char *);
static struct {
    bool on, ffx, lafx, fairfx, log, said_pack, said_air;
    int pack;                       // fx.bin has the s93 form rows (final_fx_20): 1 / 0 / -1 not asked yet (LoK g_ffx_pack)
    RbSwingFn swing;
    RbOpenFn open;
    RbFindFn find;
    int last_form, last_slot, last_open, logs;   // (log)
    unsigned fed, air;              // (log) updates fed by the form's blades; of them Final's air ribbons
} RB = {.on = RB_DEFAULT, .ffx = true, .lafx = true, .fairfx = true, .pack = -1, .last_form = -2, .last_slot = -1, .last_open = -1};

static bool rb_env(const char *k, bool def) {
    const char *e = getenv(k);
    return e && *e ? *e != '0' : def;
}
static void ribbon_init(void) {
    RB.on = rb_env("TOTK_SORA_FMRIBBON", RB_DEFAULT);
    RB.ffx = rb_env("TOTK_SORA_FFX", true), RB.lafx = rb_env("TOTK_SORA_LAFX", true), RB.fairfx = rb_env("TOTK_SORA_FAIRFX", true);
    RB.log = rb_env("TOTK_SORA_RIBBON_LOG", false);
    HMODULE exe = GetModuleHandleA(NULL);
    RB.swing = (RbSwingFn)(void *)GetProcAddress(exe, "sora_fx_swing_blades");
    RB.open = (RbOpenFn)(void *)GetProcAddress(exe, "sora_fx_trail_open");
    RB.find = (RbFindFn)(void *)GetProcAddress(exe, "sora_fx_find");
    if (!RB.on) { LOG("[ribbon] Drive Form ribbons: off (TOTK_SORA_FMRIBBON=0): every form draws base Sora's ribbon of its raw slot, as s319"); return; }
    if (!RB.swing || !RB.open || !RB.find) {
        LOG("[ribbon] Drive Form ribbons: this totk.exe has no sora_fx_swing_blades (NEEDS EXE RELINK): base Sora's ribbon as before");
        RB.on = false;
        return;
    }
    LOG("[ribbon] Drive Form ribbons ON (LoK blade_hits_one + sora_ffx.h): each form's own blades; windows: Final %s, Limit %s, "
        "Valor / Master the raw slot (as LoK); Final air ribbons %s; Wisdom none", RB.ffx ? "own rows" : "raw slot (TOTK_SORA_FFX=0)",
        RB.lafx ? "own rows" : "raw slot (TOTK_SORA_LAFX=0)", RB.fairfx && RB.ffx ? "on" : "off");
}

// LoK ffx_pack: fx.bin's s93 rows (asked once fx.bin is ready)
static bool rb_pack(void) {
    if (RB.pack < 0) {
        int id = RB.find("final_fx_20");
        if (id < 0 && RB.open(0, 0) < 0) return false;   // (no fx.bin yet: ask again later)
        RB.pack = id >= 0;
        if (!RB.pack && !RB.said_pack)
            RB.said_pack = true, LOG("[ribbon] fx.bin has no s93 form rows (final_fx_20): Final / Limit ribbons use the raw slot's windows, no air ribbons");
    }
    return RB.pack > 0;
}
// LoK ffx_trail_win_form (Mickey / Roxas: not in Tears)
static bool rb_window(int form, int slot, float clock) {
    if (((form == FORM_FINAL && RB.ffx) || (form == FORM_LIMIT && RB.lafx)) && rb_pack()) slot += 10000 * (form + 1);
    return RB.open(slot, clock) > 0;
}

// One call per update in place of sora_fx_swing (sora_totk.c, after the pose). Returns false = not handled (base Sora,
// key off, old exe): the caller then makes the s319 sora_fx_swing call unchanged.
static bool ribbon_swing(const float feet[3]) {
    // (Anti: no ribbon, LoK; the caller's s321 anti call passes -1 there)
    if (!RB.on || FM.st != FM_FORM || !g_fm_mots || FM.form < 0 || FM.form >= FM_NB || FM.form == FORM_ANTI) return false;
    int f = FM.form;
    int slot = A.special && S.mot ? S.mot->slot : -1;   // (as the s319 call: the swing counter / sparks' slot)
    float seg[12] = {0};
    int on[2] = {0, 0}, nb = 0;   // (ribbon r = blade r; a blade without a hit slot gets no sample, the other still does)
    bool air = false;
    const HitSlot *hs[2] = {NULL, NULL};
    if (S.mot && (A.special == SP_ATTACK || A.special == SP_LIMIT)) {
        // LoK blade_hits: blade 0 (hit_slot_form; Wisdom none), the 2nd blade of Valor / Master / Final in a swing only
        // (= fm_hit_blades, the hits' own table)
        fm_hit_blades(S.mot->slot, hs);
    } else if (A.special == SP_NONE && f == FORM_FINAL && RB.fairfx && RB.ffx && S.mot && S.motion >= 0 && rb_pack()) {
        // LoK ffx_air_trail: Final's plain motions with a blade bake (jump / fall / land / glide), Final's own windows
        for (int b = 0; b < 2; b++)
            for (int i = 0; i < FM.nhits[f][b]; i++)
                if (FM.hits[f][b][i].slot == S.mot->slot) { hs[b] = &FM.hits[f][b][i], air = true; break; }
    }
    if (hs[0] || hs[1]) {
        bool w = rb_window(f, S.mot->slot, S.clock);
        for (int b = 0; b < 2; b++)
            if (hs[b] && hs[b]->nseg)
                blade_world(hs[b], S.clock, feet, S.face + rootyaw_at(S.clock), KH_SCALE, seg + b * 6), kbspan_seg(b, seg + b * 6), on[b] = w, nb = b + 1;   // (s323 wall: LoK rootyaw + kbspan)
    }
    if (!nb) air = false;
    RB.swing(slot, S.clock, S.face, KH_SCALE, nb, seg, on);
    if (nb) RB.fed++, RB.air += air;
    int open = nb ? (on[0] | on[1]) : -1, ms = S.mot ? S.mot->slot : -1;
    if (RB.log && (f != RB.last_form || ms != RB.last_slot || open != RB.last_open) && RB.logs < 400) {
        RB.logs++;
        if (nb || RB.last_open > 0)
            LOG("[ribbon] %s slot %d (window row %d) clock %.1f: %d blade(s), window %s%s", FM_FORMS[f].name, ms,
                ms >= 0 && ((f == FORM_FINAL && RB.ffx) || (f == FORM_LIMIT && RB.lafx)) && RB.pack > 0 ? ms + 10000 * (f + 1) : ms,
                S.clock, nb, open > 0 ? "OPEN" : "closed", air ? " (Final air ribbon, LoK fairfx)" : "");
    }
    RB.last_form = f, RB.last_slot = ms, RB.last_open = open;
    return true;
}
