// Sora in TotK (Tears of the Keyblade), s337 tfire (J9 gap #6 "Fire does not light campfires, torches or cooking pots"):
// Sora's Fire lights TotK's fire objects, ported from Legend of Kairi (D:/SoraBotW/src/sw-a41 runtime/sora.c fire_world +
// fire_world_body's fire-object half, the exe's linkpos.c fire_name_ok / fire_note / linkpos_fire_ignite). Included once by
// sora_totk.c AFTER sora_totk_firelight.h (its FL_PARTS / fl_name_ok = LoK's fire_name_ok) and sora_totk_magic.h (the hook).
// Game thread (the driver's update; the co-op driver's tnet_frame right after it).
//
// LoK: each Fire wave (0 / 18 / 36) of Sora's, every listed fire object (FireWood, CookSet, Torch, Candle, Lamp, IvyBurn by name,
// no enemy, within FIRE_DIST 20 m of Link) whose feet are within g_fire_obj_r 2.6 m (horizontal) of the caster's feet and
// between 1.5 m below and 3 m above them gets linkpos_fire_ignite: BotW's chemical set burning (skipped by itself when it is
// not burnable or burns already). Log "[sora] fire world (sora[, last]): lit N <names> ..." (Tears, s339 tfire3b: "asked N": the
// request is set at the wave, the read-back line says whether it burns). A friend's wave (sora_net_fire.h ->
// fire_world_remote) does the same fire objects in the receiver's world (sora_totk_netfire.h calls fi_ring here).
// NOT ported (not in the gap, each its own question): LoK's enemies set burning (fireburn), the flint sparks at each burnable
// (firespkat), the fireworld 2 grass bursts; Donald's Fire (Tears' party core has no fire_world: GAP, as sora_totk_netfire.h).
// Tears (TotK 1.4.3):
//   the list   exe sora_totk_find_actors per LoK name part (s322 updraft2 VERIFIED), fl_name_ok, sora_totk_actor_mtx, 20 m of Link
//              (read at the wave: a wave is 3 per cast, no per-frame list needed)
//   ignite     exe sora_totk_ignite (runtime/sora_chem_win.c, s337; fixed s339 tfirere): TotK's own OneShotChemicalRequestIgnite call
//              main+0x1b34a44(chem, 2, -1) on the actor's chemical (VERIFIED static s339; s337 had main+0x1b35038 = RequestDry). LoK's codes 1 / 2 / 0 / -1.
//   gate       (s339 tfire3b) only a running actor (BaseProc state 4, fi_state_ok) gets the request; paused / asleep = skipped
//   read-back  each object asked here: TotK's burning state (sora_totk_chem_state which 1, the state firelight reads) FI_CHECK_S
//              world s later, one log line ("burning (TotK chem state 2)" or "NOT burning"; "(a friend's wave)" for one from
//              co-op). Only this counts an object as lit (fi_lit)
// Key (start-time, Tears has no live file): TOTK_SORA_FIRE_IGNITE=0|1 (totk.ini sora_fire_ignite), default FI_DEFAULT
// (sora_totk_fireignite_core.h; 1 since s342). 0 = nothing looked up, the hook stays NULL, fi_ring answers 0: exactly the driver before.
// TEST AID (never a player key): TOTK_SORA_TEST_SEEK_FIRE=1 with TOTK_SORA_TEST_SEEK=1: the seek aid's targets = the UNLIT fire
// objects (nearest first), so a scripted run walks Link to one and casts (TOTK_SORA_TEST_SEEK_BTN 0x41 = Fire).
// Host test: fireignite_test.c (the pure part, sora_totk_fireignite_core.h).
#pragma once
#include "sora_totk_fireignite_core.h"

