#!/bin/sh
# Sora in TotK: lift + build the dev totk.exe of this tree, then copy it into the dev game folder.
#
# The compiler, libraries, ninja and PGO profile come from the user's TotK Recomp install (its build kit), which is only
# READ. The ExeFS and RomFS are read from there too: build_game.py bakes those two paths into totk.exe as defaults, and
# the dev game folder has no exefs/ or romfs/ of its own, so the dev exe reads the install's (runtime/main.c portable_paths).
# Nothing is ever written into the install.
#
# Usage (Git bash, from anywhere):  sh D:/SoraTotK/tools/sora/build_dev.sh [lift] [build] [install]
#   no arguments = all three. lift = recomp/gen.py into generated/v143 (only changed chunks are lifted again).
#   build = tools/build_game.py into build/v143 at low priority. install = copy totk.exe + romfs-index.bin into game/
#   (refused while a totk.exe runs from game/).
# Measured s318 (12 threads, nice 10): lift 2 min 22 s; clean compile ~12 min (564 objects: 466 took 9 min 30 s), link 1.3 s;
# a rebuild compiles only what changed. The version line reads VERSION (0.5.2-rc1); a release folder adds +<git hash>.
#
# Compile cache (s319): the build step puts ccache (MSYS2 UCRT64) in front of clang through build_game.py's own launcher
# hook (env SCCACHE + its dev switch --compiler-cache, tools/build_game.py cc_line), one cache shared by every checkout + worktree in
# D:/SoraTotK-cache (20 GB cap, hash_dir off: see its ccache.conf). A fresh worktree at a commit some checkout already
# built compiles from the cache. SORA_CCACHE=0 = off (plain clang, exactly the old command). Switching it on or off in a
# build folder changes the compile command, so Ninja recompiles everything once (from the cache when switching on).
# Measured s319 (PC at 100% from other builds, nice 19): cold cache 16 min 10 s (all 566 misses), second worktree at the
# same commit 27 s (565 hits; build/v143/modules.c always compiles: it names this checkout's game/profile path).
# A fresh worktree's lift starts from a copy of the main checkout's generated/v143 (below): 9 min -> 6 s when recomp/ is
# unchanged. Objects match a plain build except the COFF header time stamp clang writes into every object.
# This build's hits/misses: printed after the build (from build/v143/ccache-stats.log). Whole cache:
#   CCACHE_DIR=D:/SoraTotK-cache /c/msys64/ucrt64/bin/ccache.exe -s   (-C empties the cache)
set -e
REPO=$(cd "$(dirname "$0")/../.." && pwd)
INSTALL="D:/recompiled games/TotK-0.5.2"
KIT="$INSTALL/build-kit"
GAME="$REPO/game"
VER=v143
PY="$REPO/.venv/Scripts/python.exe"
CCACHE_EXE="C:/msys64/ucrt64/bin/ccache.exe"
CACHE_DIR="D:/SoraTotK-cache"
steps="$*"; [ -z "$steps" ] && steps="lift build install"

[ -x "$PY" ] || { echo "no .venv: uv venv --python 3.12 .venv && uv pip install --python .venv/Scripts/python.exe -r tools/requirements.txt"; exit 1; }

# Settings live in the cache's own ccache.conf, so a by-hand build_game.py run with the same two env vars
# (SCCACHE + CCACHE_DIR) gets the same keys. hash_dir = false: the runtime/ objects are built with -g, and with the
# default the build folder's path is part of their key, so no other worktree could ever hit them.
use_ccache() {
  [ "${SORA_CCACHE:-1}" = 0 ] && { unset SCCACHE; echo "== compile cache off (SORA_CCACHE=0)"; return; }
  # (s319 rev2 N7) an SCCACHE from the caller's environment must not reach build_game.py when ccache is missing
  [ -x "$CCACHE_EXE" ] || { unset SCCACHE; echo "== compile cache off: no $CCACHE_EXE"; return; }
  mkdir -p "$CACHE_DIR"
  # (s319 rev2 N6) runtime/ui/menu.cpp #embeds fonts/Roboto-Medium.ttf. Measured s319 with ccache 4.14.2 + the kit's
  # clang 23 (sb/s319/rev2fix/embedtest): ccache sees the #embed, skips direct mode for that file and hashes the
  # preprocessed output, which holds the font bytes (a changed embedded file = a miss, C and C++). An older ccache is
  # not checked: for it every compile also hashes the embedded files (CCACHE_EXTRAFILES), so a font change can never
  # hit a stale object. Not set for 4.14+ (it would change every cache key and cost one cold rebuild for nothing).
  ccv=$("$CCACHE_EXE" --version 2>/dev/null | sed -n '1s/^ccache version \([0-9]*\)\.\([0-9]*\).*/\1 \2/p')
  if [ -z "$ccv" ] || [ "${ccv% *}" -lt 4 ] || { [ "${ccv% *}" -eq 4 ] && [ "${ccv#* }" -lt 14 ]; }; then
    export CCACHE_EXTRAFILES="$REPO/runtime/ui/fonts/Roboto-Medium.ttf"
    echo "== ccache older than 4.14 (${ccv:-unknown}): embedded font hashed into every key (CCACHE_EXTRAFILES)"
  fi
  [ -f "$CACHE_DIR/ccache.conf" ] || printf '%s\n' "max_size = 20G" "hash_dir = false" > "$CACHE_DIR/ccache.conf"
  # this build's own hit/miss count (the cache's -s stats mix every worktree's builds)
  mkdir -p "$REPO/build/$VER"; rm -f "$REPO/build/$VER/ccache-stats.log"
  export SCCACHE="$CCACHE_EXE" CCACHE_DIR="$CACHE_DIR" CCACHE_STATSLOG="$REPO/build/$VER/ccache-stats.log"
  echo "== compile cache: ccache in $CACHE_DIR (SORA_CCACHE=0 = off)"
}

