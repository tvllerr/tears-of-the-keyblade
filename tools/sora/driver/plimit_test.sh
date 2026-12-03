#!/bin/sh
# Host test of sora_totk_plimit.h (KH2's party Limits, LoK sora_plimit.h by copy): kit clang, no game. Checks the tables against
# LoK's own file (SORA_BOTW_SRC, default D:/SoraBotW/src/sw-a41; only read), the stage lengths against the motion bakes
# (SORA_DATA, default D:/SoraBotW/data; only read), the press chains and LoK's math.
# Usage: sh tools/sora/driver/plimit_test.sh [out dir (default build/)]
set -e
REPO=$(cd "$(dirname "$0")/../../.." && pwd)
KIT="D:/recompiled games/TotK-0.5.2/build-kit"
BOTW=${SORA_BOTW_SRC:-D:/SoraBotW/src/sw-a41}
DATA=${SORA_DATA:-D:/SoraBotW/data}
[ -f "$BOTW/runtime/sora_plimit.h" ] || { echo "plimit_test: $BOTW has no runtime/sora_plimit.h"; exit 2; }
OUT=${1:-$REPO/build}
mkdir -p "$OUT"
cd "$REPO"
for o in 1 2; do
  "$KIT/llvm/bin/clang.exe" -O$o -Wall -Wextra -Werror -I "$REPO/tools/sora/driver" -o "$OUT/plimit_test.exe" "$REPO/tools/sora/driver/plimit_test.c"
  printf -- "-O%s: " "$o"
  "$OUT/plimit_test.exe" "$BOTW/runtime" "$DATA"
done