typedef int (*FiIgniteFn)(uint64_t, uint32_t);   // exe sora_totk_ignite
#define FI_CAND 512          // candidates read per name part (the pool walk stops at this many: TotK loads 100+ "FireWood" names)
#define FI_PEND 8            // objects waiting for their read-back
#define FI_CHECK_S 0.5       // world s from the ignite to the read-back
static struct {
    int on;
    FiIgniteFn ign;
    FlFindsFn finds;
    FlChemFn chem;
    FlMtxFn mtx;
    int (*rd)(uint64_t, void *, uint32_t);   // exe sora_totk_mem_read (s339: the place fallback below; NULL = no fallback)
    int (*pw)(uint64_t, uint32_t[6]);        // exe sora_totk_proc_words (TEST raw lines only)
    bool raw;                                // TEST AID TOTK_SORA_TEST_FIRE_RAW=1: the raw chemical bytes at each ignite / read-back
    double t;                // the world clock of the last fi_tick
    struct { uint64_t a; uint32_t id; double due; char nm[48]; bool rx; } pend[FI_PEND];   // (rx: from a friend's wave)
    unsigned waves, asked, lit, rx_lit, ok_n, no_n, skip_n;   // (s339 tfire3b: lit / rx_lit = read back burning; skip_n = not running)
} FI;

// (s339) a fire object's place, m. The model's world matrix (sora_totk_actor_mtx, column 3) first. Some static placed
// fire objects have a model matrix that stays all zero (s339 lab t2: SkyObj_LargeTorch_B_01 on Great Sky Island read
// 0 0 0 while its chemical read state 0): then the actor's own place, actor +0x2b4 (TOTK_HOOKS_MAP "Actor base fields",
// VERIFIED live), read only after _actor_mtx said the actor is alive. 0 = no place.
static bool fi_pos(uint64_t a, uint32_t id, float pos[3]) {
    return fl_pos(FI.mtx, FI.rd, a, id, pos);   // (s339 tfirere: the same rule as the fire light's list, firelight.h fl_pos)
}

// (s339 tfirere) TEST AID TOTK_SORA_TEST_FIRE_RAW=1 (never a player key): one line per fire object (rc = the BaseProc state
// read "before" (s339 tfire3c: no wake any more), the ignite result "after", the burning read "readback") with its BaseProc state
// (+0x24: 4 calc, 5 asleep) + request flags (+0x28), then one per chemical element (up to 4): body = [element+0x10] bytes
// +0x08, +0x7d state (2 burning) .. +0x87 (+0x85 forced state, +0x86 the ignite request main+0x1b34a44 writes, +0x87 the
// extinguish request main+0xb2b804 writes; 0xff = none), u16 +0x90, u32 +0x94, the element owner [body+0x60]'s vtable and its
// slots +0x58 / +0x168 (the gates of TotK's ignite decision main+0x549998 / main+0x18dd264). Reads only (exe sora_totk_mem_read).
static void fi_raw(const char *when, uint64_t a, uint32_t id, const char *nm, int wk) {
    if (!FI.raw || !FI.rd) return;
    uint32_t pw[6] = {0};
    int pok = FI.pw ? FI.pw(a, pw) : 0;
    uint64_t comps = 0, chem = 0;
    if (FI.rd(a + 0x228, &comps, 8) && comps) FI.rd(comps + 0x180, &chem, 8);
    LOG("[sora] fire world: TEST raw %s %s id %u rc %d proc %d state %u flags 0x%x calc 0x%x chem 0x%llx", when, nm, id, wk, pok,
        pw[0], pw[1], pw[5], (unsigned long long)chem);
    if (!chem) return;
    uint64_t head = chem + 0x40, p = 0;
    int32_t off = 0;
    FI.rd(chem + 0x48, &p, 8), FI.rd(chem + 0x54, &off, 4);
    for (int n = 0; p && p != head && n < 4; n++) {
        uint64_t body = 0, own = 0, vt = 0, s58 = 0, s168 = 0;
        uint8_t b8 = 0, st[11] = {0};
        uint16_t f90 = 0;
        uint32_t f94 = 0;
        FI.rd(p - (uint64_t)(int64_t)off + 0x10, &body, 8);
        if (body && FI.rd(body + 0x08, &b8, 1)) {
            FI.rd(body + 0x7d, st, sizeof st), FI.rd(body + 0x90, &f90, 2), FI.rd(body + 0x94, &f94, 4);
            if (FI.rd(body + 0x60, &own, 8) && own && FI.rd(own, &vt, 8) && vt) FI.rd(vt + 0x58, &s58, 8), FI.rd(vt + 0x168, &s168, 8);
        }
        LOG("[sora] fire world: TEST raw %s   elem %d body 0x%llx +8 %02x st %02x %02x %02x %02x %02x %02x %02x %02x | %02x %02x %02x f90 %04x f94 %08x vt 0x%llx s58 0x%llx s168 0x%llx",
            when, n, (unsigned long long)body, b8, st[0], st[1], st[2], st[3], st[4], st[5], st[6], st[7], st[8], st[9], st[10], f90, f94,
            (unsigned long long)vt, (unsigned long long)s58, (unsigned long long)s168);
        uint64_t nx = 0;
        if (!FI.rd(p + 8, &nx, 8)) break;
        p = nx;
    }
}

