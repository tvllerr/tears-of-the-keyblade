# Tears of the Keyblade installer: design (s319)

Sora in Tears of the Kingdom gets its own name, **Tears of the Keyblade**, and this installer. It works like Legend of Kairi's
installer (the BotW mod), with its own name, theme and update channel. It is Windows only and single player only: there is no
multiplayer, relay, join code or Melty code in it.

## What the player does
1. Install TotK Recomp 0.5.2-rc1 with its own installer, so that game update 1.4.3 plays.
2. Have KINGDOM HEARTS HD 1.5+2.5 ReMIX (Steam or Epic) installed. Sora's files are baked from it on this PC (s320
   kh2bake). Legend of Kairi is **not** needed.
3. Unpack `Tears-of-the-Keyblade-<v>.zip` anywhere, for example next to the other two, and start
   `Install Tears of the Keyblade.cmd`.
4. Press **Install**. It takes about 35 minutes (measured s320 from the tester zip on the dev PC: 29.0 min = the KH2 bake 16.3 min, 13.6 of it recording KH2's effects, + lift 2.3 min + compile 10.2 min; s320 bake2 added the Drive Forms / party / summons / outfits / HUD sheets / params, measured ~5 min more for the bake). The **Play** button and the `Tears of the Keyblade` shortcut
   then start the game.

## Reused from Legend of Kairi's installer
- The page server: Python stdlib on 127.0.0.1. Every API call has to carry a random X-Token, and the Host header has to be
  `127.0.0.1:<port>` or `localhost:<port>` (this guards against DNS rebinding). The page is shown in an Edge `--app` window.
- The one-installer-per-folder lock (`.installer-ui/lock`, with its stale-pid rules).
- The folder picker (IFileOpenDialog through ctypes). Build processes run in a kill-on-close job object.
- `shortcut.ps1`, which gets its paths through env vars (`TOK_LNK_*`). There is one `.lnk` in the folder, and the desktop
  shortcut is made only when the player asks for it.
- The signed self-update (`selfupdate.py`, `sigcheck.py`, `signrel.py`):
  - The signature is Ed25519 through libcrypto-3 and ctypes. The signed text is `<prefix>\n<asset>\n<size>\n<sha256>\n`.
  - Drafts and prereleases are skipped.
  - Every zip entry name is checked, and the download is extracted into a short folder.
  - The prefix is new, `tears-of-the-keyblade-update-v1`, so a Legend of Kairi signature can never pass here (tested).
- The idea of step records: every step stores a key of its inputs, so a re-run skips any step whose inputs have not changed.
- The theme approach: an HTML/CSS page and a procedural canvas sky. The theme here is new (Zonai teal and gold over a deep
  sky-blue, with clouds, floating islands and glow rings). It uses no game art and no fal.
- The Fira Sans font and its OFL license.

## What is TotK-specific
- **Finding TotK** (`totkfind.check_totk`):
  - The installer reads the path from TotK Recomp's own `%LOCALAPPDATA%\TotK Recomp\setup.json` (`dest`), or the player
    picks the folder.
  - It accepts the folder only if all of these hold:
    - `totk-install.json` says release `0.5.2-rc1`, game version `1.4.3` and a finished compile step;
    - `exefs/main.npdm` and `romfs/romfs.bin` are there;
    - `build-kit/VERSION` matches;
    - clang, deps, ninja, the PGO profile and the python are all there.
  - The path must be plain ASCII, and the TotK folder and our folder must not be inside each other.
- **No game code in the release.** Like TotK Recomp itself, the release ships no `totk.exe`. The player's PC builds it:
  - **lift:** TotK Recomp's `recomp/gen.py` runs with our `patches-v143.txt` (Sora's game-thread hook site) over the player's
    `exefs`, writing into `build-cache/gen`.
  - **compile:** `tools/build_game.py` builds the exe with the player's build kit (clang, deps, ninja, PGO) and our runtime:
    - `libtotkrt.a` or `libtotkrt-v2.a`, picked by the CPU level TotK Recomp chose;
    - the install-side sources, which include `sora_host_win.c`.

    The result is `build-cache/build/totk.exe`, which is copied with `romfs-index.bin` into the folder.
  - Both steps run on the player's own TotK build-kit Python (3.14, with libcrypto). The release ships no Python, and
    `start.ps1` starts the installer with it.
