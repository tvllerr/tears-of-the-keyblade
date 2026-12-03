// Sora in TotK s319 research probe (helper "flinch", branch t319-flinch, never merged as is): looks for the game's
// own damage path (life + hit reaction) for a Keese loaded in the prologue cave save. TotK 1.4.3 main+X =
// 0x7000000000 + X. Base reads (pool, Life component, rt_call) from t319-enemy's enemy_probe.c.
//   TOTK_FLINCH_STEP=dump   component / Life / ExternalDamageCalculator dumps (default)
// Runtime helpers that totk.exe does not export (rt_call, kern_cpu, mem_guest_readable) are reached by their RVA in
// build/v143/totk.map, checked against the exported sora_totk_link_pos first. Probe only.
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include <math.h>

__declspec(dllimport) int sora_totk_link_pos(float xyz[3]);
__declspec(dllimport) double sora_totk_world_s(void);
__declspec(dllimport) void sora_totk_log(const char *msg);
__declspec(dllimport) int sora_totk_player(uint64_t *state, uint64_t *actor);
__declspec(dllimport) unsigned sora_totk_updates(void);
#ifdef FLINCH_QUEUE
__declspec(dllimport) int sora_totk_hit(uint64_t actor, uint32_t id, int damage, int type, int intensity,
                                        const float pos[3], const float dir[3]);
__declspec(dllimport) unsigned sora_totk_hit_jobs(void);
#endif

#define MAIN 0x7000000000ull
#define MAIN_END (MAIN + 0x3adf000ull)
// RVAs from build/v143/totk.map of the exe this probe runs with
#define RVA_LINK_POS 0x0c2e2b20ull
#define RVA_RT_CALL 0x0c23c500ull
#define RVA_KERN_CPU 0x0c250630ull
#define RVA_READABLE 0x0c26c5d0ull

typedef uint64_t (*rt_call_t)(void *c, uint64_t fn, int n, ...);
typedef void *(*kern_cpu_t)(void);
typedef int (*readable_t)(uint64_t a, uint64_t n);
static rt_call_t p_call;
static kern_cpu_t p_cpu;
static readable_t p_readable;
static int g_ok = -1;

static void logf_(const char *fmt, ...) {
    char b[1500];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(b, sizeof b, fmt, ap);
    va_end(ap);
    sora_totk_log(b);
}
#define L(...) logf_("flinch: " __VA_ARGS__)

static int bind_rt(void) {
    if (g_ok >= 0) return g_ok;
    uint8_t *base = (uint8_t *)GetModuleHandleA(NULL);
    uint8_t *lp = (uint8_t *)GetProcAddress((HMODULE)base, "sora_totk_link_pos");
    if (!lp || (uint64_t)(lp - base) != RVA_LINK_POS) {
        L("map check FAILED: sora_totk_link_pos at rva 0x%llx, map says 0x%llx", (unsigned long long)(lp ? lp - base : 0),
          (unsigned long long)RVA_LINK_POS);
        return g_ok = 0;
    }
    p_call = (rt_call_t)(base + RVA_RT_CALL);
    p_cpu = (kern_cpu_t)(base + RVA_KERN_CPU);
    p_readable = (readable_t)(base + RVA_READABLE);
    L("map check ok (exe base %p)", base);
    return g_ok = 1;
}
static int ok(uint64_t a, uint64_t n) { return a >= 0x10000 && a < (1ull << 40) && p_readable(a, n); }
static uint64_t q(uint64_t a) { return ok(a, 8) ? *(volatile uint64_t *)(uintptr_t)a : 0; }
static uint32_t d(uint64_t a) { return ok(a, 4) ? *(volatile uint32_t *)(uintptr_t)a : 0; }
static int is_main(uint64_t v) { return v >= MAIN && v < MAIN_END; }
static unsigned long long mo(uint64_t v) { return is_main(v) ? (unsigned long long)(v - MAIN) : (unsigned long long)v; }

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

