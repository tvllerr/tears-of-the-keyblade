"""Tears of the Keyblade self-updater (s319; Legend of Kairi's selfupdate.py with its own repo, key and names; stdlib only).
Runs with TotK Recomp's build-kit python (Update Tears of the Keyblade.bat). Looks on GitHub for a newer release, checks its
signature BEFORE the download, downloads + checks + unpacks it into <install>/.keyblade-download/n, then starts the NEW
release's installer in --update mode and exits at once.

  python selfupdate.py --root <install folder> [--check] [--yes] [--force] [--no-launch]
  tests / dev only:  --api <releases URL or file://...> [--pubkey <hex>]

PUBKEYS is empty until the user makes the Tears of the Keyblade update key (signrel.py keygen): until then every update is
refused ("not signed"), which is the safe answer."""
import argparse, hashlib, http.client, json, os, re, shutil, subprocess, sys, time, traceback, urllib.error, urllib.request, zipfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import brand  # noqa: E402
import pkgkind  # noqa: E402  (s328 tmpzip: single player / multiplayer, each install takes only the download of its own kind)
import sigcheck  # noqa: E402

BS = chr(92)   # a backslash, for the Windows paths in messages
VER_RE = re.compile(r"\d+(\.\d+){0,3}(-[A-Za-z0-9.]+)?")     # a release version, as it may appear in a file name
MAX_API = 5 << 20       # the releases JSON is read at most this big
MAX_SIG = 1024          # a .sig asset is 128 hex characters
# Ed25519 public keys (hex) whose signatures are taken. EMPTY until the user runs signrel.py keygen (see signrel.KEY_HINT).
PUBKEYS = ["6c41a2d5e7c71ba34eb3b7d02724d7116335660dfdf8dd3b8c4614935150c043"]   # s322: D:/SoraTotK-keys/keyblade_update_ed25519.key (the user's PC only; back it up)
DEV = False             # True only when --api was given (tests / dev): file:// URLs are allowed then
RUN_SCRIPT = ("import os, runpy, sys; p = sys.argv[1]; sys.path.insert(0, os.path.dirname(p)); sys.argv = sys.argv[1:]; "
              "runpy.run_path(p, run_name='__main__')")


class Fail(Exception):
    pass


def version_tuple(v):
    """a sort key, SemVer order (s319 rev2 N5): '0.1.2-alpha' -> (0, 1, 2, 0, ((1, 'alpha'),)); a release sorts after its
    pre-releases (0.1.2-alpha < 0.1.2-alpha.2 < 0.1.2-beta < 0.1.2-rc1 < 0.1.2), '+build' is ignored; unknown parts -> 0.
    Only [:3] are the numbers."""
    m = re.match(r"\s*(\d+)(?:\.(\d+))?(?:\.(\d+))?(?:-([0-9A-Za-z.-]+))?", v or "")
    if not m:
        return (0, 0, 0, 1, ())
    nums = tuple(int(x or 0) for x in m.groups()[:3])
    if not m.group(4):
        return nums + (1, ())
    pre = tuple((0, int(p), "") if p.isdigit() else (1, 0, p.lower()) for p in m.group(4).split(".") if p)
    return nums + (0, pre)


def read_json(p):
    try:
        with open(p, encoding="utf-8") as f:
            return json.load(f)
    except (OSError, ValueError):
        return None


class _HttpsOnly(urllib.request.HTTPRedirectHandler):
    """a redirect (GitHub sends release downloads to another https host) may never go to plain http or any other scheme"""
    def redirect_request(self, req, fp, code, msg, headers, newurl):
        if not DEV and not newurl.lower().startswith("https://"):
            raise Fail("GitHub redirected the download to an address that is not https, so it was refused.")
        return super().redirect_request(req, fp, code, msg, headers, newurl)


def http_open(url, accept=None):
    h = {"User-Agent": brand.UA}
    if accept:
        h["Accept"] = accept
    if not DEV and not url.lower().startswith("https://"):
        raise Fail("The update address is not https, so it was refused.")
    try:
        return urllib.request.build_opener(_HttpsOnly).open(urllib.request.Request(url, headers=h), timeout=30)
    except urllib.error.HTTPError as e:
        if e.code in (403, 429):
            raise Fail("GitHub is limiting requests from your connection right now. Try again in a little while.")
        raise Fail("GitHub answered with an error (%s). Try again later." % e.code)
    except (urllib.error.URLError, OSError) as e:
        raise Fail("Could not reach GitHub. Check your internet connection and try again. (%s)" % getattr(e, "reason", e))


