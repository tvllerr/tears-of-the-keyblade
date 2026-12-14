#!/bin/sh
# Host test of s334 tbossbrain: sora_totk_netbossbrain_core.h (the co-op boss keeps fighting behind our menu). No game, no socket.
# Usage: sh tools/sora/driver/netbossbrain_test.sh [out dir (default build/)]
set -e
REPO=$(cd "$(dirname "$0")/../../.." && pwd)
KIT="D:/recompiled games/TotK-0.5.2/build-kit"
BOTW=${SORA_BOTW_SRC:-D:/SoraBotW/src/sw-a41}
[ -z "$SORA_BOTW_SRC" ] && [ ! -d "$BOTW/runtime" ] && BOTW="$REPO/third_party/legend-of-kairi"
OUT=${1:-$REPO/build}
mkdir -p "$OUT"
command -v cygpath >/dev/null 2>&1 && { TMP=$(cygpath -w "$OUT"); TEMP=$TMP; export TMP TEMP; }
"$KIT/llvm/bin/clang.exe" -O1 -Wall -Wextra -Werror -DSORA_TOTK -I "$REPO/tools/sora/driver" -I "$BOTW/runtime" \
  -o "$OUT/netbossbrain_test.exe" "$REPO/tools/sora/driver/netbossbrain_test.c"
"$OUT/netbossbrain_test.exe"
