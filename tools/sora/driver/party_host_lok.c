// party_host_test's second unit: Legend of Kairi's sora_party.h core AS BOTW BUILDS IT (no SORA_PARTY_HOST_TABLES: its compiled
// KH2 numbers), so the test can compare Tears' bake-filled tables with them field by field. Build: party_host_test.sh.
#include <stdarg.h>
#include <stdint.h>
#define SORA_PARTY_CORE_ONLY
static void lok_nolog(const char *f, ...) { (void)f; }
#define PARTY_LOG lok_nolog
#pragma clang diagnostic ignored "-Wunused-function"
#pragma clang diagnostic ignored "-Wmissing-field-initializers"
#pragma clang diagnostic ignored "-Wsign-compare"
#include "sora_party.h"

static const PartyDef *lok_def_of(int c) {
    static const PartyDef *const D[PCH_N] = {&PARTY[0], &PARTY[1], &PARTY_RIKU, &PARTY_AURON, &PARTY_MULAN, &PARTY_ALADDIN, &PARTY_SPARROW, &PARTY_CLOUD};
    return c >= 0 && c < PCH_N ? D[c] : NULL;
}
// walk, run, turn, mp_max, mp_charge, wstr, wmag of character c (sora_pchar.h order)
void lok_def_vals(int c, float out[7]) {
    const PartyDef *d = lok_def_of(c);
    out[0] = d->walk, out[1] = d->run, out[2] = d->turn, out[3] = d->mp_max, out[4] = d->mp_charge, out[5] = d->wstr, out[6] = d->wmag;
}
// level L (1..99) of character c's curve (LoK PCHAR_LV): exp, str, mag
void lok_lv(int c, int L, unsigned out[3]) {
    const PLv *t = PCHAR_LV[c];
    out[0] = t[L - 1].exp, out[1] = t[L - 1].str, out[2] = t[L - 1].mag;
}
void lok_kd(float out[6]) { out[0] = KD_UP, out[1] = KD_SPEED, out[2] = KD_BRAKE_XZ, out[3] = KD_MIN_XZ, out[4] = KD_BRAKE_UP, out[5] = KD_FALL_MAX; }

// (s321 partysfx) LoK's compiled party sound tables (party_host_test.sh cuts them out of the same sora_party.h's GLUE)
#include "lok_psfx_tables.inc"
int lok_psfx_sets(void) { return (int)(sizeof PSFX_SETS / sizeof PSFX_SETS[0]); }
// set row k: member (sora_pchar.h id), vtbl, priority, n, name_w; its set name
const char *lok_psfx_set(int k, int out[5]) {
    const PSfxSet *s = &PSFX_SETS[k];
    out[0] = s->member, out[1] = s->vtbl, out[2] = s->pri, out[3] = s->n, out[4] = s->name_w;
    return s->base;
}
int lok_psfx_weapons(void) { return (int)(sizeof PSFX_WEAPON / sizeof PSFX_WEAPON[0]); }
const char *lok_psfx_weapon(int k, int out[3]) {
    const PSfxW *w = &PSFX_WEAPON[k];
    out[0] = w->member, out[1] = w->slot, out[2] = w->frame;
    return w->name;
}