def find_newest(api, multi=False):
    """-> (tag, version, asset, sig asset) of the newest usable release, or None; refusals are printed.
    Only full releases of the stable channel (no drafts, no pre-releases), only the asset named brand.asset_name(version, multi):
    (s328 tmpzip, LoK twopkg) multi = the install is the multiplayer download: only Tears-of-the-Keyblade-<v>-multiplayer.zip is
    taken, else only Tears-of-the-Keyblade-<v>.zip (the single-player one)."""
    with http_open(api, "application/vnd.github+json") as r:
        try:
            raw = r.read(MAX_API + 1)
            if len(raw) > MAX_API:
                raise Fail("GitHub sent a far bigger answer than expected, so it was refused.")
            rels = json.loads(raw.decode("utf-8"))
        except (ValueError, UnicodeDecodeError):
            raise Fail("GitHub sent something unreadable. Try again later.")
    best = None
    for rel in rels if isinstance(rels, list) else []:
        if rel.get("draft") or rel.get("prerelease"):
            continue
        tag = str(rel.get("tag_name") or "")
        ver = tag[1:] if tag[:1] in ("v", "V") else tag
        if not VER_RE.fullmatch(ver):
            continue
        asset = next((a for a in rel.get("assets") or [] if str(a.get("name", "")) == pkgkind.win_asset(ver, multi)), None)
        if not asset:
            continue
        if not re.fullmatch(r"sha256:[0-9a-fA-F]{64}", str(asset.get("digest") or "")):
            print("Skipping %s: GitHub gave no checksum for its download, so it cannot be checked." % tag)
            continue
        sig = next((a for a in rel.get("assets") or [] if str(a.get("name", "")) == asset["name"] + ".sig"), None)
        if not sig:
            print("Skipping %s: it is not signed." % tag)
            continue
        if best is None or version_tuple(ver) > version_tuple(best[1]):
            best = (tag, ver, asset, sig)
    return best


def check_signature(asset, sig, keys):
    """fetch the small .sig asset and check it against what GitHub announced for the zip (name, size, sha256); the download is
    then held to that same size + sha256. Raises Fail when anything is off."""
    bad = Fail("This update is not signed by the %s author, so it was refused. Nothing was changed." % brand.NAME)
    if not keys:
        raise bad
    url = str(sig.get("browser_download_url") or "")
    if not DEV and not url.startswith(brand.DL_PREFIX):
        raise Fail("The signature address is not one of this project's GitHub release addresses, so it was refused.")
    with http_open(url) as r:
        try:
            raw = r.read(MAX_SIG + 1)
        except (OSError, http.client.HTTPException) as e:
            raise Fail("Could not fetch the update's signature. Check your internet connection and try again. (%s)" % e)
    try:
        text = raw.decode("ascii").strip()
    except UnicodeDecodeError:
        raise bad
    if len(raw) > MAX_SIG or not re.fullmatch(r"[0-9a-fA-F]{128}", text):
        raise bad
    msg = sigcheck.message(asset["name"], int(asset["size"]), asset["digest"].split(":", 1)[1])
    try:
        ok = any(sigcheck.verify(bytes.fromhex(k), bytes.fromhex(text), msg) for k in keys)
    except (sigcheck.SigError, ValueError) as e:
        raise Fail("Could not check the update's signature (%s). Nothing was changed." % e)
    if not ok:
        raise bad


def _rm(p):
    try:
        os.remove(p)
    except OSError:
        pass


def download(url, dest, size, digest):
    d = os.path.dirname(dest)
    os.makedirs(d, exist_ok=True)
    free = shutil.disk_usage(d).free
    if free < size * 4:
        raise Fail("Not enough free disk space: need about %d MB, only %d MB free." % (size * 4 >> 20, free >> 20))
    part = dest + ".part"
    h = hashlib.sha256()
    done, last = 0, 0
    try:
        with http_open(url) as r, open(part, "wb") as f:
            cl = r.headers.get("Content-Length") if getattr(r, "headers", None) else None
            if cl and cl.isdigit() and int(cl) > size:
                raise Fail("The download is bigger than GitHub announced (%s bytes, expected %d), so it was stopped." % (cl, size))
            while True:
                b = r.read(1 << 20)
                if not b:
                    break
                f.write(b)
                h.update(b)
                done += len(b)
                if done > size:
                    raise Fail("The download is bigger than GitHub announced (more than %d bytes), so it was stopped." % size)
                if time.time() - last >= 1:
                    last = time.time()
                    print("\r  %d / %d MB" % (done >> 20, size >> 20), end="", flush=True)
        print("\r  %d / %d MB" % (done >> 20, size >> 20))
    except Fail:
        _rm(part)
        raise
    except (OSError, http.client.HTTPException) as e:
        _rm(part)
        if getattr(e, "errno", 0) == 28:
            raise Fail("The disk is full. Free some space and try again.")
        raise Fail("The download was interrupted. Check your internet connection and try again. (%s)" % e)
    if done != size:
        _rm(part)
        raise Fail("The download is the wrong size (%d bytes, expected %d). Try again." % (done, size))
    if h.hexdigest().lower() != digest.lower():
        _rm(part)
        raise Fail("The download did not match its checksum, so it was thrown away. Try again.")
    os.replace(part, dest)


