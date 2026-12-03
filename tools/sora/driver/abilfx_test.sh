#!/bin/sh
# Host test of sora_totk_abilfx.h's pure part (s322 abilfx: KH2's combo-ability elements, LoK sora_abilfx.h): kit clang, no game.
# Usage: sh tools/sora/driver/abilfx_test.sh [out dir (default build/)] [motion bake (default D:/SoraBotW/data/sora_motion.bin)]
set -e
REPO=$(cd "$(dirname "$0")/../../.." && pwd)
KIT="D:/recompiled games/TotK-0.5.2/build-kit"
OUT=${1:-$REPO/build}
mkdir -p "$OUT"
"$KIT/llvm/bin/clang.exe" -O1 -Wall -Wextra -Werror -Wno-unused-function -o "$OUT/abilfx_test.exe" "$REPO/tools/sora/driver/abilfx_test.c"
"$OUT/abilfx_test.exe" ${2:+"$2"}
