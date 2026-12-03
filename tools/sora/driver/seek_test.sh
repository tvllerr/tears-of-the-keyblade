#!/bin/sh
# Host test of sora_totk_seek.h (the s320 TEST AID's steering + states): kit clang, no game.
# Usage: sh tools/sora/driver/seek_test.sh [out dir (default build/)] [-v]
set -e
REPO=$(cd "$(dirname "$0")/../../.." && pwd)
KIT="D:/recompiled games/TotK-0.5.2/build-kit"
OUT=${1:-$REPO/build}
mkdir -p "$OUT"
"$KIT/llvm/bin/clang.exe" -O1 -Wall -Wextra -Werror -I "$REPO/tools/sora/driver" \
  -o "$OUT/seek_test.exe" "$REPO/tools/sora/driver/seek_test.c"
"$OUT/seek_test.exe" $2