// the fire objects within reach of c (LoK fire_world_body's loop): each running one ignited. -> the requests set ("asked";
// s339 tfire3b: "lit" is counted later, by the read-back in fi_tick), names into nm (may be NULL), *reach = the objects in
// reach. rx = a friend's wave (its read-back line says so). 0 when the key is off or the exe has no ignite.
static int fi_ring(const float c[3], char *nm, size_t nmcap, int *reach, bool rx) {
    if (reach) *reach = 0;
    if (nm && nmcap) nm[0] = 0;
    if (!FI.on || !FI.ign || !FI.finds || !FI.mtx) return 0;
    float lp[3];
    if (!sora_totk_link_pos(lp)) return 0;
    static uint64_t a[FI_CAND];
    static uint32_t id[FI_CAND];
    static char nms[FI_CAND][48];
    uint64_t seen[FL_MAX];
    int ns = 0, asked = 0;
    for (size_t p = 0; p < sizeof FL_PARTS / sizeof *FL_PARTS; p++) {
        int k = FI.finds(FL_PARTS[p], a, id, nms, FI_CAND);
        for (int i = 0; i < k; i++) {
            if (!fl_name_ok(nms[i])) continue;
            float pos[3];
            if (!fi_pos(a[i], id[i], pos)) continue;
            // (s339 tfire3c, review339f L3) the reach test BEFORE the FL_MAX cap: the cap (and the de-dupe) only count the
            // objects in reach, so a place with 48+ named fire objects within 20 m (a lamp-lit town) never hides one in reach
            if (!fi_in_list(pos, lp) || !fi_in_reach(pos, c)) continue;   // (LoK's list: FIRE_DIST of Link; then the reach)
            bool dup = false;
            for (int j = 0; j < ns && !dup; j++) dup = seen[j] == a[i];
            if (dup || ns >= FL_MAX) continue;
            seen[ns++] = a[i];
            if (reach) (*reach)++;
            // (s339 tfire3b) the request only on a running actor (fi_state_ok: BaseProc +0x24 == 4): a paused (6) or asleep (5)
            // one would keep it set. Read through the exe's mem_read, after _actor_mtx (fi_pos) said the actor is alive. No
            // mem_read (an exe older than the real ignite anyway) = no call. (s339 tfire3c, review339f M1) NO wake first any more
            // (tfirere's sora_totk_wake call is gone): an object TotK keeps asleep stays asleep and unlit, as LoK never wakes one.
            uint32_t st = 0;
            bool st_ok = FI.rd && FI.rd(a[i] + 0x24, &st, sizeof st);
            fi_raw("before", a[i], id[i], nms[i], st_ok ? (int)st : -1);
            if (!fi_state_ok(st_ok, st)) {
                FI.skip_n++;
                if (FI.raw) LOG("[sora] fire world: TEST raw skip %s id %u: BaseProc state %u, not running (no request)", nms[i], id[i], st);
                continue;
            }
            int rc = FI.ign(a[i], id[i]);
            fi_raw("after", a[i], id[i], nms[i], rc);
            if (!fi_asked(rc)) continue;
            asked++;
            if (nm && strlen(nm) + strlen(nms[i]) + 2 < nmcap) strcat(nm, " "), strcat(nm, nms[i]);
            for (int s = 0; s < FI_PEND; s++)
                if (!FI.pend[s].a) {
                    FI.pend[s].a = a[i], FI.pend[s].id = id[i], FI.pend[s].due = FI.t + FI_CHECK_S, FI.pend[s].rx = rx;
                    snprintf(FI.pend[s].nm, sizeof FI.pend[s].nm, "%s", nms[i]);
                    break;
                }
        }
    }
    return asked;
}

