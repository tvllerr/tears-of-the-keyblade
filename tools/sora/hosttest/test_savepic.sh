#!/bin/sh
# Host test of TotK's save picture (s328 savepic): runtime/sora_savepic.h (sora_savepic_test.c).
# Usage: sh tools/sora/hosttest/test_savepic.sh [scratch dir]
set -e
REPO=$(cd "$(dirname "$0")/../../.." && pwd)
KIT="D:/recompiled games/TotK-0.5.2/build-kit"
CC="$KIT/llvm/bin/clang.exe"
OUT=${1:-${TMP:-/tmp}}/savepictest
rm -rf "$OUT"
mkdir -p "$OUT"
"$CC" -O1 -Wall -Wextra -Werror -fuse-ld=lld -I "$REPO/runtime" -o "$OUT/sora_savepic_test.exe" \
  "$REPO/tools/sora/hosttest/sora_savepic_test.c"
"$OUT/sora_savepic_test.exe"
