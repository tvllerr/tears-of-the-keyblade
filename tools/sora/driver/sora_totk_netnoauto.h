// Sora in TotK (Tears of the Keyblade), s334 tnoauto: Legend of Kairi's roomnoauto (sw-a41 runtime/sora_net_noauto.h, LoK s289,
// default ON there since s290) for Tears. CO-OP driver only (SORA_TOTK_NET). Report D:/SoraBotW/recon/s334/S334_HELPER_TNOAUTO.md.
//
// What LoK does: in a net session with a friend, BotW's own ENEMY auto-placement (Chuchu, Keese, night Stal ...: actors made
//   with no map object, hid 0) is held off, so every copy shows only the placed (HashId) enemies esync shares; without it each
//   copy makes its own wandering enemies around its own Link and the friend never sees them. Rule: key roomnoauto + NET.on +
//   at least one live peer (party_mp_live's rule) -> every DRIVEN frame stores 5 into the AutoPlacementMgr's type-0 hold
//   byte (BotW's own setter's value); BotW's calc counts it down by 1 a run, so ~5 frames after the last store it runs out.
//   Enemies already made stay; BotW's own holds are never lowered.
// The Tears form: TotK 1.4.3's AutoPlacementMgr = scene component 15 (scene mgr [main+0x3add238] -> scene [+0x1e8] ->
//   components [scene+0x58][i], i < [scene+0x50]; none while [mgr+0x468] bit 5, the game's getter main+0x89f9b0's own test),
//   vtable main+0x36d5a58 (VERIFIED static s332 tfirefar + live s334). Its flags byte +0x1a bit 3 (0x08) is what the game's
//   own AI nodes OneShotAutoPlacementMgrDisable (calc main+0x24fe8d8 -> main+0xb545d4(mgr, 3): |= 1 << 3) and
//   OneShotAutoPlacementMgrEnable (calc main+0x24fea48: &= ~0x08) flip (VERIFIED static). The mgr's placement worker
//   (main+0x5357a8, main+0x14d4f4) returns before it starts a placement while the WHOLE byte is not 0 (VERIFIED static s334;
//   the game itself sets bit 0 during loads and in a shrine, bit 1 at Lookout Landing: VERIFIED live). s334 live probe
//   (tools/sora/naprobe, one copy, Hyrule Field spot, Link standing): bit 3 clear = the worker busy and 5 actors made in 150 s
//   (r4: 3 Enemy_Treant_Broadleaf_Dummy, Animal_Insect_H, Animal_Doe_A); bit 3 set from second 1 = the worker never started
//   ([mgr+0x38] 0) and none (r5); set 40..100 s = nothing in that minute, the enemies already there stayed, and 6 actors (a
//   Keese, insects, a doe) in the 31 s after the clear (r7); the placed Bokoblins loaded as ever; a shrine load kept the bit. Unlike BotW's countdown byte it is STICKY
//   (nothing in the game clears it by itself), so the hold keeps a note whether the bit is OURS:
//     a store finds it clear      -> sets it (an atomic OR), ours from now (also when the game cleared its own: LoK's store
//                                    takes over once BotW's own byte ran out);
//     a store finds it set, ours  -> nothing (the hold goes on); set and not ours = the game's own (a quest): left alone;
//     the hold stops / the DLL unloads -> cleared (an atomic AND) only when ours. LoK's "about 5 frames later" is "at once"
//                                    here. A stop while the mgr is not there (a load) clears it at the next update that finds it.
//   GUESS: the game setting its own bit 3 WHILE ours is set cannot be told apart; the stop then clears it (no quest that does
//   that is known).
//   DIFFERENCE (a question for the main session / user, not decided here): LoK holds the Enemy type only (animals, insects,
//   fish, birds, materials keep coming). TotK's bit 3 is one switch for the whole mgr: the probe's insect + doe stopped too.
// Keys (start-time, Tears has no live file):
//   TOTK_SORA_NET_NOAUTO=0|1  (default TNA_DEFAULT 0, new; on after its two-copy lab PASS): 0 = nothing read, written or logged
//                             (exactly the driver before: LoK's own glue stays as it was, "no sw_api", nothing written).
//   LoK's live keys through TOTK_SORA_NET_SET (LoK's own net_noauto_live_set handles them): roomnoauto (LoK default 1),
//   noautolog (the per-event lines: hold started / stopped + why, mgr found / lost, the game's own bit, and every 10 s a count
//   line: enemies loaded, the new ones since the last line, whether the mgr's placement work runs; see tna_count_now).
// LoK's own glue (sora_net_noauto.h under NET_NOAUTO_GLUE, compiled into the co-op driver through sora_net.h) still runs: it
// finds no sw_api in totk.exe, so it never writes; with noautolog 1 it says so once per hold ("[noauto] AutoPlacementMgr
// pointer missing (this exe has no sw_api ...)") before this file's "[noauto] Tears ..." lines.
// Host test: netnoauto_test.c (TNA_HOST: this file against a fake exe).
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "sora_net_noauto.h"   // (LoK's pure core: na_block / na_step / na_count + texts. In the driver already in through sora_net.h)

