"""Tears of the Keyblade: the installer's "Invite friends" box, server side (s328 tinvite).

A port of Legend of Kairi's box (D:/SoraBotW/src/sw-a41 tools/installer/gameside.py parse_friends / check_key / check_name /
check_port / clean_saved / clean_settings / multi_settings / set_multi_values / my_addresses and installer.py friends_view /
friends_save / friends_summary / flush_friends, s292 mp1b .. s311) with Tears' names. Differences from LoK, all on purpose:
  - NO join codes (user: Tailscale or ZeroTier only): no JOINCODE / JOINHOST lines, no mailbox, no relay;
  - the default UDP port is 7792 (tools/sora/driver/sora_totk_net.h TOTK_SORA_NET_PORT), so Tears and LoK can run on one PC;
  - the launcher is "Play Tears of the Keyblade Multiplayer.bat" (brand.MULTI_LAUNCHER when tmpzip adds it, else MULTI below);
  - ZeroTier works like Tailscale: its managed addresses are private-range IPv4 (10.x / 172.16-31.x / 192.168.x), so the same
    address rules pass them; the box says "Tailscale or ZeroTier".
The launcher text itself (kgame.launcher_text, tmpzip) owns the marked lines this module edits, in LoK's format, each a
`set "NAME=value"` line (CRLF .bat):
    set "PEERS=<host:port,host:port>"     (FILL-IN-FRIENDS-TAILSCALE-IP:7792 = none yet)
    set "ROOMKEY=<key>"                   (empty = none yet: the launcher stops with a message)
    set "PLAYERNAME=<name>"               (empty = the game's default)
    set "NETPORT=<port>"                  (empty = 7792; only written when it differs)
set_multi_values() only REPLACES those lines; it never adds one (a launcher without them is "later": the next install writes
a new launcher, which takes its values from multi_settings()). Never the key, the addresses or the name in any log line.
"""
import json
import os
import re
import secrets
import subprocess
import sys
import time

import brand
import kgame     # tmpzip: the marked lines (kgame.MARKED), their readers and multi_settings / remove_old_multiplayer

MULTI = brand.MULTI_LAUNCHER
NET_PORT, PORT_MIN, PORT_MAX, NAME_MAX = kgame.NET_PORT, kgame.PORT_MIN, kgame.PORT_MAX, kgame.NAME_MAX
NAME_CHARS = re.compile(r"[A-Za-z0-9 ._-]+")
HOST_CHARS = re.compile(r"[A-Za-z0-9.-]+")
PEERS_MAX = 95            # tools/sora/driver/sora_totk_netcore.h: static char vals[8][96] (review328g M3)
MAX_FRIENDS = kgame.MAX_FRIENDS   # NET_MAX_PEERS: you + 3 friends = 4 players
KEY_MIN, KEY_MAX = 12, 64  # the game refuses a shorter key too (LoK s293 mpsec5)
KEY_CHARS = re.compile(r"[A-Za-z0-9 ._-]+")    # safe on a cmd `set "X=..."` line, easy to read out to a friend
KEY_ALPHABET = "abcdefghjkmnpqrstuvwxyz23456789"    # no i l o 0 1 (read over voice chat)
PLACEHOLDER = kgame.PLACEHOLDER

NO_MULTI = ("This is the single-player download of Tears of the Keyblade: it has no multiplayer. To play with friends, download the "
            "multiplayer one (its name ends in -multiplayer) and install it over this folder.")
FRIENDS_NOT_WRITTEN = ("Your friends + room key are saved here, but %s could not be changed (is it open in another program or "
                       "read-only?). Close it and press Save again." % MULTI)
FRIENDS_LATER = ("your friends + room key are saved here; %s is an older release's and gets them at the next install or update" % MULTI)
FRIENDS_NAME_PORT_LATER = "Saved. Your name and port go in at the next install or update."


