#!/bin/sh
# Host test of sora_totk_footik.h (LoK's foot IK, s323 feet F8; needs D:/SoraBotW/data/ragmap/sora.bin): kit clang, no game.
# Usage: sh tools/sora/driver/footik_test.sh [out dir (default build/)]
set -e
REPO=$(cd "$(dirname "$0")/../../.." && pwd)
KIT="D:/recompiled games/TotK-0.5.2/build-kit"
BOTW=${SORA_BOTW_SRC:-D:/SoraBotW/src/sw-a41}
OUT=${1:-$REPO/build}
mkdir -p "$OUT"
"$KIT/llvm/bin/clang.exe" -O1 -Wall -Wextra -Werror -Wno-unused-function -I "$REPO/tools/sora/driver" -I "$BOTW/runtime" \
  -o "$OUT/footik_test.exe" "$REPO/tools/sora/driver/footik_test.c"
"$OUT/footik_test.exe"
