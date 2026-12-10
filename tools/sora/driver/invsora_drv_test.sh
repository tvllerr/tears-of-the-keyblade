#!/bin/sh
# (s334 tinvsora2) Host test of the driver part of sora_totk_invsora.h (fake exe exports + guest memory): kit clang.
# Usage: sh tools/sora/driver/invsora_drv_test.sh [out dir (default build/)]
set -e
REPO=$(cd "$(dirname "$0")/../../.." && pwd)
KIT="D:/recompiled games/TotK-0.5.2/build-kit"
OUT=${1:-$REPO/build}
mkdir -p "$OUT"
"$KIT/llvm/bin/clang.exe" -O1 -Wall -Wextra -Werror -I "$REPO/tools/sora/driver" \
  -o "$OUT/invsora_drv_test.exe" "$REPO/tools/sora/driver/invsora_drv_test.c"
"$OUT/invsora_drv_test.exe"
