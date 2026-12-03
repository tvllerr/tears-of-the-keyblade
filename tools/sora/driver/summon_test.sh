#!/bin/sh
# Host test of sora_totk_summon.h's pure part (s321 s1: the derived hit windows = LoK's table, the cue reader, Summon EXP / LV,
# the plate): kit clang, no game. Data read only: FORMS_DIR / PARAMS_DIR (default D:/SoraBotW/data/forms, /params);
# SUMMON_CUES=<dir> also reads a real bake's summon_cues.json.
# Usage: sh tools/sora/driver/summon_test.sh [out dir (default build/)]
set -e
REPO=$(cd "$(dirname "$0")/../../.." && pwd)
KIT="D:/recompiled games/TotK-0.5.2/build-kit"
OUT=${1:-$REPO/build}
mkdir -p "$OUT"
BOTW=${SORA_BOTW_SRC:-D:/SoraBotW/src/sw-a41}
"$KIT/llvm/bin/clang.exe" -O1 -Wall -Wextra -Werror -Wno-unused-function -I "$REPO/tools/sora/driver" -I "$BOTW/runtime" \
  -o "$OUT/summon_test.exe" "$REPO/tools/sora/driver/summon_test.c"
"$OUT/summon_test.exe"
