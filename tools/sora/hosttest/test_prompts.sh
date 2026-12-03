#!/bin/sh
# Host test of the KH2 / LoK layout's button prompts (s320 prompts): runtime/sora_prompts.h (sora_prompts_test.c, the
# install's clang) and tools/kh2_prompts.py against runtime/sora_layout.h (kh2_prompts_test.py, the install's python).
# Usage: sh tools/sora/hosttest/test_prompts.sh [scratch dir]
set -e
REPO=$(cd "$(dirname "$0")/../../.." && pwd)
KIT="D:/recompiled games/TotK-0.5.2/build-kit"
CC="$KIT/llvm/bin/clang.exe"
PY=${PY:-$KIT/python/python.exe}
OUT=${1:-${TMP:-/tmp}}/promptstest
rm -rf "$OUT"
mkdir -p "$OUT"
"$CC" -O1 -Wall -Wextra -Werror -fuse-ld=lld -I "$REPO/runtime" -o "$OUT/sora_prompts_test.exe" \
  "$REPO/tools/sora/hosttest/sora_prompts_test.c"
"$OUT/sora_prompts_test.exe"
"$PY" "$REPO/tools/sora/hosttest/kh2_prompts_test.py"
