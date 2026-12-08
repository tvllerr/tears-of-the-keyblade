#!/bin/sh
# Host test of sora_totk_world.h (s323 worldobj: LoK's breakables / trees / barrels / switches on TotK's world objects): kit
# clang, no game. Part 4 (optional) reads a real table (arg 2: tools/sora/installer/worldobj.py's output).
# Usage: sh tools/sora/driver/world_test.sh [out dir (default build/)] [totk_worldobj.txt]
set -e
REPO=$(cd "$(dirname "$0")/../../.." && pwd)
KIT="D:/recompiled games/TotK-0.5.2/build-kit"
OUT=${1:-$REPO/build}
mkdir -p "$OUT"
"$KIT/llvm/bin/clang.exe" -O1 -Wall -Wextra -Werror -I "$REPO/tools/sora/driver" -o "$OUT/world_test.exe" \
  "$REPO/tools/sora/driver/world_test.c"
"$OUT/world_test.exe" $2
