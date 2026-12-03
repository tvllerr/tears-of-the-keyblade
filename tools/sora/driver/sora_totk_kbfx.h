// Sora in TotK (Tears of the Keyblade), s321 kbfx: the rest of each Keyblade's own effects. Ported from Legend of Kairi
// (D:/SoraBotW/src/sw-a41 runtime/sora_kbfx.h, same rules; Tears' names kf_* = LoK's):
//   kbfx_name     kf_name: a hit spark of the blade being drawn (LoK g_kbfx_blade) = "kb<set>_hit" / "_hit_finish" /
//                 "_hit_guard" when fx.bin has it, else the plain name (the Kingdom Key's W_EX010 el 1 / 2 / 3). Anti: plain.
//   kbse_id       kf_se_id: our four Keyblades' own hit sounds (LoK KBFX_TAB.se, KF_SE below: kbs1_hit / kbg1_hit /
//                 kbp1_hit / kbc1_hit); Calamity's Gaze only with kbsecg 1 (LoK s250: the normal KH2 hit by default).
//   kbhitse_id    kf_hitse_id: each KH2 Keyblade's OWN KH2 hit sounds, sfx.bin "kbh<set>_<atkp>" (marker "kbhitse_v1").
//   kbse_hit      kf_hit_sound: the blade hit's sound = one of those two, else sora_sfx_hit(atkp) (KH2's atkp hit).
//   kbsw_motion   kf_motion: each hand whooshes with its own Keyblade's KH2 bank (KBSW_ALT trigger slots, "kbsw<set>",
//                 marker "kbswingse_v1"); hand 0 a TotK weapon in Sora's hand (LoK g_wpn_cur.def) = the Kingdom Key's.
//                 (LoK's kh2steps step swap inside kbsw_motion is BotW's footsteps: Tears has none, = kbsw_motion0.)
//   kbwall_play   kf_wall_play: the wall clank of the blade that met a wall ("kbwl<set>", marker "kbwallse_v1", else
//                 "wall_hit"). PORTED BUT NOT CALLED: LoK plays it from sora.c repel_try, which Tears has not got yet
//                 (sora_totk_hits.h "Not here: repel_try").
//   kbfx_shed     kf_shed: petals / embers off the blade while its ribbon is drawn ("kb<set>_shed_<k>": only our sets p1
//                 Silent Princess / c1 Calamity's Gaze have them), per second of game time, capped (KBSHED_*).
//   KBFX_TAB / kbfx_item / kbfx_use: sora_totk_kbribbon.h's KR_TAB / kr_item / kr_use (same rows, same rules).
// Callers (the same places LoK calls these from): sora_totk_hits.h's blade hit (LoK blade_hits_one: spark + sound, blade 1
// = a window >= 32, Valor's left / Master's / Final's 2nd), the Guard's and the Aerial Dodge's block spark (LoK sora_guard.h
// guard_block / ad_block: kbfx_name("hit_guard")), the swing / Guard / Aerial Dodge frame triggers (LoK kbsw_motion for every
// S.mot), the shed (LoK blade_hits_one, after the ribbon: each blade of the swing / Limit step, base Sora's bake or the
// form's, with the ribbon's window). Through hook pointers (g_kbfx_*, sora_totk_combo.h): NULL = today's calls exactly.
// Mickey (s321 m1's sora_totk_mickey.h, merged): IN_MICKEY = MK.body (kbfx_mickey_body, sora_totk.c): his blade hits show
// his own sparks (LoK mk_kbfx_name: "mk_hit" / "mk_hit_finish" / "mk_hit_guard" with TOTK_SORA_MKFX on and fx.bin's mk_hit),
// no Keyblade hit sound / whoosh / wall clank / shed (LoK's IN_MICKEY gates). Not ported: "set kbown 0",
// "set kbfxflip", the Sealing Blade beam's spark fallback (sora_totk_kbbeam.h keeps sora_fx_hit: the pack has kbs1_beam_hit).
// Data: fx.bin (s89 kbfx + s216 / s247 own sets) and sfx.bin (s216 own hits, s247 kbhitse, s249 kbswingse / kbwallse) as LoK:
// the dev packs and the Tears bake pins (kh2bake/expect.json fx/fx.bin edce96d6..., sfx/sfx.bin 6f75c6c3...) carry every
// name (S321_HELPER_KBFX.md; no bake step).
// Keys (start-time env, read at the driver's init; a hot reload reads them again; LoK's live keys, LoK's defaults):
//   TOTK_SORA_KBFX=0|1        the sparks / sounds / shed of this file (default KF_DEFAULT; 0 = today's calls exactly: the
//                             Kingdom Key's sparks through sora_fx_hit, NO hit sound on a blade hit, every whoosh the slot's)
//   TOTK_SORA_KBSE=0          our Keyblades' hits play the normal KH2 hit (LoK "set kbse", default 1)
//   TOTK_SORA_KBSECG=1        Calamity's Gaze plays its own "kbc1_hit" (LoK "set kbsecg", default 0)
//   TOTK_SORA_KBHITSE=0       KH2 Keyblades play the Kingdom Key's hit sounds (LoK "set kbhitse", default 1)
//   TOTK_SORA_KBSWINGSE=0     every Keyblade whooshes as the Kingdom Key (LoK "set kbswingse", default 1)
//   TOTK_SORA_KBWALLSE=0      (no caller yet, see above) (LoK "set kbwallse", default 1)
//   TOTK_SORA_KBSHED=0        no petals / embers (LoK "set kbshed", default 1)
//   TOTK_SORA_KBSHEDRATE=<n>  bits per second per blade, 0..60 (LoK "set kbshedrate", default 16)
//   TOTK_SORA_KBSWLOG=1       one line per own whoosh / clank played (LoK "set kbswlog")
//   TOTK_SORA_KBFXID=<hex>    TEST AID (LoK "set kbfxid", shared with sora_totk_kbribbon.h): this item's set on both blades
//   TOTK_SORA_KBFX_LOG=<n>    the first n sparks / sounds logged one line each (default 24; 0 = none)
//   TOTK_SORA_KBFX_TEST_SPARKS=1  TEST AID (as the exe's TOTK_SORA_FX_TEST_SPARKS): each blade's own spark at its tip as each
//                             hit window of a swing opens, no enemy needed (pictures); no damage, no sound
// Log: "[kbfx]" one line per blade whenever its Keyblade changes (its spark / shed / sound sets), the LoK first-use lines.
// Included by sora_totk.c after sora_totk_kbribbon.h (KR_TAB, kr_*), sora_totk_ribbon.h (rb_window), sora_totk_form.h,
// sora_totk_gear.h (gr_wpn_active). KBFX_HOST = the pure part only (kbribbon_test.c, with LoK's stand-ins).
#pragma once