#ifndef TNA_DEFAULT
#define TNA_DEFAULT 0   // (s334 tnoauto: new, OFF until its two-copy lab PASS)
#endif
#define TNA_SCENE_MGR 0x7003add238ull   // main+0x3add238: the scene manager * (hooks map; sora_totk_networld.h TW_SCENE_MGR)
#define TNA_VT_APM 0x70036d5a58ull      // main+0x36d5a58: the AutoPlacementMgr's vtable
#define TNA_COMP 15                     // its component index (the game's getter main+0x89f9b0(mgr, 15)); found by class anyway
#define TNA_FLAGS 0x1au                 // u8 flags: bit 0 = SeqOneShotDisable (+ teardown), bit 3 = OneShot Disable / Enable
#define TNA_BIT 0x08u
#define TNA_LIST 128                    // (the count line's list: at most this many enemies)
#define TNA_MAIN_LO 0x7000000000ull     // (never a write into main's image: the mgr is a heap object)
#define TNA_MAIN_HI 0x7004000000ull

typedef struct {
    int on;   // TOTK_SORA_NET_NOAUTO
    // the exe + the room (the driver binds them in tna_init; the host test fakes them)
    struct {
        int (*rd)(uint64_t a, void *out, uint32_t n);         // sora_totk_mem_read: 1 = read
        int (*flag_or)(uint64_t a, uint8_t m);               // atomic OR into the byte at a (readable-checked): 1 = done
        int (*flag_and)(uint64_t a, uint8_t m);              // atomic AND
        int (*wq)(uint64_t a);                               // (s334 tnoauto2 N4) 1 = a committed read-write page (VirtualQuery); NULL = no check
        int (*enemies)(uint64_t *actor, uint32_t *id, int max);   // the alive Enemy_ actors, any distance (the count only)
        bool (*key)(void), (*log)(void), (*net_on)(void);
        int (*peers)(void);
    } io;
    NaState s;
    bool mgr_ok, said;   // (LoK NA.mgr_ok / NA.said)
    uint64_t mgr;        // the last driven frame's mgr (0 = none)
    int comp;            // its index
    bool ours;           // bit 3 is set by us (see the top)
    uint64_t ours_at;    // (s334 tnoauto2 N3) the mgr address the bit was set on: a different mgr = nothing of ours on it
    uint64_t wq_addr;    // (s334 tnoauto2 N4) the mgr address the page check ran for, and its answer
    int wq_ok;
    bool owed;           // a stop could not clear ours (no mgr then): cleared at the next update that finds it
    bool game_said;      // "the game's own bit 3" said for this hold
    uint64_t next_count;
    float link[3];
    bool have_link;
    uint64_t last_a[TNA_LIST];   // the last count line's enemy list (the "new" count)
    uint32_t last_id[TNA_LIST];
    int nlast;
    bool have_last, have_work;
    uint64_t last_work;   // the last count line's [mgr+0x38] and its step byte
    int last_step;
    struct { uint32_t held, stores, idle, miss, starts, stops, game_bit, retaken, cleared, owed; } st;
} TnaState;
static TnaState TNA;

