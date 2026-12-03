#!/bin/sh
# Host test of sora_totk_mimic.h (the retarget math): kit clang, sora_ragmap.h from Sora in BotW + D:/SoraBotW/data/ragmap/sora.bin (read only).
# Usage: sh tools/sora/driver/mimic_test.sh [out dir (default build/)]
set -e
REPO=$(cd "$(dirname "$0")/../../.." && pwd)
KIT="D:/recompiled games/TotK-0.5.2/build-kit"
BOTW=${SORA_BOTW_SRC:-D:/SoraBotW/src/sw-a41}
# (s321 share5) the retarget math is LoK's runtime/sora_retarget_core.h from that tree (only read), as in build_driver.sh
[ -f "$BOTW/runtime/sora_retarget_core.h" ] || { echo "mimic_test: $BOTW has no runtime/sora_retarget_core.h (sw-a41 s321 share5): too old"; exit 2; }
OUT=${1:-$REPO/build}
mkdir -p "$OUT"
"$KIT/llvm/bin/clang.exe" -O1 -Wall -Wextra -Werror -I "$BOTW/runtime" -I "$REPO/tools/sora/driver" \
  -o "$OUT/mimic_test.exe" "$REPO/tools/sora/driver/mimic_test.c"
"$OUT/mimic_test.exe"
