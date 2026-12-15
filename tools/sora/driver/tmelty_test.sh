#!/bin/sh
# Host test of the Tears Melty Net glue (s341 tmeltynet, co-op stage 8): sora_totk_netcore.h as the Melty driver builds it, with a
# fake room (-DSORA_MELTY_FAKE, Legend of Kairi's net_melty_test.c way). Opens NO socket. LoK's tree through -I as build_driver.sh
# reads it (SORA_BOTW_SRC). Writes (and removes) a .melty-ready.json next to the test exe.
# Usage: sh tools/sora/driver/tmelty_test.sh [out dir (default build/)]
set -e
REPO=$(cd "$(dirname "$0")/../../.." && pwd)
KIT="D:/recompiled games/TotK-0.5.2/build-kit"
BOTW=${SORA_BOTW_SRC:-D:/SoraBotW/src/sw-a41}
[ -z "$SORA_BOTW_SRC" ] && [ ! -d "$BOTW/runtime" ] && BOTW="$REPO/third_party/legend-of-kairi"
OUT=${1:-$REPO/build}
mkdir -p "$OUT"
command -v cygpath >/dev/null 2>&1 && { TMP=$(cygpath -w "$OUT"); TEMP=$TMP; export TMP TEMP; }
"$KIT/llvm/bin/clang.exe" -O1 -Wall -Wextra -Werror -DSORA_TOTK -DSORA_MELTY_FAKE -I "$REPO/tools/sora/driver" -I "$BOTW/runtime" \
  -o "$OUT/tmelty_test.exe" "$REPO/tools/sora/driver/tmelty_test.c" -lws2_32
"$OUT/tmelty_test.exe"