// ---- the BaseProcUnit pool (t319-enemy (a)): Enemy_* actors, nearest first
typedef struct { uint64_t pr; float d2; uint32_t id; } Near;
static Near g_en[16];
static int g_nen;
static void find_enemies(uint64_t P) {
    uint64_t base = q(MAIN + 0x3ad6db8);
    uint32_t n = d(MAIN + 0x3ad6db0);
    float lp[3] = {0};
    if (ok(P + 0x2b4, 12)) memcpy(lp, (void *)(uintptr_t)(P + 0x2b4), 12);
    g_nen = 0;
    if (!base || !n || n > 100000 || !ok(base, (uint64_t)n * 0x60)) return;
    for (uint32_t i = 0; i < n; i++) {
        uint64_t u = base + (uint64_t)i * 0x60;
        uint32_t id = *(volatile uint32_t *)(uintptr_t)(u + 0x48);
        uint64_t pr = *(volatile uint64_t *)(uintptr_t)(u + 0x40);
        if (id == 0xffffffffu || !pr || !ok(pr, 0x2c0) || !is_main(q(pr))) continue;
        uint32_t st = d(pr + 0x24);
        if (st - 7u < 5u || d(pr + 0x10) != id) continue;
        uint64_t nm = q(pr + 0x218);
        if (!q(pr + 0x228) || !ok(nm, 7)) continue;
        if (memcmp((void *)(uintptr_t)nm, "Enemy_", 6) && memcmp((void *)(uintptr_t)nm, "Animal_", 7)) continue;
        {
            char want[64] = "", nmb[64];
            GetEnvironmentVariableA("TOTK_FLINCH_TARGET", want, sizeof want);
            name_of(pr, nmb, sizeof nmb);
            if (want[0] && !strstr(nmb, want)) continue;
        }
        float *p = (float *)(uintptr_t)(pr + 0x2b4);
        float dx = p[0] - lp[0], dy = p[1] - lp[1], dz = p[2] - lp[2];
        Near e = {pr, dx * dx + dy * dy + dz * dz, id};
        int k = g_nen < 16 ? g_nen++ : 15;
        if (k == 15 && e.d2 > g_en[15].d2) continue;
        g_en[k] = e;
        for (; k > 0 && g_en[k].d2 < g_en[k - 1].d2; k--) { Near t = g_en[k]; g_en[k] = g_en[k - 1]; g_en[k - 1] = t; }
    }
}
static int alive_id(uint64_t pr, uint32_t id) { return ok(pr, 0x2c0) && d(pr + 0x10) == id && d(pr + 0x24) - 7u >= 5u; }

static uint64_t comps_of(uint64_t a) { return q(a + 0x228); }
static uint64_t life_comp(uint64_t a) { uint64_t c = comps_of(a); return c ? q(c + 0x2f8) : 0; }
static int enemy_life(uint64_t a, int32_t *life, int32_t *max) {
    uint64_t lc = life_comp(a), h = lc ? q(lc + 0x1830) : 0, m = lc ? q(lc + 0x1838) : 0;
    if (!h) return 0;
    *life = (int32_t)d(h + 8);
    *max = m ? (int32_t)d(m + 8) : -1;
    return 1;
}

