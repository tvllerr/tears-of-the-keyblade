#!/bin/sh
# Host test of sora_totk_limit.h + sora_totk_kbthrow.h (Limit Form's commands + effects, LoK's aimed Keyblade throw): kit
# clang, no game. The rules are LoK's runtime/sora_limit_core.h + sora_kbthrow_core.h from SORA_BOTW_SRC (default
# D:/SoraBotW/src/sw-a41; only read), as in build_driver.sh; the pinned files limit_old_s321.inc + kbthrow_old_s321.inc
# (sora-totk c43f0a9) are the oracle (s321 share4). Writes a MADE-UP atkp.json fixture into <out dir>/limit_test_params.
# Usage: sh tools/sora/driver/limit_test.sh [out dir (default build/)] [scenarios (default 300)]
set -e
REPO=$(cd "$(dirname "$0")/../../.." && pwd)
KIT="D:/recompiled games/TotK-0.5.2/build-kit"
BOTW=${SORA_BOTW_SRC:-D:/SoraBotW/src/sw-a41}
for c in sora_limit_core.h sora_kbthrow_core.h; do
  [ -f "$BOTW/runtime/$c" ] || { echo "limit_test: $BOTW has no runtime/$c (sw-a41 s321 share4): too old"; exit 2; }
done
OUT=${1:-$REPO/build}
mkdir -p "$OUT"
for o in 1 2; do
  "$KIT/llvm/bin/clang.exe" -O$o -Wall -Wextra -Werror -I "$REPO/tools/sora/driver" -I "$BOTW/runtime" \
    -o "$OUT/limit_test.exe" "$REPO/tools/sora/driver/limit_test.c"
  printf -- "-O%s: " "$o"
  "$OUT/limit_test.exe" "$OUT" ${2:-300}
done
