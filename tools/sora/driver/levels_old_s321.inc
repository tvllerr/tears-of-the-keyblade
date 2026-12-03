// PINNED ORACLE (s321 share3), never edit: the pre-share Tears level rules of sora-totk eaf8e57, copied verbatim:
// tools/sora/driver/sora_totk_levels.h :84-101 (tl_exp_max, tl_level_of, tl_next, tl_curve_exp) + :399-424 (tl_credit_tick)
// and tools/sora/driver/sora_totk_hits.h :70-73 (sl_life_level). levels_test.c includes this with these names renamed, next to
// today's sora_totk_levels.h (which compiles LoK's runtime/sora_levels_core.h since s321 share3).
static uint32_t tl_exp_max(void) { return TL_LV[98].exp; }
static int tl_level_of(uint32_t exp) {   // (sl_level_of)
    int l = 1;
    while (l < 99 && exp >= TL_LV[l].exp) l++;
    return l;
}
static uint32_t tl_next(int lv) { return lv < 99 ? TL_LV[lv].exp : TL_LV[98].exp; }   // EXP that reaches lv + 1
// (sl_curve_exp, expcurve 1..3; 0 = the lvpm EXP as it is)
static uint32_t tl_curve_exp(uint32_t e, int kh, int lv, int curve) {
    if (!curve) return e;
    int pct = 100;
    if (curve == 1) pct = 200;
    else if (curve == 2) { pct = (100 + 8 * (kh - lv)) * 16 / 10; pct = pct < 40 ? 40 : pct > 400 ? 400 : pct; }
    else if (curve == 3) pct = lv < 10 ? 70 : lv < 20 ? 100 : lv < 30 ? 200 : 300;
    uint64_t r = ((uint64_t)e * (uint64_t)pct + 50) / 100;
    if (r > 0xffffffffu) r = 0xffffffffu;
    return e && !r ? 1 : (uint32_t)r;
}
// every update: hit enemies that reached life 0 by something else within the window (a fall, a bomb, fire)
static void tl_credit_tick(double now) {
    for (int i = 0; i < TL_NC; i++) {
        if (!TL.c[i].used) continue;
        if (now - TL.c[i].hit_at > TL.win || now < TL.c[i].hit_at) {   // (window over / a load reset the clock)
            TL.c[i].used = false;
            continue;
        }
        if (TL.c[i].paid) continue;
        int32_t life = -1, mx = -1;
        if (sora_totk_enemy_life(TL.c[i].actor, TL.c[i].id, &life, &mx) < 0) {
            // (left the pool / dying before we saw life 0: no EXP, GUESS as BotW's no-die-hook rule: only a lethal hit of
            // Sora's own pays then, and that one was paid at the hit)
            TL.missed++;
            if (TL.log) LOG("levels: %s id %u left the world %.1f s after Sora's hit, life not seen at 0: no EXP", TL.c[i].name,
                            TL.c[i].id, now - TL.c[i].hit_at);
            TL.c[i].used = false;
        } else if (life <= 0) {
            char how[64];
            snprintf(how, sizeof how, "seen at life 0, %.1f s after Sora's hit", now - TL.c[i].hit_at);
            TL.c[i].paid = true;
            if (g_tl_kill_hook) g_tl_kill_hook(TL.c[i].actor, TL.c[i].id, TL.c[i].name);   // (s320 orbs)
            tl_gain(TL.c[i].kh, TL.c[i].name, TL.c[i].id, TL.c[i].max_life, how);
        }
    }
}
static int sl_life_level(int32_t life) {  // (sora_levels.h: the tool's rank < 2 rule, 1 + 7.2 ln(life), names not in a table)
    int l = (int)lroundf(1.0f + 7.2f * logf((float)(life > 1 ? life : 1)));
    return l < 1 ? 1 : l > 60 ? 60 : l;
}
