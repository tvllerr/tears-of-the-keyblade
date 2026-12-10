#!/bin/sh
# Host test of sora_totk_netfire_core.h + sora_totk_netfarkill_core.h (s332 tfirefar: co-op fire sync + far kills; LoK linkpos_farkill.h through -I): kit clang, no game.
# Usage: sh tools/sora/driver/netfire_test.sh [out dir (default build/)]
set -e
REPO=$(cd "$(dirname "$0")/../../.." && pwd)
KIT="D:/recompiled games/TotK-0.5.2/build-kit"
BOTW=${SORA_BOTW_SRC:-D:/SoraBotW/src/sw-a41}
OUT=${1:-$REPO/build}
mkdir -p "$OUT"
"$KIT/llvm/bin/clang.exe" -O1 -Wall -Wextra -Werror -Wno-unused-function -I "$REPO/tools/sora/driver" -I "$BOTW/runtime" \
  -o "$OUT/netfire_test.exe" "$REPO/tools/sora/driver/netfire_test.c"
"$OUT/netfire_test.exe"
