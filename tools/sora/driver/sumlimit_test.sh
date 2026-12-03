#!/bin/sh
# Host test of sora_totk_sumlimit.h's pure part (s321 s2: the summon Limits' bake rows = LoK's numbers, the window frames = the
# motion bakes' RB_ATTACK runs): kit clang, no game. Data read only: FORMS_DIR / PARAMS_DIR (default D:/SoraBotW/data/forms, /params).
# Usage: sh tools/sora/driver/sumlimit_test.sh [out dir (default build/)]
set -e
REPO=$(cd "$(dirname "$0")/../../.." && pwd)
KIT="D:/recompiled games/TotK-0.5.2/build-kit"
OUT=${1:-$REPO/build}
mkdir -p "$OUT"
BOTW=${SORA_BOTW_SRC:-D:/SoraBotW/src/sw-a41}
"$KIT/llvm/bin/clang.exe" -O1 -Wall -Wextra -Werror -Wno-unused-function -I "$REPO/tools/sora/driver" -I "$BOTW/runtime" \
  -o "$OUT/sumlimit_test.exe" "$REPO/tools/sora/driver/sumlimit_test.c"
"$OUT/sumlimit_test.exe"
