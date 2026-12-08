#!/bin/sh
# Host test of the s324 mickey2 puppet (Mickey's rig, the pelvis scale, the end rule): kit clang, LoK's runtime/sora_ragmap*.h +
# sora_retarget_core.h + D:/SoraBotW/data/ragmap/{sora,mickey}.bin (read only).
# Usage: sh tools/sora/driver/mkpup_test.sh [out dir (default build/)]
set -e
REPO=$(cd "$(dirname "$0")/../../.." && pwd)
KIT="D:/recompiled games/TotK-0.5.2/build-kit"
BOTW=${SORA_BOTW_SRC:-D:/SoraBotW/src/sw-a41}
[ -f "$BOTW/runtime/sora_ragmap_mickey.h" ] || { echo "mkpup_test: $BOTW has no runtime/sora_ragmap_mickey.h"; exit 2; }
OUT=${1:-$REPO/build}
mkdir -p "$OUT"
"$KIT/llvm/bin/clang.exe" -O1 -Wall -Wextra -Werror -I "$BOTW/runtime" -I "$REPO/tools/sora/driver" \
  -o "$OUT/mkpup_test.exe" "$REPO/tools/sora/driver/mkpup_test.c"
"$OUT/mkpup_test.exe"
