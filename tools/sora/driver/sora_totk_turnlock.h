// Sora in TotK (Tears of the Keyblade), s322 lokgaps item 2: a body's turn_to_lock windows from the bake. Included by
// sora_totk_drive.h (the forms' body_<form>.json) and used by sora_totk_mickey.h (body_mickey.json). Needs KhTurnLock
// (sora_params.h) and pj_table / kd_member (sora_totk_params.h / sora_totk_kh2data.h) first. Host test: turnlock_test.c.
//
// The rows: the bake's "turn_lock" table (cols slot / start / end / deg; tools/sora/kh2bake params_bake.py from the player's
// own KH2: P_EX100's range-28 trigger params per mset slot), the same numbers Legend of Kairi compiled into its
// sora_params_<form>.h valor_turn_lock / wisdom_ / limit_ / master_ / final_ / anti_ / mickey_turn_lock (turnlock_test.c holds
// them value for value). LoK sora.c turn_to_lock picks one of those per body; sora_totk_target.h tgt_turn_table does the same.
#pragma once
#include <stdio.h>

#define TLK_MAX 64   // (the bake's longest is Limit's 39 rows)
typedef struct { KhTurnLock r[TLK_MAX]; int n; } TlkTab;

// obj = a body JSON text; false + why when its "turn_lock" table is missing / bad (t->n = 0 then)
static bool tlk_load(const char *obj, TlkTab *t, char *why, size_t wn) {
    t->n = 0;
    const char *tl = obj ? kd_member(obj, "turn_lock") : NULL;
    PjTab p;
    if (!tl) { snprintf(why, wn, "no turn_lock table"); return false; }
    if (!pj_table(tl, &p, why, wn)) return false;
    int c[4] = {pj_col(&p, "slot"), pj_col(&p, "start"), pj_col(&p, "end"), pj_col(&p, "deg")};
    if (c[0] < 0 || c[1] < 0 || c[2] < 0 || c[3] < 0) { snprintf(why, wn, "turn_lock: slot / start / end / deg missing"); pj_free(&p); return false; }
    if (p.nrow > TLK_MAX) { snprintf(why, wn, "turn_lock: %d rows (max %d)", p.nrow, TLK_MAX); pj_free(&p); return false; }
    for (int i = 0; i < p.nrow; i++) {
        double v[4];
        for (int k = 0; k < 4; k++) {
            v[k] = pj_at(&p, i, c[k]);
            if (!(v[k] >= 0 && v[k] <= 65535)) { snprintf(why, wn, "turn_lock row %d: bad value", i); pj_free(&p); t->n = 0; return false; }
        }
        t->r[i] = (KhTurnLock){(uint16_t)v[0], (uint16_t)v[1], (uint16_t)v[2], (uint16_t)v[3]};
    }
    t->n = p.nrow;
    pj_free(&p);
    return t->n > 0 || (snprintf(why, wn, "turn_lock: no rows"), false);
}
