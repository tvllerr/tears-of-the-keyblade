#!/bin/sh
# Host test of sora_totk_kbribbon.h (s321 kbribbon: each Keyblade's own ribbon look): kit clang, no game. DIFFERENTIAL against
# Legend of Kairi's runtime/sora_kbfx.h from SORA_BOTW_SRC (default D:/SoraBotW/src/sw-a41; only read), as build_driver.sh.
# The real pack's element names are read from [fx.bin] (default D:/SoraBotW/data/fx/fx.bin; only its header + element table).
# (s321 kbfx) + sora_totk_kbfx.h vs LoK's sparks / sounds / shed; the real [sfx.bin]'s name table is read too (only that).
# Usage: sh tools/sora/driver/kbribbon_test.sh [out dir (default build/)] [fx.bin] [sfx.bin]
set -e
REPO=$(cd "$(dirname "$0")/../../.." && pwd)
KIT="D:/recompiled games/TotK-0.5.2/build-kit"
BOTW=${SORA_BOTW_SRC:-D:/SoraBotW/src/sw-a41}
[ -f "$BOTW/runtime/sora_kbfx.h" ] || { echo "kbribbon_test: $BOTW has no runtime/sora_kbfx.h"; exit 2; }
OUT=${1:-$REPO/build}
mkdir -p "$OUT"
for o in 0 2; do
  "$KIT/llvm/bin/clang.exe" -O$o -Wall -Wextra -Werror -I "$REPO/tools/sora/driver" -I "$BOTW/runtime" \
    -o "$OUT/kbribbon_test.exe" "$REPO/tools/sora/driver/kbribbon_test.c"
  printf -- "-O%s: " "$o"
  "$OUT/kbribbon_test.exe" ${2:-D:/SoraBotW/data/fx/fx.bin} ${3:-D:/SoraBotW/data/sfx/sfx.bin}
done
