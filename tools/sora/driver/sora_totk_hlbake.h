// Sora in TotK (Tears of the Keyblade), s324 hltears: the KH2 Heartless numbers from the install's bake of the player's own KH2
// (sora-data/heartless/kh2_heartless.json, tools/sora/kh2bake/hl_bake.py) into Legend of Kairi's Heartless core, compiled here with
// SORA_HL_HOST_TABLES (sw-a41 runtime/sora_heartless_core.h: its KH2 data-file numbers are 0 in Tears, the KH2FREE rule, as
// sora_totk_party.h does for the party core). Pure C (no game call): included by sora_totk_heartless.h and the host test
// (hl_host_test.c, which checks every number against LoK's compiled core, hl_host_lok.c).
// What it fills, per kind (Shadow, Soldier, Large Body; s324 dttears: + Dark Thorn, LoK's boss1-3):
//   HL_KINDS[k]: hp_pct, max_dmg, min_dmg, exp_pct (enmp), prize[9] + prize_hp_small / _munny_small (przt), guard_atkp + guard
//   (coll GUARD), death_se (PAX record 2's SE); win / atkp / sph rows (row COUNTS stay the core's: the file must have the same);
//   the Large Body's shock slot / frame / effect (mset frame trigger 1). Glue-side rows (LoK sora_heartless.h, compiled there):
//   HLB.obj_r (HL_OBJ_R), HLB.pax (HL_PAX), HLB.se_trig (HL_SE_TRIG: the Shadow's play-SE triggers).
// (s324 dttears) Dark Thorn's own numbers past those (LoK sora_boss_core.h / _room.h / sora_bosssave.h, SORA_HL_HOST_TABLES):
//   HL_DTHORN_CYL ("cyl"), HL_DT_TURN ("turn"), HL_DT_RV ("rv": the non-zero ones, at most the core's count), HL_DT_ROOM_ATKP
//   ("room_atkp"), g_hl_dt_kh2_lv / _first ("lv"), BSS_REW[BSS_DTHORN] hp / mp / drive / item1 / item2 ("bons"), g_hl_dt_room_n
//   ("room": spawn distance, chandelier height, spin on / off, the ride's start). A file without them = no Dark Thorn (refused).
// (s325 lwtears) + KH2 FM Lingering Will (LoK s324 lw1, HL_LWILL = kind 5; Sephiroth, kind 4, is not in Tears: never read): his
//   Heartless fields + g_hl_lw_lv ("lv": enmp 244's level), HL_LW_ELEM ("elem": its 7 element bytes), BSS_REW[BSS_LW] ("bons": Drive +1),
//   g_hl_lw_f ("frames": the mset triggers his acts test, LoK sora_boss_lw.h HL_LW_F_*). His revenge counts Sora's atkp rows through
//   Dark Thorn's "rv" (LoK's one HL_DT_RV for every boss): no Dark Thorn in the file = no Lingering Will either (refused, why logged).
// (s325 sephtears) KH2 FM Sephiroth's own numbers past those (LoK sora_boss_seph.h / _seph2.h / sora_bosssave.h, SORA_HL_HOST_TABLES,
//   tools/sora/kh2bake/hl_bake_seph.py): g_hl_sp_lv ("lv": his fight's BattleLevel), HL_SP_ELEM ("elem": enmp 140's element bytes),
//   BSS_REW[BSS_SEPH] ("bons"), g_hl_sp_m ("mset": his mset trigger frames, HLSPM_* order), g_hl_sp_rvs ("rvs": the slots with the
//   revenge trigger 28, at the core's HL_DT_RV_FRAME). A file without them = no Sephiroth (refused). His windows' sub ids 1..6 share
//   atkp 1144's row (the core's hl_win_atkp: id + sub, else the id's row): the window check below takes either, as the core does.
// (s328 lwtears2) + Lingering Will's ROD + command lock numbers (LoK lw4 / s327 lwlock, SORA_HL_HOST_TABLES): g_hl_lw4_f ("rod": motion
//   213's mset triggers, LoK sora_boss_lw4.h HL_LW4_F_*), HL_LW_G1_PCT + HL_LW_LOCK_PRZT ("lock": enmp 244 health[1], przt 195..198,
//   LoK sora_boss_lw5.h). OPTIONAL: a file without them (an older bake) keeps Lingering Will (stage 1) and only HLB.lw_rod / lw_lock
//   stay false (+ why): the glue then refuses the keys TOTK_SORA_LWROD / TOTK_SORA_LWLOCK (never a ROD / lock on 0 frames / 0 HP).
// (s328 lwsh) + Lingering Will's SUPER_HARD frames (LoK s325 lw2, SORA_HL_HOST_TABLES): g_hl_lw2_f ("sh": the mset triggers of
//   atk_knuckle_combo + atk_super_sword, LoK sora_boss_lw2.h HL_LW2_F_*) and HL_LW2_TURN ("sh_turn": the desperation's range triggers
//   22). OPTIONAL as "rod": a file without them keeps him (stage 1) and only HLB.lw_sh stays false (+ why): the glue then refuses the
//   key TOTK_SORA_LWSH (never a desperation on 0 frames). 217's landed windows read HL_LW_WIN (his window rows, checked here too).
// A kind whose rows are missing / of another shape / fail the checks is refused (hlb_ok[k] false + why): never a half-filled kind.
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wunused-function"   // (bss_write: LoK's sidecar line; Tears writes its own JSON key)
#include "sora_bosssave.h"   // (s324 dttears: LoK's boss reward table BSS_REW, filled from the bake's "bons"; pure)
#pragma clang diagnostic pop

