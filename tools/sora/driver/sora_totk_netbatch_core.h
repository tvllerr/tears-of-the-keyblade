// Sora in TotK (Tears of the Keyblade), s328 tbatch: ONE samples packet per tick for every owned Heartless / boss. Pure (no
// game, no net, no clock): host-tested by netboss_test.c. Glue: sora_totk_netboss.h nb_send_states (out) + nb_take (in);
// receive catch: sora_totk_netboss_rx.h.
// NEW (no Legend of Kairi answer: LoK has no co-op Heartless). Model: LoK's NET_ESYNC (sw-a41 runtime/sora_net_esync.h), which
// packs every owned enemy of a tick into one packet. Before s328 each owned Heartless / boss sent its own STATE (op 1 / op 7) and
// Dark Thorn its ROOM (op 6), 20 Hz each: 3 Heartless = 60 packets/s per friend (s328 Neon NEON_S328_1.md section 4 item 8,
// lab logs sb/s328/hlcoop3/out/h3c_A.log).
//
// op 12 BATCH (owner -> everyone, on the samples type TNB_NET_BOSSST = 23, unreliable like the records it carries), 3 + sum:
//   [0] op 12 [1] format version (TNB_BATCH_VER) [2] n records (1..TNB_BATCH_RECS), then n x:
//   [0] the record's length L [1..L] the record = an unchanged sample body: op 1 STATE (62), op 7 HLSTATE (62) or op 6 ROOM
//   (29 + 17 orbs), each passing its own check (tnb_body_ok / tnh_body_ok). The lengths add up to the body exactly.
// Events (HIT / KILL / GONE / PASS, ops 2..5 + 8..11) are never in a batch: they stay single on the reliable type 22.
// The receiver takes the records in order, each exactly as if it had come alone (nb_take per record), so a batch of
// STATE a, ROOM a, STATE b = those three packets in that order. A body past TNB_PKT_BODY (LoK NET_PKT_MAX - NET_HDR) splits
// into a second batch (only in tests today: HL_MAX 8 STATEs + one full ROOM = 741 bytes).
// Mixed builds (Tears co-op is unreleased, the format may change): an older driver refuses op 12 in its receive catch (no
// line: the friend sees no Heartless); another BATCH version is refused here the same way. LoK's own header version
// (NET_VERSION) is still checked first in sora_totk_netboss_rx.h.
#pragma once
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include "sora_totk_netboss_core.h"
#include "sora_totk_nethl_core.h"

#define TNB_BATCH 12          // (ops 1..6 bosses, 7..11 the common Heartless)
#define TNB_BATCH_VER 1
#define TNB_BATCH_HEAD 3
#define TNB_PKT_BODY 761      // (= LoK sora_net_proto.h NET_PKT_MAX 768 - NET_HDR 7: checked in sora_totk_netboss_rx.h)
#define TNB_BATCH_RECS 16     // (HL_MAX 8 STATEs + one ROOM fit with room to spare)

// a sample record that may ride in a batch: STATE / HLSTATE / ROOM, whole and valid
static inline bool tnb_rec_ok(const uint8_t *r, int n) {
    if (!r || n < 1) return false;
    if (r[0] == TNB_STATE || r[0] == TNB_ROOM) return tnb_body_ok(r, n);
    if (r[0] == TNH_STATE) return tnh_body_ok(r, n);
    return false;
}

// ---- the writer: begin, add records (in the order the receiver should take them), end
typedef struct { uint8_t *b; int cap, len, n; } TnbBatch;
static inline void tnb_batch_begin(TnbBatch *w, uint8_t *buf, int cap) {
    w->b = buf, w->cap = cap > TNB_PKT_BODY ? TNB_PKT_BODY : cap, w->len = TNB_BATCH_HEAD, w->n = 0;
}
// 1 = added; 0 = it does not fit this batch (send this one, begin a new one, add it again); -1 = not a sample record / bad
static inline int tnb_batch_add(TnbBatch *w, const uint8_t *rec, int rn) {
    if (!w || !w->b || rn < 1 || rn > 255 || !tnb_rec_ok(rec, rn)) return -1;
    if (w->n >= TNB_BATCH_RECS || w->len + 1 + rn > w->cap) return w->n ? 0 : -1;   // (an empty batch that cannot take it: never fits)
    w->b[w->len] = (uint8_t)rn;
    memcpy(w->b + w->len + 1, rec, (size_t)rn);
    w->len += 1 + rn, w->n++;
    return 1;
}
// the body length to send (0 = no records: send nothing)
static inline int tnb_batch_end(TnbBatch *w) {
    if (!w || !w->b || w->n < 1) return 0;
    w->b[0] = TNB_BATCH, w->b[1] = TNB_BATCH_VER, w->b[2] = (uint8_t)w->n;
    return w->len;
}

// ---- the reader: the receive catch's check of a whole batch (false = the packet is dropped as a whole, as any bad body)
static inline bool tnb_batch_ok(const uint8_t *b, int n) {
    if (!b || n < TNB_BATCH_HEAD + 2 || n > TNB_PKT_BODY || b[0] != TNB_BATCH || b[1] != TNB_BATCH_VER) return false;
    if (b[2] < 1 || b[2] > TNB_BATCH_RECS) return false;
    int off = TNB_BATCH_HEAD;
    for (int j = 0; j < b[2]; j++) {
        if (off >= n) return false;
        int rn = b[off];
        if (rn < 1 || off + 1 + rn > n || !tnb_rec_ok(b + off + 1, rn)) return false;
        off += 1 + rn;
    }
    return off == n;
}
// the next record of a checked batch: *off starts at 0; returns its length (*rec = its body), 0 = no more
static inline int tnb_batch_next(const uint8_t *b, int n, int *off, const uint8_t **rec) {
    if (*off < TNB_BATCH_HEAD) *off = TNB_BATCH_HEAD;
    if (!b || *off >= n) return 0;
    int rn = b[*off];
    if (rn < 1 || *off + 1 + rn > n) return 0;
    *rec = b + *off + 1;
    *off += 1 + rn;
    return rn;
}
