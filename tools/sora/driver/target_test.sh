#!/bin/sh
# Host test of sora_totk_target.h (KH2's target rules): kit clang, sora_params.h from Sora in BotW (read only).
# Usage: sh tools/sora/driver/target_test.sh [out dir (default build/)]
set -e
REPO=$(cd "$(dirname "$0")/../../.." && pwd)
KIT="D:/recompiled games/TotK-0.5.2/build-kit"
BOTW=${SORA_BOTW_SRC:-D:/SoraBotW/src/sw-a41}
OUT=${1:-$REPO/build}
mkdir -p "$OUT"
"$KIT/llvm/bin/clang.exe" -O1 -Wall -Wextra -Werror -I "$BOTW/runtime" -I "$REPO/tools/sora/driver" \
  -o "$OUT/target_test.exe" "$REPO/tools/sora/driver/target_test.c"
"$OUT/target_test.exe"