# ------------------------------------------------------------------------------------------------ the .bat's lines
def check_name(name):
    """optional display name (1..15 safe chars; "" = the game's default). -> (cleaned, error_or_empty)"""
    s = (name or "").strip()
    if not s:
        return "", ""
    if len(s) > NAME_MAX or not NAME_CHARS.fullmatch(s):
        return s, "Your name can be 1 to %d letters, numbers, spaces, dots, dashes or _." % NAME_MAX
    return s, ""


def check_port(port):
    """optional local UDP port (1024..65535; empty / None = NET_PORT). -> (int port, error_or_empty)"""
    bad = "Port must be between %d and %d (default %d)." % (PORT_MIN, PORT_MAX, NET_PORT)
    if port is None:
        return NET_PORT, ""
    if isinstance(port, bool):
        return NET_PORT, bad
    s = str(port).strip()
    if not s:
        return NET_PORT, ""
    if not re.fullmatch(r"\d{1,5}", s):
        return NET_PORT, bad
    v = int(s)
    if not PORT_MIN <= v <= PORT_MAX:
        return NET_PORT, bad
    return v, ""


def _valid_hostname(host):
    """same hostname rules as LoK's runtime/sora_net_sock.h nsock_resolve_host_ (which Tears' co-op DLL compiles as it is):
    1..253 of [A-Za-z0-9.-], no leading . or -, no trailing -, no .., at least one char outside [0-9.]"""
    if not host or len(host) > 253 or not HOST_CHARS.fullmatch(host):
        return False
    if host[0] in ".-" or host[-1] == "-" or ".." in host:
        return False
    return any(c not in "0123456789." for c in host)


def parse_friends(text, mine=()):
    """the box's text (one address a line; commas, spaces and ; also split) -> (["host_or_ip:port", ...], [plain-words problems]).
    Accepts IPv4 literals (100.x.y.z, a ZeroTier 10.x / 172.x / 192.168.x[:port]) and MagicDNS-style names (friend-pc /
    x.ts.net[:port]); :NET_PORT is added when there is no port; repeats dropped; at most MAX_FRIENDS.
    mine = this PC's own addresses / names (refused: they are not a friend's)"""
    out, bad = [], []
    seen_low = set()
    mine_low = {"localhost", "localhost.localdomain"}
    pc_name = (os.environ.get("COMPUTERNAME") or "").strip().rstrip(".").lower()
    if pc_name:
        mine_low.add(pc_name)
    mine_low.update(str(x).strip().rstrip(".").lower() for x in (mine or ()) if x)
    for it in re.split(r"[\s,;]+", text or ""):
        if not it:
            continue
        show = it if len(it) <= 40 else it[:37] + "..."
        if it.count(":") > 1 or it.startswith("["):
            bad.append("%s: IPv6 addresses do not work yet. Use the IPv4 address (100.x.y.z) or the name." % show)
            continue
        host, port_s = (it.split(":", 1) if ":" in it else (it, ""))
        port = NET_PORT
        if ":" in it:
            if not re.fullmatch(r"\d{1,5}", port_s) or not 1 <= int(port_s) <= 65535:
                bad.append("%s: the port after : must be 1 to 65535 (Tears of the Keyblade uses %d)." % (show, NET_PORT))
                continue
            port = int(port_s)
        m = re.fullmatch(r"(\d{1,3})\.(\d{1,3})\.(\d{1,3})\.(\d{1,3})", host)
        if m:
            o = [int(x) for x in m.groups()]
            if any(x > 255 for x in o):
                bad.append("%s is not an address: each part is 0 to 255." % show)
                continue
            ip = "%d.%d.%d.%d" % tuple(o)
            if o[0] in (0, 127) or o[0] >= 224:
                bad.append("%s is not a friend's address%s." % (show, " (127.x is this PC itself)" if o[0] == 127 else ""))
                continue
            if ip.lower() in mine_low:
                bad.append("%s is this PC's own address. Put your FRIENDS' addresses here, and send them yours." % ip)
                continue
            target = ip
        elif _valid_hostname(host):
            if host.rstrip(".").lower() in mine_low:
                bad.append("%s is this PC's own address. Put your FRIENDS' addresses here, and send them yours." % host)
                continue
            target = host
        else:
            bad.append('"%s" is not a Tailscale name (like friend-pc) or IPv4 address (like 100.101.102.103[:%d]).' % (show, NET_PORT))
            continue
        a = "%s:%d" % (target, port)
        if a.lower() not in seen_low:
            seen_low.add(a.lower())
            out.append(a)
    if len(out) > MAX_FRIENDS:
        bad.append("At most %d friends (4 players in all): you put in %d." % (MAX_FRIENDS, len(out)))
    elif len(",".join(out)) > PEERS_MAX:
        bad.append("The friends' addresses are too long together (%d characters; the game reads %d at most): use the short name "
                   "(like friend-pc) or the 100.x.y.z address." % (len(",".join(out)), PEERS_MAX))
    return out, bad


