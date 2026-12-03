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
    for (const s of ["setup", "run", "credits"]) $("s-" + s).hidden = s !== name;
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
  help(helpSel);
  // ?screen=run|credits: dev / screenshots only (the page never sets it itself)
  const want = new URLSearchParams(location.search).get("screen");
  if (want === "credits") { credits(); show("credits"); }
  poll();
})();
