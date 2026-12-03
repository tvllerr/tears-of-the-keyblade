#!/bin/sh
# Host test of runtime/sora_crown.h (sora_crown_test.c, s321 padfind) with the install's clang; reads Sora in BotW's draw
# bakes (SORA_DATA, default D:/SoraBotW/data; read only, a missing bake is skipped).
# Usage: sh tools/sora/hosttest/test_crown.sh [scratch dir]
set -e
REPO=$(cd "$(dirname "$0")/../../.." && pwd)
KIT="D:/recompiled games/TotK-0.5.2/build-kit"
CC="$KIT/llvm/bin/clang.exe"
OUT=${1:-${TMP:-/tmp}}/crowntest
mkdir -p "$OUT"
"$CC" -O1 -Wall -Wextra -Werror -fuse-ld=lld -I "$REPO/runtime" -o "$OUT/sora_crown_test.exe" "$REPO/tools/sora/hosttest/sora_crown_test.c"
"$OUT/sora_crown_test.exe" "${SORA_DATA:-D:/SoraBotW/data}"
