#!/bin/sh
# Host test of tools/sora/driver/sora_totk_kb.h + the levels sidecar hook (sora_kb_test.c, s320 menub) with the install's
# clang, against Sora in BotW's runtime/sora_kb.h (SORA_BOTW_SRC, read only; needs the s320 menub SORA_KB_RUNTIME hook).
# The Keyblade rows are a MADE-UP fixture the test writes into the scratch folder (no KH2 data).
# Usage: sh tools/sora/hosttest/test_kb.sh [scratch dir]
set -e
REPO=$(cd "$(dirname "$0")/../../.." && pwd)
KIT="D:/recompiled games/TotK-0.5.2/build-kit"
BOTW=${SORA_BOTW_SRC:-D:/SoraBotW/src/sw-a41}
CC="$KIT/llvm/bin/clang.exe"
OUT=${1:-${TMP:-/tmp}}/kbtest
grep -q SORA_KB_RUNTIME "$BOTW/runtime/sora_kb.h" 2>/dev/null || { echo "SKIP: $BOTW has no s320 menub hook (SORA_KB_RUNTIME)"; exit 0; }
rm -rf "$OUT"
mkdir -p "$OUT/sora_kh2"
"$CC" -O1 -Wall -Wextra -Werror -Wno-unused-function -DSORA_KB_RUNTIME -fuse-ld=lld -I "$BOTW/runtime" -o "$OUT/sora_kb_test.exe" \
  "$REPO/tools/sora/hosttest/sora_kb_test.c"
"$OUT/sora_kb_test.exe" "$OUT"
