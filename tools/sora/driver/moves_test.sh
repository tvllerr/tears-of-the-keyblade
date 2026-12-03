#!/bin/sh
# Host test of sora_totk_moves.h (KH2 Dodge Roll + Glide rules): kit clang, no game.
# Usage: sh tools/sora/driver/moves_test.sh [out dir (default build/)]
set -e
REPO=$(cd "$(dirname "$0")/../../.." && pwd)
KIT="D:/recompiled games/TotK-0.5.2/build-kit"
OUT=${1:-$REPO/build}
mkdir -p "$OUT"
"$KIT/llvm/bin/clang.exe" -O1 -Wall -Wextra -Werror -I "$REPO/tools/sora/driver" \
  -o "$OUT/moves_test.exe" "$REPO/tools/sora/driver/moves_test.c"
"$OUT/moves_test.exe"