for s in $steps; do
  case $s in
  lift)
    echo "== lift -> generated/$VER"
    # A fresh worktree starts from a copy of the main checkout's lift (mtimes kept): gen.py then re-emits only the chunks
    # whose inputs changed (its lift_cache.json keys + SHA-256 check every reused file), instead of all 418.
    # SORA_SEED_LIFT=0 = off.
    MAIN=$(cd "$REPO" && cd "$(git rev-parse --git-common-dir)/.." && pwd)
    if [ "${SORA_SEED_LIFT:-1}" != 0 ] && [ "$MAIN" != "$REPO" ] && [ ! -e "$REPO/generated/$VER" ] \
       && [ -f "$MAIN/generated/$VER/main/lift_cache.json" ]; then
      echo "== seeding generated/$VER from $MAIN (SORA_SEED_LIFT=0 = off)"
      mkdir -p "$REPO/generated" && cp -rp "$MAIN/generated/$VER" "$REPO/generated/$VER"
    fi
    (cd "$REPO" && "$PY" recomp/gen.py --exefs "$INSTALL/exefs" --out "generated/$VER" --patches "recomp/patches-$VER.txt")
    ;;
  build)
    echo "== build -> build/$VER (log build_$VER.log)"
    before=$(stat -c %Y "$REPO/build/$VER/totk.exe" 2>/dev/null || echo 0)
    use_ccache
    (cd "$REPO" && nice -n 10 "$PY" tools/build_game.py --version $VER --gen "generated/$VER" --out "build/$VER" \
      --toolchain "$KIT/llvm" --cpu v3 --deps "$KIT/runtime/deps" --runtime runtime ${SCCACHE:+--compiler-cache} \
      --pgo "$KIT/data/pgo-$VER.profdata" --ninja "$KIT/bin/ninja.exe" \
      --exefs "$INSTALL/exefs" --romfs "$INSTALL/romfs" --profile "$GAME/profile" > "build_$VER.log" 2>&1) \
      || { tail -20 "$REPO/build_$VER.log"; exit 1; }
    after=$(stat -c %Y "$REPO/build/$VER/totk.exe")
    [ "$after" -gt "$before" ] || { echo "totk.exe was NOT relinked (old exe kept): see build_$VER.log"; exit 1; }
    ls -la "$REPO/build/$VER/totk.exe"
    [ -n "$SCCACHE" ] && [ -f "$CCACHE_STATSLOG" ] && "$CCACHE_EXE" --show-log-stats 2>/dev/null | sed "/^Local storage/q" | grep -E "^(Cacheable|  Hits|  Misses|Uncacheable|Errors)"
    ;;
  install)
    # only our own copy blocks the copy; the user's install may run (it is never touched)
    # Only THIS tree's game/totk.exe blocks (s319): another checkout's or worktree's dev game (D:/SoraTotK-wt/...) may run.
    # Paths compared whole, as D:/x/y, case-blind.
    want=$( (command -v cygpath >/dev/null && cygpath -m "$GAME/totk.exe" || echo "$GAME/totk.exe") | tr 'A-Z\\' 'a-z/')
    if powershell -NoProfile -Command "Get-Process totk -EA 0 | % Path" 2>/dev/null | tr -d '\r' | tr 'A-Z\\' 'a-z/' \
       | grep -qxF "$want"; then
      echo "the dev copy in $GAME is running: close it by PID first"; exit 1
    fi
    [ -f "$GAME/totk.exe" ] && cp -p "$GAME/totk.exe" "$GAME/totk.exe.prev"
    cp -p "$REPO/build/$VER/totk.exe" "$REPO/build/$VER/romfs-index.bin" "$GAME/"
    echo "== installed into $GAME"
    ;;
  *) echo "unknown step $s"; exit 1 ;;
  esac
done