#ifndef KF_DEFAULT
#define KF_DEFAULT 1   // (s321 kbfx: LoK's g_kbfx 1; ON after helper kbfx's lab PASS)
#endif
#define KF_SHED_CAP 12          // LoK KBSHED_CAP: shed bits alive at most (all blades)
#define KF_SHED_FREE 8          // LoK KBSHED_FREE: never shed while fewer of the exe's 32 element slots are free (FX_SLOTS 32)
#define KF_SHED_LIFE_MS 1000    // LoK KBSHED_LIFE_MS
#define KF_HITSE_MARK "kbhitse_v1"
#define KF_HITSE_CACHE 256
#define KF_SW_ALT 0x1000000     // LoK KBSW_ALT
#define KF_SW_MARK "kbswingse_v1"
#define KF_WL_MARK "kbwallse_v1"
#ifndef KBFX_HOST
int sora_sfx_play_at(int id, float gain, const float pos[3]);   // (sora_totk_sfx.c = LoK's sora_sfx.c; the host test: LoK's stand-in)
#endif

// LoK KBFX_TAB's `se` column (the rows that have one)
static const struct { uint16_t id; const char *se; } KF_SE[] = {
    {0x7e01, "kbs1_hit"}, {0x7e02, "kbg1_hit"}, {0x7e03, "kbp1_hit"}, {0x7e04, "kbc1_hit"},
};
static const char *kf_se(int row) {
    if (row < 0 || row >= KR_N) return NULL;
    for (int i = 0; i < (int)(sizeof KF_SE / sizeof *KF_SE); i++)
        if (KF_SE[i].id == KR_TAB[row].id) return KF_SE[i].se;
    return NULL;
}

typedef int (*KfSpawnFn)(const char *name, const float pos[3], float yaw, float scale);
typedef int (*KfAliveFn)(int h);
typedef int (*KfCountFn)(void);
typedef uint64_t (*KfNowFn)(void);
static struct {
    // keys (LoK's live keys; here start-time env)
    bool on;                                   // LoK g_kbfx
    int kbse, kbsecg, hitse, swingse, wallse, shed, shedrate, swlog, evlog;
    // this update's state (LoK KB.kb, g_fmots_on ? g_fform : 0, g_kbfx_id, g_kbfx_blade, IN_ANTI, g_wpn_cur.def, sora_fx_ready)
    int kb[KB_SLOTS], form, force, blade;
    bool anti, botw, ready, mickey, mkfx;     // (+ IN_MICKEY, LoK mk_fx_ok)
    // the exe's effects (Tears spawns by name: sora_fx_event)
    KrFindFn find;
    KfSpawnFn spawn;
    KfAliveFn alive;
    KfCountFn count;
    KfNowFn now_ms;
    // LoK's caches
    int se_sfx[KR_N];                          // g_kbse_sfx: 0 not asked, -1 not in sfx.bin, else id + 1
    int hitse_pack;                            // g_kbhitse_pack
    struct { uint16_t row, atkp; int16_t id; } hc[KF_HITSE_CACHE];
    int hn;
    uint8_t hitse_used[KR_N];
    int sw_pack, wl_pack;                      // g_kbsw_pack / g_kbwl_pack
    int8_t sw_set[KR_N];                       // g_kbsw_set
    int wl_sfx[KR_N], wl_base;                 // g_kbwl_sfx / g_kbwl_base
    uint8_t sw_used[KR_N], wl_used[KR_N];
    int sw_last[2];                            // g_kbsw_last (tests)
    struct { int h; uint64_t t; } shed_live[KF_SHED_CAP];
    float shed_acc[2];
    uint32_t seed;
    unsigned sparks, own_sparks, sounds, own_sounds, sheds, evlogs;   // (log)
} KF = {.on = KF_DEFAULT, .kbse = 1, .hitse = 1, .swingse = 1, .wallse = 1, .shed = 1, .shedrate = 16, .evlog = 24, .form = -1,
        .hitse_pack = -1, .sw_pack = -1, .wl_pack = -1, .wl_base = -2, .sw_last = {-1, -1}, .seed = 0x2471u};

