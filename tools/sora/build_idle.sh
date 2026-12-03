#!/bin/sh
# Sora in TotK, step 4: build the idle driver (tools/sora/idle/sora_idle.c) as game/sora_mod.dll with the install's
# clang, against build/v143/totk.dll.a. Linked to a temp name, then renamed over (the game runs a live copy of it).
# Usage: sh D:/SoraTotK/tools/sora/build_idle.sh [label] [out dir (default the repo's game/)]
set -e
REPO=$(cd "$(dirname "$0")/../.." && pwd)
KIT="D:/recompiled games/TotK-0.5.2/build-kit"
LABEL=${1:-idle}
OUT=${2:-$REPO/game}
"$KIT/llvm/bin/clang.exe" -O2 -Wall -Wextra -shared -fuse-ld=lld -DIDLE_LABEL="\"$LABEL\"" -o "$OUT/sora_mod.tmp.dll" \
  "$REPO/tools/sora/idle/sora_idle.c" "$REPO/build/v143/totk.dll.a"
mv -f "$OUT/sora_mod.tmp.dll" "$OUT/sora_mod.dll"
echo "== $OUT/sora_mod.dll ($LABEL)"
