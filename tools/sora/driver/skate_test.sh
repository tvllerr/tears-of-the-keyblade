#!/bin/sh
# Host test of sora_totk_skate_core.h (s337 tskate: Legend of Kairi's skateboard rules in Tears): kit clang.
# LoK's generated sora_params_skate.h comes from SORA_BOTW_SRC (default D:/SoraBotW/src/sw-a41, as build_driver.sh), else the
# vendored copy (third_party/legend-of-kairi, tools/sora/sync_lok.sh).
# Usage: sh tools/sora/driver/skate_test.sh [out dir (default build/)]
set -e
REPO=$(cd "$(dirname "$0")/../../.." && pwd)
KIT="D:/recompiled games/TotK-0.5.2/build-kit"
BOTW=${SORA_BOTW_SRC:-D:/SoraBotW/src/sw-a41}
[ -f "$BOTW/runtime/sora_params_skate.h" ] || BOTW="$REPO/third_party/legend-of-kairi"
OUT=${1:-$REPO/build}
mkdir -p "$OUT"
"$KIT/llvm/bin/clang.exe" -O1 -Wall -Wextra -Werror -I "$REPO/tools/sora/driver" -I "$BOTW/runtime" \
  -o "$OUT/skate_test.exe" "$REPO/tools/sora/driver/skate_test.c"
"$OUT/skate_test.exe"
