#!/bin/sh
# Host test of sora_totk_hlbake.h (s324 hltears: LoK's Heartless core with the KH2 numbers from the bake = LoK's compiled ones):
# kit clang, LoK's sora_heartless_core.h + sora_heartless.h from SORA_BOTW_SRC (default D:/SoraBotW/src/sw-a41; needs its
# SORA_HL_HOST_TABLES switch), the bake: made fresh into <out>/hldata by this script (hl_bake.py --tables-only), or TOTK_SORA_HL_DIR.
# Usage: sh tools/sora/driver/hl_host_test.sh [out dir (default build/)] [-v]
set -e
REPO=$(cd "$(dirname "$0")/../../.." && pwd)
KIT="D:/recompiled games/TotK-0.5.2/build-kit"
BOTW=${SORA_BOTW_SRC:-D:/SoraBotW/src/sw-a41}
OUT=${1:-$REPO/build}
mkdir -p "$OUT"
grep -q "SORA_HL_HOST_TABLES_OK" "$BOTW/runtime/sora_heartless_core.h" || { echo "hl_host_test: $BOTW has no SORA_HL_HOST_TABLES switch"; exit 1; }
# LoK's COMPILED glue rows (sora_heartless.h: HL_OBJ_R, HlPax + HL_PAX, HL_SE_TRIG + HL_SE_NAME) for the differential check
LOKH="$BOTW/runtime/sora_heartless.h"
{ sed -n '/^static const float HL_OBJ_R\[HL_NKINDS\]/p' "$LOKH"
  sed -n '/^typedef struct { int8_t kind, el; int16_t bone; uint16_t flags; int se; } HlPax;/,/^};$/p' "$LOKH"
  sed -n '/^static const struct { int16_t slot, frame, se; } HL_SE_TRIG\[\]/p; /^static const char \*const HL_SE_NAME\[3\]/p' "$LOKH"; } > "$OUT/hl_lok_glue.inc"
for t in HL_OBJ_R HL_PAX HL_SE_TRIG HL_SE_NAME; do grep -q "$t" "$OUT/hl_lok_glue.inc" || { echo "hl_host_test: no $t in $LOKH"; exit 1; }; done
# (s325 sephtears) LoK's COMPILED frames of Sephiroth's mset (sora_boss_seph.h / _seph2.h: HL_SP_M(name, frame) = the frame in LoK)
grep -ho 'HL_SP_M([A-Z0-9_]*, [0-9]*)' "$BOTW/runtime/sora_boss_seph.h" "$BOTW/runtime/sora_boss_seph2.h" \
  | sed 's/HL_SP_M(\([A-Z0-9_]*\), \([0-9]*\))/{HLSPM_\1, \2},/' > "$OUT/hl_lok_seph_m.inc"
[ -s "$OUT/hl_lok_seph_m.inc" ] || { echo "hl_host_test: no HL_SP_M( in $BOTW/runtime/sora_boss_seph*.h (merge sw-a41's s325 sephtears)"; exit 1; }
"$KIT/llvm/bin/clang.exe" -O1 -Wall -Wextra -Werror -I "$REPO/tools/sora/driver" -I "$BOTW/runtime" -I "$OUT" \
  -o "$OUT/hl_host_test.exe" "$REPO/tools/sora/driver/hl_host_test.c" "$REPO/tools/sora/driver/hl_host_lok.c"
# (s325 pins) the bake it checks is made fresh here (tables only: JSON, no models), so it always has the current kinds (Dark Thorn too);
# TOTK_SORA_HL_DIR = a ready bake folder instead; KH2_EXTRACT = the KH2 extract root (default D:/KH2Extract)
if [ -z "$TOTK_SORA_HL_DIR" ]; then
  TOTK_SORA_HL_DIR="$OUT/hldata"; export TOTK_SORA_HL_DIR
  python -B "$REPO/tools/sora/kh2bake/hl_bake.py" --kh2 "${KH2_EXTRACT:-D:/KH2Extract}" --out "$TOTK_SORA_HL_DIR" --tables-only
fi
"$OUT/hl_host_test.exe" $2
