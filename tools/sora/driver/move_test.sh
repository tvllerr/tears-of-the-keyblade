#!/bin/sh
# Host test of sora_totk_movek.h (LoK's KH2 movement math): kit clang, no game.
# Usage: sh tools/sora/driver/move_test.sh [out dir (default build/)]
set -e
REPO=$(cd "$(dirname "$0")/../../.." && pwd)
KIT="D:/recompiled games/TotK-0.5.2/build-kit"
OUT=${1:-$REPO/build}
mkdir -p "$OUT"
"$KIT/llvm/bin/clang.exe" -O1 -Wall -Wextra -Werror -I "$REPO/tools/sora/driver" \
  -o "$OUT/move_test.exe" "$REPO/tools/sora/driver/move_test.c"
"$OUT/move_test.exe"
