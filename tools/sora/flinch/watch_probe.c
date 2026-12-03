// Sora in TotK s319 research probe "watch" (helper flinch2, never shipped): watches ONE real Link hit on an enemy with
// x86 debug registers, so no relift is needed. Built as game/sora_mod.dll INSTEAD of Sora's driver (= Sora off: no
// motion, no hits, no input block; the exe draws nothing with TOTK_SORA_DRAW=0).
//   DR0 = write watch on the target's life value [[lc + 0x1830] + 8] (lc = [[actor + 0x228] + 0x2f8])
//   DR1 = write watch on the target's action verb [[[actor + 0x228] + 0x158] + 0x1f0] + 0x28
//   DR2 / DR3 = execute breakpoints on two lifted functions (native RVAs in env TOTK_W_X2 / TOTK_W_X3, from totk.map;
//               the lifted function gets Cpu *c in rcx: the probe logs guest x0, x1, x2, x30 and [x2])
// Each hit logs the native call chain (exe RVAs), which tools/sora/flinch/wsym.py turns into f_70xxxxxxxx names.
// Env: TOTK_W_READABLE = RVA of mem_guest_readable (checked against TOTK_W_LINKPOS = RVA of sora_totk_link_pos),
// TOTK_W_TARGET name part (default Robot_Junior), TOTK_W_ARM metres (default 30), TOTK_W_DATA=0 no data watches.
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <windows.h>
#include <tlhelp32.h>

__declspec(dllimport) int sora_totk_link_pos(float xyz[3]);
__declspec(dllimport) double sora_totk_world_s(void);
__declspec(dllimport) void sora_totk_log(const char *msg);
__declspec(dllimport) int sora_totk_player(uint64_t *state, uint64_t *actor);
__declspec(dllimport) int sora_totk_hit(uint64_t actor, uint32_t id, int damage, int type, int intensity,
                                        const float pos[3], const float dir[3]);

#define MAIN 0x7000000000ull
#define MAIN_END (MAIN + 0x3adf000ull)

typedef int (*readable_t)(uint64_t a, uint64_t n);
static readable_t p_readable;
static uint8_t *g_base;

static void logf_(const char *fmt, ...) {
    char b[1600];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(b, sizeof b, fmt, ap);
    va_end(ap);
    sora_totk_log(b);
}
#define L(...) logf_("watch: " __VA_ARGS__)

static uint64_t env_hex(const char *k) {
    char b[40] = "";
    GetEnvironmentVariableA(k, b, sizeof b);
    return b[0] ? strtoull(b, NULL, 16) : 0;
}
static int env_int(const char *k, int def) {
    char b[40] = "";
    GetEnvironmentVariableA(k, b, sizeof b);
    return b[0] ? atoi(b) : def;
}
static int ok(uint64_t a, uint64_t n) { return a >= 0x10000 && a < (1ull << 40) && p_readable(a, n); }
static uint64_t q(uint64_t a) { return ok(a, 8) ? *(volatile uint64_t *)(uintptr_t)a : 0; }
static uint32_t d(uint64_t a) { return ok(a, 4) ? *(volatile uint32_t *)(uintptr_t)a : 0; }
static uint8_t b8(uint64_t a) { return ok(a, 1) ? *(volatile uint8_t *)(uintptr_t)a : 0; }
static unsigned long long mo(uint64_t v) { return v >= MAIN && v < MAIN_END ? (unsigned long long)(v - MAIN) : (unsigned long long)v; }

static void name_of(uint64_t actor, char *out, int n) {
    uint64_t s = q(actor + 0x218);
    int i = 0;
    for (; i < n - 1 && ok(s + i, 1); i++) {
        char c = *(const char *)(uintptr_t)(s + i);
        if (c < 32 || c > 126) break;
        out[i] = c;
    }
    out[i] = 0;
}

// ---- event ring (VEH writes, the game thread's frame prints)
#define RING 4096
#define NFR 18
typedef struct {
    volatile LONG ready;
    int kind;   // 0..3 = DR index
    DWORD tid;
    uint64_t a[7];
    int nfr;
    uint64_t fr[NFR];
    int has_info;
    uint8_t info[0xe8];   // the DamageInfo of an addDamage on the target calc with damage != 0
} Ev;
static Ev g_ring[RING];
static volatile LONG g_w, g_dropped;
static LONG g_r;
static volatile LONG g_cap = 6000;   // events recorded at most

