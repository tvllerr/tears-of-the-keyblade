"""Tests for selfupdate.py + sigcheck / signrel (port of Legend of Kairi's test_selfupdate.py; no network: the releases JSON and the
zips are served via file://, signed with a fixed TEST key that is never a real one).   python tools/sora/installer/test_selfupdate.py"""
import hashlib, json, os, pathlib, shutil, subprocess, sys, unittest, zipfile

HERE = os.path.dirname(os.path.abspath(__file__))
SU = os.path.join(HERE, "selfupdate.py")
sys.path.insert(0, HERE)
import brand  # noqa: E402
import fakes  # noqa: E402
import selfupdate  # noqa: E402
import sigcheck  # noqa: E402

PRIV = bytes(range(32))                 # a fixed test key, never a real one
PUB = sigcheck.public_of(PRIV).hex()


def make_zip(path, ver, release=brand.APP_ID, extra=None, top=None):
    top = top or brand.asset_name(ver)[:-4]
    with zipfile.ZipFile(path, "w") as z:
        z.writestr(top + "/manifest.json", json.dumps({"release": release, "version": ver}))
        z.writestr(top + "/tools/installer/keyblade_setup.py", "print(1)")
        z.writestr(top + "/kit/recomp/gen.py", "print(1)")
        z.writestr(top + "/bin/sora_mod.dll", "MZ")
        for n in extra or []:
            z.writestr(n, "evil")


