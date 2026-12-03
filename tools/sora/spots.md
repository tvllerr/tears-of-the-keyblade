# Sora in TotK test spots (dev copies only)

**Status (s319): do NOT use these spots on the prologue save.** Tried s319 (runs f1-f4, s1): the load lands in
MainField at the spot with the gear, Bokoblins / Constructs near, but the prologue's quest state then forces the
opening event: Link is put back at the save spot every ~1.5 s, white loading screens loop, and on Sky Island Link
lies prone under the "Room of Awakening" title (the user saw a broken cutscene). Event flags were not edited (user
rule: never edit event flags in a save). Kept for later: the save reader / writer, the gear edits and the position
edit should work on a save made AFTER the opening (Link already awake on Great Sky Island), where no opening event
is pending; check that with one short run before trusting it.

Our only save is the prologue (Beneath Hyrule Castle: dark, no enemies, sword only). `tools/sora/spot.sh` turns it
into save backups that start somewhere useful. It edits a COPY of the save; the user's install
(`D:/recompiled games/TotK-0.5.2`) and his saves are never read or written by it.

## Make and use

```sh
sh tools/sora/spot.sh                 # build/save-backup/spot_field + spot_sky, from build/profile/save/<user>
sh tools/sora/spot.sh --check field   # also runs the game 12 s into the spot and writes build/spot-check/spot_field.png
.venv/Scripts/python tools/run_game.py game --save spot_field --seconds 30 --script <input.txt> [--shot x.png]
```

`--save` is the folder name under `build/save-backup` (as upstream's `run_game.py` reads it). Making a spot takes
under a second; a run reaches the world about 25-30 s after start (the world clock line in the log).
Scripts start with the lines of `tools/input/load_save.txt` (title screen to Continue), then `@<ms>` lines.

## Spots

| Spot | Where | Enemies | Notes |
|---|---|---|---|
| `spot_field` | Hyrule Field, tile F-5, Link at (676, 123, 315) | 2 red Bokoblins (`Enemy_Bokoblin_Junior`) + camp fire ~14 m ahead | open grass, trees, sun: shadows. The Bokoblins see Link and attack within ~10 s |
| `spot_sky` | Great Sky Island, Link at (705, 1540.5, 1184) | 2 Soldier Constructs I (`Enemy_Zonau_Robot_Junior`) ~12 m ahead | see "Checked" below |

Every spot has, equipped: `Weapon_Sword_001` (Traveler's Sword), `Weapon_Shield_001`, `Weapon_Bow_001` + 40
`NormalArrow`, armour `Armor_001_Head/Upper/Lower` (Hylian hood, tunic, trousers); in the materials: 20 apples
(`Item_Fruit_A`) and 10 hearty truffles (`Item_Mushroom_E`), eaten from the menu to heal. Hearts stay the prologue's
30 (Life 120). Time of day: the load starts in the morning (sun low, then bright within the first minute of game time);
the prologue save holds no time of day we could find.

## What the edit changes (tools/sora/spot_save.py)

- `Sequence_CurrentBanc` `OpeningField` -> `MainField`; `PlayerStatus.SavePos`, the unnamed `0x8773f02d` (same place),
  `PlayerStatus.SavePosRadY` (facing the enemies: atan2(dx, dz)).
- Pouch slot 0 of weapon, shield, bow, arrow (+ `EquipIndex[0] = 0`, `IsValid` bit 1 like the sword's), the three worn
  armour slots, two material slots. Durability (`Content.Life`) 30 is a GUESS of a sane value.
- Everything else stays the prologue's: the quest flags still say "prologue", no paraglider, no Purah Pad, no Rauru
  arm abilities. Good enough for walk / fight / shield / bow / eat tests; not for story or ability tests.

Flag names are matched by murmur3 hash against `GameData/GameDataList.Product.140.byml.zs` of the user's romfs; the
save layout is in the header of `spot_save.py`.

## Adding a spot

Enemy and start positions are in the romfs actor placements (`Banc/MainField/<tile>_Dynamic.bcett.byml.zs`,
`Banc/MainField/Sky/*`, `Banc/MainField/StartPos/MainField.startpos.byml.zs`). Add a row to `SPOTS` in
`spot_save.py`: `pos` a few metres from the enemies with y ~2 m above theirs, `target` the point to face.

## Play-through chunks (tools/sora/chunk.py)

The route the user picked after the teleport failed: play the game forward with an input script, one chunk per run,
each ending where the game has saved, and back up that save as the next chunk's start.

```sh
sh D:/SoraBotW/sb/s<NNN>/totk/gamelock.sh <helper> .venv/Scripts/python tools/sora/chunk.py \
   --from <backup> --to <next backup> --script <input.txt> --seconds 120 --out <scratch dir> \
   --shots w0.5-120:4 --env TOTK_HDR=0
```

It runs `game/totk.exe` like `run_game.py` (focus assumed, real input off, window in the background, Sora not drawn,
Link not hidden, `TOTK_TRACE=perf` + `TOTK_SPEED_PROBE=1` so the log has "fps: ... player x y z" about twice a second)
but KEEPS the profile copy in `--out`, prints whether the newest `slot_*/progress.sav` is newer than at the start
("NEW"), and with `--to` copies the save folder to `build/save-backup/<to>`. Measured s319: boot to the world clock
17-31 s; a 60 s chunk = 78 s wall. Timed stick lines alone drift off the path within seconds in the prologue cave
(the camera turns), so a long route needs steering from Link's position; not built yet.