- **Where things go.** Everything goes into the release folder (the "root"), and nothing goes anywhere else:
  - `totk.exe`, `romfs-index.bin` and `sora_mod.dll` (from `bin/`);
  - the TotK Recomp runtime files: `SDL3.dll`, `libopus-0.dll`, the DLSS/FSR DLLs if present, `totk_xlate.*`,
    `pipeline-cache.bin`, `shader-prepared.bin`, `shader-cache/` and `romfs-patches*/`;
  - `sora-data/` (s320 kh2bake): every Sora file, **baked on the player's PC from their own KINGDOM HEARTS** the way Legend
    of Kairi's installer bakes them (kbuild step `sora`, `kbuild.bake_sora`):
    - the KH2 folder is found like Legend of Kairi does it (`kh2find.py`, a copy of its `check_kh2` / `steam_kh2` /
      `epic_kh2`: the KH2 FM exe's sha1 picks Steam `Image/dt` or Epic `Image/en`), or the player picks it;
    - the release's `kit/kh2` python runs `tools/kh2bake/kh2bake.py`, which runs Legend of Kairi's `sorabuild` (COPIED into
      `tools/sora/kh2bake/sorabuild`, source commit in `COPIED_FROM.txt`) with the same config keys as its installer
      (`fx: fxrec, sounds: recipe, fx_keep: used, pose: kh2`). sorabuild's kh2pick extracts only the KH2 files it needs
      (sha256-checked) into `build-cache/kh2bake/work`; the steps write into `sora-data/`. A stopped bake carries on.
    - files: `sora_model.bin` + `sora_pose.bin` (draw), `sora_motion.bin`, `sora_hits.bin`, `sfx/sfx.bin` (driver),
      `hud/hud.bin` + `hud/cmd.bin` (HUD), `fx/fx.bin` (effects, ~1.97 GB), and for the coming menu `hud/camp.bin`,
      `hud/camp_seq.bin`, `hud/camp_text.txt`, `hud/itempic.bin`, `hud/lock.bin`, `hud/lvup.bin`,
      `levels/kh2_sora_levels.json` (+ sorabuild's other outputs the steps need, e.g. the summon bakes);
    - checks: the game's own load checks (`totkfind.check_bakes` = a Python port of `runtime/sora_draw_win.c` `bake_load`,
      `check_extras`, `check_menu`), then the sha256 pins in `tools/kh2bake/expect.json` (like Legend of Kairi's verify step:
      a file that differs is deleted so the next Install bakes it again; the same miss twice asks for the logs);
    - Tears has no BotW romfs, so sorabuild's `sfx_botwsteps` (BotW's footsteps appended to sfx.bin) is skipped by
      kh2bake.py: Tears' sfx.bin = Legend of Kairi's without that tail.
    - dev shortcut only: `--sora <folder with the files>` copies them instead (never needed by a player).
  - `totk.ini` and `profile/` are copied **once** from TotK Recomp. After that this folder keeps its own settings and saves,
    and nothing is ever copied back. The player's real saves are not touched.