// ---- dumps
static void vt_dump(const char *who, uint64_t vt, int n) {
    char line[1400];
    int at = snprintf(line, sizeof line, "%s vt main+0x%llx:", who, mo(vt));
    for (int i = 0; i < n && at < 1350; i++) {
        uint64_t f = q(vt + 8ull * i);
        if (!is_main(f)) { at += snprintf(line + at, sizeof line - at, " [%x]end", i * 8); break; }
        at += snprintf(line + at, sizeof line - at, " %x:%llx", i * 8, mo(f));
    }
    L("%s", line);
}
static void comps_dump(const char *who, uint64_t a) {
    uint64_t c = comps_of(a);
    char line[1400];
    int at = snprintf(line, sizeof line, "%s comps 0x%llx:", who, (unsigned long long)c);
    for (uint64_t s = 0; s < 0x800 && at < 1300; s += 8) {
        uint64_t o = q(c + s);
        if (!o || !ok(o, 8)) continue;
        at += snprintf(line + at, sizeof line - at, " %llx=%llx", (unsigned long long)s, mo(q(o)));
        if (at > 1250) { L("%s", line); at = snprintf(line, sizeof line, "%s comps cont:", who); }
    }
    L("%s", line);
}
// main pointers (vtables of embedded objects) inside [o, o+len)
static void embedded(const char *who, uint64_t o, uint64_t len) {
    char line[1400];
    int at = snprintf(line, sizeof line, "%s main ptrs in +0..+0x%llx:", who, (unsigned long long)len);
    for (uint64_t k = 0; k < len; k += 8) {
        uint64_t v = q(o + k);
        if (!is_main(v)) continue;
        at += snprintf(line + at, sizeof line - at, " %llx=%llx", (unsigned long long)k, mo(v));
        if (at > 1300) { L("%s", line); at = snprintf(line, sizeof line, "%s cont:", who); }
    }
    L("%s", line);
}
static void hexdump(const char *who, uint64_t o, uint64_t len) {
    for (uint64_t k = 0; k < len; k += 0x40) {
        char line[400];
        int at = snprintf(line, sizeof line, "%s +%04llx:", who, (unsigned long long)k);
        for (int i = 0; i < 8; i++) at += snprintf(line + at, sizeof line - at, " %llx", (unsigned long long)q(o + k + 8 * i));
        L("%s", line);
    }
}

static void step_dump(uint64_t P) {
    find_enemies(P);
    L("dump: %d enemies near", g_nen);
    for (int i = 0; i < g_nen && i < 3; i++) {
        char nm[64];
        name_of(g_en[i].pr, nm, sizeof nm);
        int32_t l = -1, m = -1;
        enemy_life(g_en[i].pr, &l, &m);
        L("enemy %d %s id 0x%x dist %.1f proc 0x%llx vt main+0x%llx life %d/%d", i, nm, g_en[i].id, sqrtf(g_en[i].d2),
          (unsigned long long)g_en[i].pr, mo(q(g_en[i].pr)), l, m);
    }
    if (!g_nen) return;
    uint64_t a = g_en[0].pr, lc = life_comp(a);
    comps_dump("keese", a);
    comps_dump("player", P);
    vt_dump("keese actor", q(a), 120);
    L("keese lc 0x%llx vt main+0x%llx; +0x190 vt main+0x%llx", (unsigned long long)lc, mo(q(lc)), mo(q(lc + 0x190)));
    embedded("keese lc", lc, 0x1980);
    vt_dump("keese calc(+0x190)", q(lc + 0x190), 80);
    hexdump("keese lc", lc, 0x400);
    hexdump("keese lc1100", lc + 0x1100, 0x100);
    uint64_t plc = life_comp(P);
    embedded("player lc", plc, 0x1980);
    vt_dump("player calc(+0x190)", q(plc + 0x190), 80);
}

// ---- option 1: the Keese's ExternalDamageCalculator addDamage with a hand-built DamageInfo
// Life component lc = [[actor+0x228]+0x2f8]; calc = lc+0x190 (vt main+0x368e178); owner = lc+0x18d0; listener
// [lc+0x1b0]. The Life pre-phase (main+0x300a30) for a type-2 hit: info defaults, record convert (main+0x1cd0c80),
// listener vt+0x38, main+0x1cd0d24, listener vt+0x48, addDamage main+0x31dbc0(calc, owner, info).
#define FN_ADD_DAMAGE (MAIN + 0x31dbc0)
#define FN_DEFENSE (MAIN + 0x1cd0d24)
#define GOT_LINK_VT (MAIN + 0x395d8c8)
static uint8_t g_save[1024];

