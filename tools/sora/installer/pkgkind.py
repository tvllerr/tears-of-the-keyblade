"""pkgkind (s328 tmpzip, port of Legend of Kairi's tools/installer/pkgkind.py from its s293 twopkg): the two GitHub downloads of one
Tears of the Keyblade release.

  single player  Tears-of-the-Keyblade-<v>.zip
                 sora_mod.dll built by tools/sora/build_driver.sh as is: no socket, no Invite friends box, no Multiplayer launcher
  multiplayer    Tears-of-the-Keyblade-<v>-multiplayer.zip
                 sora_mod.dll built with SORA_TOTK_NET=1 (the UDP room: room key, Noise handshake), Invite friends,
                 Play Tears of the Keyblade Multiplayer.bat

The kind is manifest.json "multiplayer": true (mkzip --multiplayer); no key = single player. Each updater stays on its own kind:
Update Tears of the Keyblade.bat (selfupdate.py) takes only the asset of the install's own kind. Switching = download the other
one and install it over this folder (README). The names live in brand.py (asset_name, MP_SUFFIX, TOP).

(s336 melty, Melty's review) The MELTY build (mkzip --melty, either kind above: Tears-of-the-Keyblade-<v>[-multiplayer]-melty.zip,
manifest.json "melty": true; no key = a GitHub download) has NO self-updater: updates come through Melty, which reviews each
one. Its zip leaves out MELTY_SKIP; its install writes no Update .bat (kgame.write_launchers, and removes one an earlier GitHub
install left: it would start a selfupdate.py that is gone); its made-files list (kbuild.made_files) does not name one. The GitHub
downloads are exactly as before.
"""
import brand

MELTY_SKIP = ("selfupdate.py", "sigcheck.py")    # tools/installer files the Melty build leaves out (sigcheck: only selfupdate uses it)


def is_multi(manifest):
    """a release / install manifest.json (dict) -> True for the multiplayer download (only a real True counts)"""
    return isinstance(manifest, dict) and manifest.get("multiplayer") is True


def is_melty(manifest):
    """(s336 melty) a release / install manifest.json (dict) -> True for the Melty build (only a real True counts)"""
    return isinstance(manifest, dict) and manifest.get("melty") is True


def win_asset(version, multi, melty=False):
    return brand.asset_name(version, bool(multi), bool(melty))


def zip_top(version, multi, melty=False):
    """the one folder inside the zip (what Windows' Extract All shows); the updater drops it"""
    return win_asset(version, multi, melty)[:-len(".zip")]


def label(multi, melty=False):
    return ("multiplayer" if multi else "single player") + (" (Melty)" if melty else "")


def updater(manifest):
    """(s336 melty) the Update .bat this download writes: brand.UPDATER, or "" for the Melty build (none)"""
    return "" if is_melty(manifest) else brand.UPDATER
