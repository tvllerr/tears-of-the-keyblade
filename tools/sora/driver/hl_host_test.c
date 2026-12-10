// Host test of tools/sora/driver/sora_totk_hlbake.h (s324 hltears): the KH2 Heartless numbers Tears fills into Legend of Kairi's
// Heartless core (SORA_HL_HOST_TABLES) from the bake of the player's own KH2 (kh2_heartless.json, tools/sora/kh2bake/hl_bake.py)
// must equal the numbers LoK compiles (hl_host_lok.c = the same core without the switch + its glue rows), and a bad file must
// refuse a kind instead of half-filling it. Then the core runs on the filled tables: a Shadow spawns with LoK's HP and its claw
// window opens at LoK's frames. (s324 dttears) + Dark Thorn: its kind rows and its own numbers (cylinder, turn, revenge, room
// atkp, KH2 level pair, Get Bonus, the room's numbers) equal LoK's; a file without its "room" refuses only Dark Thorn.
// (s325 lwtears) + Lingering Will: his kind rows and his own numbers (level, element bytes, Get Bonus = Drive +1, the mset frames his
// acts test, the jab frames from his windows) equal LoK's; a file without his "frames" refuses only him; no Dark Thorn = no him.
// (s328 lwtears2) + his ROD frames ("rod", LoK lw4 HL_LW4_F_*) and the command lock's numbers ("lock", LoK s327 lwlock: gauge 1's %, przt
// 195..198) equal LoK's; a file without them keeps him (stage 1) with the ROD / lock off; the lock on the filled tables (gauge 1 at LV99,
// the hits into it, the unlock + its prize row), the rod hit's frames.
// (s328 lwsh) + his SUPER_HARD frames ("sh", LoK lw2 HL_LW2_F_* + 217's landed windows from his window rows) and the desperation's turn
// ranges ("sh_turn", HL_LW2_TURN) equal LoK's; a file without them keeps him (stage 1) with SUPER_HARD off; on the filled tables a
// lwsh-1 one: 217's W200 / W204 / W208 at LoK's frames, the turn ranges, the triggers of 203 / 214.
// Build + run: sh tools/sora/driver/hl_host_test.sh [out dir] [-v]   (TOTK_SORA_HL_DIR = the bake folder)
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#pragma clang diagnostic ignored "-Wunused-function"
#define SORA_HL_HOST_TABLES 1
#include "sora_heartless_core.h"
#include "sora_totk_hlbake.h"

const HlKind *lok_kind(int k);
float lok_obj_r(int k);
int lok_npax(void);
void lok_pax(int i, int out[5]);
int lok_nse_trig(void);
void lok_se_trig(int i, int out[3]);
int lok_shadow_death_se(void);
int lok_dt_ncyl(void);
void lok_dt_cyl(int i, float out[4]);
int lok_dt_nturn(void);
void lok_dt_turn(int i, int out[3]);
int lok_dt_nrv(void);
void lok_dt_rv(int i, int out[2]);
const HlAtkp *lok_dt_room_atkp(int i);
void lok_dt_lv(int out[2]);
void lok_dt_bons(int out[5]);
void lok_dt_room(float out[6]);
int lok_lw_lv(void);
int lok_lw_ncyl(void);
void lok_lw_cyl(int i, float out[4]);
int lok_lw_elem(int i);
void lok_lw_bons(int out[5]);
void lok_lw_frames(float out[23]);
void lok_lw4_frames(float out[7]);   // (s328 lwtears2)
int lok_lw_g1_pct(void);
int lok_lw_lock_przt(int r, int i);
void lok_lw2_frames(float out[33]);   // (s328 lwsh)
int lok_lw2_nturn(void);
void lok_lw2_turn(int i, int out[3]);
int lok_sp_lv(void);
int lok_sp_elem(int i);
int lok_sp_rv_slot(int slot);
void lok_sp_bons(int out[5]);
// (s325 sephtears) LoK's compiled frames of Sephiroth's mset triggers (hl_host_test.sh cuts them from sora_boss_seph*.h)
static const struct { int i, v; } LOK_SP_M[] = {
#include "hl_lok_seph_m.inc"
};

