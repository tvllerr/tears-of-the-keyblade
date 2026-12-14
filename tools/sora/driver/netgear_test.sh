#!/bin/sh
# Host test of the pure core sora_totk_netgear_core.h + LoK sora_net_gear_core.h (s337 tgear): kit clang, no game.
# Usage: sh tools/sora/driver/netgear_test.sh [out dir (default build/)]
set -e
REPO=$(cd "$(dirname "$0")/../../.." && pwd)
KIT="D:/recompiled games/TotK-0.5.2/build-kit"
OUT=${1:-$REPO/build}
mkdir -p "$OUT"
"$KIT/llvm/bin/clang.exe" -O1 -Wall -Wextra -Werror -Wno-unused-function -I "$REPO/tools/sora/driver" -I "$REPO/runtime" -I "$REPO/third_party/legend-of-kairi/runtime" \
  -o "$OUT/netgear_test.exe" "$REPO/tools/sora/driver/netgear_test.c"
"$OUT/netgear_test.exe"