static void unwind(CONTEXT *src, Ev *e) {
    CONTEXT c = *src;
    e->nfr = 0;
    for (int i = 0; i < NFR; i++) {
        e->fr[e->nfr++] = c.Rip;
        DWORD64 base = 0;
        PRUNTIME_FUNCTION fe = RtlLookupFunctionEntry(c.Rip, &base, NULL);
        if (!fe) {   // leaf
            if (!c.Rsp) break;
            c.Rip = *(DWORD64 *)c.Rsp;
            c.Rsp += 8;
        } else {
            PVOID hd = NULL;
            DWORD64 ef = 0;
            RtlVirtualUnwind(UNW_FLAG_NHANDLER, base, c.Rip, fe, &c, &hd, &ef, NULL);
        }
        if (!c.Rip) break;
    }
}

static uint64_t g_life_addr, g_verb_addr, g_calc;
static LONG CALLBACK veh(PEXCEPTION_POINTERS ep) {
    if (ep->ExceptionRecord->ExceptionCode != EXCEPTION_SINGLE_STEP) return EXCEPTION_CONTINUE_SEARCH;
    CONTEXT *cx = ep->ContextRecord;
    DWORD64 dr6 = cx->Dr6;
    if (!(dr6 & 0xf)) return EXCEPTION_CONTINUE_SEARCH;
    for (int k = 0; k < 4; k++) {
        if (!(dr6 & (1ull << k))) continue;
        if (k >= 2) cx->EFlags |= 0x10000;   // RF: let the instruction run
        if (k == 1) {   // the verb is rewritten often: only changes
            static volatile LONG64 last = -1;
            LONG64 now = *(volatile uint32_t *)(uintptr_t)g_verb_addr | (LONG64)*(volatile uint32_t *)(uintptr_t)(g_verb_addr + 0x24) << 32;
            if (InterlockedExchange64(&last, now) == now) continue;
        }
        if (g_w >= g_cap) { InterlockedIncrement(&g_dropped); continue; }
        LONG i = InterlockedIncrement(&g_w) - 1;
        if (i - g_r >= RING) { InterlockedIncrement(&g_dropped); continue; }
        Ev *e = &g_ring[i % RING];
        e->kind = k;
        e->tid = GetCurrentThreadId();
        memset(e->a, 0, sizeof e->a);
        if (k == 0) e->a[0] = *(volatile int32_t *)(uintptr_t)g_life_addr;
        else if (k == 1) e->a[0] = *(volatile uint32_t *)(uintptr_t)g_verb_addr, e->a[1] = *(volatile uint32_t *)(uintptr_t)(g_verb_addr + 0x24);
        else {
            const uint64_t *x = (const uint64_t *)(uintptr_t)cx->Rcx;   // Cpu *c: x[0..30] first
            e->a[0] = x[0], e->a[1] = x[1], e->a[2] = x[2], e->a[3] = x[30], e->a[4] = x[3];
            e->a[5] = (x[2] >= 0x10000 && x[2] < (1ull << 40) && p_readable(x[2], 0x80)) ? *(volatile int32_t *)(uintptr_t)x[2] : 0xdead;
            e->a[6] = (x[2] >= 0x10000 && x[2] < (1ull << 40) && p_readable(x[2], 0x80)) ? *(volatile uint32_t *)(uintptr_t)(x[2] + 0x78) : 0xdead;
            e->has_info = x[0] == g_calc && g_calc && (int)e->a[5] != 0 && (int)e->a[5] != 0xdead && p_readable(x[2], 0xe8);
            if (e->has_info) memcpy(e->info, (const void *)(uintptr_t)x[2], 0xe8);
        }
        unwind(cx, e);
        InterlockedExchange(&e->ready, 1);
    }
    cx->Dr6 = 0;
    return EXCEPTION_CONTINUE_EXECUTION;
}