#define HLB_NKINDS 6            // Shadow, Soldier, Large Body, Dark Thorn, Sephiroth, Lingering Will (HL_* 0..5; s325 sephtears + lwtears 4 -> 6)
#define HLB_NWANT 6             // (s325 lwtears / sephtears, merged s327) the kinds a Tears bake has (all six)
#define HLB_PAX 128             // (s324 dttears: 40 -> 64, Dark Thorn's a.us has 61 PAX records; s327 seplw: 128, Lingering Will's has 117)
#define HLB_SETRIG 16
#define HLB_FORMAT 1
static const char *const HLB_NAME[HLB_NKINDS] = {"shadow", "soldier", "lbody", "dthorn", "seph", "lwill"};   // (= HL_KINDS[k].file, the JSON's kind keys)
_Static_assert(HL_DTHORN == 3 && HL_SEPH == 4 && HL_LWILL == 5 && HL_NKINDS == HLB_NKINDS, "the core's kinds moved: HLB_NAME");
typedef struct { int16_t el, bone; uint16_t flags; int se; } HlbPax;   // (LoK HlPax without the kind)
typedef struct { int16_t slot, frame; int se; } HlbSeTrig;
static struct {
    bool ok[HLB_NKINDS];
    char why[HLB_NKINDS][96];
    float obj_r[HLB_NKINDS];
    HlbPax pax[HLB_NKINDS][HLB_PAX];
    int npax[HLB_NKINDS];
    HlbSeTrig se_trig[HLB_SETRIG];   // (the Shadow's)
    int nse_trig;
    bool lw_rod, lw_lock;            // (s328 lwtears2) Lingering Will's "rod" / "lock" rows read (optional; why when not)
    char lw_rod_why[64], lw_lock_why[64];
    bool lw_sh;                      // (s328 lwsh) his "sh" + "sh_turn" rows read (optional; why when not)
    char lw_sh_why[80];
} HLB;

// ---- a tiny reader for the bake's own JSON (hl_bake.py json.dumps(indent=1, sort_keys=True)): no strings with braces, keys unique
// inside a kind object
static const char *hlb_match(const char *p, const char *end) {   // p at '{' or '[' -> its closing one (NULL = none)
    int d = 0;
    bool str = false;
    for (; p < end; p++) {
        if (str) { if (*p == '\\' && p + 1 < end) p++; else if (*p == '"') str = false; continue; }
        if (*p == '"') str = true;
        else if (*p == '{' || *p == '[') d++;
        else if ((*p == '}' || *p == ']') && --d == 0) return p;
    }
    return NULL;
}
static const char *hlb_key(const char *b, const char *end, const char *key) {   // -> the value after "key": in [b, end)
    char k[48];
    snprintf(k, sizeof k, "\"%s\":", key);
    size_t n = strlen(k);
    for (const char *p = b; p && p + n <= end; p++) {
        p = memchr(p, '"', (size_t)(end - p));
        if (!p || p + n > end) return NULL;
        if (!memcmp(p, k, n)) {
            p += n;
            while (p < end && (*p == ' ' || *p == '\n' || *p == '\r' || *p == '\t')) p++;
            return p < end ? p : NULL;
        }
    }
    return NULL;
}
// the integers of the value at p (a number, null = none, or an array of numbers / arrays, flattened) -> count, -1 = bad
static int hlb_ints(const char *p, const char *end, long *out, int max) {
    if (!p) return -1;
    if (!strncmp(p, "null", 4)) return 0;
    const char *e = *p == '[' ? hlb_match(p, end) : NULL;
    if (*p == '[' && !e) return -1;
    const char *q = *p == '[' ? p + 1 : p, *stop = e ? e : end;
    int n = 0;
    while (q < stop) {
        if (*q == '-' || (*q >= '0' && *q <= '9')) {
            char *nx;
            long v = strtol(q, &nx, 10);
            if (nx == q || n >= max) return -1;
            out[n++] = v, q = nx;
            if (!e) return n;   // (a lone number)
        } else if (*q == '[' || *q == ']' || *q == ',' || *q == ' ' || *q == '\n' || *q == '\r' || *q == '\t') q++;
        else return -1;   // (a string / float / object where numbers belong)
    }
    return e ? n : -1;
}
static bool hlb_fail(int k, const char *why, const char *what) {
    snprintf(HLB.why[k], sizeof HLB.why[k], "%s %s", why, what);
    return false;
}
static bool hlb_i16(long v) { return v >= -32768 && v <= 32767; }
#define HLB_NA(a) ((int)(sizeof(a) / sizeof *(a)))

