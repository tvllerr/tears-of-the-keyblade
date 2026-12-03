// Sora in TotK (Tears of the Keyblade), s322 nofall: Sora takes NO fall damage, as Legend of Kairi (sw-a41 linkpos.c
// :2786-2804 fall_gather_hook + the addDamage override: "KH2 has no fall damage, so in Sora mode it returns 0"; LoK's
// switch SAVAGEWIND_LINK_FALL_DAMAGE=1 keeps BotW's). User s322: "no fall damage for Sora, like LoK".
// How: the exe's drop at Link's Life update (runtime/sora_hit_win.c nofall_drop + runtime/sora_nofall_core.h nf_decide):
// TotK's fall damage is a non-attack damage record of its own type (bit NOFALL_MASK in lc+0x122c, its damage in
// lc+0x1230; MEASURED s322, see S322_HELPER_NOFALL.md); every world update this arms that type mask, and the exe throws
// the pending fall hit away with the game's own damage reset (the s320 guard's VERIFIED path). Only fall damage: an enemy
// hit, fire, cold, ... in the same update are TotK's (LoK drops only the fall). Sora mode = the whole session, as LoK.
// Key TOTK_SORA_NOFALL (default NOFALL_DEFAULT; 0 = TotK's fall damage exactly as before: the mask is never armed, the
// exe's hook returns at once). TOTK_SORA_NOFALL_MASK=<hex> (TEST AID: the type bits armed instead of NOFALL_MASK).
// With this live, the s321 kh2glide touch-down drop (sora_totk_kh2glide.h kh2g_nofall: ANY hit near the glide's
// touch-down, through the guard's drop) steps aside: g_nofall_live.
#pragma once

#ifndef NOFALL_DEFAULT
#define NOFALL_DEFAULT 1   // (LoK's: Sora takes no fall damage; s322 nofall live PASS, S322_HELPER_NOFALL.md)
#endif
// TotK's fall damage = a damage record of type 4 (bit 0x10 in lc+0x122c). MEASURED s322 run n1 (tk_dl_rito, a 41 m
// walk-off fall, no glide, the mask armed with an unused bit): "[sora-nofall] kept: Link pending 0 (+18) types 0x10 ...
// verb 0x21" in the update before verb 33 Fall -> 175 InterruptFallDamage, life 16 -> 0. GUESS: no other damage uses
// record type 4 (fire / cold / lava were not tried); any that does would be dropped too.
#define NOFALL_MASK 0x10u

typedef void (*nf_set_fn)(uint32_t mask);
typedef unsigned (*nf_count_fn)(int32_t *last_damage);
static int g_nofall = NOFALL_DEFAULT;
static bool g_nofall_live;   // the key on and the exe has the drop (kh2glide's touch-down drop then steps aside)
static struct {
    nf_set_fn set;
    nf_count_fn count;
    uint32_t mask;
    unsigned seen;
} NF;

static void nofall_init(void) {
    const char *e;
    if ((e = sora_totk_cfg("TOTK_SORA_NOFALL")) && *e) g_nofall = *e != '0';
    NF.mask = NOFALL_MASK;
    if ((e = sora_totk_cfg("TOTK_SORA_NOFALL_MASK")) && *e) NF.mask = (uint32_t)strtoul(e, NULL, 16);
    HMODULE exe = GetModuleHandleA(NULL);
    NF.set = (nf_set_fn)(void *)GetProcAddress(exe, "sora_totk_nofall_set");
    NF.count = (nf_count_fn)(void *)GetProcAddress(exe, "sora_totk_nofall_count");
    if (NF.count) NF.seen = NF.count(NULL);
    g_nofall_live = g_nofall && NF.set && NF.mask;
    if (!g_nofall) LOG("[sora] nofall off (TOTK_SORA_NOFALL=0): TotK's fall damage");
    else if (!NF.set) LOG("[sora] nofall: NO sora_totk_nofall_set in this exe: TotK's fall damage (an older totk.exe)");
    else LOG("[sora] nofall ON (LoK's: Sora takes no fall damage): the exe drops Link's fall hits (type mask 0x%x%s)", NF.mask,
             NF.mask != NOFALL_MASK ? ", TEST AID TOTK_SORA_NOFALL_MASK" : "");
}
// every world update (sora_totk.c, after the verb read): arm the drop, report the drops the exe made
static void nofall_tick(int v, double t) {
    if (!g_nofall || !NF.set) return;
    NF.set(NF.mask);
    if (!NF.count) return;
    int32_t last = 0;
    unsigned n = NF.count(&last);
    if (n != NF.seen) NF.seen = n, LOG("[sora] nofall: TotK's fall damage (%d) dropped, Link's life kept (verb %d %s) at world %.2f s (#%u)", last, v, verb_name(v), t, n);
}
// (a load / the title: nothing to arm; the exe's mask lapses by itself after 3 updates)
