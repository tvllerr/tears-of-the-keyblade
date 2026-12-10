#!/bin/sh
# Host test of sora_totk_cmdlock.h (s328 lwtears2: LoK s327 lwlock's KH2 command groups on Tears' command menu): kit clang.
# Usage: sh tools/sora/driver/cmdlock_test.sh [out dir (default build/)]
set -e
REPO=$(cd "$(dirname "$0")/../../.." && pwd)
KIT="D:/recompiled games/TotK-0.5.2/build-kit"
OUT=${1:-$REPO/build}
mkdir -p "$OUT"
"$KIT/llvm/bin/clang.exe" -O1 -Wall -Wextra -Werror -I "$REPO/tools/sora/driver" \
  -o "$OUT/cmdlock_test.exe" "$REPO/tools/sora/driver/cmdlock_test.c"
"$OUT/cmdlock_test.exe"
