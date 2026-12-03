#!/bin/sh
# Host test of sora_totk_turnlock.h (s322 lokgaps): the bake's turn_lock rows = LoK's compiled tables. Data read only: PARAMS_DIR.
# Usage: sh tools/sora/driver/turnlock_test.sh [out dir (default build/)]
set -e
REPO=$(cd "$(dirname "$0")/../../.." && pwd)
KIT="D:/recompiled games/TotK-0.5.2/build-kit"
OUT=${1:-$REPO/build}
mkdir -p "$OUT"
BOTW=${SORA_BOTW_SRC:-D:/SoraBotW/src/sw-a41}
"$KIT/llvm/bin/clang.exe" -O1 -Wall -Wextra -Werror -Wno-unused-function -I "$REPO/tools/sora/driver" -I "$BOTW/runtime" \
  -o "$OUT/turnlock_test.exe" "$REPO/tools/sora/driver/turnlock_test.c"
"$OUT/turnlock_test.exe"
