#!/bin/sh
# Host test of sora_totk_mimic.h's retarget (LoK's runtime/sora_retarget_core.h from SORA_BOTW_SRC, default
# D:/SoraBotW/src/sw-a41; only read, as in build_driver.sh) against the pinned pre-share code retarget_old_s321.inc
# (s321 share5): kit clang, no game; D:/SoraBotW/data/ragmap/sora.bin read only (MIMIC_RAGMAP=<path> elsewhere).
# Usage: sh tools/sora/driver/retarget_test.sh [out dir (default build/)] [scenarios]
set -e
REPO=$(cd "$(dirname "$0")/../../.." && pwd)
KIT="D:/recompiled games/TotK-0.5.2/build-kit"
BOTW=${SORA_BOTW_SRC:-D:/SoraBotW/src/sw-a41}
[ -f "$BOTW/runtime/sora_retarget_core.h" ] || { echo "retarget_test: $BOTW has no runtime/sora_retarget_core.h (sw-a41 s321 share5): too old"; exit 2; }
OUT=${1:-$REPO/build}
mkdir -p "$OUT"
"$KIT/llvm/bin/clang.exe" -O1 -Wall -Wextra -Werror -I "$REPO/tools/sora/driver" -I "$BOTW/runtime" \
  -o "$OUT/retarget_test.exe" "$REPO/tools/sora/driver/retarget_test.c"
"$OUT/retarget_test.exe" $2