def check_key(key):
    """-> (the key, trimmed, as the game uses it; a problem in plain words or "")"""
    k = (key or "").strip()
    if not k:
        return "", "A room key is needed: the same secret words for everybody who plays together. Press Make one."
    if len(k) < KEY_MIN:
        return k, "The room key is too short: at least %d letters or numbers. Press Make one." % KEY_MIN
    if len(k) > KEY_MAX:
        return k, "The room key is too long: at most %d letters or numbers." % KEY_MAX
    if not KEY_CHARS.fullmatch(k):
        return k, "The room key can have letters, numbers, spaces, dots, dashes and _ only."
    return k, ""


def make_room_key():
    """a new room key: tears-xxxx-xxxx-xxxx (12 random letters / digits, about 59 bits; no i l o 0 1)"""
    return "tears-" + "-".join("".join(secrets.choice(KEY_ALPHABET) for _ in range(4)) for _ in range(3))


def clean_saved(peers, key):
    """the box's values as kept in choices.json, checked again before they can reach a launcher: peers through parse_friends, key
    through check_key; a value that does not pass is dropped (""). -> (peers "a:7792,b:7792" or "", key or "")"""
    p = peers if isinstance(peers, str) else ""
    k = key if isinstance(key, str) else ""
    out, bad = parse_friends(p) if len(p) <= 4000 else ([], ["too long"])
    p = ",".join(out) if out and not bad else ""
    k, kbad = check_key(k) if len(k) <= 400 else ("", "too long")
    return p, (k if k and not kbad else "")


def clean_settings(fr):
    """every saved Invite friends field from choices.json -> {"peers", "key", "name", "port"}"""
    d = fr if isinstance(fr, dict) else {}
    p, k = clean_saved(d.get("peers") or "", d.get("key") or "")
    nm_raw = d.get("name") if isinstance(d.get("name"), str) else ""
    nm, nbad = check_name(nm_raw) if len(nm_raw) <= 64 else ("", "too long")
    pt, pbad = check_port(d.get("port"))
    return {"peers": p, "key": k, "name": "" if nbad else nm, "port": NET_PORT if pbad else pt}


# ------------------------------------------------------------------------------------------------ the launcher
multi_settings = kgame.multi_settings      # (tmpzip) the values a Multiplayer launcher is written with


def multi_lines_there(path):
    """the launcher has both lines set_multi_values must edit (False: no file, or an older release launcher)"""
    return kgame.has_line(path, "PEERS") and kgame.has_line(path, "ROOMKEY")