static uint64_t tna_p(uint64_t a) {
    uint64_t v = 0;
    return a && TNA.io.rd && TNA.io.rd(a, &v, 8) == 1 ? v : 0;
}
// the AutoPlacementMgr now (0 = none: no scene mgr, a load (busy bit 5), no component of that class), bounded reads only
static uint64_t tna_find(int *comp) {
    uint64_t m = tna_p(TNA_SCENE_MGR), sc, comps;
    uint32_t busy = 0;
    int32_t n = 0;
    if (!m || TNA.io.rd(m + 0x468, &busy, 4) != 1 || (busy & 0x20)) return 0;
    if (!(sc = tna_p(m + 0x1e8)) || TNA.io.rd(sc + 0x50, &n, 4) != 1 || n <= 0 || n > 256 || !(comps = tna_p(sc + 0x58))) return 0;
    uint64_t c = TNA_COMP < n ? tna_p(comps + 8ull * TNA_COMP) : 0;
    if (c && tna_p(c) == TNA_VT_APM) return *comp = TNA_COMP, c;
    for (int i = 0; i < n; i++)
        if (i != TNA_COMP && (c = tna_p(comps + 8ull * (uint64_t)i)) && tna_p(c) == TNA_VT_APM) return *comp = i, c;
    return 0;
}
static int tna_flags(uint64_t m) {   // the flags byte, -1 = not readable
    uint8_t b = 0;
    return m && TNA.io.rd(m + TNA_FLAGS, &b, 1) == 1 ? b : -1;
}

// the store's answer for the flags byte f (>= 0): 1 = OR bit 3 in (ours from now), 0 = nothing. *game = the game's own bit seen
static inline int tna_store_decide(int f, bool ours, bool *game) {
    *game = false;
    if (f & TNA_BIT) {
        *game = !ours;
        return 0;
    }
    return 1;
}

// a driven frame while the session wants the hold: the mgr's checks (LoK na_mgr_ready). true = TNA.mgr may be stored to
static bool tna_mgr_ready(void) {
    int comp = -1;
    uint64_t m = tna_find(&comp);
    if (m && tna_flags(m) < 0) m = 0;
    if (m && TNA.ours && m != TNA.ours_at) TNA.ours = TNA.owed = false;   // (N3: a new manager: our bit is on the old, gone object)
    if ((m != TNA.mgr || !TNA.said) && TNA.io.log()) {
        if (m) LOG("[noauto] Tears: AutoPlacementMgr at %#llx (scene component %d, vtable ok), flags +0x1a %02x", (unsigned long long)m, comp, tna_flags(m));
        else LOG("[noauto] Tears: AutoPlacementMgr not found (no scene / a load / no component of its class): not writing");
    }
    TNA.mgr = m, TNA.comp = comp, TNA.said = true;
    return m != 0;
}

// the store (right after tna_mgr_ready said yes this frame)
static void tna_store(void) {
    TNA.st.held++;
    int f = tna_flags(TNA.mgr);
    if (f < 0) return;
    bool game = false;
    if (tna_store_decide(f, TNA.ours, &game)) {
        if (TNA.io.wq && TNA.wq_addr != TNA.mgr) {   // (N4: once per new mgr address, as LoK's api->write: committed read-write only)
            TNA.wq_addr = TNA.mgr, TNA.wq_ok = TNA.io.wq(TNA.mgr + TNA_FLAGS);
            if (!TNA.wq_ok && TNA.io.log()) LOG("[noauto] Tears: the AutoPlacementMgr's page %#llx is not committed read-write: not writing", (unsigned long long)TNA.mgr);
        }
        if (TNA.io.wq && !TNA.wq_ok) return;
        if (TNA.io.flag_or(TNA.mgr + TNA_FLAGS, TNA_BIT) != 1) return;
        TNA.st.stores++;
        if (TNA.ours) TNA.st.retaken++;   // (ours was cleared under us: the game's Enable node; set again, as LoK stores every frame)
        TNA.ours = true, TNA.ours_at = TNA.mgr, TNA.game_said = false;
    } else if (game) {
        TNA.st.game_bit++;
        if (!TNA.game_said && TNA.io.log())
            LOG("[noauto] Tears: the game's own bit 3 is set (flags %02x, a quest / area): left alone, never cleared by us", f);
        TNA.game_said = true;
    }
}