// the pool unit of a proc (ActorLink {vt, unit, id}: valid when unit+0x48 == id and [unit+0x40]+0x24 not 7..11)
static uint64_t unit_of(uint64_t pr) {
    uint64_t base = q(MAIN + 0x3ad6db8);
    uint32_t n = d(MAIN + 0x3ad6db0), id = d(pr + 0x10);
    if (!base || !n || n > 100000 || !ok(base, (uint64_t)n * 0x60)) return 0;
    for (uint32_t i = 0; i < n; i++) {
        uint64_t u = base + (uint64_t)i * 0x60;
        if (q(u + 0x40) == pr && d(u + 0x48) == id) return u;
    }
    return 0;
}

static int msg_set_life(uint64_t lc, int32_t life, int32_t max) {
    uint8_t *c = (uint8_t *)p_cpu();
    if (!c || !lc) return -1;
    uint64_t fn = q(q(lc) + 0x90);
    memcpy(g_save, c, 1024);
    uint64_t *sp = (uint64_t *)(c + 256);
    uint64_t s = (*sp - 0x400) & ~15ull;
    memset((void *)(uintptr_t)s, 0, 0x80);
    *sp = s - 0x100;
    int32_t *m = (int32_t *)(uintptr_t)s;
    m[0] = -1, m[1] = 0x46030000, m[2] = -1;
    *(uint64_t *)(uintptr_t)(s + 0x10) = s + 0x40;
    int32_t *pl = (int32_t *)(uintptr_t)(s + 0x40);
    pl[0] = life, pl[1] = max;
    *(uint16_t *)(uintptr_t)(s + 0x50) = 1 | 0x10;  // bit0 life = value, bit4 max = value (Life update main+0x89f...)
    uint64_t r = p_call(c, fn, 2, lc, s);
    memcpy(c, g_save, 1024);
    return (int)(r & 1);
}

