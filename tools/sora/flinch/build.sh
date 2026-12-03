#!/bin/sh
# s319 flinch probe: build tools/sora/flinch/flinch_probe.c as this worktree's game/sora_mod.dll (kit clang, our totk.dll.a)
set -e
REPO=$(cd "$(dirname "$0")/../../.." && pwd)
KIT="D:/recompiled games/TotK-0.5.2/build-kit"
"$KIT/llvm/bin/clang.exe" -O2 -Wall $CFLAGS -shared -fuse-ld=lld -o "$REPO/game/sora_mod.tmp.dll" \
  "$REPO/tools/sora/flinch/${1:-flinch_probe}.c" "$REPO/build/v143/totk.dll.a"
mv -f "$REPO/game/sora_mod.tmp.dll" "$REPO/game/sora_mod.dll"
echo "== game/sora_mod.dll (${1:-flinch_probe})"