def set_multi_values(path, peers, key, name=None, port=None, detail=False):
    """the box's Save on an installed Multiplayer launcher: updates PEERS and ROOMKEY (required) and, when those lines are in the
    launcher, PLAYERNAME and NETPORT (empty when NET_PORT). -> True when written (or (ok, note) when detail=True)."""
    try:
        with open(path, "rb") as f:
            t = f.read().decode("utf-8")
    except (OSError, UnicodeDecodeError):
        return (False, "") if detail else False
    n = 0
    for var, v in (("PEERS", peers or PLACEHOLDER), ("ROOMKEY", key or "")):
        t, k = re.subn(r'(?im)^[ \t]*set[ \t]+"?[ \t]*%s[ \t]*=[^\r\n]*' % var, lambda m, var=var, v=v: 'set "%s=%s"' % (var, v), t, count=1)
        n += k
    if n != 2:
        return (False, "") if detail else False
    missing = False
    if name is not None:
        t, kn = re.subn(r'(?im)^[ \t]*set[ \t]+"?[ \t]*PLAYERNAME[ \t]*=[^\r\n]*', lambda m, v=name: 'set "PLAYERNAME=%s"' % v, t, count=1)
        missing = missing or (kn == 0 and name != "")
    if port is not None:
        pstr = str(port) if isinstance(port, int) and PORT_MIN <= port <= PORT_MAX and port != NET_PORT else ""
        t, kp = re.subn(r'(?im)^[ \t]*set[ \t]+"?[ \t]*NETPORT[ \t]*=[^\r\n]*', lambda m, v=pstr: 'set "NETPORT=%s"' % v, t, count=1)
        missing = missing or (kp == 0 and pstr != "")
    try:        # a read-only / locked launcher: False (the callers say so), never an exception, no .tmp left
        kgame.write_bat(path, t)
    except OSError:
        try:
            os.remove(path + ".tmp")
        except OSError:
            pass
        return (False, "") if detail else False
    note = FRIENDS_NAME_PORT_LATER if missing else ""
    return (True, note) if detail else True


# ------------------------------------------------------------------------------------------------ this PC's addresses
def my_addresses(run=None, hostaddrs=None):
    """this PC's own IPv4 addresses + Tailscale MagicDNS name for the box ("send these to your friends"), read-only without
    admin and without opening a socket (never installs or starts Tailscale): `tailscale ip -4` + `tailscale status --json` (if
    tailscale.exe is installed; 4 s timeout each) + local host IPv4s. A ZeroTier address is a private IPv4 on a ZeroTier adapter:
    it shows up in the local list ("lan") like a home-network one.
    -> {"tailscale": [...], "ts_name": "...", "lan": [...]}"""
    ts, lan = [], []
    ts_name = ""
    cand = []
    if run is None and sys.platform == "win32":
        run = subprocess.run
    exe = ""
    for base in (os.environ.get("ProgramFiles"), os.environ.get("ProgramFiles(x86)"), os.environ.get("LOCALAPPDATA")):
        if base and os.path.isfile(os.path.join(base, "Tailscale", "tailscale.exe")):
            exe = os.path.join(base, "Tailscale", "tailscale.exe")
            break
    if run and exe:
        kw = {"capture_output": True, "timeout": 4, "stdin": subprocess.DEVNULL,
              "creationflags": getattr(subprocess, "CREATE_NO_WINDOW", 0)}
        try:
            r = run([exe, "ip", "-4"], **kw)
            cand += (r.stdout or b"").decode("ascii", "replace").split()
        except Exception:  # noqa: BLE001 - any failure = no Tailscale line, never a box that does not open
            pass
        try:
            r2 = run([exe, "status", "--json"], **kw)
            if getattr(r2, "returncode", 1) == 0 and getattr(r2, "stdout", None):
                st = json.loads(r2.stdout.decode("utf-8", "replace"))
                me = st.get("Self") if isinstance(st, dict) else None
                if isinstance(me, dict):
                    pick = str(me.get("DNSName") or "").strip().rstrip(".") or str(me.get("HostName") or "").strip().rstrip(".")
                    if _valid_hostname(pick):
                        ts_name = pick
        except Exception:  # noqa: BLE001 - read-only best effort
            pass
    if hostaddrs is None:
        try:
            import socket
            hostaddrs = [a[4][0] for a in socket.getaddrinfo(socket.gethostname(), None, socket.AF_INET)]
        except Exception:  # noqa: BLE001 - e.g. UnicodeError on an odd PC name: no LAN line, the box still opens
            hostaddrs = []
    cand += list(hostaddrs)
    for a in cand:
        m = re.fullmatch(r"(\d{1,3})\.(\d{1,3})\.(\d{1,3})\.(\d{1,3})", a.strip())
        if not m:
            continue
        o = [int(x) for x in m.groups()]
        ip = "%d.%d.%d.%d" % tuple(o)
        if o[0] == 100 and 64 <= o[1] <= 127:
            if ip not in ts:
                ts.append(ip)
        elif o[0] == 10 or (o[0] == 172 and 16 <= o[1] <= 31) or (o[0] == 192 and o[1] == 168):
            if ip not in lan:
                lan.append(ip)
    return {"tailscale": ts, "ts_name": ts_name, "lan": lan}