// sora_totk_magic.h g_mg_fire_ign: one Fire wave of Sora's (LoK fire_world -> fire_world_body, who "sora"), c = his feet
static void fi_wave(const float c[3], bool last) {
    char nm[128];
    int reach = 0, asked = fi_ring(c, nm, sizeof nm, &reach, false);
    FI.waves++, FI.asked += (unsigned)asked;
    // (s339 tfire3b) "asked", not LoK's "lit": whether it burns is the read-back line 0.5 s later
    LOG("[sora] fire world (sora%s): asked %d%s (%d fire objects in reach)", last ? ", last" : "", asked, nm, reach);
}

// every update (t = the world clock): the read-backs that are due
static void fi_tick(double t) {
    FI.t = t;
    if (!FI.on) return;
    for (int s = 0; s < FI_PEND; s++) {
        if (!FI.pend[s].a || t < FI.pend[s].due) continue;
        int st = FI.chem ? FI.chem(FI.pend[s].a, FI.pend[s].id, 1) : -1;
        fi_raw("readback", FI.pend[s].a, FI.pend[s].id, FI.pend[s].nm, st);
        if (fi_lit(st)) FI.ok_n++, FI.lit++, FI.rx_lit += FI.pend[s].rx;   // (s339 tfire3b: the only place "lit" is counted)
        else FI.no_n++;
        LOG("[sora] fire world: %s %s %.1f s after the ignite%s", FI.pend[s].nm, st == 1 ? "burning (TotK chem state 2)" : st == 0 ? "NOT burning" : "gone / unreadable", FI_CHECK_S,
            FI.pend[s].rx ? " (a friend's wave)" : "");
        FI.pend[s].a = 0;
    }
}

// TEST AID TOTK_SORA_TEST_SEEK_FIRE: the seek aid's list = the unlit fire objects within radius of Link, nearest first
static int fi_seek_list(SoraTotkEnemy *out, int max, float radius) {
    float lp[3];
    if (!FI.finds || !FI.mtx || !FI.chem || max <= 0 || !sora_totk_link_pos(lp)) return 0;
    static uint64_t a[FI_CAND];
    static uint32_t id[FI_CAND];
    static char nms[FI_CAND][48];
    static SoraTotkEnemy l[FL_MAX];
    static double census_t = -1e9;
    bool census = FI.t - census_t >= 5.0;   // (a census line per name part every 5 world s: found / in radius / by state)
    if (census) census_t = FI.t;
    int n = 0;
    for (size_t p = 0; p < sizeof FL_PARTS / sizeof *FL_PARTS; p++) {
        int k = FI.finds(FL_PARTS[p], a, id, nms, FI_CAND), inr = 0, st0 = 0, st1 = 0, stx = 0;
        float bd = 1e9f;
        char bn[48] = "-";
        for (int i = 0; i < k; i++) {
            float m[12] = {0}, pos[3] = {0};
            if (census && i < 6) {   // (s339 TEST AID detail: why a found name is or is not listed)
                bool nok = fl_name_ok(nms[i]), mok = nok && FI.mtx(a[i], id[i], m), pok = mok && fi_pos(a[i], id[i], pos);
                LOG("[sora] fire world: TEST census %s #%d %s name_ok %d mtx %d (%.1f %.1f %.1f) place %d at %.1f %.1f %.1f (%.1f m) state %d",
                    FL_PARTS[p], i, nms[i], nok, mok, m[3], m[7], m[11], pok, pos[0], pos[1], pos[2],
                    pok ? sqrtf((pos[0] - lp[0]) * (pos[0] - lp[0]) + (pos[1] - lp[1]) * (pos[1] - lp[1]) + (pos[2] - lp[2]) * (pos[2] - lp[2])) : -1.f,
                    mok ? FI.chem(a[i], id[i], 1) : -9);
            }
            if (!fl_name_ok(nms[i]) || !fi_pos(a[i], id[i], pos)) continue;
            m[3] = pos[0], m[7] = pos[1], m[11] = pos[2];
            float dx = m[3] - lp[0], dy = m[7] - lp[1], dz = m[11] - lp[2], d = sqrtf(dx * dx + dy * dy + dz * dz);
            if (d > radius) continue;
            int st = FI.chem(a[i], id[i], 1);
            inr++, st0 += st == 0, st1 += st == 1, stx += st < 0;
            if (st == 0 && d < bd) bd = d, snprintf(bn, sizeof bn, "%s", nms[i]);
            if (st != 0 || n >= FL_MAX) continue;
            bool dup = false;
            for (int j = 0; j < n && !dup; j++) dup = l[j].actor == a[i];
            if (dup || d > radius) continue;
            SoraTotkEnemy *e = &l[n++];
            memset(e, 0, sizeof *e);
            e->actor = a[i], e->id = id[i], e->state = 4, e->pos[0] = m[3], e->pos[1] = m[7], e->pos[2] = m[11], e->dist = d;
            e->life = 1, e->max_life = 1;   // (never a kill: the run ends by its timer, as the TBOX aid)
            snprintf(e->name, sizeof e->name, "%s", nms[i]);
        }
        if (census)
            LOG("[sora] fire world: TEST census %s: %d found%s, %d within %.0f m (unlit %d, burning %d, unreadable %d), nearest unlit %s %.1f m",
                FL_PARTS[p], k, k >= FI_CAND ? " (list FULL)" : "", inr, radius, st0, st1, stx, bn, bd < 1e8f ? bd : -1.0f);
    }
    for (int i = 1; i < n; i++)   // (nearest first)
        for (int j = i; j > 0 && l[j - 1].dist > l[j].dist; j--) { SoraTotkEnemy x = l[j]; l[j] = l[j - 1], l[j - 1] = x; }
    if (n > max) n = max;
    memcpy(out, l, (size_t)n * sizeof *out);
    return n;
}

