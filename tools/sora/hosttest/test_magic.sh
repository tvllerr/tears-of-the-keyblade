#!/bin/sh
# Host test of tools/sora/driver/sora_totk_magic.h (sora_magic_test.c, SORA_MG_HOST) with the install's clang. With
# KH2's 03system.bin present (D:/KH2Extract, or $KH2_03SYSTEM), also checks the spells' MP costs + MpChargeTime there.
# Usage: sh tools/sora/hosttest/test_magic.sh [scratch dir]
set -e
REPO=$(cd "$(dirname "$0")/../../.." && pwd)
KIT="D:/recompiled games/TotK-0.5.2/build-kit"
# (s321 share3) the MP / level rules are LoK's runtime/sora_mp_core.h from SORA_BOTW_SRC (default D:/SoraBotW/src/sw-a41;
# only read), as in tools/sora/build_driver.sh
BOTW=${SORA_BOTW_SRC:-D:/SoraBotW/src/sw-a41}
[ -f "$BOTW/runtime/sora_mp_core.h" ] || { echo "test_magic: $BOTW has no runtime/sora_mp_core.h (sw-a41 s321 share3): too old"; exit 2; }
CC="$KIT/llvm/bin/clang.exe"
OUT=${1:-${TMP:-/tmp}}/magictest
SYS=${KH2_03SYSTEM:-D:/KH2Extract/kh2_first/original/03system.bin}
rm -rf "$OUT"
mkdir -p "$OUT"
"$CC" -O1 -Wall -Wextra -Werror -Wno-unused-function -fuse-ld=lld -I "$BOTW/runtime" -o "$OUT/sora_magic_test.exe" "$REPO/tools/sora/hosttest/sora_magic_test.c"
"$OUT/sora_magic_test.exe" "$SYS"