# ------------------------------------------------------------------------------------------------ the installer's State side
# `st` = keyblade_setup.State: st.multiplayer, st.friends, st.friends_now, st.friends_gen, st.friends_pending, st.mine_cache,
# st.lock, st.status, st.target, st.version, st.manifest, st.save_choices(), st.add_log()
def init_state(st, prev):
    """State.__init__: the box's saved values (choices.json "friends"), checked again on load; multiplayer = manifest.json
    "multiplayer": true (the multiplayer download, tmpzip's mkzip --multiplayer)"""
    st.multiplayer = isinstance(st.manifest, dict) and st.manifest.get("multiplayer") is True
    fr = prev.get("friends") if isinstance(prev.get("friends"), dict) else {}
    st.friends = clean_settings(fr)
    st.friends_now, st.friends_gen, st.mine_cache, st.friends_pending = False, 0, (0.0, None), False


def friends_for_choices(st):
    """what State.save_choices writes under "friends": the loaded / saved values, so a single-player re-install over a multiplayer
    folder keeps them for the next multiplayer one (LoK does the same); None while they are all empty / default (a plain
    single-player folder's choices.json stays what it was before the box existed)"""
    fr = getattr(st, "friends", None) or {}
    return fr if (fr.get("peers") or fr.get("key") or fr.get("name") or fr.get("port", NET_PORT) != NET_PORT) else None


def friends_summary(st):
    """for the setup row: how many friends + whether a room key is set (never the values)"""
    none = {"n": 0, "key": False}
    if not getattr(st, "multiplayer", False):
        return none
    try:
        ms = multi_settings(st.target, dict(st.friends, now=st.friends_now))
    except Exception:  # noqa: BLE001 - a summary only
        return none
    peers = ms["peers"]
    return {"n": 0 if peers == PLACEHOLDER else len([p for p in peers.split(",") if p.strip()]), "key": bool(ms["key"])}


def friends_view(st):
    """GET /api/friends: what the box shows. The values of the installed Multiplayer launcher when it has them (a hand edit
    counts), else the box's saved ones; this PC's own addresses + Tailscale name (cached 30 s)."""
    if not getattr(st, "multiplayer", False):
        return {"error": NO_MULTI}
    with st.lock:
        dest = st.target
        fr = dict(st.friends, now=st.friends_now)
    bat = os.path.join(dest, MULTI)
    ms = multi_settings(dest, fr)
    peers = ms["peers"]
    t, mine = st.mine_cache
    if mine is None or time.time() - t > 30:
        mine = my_addresses()
        st.mine_cache = (time.time(), mine)
    return {"peers": [] if peers == PLACEHOLDER else [p for p in peers.split(",") if p.strip()], "key": ms["key"],
            "name": ms["name"], "default_name": (os.environ.get("USERNAME") or "").strip()[:NAME_MAX], "port": ms["port"],
            "default_port": NET_PORT, "port_min": PORT_MIN, "port_max": PORT_MAX, "name_max": NAME_MAX, "mine": mine,
            "launcher": bat if os.path.isfile(bat) else "", "max": MAX_FRIENDS, "key_min": KEY_MIN, "key_max": KEY_MAX,
            "version": st.version}


