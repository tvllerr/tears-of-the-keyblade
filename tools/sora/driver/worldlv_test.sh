#!/bin/sh
# Host test of sora_totk_worldlv.h (s323 worldlv: LoK's world level from TotK's story + the installer's TotK enemy table): kit
# clang, no game. LoK's runtime/sora_levels_core.h (the life level) from SORA_BOTW_SRC (default D:/SoraBotW/src/sw-a41; only
# read), as levels_test.sh. Part 6 (optional) reads a real table (arg 2: enemies.py's output), the dev KH2 bake and LoK's
# sora_levels.h, and compares LoK's own rows with them.
# Usage: sh tools/sora/driver/worldlv_test.sh [out dir (default build/)] [totk_enemies.txt]
set -e
REPO=$(cd "$(dirname "$0")/../../.." && pwd)
KIT="D:/recompiled games/TotK-0.5.2/build-kit"
BOTW=${SORA_BOTW_SRC:-D:/SoraBotW/src/sw-a41}
[ -f "$BOTW/runtime/sora_levels_core.h" ] || { echo "worldlv_test: $BOTW has no runtime/sora_levels_core.h (sw-a41 s321 share3): too old"; exit 2; }
OUT=${1:-$REPO/build}
mkdir -p "$OUT"
"$KIT/llvm/bin/clang.exe" -O1 -Wall -Wextra -Werror -I "$REPO/tools/sora/driver" -I "$BOTW/runtime" \
  -o "$OUT/worldlv_test.exe" "$REPO/tools/sora/driver/worldlv_test.c"
SORA_BOTW_SRC="$BOTW" "$OUT/worldlv_test.exe" $2