// ours off again (a stop, an unload, an owed clear). true = nothing of ours is left
static bool tna_release(const char *why) {
    if (!TNA.ours) {
        TNA.owed = false;
        return true;
    }
    int comp = -1;
    uint64_t m = tna_find(&comp);
    if (m && m != TNA.ours_at) {   // (N3: another manager than the one we set the bit on: nothing of ours is there)
        TNA.ours = TNA.owed = false;
        return true;
    }
    int f = tna_flags(m);
    if (f < 0) {
        if (!TNA.owed) TNA.st.owed++;
        TNA.owed = true;
        return false;
    }
    if ((f & TNA_BIT) && TNA.io.flag_and(m + TNA_FLAGS, (uint8_t)~TNA_BIT) != 1) {
        if (!TNA.owed) TNA.st.owed++;
        TNA.owed = true;
        return false;
    }
    TNA.ours = TNA.owed = false, TNA.st.cleared++;
    if (TNA.io.log()) LOG("[noauto] Tears: bit 3 of the AutoPlacementMgr cleared (%s; flags were %02x): TotK places its own enemies again", why, f);
    return true;
}

// the count line (LoK's na_count, Tears form). LoK counts the hid-0 (no map object) enemies near Link = BotW's auto-placed ones.
// TotK gives the mgr's actors a placement Hash too (s334 probe r4: 3 Enemy_Treant_Broadleaf_Dummy, an insect and a doe the mgr
// made while Link stood still all had [[actor+0x370]+0x88] != 0), so "hash 0" says nothing here. The line counts instead:
// the enemies in the exe's list, the NEW ones since the last line (an (actor, id) pair not in the last line's list), and the
// mgr's own placement work: [mgr+0x38] = its current work, whose +0xb byte is that work's step (the game's query node
// main+0x20103f0 reads it; -2 = done). s334 probe r7 (Hyrule Field, Link standing): bit 3 clear = the step moved between every
// 5 s sample (1, 5, 1, 7, 8 ...) and 2 Treant dummies + a Keese came in 40 s; bit 3 set 40..100 s = the step stood at 1 the
// whole minute and nothing came (the 7 enemies already there stayed); cleared at 100 s = 3 insects at once, a Keese, a doe.
// "moved" = the work or its step changed since the last line; "still" = the mgr placed nothing meanwhile (GUESS for a long
// idle stretch without the bit: then it can stand still too).
typedef struct { int n, fresh, step; bool list, moved; } TnaCount;
static void tna_count_now(uint64_t m, TnaCount *c) {
    memset(c, 0, sizeof *c);
    uint64_t work = m ? tna_p(m + 0x38) : 0;
    int8_t st = -99;
    if (work && TNA.io.rd(work + 0xb, &st, 1) != 1) st = -99;
    c->step = st;
    c->moved = TNA.have_work && (work != TNA.last_work || st != TNA.last_step);
    TNA.last_work = work, TNA.last_step = st, TNA.have_work = true;
    if (!TNA.io.enemies) return;
    uint64_t a[TNA_LIST];
    uint32_t id[TNA_LIST];
    int n = TNA.io.enemies(a, id, TNA_LIST);
    if (n < 0) return;
    if (n > TNA_LIST) n = TNA_LIST;
    c->list = true, c->n = n;
    for (int i = 0; i < n; i++) {
        bool was = false;
        for (int k = 0; k < TNA.nlast && !was; k++) was = TNA.last_a[k] == a[i] && TNA.last_id[k] == id[i];
        c->fresh += !was && TNA.have_last;
    }
    memcpy(TNA.last_a, a, sizeof a[0] * (size_t)n), memcpy(TNA.last_id, id, sizeof id[0] * (size_t)n);
    TNA.nlast = n, TNA.have_last = true;
}

