// Sora in TotK (Tears of the Keyblade), s322 hurtdef: KH2's Defense on the damage Link TAKES, as Legend of Kairi.
// Ported from sw-a41 runtime/sora_levels.h sl_def_tick (s109 khdef; "the same KH2 function, enemy as attacker",
// BotW recon/S109_HELPER_KH2DMG.md sec 4) + runtime/sora_abil_use2.h pab_def_bonus / pab_dmgctl_pct (s293 abil2:
// Defender, Damage Control; KH2 FM constants VERIFIED there) + sora_shield.h (shielddef: Guard / 10, Tears: gear.h
// gr_shield_bonus). Included once by sora_totk.c after sora_totk_gear.h, sora_totk_abil.h, sora_totk_mickey.h.
// Game thread only.
//
// LoK's formula, every update: the attacker = the nearest live enemy within 20 m of Link (GUESS there too: the hit
// carries no attacker for us); its KH2 level = the hit credit's (sl_dmg_lv: the world level, or its own by its life
// with worldlv 0), else the world level, else its level by its life now (sl_life_level). e = lvpm[level]:
//   V  = clamp(e.Str - (Sora's level Def + shield Def + Defender), [max(1, e.MinStr), e.MaxStr])
//   V0 = clamp(e.Str, same range);  pct = ceil(100 V / V0)  (x the difficulty's "taken": Tears = Standard x1 only)
// = KH2's damage with Sora's Def over the same hit with Def 0 (TotK's own hit has no KH2 Power): Def only matters once
// Str - Def < MaxStr. No enemy near = 100. Then Damage Control (also with khdef off, as LoK): life <= (int)(max x 0.25)
// -> (50 x pct + 99) / 100. Defender: Def + 3 while life <= max / 4 (int). Both need the ability equipped (All
// Abilities counts) and not Mickey (LoK pab2_has). Life = Link's, in quarter hearts (LoK: BotW's quarter hearts too).
// TotK's own armour stays TotK's (LoK: BotW's armour stays BotW's; the Status Def shows it, the hurt scale does not
// use it). Falls are never scaled (and nofall drops them).
// The exe applies the percent at Link's Life update (runtime/sora_hit_win.c hurt_scale, sora_totk_hurt_scale): the
// pending damage x pct %, rounded up, at least 1 (LoK linkpos.c hurt_scale). It lapses 3 updates after the last set.
//
// Keys (sora_totk_cfg: env, else totk.ini without TOTK_): TOTK_SORA_KHDEF (default KHDEF_DEFAULT; LoK khdef 1),
// TOTK_SORA_DEFENDER (DEFENDER_DEFAULT; LoK defender 1), TOTK_SORA_DMGCTL (DMGCTL_DEFAULT; LoK dmgctl 1); all three 0 =
// the exe's percent never set = TotK's damage exactly as before. TOTK_SORA_DEF_LOG=1: a line per changed Defender /
// Damage Control state (LoK pablog). An older exe without sora_totk_hurt_scale: logged once, nothing applied.
#pragma once

#ifndef KHDEF_DEFAULT
#define KHDEF_DEFAULT 1     // (LoK sl_khdef 1)
#endif
#ifndef DEFENDER_DEFAULT
#define DEFENDER_DEFAULT 1  // (LoK g_defender 1, s295 his play VERIFIED there)
#endif
#ifndef DMGCTL_DEFAULT
#define DMGCTL_DEFAULT 1    // (LoK g_dmgctl 1)
#endif
#define HD_DEFENDER_ID 414      // KH2 ability ids (LoK PAB_DEFENDER / PAB_DAMAGE_CONTROL)
#define HD_DMGCTL_ID 542
#define HD_DEFENDER_DEF 3       // sstm+0x148 (VERIFIED in LoK)
#define HD_DMGCTL_FRAC 0.25f    // sstm+0x174 (VERIFIED in LoK)
#define HD_DMGCTL_PCT 50        // sstm+0x178 (VERIFIED in LoK)
#define HD_RADIUS_M 20.0f       // (LoK: the nearest enemy within 20 m)

// ---- pure (host test: hurtdef_test.c, against LoK's own lines)
// (LoK sl_def_tick) the incoming percent for an enemy row (Str, MinStr, MaxStr) and Sora's whole Def
static int hd_pct(int str, int min_str, int max_str, int def) {
    int lo = min_str > 1 ? min_str : 1, hi = max_str > lo ? max_str : lo;
    int v = str - def, v0 = str;
    v = v < lo ? lo : v > hi ? hi : v, v0 = v0 < lo ? lo : v0 > hi ? hi : v0;
    return (100 * v + v0 - 1) / v0;
}
// (LoK pab_def_add) Defender's Def for this hit
static int hd_def_add(bool eq, int life, int max) { return eq && max > 0 && life > 0 && life <= max / 4 ? HD_DEFENDER_DEF : 0; }
// (LoK pab_dmgctl) the percent after Damage Control
static int hd_dmgctl(bool eq, int life, int max, int pct) {
    if (!eq || max <= 0 || life <= 0 || life > (int)((float)max * HD_DMGCTL_FRAC)) return pct;
    return (HD_DMGCTL_PCT * pct + 99) / 100;
}