class T(unittest.TestCase):
    def setUp(self):
        self._tmp = fakes.scratch("su")
        base = self._tmp.name
        self.root = os.path.join(base, "inst")
        fakes.write(os.path.join(self.root, "manifest.json"), json.dumps({"release": brand.APP_ID, "version": "0.1.0-alpha"}))
        fakes.write(os.path.join(self.root, brand.RECORD), json.dumps({"done": True}))
        self.srv = os.path.join(base, "srv")
        os.makedirs(self.srv)

    def tearDown(self):
        self._tmp.cleanup()

    def release(self, ver, digest="auto", draft=False, pre=False, sig="auto", zip_release=brand.APP_ID, extra=None, name=None):
        name = name or brand.asset_name(ver)
        zp = os.path.join(self.srv, name)
        make_zip(zp, ver, zip_release, extra)
        with open(zp, "rb") as f:
            data = f.read()
        a = {"name": name, "size": len(data), "browser_download_url": pathlib.Path(zp).as_uri()}
        if digest == "auto":
            a["digest"] = "sha256:" + hashlib.sha256(data).hexdigest()
        elif digest:
            a["digest"] = digest
        assets = [a]
        if sig:
            # "auto" = good; "wrongkey" = somebody else's key; "othername" = a good signature of another release name;
            # "kairi" = the very same text in Legend of Kairi's signed form (a Kairi signature must never fit here); "garbage"
            sha = a["digest"].split(":")[1] if a.get("digest") else hashlib.sha256(data).hexdigest()
            if sig == "kairi":
                msg = ("legend-of-kairi-update-v1\n%s\n%d\n%s\n" % (name, len(data), sha)).encode()
            else:
                msg = sigcheck.message(brand.asset_name("0.0.1") if sig == "othername" else name, len(data), sha)
            text = "hello" if sig == "garbage" else sigcheck.sign(bytes(32) if sig == "wrongkey" else PRIV, msg).hex()
            sp = zp + ".sig"
            with open(sp, "w") as f:
                f.write(text + "\n")
            assets.append({"name": name + ".sig", "size": os.path.getsize(sp), "browser_download_url": pathlib.Path(sp).as_uri()})
        return {"tag_name": "v" + ver, "draft": draft, "prerelease": pre, "assets": assets}

    def run_su(self, rels, *args, key=True):
        api = os.path.join(self.srv, "rel.json")
        with open(api, "w") as f:
            json.dump(rels, f)
        p = subprocess.run([sys.executable, "-I", "-B", SU, "--root", self.root, "--api", pathlib.Path(api).as_uri(),
                            *(["--pubkey", PUB] if key else []), *args], capture_output=True, text=True, input="")
        return p.returncode, p.stdout + p.stderr

    def dl(self):
        return os.path.join(self.root, brand.DOWNLOAD)

    def test_newer_extracted(self):
        rc, out = self.run_su([self.release("0.2.0-alpha"), self.release("0.1.5-alpha")], "--yes", "--no-launch")
        self.assertEqual(rc, 0, out)
        new = os.path.join(self.dl(), "n")
        self.assertIn(os.path.normpath(new), out)
        self.assertTrue(os.path.isfile(os.path.join(new, "tools", "installer", "keyblade_setup.py")))
        self.assertFalse(os.path.exists(os.path.join(self.dl(), brand.asset_name("0.2.0-alpha"))))

    def test_up_to_date_and_channel(self):
        rc, out = self.run_su([self.release("0.1.0-alpha"), self.release("0.3.0-alpha", draft=True),
                               self.release("0.4.0-alpha", pre=True)], "--check")
        self.assertEqual(rc, 2, out)
        self.assertIn("up to date", out)

    def test_signature_refusals(self):
        for sig in ("wrongkey", "othername", "garbage", "kairi", None):
            rc, out = self.run_su([self.release("0.2.0-alpha", sig=sig)], "--yes", "--no-launch")
            self.assertEqual(rc, 1, (sig, out))
            self.assertFalse(os.path.isdir(os.path.join(self.dl(), "n")), sig)
        # the built-in key (s322: the user's real key) never takes a release signed with the test key
        rc, out = self.run_su([self.release("0.2.0-alpha")], "--yes", "--no-launch", key=False)
        self.assertEqual(rc, 1, out)
        self.assertIn("not signed by the Tears of the Keyblade author", out)
        self.assertEqual(len(selfupdate.PUBKEYS), 1)
        self.assertRegex(selfupdate.PUBKEYS[0], r"^[0-9a-f]{64}$")

    def test_other_mods_zip_refused(self):
        rc, out = self.run_su([self.release("0.2.0-alpha", zip_release="Legend of Kairi")], "--yes", "--no-launch")
        self.assertEqual(rc, 1, out)
        self.assertIn("incomplete or is not the version", out)
        rc, out = self.run_su([self.release("0.2.0-alpha", name="Legend-of-Kairi-0.2.0-alpha.zip")], "--check")
        self.assertEqual(rc, 1, out)          # a Kairi-named asset is not ours: nothing downloadable
        self.assertIn("Could not find", out)

    def test_bad_digest_and_unsafe_zip(self):
        rc, out = self.run_su([self.release("0.2.0-alpha", digest="sha256:" + "0" * 64)], "--yes", "--no-launch")
        self.assertEqual(rc, 1, out)
        rc, out = self.run_su([self.release("0.2.0-alpha", digest=None)], "--check")
        self.assertEqual(rc, 1, out)
        rc, out = self.run_su([self.release("0.2.0-alpha", extra=["../evil.txt"])], "--yes", "--no-launch")
        self.assertEqual(rc, 1, out)
        self.assertIn("unsafe", out)

    def test_not_installed(self):
        os.remove(os.path.join(self.root, brand.RECORD))
        rc, out = self.run_su([self.release("0.2.0-alpha")], "--check")
        self.assertEqual(rc, 1, out)
        self.assertIn("never installed", out)

    def test_https_only_without_api(self):
        self.assertEqual(brand.API, "https://api.github.com/repos/tvllerr/tears-of-the-keyblade/releases")
        self.assertTrue(brand.DL_PREFIX.startswith("https://github.com/tvllerr/tears-of-the-keyblade/"))

    def test_sign_roundtrip(self):
        msg = sigcheck.message("a.zip", 3, "ab" * 32)
        self.assertTrue(msg.startswith(b"tears-of-the-keyblade-update-v1\n"))
        s = sigcheck.sign(PRIV, msg)
        self.assertTrue(sigcheck.verify(bytes.fromhex(PUB), s, msg))
        self.assertFalse(sigcheck.verify(bytes.fromhex(PUB), s, msg + b"x"))
        self.assertEqual(selfupdate.version_tuple("0.10.2-alpha")[:3], (0, 10, 2))
        # s319 rev2 N5: the pre-release suffix counts (SemVer order), build metadata does not
        order = ["0.1.2-alpha", "0.1.2-alpha.2", "0.1.2-alpha.10", "0.1.2-beta", "0.1.2-rc1", "0.1.2", "0.1.3-alpha", "0.2.0"]
        keys = [selfupdate.version_tuple(v) for v in order]
        self.assertEqual(keys, sorted(keys))
        self.assertEqual(len(set(keys)), len(keys))
        self.assertEqual(selfupdate.version_tuple("0.1.2-alpha+abc123"), selfupdate.version_tuple("0.1.2-alpha"))
        self.assertEqual(selfupdate.version_tuple("0.1.2+abc123"), selfupdate.version_tuple("0.1.2"))
        self.assertEqual(selfupdate.version_tuple("junk"), selfupdate.version_tuple("0.0.0"))


if __name__ == "__main__":
    unittest.main(verbosity=1)