static int g_fail, g_n, g_verbose;
// a motion source for the core (every motion 60 frames, no loop, no root move)
static int t_frames(void *c, int slot) { (void)c, (void)slot; return 60; }
static int t_loop(void *c, int slot) { (void)c, (void)slot; return 0; }
static bool t_root(void *c, int slot, float c0, float c1, float d[3]) { (void)c, (void)slot, (void)c0, (void)c1, (void)d; return false; }
static bool t_root_at(void *c, int slot, float t, float p[3]) { (void)c, (void)slot, (void)t, (void)p; return false; }
static const HlMotIf T_MI = {NULL, t_frames, t_loop, t_root, t_root_at};
#define CHECK(c, ...) do { g_n++; if (!(c)) { g_fail++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static bool sph_eq(const HlSph *a, const HlSph *b) {
    return a->group == b->group && a->bone == b->bone && a->off[0] == b->off[0] && a->off[1] == b->off[1] && a->off[2] == b->off[2] && a->r == b->r;
}
static void diff_kind(int k) {
    const HlKind *t = &HL_KINDS[k], *l = lok_kind(k);
    CHECK(t->hp_pct == l->hp_pct && t->max_dmg == l->max_dmg && t->min_dmg == l->min_dmg && t->exp_pct == l->exp_pct,
          "%s enmp: %d %d %d %d vs LoK %d %d %d %d", l->name, t->hp_pct, t->max_dmg, t->min_dmg, t->exp_pct, l->hp_pct, l->max_dmg, l->min_dmg, l->exp_pct);
    CHECK(!memcmp(t->prize, l->prize, 9) && t->prize_hp_small == l->prize_hp_small && t->prize_munny_small == l->prize_munny_small, "%s przt", l->name);
    CHECK(t->guard_atkp == l->guard_atkp && sph_eq(&t->guard, &l->guard), "%s guard: atkp %d vs %d", l->name, t->guard_atkp, l->guard_atkp);
    int dse = k == HL_SHADOW ? lok_shadow_death_se() : l->death_se;
    CHECK(t->death_se == dse, "%s death SE %d vs LoK %d", l->name, t->death_se, dse);
    for (int i = 0; i < l->nwin; i++)
        CHECK(!memcmp(&t->win[i], &l->win[i], sizeof(HlWin)), "%s window %d: %d %d..%d atkp %d g%d sub %d vs LoK %d %d..%d atkp %d g%d sub %d", l->name, i,
              t->win[i].slot, t->win[i].f0, t->win[i].f1, t->win[i].atkp, t->win[i].group, t->win[i].sub, l->win[i].slot, l->win[i].f0,
              l->win[i].f1, l->win[i].atkp, l->win[i].group, l->win[i].sub);
    for (int i = 0; i < l->natkp; i++)
        CHECK(!memcmp(&t->atkp[i], &l->atkp[i], sizeof(HlAtkp)), "%s atkp row %d: id %d power %d react %d refl %d type %d el %d int %d sub %d vs LoK id %d power %d react %d refl %d type %d el %d int %d sub %d",
              l->name, i, t->atkp[i].id, t->atkp[i].power, t->atkp[i].react, t->atkp[i].refl, t->atkp[i].type, t->atkp[i].element, t->atkp[i].interval, t->atkp[i].sub,
              l->atkp[i].id, l->atkp[i].power, l->atkp[i].react, l->atkp[i].refl, l->atkp[i].type, l->atkp[i].element, l->atkp[i].interval, l->atkp[i].sub);
    for (int i = 0; i < l->nsph; i++)
        CHECK(sph_eq(&t->sph[i], &l->sph[i]), "%s sphere %d: g%d bone %d (%.0f %.0f %.0f) r%.0f vs LoK g%d bone %d (%.0f %.0f %.0f) r%.0f", l->name, i,
              t->sph[i].group, t->sph[i].bone, t->sph[i].off[0], t->sph[i].off[1], t->sph[i].off[2], t->sph[i].r, l->sph[i].group, l->sph[i].bone,
              l->sph[i].off[0], l->sph[i].off[1], l->sph[i].off[2], l->sph[i].r);
    CHECK(t->nshock == l->nshock, "%s shock count", l->name);
    if (l->nshock) CHECK(!memcmp(t->shock, l->shock, sizeof(HlShock)), "%s shock: %d @%d fx %d vs LoK %d @%d fx %d", l->name, t->shock->slot, t->shock->frame,
                         t->shock->fx, l->shock->slot, l->shock->frame, l->shock->fx);
    CHECK(HLB.obj_r[k] == lok_obj_r(k), "%s OBJ r %.0f vs LoK %.0f", l->name, HLB.obj_r[k], lok_obj_r(k));
    // the unchanged (compiled) fields stay LoK's
    CHECK(t->enmp == l->enmp && t->przt == l->przt && t->atk_r == l->atk_r && t->body_r == l->body_r && t->turn == l->turn && t->run_slot == l->run_slot,
          "%s compiled fields", l->name);
}

