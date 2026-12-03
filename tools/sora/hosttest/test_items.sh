#!/bin/sh
# Host test of tools/sora/driver/sora_totk_items.h (sora_items_test.c: SORA_IT_HOST over magic's SORA_MG_HOST menu and
# abilcmd's SORA_AB_HOST page) with the install's clang. Usage: sh tools/sora/hosttest/test_items.sh [scratch dir]
set -e
REPO=$(cd "$(dirname "$0")/../../.." && pwd)
KIT="D:/recompiled games/TotK-0.5.2/build-kit"
# (s321 share3 / share5) the MP / level rules and the KH2 item rules are LoK's runtime/sora_mp_core.h + sora_items_core.h from SORA_BOTW_SRC (default D:/SoraBotW/src/sw-a41;
# only read), as in tools/sora/build_driver.sh
BOTW=${SORA_BOTW_SRC:-D:/SoraBotW/src/sw-a41}
[ -f "$BOTW/runtime/sora_mp_core.h" ] || { echo "test_items: $BOTW has no runtime/sora_mp_core.h (sw-a41 s321 share3): too old"; exit 2; }
[ -f "$BOTW/runtime/sora_items_core.h" ] || { echo "test_items: $BOTW has no runtime/sora_items_core.h (sw-a41 s321 share5): too old"; exit 2; }
CC="$KIT/llvm/bin/clang.exe"
OUT=${1:-${TMP:-/tmp}}/itemstest
rm -rf "$OUT"
mkdir -p "$OUT"
"$CC" -O1 -Wall -Wextra -Werror -Wno-unused-function -fuse-ld=lld -I "$BOTW/runtime" -o "$OUT/sora_items_test.exe" "$REPO/tools/sora/hosttest/sora_items_test.c"
"$OUT/sora_items_test.exe"