// once an update (sora_totk_net.h tnet_frame after net_frame: driven = the world ran this update with Link's position read,
// LoK's (NET.driven || np) && !NET.loading) and from the paused tick (driven false). Key 0: returns at once.
static void tna_frame(bool driven, const float link_pos[3], uint64_t now) {
    if (!TNA.on) return;
    if (driven && link_pos) memcpy(TNA.link, link_pos, sizeof TNA.link), TNA.have_link = true;
    bool key = TNA.io.key();
    int peers = key ? TNA.io.peers() : 0;
    NaWhy w = na_block(key, TNA.io.net_on(), peers, true);   // (key + session first: off / no friend = no read, no write)
    if (w != NA_HOLD) TNA.mgr_ok = false, TNA.said = false;
    else {
        if (driven) TNA.mgr_ok = tna_mgr_ready();
        w = na_block(true, true, peers, TNA.mgr_ok);
    }
    NaWhy why = NA_KEY;
    int ev = na_step(&TNA.s, w, &why);
    if (ev > 0) {
        TNA.st.starts++, TNA.owed = false, TNA.game_said = false;
        if (TNA.io.log()) LOG("[noauto] Tears: hold started (%s): %d friend(s) connected, mgr %#llx, keeping bit 3 of its flags set each world update",
                              NA_START_TXT[why], peers, (unsigned long long)TNA.mgr);
    } else if (ev < 0) {
        TNA.st.stops++;
        if (TNA.io.log()) LOG("[noauto] Tears: hold stopped (%s)%s", NA_STOP_TXT[why], TNA.ours ? "" : ": the bit was not ours, nothing to clear");
        if (driven) tna_release(NA_STOP_TXT[why]);
        else if (TNA.ours) {   // (N2: the paused tick is the present thread, which must not touch actors: owed, paid at the next world update)
            if (!TNA.owed) TNA.st.owed++;
            TNA.owed = true;
        }
    } else if (TNA.owed && w != NA_HOLD && driven) tna_release("owed from the stop");   // (a stop during a load)
    if (na_write_now(w, driven)) tna_store();
    else if (w == NA_HOLD) TNA.st.idle++;
    else if (w == NA_MGR && driven) TNA.st.miss++;
    if (TNA.io.log() && driven && link_pos && now >= TNA.next_count) {
        TNA.next_count = now + NA_COUNT_MS;
        int comp = -1;
        uint64_t m = tna_find(&comp);
        TnaCount c;
        tna_count_now(m, &c);
        char ct[200];
        if (!c.list) snprintf(ct, sizeof ct, "no enemy list (no sora_totk_enemies)");
        else snprintf(ct, sizeof ct, "%d enemies loaded, %d new since the last line", c.n, c.fresh);
        LOG("[noauto] Tears count: %s; the mgr's placement work step %d %s; %s; mgr %#llx flags %d, ours %d", ct, c.step, c.moved ? "moved" : "still",
            NA_STATE_TXT[w], (unsigned long long)m, tna_flags(m), (int)TNA.ours);
    }
}

// the DLL goes away (hot reload / exit): ours off (LoK: BotW's countdown runs the byte out by itself)
static void tna_unload(void) {
    if (TNA.on && TNA.ours) tna_release("unload");
}

static void tna_diag_txt(char *b, size_t cap) {
    snprintf(b, cap, "noauto %d: %s; held %u (stores %u, retaken %u), idle %u, mgr missing %u, the game's bit %u, starts %u stops %u, cleared %u, owed %u, ours %d",
             TNA.on, NA_STATE_TXT[TNA.s.last], TNA.st.held, TNA.st.stores, TNA.st.retaken, TNA.st.idle, TNA.st.miss, TNA.st.game_bit, TNA.st.starts,
             TNA.st.stops, TNA.st.cleared, TNA.st.owed, (int)TNA.ours);
}

