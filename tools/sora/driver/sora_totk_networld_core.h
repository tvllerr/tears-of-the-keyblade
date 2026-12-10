// Sora in TotK (Tears of the Keyblade), co-op stage 3 part 2 (s324 tcoop03b): the pure parts of sora_totk_networld.h (no
// game, no net), host-tested by tnet_test.c.
//   tw_moon_step: LoK sora_world.h world_tick's Blood Moon counting (count + 1 each time one plays, the two signals of the same
//     Blood Moon de-duplicated over 60 s: LoK world_played) on TotK's signals (sora_totk_networld.h's top).
//   tw_open_of / tw_area_of: LoK sora_world_open (1 = the open world, 0 = not, -1 = not known) and sora_area.h's area text
//     ("MainField" in the open world, the shrine's name in a shrine, "" = not known) from TotK's current scene.
#pragma once
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <stdio.h>

#define TW_DEDUPE_MS 60000   // (LoK world_played: "the other signal of the same Blood Moon")

typedef struct {
    int count;              // Blood Moons played (LoK WORLD.count; -1 = not known yet)
    int ev;                 // the last read of the WorldMgr's Blood Moon event bit (-1 = none yet / not readable)
    bool tm_known;
    uint64_t tm;            // the last read of the time state's Blood Moon timer (+0x78)
    uint64_t last_play_ms;  // the last counted one (de-dupe)
} TwMoon;

enum { TWM_NONE = 0, TWM_EVENT = 1, TWM_TIMER = 2 };

// One read. world = the WorldMgr was readable; ev = its +0x60 bit 20 (0 / 1; -1 = not readable); tm_ok = the timer read is
// good (readable and no load in between: a save load puts the save's timer in); bloody = the time state's +8 bit 11 (the
// "Blood Moon day" flag OneShotDone clears with the timer). Returns TWM_EVENT / TWM_TIMER when a Blood Moon played (count + 1),
// TWM_NONE else (a second signal within TW_DEDUPE_MS of the first = the same Blood Moon: not counted again).
static int tw_moon_step(TwMoon *m, bool world, int ev, bool tm_ok, uint64_t tm, int bloody, bool use_timer, uint64_t now) {
    if (!world) { m->ev = -1, m->tm_known = false; return TWM_NONE; }
    if (m->count < 0) m->count = 0;   // (LoK sora_world_bloodmoon_count: known once the world's TimeMgr is there)
    int sig = TWM_NONE;
    if (ev >= 0) {
        if (m->ev == 1 && ev == 0) sig = TWM_EVENT;   // (OneShotDoneBloodyMoonWorldMgr cleared it: the Blood Moon is done)
        m->ev = ev;
    }
    if (tm_ok) {
        if (use_timer && m->tm_known && m->tm != 0 && tm == 0 && !bloody && !sig) sig = TWM_TIMER;
        m->tm = tm, m->tm_known = true;
    } else m->tm_known = false;
    if (!sig) return TWM_NONE;
    if (m->last_play_ms && now >= m->last_play_ms && now - m->last_play_ms < TW_DEDUPE_MS) return TWM_NONE;
    m->last_play_ms = now ? now : 1;
    m->count++;
    return sig;
}

// The scene's name from its bake resource name (the scene bake component's +0x18): "Bake/Scene/MainField_%s_%u_%u.bkres" ->
// "MainField", "Bake/Scene/Dungeon062.bkres" -> "Dungeon062" (both read live, s324 tcoop03b); anything else -> "" (not known)
static void tw_scene_of_bake(const char *bake, char *out, int cap) {
    static const char pre[] = "Bake/Scene/";
    out[0] = 0;
    if (!bake || strncmp(bake, pre, sizeof pre - 1)) return;
    const char *s = bake + sizeof pre - 1;
    int n = 0;
    while (s[n] && s[n] != '_' && s[n] != '.' && s[n] != '/' && n < cap - 1) n++;
    if (!n || (s[n] != '_' && s[n] != '.')) return;
    memcpy(out, s, (size_t)n), out[n] = 0;
}

// The open world = the MainField scene (the sky, the surface, caves and the Depths load in it: GUESS for the Depths, see
// sora_totk_networld.h) with no shrine loaded. scene = the scene's banc name ("" / NULL = not known), shrine = a shrine is
// the current small dungeon (1), none (0), not known (-1).
static int tw_open_of(const char *scene, int shrine) {
    if (!scene || !*scene || shrine < 0) return -1;
    if (shrine) return 0;
    return !strcmp(scene, "MainField") ? 1 : 0;
}
// LoK sora_area.h's text: "MainField" in the open world, the shrine's name in a shrine ("Dungeon012"), another scene's own
// name (letters, digits, '-', '_'; LoK area_text), "" = not known
static void tw_area_of(const char *scene, int shrine, const char *shrine_name, char *out, int cap) {
    out[0] = 0;
    int o = tw_open_of(scene, shrine);
    const char *s = o < 0 ? "" : o == 1 ? "MainField" : shrine == 1 ? shrine_name : scene;
    if (!s) return;
    int n = 0;
    for (; s[n] && n < cap - 1; n++) {
        char c = s[n];
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '-' || c == '_')) { out[0] = 0; return; }
        out[n] = c;
    }
    out[s[n] ? 0 : n] = 0;
}
