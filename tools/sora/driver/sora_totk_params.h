// Sora in TotK (Tears of the Keyblade), s320 drive: KH2's parameter tables READ AT START from the installer's bake of the
// player's own KINGDOM HEARTS (tools/sora/kh2bake/params_bake.py, helper bake2: sora-data/params/<name>.json). Nothing
// of KH2 is compiled into sora_mod.dll by the Drive / form code: every number it uses comes through here.
// Included by sora_totk_drive.h, and (s320 fixrev) by sora_totk_abil.h / items.h / orbs.h for pj_sstm (pragma once; needs
// sora_totk_kh2data.h's kd_* walker, included by sora_totk_hits.h before, and LOG + sora_totk_cfg).
//
// The files (params_bake.py schema v 1, commit 6765488 on t320-bake2):
//   a table   {"_meta": {...}, "cols": ["Name", ...], "rows": [[n, ...], ...]}        fmlv / cmd / atkp
//   sstm      {"_meta": {...}, "sstm": {"DriveTime": 600.0, ...}}                     (pj_member_num)
//   body_<x>  {"_meta", "body", "defines": {"COMBO_GROUND": 4, ...}, "ptya": {"cols", "rows"}, ...}
// A cell that is not a number (null, a string) reads as NAN. Missing / bad file = false + a reason (never a crash).
#pragma once
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define PJ_MAXCOL 48
#define PJ_MAXFILE (16u << 20)
typedef struct {
    int ncol, nrow;
    char col[PJ_MAXCOL][32];
    double *v;   // nrow x ncol (malloc'd; pj_free)
} PjTab;

// <dir>/<name> -> malloc'd text (NUL-terminated), NULL + why
static char *pj_read(const char *dir, const char *name, char *why, size_t wn) {
    char p[700];
    snprintf(p, sizeof p, "%s/%s", dir, name);
    FILE *f = fopen(p, "rb");
    if (!f) { snprintf(why, wn, "%s missing", p); return NULL; }
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (n <= 0 || (unsigned long)n > PJ_MAXFILE) { fclose(f); snprintf(why, wn, "%s: size %ld", p, n); return NULL; }
    char *b = malloc((size_t)n + 1);
    if (!b || fread(b, 1, (size_t)n, f) != (size_t)n) { fclose(f), free(b); snprintf(why, wn, "%s: read failed", p); return NULL; }
    fclose(f);
    b[n] = 0;
    return b;
}
static void pj_free(PjTab *t) { free(t->v), memset(t, 0, sizeof *t); }