// ---- debug registers on every thread but the arming helper itself
static uint64_t g_dr[4];
static DWORD64 g_dr7;
static int g_armed_threads;
static DWORD WINAPI arm_all(LPVOID unused) {
    (void)unused;
    DWORD me = GetCurrentThreadId(), pid = GetCurrentProcessId();
    static DWORD tids[4096];
    int n = 0;
    HANDLE s = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
    if (s == INVALID_HANDLE_VALUE) return 0;
    THREADENTRY32 te = {.dwSize = sizeof te};
    if (Thread32First(s, &te)) do {
        if (te.th32OwnerProcessID == pid && te.th32ThreadID != me && n < 4096) tids[n++] = te.th32ThreadID;
        te.dwSize = sizeof te;
    } while (Thread32Next(s, &te));
    CloseHandle(s);
    int done = 0;
    for (int i = 0; i < n; i++) {
        HANDLE h = OpenThread(THREAD_SUSPEND_RESUME | THREAD_GET_CONTEXT | THREAD_SET_CONTEXT, FALSE, tids[i]);
        if (!h) continue;
        if (SuspendThread(h) != (DWORD)-1) {
            CONTEXT c;
            memset(&c, 0, sizeof c);
            c.ContextFlags = CONTEXT_DEBUG_REGISTERS;
            if (GetThreadContext(h, &c)) {
                c.Dr0 = g_dr[0], c.Dr1 = g_dr[1], c.Dr2 = g_dr[2], c.Dr3 = g_dr[3], c.Dr6 = 0, c.Dr7 = g_dr7;
                if (SetThreadContext(h, &c)) done++;
            }
            ResumeThread(h);
        }
        CloseHandle(h);
    }
    g_armed_threads = done;
    return 0;
}
static void arm(void) {
    HANDLE t = CreateThread(NULL, 0, arm_all, NULL, 0, NULL);
    if (t) { WaitForSingleObject(t, 5000); CloseHandle(t); }
}

// ---- target state
static uint64_t g_t;
static uint32_t g_tid;
static uint64_t comps_of(uint64_t a) { return q(a + 0x228); }
static uint64_t life_comp(uint64_t a) { uint64_t c = comps_of(a); return c ? q(c + 0x2f8) : 0; }
static uint64_t verb_as(uint64_t a) { return q(q(comps_of(a) + 0x158) + 0x1f0); }

static uint64_t find_target(uint64_t P, float *dist) {
    char want[64] = "Robot_Junior";
    GetEnvironmentVariableA("TOTK_W_TARGET", want, sizeof want);
    uint64_t base = q(MAIN + 0x3ad6db8);
    uint32_t n = d(MAIN + 0x3ad6db0);
    float lp[3] = {0};
    if (ok(P + 0x2b4, 12)) memcpy(lp, (void *)(uintptr_t)(P + 0x2b4), 12);
    if (!base || !n || n > 100000 || !ok(base, (uint64_t)n * 0x60)) return 0;
    uint64_t best = 0;
    float bd = 1e30f;
    for (uint32_t i = 0; i < n; i++) {
        uint64_t u = base + (uint64_t)i * 0x60;
        uint32_t id = *(volatile uint32_t *)(uintptr_t)(u + 0x48);
        uint64_t pr = *(volatile uint64_t *)(uintptr_t)(u + 0x40);
        if (id == 0xffffffffu || !pr || !ok(pr, 0x2c0) || q(pr) < MAIN || q(pr) >= MAIN_END) continue;
        uint32_t st = d(pr + 0x24);
        if (st - 7u < 5u || d(pr + 0x10) != id || !q(pr + 0x228)) continue;
        char nm[64];
        name_of(pr, nm, sizeof nm);
        if (!strstr(nm, want)) continue;
        float *p = (float *)(uintptr_t)(pr + 0x2b4);
        float dx = p[0] - lp[0], dy = p[1] - lp[1], dz = p[2] - lp[2], dd = dx * dx + dy * dy + dz * dz;
        if (dd < bd) bd = dd, best = pr, g_tid = id;
    }
    *dist = sqrtf(bd);
    return best;
}

