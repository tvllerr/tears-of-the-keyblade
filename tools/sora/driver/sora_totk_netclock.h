// Sora in TotK (Tears of the Keyblade), co-op plan row L1 (s325 helper tcoop06, report
// D:/SoraBotW/recon/s325/S325_HELPER_TCOOP06.md): the room clock. Legend of Kairi's runtime/sora_clock.h runs AS-IS (it comes
// with LoK's net core: the leader's game writes the room's time of day, the guests hold their game's hour there; story key
// botw.clock:world over the UDP room's story). LoK binds its game through exe exports by name (ck_resolve: BotW's
// test_warp_hour / test_warp_hold_hour); the co-op build compiles it with -DSORA_CLOCK_NO_EXE (build_driver.sh) and this
// header gives LoK's binding Tears' answers instead, before the first ck_frame (tck_init, from tnet_frame's first run):
//   CK.hour      the exe's sora_totk_clock_hour (runtime/sora_clock_win.c), -1 while Link is not in the world or a load runs
//   CK.hold      the exe's sora_totk_clock_hold (a SOFT hold: TotK's own time request when its clock is off; see that file)
//   CK.env       out[0] = the game's own hour x 15 (LoK's 0..360 scale): LoK's drift check (a game clock that ran off a hold)
//   CK.inworld   Link in the world, no load (LoK sora_clock_in_world: a leader on the title / in a load writes nothing)
//   CK.open      tw_world_open (sora_totk_networld.h, LoK sora_world_open: MainField without a shrine = 1)
//   CK.moons     tw_bloodmoon_count (the Blood Moons this game played, LoK sora_world_bloodmoon_count; the guests' kill lists)
// NOT hooked (LoK's own "not hooked" answers): weather / weather force / climate (TotK's weather write is a GUESS, plan row L1
// leaves it), Blood Moon play / busy (a guest never plays the room's Blood Moon here), the paraglider clock gate (BotW only),
// save reads (fs_save_event: a leader's Load writes its save's hour as LoK's mclocktake 0 did).
// DEFAULT (s325 tcoop06): TCK_MCLOCK_LOK 0 = the room clock is OFF unless asked (TOTK_SORA_MCLOCK=1 at start, or the live
// key mclock 1); LoK's own default (on in a UDP room with a friend) once the main session's two-copy lab passes: flip
// TCK_MCLOCK_LOK to 1 (as esync went, s325). TOTK_SORA_MCLOCK=0 is always off.
// Keys: LoK's own through TOTK_SORA_NET_SET (mclock 0|1, mclockfake <hour> = the guest path against a fake clock, also with
// no friend, mclocktake, mclockmid, mclockwx). Older exe (no sora_totk_clock_* exports) = LoK's "the room clock stays off".
#pragma once
#ifdef SORA_TOTK_NET
#ifndef SORA_CLOCK_NO_EXE
#error "the Tears co-op driver builds LoK's room clock with -DSORA_CLOCK_NO_EXE (tools/sora/build_driver.sh)"
#endif

#ifndef TCK_MCLOCK_LOK
#define TCK_MCLOCK_LOK 1  // s326: ON like LoK (two-copy lab s326c06a PASS); TOTK_SORA_MCLOCK=0 = off
#endif

static struct {
    float (*hour)(int *held);
    float (*now)(void);
    void (*hold)(float hour);
    int (*stats)(unsigned out[4]);
    bool link_ok;   // Link in the world at the last world update (tnet_frame)
    bool inited;
} TCK;

static bool tck_in_world(void) { return TCK.link_ok && !(sora_totk_world_flags() & 2); }
static float tck_hour(bool *held) {
    int h = 0;
    *held = false;
    if (!TCK.hour || !tck_in_world()) return -1.0f;
    float r = TCK.hour(&h);
    *held = h != 0;
    return r;
}
static void tck_hold(float hour) { if (TCK.hold) TCK.hold(hour); }
static bool tck_env(float out[4]) {
    float h = TCK.now && tck_in_world() ? TCK.now() : -1.0f;
    out[0] = h >= 0 ? h * 15.0f : -1.0f, out[1] = out[2] = out[3] = -1.0f;
    return h >= 0;
}
static int tck_inworld(void) { return tck_in_world() ? 1 : 0; }
static int tck_open(void) { return tw_world_open(); }
static int tck_moons(void) { return tw_bloodmoon_count(); }

static void tck_init(void) {
    if (TCK.inited) return;
    TCK.inited = true;
    HMODULE x = GetModuleHandleA(NULL);
    TCK.hour = (float (*)(int *))(void *)GetProcAddress(x, "sora_totk_clock_hour");
    TCK.now = (float (*)(void))(void *)GetProcAddress(x, "sora_totk_clock_now");
    TCK.hold = (void (*)(float))(void *)GetProcAddress(x, "sora_totk_clock_hold");
    TCK.stats = (int (*)(unsigned *))(void *)GetProcAddress(x, "sora_totk_clock_stats");
    if (TCK.hour && TCK.hold) {   // (LoK ck_resolve's SORA_CLOCK_NO_EXE path: the pointers are ours; it checks hour + hold)
        CK.hour = tck_hour, CK.hold = tck_hold, CK.env = TCK.now ? tck_env : NULL;
        CK.inworld = tck_inworld, CK.open = tck_open, CK.moons = tck_moons;
    }
    const char *e = tnet_env("SAVAGEWIND_SORA_MCLOCK");   // (the shim: TOTK_SORA_MCLOCK, env or totk.ini)
    if (!TCK_MCLOCK_LOK && !(e && *e)) CK.on = 0;   // (LoK's CK.on -1 = decide in the room; the live key mclock still sets it)
    LOG("[tnet] L1: the room clock (LoK sora_clock.h): %s", TCK.hour && TCK.hold ? "TotK's hour + soft hold (sora_totk_clock_*), the world test, "
        "open world, Blood Moon count; weather / Blood Moon play not hooked" : "OFF: this totk.exe has no sora_totk_clock_hour / _hold (NEEDS EXE RELINK)");
    LOG("[tnet] L1: room clock compiled default %s (TCK_MCLOCK_LOK %d); this start: %s", TCK_MCLOCK_LOK ? "LoK's (on in a UDP room with a friend)" : "OFF",
        TCK_MCLOCK_LOK, e && *e ? (atoi(e) ? "on (TOTK_SORA_MCLOCK)" : "off (TOTK_SORA_MCLOCK)") : CK.on == 0 ? "off (TOTK_SORA_MCLOCK=1 or set mclock 1 = on)" : "LoK's rule");
}
// every world update (tnet_frame, before net_frame): Link's world state for the hooks above
static void tck_frame(bool link_in_world) { TCK.link_ok = link_in_world; }
// the 10 s stats line's part (tnet_stats_tick), "" when the exe has no stats
static void tck_stats_txt(char *out, int cap) {
    unsigned s[4] = {0, 0, 0, 0};
    char st[24];
    ck_state(st, (int)sizeof st);
    if (TCK.stats && TCK.stats(s))
        snprintf(out, (size_t)cap, "clock %s (game %.2f, requests %u, deferred %u, refused %u, last off %u s)", st, TCK.now ? TCK.now() : -1.0, s[0], s[1], s[2], s[3]);
    else snprintf(out, (size_t)cap, "clock %s", st);
}
#endif
