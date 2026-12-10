// sora_totk_perf.h: (s331 tfps) the Tears fps plan's DLL-only cuts (D:/SoraBotW/recon/s330/S330_TEARS_FPS_PLAN.md fixes 1-3,
// review recon/s330/S330_REVIEW_FPSPLAN.md). s332: fix 3 (TOTK_SORA_ENEMY_MEMO) default ON (=0 = the old live walk); fixes 1 + 2
// default OFF: unset = the same exe calls with the same arguments as before. Included by sora_totk.c right after LOG, BEFORE every feature header: the two exe calls below are routed through
// this file's wrappers by name (#define at the end), so the feature headers stay unchanged.
//
// Keys (sora_totk_cfg: env, else totk.ini without "TOTK_"; read once at the first update):
//   TOTK_SORA_ENEMY_MEMO=1  (fix 3, DEFAULT ON since s332; =0 = the live walk) one actor-pool walk per update for every sora_totk_enemies caller: the first call in an
//       update walks once (max TPM_MAX, any distance, nearest first), each call takes the entries within its radius, first
//       `max` of them (the same set + order as its own walk: the nearest TPM_MAX of all hold the nearest m within any radius,
//       ties keep pool order). Rules (review F3): a) only inside sora_mod_frame on the game thread (tperf_begin / tperf_end;
//       the paused present, other threads = the live walk); b) every entry handed back has its life read again
//       (sora_totk_enemy_life): an entry that had a Life component and now reads -1 (gone / dying) is DROPPED, never handed
//       back with life -1; c) lazy: no caller in an update = no walk. Link moved since the memo walk, max > TPM_MAX = the
//       live walk.
//   TOTK_SORA_WFLAGS_MEMO=1 (fix 2) sora_totk_world_flags read once per update inside sora_mod_frame on the game thread;
//       later callers in the same update get that value (LoK's g_event / g_loading once a frame, sora.c:2082). Outside the
//       frame (sora_mod_present while paused, other threads) = the live scan.
//   TOTK_SORA_TGT_TOTKLOG_EVERY=N (fix 1) lives in sora_totk_target.h (its log-only TotK lock read every Nth update);
//       this file only says whether it is in force (tperf_fix_on(TPF_TGTLOG), the A/B windows below).
//   TOTK_SORA_PERFLOG=1     (log only) one "[tperf]" counter line every TPERF_LINE updates: per update the enemy-list calls
//       and the real pool walks, the world-flags calls and the real scans, the TotK lock reads (fix 1's site).
//   TOTK_SORA_PERF_AB=N     (bench aid, N >= 60 updates) the fix keys that are SET are in force only in every other window of
//       N updates (window 0 off, 1 on, ...): a key-off / key-on compare inside ONE run. One "[tperf] A/B" line per window
//       (its driver ms avg + the counters). Unset = the keys in force all the time.
#pragma once

#define TPM_MAX 64       // the memo's list (no caller asks more: TE_LIST 64, PT_EN_MAX 64, TGT_MAX 32, SK_MAXE 16)
#define TPERF_LINE 900   // the counter line's period, as the driver's own update line
enum { TPF_ENEMY = 1, TPF_WFLAGS = 2, TPF_TGTLOG = 4 };

