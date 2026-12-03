#!/bin/sh
# Host test of sora_totk_kbthrow.h's pure part (LoK's Keyblade throw) and of the Sealing Blade beam's pure part (Sora in BotW's
# runtime/sora_kbbeam.h, included unchanged by sora_totk_kbbeam.h: its own host test runtime/test/kbbeam_test.c, read only).
# Usage: sh tools/sora/driver/kbthrow_test.sh [out dir (default build/)]
set -e
REPO=$(cd "$(dirname "$0")/../../.." && pwd)
KIT="D:/recompiled games/TotK-0.5.2/build-kit"
BOTW=${SORA_BOTW_SRC:-D:/SoraBotW/src/sw-a41}
OUT=${1:-$REPO/build}
mkdir -p "$OUT"
# (s321 share4) the flight / cone / power are LoK's cores (runtime/sora_limit_core.h + sora_kbthrow_core.h), as in build_driver.sh
[ -f "$BOTW/runtime/sora_kbthrow_core.h" ] || { echo "kbthrow_test: $BOTW has no runtime/sora_kbthrow_core.h (sw-a41 s321 share4): too old"; exit 2; }
"$KIT/llvm/bin/clang.exe" -O1 -Wall -Wextra -Werror -Wno-unused-function -I "$REPO/tools/sora/driver" -I "$BOTW/runtime" \
  -o "$OUT/kbthrow_test.exe" "$REPO/tools/sora/driver/kbthrow_test.c"
"$OUT/kbthrow_test.exe"
if [ -f "$BOTW/runtime/test/kbbeam_test.c" ]; then
  "$KIT/llvm/bin/clang.exe" -O1 -Wall -Wextra -Wno-unused-function -I "$BOTW/runtime" -I "$BOTW/runtime/test" \
    -o "$OUT/kbbeam_test.exe" "$BOTW/runtime/test/kbbeam_test.c"
  "$OUT/kbbeam_test.exe"
fi
