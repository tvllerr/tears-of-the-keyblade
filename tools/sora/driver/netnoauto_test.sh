#!/bin/sh
# Host test of sora_totk_netnoauto.h (logic, fakes) + LoK sora_net_noauto.h core (s334 tnoauto): kit clang, no game.
# Usage: sh tools/sora/driver/netnoauto_test.sh [out dir (default build/)]
set -e
REPO=$(cd "$(dirname "$0")/../../.." && pwd)
KIT="D:/recompiled games/TotK-0.5.2/build-kit"
BOTW=${SORA_BOTW_SRC:-D:/SoraBotW/src/sw-a41}
OUT=${1:-$REPO/build}
mkdir -p "$OUT"
"$KIT/llvm/bin/clang.exe" -O1 -Wall -Wextra -Werror -Wno-unused-function -I "$REPO/tools/sora/driver" -I "$REPO/runtime" -I "$BOTW/runtime" \
  -o "$OUT/netnoauto_test.exe" "$REPO/tools/sora/driver/netnoauto_test.c"
"$OUT/netnoauto_test.exe"
