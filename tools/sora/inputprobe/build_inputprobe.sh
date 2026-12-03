#!/bin/sh
# Sora in TotK s319: build the input-tap test driver (tools/sora/inputprobe/sora_inputprobe.c) as <out>/sora_mod.dll
# with the install's clang, against build/v143/totk.dll.a. Linked to a temp name, then renamed over.
# Usage: sh tools/sora/inputprobe/build_inputprobe.sh [out dir (default the repo's game/)]
set -e
REPO=$(cd "$(dirname "$0")/../../.." && pwd)
KIT="D:/recompiled games/TotK-0.5.2/build-kit"
OUT=${1:-$REPO/game}
"$KIT/llvm/bin/clang.exe" -O2 -Wall -Wextra -shared -fuse-ld=lld -o "$OUT/sora_mod.tmp.dll" \
  "$REPO/tools/sora/inputprobe/sora_inputprobe.c" "$REPO/build/v143/totk.dll.a"
mv -f "$OUT/sora_mod.tmp.dll" "$OUT/sora_mod.dll"
echo "== $OUT/sora_mod.dll (inputprobe)"