static void flush(void) {
    char line[1500];
    int printed = 0;
    while (g_r < g_w && printed < 300) {
        Ev *e = &g_ring[g_r % RING];
        if (!e->ready) break;
        int at;
        if (e->kind == 0) at = snprintf(line, sizeof line, "EV life-write tid %lu new %d |", e->tid, (int)e->a[0]);
        else if (e->kind == 1) at = snprintf(line, sizeof line, "EV verb-write tid %lu verb 0x%llx (+0x4c 0x%llx) |", e->tid,
                                             (unsigned long long)e->a[0], (unsigned long long)e->a[1]);
        else at = snprintf(line, sizeof line, "EV X%d tid %lu x0 %llx%s x1 %llx x2 %llx x3 %llx lr main+%llx [x2] %d [x2+0x78] %d |",
                           e->kind, e->tid, mo(e->a[0]), e->a[0] == g_calc && g_calc ? "(TARGET calc)" : "", mo(e->a[1]),
                           mo(e->a[2]), mo(e->a[4]), mo(e->a[3]), (int)e->a[5], (int)e->a[6]);
        for (int i = 0; i < e->nfr && at < (int)sizeof line - 24; i++) {
            uint64_t r = e->fr[i];
            if (r >= (uint64_t)g_base && r < (uint64_t)g_base + 0x20000000ull) at += snprintf(line + at, sizeof line - at, " %llx", (unsigned long long)(r - (uint64_t)g_base));
            else at += snprintf(line + at, sizeof line - at, " ?%llx", (unsigned long long)r);
        }
        L("%s", line);
        if (e->kind >= 2 && e->has_info) {
            for (int o = 0; o < 0xe8; o += 0x20) {
                char h[200];
                int k = 0;
                for (int j = o; j < o + 0x20 && j < 0xe8; j += 4) k += snprintf(h + k, sizeof h - k, " %08x", *(uint32_t *)(e->info + j));
                L("  info +%02x:%s", o, h);
            }
            e->has_info = 0;
        }
        e->ready = 0;
        g_r++;
        printed++;
    }
}

