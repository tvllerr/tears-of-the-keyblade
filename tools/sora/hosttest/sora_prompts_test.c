// Host test of runtime/sora_prompts.h (s320 prompts): when the KH2 / LoK layout's prompts apply and which folder each
// TOTK_PROMPTS pick loads. Built by tools/sora/hosttest/test_prompts.sh (which also runs kh2_prompts_test.py, the
// glyph tables against runtime/sora_layout.h).
#include <stdio.h>
#include <string.h>

#include "../../../runtime/sora_prompts.h"

static int g_fail, g_pass;
#define CHECK(c, ...) do { if (c) g_pass++; else { g_fail++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static int same(const char *a, const char *b) { return a && b ? !strcmp(a, b) : a == b; }

int main(void) {
    // the switch: the layout on and TOTK_SORA_PROMPTS not exactly "0"
    CHECK(sora_prompts_want(1, NULL) == 1, "layout on, unset: on");
    CHECK(sora_prompts_want(1, "") == 1, "empty: on");
    CHECK(sora_prompts_want(1, "1") == 1, "1: on");
    CHECK(sora_prompts_want(1, "0") == 0, "0: off");
    CHECK(sora_prompts_want(1, "01") == 1, "01 is not 0");
    CHECK(sora_prompts_want(0, NULL) == 0, "layout off: off");
    CHECK(sora_prompts_want(0, "1") == 0, "layout off wins over 1");
    // the folders (romfs-patches-<make_romfs_patches.py --prompts style>)
    CHECK(same(sora_prompts_folder(PROMPTS_NINTENDO), "romfs-patches-kh2"), "nintendo");
    CHECK(same(sora_prompts_folder(PROMPTS_XBOX), "romfs-patches-kh2-xbox"), "xbox");
    CHECK(same(sora_prompts_folder(PROMPTS_PLAYSTATION), "romfs-patches-kh2-playstation"), "playstation");
    CHECK(sora_prompts_folder(PROMPTS_PC) == NULL, "pc: the keys are not remapped, its own prompts");
    CHECK(sora_prompts_folder(-1) == NULL && sora_prompts_folder(99) == NULL, "unknown pick: none");
    // every folder is a distinct name the upstream prompts never use
    const char *up[] = {"romfs-patches", "romfs-patches-xbox", "romfs-patches-xbox-label", "romfs-patches-playstation",
                        "romfs-patches-playstation-xbox", "romfs-patches-pc"};
    for (int p = PROMPTS_NINTENDO; p <= PROMPTS_PLAYSTATION; p++)
        for (size_t i = 0; i < sizeof up / sizeof *up; i++)
            CHECK(!same(sora_prompts_folder(p), up[i]), "pick %d is upstream's %s", p, up[i]);
    printf("sora_prompts_test: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail != 0;
}