static void fi_init(void) {   // (sora_totk.c's init chain, after fire_init + seek_init)
    FI.on = fi_on_from(sora_totk_cfg("TOTK_SORA_FIRE_IGNITE"));
    const char *e = sora_totk_cfg("TOTK_SORA_TEST_SEEK_FIRE");
    bool test = e && *e == '1';   // (TEST AID: works with the key off too, for the key-0 control round)
    if (!FI.on && !test) {
        LOG("[sora] fire ignite off (TOTK_SORA_FIRE_IGNITE=1 = LoK's fire world: Sora's Fire lights campfires, pots, torches)");
        return;
    }
    HMODULE exe = GetModuleHandleA(NULL);
    FI.ign = (FiIgniteFn)(void *)GetProcAddress(exe, "sora_totk_ignite");
    FI.finds = (FlFindsFn)(void *)GetProcAddress(exe, "sora_totk_find_actors");
    FI.chem = (FlChemFn)(void *)GetProcAddress(exe, "sora_totk_chem_state");
    FI.mtx = (FlMtxFn)(void *)GetProcAddress(exe, "sora_totk_actor_mtx");
    FI.rd = (int (*)(uint64_t, void *, uint32_t))(void *)GetProcAddress(exe, "sora_totk_mem_read");
    FI.pw = (int (*)(uint64_t, uint32_t[6]))(void *)GetProcAddress(exe, "sora_totk_proc_words");
    e = sora_totk_cfg("TOTK_SORA_TEST_FIRE_RAW");
    FI.raw = e && *e == '1';
    if (FI.raw) LOG("[sora] fire world: TEST AID TOTK_SORA_TEST_FIRE_RAW: raw chemical bytes per ignite (mem_read %d, proc_words %d)", !!FI.rd, !!FI.pw);
    bool ok = FI.ign && FI.finds && FI.mtx;
    if (FI.on && ok) g_mg_fire_ign = fi_wave;
    if (FI.on)
        LOG("[sora] fire world: %s", ok ? "on (Sora's Fire waves light the fire objects within 2.6 m: LoK's fire world)"
                                        : !FI.ign ? "this exe has no sora_totk_ignite (NEEDS EXE RELINK): off" : "no sora_totk_find_actors / _actor_mtx in this exe: off");
    else LOG("[sora] fire ignite off (TOTK_SORA_FIRE_IGNITE=0; the seek TEST AID below only)");
    if (test && FI.finds && FI.mtx && FI.chem) {
        g_sk_list = fi_seek_list;
        LOG("[sora] fire world: TEST AID TOTK_SORA_TEST_SEEK_FIRE: the seek targets = the unlit fire objects");
    }
}
