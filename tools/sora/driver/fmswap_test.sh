#!/bin/sh
# Host test of sora_totk_fmswap.h (s324 mickey2, LoK's Drive swap blend math): kit clang + LoK's runtime/sora_retarget_core.h.
# Usage: sh tools/sora/driver/fmswap_test.sh [out dir (default build/)]
set -e
REPO=$(cd "$(dirname "$0")/../../.." && pwd)
KIT="D:/recompiled games/TotK-0.5.2/build-kit"
BOTW=${SORA_BOTW_SRC:-D:/SoraBotW/src/sw-a41}
OUT=${1:-$REPO/build}
mkdir -p "$OUT"
"$KIT/llvm/bin/clang.exe" -O1 -Wall -Wextra -Werror -I "$BOTW/runtime" -I "$REPO/tools/sora/driver" \
  -o "$OUT/fmswap_test.exe" "$REPO/tools/sora/driver/fmswap_test.c"
"$OUT/fmswap_test.exe"
