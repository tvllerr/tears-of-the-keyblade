#!/bin/sh
# Host test of the co-op bosses' pure parts (s325 tcoopboss): sora_totk_netboss_core.h + sora_totk_netboss_rx.h, with LoK's
# sora_net_proto.h through -I (SORA_BOTW_SRC, as build_driver.sh). No game, no socket.
# Usage: sh tools/sora/driver/netboss_test.sh [out dir (default build/)]
set -e
REPO=$(cd "$(dirname "$0")/../../.." && pwd)
KIT="D:/recompiled games/TotK-0.5.2/build-kit"
BOTW=${SORA_BOTW_SRC:-D:/SoraBotW/src/sw-a41}
[ -z "$SORA_BOTW_SRC" ] && [ ! -d "$BOTW/runtime" ] && BOTW="$REPO/third_party/legend-of-kairi"
OUT=${1:-$REPO/build}
mkdir -p "$OUT"
command -v cygpath >/dev/null 2>&1 && { TMP=$(cygpath -w "$OUT"); TEMP=$TMP; export TMP TEMP; }
"$KIT/llvm/bin/clang.exe" -O1 -Wall -Wextra -Werror -DSORA_TOTK -I "$REPO/tools/sora/driver" -I "$BOTW/runtime" \
  -o "$OUT/netboss_test.exe" "$REPO/tools/sora/driver/netboss_test.c"
"$OUT/netboss_test.exe"