// (s324 dttears) Dark Thorn's numbers past the Heartless fields: all read and checked first, then committed (-> false + why)
static bool hlb_dthorn(int k, const char *b, const char *e) {
    long cy[4 * 4], tu[3 * 16], rv[2 * 160], ra[8 * 2], lv[2], bo[5], rm[5];
    int ncy = hlb_ints(hlb_key(b, e, "cyl"), e, cy, HLB_NA(cy)), ntu = hlb_ints(hlb_key(b, e, "turn"), e, tu, HLB_NA(tu));
    int nrv = hlb_ints(hlb_key(b, e, "rv"), e, rv, HLB_NA(rv)), nra = hlb_ints(hlb_key(b, e, "room_atkp"), e, ra, HLB_NA(ra));
    if (ncy != 4 * HLB_NA(HL_DTHORN_CYL)) return hlb_fail(k, "cylinder rows differ from the core's count:", "cyl");
    if (ntu != 3 * HLB_NA(HL_DT_TURN)) return hlb_fail(k, "turn rows differ from the core's count:", "turn");
    if (nrv < 2 || nrv % 2 || nrv / 2 > HLB_NA(HL_DT_RV)) return hlb_fail(k, "bad / too many rows in", "rv");
    if (nra != 8 * HLB_NA(HL_DT_ROOM_ATKP)) return hlb_fail(k, "room atkp rows differ from the core's count:", "room_atkp");
    if (hlb_ints(hlb_key(b, e, "lv"), e, lv, 2) != 2 || lv[0] < 1 || lv[0] > 99 || lv[1] < 1 || lv[1] > 99) return hlb_fail(k, "no 2 levels in", "lv");
    if (hlb_ints(hlb_key(b, e, "bons"), e, bo, 5) != 5) return hlb_fail(k, "no 5 numbers in", "bons");
    for (int i = 0; i < 5; i++) if (bo[i] < 0 || bo[i] > (i < 3 ? 255 : 65535)) return hlb_fail(k, "out of range:", "bons");
    if (hlb_ints(hlb_key(b, e, "room"), e, rm, 5) != 5) return hlb_fail(k, "no 5 numbers in", "room");
    for (int i = 0; i < 5; i++) if (rm[i] <= 0 || rm[i] > 100000) return hlb_fail(k, "out of range:", "room");
    for (int i = 0; i < ncy / 4; i++) if (!hlb_i16(cy[4 * i]) || cy[4 * i + 2] <= 0 || cy[4 * i + 3] <= 0) return hlb_fail(k, "bad row in", "cyl");
    for (int i = 0; i < ntu; i++) if (!hlb_i16(tu[i])) return hlb_fail(k, "out of range:", "turn");
    for (int i = 0; i < ntu / 3; i++) if (tu[3 * i] <= 0 || tu[3 * i + 2] < tu[3 * i + 1]) return hlb_fail(k, "bad row in", "turn");
    for (int i = 0; i < nrv / 2; i++) if (rv[2 * i] <= 0 || rv[2 * i] > 65535 || rv[2 * i + 1] <= 0 || rv[2 * i + 1] > 255) return hlb_fail(k, "bad row in", "rv");
    for (int i = 0; i < nra; i++) if (!hlb_i16(ra[i])) return hlb_fail(k, "out of range:", "room_atkp");
    for (int i = 0; i < nra / 8; i++) if (ra[8 * i] <= 0) return hlb_fail(k, "bad row in", "room_atkp");
    // ---- all read: commit
    for (int i = 0; i < ncy / 4; i++) HL_DTHORN_CYL[i] = (HlCyl){(int16_t)cy[4 * i], (float)cy[4 * i + 1], (float)cy[4 * i + 2], (float)cy[4 * i + 3]};
    for (int i = 0; i < ntu / 3; i++) HL_DT_TURN[i].slot = (int16_t)tu[3 * i], HL_DT_TURN[i].f0 = (int16_t)tu[3 * i + 1], HL_DT_TURN[i].f1 = (int16_t)tu[3 * i + 2];
    memset(HL_DT_RV, 0, sizeof HL_DT_RV);
    for (int i = 0; i < nrv / 2; i++) HL_DT_RV[i].atkp = (uint16_t)rv[2 * i], HL_DT_RV[i].add = (uint8_t)rv[2 * i + 1];
    for (int i = 0; i < nra / 8; i++)
        HL_DT_ROOM_ATKP[i] = (HlAtkp){(int16_t)ra[8 * i], (int16_t)ra[8 * i + 1], (int16_t)ra[8 * i + 2], (int16_t)ra[8 * i + 3], (int16_t)ra[8 * i + 4],
                                      (int16_t)ra[8 * i + 5], (int16_t)ra[8 * i + 6], (int16_t)ra[8 * i + 7]};
    g_hl_dt_kh2_lv = (int)lv[0], g_hl_dt_kh2_first = (int)lv[1];
    BssReward *r = &BSS_REW[BSS_DTHORN];
    r->hp = (uint8_t)bo[0], r->mp = (uint8_t)bo[1], r->drive = (uint8_t)bo[2], r->item1 = (uint16_t)bo[3], r->item2 = (uint16_t)bo[4];
    for (int i = 0; i < 5; i++) g_hl_dt_room_n[i] = (float)rm[i];
    return true;
}

