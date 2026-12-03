#!/bin/sh
# Host test of sora_totk_kbgyro.h (LoK's gyro aim for the Keyblade throw): kit clang, no game. The rules are LoK's
# runtime/sora_kbgyro_core.h from SORA_BOTW_SRC (default D:/SoraBotW/src/sw-a41; only read), as in
# build_driver.sh; the pinned s320 file kbgyro_old_s320.inc is the oracle (s321 share2).
# Usage: sh tools/sora/driver/kbgyro_test.sh [out dir (default build/)] [scenarios]
set -e
REPO=$(cd "$(dirname "$0")/../../.." && pwd)
KIT="D:/recompiled games/TotK-0.5.2/build-kit"
BOTW=${SORA_BOTW_SRC:-D:/SoraBotW/src/sw-a41}
[ -f "$BOTW/runtime/sora_kbgyro_core.h" ] || { echo "kbgyro_test: $BOTW has no runtime/sora_kbgyro_core.h (sw-a41 s321 share2): too old"; exit 2; }
OUT=${1:-$REPO/build}
mkdir -p "$OUT"
"$KIT/llvm/bin/clang.exe" -O1 -Wall -Wextra -Werror -I "$REPO/tools/sora/driver" -I "$BOTW/runtime" \
  -o "$OUT/kbgyro_test.exe" "$REPO/tools/sora/driver/kbgyro_test.c"
"$OUT/kbgyro_test.exe" $2
