#!/bin/sh
# Host test of sora_totk_netloot_core.h (s337 tloot: shared co-op loot; LoK sora_net_loot.h (pure core) + sora_net_proto.h through -I): kit clang, no game.
# Usage: sh tools/sora/driver/netloot_test.sh [out dir (default build/)]
set -e
REPO=$(cd "$(dirname "$0")/../../.." && pwd)
KIT="D:/recompiled games/TotK-0.5.2/build-kit"
BOTW=${SORA_BOTW_SRC:-D:/SoraBotW/src/sw-a41}
[ -z "$SORA_BOTW_SRC" ] && [ ! -d "$BOTW/runtime" ] && BOTW="$REPO/third_party/legend-of-kairi"
OUT=${1:-$REPO/build}
mkdir -p "$OUT"
"$KIT/llvm/bin/clang.exe" -O1 -Wall -Wextra -Werror -Wno-unused-function -I "$REPO/tools/sora/driver" -I "$BOTW/runtime" \
  -o "$OUT/netloot_test.exe" "$REPO/tools/sora/driver/netloot_test.c"
"$OUT/netloot_test.exe"
