// Sora in TotK (Tears of the Keyblade), s321 kbribbon: each Keyblade's own swing-ribbon look. Ported from Legend of
// Kairi (D:/SoraBotW/src/sw-a41 runtime/sora_kbfx.h, same rules):
//   KBFX_TAB      the Keyblade -> KH2 effect set table (W_EX010_<set>.a.us; "" = the Kingdom Key's W_EX010), our four
//                 Keyblades' own sets "s1" / "g1" / "p1" / "c1" with their placeholder sets (`alt`). KR_TAB below = its
//                 id / set / alt columns, row for row (kbribbon_test.c compares them with LoK's file).
//   kbfx_item     blade 0 = the main Keyblade; blade 1 = kb_sub_id(kb, the form Sora is in, else 0): Valor's left hand,
//                 Master's / Final's own slot (LoK g_mfkb, sora_kb.h), live "set kbfxid" forces both (here the start-time
//                 TEST AID TOTK_SORA_KBFXID=<hex id>).
//   kbfx_ids_set / kbfx_use   the ribbon = fx.bin element "kb<set>_trail" ("kb00_trail" for the Kingdom Key and any id not in
//                 the table); a row with `alt` uses its placeholder set when fx.bin lacks "kb<set>_hit" (LoK g_kbown 1, its
//                 default); fx.bin without "kb00_trail" (no per-Keyblade sets) = every ribbon the white gradient (-1).
//   kbfx_trail    sora_fx_trail_ex(blade, grip, tip, on, d->trail, vflip 0): here the exe's sora_fx_trail_style(r, id) sets
//                 ribbon r's look (runtime/sora_fx_win.c, s321 kbribbon) and the s319 / s321 polish feeds stay unchanged
//                 (ribbon r = blade r: base Sora ribbon 0; a form's blades 0 / 1, sora_totk_ribbon.h).
// The data: fx.bin's kb<xx>_trail elements are KH2 W_EX010_<xx>.a.us element 10 (fxbake.py s89 kbfx); the dev pack and the
// Tears bake pin (kh2bake/expect.json fx/fx.bin sha256 edce96d6...) are the same file: all 31 sets are in it (no bake step).
// (s321 kbfx) The per-Keyblade hit sparks (kbfx_name), kbfx_shed and the hit / swing / wall sounds: sora_totk_kbfx.h (it uses
// KR_TAB, kr_item and kr_use below). Not ported: "set kbown 0", "set kbfxflip".
// Keys (start-time env, read at the driver's init; a hot reload reads them again):
//   TOTK_SORA_KBRIBBON=0|1   each Keyblade's own ribbon (default KR_DEFAULT; 0 = every ribbon the Kingdom Key's kb00_trail, the
//                            s319 / polish look: the exe's style is put back once at init, no other call)
//   TOTK_SORA_KBFXID=<hex>   TEST AID (LoK live "set kbfxid"): force this item id's ribbon on both blades (0 = the equipped ones)
// One "[kbribbon]" line whenever a ribbon's Keyblade / look changes (capped). An exe without sora_fx_trail_style: one
// "NEEDS EXE RELINK" line, every ribbon the Kingdom Key's as before.
// Included by sora_totk.c after sora_totk_ribbon.h (FM, kbt_vals, kb_sub_id, rb_env). KBRIBBON_HOST = the pure part only
// (kbribbon_test.c).
#pragma once

#ifndef KR_DEFAULT
#define KR_DEFAULT 1   // (s321 kbribbon: LoK's g_kbfx 1; lab PASS: FULL shots, Valor with Rumbling Rose + Calamity's Gaze, key 1 vs 0)
#endif

// = LoK sora_kbfx.h KBFX_TAB (id, set, alt), same order
typedef struct { uint16_t id; char set[3]; char alt[3]; } KrRow;
static const KrRow KR_TAB[] = {
    {0x029, "", ""},   {0x051, "", ""},   {0x02a, "10", ""}, {0x02b, "20", ""}, {0x1e0, "30", ""}, {0x1e1, "40", ""},
    {0x1e4, "50", ""}, {0x1e5, "60", ""}, {0x1e6, "70", ""}, {0x1e7, "80", ""}, {0x1e8, "90", ""}, {0x1e9, "a0", ""},
    {0x1ea, "b0", ""}, {0x1eb, "c0", ""}, {0x1ec, "d0", ""}, {0x1ed, "e0", ""}, {0x1ee, "f0", ""}, {0x1ef, "g0", ""},
    {0x1f0, "h0", ""}, {0x1f1, "j0", ""}, {0x1f2, "k0", ""}, {0x1f3, "m0", ""}, {0x1f4, "n0", ""}, {0x21f, "p0", ""},
    {0x220, "r0", ""}, {0x180, "w0", ""}, {0x1f5, "v0", ""}, {0x1f6, "u0", ""}, {0x02c, "y0", ""}, {0x02d, "z0", ""},
    {0x7e01, "s1", "m0"}, {0x7e02, "g1", "90"}, {0x7e03, "p1", "m0"}, {0x7e04, "c1", "20"},
    {0x7e05, "", ""},   // (s324 bustertears, LoK s324 buster: the Buster Sword = the Kingdom Key's set; its length = kbspan "tip")
};
#define KR_N ((int)(sizeof KR_TAB / sizeof KR_TAB[0]))
#define KR_LATER (-3)   // kr_trail: fx.bin not loaded yet (ask again next update)

