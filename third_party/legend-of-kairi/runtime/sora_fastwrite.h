// sora_fastwrite.h (s328 netpump): a guest write without the exe's per-call VirtualQuery, live key `set fastwrite 0|1`
// (default 1 since the s328 pump5b lab; 0 = every caller's api->write exactly as before).
// Why (s328 netpump lab np1501, VERIFIED 4 of 4): the only net-pump spikes where the game thread really ran on a CPU (68-99 %
// share, 13-20 ms) came in the frames where netmaglife began / ended a guard (sora_net_objs.h no_ml_frame -> no_ml_wr: one 4-byte
// actor-life write). The exe's swa_write (linkpos_api_block.inc) checks the page with VirtualQuery on EVERY call, uncached; on the
// 12.5 GB guest reservation VirtualQuery measures the whole committed run (linkpos.c readable: "ms per call", s182 "45 ms").
// GUESS (code + that comment; `set fwtest 1` below measures it): that VirtualQuery is the 13-20 ms.
// With the key on: the same rule as swa_write (every byte in the guest, all pages committed PAGE_READWRITE, no PAGE_GUARD), but the
// pages' protection comes from K32QueryWorkingSetEx (per page, no run walk) and the guest range from api->readable (the exe's
// cached check). A page not resident (Valid 0: no protection given) or anything else = api->write as before. Off Windows the
// Linux shim gives no protection: always api->write.
// (s328 fwall) The same key covers every api->write caller on a hot path (fw_write's k = who, for the diag): stasisfx's chains place
// (3 writes a frame per lit Stasis), magfx's beam globals (1 a frame per friend's beam), esa's attack enter (1 per puppet swing),
// esaclub's hold key (2 per puppet club ON, from a vt_hook callback), the barrel life (1 per hit) and netmaglife (1 per guard edge).
// Left on api->write (rare, not hot): sora_fmwarp.h (map marker restore), sora_net_noauto.h (once per mgr address, by design).
// Host test runtime/test/fastwrite_test.c (the page rule, the pages of a span; fw_write on real VirtualAlloc pages + a fake api).
#pragma once
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>

#define FW_PAGE 0x1000ull
#ifndef PAGE_READWRITE
#define PAGE_READWRITE 0x04
#endif
#ifndef PAGE_GUARD
#define PAGE_GUARD 0x100
#endif

// the pages [a, a + n) touches (n >= 1): -> how many (1 or 2 for n <= FW_PAGE; 0 = n 0, too long or an overflow)
static inline int fw_pages(uint64_t a, uint64_t n, uint64_t pg[2]) {
    if (!n || n > FW_PAGE || a + n < a) return 0;
    pg[0] = a & ~(FW_PAGE - 1), pg[1] = (a + n - 1) & ~(FW_PAGE - 1);
    return pg[1] == pg[0] ? 1 : 2;
}
// one page's working-set attributes -> writable by swa_write's rule (committed READWRITE, no guard); not resident = not known
static inline bool fw_attr_ok(bool valid, uint32_t win32_prot) {
    return valid && (win32_prot & 0xff) == PAGE_READWRITE && !(win32_prot & PAGE_GUARD);
}

#ifndef FW_CORE_ONLY  // (the host test of the pure part defines it; fastwrite_test's glue half does not)
// (s328 fwall) who wrote: the other api->write callers that ran a VirtualQuery per call on a hot path (S328_HELPER_FWALL.md ranks them)
enum { FW_K_MAGLIFE, FW_K_STASISFX, FW_K_MAGFX, FW_K_ESA, FW_K_ESACLUB, FW_K_BARREL, FW_K_N };
static const char *const FW_K_NAME[FW_K_N] = {"maglife", "stasisfx", "magfx", "esa", "esaclub", "barrel"};
static int g_fastwrite = 1;  // (s328 netpump) live "set fastwrite 0|1"; default 1 since the s328 pump5b lab (real guard: fast 2, no objs spike)
static int g_fw_test;    // (s328 netpump) live "set fwtest 1": one timing line (VirtualQuery vs QueryWorkingSetEx), then 0 again
// (net diag) writes the fast way / by api->write while the key is on / pages not resident; per caller the same two. Counted only while
// the key is on (key 0 = nothing touched). Atomic: esaclub writes from a vt_hook callback, esa from the AI tap (mode 3).
static struct { uint32_t fast, slow, notres, kf[FW_K_N], ks[FW_K_N]; } FWST;
#define FW_ADD(x) __atomic_add_fetch(&(x), 1u, __ATOMIC_RELAXED)

#ifdef _WIN32
#include <windows.h>
#include <psapi.h>  // (K32QueryWorkingSetEx lives in kernel32: no new lib; the tests that include sora_net.h alone need it here)
// the pages' protection without a run walk: -> true = every page resident + READWRITE (fw_attr_ok)
static inline bool fw_pages_rw(uint64_t a, uint64_t n) {
    uint64_t pg[2];
    int np = fw_pages(a, n, pg);
    if (!np) return false;
    PSAPI_WORKING_SET_EX_INFORMATION ws[2];
    memset(ws, 0, sizeof ws);
    for (int i = 0; i < np; i++) ws[i].VirtualAddress = (PVOID)(uintptr_t)pg[i];
    if (!K32QueryWorkingSetEx(GetCurrentProcess(), ws, (DWORD)(np * sizeof ws[0]))) return false;
    for (int i = 0; i < np; i++)
        if (!fw_attr_ok(ws[i].VirtualAttributes.Valid != 0, (uint32_t)ws[i].VirtualAttributes.Win32Protection)) {
            if (!ws[i].VirtualAttributes.Valid) FW_ADD(FWST.notres);
            return false;
        }
    return true;
}
#endif