// (s328 lwtears2) his ROD frames ("rod", LoK lw4 HL_LW4_F_*) and the command lock's numbers ("lock", LoK s327 lwlock HL_LW_G1_PCT +
// HL_LW_LOCK_PRZT): each read and checked first, then committed; missing / bad = that part off (HLB.lw_rod / lw_lock false + why)
static void hlb_lw_rod_lock(const char *b, const char *e) {
    long rf[HL_LW4_NF + 1], lk[1 + 4 * 9 + 1];
    HLB.lw_rod = HLB.lw_lock = false;
    snprintf(HLB.lw_rod_why, sizeof HLB.lw_rod_why, "no \"rod\" rows (an older bake)");
    snprintf(HLB.lw_lock_why, sizeof HLB.lw_lock_why, "no \"lock\" rows (an older bake)");
    const char *rp = hlb_key(b, e, "rod");
    int nr = rp ? hlb_ints(rp, e, rf, HL_LW4_NF + 1) : -1;
    if (rp && nr != HL_LW4_NF) snprintf(HLB.lw_rod_why, sizeof HLB.lw_rod_why, "\"rod\": %d frames, not the core's %d", nr, HL_LW4_NF);
    else if (rp) {
        bool ok = rf[1] >= rf[0] && rf[4] >= rf[3];   // (the two ranges: start / end)
        for (int i = 0; i < HL_LW4_NF; i++) if (rf[i] < 0 || rf[i] > 9999) ok = false;
        if (!HL_LW_WIN[HL_LW_WIN_ROD].slot || HL_LW_WIN[HL_LW_WIN_ROD].f1 < HL_LW_WIN[HL_LW_WIN_ROD].f0) ok = false;   // (its attack range)
        if (!ok) snprintf(HLB.lw_rod_why, sizeof HLB.lw_rod_why, "\"rod\": a frame out of range / a range ends before it starts");
        else {
            for (int i = 0; i < HL_LW4_NF; i++) g_hl_lw4_f[i] = (float)rf[i];
            HLB.lw_rod = true, HLB.lw_rod_why[0] = 0;
        }
    }
    const char *lp = hlb_key(b, e, "lock");
    int nl = lp ? hlb_ints(lp, e, lk, HLB_NA(lk)) : -1;
    if (lp && nl != 1 + 4 * 9) snprintf(HLB.lw_lock_why, sizeof HLB.lw_lock_why, "\"lock\": %d numbers, not 37", nl);
    else if (lp) {
        bool ok = lk[0] >= 1 && lk[0] <= 1000;   // (enmp health[1]: % of hp_mul)
        for (int i = 1; i < nl; i++) if (lk[i] < 0 || lk[i] > 255) ok = false;
        if (!ok) snprintf(HLB.lw_lock_why, sizeof HLB.lw_lock_why, "\"lock\": gauge 1 %% or a prize byte out of range");
        else {
            HL_LW_G1_PCT[0] = (int)lk[0];
            for (int r = 0; r < 4; r++) for (int i = 0; i < 9; i++) HL_LW_LOCK_PRZT[r][i] = (uint8_t)lk[1 + 9 * r + i];
            HLB.lw_lock = true, HLB.lw_lock_why[0] = 0;
        }
    }
}

