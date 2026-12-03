#!/bin/sh
# Host test of sora_totk_combo.h's KH2 combo rules (LoK's runtime/sora_combo_core.h from SORA_BOTW_SRC, default
# D:/SoraBotW/src/sw-a41; only read, as in build_driver.sh) against the pinned pre-share code combo_old_s321.inc
# (s321 share6): kit clang, no game, no data files.
# Usage: sh tools/sora/driver/combo_test.sh [out dir (default build/)] [scenarios] [steps]
set -e
REPO=$(cd "$(dirname "$0")/../../.." && pwd)
KIT="D:/recompiled games/TotK-0.5.2/build-kit"
BOTW=${SORA_BOTW_SRC:-D:/SoraBotW/src/sw-a41}
[ -f "$BOTW/runtime/sora_combo_core.h" ] || { echo "combo_test: $BOTW has no runtime/sora_combo_core.h (sw-a41 s321 share6): too old"; exit 2; }
OUT=${1:-$REPO/build}
mkdir -p "$OUT"
"$KIT/llvm/bin/clang.exe" -O1 -Wall -Wextra -Werror -I "$REPO/tools/sora/driver" -I "$BOTW/runtime" \
  -o "$OUT/combo_test.exe" "$REPO/tools/sora/driver/combo_test.c"
"$OUT/combo_test.exe" $2 $3
