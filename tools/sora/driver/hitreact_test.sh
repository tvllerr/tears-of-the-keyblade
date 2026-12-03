#!/bin/sh
# Host test of sora_totk_hitreact.h + the airhold f54 rules (LoK reaction size per hit): kit clang, no game.
# KH_G / KH_FALL_MAX come from Sora in BotW's runtime/sora_params.h (SORA_BOTW_SRC, default D:/SoraBotW/src/sw-a41; only
# read), as the driver build.
# (s321 s1: the atkp rows from the bake's params/atkp.json: PARAMS_DIR=<dir>, default D:/SoraBotW/data/params; the readers' unused
# helpers allowed: -Wno-unused-function)
# Usage: sh tools/sora/driver/hitreact_test.sh [out dir (default build/)]
set -e
REPO=$(cd "$(dirname "$0")/../../.." && pwd)
KIT="D:/recompiled games/TotK-0.5.2/build-kit"
BOTW=${SORA_BOTW_SRC:-D:/SoraBotW/src/sw-a41}
OUT=${1:-$REPO/build}
mkdir -p "$OUT"
"$KIT/llvm/bin/clang.exe" -O1 -Wall -Wextra -Werror -Wno-unused-function -I "$REPO/tools/sora/driver" -I "$BOTW/runtime" \
  -o "$OUT/hitreact_test.exe" "$REPO/tools/sora/driver/hitreact_test.c"
"$OUT/hitreact_test.exe"
