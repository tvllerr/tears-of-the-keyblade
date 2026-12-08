#!/bin/sh
# Host test of sora_totk_diag.h (the pure part, -DSORA_DG_HOST) + Legend of Kairi's sora_diag_core.h: kit clang.
# Usage: sh tools/sora/driver/diag_test.sh [out dir (default build/)]   (LOK = the Legend of Kairi tree, default
# D:/SoraBotW/src/sw-a41; else the vendored third_party/legend-of-kairi copy)
set -e
REPO=$(cd "$(dirname "$0")/../../.." && pwd)
KIT="D:/recompiled games/TotK-0.5.2/build-kit"
OUT=${1:-$REPO/build}
LOK=${LOK:-D:/SoraBotW/src/sw-a41}
[ -f "$LOK/runtime/sora_diag_core.h" ] || LOK="$REPO/third_party/legend-of-kairi"
mkdir -p "$OUT"
"$KIT/llvm/bin/clang.exe" -O1 -Wall -Wextra -Werror -I "$REPO/tools/sora/driver" -I "$LOK/runtime" \
  -o "$OUT/diag_test.exe" "$REPO/tools/sora/driver/diag_test.c"
"$OUT/diag_test.exe"