// a number at p (NAN for null / a string / anything else); *end = after the value (NULL = bad JSON)
static double pj_num_at(const char *p, const char **end) {
    p = kd_ws(p);
    if (*p == '-' || (*p >= '0' && *p <= '9')) {
        char *e;
        double d = strtod(p, &e);
        *end = e > p ? e : NULL;
        return d;
    }
    *end = kd_skip_val(p, 1);
    return NAN;
}
// obj at '{': member key as a number (false = missing / not a number)
static bool pj_member_num(const char *obj, const char *key, double *out) {
    const char *v = obj ? kd_member(obj, key) : NULL, *e;
    if (!v) return false;
    double d = pj_num_at(v, &e);
    if (!e || isnan(d)) return false;
    *out = d;
    return true;
}
// obj at '{' with "cols" + "rows" -> t (false + why)
static bool pj_table(const char *obj, PjTab *t, char *why, size_t wn) {
    memset(t, 0, sizeof *t);
    const char *c = obj ? kd_member(obj, "cols") : NULL, *r = obj ? kd_member(obj, "rows") : NULL;
    if (!c || !r || *kd_ws(c) != '[' || *kd_ws(r) != '[') { snprintf(why, wn, "no cols / rows"); return false; }
    const char *p = kd_ws(kd_ws(c) + 1);
    while (*p == '"') {   // the column names
        const char *e = kd_skip_str(p);
        if (!e || t->ncol >= PJ_MAXCOL) { snprintf(why, wn, "bad cols"); return false; }
        size_t l = (size_t)(e - 1 - (p + 1));
        if (l >= sizeof t->col[0]) l = sizeof t->col[0] - 1;
        memcpy(t->col[t->ncol], p + 1, l), t->col[t->ncol][l] = 0, t->ncol++;
        p = kd_ws(e);
        if (*p == ',') p = kd_ws(p + 1);
    }
    if (*p != ']' || !t->ncol) { snprintf(why, wn, "bad cols"); return false; }
    // count the rows first (each one '[' ... ']')
    int n = 0;
    p = kd_ws(kd_ws(r) + 1);
    while (*p == '[') {
        if (!(p = kd_skip_val(p, 1))) { snprintf(why, wn, "row %d: bad JSON", n); return false; }
        n++, p = kd_ws(p);
        if (*p == ',') p = kd_ws(p + 1);
    }
    if (*p != ']') { snprintf(why, wn, "after row %d: bad JSON", n); return false; }
    t->v = n ? malloc(sizeof(double) * (size_t)n * (size_t)t->ncol) : NULL;
    if (n && !t->v) { snprintf(why, wn, "out of memory"); return false; }
    p = kd_ws(kd_ws(r) + 1);
    for (int i = 0; i < n; i++) {
        p = kd_ws(p + 1);   // (after '[')
        for (int k = 0; k < t->ncol; k++) {
            const char *e;
            if (*p == ']') { snprintf(why, wn, "row %d: %d of %d cells", i, k, t->ncol); pj_free(t); return false; }
            t->v[i * t->ncol + k] = pj_num_at(p, &e);
            if (!e) { snprintf(why, wn, "row %d cell %d: bad JSON", i, k); pj_free(t); return false; }
            p = kd_ws(e);
            if (*p == ',') p = kd_ws(p + 1);
        }
        if (*p != ']') { snprintf(why, wn, "row %d: more than %d cells", i, t->ncol); pj_free(t); return false; }
        p = kd_ws(p + 1);
        if (*p == ',') p = kd_ws(p + 1);
    }
    t->nrow = n;
    return true;
}
static int pj_col(const PjTab *t, const char *name) {
    for (int k = 0; k < t->ncol; k++)
        if (!strcmp(t->col[k], name)) return k;
    return -1;
}
static double pj_at(const PjTab *t, int row, int col) {
    return row >= 0 && row < t->nrow && col >= 0 && col < t->ncol ? t->v[row * t->ncol + col] : NAN;
}
// the nth row (0 = first) whose column a == va (and b == vb when b >= 0); -1 = none
static int pj_find(const PjTab *t, int a, double va, int b, double vb, int nth) {
    for (int i = 0; i < t->nrow; i++)
        if (pj_at(t, i, a) == va && (b < 0 || pj_at(t, i, b) == vb) && nth-- == 0) return i;
    return -1;
}
// a whole file that is one table ({"cols", "rows"} at the top): true + t
static bool pj_load_table(const char *dir, const char *name, PjTab *t, char *why, size_t wn) {
    char w[200] = "";
    char *b = pj_read(dir, name, w, sizeof w);
    if (!b) { snprintf(why, wn, "%s", w); return false; }
    bool ok = pj_table(b, t, w, sizeof w);
    if (!ok) snprintf(why, wn, "%s/%s: %s", dir, name, w);
    free(b);
    return ok;
}

// (s320 fixrev, review #17) one number of KH2's system table sstm (the bake's params/sstm.json), as the Drive reads its
// numbers: the file read once per DLL copy from TOTK_SORA_PARAMS_DIR (the launcher's sora-data/params; dev default below).
// A missing file / key = fb (Legend of Kairi's compiled value) + one log line; the callers read each key once, at init.
#define PJ_PARAMS_DEF "D:/SoraBotW/data/params"
static struct { int state; char *text; const char *obj; char why[240]; char dir[600]; } PJS;   // state 0 not read, 1 ok, -1 bad
__attribute__((unused)) static double pj_sstm(const char *key, double fb, const char *who) {
    if (!PJS.state) {
        const char *e = sora_totk_cfg("TOTK_SORA_PARAMS_DIR");
        snprintf(PJS.dir, sizeof PJS.dir, "%s", e && *e ? e : PJ_PARAMS_DEF);
        PJS.text = pj_read(PJS.dir, "sstm.json", PJS.why, sizeof PJS.why);
        PJS.obj = PJS.text ? kd_member(PJS.text, "sstm") : NULL;
        if (PJS.text && (!PJS.obj || *kd_ws(PJS.obj) != '{')) PJS.obj = NULL, snprintf(PJS.why, sizeof PJS.why, "%s/sstm.json: no sstm object", PJS.dir);
        PJS.state = PJS.obj ? 1 : -1;
    }
    double v;
    if (PJS.state > 0 && pj_member_num(PJS.obj, key, &v)) return v;
    LOG("params: sstm %s not read (%s): %s uses Legend of Kairi's compiled %g", key, PJS.state > 0 ? "not a number in sstm.json" : PJS.why, who, fb);
    return fb;
}
