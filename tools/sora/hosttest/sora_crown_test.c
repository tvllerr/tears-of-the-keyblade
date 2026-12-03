// Host test of runtime/sora_crown.h (s321 padfind): the predicate on made-up groups, then on Sora in BotW's real draw bakes
// (read only; argv[1] = the data folder, default D:/SoraBotW/data; a missing bake is skipped, not failed): exactly one crown
// group in every bake made from P_EX100's mesh, none in the others.
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "sora_crown.h"

static int fails, checks;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; printf("FAIL %s:%d ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

// the crown groups of one SKRG bake (-1 = no file / not a bake)
static int crowns(const char *path, int *ngroups) {
    FILE *f = fopen(path, "rb");
    if (!f) return -1;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    uint8_t *b = n > 32 ? malloc((size_t)n) : NULL;
    if (!b || fread(b, 1, (size_t)n, f) != (size_t)n || memcmp(b, "SKRG", 4)) { fclose(f), free(b); return -1; }
    fclose(f);
    const uint32_t *h = (const uint32_t *)b;
    uint32_t ng = h[3], nt = h[4];
    if (32 + 16 * (size_t)nt + 16 * (size_t)ng > (size_t)n) { free(b); return -1; }
    const uint32_t *tex = (const uint32_t *)(b + 32), *gr = (const uint32_t *)(b + 32 + 16 * (size_t)nt);
    int c = 0;
    for (uint32_t g = 0; g < ng; g++) {
        uint32_t t = gr[g * 4], attr = gr[g * 4 + 1];
        if (t < nt && sora_crown_group(attr, tex[t * 4], tex[t * 4 + 1])) c++;
    }
    *ngroups = (int)ng;
    free(b);
    return c;
}

int main(int argc, char **argv) {
    const char *data = argc > 1 ? argv[1] : "D:/SoraBotW/data";
    // the predicate
    CHECK(sora_crown_group(0x843, 128, 64), "P_EX100 group 3");
    CHECK(sora_crown_group(0x842, 128, 64), "skate bake (no alpha-phase bit)");
    CHECK(!sora_crown_group(0x843, 128, 128), "other texture size");
    CHECK(!sora_crown_group(0x843, 256, 64), "other texture size");
    CHECK(!sora_crown_group(0x3, 128, 64), "body alpha group");
    CHECK(!sora_crown_group(0x0, 128, 64), "body group");
    CHECK(!sora_crown_group(0x803, 128, 64), "bit 6 clear (Halloween / Christmas 0x803)");
    CHECK(!sora_crown_group(0x840, 128, 64), "alpha bit clear (Genie / Peter Pan 0x840)");
    CHECK(!sora_crown_group(0x943, 128, 64), "a weapon group");
    CHECK(!sora_crown_group(0x01000943, 128, 64), "weapon alt id + weapon bit");
    CHECK(!sora_crown_group(0x8c3, 128, 64), "Stitch 0x8c3");
    CHECK(SORA_CROWN_DEF == 0, "compiled default: not drawn (user s321, both mods)");
    // the bakes
    static const char *with[] = {"sora_model.bin", "forms/anti_model.bin", "forms/final_model.bin", "forms/limit_model.bin",
                                 "forms/master_model.bin", "forms/valor_model.bin", "forms/wisdom_model.bin",
                                 "outfits/gt_sora_model.bin", "forms/skate_sora_model.bin"};
    static const char *without[] = {"forms/roxas_model.bin", "forms/mickey_model.bin", "forms/genie_model.bin", "forms/peterpan_model.bin",
                                    "forms/stitch_model.bin", "forms/chicken_model.bin", "forms/tink_model.bin", "forms/skate_rox_model.bin",
                                    "outfits/rx_sora_model.bin", "outfits/ka_sora_model.bin", "outfits/nm_sora_model.bin",
                                    "outfits/nm_master_model.bin", "outfits/xm_sora_model.bin", "outfits/xm_anti_model.bin",
                                    "outfits/tr_sora_model.bin", "outfits/wi_sora_model.bin"};
    int read = 0;
    char p[512];
    for (size_t i = 0; i < sizeof with / sizeof *with; i++) {
        int ng = 0, c;
        snprintf(p, sizeof p, "%s/%s", data, with[i]);
        if ((c = crowns(p, &ng)) < 0) { printf("skip %s (not there)\n", p); continue; }
        read++;
        CHECK(c == 1, "%s: %d crown groups of %d (want 1)", p, c, ng);
    }
    for (size_t i = 0; i < sizeof without / sizeof *without; i++) {
        int ng = 0, c;
        snprintf(p, sizeof p, "%s/%s", data, without[i]);
        if ((c = crowns(p, &ng)) < 0) { printf("skip %s (not there)\n", p); continue; }
        read++;
        CHECK(c == 0, "%s: %d crown groups of %d (want 0)", p, c, ng);
    }
    printf("crown: %d checks, %d failed (%d bakes read)\n", checks, fails, read);
    return fails ? 1 : 0;
}