static int envi(const char *k, int def);
typedef struct { int type, intensity, damage, pre; } Hit;
// returns calc+0x18 after the call (-999 = not called)
static int do_hit(uint64_t keese, uint64_t P, const Hit *h) {
    uint64_t lc = life_comp(keese), lu = unit_of(P);
    if (!lc || !lu) { L("hit: no lc (0x%llx) or Link unit (0x%llx)", (unsigned long long)lc, (unsigned long long)lu); return -999; }
    uint64_t calc = lc + 0x190, owner = lc + 0x18d0, lis = q(lc + 0x1b0), lvt = q(GOT_LINK_VT);
    uint8_t *c = (uint8_t *)p_cpu();
    if (!c || !lvt) return -999;
    memcpy(g_save, c, 1024);
    uint64_t *sp = (uint64_t *)(c + 256);
    uint64_t s = (*sp - 0x600) & ~15ull, low = s - 0x100;
    memset((void *)(uintptr_t)s, 0, 0x100);
    uint8_t *I = (uint8_t *)(uintptr_t)s;
    float kp[3], lp[3], dir[3];
    memcpy(kp, (void *)(uintptr_t)(keese + 0x2b4), 12);
    memcpy(lp, (void *)(uintptr_t)(P + 0x2b4), 12);
    float len = 0;
    for (int i = 0; i < 3; i++) dir[i] = kp[i] - lp[i], len += dir[i] * dir[i];
    len = sqrtf(len);
    for (int i = 0; i < 3; i++) dir[i] = len > 1e-4f ? dir[i] / len : 0;
    // defaults as the pre-phase builds them (main+0x301238 region)
    *(int32_t *)(I + 0x00) = h->damage;
    *(int32_t *)(I + 0x14) = 2;                          // info type 2 = attack hit
    *(uint64_t *)(I + 0x20) = lvt + 0x10;                // attacker ActorLink: vt
    *(uint64_t *)(I + 0x28) = lu;                        //   pool unit of Link
    *(uint32_t *)(I + 0x30) = d(P + 0x10);               //   his id
    *(uint16_t *)(I + 0x34) = 1;                         //   +0x14 = 1, +0x15 = 0
    I[0x36] = 0;
    memcpy(I + 0x38, kp, 12);                            // record +0x40 -> hit position (GUESS)
    memcpy(I + 0x44, lp, 12);                            // record +0x0c (GUESS attacker position)
    memcpy(I + 0x50, dir, 12);                           // record +0x4c (GUESS direction)
    *(int32_t *)(I + 0x5c) = h->intensity;               // record +0x91: None 0 Weak 1 Moderate 2 Strong 3 Smash 4
    *(uint32_t *)(I + 0x60) = 1u << h->type;             // record +0x90 bit: attack-type mask
    *(int32_t *)(I + 0x78) = h->type;                    // record +0x90: SmallWeapon 2 (enum table main+0x3647b20)
    *(uint32_t *)(I + 0xb0) = 0x7fc00000;
    *(uint32_t *)(I + 0xbc) = 0x7fc00000;
    for (int k = 0xc8; k <= 0xd8; k += 4) *(int32_t *)(I + k) = 0xc;
    *(int32_t *)(I + 0xdc) = 0x27;
    *sp = low;
    if (h->pre && lis) {
        p_call(c, q(q(lis) + 0x38), 2, lis, s);
        *sp = low;
        p_call(c, FN_DEFENSE, 2, calc, s);
        *sp = low;
        p_call(c, q(q(lis) + 0x48), 3, lis, owner, s);
        *sp = low;
    }
    int dmg_after_pre = *(int32_t *)(I + 0x00);
    p_call(c, FN_ADD_DAMAGE, 3, calc, owner, s);
    memcpy(c, g_save, 1024);
    // the pre-phase's last step when the calc holds damage (main+0x3014ec..): [[actor+0x228]+0xb0]+0x90 =
    // (v & ~6) | 4 (the actor's "damaged" request, GUESS name). TOTK_FLINCH_REQ=0 skips it.
    uint64_t rq = q(comps_of(keese) + 0xb0);
    uint32_t rq0 = rq ? d(rq + 0x90) : 0, rq1 = rq0;
    if (rq && envi("TOTK_FLINCH_REQ", 1)) {
        volatile LONG *w = (volatile LONG *)(uintptr_t)(rq + 0x90);
        LONG o;
        do o = *w; while (InterlockedCompareExchange(w, (o & ~6) | 4, o) != o);
        rq1 = d(rq + 0x90);
    }
    L("request word [comps+0xb0]=0x%llx +0x90: 0x%x -> 0x%x", (unsigned long long)rq, rq0, rq1);
    int sum = (int32_t)d(calc + 0x18);
    L("hit type %d int %d dmg %d pre %d (dmg after pre %d): calc sum %d mask 0x%x state %u kind %u int %u flags 0x%x "
      "attacker unit 0x%llx id 0x%x | link unit 0x%llx id 0x%x dist %.1f",
      h->type, h->intensity, h->damage, h->pre, dmg_after_pre, sum, d(calc + 0x14), d(calc + 0xc0) >> 16 & 0xff,
      d(calc + 0xc0) >> 24, d(calc + 0xc4) & 0xff, d(calc + 0xa8), (unsigned long long)q(calc + 0x30), d(calc + 0x38),
      (unsigned long long)lu, d(P + 0x10), len);
    return sum;
}

// Keese "verb": the chain the host reads for Link (sora_totk_verb): comps+0x158 -> +0x1f0 -> +0x28 (GUESS for Keese)
static int verb_of(uint64_t a) {
    uint64_t as = q(q(q(a + 0x228) + 0x158) + 0x1f0);
    if (!as || !ok(as + 0x28, 0x28)) return -1;
    uint32_t v = d(as + 0x28);
    return (int)(v == 0x11c ? d(as + 0x4c) : v);
}

