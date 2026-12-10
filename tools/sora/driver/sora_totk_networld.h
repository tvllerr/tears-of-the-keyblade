// Sora in TotK (Tears of the Keyblade), co-op stage 3 part 2 (s324 tcoop03b, plan D:/SoraBotW/recon/s324/S324_HELPER_TCOOPPLAN.md
// rows H4 + section 3 item 7): the two world calls Legend of Kairi's kill list (sora_net_kills.h) binds, for Tears, plus LoK's
// area text. CO-OP driver only (SORA_TOTK_NET), net key TOTK_SORA_NET.
//   NETK.moons_fn = tw_bloodmoon_count (LoK sora_world.h sora_world_bloodmoon_count: Blood Moons this game has played, + 1 each
//     time one plays, -1 = not known yet; kept in this process's environment SORA_TOTK_BMCOUNT so a hot reload keeps it, a game
//     start begins at 0: LoK's SORA_WORLD_BMCOUNT). TotK keeps no count either (no GameData row: GameDataList has none of
//     the names tried, s324 tcoop03b); like LoK it is counted here from the game's own signals:
//       WorldMgr wm = [main+0x3a83968] (VERIFIED static: the AI nodes below all load it through the GOT slot main+0x395dc20).
//       wm+0x60 u32 bit 20 = the Blood Moon event is on: set by OneShotStartBloodyMoonEventWorldMgr (node vtable main+0x38277b8,
//         calc main+0x259c308 -> main+0x21cd650: |= 0x100000, then the time object's vt+0x360), cleared by
//         OneShotDoneBloodyMoonWorldMgr / SeqOneShotDoneBloodyMoonWorldMgr (vtables main+0x37e1740 / main+0x36e7478, calcs
//         main+0x251a354 / main+0x1febcf8 -> main+0x21cd698 under the wm+0x40 lock: only when bit 20 is set it clears bits 20 +
//         19 (19 = the "memory shortage" Blood Moon request, set by SeqExecuteRequestBloodyMoonIfMemoryShortage main+0x1fdc8cc),
//         resets the time state [wm+0x98] (main+0x21c8584: +0x78 u64 + +0x80 u32 = 0, +8 bit 11 cleared) and calls the time
//         object's vt+0x368). A 1 -> 0 of bit 20 = the game's "Blood Moon done" = one count (TWM_EVENT). VERIFIED live s324
//         tcoop03b (run p1, tk_dl_100): the BMPLAY request below set bit 20 (wm+0x60 002008c0 -> 003208c0), the game cleared
//         it, the timer went to 0 and [t+0x88] to 0x10 (vt+0x368's value): "[world] Blood Moon played ...: count 1".
//       [wm+0x98] = the time state: +8 flags (bit 11 = Blood Moon day: the time object's vt+0xe0 QueryWmIsBloodyMoonDay reads
//         [t+0x10]+8 & 0x2800 == 0x800; bit 9 = trigger, vt+0xf0 IsTrigBloodyMoon), +0x78 the Blood Moon timer: a float of game
//         seconds in the low half (live: 7684 at the load, + 60 a real second, 0 after the Blood Moon, then counting again),
//         saved next to the clock (main+0x21c83f4 writes +0x28, +0x78, +0x90, +0xc and bits 11 / 15 into the save).
//         t = [wm+0xd0] = the time object (vtable main+0x3737b08: +0xe0 main+0x5e1b34, +0xf0 main+0x21c54a8, +0x360
//         main+0x21c6814 sets [t+0x88] bit 3, +0x368 main+0x21c6824 clears bits 1, 3, 4 and sets 4).
//       Second signal (LoK's "new-day signature" role, TWM_TIMER): the timer back at 0 with no Blood Moon day, outside loads;
//         OFF unless TOTK_SORA_NET_BMTIMER=1 (the event bit was always there with it live; a save load with a 0 timer is the
//         risk it would add).
//   NETK.open_fn = te_world_open (sora_totk_netedmg.h) = Link in the world, no load, AND tw_world_open (LoK sora_world_open:
//     1 open world, 0 not, -1 not known) from the current scene. Scene manager [main+0x3add238] (hooks map s1), its scene
//     [mgr+0x1e8] (none while [mgr+0x468] bit 5: the game's own component getter main+0x89f9b0 returns NULL then), components
//     [scene+0x58][i], i < [scene+0x50] (55 live). The scene object and its components are the SAME objects in every scene
//     (live: same addresses on Sky Island and in shrine Dungeon062); two of them say where we are (found by vtable):
//       the bake component (vtable main+0x36d5e40, index 14 live): +0x18 char * = the scene's bake resource name,
//         "Bake/Scene/MainField_%s_%u_%u.bkres" in the open world, "Bake/Scene/Dungeon062.bkres" in shrine Dungeon062 -> the
//         scene name ("MainField" / "Dungeon062"). VERIFIED live s324 tcoop03b (runs p2 / s6).
//       the banc component (vtable main+0x36d5f28, index 6 live; QueryBancGetCurrentSmallDungeonName main+0x25e1620 and
//         QuerySmallDungeonType main+0x2717d5c take it through main+0x89f9b0(mgr, 6)): +0xecf8 = its small-dungeon object
//         (NULL on Sky Island live: no shrine), whose +0x150 is non-NULL while a shrine is the current small dungeon (VERIFIED
//         static: both queries test both; live in Dungeon062) and +0x148 char * = that shrine's name ("Dungeon062" live).
//     Open = scene "MainField" and no shrine. The Depths (Banc/MinusField) are GUESSED to load inside MainField (one world,
//     LoK's 3D distances keep them apart); a temple's own scene (Banc/LargeDungeon), NormalStage, BossVehicle = not open
//     (their bake names are not seen live: any name that is not MainField counts as not open, LoK's Divine Beast rule).
//   net_set_area(tw_area) (LoK sora.c net_set_area(area_now()), sora_area.h's text): "MainField" in the open world, the
//     shrine's name in a shrine, "" = not known (LoK: never hidden). Tears sent "MainField" always before.
// Keys (start-time, Tears has no live file):
//   TOTK_SORA_NET_WORLDLOG=1   (LoK set worldlog 1) a "[world]" line on every change of the count / scene / open, at most one
//                              per 10 s otherwise: the raw reads behind them
//   TOTK_SORA_NET_BMPLAY=<s>   (LoK set bmplay 1, one shot; LAB ONLY) at world second s ask the game for a Blood Moon the way
//                              its own "memory shortage" request does: the time object's +0x88 bit 1 (IsTrigBloodyMoon's
//                              forced answer, cleared by OneShotDone's vt+0x368). The game played it at 8 am (run p1).
//   TOTK_SORA_NET_BMTIMER=1    the second signal on (above)
//   TOTK_SORA_NET_WORLDWALK=a,b  TEST AID (lab only): tw_walk below
#pragma once
#ifdef SORA_TOTK_NET
#include "sora_totk_networld_core.h"