static int g_state_ok = -1;
__declspec(dllexport) void sora_mod_frame(void) {
    if (g_state_ok < 0) {
        g_base = (uint8_t *)GetModuleHandleA(NULL);
        uint64_t lp = (uint64_t)(uint8_t *)GetProcAddress((HMODULE)g_base, "sora_totk_link_pos") - (uint64_t)g_base;
        uint64_t want = env_hex("TOTK_W_LINKPOS"), rd = env_hex("TOTK_W_READABLE");
        g_state_ok = want && rd && lp == want;
        if (!g_state_ok) { L("map check FAILED: link_pos rva 0x%llx env 0x%llx", (unsigned long long)lp, (unsigned long long)want); return; }
        p_readable = (readable_t)(g_base + rd);
        AddVectoredExceptionHandler(1, veh);
        L("map check ok, exe base %p", g_base);
    }
    if (!g_state_ok) return;
    flush();
    uint64_t state = 0, P = 0;
    sora_totk_player(&state, &P);
    if (!P) return;
    double ws = sora_totk_world_s();
    static double next_find;
    if (!g_t && ws > next_find) {
        next_find = ws + 1.0;
        float dist = 0;
        uint64_t t = find_target(P, &dist);
        if (t && dist < env_int("TOTK_W_ARM", 30)) {
            char nm[64];
            name_of(t, nm, sizeof nm);
            g_t = t;
            uint64_t lc = life_comp(t), as = verb_as(t);
            g_calc = lc ? lc + 0x190 : 0;
            g_life_addr = lc ? q(lc + 0x1830) + 8 : 0;
            g_verb_addr = as ? as + 0x28 : 0;
            int data = env_int("TOTK_W_DATA", 1);
            g_dr7 = 0;
            memset(g_dr, 0, sizeof g_dr);
            if (data && g_life_addr) g_dr[0] = g_life_addr, g_dr7 |= 1 | (1ull << 16) | (3ull << 18);   // write, 4 bytes
            if (data && g_verb_addr) g_dr[1] = g_verb_addr, g_dr7 |= 4 | (1ull << 20) | (3ull << 22);
            uint64_t x2 = env_hex("TOTK_W_X2"), x3 = env_hex("TOTK_W_X3");
            if (x2) g_dr[2] = (uint64_t)g_base + x2, g_dr7 |= 0x10;   // execute
            if (x3) g_dr[3] = (uint64_t)g_base + x3, g_dr7 |= 0x40;
            arm();
            L("target %s actor %llx id 0x%x dist %.1f lc %llx calc %llx life@%llx verb@%llx comps %llx; armed %d threads dr7 %llx",
              nm, (unsigned long long)t, g_tid, dist, (unsigned long long)lc, (unsigned long long)g_calc,
              (unsigned long long)g_life_addr, (unsigned long long)g_verb_addr, (unsigned long long)comps_of(t), g_armed_threads,
              (unsigned long long)g_dr7);
        }
    }
    if (!g_t) return;
    // TOTK_W_INJECT=t1,t2,...: queue one Sora hit (sora_totk_hit) on the target at each world second
    {
        static double at[8];
        static int nat = -1, next;
        if (nat < 0) {
            char b[128] = "", *p = b;
            GetEnvironmentVariableA("TOTK_W_INJECT", b, sizeof b);
            nat = 0;
            while (*p && nat < 8) { at[nat++] = strtod(p, &p); while (*p == ',') p++; }
        }
        if (next < nat && ws >= at[next] && d(g_t + 0x10) == g_tid) {
            next++;
            float tp[3], pp[3], dir[3], len = 0;
            memcpy(tp, (void *)(uintptr_t)(g_t + 0x2b4), 12);
            memcpy(pp, (void *)(uintptr_t)(P + 0x2b4), 12);
            for (int i = 0; i < 3; i++) dir[i] = tp[i] - pp[i], len += dir[i] * dir[i];
            len = sqrtf(len);
            for (int i = 0; i < 3; i++) dir[i] = len > 1e-4f ? dir[i] / len : 0;
            int r = sora_totk_hit(g_t, g_tid, env_int("TOTK_W_DMG", 2), env_int("TOTK_W_TYPE", 2), env_int("TOTK_W_INT", 2), tp, dir);
            L("w %.3f INJECT hit %d on target: damage %d type %d intensity %d -> queued %d (dist %.2f)", ws, next,
              env_int("TOTK_W_DMG", 2), env_int("TOTK_W_TYPE", 2), env_int("TOTK_W_INT", 2), r, len);
        }
    }
    // target state on change
    static int32_t pl = -99;
    static uint32_t pv = 0xffffffff, pv2, pst, prag, plv;
    static int32_t psum = -99, psum2 = -99;
    static int gone;
    if (gone) return;
    if (d(g_t + 0x10) != g_tid) { L("w %.2f target gone", ws); gone = 1; return; }
    uint64_t lc = life_comp(g_t), as = verb_as(g_t), rag = q(comps_of(g_t) + 0x3e8);
    int32_t life = (int32_t)d(q(lc + 0x1830) + 8);
    uint32_t v = d(as + 0x28), v2 = d(as + 0x4c), st = b8(lc + 0x252), rg = rag ? b8(rag + 0x149) : 0xff;
    int32_t sum = (int32_t)d(lc + 0x1a8), sum2 = (int32_t)d(lc + 0x1230);
    uint64_t pas = verb_as(P);
    uint32_t lv = d(pas + 0x28);
    if (life != pl || v != pv || v2 != pv2 || st != pst || rg != prag || sum != psum || sum2 != psum2 || lv != plv) {
        float *tp = (float *)(uintptr_t)(g_t + 0x2b4), *pp = (float *)(uintptr_t)(P + 0x2b4);
        float dx = tp[0] - pp[0], dz = tp[2] - pp[2];
        L("w %.3f T life %d verb 0x%x/0x%x calcstate %u sum %d/%d rag149 %u | Link verb %u | dist %.2f", ws, life, v, v2, st,
          sum, sum2, rg, lv, sqrtf(dx * dx + dz * dz));
        pl = life, pv = v, pv2 = v2, pst = st, prag = rg, psum = sum, psum2 = sum2, plv = lv;
    }
}

__declspec(dllexport) void sora_mod_unload(void) {
    g_dr7 = 0;
    memset(g_dr, 0, sizeof g_dr);
    arm();
    L("unloaded (debug registers cleared, dropped %ld)", g_dropped);
}
