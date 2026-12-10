// sora_bosssave.h: (s324 boss2) KH2 boss first kills: each boss's KH2 Get Bonus reward, given once, and the saved "already
// beaten" flags as one line of the slot sidecar sora_kh2.json (the dbgsave pattern: sora_dbgsave.h). Pure text in / text out +
// the reward table, no game state (host test: runtime/test/bosssave_cases.h, run by dbgsave_test.c). The glue: sora_levels.h
// (sidecar write / slot load / New Game / the hot reload env / ab_order) and sora_heartless.h hl_boss_reward (the kill).
//
// The line (after the dbgmenu line, only once a boss was beaten: with no flag the sidecar is byte for byte the old one):
//     "bossdone": "dthorn=1",
// Names, not positions: a boss added later still reads right, a name this DLL does not know is skipped (counted as bad).
// No quote inside the value, so the sidecar's other flat-key reads (sl_json_u32 "\"drive\"" ...) never match in it.
//
// KH2 FACTS (V = verified in the player's own KH2 data, KH2Extract; recon/s324/S324_HELPER_BOSS2.md sec 2):
//   Dark Thorn's fight = ard bb05 btl program 0x4F: Mission 0x16 "BB05_MS104B", Spawn "b_41" (b_41 holds objentry 0x162 =
//   B_BB110). The msn header byte 0x0D = the 00battle bons reward id: BB05_MS104B = 3 (BB11_MS102, Thresholder's (0x161 B_BB100)
//   mission = 2 = Upper Slash, BB05_MS104A, the Shadow Stalker's = 0: none). bons reward 3, Sora's row (00battle.bin@0x2aa00):
//   Max HP +5, item 273 Retaliating Slash (an Action ability). GUESS: the header byte's meaning (no exe read; the 3 boss missions
//   above are the proof).
//   (s324 seph1) Sephiroth's fight (V, KH2Extract msn HB01_MS601): header byte 0x0D = bons 35; bons reward 35, Sora's row: Drive
//   gauge +1, no item (the Drive up goes into sora_drive.h dg_max through bss_drive_ups; GUESS: it counts like the Drive Form
//   levels' ups, under KH2's cap 9, and only with dggrow on).
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    const char *name;    // the sidecar name (bit k of the done mask = row k)
    const char *kh2;     // KH2's name (logs)
    uint8_t bons;        // the 00battle bons reward id of its fight (V)
    uint8_t hp, mp, drive;  // Sora's bons row: Max HP / Max MP / Drive gauge ups (V)
    uint16_t item1, item2;  // its items (0 = none): an ability id (sora_abil.h) here (V)
} BssReward;
#define BSS_N 3  // (s324 lw1: 2 -> 3)
#ifdef SORA_HL_HOST_TABLES  // (s324 dttears: Tears fills hp / mp / drive / items from its bake of the player's 00battle bons, KH2FREE;
                            //  Sephiroth is not in Tears: its row stays 0; s324 lw1: nor Lingering Will)
static BssReward BSS_REW[BSS_N] = {
    {"dthorn", "Dark Thorn", 3, 0, 0, 0, 0, 0},
    {"seph", "Sephiroth", 35, 0, 0, 0, 0, 0},
    {"lw", "Lingering Will", 70, 0, 0, 0, 0, 0},
};
#else
static const BssReward BSS_REW[BSS_N] = {
    {"dthorn", "Dark Thorn", 3, 5, 0, 0, 273, 0},  // V: bons 3 = Max HP +5, Retaliating Slash
    {"seph", "Sephiroth", 35, 0, 0, 1, 0, 0},      // (s324 seph1) V: bons 35 = Drive gauge +1
    {"lw", "Lingering Will", 70, 0, 0, 1, 0, 0},   // (s324 lw1) V: DC07_FM_NAZO byte 0x0D = bons 70; Sora's row (00battle@0x2b470) = Drive gauge +1
};
#endif
#define BSS_DTHORN 0  // row of Dark Thorn
#define BSS_SEPH 1    // (s324 seph1) row of Sephiroth
#define BSS_LW 2      // (s324 lw1) row of Lingering Will

static inline uint32_t bss_bit(int row) { return row >= 0 && row < BSS_N ? 1u << row : 0; }
static inline uint32_t bss_known(void) { return BSS_N >= 32 ? 0xffffffffu : (1u << BSS_N) - 1; }

