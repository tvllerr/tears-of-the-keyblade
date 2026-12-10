// Host test of runtime/sora_host_win.c without the game: the source is included with stubs for the settings, the log,
// the guest memory check and the draw / input calls. Checks
//   - a driver that fails to load (not a DLL, or no sora_mod_frame) is tried once per file change, its copy deleted
//   - a reload turns off what the old driver left on (hide wish, Sora's draw, the pad block), whatever its unload did
//   - a gear actor that leaves Link's slots while he is hidden gets its model back once (not when going away)
//   - (s320) the paused tick: sora_mod_present is looked up per load / reload, called only while no player update for
//     > SORA_PRESENT_IDLE_MS and the busy flag is free; a driver without it is never called
// Build + run (from the repo): sh tools/sora/hosttest/test_host.sh <scratch dir> (needs the two fake drivers next to
// the exe; the script builds them).
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

#define RT_PATCH_PAGE 0x7003adf000ull
#include "cfg.h"
#include "host.h"

const int rt_game_version = 143;
void rt_register_host(uint64_t addr, GuestFn fn) { (void)addr, (void)fn; }
// (s328) stubs for what sora_host_win.c reaches since s321: no guest Cpu / dispatch / attach / enemy-body units here, so those paths report "nothing"
Cpu *kern_cpu(void) { return NULL; }
uint64_t rt_call(Cpu *c, uint64_t fn, int n, ...) { (void)c, (void)fn, (void)n; return 0; }
GuestFn rt_dispatch_lookup(uint64_t pc) { (void)pc; return NULL; }
int rt_dispatch_reroute(uint64_t a, GuestFn fn) { (void)a, (void)fn; return 0; }
void sora_attach_frame(void) {}
int sora_attach_shows(uint64_t actor) { (void)actor; return 0; }
int sora_attach_show_list(uint64_t *actors, uint32_t *ids) { (void)actors, (void)ids; return 0; }
int sora_cam_pose(uint64_t cam, double eye[3], double target[3], float *fovy) { (void)cam, (void)eye, (void)target, (void)fovy; return 0; }
int sora_ebody_step(Cpu *c, uint64_t cct, void (*orig)(Cpu *)) { (void)c, (void)cct, (void)orig; return 0; }
int sora_ebody_face(Cpu *c, uint64_t cct) { (void)c, (void)cct; return 0; }
const char *cfg_get(const char *name) { (void)name; return NULL; }
int frame_step_player_pos(float xyz[3]) { (void)xyz; return 0; }
int64_t frame_step_world_us(void) { return -1; }
// (s320 levels: sora_totk_save_slots reads fs_host.c's save counters)
uint32_t fs_save_reads(char *slot, size_t cap) { if (cap) *slot = 0; return 0; }
uint32_t fs_save_commits(char *slot, size_t cap) { if (cap) *slot = 0; return 0; }
const char *fs_profile_dir(void) { return ""; }
static int n_draw_off, n_block0;
__declspec(dllexport) void sora_draw_off(void) { n_draw_off++; }
__declspec(dllexport) void sora_totk_block(uint64_t mask) { if (!mask) n_block0++; }
// (s334 tnopause4, review334l F1b) sora_pause_win.c's release after a driver's unload: counted (its rule: netnopause_test 30)
static int n_pause_rel;
void sora_pause_unload_release(void) { n_pause_rel++; }
// (s320) the world API's update clock (sora_world_win.c): the test sets it
static int fake_since_ms = -1, n_note, n_over;
__declspec(dllexport) int sora_totk_since_update_ms(void) { return fake_since_ms; }
void sora_world_note_update(uint64_t player_actor) { (void)player_actor; n_note++; }

static char lastlog[512];
static int n_fail, n_loaded, n_left, n_gone;
void rt_logf(const char *fmt, ...) {
    va_list a;
    va_start(a, fmt);
    vsnprintf(lastlog, sizeof lastlog, fmt, a);
    va_end(a);
    printf("    log: %s", lastlog);
    if (strstr(lastlog, "not loaded, next try")) n_fail++;
    if (strstr(lastlog, "Sora's driver (")) n_loaded++;
    if (strstr(lastlog, "left Link's slots: shown again")) n_left++;
    if (strstr(lastlog, "left Link's slots and are gone")) n_gone++;
    if (strstr(lastlog, "paused tick over")) n_over++;
}

