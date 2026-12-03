#!/bin/sh
# Host test of runtime/sora_hud_party_math.h (s321 e1, the party / summon / pane layout maths): kit clang.
# Usage: sh tools/sora/driver/hudparty_test.sh [out dir (default build/)]
set -e
REPO=$(cd "$(dirname "$0")/../../.." && pwd)
KIT="D:/recompiled games/TotK-0.5.2/build-kit"
OUT=${1:-$REPO/build}
mkdir -p "$OUT"
"$KIT/llvm/bin/clang.exe" -O1 -Wall -Wextra -Werror -o "$OUT/hudparty_test.exe" "$REPO/tools/sora/driver/hudparty_test.c"
"$OUT/hudparty_test.exe"