// a new pack / a hot reload: LoK's caches start over (the keys and the state stay)
static void kf_fresh(void) {
    memset(KF.se_sfx, 0, sizeof KF.se_sfx), KF.hitse_pack = -1, KF.hn = 0, memset(KF.hitse_used, 0, sizeof KF.hitse_used);
    KF.sw_pack = KF.wl_pack = -1, memset(KF.sw_set, 0, sizeof KF.sw_set), memset(KF.wl_sfx, 0, sizeof KF.wl_sfx), KF.wl_base = -2;
    memset(KF.sw_used, 0, sizeof KF.sw_used), memset(KF.wl_used, 0, sizeof KF.wl_used), KF.sw_last[0] = KF.sw_last[1] = -1;
    memset(KF.shed_live, 0, sizeof KF.shed_live), KF.shed_acc[0] = KF.shed_acc[1] = 0, KF.seed = 0x2471u;
}

static int kf_item(int blade) { return kr_item(blade, KF.kb, KF.form, KF.force); }   // LoK kbfx_item
static const KrIds *kf_use(int row, const char **set) { return kr_use(row, KF.find, KF.ready, set); }   // LoK kbfx_use

// LoK kbfx_name: the element name of a hit spark for the blade being drawn (KF.blade)
static const char *kf_name(const char *kind) {
    if (KF.mickey && KF.mkfx) {   // (LoK s110m mk_kbfx_name: W_EX200's own sparks; other kinds = the caller's own)
        const char *mk = !strcmp(kind, "hit") ? "mk_hit" : !strcmp(kind, "hit_finish") ? "mk_hit_finish" : !strcmp(kind, "hit_guard") ? "mk_hit_guard" : NULL;
        if (mk) return mk;
    }
    if (!KF.on || KF.anti) return kind;   // (LoK s89: Anti's claws keep the plain sparks)
    int row = kr_row(kf_item(KF.blade));
    if (row <= 0 || !KR_TAB[row].set[0]) return kind;
    const char *s = "";
    const KrIds *d = kf_use(row, &s);
    int id = !d ? -1 : !strcmp(kind, "hit") ? d->hit : !strcmp(kind, "hit_finish") ? d->fin : !strcmp(kind, "hit_guard") ? d->guard : -1;
    if (id < 0) return kind;
    static char b[4][32];
    static int k;
    k = (k + 1) & 3;
    snprintf(b[k], sizeof b[k], "kb%s_%s", s, kind);
    return b[k];
}

// LoK kbse_id: our Keyblades' own hit sound of the blade being drawn, -1 = none
static int kf_se_id(void) {
    if (!KF.kbse || !KF.on || KF.anti || KF.mickey) return -1;
    int row = kr_row(kf_item(KF.blade));
    const char *se = kf_se(row);
    if (row < 0 || !se) return -1;
    if (KR_TAB[row].id == 0x7e04 && !KF.kbsecg) return -1;   // (LoK s250: Calamity's Gaze plays the normal KH2 hit for now)
    if (!KF.se_sfx[row]) {
        if (!sora_sfx_ready()) return -1;   // (not loaded yet: ask again next hit)
        int id = sora_sfx_id(se);
        KF.se_sfx[row] = id >= 0 ? id + 1 : -1;
        if (id < 0) LOG("[kbfx] sfx.bin has no \"%s\" (an older pack): %s hits play the normal KH2 hit", se, kb_name(KR_TAB[row].id));
        else LOG("[kbfx] %s hits play its own sound \"%s\" (sfx #%d)", kb_name(KR_TAB[row].id), se, id);
    }
    return KF.se_sfx[row] > 0 ? KF.se_sfx[row] - 1 : -1;
}
// LoK kbhitse_id: each KH2 Keyblade's own KH2 hit sound for the atkp row (its bank se501..se527), -1 = none
static int kf_hitse_id(int atkp_row) {
    if (!KF.hitse || !KF.on || KF.anti || KF.mickey || atkp_row < 0 || atkp_row > 0xffff) return -1;
    int row = kr_row(kf_item(KF.blade));
    if (row <= 0) return -1;
    const char *s = KR_TAB[row].set;
    if (!s[0] || s[1] != '0' || kf_se(row)) return -1;   // (the Kingdom Key: se500 is its own bank; ours: their own sound)
    if (KF.hitse_pack < 0) {
        if (!sora_sfx_ready()) return -1;
        KF.hitse_pack = sora_sfx_id(KF_HITSE_MARK) >= 0;
        if (!KF.hitse_pack)
            LOG("[kbfx] sfx.bin has no per-Keyblade KH2 hit sounds (no \"%s\": an older pack): every KH2 Keyblade plays the Kingdom Key's hits",
                KF_HITSE_MARK);
    }
    if (!KF.hitse_pack) return -1;
    for (int i = 0; i < KF.hn; i++)
        if (KF.hc[i].row == row && KF.hc[i].atkp == atkp_row) return KF.hc[i].id;
    char b[32];
    snprintf(b, sizeof b, "kbh%s_%d", s, atkp_row);
    int id = sora_sfx_id(b);
    if (id < 0) id = -1;
    if (KF.hn < KF_HITSE_CACHE) KF.hc[KF.hn].row = (uint16_t)row, KF.hc[KF.hn].atkp = (uint16_t)atkp_row, KF.hc[KF.hn++].id = (int16_t)id;
    if (id >= 0 && !KF.hitse_used[row]) {
        KF.hitse_used[row] = 1;
        LOG("[kbfx] %s hits play its own KH2 hit sounds (W_EX010_%s's bank; atkp %d -> \"%s\" = sfx #%d)", kb_name(KR_TAB[row].id), s,
            atkp_row, b, id);
    }
    return id;
}
// LoK kbse_hit: the blade hit's sound (pos = the enemy)
static int kf_hit_sound(int atkp_row, float gain, const float pos[3]) {
    int id = kf_se_id();
    if (id < 0) id = kf_hitse_id(atkp_row);
    return id >= 0 ? sora_sfx_play_at(id, gain, pos) : sora_sfx_hit(atkp_row, gain, pos);
}

