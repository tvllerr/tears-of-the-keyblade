// Sora in TotK (Tears of the Keyblade), s325 tcoopboss: how a NET_BOSS packet (sora_totk_netboss_core.h, type TNB_NET_BOSS)
// gets in WITHOUT changing Legend of Kairi's files. LoK's receive loop (sw-a41 runtime/sora_net.h net_recv_all) unpacks every
// packet with sora_net_proto.h net_unpack_ex, which refuses a type it does not know (NET.st.bad, no line: the "older game
// drops a new type" rule). sora_totk_netcore.h includes this file after sora_net_proto.h and BEFORE sora_net.h, so the macro
// below makes that one call (sora_net.h:970, the only caller) tnb_unpack_ex, which hands every other type to LoK's
// net_unpack_ex unchanged and keeps a NET_BOSS packet (with the sender's address: ip / port are the receive loop's locals at
// that call) in a small queue, returning false as LoK would. sora_totk_netboss.h takes the queue after each net step: it
// checks the sender is a live friend's slot (netslot_find), puts LoK's bad counter back (these were never bad) and acts.
// A copy without this file (an older Tears co-op driver, Legend of Kairi): the packet is counted as bad and dropped there.
#pragma once
#include "sora_totk_netboss_core.h"
#include "sora_totk_nethl_core.h"   // (s327 hlcoop: the common Heartless ops 7..11 on the same two types)
#include "sora_totk_netbatch_core.h"   // (s328 tbatch: op 12 BATCH = every owned one's sample record in one packet)
_Static_assert(TNB_PKT_BODY == NET_PKT_MAX - NET_HDR, "s328 tbatch: a batch body fills at most one LoK packet");

#define TNBQ_N 32
static struct {
    struct { uint32_t ip; uint16_t port; uint8_t player; uint16_t n; uint8_t b[TNB_PKT_BODY]; } q[TNBQ_N];   // (s328 tbatch: a whole batch)
    int head, count;
    uint32_t taken, refused, full;   // queued / a bad body (counted bad as LoK would) / no room left (dropped)
    uint32_t unbad;                  // taken since the last drain: LoK counted them in NET.st.bad (given back there)
} TNBQ;

static bool tnb_unpack_ex(uint32_t ip, uint16_t port, const uint8_t *in, int len, int *type, uint8_t *player, uint16_t *seq,
                          NetSnap *snap, char name[NET_NAME_MAX + 1], NetAddr *pa, int *npa) {
    if (in && len >= NET_HDR && in[0] == NET_MAGIC0 && in[1] == NET_MAGIC1 && in[2] == NET_VERSION && (in[3] == TNB_NET_BOSS || in[3] == TNB_NET_BOSSST)) {   // (s327: + the samples type)
        if (npa) *npa = 0;
        if (!tnb_body_ok(in + NET_HDR, len - NET_HDR) && !tnh_body_ok(in + NET_HDR, len - NET_HDR) && !tnb_batch_ok(in + NET_HDR, len - NET_HDR)) {
            TNBQ.refused++;   // (s327 hlcoop: + ops 7..11; s328 tbatch: + op 12)
            return false;
        }
        if (TNBQ.count >= TNBQ_N) { TNBQ.full++; return false; }   // (dropped: stays in LoK's bad count)
        int k = (TNBQ.head + TNBQ.count++) % TNBQ_N;
        TNBQ.q[k].ip = ip, TNBQ.q[k].port = port, TNBQ.q[k].player = in[4], TNBQ.q[k].n = (uint16_t)(len - NET_HDR);
        memcpy(TNBQ.q[k].b, in + NET_HDR, (size_t)(len - NET_HDR));
        TNBQ.taken++, TNBQ.unbad++;
        return false;   // (LoK's loop counts it bad and goes on; tnb's drain gives that count back)
    }
    return net_unpack_ex(in, len, type, player, seq, snap, name, pa, npa);
}
// (sora_net.h's receive loop only: its locals ip / port are the sender's address)
#define net_unpack_ex(in, len, type, player, seq, snap, name, pa, npa) tnb_unpack_ex(ip, port, in, len, type, player, seq, snap, name, pa, npa)
