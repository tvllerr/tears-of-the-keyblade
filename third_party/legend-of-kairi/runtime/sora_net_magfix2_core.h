// sora_net_magfix2_core.h (s312 magfix2): the pure parts of three live keys from the s311 Magnesis review
// (recon/s311/S311_REVIEW_MAGREV.md F2, N1, N2). Host test: runtime/test/maglife_test.c (mf2_*). Glue: sora_net_objs.h
// (no_moves_follow's Magnesis branch, no_ml_frame) + the keys / diag in sora_net_magfix2.h. Every key 0 = the calls of today.
//
// netmagletgo 0|1 (default 0, MAGREV F2): a friend's Magnesis-held breakable whose follow ends because his records STOPPED
//   (no_follow step 2: NO_HOLD = 90 frames with no record of his: Deck asleep, Wi-Fi gone, his crash, his fast travel).
//   Why: ours is driven / warped to his last (mid-air) place for those 90 frames and then let go; netmaglife's guard
//   (no_ml_want: hold > 0 || now < his_until) lasts only until his_until = his last HELD record + NO_HELD_MS (4 s). At 30 fps
//   the drop starts 3.0 s after his last record and the guard ends at 4.0 s: 1 s of fall = ~4.9 m. A crate held higher lands
//   unguarded with its own life (60); a break then is more than 1 s after the follow (nf_note) = OUR break, told to the room,
//   which breaks every copy, his too (GUESS: one landing is ~1 impact of 20, so it takes bounces: rare).
//   Key 1: on that last frame his hold counts NO_HELD_MS from NOW (never shorter than it was): the guard lasts 4 s after
//   our side lets go (also on the warp path, netmagbody 0, and the netmagjump step: the same let-go mid-air). his_until
//   also blocks OUR send of it (no_send_ok) for those 4 s: right, it is his; and sora_rockhit's "his hold" list sees a
//   fresher hold (magslamrock: its hits on us dropped up to 4 s longer, the safe side).
//
// netmagstay 0|1 (default 0, MAGREV N1): with netmaglife ON, a friend's Magnesis-held breakable that netmaglife does NOT
//   guard (its table full at NML_N, or api->write refused) is not warped every frame: it stays put and his rest is put there
//   (the s289 rule, as before s292). Why: the warp is what broke the crate in s300 (pc_l3.log:16388, "not told" = desync).
//   netmaglife 0 set by hand keeps netmagbrk's warp (the s292 setup the keys ask for). Key 0 = netmagbrk alone decides.
//
// netmagload 0|1 (default 0, MAGREV N2): a load (NET.loading) ends each netmaglife guard with the alive check (nml_end:
//   its own life back when it is still that actor, nothing written when it went) instead of dropping them unwritten.
//   Why: a load that keeps the actor (GUESS: none known in 1.9.0) left it at life 1000000 until the area reloaded.
//   GUESS: no_alive's three reads (unit -> actor, proc id, state != 3) are enough to tell a freed actor during a load;
//   the write goes through api->write (committed guest pages only). Key 0 = nml_drop_all, as before.
#pragma once
#include <stdbool.h>
#include <stdint.h>

// netmagletgo: his_until after one frame of the Magnesis follow (step = no_follow's: 2 = the follow's last frame)
static inline uint64_t mf2_letgo_until(bool key, int step, uint64_t his_until, uint64_t now, uint64_t held_ms) {
    if (!key || step != 2) return his_until;
    uint64_t u = now + held_ms;
    return u > his_until ? u : his_until;
}
// netmagstay: no_fol_mode's magbrk argument (magbrk = netmagbrk, life_on = netmaglife, guarded = netmaglife guards it now)
static inline bool mf2_magbrk(bool key, bool magbrk, bool life_on, bool guarded) {
    return key ? magbrk && (!life_on || guarded) : magbrk;
}
// netmagload: on a load, end the guards one by one (true) or drop them all unwritten (false)
static inline bool mf2_load_ends(bool key) { return key; }
