// Sora in TotK (Tears of the Keyblade), s320 kh2free: KH2's level tables, READ AT START from the file the installer bakes
// from the player's own KINGDOM HEARTS (sora-data/levels/kh2_sora_levels.json, tools/sora/kh2bake: sorabuild's hud_text
// work output, written by Legend of Kairi's kh2_levels.py from KH2's 00battle.bin). Nothing of KH2 is compiled into
// sora_mod.dll: until kh2data_ensure() read the file, every table below is zeros.
// Included once by sora_totk_hits.h (before its first use of SL_LVPM); needs LOG + sora_totk_cfg (sora_totk.c, or the
// host test's stubs).
//
// The tables (same layout as the compiled ones they replace, s320 levels / step 9):
//   TL_LV[L-1]    KH2 Sora at level L ("sora_levels" rows): exp = "exp_total" (the total EXP that reaches L), str / mag / def /
//                 ap (absolute) - sora_totk_levels.h
//   SL_LVPM[L-1]  KH2 lvpm enemy level L ("lvpm" rows): hp_mul (the enemy HP base), exp (EXP base) - sora_totk_hits.h /
//                 sora_totk_levels.h
//   SL_LVPM2[L-1] the same rows: str, def, max_str, min_str - sora_totk_hits.h
// Checked s320 kh2free: the JSON in D:/SoraBotW/data/levels and the installer's real bake (sb/s320/kh2bake/real) give
// exactly the numbers the driver had compiled in (all 99 rows of the three tables).
//
// Setting (sora_totk_cfg: env, else totk.ini without TOTK_): TOTK_SORA_LEVELS_FILE=<path> (the launcher points it at
// sora-data\levels\kh2_sora_levels.json; dev default D:/SoraBotW/data/levels/kh2_sora_levels.json). A missing or bad file
// = kh2data_ensure() returns 0 and g_kh2d.why says why: levels go off (sora_totk_levels.h levels_init, one log line) and
// the hits use their fallback rule (sora_totk_hits.h sl_hit). Never a crash.
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { uint32_t exp; uint8_t str, mag, def, ap; } TlLevel;
typedef struct { uint16_t hp_mul, exp; } SlLvpm;
typedef struct { uint8_t str, def, max_str, min_str; } SlLvpm2;
static TlLevel TL_LV[99];
static SlLvpm SL_LVPM[99];
static SlLvpm2 SL_LVPM2[99];
// (s321 share3) Legend of Kairi's level rules (the level of a total, next / max, the expcurve, the life level, the kill credit
// window) are its runtime/sora_levels_core.h, compiled from SORA_BOTW_SRC through -I (no copy here); its host API = this
// table's EXP column (recon/s321/S321_HELPER_SHARE3.md)
static uint32_t slc_lv_exp(int i) { return TL_LV[i].exp; }
#include "sora_levels_core.h"

#define KH2D_DEFAULT "D:/SoraBotW/data/levels/kh2_sora_levels.json"
#define KH2D_MAX (8u << 20)   // (the real file is ~155 KB)
static struct {
    int state;        // 0 not read yet, 1 read, -1 missing / bad
    char path[600];
    char why[200];    // (state -1) the reason, for the callers' log line
} g_kh2d;