- **The game files stay in TotK Recomp.** `Play Tears of the Keyblade.bat` sets these, then starts `totk.exe`:
  - `TOTK_EXEFS` and `TOTK_ROMFS`, pointing into the TotK folder (read only);
  - `TOTK_PROFILE_DIR=%~dp0profile`;
  - `TOTK_SORA_MODEL`, `TOTK_SORA_POSE`, `TOTK_SORA_MOTION`, `TOTK_SORA_HITS`, `TOTK_SORA_SFX`, `TOTK_SORA_HUD`, `TOTK_SORA_HUD_CMD`,
    `TOTK_SORA_FX` (into `sora-data`) and
    `TOTK_SORA_RELOAD=0`. Every path the launchers echo is in quotes, so `)` (`Program Files (x86)`), `&` or `^` in a
    folder name cannot end an `if ( )` block (s319 rev2 F7).
- **Guard** (`kbuild.Guard`): every write goes through a check that it stays inside the root and never inside the TotK or
  KINGDOM HEARTS folders. Tests prove the TotK and KH2 fake folders are unchanged, compared by sha256 of every file.
- **Record:** `keyblade-install.json` stores the step keys, the TotK path, the KH2 path and the CPU level. Choices are kept in
  `.installer-ui/choices.json`, so nothing goes in `%LOCALAPPDATA%`.
- **Update** (`Update Tears of the Keyblade.bat`, the GitHub downloads only: the Melty build has none, see below):
  - It runs `selfupdate.py` on TotK's Python, then downloads, checks the signature and extracts the new release.
  - It starts the new installer with `--update <this folder>`. The new release's files are copied into the old folder, then
    the steps run there.
  - A changed patch file re-lifts. A new `sora_mod.dll` only re-copies the DLL. Saves and the ini stay.
- **Uninstall** (`Uninstall Tears of the Keyblade.bat` or the page): it removes exactly what the install made, and keeps
  `profile/` and `totk.ini` unless the player ticks "also delete saves". It refuses a folder that is not ours, and it refuses
  while the game runs.
