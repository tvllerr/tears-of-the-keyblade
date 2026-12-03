// Host test of sora_totk_abilfx.h's pure part (s322 abilfx: the combo-ability elements, LoK sora_abilfx.h). Build + run:
// sh tools/sora/driver/abilfx_test.sh. With the real motion bake (argv[1], default D:/SoraBotW/data/sora_motion.bin; a
// missing file skips that part) it checks every ability slot's fired elements against LoK's s107 list.
#define AF_HOST_TEST
#include "sora_totk_abilfx.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { g_n++; if (!(c)) { g_fail++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static void put(uint8_t *t, uint16_t f, uint8_t id, int16_t p1) { memcpy(t, &f, 2), t[2] = id, t[3] = 0, memcpy(t + 4, &p1, 2), t[6] = t[7] = 0; }
// the elements fired over (from, to], as a list "el@f,..."
static void fire(const uint8_t *ft, int nft, float from, float to, char *out, size_t cap) {
    int k = -1, el, bone;
    float at;
    size_t n = 0;
    out[0] = 0;
    while (af_next(ft, nft, from, to, &k, &el, &bone, &at)) n += (size_t)snprintf(out + n, cap - n, "%s%d@%.0f", n ? "," : "", el, at);
}

int main(int argc, char **argv) {
    // the table: LoK's 25 rows, 30..56 without 42 / 43
    int bone;
    for (int el = 25; el < 60; el++) {
        bool in = el >= 30 && el <= 56 && el != 42 && el != 43;
        CHECK(af_el_bone(el, &bone) == in, "element %d %s", el, in ? "is an ability element" : "is not");
    }
    CHECK(af_el_bone(33, &bone) && bone == -2 && af_el_bone(44, &bone) && bone == -2, "33 / 44 at the Keyblade tip");
    CHECK(af_el_bone(41, &bone) && bone == 0x43 && af_el_bone(46, &bone) && bone == 0xaa && af_el_bone(55, &bone) && bone == 0x2f, "LoK's skeleton bones");
    CHECK(af_el_bone(51, &bone) && bone == -1 && af_el_bone(52, &bone) && bone == -1, "Magnet Burst's two at the feet");
    // Magnet Burst's slot 788 (synthetic copy of the bake's triggers): 14 / 16 / 31 ids never fire, 51 @10, 52 @60
    uint8_t ft[6 * 8];
    put(ft, 0, 14, 7), put(ft + 8, 50, 14, 6), put(ft + 16, 90, 16, 32), put(ft + 24, 64, 31, 8), put(ft + 32, 10, 1, 51), put(ft + 40, 60, 1, 52);
    char s[200];
    fire(ft, 6, -1, 0, s, sizeof s); CHECK(!*s, "frame 0: nothing (%s)", s);
    fire(ft, 6, 0, 9.9f, s, sizeof s); CHECK(!*s, "before @10: nothing (%s)", s);
    fire(ft, 6, 9.9f, 10, s, sizeof s); CHECK(!strcmp(s, "51@10"), "@10 = 51 (%s)", s);
    fire(ft, 6, 10, 10.5f, s, sizeof s); CHECK(!*s, "fired once: not again at the next update (%s)", s);
    fire(ft, 6, 10.5f, 90, s, sizeof s); CHECK(!strcmp(s, "52@60"), "to the end = 52 only (%s)", s);
    fire(ft, 6, -1, 90, s, sizeof s); CHECK(!strcmp(s, "51@10,52@60"), "a whole swing in one step (%s)", s);
    // an element trigger at frame 0 fires on a new swing's first update (from -1)
    put(ft, 0, 1, 44);
    fire(ft, 1, -1, 0, s, sizeof s); CHECK(!strcmp(s, "44@0"), "frame-0 trigger on the first update (%s)", s);
    fire(ft, 1, 0, 3, s, sizeof s); CHECK(!*s, "not again (%s)", s);
    CHECK(!af_next(NULL, 5, -1, 99, &(int){-1}, &(int){0}, &bone, &(float){0}), "no triggers = nothing");
    // the TEST AID list
    int l[AF_TEST_MAX];
    CHECK(af_test_parse("49,26", l, AF_TEST_MAX) == 2 && l[0] == 49 && l[1] == 26, "49,26");
    CHECK(af_test_parse(" 39, 40 ,0", l, AF_TEST_MAX) == 3 && l[1] == 40 && l[2] == 0, " 39, 40 ,0");
    CHECK(af_test_parse("", l, AF_TEST_MAX) == 0 && af_test_parse("x", l, AF_TEST_MAX) == 0 && af_test_parse("300,49", l, AF_TEST_MAX) == 1, "bad / out of range dropped");
    CHECK(af_test_parse("1,2,3", l, 2) == 2, "capped");

    // the real bake: each ability slot's elements over a whole swing = LoK's s107 list (sora_abilfx.h header)
    const char *path = argc > 1 ? argv[1] : "D:/SoraBotW/data/sora_motion.bin";
    FILE *f = fopen(path, "rb");
    if (!f) {
        printf("abilfx_test: no motion bake at %s: bake checks skipped\n", path);
    } else {
        fseek(f, 0, SEEK_END);
        long n = ftell(f);
        fseek(f, 0, SEEK_SET);
        uint8_t *b = malloc((size_t)n);
        CHECK(b && fread(b, 1, (size_t)n, f) == (size_t)n && !memcmp(b, "SKRM", 4), "bake read");
        fclose(f);
        static const struct { int slot; const char *want; } W[] = {
            {660, "30@28,31@24,32@30"}, {664, "44@0,45@0,46@0,47@0,48@34"}, {668, "33@2,34@28"},
            {676, "53@8,54@18,55@18,56@18"}, {680, "49@14,50@14"}, {684, "40@18,41@18"}, {688, "39@0"},
            {776, "35@18,36@32,37@48,38@80"}, {788, "51@10,52@60"},
            {604, ""}, {612, ""}, {620, ""}, {724, ""}, {728, ""}, {732, ""}, {692, ""}, {764, ""}, {768, ""}, {784, ""}};
        uint32_t cnt;
        memcpy(&cnt, b + 8, 4);
        for (size_t w = 0; w < sizeof W / sizeof *W; w++) {
            bool found = false;
            for (uint32_t i = 0; i < cnt; i++) {
                const uint8_t *d = b + 16 + i * 24;
                uint16_t slot, frames, nft;
                uint32_t off;
                memcpy(&slot, d, 2), memcpy(&frames, d + 2, 2), memcpy(&off, d + 16, 4), memcpy(&nft, d + 20, 2);
                if (slot != W[w].slot) continue;
                found = true;
                fire(b + off, nft, -1, frames, s, sizeof s);
                CHECK(!strcmp(s, W[w].want), "slot %d fires '%s' (LoK '%s')", slot, s, W[w].want);
            }
            CHECK(found, "slot %d in the bake", W[w].slot);
        }
        free(b);
    }
    printf("abilfx_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail != 0;
}
