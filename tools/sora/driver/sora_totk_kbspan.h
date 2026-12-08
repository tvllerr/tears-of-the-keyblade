// Sora in TotK (Tears of the Keyblade), s323 wall (gap audit row J3): the Keyblade's OWN ribbon length (kbspan) and the
// finishers' root yaw (rootyaw). Ported from Legend of Kairi (D:/SoraBotW/src/sw-a41, same rules and names):
//   runtime/sora_kbspan.h  kbspan_seg: each KH2 Keyblade's swing ribbon reaches ITS OWN tip. The blade bakes end the segment
//                          at the bake Keyblade's farthest vertex: the main hand = the Kingdom Key, 77.96 cm in every frame of
//                          sora_hits.bin + forms/*_hits_r.bin / limit_hits.bin; the LEFT hand of Valor / Master / Final = Star
//                          Seeker, 103.64 cm in every frame of forms/{valor,master,final}_hits_l*.bin (MEASURED s323 on the
//                          files Tears loads, sb/s323/wall/seglen.py; LoK KBSPAN_BAKED_CM 78 / KBSPAN_BAKED_L_CM 103.64).
//                          The ribbon's FAR end moves along the baked grip -> tip to tip_cm / the hand's baked length; the near
//                          end stays. Only the ribbon: the hits, the weapon reach, the beam, the sparks and the shed keep the
//                          baked segment. Factor 1 (today's ribbon) for: key off, our own Keyblades (no KH2 tip), an id without
//                          a row, Mickey, TOTK_SORA_KBFX=0 (LoK g_kbfx), a TotK weapon in the main hand (LoK g_wpn_cur.def).
//                          The tip (cm) = the model's tip marker, the bake's "tip" (tools/sora/kh2bake/kb_bake.py since s323,
//                          LoK tools/kbspan_gen.py: obj/W_EX010_<set>.mdlx collision row type 15 on bone 2): NOTHING of KH2 is
//                          compiled in (LoK compiles KBSPAN_TAB). An older bake has no "tip" = factor 1 for every Keyblade.
//   runtime/sora.c :735    g_rootyaw / mot_root_yaw / rootyaw_at: KH2's root curve also TURNS the body (the ground finishers
//                          A303 slot 616 / A304 slot 620 spin it a full -360 degrees: sora_motion.bin root[3], flags & 6).
//                          The draw and the blade take S.face + this (S.face itself is not changed): Sora's pose, the hit
//                          sweep, the ribbon (base Sora + the forms), the shed bits, the Keyblade draw flash.
// Tears' ribbon: base Sora's goes through the exe's sora_fx_swing (the exe computes the blade from the same bake). With a
// factor != 1 kbspan_swing feeds it the stretched segment through sora_fx_swing_blades (one blade, the exe's own window
// test sora_fx_trail_open) instead; factor 1 = the old call exactly. The forms' ribbon (sora_totk_ribbon.h ribbon_swing)
// stretches each blade through kbspan_seg.
// Keys (start-time env, read at the driver's init; a hot reload reads them again; LoK's live keys, LoK's defaults ON):
//   TOTK_SORA_KBSPAN=0|1   each KH2 Keyblade's ribbon reaches its own tip (default KBSPAN_DEFAULT; LoK "set kbspan", 1)
//   TOTK_SORA_ROOTYAW=0|1  the finishers' body + blade turn by KH2's root yaw curve (default ROOTYAW_DEFAULT; LoK "set rootyaw", 1)
// Log: "[kbspan]" one line at init per key; LoK's first-use line per Keyblade ("ribbon reaches its own tip").
// Included by sora_totk.c after sora_totk_kbfx.h (kf_refresh / kf_item / KF) and sora_totk_kb.h (kbt_tip_cm).
#pragma once

