#!/bin/sh
# Host test of runtime/sora_item.h (s336 tlootprobe) with the install's clang. Usage: sh tools/sora/hosttest/test_item.sh [scratch dir]
set -e
REPO=$(cd "$(dirname "$0")/../../.." && pwd)
KIT="D:/recompiled games/TotK-0.5.2/build-kit"
CC="$KIT/llvm/bin/clang.exe"
OUT=${1:-${TMP:-/tmp}}/itemprobe_test
rm -rf "$OUT"
mkdir -p "$OUT"
"$CC" -O1 -Wall -Wextra -Werror -Wno-unused-function -fuse-ld=lld -o "$OUT/sora_item_test.exe" "$REPO/tools/sora/hosttest/sora_item_test.c"
"$OUT/sora_item_test.exe"
