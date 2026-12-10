#!/bin/sh
# Host test of Legend of Kairi's runtime/sora_downspec_core.h (s328 tdownspec: the co-op driver's downed arrow + spectate camera,
# tools/sora/driver/sora_totk_netdownspec.h, uses it unchanged through -I): LoK's own runtime/test/downspec_test.c built with
# the TotK kit's clang (-Werror, -DSORA_TOTK). The Tears glue's own pure parts are in tnet_test.c. LoK's tree as
# build_driver.sh reads it (SORA_BOTW_SRC, default D:/SoraBotW/src/sw-a41). The co-op cores are not in the vendored
# third_party copy (that holds the single-player list): without a LoK tree this test is skipped (exit 0, one line).
# Usage: sh tools/sora/hosttest/test_downspec.sh [scratch dir]
set -e
REPO=$(cd "$(dirname "$0")/../../.." && pwd)
KIT="D:/recompiled games/TotK-0.5.2/build-kit"
CC="$KIT/llvm/bin/clang.exe"
BOTW=${SORA_BOTW_SRC:-D:/SoraBotW/src/sw-a41}
if [ ! -f "$BOTW/runtime/test/downspec_test.c" ]; then
  echo "test_downspec: SKIPPED (no $BOTW/runtime/test/downspec_test.c: the co-op core comes from a Legend of Kairi tree, set SORA_BOTW_SRC)"
  exit 0
fi
OUT=${1:-${TMP:-/tmp}}/downspectest
mkdir -p "$OUT"
command -v cygpath >/dev/null 2>&1 && { TMP=$(cygpath -w "$OUT"); TEMP=$TMP; export TMP TEMP; }
"$CC" -O1 -Wall -Wextra -Werror -DSORA_TOTK -fuse-ld=lld -I "$BOTW/runtime" -o "$OUT/downspec_test.exe" "$BOTW/runtime/test/downspec_test.c"
"$OUT/downspec_test.exe"
