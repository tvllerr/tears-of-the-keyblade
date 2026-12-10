// Sora in TotK (Tears of the Keyblade), s328 twarp: the pure parts of the net note line (sora_totk_netnote.h), host-tested by
// tools/sora/driver/netnote_test.c. Needs LoK's sora_warp_core.h (wn_alpha, WN_SHOW_MS / WN_FADE_MS) before it.
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define TNN_DT_MAX 100   // ms: one world update's share of the 4 s at most (a hitch / a load never eats the note at once)

// LoK's one-time 10 s quiet hint (sora_net_roomnote.h nrn_timeout_hint) ends "... the firewall allowed Savage Wind": the Tears
// line names its own exe there. Every other text = as it came.
static void tnn_text(char *out, size_t cap, const char *txt) {
    static const char lok[] = "allowed Savage Wind";
    const char *p = txt ? strstr(txt, lok) : NULL;
    if (p && !p[sizeof lok - 1]) snprintf(out, cap, "%.*sallowed totk.exe", (int)(p - txt), txt);
    else snprintf(out, cap, "%s", txt ? txt : "");
}
// the note's alpha after age ms of world updates (LoK wn_alpha: 1, then the last WN_FADE_MS fading, 0 from WN_SHOW_MS)
static float tnn_alpha(uint64_t age) { return wn_alpha(age + 1, 1); }
// the age step of one world update: now - the last update's tick, at most TNN_DT_MAX (0 for the first / a clock step back)
static uint64_t tnn_dt(uint64_t last, uint64_t now) {
    uint64_t dt = last && now > last ? now - last : 0;
    return dt > TNN_DT_MAX ? TNN_DT_MAX : dt;
}