static struct {
    bool init;
    unsigned keys;           // TPF_* set by their keys
    int tgt_every;           // TOTK_SORA_TGT_TOTKLOG_EVERY as read here (for the lines; target.h reads its own)
    int log, ab;             // TOTK_SORA_PERFLOG, TOTK_SORA_PERF_AB (window length, 0 = none)
    unsigned on;             // TPF_* in force this update
    bool in;                 // inside sora_mod_frame
    DWORD tid;               // its thread
    uint64_t frame;          // sora_mod_frame calls (the memo's update stamp)
    // the memos
    uint64_t en_at;          // frame of the enemy memo (0 = none)
    int en_n;
    float en_lp[3];
    SoraTotkEnemy en[TPM_MAX];
    uint64_t wf_at;
    unsigned wf;
    // counters inside the frame (game thread): since the last line / window
    unsigned en_calls, en_walks, wf_calls, wf_scans, lk_reads;
    unsigned w_en_calls, w_en_walks, w_wf_calls, w_wf_scans, w_lk_reads, w_frames, w_ms_n;   // (the A/B window)
    unsigned l_en_calls, l_en_walks, l_wf_calls, l_wf_scans, l_lk, l_frames;               // (the counter line)
    double w_ms_sum, w_ms_max;
    unsigned lk_seen;        // target.h's lock-read count at the last tperf_end
    double w_t0, l_t0;       // wall ms (QPC) and drawn frames (sora_draw_diag) at the last window / line end: the lines'
    uint64_t w_d0, l_d0;     // update rate and drawn-frame rate (= the present rate while Sora is drawn)
    volatile long out_en, out_wf;   // calls outside the frame / from another thread (any thread: interlocked)
} TP;

static bool tperf_key(const char *name, int *v) {
    const char *e = sora_totk_cfg(name);
    if (!e || !*e) return false;
    *v = atoi(e);
    return true;
}
static void tperf_init(void) {
    TP.init = true;
    int v = 0;
    // s332: fix 3 default ON (user pick after the tfps bench: -0.119 ms per update in-run A/B, fight PASS); =0 turns it off.
    v = 1;
    tperf_key("TOTK_SORA_ENEMY_MEMO", &v);
    if (v) TP.keys |= TPF_ENEMY;
    if (tperf_key("TOTK_SORA_WFLAGS_MEMO", &v) && v) TP.keys |= TPF_WFLAGS;
    TP.tgt_every = 1;
    if (tperf_key("TOTK_SORA_TGT_TOTKLOG_EVERY", &v) && v > 1) TP.keys |= TPF_TGTLOG, TP.tgt_every = v;
    if (tperf_key("TOTK_SORA_PERFLOG", &v)) TP.log = v != 0;
    if (tperf_key("TOTK_SORA_PERF_AB", &v) && v > 0) TP.ab = v < 60 ? 60 : v;
    if (TP.keys || TP.log || TP.ab)
        LOG("[tperf] s331 fps keys: enemy memo %d, world-flags memo %d, TotK lock log every %d update(s), counter line %d, A/B windows %d%s",
            !!(TP.keys & TPF_ENEMY), !!(TP.keys & TPF_WFLAGS), TP.tgt_every, TP.log, TP.ab,
            TP.ab ? " updates (the set keys in force in odd windows only)" : " (off: the set keys in force all the time)");
}
static inline bool tperf_fix_on(unsigned f) { return (TP.on & f) != 0; }
static inline bool tperf_here(void) { return TP.in && GetCurrentThreadId() == TP.tid; }

// ---- fix 3: the enemy list
// (pure) the memo's answer for one call: the entries within radius (radius <= 0: any), the first max of them, each with its
// life read again (life_of: 1 + *life / *max, or -1); a Life entry that now reads -1 is dropped. lp = Link's feet now.
static int tperf_pick(const SoraTotkEnemy *memo, int n, const float lp[3], SoraTotkEnemy *out, int max, float radius,
                      int (*life_of)(uint64_t actor, uint32_t id, int32_t *life, int32_t *mx)) {
    float r2 = radius > 0 ? radius * radius : 3.4e38f;
    int got = 0;
    for (int i = 0; i < n && got < max; i++) {
        const SoraTotkEnemy *e = &memo[i];
        float dx = e->pos[0] - lp[0], dy = e->pos[1] - lp[1], dz = e->pos[2] - lp[2], d2 = dx * dx + dy * dy + dz * dz;
        if (!(d2 <= r2)) continue;   // (sorted nearest first: the rest is farther too, but a NaN pos is skipped like the walk)
        int32_t life = -1, mx = -1;
        int rd = life_of(e->actor, e->id, &life, &mx);
        if (rd < 0 && e->life != -1) continue;   // (rule b: gone / dying since the walk)
        out[got] = *e;
        if (rd >= 0) out[got].life = life, out[got].max_life = mx;
        got++;
    }
    return got;
}
static int tperf_enemies(SoraTotkEnemy *out, int max, float radius) {
    if (!tperf_here()) {
        InterlockedIncrement(&TP.out_en);
        return sora_totk_enemies(out, max, radius);
    }
    TP.en_calls++;
    float lp[3];
    if (!tperf_fix_on(TPF_ENEMY) || !out || max <= 0 || max > TPM_MAX || !sora_totk_link_pos(lp)) {
        TP.en_walks++;
        return sora_totk_enemies(out, max, radius);
    }
    if (TP.en_at != TP.frame || memcmp(lp, TP.en_lp, sizeof lp)) {   // (rule c: the first caller of the update walks)
        TP.en_walks++;
        TP.en_n = sora_totk_enemies(TP.en, TPM_MAX, 0);
        TP.en_at = TP.frame;
        memcpy(TP.en_lp, lp, sizeof lp);
    }
    return tperf_pick(TP.en, TP.en_n, lp, out, max, radius, sora_totk_enemy_life);
}