#ifndef HD_HOST_TEST
typedef void (*hd_set_fn)(int pct);
typedef unsigned (*hd_count_fn)(int32_t *in, int32_t *out);
static int g_khdef = KHDEF_DEFAULT, g_hd_defender = DEFENDER_DEFAULT, g_hd_dmgctl = DMGCTL_DEFAULT, g_hd_log;
static struct {
    hd_set_fn set;
    hd_count_fn count;
    unsigned seen;
    int said, said_def, said_dc;
} HD = {.said = -1, .said_def = -1, .said_dc = -1};

static bool hd_has(int id) {   // (LoK pab2_has: not as Mickey; All Abilities or the ability equipped)
#ifndef SORA_TOTK_NO_ABIL
    return !MK.body && abt_on() && (abt_all() || ab_on(ABT.m_on, id));
#else
    (void)id;
    return false;
#endif
}
static void def_init(void) {
    const char *e;
    if ((e = sora_totk_cfg("TOTK_SORA_KHDEF")) && *e) g_khdef = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_DEFENDER")) && *e) g_hd_defender = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_DMGCTL")) && *e) g_hd_dmgctl = *e != '0';
    if ((e = sora_totk_cfg("TOTK_SORA_DEF_LOG")) && *e) g_hd_log = *e == '1';
    HMODULE exe = GetModuleHandleA(NULL);
    HD.set = (hd_set_fn)(void *)GetProcAddress(exe, "sora_totk_hurt_scale");
    HD.count = (hd_count_fn)(void *)GetProcAddress(exe, "sora_totk_hurt_count");
    if (HD.count) HD.seen = HD.count(NULL, NULL);
    if (!g_khdef && !g_hd_dmgctl) LOG("[sora] khdef off (TOTK_SORA_KHDEF=0, TOTK_SORA_DMGCTL=0): TotK's damage to Link as it is");
    else if (!HD.set) LOG("[sora] khdef: NO sora_totk_hurt_scale in this exe (an older totk.exe): Defense off");
    else LOG("[sora] khdef ON (LoK: KH2 Defense on Link's incoming hits, level Def + shield %s + Defender %s; Damage Control %s)",
             g_gr_on && g_gr_shdef ? "Guard / 10" : "off", g_khdef && g_hd_defender ? "+3 at <= 1/4 life" : "off",
             g_hd_dmgctl ? "halves at <= 1/4 life" : "off");
}
// every world update (sora_totk.c, next to nofall_tick): the incoming percent to the exe, its scaled hits to the log
static void def_tick(int v, double t) {
    if (!HD.set || (!g_khdef && !g_hd_dmgctl)) return;
    int32_t life = 0, max = 0;
    if (sora_totk_link_life(&life, &max) != 1) life = max = 0;
    int pct = 100, lv = 0, dfn = 0, slv = TL.on && tl_rule_lv() >= 1 && tl_rule_lv() <= 99 ? tl_rule_lv() : 1;   // (s323 growth: LoK sl_lv)
    int def = TL_LV[slv - 1].def, shd = gr_shield_bonus();   // (the log's numbers also with no enemy near, as LoK's line)
    if (g_khdef && kh2data_ensure()) {
        SoraTotkEnemy e[8];
        int n = sora_totk_enemies(e, 8, HD_RADIUS_M), best = -1;
        for (int i = 0; i < n && best < 0; i++) if (e[i].life > 0) best = i;   // (nearest first)
        if (best >= 0) {
            for (int i = 0; i < SL_NC && !lv; i++)
                if (g_sl[i].used && g_sl[i].actor == e[best].actor && g_sl[i].id == e[best].id) lv = sl_dmg_lv(&g_sl[i]);
            if (!lv) lv = g_sl_enemy_lv ? g_sl_enemy_lv(&e[best]) : g_worldlv > 0 ? g_worldlv : sl_life_level(e[best].life);   // (LoK: SW.lv, else by its life now; s323 worldlv: + the boss rows / the table, sora_totk_worldlv.h)
            lv = lv < 1 ? 1 : lv > 99 ? 99 : lv;
            dfn = g_hd_defender ? hd_def_add(hd_has(HD_DEFENDER_ID), life, max) : 0;
            const SlLvpm2 *r = &SL_LVPM2[lv - 1];
            pct = hd_pct(r->str, r->min_str, r->max_str, def + shd + dfn);
            if (g_hd_log && dfn != HD.said_def) HD.said_def = dfn, LOG("[abil] defender: Def +%d (life %d / %d)", dfn, life, max);
        }
    }
    if (g_hd_dmgctl) {
        int r = hd_dmgctl(hd_has(HD_DMGCTL_ID), life, max, pct);
        if (g_hd_log && (r != pct) != HD.said_dc)
            HD.said_dc = r != pct, LOG("[abil] damage control: %s (life %d / %d, incoming x%d%% -> x%d%%)", r != pct ? "ON, damage halved" : "off", life, max, pct, r);
        pct = r;
    }
    HD.set(pct);
    if (pct != HD.said)
        HD.said = pct, LOG("[sora] khdef: incoming x%d%% (nearest enemy KH LV%d, Sora LV %d Def %d + shield %d + Defender %d, life %d / %d)",
                           pct, lv, slv, def, shd, dfn, life, max);
    if (!HD.count) return;
    int32_t in = 0, out = 0;
    unsigned c = HD.count(&in, &out);
    if (c != HD.seen) HD.seen = c, LOG("[sora] khdef: Link's hit %d -> %d at world %.2f s, verb %d %s (#%u)", in, out, t, v, verb_name(v), c);
}
#endif
