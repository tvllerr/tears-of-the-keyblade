#!/bin/sh
# Host test of the title logo (s324 logo) and the loading-screen logo (s324 loadlogo): runtime/sora_logo.h (sora_logo_test.c,
# with the compiled defaults, the title one OFF, the loading one OFF and ON) and the logo tools
# (tools/sora/kh2bake/dev/test_logo_tears.py: ASTC + BC4 codecs, the art and the loading textures' model on made-up input;
# the install's python, no game files needed).
# Usage: sh tools/sora/hosttest/test_logo.sh [scratch dir]
set -e
REPO=$(cd "$(dirname "$0")/../../.." && pwd)
KIT="D:/recompiled games/TotK-0.5.2/build-kit"
CC="$KIT/llvm/bin/clang.exe"
OUT=${1:-${TMP:-/tmp}}/logotest
rm -rf "$OUT"
mkdir -p "$OUT"
"$CC" -O1 -Wall -Wextra -Werror -fuse-ld=lld -I "$REPO/runtime" -o "$OUT/sora_logo_test.exe" \
  "$REPO/tools/sora/hosttest/sora_logo_test.c"
"$OUT/sora_logo_test.exe"
"$CC" -O1 -Wall -Wextra -Werror -fuse-ld=lld -DSORA_LOGO_DEFAULT=0 -I "$REPO/runtime" -o "$OUT/sora_logo_test_off.exe" \
  "$REPO/tools/sora/hosttest/sora_logo_test.c"
"$OUT/sora_logo_test_off.exe"
# (s324 loadlogo) the loading-screen sub-switch (TOTK_SORA_LOGO_LOAD) with each compiled default
for LD in 0 1; do
  "$CC" -O1 -Wall -Wextra -Werror -fuse-ld=lld -DSORA_LOGO_LOAD_DEFAULT=$LD -I "$REPO/runtime" \
    -o "$OUT/sora_logo_test_load$LD.exe" "$REPO/tools/sora/hosttest/sora_logo_test.c"
  "$OUT/sora_logo_test_load$LD.exe"
done
# the art tools on made-up pictures (numpy + Pillow: Legend of Kairi's bake kit python by default)
KPY=${KPY:-D:/SoraBotW/sb/s310/rc/kit300/python/python.exe}
"$KPY" -B -E -P "$REPO/tools/sora/kh2bake/dev/test_logo_tears.py"
