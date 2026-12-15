/* Tears of the Keyblade installer page: polls /api/state, shows the setup / run / credits screens, posts the buttons.
   The token comes in the page address (?t=...) and goes along as X-Token on every API call (keyblade_setup.py make_handler). */
(function () {
  "use strict";
  const $ = (id) => document.getElementById(id);
  const TOKEN = new URLSearchParams(location.search).get("t") || "";
  let S = null, since = 0, screen = "setup", logOpen = false, helpSel = "h-totk", busy = false;

  async function api(path, body) {
    const r = await fetch(path, body === undefined ? { headers: { "X-Token": TOKEN } } :
      { method: "POST", headers: { "X-Token": TOKEN, "Content-Type": "application/json" }, body: JSON.stringify(body) });
    return r.json();
  }

  function show(name) {
    screen = name;
    for (const s of ["setup", "run", "credits", "friends"]) $("s-" + s).hidden = s !== name;
  }

  function help(id) {
    helpSel = id;
    document.querySelectorAll(".help .hp").forEach((h) => h.classList.toggle("on", h.id === id));
    document.querySelectorAll(".row").forEach((r) => r.classList.toggle("sel", r.dataset.help === id));
  }

  function short(p) {
    if (!p) return "";
    return p.length > 34 ? "..." + p.slice(-33) : p;
  }

  function pick(row, st, val, which) {
    const v = $(val), s = $(st);
    if (!which.path) { v.textContent = "Choose..."; v.className = "val"; s.textContent = ""; s.className = "st"; return; }
    v.textContent = (which.ok ? "✓ " : "✗ ") + (which.ok && which.auto ? "Found" : short(which.path));
    v.className = "val " + (which.ok ? "ok" : "bad");
    s.textContent = (which.ok ? "✓ " + (which.auto ? "Found it: " : "") + which.path + " (" + which.msg + ")" : "✗ " + which.msg);
    s.className = "st " + (which.ok ? "ok" : "bad");
  }

  function fmt(s) {
    s = Math.max(0, Math.round(s || 0));
    return Math.floor(s / 60) + ":" + String(s % 60).padStart(2, "0");
  }

  function render() {
    if (!S) return;
    document.querySelectorAll(".upv").forEach((e) => (e.textContent = S.upstream));
    document.querySelectorAll(".gv").forEach((e) => (e.textContent = S.game));
    $("ver").textContent = "Version " + S.version;
    $("root-path").textContent = S.root;
    pick("r-totk", "st-totk", "v-totk", S.totk);
    pick("r-kh2", "st-kh2", "v-kh2", S.kh2);
    const ready = S.totk.ok && (S.kh2.ok || !!S.dev_sora);
    const upd = S.mode === "update";
    $("go-lbl").textContent = upd ? "Update Tears of the Keyblade" : (S.installed ? "Check and rebuild" : "Install Tears of the Keyblade");
    $("setup-title").textContent = upd ? "Update Tears of the Keyblade" : "Welcome to Tears of the Keyblade";
    $("r-go").disabled = !ready || S.status === "running";
    $("v-go").textContent = ready ? "About 35 min" : "";
    const goSt = $("st-go");
    goSt.textContent = ready ? "Needs about " + S.need_gb + " GB free on this drive (" + S.free_gb + " GB free)." :
      "Choose both folders first.";
    goSt.className = "st " + (ready && S.free_gb >= S.need_gb ? "ok" : (ready ? "bad" : ""));
    $("r-remove").hidden = !S.installed || upd;

    // run screen
    const running = S.status === "running", done = S.status === "done";
    if (running || done || S.status === "failed" || S.status === "cancelled") {
      if (screen === "setup" && (running || done)) show("run");
    }
    $("run-title").textContent = done ? "Tears of the Keyblade is ready" : S.status === "failed" ? "The install stopped" :
      S.status === "cancelled" ? "Stopped" : (upd ? "Updating Tears of the Keyblade" : "Installing Tears of the Keyblade");
    $("card").hidden = !done;
    $("play").hidden = !done;
    $("run-lead").hidden = done;
    $("now").textContent = S.now || "";
    $("all-fill").style.width = (100 * (done ? 1 : S.frac)).toFixed(1) + "%";
    $("t-el").textContent = fmt(S.elapsed);
    $("t-pct").textContent = Math.round(100 * (done ? 1 : S.frac)) + "%";
    const ol = $("phases");
    if (ol.children.length !== S.phases.length) {
      ol.textContent = "";
      for (const p of S.phases) {
        const li = document.createElement("li");
        li.innerHTML = '<span class="dot"></span><span class="pl"></span>';
        ol.appendChild(li);
      }
    }
    S.phases.forEach((p, i) => {
      const li = ol.children[i];
      li.className = p.state;
      li.querySelector(".pl").textContent = p.label;
    });
    $("err").hidden = !S.error;
    $("err").textContent = S.error || "";
    $("b-cancel").hidden = !running;
    $("b-back").hidden = running || done;
    $("b-folder").hidden = !done;
    $("b-shortcut").hidden = !done;
    // (s336 melty) " <b>Update ....bat</b> looks for a newer release." from the state: none for the Melty build (no self-updater)
    const un = $("upd-note");
    if (un.dataset.upd !== (S.updater || "")) {
      un.dataset.upd = S.updater || "";
      un.replaceChildren();
      if (S.updater) {
        const b = document.createElement("b");
        b.textContent = S.updater;
        un.append(" ", b, " looks for a newer release.");
      }
    }
    $("b-playmp").hidden = $("b-shortcutmp").hidden = !(done && S.multiplayer);
    $("b-invite").hidden = !(done && S.multiplayer);      // (s328 tinvite) the multiplayer download only
    $("sect-mp").hidden = $("r-mp").hidden = !S.multiplayer;
    const fr = S.friends || { n: 0, key: false }, vm = $("v-mp"), sm = $("st-mp"), mpOk = fr.n > 0 && fr.key;
    vm.textContent = mpOk ? (fr.n === 1 ? "1 friend" : fr.n + " friends") : fr.n || fr.key ? "Not finished" : "Set up...";
    vm.className = "val " + (mpOk ? "ok" : fr.n || fr.key ? "bad" : "");
    sm.textContent = mpOk ? `\u2713 ${fr.n === 1 ? "1 friend" : fr.n + " friends"}, room key set.` : fr.n ? "Your friends are in; the room key is missing." :
      fr.key ? "The room key is set; your friends' addresses are missing." : "Not set up yet. Solo play needs none of this.";
    sm.className = "st " + (mpOk ? "ok" : fr.n || fr.key ? "bad" : "");
    if (S.lines && S.lines.length) {
      const log = $("log");
      log.textContent += S.lines.join("\n") + "\n";
      if (log.textContent.length > 120000) log.textContent = log.textContent.slice(-100000);
      log.scrollTop = log.scrollHeight;
    }
    since = S.seq;
  }

  async function poll() {
    try {
      S = await api("/api/state?since=" + since);
      render();
    } catch (e) { /* the installer closed */ }
    setTimeout(poll, S && S.status === "running" ? 400 : 900);
  }

  async function post(path, body) {
    if (busy) return {};
    busy = true;
    try {
      const r = await api(path, body || {});
      if (r && r.error) alert(r.error);
      return r || {};
    } finally {
      busy = false;
    }
  }

  async function credits() {
    try {
      const c = await (await fetch("credits.json")).json();
      const box = $("credits");
      box.textContent = "";
      const sec = (title, list) => {
        const h = document.createElement("h2"); h.textContent = title; box.appendChild(h);
        for (const it of list) {
          const p = document.createElement("p");
          const b = document.createElement("b"); b.textContent = it.name; p.appendChild(b);
          p.appendChild(document.createTextNode(" - " + it.role + (it.license ? " (" + it.license + ")" : "")));
          box.appendChild(p);
        }
      };
      sec("Made by", c.people || []);
      sec("Built with", c.tools || []);
      if (c.note) { const n = document.createElement("p"); n.className = "note"; n.textContent = c.note; box.appendChild(n); }
    } catch (e) { /* no credits file */ }
  }

  document.querySelectorAll(".row").forEach((r) => {
    r.addEventListener("mouseenter", () => help(r.dataset.help));
    r.addEventListener("focus", () => help(r.dataset.help));
  });
  $("r-totk").onclick = () => post("/api/pick", { what: "totk" });
  $("r-kh2").onclick = () => post("/api/pick", { what: "kh2" });
  $("r-go").onclick = async () => { const r = await post("/api/install"); if (!r.error) { $("log").textContent = ""; show("run"); } };
  $("r-credits").onclick = () => { credits(); show("credits"); };
  $("r-remove").onclick = () => help("h-remove");
  $("b-remove").onclick = async () => {
    const saves = $("c-saves").checked;
    if (!confirm(saves ? "Remove Tears of the Keyblade from this folder, INCLUDING its saves?" :
      "Remove Tears of the Keyblade from this folder? Its saves stay.")) return;
    const r = await post("/api/uninstall", { saves: saves });
    if (!r.error) { $("st-remove").textContent = "✓ Removed " + r.removed + " items."; $("st-remove").className = "st ok"; }
  };
  $("b-cback").onclick = () => show("setup");
  $("b-lic").onclick = () => post("/api/open", { what: "licenses" });
  $("b-back").onclick = () => show("setup");
  $("b-cancel").onclick = () => post("/api/cancel");
  $("b-log").onclick = () => { logOpen = !logOpen; $("log").hidden = !logOpen; $("b-log").textContent = logOpen ? "Hide details" : "Show details"; };
  $("b-logs").onclick = () => post("/api/open", { what: "log" });
  $("b-folder").onclick = () => post("/api/open", { what: "root" });
  $("b-shortcut").onclick = async () => { const r = await post("/api/shortcut"); if (r.ok) $("b-shortcut").textContent = "✓ On your desktop"; };
  $("b-play").onclick = () => post("/api/play");
  $("b-playmp").onclick = () => post("/api/play", { multi: true });
  $("b-shortcutmp").onclick = async () => { const r = await post("/api/shortcut", { multi: true }); if (r.ok) $("b-shortcutmp").textContent = "✓ On your desktop"; };
  // ------------------------------------------------------------------ (s328 tinvite, port of LoK s292 / s304-7) Invite friends: name,
  // MagicDNS / IPv4 peers, room key and an optional port for Play Tears of the Keyblade Multiplayer.bat. friends.py checks + writes them.
  let friendsFrom = "setup", FR = null, mkArmed = 0;
  const DEFPORT = 7792;
  function activePort(f) {
    const raw = ($("f-port").value || "").trim();
    const n = /^\d{1,5}$/.test(raw) ? +raw : 0;
    return n >= 1024 && n <= 65535 ? n : ((f && f.port) || DEFPORT);
  }
  function inviteAddrText(mine, port) {
    const ts = (mine && mine.tailscale) || [], tsName = (mine && mine.ts_name) || "", lan = (mine && mine.lan) || [];
    const suf = port !== DEFPORT ? ":" + port : "";
    if (tsName && ts.length) return `${tsName}${suf} (${ts[0]}${suf})`;
    if (tsName) return `${tsName}${suf}`;
    if (ts.length) return `${ts[0]}${suf}`;
    if (lan.length) return `${lan[0]}${suf} (ZeroTier or home network)`;
    return "(install Tailscale or ZeroTier first)";
  }
  function inviteCopyText(f, port) {
    return `Tears of the Keyblade ${(f && f.version) || ""} (Multiplayer)\nMy address: ${inviteAddrText(f && f.mine, port)}\nPort: ${port} (UDP)`;
  }
  function friendLine(f) {
    const ts = (f.mine && f.mine.tailscale) || [], tsName = (f.mine && f.mine.ts_name) || "", lan = (f.mine && f.mine.lan) || [];
    const port = activePort(f), suf = port !== DEFPORT ? ":" + port : "", box = $("f-mine");
    $("f-adv-sum").textContent = `Advanced (Port: ${port})`;
    box.textContent = "";
    const add = (k, v, cls) => {
      const d = document.createElement("div"), a = document.createElement("span"), b = document.createElement("span");
      d.className = "mrow " + (cls || ""); a.className = "mk"; a.textContent = k; b.className = "mv"; b.textContent = v;
      d.append(a, b); box.appendChild(d);
    };
    if (tsName) add("Your Tailscale name", tsName + suf, "ts");
    ts.forEach((ip) => add("Your Tailscale address", ip + suf, "ts"));
    if (!tsName && !ts.length) add("Your Tailscale address", "Tailscale was not found on this PC. Install Tailscale (tailscale.com) or ZeroTier and sign in so your friends can reach you.", "none");
    lan.slice(0, 3).forEach((ip) => add("ZeroTier / home network", ip + ":" + port));
    add("Port", port + " (UDP)");
    add("Release", f.version || "");
  }
  async function openFriends(from) {
    friendsFrom = from; show("friends");
    $("f-err").hidden = true; $("f-ok").textContent = "";
    // Save stays off until the box has the launcher's values: empty fields after a failed load would clear it (LoK s292 review L1)
    FR = null; $("b-fsave").disabled = true;
    let f = null;
    try { f = await api("/api/friends"); } catch (e) { f = null; }
    if (!f || f.error) { $("f-err").hidden = false; $("f-err").textContent = (f && f.error) || "The installer did not answer."; return; }
    FR = f; $("b-fsave").disabled = false;
    const defPort = f.default_port || DEFPORT;
    $("f-name").value = f.name || "";
    $("f-name").placeholder = f.default_name ? `${f.default_name} (your PC user name)` : "(your PC user name)";
    $("f-peers").value = (f.peers || []).map((a) => a.endsWith(":" + defPort) ? a.slice(0, -(":" + defPort).length) : a).join("\n");
    $("f-key").value = f.key || "";
    $("f-port").value = f.port && f.port !== defPort ? String(f.port) : "";
    $("f-adv").open = !!(f.port && f.port !== defPort);
    friendLine(f); keyWarn(); $("f-peers").focus();
  }
  // a key under key_min (12) is said while typing; Save refuses it (friends.check_key) and so does the game
  function keyWarn() {
    const n = $("f-key").value.trim().length, w = $("f-warn"), min = Math.max((FR && FR.key_min) || 12, 12);
    w.hidden = !(n > 0 && n < min); w.textContent = w.hidden ? "" : `Too short: a room key needs ${min} or more characters. Use Make one.`;
  }
  $("f-key").addEventListener("input", () => { $("f-ok").textContent = ""; keyWarn(); });
  $("f-peers").addEventListener("input", () => { $("f-ok").textContent = ""; });
  $("f-name").addEventListener("input", () => { $("f-ok").textContent = ""; });
  $("f-port").addEventListener("input", () => { $("f-ok").textContent = ""; if (FR) friendLine(FR); });
  $("b-mkkey").onclick = async () => {
    if ($("f-key").value.trim() && performance.now() - mkArmed > 6000) {
      mkArmed = performance.now();
      $("f-ok").textContent = "Press Make one again to replace your room key (your friends then need the new one).";
      return;
    }
    mkArmed = 0;
    const r = await api("/api/friends/key", {});
    if (r && r.key) { $("f-key").value = r.key; keyWarn(); $("f-ok").textContent = "A new room key: Save, then copy and send it to your friends separately."; }
  };
  $("b-copykey").onclick = async () => {
    const key = $("f-key").value.trim();
    if (!key) { $("f-ok").textContent = "Type a room key or press Make one first."; $("f-key").focus(); return; }
    let done = false;
    try { await navigator.clipboard.writeText(key); done = true; } catch (x) { done = false; }
    $("f-ok").textContent = done ? "Room key copied: send it privately to your friends." : "Room key: " + key;
  };
  $("b-fsave").onclick = async () => {
    if (!FR) return;
    const ok = $("f-ok"), e = $("f-err");
    e.hidden = true; ok.textContent = "";
    let r = null;
    try { r = await api("/api/friends", { text: $("f-peers").value, key: $("f-key").value, name: $("f-name").value, port: $("f-port").value }); } catch (x) { r = { error: "The installer did not answer." }; }
    if (!r || r.error) {
      e.hidden = false; e.textContent = (r && r.errors && r.errors.length ? r.errors.join("\n") : (r && r.error)) || "Not saved.";
      if (r && r.field === "port") $("f-adv").open = true;
      const focusMap = { key: "f-key", name: "f-name", port: "f-port", peers: "f-peers" };
      $((r && focusMap[r.field]) || "f-peers").focus();
      e.scrollIntoView({ block: "nearest" });
      return;
    }
    const defPort = (FR && FR.default_port) || DEFPORT;
    $("f-key").value = r.key || ""; $("f-name").value = r.name || "";
    $("f-port").value = r.port && r.port !== defPort ? String(r.port) : "";
    keyWarn();
    FR.peers = r.peers; FR.key = r.key; FR.name = r.name || ""; FR.port = r.port || defPort; friendLine(FR);
    ok.textContent = r.note ? r.note : !r.peers.length && !r.key && !r.name && (!r.port || r.port === defPort) ? "Cleared." :
      r.written ? "Saved to Play Tears of the Keyblade Multiplayer.bat." : "Saved. It will be written into Play Tears of the Keyblade Multiplayer.bat when the install finishes.";
  };
  $("b-fcopy").onclick = async () => {
    // ADDRESS + PORT + RELEASE ONLY: the room key has its own Copy room key button (LoK user decision)
    const t = inviteCopyText(FR || {}, activePort(FR || {}));
    let done = false;
    try { await navigator.clipboard.writeText(t); done = true; } catch (x) { done = false; }
    $("f-ok").textContent = done ? "Invite copied (address + port + release only; copy your room key separately)." : t;
  };
  $("b-fback").onclick = () => { show(friendsFrom === "run" ? "run" : "setup"); if (friendsFrom !== "run") help("h-mp"); };
  $("r-mp").onclick = () => openFriends("setup");
  $("b-invite").onclick = () => openFriends("run");
  help(helpSel);
  // ?screen=run|credits: dev / screenshots only (the page never sets it itself)
  const want = new URLSearchParams(location.search).get("screen");
  if (want === "credits") { credits(); show("credits"); }
  poll();
})();
