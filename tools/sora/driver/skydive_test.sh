#!/bin/sh
# Host test of sora_totk_skydive.h (s321 skydive pure part): kit clang, no game.
# Usage: sh tools/sora/driver/skydive_test.sh [out dir (default build/)]
set -e
REPO=$(cd "$(dirname "$0")/../../.." && pwd)
KIT="D:/recompiled games/TotK-0.5.2/build-kit"
OUT=${1:-$REPO/build}
mkdir -p "$OUT"
"$KIT/llvm/bin/clang.exe" -O1 -Wall -Wextra -Werror -Wno-unused-function -I "$REPO/tools/sora/driver" \
  -o "$OUT/skydive_test.exe" "$REPO/tools/sora/driver/skydive_test.c"
"$OUT/skydive_test.exe"
