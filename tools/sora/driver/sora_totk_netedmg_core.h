// Sora in TotK (Tears of the Keyblade), co-op stage 3 (s324 tcoop03): the pure parts of sora_totk_netedmg.h (no game, no
// net), host-tested by tnet_test.c. Needs LoK's linkpos_edmg.h (EdmgEchoTab) first.
#pragma once
#include <stdint.h>
#include <stdbool.h>
#define TE_ECHO 64      // frames a ride's echo / a hit's f54 note waits for its life drop (LoK 2 / 1: sora_totk_netedmg.h's top)

static uint32_t te_fold(uint64_t h) {   // the u64 instance Hash -> LoK's u32 wire id (0 = none)
    if (!h) return 0;
    uint32_t f = (uint32_t)(h ^ (h >> 32));
    return f ? f : 1;
}
static int te_elem_of_type(int type) { return type == 10 ? 1 : type == 11 ? 2 : type == 12 ? 3 : 0; }
static int te_type_of_elem(int f40) { return f40 == 1 ? 10 : f40 == 2 ? 11 : f40 == 3 ? 12 : 2; }
static int te_intensity(int f54) { return f54 >= 1 && f54 <= 4 ? f54 : 1; }
// LoK linkpos_edmg.h edmg_echo_add / _take with Tears' window (TE_ECHO frames instead of 2)
static void te_echo_add(EdmgEchoTab *t, uint64_t actor, int32_t amt, uint64_t frame) {
    if (!actor || amt <= 0) return;
    for (int i = 0; i < t->n;)
        if (frame - t->e[i].frame > TE_ECHO && frame >= t->e[i].frame) t->e[i] = t->e[--t->n];
        else i++;
    for (int i = 0; i < t->n; i++)
        if (t->e[i].actor == actor) { t->e[i].amt += amt, t->e[i].frame = frame; return; }
    if (t->n == EDMG_ECHO_N) {
        int o = 0;
        for (int i = 1; i < t->n; i++) if (t->e[i].frame < t->e[o].frame) o = i;
        t->e[o] = t->e[--t->n];
    }
    t->e[t->n].actor = actor, t->e[t->n].amt = amt, t->e[t->n++].frame = frame;
}
// up to drop of the remote damage noted for this actor (the rest waits: the ride may land over two updates)
static int32_t te_echo_take(EdmgEchoTab *t, uint64_t actor, int32_t drop, uint64_t frame) {
    for (int i = 0; i < t->n; i++)
        if (t->e[i].actor == actor) {
            bool fresh = frame >= t->e[i].frame && frame - t->e[i].frame <= TE_ECHO;
            if (!fresh) { t->e[i] = t->e[--t->n]; return 0; }
            int32_t a = t->e[i].amt < drop ? t->e[i].amt : drop;
            t->e[i].amt -= a;
            if (t->e[i].amt <= 0) t->e[i] = t->e[--t->n];
            return a;
        }
    return 0;
}

