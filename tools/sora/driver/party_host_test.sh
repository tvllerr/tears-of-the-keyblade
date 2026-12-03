#!/bin/sh
# Host test of sora_totk_party.h (s321 p1: LoK's party core with the KH2 numbers from the bake = LoK's compiled ones): kit clang,
# LoK's sora_party.h from SORA_BOTW_SRC (default D:/SoraBotW/src/sw-a41; needs its SORA_PARTY_HOST_TABLES switch).
# Usage: sh tools/sora/driver/party_host_test.sh [out dir (default build/)] [-v]
set -e
REPO=$(cd "$(dirname "$0")/../../.." && pwd)
KIT="D:/recompiled games/TotK-0.5.2/build-kit"
BOTW=${SORA_BOTW_SRC:-D:/SoraBotW/src/sw-a41}
OUT=${1:-$REPO/build}
mkdir -p "$OUT"
# (s321 partysfx) LoK's COMPILED party sound tables (sora_party.h GLUE: PSFX_SETS / PSFX_WEAPON, outside the core the LoK unit
# includes), cut out of the same sora_party.h into $OUT/lok_psfx_tables.inc for the differential check of the baked rows
LOKP="$BOTW/runtime/sora_party.h"
{ sed -n '/^typedef struct { uint8_t member, vtbl, pri;/,/^};$/p' "$LOKP"
  sed -n '/^typedef struct { uint8_t member; uint16_t slot, frame;/,/^};$/p' "$LOKP"; } > "$OUT/lok_psfx_tables.inc"
grep -q "PSFX_SETS" "$OUT/lok_psfx_tables.inc" && grep -q "PSFX_WEAPON" "$OUT/lok_psfx_tables.inc" ||
  { echo "party_host_test: no PSFX_SETS / PSFX_WEAPON in $LOKP"; exit 1; }
"$KIT/llvm/bin/clang.exe" -O1 -Wall -Wextra -Werror -I "$REPO/tools/sora/driver" -I "$BOTW/runtime" -I "$OUT" \
  -o "$OUT/party_host_test.exe" "$REPO/tools/sora/driver/party_host_test.c" "$REPO/tools/sora/driver/party_host_lok.c"
"$OUT/party_host_test.exe" $2
