#!/bin/sh
# Host test of sora_totk_perf.h (s331 tfps: the fps plan's enemy-list + world-flags memos, the A/B windows): kit clang, no game.
# Usage: sh tools/sora/driver/perf_test.sh [out dir (default build/)]
set -e
REPO=$(cd "$(dirname "$0")/../../.." && pwd)
KIT="D:/recompiled games/TotK-0.5.2/build-kit"
OUT=${1:-$REPO/build}
mkdir -p "$OUT"
for o in 0 2; do
  "$KIT/llvm/bin/clang.exe" -O$o -Wall -Wextra -Werror -I "$REPO/tools/sora/driver" -o "$OUT/perf_test.exe" "$REPO/tools/sora/driver/perf_test.c"
  printf -- "-O%s: " "$o"
  "$OUT/perf_test.exe"
done