// LoK kbsw_row: the KH2 set row of blade `blade`'s Keyblade, or -1 (the Kingdom Key, ours, no row, a TotK weapon in hand 0)
static int kf_sw_row(int blade, bool botw) {
    if (botw && blade == 0) return -1;
    int row = kr_row(kf_item(blade));
    if (row <= 0) return -1;
    const char *s = KR_TAB[row].set;
    return s[0] && s[1] == '0' && !kf_se(row) ? row : -1;
}
static int kf_sw_k(int row) {   // LoK kbsw_k: the set's slot index (base 36 of its first character)
    char c = KR_TAB[row].set[0];
    return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'z' ? c - 'a' + 10 : 0;
}
// LoK kbsw_hand_slot
static int kf_sw_hand_slot(int blade, int slot, bool botw, int *row_out) {
    int row = kf_sw_row(blade, botw), k = 0;
    if (row > 0) {
        if (!KF.sw_set[row]) {
            char b[16];
            snprintf(b, sizeof b, "kbsw%s", KR_TAB[row].set);
            KF.sw_set[row] = sora_sfx_id(b) >= 0 ? 1 : -1;
            if (KF.sw_set[row] < 0) LOG("[kbfx] sfx.bin has no \"%s\": %s whooshes with the Kingdom Key's sounds", b, kb_name(KR_TAB[row].id));
        }
        if (KF.sw_set[row] > 0) k = kf_sw_k(row);
        else row = -1;
    }
    if (row_out) *row_out = row;
    return KF_SW_ALT + ((1 + 2 * k + blade) << 16) + slot;
}
// LoK kbsw_motion0 (= sora_sfx_motion(slot, ...) for Sora's own motions; KF.botw = a TotK weapon in the main hand)
static int kf_motion(int slot, float prev, float clock, const float pos[3]) {
    KF.sw_last[0] = KF.sw_last[1] = -1;
    if (!KF.swingse || !KF.on || KF.anti || KF.mickey || slot < 0 || slot >= 0x10000) return sora_sfx_motion(slot, prev, clock, pos);
    if (KF.sw_pack < 0) {
        if (!sora_sfx_ready()) return sora_sfx_motion(slot, prev, clock, pos);
        KF.sw_pack = sora_sfx_id(KF_SW_MARK) >= 0;
        if (!KF.sw_pack)
            LOG("[kbfx] sfx.bin has no per-Keyblade KH2 whooshes (no \"%s\": an older pack): every Keyblade whooshes as the Kingdom Key", KF_SW_MARK);
    }
    if (!KF.sw_pack) return sora_sfx_motion(slot, prev, clock, pos);
    int row[2], hs[2] = {kf_sw_hand_slot(0, slot, KF.botw, &row[0]), kf_sw_hand_slot(1, slot, KF.botw, &row[1])};
    int n = sora_sfx_motion(KF_SW_ALT + slot, prev, clock, pos);   // (the slot's footsteps / voices / body SEs)
    for (int b = 0; b < 2; b++) {
        int w = sora_sfx_motion(hs[b], prev, clock, pos);
        KF.sw_last[b] = hs[b];
        n += w;
        if (w > 0 && row[b] > 0 && !KF.sw_used[row[b]]) {
            KF.sw_used[row[b]] = 1;
            LOG("[kbfx] %s (%s blade) whooshes with its own KH2 sounds (W_EX010_%s's bank; slot %d -> trigger slot 0x%x)",
                kb_name(KR_TAB[row[b]].id), b ? "second" : "main", KR_TAB[row[b]].set, slot, hs[b]);
        }
        if (w > 0 && KF.swlog)
            LOG("[kbfx] kbswlog: slot %d %s blade %s -> trigger slot 0x%x: %d whoosh(es) at frame %.1f", slot, b ? "second" : "main",
                row[b] > 0 ? kb_name(KR_TAB[row[b]].id) : "(the Kingdom Key's)", hs[b], w, clock);
    }
    return n;
}

