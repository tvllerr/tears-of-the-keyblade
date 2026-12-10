#!/bin/sh
# Host test of runtime/sora_icex3_core.h (s324 t013c icex3: the exe ice break for Sora hits): kit clang, no game.
# Usage: sh tools/sora/driver/icex3_test.sh [out dir (default build/)]
set -e
REPO=$(cd "$(dirname "$0")/../../.." && pwd)
KIT="D:/recompiled games/TotK-0.5.2/build-kit"
OUT=${1:-$REPO/build}
mkdir -p "$OUT"
"$KIT/llvm/bin/clang.exe" -O1 -Wall -Wextra -Werror -Wno-unused-function -I "$REPO/runtime" \
  -o "$OUT/icex3_test.exe" "$REPO/tools/sora/driver/icex3_test.c"
"$OUT/icex3_test.exe"
