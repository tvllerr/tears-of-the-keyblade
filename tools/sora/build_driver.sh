#!/bin/sh
# Sora in TotK, step 6 + 8: build Sora's puppet driver (tools/sora/driver/sora_totk.c + sora_totk_combo.h + the KH2
# sound player sora_totk_sfx.c) as <game>/sora_mod.dll with the install's clang, -DSORA_TOTK, against
# build/v143/totk.dll.a (needs the step 8 exe: sora_totk_pad / sora_totk_block) and the kit's SDL3 (game/SDL3.dll).
# KH2 Sora's numbers come from Sora in BotW's generated runtime/sora_params.h and its sound player is BotW's
# runtime/sora_sfx.c, built unchanged (SORA_BOTW_SRC, default D:/SoraBotW/src/sw-a41; only read): it is copied into a
# temp folder first so its quoted includes take tools/sora/driver/sfx_shim/ (see sora_totk_sfx.c).
# Linked to a temp name, then renamed over (the game runs a live copy of it: hot reload).
# Usage: sh tools/sora/build_driver.sh [label] [out dir (default the repo's game/)]
set -e
REPO=$(cd "$(dirname "$0")/../.." && pwd)
KIT="D:/recompiled games/TotK-0.5.2/build-kit"
# (s322) a dev PC reads the live Legend of Kairi tree; any other clone builds from the vendored copy (tools/sora/sync_lok.sh)
BOTW=${SORA_BOTW_SRC:-D:/SoraBotW/src/sw-a41}
[ -z "$SORA_BOTW_SRC" ] && [ ! -d "$BOTW/runtime" ] && BOTW="$REPO/third_party/legend-of-kairi"
LABEL=${1:-sora}
OUT=${2:-$REPO/game}
TMPD="$REPO/build/sora_driver_tmp"
mkdir -p "$TMPD"
# (s322) clang's temp files go to this build's own folder (the default user temp failed with "unable to make temporary file")
command -v cygpath >/dev/null 2>&1 && { TMP=$(cygpath -w "$TMPD"); TEMP=$TMP; export TMP TEMP; }
cp -f "$BOTW/runtime/sora_sfx.c" "$TMPD/sora_sfx.c"
DRV="$REPO/tools/sora/driver"
# (s320 menu A3) KH2's menu pages come from that tree through -I: say which commit was read (here + the driver's log)
BOTW_C=$(git -C "$BOTW" rev-parse --short=8 HEAD 2>/dev/null || echo unknown)
[ -f "$BOTW/SYNC.md" ] && BOTW_C="vendored $(sed -n 's/^commit: \([0-9a-f]*\).*/\1/p' "$BOTW/SYNC.md")"
[ ! -f "$BOTW/SYNC.md" ] && [ -n "$(git -C "$BOTW" status --porcelain -- runtime 2>/dev/null)" ] && BOTW_C="$BOTW_C+dirty"
BOTW_B=$(git -C "$BOTW" rev-parse --abbrev-ref HEAD 2>/dev/null || echo "?")
echo "== Sora in BotW pages: $BOTW @ $BOTW_C ($BOTW_B)"
# a tree without the s320 camp hooks (CP_DB_NSHOWN, sw-a41 b320-menulabel): the driver builds without the menu (logged)
CAMP_D=
grep -q CP_DB_NSHOWN "$BOTW/runtime/sora_camp_page.h" 2>/dev/null || { CAMP_D=-DSORA_TOTK_NO_CAMP; echo "== (no s320 camp hooks in that tree: no KH2 menu in this driver)"; }
# (s320 menub) a tree with the SORA_KB_RUNTIME hook (sw-a41 b320-menub): no compiled Keyblade table, the rows come from the
# bake (sora_totk_kb.h); without it: no Keyblades slice (the Kingdom Key as before, the old compiled table in the menu)
KB_D=-DSORA_KB_RUNTIME
grep -q SORA_KB_RUNTIME "$BOTW/runtime/sora_kb.h" 2>/dev/null || { KB_D=-DSORA_TOTK_NO_KB; echo "== (no s320 menub hook in that tree: no Keyblades in this driver)"; }
# (s320 menuc) the same for the abilities (SORA_AB_RUNTIME, sw-a41 b320-menuc): no compiled ability table, rows from the bake
AB_D=-DSORA_AB_RUNTIME
grep -q SORA_AB_RUNTIME "$BOTW/runtime/sora_abil.h" 2>/dev/null || { AB_D=-DSORA_TOTK_NO_ABIL; echo "== (no s320 menuc hook in that tree: no abilities in this driver)"; }
# (s321 share) LoK's pure cores the driver compiles from that tree (no copy here; recon/s321/S321_HELPER_SHARE.md): a tree
# without one is too old for this driver (stop: the feature has no Tears-side copy to fall back to)
for c in sora_orbs_core.h sora_chestabil_core.h sora_kbgyro_core.h sora_levels_core.h sora_mp_core.h sora_items_core.h sora_retarget_core.h sora_limit_core.h sora_kbthrow_core.h sora_combo_core.h sora_target_core.h sora_heartless_core.h sora_ready_core.h; do
  [ -f "$BOTW/runtime/$c" ] || { echo "== $BOTW has no runtime/$c (sw-a41 s321 share + share2 + share3 + share4 + share5 + share6 + share7 + s328 readystate or newer): merge sora-a41 there or set SORA_BOTW_SRC"; exit 1; }
