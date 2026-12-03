#!/bin/sh
# Sora in TotK, step 2: build the probe driver (tools/sora/probe/sora_probe.c) as game/sora_mod.dll with the install's
# clang, against build/v143/totk.dll.a. Linked to a temp name, then renamed over (the game runs a live copy of it).
# Usage: sh D:/SoraTotK/tools/sora/build_probe.sh [label]
set -e
REPO=$(cd "$(dirname "$0")/../.." && pwd)
KIT="D:/recompiled games/TotK-0.5.2/build-kit"
LABEL=${1:-probe}
"$KIT/llvm/bin/clang.exe" -O2 -shared -fuse-ld=lld -DPROBE_LABEL="\"$LABEL\"" -o "$REPO/game/sora_mod.tmp.dll" \
  "$REPO/tools/sora/probe/sora_probe.c" "$REPO/build/v143/totk.dll.a"
mv -f "$REPO/game/sora_mod.tmp.dll" "$REPO/game/sora_mod.dll"
echo "== game/sora_mod.dll ($LABEL)"