// LoK kbwall_id / kbwall_play: the wall clank of the blade that met the wall (KF.blade). No caller in Tears yet (repel_try).
static int kf_wall_id(bool botw) {
    if (!KF.wallse || !KF.on || KF.anti || KF.mickey) return -1;
    int row = kf_sw_row(KF.blade, botw);
    if (row <= 0) return -1;
    if (KF.wl_pack < 0) {
        if (!sora_sfx_ready()) return -1;
        KF.wl_pack = sora_sfx_id(KF_WL_MARK) >= 0;
        if (!KF.wl_pack)
            LOG("[kbfx] sfx.bin has no per-Keyblade KH2 wall clank (no \"%s\": an older pack): the Kingdom Key's for all", KF_WL_MARK);
    }
    if (!KF.wl_pack) return -1;
    if (!KF.wl_sfx[row]) {
        char b[16];
        snprintf(b, sizeof b, "kbwl%s", KR_TAB[row].set);
        int id = sora_sfx_id(b);
        KF.wl_sfx[row] = id >= 0 ? id + 1 : -1;
        if (id < 0) LOG("[kbfx] sfx.bin has no \"%s\": %s clanks as the Kingdom Key", b, kb_name(KR_TAB[row].id));
    }
    return KF.wl_sfx[row] > 0 ? KF.wl_sfx[row] - 1 : -1;
}
__attribute__((unused)) static int kf_wall_play(int atkp_row, const float pos[3], bool botw) {
    int id = kf_wall_id(botw);
    if (id >= 0) {
        int row = kf_sw_row(KF.blade, botw);
        if (row > 0 && !KF.wl_used[row]) {
            KF.wl_used[row] = 1;
            LOG("[kbfx] %s clanks off walls with its own KH2 sound (W_EX010_%s's bank cue 10 = sfx #%d)", kb_name(KR_TAB[row].id),
                KR_TAB[row].set, id);
        }
        if (KF.swlog) LOG("[kbfx] kbswlog: wall clank of the %s blade = sfx #%d", KF.blade ? "second" : "main", id);
        return sora_sfx_play_at(id, 1.0f, pos);
    }
    if (KF.wl_base == -2) KF.wl_base = sora_sfx_id("wall_hit");
    return KF.wl_base >= 0 ? sora_sfx_play_at(KF.wl_base, 1.0f, pos) : sora_sfx_hit(atkp_row, 1.0f, pos);
}

// LoK kbfx_shed: bits shed off the blade while its ribbon is drawn (each update of a swing / Limit step, per blade).
// kh = this update's KH frames (60 per second). -> how many bits it dropped (the host tests).
static float kf_rnd(void) {   // LoK kbshed_rnd (xorshift32: the look only)
    KF.seed ^= KF.seed << 13, KF.seed ^= KF.seed >> 17, KF.seed ^= KF.seed << 5;
    return (float)(KF.seed >> 8) / 16777216.0f;
}
static int kf_shed_count(uint64_t now) {   // LoK kbshed_count
    int n = 0;
    for (int i = 0; i < KF_SHED_CAP; i++)
        if (KF.shed_live[i].t && now - KF.shed_live[i].t < KF_SHED_LIFE_MS && KF.alive(KF.shed_live[i].h)) n++;
        else KF.shed_live[i].t = 0;
    return n;
}
static int kf_shed(int blade, const float grip[3], const float tip[3], bool on, float to_u, float kh) {
    if (blade < 0 || blade > 1) return 0;
    if (!on || !KF.shed || KF.shedrate <= 0 || !KF.on || KF.anti || KF.mickey) {
        KF.shed_acc[blade] = 0.75f;   // (the next window's first bit comes after a quarter of the interval)
        return 0;
    }
    int row = kr_row(kf_item(blade));
    if (row <= 0) return 0;
    const char *s = "";
    const KrIds *d = kf_use(row, &s);
    if (!d || d->nshed <= 0 || !(kh > 0) || !KF.spawn || !KF.alive || !KF.count || !KF.now_ms) return 0;
    if (kh > 8) kh = 8;   // (a hitch: no burst)
    int rate = KF.shedrate > 60 ? 60 : KF.shedrate;
    KF.shed_acc[blade] += kh * (float)rate / 60.0f;
    int done = 0;
    while (KF.shed_acc[blade] >= 1.0f && done < 2) {
        KF.shed_acc[blade] -= 1.0f;
        uint64_t now = KF.now_ms();
        if (kf_shed_count(now) >= KF_SHED_CAP || KF.count() > 32 - KF_SHED_FREE) continue;   // (dropped, not delayed)
        float k = 0.35f + 0.65f * kf_rnd(), pos[3];
        for (int c = 0; c < 3; c++) pos[c] = grip[c] + (tip[c] - grip[c]) * k;
        int v = (int)(kf_rnd() * (float)d->nshed) % d->nshed;
        char nm[32];
        snprintf(nm, sizeof nm, "kb%s_shed_%d", s, d->shed_k[v]);
        int h = KF.spawn(nm, pos, kf_rnd() * 6.2831853f, to_u);
        if (h < 0) continue;
        for (int i = 0; i < KF_SHED_CAP; i++)
            if (!KF.shed_live[i].t) { KF.shed_live[i].h = h, KF.shed_live[i].t = now ? now : 1; break; }
        done++;
    }
    if (KF.shed_acc[blade] > 1.0f) KF.shed_acc[blade] = 1.0f;
    KF.sheds += (unsigned)done;
    return done;
}

