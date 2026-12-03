// Host test of tools/sora/driver/sora_totk_party.h's pure part (s321 p1): the KH2 numbers Tears fills into Legend of Kairi's party
// core (SORA_PARTY_HOST_TABLES) from the bake of the player's own KH2 (TOTK_SORA_PARAMS_DIR, default D:/SoraBotW/data/params) must
// equal the numbers LoK compiles (party_host_lok.c = the same sora_party.h without the switch), and the core must follow /
// reappear with them (LoK's rules). Cloud's walk from his motion bake (TOTK_SORA_PARTY_DIR, default D:/SoraBotW/data/party).
// Build + run: sh tools/sora/driver/party_host_test.sh [out dir] [-v]
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int g_verbose;
#define LOG(...) (g_verbose ? (printf(__VA_ARGS__), printf("\n")) : 0)
static const char *sora_totk_cfg(const char *name) { return getenv(name); }
#pragma clang diagnostic ignored "-Wunused-function"   // (the walker's / levels core's helpers the test does not call)
#include "sora_totk_kh2data.h"
#include "sora_totk_params.h"
#define SORA_TOTK_PARTY_HOST
#include "sora_totk_party.h"

void lok_def_vals(int c, float out[7]);
void lok_lv(int c, int L, unsigned out[3]);
void lok_kd(float out[6]);
int lok_psfx_sets(void);
const char *lok_psfx_set(int k, int out[5]);
int lok_psfx_weapons(void);
const char *lok_psfx_weapon(int k, int out[3]);

static int g_fail, g_n;
#define CHECK(c, ...) do { g_n++; if (!(c)) { g_fail++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)
static bool near(float a, float b, float e) { return fabsf(a - b) <= e; }
static float flat(const float *a, const float *b) { return hypotf(a[0] - b[0], a[2] - b[2]); }

