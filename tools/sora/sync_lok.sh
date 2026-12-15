#!/bin/sh
# (s322) Copy the Legend of Kairi files the Tears driver compiles into third_party/legend-of-kairi/runtime, so the public
# repo builds without a Legend of Kairi checkout. The list is exactly what clang reads (-MM with build_driver.sh's flags),
# never a hand list, and never runtime/melty/ in that list (s341: the connector folder is copied whole below, export-ignore'd). Run it from a dev PC whenever the shared cores change (before a release).
# Usage: sh tools/sora/sync_lok.sh [LoK tree, default D:/SoraBotW/src/sw-a41]
set -e
REPO=$(cd "$(dirname "$0")/../.." && pwd)
KIT="D:/recompiled games/TotK-0.5.2/build-kit"
LOK=${1:-D:/SoraBotW/src/sw-a41}
DST="$REPO/third_party/legend-of-kairi"
TMPD="$REPO/build/sora_driver_tmp"; DRV="$REPO/tools/sora/driver"
mkdir -p "$TMPD"
command -v cygpath >/dev/null 2>&1 && { TMP=$(cygpath -w "$TMPD"); TEMP=$TMP; export TMP TEMP; }
cp -f "$LOK/runtime/sora_sfx.c" "$TMPD/sora_sfx.c"
# (s334 rel013) BOTH drivers' lists, with build_driver.sh's own flags (single player: -DSORA_NO_COOPDBG; co-op: -DSORA_TOTK_NET
# -DSORA_CLOCK_NO_EXE, Co-op Tests rows on), joined: the public repo must build either kind. clang must succeed (a #error used to
# cut the co-op list short and still copy). SORA_TOTK_NET is no longer read.
deps() {
  "$KIT/llvm/bin/clang.exe" -MM -DSORA_TOTK -DSORA_KB_RUNTIME -DSORA_AB_RUNTIME "$@"     -I "$DRV/sfx_shim" -I "$TMPD" -I "$LOK/runtime" -I "$REPO/runtime" -I "$KIT/runtime/deps/include"     "$DRV/sora_totk.c" "$DRV/sora_totk_sfx.c" "$TMPD/sora_sfx.c" > "$TMPD/deps.txt" || { echo "== clang -MM failed ($*): nothing copied"; exit 1; }
  tr ' ' '
' < "$TMPD/deps.txt" | grep "$LOK/runtime/" | sed "s#.*$LOK/runtime/##"
}
LIST=$( { deps -DSORA_NO_COOPDBG; deps -DSORA_TOTK_NET -DSORA_CLOCK_NO_EXE; } | sort -u)
[ -n "$LIST" ] || { echo "== empty file list"; exit 1; }
# (s324 tcoop01: the co-op list holds sora_melty_types.h, LoK's own MIT header of plain lab-call numbers that sora_net_sock.h
# reads for its no-op stand-ins; only the connector folder runtime/melty/ is refused)
echo "$LIST" | grep -q '^melty/' && { echo "== refusing: a melty/ file is in the list"; exit 1; }
rm -rf "$DST/runtime"; mkdir -p "$DST/runtime"
for f in $LIST sora_sfx.c; do mkdir -p "$(dirname "$DST/runtime/$f")"; cp -f "$LOK/runtime/$f" "$DST/runtime/$f"; done
# (s341 tmeltynet round 2) the Melty driver's own MIT extras: only its -DSORA_MELTY build includes them (sora_totk_meltynote.h), so
# clang -MM above never lists them
MELTY_EXTRA="sora_net_pilot.h"
for f in $MELTY_EXTRA; do cp -f "$LOK/runtime/$f" "$DST/runtime/$f"; done
# (s324 tcoop01) Monocypher's own licence + source record travel with it (co-op list only)
if echo "$LIST" | grep -q third_party/monocypher/; then
  cp -f "$LOK/runtime/third_party/monocypher/LICENSE" "$LOK/runtime/third_party/monocypher/UPSTREAM.txt" "$DST/runtime/third_party/monocypher/"
fi
cp -f "$LOK/LICENSE" "$DST/LICENSE"
# (s341 tmeltynet) Legend of Kairi's Melty Net connector, whole (the Melty multiplayer DLL: build_driver.sh SORA_TOTK_MELTY=1). NOT MIT
# (under Melty's own licence (Melty mashups only)): export-ignore'd in .gitattributes, so it never reaches the public source (meltycheck.py)
MELTY_N=0
if [ -f "$LOK/runtime/melty/sora_melty.cpp" ]; then
  mkdir -p "$DST/runtime/melty"
  for f in "$LOK"/runtime/melty/*; do [ -f "$f" ] && cp -f "$f" "$DST/runtime/melty/" && MELTY_N=$((MELTY_N + 1)); done
fi
C=$(git -C "$LOK" rev-parse --short=8 HEAD); B=$(git -C "$LOK" rev-parse --abbrev-ref HEAD)
cat > "$DST/SYNC.md" <<EOF
# Legend of Kairi runtime files (vendored)

Copied by \`tools/sora/sync_lok.sh\` from Legend of Kairi (Sora in Breath of the Wild, https://github.com/tvllerr/legend-of-kairi)
$B @ $C. These are the files the Tears driver compiles (KH2 combo / target / menu cores, Sora's KH2 numbers, the sound
player). Don't edit them here: change them in Legend of Kairi and run the script again. MIT, see LICENSE.

commit: $C ($B)
files: $(echo $LIST sora_sfx.c $MELTY_EXTRA | wc -w)
EOF
[ "$MELTY_N" -gt 0 ] && cat >> "$DST/SYNC.md" <<EOF

runtime/melty/ ($MELTY_N files, the same commit): Legend of Kairi's Melty Net connector (Melty's client + its glue, README.txt there).
NOT MIT: under Melty's own licence (Melty mashups only). Built only into the Melty multiplayer DLL (tools/sora/build_driver.sh SORA_TOTK_MELTY=1) and
export-ignore'd (.gitattributes): never in the public source.
EOF
cat >> "$DST/SYNC.md" <<EOF

runtime/sora_net_pilot.h (s341 tmeltynet round 2, the same commit, MIT): Melty's autopilot core, included only by the Melty
multiplayer DLL (tools/sora/driver/sora_totk_meltynote.h), so sync_lok.sh copies it by name (MELTY_EXTRA).
EOF
echo "== $DST: $(ls "$DST/runtime" | wc -l) files from $B @ $C"