// guest memory = a few host buffers (the code reads guest addresses as host pointers)
static uint8_t *bufs[32];   // (2 fake Links x 8 + spare)
static size_t lens[32];
static int nbufs;
int mem_guest_readable(uint64_t a, uint64_t n) {
    for (int i = 0; i < nbufs; i++)
        if (a >= (uint64_t)(uintptr_t)bufs[i] && a + n <= (uint64_t)(uintptr_t)bufs[i] + lens[i]) return 1;
    return 0;
}
static uint8_t *gbuf(size_t n) {
    if (nbufs == (int)(sizeof bufs / sizeof *bufs)) abort();
    uint8_t *b = calloc(1, n);
    bufs[nbufs] = b, lens[nbufs++] = n;
    return b;
}
static void put64(uint8_t *b, size_t off, const void *p) { uint64_t v = (uint64_t)(uintptr_t)p; memcpy(b + off, &v, 8); }
static void put32(uint8_t *b, size_t off, uint32_t v) { memcpy(b + off, &v, 4); }

#include "../../../runtime/sora_host_win.c"

static int fails, checks;
#define CHECK(c) do { checks++; if (!(c)) { fails++; printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)

static char dir[MAX_PATH];
static void path_of(char *out, const char *name) { snprintf(out, MAX_PATH, "%s%s", dir, name); }
static int live_copies(void) {
    char pat[MAX_PATH];
    WIN32_FIND_DATAA fd;
    path_of(pat, "sora_mod_live*_*.dll");
    HANDLE h = FindFirstFileA(pat, &fd);
    if (h == INVALID_HANDLE_VALUE) return 0;
    int n = 0;
    do n++; while (FindNextFileA(h, &fd));
    FindClose(h);
    return n;
}
// sora_mod.dll = a copy of src, with a write time step seconds after the last one (a new build)
static void place(const char *src, int step) {
    static ULONGLONG when;
    char s[MAX_PATH], d[MAX_PATH];
    path_of(s, src), path_of(d, "sora_mod.dll");
    if (!CopyFileA(s, d, FALSE)) { printf("copy %s failed\n", s); exit(2); }
    if (!when) {
        FILETIME now;
        GetSystemTimeAsFileTime(&now);
        when = ((ULONGLONG)now.dwHighDateTime << 32 | now.dwLowDateTime) - 3600ull * 10000000ull;
    }
    when += (ULONGLONG)step * 10000000ull;
    FILETIME ft = {(DWORD)when, (DWORD)(when >> 32)};
    HANDLE h = CreateFileA(d, FILE_WRITE_ATTRIBUTES, 0, NULL, OPEN_EXISTING, 0, NULL);
    SetFileTime(h, NULL, NULL, &ft);
    CloseHandle(h);
}
static void updates(int n) { for (int i = 0; i < n; i++) sora_host_frame(); }

// a fake Link: actor -> comps (+0x228) -> MC (+0x280) and EU (+0x230) with one gear slot
typedef struct { uint8_t *actor, *comps, *mc, *eu, *entry, *gear, *gcomps, *gmc; } Fake;
static Fake fake_link(void) {
    Fake f = {gbuf(0x400), gbuf(0x400), gbuf(0x200), gbuf(0x200), gbuf(0x100), gbuf(0x400), gbuf(0x400), gbuf(0x200)};
    put64(f.actor, 0x228, f.comps), put64(f.comps, 0x280, f.mc), put64(f.comps, 0x230, f.eu);
    for (int s = 0; s < 8; s++) put32(f.eu, 0x20 + s * 0x18 + 0x10, (uint32_t)-1);
    put64(f.eu, 0x20 + 8, f.entry), put32(f.eu, 0x20 + 0x10, 77);   // slot 0: id 77
    put64(f.entry, 0x40, f.gear), put32(f.entry, 0x48, 77);
    put32(f.gear, 0x24, 3);   // (alive)
    put64(f.gear, 0x228, f.gcomps), put64(f.gcomps, 0x280, f.gmc);
    f.mc[0x9c] = 1, f.gmc[0x9c] = 1;
    return f;
}