#ifndef TNA_HOST
// ---- the driver's binding (sora_totk_net.h: LoK's NET / g_net_noauto / na_live_peers, the exe's exports by name)
static int tna_flag_op(uint64_t a, uint8_t m, bool or_) {
    uint8_t b = 0;
    if (a >= TNA_MAIN_LO && a < TNA_MAIN_HI) return 0;   // (never main's image)
    if (!TNA.io.rd || TNA.io.rd(a, &b, 1) != 1) return 0;   // (mem_guest_readable through the exe: then it is our memory)
    if (or_) __atomic_fetch_or((volatile uint8_t *)(uintptr_t)a, m, __ATOMIC_SEQ_CST);
    else __atomic_fetch_and((volatile uint8_t *)(uintptr_t)a, m, __ATOMIC_SEQ_CST);
    return 1;
}
static int tna_wq(uint64_t a) {   // (N4: LoK's api->write rule: a committed read-write page)
#ifdef _WIN32
    MEMORY_BASIC_INFORMATION mi;
    if (!VirtualQuery((const void *)(uintptr_t)a, &mi, sizeof mi)) return 0;
    if (mi.State != MEM_COMMIT || (mi.Protect & (PAGE_GUARD | PAGE_NOACCESS))) return 0;
    return (mi.Protect & (PAGE_READWRITE | PAGE_WRITECOPY | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY)) != 0;
#else
    (void)a;
    return 1;
#endif
}
static int tna_or(uint64_t a, uint8_t m) { return tna_flag_op(a, m, true); }
static int tna_and(uint64_t a, uint8_t m) { return tna_flag_op(a, m, false); }
static int (*g_tna_list)(SoraTotkEnemy *out, int max, float radius);
static int tna_enemies(uint64_t *actor, uint32_t *id, int max) {
    static SoraTotkEnemy L[TNA_LIST];
    if (!g_tna_list) return -1;
    int n = g_tna_list(L, max < TNA_LIST ? max : TNA_LIST, 0);
    for (int i = 0; i < n; i++) actor[i] = L[i].actor, id[i] = L[i].id;
    return n;
}
static bool tna_key_lok(void) { return g_net_noauto; }
static bool tna_log_lok(void) { return g_net_noauto_log; }
static bool tna_net_on(void) { return NET.on; }
static int tna_peers_lok(void) { return na_live_peers(); }

static void tna_init(void) {   // (sora_totk_net.h tnet_frame's first call, before the keys of TOTK_SORA_NET_SET)
    memset(&TNA, 0, sizeof TNA);
    const char *e = sora_totk_cfg("TOTK_SORA_NET_NOAUTO");
    TNA.on = e && *e ? *e != '0' : TNA_DEFAULT;
    if (!TNA.on) return;   // (off: no binding, no line: exactly the driver before)
    HMODULE x = GetModuleHandleA(NULL);
    TNA.io.rd = (int (*)(uint64_t, void *, uint32_t))(void *)GetProcAddress(x, "sora_totk_mem_read");
    g_tna_list = (int (*)(SoraTotkEnemy *, int, float))(void *)GetProcAddress(x, "sora_totk_enemies");
    TNA.io.flag_or = tna_or, TNA.io.flag_and = tna_and, TNA.io.wq = tna_wq, TNA.io.enemies = tna_enemies;
    TNA.io.key = tna_key_lok, TNA.io.log = tna_log_lok, TNA.io.net_on = tna_net_on, TNA.io.peers = tna_peers_lok;
    if (!TNA.io.rd) TNA.on = 0;   // (an exe without sora_totk_mem_read: nothing can be read or written)
    LOG("[noauto] Tears: TOTK_SORA_NET_NOAUTO=1: %s (LoK's roomnoauto, default 1, + noautolog through TOTK_SORA_NET_SET)",
        TNA.on ? "while a friend is connected TotK's auto-placed enemies are held off: bit 3 of the AutoPlacementMgr's flags (what its "
                 "own OneShotAutoPlacementMgrDisable node sets), cleared again when the hold stops (only when it was ours)"
                 : "NOT possible: this totk.exe has no sora_totk_mem_read");
}
#endif