// ---- fix 2: the world flags
static unsigned tperf_world_flags(void) {
    if (!tperf_here()) {
        InterlockedIncrement(&TP.out_wf);
        return sora_totk_world_flags();
    }
    TP.wf_calls++;
    if (!tperf_fix_on(TPF_WFLAGS)) return TP.wf_scans++, sora_totk_world_flags();
    if (TP.wf_at != TP.frame) TP.wf_scans++, TP.wf = sora_totk_world_flags(), TP.wf_at = TP.frame;
    return TP.wf;
}

// ---- the frame (sora_mod_frame: tperf_begin first, tperf_end last; the driver's timer into tperf_ms)
static void tperf_begin(void) {
    if (!TP.init) tperf_init();
    TP.frame++;
    TP.tid = GetCurrentThreadId(), TP.in = true;   // (review332a N2: thread id first)
    TP.on = TP.keys;
    if (TP.ab && !(((TP.frame - 1) / (uint64_t)TP.ab) & 1)) TP.on = 0;   // (A/B: even windows = every key off)
}
static void tperf_ms(double ms) {
    TP.w_ms_sum += ms, TP.w_ms_n++;
    if (ms > TP.w_ms_max) TP.w_ms_max = ms;
}
static double tperf_per(unsigned n, unsigned f) { return f ? (double)n / f : 0; }
static double tperf_now(void) {
    static LARGE_INTEGER f;
    LARGE_INTEGER c;
    if (!f.QuadPart) QueryPerformanceFrequency(&f);
    QueryPerformanceCounter(&c);
    return (double)c.QuadPart * 1000.0 / (double)f.QuadPart;
}
// (a line's rates) wall seconds since *t0, updates / s over them, drawn frames / s; then *t0 / *d0 = now
static void tperf_rates(double *t0, uint64_t *d0, unsigned frames, double *secs, double *ups, double *fps) {
    double now = tperf_now();
    uint64_t dr = 0;
    sora_draw_diag(NULL, 0, &dr);
    *secs = *t0 > 0 ? (now - *t0) / 1000 : 0;
    *ups = *secs > 0 ? frames / *secs : 0, *fps = *secs > 0 && *d0 ? (double)(dr - *d0) / *secs : 0;
    *t0 = now, *d0 = dr;
}
static void tperf_end(unsigned lock_reads) {
    TP.in = false;
    TP.lk_reads += lock_reads - TP.lk_seen, TP.lk_seen = lock_reads;
    TP.w_en_calls += TP.en_calls, TP.w_en_walks += TP.en_walks, TP.w_wf_calls += TP.wf_calls, TP.w_wf_scans += TP.wf_scans;
    TP.w_lk_reads += TP.lk_reads, TP.w_frames++;
    TP.l_en_calls += TP.en_calls, TP.l_en_walks += TP.en_walks, TP.l_wf_calls += TP.wf_calls, TP.l_wf_scans += TP.wf_scans;
    TP.l_lk += TP.lk_reads, TP.l_frames++;
    TP.en_calls = TP.en_walks = TP.wf_calls = TP.wf_scans = TP.lk_reads = 0;
    if (TP.frame == 1) {   // (the rates start here)
        double sx, ux, fx;
        tperf_rates(&TP.w_t0, &TP.w_d0, 0, &sx, &ux, &fx);
        TP.l_t0 = TP.w_t0, TP.l_d0 = TP.w_d0;
    }
    if (TP.log && TP.frame % TPERF_LINE == 0) {
        double secs, ups, fps;
        tperf_rates(&TP.l_t0, &TP.l_d0, TP.l_frames, &secs, &ups, &fps);
        LOG("[tperf] updates %llu-%llu (world %.2f s, %.2f s wall: %.1f updates/s, %.1f drawn frames/s): per update enemies %.2f calls %.2f walks, world flags %.2f calls %.2f scans, TotK lock reads %.3f; outside the frame so far: enemies %ld, world flags %ld; in force %s%s%s",
            (unsigned long long)(TP.frame - TP.l_frames + 1), (unsigned long long)TP.frame, sora_totk_world_s(), secs, ups, fps,
            tperf_per(TP.l_en_calls, TP.l_frames),
            tperf_per(TP.l_en_walks, TP.l_frames), tperf_per(TP.l_wf_calls, TP.l_frames), tperf_per(TP.l_wf_scans, TP.l_frames),
            tperf_per(TP.l_lk, TP.l_frames),
            TP.out_en, TP.out_wf, TP.on & TPF_ENEMY ? "enemy-memo " : "", TP.on & TPF_WFLAGS ? "wflags-memo " : "",
            TP.on & TPF_TGTLOG ? "tgtlog-every" : TP.on ? "" : "none");
        TP.l_en_calls = TP.l_en_walks = TP.l_wf_calls = TP.l_wf_scans = TP.l_lk = TP.l_frames = 0;
    }
    if (TP.ab && TP.frame % (uint64_t)TP.ab == 0) {
        double secs, ups, fps;
        tperf_rates(&TP.w_t0, &TP.w_d0, TP.w_frames, &secs, &ups, &fps);
        LOG("[tperf] A/B window %llu (%s): updates %llu-%llu (world %.2f s, %.2f s wall: %.1f updates/s, %.1f drawn frames/s), driver %.3f ms avg over %u (max %.3f); per update enemies %.2f calls %.2f walks, world flags %.2f calls %.2f scans, TotK lock reads %.3f",
            (unsigned long long)(TP.frame / (uint64_t)TP.ab - 1), !(((TP.frame - 1) / (uint64_t)TP.ab) & 1) ? "A: keys off" : TP.keys ? "B: keys ON" : "B: no key set, A-A",
            (unsigned long long)(TP.frame - TP.w_frames + 1),
            (unsigned long long)TP.frame, sora_totk_world_s(), secs, ups, fps, TP.w_ms_n ? TP.w_ms_sum / TP.w_ms_n : 0, TP.w_ms_n, TP.w_ms_max,
            tperf_per(TP.w_en_calls, TP.w_frames), tperf_per(TP.w_en_walks, TP.w_frames), tperf_per(TP.w_wf_calls, TP.w_frames),
            tperf_per(TP.w_wf_scans, TP.w_frames), tperf_per(TP.w_lk_reads, TP.w_frames));
        TP.w_en_calls = TP.w_en_walks = TP.w_wf_calls = TP.w_wf_scans = TP.w_lk_reads = TP.w_frames = TP.w_ms_n = 0;
        TP.w_ms_sum = TP.w_ms_max = 0;
    }
}

// every later caller in the driver goes through the wrappers (the feature headers keep their names)
#define sora_totk_enemies tperf_enemies
#define sora_totk_world_flags tperf_world_flags
