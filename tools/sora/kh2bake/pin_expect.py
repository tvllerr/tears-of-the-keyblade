"""Dev only (not in the release): write expect.json, the sha256 pins of the baked files Tears reads, from a finished bake.

  python tools/sora/kh2bake/pin_expect.py <bake out folder (= sora-data)> [--out tools/sora/kh2bake/expect.json]

The pinned files = kh2bake.TEARS_FILES + TEARS_OWN + TEARS_LOK + TEARS_PARAMS (what the launcher / runtime / menu read). kbuild.bake_sora checks every pin after
the bake (a file that differs is deleted so the next Install bakes it again), as Legend of Kairi's verify.py does with its
manifest.thispc.json. Only hashes and sizes go in: no KH2 bytes.
"""
import argparse
import hashlib
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))


def tears_files():
    """kh2bake.TEARS_FILES + (s320 menub) TEARS_OWN + (s320 bake2) TEARS_LOK + TEARS_PARAMS, read from its source (importing kh2bake would import sorabuild)"""
    import ast
    src = open(os.path.join(HERE, "kh2bake.py"), encoding="utf-8").read()
    got = {}
    for node in ast.parse(src).body:
        for name in ("TEARS_FILES", "TEARS_OWN", "TEARS_LOK", "TEARS_PARAMS"):
            if isinstance(node, ast.Assign) and any(getattr(t, "id", "") == name for t in node.targets):
                # (not levels/kh2_sora_levels.json: its _meta.kh2_dir names this PC's work folder; check_menu checks it is there)
                got[name] = ast.literal_eval(node.value)
    if "TEARS_FILES" not in got:
        raise SystemExit("pin_expect: TEARS_FILES not found in kh2bake.py")
    return sorted(set(got["TEARS_FILES"]) | set(got.get("TEARS_OWN", {})) | set(got.get("TEARS_LOK", {})) | set(got.get("TEARS_PARAMS", ())))


def sha256(p):
    h = hashlib.sha256()
    with open(p, "rb") as f:
        for b in iter(lambda: f.read(1 << 20), b""):
            h.update(b)
    return h.hexdigest()


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("out_dir")
    ap.add_argument("--out", default=os.path.join(HERE, "expect.json"))
    a = ap.parse_args()
    files = {}
    for rel in tears_files():
        p = os.path.join(a.out_dir, *rel.split("/"))
        if not os.path.isfile(p):
            raise SystemExit("pin_expect: %s missing in %s (not a finished bake)" % (rel, a.out_dir))
        files[rel] = {"sha256": sha256(p), "size": os.path.getsize(p)}
    with open(a.out, "w", encoding="utf-8", newline="\n") as f:
        json.dump({"what": "sha256 pins of Sora's files baked from KINGDOM HEARTS II FINAL MIX (Steam dt / Epic en), "
                           "made by tools/sora/kh2bake/pin_expect.py", "files": files}, f, indent=1, sort_keys=True)
        f.write("\n")
    print("pin_expect: %d files -> %s" % (len(files), a.out))
    return 0


if __name__ == "__main__":
    sys.exit(main())
