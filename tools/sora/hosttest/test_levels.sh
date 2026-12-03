#!/bin/sh
# Host test of tools/sora/driver/sora_totk_levels.h + sora_totk_kh2data.h (sora_levels_test.c) with the install's clang.
# (s320 kh2free) No KH2 table in the driver or in this test: the test writes a JSON fixture of MADE-UP numbers into the
# scratch folder at run time and reads it the way the driver reads the installer's bake. When the dev PC has the real
# bake (D:/SoraBotW/data/levels/kh2_sora_levels.json, or $KH2_LEVELS_JSON) it also checks that file parses (no numbers).
# Usage: sh tools/sora/hosttest/test_levels.sh [scratch dir]
set -e
REPO=$(cd "$(dirname "$0")/../../.." && pwd)
KIT="D:/recompiled games/TotK-0.5.2/build-kit"
# (s321 share3) the MP / level rules are LoK's runtime/sora_levels_core.h from SORA_BOTW_SRC (default D:/SoraBotW/src/sw-a41;
# only read), as in tools/sora/build_driver.sh
BOTW=${SORA_BOTW_SRC:-D:/SoraBotW/src/sw-a41}
[ -f "$BOTW/runtime/sora_levels_core.h" ] || { echo "test_levels: $BOTW has no runtime/sora_levels_core.h (sw-a41 s321 share3): too old"; exit 2; }
CC="$KIT/llvm/bin/clang.exe"
OUT=${1:-${TMP:-/tmp}}/levelstest
rm -rf "$OUT"
mkdir -p "$OUT"
"$CC" -O1 -Wall -Wextra -Wno-unused-function -fuse-ld=lld -I "$BOTW/runtime" -o "$OUT/sora_levels_test.exe" "$REPO/tools/sora/hosttest/sora_levels_test.c"
"$OUT/sora_levels_test.exe" "$OUT"
