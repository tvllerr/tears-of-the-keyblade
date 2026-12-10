// Sora in TotK (Tears of the Keyblade), co-op (s326 hpscale): Legend of Kairi's enemy HP scaling (sw-a41 runtime/
// sora_net_hpscale.h + sora_hpscale_core.h, AS-IS through LoK's sora_net.h: the key `hpscale` 0..100, default 0 = nothing,
// the owner's decision, NET_ESHP, the room's lowest pct) gets its two game calls here (LoK's are sora_hpscale_lok.h):
//   list  the TE rows (sora_totk_netedmg.h) seen in the last TE_SEEN frames with an id, a life and an "Enemy_" name (the
//         kill list's ks_name_ok, as LoK's list), life = the row's (read this update by te_tick)
//   set   the exe's sora_totk_enemy_life_write (s326, runtime/sora_world_win.c): the Life holder := v while it holds cur, and
//         the max holder raised by the same (v - cur): TotK's Life update clamps life to max (s326 lab h100a: 15 -> 23 came
//         back as 23 -> 15, which edmg shared as an 8 damage). Sora's KH2 damage keeps the unscaled max: sora_totk_hits.h's
//         credit takes hps_life_base(max) (the extra this copy added taken off), as LoK's sora_levels.h does with the life.
//   An older totk.exe without the export: logged once, hpscale does nothing (LoK: "this build has no enemy life calls").
// Keys: TOTK_SORA_NET_SET=hpscale=100 (LoK's live key at start) or TOTK_SORA_HPSCALE=100 (LoK's SAVAGEWIND_SORA_HPSCALE
// through the env shim). Needs esync (on by default in the Tears co-op build).
#pragma once
#ifdef HPS_PCT_MAX   // (LoK without s326 hpscale: nothing here, tnh_init does nothing)

static struct { int (*write)(uint64_t, uint32_t, int32_t, int32_t, int32_t); bool said; uint32_t writes, refused; } TNH;

static int tnh_list(uint32_t *hid, uint64_t *actor, int32_t *life, int max) {
    int n = 0;
    for (int i = 0; i < TE_ROWS && n < max; i++) {
        const TeRow *w = &TE.r[i];
        if (!w->used || !w->hid || TE.frame - w->seen > TE_SEEN || !w->life_ok || !ks_name_ok(w->name)) continue;
        if (te_row_by_hid(w->hid) != w) continue;   // (two rows of one hid: the newest only, as LoK's apply)
        hid[n] = w->hid, actor[n] = w->actor, life[n] = w->life, n++;
    }
    return n;
}
static int tnh_set(uint32_t hid, uint64_t actor, int32_t cur, int32_t v) {
    TeRow *w = te_row_by_hid(hid);
    int32_t life = 0, max = 0;
    if (!TNH.write || !w || w->actor != actor || sora_totk_enemy_life(w->actor, w->id, &life, &max) < 0 || life != cur || max < 1) return 0;
    int32_t nmax = max + (v - cur);
    if (nmax < v) nmax = v;
    int k = TNH.write(w->actor, w->id, cur, v, nmax);
    if (k != 1) { TNH.refused++; return 0; }
    TNH.writes++;
    w->life = v;   // (te_tick's next look sees the new life as the row's: a rise is never a capture anyway)
    return 1;
}
static void tnh_init(void) {
    TNH.write = (int (*)(uint64_t, uint32_t, int32_t, int32_t, int32_t))(void *)GetProcAddress(GetModuleHandleA(NULL), "sora_totk_enemy_life_write");
    if (TNH.write) net_hpscale_io(tnh_list, tnh_set);   // (no line here: hpscale 0 logs nothing new; with hpscale > 0 and an older
}                                                      //  exe LoK's glue says "this build has no enemy life calls" once)
#else
static void tnh_init(void) {}
#endif