- **mkzip.py (dev only)** makes the release folder and zip. It holds:
  - `kit/recomp`;
  - the `kit/tools` subset that gen.py and build_game.py import;
  - `kit/runtime` (headers, install-side sources, both libs);
  - `bin/sora_mod.dll`, `tools/installer` (without tests and dev tools), `LICENSES` and a manifest with the sha256 of every
    file;
  - (s320 kh2bake) `tools/kh2bake` (kh2bake.py, the sorabuild copy, expect.json) and `kit/kh2` (`--kh2kit`: Legend of
    Kairi's bake kit, ~0.5 GB, without its installer host; its tool hashes must fit the sorabuild copy, `sb.kit_stale`).

  `check_content` runs over the folder (the third-party kit/kh2 aside), then `kh2_lint` over all of it: any sorabuild bake
  magic (SKRG, SKFX, SKHD ...), any `*.bin` / bake name, any KINGDOM HEARTS file kind (`.mdlx`, `.a.us`, `.scd`, `.bar` ...),
  pictures or sounds outside our own Keyblade / logo folders, or a `work` / `extracted` / `sora-data` folder stops the build.

## The Melty build (s336, Melty's review of the held uploads)
Melty reviews every release it hands to players, so the version on Melty must not update itself from GitHub. `mkzip.py
--melty` makes that build of either download (`pkgkind.is_melty`, manifest.json `"melty": true`, the zip
`Tears-of-the-Keyblade-<v>[-multiplayer]-melty.zip`; no key = a GitHub download, which stays exactly as it was):
- no `selfupdate.py` / `sigcheck.py` in it (`pkgkind.MELTY_SKIP`), and its install writes no `Update Tears of the Keyblade.bat`
  (`kgame.write_launchers`). An update of an older GitHub install with the Melty build replaces `tools/installer` whole (the
  old `selfupdate.py` goes) and removes the old Update .bat (`kgame.remove_stale_updater`; `kbuild.current_finish` re-runs the
  finish step while one is left). `kbuild.made_files`, the done screen (state `"updater": ""`) and the README (`@UPDATES@` =
  "Updates come through Melty."; a README that names the Update .bat is refused) name none.
- Exact source (Melty checks `sora_mod.dll` and the `libtotkrt` libraries against the manifest's `"commit"` on GitHub): the
  public repo is an EXPORT of a dev commit (`git archive <dev commit>` + the public README and pictures,
  `tools/sora/melty` export-ignored), so a dev hash is never on GitHub. For the Melty build the manifest's commit is the
  PUBLIC commit, checked by mkzip (`check_public_source`, `packed_problems`): it is on a pushed branch of the public clone, this
  tree has no uncommitted / untracked file under `SOURCE_PATHS`, its HEAD's files there have the public commit's blobs, and
  every packed file from `SOURCE_PATHS` is that blob (built outputs, also in the tree's ignored `game/` / `build/`, are not
  compared). Order of work (one dev-PC script runs it: `D:/SoraBotW/tools/main/melty_release_tears.sh`, `plan` = dry run; it
  stops before the push and prints the commands for the user's word):
  1. commit the release on the dev branch; export it into the public clone and commit there (as the GitHub release does);
  2. push the public commit (the user's word) and `git -C <public clone> fetch`;
  3. build `sora_mod.dll` (`tools/sora/build_driver.sh`, `SORA_TOTK_NET=1` for the multiplayer one) and both runtime libraries
     (`build_game.py --make-runtime-lib`, see mkzip.py's header) from the dev tree at that same clean HEAD;
  4. `mkzip.py --melty --public-repo <public clone> [--public-commit <tag>] --out ... --zip <...-melty.zip>` (no `--commit`);
  5. `tools/sora/melty/mkpkg.py --tears-zip <...-melty.zip>` (it refuses a zip without `"melty": true`).
- The first-launch build compares the parsed `index.json` with the pinned RomFS (`tools/romfs_index.write` + the Melty
  bridge's `check_copy`), the installer's tools run without an inherited compiler wrapper (`kbuild.BUILD_ENV_DROP`), and
  sorabuild's dev tools `cmpone.sh`, `cmpall.sh`, `fetch_vgmstream.py` are left out of every player zip at packing time
  (`mkzip.KH2BAKE_PLAYER_SKIP`; the tree keeps Legend of Kairi's copy byte for byte).

## Dropped (compared to Legend of Kairi)
- Multiplayer: the two packages, `multi`/`pkgkind`, join codes, the relay and anything Melty.
- The .NET WebView2 window host. There is no .NET runtime in the kit, so the window is Edge `--app` only.
- The shipped Python for the installer itself and the game extract/unpack steps: TotK Recomp already did those (the bake
  runs on kit/kh2's own Python 3.12, which is the one Python the release ships).
- Code mods, romfs-shape regeneration and `rebuild.txt`. The folder runs TotK Recomp's romfs patches as they are.
- The BotW parts of the bake (BotW footsteps in sfx.bin, the BotW level / logo / horse steps): Tears has no BotW romfs.

## Signing key (the user makes it later)
`selfupdate.PUBKEYS` holds the release key (since the 0.1.x releases; an empty list would refuse every update as "not
signed"). How the key was made:

```
python tools/sora/installer/signrel.py keygen D:/SoraTotK-keys/keyblade_update_ed25519.key
python tools/sora/installer/signrel.py pub    D:/SoraTotK-keys/keyblade_update_ed25519.key   # paste into selfupdate.PUBKEYS
python tools/sora/installer/signrel.py sign   D:/SoraTotK-keys/keyblade_update_ed25519.key Tears-of-the-Keyblade-<v>.zip
```

This is a new key, separate from Legend of Kairi's, and Legend of Kairi's key is never used here. Keep it outside every repo.
The update channel (`brand.REPO`) is the placeholder `tvllerr/tears-of-the-keyblade`: GitHub releases, stable only.

## Tests
Run `python tools/sora/installer/run_tests.py <scratch dir>`. It has 7 test files and uses only fake folders and a fake build
runner. No test reads or writes a real game folder, the real Desktop or `%LOCALAPPDATA%`.