typedef int (*KrFindFn)(const char *);
#define KR_SHED_VAR 3   // (s321 kbfx) LoK KBSHED_VAR: the "kb<set>_shed_0..2" variants a set may have
// LoK KbfxIds (s321 kbfx: + fin / guard / shed for sora_totk_kbfx.h; shed_k = the variant number k of each shed id, Tears
// spawns an fx.bin element by its name)
typedef struct { int8_t tried; int hit, fin, guard, trail, nshed, shed[KR_SHED_VAR], shed_k[KR_SHED_VAR]; } KrIds;
static struct {
    int pack;                                        // fx.bin has "kb00_trail": 1 / 0 / -1 not asked (LoK g_kbfx_pack)
    KrIds ids[KR_N][2];                              // [row][0 own set, 1 placeholder] (LoK g_kbfx_ids / _alt)
} KRI = {.pack = -1};

static int kr_row(int id) {   // LoK kbfx_row
    for (int i = 0; i < KR_N; i++)
        if (KR_TAB[i].id == id) return i;
    return -1;
}
// LoK kbfx_item: blade 1 = the form's own 2nd slot (form < 0 = not in a form: kb_sub_id(kb, 0) = Valor's slot)
static int kr_item(int blade, const int kb[KB_SLOTS], int form, int force) {
    return force ? force : blade ? kb_sub_id(kb, form < 0 ? 0 : form) : kb[KB_MAIN];
}
// LoK kbfx_ids_set (s321 kbfx: all of it, the hit / finisher / guard sparks, the shed bits and the ribbon). ready = fx.bin
// is loaded.
static bool kr_ids(int row, bool alt, KrFindFn find, bool ready) {
    if (KRI.pack < 0) {
        if (!ready) return false;
        KRI.pack = find("kb00_trail") >= 0;
    }
    KrIds *d = &KRI.ids[row][alt];
    if (!d->tried) {
        d->tried = 1, d->hit = d->fin = d->guard = d->trail = -1, d->nshed = 0;
        if (KRI.pack) {
            const char *s = alt ? KR_TAB[row].alt : KR_TAB[row].set;
            char b[32];
            if (s[0]) {
                snprintf(b, sizeof b, "kb%s_hit", s), d->hit = find(b);
                snprintf(b, sizeof b, "kb%s_hit_finish", s), d->fin = find(b);
                snprintf(b, sizeof b, "kb%s_hit_guard", s), d->guard = find(b);
                if (s[1] != '0')   // (LoK s247: only our sets can have shed bits; KH2's are never asked)
                    for (int k = 0; k < KR_SHED_VAR; k++) {
                        snprintf(b, sizeof b, "kb%s_shed_%d", s, k);
                        int id = find(b);
                        if (id >= 0) d->shed_k[d->nshed] = k, d->shed[d->nshed++] = id;
                    }
            }
            snprintf(b, sizeof b, "kb%s_trail", s[0] ? s : "00"), d->trail = find(b);
        }
    }
    return true;
}
// LoK kbfx_use(row, &set) (g_kbown 1): its own set, or its placeholder (`alt`) when fx.bin lacks the own set's hit spark.
// NULL = fx.bin not loaded yet. *set (may be NULL) = the set used ("" = the Kingdom Key's W_EX010).
static const KrIds *kr_use(int row, KrFindFn find, bool ready, const char **set) {
    if (row < 0) row = 0;
    const KrIds *d = kr_ids(row, false, find, ready) ? &KRI.ids[row][0] : NULL;
    const char *s = KR_TAB[row].set;
    if (KR_TAB[row].alt[0] && (!d || d->hit < 0))   // (LoK: !g_kbown || !d || d->hit < 0; g_kbown is 1)
        d = kr_ids(row, true, find, ready) ? &KRI.ids[row][1] : NULL, s = KR_TAB[row].alt;
    if (set) *set = s;
    return d;
}
// LoK kbfx_use(kbfx_row(id))->trail: the fx.bin id of item id's ribbon (-1 = the white gradient), KR_LATER = fx.bin not
// loaded yet. *set = the set used ("" = the Kingdom Key's W_EX010), *row = its KR_TAB row (-1 = not in the table).
static int kr_trail(int id, KrFindFn find, bool ready, const char **set, int *row_out) {
    int row = kr_row(id);
    if (row_out) *row_out = row;
    const char *s = "";
    const KrIds *d = kr_use(row, find, ready, &s);
    if (!d) return KR_LATER;
    if (set) *set = s;
    return d->trail;
}