int main(int argc, char **argv) {
    for (int k = 1; k < argc; k++) g_verbose |= !strcmp(argv[k], "-v");
    const char *e = getenv("TOTK_SORA_PARAMS_DIR");
    snprintf(PT.pdir, sizeof PT.pdir, "%s", e && *e ? e : PJ_PARAMS_DEF);
    e = getenv("TOTK_SORA_PARTY_DIR");
    snprintf(PT.dir, sizeof PT.dir, "%s", e && *e ? e : "D:/SoraBotW/data/party");

    // ---- before the fill: the switch zeroed the data-file numbers (KH2FREE: none compiled into sora_mod.dll)
    CHECK(PARTY[0].run == 0 && PARTY[1].mp_max == 0 && PARTY_RIKU.turn == 0 && PARTY_CLOUD.walk == 0, "HOST_TABLES: KH2 data-file fields compiled as 0");
    CHECK(PARTY_LV[0][98].exp == 0 && PARTY_LV_RIKU[10].str == 0 && g_pkd_sstm[1] == 0, "HOST_TABLES: lvup + sstm tables compiled empty");
    float lk[6];
    lok_kd(lk);
    CHECK(near(lk[0], 24, 0) && near(lk[1], 40, 0) && near(lk[5], 16, 0), "the LoK unit sees LoK's compiled KD_* (24 / 40 / 16)");

    // ---- the fill from the bake
    bool ok = pt_tables_load();
    CHECK(ok, "pt_tables_load: %s (dir %s)", PT.why, PT.pdir);
    if (!ok) { printf("party_host_test: %d of %d failed (no bake: nothing more to check)\n", g_fail, g_n); return 1; }

    // ---- every PartyDef field the bake fills = LoK's compiled number (Cloud's walk comes from his motion bake, below)
    static const char *const F[7] = {"walk", "run", "turn", "mp_max", "mp_charge", "wstr", "wmag"};
    for (int c = 0; c < PCH_N; c++) {
        float lv[7], tv[7];
        const PartyDef *d = pt_def_of(c);
        lok_def_vals(c, lv);
        tv[0] = d->walk, tv[1] = d->run, tv[2] = d->turn, tv[3] = d->mp_max, tv[4] = d->mp_charge, tv[5] = d->wstr, tv[6] = d->wmag;
        for (int f = c == PCH_CLOUD ? 1 : 0; f < 7; f++)
            CHECK(near(tv[f], lv[f], 1e-5f), "%s %s: bake %g, LoK %g", PCH_TAB[c].key, F[f], tv[f], lv[f]);
        if (g_verbose) printf("  %-8s walk %.4f run %.2f turn %.6f MP %.0f charge %.0f weapon Str %.0f Mag %.0f\n", PCH_TAB[c].key, tv[0], tv[1], tv[2], tv[3], tv[4], tv[5], tv[6]);
    }
    // ---- every level row of every curve (PCHAR_LV: Donald, Goofy, Riku, Auron, Mulan, Aladdin, Sparrow, Cloud = Auron's)
    int bad = 0;
    for (int c = 0; c < PCH_N; c++)
        for (int L = 1; L <= 99; L++) {
            unsigned l[3];
            lok_lv(c, L, l);
            const PLv *t = &PCHAR_LV[c][L - 1];
            if (t->exp != l[0] || t->str != l[1] || t->mag != l[2]) {
                if (bad++ < 5) printf("  %s LV%d: bake %u / %u / %u, LoK %u / %u / %u\n", PCH_TAB[c].key, L, t->exp, t->str, t->mag, l[0], l[1], l[2]);
            }
        }
    CHECK(bad == 0, "lvup: %d of %d rows differ from LoK's generated tables", bad, PCH_N * 99);
    CHECK(PARTY_LV[0][1].exp > 0 && PARTY_LV[0][0].exp == 0, "LV1 = 0 EXP, LV2 > 0 (row L-2's Exp)");
    // ---- sstm (the knockdown)
    for (int k = 0; k < 6; k++) CHECK(near(g_pkd_sstm[k], lk[k], 1e-6f), "sstm %d: bake %g, LoK %g", k, g_pkd_sstm[k], lk[k]);

    // ---- (s321 partysfx) the party sound rows from params/party_sfx.json = LoK's compiled PSFX_SETS / PSFX_WEAPON (cut out of the
    // same sora_party.h by party_host_test.sh): every set row (member, vtbl, its set name: the keys; pri / n / name_w: the bake),
    // every play_sound row (member, slot, frame, name) both ways, as a multiset (LoK's hand order differs)
    {
        char pth[700];
        CHECK(!psfx_tables_load("D:/no/such/dir") && !g_psfx_tab && g_psfx_wn == 0 && PSFX_SETS[0].n == 0 && strstr(g_psfx_why, "missing"),
              "no party_sfx.json: voices / swings off, rows zeroed (why: %s)", g_psfx_why);
        snprintf(pth, sizeof pth, "%s/party_sfx.json", PT.pdir);
        FILE *pf = fopen(pth, "rb");
        if (!pf)
            printf("  SKIP: no %s (a params dir before s321 partysfx): the party sound rows are not checked\n", pth);
        else {
            fclose(pf);
            bool sok = psfx_tables_load(PT.pdir);
            CHECK(sok && g_psfx_tab, "psfx_tables_load: %s", g_psfx_why);
            int nl = lok_psfx_sets(), sbad = 0, sseen = 0;
            CHECK(nl == PSFX_SETS_N, "set rows: Tears %d, LoK %d", PSFX_SETS_N, nl);
            for (int k = 0; k < nl; k++) {
                int l[5];
                const char *lb = lok_psfx_set(k, l);
                const PSfxSet *t = NULL;
                for (int j = 0; j < PSFX_SETS_N && !t; j++)
                    if (PSFX_SETS[j].member == l[0] && PSFX_SETS[j].vtbl == l[1]) t = &PSFX_SETS[j];
                if (!t) { if (sbad++ < 8) printf("  set %s vtbl %d: not in Tears' keys\n", PCH_TAB[l[0]].key, l[1]); continue; }
                sseen++;
                if (strcmp(t->base, lb) || t->pri != l[2] || t->n != l[3] || t->name_w != l[4]) {
                    if (sbad++ < 8) printf("  set %s vtbl %d: bake %s pri %d n %d name_w %d, LoK %s %d %d %d\n", PCH_TAB[l[0]].key, l[1], t->base, t->pri, t->n, t->name_w, lb, l[2], l[3], l[4]);
                }
                if (g_verbose) printf("  psfx set %-8s vtbl %2d %-9s pri %d n %d name_w %3d\n", PCH_TAB[l[0]].key, l[1], lb, l[2], l[3], l[4]);
            }
            CHECK(sbad == 0 && sseen == nl, "voice rows: %d of %d differ from LoK's PSFX_SETS", sbad, nl);
            int nw = lok_psfx_weapons(), wbad = 0;
            static bool used[PSFX_W_MAX];
            memset(used, 0, sizeof used);
            for (int k = 0; k < nw; k++) {
                int l[3];
                const char *ln = lok_psfx_weapon(k, l);
                int hit = -1;
                for (int j = 0; j < g_psfx_wn && hit < 0; j++) {
                    const PSfxW *w = &PSFX_WEAPON[j];
                    if (!used[j] && w->member == l[0] && w->slot == l[1] && w->frame == l[2] && !strcmp(w->name, ln)) hit = j;
                }
                if (hit < 0) { if (wbad++ < 8) printf("  play row %s slot %d frame %d %s: LoK only\n", PCH_TAB[l[0]].key, l[1], l[2], ln); }
                else used[hit] = true;
            }
            for (int j = 0; j < g_psfx_wn; j++)
                if (!used[j] && wbad++ < 8) printf("  play row %s slot %d frame %d %s: bake only\n", PCH_TAB[PSFX_WEAPON[j].member].key, PSFX_WEAPON[j].slot, PSFX_WEAPON[j].frame, PSFX_WEAPON[j].name);
            CHECK(wbad == 0 && g_psfx_wn == nw, "play_sound rows: bake %d, LoK %d, %d differ", g_psfx_wn, nw, wbad);
            printf("  party sound rows: %d voice rows + %d play_sound rows = LoK's compiled tables\n", nl - sbad, g_psfx_wn - wbad);
        }
    }

    // ---- Cloud's walk from his motion bake's walk slot (LoK's 2.3333333 = 168 cm / 72 frames)
    char mo[600];
    snprintf(mo, sizeof mo, "%s/cloud_motion.bin", PT.dir);
    FILE *f = fopen(mo, "rb");
    if (f) {
        fclose(f);
        party_char_begin(1, PCH_CLOUD);
        CHECK(party_mot_load(1, mo) > 0, "cloud_motion.bin loads");
        party_cloud_walk(1);
        float lv[7];
        lok_def_vals(PCH_CLOUD, lv);
        CHECK(near(PARTY[1].walk, lv[0], 1e-3f), "Cloud walk from his bake %.5f, LoK %.5f", PARTY[1].walk, lv[0]);
        g_pchar[1] = PCH_CLOUD, party_char_put(1, PCH_GOOFY);   // (Goofy back in his slot for the run below)
        CHECK(g_pchar[1] == PCH_GOOFY && near(PARTY[1].run, lv[1], 1e-5f), "Goofy back in slot 1");
    } else
        printf("  (no %s: Cloud's walk not checked)\n", mo);

    // ---- the core with the filled numbers: placed beside Sora, follows a 12 m walk, a far warp waits for Sora to land
    P.on = true, P.combat = false, P.log = P.clog = g_verbose != 0;
    PIn in = {.feet = {0, 0, 0}, .face = 0, .grounded = true, .kh = 2, .to_u = 0.01f, .present = 1, .sora_hp = 16, .sora_hp_max = 16};
    party_core_tick(&in);
    CHECK(P.m[0].placed && P.m[1].placed, "placed beside Sora on the first tick");
    CHECK(flat(P.m[0].pos, in.feet) < 2.5f && flat(P.m[1].pos, in.feet) < 2.5f, "within 2.5 m (%.2f / %.2f)", flat(P.m[0].pos, in.feet), flat(P.m[1].pos, in.feet));
    int ran = 0;
    for (int k = 0; k < 150; k++) {
        in.feet[2] += 0.08f, in.present++;
        party_core_tick(&in);
        ran |= (P.m[0].band == 2) << 0 | (P.m[1].band == 2) << 1;
    }
    for (int k = 0; k < 90; k++) in.present++, party_core_tick(&in);
    CHECK(ran == 3, "both ran to keep up (bands %d)", ran);
    CHECK(flat(P.m[0].pos, in.feet) < 3 && flat(P.m[1].pos, in.feet) < 3, "caught up after 12 m (%.2f / %.2f m)", flat(P.m[0].pos, in.feet), flat(P.m[1].pos, in.feet));
    for (int i = 0; i < PARTY_N; i++) P.m[i].pos[2] = in.feet[2] - 40;
    in.grounded = false, in.feet[1] = 3, in.present++;
    party_core_tick(&in);
    CHECK(P.m[0].warp_held && P.m[1].warp_held && flat(P.m[0].pos, in.feet) > 25, "40 m behind, Sora in the air: warp held (LoK s118)");
    in.grounded = true, in.feet[1] = 0, in.present++;
    party_core_tick(&in);
    CHECK(!P.m[0].warp_held && flat(P.m[0].pos, in.feet) < 2.5f && flat(P.m[1].pos, in.feet) < 2.5f, "Sora landed: both beside him again (%.2f / %.2f m)",
          flat(P.m[0].pos, in.feet), flat(P.m[1].pos, in.feet));

    printf("party_host_test: %d of %d failed\n", g_fail, g_n);
    return g_fail ? 1 : 0;
}