static uint64_t g_k;
static uint32_t g_kid;
static void watch(const char *why, uint64_t P) {
    if (!alive_id(g_k, g_kid)) { L("%s: keese 0x%x gone", why, g_kid); return; }
    uint64_t lc = life_comp(g_k), calc = lc + 0x190;
    int32_t l = -1, m = -1;
    enemy_life(g_k, &l, &m);
    float *kp = (float *)(uintptr_t)(g_k + 0x2b4), *lp = (float *)(uintptr_t)(P + 0x2b4);
    L("%s w=%.2f life %d/%d st %u verb 0x%x pos %.2f %.2f %.2f | calc sum %d mask 0x%x st %u kind %u int %u fl 0x%x | "
      "lc1170 id 0x%x lc18d0 %d lc1968 0x%x rag149 %d | link %.1f %.1f %.1f",
      why, sora_totk_world_s(), l, m, d(g_k + 0x24), verb_of(g_k), kp[0], kp[1], kp[2], (int32_t)d(calc + 0x18),
      d(calc + 0x14), d(calc + 0xc0) >> 16 & 0xff, d(calc + 0xc0) >> 24, d(calc + 0xc4) & 0xff, d(calc + 0xa8),
      d(lc + 0x1170 + 0x10), (int32_t)d(lc + 0x18d0), d(lc + 0x1968),
      q(comps_of(g_k) + 0x3e8) ? (int)(d(q(comps_of(g_k) + 0x3e8) + 0x148) >> 8 & 0xff) : -1, lp[0], lp[1], lp[2]);
}

static int envi(const char *k, int def) {
    char b[32];
    DWORD n = GetEnvironmentVariableA(k, b, sizeof b);
    return n && n < sizeof b ? atoi(b) : def;
}

