#!/bin/sh
# Host test of runtime/sora_input_win.c (tools/sora/inputprobe/sora_input_test.c) with the install's clang.
# Usage: sh tools/sora/inputprobe/test_input.sh [scratch dir for the exe]
set -e
REPO=$(cd "$(dirname "$0")/../../.." && pwd)
KIT="D:/recompiled games/TotK-0.5.2/build-kit"
OUT=${1:-${TMP:-/tmp}}
"$KIT/llvm/bin/clang.exe" -O1 -Wall -Wextra -I "$REPO/runtime" -o "$OUT/sora_input_test.exe" \
  "$REPO/tools/sora/inputprobe/sora_input_test.c"
"$OUT/sora_input_test.exe"