// ---- a tiny JSON walker (enough for this file: objects, arrays, strings, numbers, true / false / null)
static const char *kd_ws(const char *p) {
    while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') p++;
    return p;
}
static const char *kd_skip_str(const char *p) {   // p at '"': after the closing quote, NULL = unterminated
    for (p++; *p; p++) {
        if (*p == '\\') {
            if (!*++p) return NULL;
        } else if (*p == '"') return p + 1;
    }
    return NULL;
}
static const char *kd_skip_val(const char *p, int depth) {   // after the value at p, NULL = bad
    p = kd_ws(p);
    if (depth > 32) return NULL;
    if (*p == '"') return kd_skip_str(p);
    if (*p == '{' || *p == '[') {
        char close = *p == '{' ? '}' : ']';
        p = kd_ws(p + 1);
        if (*p == close) return p + 1;
        for (;;) {
            if (close == '}') {
                if (*p != '"' || !(p = kd_skip_str(p))) return NULL;
                p = kd_ws(p);
                if (*p++ != ':') return NULL;
            }
            if (!(p = kd_skip_val(p, depth + 1))) return NULL;
            p = kd_ws(p);
            if (*p == ',') { p = kd_ws(p + 1); continue; }
            return *p == close ? p + 1 : NULL;
        }
    }
    const char *s = p;
    while (*p && (*p == '-' || *p == '+' || *p == '.' || *p == 'e' || *p == 'E' || (*p >= '0' && *p <= '9') ||
                  (*p >= 'a' && *p <= 'z')))
        p++;
    return p > s ? p : NULL;
}
// obj at '{': the value of member key (top level of that object only), NULL = none / bad
static const char *kd_member(const char *obj, const char *key) {
    const char *p = kd_ws(obj);
    size_t kl = strlen(key);
    if (*p != '{') return NULL;
    p = kd_ws(p + 1);
    if (*p == '}') return NULL;
    for (;;) {
        if (*p != '"') return NULL;
        const char *k = p + 1, *ke = kd_skip_str(p);
        if (!ke) return NULL;
        bool hit = (size_t)(ke - 1 - k) == kl && !memcmp(k, key, kl);
        p = kd_ws(ke);
        if (*p++ != ':') return NULL;
        p = kd_ws(p);
        if (hit) return p;
        if (!(p = kd_skip_val(p, 1))) return NULL;
        p = kd_ws(p);
        if (*p != ',') return NULL;
        p = kd_ws(p + 1);
    }
}
static bool kd_int(const char *obj, const char *key, long lo, long hi, long *out) {
    const char *v = kd_member(obj, key);
    if (!v || !(*v == '-' || (*v >= '0' && *v <= '9'))) return false;
    char *e;
    long n = strtol(v, &e, 10);
    if (e == v || *e == '.' || *e == 'e' || *e == 'E' || n < lo || n > hi) return false;
    *out = n;
    return true;
}
// arr at '[': each element (an object) to fn(row, i); returns the count, -1 = bad
static int kd_rows(const char *arr, bool (*fn)(const char *row, int i, char *why, size_t n), char *why, size_t wn) {
    const char *p = kd_ws(arr);
    if (*p != '[') return -1;
    p = kd_ws(p + 1);
    if (*p == ']') return 0;
    for (int i = 0;; i++) {
        if (*p != '{') { snprintf(why, wn, "row %d is not an object", i); return -1; }
        if (!fn(p, i, why, wn)) return -1;
        if (!(p = kd_skip_val(p, 1))) { snprintf(why, wn, "row %d: bad JSON", i); return -1; }
        p = kd_ws(p);
        if (*p == ']') return i + 1;
        if (*p != ',') { snprintf(why, wn, "after row %d: bad JSON", i); return -1; }
        p = kd_ws(p + 1);
    }
}

