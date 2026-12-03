#!/bin/sh
# Host test of tools/sora/driver/sora_totk_abil.h + the levels sidecar hook (sora_abil_test.c, s320 menuc) with the install's
# clang, against Sora in BotW's runtime/sora_abil.h (SORA_BOTW_SRC, read only; needs the s320 menuc SORA_AB_RUNTIME hook).
# The ability rows are a MADE-UP fixture the test writes into the scratch folder (no KH2 data).
# Usage: sh tools/sora/hosttest/test_abil.sh [scratch dir]
set -e
REPO=$(cd "$(dirname "$0")/../../.." && pwd)
KIT="D:/recompiled games/TotK-0.5.2/build-kit"
BOTW=${SORA_BOTW_SRC:-D:/SoraBotW/src/sw-a41}
CC="$KIT/llvm/bin/clang.exe"
OUT=${1:-${TMP:-/tmp}}/abiltest
grep -q SORA_AB_RUNTIME "$BOTW/runtime/sora_abil.h" 2>/dev/null || { echo "SKIP: $BOTW has no s320 menuc hook (SORA_AB_RUNTIME)"; exit 0; }
rm -rf "$OUT"
mkdir -p "$OUT/sora_kh2"
"$CC" -O1 -Wall -Wextra -Werror -Wno-unused-function -DSORA_AB_RUNTIME -fuse-ld=lld -I "$BOTW/runtime" -o "$OUT/sora_abil_test.exe" \
  "$REPO/tools/sora/hosttest/sora_abil_test.c"
"$OUT/sora_abil_test.exe" "$OUT"
