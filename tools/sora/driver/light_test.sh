#!/bin/sh
# Host test of sora_totk_light.h (LoK's time-of-day light block, TotK's clock): kit clang, LoK's runtime/sora_light.h.
# Usage: sh tools/sora/driver/light_test.sh [out dir (default build/)]
set -e
REPO=$(cd "$(dirname "$0")/../../.." && pwd)
KIT="D:/recompiled games/TotK-0.5.2/build-kit"
BOTW=${SORA_BOTW_SRC:-D:/SoraBotW/src/sw-a41}
OUT=${1:-$REPO/build}
mkdir -p "$OUT"
"$KIT/llvm/bin/clang.exe" -O1 -Wall -Wextra -Werror -Wno-unused-function -I "$REPO/tools/sora/driver" -I "$BOTW/runtime" \
  -o "$OUT/light_test.exe" "$REPO/tools/sora/driver/light_test.c"
"$OUT/light_test.exe"
