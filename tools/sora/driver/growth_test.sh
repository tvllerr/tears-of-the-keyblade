#!/bin/sh
# Host test of the growth rules (sora_totk_growth.h) against LoK: kit clang, no game.
# Usage: sh tools/sora/driver/growth_test.sh [out dir (default build/)] [params dir (default D:/SoraBotW/data/params)]
set -e
REPO=$(cd "$(dirname "$0")/../../.." && pwd)
KIT="D:/recompiled games/TotK-0.5.2/build-kit"
OUT=${1:-$REPO/build}
BOTW=${SORA_BOTW_SRC:-D:/SoraBotW/src/sw-a41}   # (sora_levels_core.h for the params reader; only read)
mkdir -p "$OUT"
"$KIT/llvm/bin/clang.exe" -O1 -Wall -Wextra -Werror -Wno-unused-function -I "$REPO/tools/sora/driver" -I "$BOTW/runtime" \
  -o "$OUT/growth_test.exe" "$REPO/tools/sora/driver/growth_test.c"
"$OUT/growth_test.exe" ${2:-}
