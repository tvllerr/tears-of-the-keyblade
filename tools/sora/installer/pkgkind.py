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
"""
import brand


def is_multi(manifest):
    """a release / install manifest.json (dict) -> True for the multiplayer download (only a real True counts)"""
    return isinstance(manifest, dict) and manifest.get("multiplayer") is True


def win_asset(version, multi):
    return brand.asset_name(version, bool(multi))


def zip_top(version, multi):
    """the one folder inside the zip (what Windows' Extract All shows); the updater drops it"""
    return win_asset(version, multi)[:-len(".zip")]


def label(multi):
    return "multiplayer" if multi else "single player"
