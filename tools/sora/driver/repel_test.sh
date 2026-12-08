#!/bin/sh
# Host test of sora_totk_repel.h + sora_totk_kbspan.h (s323 wall: LoK's Keyblade wall repel, wall_hides, kbspan, rootyaw): kit clang.
# Usage: sh tools/sora/driver/repel_test.sh [out dir (default build/)]
set -e
REPO=$(cd "$(dirname "$0")/../../.." && pwd)
KIT="D:/recompiled games/TotK-0.5.2/build-kit"
OUT=${1:-$REPO/build}
mkdir -p "$OUT"
"$KIT/llvm/bin/clang.exe" -O1 -Wall -Wextra -Werror -D_USE_MATH_DEFINES -I "$REPO/tools/sora/driver" \
  -o "$OUT/repel_test.exe" "$REPO/tools/sora/driver/repel_test.c"
"$OUT/repel_test.exe"
