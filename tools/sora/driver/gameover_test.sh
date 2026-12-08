#!/bin/sh
# Host test of sora_totk_gameover.h (the pure part, -DSORA_GO_HOST): kit clang.
# Usage: sh tools/sora/driver/gameover_test.sh [out dir (default build/)]
set -e
REPO=$(cd "$(dirname "$0")/../../.." && pwd)
KIT="D:/recompiled games/TotK-0.5.2/build-kit"
OUT=${1:-$REPO/build}
mkdir -p "$OUT"
"$KIT/llvm/bin/clang.exe" -O1 -Wall -Wextra -Werror -I "$REPO/tools/sora/driver" \
  -o "$OUT/gameover_test.exe" "$REPO/tools/sora/driver/gameover_test.c"
"$OUT/gameover_test.exe"
