#!/bin/sh
# Host test of sora_totk_holdshow.h (s328 holdshow: LoK holdinv show: hold signal, latch, name filter, pick, hand offset): kit clang.
# Usage: sh tools/sora/driver/holdshow_test.sh [out dir (default build/)]
set -e
REPO=$(cd "$(dirname "$0")/../../.." && pwd)
KIT="D:/recompiled games/TotK-0.5.2/build-kit"
OUT=${1:-$REPO/build}
mkdir -p "$OUT"
"$KIT/llvm/bin/clang.exe" -O1 -Wall -Wextra -Werror -I "$REPO/tools/sora/driver" -o "$OUT/holdshow_test.exe" "$REPO/tools/sora/driver/holdshow_test.c"
"$OUT/holdshow_test.exe"
