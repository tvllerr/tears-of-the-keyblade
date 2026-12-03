#!/bin/sh
# s319 world API test driver: build tools/sora/worldprobe/worldprobe.c as <game>/sora_mod.dll (kit clang, our
# build/v143/totk.dll.a, which must come from an exe with runtime/sora_world_win.c). Linked to a temp name, then
# renamed over (hot reload). Usage: sh tools/sora/worldprobe/build.sh [out dir (default the repo's game/)]
set -e
REPO=$(cd "$(dirname "$0")/../../.." && pwd)
KIT="D:/recompiled games/TotK-0.5.2/build-kit"
OUT=${1:-$REPO/game}
"$KIT/llvm/bin/clang.exe" -O2 -Wall -Wextra -shared -fuse-ld=lld -o "$OUT/sora_mod.tmp.dll" \
  "$REPO/tools/sora/worldprobe/worldprobe.c" "$REPO/build/v143/totk.dll.a"
mv -f "$OUT/sora_mod.tmp.dll" "$OUT/sora_mod.dll"
echo "== $OUT/sora_mod.dll (worldprobe)"
