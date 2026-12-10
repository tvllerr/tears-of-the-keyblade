#!/bin/sh
# Host test of sora_totk_camp.h (s320 menu A3, KH2's pause menu glue): kit clang, Sora in BotW's menu pages through -I
# (SORA_BOTW_SRC, read only; needs the s320 camp hooks), the baked camp_seq.bin read only.
# Usage: sh tools/sora/driver/camp_test.sh [out dir (default build/)]
set -e
REPO=$(cd "$(dirname "$0")/../../.." && pwd)
KIT="D:/recompiled games/TotK-0.5.2/build-kit"
BOTW=${SORA_BOTW_SRC:-D:/SoraBotW/src/sw-a41}
OUT=${1:-$REPO/build}
mkdir -p "$OUT"
# (s320 menub) the Keyblade rows from the bake when the tree has the hook (as build_driver.sh)
KB_D=-DSORA_KB_RUNTIME
grep -q SORA_KB_RUNTIME "$BOTW/runtime/sora_kb.h" 2>/dev/null || KB_D=-DSORA_TOTK_NO_KB
AB_D=-DSORA_AB_RUNTIME   # (s320 menuc: the ability rows from the bake, as build_driver.sh)
grep -q SORA_AB_RUNTIME "$BOTW/runtime/sora_abil.h" 2>/dev/null || AB_D=-DSORA_TOTK_NO_ABIL
"$KIT/llvm/bin/clang.exe" -O1 -Wall -Wextra -Werror -DSORA_NO_COOPDBG $KB_D $AB_D -fuse-ld=lld -I "$BOTW/runtime" -I "$REPO/runtime" \
  -I "$REPO/tools/sora/driver" -o "$OUT/camp_test.exe" "$REPO/tools/sora/driver/camp_test.c"
"$OUT/camp_test.exe" "${CAMP_SEQ:-D:/SoraBotW/data/hud/camp_seq.bin}"
# (s325 tcoop06) the co-op driver's menu: LoK's Co-op Tests rows in (no -DSORA_NO_COOPDBG), when the tree has the page hook
if grep -q CP_DB_COOP_ROW "$BOTW/runtime/sora_camp_page.h" 2>/dev/null; then
  "$KIT/llvm/bin/clang.exe" -O1 -Wall -Wextra -Werror $KB_D $AB_D -fuse-ld=lld -I "$BOTW/runtime" -I "$REPO/runtime"     -I "$REPO/tools/sora/driver" -o "$OUT/camp_test_coop.exe" "$REPO/tools/sora/driver/camp_test.c"
  "$OUT/camp_test_coop.exe" "${CAMP_SEQ:-D:/SoraBotW/data/hud/camp_seq.bin}"
else echo "camp_test: (no s325 CP_DB_COOP_ROW hook in $BOTW: the co-op menu build skipped)"; fi
