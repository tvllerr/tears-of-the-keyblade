#!/bin/sh
# Host test of the updraft lift (sora_totk_updraft.h, s322) against LoK sora_updraft.h: kit clang, no game.
# Usage: sh tools/sora/driver/updraft_test.sh [out dir (default build/)] [table file (updrafts.py output; optional)]
set -e
REPO=$(cd "$(dirname "$0")/../../.." && pwd)
KIT="D:/recompiled games/TotK-0.5.2/build-kit"
OUT=${1:-$REPO/build}
BOTW=${SORA_BOTW_SRC:-D:/SoraBotW/src/sw-a41}   # (runtime/sora_updraft.h, LoK reference; only read)
mkdir -p "$OUT"
"$KIT/llvm/bin/clang.exe" -O1 -Wall -Wextra -Werror -Wno-unused-function -I "$REPO/tools/sora/driver" -I "$BOTW/runtime" \
  -o "$OUT/updraft_test.exe" "$REPO/tools/sora/driver/updraft_test.c"
"$OUT/updraft_test.exe" ${2:-}
