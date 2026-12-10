#!/bin/sh
# Host test of sora_totk_hlgo.h (s328 hlgo: the Heartless / bosses go at TotK's Game Over -> Continue, LoK's load after BotW's Continue): kit clang.
# Usage: sh tools/sora/driver/hlgo_test.sh [out dir (default build/)]
set -e
REPO=$(cd "$(dirname "$0")/../../.." && pwd)
KIT="D:/recompiled games/TotK-0.5.2/build-kit"
OUT=${1:-$REPO/build}
mkdir -p "$OUT"
"$KIT/llvm/bin/clang.exe" -O1 -Wall -Wextra -Werror -I "$REPO/tools/sora/driver" \
  -o "$OUT/hlgo_test.exe" "$REPO/tools/sora/driver/hlgo_test.c"
"$OUT/hlgo_test.exe"
