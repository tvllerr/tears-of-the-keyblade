// Sora in TotK (Tears of the Keyblade), co-op fire sync (s332 tfirefar; plan D:/SoraBotW/recon/s324/S324_HELPER_TCOOPPLAN.md row G3,
// gap D:/SoraBotW/recon/s328/S328_HELPER_COOPGAP.md G3). CO-OP driver only (SORA_TOTK_NET), net key TOTK_SORA_NET.
//
// Legend of Kairi's DLL side runs AS-IS (sw-a41 runtime/sora_net_fire.h: NET_FIRE packets, up to 4 waves a packet, repeats, the
// de-dupe, at most 8 received waves a frame, live keys netfire (1) / netfirelog (1), the "[net] fire tx / rx" lines). Its two
// sora.c ends are Tears' here:
//   send   (LoK fire_world -> net_fire_note, each Fire wave of Sora's: centre = his feet, last wave, r / h of the ring) =
//          sora_totk_magic.h's Fire wave calls g_mg_fire_net (this file's tnf_note) after its world objects + Heartless, in
//          LoK's order. burst = 0 (LoK's `set fireworld 2` bursts: Tears has no such key) and who = 0 Sora (Tears' Donald casts
//          through LoK's party core, whose fire_world is its own no-op stub: SORA_PARTY_CORE_ONLY; LoK's Donald sends: GAP).
//   receive (LoK fire_world_remote -> fire_world_body, which ONLY ignites fire objects + shows sparks: in LoK a friend's wave
//          never breaks a crate; brk_spell runs only in the caster's own spell tick, sora.c:3721). TotK has no "set on fire"
//          call (plan G3: only "is burning" is known), so this is a TEARS STAND-IN, not LoK's behaviour (review 332E S1; the
//          user kept it, s333): the breakables in the ring that TotK lets Fire break (the
//          burn words: wo_burns, rate 100) take a Fire hit through wo_brk, the same call the caster's own wave makes. Same list radius as LoK's fire objects (20 m around OUR Link: LoK linkpos FIRE_DIST, wo_spell's 20 m).
//          Explosive barrels are NOT blown here (LoK's remote fire never runs bb_spell; the blast here would hurt the enemies
//          near it a second time on top of his, which shared HP already brings); trees / trunks / switches: the blade's only.
//          No enemy is touched (LoK: only with `set netfireen 1`, and Tears has no ignite call; their HP comes by NET_EDMG).
//          LoK's answer codes: 0 = done (res[0] = "lit" in LoK's rx line = the breakables broken / hit here, res[1] / res[2]
//          sparks / bursts = 0: Tears has no flint sparks), -1 = no world here (title / loading / menu / paused, or
//          TOTK_SORA_BRK=0 here: LoK's fireworld 0), -2 = no fire functions (no world-object table / an exe without the lists).
// (s337 tfire) With TOTK_SORA_FIRE_IGNITE=1 (sora_totk_fireignite.h) a friend's wave ALSO lights the fire objects in reach here,
//          LoK's own remote rule (fire_world_body: campfires / pots / torches within 2.6 m of the wave's centre, the list within 20 m
//          of OUR Link) through TotK's ignite request; "lit" in LoK's rx line = breakables hit (s339 tfire3b: the fire objects are not in it any more: TotK
//          lights them a moment later, so each one's own read-back line says whether it burns). Key 0 = as before.
// Key (start-time, Tears has no live file):
//   TOTK_SORA_NET_FIRE=0|1  (default TNF_DEFAULT 1 since s334, sora_totk_netfire_core.h): 0 = nothing sent (g_mg_fire_net stays NULL) and a received wave is
//                           answered as the stage-1 stub did (0, nothing lit): exactly the driver before. LoK's netfire /
//                           netfirelog through TOTK_SORA_NET_SET.
// Host test: netfire_test.c (the pure part, sora_totk_netfire_core.h).
#pragma once
#ifdef SORA_TOTK_NET
#include "sora_totk_netfire_core.h"

static int g_tnf_on;   // TOTK_SORA_NET_FIRE
static struct { unsigned tx, rx, rx_hits, rx_asked, rx_noworld, rx_nofn; } TNF;

// sora_totk_magic.h g_mg_fire_net: one Fire wave of Sora's (LoK fire_world's net_fire_note; who 0 = Sora)
static void tnf_note(const float c[3], bool last, float r, float h) {
    TNF.tx++;
    net_fire_note(c, last, false, r, h, 0);
}

// LoK sora.c fire_world_remote (declared by sora_net_fire.h): a Fire wave cast on another game
static int fire_world_remote(const float c[3], bool last, bool burst, float r, float h, int who, int res[3]) {
    (void)last, (void)burst, (void)who;
    res[0] = res[1] = res[2] = 0;
    if (!g_tnf_on) return 0;   // (key off: the stage-1 stub's answer)
    TNF.rx++;
    bool do_brk;
    // (s337 tfire: FI off = tnf_gate) (s339 tfire3c, review339f L2) "the ignite can run" = fi_init set the wave hook (key on AND
    // the exe has sora_totk_ignite + the lists), not the key alone: key 1 on an exe without the ignite answers as key 0
    int g = tnf_gate_ign(g_mg_fire_ign != NULL, WO.brk != 0, NET.driven, NET.loading, WO.ready != 0, &do_brk);
    if (g) {
        if (g == -1) TNF.rx_noworld++;
        else TNF.rx_nofn++;
        return g;
    }
    // (s337 tfire: LoK fire_world_body's fire objects; key off = 0, nothing called). (s339 tfire3b) -> the requests set: they
    // are NOT "lit" yet; A's read-back line 0.5 s later ("... after the ignite (a friend's wave)") counts the ones that burn
    int asked = fi_ring(c, NULL, 0, NULL, true);
    TNF.rx_asked += (unsigned)asked;
    r = tnf_clamp(r), h = tnf_clamp(h);
    int n = do_brk ? wo_list_fill(20.0f) : 0, hits = 0;   // (wo_spell's list, LoK FIRE_DIST)
    for (int i = 0; i < n; i++) {
        WoObj *o = &WO.o[i];
        if (!tnf_kind_ok(o->row->kind) || o->e.life <= 0 || !wo_in_cyl(o->e.pos, c, r, h, 2 * h)) continue;   // (LoK brk_spell(r, h, 2 h))
        if (wo_brk(o, WOH_FIRE, c, o->e.pos) >= 0) hits++;   // (rate 0 = no effect: LoK's burn words only)
    }
    TNF.rx_hits += (unsigned)hits;
    res[0] = hits;   // (LoK's rx "lit" = the breakables hit here; s339 tfire3b: the fire objects are counted by their read-back)
    return 0;
}

static void tnf_init(void) {   // (sora_totk_net.h tnet_frame's first call)
    const char *e = sora_totk_cfg("TOTK_SORA_NET_FIRE");
    g_tnf_on = tnf_on_from(e);
    g_mg_fire_net = g_tnf_on ? tnf_note : NULL;
    LOG("[tnet] fire sync %s (TOTK_SORA_NET_FIRE, default %d)", g_tnf_on
        ? "on: Sora's Fire waves go to the friends (LoK NET_FIRE); a friend's wave breaks the burnable breakables in its ring within 20 m of Link here "
          "(sora_totk_world.h wo_brk, Fire: LoK's burn words); no barrels, no enemies"
        : "off: nothing sent, a friend's wave changes nothing here (as before)", TNF_DEFAULT);
}
#endif
