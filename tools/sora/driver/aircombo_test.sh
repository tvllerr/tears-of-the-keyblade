#!/bin/sh
# Host test of sora_totk_aircombo.h (s322 aircombo: LoK's air jump start + the air combo's heights): kit clang, no game.
# KH2 numbers from Sora in BotW's generated runtime/sora_params.h (SORA_BOTW_SRC, default D:/SoraBotW/src/sw-a41; only read).
# Usage: sh tools/sora/driver/aircombo_test.sh [out dir (default build/)]
set -e
REPO=$(cd "$(dirname "$0")/../../.." && pwd)
KIT="D:/recompiled games/TotK-0.5.2/build-kit"
BOTW=${SORA_BOTW_SRC:-D:/SoraBotW/src/sw-a41}
OUT=${1:-$REPO/build}
mkdir -p "$OUT"
"$KIT/llvm/bin/clang.exe" -O1 -Wall -Wextra -Werror -I "$REPO/tools/sora/driver" -I "$BOTW/runtime" \
  -o "$OUT/aircombo_test.exe" "$REPO/tools/sora/driver/aircombo_test.c"
"$OUT/aircombo_test.exe"
