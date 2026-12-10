#!/bin/sh
# Host test of sora_totk_netcore.h (s324 tcoop01, co-op stage 0: Legend of Kairi's net core with the TotK kit's clang +
# -DSORA_TOTK). Opens NO socket. LoK's tree through -I as build_driver.sh reads it (SORA_BOTW_SRC).
# Usage: sh tools/sora/driver/tnet_test.sh [out dir (default build/)]
set -e
REPO=$(cd "$(dirname "$0")/../../.." && pwd)
KIT="D:/recompiled games/TotK-0.5.2/build-kit"
BOTW=${SORA_BOTW_SRC:-D:/SoraBotW/src/sw-a41}
[ -z "$SORA_BOTW_SRC" ] && [ ! -d "$BOTW/runtime" ] && BOTW="$REPO/third_party/legend-of-kairi"
OUT=${1:-$REPO/build}
mkdir -p "$OUT"
command -v cygpath >/dev/null 2>&1 && { TMP=$(cygpath -w "$OUT"); TEMP=$TMP; export TMP TEMP; }
"$KIT/llvm/bin/clang.exe" -O1 -Wall -Wextra -Werror -DSORA_TOTK -I "$REPO/tools/sora/driver" -I "$BOTW/runtime" \
  -o "$OUT/tnet_test.exe" "$REPO/tools/sora/driver/tnet_test.c" -lws2_32
"$OUT/tnet_test.exe"
