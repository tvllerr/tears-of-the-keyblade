// Host test of sora_totk_plimit.h's pure part (SORA_TOTK_PLIMIT_HOST): the party Limits' tables are LoK's by copy, the
// stage lengths match the baked motions, the press chains, the steering / volume / flare math. No game.
// Usage: plimit_test.exe <LoK runtime dir> <data dir>   (the data dir is only read: sora_motion.bin, party/*_motion.bin)
#define SORA_TOTK_PLIMIT_HOST
#include <stdio.h>
#include <stdlib.h>
#include "sora_totk_plimit.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { g_n++; if (!(c)) { g_fail++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static char *slurp(const char *path, long *n) {
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    *n = ftell(f);
    fseek(f, 0, SEEK_SET);
    char *b = malloc((size_t)*n + 1);
    if (b && fread(b, 1, (size_t)*n, f) != (size_t)*n) free(b), b = NULL;
    fclose(f);
    if (b) b[*n] = 0;
    return b;
}
// the code between two markers, comments + white space removed; LoK's "{NULL}" terminators and the snd rows' trailing NULL name
// (C fills both with zero) dropped so the two spellings compare equal
static char *region(const char *src, const char *from, const char *to) {
    const char *a = strstr(src, from), *b = a ? strstr(a, to) : NULL;
    if (!a || !b) return NULL;
    char *o = malloc((size_t)(b - a) + 1);
    int n = 0;
    for (const char *c = a; c < b; c++) {
        if (c[0] == '/' && c[1] == '/') { while (c < b && *c != '\n') c++; continue; }
        if (*c == ' ' || *c == '\t' || *c == '\n' || *c == '\r') continue;
        o[n++] = *c;
    }
    o[n] = 0;
    for (char *p; (p = strstr(o, ",{NULL}")) != NULL;) memmove(p, p + 7, strlen(p + 7) + 1);
    for (char *p; (p = strstr(o, ",NULL}")) != NULL;) memmove(p, p + 5, strlen(p + 5) + 1);
    return o;
}
// SKRM motion bake: slot -> frames (stride 24, tools: sb/s321/l1/slots.py)
static int skrm_frames(const char *path, int slot) {
    long n = 0;
    char *b = slurp(path, &n);
    if (!b || n < 16 || memcmp(b, "SKRM", 4)) { free(b); return -2; }
    uint32_t cnt;
    memcpy(&cnt, b + 8, 4);
    int r = -1;
    for (uint32_t i = 0; i < cnt && 16 + (long)(i + 1) * 24 <= n; i++) {
        uint16_t s, fr;
        memcpy(&s, b + 16 + i * 24, 2), memcpy(&fr, b + 18 + i * 24, 2);
        if (s == slot) { r = fr; break; }
    }
    free(b);
    return r;
}

