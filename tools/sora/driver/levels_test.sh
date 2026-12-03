#!/bin/sh
# Host test of sora_totk_levels.h's level rules (the level math, the expcurve, the life level, the kill credit window): kit clang,
# no game. The rules are LoK's runtime/sora_levels_core.h from SORA_BOTW_SRC (default D:/SoraBotW/src/sw-a41; only read), as in
# build_driver.sh; the pinned file levels_old_s321.inc is the oracle (s321 share3).
# Usage: sh tools/sora/driver/levels_test.sh [out dir (default build/)] [scenarios]
set -e
REPO=$(cd "$(dirname "$0")/../../.." && pwd)
KIT="D:/recompiled games/TotK-0.5.2/build-kit"
BOTW=${SORA_BOTW_SRC:-D:/SoraBotW/src/sw-a41}
[ -f "$BOTW/runtime/sora_levels_core.h" ] || { echo "levels_test: $BOTW has no runtime/sora_levels_core.h (sw-a41 s321 share3): too old"; exit 2; }
OUT=${1:-$REPO/build}
mkdir -p "$OUT"
"$KIT/llvm/bin/clang.exe" -O1 -Wall -Wextra -Werror -I "$REPO/tools/sora/driver" -I "$BOTW/runtime" \
  -o "$OUT/levels_test.exe" "$REPO/tools/sora/driver/levels_test.c"
"$OUT/levels_test.exe" $2
