#!/bin/sh
# Host test of sora_totk_items.h's KH2 item rules (LoK's runtime/sora_items_core.h from SORA_BOTW_SRC, default
# D:/SoraBotW/src/sw-a41; only read, as in build_driver.sh) against the pinned pre-share code items_old_s321.inc
# (s321 share5): kit clang, no game. (The page / pouch host test is tools/sora/hosttest/test_items.sh.)
# Usage: sh tools/sora/driver/items_test.sh [out dir (default build/)] [scenarios]
set -e
REPO=$(cd "$(dirname "$0")/../../.." && pwd)
KIT="D:/recompiled games/TotK-0.5.2/build-kit"
BOTW=${SORA_BOTW_SRC:-D:/SoraBotW/src/sw-a41}
[ -f "$BOTW/runtime/sora_items_core.h" ] || { echo "items_test: $BOTW has no runtime/sora_items_core.h (sw-a41 s321 share5): too old"; exit 2; }
OUT=${1:-$REPO/build}
mkdir -p "$OUT"
"$KIT/llvm/bin/clang.exe" -O1 -Wall -Wextra -Werror -I "$REPO/tools/sora/driver" -I "$BOTW/runtime" \
  -o "$OUT/items_test.exe" "$REPO/tools/sora/driver/items_test.c"
"$OUT/items_test.exe" $2