// (s328 lwsh) his SUPER_HARD frames ("sh", LoK lw2 HL_LW2_F_*) and turn ranges ("sh_turn", HL_LW2_TURN): read and checked first, then
// committed; missing / bad = SUPER_HARD off (HLB.lw_sh false + why)
static void hlb_lw_sh(const char *b, const char *e) {
    long sf[HL_LW2_NF + 1], tu[3 * HL_LW2_NTURN + 1];
    HLB.lw_sh = false;
    snprintf(HLB.lw_sh_why, sizeof HLB.lw_sh_why, "no \"sh\" / \"sh_turn\" rows (an older bake)");
    const char *sp = hlb_key(b, e, "sh"), *tp = hlb_key(b, e, "sh_turn");
    if (!sp || !tp) return;
    int ns = hlb_ints(sp, e, sf, HL_LW2_NF + 1), nt = hlb_ints(tp, e, tu, HLB_NA(tu));
    if (ns != HL_LW2_NF) { snprintf(HLB.lw_sh_why, sizeof HLB.lw_sh_why, "\"sh\": %d frames, not the core's %d", ns, HL_LW2_NF); return; }
    if (nt != 3 * HL_LW2_NTURN) { snprintf(HLB.lw_sh_why, sizeof HLB.lw_sh_why, "\"sh_turn\": %d numbers, not the core's %d rows x 3", nt, HL_LW2_NTURN); return; }
    bool ok = true;
    for (int i = 0; i < HL_LW2_NF; i++) if (sf[i] < 0 || sf[i] > 9999) ok = false;
    static const int8_t PAIR[] = {3, 5, 7, 10, 13, 16, 20};   // (the ranges' starts: 217 x3, 218, 219, 220, 224; the rest lone frames)
    for (size_t i = 0; i < sizeof PAIR; i++) if (sf[PAIR[i] + 1] < sf[PAIR[i]]) ok = false;
    for (int i = 0; i < HL_LW2_NTURN; i++)
        if (tu[3 * i] < 214 || tu[3 * i] > 224 || tu[3 * i + 1] < 0 || tu[3 * i + 2] < tu[3 * i + 1] || tu[3 * i + 2] > HL_END) ok = false;
    static const int8_t WR[] = {HL_LW2_W200_A, HL_LW2_W200_B, HL_LW2_W204, HL_LW2_W208_A, HL_LW2_W208_B};   // (217's landed windows)
    for (size_t i = 0; i < sizeof WR; i++)
        if (HL_LW_WIN[WR[i]].slot != 217 || HL_LW_WIN[WR[i]].f1 < HL_LW_WIN[WR[i]].f0) ok = false;
    if (!ok) { snprintf(HLB.lw_sh_why, sizeof HLB.lw_sh_why, "\"sh\" / \"sh_turn\": a frame out of range / a range ends before it starts"); return; }
    for (int i = 0; i < HL_LW2_NF; i++) g_hl_lw2_f[i] = (float)sf[i];
    for (int i = 0; i < HL_LW2_NTURN; i++) HL_LW2_TURN[i] = (HlLw2Turn){(int16_t)tu[3 * i], (int16_t)tu[3 * i + 1], (int16_t)tu[3 * i + 2]};
    HLB.lw_sh = true, HLB.lw_sh_why[0] = 0;
}

// (s325 lwtears) Lingering Will's numbers past the Heartless fields: all read and checked first, then committed (-> false + why)
static bool hlb_lwill(int k, const char *b, const char *e) {
    long lv, el[8], bo[5], fr[HL_LW_NF + 1], cy[4 * 4];
    if (hlb_ints(hlb_key(b, e, "lv"), e, &lv, 1) != 1 || lv < 1 || lv > 99) return hlb_fail(k, "no level 1..99 in", "lv");
    if (hlb_ints(hlb_key(b, e, "elem"), e, el, 8) != 7) return hlb_fail(k, "no 7 element bytes in", "elem");
    for (int i = 0; i < 7; i++) if (el[i] < 0 || el[i] > 255) return hlb_fail(k, "out of range:", "elem");
    if (hlb_ints(hlb_key(b, e, "bons"), e, bo, 5) != 5) return hlb_fail(k, "no 5 numbers in", "bons");
    for (int i = 0; i < 5; i++) if (bo[i] < 0 || bo[i] > (i < 3 ? 255 : 65535)) return hlb_fail(k, "out of range:", "bons");
    if (hlb_ints(hlb_key(b, e, "frames"), e, fr, HL_LW_NF + 1) != HL_LW_NF) return hlb_fail(k, "frame rows differ from the core's count:", "frames");
    for (int i = 0; i < HL_LW_NF; i++) if (fr[i] < 0 || fr[i] > 9999) return hlb_fail(k, "out of range:", "frames");
    static const int8_t PAIR[] = {0, 3, 5, 7, 9, 11, 13, 15};   // (the ranges' starts; index 2 = 161's frame trigger, a lone frame)
    for (size_t i = 0; i < sizeof PAIR; i++) if (fr[PAIR[i] + 1] < fr[PAIR[i]]) return hlb_fail(k, "a range ends before it starts:", "frames");
    // (s327 seplw, LoK s325 lw2) his coll cylinder (g29, 214's wind-up): HL_LW_CYL, as Dark Thorn's "cyl"
    int ncy = hlb_ints(hlb_key(b, e, "cyl"), e, cy, HLB_NA(cy));
    if (ncy != 4 * HLB_NA(HL_LW_CYL)) return hlb_fail(k, "cylinder rows differ from the core's count:", "cyl");
    for (int i = 0; i < ncy / 4; i++) if (!hlb_i16(cy[4 * i]) || cy[4 * i + 2] <= 0 || cy[4 * i + 3] <= 0) return hlb_fail(k, "bad row in", "cyl");
    if (!HLB.ok[HL_DTHORN]) return hlb_fail(k, "no revenge rows (Dark Thorn's \"rv\", read before him):", "dthorn");
    // ---- all read: commit
    for (int i = 0; i < ncy / 4; i++) HL_LW_CYL[i] = (HlCyl){(int16_t)cy[4 * i], (float)cy[4 * i + 1], (float)cy[4 * i + 2], (float)cy[4 * i + 3]};
    g_hl_lw_lv = (int)lv;
    for (int i = 0; i < 7; i++) HL_LW_ELEM[i] = (uint8_t)el[i];
    BssReward *r = &BSS_REW[BSS_LW];
    r->hp = (uint8_t)bo[0], r->mp = (uint8_t)bo[1], r->drive = (uint8_t)bo[2], r->item1 = (uint16_t)bo[3], r->item2 = (uint16_t)bo[4];
    for (int i = 0; i < HL_LW_NF; i++) g_hl_lw_f[i] = (float)fr[i];
    return true;
}