#ifndef KBSPAN_DEFAULT
#define KBSPAN_DEFAULT 1   // (s323 wall: ON after its live PASS (Oblivion 103 cm x1.321); LoK s249 default ON, user verified there)
#endif
#ifndef ROOTYAW_DEFAULT
#define ROOTYAW_DEFAULT 1   // (s323 wall: ON after its live PASS (A304 slot 620 turned); LoK s250 default ON, user verified the finisher spin there)
#endif
#define KBSPAN_BAKED_CM 78.0f      // LoK KBSPAN_BAKED_CM: the main hand's baked segment (measured s323: 77.96 cm; LoK takes the
                                   // Kingdom Key's own tip marker 78, so the Kingdom Key = factor 1 = the s319 call exactly)
#define KBSPAN_BAKED_L_CM 103.64f  // the left hand's baked segment (Star Seeker bake), measured s323 (LoK 103.64)

typedef void (*KsSwingFn)(int, float, float, float, int, const float *, const int *);
typedef int (*KsOpenFn)(int, float);
static struct {
    int kbspan, rootyaw;
    KsSwingFn swing;   // the exe's sora_fx_swing_blades (s321 polish); NULL = an older exe: base Sora keeps the baked ribbon
    KsOpenFn open;     // sora_fx_trail_open
    uint8_t used[KB_CAP];      // LoK g_kbspan_used: the first use of each row was logged
    unsigned fed, yawed;       // (log) updates whose ribbon kbspan stretched; draws turned by a root yaw
    int yaw_swing;             // (log) the swing whose first root-yaw frame was logged
} KS = {.kbspan = KBSPAN_DEFAULT, .rootyaw = ROOTYAW_DEFAULT, .yaw_swing = -1};

// ---- rootyaw (LoK sora.c :735; forward-declared in sora_totk.c before pose_draw)
static float mot_root_yaw(const Mot *m, float t) {   // linear between the baked frames (LoK, same)
    if (!m || !m->root || !m->frames || (m->flags & 6) != 6) return 0;
    if (t < 0) t = 0;
    if (t > m->frames) t = m->frames;
    int i = (int)t;
    if (i >= m->frames) i = m->frames - 1;
    return m->root[i * 4 + 3] + (m->root[(i + 1) * 4 + 3] - m->root[i * 4 + 3]) * (t - (float)i);
}
// LoK: g_rootyaw && S.special && S.mot (Tears' S.special = A.special)
static float rootyaw_at(float t) {
    if (!KS.rootyaw || !A.special || !S.mot) return 0;
    float y = mot_root_yaw(S.mot, t);
    if (y != 0 && KS.yaw_swing != A.swing) {   // (log: the first turned frame of each swing that has a yaw curve)
        KS.yaw_swing = A.swing;
        LOG("[kbspan] rootyaw: motion %d slot %d turns the body + blade by KH2's root yaw (%.2f rad at clock %.1f; swing %d)", S.motion,
            S.mot->slot, y, t, A.swing);
    }
    if (y != 0) KS.yawed++;
    return y;
}

