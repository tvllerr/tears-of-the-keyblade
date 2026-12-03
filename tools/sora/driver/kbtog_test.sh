#!/bin/sh
# Host test of sora_totk_kbtog.h (LoK L3 Keyblade toggle + flash edge): kit clang.
# Usage: sh tools/sora/driver/kbtog_test.sh [out dir (default build/)]
set -e
REPO=$(cd "$(dirname "$0")/../../.." && pwd)
KIT="D:/recompiled games/TotK-0.5.2/build-kit"
OUT=${1:-$REPO/build}
mkdir -p "$OUT"
"$KIT/llvm/bin/clang.exe" -O1 -Wall -Wextra -Werror -I "$REPO/tools/sora/driver" \
  -o "$OUT/kbtog_test.exe" "$REPO/tools/sora/driver/kbtog_test.c"
"$OUT/kbtog_test.exe"
