// Host test of runtime/sora_logo.h (s324 logo): the TOTK_SORA_LOGO switch and the texture patch on a made-up layout archive
// (a SARC with timg/__Combined.bntx, BNTX with two BRTI textures). Built by tools/sora/hosttest/test_logo.sh, twice: with the
// compiled default (ON since the live check) and with -DSORA_LOGO_DEFAULT=0. Optional: a real unpacked layout archive as
// argv[1] (TotK's Title or Common, dev only) must have the texture (patch result 1).
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../../../runtime/sora_logo.h"

static int g_fail, g_pass;
#define CHECK(c, ...) do { if (c) g_pass++; else { g_fail++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static void put16(uint8_t *p, unsigned v) { p[0] = (uint8_t)v, p[1] = (uint8_t)(v >> 8); }
static void put32(uint8_t *p, uint32_t v) { put16(p, v & 0xFFFF), put16(p + 2, v >> 16); }
static void put64(uint8_t *p, uint64_t v) { put32(p, (uint32_t)v), put32(p + 4, (uint32_t)(v >> 32)); }

// BNTX: header, the BRTI pointer table at 0x40, BRTIs at 0x100 / 0x200, names at 0x300 / 0x340, mip tables at 0x380 /
// 0x388, image data from 0x400 (logo) and after it (other).
static size_t make_bntx(uint8_t *b, const char *name, uint32_t w, uint32_t h, uint32_t fmt, uint32_t size) {
    memset(b, 0, 0x400 + 2 * SORA_LOGO_SIZE);
    memcpy(b, "BNTX", 4);
    memcpy(b + 0x20, "NX  ", 4);
    put32(b + 0x24, 2);
    put64(b + 0x28, 0x40);
    const char *names[2] = {"Other_00^s", name};
    for (int i = 0; i < 2; i++) {
        uint8_t *t = b + 0x100 + 0x100 * i;
        put64(b + 0x40 + 8 * i, 0x100 + 0x100 * (uint64_t)i);
        memcpy(t, "BRTI", 4);
        put32(t + 0x1C, i ? fmt : 0x1D01);
        put32(t + 0x24, i ? w : 64), put32(t + 0x28, i ? h : 64), put32(t + 0x50, i ? size : 4096);
        put64(t + 0x60, 0x300 + 0x40 * (uint64_t)i);
        put16(b + 0x300 + 0x40 * i, (unsigned)strlen(names[i]));
        memcpy(b + 0x302 + 0x40 * i, names[i], strlen(names[i]));
        put64(t + 0x70, 0x380 + 8 * (uint64_t)i);
        put64(b + 0x380 + 8 * i, i ? 0x400 : 0x400 + SORA_LOGO_SIZE);
    }
    for (uint32_t k = 0; k < 2 * SORA_LOGO_SIZE; k++) b[0x400 + k] = (uint8_t)(k * 7 + 3);
    return 0x400 + 2 * SORA_LOGO_SIZE;
}

// SARC with two members: blyt/Title_00.bflyt (16 bytes) and timg/__Combined.bntx (the BNTX), data from 0x100.
static size_t make_sarc(uint8_t *a, const uint8_t *bntx, size_t bn, const char *member) {
    memset(a, 0, 0x100);
    memcpy(a, "SARC", 4);
    put16(a + 4, 0x14), put16(a + 6, 0xFEFF), put32(a + 0xC, 0x100);
    memcpy(a + 0x14, "SFAT", 4);
    put16(a + 0x18, 0xC), put16(a + 0x1A, 2);
    const char *names[2] = {"blyt/Title_00.bflyt", member};
    size_t starts[2] = {0, 16}, ends[2] = {16, 16 + bn};
    uint8_t *nodes = a + 0x20, *sfnt = nodes + 32, *nm = sfnt + 8;
    memcpy(sfnt, "SFNT", 4);
    put16(sfnt + 4, 8);
    size_t no = 0;
    for (int i = 0; i < 2; i++) {
        put32(nodes + 16 * i + 4, 0x01000000u | (uint32_t)(no / 4));
        put32(nodes + 16 * i + 8, (uint32_t)starts[i]), put32(nodes + 16 * i + 12, (uint32_t)ends[i]);
        strcpy((char *)nm + no, names[i]);
        no += (strlen(names[i]) + 4) & ~(size_t)3;
    }
    memset(a + 0x100, 0xEE, 16);
    memcpy(a + 0x110, bntx, bn);
    put32(a + 8, (uint32_t)(0x110 + bn));
    return 0x110 + bn;
}

static void real_file(const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) { CHECK(0, "cannot open %s", path); return; }
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    uint8_t *a = malloc((size_t)n), *tex = calloc(1, SORA_LOGO_SIZE);
    CHECK(a && tex && fread(a, 1, (size_t)n, f) == (size_t)n, "read %s", path);
    fclose(f);
    size_t s, e;
    CHECK(sora_logo_sarc_find(a, (size_t)n, "timg/__Combined.bntx", &s, &e), "%s: timg/__Combined.bntx", path);
    long long off = sora_logo_bntx_find(a + s, e - s, SORA_LOGO_TEX, SORA_LOGO_W, SORA_LOGO_H, SORA_LOGO_FMT, SORA_LOGO_SIZE);
    printf("%s: %ld bytes, BNTX at %zu..%zu, %s data at BNTX+%lld\n", path, n, s, e, SORA_LOGO_TEX, off);
    CHECK(off > 0 && sora_logo_patch(a, (size_t)n, tex) == 1, "%s: the logo texture as expected", path);
    CHECK(!memcmp(a + s + off, tex, SORA_LOGO_SIZE), "%s: patched", path);
    free(a), free(tex);
}

