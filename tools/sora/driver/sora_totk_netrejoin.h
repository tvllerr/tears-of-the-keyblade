// Sora in TotK (Tears of the Keyblade), co-op (s327 rejoin, NEW + GUESS: Legend of Kairi had no answer, so the shared core went
// into LoK's runtime for both: sw-a41 runtime/sora_net_rejoin.h + sora_rejoin_core.h, AS-IS through LoK's sora_net.h: the key
// `rejoin` 0|1, default 0 = nothing, NET_ELIFE = 24, the ask after our save load / for a friend new in the room, the answer =
// our hurt enemies, each row applied once as a delta) gets its two game calls here (LoK's are sora_rejoin_lok.h):
//   list  the TE rows (sora_totk_netedmg.h) seen in the last TE_SEEN frames with an id, a life and an "Enemy_" name (hpscale's
//         list, sora_totk_nethps.h), max = the row's max life (the exe's max holder, highest seen; hpscale's raise included)
//   set   the exe's sora_totk_enemy_life_write (s326) with max -1 (the max holder untouched): the Life holder := v while it holds
//         cur. A plain write: no hit, no reaction. The TE row takes v at once, so te_tick's next look sees no drop and the NET_EDMG
//         capture never sends it to the room (no echo entry either: an unused one would swallow a real hit of ours later).
//   An older totk.exe without the export: nothing bound; with rejoin 1 LoK's glue says "this build has no enemy life calls" once.
// Keys: TOTK_SORA_NET_SET=rejoin=1 (LoK's live key at start) or TOTK_SORA_REJOIN=1 (LoK's SAVAGEWIND_SORA_REJOIN through the env
// shim); both copies. Log lines "[rejoin] ..." (rejoinlog, default 1).
#pragma once
#ifdef RJ_ROWS_MAX   // (LoK without s327 rejoin: nothing here, tnr_init does nothing)

static struct { int (*write)(uint64_t, uint32_t, int32_t, int32_t, int32_t); uint32_t writes, refused; } TNR;

static int tnr_list(uint32_t *hid, uint64_t *actor, int32_t *life, int32_t *max, int n) {
    int k = 0;
    for (int i = 0; i < TE_ROWS && k < n; i++) {
        const TeRow *w = &TE.r[i];
        if (!w->used || !w->hid || TE.frame - w->seen > TE_SEEN || !w->life_ok || !ks_name_ok(w->name)) continue;
        if (te_row_by_hid(w->hid) != w) continue;   // (two rows of one hid: the newest only, as LoK's apply)
        hid[k] = w->hid, actor[k] = w->actor, life[k] = w->life, max[k] = w->max_life, k++;
    }
    return k;
}
static int tnr_set(uint32_t hid, uint64_t actor, int32_t cur, int32_t v) {
    TeRow *w = te_row_by_hid(hid);
    int32_t life = 0, max = 0;
    if (!TNR.write || !w || w->actor != actor || v < 1 || v >= cur || sora_totk_enemy_life(w->actor, w->id, &life, &max) < 0 || life != cur) return 0;
    if (TNR.write(w->actor, w->id, cur, v, -1) != 1) { TNR.refused++; return 0; }
    TNR.writes++;
    w->life = v;   // (te_tick's next look: no drop = no capture = nothing sent to the room)
    return 1;
}
static void tnr_init(void) {
    TNR.write = (int (*)(uint64_t, uint32_t, int32_t, int32_t, int32_t))(void *)GetProcAddress(GetModuleHandleA(NULL), "sora_totk_enemy_life_write");
    if (TNR.write) net_rejoin_io(tnr_list, tnr_set);   // (no line here: rejoin 0 logs nothing new)
}
#else
static void tnr_init(void) {}
#endif
