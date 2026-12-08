#!/bin/sh
# Host test of sora_totk_kbland.h (s324 kbA300: the blow's landing waits for Link's body on the ground, LoK): kit clang.
# Usage: sh tools/sora/driver/kbland_test.sh [out dir (default build/)]
set -e
REPO=$(cd "$(dirname "$0")/../../.." && pwd)
KIT="D:/recompiled games/TotK-0.5.2/build-kit"
OUT=${1:-$REPO/build}
mkdir -p "$OUT"
"$KIT/llvm/bin/clang.exe" -O1 -Wall -Wextra -Werror -I "$REPO/tools/sora/driver" \
  -o "$OUT/kbland_test.exe" "$REPO/tools/sora/driver/kbland_test.c"
"$OUT/kbland_test.exe"