// ---- kbspan (LoK sora_kbspan.h)
static float kbspan_baked(int blade) { return blade == 1 ? KBSPAN_BAKED_L_CM : KBSPAN_BAKED_CM; }
// the far-end factor of blade `blade` (0 main, 1 = Valor's left / Master's / Final's 2nd); 1 = today's ribbon
static float kbspan_factor(int blade, int *id_out, int *tip_out) {
    if (id_out) *id_out = -1;
    if (tip_out) *tip_out = 0;
    if (!KS.kbspan || blade < 0 || blade > 1) return 1.0f;
    kf_refresh();
    if (!KF.on || KF.mickey || (blade == 0 && KF.botw)) return 1.0f;   // (LoK: !g_kbfx || IN_MICKEY || botw)
    int id = kf_item(blade), tip = kbt_tip_cm(id);
    if (id_out) *id_out = id;
    if (tip_out) *tip_out = tip;
    return tip > 0 ? (float)tip / kbspan_baked(blade) : 1.0f;
}
// LoK kbspan_seg, in place: seg = the baked world segment (grip xyz, tip xyz) -> grip unchanged, tip = grip + (tip - grip) x
// factor. Returns the factor used.
static float kbspan_seg(int blade, float seg[6]) {
    int id, tip;
    float f = kbspan_factor(blade, &id, &tip);
    if (f == 1.0f) return f;
    for (int k = 0; k < 3; k++) seg[3 + k] = seg[k] + (seg[3 + k] - seg[k]) * f;
    int r = -1;
    for (int i = 0; i < g_kb_n && i < KB_CAP; i++)
        if (KB_TAB[i].id == id) { r = i; break; }
    if (r >= 0 && !KS.used[r]) {
        KS.used[r] = 1;
        LOG("[kbspan] %s (0x%x, blade %d) ribbon reaches its own tip: %d cm (x%.3f of the baked %.2f cm)", kb_name(id), id, blade, tip, f,
            kbspan_baked(blade));
    }
    return f;
}
// base Sora's ribbon (sora_totk.c, in place of the s319 sora_fx_swing call when ribbon_swing did not take it): the stretched
// segment through sora_fx_swing_blades. false = not handled (factor 1, key off, old exe, Anti, no blade bake): the caller
// makes the s319 call unchanged.
static bool kbspan_swing(const float feet[3]) {
    if (!KS.kbspan || !KS.swing || !KS.open || !A.special || !S.mot || fm_in_anti()) return false;
    const HitSlot *h = hit_slot(S.mot->slot);
    if (!h || !h->nseg || kbspan_factor(0, NULL, NULL) == 1.0f) return false;
    float seg[6];
    blade_world(h, S.clock, feet, S.face + rootyaw_at(S.clock), KH_SCALE, seg);
    kbspan_seg(0, seg);
    int on = KS.open(S.mot->slot, S.clock) > 0;
    KS.swing(S.mot->slot, S.clock, S.face + rootyaw_at(S.clock), KH_SCALE, 1, seg, &on);
    KS.fed++;
    return true;
}

static int ks_env(const char *k, int def) {
    const char *e = getenv(k);
    return e && *e ? *e != '0' : def;
}
static void kbspan_init(void) {
    KS.kbspan = ks_env("TOTK_SORA_KBSPAN", KBSPAN_DEFAULT), KS.rootyaw = ks_env("TOTK_SORA_ROOTYAW", ROOTYAW_DEFAULT);
    memset(KS.used, 0, sizeof KS.used), KS.fed = KS.yawed = 0, KS.yaw_swing = -1;
    HMODULE exe = GetModuleHandleA(NULL);
    KS.swing = (KsSwingFn)(void *)GetProcAddress(exe, "sora_fx_swing_blades");
    KS.open = (KsOpenFn)(void *)GetProcAddress(exe, "sora_fx_trail_open");
    int nt = 0;
    for (int i = 0; i < g_kb_n && i < KB_CAP; i++) nt += kbt_tip_cm(KB_TAB[i].id) > 0;
    LOG("[kbspan] kbspan %d: %s; rootyaw %d: %s", KS.kbspan,
        !KS.kbspan ? "every ribbon ends at the baked blade (78 cm; left hand 103.64), TOTK_SORA_KBSPAN=0"
        : !nt ? "ON but the Keyblade bake has no \"tip\" (an older kh2_keyblades.json: re-bake): every ribbon as baked"
        : !KS.swing || !KS.open ? "ON for the forms; base Sora as baked (this totk.exe has no sora_fx_swing_blades: NEEDS EXE RELINK)"
        : "each KH2 Keyblade's swing ribbon reaches its own tip (KH2's tip marker, the bake's \"tip\")",
        KS.rootyaw, KS.rootyaw ? "the body + blade turn by KH2's root yaw curve (finishers spin)" : "root yaw not drawn (TOTK_SORA_ROOTYAW=0)");
    if (KS.kbspan && nt) LOG("[kbspan] %d of %d Keyblade rows have a tip marker", nt, g_kb_n);
}