#define TW_WM_PTR 0x7003a83968ull      // main+0x3a83968: WorldMgr *
#define TW_SCENE_MGR 0x7003add238ull   // main+0x3add238: the scene manager * (R/frame_rate.c player_pos)
#define TW_COMP_BANC 6                  // its index seen live (s324 tcoop03b, MainField + shrine Dungeon062); found by class anyway
#define TW_VT_BANC 0x70036d5f28ull      // main+0x36d5f28: the banc scene component's vtable (live, both scenes)
#define TW_COMP_BAKE 14
#define TW_VT_BAKE 0x70036d5e40ull      // main+0x36d5e40: the scene bake component's vtable (live, both scenes)

static struct {
    bool on_said;
    int log, bmplay_s, bmplay_done, use_timer;
    int (*rd)(uint64_t a, void *out, uint32_t n);
    int (*wr)(uint64_t a, const void *in, uint32_t n);
    TwMoon m;
    // last reads
    uint64_t wm, st, t, comp, bake, sd, sdcur, tm;
    uint32_t f60, stf;
    uint64_t t88;
    int open, shrine;
    char scene[48], shrine_name[48], area[32];
    // the [world] line
    int l_count, l_open;
    char l_scene[48];
    uint64_t log_next;
    uint32_t plays, plays_ev, plays_tm, reads_bad;
} TW = {.m = {.count = -1, .ev = -1}, .open = -1, .shrine = -1, .l_count = -2, .l_open = -2};

static uint64_t tw_p(uint64_t a) {
    uint64_t v = 0;
    return TW.rd && a && TW.rd(a, &v, 8) ? v : 0;
}
static bool tw_str(uint64_t a, char *out, int cap) {
    out[0] = 0;
    if (!a || !TW.rd) return false;
    char b[48];
    int n = cap < (int)sizeof b ? cap : (int)sizeof b;
    if (!TW.rd(a, b, (uint32_t)n)) return false;
    for (int i = 0; i < n; i++) {
        if (!b[i]) { memcpy(out, b, (size_t)i + 1); return true; }
        if ((unsigned char)b[i] < 0x20 || (unsigned char)b[i] > 0x7e) return false;
    }
    return false;
}
static void tw_count_env(void) {
    char b[16];
    snprintf(b, sizeof b, "%d", TW.m.count);
    SetEnvironmentVariableA("SORA_TOTK_BMCOUNT", b);
}