// (s325 sephtears) Sephiroth's numbers past the Heartless fields: all read and checked first, then committed (-> false + why)
static bool hlb_seph(int k, const char *b, const char *e) {
    long lv, el[7], bo[5], ms[HLSPM_N], rv[2 * 24];
    if (hlb_ints(hlb_key(b, e, "lv"), e, &lv, 1) != 1 || lv < 1 || lv > 99) return hlb_fail(k, "no level 1..99 in", "lv");
    if (hlb_ints(hlb_key(b, e, "elem"), e, el, 7) != 7) return hlb_fail(k, "no 7 element bytes in", "elem");
    for (int i = 0; i < 7; i++) if (el[i] < 0 || el[i] > 255) return hlb_fail(k, "out of range:", "elem");
    if (hlb_ints(hlb_key(b, e, "bons"), e, bo, 5) != 5) return hlb_fail(k, "no 5 numbers in", "bons");
    for (int i = 0; i < 5; i++) if (bo[i] < 0 || bo[i] > (i < 3 ? 255 : 65535)) return hlb_fail(k, "out of range:", "bons");
    if (hlb_ints(hlb_key(b, e, "mset"), e, ms, HLSPM_N) != HLSPM_N) return hlb_fail(k, "frame count differs from the core's:", "mset");
    for (int i = 0; i < HLSPM_N; i++) if (ms[i] < 0 || ms[i] > 1000) return hlb_fail(k, "out of range:", "mset");
    int nrv = hlb_ints(hlb_key(b, e, "rvs"), e, rv, HLB_NA(rv));
    if (nrv < 2 || nrv % 2 || nrv / 2 > HLB_NA(g_hl_sp_rvs)) return hlb_fail(k, "bad / too many rows in", "rvs");
    for (int i = 0; i < nrv / 2; i++)
        if (rv[2 * i] <= 0 || !hlb_i16(rv[2 * i]) || rv[2 * i + 1] != (long)HL_DT_RV_FRAME) return hlb_fail(k, "a row off the core's revenge frame in", "rvs");
    // ---- all read: commit
    g_hl_sp_lv = (int)lv;
    for (int i = 0; i < 7; i++) HL_SP_ELEM[i] = (uint8_t)el[i];
    BssReward *r = &BSS_REW[BSS_SEPH];
    r->hp = (uint8_t)bo[0], r->mp = (uint8_t)bo[1], r->drive = (uint8_t)bo[2], r->item1 = (uint16_t)bo[3], r->item2 = (uint16_t)bo[4];
    for (int i = 0; i < HLSPM_N; i++) g_hl_sp_m[i] = (float)ms[i];
    g_hl_sp_nrvs = nrv / 2;
    for (int i = 0; i < nrv / 2; i++) g_hl_sp_rvs[i] = (int16_t)rv[2 * i];
    return true;
}

