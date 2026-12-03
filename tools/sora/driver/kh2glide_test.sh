#!/bin/sh
# Host test of the KH2 glide math (sora_totk_movek.h) against LoK: kit clang, no game.
# Usage: sh tools/sora/driver/kh2glide_test.sh [out dir (default build/)] [params dir (default D:/SoraBotW/data/params)]
set -e
REPO=$(cd "$(dirname "$0")/../../.." && pwd)
KIT="D:/recompiled games/TotK-0.5.2/build-kit"
OUT=${1:-$REPO/build}
BOTW=${SORA_BOTW_SRC:-D:/SoraBotW/src/sw-a41}   # (sora_levels_core.h for the params reader; only read)
mkdir -p "$OUT"
"$KIT/llvm/bin/clang.exe" -O1 -Wall -Wextra -Werror -Wno-unused-function -I "$REPO/tools/sora/driver" -I "$BOTW/runtime" \
  -o "$OUT/kh2glide_test.exe" "$REPO/tools/sora/driver/kh2glide_test.c"
"$OUT/kh2glide_test.exe" ${2:-}
