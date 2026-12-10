#!/bin/sh
# Host test of runtime/sora_host_win.c (tools/sora/hosttest/sora_host_test.c) + sora_world_screens.h (sora_screens_test.c) with the install's clang: builds the test
# exe and two fake drivers into a fresh folder (the test writes sora_mod.dll + live copies next to its exe), runs it.
# Usage: sh tools/sora/hosttest/test_host.sh [scratch dir]
set -e
REPO=$(cd "$(dirname "$0")/../../.." && pwd)
KIT="D:/recompiled games/TotK-0.5.2/build-kit"
CC="$KIT/llvm/bin/clang.exe"
OUT=${1:-${TMP:-/tmp}}/hosttest
rm -rf "$OUT"
mkdir -p "$OUT"
T="$REPO/tools/sora/hosttest"
# sora_host_win.c includes the lift's generated layout.h (not in a clean tree): use this tree's generated/v143 when present,
# else the main checkout's (read only), or GEN=<dir with layout.h>. No layout.h anywhere = skip with a message (exit 0).
GEN=${GEN:-$REPO/generated/v143}
[ -f "$GEN/layout.h" ] || GEN=D:/SoraTotK/generated/v143
if [ ! -f "$GEN/layout.h" ]; then echo "SKIP test_host: no generated layout.h (lift first, or GEN=<dir>)"; exit 0; fi
"$CC" -O1 -Wall -Wextra -shared -fuse-ld=lld -DFAKE_ID=1 -o "$OUT/fake_a.dll" "$T/fake_driver.c"
"$CC" -O1 -Wall -Wextra -shared -fuse-ld=lld -DFAKE_ID=2 -o "$OUT/fake_b.dll" "$T/fake_driver.c"
"$CC" -O1 -Wall -Wextra -shared -fuse-ld=lld -DFAKE_ID=3 -DNO_FRAME -o "$OUT/fake_noframe.dll" "$T/fake_driver.c"
"$CC" -O1 -Wall -Wextra -shared -fuse-ld=lld -DFAKE_ID=4 -DWITH_PRESENT -o "$OUT/fake_present.dll" "$T/fake_driver.c"
"$CC" -O1 -Wall -Wextra -fuse-ld=lld -I "$REPO/runtime" -I "$GEN" -o "$OUT/sora_host_test.exe" "$T/sora_host_test.c"
"$OUT/sora_host_test.exe"
# (s320 rev3 F2) the world API's menu-screen deny list (runtime/sora_world_screens.h)
"$CC" -O1 -Wall -Wextra -Werror -fuse-ld=lld -I "$REPO/runtime" -o "$OUT/sora_screens_test.exe" "$T/sora_screens_test.c"
"$OUT/sora_screens_test.exe"
