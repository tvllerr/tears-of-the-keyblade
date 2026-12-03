#!/bin/sh
# Host test of runtime/sora_input_win.c's test pad (s320 seek) with the install's clang (the file compiled in, stubs for the
# lock, the log and cfg_get). Usage: sh tools/sora/hosttest/test_testpad.sh [scratch dir]
set -e
REPO=$(cd "$(dirname "$0")/../../.." && pwd)
KIT="D:/recompiled games/TotK-0.5.2/build-kit"
OUT=${1:-${TMP:-/tmp}}/testpadtest
mkdir -p "$OUT"
"$KIT/llvm/bin/clang.exe" -O1 -Wall -Wextra -Werror -fuse-ld=lld -I "$REPO/runtime" -o "$OUT/sora_testpad_test.exe" \
  "$REPO/tools/sora/hosttest/sora_testpad_test.c"
"$OUT/sora_testpad_test.exe"
