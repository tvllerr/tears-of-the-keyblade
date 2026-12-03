#!/bin/sh
# Host test of tools/sora/driver/sora_totk_drive.h + sora_totk_params.h + the levels sidecar hook (sora_drive_test.c, s320
# drive) with the install's clang. The params are a MADE-UP fixture the test writes into the scratch folder (no KH2 data);
# a 2nd argument = a real params dir (the installer's bake) that is only loaded. KhPtya from Sora in BotW's runtime/
# (SORA_BOTW_SRC, read only).
# Usage: sh tools/sora/hosttest/test_drive.sh [scratch dir] [real params dir]
set -e
REPO=$(cd "$(dirname "$0")/../../.." && pwd)
KIT="D:/recompiled games/TotK-0.5.2/build-kit"
BOTW=${SORA_BOTW_SRC:-D:/SoraBotW/src/sw-a41}
CC="$KIT/llvm/bin/clang.exe"
OUT=${1:-${TMP:-/tmp}}/drivetest
rm -rf "$OUT"
mkdir -p "$OUT/sora_kh2"
"$CC" -O1 -Wall -Wextra -Werror -Wno-unused-function -Wno-unused-const-variable -fuse-ld=lld -I "$BOTW/runtime" \
  -o "$OUT/sora_drive_test.exe" "$REPO/tools/sora/hosttest/sora_drive_test.c"
"$OUT/sora_drive_test.exe" "$OUT" $2
