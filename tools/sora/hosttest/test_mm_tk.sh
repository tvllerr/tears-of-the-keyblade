#!/bin/sh
# Host test of runtime/sora_mm_tk.h (sora_mm_tk_test.c, s332 tminimap: the friends' minimap dots) with the install's clang.
# Usage: sh tools/sora/hosttest/test_mm_tk.sh [scratch dir]
set -e
REPO=$(cd "$(dirname "$0")/../../.." && pwd)
KIT="D:/recompiled games/TotK-0.5.2/build-kit"
CC="$KIT/llvm/bin/clang.exe"
OUT=${1:-${TMP:-/tmp}}/mmtktest
mkdir -p "$OUT"
"$CC" -O1 -Wall -Wextra -Werror -fuse-ld=lld -I "$REPO/runtime" -o "$OUT/sora_mm_tk_test.exe" "$REPO/tools/sora/hosttest/sora_mm_tk_test.c"
"$OUT/sora_mm_tk_test.exe"