// one line per blade: the sets its Keyblade uses (LoK kbfx_log_id, + the sound sets). who = "main" / "Valor left" ...
static void kf_log_blade(int b, const char *who) {
    int id = kf_item(b), row = kr_row(id);
    const char *s = "";
    const KrIds *d = kf_use(row < 0 ? 0 : row, &s);
    if (row < 0) s = "";
    bool own = row > 0 && s[0] && d && d->hit >= 0;
    bool placeholder = row > 0 && KR_TAB[row].alt[0] && strcmp(s, KR_TAB[row].set);
    char spark[64], shed[64], hit[96], sw[48];
    if (own) snprintf(spark, sizeof spark, "kb%s_hit / kb%s_hit_finish / kb%s_hit_guard", s, s, s);
    else snprintf(spark, sizeof spark, "the Kingdom Key's hit / hit_finish / hit_guard");
    if (d && d->nshed > 0) snprintf(shed, sizeof shed, "kb%s_shed_* (%d variants, %d per second)", s, d->nshed, KF.shed ? KF.shedrate : 0);
    else snprintf(shed, sizeof shed, "none");
    const char *se = kf_se(row);
    bool kh2 = row > 0 && KR_TAB[row].set[0] && KR_TAB[row].set[1] == '0' && !se;
    if (se && KF.kbse && !(KR_TAB[row].id == 0x7e04 && !KF.kbsecg)) snprintf(hit, sizeof hit, "its own \"%s\"", se);
    else if (kh2 && KF.hitse) snprintf(hit, sizeof hit, "its own KH2 bank (kbh%s_<atkp>)", KR_TAB[row].set);
    else snprintf(hit, sizeof hit, "KH2's atkp hit (the Kingdom Key's se500)%s", se ? (KF.kbse ? " (TOTK_SORA_KBSECG=0)" : " (TOTK_SORA_KBSE=0)") : "");
    if (kh2 && KF.swingse && !(b == 0 && KF.botw)) snprintf(sw, sizeof sw, "its own kbsw%s", KR_TAB[row].set);
    else snprintf(sw, sizeof sw, "the Kingdom Key's%s", b == 0 && KF.botw && kh2 ? " (a TotK weapon in hand)" : "");
    LOG("[kbfx] blade %d (%s) = %s (0x%x)%s: sparks %s%s, shed %s, hit sound %s, whooshes %s", b, who, row < 0 ? kb_name(id) : kb_name(KR_TAB[row].id),
        id, row < 0 ? " (no kbfx row: the Kingdom Key's)" : "", spark, placeholder ? " (PLACEHOLDER: fx.bin has no own set)" : "", shed, hit, sw);
}

#ifndef KBFX_HOST
__declspec(dllimport) int sora_fx_hit(const float pos[3], int kind);
__declspec(dllimport) int sora_fx_event(const char *name, const float pos[3], float yaw, float scale);
__declspec(dllimport) const char *sora_totk_cfg(const char *name);
typedef int (*KfOpenFn)(int, float);
static KfOpenFn g_kf_open;
static bool g_kf_sparks_on = true;   // (the exe's TOTK_SORA_FX_SPARKS: 0 = sora_fx_hit draws nothing, the named sparks neither)
static int g_kf_last[4] = {-1, -1, -1, -1};   // (log) blade 0 / 1 item, form, botw
static uint64_t kf_now(void) { return (uint64_t)GetTickCount64(); }
static bool kbfx_mickey_body(void);   // (sora_totk.c, after sora_totk_mickey.h: MK.body = LoK IN_MICKEY)
static bool kbfx_mickey_fx(void);     // (g_mkfx, TOTK_SORA_MKFX)
static int g_kf_mk_id = -2;
static int g_kf_shed_logs, g_kf_test_sparks, g_kf_test_swing = -1;   // (log; TOTK_SORA_KBFX_TEST_SPARKS)
static uint32_t g_kf_test_fired[2];

// this update's state (LoK's globals): the equipped Keyblades, the form, Anti, a TotK weapon in hand, fx.bin loaded
static void kf_refresh(void) {
    uint32_t own;
    kbt_vals(KF.kb, &own);
    int f = fm_kb_form();
    KF.form = f >= 0 && f < FM_NB ? f : -1;
    KF.anti = fm_in_anti();
    KF.ready = KRI.pack >= 0 || (g_kf_open && g_kf_open(0, 0) >= 0);
    KF.mickey = kbfx_mickey_body();
    if (KF.mickey && g_kf_mk_id == -2 && KF.ready && KF.find) g_kf_mk_id = KF.find("mk_hit");   // (LoK mk_fx_ok: the id once)
    KF.mkfx = KF.mickey && kbfx_mickey_fx() && g_kf_mk_id >= 0;
    KF.botw = gr_wpn_active();
}
static void kf_evlog(const char *what) {
    if (KF.evlogs < (unsigned)KF.evlog) KF.evlogs++, LOG("[kbfx] %s", what);
}