int main(int argc, char **argv) {
    (void)argc;
    snprintf(dir, sizeof dir, "%s", argv[0]);
    size_t n = strlen(dir);
    while (n && dir[n - 1] != '\\' && dir[n - 1] != '/') n--;
    dir[n] = 0;
    char p[MAX_PATH];
    path_of(p, "junk.dll");
    FILE *j = fopen(p, "wb");
    fputs("not a DLL", j);
    fclose(j);

    // ---- F2: a file that is no DLL: one try, the copy deleted, no new try until the file changes
    place("junk.dll", 1);
    updates(200);
    CHECK(n_fail == 1 && !g_frame && live_copies() == 0);
    place("junk.dll", 1);   // a new build (still broken): one more try
    updates(200);
    CHECK(n_fail == 2 && live_copies() == 0);
    // a DLL without sora_mod_frame: one try, FreeLibrary'd (else its copy could not be deleted)
    place("fake_noframe.dll", 1);
    updates(200);
    CHECK(n_fail == 3 && !g_frame && live_copies() == 0);
    // a good driver loads
    place("fake_a.dll", 1);
    updates(20);
    CHECK(n_loaded == 1 && g_frame && live_copies() == 1);

    // ---- N6: the old driver left Link hidden, its unload does nothing: the reload turns hide / draw / block off
    sora_totk_hide_link(1);
    CHECK(g_hide_want == 1);
    place("fake_b.dll", 1);
    updates(15);
    CHECK(n_loaded == 2 && g_hide_want == 0 && n_draw_off == 1 && n_block0 == 1);
    CHECK(n_pause_rel == 1);   // (s334 tnopause4 F1b: the exe's hold release, once per reload, after the old unload)
    // a broken build after a good one: the good one keeps running, one try only
    place("junk.dll", 1);
    updates(200);
    CHECK(n_fail == 4 && g_frame && n_loaded == 2 && n_draw_off == 1 && n_pause_rel == 1);

    // ---- F1: a gear actor that leaves his slots while he is hidden is shown again once
    Fake f = fake_link();
    g_actor = (uint64_t)(uintptr_t)f.actor;
    sora_totk_hide_link(1);
    hide_link_frame();
    CHECK(f.mc[0x9c] == 0 && f.gmc[0x9c] == 0);   // Link + his sword hidden
    hide_link_frame();
    put32(f.eu, 0x20 + 0x10, (uint32_t)-1);        // the sword leaves slot 0 (thrown)
    hide_link_frame();
    CHECK(f.mc[0x9c] == 0 && f.gmc[0x9c] == 1 && n_left == 1);   // Link still hidden, the sword shown
    f.gmc[0x9c] = 0;
    hide_link_frame();
    CHECK(f.gmc[0x9c] == 0 && n_left == 1);         // once: not written again
    // back in the slot, then gone while going away (state 8): not shown
    put32(f.eu, 0x20 + 0x10, 77);
    hide_link_frame();
    CHECK(f.gmc[0x9c] == 0);
    put32(f.gear, 0x24, 8), put32(f.eu, 0x20 + 0x10, (uint32_t)-1);
    hide_link_frame();
    CHECK(f.gmc[0x9c] == 0 && n_left == 1);
    // a new Link actor (a load): the old actor's gear is not touched
    put32(f.gear, 0x24, 3), put32(f.eu, 0x20 + 0x10, 77);
    hide_link_frame();
    Fake f2 = fake_link();
    put32(f.eu, 0x20 + 0x10, (uint32_t)-1);
    g_actor = (uint64_t)(uintptr_t)f2.actor;
    hide_link_frame();
    CHECK(f.gmc[0x9c] == 0 && f2.mc[0x9c] == 0 && n_left == 1);
    // shown again: Link + his gear
    sora_totk_hide_link(0);
    hide_link_frame();
    CHECK(f2.mc[0x9c] == 1 && f2.gmc[0x9c] == 1);

    // ---- rev2 F4: a gear actor that left his slots and was freed by the next update (its handle entry has a new id, or
    // names another actor): last update's pointer is not written through
    sora_totk_hide_link(1);
    hide_link_frame();
    CHECK(f2.mc[0x9c] == 0 && f2.gmc[0x9c] == 0);
    put32(f2.eu, 0x20 + 0x10, (uint32_t)-1), put32(f2.entry, 0x48, 78);   // slot emptied, the entry reused (new id)
    f2.gmc[0x9c] = 0x55;                                                    // (the freed memory now holds something else)
    hide_link_frame();
    CHECK(f2.gmc[0x9c] == 0x55 && n_left == 1 && n_gone == 1);
    put32(f2.entry, 0x48, 77), put32(f2.eu, 0x20 + 0x10, 77);              // back in the slot ...
    hide_link_frame();
    uint8_t *other = gbuf(0x400);
    put32(f2.eu, 0x20 + 0x10, (uint32_t)-1), put64(f2.entry, 0x40, other); // ... then the same id names another actor
    f2.gmc[0x9c] = 0x55;
    hide_link_frame();
    CHECK(f2.gmc[0x9c] == 0x55 && n_left == 1 && n_gone == 2);
    put64(f2.entry, 0x40, f2.gear), put32(f2.eu, 0x20 + 0x10, 77);          // the entry still names it: shown again (F1 path)
    hide_link_frame();
    put32(f2.eu, 0x20 + 0x10, (uint32_t)-1);
    hide_link_frame();
    CHECK(f2.gmc[0x9c] == 1 && n_left == 2 && n_gone == 2);
    sora_totk_hide_link(0);
    hide_link_frame();

    // ---- N4: Link's facing through the bridge
    float yaw = 9;
    float rot[9] = {0, 0, 1, 0, 1, 0, -1, 0, 0};   // forward = column 2 = (1, 0, 0): yaw +pi/2
    memcpy(f2.actor + 0x2c0, rot, sizeof rot);
    CHECK(sora_totk_link_face(&yaw) == 1 && yaw > 1.5707f && yaw < 1.5709f);
    g_actor = 0, yaw = 9;
    CHECK(sora_totk_link_face(&yaw) == 0 && yaw == 9);

    // ---- s320: the paused tick. fake_b has no sora_mod_present: never called, whatever the clock says
    CHECK(g_present == NULL);
    fake_since_ms = 5000;
    sora_host_present();
    CHECK(g_paused_calls == 0);
    // a driver with it: looked up at the reload
    place("fake_present.dll", 1);
    updates(15);
    CHECK(n_loaded == 3 && g_present != NULL);
    HMODULE pm = NULL;
    GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                       (LPCSTR)(void *)g_present, &pm);
    int *pcalls = pm ? (int *)(void *)GetProcAddress(pm, "fake_present_calls") : NULL;
    CHECK(pcalls != NULL);
    if (pcalls) {
        fake_since_ms = -1;   // no player update yet: no tick
        sora_host_present();
        fake_since_ms = SORA_PRESENT_IDLE_MS;   // the world ran 100 ms ago: no tick
        sora_host_present();
        CHECK(*pcalls == 0);
        fake_since_ms = SORA_PRESENT_IDLE_MS + 1;   // still: ticks
        sora_host_present();
        sora_host_present();
        CHECK(*pcalls == 2 && g_paused_calls == 2);
        // the busy flag taken (a player update runs): no tick
        atomic_flag_test_and_set(&g_busy);
        sora_host_present();
        CHECK(*pcalls == 2 && atomic_load(&g_busy_present) == 0);
        atomic_flag_clear(&g_busy);
        // the next player update ends the pause (one log line, the count starts over) and runs the driver
        Cpu cpu;
        memset(&cpu, 0, sizeof cpu);
        int notes = n_note;
        sora_player_hook(&cpu);
        CHECK(g_paused_calls == 0 && n_note == notes + 1 && n_over == 1);
        // a player update that finds the flag held by the paused tick waits for it (here: times out after ~100 ms,
        // since this test is one thread) and then skips the driver, without the "two player updates" line
        atomic_store(&g_busy_present, 1);
        atomic_flag_test_and_set(&g_busy);
        ULONGLONG t0 = GetTickCount64();
        sora_player_hook(&cpu);
        ULONGLONG waited = GetTickCount64() - t0;
        CHECK(waited >= 90 && n_note == notes + 1 && strstr(lastlog, "held the driver for 100 ms") != NULL);
        atomic_store(&g_busy_present, 0);
        atomic_flag_clear(&g_busy);
        // a reload to a driver without it: never called again
        place("fake_a.dll", 1);
        updates(15);
        CHECK(n_loaded == 4 && g_present == NULL);
        sora_host_present();
        CHECK(*pcalls == 2);
    }

    printf("sora_host_test: %d of %d checks passed\n", checks - fails, checks);
    return fails != 0;
}