done
# (s324 tcoop01) SORA_TOTK_NET=1 = the CO-OP driver: Legend of Kairi's net core (sora_net.h: UDP, room key, peers, SNAP) +
# tools/sora/driver/sora_totk_net.h, linked with Winsock. Unset / 0 (default) = the single-player driver exactly as before
# (no net source compiled, no Winsock); in the co-op driver net still stays off until TOTK_SORA_NET=1.
NET_D=; NET_L=
# (s325 tcoop06) -DSORA_CLOCK_NO_EXE: LoK's room clock takes Tears' exe calls from sora_totk_netclock.h, not BotW's export names
[ "${SORA_TOTK_NET:-0}" = 1 ] && { NET_D="-DSORA_TOTK_NET -DSORA_CLOCK_NO_EXE"; NET_L=-lws2_32; echo "== CO-OP driver (SORA_TOTK_NET=1): net core + Winsock"; }
# (s325 tcoop06, plan row M1) the co-op driver gets LoK's Debug page "Co-op Tests" status rows (sora_totk_netdbg.h) when LoK's
# tree has the page hook CP_DB_COOP_ROW (sw-a41 b325-tcoop06); the single-player driver keeps -DSORA_NO_COOPDBG as before
COOPDBG_D=-DSORA_NO_COOPDBG
if [ -n "$NET_D" ]; then
  if grep -q CP_DB_COOP_ROW "$BOTW/runtime/sora_camp_page.h" 2>/dev/null; then COOPDBG_D=; echo "== CO-OP driver: the Debug page's Co-op Tests rows";
  else echo "== (no s325 CP_DB_COOP_ROW hook in that tree: no Co-op Tests rows in this co-op driver)"; fi
fi
# (s341 tmeltynet, co-op plan stage 8) SORA_TOTK_MELTY=1 (with SORA_TOTK_NET=1) = the MELTY multiplayer driver: Legend of Kairi's Melty
# Net connector (runtime/melty/: Melty's C++ client + its glue, NOT MIT, export-ignore'd) compiled with the kit's clang++ and linked
# in, -DSORA_MELTY (LoK runtime/sora_net_sock.h: the real connector in place of its no-op stand-ins; the room is asked only when
# Melty started the game, sora_totk_netcore.h). The C++ runtime is linked statically (LoK Makefile: the game ships none).
# Unset / 0 (default) = the GitHub multiplayer driver exactly as before (no connector, no C++). LoK's own switch is NO_MELTY=1.
MELTY_D=; MELTY_O=; MELTY_L=
if [ "${SORA_TOTK_MELTY:-0}" = 1 ]; then
  [ -n "$NET_D" ] || { echo "== SORA_TOTK_MELTY=1 needs SORA_TOTK_NET=1 (the Melty room is the co-op driver's)"; exit 1; }
  [ -f "$BOTW/runtime/melty/sora_melty.cpp" ] || { echo "== $BOTW has no runtime/melty/ (the Melty connector): no Melty driver"; exit 1; }
  echo "== MELTY driver (SORA_TOTK_MELTY=1): Melty Net connector from $BOTW/runtime/melty (not MIT: never in a public source)"
  for u in sora_melty melty_net_impl; do
    "$KIT/llvm/bin/clang++.exe" -std=c++17 -O2 -Wall -Wno-unused-function -c "$BOTW/runtime/melty/$u.cpp" -o "$TMPD/$u.o"
  done
  MELTY_D=-DSORA_MELTY; MELTY_O="$TMPD/sora_melty.o $TMPD/melty_net_impl.o"; MELTY_L="-static -lc++"
fi
"$KIT/llvm/bin/clang.exe" -O2 -Wall -Wextra -shared -fuse-ld=lld -DSORA_TOTK $COOPDBG_D $CAMP_D $KB_D $AB_D $NET_D $MELTY_D -DDRIVER_LABEL="\"$LABEL\"" \
  -DSORA_BOTW_COMMIT="\"$BOTW_C ($BOTW_B)\"" \
  -I "$DRV/sfx_shim" -I "$TMPD" -I "$BOTW/runtime" -I "$REPO/runtime" -I "$KIT/runtime/deps/include" \
  -o "$OUT/sora_mod.tmp.dll" "$DRV/sora_totk.c" "$DRV/sora_totk_sfx.c" "$REPO/build/v143/totk.dll.a" \
  "$KIT/runtime/deps/lib/libSDL3.dll.a" $MELTY_O $NET_L $MELTY_L
mv -f "$OUT/sora_mod.tmp.dll" "$OUT/sora_mod.dll"
echo "== $OUT/sora_mod.dll ($LABEL)"
