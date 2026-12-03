#!/bin/sh
# Host test of s322 hurtdef (sora_totk_def.h + runtime/sora_hurt_core.h) against LoK's own runtime/sora_abil_use2.h
# (SORA_BOTW_SRC, default D:/SoraBotW/src/sw-a41; only read) + its pinned sl_def_tick / hurt_scale lines: kit clang, no game.
# Usage: sh tools/sora/driver/hurtdef_test.sh [out dir (default build/)]
set -e
REPO=$(cd "$(dirname "$0")/../../.." && pwd)
KIT="D:/recompiled games/TotK-0.5.2/build-kit"
BOTW=${SORA_BOTW_SRC:-D:/SoraBotW/src/sw-a41}
[ -f "$BOTW/runtime/sora_abil_use2.h" ] || { echo "hurtdef_test: $BOTW has no runtime/sora_abil_use2.h"; exit 2; }
OUT=${1:-$REPO/build}
mkdir -p "$OUT"
"$KIT/llvm/bin/clang.exe" -O1 -Wall -Wextra -Werror -Wno-unused-function -Wno-unused-variable -I "$REPO/tools/sora/driver" \
  -I "$REPO/runtime" -I "$BOTW/runtime" -o "$OUT/hurtdef_test.exe" "$REPO/tools/sora/driver/hurtdef_test.c"
"$OUT/hurtdef_test.exe"