static bool g_kd_seen[2][99];
static bool kd_level_row(const char *r, int i, char *why, size_t n) {
    long lv, exp, s, m, d, ap;
    if (!kd_int(r, "level", 1, 99, &lv) || !kd_int(r, "exp_total", 0, 0x7fffffffL, &exp) || !kd_int(r, "str", 0, 255, &s) ||
        !kd_int(r, "mag", 0, 255, &m) || !kd_int(r, "def", 0, 255, &d) || !kd_int(r, "ap", 0, 255, &ap)) {
        snprintf(why, n, "sora_levels row %d: level / exp_total / str / mag / def / ap missing or out of range", i);
        return false;
    }
    if (g_kd_seen[0][lv - 1]) { snprintf(why, n, "sora_levels: level %ld twice", lv); return false; }
    g_kd_seen[0][lv - 1] = true;
    TL_LV[lv - 1] = (TlLevel){(uint32_t)exp, (uint8_t)s, (uint8_t)m, (uint8_t)d, (uint8_t)ap};
    return true;
}
static bool kd_lvpm_row(const char *r, int i, char *why, size_t n) {
    long lv, hp, exp, s, d, mx, mn;
    if (!kd_int(r, "level", 1, 99, &lv) || !kd_int(r, "hp_mul", 1, 65535, &hp) || !kd_int(r, "exp", 0, 65535, &exp) ||
        !kd_int(r, "str", 0, 255, &s) || !kd_int(r, "def", 0, 255, &d) || !kd_int(r, "max_str", 0, 255, &mx) ||
        !kd_int(r, "min_str", 0, 255, &mn)) {
        snprintf(why, n, "lvpm row %d: level / hp_mul / exp / str / def / max_str / min_str missing or out of range", i);
        return false;
    }
    if (g_kd_seen[1][lv - 1]) { snprintf(why, n, "lvpm: level %ld twice", lv); return false; }
    g_kd_seen[1][lv - 1] = true;
    SL_LVPM[lv - 1] = (SlLvpm){(uint16_t)hp, (uint16_t)exp};
    SL_LVPM2[lv - 1] = (SlLvpm2){(uint8_t)s, (uint8_t)d, (uint8_t)mx, (uint8_t)mn};
    return true;
}
static void kh2data_clear(void) {
    memset(TL_LV, 0, sizeof TL_LV), memset(SL_LVPM, 0, sizeof SL_LVPM), memset(SL_LVPM2, 0, sizeof SL_LVPM2);
    memset(g_kd_seen, 0, sizeof g_kd_seen);
}
// the tables from the JSON text b (NUL-terminated): 1 = all three complete; 0 = why says why, tables zeroed
static int kh2data_parse(const char *b, char *why, size_t wn) {
    kh2data_clear();
    const char *root = kd_ws(b), *a;
    int nl = -2, np = -2;
    if (*root != '{') snprintf(why, wn, "not a JSON object");
    else if (!(a = kd_member(root, "sora_levels"))) snprintf(why, wn, "no \"sora_levels\"");
    else if ((nl = kd_rows(a, kd_level_row, why, wn)) < 0) {
    } else if (!(a = kd_member(root, "lvpm"))) snprintf(why, wn, "no \"lvpm\"");
    else if ((np = kd_rows(a, kd_lvpm_row, why, wn)) < 0) {
    } else if (nl != 99 || np != 99) snprintf(why, wn, "%d sora_levels rows, %d lvpm rows (99 each wanted)", nl, np);
    else if (TL_LV[0].exp != 0) snprintf(why, wn, "level 1 exp_total %u, not 0", TL_LV[0].exp);
    else {
        for (int l = 1; l < 99; l++)
            if (TL_LV[l].exp < TL_LV[l - 1].exp) {
                snprintf(why, wn, "exp_total goes down at level %d", l + 1);
                kh2data_clear();
                return 0;
            }
        return 1;   // (99 distinct levels each = 1..99 all there)
    }
    kh2data_clear();
    return 0;
}
static int kh2data_load(const char *path) {
    snprintf(g_kh2d.path, sizeof g_kh2d.path, "%s", path);
    g_kh2d.why[0] = 0;
    FILE *f = fopen(path, "rb");
    if (!f) {
        snprintf(g_kh2d.why, sizeof g_kh2d.why, "no file");
        kh2data_clear();
        return g_kh2d.state = -1, 0;
    }
    char *b = NULL;
    long sz = fseek(f, 0, SEEK_END) == 0 ? ftell(f) : -1;
    if (sz > 0 && (unsigned long)sz <= KH2D_MAX && fseek(f, 0, SEEK_SET) == 0 && (b = (char *)malloc((size_t)sz + 1)) &&
        fread(b, 1, (size_t)sz, f) == (size_t)sz) {
        b[sz] = 0;
        int ok = kh2data_parse(b, g_kh2d.why, sizeof g_kh2d.why);
        free(b), fclose(f);
        return g_kh2d.state = ok ? 1 : -1, ok;
    }
    snprintf(g_kh2d.why, sizeof g_kh2d.why, sz <= 0 ? "empty / unreadable" : (unsigned long)sz > KH2D_MAX ? "too big" : "read failed");
    free(b), fclose(f);
    kh2data_clear();
    return g_kh2d.state = -1, 0;
}
// read once per DLL load (a hot reload reads it again); 1 = the tables are there
static int kh2data_ensure(void) {
    if (!g_kh2d.state) {
        const char *e = sora_totk_cfg("TOTK_SORA_LEVELS_FILE");
        kh2data_load(e && *e ? e : KH2D_DEFAULT);
    }
    return g_kh2d.state > 0;
}