#ifndef KBRIBBON_HOST
typedef int (*KrOpenFn)(int, float);
typedef int (*KrStyleFn)(int, int);
static struct {
    bool on;
    int force;                     // TOTK_SORA_KBFXID (0 = the equipped ones)
    KrFindFn find;
    KrOpenFn open;
    KrStyleFn style;
    int sent[2], item[2], logs;    // the style sent per ribbon (-3 = none yet: a hot reload sends again), its item (log)
    unsigned sets;                 // (log) styles sent
} KR = {.on = KR_DEFAULT, .sent = {-3, -3}, .item = {-1, -1}};

static void kbribbon_init(void) {
    KR.on = rb_env("TOTK_SORA_KBRIBBON", KR_DEFAULT);
    const char *e = getenv("TOTK_SORA_KBFXID");
    KR.force = e && *e ? (int)strtol(e, NULL, 16) : 0;
    HMODULE exe = GetModuleHandleA(NULL);
    KR.find = (KrFindFn)(void *)GetProcAddress(exe, "sora_fx_find");
    KR.open = (KrOpenFn)(void *)GetProcAddress(exe, "sora_fx_trail_open");
    KR.style = (KrStyleFn)(void *)GetProcAddress(exe, "sora_fx_trail_style");
    KR.sent[0] = KR.sent[1] = -3, KR.item[0] = KR.item[1] = -1, KR.logs = 0;
    if (!KR.style || !KR.find || !KR.open) {
        if (KR.on) LOG("[kbribbon] each Keyblade's own ribbon: this totk.exe has no sora_fx_trail_style (NEEDS EXE RELINK): every ribbon the Kingdom Key's as before");
        KR.on = false;
        return;
    }
    if (!KR.on) {
        KR.style(0, -2), KR.style(1, -2);   // (a hot reload after a driver that set them: the Kingdom Key's again)
        LOG("[kbribbon] each Keyblade's own ribbon: off (TOTK_SORA_KBRIBBON=0): every ribbon the Kingdom Key's kb00_trail");
        return;
    }
    LOG("[kbribbon] each Keyblade's own ribbon ON (LoK sora_kbfx.h kbfx_trail: kb<set>_trail = KH2 W_EX010_<set> element 10; "
        "blade 0 the main Keyblade, blade 1 the form's 2nd slot)%s", KR.force ? " (TEST AID TOTK_SORA_KBFXID: forced on both blades)" : "");
}

// once per update, before the ribbon feed (sora_totk.c: ribbon_swing / sora_fx_swing): each ribbon's Keyblade -> its look
static void kbribbon_tick(void) {
    if (!KR.on) return;
    int kb[KB_SLOTS];
    uint32_t own;
    kbt_vals(kb, &own);
    int form = fm_kb_form();   // (LoK g_fmots_on ? g_fform : 0)
    bool ready = KRI.pack >= 0 || KR.open(0, 0) >= 0;   // (asked only until fx.bin is in)
    for (int b = 0; b < 2; b++) {
        int id = kr_item(b, kb, form >= 0 && form < FM_NB ? form : -1, KR.force), row = -1;
        const char *set = "";
        int st = kr_trail(id, KR.find, ready, &set, &row);
        if (st == KR_LATER) return;
        if (st != KR.sent[b]) KR.style(b, st), KR.sets++;
        if ((st != KR.sent[b] || id != KR.item[b]) && KR.logs < 200) {
            KR.logs++;
            const char *who = b == 0 ? "main" : form == FORM_MASTER ? "Master 2nd" : form == FORM_FINAL ? "Final 2nd" : "Valor left";
            char nm[16];
            snprintf(nm, sizeof nm, "kb%s_trail", set[0] ? set : "00");
            LOG("[kbribbon] ribbon %d (%s) = %s (0x%x)%s: %s%s", b, who, kb_name(id), id, row < 0 ? " (no kbfx row: the Kingdom Key's)" : "",
                st >= 0 ? nm : "the white gradient (fx.bin has no per-Keyblade sets)",
                st < 0 ? "" : row >= 0 && KR_TAB[row].alt[0] && strcmp(set, KR_TAB[row].set) ? " (PLACEHOLDER: fx.bin has no own set)" : "");
        }
        KR.sent[b] = st, KR.item[b] = id;
    }
}
#endif
