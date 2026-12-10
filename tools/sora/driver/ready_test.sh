#!/bin/sh
# Host test of sora_totk_ready.h's pure part (s328 readystate: TotK's screens -> the READY state) + LoK's core test
# (runtime/test/ready_test.c of the Sora in BotW tree): kit clang, no game.
# Usage: sh tools/sora/driver/ready_test.sh [out dir (default build/)]
set -e
REPO=$(cd "$(dirname "$0")/../../.." && pwd)
KIT="D:/recompiled games/TotK-0.5.2/build-kit"
BOTW=${SORA_BOTW_SRC:-D:/SoraBotW/src/sw-a41}
OUT=${1:-$REPO/build}
mkdir -p "$OUT"
"$KIT/llvm/bin/clang.exe" -O1 -Wall -Wextra -Werror -Wno-unused-function -I "$REPO/tools/sora/driver" -I "$BOTW/runtime" \
  -I "$REPO/runtime" -o "$OUT/ready_test.exe" "$REPO/tools/sora/driver/ready_test.c"
"$OUT/ready_test.exe"
"$KIT/llvm/bin/clang.exe" -O1 -Wall -Wextra -Werror -I "$BOTW/runtime" -o "$OUT/ready_core_test.exe" "$BOTW/runtime/test/ready_test.c"
"$OUT/ready_core_test.exe"