// a scene component by its class (vtable): index `hint` first, then the others (n <= 256: bounded reads of the list)
static uint64_t tw_comp(uint64_t comps, int n, int hint, uint64_t vt) {
    uint64_t c = hint < n ? tw_p(comps + 8ull * (uint64_t)hint) : 0;
    if (c && tw_p(c) == vt) return c;
    for (int i = 0; i < n; i++)
        if (i != hint && (c = tw_p(comps + 8ull * (uint64_t)i)) && tw_p(c) == vt) return c;
    return 0;
}
// the scene: its name (TW.scene, "" = not known) and the shrine slot (TW.shrine 1 / 0 / -1, TW.shrine_name)
static void tw_scene_read(void) {
    uint64_t mgr = tw_p(TW_SCENE_MGR), sc = 0, comps = 0;
    uint32_t busy = 0;
    int32_t n = 0;
    TW.comp = TW.bake = TW.sd = TW.sdcur = 0;
    TW.scene[0] = TW.shrine_name[0] = 0;
    TW.shrine = -1;
    if (!mgr || !TW.rd(mgr + 0x468, &busy, 4) || (busy & 0x20)) return;   // (main+0x89f9b0: no component while bit 5)
    sc = tw_p(mgr + 0x1e8);
    if (!sc || !TW.rd(sc + 0x50, &n, 4) || n <= 0 || n > 256 || !(comps = tw_p(sc + 0x58))) return;
    char b[48];
    if ((TW.bake = tw_comp(comps, n, TW_COMP_BAKE, TW_VT_BAKE)) && tw_str(tw_p(TW.bake + 0x18), b, (int)sizeof b))
        tw_scene_of_bake(b, TW.scene, (int)sizeof TW.scene);
    if ((TW.comp = tw_comp(comps, n, TW_COMP_BANC, TW_VT_BANC)) && TW.rd(TW.comp + 0xecf8, &TW.sd, 8)) {
        uint64_t cur = 0;
        if (!TW.sd) TW.shrine = 0;   // (no small-dungeon object = no shrine: the queries' own first test; live on Sky Island)
        else if (TW.rd(TW.sd + 0x150, &cur, 8)) {
            TW.sdcur = cur, TW.shrine = cur != 0;
            if (cur) (void)tw_str(tw_p(TW.sd + 0x148), TW.shrine_name, (int)sizeof TW.shrine_name);
        }
    }
}

// TEST AID (lab only, never for players): TOTK_SORA_NET_WORLDWALK=<a>,<b> holds the exe's test pad stick up (sora_totk_test_stick,
// as the s320 seek aid drives Link) from world second a to b: walks Link into the shrine he faces for the scene check's lab round
static void tw_walk(bool loading) {
    static const char *pw;
    static bool said;
    static void (*stick)(int32_t, int32_t, int);
    if (!said) {
        said = true, pw = sora_totk_cfg("TOTK_SORA_NET_WORLDWALK");
        if (pw && *pw) stick = (void (*)(int32_t, int32_t, int))(void *)GetProcAddress(GetModuleHandleA(NULL), "sora_totk_test_stick");
        if (pw && *pw) LOG("[world] TEST AID TOTK_SORA_NET_WORLDWALK=%s: stick up %s", pw, stick ? "(sora_totk_test_stick)" : "NOT possible: no sora_totk_test_stick");
    }
    if (!stick || loading) return;
    double a = atof(pw), b = strchr(pw, ',') ? atof(strchr(pw, ',') + 1) : a + 10, ws = sora_totk_world_s();
    if (ws >= a && ws < b) stick(0, 32767, 6);
}

