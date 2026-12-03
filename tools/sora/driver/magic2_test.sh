#!/bin/sh
# Host test of sora_totk_magic2.h's pure part (s322 magic2: Magnet / Reflect + the three magic abilities): kit clang, no game.
# Usage: sh tools/sora/driver/magic2_test.sh [out dir (default build/)]
set -e
REPO=$(cd "$(dirname "$0")/../../.." && pwd)
KIT="D:/recompiled games/TotK-0.5.2/build-kit"
OUT=${1:-$REPO/build}
mkdir -p "$OUT"
"$KIT/llvm/bin/clang.exe" -O1 -Wall -Wextra -Werror -I "$REPO/tools/sora/driver" \
  -o "$OUT/magic2_test.exe" "$REPO/tools/sora/driver/magic2_test.c"
"$OUT/magic2_test.exe"