int main(int argc, char **argv) {
    for (int k = 1; k < argc; k++) g_verbose |= !strcmp(argv[k], "-v");
    // 1. with the switch the core's data numbers are 0 before the load (KH2FREE: nothing of LoK's KH2 numbers in Tears' object)
    for (int k = 0; k < HL_NKINDS; k++) {
        const HlKind *t = &HL_KINDS[k];
        CHECK(!t->hp_pct && !t->max_dmg && !t->death_se && !t->guard_atkp && !t->win[0].slot && !t->atkp[0].id && !t->sph[0].r, "%s not 0 before the load", t->name);
    }
    CHECK(!HL_DTHORN_CYL[0].r && !HL_DT_TURN[0].slot && !HL_DT_RV[0].atkp && !HL_DT_ROOM_ATKP[0].id && !HL_DT_KH2_LV && !HL_DT_KH2_FIRST &&
          !BSS_REW[BSS_DTHORN].hp && !BSS_REW[BSS_DTHORN].item1 && !HL_DT_ROOM_SPAWN && !HL_CH_REST_Y && !HL_DT_SPIN_ON && !HL_DT_SPIN_OFF &&
          !HL_DT_HOLD_T1, "Dark Thorn's own numbers not 0 before the load");
    // (s327 seplw) Lingering Will's last rows (LoK lw2 / lw4: the super sword's, the ROD script attack's, his cylinder) 0 too
    CHECK(!HL_LW_CYL[0].r && !HL_LW_WIN[HL_LW_NWIN - 1].slot && !HL_LW_ATKP[HL_LW_NATKP - 1].id && !HL_LW_SPH[HL_LW_NSPH - 1].r,
          "Lingering Will's lw2 / lw4 rows not 0 before the load");
    // (s328 lwtears2) his ROD frames + the lock's numbers 0 too (LoK lw4 / s327 lwlock)
    {
        bool z = !HL_LW_G1_PCT[0];
        for (int i = 0; i < HL_LW4_NF; i++) z = z && !g_hl_lw4_f[i];
        for (int r = 0; r < 4; r++) for (int i = 0; i < 9; i++) z = z && !HL_LW_LOCK_PRZT[r][i];
        CHECK(z, "Lingering Will's ROD frames / lock numbers not 0 before the load");
        // (s328 lwsh) his SUPER_HARD frames + turn rows 0 too (LoK lw2)
        bool zs = true;
        for (int i = 0; i < HL_LW2_NF; i++) zs = zs && !g_hl_lw2_f[i];
        for (int i = 0; i < HL_LW2_NTURN; i++) zs = zs && !HL_LW2_TURN[i].slot && !HL_LW2_TURN[i].f1;
        CHECK(zs, "Lingering Will's SUPER_HARD frames / turn rows not 0 before the load");
    }
    // 2. a bad file refuses every kind (and fills nothing)
    const char *bad = "{\"format\": 1, \"kinds\": {\"shadow\": {\"hp_pct\": 50, \"win\": [[1, 2]]}}}";
    CHECK(hlb_parse(bad, strlen(bad)) == 0 && !HLB.ok[0] && !HL_KINDS[0].hp_pct, "bad file: %s", HLB.why[0]);
    CHECK(hlb_parse("{\"format\": 2}", 13) == 0, "format 2 refused");
    // 3. the bake
    const char *d = getenv("TOTK_SORA_HL_DIR");
    char p[600];
    snprintf(p, sizeof p, "%s/kh2_heartless.json", d && *d ? d : "build/hldata");
    int good = hlb_load(p);
    CHECK(good == HLB_NWANT, "%s: %d kinds (%s / %s / %s / %s / %s / %s)", p, good, HLB.why[0], HLB.why[1], HLB.why[2], HLB.why[3], HLB.why[4], HLB.why[5]);
    for (int k = 0; k < HLB_NKINDS; k++) diff_kind(k);
    // the glue rows: every LoK HL_PAX row of these kinds is in the bake with LoK's numbers (the bake has all records: LoK listed the
    // ones its triggers / acts start, so the same lookups give the same rows)
    int nall = lok_npax(), np = nall, seen = 0;   // (s325 lwtears: the loop runs over all LoK rows; np = the rows of Tears' kinds)
    for (int i = 0; i < nall; i++) {
        int r[5];
        lok_pax(i, r);
        if (r[0] >= HLB_NKINDS || !HLB_NAME[r[0]]) { np--; continue; }   // (LoK's later bosses: not in Tears)
        const HlbPax *x = hlb_pax(r[0], r[1]);
        CHECK(x && x->bone == r[2] && x->flags == r[3] && x->se == r[4], "PAX kind %d element %d: %s", r[0], r[1], x ? "differs" : "missing");
        seen++;
    }
    CHECK(seen == np && seen == 18 + 31 + 53 + 52, "LoK PAX rows of the six kinds: %d of %d (18 Heartless + 31 Dark Thorn + 53 Sephiroth + 52 Lingering Will)",
          seen, np);   // (s327 seplw: + LoK lw3 / lw4's Lingering Will rows)
    CHECK(HLB.nse_trig == lok_nse_trig(), "the Shadow's SE triggers: %d vs LoK %d", HLB.nse_trig, lok_nse_trig());
    for (int i = 0; i < lok_nse_trig(); i++) {
        int r[3];
        lok_se_trig(i, r);
        bool f = false;
        for (int j = 0; j < HLB.nse_trig && !f; j++) f = HLB.se_trig[j].slot == r[0] && HLB.se_trig[j].frame == r[1] && HLB.se_trig[j].se == r[2];
        CHECK(f, "LoK's Shadow SE trigger %d @%d se %d not in the bake", r[0], r[1], r[2]);
    }
    // 4. (s324 dttears) Dark Thorn's own numbers = LoK's (the turn rows as a set: the bake lists them in mset order)
    CHECK(lok_dt_ncyl() == 1, "LoK's cylinder count %d", lok_dt_ncyl());
    for (int i = 0; i < lok_dt_ncyl(); i++) {
        float l[4];
        lok_dt_cyl(i, l);
        CHECK(HL_DTHORN_CYL[i].group == l[0] && HL_DTHORN_CYL[i].ph == l[1] && HL_DTHORN_CYL[i].r == l[2] && HL_DTHORN_CYL[i].h == l[3],
              "cylinder %d: g%d ph %.0f r %.0f h %.0f vs LoK g%.0f ph %.0f r %.0f h %.0f", i, HL_DTHORN_CYL[i].group, HL_DTHORN_CYL[i].ph,
              HL_DTHORN_CYL[i].r, HL_DTHORN_CYL[i].h, l[0], l[1], l[2], l[3]);
    }
    for (int i = 0; i < lok_dt_nturn(); i++) {
        int l[3];
        lok_dt_turn(i, l);
        bool f = false;
        for (int j = 0; j < (int)(sizeof HL_DT_TURN / sizeof *HL_DT_TURN) && !f; j++)
            f = HL_DT_TURN[j].slot == l[0] && HL_DT_TURN[j].f0 == l[1] && HL_DT_TURN[j].f1 == l[2];
        CHECK(f, "LoK's turn row %d %d..%d not in the bake", l[0], l[1], l[2]);
    }
    int nrv = 0;
    for (int i = 0; i < lok_dt_nrv(); i++) {
        int l[2];
        lok_dt_rv(i, l);
        nrv += HL_DT_RV[i].atkp == l[0] && HL_DT_RV[i].add == l[1];
        if (g_verbose && (HL_DT_RV[i].atkp != l[0] || HL_DT_RV[i].add != l[1]))
            printf("rv row %d: %d +%d vs LoK %d +%d\n", i, HL_DT_RV[i].atkp, HL_DT_RV[i].add, l[0], l[1]);
    }
    CHECK(nrv == lok_dt_nrv() && nrv == 118, "revenge rows: %d of LoK's %d equal", nrv, lok_dt_nrv());
    CHECK(hl_dt_rv_of(129) == 24 && hl_dt_rv_of(250) == 32 && hl_dt_rv_of(1) == 0, "revenge adds through the core: 129 +%d, 250 +%d", hl_dt_rv_of(129), hl_dt_rv_of(250));
    for (int i = 0; i < 2; i++)
        CHECK(!memcmp(&HL_DT_ROOM_ATKP[i], lok_dt_room_atkp(i), sizeof(HlAtkp)), "room atkp row %d: id %d power %d int %d vs LoK id %d power %d int %d", i,
              HL_DT_ROOM_ATKP[i].id, HL_DT_ROOM_ATKP[i].power, HL_DT_ROOM_ATKP[i].interval, lok_dt_room_atkp(i)->id, lok_dt_room_atkp(i)->power,
              lok_dt_room_atkp(i)->interval);
    int lv[2], bo[5];
    lok_dt_lv(lv), lok_dt_bons(bo);
    CHECK(HL_DT_KH2_LV == lv[0] && HL_DT_KH2_FIRST == lv[1], "KH2 level pair %d / %d vs LoK %d / %d", HL_DT_KH2_LV, HL_DT_KH2_FIRST, lv[0], lv[1]);
    CHECK(hl_dt_level(1) == 12 && hl_dt_level(20) == 25 && hl_dt_level(99) == 99, "the level rule: LV1 -> %d, LV20 -> %d", hl_dt_level(1), hl_dt_level(20));
    const BssReward *br = &BSS_REW[BSS_DTHORN];
    CHECK(br->hp == bo[0] && br->mp == bo[1] && br->drive == bo[2] && br->item1 == bo[3] && br->item2 == bo[4],
          "Get Bonus: HP +%d MP +%d Drive +%d items %d / %d vs LoK +%d +%d +%d %d / %d", br->hp, br->mp, br->drive, br->item1, br->item2, bo[0], bo[1], bo[2], bo[3], bo[4]);
    uint16_t bab[2];
    CHECK(bss_abilities(bss_bit(BSS_DTHORN), bab, 2) == 1 && bab[0] == 273, "the reward's ability (Retaliating Slash 273)");
    float rm[6];
    lok_dt_room(rm);
    CHECK(HL_DT_ROOM_SPAWN == rm[0] && HL_CH_REST_Y == rm[1] && HL_DT_SPIN_ON == rm[2] && HL_DT_SPIN_OFF == rm[3] && HL_DT_HOLD_T1 == rm[4] &&
          HL_DT_SPIN_IV == rm[5], "room: spawn %.0f, chandelier %.0f, spin %.0f..%.0f, ride %.0f, interval %.0f vs LoK %.0f %.0f %.0f..%.0f %.0f %.0f",
          HL_DT_ROOM_SPAWN, HL_CH_REST_Y, HL_DT_SPIN_ON, HL_DT_SPIN_OFF, HL_DT_HOLD_T1, HL_DT_SPIN_IV, rm[0], rm[1], rm[2], rm[3], rm[4], rm[5]);
    // 4a. (s325 lwtears) Lingering Will's own numbers = LoK's
    {
        CHECK(HL_LW_LV == lok_lw_lv() && HL_LW_LV == 99, "his level %d vs LoK %d", HL_LW_LV, lok_lw_lv());
        for (int i = 0; i < 7; i++) CHECK(HL_LW_ELEM[i] == lok_lw_elem(i), "element byte %d: %d vs LoK %d", i, HL_LW_ELEM[i], lok_lw_elem(i));
        CHECK(hl_lw_elem_rate(1) == 50 && hl_lw_elem_rate(0) == 100, "the element rates through the core: physical %d, fire %d", hl_lw_elem_rate(0), hl_lw_elem_rate(1));
        int lb[5];
        lok_lw_bons(lb);
        const BssReward *r = &BSS_REW[BSS_LW];
        CHECK(r->hp == lb[0] && r->mp == lb[1] && r->drive == lb[2] && r->item1 == lb[3] && r->item2 == lb[4] && r->drive == 1,
              "his Get Bonus: HP +%d MP +%d Drive +%d items %d / %d vs LoK +%d +%d +%d %d / %d", r->hp, r->mp, r->drive, r->item1, r->item2, lb[0], lb[1], lb[2], lb[3], lb[4]);
        CHECK(bss_drive_ups(bss_bit(BSS_LW)) == 1 && bss_drive_ups(bss_bit(BSS_DTHORN)) == 0, "Drive ups: Lingering Will %d, Dark Thorn %d", bss_drive_ups(bss_bit(BSS_LW)),
              bss_drive_ups(bss_bit(BSS_DTHORN)));
        float lf[23];
        lok_lw_frames(lf);
        const float tf[23] = {HL_LW_F_HS_R0, HL_LW_F_HS_R1, HL_LW_F_HS_T1, HL_LW_F_SW_A0, HL_LW_F_SW_A1, HL_LW_F_SW_B0, HL_LW_F_SW_B1, HL_LW_F_SW_C0,
                              HL_LW_F_SW_C1, HL_LW_F_WHIP0, HL_LW_F_WHIP1, HL_LW_F_KN1_0, HL_LW_F_KN1_1, HL_LW_F_KN2_0, HL_LW_F_KN2_1, HL_LW_F_KN3_0,
                              HL_LW_F_KN3_1, HL_LW_F_JAB_A0, HL_LW_F_JAB_A1, HL_LW_F_JAB_B0, HL_LW_F_JAB_B1, HL_LW_F_JAB_C0, HL_LW_F_JAB_C1};
        for (int i = 0; i < 23; i++) CHECK(tf[i] == lf[i], "his frame %d: %.0f vs LoK %.0f", i, tf[i], lf[i]);
        // (s328 lwtears2, LoK lw4 + s327 lwlock) his ROD frames, gauge 1's %, the lock's 4 prize rows = LoK's
        CHECK(HLB.lw_rod && HLB.lw_lock, "rod %d (%s), lock %d (%s) read", HLB.lw_rod, HLB.lw_rod_why, HLB.lw_lock, HLB.lw_lock_why);
        float l4[7];
        lok_lw4_frames(l4);
        const float t4[7] = {HL_LW4_F_R1_0, HL_LW4_F_R1_1, HL_LW4_F_T1, HL_LW4_F_TURN0, HL_LW4_F_TURN1, HL_LW4_F_ATK0, HL_LW4_F_ATK1};
        for (int i = 0; i < 7; i++) CHECK(t4[i] == l4[i], "ROD frame %d: %.0f vs LoK %.0f", i, t4[i], l4[i]);
        CHECK(HL_LW_G1_PCT[0] == lok_lw_g1_pct() && HL_LW_G1_PCT[0] == 50, "gauge 1's %% %d vs LoK %d", HL_LW_G1_PCT[0], lok_lw_g1_pct());
        for (int r = 0; r < 4; r++)
            for (int i = 0; i < 9; i++)
                CHECK(HL_LW_LOCK_PRZT[r][i] == lok_lw_lock_przt(r, i), "przt %d byte %d: %d vs LoK %d", HL_LW5_PRZT0 + r, i, HL_LW_LOCK_PRZT[r][i], lok_lw_lock_przt(r, i));
        // (s328 lwsh, LoK lw2) his SUPER_HARD frames (23 mset triggers + 217's 10 landed-window frames) and turn rows = LoK's
        CHECK(HLB.lw_sh, "sh read (%s)", HLB.lw_sh_why);
        float l2[33];
        lok_lw2_frames(l2);
        const float t2[33] = {HL_LW2_F_KC_T1,    HL_LW2_F_214_T1,   HL_LW2_F_216_T1,   HL_LW2_F_217_R1_0, HL_LW2_F_217_R1_1, HL_LW2_F_217_R2_0,
                              HL_LW2_F_217_R2_1, HL_LW2_F_217_R3_0, HL_LW2_F_217_R3_1, HL_LW2_F_217_T1,   HL_LW2_F_218_R1_0, HL_LW2_F_218_R1_1,
                              HL_LW2_F_218_T1,   HL_LW2_F_219_R1_0, HL_LW2_F_219_R1_1, HL_LW2_F_219_T1,   HL_LW2_F_220_R1_0, HL_LW2_F_220_R1_1,
                              HL_LW2_F_220_T1,   HL_LW2_F_223_T1,   HL_LW2_F_224_R2_0, HL_LW2_F_224_R2_1, HL_LW2_F_224_T1,
                              HL_LW2_F_W200_A0,  HL_LW2_F_W200_A1,  HL_LW2_F_W200_B0,  HL_LW2_F_W200_B1,  HL_LW2_F_W204_0,   HL_LW2_F_W204_1,
                              HL_LW2_F_W208_A0,  HL_LW2_F_W208_A1,  HL_LW2_F_W208_B0,  HL_LW2_F_W208_B1};
        for (int i = 0; i < 33; i++) CHECK(t2[i] == l2[i], "SUPER_HARD frame %d: %.0f vs LoK %.0f", i, t2[i], l2[i]);
        CHECK(lok_lw2_nturn() == HL_LW2_NTURN && HL_LW2_NTURN == 18, "turn row count %d vs LoK %d", HL_LW2_NTURN, lok_lw2_nturn());
        for (int i = 0; i < lok_lw2_nturn() && i < HL_LW2_NTURN; i++) {
            int l[3];
            lok_lw2_turn(i, l);
            CHECK(HL_LW2_TURN[i].slot == l[0] && HL_LW2_TURN[i].f0 == l[1] && HL_LW2_TURN[i].f1 == l[2], "turn row %d: %d %d..%d vs LoK %d %d..%d", i,
                  HL_LW2_TURN[i].slot, HL_LW2_TURN[i].f0, HL_LW2_TURN[i].f1, l[0], l[1], l[2]);
        }
        // (s327 seplw, LoK s325 lw2) his cylinder (g29, 214's wind-up) = LoK's HL_LW_CYL
        CHECK(lok_lw_ncyl() == 1 && (int)(sizeof HL_LW_CYL / sizeof *HL_LW_CYL) == lok_lw_ncyl(), "his cylinder count %d", lok_lw_ncyl());
        for (int i = 0; i < lok_lw_ncyl(); i++) {
            float l[4];
            lok_lw_cyl(i, l);
            CHECK(HL_LW_CYL[i].group == l[0] && HL_LW_CYL[i].ph == l[1] && HL_LW_CYL[i].r == l[2] && HL_LW_CYL[i].h == l[3],
                  "his cylinder %d: g%d ph %.0f r %.0f h %.0f vs LoK g%.0f ph %.0f r %.0f h %.0f", i, HL_LW_CYL[i].group, HL_LW_CYL[i].ph,
                  HL_LW_CYL[i].r, HL_LW_CYL[i].h, l[0], l[1], l[2], l[3]);
        }
    }
    // 4b. a file whose Dark Thorn lacks "room": only Dark Thorn is refused (the Heartless stay), then the good file again
    {
        FILE *f = fopen(p, "rb");
        char *buf = NULL;
        long n = 0;
        if (f) fseek(f, 0, SEEK_END), n = ftell(f), fseek(f, 0, SEEK_SET), buf = (char *)malloc((size_t)n + 1);
        bool rd = f && buf && fread(buf, 1, (size_t)n, f) == (size_t)n;
        if (f) fclose(f);
        char *r = rd ? (buf[n] = 0, strstr(buf, "\"room\":")) : NULL;
        CHECK(r != NULL, "the bake has a \"room\" key");
        if (r) {
            memcpy(r + 1, "rooX", 4);
            int g2 = hlb_parse(buf, (size_t)n);
            // (s325 lwtears: Lingering Will needs Dark Thorn's revenge rows: he goes too)
            CHECK(g2 == HLB_NWANT - 2 && !HLB.ok[HL_DTHORN] && HLB.ok[HL_SHADOW] && !HLB.ok[HL_LWILL] && strstr(HLB.why[HL_LWILL], "dthorn"),
                  "no room: %d kinds, Dark Thorn %s (%s), Lingering Will %s (%s)", g2, HLB.ok[HL_DTHORN] ? "kept" : "refused", HLB.why[HL_DTHORN],
                  HLB.ok[HL_LWILL] ? "kept" : "refused", HLB.why[HL_LWILL]);
            memcpy(r + 1, "room", 4);
        }
        // (s328 lwtears2) no "rod" / "lock" (an older bake): he stays (stage 1), only the ROD / the lock are off, each with its why
        char *rz = rd ? strstr(buf, "\"rod\":") : NULL, *lz = rd ? strstr(buf, "\"lock\":") : NULL;
        CHECK(rz && lz, "the bake has \"rod\" + \"lock\" keys");
        if (rz && lz) {
            memcpy(rz + 1, "roX", 3), memcpy(lz + 1, "locX", 4);
            int g4 = hlb_parse(buf, (size_t)n);
            CHECK(g4 == HLB_NWANT && HLB.ok[HL_LWILL] && !HLB.lw_rod && !HLB.lw_lock && strstr(HLB.lw_rod_why, "older") && strstr(HLB.lw_lock_why, "older"),
                  "no rod / lock: %d kinds, Lingering Will %s, rod %d (%s), lock %d (%s)", g4, HLB.ok[HL_LWILL] ? "kept" : "refused", HLB.lw_rod,
                  HLB.lw_rod_why, HLB.lw_lock, HLB.lw_lock_why);
            memcpy(rz + 1, "rod", 3), memcpy(lz + 1, "lock", 4);
            // a short "rod" row: only the ROD is off
            char *q = strchr(rz, ','), save[16];   // "[2, 38, ..." -> the second number blanked = 4 numbers
            while (q && *q && (*q < '0' || *q > '9')) q++;
            if (q && *q) {
                memcpy(save, q, sizeof save);
                for (char *d = q; *d >= '0' && *d <= '9'; d++) *d = ' ';
                int g5 = hlb_parse(buf, (size_t)n);
                CHECK(g5 == HLB_NWANT && HLB.ok[HL_LWILL] && !HLB.lw_rod && HLB.lw_lock && strstr(HLB.lw_rod_why, "frames"),
                      "a short rod row: rod %d (%s), lock %d", HLB.lw_rod, HLB.lw_rod_why, HLB.lw_lock);
                memcpy(q, save, sizeof save);
            }
        }
        // (s328 lwsh) no "sh_turn" (an older bake, or half of one): he stays (stage 1), ROD / lock stay, only SUPER_HARD is off
        char *sz = rd ? strstr(buf, "\"sh_turn\":") : NULL;
        CHECK(sz != NULL, "the bake has a \"sh_turn\" key");
        if (sz) {
            memcpy(sz + 1, "sX", 2);
            int g6 = hlb_parse(buf, (size_t)n);
            CHECK(g6 == HLB_NWANT && HLB.ok[HL_LWILL] && !HLB.lw_sh && HLB.lw_rod && HLB.lw_lock && strstr(HLB.lw_sh_why, "older"),
                  "no sh_turn: %d kinds, Lingering Will %s, sh %d (%s), rod %d, lock %d", g6, HLB.ok[HL_LWILL] ? "kept" : "refused", HLB.lw_sh,
                  HLB.lw_sh_why, HLB.lw_rod, HLB.lw_lock);
            memcpy(sz + 1, "sh", 2);
            // a short "sh" row (its first number blanked): only SUPER_HARD is off
            char *q = strstr(buf, "\"sh\":"), save[16];
            while (q && *q && (*q < '0' || *q > '9')) q++;
            if (q && *q) {
                memcpy(save, q, sizeof save);
                for (char *d = q; *d >= '0' && *d <= '9'; d++) *d = ' ';
                int g7 = hlb_parse(buf, (size_t)n);
                CHECK(g7 == HLB_NWANT && HLB.ok[HL_LWILL] && !HLB.lw_sh && HLB.lw_rod && strstr(HLB.lw_sh_why, "frames"),
                      "a short sh row: sh %d (%s)", HLB.lw_sh, HLB.lw_sh_why);
                memcpy(q, save, sizeof save);
            }
        }
        char *fz = rd ? strstr(buf, "\"frames\":") : NULL;   // (s325 lwtears) no "frames": only Lingering Will is refused
        CHECK(fz != NULL, "the bake has a \"frames\" key");
        if (fz) {
            memcpy(fz + 1, "framX", 5);
            int g3 = hlb_parse(buf, (size_t)n);
            CHECK(g3 == HLB_NWANT - 1 && !HLB.ok[HL_LWILL] && HLB.ok[HL_DTHORN], "no frames: %d kinds, Lingering Will %s (%s)", g3,
                  HLB.ok[HL_LWILL] ? "kept" : "refused", HLB.why[HL_LWILL]);
        }
        free(buf);
        CHECK(hlb_load(p) == HLB_NWANT && HLB.ok[HL_DTHORN] && HLB.ok[HL_LWILL] && HLB.lw_rod && HLB.lw_lock && HLB.lw_sh, "the good file again (+ rod / lock / sh)");
    }
    // 4c. (s325 sephtears) Sephiroth's own numbers = LoK's: his level, element bytes, Get Bonus, every mset frame, the revenge slots
    CHECK(HL_SP_LV == lok_sp_lv() && HL_SP_LV == 80, "Sephiroth's level %d vs LoK %d", HL_SP_LV, lok_sp_lv());
    for (int i = 0; i < 7; i++) CHECK(HL_SP_ELEM[i] == lok_sp_elem(i), "element byte %d: %d vs LoK %d", i, HL_SP_ELEM[i], lok_sp_elem(i));
    lok_sp_bons(bo);
    const BssReward *sr = &BSS_REW[BSS_SEPH];
    CHECK(sr->hp == bo[0] && sr->mp == bo[1] && sr->drive == bo[2] && sr->item1 == bo[3] && sr->item2 == bo[4] && sr->drive == 1,
          "Sephiroth's Get Bonus: HP +%d MP +%d Drive +%d items %d / %d vs LoK +%d +%d +%d %d / %d", sr->hp, sr->mp, sr->drive, sr->item1, sr->item2,
          bo[0], bo[1], bo[2], bo[3], bo[4]);
    CHECK(bss_drive_ups(bss_bit(BSS_SEPH)) == 1 && bss_drive_ups(bss_bit(BSS_DTHORN)) == 0, "the Drive up of a beaten Sephiroth");
    bool mseen[HLSPM_N] = {false};
    for (size_t i = 0; i < sizeof LOK_SP_M / sizeof *LOK_SP_M; i++) {
        mseen[LOK_SP_M[i].i] = true;
        CHECK(g_hl_sp_m[LOK_SP_M[i].i] == (float)LOK_SP_M[i].v, "mset frame %d: %.0f vs LoK %d", LOK_SP_M[i].i, g_hl_sp_m[LOK_SP_M[i].i], LOK_SP_M[i].v);
    }
    for (int i = 0; i < HLSPM_N; i++) CHECK(mseen[i], "mset frame %d: not in LoK's HL_SP_M tokens", i);
    int rvd = 0;
    for (int sl = 0; sl < 400; sl++) rvd += hl_sp_rv_slot(sl) != (lok_sp_rv_slot(sl) != 0);
    CHECK(rvd == 0 && g_hl_sp_nrvs == 12, "revenge slots: %d differ from LoK's (%d slots)", rvd, g_hl_sp_nrvs);
    // 4d. a file whose Sephiroth lacks "mset": only Sephiroth is refused, then the good file again
    {
        FILE *f = fopen(p, "rb");
        char *buf = NULL;
        long n = 0;
        if (f) fseek(f, 0, SEEK_END), n = ftell(f), fseek(f, 0, SEEK_SET), buf = (char *)malloc((size_t)n + 1);
        bool rd = f && buf && fread(buf, 1, (size_t)n, f) == (size_t)n;
        if (f) fclose(f);
        char *r = rd ? (buf[n] = 0, strstr(buf, "\"mset\":")) : NULL;
        CHECK(r != NULL, "the bake has a \"mset\" key");
        if (r) {
            memcpy(r + 1, "msX", 3);
            int g2 = hlb_parse(buf, (size_t)n);
            CHECK(g2 == HLB_NKINDS - 1 && !HLB.ok[HL_SEPH] && HLB.ok[HL_DTHORN], "no mset: %d kinds, Sephiroth %s (%s)", g2, HLB.ok[HL_SEPH] ? "kept" : "refused",
                  HLB.why[HL_SEPH]);
        }
        free(buf);
        CHECK(hlb_load(p) == HLB_NKINDS && HLB.ok[HL_SEPH], "the good file again");
    }
    // 5. the core on the filled tables: LoK's HP and the claw window frames
    HlObj o;
    memset(&o, 0, sizeof o);
    float at[3] = {0, 0, 0}, tg[3] = {0, 0, 300};
    hl_spawn(&o, HL_SHADOW, at, 0, 10, 100, 1234u, &T_MI, tg);
    CHECK(o.hp_max == hl_hp_of(50, 100) && o.hp_max > 0, "Shadow HP at hp_mul 100: %d", o.hp_max);
    const HlWin *w = &HL_KINDS[HL_SHADOW].win[0];
    o.slot = w->slot, o.clock = (float)(w->f0 + 1);
    CHECK(hl_attack_window(&o) == w, "the claw window opens at frame %d of motion %d", w->f0 + 1, w->slot);
    o.clock = (float)(w->f1 + 2);
    CHECK(hl_attack_window(&o) == NULL, "closed after frame %d", w->f1);
    CHECK(hl_win_atkp(&HL_KINDS[HL_SHADOW], w) && hl_win_atkp(&HL_KINDS[HL_SHADOW], w)->power == 65, "the claw's atkp row (Power 65)");
    // (s324 dttears) Dark Thorn on the filled tables: LoK's HP at its level, its rush window and the orb's atkp row
    memset(&o, 0, sizeof o);
    int dl = hl_dt_level(1);
    hl_spawn(&o, HL_DTHORN, at, 0, dl, 100, 77u, &T_MI, tg);
    CHECK(o.used && o.hp_max == hl_hp_of(1000, 100) && o.level == dl, "Dark Thorn HP at hp_mul 100: %d, LV%d", o.hp_max, o.level);
    const HlKind *dk = &HL_KINDS[HL_DTHORN];
    CHECK(hl_atkp(dk, 412) && hl_atkp(dk, 412)->power == 100 && hl_atkp(dk, 412)->element == 4, "the dark orb's atkp 412");
    CHECK(dk->win[2].slot == 209 && dk->win[2].f0 == 16 && dk->win[2].f1 == 52 && hl_win_atkp(dk, &dk->win[2])->id == 348, "the rush window 209 16..52 atkp 348");
    // (s325 lwtears) Lingering Will on the filled tables: KH2's HP at LV99 (lvpm hp_mul 181: 1878 % -> 3400, LoK lw1), the knuckle's
    // jab window and OBJ_ATTACK's W192 at its frames, a sword window's atkp row through its SubId 1
    memset(&o, 0, sizeof o);
    hl_spawn(&o, HL_LWILL, at, 0, HL_LW_LV, 181, 99u, &T_MI, tg);
    CHECK(o.used && o.hp_max == 3400 && o.level == 99 && o.act == HLA_DT_BATTLE_START, "Lingering Will HP %d at LV%d, act %s", o.hp_max, o.level, hl_act_name(&o));
    const HlKind *lk = &HL_KINDS[HL_LWILL];
    CHECK(lk->win[10].slot == 203 && lk->win[10].f0 == 13 && hl_win_atkp(lk, &lk->win[10])->id == 1943 && hl_win_atkp(lk, &lk->win[10])->power == 100,
          "the jab window 203 13..24 atkp 1943 Power 100");
    CHECK(hl_win_atkp(lk, &lk->win[1]) && hl_win_atkp(lk, &lk->win[1])->id == 1946 && lk->win[1].sub == 1, "a SubId-1 sword window takes atkp 1946's row");
    o.slot = 203, o.clock = 13;
    CHECK(hl_lw_landed(&o, &T_MI, tg) && o.lw.w192 == 1, "the jab landed at frame 13: W192 %d", o.lw.w192);
    o.lw.w192 = 0, o.clock = 26;
    CHECK(!hl_lw_landed(&o, &T_MI, tg) && o.lw.w192 == 0, "not at frame 26");
    o.clock = 111;
    CHECK(hl_lw_landed(&o, &T_MI, tg) && o.lw.w196 == 1, "the 1944 window at 111: W196 %d", o.lw.w196);
    // (s328 lwtears2, LoK lw4 + s327 lwlock) a lwrod-1 + lwlock-1 one on the filled tables: the rod hit lands only in 213's attack
    // range (40..124, + 1), it locks Attack; gauge 1 = ceil(50 x 181 / 100) = 91 at LV99 (LoK's number); hits go to it and his HP
    // stays; a second rod hit does not stack; gauge 1 empty -> przt 198 (10 big MP, after an Attack lock), unlocked; the groups
    g_hl_lw_rod = 1, g_hl_lw_lock = 1;
    memset(&o, 0, sizeof o);
    hl_spawn(&o, HL_LWILL, at, 0, HL_LW_LV, 181, 99u, &T_MI, tg);
    g_hl_lw_rod = 0, g_hl_lw_lock = 0;
    CHECK(o.lw.rod == 1 && o.lw.lk == 1, "made with lwrod 1 + lwlock 1: rod %d lk %d", o.lw.rod, o.lw.lk);
    o.act = HL_LW4_ATK, o.slot = 213, o.lw.w216 = 1, o.lw.w220 = 0, o.clock = 39;
    hl_lw4_landed(&o);
    CHECK(!o.lw.rod_hit && !o.lw.lock, "no rod hit at frame 39 (before t17)");
    o.clock = 126;
    hl_lw4_landed(&o);
    CHECK(!o.lw.rod_hit && !o.lw.lock, "no rod hit at frame 126 (after t17 + 1)");
    o.clock = 40;
    hl_lw4_landed(&o);
    CHECK(o.lw.rod_hit && o.lw.lock && o.lw.w12 && !o.lw.wg16 && hl_lw5_groups(&o) == 2u && !(o.lw.ev4 & HLW4_LOCK_NB),
          "the rod hit at frame 40 locks Attack: lock %d W12 %d groups 0x%x", o.lw.lock, o.lw.w12, hl_lw5_groups(&o));
    CHECK(o.lw.g1_max == 91 && o.lw.g1 == 91 && o.lw.lk_orbs == 3, "gauge 1 %d / %d at LV99 (LoK 91), orbs 0x%x", o.lw.g1, o.lw.g1_max, o.lw.lk_orbs);
    CHECK(!hl_lw5_lock(&o, true) && !o.lw.wg16, "a second lock does not stack (KH2 L4593)");
    int hp0 = o.hp;
    hl_take_hit_ex(&o, &T_MI, 50, 0, 0, 0, tg, tg);
    CHECK(o.hp == hp0 && o.lw.g1 == 41 && o.lw.lk_orbs == 1, "a 50 hit goes to gauge 1 (%d left, LoK 41), HP stays %d, orb 1 gone at half (0x%x)", o.lw.g1, o.hp, o.lw.lk_orbs);
    hl_take_hit_ex(&o, &T_MI, 50, 0, 0, 0, tg, tg);
    CHECK(o.hp == hp0 && !o.lw.lock && !o.lw.w12 && hl_lw5_groups(&o) == 0u && (o.lw.lk_prz & (1 << (198 - HL_LW5_PRZT0))) &&
          HL_LW_LOCK_PRZT[198 - HL_LW5_PRZT0][6] == 10, "gauge 1 empty: unlocked, przt 198 (10 big MP), HP still %d (groups 0x%x, prz 0x%x)", o.hp,
          hl_lw5_groups(&o), o.lw.lk_prz);
    o.lw.lk_prz = 0;
    o.act = HL_LW4_MAGIC, o.lw.w216 = 0, o.lw.w220 = 1, o.clock = 125, o.lw.rod_hit = 0;
    hl_lw4_landed(&o);
    CHECK(o.lw.rod_hit && o.lw.wg16 && hl_lw5_groups(&o) == 4u, "the magic rod hit at frame 125 locks Magic: groups 0x%x", hl_lw5_groups(&o));
    // a lwlock-0 one: the rod hit is logged NOT BUILT, no lock (LoK lw4)
    g_hl_lw_rod = 1;
    memset(&o, 0, sizeof o);
    hl_spawn(&o, HL_LWILL, at, 0, HL_LW_LV, 181, 99u, &T_MI, tg);
    g_hl_lw_rod = 0;
    o.act = HL_LW4_ATK, o.slot = 213, o.lw.w216 = 1, o.clock = 60;
    hl_lw4_landed(&o);
    CHECK(o.lw.rod_hit && !o.lw.lock && (o.lw.ev4 & HLW4_LOCK_NB) && hl_lw5_groups(&o) == 0u, "lwlock 0: NOT BUILT, no lock (ev4 0x%x)", o.lw.ev4);
    // (s328 lwsh, LoK lw2) a lwsh-1 one on the filled tables: 217's landed windows (W200 18..31 / 35..46, W204 74..85, W208 92..121, LoK's
    // literals), the desperation's turn ranges (217 32..35 yes, 20 no, 244..end yes), 214's trigger 1 at 188 (the sword's six effects),
    // atk_knuckle_combo's trigger 1 at 112; a lwsh-0 one keeps stage 1 (o.lw.sh 0)
    memset(&o, 0, sizeof o);
    hl_spawn(&o, HL_LWILL, at, 0, HL_LW_LV, 181, 99u, &T_MI, tg);
    CHECK(o.lw.sh == 0, "made with lwsh 0: stage 1 (sh %d)", o.lw.sh);
    g_hl_lw_sh = 1;
    memset(&o, 0, sizeof o);
    hl_spawn(&o, HL_LWILL, at, 0, HL_LW_LV, 181, 99u, &T_MI, tg);
    g_hl_lw_sh = 0;
    CHECK(o.lw.sh == 1, "made with lwsh 1: sh %d", o.lw.sh);
    {
        static const struct { float c; int w200, w204, w208; } LD[] = {{17, 0, 0, 0}, {18, 1, 0, 0}, {31, 1, 0, 0}, {32, 0, 0, 0}, {35, 1, 0, 0},
                                                                        {46, 1, 0, 0}, {47, 0, 0, 0}, {73, 0, 0, 0}, {74, 0, 1, 0}, {85, 0, 1, 0},
                                                                        {86, 0, 0, 0}, {92, 0, 0, 1}, {107, 0, 0, 1}, {121, 0, 0, 1}, {122, 0, 0, 0}};
        for (size_t i = 0; i < sizeof LD / sizeof *LD; i++) {
            o.slot = 217, o.clock = LD[i].c, o.lw.w200 = o.lw.w204 = o.lw.w208 = 0;
            hl_lw2_landed(&o);
            CHECK(o.lw.w200 == LD[i].w200 && o.lw.w204 == LD[i].w204 && o.lw.w208 == LD[i].w208, "217 frame %.0f landed: W200 %d W204 %d W208 %d (LoK %d %d %d)",
                  LD[i].c, o.lw.w200, o.lw.w204, o.lw.w208, LD[i].w200, LD[i].w204, LD[i].w208);
        }
        o.slot = 218, o.clock = 20, o.lw.w200 = 0;
        hl_lw2_landed(&o);
        CHECK(!o.lw.w200, "no W200 off 217");
        static const struct { int slot; float c; bool turn; } TU[] = {{217, 20, false}, {217, 33, true}, {217, 300, true}, {214, 183, true},
                                                                      {214, 100, false}, {223, 100, true}, {223, 101, false}, {222, 2, false}};
        for (size_t i = 0; i < sizeof TU / sizeof *TU; i++) {
            o.act = HLA_LW_SUPER_SWORD, o.lw.warp = 0, o.slot = TU[i].slot, o.clock = TU[i].c, o.face = 0;
            float far[3] = {o.pos[0] + 500.0f, o.pos[1], o.pos[2] - 500.0f};   // (behind his right: he turns when a range says so)
            hl_lw2_frame1(&o, far);
            CHECK((o.face != 0) == TU[i].turn, "motion %d frame %.0f: turn %d (LoK %d)", TU[i].slot, TU[i].c, o.face != 0, TU[i].turn);
        }
        o.clock = 188;
        CHECK(hl_lw2_trig(&o, HL_LW2_F_214_T1) && !hl_lw2_trig(&o, HL_LW2_F_KC_T1), "214's trigger 1 at 188");
        o.clock = 112.5f;
        CHECK(hl_lw2_trig(&o, HL_LW2_F_KC_T1) && hl_lw2_rng(&o, HL_LW2_F_217_R3_0, HL_LW2_F_217_R3_1) == false, "203's trigger 1 at 112 (112.5)");
    }
    // (s325 sephtears) Sephiroth on the filled tables: LoK's level + HP, his spin slash's sub windows on atkp 1144's row, his shots' rows
    memset(&o, 0, sizeof o);
    hl_spawn(&o, HL_SEPH, at, 0, HL_SP_LV, 100, 99u, &T_MI, tg);
    CHECK(o.used && o.hp_max == hl_hp_of(2000, 100) && o.level == 80, "Sephiroth HP at hp_mul 100: %d, LV%d", o.hp_max, o.level);
    const HlKind *sk = &HL_KINDS[HL_SEPH];
    CHECK(sk->win[3].slot == 201 && sk->win[3].sub == 3 && hl_win_atkp(sk, &sk->win[3]) && hl_win_atkp(sk, &sk->win[3])->id == 1144 &&
          hl_win_atkp(sk, &sk->win[3])->power == 100, "the spin slash's 4th window (sub 3) -> atkp 1144's row");
    CHECK(sk->win[13].slot == 162 && hl_win_atkp(sk, &sk->win[13])->id == 1221, "the slide 162's window atkp 1221");
    CHECK(hl_atkp(sk, 1182) && hl_atkp(sk, 1182)->interval == 60 && hl_atkp(sk, 1697) && hl_atkp(sk, 1697)->power == 0, "the fire wall pillar 1182 + the Angel 1697");
    if (g_verbose) printf("bake %s\n", p);
    printf("hl_host_test: %d checks, %d failed: %s\n", g_n, g_fail, g_fail ? "FAIL" : "PASS");
    return g_fail != 0;
}
