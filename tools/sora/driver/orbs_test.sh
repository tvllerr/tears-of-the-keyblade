#!/bin/sh
# Host test of sora_totk_orbs.h (KH2 prize orbs: LoK sora_orbs.h rules): kit clang, no game.
# Usage: sh tools/sora/driver/orbs_test.sh [out dir (default build/)]
# (s321 share) the rules are LoK's runtime/sora_orbs_core.h from SORA_BOTW_SRC (default D:/SoraBotW/src/sw-a41; only read), as in
# build_driver.sh
set -e
REPO=$(cd "$(dirname "$0")/../../.." && pwd)
KIT="D:/recompiled games/TotK-0.5.2/build-kit"
BOTW=${SORA_BOTW_SRC:-D:/SoraBotW/src/sw-a41}
[ -f "$BOTW/runtime/sora_orbs_core.h" ] || { echo "orbs_test: $BOTW has no runtime/sora_orbs_core.h (sw-a41 s321 share): too old"; exit 2; }
OUT=${1:-$REPO/build}
mkdir -p "$OUT"
"$KIT/llvm/bin/clang.exe" -O1 -Wall -Wextra -Werror -I "$REPO/tools/sora/driver" -I "$BOTW/runtime" \
  -o "$OUT/orbs_test.exe" "$REPO/tools/sora/driver/orbs_test.c"
"$OUT/orbs_test.exe"
