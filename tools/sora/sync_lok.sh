#!/bin/sh
# (s322) Copy the Legend of Kairi files the Tears driver compiles into third_party/legend-of-kairi/runtime, so the public
# repo builds without a Legend of Kairi checkout. The list is exactly what clang reads (-MM with build_driver.sh's flags),
# never a hand list, and never runtime/melty/. Run it from a dev PC whenever the shared cores change (before a release).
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
LIST=$("$KIT/llvm/bin/clang.exe" -MM -DSORA_TOTK -DSORA_NO_COOPDBG -DSORA_KB_RUNTIME -DSORA_AB_RUNTIME \
  -I "$DRV/sfx_shim" -I "$TMPD" -I "$LOK/runtime" -I "$REPO/runtime" -I "$KIT/runtime/deps/include" \
  "$DRV/sora_totk.c" "$DRV/sora_totk_sfx.c" "$TMPD/sora_sfx.c" | tr ' ' '\n' | grep "$LOK/runtime/" | sed "s#.*$LOK/runtime/##" | sort -u)
echo "$LIST" | grep -q melty && { echo "== refusing: a melty/ file is in the list"; exit 1; }
rm -rf "$DST/runtime"; mkdir -p "$DST/runtime"
for f in $LIST sora_sfx.c; do cp -f "$LOK/runtime/$f" "$DST/runtime/$f"; done
cp -f "$LOK/LICENSE" "$DST/LICENSE"
C=$(git -C "$LOK" rev-parse --short=8 HEAD); B=$(git -C "$LOK" rev-parse --abbrev-ref HEAD)
cat > "$DST/SYNC.md" <<EOF
# Legend of Kairi runtime files (vendored)

Copied by \`tools/sora/sync_lok.sh\` from Legend of Kairi (Sora in Breath of the Wild, https://github.com/tvllerr/legend-of-kairi)
$B @ $C. These are the files the Tears driver compiles (KH2 combo / target / menu cores, Sora's KH2 numbers, the sound
player). Don't edit them here: change them in Legend of Kairi and run the script again. MIT, see LICENSE.

commit: $C ($B)
files: $(echo $LIST sora_sfx.c | wc -w)
EOF
echo "== $DST: $(ls "$DST/runtime" | wc -l) files from $B @ $C"