// one kind object [b, e) -> the core's rows of kind k (HL_KINDS[k], its win / atkp / sph arrays, shock) + HLB's glue rows
static bool hlb_kind(int k, const char *b, const char *e) {
    long v[512];
    HlKind *kd = &HL_KINDS[k];
    static const char *const ONE[] = {"hp_pct", "max_dmg", "min_dmg", "exp_pct", "guard_atkp", "death_se", "obj_r"};
    long one[7];
    for (int i = 0; i < 7; i++)
        if (hlb_ints(hlb_key(b, e, ONE[i]), e, &one[i], 1) != 1) return hlb_fail(k, "no number", ONE[i]);
    if (one[0] <= 0 || one[1] <= 0 || one[2] < 0 || one[3] < 0 || one[5] < 0 || one[6] <= 0) return hlb_fail(k, "bad value in", "enmp / PAX / OBJ");
    // windows: [slot, f0, f1, atkp, group, sub] x the core's count
    int n = hlb_ints(hlb_key(b, e, "win"), e, v, 512);
    if (n != 6 * kd->nwin) return hlb_fail(k, "window rows differ from the core's count:", "win");
    HlWin *w = (HlWin *)kd->win;   // (the core's own non-const array: SORA_HL_HOST_TABLES)
    for (int i = 0; i < kd->nwin; i++) {
        for (int j = 0; j < 6; j++) if (!hlb_i16(v[6 * i + j])) return hlb_fail(k, "out of range:", "win");
        w[i] = (HlWin){(int16_t)v[6 * i], (int16_t)v[6 * i + 1], (int16_t)v[6 * i + 2], (int16_t)v[6 * i + 3], (int16_t)v[6 * i + 4], (int16_t)v[6 * i + 5]};
        if (w[i].slot <= 0 || w[i].f0 < 0 || w[i].f1 < w[i].f0) return hlb_fail(k, "bad row in", "win");
    }
    // atkp: [id, power, react, refl, type, element, interval, sub]
    n = hlb_ints(hlb_key(b, e, "atkp"), e, v, 512);
    if (n != 8 * kd->natkp) return hlb_fail(k, "atkp rows differ from the core's count:", "atkp");
    HlAtkp *a = (HlAtkp *)kd->atkp;
    for (int i = 0; i < kd->natkp; i++) {
        for (int j = 0; j < 8; j++) if (!hlb_i16(v[8 * i + j])) return hlb_fail(k, "out of range:", "atkp");
        a[i] = (HlAtkp){(int16_t)v[8 * i], (int16_t)v[8 * i + 1], (int16_t)v[8 * i + 2], (int16_t)v[8 * i + 3], (int16_t)v[8 * i + 4],
                        (int16_t)v[8 * i + 5], (int16_t)v[8 * i + 6], (int16_t)v[8 * i + 7]};
    }
    // sph: [group, bone, x, y, z, r]
    n = hlb_ints(hlb_key(b, e, "sph"), e, v, 512);
    if (n != 6 * kd->nsph) return hlb_fail(k, "sphere rows differ from the core's count:", "sph");
    HlSph *s = (HlSph *)kd->sph;
    for (int i = 0; i < kd->nsph; i++) {
        if (!hlb_i16(v[6 * i]) || !hlb_i16(v[6 * i + 1]) || v[6 * i + 5] <= 0) return hlb_fail(k, "bad row in", "sph");
        s[i] = (HlSph){(int16_t)v[6 * i], (int16_t)v[6 * i + 1], {(float)v[6 * i + 2], (float)v[6 * i + 3], (float)v[6 * i + 4]}, (float)v[6 * i + 5]};
    }
    // every window's atkp row is there (the core's hl_win_atkp would find none; s325 sephtears / lwtears: its rule, id + sub, else the
    // id's row: Sephiroth's sub ids 1..6 share atkp 1144's row, Lingering Will's windows carry KH2's SubId 1..4 over SubId-0 rows, LoK lw1)
    for (int i = 0; i < kd->nwin; i++) {
        bool f = false;
        for (int j = 0; j < kd->natkp && !f; j++) f = a[j].id == w[i].atkp && a[j].sub == w[i].sub;
        for (int j = 0; j < kd->natkp && !f && (k == HL_SEPH || k == HL_LWILL); j++) f = a[j].id == w[i].atkp;
        if (!f) return hlb_fail(k, "a window's atkp row is missing:", "atkp");
    }
    long pz[9], gd[6], sh[3];
    if (hlb_ints(hlb_key(b, e, "prize"), e, pz, 9) != 9) return hlb_fail(k, "no 9 counts in", "prize");
    if (hlb_ints(hlb_key(b, e, "guard"), e, gd, 6) != 6) return hlb_fail(k, "no 6 numbers in", "guard");
    int nsh = hlb_ints(hlb_key(b, e, "shock"), e, sh, 3);
    if (kd->nshock ? nsh != 3 : nsh != 0) return hlb_fail(k, "the shockwave differs from the core's:", "shock");
    int np = hlb_ints(hlb_key(b, e, "pax"), e, v, 512);
    if (np < 0 || np % 4 || np / 4 > HLB_PAX) return hlb_fail(k, "bad rows in", "pax");
    long st[3 * HLB_SETRIG];
    int nst = hlb_ints(hlb_key(b, e, "se_trig"), e, st, 3 * HLB_SETRIG);
    if (nst < 0 || nst % 3) return hlb_fail(k, "bad rows in", "se_trig");
    if (k == HL_DTHORN && !hlb_dthorn(k, b, e)) return false;   // (s324 dttears: its own numbers, committed there)
    if (k == HL_SEPH && !hlb_seph(k, b, e)) return false;       // (s325 sephtears)
    if (k == HL_LWILL && !hlb_lwill(k, b, e)) return false;     // (s325 lwtears)
    // ---- all read: commit
    kd->hp_pct = (int)one[0], kd->max_dmg = (int)one[1], kd->min_dmg = (int)one[2], kd->exp_pct = (int)one[3];
    kd->guard_atkp = (int)one[4], kd->death_se = (int)one[5];
    for (int i = 0; i < 9; i++) kd->prize[i] = (uint8_t)(pz[i] < 0 ? 0 : pz[i] > 255 ? 255 : pz[i]);
    kd->prize_hp_small = kd->prize[0], kd->prize_munny_small = kd->prize[4];
    kd->guard = (HlSph){(int16_t)gd[0], (int16_t)gd[1], {(float)gd[2], (float)gd[3], (float)gd[4]}, (float)gd[5]};
    if (kd->nshock) {
        HlShock *x = (HlShock *)kd->shock;
        x->slot = (int16_t)sh[0], x->frame = (int16_t)sh[1], x->fx = (int16_t)sh[2];
    }
    HLB.obj_r[k] = (float)one[6];
    HLB.npax[k] = np / 4;
    for (int i = 0; i < np / 4; i++)
        HLB.pax[k][i] = (HlbPax){(int16_t)v[4 * i], (int16_t)v[4 * i + 1], (uint16_t)v[4 * i + 2], (int)(v[4 * i + 3] > 0 ? v[4 * i + 3] : 0)};
    if (k == 0) {
        HLB.nse_trig = nst / 3;
        for (int i = 0; i < nst / 3; i++) HLB.se_trig[i] = (HlbSeTrig){(int16_t)st[3 * i], (int16_t)st[3 * i + 1], (int)st[3 * i + 2]};
    }
    if (k == HL_LWILL) hlb_lw_rod_lock(b, e);   // (s328 lwtears2: optional, after his window rows; an older bake keeps him at stage 1)
    if (k == HL_LWILL) hlb_lw_sh(b, e);         // (s328 lwsh: optional, after his window rows (217's landed windows read them))
    HLB.ok[k] = true, HLB.why[k][0] = 0;
    return true;
}