int main(int argc, char **argv) {
    const char *lok = argc > 1 ? argv[1] : "D:/SoraBotW/src/sw-a41/runtime", *data = argc > 2 ? argv[2] : "D:/SoraBotW/data";
    char path[512];
    // 1. the tables = LoK's text (sora_plimit.h: Whirli-Goof .. Duck Flare's step table)
    snprintf(path, sizeof path, "%s/sora_plimit.h", lok);
    long n1 = 0, n2 = 0;
    char *a = slurp(path, &n1), *b = slurp("tools/sora/driver/sora_totk_plimit.h", &n2);
    if (!b) b = slurp("sora_totk_plimit.h", &n2);
    CHECK(a && b, "read %s and sora_totk_plimit.h", path);
    if (a && b) {
        static const char *const R[][3] = {
            {"static const PlStage PLS_WHIRLI[3]", "#define PL_NLIM_DEFS", "static const PlDef PL_LIMS"},
            {"static const struct { int cmd; const char *name; } PL_CMDS[]", "static const char *pl_cmd_name", "static const char *pl_cmd_name"},
        };
        for (int k = 0; k < 2; k++) {
            char *x = region(a, R[k][0], R[k][1]), *y = region(b, R[k][0], R[k][2]);
            CHECK(x && y, "region %d found", k);
            if (x && y) {
                size_t i = 0;
                while (x[i] && x[i] == y[i]) i++;
                CHECK(!strcmp(x, y), "region %d (%s) differs from LoK at byte %zu: LoK \"%.60s\" / Tears \"%.60s\"", k, R[k][0], i, x + i, y + i);
            }
            free(x), free(y);
        }
        // the hit / limit rows of LoK used inline (pl_volley / pl_comets / pl_sh_throw / df_*): the same literals are in both files
        static const char *const LIT[] = {"16.0f + 2.0f * (float)k", "pl_hit_one(1, 665, 100, 1", "c->sub == 0 ? 25 : 50", "s->atkp = 711, s->power = 100",
                                          "s->atkp = 769, s->power = 25", "s->atkp = 768, s->power = 25", "f->atkp = 744, f->power = 1, f->r = 60",
                                          "f->atkp = f->mode ? 991 : 745", "PLM.rain_rad = 250.0f", "plc_cyl(c->pos, ep[e], 300, 200, to_u)", "0.628319f"};
        for (size_t k = 0; k < sizeof LIT / sizeof LIT[0]; k++) {
            const char *l = LIT[k];
            bool in_lok = strstr(a, l) || (!strcmp(l, "plc_cyl(c->pos, ep[e], 300, 200, to_u)") && strstr(a, "pl_cyl(c->pos, ep[e], 300, 200, to_u)"));
            CHECK(in_lok && strstr(b, l), "literal \"%s\" in LoK %d / Tears %d", l, in_lok, strstr(b, l) != NULL);
        }
    }
    free(a), free(b);
    // 2. PL_LIMS = LoK's rows
    CHECK(!strcmp(PL_LIMS[0].name, "Comet") && PL_LIMS[0].cmd == 282 && PL_LIMS[0].limt == 5 && PL_LIMS[0].member == 0 && !PL_LIMS[0].sora_motion, "Comet row");
    CHECK(!strcmp(PL_LIMS[1].name, "Whirli-Goof") && PL_LIMS[1].cmd == 255 && PL_LIMS[1].limt == 3 && PL_LIMS[1].member == 1 && PL_LIMS[1].sora_motion, "Whirli-Goof row");
    CHECK(!strcmp(PL_LIMS[2].name, "Knocksmash") && PL_LIMS[2].cmd == 338 && PL_LIMS[2].limt == 4 && PL_LIMS[2].member == 1 && PL_LIMS[2].spark && !strcmp(PL_LIMS[2].spark, "lim_goofy2_0"), "Knocksmash row");
    CHECK(!strcmp(PL_LIMS[3].name, "Duck Flare") && PL_LIMS[3].cmd == 344 && PL_LIMS[3].limt == 6 && PL_LIMS[3].member == 0 && PL_LIMS[3].custom && !PL_LIMS[3].sora_motion, "Duck Flare row");
    // 3. the press chains (Whirli-Goof: 2 x 283, 3 x 256, then 257; Knocksmash 3 x 339, 2 x 340, 341; Comet: the Rain)
    CHECK(plc_chain_presses(&PL_LIMS[1]) == 6, "Whirli-Goof presses %d", plc_chain_presses(&PL_LIMS[1]));
    CHECK(plc_chain_presses(&PL_LIMS[2]) == 6, "Knocksmash presses %d", plc_chain_presses(&PL_LIMS[2]));
    CHECK(plc_chain_presses(&PL_LIMS[0]) == 1, "Comet presses %d", plc_chain_presses(&PL_LIMS[0]));
    static const char *const WG[6] = {"Whirli-Goof", "Whirli-Goof", "Whirli-Goofra", "Whirli-Goofra", "Whirli-Goofra", "Whirli-Goofga"};
    for (int s = 0; s < 6; s++) CHECK(!strcmp(pl_cmd_name(PLSTEP_WHIRLI[s].prompt), WG[s]), "Whirli-Goof step %d prompt %s", s, pl_cmd_name(PLSTEP_WHIRLI[s].prompt));
    CHECK(!strcmp(pl_cmd_name(PLSTEP_COMET[1].prompt), "Comet Rain") && !strcmp(pl_cmd_name(PLSTEP_KNOCK[5].prompt), "Cosmo Boost"), "Comet Rain / Cosmo Boost prompts");
    CHECK(!strcmp(pl_cmd_name(999), "?"), "unknown cmd");
    // 4. every stage's length = its baked motion (Sora's slot when he plays one, else the member's)
    int checked = 0, missing = 0;
    for (int k = 0; k < PL_NLIM; k++)
        for (int s = 0; s < PL_LIMS[k].nst; s++) {
            const PlStage *st = &PL_LIMS[k].st[s];
            int who = st->slot[0] ? 0 : st->slot[1] ? 1 : 2, slot = st->slot[who], fr;
            if (who == 0) snprintf(path, sizeof path, "%s/sora_motion.bin", data);
            else snprintf(path, sizeof path, "%s/party/%s_motion.bin", data, who == 1 ? "donald" : "goofy");
            fr = skrm_frames(path, slot);
            if (fr == -2) { missing++; continue; }
            checked++;
            CHECK(fr == (int)st->len, "%s stage %d: slot %d baked %d frames, table %.0f", PL_LIMS[k].name, s, slot, fr, st->len);
            for (int m = 1; m < PL_ACT; m++)   // the member's slot is baked too
                if (st->slot[m] && m != who) {
                    snprintf(path, sizeof path, "%s/party/%s_motion.bin", data, m == 1 ? "donald" : "goofy");
                    int f2 = skrm_frames(path, st->slot[m]);
                    CHECK(f2 > 0 || f2 == -2, "%s stage %d: member slot %d not baked", PL_LIMS[k].name, s, st->slot[m]);
                }
            if (st->win_b > 0 && st->win_b < 9000) CHECK(st->win_a < st->win_b && st->win_b <= st->len, "%s stage %d window %.0f..%.0f", PL_LIMS[k].name, s, st->win_a, st->win_b);
        }
    printf("stage lengths: %d checked against the bakes in %s%s\n", checked, data, missing ? " (some bakes missing: skipped)" : "");
    // 5. math
    float o[3] = {0, 0, 0}, e1[3] = {2.4f, 1.4f, 0}, e2[3] = {2.6f, 0, 0}, e3[3] = {0, 2.1f, 0};
    CHECK(plc_cyl(o, e1, 250, 150, 0.01f) && !plc_cyl(o, e2, 250, 150, 0.01f) && !plc_cyl(o, e3, 250, 150, 0.01f), "cylinder r 250 / h 150 (+0.5 m)");
    float st1 = plc_steer(0, 1.5707963f, 1, 1), st2 = plc_steer(0, 1.5707963f, 1, 0.5f), st3 = plc_steer(0, 0.1f, 1, 1), st4 = plc_steer(0, -1.5707963f, 2, 1);
    CHECK(fabsf(st1 - 0.20944f) < 1e-5f && fabsf(st2 - 0.10472f) < 1e-5f && fabsf(st3 - 0.1f) < 1e-6f && fabsf(st4 + 0.41888f) < 1e-5f, "steer cap 12 deg x kh x mag: %f %f %f %f", st1, st2, st3, st4);
    float sv = 10;
    sv = plc_sv_next(sv, 1);
    CHECK(fabsf(sv - 9.5f) < 1e-5f, "L2137 speed 10 -> %f", sv);
    for (int i = 0; i < 100; i++) sv = plc_sv_next(sv, 1);
    CHECK(fabsf(sv - 8.0f) < 1e-6f, "L2137 floor 8: %f", sv);
    bool sh[PL_NLIM] = {true, false, true, true};
    int rows[PL_NLIM], nv = plc_vis(sh, rows);
    CHECK(nv == 3 && rows[0] == 0 && rows[1] == 2 && rows[2] == 3, "listed Limits %d", nv);
    float root[3 * 4] = {0, 0, 0, 0, 10, 2, 20, 0, 30, 4, 60, 0};
    float r[3];
    plc_root(root, 2, 0.5f, r);
    CHECK(fabsf(r[0] - 5) < 1e-5f && fabsf(r[1] - 1) < 1e-5f && fabsf(r[2] - 10) < 1e-5f, "root lerp %f %f %f", r[0], r[1], r[2]);
    plc_root(root, 2, 9, r);
    CHECK(fabsf(r[0] - 30) < 1e-5f && fabsf(r[2] - 60) < 1e-5f, "root clamp %f %f", r[0], r[2]);
    float d[3] = {0, 0, 1}, to[3] = {1, 0, 0};
    df_steer(d, to, 0.1f);
    float tt = 0.1f / 1.5707963f;   // (LoK df_steer lerps by turn / angle, then normalises: atan2(t, 1 - t), under the cap)
    CHECK(fabsf(atan2f(d[0], d[2]) - atan2f(tt, 1 - tt)) < 1e-4f && atan2f(d[0], d[2]) <= 0.1f && fabsf(df_len3(d) - 1) < 1e-5f, "flare steer 0.1 rad: %f", atan2f(d[0], d[2]));
    df_steer(d, to, 10);
    CHECK(fabsf(d[0] - 1) < 1e-5f, "flare steer reaches %f", d[0]);
    float u[3], pa[3] = {1, 1, 1}, pb[3] = {1, 1, 4};
    CHECK(fabsf(df_to(pa, pb, u) - 3) < 1e-5f && fabsf(u[2] - 1) < 1e-6f && fabsf(df_yaw(u)) < 1e-6f, "df_to / df_yaw");
    // (s322 lokgaps) Combination Boost = LoK pab_limit_f (sora_abil_use2.h; LoK's live check s295: Comet 300 -> 375 frames)
    CHECK(plc_combi_f(true, true, 0.8f, 300) == 375.0f, "combi 300 -> %f", plc_combi_f(true, true, 0.8f, 300));
    CHECK(plc_combi_f(false, true, 0.8f, 300) == 300.0f && plc_combi_f(true, false, 0.8f, 300) == 300.0f, "combi off / not equipped");
    CHECK(plc_combi_f(true, true, 0.8f, 0) == 0.0f && plc_combi_f(true, true, 0.8f, -1) == -1.0f, "combi: no time limit stays");
    CHECK(plc_combi_f(true, true, 0, 300) == 300.0f, "combi: a bad rate = as is");
    CHECK(fabsf(plc_combi_f(true, true, PL_COMBI_RATE_DEF, 90) - 112.5f) < 1e-4f, "combi 90 -> %f", plc_combi_f(true, true, PL_COMBI_RATE_DEF, 90));
    printf("plimit_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
