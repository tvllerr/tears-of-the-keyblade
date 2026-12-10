#!/bin/sh
# Host test of sora_totk_netnopause.h (logic, fakes) + its core + LoK sora_nopause.h core (s332 tnopause): kit clang, no game.
# Usage: sh tools/sora/driver/netnopause_test.sh [out dir (default build/)]
set -e
REPO=$(cd "$(dirname "$0")/../../.." && pwd)
KIT="D:/recompiled games/TotK-0.5.2/build-kit"
BOTW=${SORA_BOTW_SRC:-D:/SoraBotW/src/sw-a41}
OUT=${1:-$REPO/build}
mkdir -p "$OUT"
"$KIT/llvm/bin/clang.exe" -O1 -Wall -Wextra -Werror -Wno-unused-function -I "$REPO/tools/sora/driver" -I "$REPO/runtime" -I "$BOTW/runtime" \
  -o "$OUT/netnopause_test.exe" "$REPO/tools/sora/driver/netnopause_test.c"
"$OUT/netnopause_test.exe"
