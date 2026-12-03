#!/bin/sh
# Sora in TotK (s320 menu A2): build the paused-tick / inject probe (sora_pauseprobe.c) as <game dir>/sora_mod.dll with
# the install's clang, against build/v143/totk.dll.a (an exe with sora_totk_inject). Linked to a temp name, then renamed
# over (hot reload). Usage: sh tools/sora/pauseprobe/build.sh [game dir (default the repo's game/)]
set -e
REPO=$(cd "$(dirname "$0")/../../.." && pwd)
KIT="D:/recompiled games/TotK-0.5.2/build-kit"
OUT=${1:-$REPO/game}
"$KIT/llvm/bin/clang.exe" -O2 -Wall -Wextra -shared -fuse-ld=lld -o "$OUT/sora_mod.tmp.dll" \
  "$REPO/tools/sora/pauseprobe/sora_pauseprobe.c" "$REPO/build/v143/totk.dll.a"
mv -f "$OUT/sora_mod.tmp.dll" "$OUT/sora_mod.dll"
echo "== $OUT/sora_mod.dll (pauseprobe)"
