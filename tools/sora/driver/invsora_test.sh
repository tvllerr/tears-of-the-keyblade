#!/bin/sh
# Host test of sora_totk_invsora.h + sora_totk_padhip.h (LoK invsora + slatehip pure parts): kit clang.
# Usage: sh tools/sora/driver/invsora_test.sh [out dir (default build/)]
set -e
REPO=$(cd "$(dirname "$0")/../../.." && pwd)
KIT="D:/recompiled games/TotK-0.5.2/build-kit"
OUT=${1:-$REPO/build}
mkdir -p "$OUT"
"$KIT/llvm/bin/clang.exe" -O1 -Wall -Wextra -Werror -I "$REPO/tools/sora/driver" \
  -o "$OUT/invsora_test.exe" "$REPO/tools/sora/driver/invsora_test.c"
"$OUT/invsora_test.exe"
