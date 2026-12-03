#!/bin/sh
# s319 flinch: one dev run of this worktree's game copy. usage: run.sh <tag> <script.txt> <seconds> [--env K=V ...]
# Always started through the s319 game lock: sh D:/SoraBotW/sb/s319/totk/gamelock.sh flinch sh run.sh ...
TAG=$1; SCRIPT=$2; SECS=$3; shift 3
WT=D:/SoraTotK-wt/wt319-flinch
OUT=D:/SoraBotW/sb/s319/flinch/runs
mkdir -p $OUT
if powershell -NoProfile -Command "Get-Process totk -EA 0 | % Path" 2>/dev/null | grep -qi "SoraTotK"; then echo "a dev copy runs"; exit 1; fi
cd $WT
D:/SoraTotK/.venv/Scripts/python tools/run_game.py game --script "$SCRIPT" --seconds $SECS --tag $TAG \
  --env TOTK_ASSUME_FOCUS=1 --env TOTK_BACKGROUND_WINDOW=1 --env TOTK_SORA_HIDE=0 --env TOTK_INPUT=none --env TOTK_SORA_RELOAD=0 "$@" || echo "run_game rc=$?"
cp -p game/logs/$TAG.log $OUT/$TAG.log
grep -c "flinch:" $OUT/$TAG.log