// TOTK_FLINCH_STEP=inject: the 3 Keese (nearest first) at w>6 s. Keese facts (romfs): MaxLife 1; its reaction table
// ExternalDamageReactionTable_Keese = ActionVerb None for every weapon / arrow / body hit, InterruptGust for Gust, so
// a sword hit's only reaction on a Keese is the death (InterruptDie).
//   A (w>9):  addDamage SmallWeapon (2) Moderate, damage TOTK_FLINCH_DMG (4), plain call    -> lethal hit
//   B (w>14): life/max raised to 40 at w>11, then addDamage Gust (17) Moderate damage 1, with the pre chain
//             (listener vt+0x38, main+0x1cd0d24, listener vt+0x48)                           -> InterruptGust, lives
//   C (w>19): control: plain set-life 0 message (no hit)                                       -> death without a hit
// Watch lines: every frame for 1.5 s after an action, on a verb / state / life change, else each 2 s.
static uint64_t g_t[3];
static uint32_t g_tid[3];
static int g_nt;
static void step_inject(uint64_t P, double ws) {
    static int phase, last_verb[3] = {-2, -2, -2}, last_life[3] = {-2, -2, -2}, gone[3];
    static uint32_t last_st[3];
    static double last_act = -100, last_watch[3] = {-100, -100, -100};
    if (phase == 0) {
        if (ws < 6.0) return;
        find_enemies(P);
        for (int i = 0; i < g_nen && g_nt < 3; i++) {
            char nm[64];
            name_of(g_en[i].pr, nm, sizeof nm);
            char want[64] = "";
            GetEnvironmentVariableA("TOTK_FLINCH_TARGET", want, sizeof want);  // part of the name; default any Enemy_
            if (want[0] && !strstr(nm, want)) continue;
            g_t[g_nt] = g_en[i].pr, g_tid[g_nt] = g_en[i].id;
            L("target %c = %s id 0x%x dist %.1f", 'A' + g_nt, nm, g_en[i].id, sqrtf(g_en[i].d2));
            g_nt++;
        }
        phase = 1;
        if (!g_nt) { L("no target"); phase = 99; }
        return;
    }
    if (phase >= 99) return;
    char why[32];
    if (phase == 1 && ws > 9.0 && g_nt > 0) {
        g_k = g_t[0], g_kid = g_tid[0];
        Hit h = {envi("TOTK_FLINCH_TYPE", 2), 2, envi("TOTK_FLINCH_DMG", 4), 0};
        watch("A pre-hit", P);
        do_hit(g_k, P, &h);
        watch("A post-hit", P);
        last_act = ws, phase = 2;
        return;
    }
    int big = envi("TOTK_FLINCH_BIG", 0);  // 1 = real enemies: B = SmallWeapon Strong, no life raise; C = life - 1
    if (phase == 2 && ws > 11.0) {
        if (!big && g_nt > 1 && alive_id(g_t[1], g_tid[1])) L("B set life 40/40 msg r=%d", msg_set_life(life_comp(g_t[1]), 40, 40));
        phase = 3;
        return;
    }
    if (phase == 3 && ws > 14.0) {
        phase = 4;
        if (g_nt > 1 && alive_id(g_t[1], g_tid[1])) {
            g_k = g_t[1], g_kid = g_tid[1];
            Hit h = {big ? 2 : 17, big ? 3 : 2, 1, 1};
            watch("B pre-hit", P);
            do_hit(g_k, P, &h);
            watch("B post-hit", P);
            last_act = ws;
        }
        return;
    }
    if (phase == 4 && ws > 19.0) {
        phase = 5;
        if (g_nt > 2 && alive_id(g_t[2], g_tid[2])) {
            g_k = g_t[2], g_kid = g_tid[2];
            watch("C pre-write", P);
            int32_t l = 1, m = 1;
            enemy_life(g_t[2], &l, &m);
            int nl = big && l > 1 ? l - 1 : 0;
            L("C set life %d msg r=%d", nl, msg_set_life(life_comp(g_t[2]), nl, m));
            last_act = ws;
        }
        return;
    }
    for (int i = 0; i < g_nt; i++) {
        if (gone[i]) continue;
        g_k = g_t[i], g_kid = g_tid[i];
        snprintf(why, sizeof why, "%c %s", 'A' + i, ws - last_act < 1.5 ? "after" : "tick");
        if (!alive_id(g_k, g_kid)) { L("%c gone at w=%.2f", 'A' + i, ws); gone[i] = 1; continue; }
        int32_t l = -1, m = -1;
        enemy_life(g_k, &l, &m);
        int v = verb_of(g_k);
        uint32_t st = d(g_k + 0x24);
        if (ws - last_act < 1.5 || v != last_verb[i] || l != last_life[i] || st != last_st[i] || ws - last_watch[i] > 2.0) {
            watch(why, P);
            last_watch[i] = ws;
        }
        last_verb[i] = v, last_life[i] = l, last_st[i] = st;
    }
}

