#!/bin/sh
# Host test of sora_totk_magicelem.h (LoK mgelem: the freeze / shock request after a landed hit): kit clang, no game.
# Usage: sh tools/sora/driver/magicelem_test.sh [out dir (default build/)]
set -e
REPO=$(cd "$(dirname "$0")/../../.." && pwd)
KIT="D:/recompiled games/TotK-0.5.2/build-kit"
OUT=${1:-$REPO/build}
mkdir -p "$OUT"
"$KIT/llvm/bin/clang.exe" -O1 -Wall -Wextra -Werror -Wno-unused-function -I "$REPO/tools/sora/driver" \
  -o "$OUT/magicelem_test.exe" "$REPO/tools/sora/driver/magicelem_test.c"
"$OUT/magicelem_test.exe"