int main(int argc, char **argv) {
    CHECK(sora_logo_want(NULL) == SORA_LOGO_DEFAULT, "unset: the compiled default");
    CHECK(sora_logo_want("") == SORA_LOGO_DEFAULT, "empty: the compiled default");
    CHECK(sora_logo_want("1") == 1, "1: on");
    CHECK(sora_logo_want("0") == 0, "0: off");
    CHECK(sora_logo_want("01") == 1, "01 is not 0");
    CHECK(sora_logo_want("yes") == 1, "any other value: on");
    CHECK(!strncmp(SORA_LOGO_FILE, "sora-data/", 10), "under sora-data (the uninstall removes it)");

    size_t cap = 0x400 + 2 * SORA_LOGO_SIZE;
    uint8_t *bntx = malloc(cap), *arc = malloc(cap + 0x200), *ref = malloc(cap + 0x200), *tex = malloc(SORA_LOGO_SIZE);
    for (uint32_t k = 0; k < SORA_LOGO_SIZE; k++) tex[k] = (uint8_t)(k ^ 0x5A);
    // the texture as TotK 1.4.3 has it: patched, every other byte the same
    size_t bn = make_bntx(bntx, SORA_LOGO_TEX, SORA_LOGO_W, SORA_LOGO_H, SORA_LOGO_FMT, SORA_LOGO_SIZE);
    size_t an = make_sarc(arc, bntx, bn, "timg/__Combined.bntx");
    memcpy(ref, arc, an);
    size_t s, e;
    CHECK(sora_logo_sarc_find(arc, an, "timg/__Combined.bntx", &s, &e) && s == 0x110 && e == an, "SARC member");
    CHECK(sora_logo_bntx_find(arc + s, e - s, SORA_LOGO_TEX, SORA_LOGO_W, SORA_LOGO_H, SORA_LOGO_FMT, SORA_LOGO_SIZE) == 0x400,
          "BNTX texture data");
    CHECK(sora_logo_patch(arc, an, tex) == 1, "patched");
    CHECK(!memcmp(arc + 0x110 + 0x400, tex, SORA_LOGO_SIZE), "the logo's bytes");
    CHECK(!memcmp(arc, ref, 0x110 + 0x400) && !memcmp(arc + 0x510 + SORA_LOGO_SIZE, ref + 0x510 + SORA_LOGO_SIZE, SORA_LOGO_SIZE),
          "nothing else changed (the other texture, the layout, the headers)");
    // another size / format / byte count: left alone
    const uint32_t bad[3][4] = {{SORA_LOGO_W + 4, SORA_LOGO_H, SORA_LOGO_FMT, SORA_LOGO_SIZE},
                                {SORA_LOGO_W, SORA_LOGO_H, 0x1A01, SORA_LOGO_SIZE},
                                {SORA_LOGO_W, SORA_LOGO_H, SORA_LOGO_FMT, SORA_LOGO_SIZE - 512}};
    for (int i = 0; i < 3; i++) {
        bn = make_bntx(bntx, SORA_LOGO_TEX, bad[i][0], bad[i][1], bad[i][2], bad[i][3]);
        an = make_sarc(arc, bntx, bn, "timg/__Combined.bntx");
        memcpy(ref, arc, an);
        CHECK(sora_logo_patch(arc, an, tex) == -1 && !memcmp(arc, ref, an), "not as expected (%d): untouched", i);
    }
    // no such texture / no BNTX / not a SARC / cut short: nothing
    bn = make_bntx(bntx, "Logo_EN_S_00^s", SORA_LOGO_W, SORA_LOGO_H, SORA_LOGO_FMT, SORA_LOGO_SIZE);
    an = make_sarc(arc, bntx, bn, "timg/__Combined.bntx");
    CHECK(sora_logo_patch(arc, an, tex) == 0, "another texture name");
    bn = make_bntx(bntx, SORA_LOGO_TEX, SORA_LOGO_W, SORA_LOGO_H, SORA_LOGO_FMT, SORA_LOGO_SIZE);
    an = make_sarc(arc, bntx, bn, "timg/Other.bntx");
    CHECK(sora_logo_patch(arc, an, tex) == 0, "no timg/__Combined.bntx");
    an = make_sarc(arc, bntx, bn, "timg/__Combined.bntx");
    for (size_t cut = 0; cut < an; cut += cut < 0x600 ? 1 : 4099)
        CHECK(sora_logo_patch(arc, cut, tex) <= 0, "cut at %zu: never patched past the end", cut);
    arc[0] = 'Y';
    CHECK(sora_logo_patch(arc, an, tex) == 0, "not a SARC");
    free(bntx), free(arc), free(ref), free(tex);

    for (int i = 1; i < argc; i++) real_file(argv[i]);
    printf("sora_logo_test (default %d): %d passed, %d failed\n", SORA_LOGO_DEFAULT, g_pass, g_fail);
    return g_fail != 0;
}
