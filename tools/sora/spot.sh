#!/bin/sh
# Sora in TotK test spots: make the dev save backups that start Link outdoors, by day, next to enemies, with sword,
# shield, bow + arrows, armour and food (apples, hearty truffles). Dev copies only (tools/sora/spots.md).
#
#   sh tools/sora/spot.sh [spot ...]          make build/save-backup/spot_<spot> (default: every spot) in this repo
#   sh tools/sora/spot.sh --check <spot>      also run the game into that spot for 12 s and save a picture
#
# Source = the one user folder of build/profile/save (the profile tools/run_game.py copies for every run); it is only
# read. Use a spot:  .venv/Scripts/python tools/run_game.py game --save spot_field --seconds 30 --script <input.txt>
# Run the game only one at a time (helpers: through the session's gamelock.sh).
set -e
REPO=$(cd "$(dirname "$0")/../.." && pwd)
command -v cygpath >/dev/null && REPO=$(cygpath -m "$REPO")
PY="$REPO/.venv/Scripts/python.exe"
[ -x "$PY" ] || PY=python
case "$REPO" in *"recompiled games"*) echo "spot.sh: refusing to run inside the user's install"; exit 1 ;; esac
CHECK=
if [ "$1" = "--check" ]; then CHECK=1; shift; fi
SPOTS="$*"
[ -n "$SPOTS" ] || SPOTS=$("$PY" -c "import sys; sys.path.insert(0, r'$REPO/tools/sora'); import spot_save; print(' '.join(sorted(spot_save.SPOTS)))")
users=$(ls -d "$REPO"/build/profile/save/*/ 2>/dev/null | wc -l)
[ "$users" = 1 ] || { echo "spot.sh: expected one user folder in $REPO/build/profile/save, found $users"; exit 1; }
SRC=$(ls -d "$REPO"/build/profile/save/*/ | head -1)
mkdir -p "$REPO/build/save-backup"
for s in $SPOTS; do
  "$PY" "$REPO/tools/sora/spot_save.py" --src "$SRC" --out "$REPO/build/save-backup/spot_$s" --spot "$s"
  if [ -n "$CHECK" ]; then
    out="$REPO/build/spot-check"; mkdir -p "$out"
    (cd "$REPO" && "$PY" tools/run_game.py game --save "spot_$s" --seconds 12 --tag "spot_$s" --shot "$out/spot_$s.png" \
       --env TOTK_SORA_DRAW=0 --env TOTK_SORA_HIDE=0)
    grep -m1 "world clock starts" "$REPO/game/logs/spot_$s.log" || echo "spot.sh: spot_$s never reached the world"
    echo "picture: $out/spot_$s.png"
  fi
done
