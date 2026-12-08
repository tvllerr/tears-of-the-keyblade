#!/bin/sh
# Host test of sora_totk_bow.h (s323 bow: LoK's bow mode latch, weapon throw, Triangle jump, hand delta, torch rule): kit clang.
# Usage: sh tools/sora/driver/bow_test.sh [out dir (default build/)]
set -e
REPO=$(cd "$(dirname "$0")/../../.." && pwd)
KIT="D:/recompiled games/TotK-0.5.2/build-kit"
OUT=${1:-$REPO/build}
mkdir -p "$OUT"
"$KIT/llvm/bin/clang.exe" -O1 -Wall -Wextra -Werror -I "$REPO/tools/sora/driver" -o "$OUT/bow_test.exe" "$REPO/tools/sora/driver/bow_test.c"
"$OUT/bow_test.exe"
