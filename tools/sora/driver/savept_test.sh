#!/bin/sh
# Host test of sora_totk_savept.h (KH2 save points: LoK sora_savept.h rules): kit clang, no game.
# Usage: sh tools/sora/driver/savept_test.sh [out dir (default build/)]
set -e
REPO=$(cd "$(dirname "$0")/../../.." && pwd)
KIT="D:/recompiled games/TotK-0.5.2/build-kit"
OUT=${1:-$REPO/build}
mkdir -p "$OUT"
"$KIT/llvm/bin/clang.exe" -O1 -Wall -Wextra -Werror -I "$REPO/tools/sora/driver" \
  -o "$OUT/savept_test.exe" "$REPO/tools/sora/driver/savept_test.c"
"$OUT/savept_test.exe"
