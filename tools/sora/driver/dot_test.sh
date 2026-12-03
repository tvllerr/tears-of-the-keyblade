#!/bin/sh
# Host test of sora_totk_dot.h (s321 zipfix: damage over time = no flinch, LoK malnoflinch): kit clang.
# Usage: sh tools/sora/driver/dot_test.sh [out dir (default build/)]
set -e
REPO=$(cd "$(dirname "$0")/../../.." && pwd)
KIT="D:/recompiled games/TotK-0.5.2/build-kit"
OUT=${1:-$REPO/build}
mkdir -p "$OUT"
"$KIT/llvm/bin/clang.exe" -O1 -Wall -Wextra -Werror -I "$REPO/tools/sora/driver" \
  -o "$OUT/dot_test.exe" "$REPO/tools/sora/driver/dot_test.c"
"$OUT/dot_test.exe"
