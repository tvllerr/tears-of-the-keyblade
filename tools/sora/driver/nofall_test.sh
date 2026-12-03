#!/bin/sh
# Host test of runtime/sora_nofall_core.h (s322 nofall: the exe's fall-damage drop decision): kit clang, no game.
# Usage: sh tools/sora/driver/nofall_test.sh [out dir (default build/)]
set -e
REPO=$(cd "$(dirname "$0")/../../.." && pwd)
KIT="D:/recompiled games/TotK-0.5.2/build-kit"
OUT=${1:-$REPO/build}
mkdir -p "$OUT"
"$KIT/llvm/bin/clang.exe" -O1 -Wall -Wextra -Werror -Wno-unused-function -I "$REPO/runtime" \
  -o "$OUT/nofall_test.exe" "$REPO/tools/sora/driver/nofall_test.c"
"$OUT/nofall_test.exe"