// the spark of blade KF.blade's Keyblade at tip (LoK sora_fx_event(kbfx_name(kind ? "hit_finish" : "hit"), tip, S.face, to_u));
// the Kingdom Key's = the exe's own sora_fx_hit, exactly the s319 call. -> the fx handle, *nm = the element's name
static int kf_spark(const float tip[3], int kind, const char **nm_out) {
    const char *base = kind ? "hit_finish" : "hit", *nm = kf_name(base);
    int h;
    if (nm == base) h = sora_fx_hit(tip, kind != 0);   // (the Kingdom Key's: the exe's own spark, as before)
    else h = g_kf_sparks_on ? sora_fx_event(nm, tip, S.face, KH_SCALE) : -1, KF.own_sparks++;
    KF.sparks++;
    if (nm_out) *nm_out = nm;
    return h;
}
// the blade hit (sora_totk_hits.h, after the damage): LoK blade_hits_one's spark at the tip + kbse_hit at the enemy
static void kbfx_blade_hit(const float tip[3], const float epos[3], int kind, int atkp, int blade) {
    kf_refresh();
    KF.blade = blade;
    const char *nm = "";
    char ev[200];
    int h = kf_spark(tip, kind, &nm);
    int ownse = kf_se_id() >= 0 || kf_hitse_id(atkp) >= 0;
    int se = kf_hit_sound(atkp, 1.0f, epos);
    KF.sounds++, KF.own_sounds += (unsigned)ownse;
    snprintf(ev, sizeof ev, "hit by blade %d (%s, 0x%x): spark %s -> fx %d, sound %s (atkp %d) -> voice %d", blade, kb_name(kf_item(blade)),
             kf_item(blade), nm, h, ownse ? "its own" : "KH2's atkp hit", atkp, se);
    kf_evlog(ev);
    KF.blade = 0;
}
// the Guard's / Aerial Dodge's block spark (LoK guard_block / ad_block: kbfx_name("hit_guard"), g_kbfx_blade 0)
static const char *kbfx_spark_name(const char *kind) {
    kf_refresh();
    KF.blade = 0;
    return kf_name(kind);
}
// every frame trigger of Sora's own motions (sora_totk_combo.h sfx_motion, the Guard, the Aerial Dodge): LoK kbsw_motion
static int kbfx_motion(int slot, float prev, float clock, const float pos[3]) {
    kf_refresh();
    return kf_motion(slot, prev, clock, pos);
}

static void kbfx_init(void) {
    KF.on = rb_env("TOTK_SORA_KBFX", KF_DEFAULT);
    const char *e;
#define KF_INT(k, v) ((e = getenv(k)) && *e ? atoi(e) : (v))
    KF.kbse = KF_INT("TOTK_SORA_KBSE", 1), KF.kbsecg = KF_INT("TOTK_SORA_KBSECG", 0), KF.hitse = KF_INT("TOTK_SORA_KBHITSE", 1);
    KF.swingse = KF_INT("TOTK_SORA_KBSWINGSE", 1), KF.wallse = KF_INT("TOTK_SORA_KBWALLSE", 1), KF.shed = KF_INT("TOTK_SORA_KBSHED", 1);
    KF.shedrate = KF_INT("TOTK_SORA_KBSHEDRATE", 16), KF.swlog = KF_INT("TOTK_SORA_KBSWLOG", 0), KF.evlog = KF_INT("TOTK_SORA_KBFX_LOG", 24);
    g_kf_test_sparks = KF_INT("TOTK_SORA_KBFX_TEST_SPARKS", 0), g_kf_shed_logs = 0, g_kf_test_swing = -1;
#undef KF_INT
    if (KF.shedrate < 0) KF.shedrate = 0;
    e = getenv("TOTK_SORA_KBFXID");
    KF.force = e && *e ? (int)strtol(e, NULL, 16) : 0;
    e = sora_totk_cfg("TOTK_SORA_FX_SPARKS");
    g_kf_sparks_on = !(e && *e && atof(e) == 0);
    kf_fresh(), KF.blade = 0, KF.sparks = KF.own_sparks = KF.sounds = KF.own_sounds = KF.sheds = KF.evlogs = 0;
    for (int i = 0; i < 4; i++) g_kf_last[i] = -1;
    g_kf_mk_id = -2;
    g_kbfx_hit = NULL, g_kbfx_spark_name = NULL, g_kbfx_motion = NULL;
    if (!KF.on) { LOG("[kbfx] each Keyblade's own sparks / sounds / shed: off (TOTK_SORA_KBFX=0): the Kingdom Key's sparks, no blade hit sound, as before"); return; }
    HMODULE exe = GetModuleHandleA(NULL);
    KF.find = (KrFindFn)(void *)GetProcAddress(exe, "sora_fx_find");
    g_kf_open = (KfOpenFn)(void *)GetProcAddress(exe, "sora_fx_trail_open");
    KF.alive = (KfAliveFn)(void *)GetProcAddress(exe, "sora_fx_alive");
    KF.count = (KfCountFn)(void *)GetProcAddress(exe, "sora_fx_count");
    KF.spawn = sora_fx_event, KF.now_ms = kf_now;
    if (!KF.find || !g_kf_open) {
        LOG("[kbfx] each Keyblade's own sparks / sounds / shed: this totk.exe has no sora_fx_find / sora_fx_trail_open (NEEDS EXE RELINK): off, as before");
        KF.on = false;
        return;
    }
    g_kbfx_hit = kbfx_blade_hit, g_kbfx_spark_name = kbfx_spark_name, g_kbfx_motion = kbfx_motion;
    LOG("[kbfx] each Keyblade's own sparks / sounds / shed ON (LoK sora_kbfx.h: kbfx_name, kbse_hit = kbse %d kbsecg %d kbhitse %d, "
        "kbsw_motion = kbswingse %d, kbfx_shed = kbshed %d at %d per second%s; kbwallse %d has no caller: no repel_try in Tears)%s%s",
        KF.kbse, KF.kbsecg, KF.hitse, KF.swingse, KF.shed, KF.shedrate > 60 ? 60 : KF.shedrate,
        KF.alive && KF.count ? "" : " (older exe: no sora_fx_alive / _count: NO shed)", KF.wallse,
        KF.force ? " (TEST AID TOTK_SORA_KBFXID: forced on both blades)" : "", g_kf_sparks_on ? "" : " (TOTK_SORA_FX_SPARKS=0: no sparks)");
    if (g_kf_test_sparks) LOG("[kbfx] TEST AID TOTK_SORA_KBFX_TEST_SPARKS=1: each blade's own spark at its tip as each hit window opens (no enemy needed)");
}