def friends_save(st, body):
    """POST /api/friends {"text", "key", "name", "port"}: checked, kept in choices.json, and written into the installed Multiplayer
    launcher's lines when there is one (never while the install / update runs: then flush_friends / finish_friends puts it in)."""
    if not getattr(st, "multiplayer", False):
        return {"error": NO_MULTI}
    text, key = str(body.get("text") or ""), str(body.get("key") or "")
    name_raw = str(body.get("name") or "") if body.get("name") is not None else ""
    if len(text) > 4000 or len(key) > 400 or len(name_raw) > 128:
        return {"error": "That is too long.", "field": "peers" if len(text) > 4000 else ("key" if len(key) > 400 else "name")}
    nm, nbad = check_name(name_raw)
    if nbad:
        return {"error": nbad, "field": "name"}
    pt, pbad = check_port(body.get("port"))
    if pbad:
        return {"error": pbad, "field": "port"}
    with st.lock:
        _, mine = st.mine_cache
    mine_ids = list((mine or {}).get("tailscale", [])) + list((mine or {}).get("lan", []))
    ts_name = (mine or {}).get("ts_name") or ""
    if ts_name:
        mine_ids.append(ts_name)
        short_ts = ts_name.split(".", 1)[0]
        if short_ts and short_ts not in mine_ids:
            mine_ids.append(short_ts)
    peers, bad = parse_friends(text, mine_ids)
    if bad:
        return {"error": " ".join(bad), "field": "peers", "errors": bad}
    k, kbad = check_key(key)
    if kbad and (peers or key.strip()):
        return {"error": kbad, "field": "key"}
    with st.lock:
        st.friends = {"peers": ",".join(peers), "key": k if not kbad else "", "name": nm, "port": pt}
        st.friends_now, st.friends_gen = True, st.friends_gen + 1
        busy = st.status == "running"
        if busy:        # when that run fails / is stopped, flush_friends puts it into the launcher
            st.friends_pending = True
        dest = st.target
        fr = dict(st.friends)
    st.save_choices()
    written, note = "", ""
    bat = os.path.join(dest, MULTI)
    if not busy and os.path.isfile(bat):
        ok, wnote = set_multi_values(bat, fr["peers"], fr["key"], name=fr["name"], port=fr["port"], detail=True)
        if ok:
            written, note = bat, wnote
        elif multi_lines_there(bat):
            note = FRIENDS_NOT_WRITTEN
    st.add_log("[installer] Invite friends: %d address(es), room key %s%s%s" % (     # never the addresses, name or the key
        len(peers), "set" if fr["key"] else "not set", ", port %d" % fr["port"] if fr["port"] != NET_PORT else "",
        (", written into " + MULTI) if written else ", NOT written into " + MULTI if note else ""))
    return {"ok": True, "peers": peers, "key": fr["key"], "name": fr["name"], "port": fr["port"], "written": written,
            "later": not written and not note, "note": note}


def flush_friends(st):
    """the box was saved while a run was writing and the run then failed / was stopped (the done path writes it itself): put the
    values into the launcher that is there now, so the next installer start (where the .bat wins over choices.json) keeps them.
    No launcher = nothing to do (choices.json fills the first one). Call it where State ends a run (failed / cancelled)."""
    with st.lock:
        if not getattr(st, "multiplayer", False) or not st.friends_pending or st.status == "running":
            return
        st.friends_pending = False
        fr, bat = dict(st.friends), os.path.join(st.target, MULTI)
        if not os.path.isfile(bat):
            return
        ok, wnote = set_multi_values(bat, fr["peers"], fr["key"], name=fr.get("name", ""), port=fr.get("port", NET_PORT), detail=True)
        why = wnote if ok else FRIENDS_NOT_WRITTEN if multi_lines_there(bat) else FRIENDS_LATER
    st.add_log("[installer] Invite friends: %s" % (("written into %s" % MULTI) if ok else why))