#ifdef FLINCH_QUEUE
// TOTK_FLINCH_STEP=queue: the exe-side route (runtime/sora_hit_win.c): sora_totk_hit queues, the target's Life job
// delivers between its reset and its damage step. Targets = the nearest 3 (TOTK_FLINCH_TARGET filter).
//   w>9 A SmallWeapon Moderate, w>14 A SmallWeapon Strong, w>19 B SmallWeapon Moderate, w>24 A SmallWeapon Weak;
//   damage TOTK_FLINCH_DMG (2). Watch every frame for 1.5 s after each, else on a change / each 2 s.
static void step_queue(uint64_t P, double ws) {
    static int phase, last_verb[3] = {-2, -2, -2}, last_life[3] = {-2, -2, -2}, gone[3];
    static uint32_t last_st[3];
    static double last_act = -100, last_watch[3] = {-100, -100, -100};
    if (phase == 0) {
        if (ws < 6.0) return;
        find_enemies(P);
        char want[64] = "";
        GetEnvironmentVariableA("TOTK_FLINCH_TARGET", want, sizeof want);
        for (int i = 0; i < g_nen && g_nt < 3; i++) {
            char nm[64];
            name_of(g_en[i].pr, nm, sizeof nm);
            if (want[0] && !strstr(nm, want)) continue;
            g_t[g_nt] = g_en[i].pr, g_tid[g_nt] = g_en[i].id;
            L("target %c = %s id 0x%x dist %.1f", 'A' + g_nt, nm, g_en[i].id, sqrtf(g_en[i].d2));
            g_nt++;
        }
        phase = g_nt ? 1 : 99;
        return;
    }
    if (phase >= 99) return;
    static const double at[4] = {9, 14, 19, 24};
    static const int who[4] = {0, 0, 1, 0}, inten[4] = {2, 3, 2, 1};
    if (phase <= 4 && ws > at[phase - 1]) {
        int t = who[phase - 1];
        phase++;
        if (t >= g_nt || !alive_id(g_t[t], g_tid[t])) return;
        g_k = g_t[t], g_kid = g_tid[t];
        float kp[3], lp[3], dir[3], len = 0;
        memcpy(kp, (void *)(uintptr_t)(g_k + 0x2b4), 12);
        memcpy(lp, (void *)(uintptr_t)(P + 0x2b4), 12);
        for (int i = 0; i < 3; i++) dir[i] = kp[i] - lp[i], len += dir[i] * dir[i];
        len = sqrtf(len);
        for (int i = 0; i < 3; i++) dir[i] = len > 1e-4f ? dir[i] / len : 0;
        char why[16];
        snprintf(why, sizeof why, "%c pre-hit", 'A' + t);
        watch(why, P);
        int r = sora_totk_hit(g_k, g_kid, envi("TOTK_FLINCH_DMG", 2), envi("TOTK_FLINCH_TYPE", 2), inten[phase - 2], kp, dir);
        L("queued hit on %c: intensity %d r=%d (Life jobs seen so far %u)", 'A' + t, inten[phase - 2], r, sora_totk_hit_jobs());
        last_act = ws;
        return;
    }
    for (int i = 0; i < g_nt; i++) {
        if (gone[i]) continue;
        g_k = g_t[i], g_kid = g_tid[i];
        char why[32];
        snprintf(why, sizeof why, "%c %s", 'A' + i, ws - last_act < 1.5 ? "after" : "tick");
        if (!alive_id(g_k, g_kid)) { L("%c gone at w=%.2f", 'A' + i, ws); gone[i] = 1; continue; }
        int32_t l = -1, m = -1;
        enemy_life(g_k, &l, &m);
        int v = verb_of(g_k);
        uint32_t st = d(g_k + 0x24);
        if (ws - last_act < 1.5 || v != last_verb[i] || l != last_life[i] || st != last_st[i] || ws - last_watch[i] > 2.0) {
            watch(why, P);
            last_watch[i] = ws;
        }
        last_verb[i] = v, last_life[i] = l, last_st[i] = st;
    }
}
#endif

static unsigned g_calls;
__declspec(dllexport) void sora_mod_frame(void) {
    g_calls++;
    if (!bind_rt()) return;
    uint64_t state = 0, P = 0;
    sora_totk_player(&state, &P);
    if (!P) return;
    double ws = sora_totk_world_s();
    static int mode = -1;
    if (mode < 0) {
        char b[32] = "";
        GetEnvironmentVariableA("TOTK_FLINCH_STEP", b, sizeof b);
        mode = !strcmp(b, "inject") ? 1 : !strcmp(b, "queue") ? 2 : 0;
        L("step %s", mode == 2 ? "queue" : mode ? "inject" : "dump");
    }
    if (mode == 1) { step_inject(P, ws); return; }
#ifdef FLINCH_QUEUE
    if (mode == 2) { step_queue(P, ws); return; }
#endif
    static int done;
    if (!done && ws > 6.0) {
        done = 1;
        step_dump(P);
    }
}
__declspec(dllexport) void sora_mod_unload(void) { L("unloaded"); }