// a guest write by caller k (FW_K_*): key 0 (or not Windows) = api->write(a, in, n) exactly as before (same call, same arguments,
// same result). Key 1: the bytes are the same, written in the same place of the caller; only the page check differs.
static inline bool fw_write(const SwApi *api, int k, uint64_t a, const void *in, size_t n) {
    if (!g_fastwrite) return SW_HAS(api, write) && api->write(a, in, n);
    if (k < 0 || k >= FW_K_N) k = FW_K_MAGLIFE;
#ifdef _WIN32
    // (fix328e, review328e L5) fw_pages_rw first: one working-set query (1-5 us); the exe's readable may run a VirtualQuery walk on
    // a page that is not READWRITE, which fw_pages_rw refuses anyway. The exe's range check still decides before any write.
    if (in && n && SW_HAS(api, readable) && fw_pages_rw(a, n) && api->readable(a, n) == n && api->readable(a + n - 1, 1) == 1) {
        memcpy((void *)(uintptr_t)a, in, n);
        FW_ADD(FWST.fast), FW_ADD(FWST.kf[k]);
        return true;
    }
#endif
    FW_ADD(FWST.slow), FW_ADD(FWST.ks[k]);
    return SW_HAS(api, write) && api->write(a, in, n);
}

// `set fwtest 1` (one-shot, the game thread, a driven frame): what one VirtualQuery and one QueryWorkingSetEx cost on the page of
// actor + off (Link's actor + NML_LIFE: the netmaglife write's kind of page). Reads only; nothing is written.
static inline void fw_test_frame(const SwApi *api, uint64_t actor, uint64_t off) {
    if (!g_fw_test) return;
    g_fw_test = 0;
#ifdef _WIN32
    uint64_t a = actor + off;
    if (!actor || !SW_HAS(api, readable) || api->readable(a, 4) != 4) { LOG("[fastwrite] test: no actor page to look at\n"); return; }
    LARGE_INTEGER f, t0, t1;
    QueryPerformanceFrequency(&f);
    double vq[3], qw[3];
    MEMORY_BASIC_INFORMATION mbi;
    memset(&mbi, 0, sizeof mbi);
    for (int i = 0; i < 3; i++) {
        QueryPerformanceCounter(&t0);
        VirtualQuery((const void *)(uintptr_t)a, &mbi, sizeof mbi);
        QueryPerformanceCounter(&t1);
        vq[i] = (double)(t1.QuadPart - t0.QuadPart) * 1e6 / (double)f.QuadPart;
    }
    bool rw = false;
    for (int i = 0; i < 3; i++) {
        QueryPerformanceCounter(&t0);
        rw = fw_pages_rw(a, 4);
        QueryPerformanceCounter(&t1);
        qw[i] = (double)(t1.QuadPart - t0.QuadPart) * 1e6 / (double)f.QuadPart;
    }
    LOG("[fastwrite] test at %#llx: VirtualQuery %.0f / %.0f / %.0f us (run %llu MB, protect %#lx); QueryWorkingSetEx %.1f / %.1f / %.1f us "
        "(resident + READWRITE: %s); fastwrite %d\n", (unsigned long long)a, vq[0], vq[1], vq[2], (unsigned long long)(mbi.RegionSize >> 20),
        (unsigned long)mbi.Protect, qw[0], qw[1], qw[2], rw ? "yes" : "no", g_fastwrite);
#else
    (void)api, (void)actor, (void)off;
    LOG("[fastwrite] test: Windows only (the Linux shim gives no page protection: api->write always)\n");
#endif
}
static inline bool fw_live_set(const char *key, int v) {
    if (!strcmp(key, "fwtest")) {  // (armed on a 0 -> 1 change only: a live file re-applying "set fwtest 1" does not fire it again)
        static int last;
        if (v && !last) g_fw_test = 1;
        last = v != 0;
        return true;
    }
    if (strcmp(key, "fastwrite")) return false;
    if (g_fastwrite == (v != 0)) return true;
    g_fastwrite = v != 0;
    LOG("[fastwrite] %s\n", g_fastwrite ? "on (guest writes of netmaglife, stasisfx, magfx, esa, esaclub, barrel: page check by QueryWorkingSetEx, "
                                          "no VirtualQuery; not resident = api->write)"
                                        : "off (api->write as before)");
    return true;
}
static inline void fw_diag(void) {  // (s328 fwall: + per caller "name fast/api->write", the callers that wrote while the key was on)
    char by[256];
    int o = 0;
    by[0] = 0;
    for (int k = 0; k < FW_K_N && o < (int)sizeof by - 40; k++)
        if (FWST.kf[k] || FWST.ks[k]) o += snprintf(by + o, sizeof by - (size_t)o, "%s %s %u/%u", o ? "," : ";", FW_K_NAME[k], FWST.kf[k], FWST.ks[k]);
    LOG("[fastwrite] %s: fast %u, by api->write %u (pages not resident %u)%s\n", g_fastwrite ? "on" : "off", FWST.fast, FWST.slow, FWST.notres, by);
}
#endif