def safe_extract(zpath, out):
    """the zip's one top folder unpacked into out; refuses absolute names, .., several top folders, a path too long"""
    try:
        z = zipfile.ZipFile(zpath)
    except zipfile.BadZipFile:
        raise Fail("The downloaded file is not a valid zip.")
    with z:
        infos = z.infolist()
        tops = set()
        for i in infos:
            n = i.filename.replace("\\", "/")
            parts = [p for p in n.split("/") if p]
            if n.startswith("/") or re.match(r"^[A-Za-z]:", n) or ".." in parts or not parts:
                raise Fail("The download contains an unsafe file name (%s) and was refused." % i.filename)
            tops.add(parts[0])
            if len(parts) == 1 and not n.endswith("/"):
                raise Fail("The download is not laid out as one release folder.")
        if len(tops) != 1:
            raise Fail("The download is not laid out as one release folder.")
        top = tops.pop()
        longest = max(len(i.filename) - len(top) for i in infos)
        if len(os.path.abspath(out)) + longest > 259 and not long_paths_on():
            raise Fail(("The path of this %s folder is too long for Windows to unpack the update into it:\n  %s\n"
                        "Move the whole folder to a shorter path (for example C:" + BS + "Games" + BS + "%s), then run this again.")
                       % (brand.NAME, os.path.dirname(os.path.dirname(os.path.abspath(out))), brand.NAME))
        os.makedirs(out, exist_ok=True)
        base = os.path.realpath(out)
        for i in infos:
            n = i.filename.replace("\\", "/")
            rel = n.split("/", 1)[1] if "/" in n else ""
            if not rel:
                continue
            t = os.path.realpath(os.path.join(out, rel))
            if not t.startswith(base + os.sep):
                raise Fail("The download contains an unsafe file name (%s) and was refused." % i.filename)
            if rel.endswith("/"):
                os.makedirs(t, exist_ok=True)
                continue
            os.makedirs(os.path.dirname(t), exist_ok=True)
            with z.open(i) as src, open(t, "wb") as dst:
                shutil.copyfileobj(src, dst, 1 << 20)
    return out


def long_paths_on():
    try:
        import winreg
        with winreg.OpenKey(winreg.HKEY_LOCAL_MACHINE, r"SYSTEM\CurrentControlSet\Control\FileSystem") as k:
            return winreg.QueryValueEx(k, "LongPathsEnabled")[0] == 1
    except (OSError, ImportError):
        return False


def cleanup_old(root):
    d = os.path.join(root, brand.DOWNLOAD)
    if os.path.isdir(d):
        shutil.rmtree(d, ignore_errors=True)
        if os.path.exists(d):
            raise Fail("Could not clean up the old download folder (%s): is its installer window still open?" % d)