// the whole file text -> kinds filled (count); a kind that fails keeps its core rows at 0 and hlb_ok false
static int hlb_parse(const char *buf, size_t len) {
    const char *end = buf + len;
    long fmt = 0;
    int good = 0;
    for (int k = 0; k < HLB_NKINDS; k++) HLB.ok[k] = false, snprintf(HLB.why[k], sizeof HLB.why[k], HLB_NAME[k] ? "not in the file" : "not in Tears");
    HLB.lw_rod = HLB.lw_lock = false;   // (s328 lwtears2: set again only with his kind)
    snprintf(HLB.lw_rod_why, sizeof HLB.lw_rod_why, "no Lingering Will"), snprintf(HLB.lw_lock_why, sizeof HLB.lw_lock_why, "no Lingering Will");
    HLB.lw_sh = false, snprintf(HLB.lw_sh_why, sizeof HLB.lw_sh_why, "no Lingering Will");   // (s328 lwsh)
    if (hlb_ints(hlb_key(buf, end, "format"), end, &fmt, 1) != 1 || fmt != HLB_FORMAT) {
        for (int k = 0; k < HLB_NKINDS; k++) snprintf(HLB.why[k], sizeof HLB.why[k], "format %ld, not %d", fmt, HLB_FORMAT);
        return 0;
    }
    const char *ks = hlb_key(buf, end, "kinds");
    const char *ke = ks && *ks == '{' ? hlb_match(ks, end) : NULL;
    if (!ke) return 0;
    for (int k = 0; k < HLB_NKINDS; k++) {
        if (!HLB_NAME[k]) continue;   // (s325 lwtears: Sephiroth)
        const char *b = hlb_key(ks, ke, HLB_NAME[k]);
        const char *e = b && *b == '{' ? hlb_match(b, ke + 1) : NULL;
        if (e && hlb_kind(k, b, e + 1)) good++;
    }
    return good;
}
static int hlb_load(const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) {
        for (int k = 0; k < HLB_NKINDS; k++) snprintf(HLB.why[k], sizeof HLB.why[k], "no file");
        return 0;
    }
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    char *b = n > 0 && n < (8 << 20) ? (char *)malloc((size_t)n + 1) : NULL;
    int good = 0;
    if (b && fread(b, 1, (size_t)n, f) == (size_t)n) b[n] = 0, good = hlb_parse(b, (size_t)n);
    else for (int k = 0; k < HLB_NKINDS; k++) snprintf(HLB.why[k], sizeof HLB.why[k], "unreadable");
    free(b);
    fclose(f);
    return good;
}
static const HlbPax *hlb_pax(int kind, int el) {
    if (kind < 0 || kind >= HLB_NKINDS) return NULL;
    for (int i = 0; i < HLB.npax[kind]; i++) if (HLB.pax[kind][i].el == el) return &HLB.pax[kind][i];
    return NULL;
}
