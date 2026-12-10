#!/bin/sh
# Host test of sora_totk_netmm_core.h (s332 tminimap: TotK's minimap pane read + the camera forward) on a fake tree; kit clang,
# LoK's pure sora_hud_mmpane.h through -I as build_driver.sh reads it (SORA_BOTW_SRC).
# Usage: sh tools/sora/driver/netmm_test.sh [out dir (default build/)]
set -e
REPO=$(cd "$(dirname "$0")/../../.." && pwd)
KIT="D:/recompiled games/TotK-0.5.2/build-kit"
BOTW=${SORA_BOTW_SRC:-D:/SoraBotW/src/sw-a41}
[ -z "$SORA_BOTW_SRC" ] && [ ! -d "$BOTW/runtime" ] && BOTW="$REPO/third_party/legend-of-kairi"
OUT=${1:-$REPO/build}
mkdir -p "$OUT"
command -v cygpath >/dev/null 2>&1 && { TMP=$(cygpath -w "$OUT"); TEMP=$TMP; export TMP TEMP; }
"$KIT/llvm/bin/clang.exe" -O1 -Wall -Wextra -Werror -I "$REPO/tools/sora/driver" -I "$BOTW/runtime" \
  -o "$OUT/netmm_test.exe" "$REPO/tools/sora/driver/netmm_test.c"
"$OUT/netmm_test.exe"