// the line into o ("  \"bossdone\": \"dthorn=1\",\n"). done == 0 -> "" and 0 (no line: the old sidecar). -> its length; 0 when it
// does not fit (o is "" then: never half a line). Only the known rows are written.
static int bss_write(char *o, size_t cap, uint32_t done) {
    if (!o || !cap) return 0;
    o[0] = 0;
    done &= bss_known();
    if (!done) return 0;
    size_t n = 0;
    int k = snprintf(o, cap, "  \"bossdone\": \"");
    if (k < 0 || (size_t)k >= cap) { o[0] = 0; return 0; }
    n = (size_t)k;
    bool first = true;
    for (int r = 0; r < BSS_N; r++) {
        if (!(done & bss_bit(r))) continue;
        k = snprintf(o + n, cap - n, "%s%s=1", first ? "" : ",", BSS_REW[r].name);
        if (k < 0 || (size_t)k >= cap - n) { o[0] = 0; return 0; }
        n += (size_t)k, first = false;
    }
    k = snprintf(o + n, cap - n, "\",\n");
    if (k < 0 || (size_t)k >= cap - n) { o[0] = 0; return 0; }
    return (int)(n + (size_t)k);
}

// the line out of the sidecar text b. -> -1 = no "bossdone" key (no boss beaten, or an older sidecar), -2 = the key is there but
// its value is not a closed "..." string on that line (nothing of it is used), else the number of names read. *done = the rows set
// (value 0 = not set: "dthorn=0" reads as not beaten). *bad = items not understood (an unknown name, no number).
static int bss_parse(const char *b, uint32_t *done, int *bad) {
    *done = 0, *bad = 0;
    const char *p = b ? strstr(b, "\"bossdone\"") : NULL;
    if (!p) return -1;
    p += 10;
    while (*p == ' ' || *p == '\t') p++;
    if (*p++ != ':') return -2;
    while (*p == ' ' || *p == '\t') p++;
    if (*p++ != '"') return -2;
    const char *end = p;
    while (*end && *end != '"' && *end != '\n' && *end != '\r') end++;
    if (*end != '"') return -2;
    int got = 0;
    while (p < end) {
        const char *item = p, *eq = NULL;
        while (p < end && *p != ',') { if (*p == '=' && !eq) eq = p; p++; }
        int r = -1;
        if (eq)
            for (int i = 0; i < BSS_N && r < 0; i++)
                if ((size_t)(eq - item) == strlen(BSS_REW[i].name) && !strncmp(item, BSS_REW[i].name, (size_t)(eq - item))) r = i;
        char *e = NULL;
        long x = eq ? strtol(eq + 1, &e, 10) : 0;
        if (r < 0 || e == eq + 1 || e != p) (*bad)++;
        else {
            got++;
            if (x) *done |= bss_bit(r);
            else *done &= ~bss_bit(r);
        }
        if (p < end) p++;
    }
    return got;
}

// the hot reload env value ("v1 done=<mask>") and back. -> false = not ours / broken (done untouched)
static int bss_env_write(char *o, size_t cap, uint32_t done) { return snprintf(o, cap, "v1 done=%u", (unsigned)(done & bss_known())); }
static bool bss_env_read(const char *s, uint32_t *done) {
    unsigned v = 0;
    if (!s || sscanf(s, "v1 done=%u", &v) != 1) return false;
    *done = v & bss_known();
    return true;
}

// (s324 seph1) the Drive gauge ups of the beaten bosses' rewards (sora_drive.h dg_max)
static inline int bss_drive_ups(uint32_t done) {
    int n = 0;
    for (int r = 0; r < BSS_N; r++)
        if (done & bss_bit(r)) n += BSS_REW[r].drive;
    return n;
}

// the abilities the beaten bosses' rewards teach (ids, KH2 learn order = the table's), for ab_order: -> how many (<= max)
static int bss_abilities(uint32_t done, uint16_t *out, int max) {
    int n = 0;
    for (int r = 0; r < BSS_N; r++) {
        if (!(done & bss_bit(r))) continue;
        if (BSS_REW[r].item1 && n < max) out[n++] = BSS_REW[r].item1;
        if (BSS_REW[r].item2 && n < max) out[n++] = BSS_REW[r].item2;
    }
    return n;
}
