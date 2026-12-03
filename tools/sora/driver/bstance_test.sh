#!/bin/sh
# Host test of sora_totk_bstance.h (LoK battle stance): kit clang.
# Usage: sh tools/sora/driver/bstance_test.sh [out dir (default build/)]
set -e
REPO=$(cd "$(dirname "$0")/../../.." && pwd)
KIT="D:/recompiled games/TotK-0.5.2/build-kit"
OUT=${1:-$REPO/build}
mkdir -p "$OUT"
"$KIT/llvm/bin/clang.exe" -O1 -Wall -Wextra -Werror -I "$REPO/tools/sora/driver" \
  -o "$OUT/bstance_test.exe" "$REPO/tools/sora/driver/bstance_test.c"
"$OUT/bstance_test.exe"