def run(a):
    root = os.path.realpath(os.path.abspath(a.root or os.path.join(HERE, "..", "..")))
    m = read_json(os.path.join(root, "manifest.json")) or {}
    if m.get("release") != brand.APP_ID:
        raise Fail("%s is not a %s folder (no valid manifest.json)." % (root, brand.NAME))
    cur = str(m.get("version", "0"))
    multi = pkgkind.is_multi(m)      # (s328 tmpzip, LoK twopkg) the kind of THIS install: its updates are of the same kind
    if not os.path.isfile(os.path.join(root, brand.RECORD)):
        raise Fail("%s was never installed here. Run Install %s first." % (brand.NAME, brand.NAME))
    if not a.check:
        cleanup_old(root)
    best = find_newest(a.api, multi)
    if best is None:
        raise Fail("Could not find any downloadable %s%s release on GitHub." % ("multiplayer " if multi else "", brand.NAME))
    tag, ver, asset, sig = best
    if version_tuple(ver) <= version_tuple(cur) and not a.force:
        print("%s %s (%s) is up to date (newest on GitHub: %s)." % (brand.NAME, cur, pkgkind.label(multi), ver))
        return 2
    size = int(asset["size"])
    print("%s %s (%s) is available (you have %s), download size %d MB." % (brand.NAME, ver, pkgkind.label(multi), cur, size >> 20))
    if a.check:
        return 0
    if not a.yes:
        try:
            ans = input("Download and update? [Y/n] ").strip().lower()
        except EOFError:
            ans = "n"
        if ans not in ("", "y", "yes"):
            print("Cancelled.")
            return 2
    url = str(asset.get("browser_download_url") or "")
    if not DEV and not url.startswith(brand.DL_PREFIX):
        raise Fail("The download address is not one of this project's GitHub release addresses, so it was refused.")
    check_signature(asset, sig, a.keys)
    print("Signature OK.")
    dl = os.path.join(root, brand.DOWNLOAD)
    zpath = os.path.join(dl, asset["name"])
    print("Downloading %s ..." % asset["name"])
    download(url, zpath, size, asset["digest"].split(":", 1)[1])
    print("Unpacking ...")
    out = os.path.join(dl, "n")      # short on purpose (path length)
    try:
        new = safe_extract(zpath, out)
    except Fail:
        shutil.rmtree(out, ignore_errors=True)
        raise
    except OSError as e:
        shutil.rmtree(out, ignore_errors=True)
        raise Fail("Could not unpack the download (%s)." % e)
    nm = read_json(os.path.join(new, "manifest.json")) or {}
    need = ["tools/installer/keyblade_setup.py", "kit/recomp/gen.py", "bin/sora_mod.dll"]
    if nm.get("release") != brand.APP_ID or nm.get("version") != ver or any(not os.path.isfile(os.path.join(new, p)) for p in need):
        shutil.rmtree(out, ignore_errors=True)
        raise Fail("The downloaded release looks incomplete or is not the version GitHub announced. Nothing was changed.")
    if pkgkind.is_multi(nm) != multi:     # (s328 tmpzip) a zip of the other kind under this kind's name: never installed
        shutil.rmtree(out, ignore_errors=True)
        raise Fail("The download is the %s one, but this install is %s. Nothing was changed." % (
            pkgkind.label(pkgkind.is_multi(nm)), pkgkind.label(multi)))
    _rm(zpath)
    if a.no_launch:
        print(new)
        return 0
    py = sys.executable
    pyw = os.path.join(os.path.dirname(py), "pythonw.exe")
    subprocess.Popen([pyw if os.path.isfile(pyw) else py, "-c", RUN_SCRIPT,
                      os.path.join(new, "tools", "installer", "keyblade_setup.py"), "--update", root, "--totk-python", py],
                     cwd=new, close_fds=True, creationflags=0x00000008 | 0x00000200)  # DETACHED_PROCESS | CREATE_NEW_PROCESS_GROUP
    print("The installer window opens: press Update %s." % brand.NAME)
    return 0


def main(argv=None):
    ap = argparse.ArgumentParser(description="Update %s to the newest release" % brand.NAME, allow_abbrev=False)
    ap.add_argument("--root", help="the install folder (default: two folders above this file)")
    ap.add_argument("--api", default=None, help="releases list URL (tests / dev only: also allows file:// downloads)")
    ap.add_argument("--check", action="store_true", help="only say whether a newer release exists")
    ap.add_argument("--yes", action="store_true", help="do not ask")
    ap.add_argument("--force", action="store_true", help="take the newest release even if it is the same version")
    ap.add_argument("--no-launch", action="store_true", help="stop after unpacking")
    ap.add_argument("--pubkey", action="append", help="tests only (needs --api): check signatures against this key instead")
    a = ap.parse_args(argv)
    global DEV
    DEV = a.api is not None
    a.keys = a.pubkey if (DEV and a.pubkey) else PUBKEYS      # outside tests the built-in keys are the only ones
    a.api = a.api or brand.API
    try:
        return run(a)
    except Fail as e:
        print("\n" + str(e))
        return 1
    except Exception:
        traceback.print_exc()
        print("\nSomething unexpected went wrong. Nothing was installed.")
        return 1


if __name__ == "__main__":
    sys.exit(main())
