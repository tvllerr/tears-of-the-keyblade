// Host test of tools/sora/driver/sora_totk_hitreact.h's pure part + sora_totk_airhold.h's s322 f54 rules (Legend of
// Kairi's reaction size per hit: sw-a41 runtime/sora.c blade_hits_one / spell_hit, sora_airhold.h ah_hit_f54 / ah_f54 /
// ah_thunder_dmg), no game. Build + run: sh tools/sora/driver/hitreact_test.sh
#include <stdint.h>
#include <stdio.h>
#include "sora_params.h"   // (Sora in BotW runtime/: KH_G, KH_FALL_MAX, as the driver build)
#define PI 3.14159265358979f
#define SORA_AH_HOST
#define SORA_HR_HOST
#include <stdarg.h>
static void LOG(const char *f, ...) { va_list a; va_start(a, f); vprintf(f, a); va_end(a); putchar('\n'); }
static const char *sora_totk_cfg(const char *k) { (void)k; return NULL; }
#include "sora_totk_kh2data.h"
#include "sora_totk_params.h"
#include "sora_totk_airhold.h"
#include "sora_totk_hitreact.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { g_n++; if (!(c)) { g_fail++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

int main(void) {
    // ---- sizes (S55_HELPER_AIRHOLD.md) and the TotK rows (romfs ExternalDamageReactionTable, report)
    CHECK(hr_class(7) == HRC_SHOCK && hr_class(0xf) == HRC_SMALL && hr_class(0) == HRC_SMALL, "Shock / small");
    CHECK(hr_class(0x11) == HRC_MIDDLE && hr_class(0x14) == HRC_LARGE && hr_class(0x17) == HRC_LARGE && hr_class(10) == HRC_LARGE, "middle / large");
    CHECK(hr_class(0x16) == HRC_HUGE && hr_class(0x1b) == HRC_HUGE, "huge");
    CHECK(g_hr_type[HRC_SHOCK] == 3 && g_hr_int[HRC_SHOCK] == 1, "Shock = LargeWeapon Weak (InterruptMediumHit, interrupts attacks)");
    CHECK(g_hr_type[HRC_SMALL] == 2 && g_hr_int[HRC_SMALL] == 1, "small = SmallWeapon Weak (Tears before)");
    CHECK(g_hr_type[HRC_LARGE] == 2 && g_hr_int[HRC_LARGE] == 3, "large = SmallWeapon Strong (Tears' finisher before)");
    // ---- the base rule (LoK blade_hits_one: normal 0xf; finisher 0x14 small / 0x11 big) and the tag
    CHECK(hr_base_f54(0, true) == 0xf && hr_base_f54(0, false) == 0xf, "normal hit 0xf");
    CHECK(hr_base_f54(1, true) == 0x14 && hr_base_f54(2, false) == 0x11, "finisher: 0x14 small, 0x11 big");
    CHECK(hr_f54_of(HR_TAG | 7, false) == 7 && hr_f54_of(HR_TAG | 0x11 | HR_TYPE(12), true) == 0x11, "tag carries the f54");
    CHECK(HR_TYPE_OF(HR_TAG | 7 | HR_TYPE(11)) == 11 && HR_TYPE_OF(HR_TAG | 7) == 0, "magicelem type bits");
    CHECK(hr_f54_of(1, true) == 0x14 && hr_f54_of(0, true) == 0xf, "untagged kind = base rule");
    int t = -1, i = -1;
    CHECK(hr_parse_row("3:2", &t, &i) && t == 3 && i == 2, "row parse");
    CHECK(!hr_parse_row("x", &t, &i) && !hr_parse_row("3:9", &t, &i) && t == 3 && i == 2, "bad row left alone");
    // ---- LoK ah_hit_f54 (defaults: ahcchit 2, ahccheld 7, ahgf54 7, gfl 1, hop 1, blow 1)
    // args: base f54, class, air, held_cc, small, cc
    CHECK(ah_f54_rule(0xf, 3, false, false, true, true) == 7, "small grounded combo hit: Shock (s66)");
    CHECK(ah_f54_rule(0x14, 4, false, false, true, true) == 7, "small grounded finisher blow: Shock + lift (s60b ahcchit 2)");
    CHECK(ah_f54_rule(0x14, 3, false, false, true, true) == 7, "small grounded finisher with a class-3 row: Shock");
    CHECK(ah_f54_rule(0xf, 3, true, true, true, true) == 7, "small held on the lift: Shock (ahccheld)");
    CHECK(ah_f54_rule(0xf, 1, true, false, true, true) == 0x14, "small airborne off the lift, class 1: BlownOff (LoK ah_f54 ahheld)");
    CHECK(ah_f54_rule(0xf, 3, false, false, false, true) == 0xf, "big normal hit: small flinch (BotW's own resistance)");
    CHECK(ah_f54_rule(0x11, 4, false, false, false, true) == 0x11, "big finisher: middle, no blow");
    CHECK(ah_f54_rule(0xf, 3, false, false, true, false) == 0xf, "no lift: the base");
    CHECK(ah_f54_rule(0x14, 4, false, false, true, false) == 0x14, "no lift finisher: BlownOff");
    CHECK(ah_f54_rule(0xf, 1, false, false, true, true) == 0xf, "class 1 grounded: the base");
    g_ah_cchit = 1;
    CHECK(ah_f54_rule(0x14, 4, false, false, true, true) == 0x14, "ahcchit 1: grounded blow keeps BlownOff");
    g_ah_cchit = 2, g_ah_gf54 = 0;
    CHECK(ah_f54_rule(0xf, 3, false, false, true, true) == 0xf, "ahgf54 0: BotW's small flinch kept");
    g_ah_gf54 = 7;
    // ---- LoK spell_hit (base by spell, ah_thunder_dmg, ah_f54)
    CHECK(ah_spell_f54_rule(0, 0, false, false, true, true) == 0xf && ah_spell_f54_rule(0, 1, false, false, true, true) == 0x14, "Fire tick / last");
    CHECK(ah_spell_f54_rule(1, 0, false, false, true, true) == 0x11, "Blizzard 0x11");
    CHECK(ah_spell_f54_rule(2, 1, false, false, true, true) == 7, "Thunder small + lift: Shock (ahlf54)");
    CHECK(ah_spell_f54_rule(2, 1, false, false, false, true) == 0x11, "Thunder big: 0x11");
    CHECK(ah_spell_f54_rule(2, 1, false, false, true, false) == 0x14, "Thunder small, no lift: 0x14");
    CHECK(ah_spell_f54_rule(0, 0, true, true, true, true) == 7 && ah_spell_f54_rule(1, 0, true, false, true, true) == 0x14,
          "held: Shock on the lift, else BlownOff");
    // ---- end to end: the TotK row a LoK hit becomes
    int c = hr_class(hr_f54_of(HR_TAG | ah_f54_rule(hr_base_f54(0, true), 3, false, false, true, true), true));
    CHECK(g_hr_type[c] == 3 && g_hr_int[c] == 1, "Bokoblin combo hit -> LargeWeapon Weak");
    c = hr_class(hr_f54_of(HR_TAG | ah_f54_rule(hr_base_f54(1, false), 4, false, false, false, true), false));
    CHECK(g_hr_type[c] == 3 && g_hr_int[c] == 2, "Moblin finisher -> LargeWeapon Moderate");
    c = hr_class(hr_f54_of(HR_TAG | ah_f54_rule(hr_base_f54(0, false), 3, false, false, false, true), false));
    CHECK(g_hr_type[c] == 2 && g_hr_int[c] == 1, "Moblin combo hit -> SmallWeapon Weak (shrugged off)");
    // ---- finisher blows (user s322: default 0 = LoK's Shock; HR_FINBLOW 1 = knock down)
    CHECK(g_hr_finblow == 0, "default HR_FINBLOW 0 (LoK exact, user s322)");
    g_hr_finblow = 1;
    CHECK(hr_finblow(7, 1, 4, false, true) == 0x14, "small grounded finisher blow -> large (InterruptSmash)");
    CHECK(hr_finblow(7, 0, 4, false, true) == 7 && hr_finblow(7, 1, 3, false, true) == 7, "combo hit / class-3 finisher row: Shock kept");
    CHECK(hr_finblow(7, 1, 4, true, true) == 7 && hr_finblow(0x11, 1, 4, false, false) == 0x11, "in the air / big: unchanged");
    g_hr_finblow = 0;
    CHECK(hr_finblow(7, 1, 4, false, true) == 7, "HR_FINBLOW 0: LoK's Shock");
    g_hr_finblow = 1;
    printf("hitreact_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail != 0;
}