// one poll (tnet_frame + tnet_present: a few checked reads); loading = this update is a load / not in the world
static void tw_poll(bool loading) {
    tw_walk(loading);
    if (!TW.rd) return;
    uint64_t now = GetTickCount64();
    TW.wm = tw_p(TW_WM_PTR);
    bool world = TW.wm != 0, tm_ok = false;
    int ev = -1, bloody = 0;
    TW.st = TW.t = TW.tm = TW.t88 = 0, TW.f60 = TW.stf = 0;
    if (world) {
        if (TW.rd(TW.wm + 0x60, &TW.f60, 4)) ev = (TW.f60 >> 20) & 1;
        else TW.reads_bad++;
        TW.st = tw_p(TW.wm + 0x98);
        TW.t = tw_p(TW.wm + 0xd0);
        if (TW.t) TW.t88 = tw_p(TW.t + 0x88);
        if (TW.st && TW.rd(TW.st + 8, &TW.stf, 4) && TW.rd(TW.st + 0x78, &TW.tm, 8)) tm_ok = !loading, bloody = (TW.stf >> 11) & 1;
    }
    int was = TW.m.count;
    int sig = tw_moon_step(&TW.m, world, ev, tm_ok, TW.tm, bloody, TW.use_timer != 0, now);
    if (TW.m.count != was) tw_count_env();
    if (sig) {
        TW.plays++;
        if (sig == TWM_EVENT) TW.plays_ev++;
        else TW.plays_tm++;
        LOG("[world] Blood Moon played (%s): count %d", sig == TWM_EVENT ? "the WorldMgr's Blood Moon event ended (OneShotDoneBloodyMoonWorldMgr)"
            : "the Blood Moon timer went back to 0 (no Blood Moon day)", TW.m.count);
    }
    tw_scene_read();
    TW.open = loading ? -1 : tw_open_of(TW.scene, TW.shrine);
    if (!loading) tw_area_of(TW.scene, TW.shrine, TW.shrine_name, TW.area, (int)sizeof TW.area);   // (a load keeps the last one)
    // LoK bmplay (lab only): the game's own request bit
    if (TW.bmplay_s > 0 && !TW.bmplay_done && world && !loading && TW.t && sora_totk_world_s() >= TW.bmplay_s) {
        TW.bmplay_done = 1;
        uint8_t b = 0;
        bool ok = TW.wr && TW.rd(TW.t + 0x88, &b, 1) && (b |= 2, TW.wr(TW.t + 0x88, &b, 1));
        LOG("[world] Blood Moon requested (TOTK_SORA_NET_BMPLAY: the time object's +0x88 bit 1) %s: count %d, event %d, day %d",
            ok ? "ok" : "FAILED (no sora_totk_mem_write / not readable)", TW.m.count, ev, bloody);
    }
    if (TW.log && (TW.m.count != TW.l_count || TW.open != TW.l_open || strcmp(TW.scene, TW.l_scene) || now >= TW.log_next)) {
        LOG("[world] Blood Moon count %d (event %d, day %d, trig %d, timer %016llx, wm+0x60 %08x, t+0x88 %llx); scene \"%s\" (bake comp %s, banc comp %s), shrine %d \"%s\", open %d, area \"%s\"%s", TW.m.count, ev, bloody, (TW.stf >> 9) & 1, (unsigned long long)TW.tm, TW.f60,
            (unsigned long long)TW.t88, TW.scene, TW.bake ? "ok" : "-", TW.comp ? "ok" : "-", TW.shrine, TW.shrine_name,
            TW.open, TW.area, loading ? " (loading)" : "");
        TW.l_count = TW.m.count, TW.l_open = TW.open, TW.log_next = now + 10000;
        snprintf(TW.l_scene, sizeof TW.l_scene, "%s", TW.scene);
    }
}

// LoK sora_world_bloodmoon_count / sora_world_open (NETK.moons_fn / open_fn's world half)
static int tw_bloodmoon_count(void) { return TW.m.count; }
static int tw_world_open(void) { return TW.open; }
static const char *tw_area(void) { return TW.area; }

static void tw_init(void) {
    HMODULE x = GetModuleHandleA(NULL);
    TW.rd = (int (*)(uint64_t, void *, uint32_t))(void *)GetProcAddress(x, "sora_totk_mem_read");
    TW.wr = (int (*)(uint64_t, const void *, uint32_t))(void *)GetProcAddress(x, "sora_totk_mem_write");
    char b[16];
    if (GetEnvironmentVariableA("SORA_TOTK_BMCOUNT", b, sizeof b) > 0) TW.m.count = atoi(b);   // (a hot reload keeps it)
    const char *e = sora_totk_cfg("TOTK_SORA_NET_WORLDLOG");
    TW.log = e && *e && *e != '0';
    e = sora_totk_cfg("TOTK_SORA_NET_BMPLAY");
    TW.bmplay_s = e && *e ? atoi(e) : 0;
    e = sora_totk_cfg("TOTK_SORA_NET_BMTIMER");
    TW.use_timer = e && *e && *e != '0';
    LOG("[tnet] stage 3: Blood Moon count from the WorldMgr's Blood Moon event (main+0x3a83968 +0x60 bit 20)%s, count %d; open world = "
        "the scene's banc \"MainField\" with no shrine loaded (scene comp %d); %s; world log %d%s", TW.use_timer ? " + the timer reset" : "",
        TW.m.count, TW_COMP_BANC, TW.rd ? "sora_totk_mem_read" : "NO sora_totk_mem_read: count + scene not known", TW.log,
        TW.bmplay_s ? " (BMPLAY lab request armed)" : "");
}
#endif