// once per update, after the ribbon feed (sora_totk.c): the log on a change + the shed (LoK blade_hits_one -> kbfx_shed)
static void kbfx_tick(const float feet[3], float kh) {
    if (!KF.on) return;
    kf_refresh();
    if (!KF.ready) return;
    int now[4] = {kf_item(0), kf_item(1), KF.form, KF.botw};
    if (memcmp(now, g_kf_last, sizeof now)) {
        memcpy(g_kf_last, now, sizeof now);
        kf_log_blade(0, "main");
        kf_log_blade(1, KF.form == FORM_MASTER ? "Master 2nd" : KF.form == FORM_FINAL ? "Final 2nd" : "Valor left");
    }
    if (!S.mot || (A.special != SP_ATTACK && A.special != SP_LIMIT)) return;
    const HitSlot *hs[2] = {NULL, NULL};
    bool form = FM.st == FM_FORM && g_fm_mots && FM.form >= 0 && FM.form < FM_NB;
    if (form) fm_hit_blades(S.mot->slot, hs);   // (LoK hit_slot_form: the form's own bake, the 2nd blade in a swing)
    else hs[0] = hit_slot(S.mot->slot);
    // LoK ffx_trail_win(S.mot, S.clock): the form's window rows (sora_totk_ribbon.h rb_window), else the slot's
    bool win = form && RB.open && RB.find ? rb_window(FM.form, S.mot->slot, S.clock) : g_kf_open(S.mot->slot, S.clock) > 0;
    if (A.swing != g_kf_test_swing) g_kf_test_swing = A.swing, g_kf_test_fired[0] = g_kf_test_fired[1] = 0;
    for (int b = 0; b < 2; b++) {
        if (!hs[b] || !hs[b]->nseg) continue;
        float seg[6];
        blade_world(hs[b], S.clock, feet, S.face, KH_SCALE, seg);
        int n = kf_shed(b, seg, seg + 3, !KF.anti && win, KH_SCALE, kh);
        if (n > 0 && g_kf_shed_logs < 4) {   // (the first few drops only)
            g_kf_shed_logs++;
            LOG("[kbfx] shed %d bit(s) off blade %d (%s) at clock %.1f (%u so far)", n, b, kb_name(kf_item(b)), S.clock, KF.sheds);
        }
        // TEST AID (TOTK_SORA_KBFX_TEST_SPARKS=1, as the exe's TOTK_SORA_FX_TEST_SPARKS): the blade's spark (kf_spark, what a
        // hit draws) at its tip as each hit window opens, so a swing in the air shows it with no enemy; no damage, no sound
        for (int w = 0; g_kf_test_sparks && w < hs[b]->nwin && w < 32; w++) {
            const HitWin *hw = &hs[b]->win[w];
            if (!hw->power || S.clock < hw->start || (g_kf_test_fired[b] & (1u << w))) continue;
            g_kf_test_fired[b] |= 1u << w;
            KF.blade = b;
            const char *nm = "";
            int h = kf_spark(seg + 3, hw->kind, &nm);
            KF.blade = 0;
            LOG("[kbfx] TEST AID spark: blade %d (%s) slot %d window %d (KH2 frames %d-%d, kind %d) at clock %.1f -> %s fx %d", b,
                kb_name(kf_item(b)), S.mot->slot, w, hw->start, hw->end, hw->kind, S.clock, nm, h);
        }
    }
}
#endif
