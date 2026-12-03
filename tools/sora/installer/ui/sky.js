/* Tears of the Keyblade installer: the sky behind the panel, drawn with canvas only (no image files, nothing copied from any
   game). Layers, back to front: a sky gradient + sun glow, far clouds, floating islands (rock silhouettes with grass tops, a thin
   waterfall, teal glow lines on their undersides), Zonai-style rings (concentric teal circles with a slow turning dash), near
   clouds, drifting gold motes. Seeded, so every start looks the same; slow, and still with prefers-reduced-motion. */
(function () {
  "use strict";
  const cv = document.getElementById("bg");
  if (!cv) return;
  const g = cv.getContext("2d");
  const still = window.matchMedia && window.matchMedia("(prefers-reduced-motion: reduce)").matches;
  let W = 0, H = 0, dpr = 1, t0 = performance.now();

  let seed = 1319;
  const rnd = () => ((seed = (seed * 1103515245 + 12345) & 0x7fffffff) / 0x7fffffff);

  const clouds = [], islands = [], motes = [], rings = [];
  function build() {
    seed = 1319;
    clouds.length = islands.length = motes.length = rings.length = 0;
    for (let i = 0; i < 9; i++) clouds.push({ x: rnd(), y: 0.15 + rnd() * 0.75, s: 0.6 + rnd() * 1.1, far: i < 5, v: 0.002 + rnd() * 0.004 });
    // islands: x, y (fractions), width (fraction of the shorter side), bob phase; the big one sits right of the panel
    islands.push({ x: 0.86, y: 0.40, w: 0.40, p: 0.0, fall: true });
    islands.push({ x: 0.70, y: 0.16, w: 0.16, p: 1.7, fall: false });
    islands.push({ x: 0.95, y: 0.78, w: 0.22, p: 3.1, fall: true });
    islands.push({ x: 0.10, y: 0.92, w: 0.14, p: 4.4, fall: false });
    for (const is of islands) {
      is.rock = [];
      const n = 9;
      for (let k = 0; k <= n; k++) is.rock.push(0.35 + rnd() * 0.65 * Math.sin(Math.PI * k / n));
      is.trees = [];
      for (let k = 0; k < 5; k++) is.trees.push({ x: -0.38 + rnd() * 0.76, h: 0.05 + rnd() * 0.07 });
    }
    rings.push({ x: 0.86, y: 0.40, r: 0.20 });
    rings.push({ x: 0.70, y: 0.16, r: 0.08 });
    for (let i = 0; i < 70; i++) motes.push({ x: rnd(), y: rnd(), r: 0.6 + rnd() * 1.8, v: 0.004 + rnd() * 0.01, p: rnd() * 6.28, gold: rnd() < 0.55 });
  }

  function resize() {
    dpr = Math.min(window.devicePixelRatio || 1, 2);
    W = cv.clientWidth; H = cv.clientHeight;
    cv.width = Math.round(W * dpr); cv.height = Math.round(H * dpr);
    g.setTransform(dpr, 0, 0, dpr, 0, 0);
  }

  function cloud(x, y, s, a) {
    g.save();
    g.globalAlpha = a;
    const puffs = [[0, 0, 1], [-0.9, 0.15, 0.7], [0.9, 0.12, 0.75], [-0.45, -0.35, 0.65], [0.45, -0.3, 0.7], [1.6, 0.3, 0.45], [-1.6, 0.3, 0.45]];
    for (const [dx, dy, r] of puffs) {
      const R = 60 * s * r;
      const gr = g.createRadialGradient(x + dx * 60 * s, y + dy * 60 * s, R * 0.1, x + dx * 60 * s, y + dy * 60 * s, R);
      gr.addColorStop(0, "rgba(235,248,255,0.95)");
      gr.addColorStop(0.6, "rgba(200,228,245,0.55)");
      gr.addColorStop(1, "rgba(180,215,240,0)");
      g.fillStyle = gr;
      g.beginPath(); g.arc(x + dx * 60 * s, y + dy * 60 * s, R, 0, 6.2832); g.fill();
    }
    g.restore();
  }

  function island(is, t) {
    const S = Math.min(W, H) * is.w * 1.4;
    const cx = is.x * W, cy = is.y * H + Math.sin(t * 0.4 + is.p) * 6;
    // the rock: a flat top, a jagged cone below
    g.save();
    const top = cy, half = S / 2, n = is.rock.length - 1;
    g.beginPath();
    g.moveTo(cx - half, top);
    for (let k = 0; k <= n; k++) {
      const x = cx - half + (k / n) * S;
      g.lineTo(x, top + is.rock[k] * S * 0.55);
    }
    g.lineTo(cx + half, top);
    g.closePath();
    const rg = g.createLinearGradient(0, top, 0, top + S * 0.55);
    rg.addColorStop(0, "#3c5266"); rg.addColorStop(1, "#13263a");
    g.fillStyle = rg; g.fill();
    // teal glow seams on the underside (Zonai-like lines: plain geometry)
    g.strokeStyle = "rgba(63,240,210,0.55)"; g.lineWidth = Math.max(1, S * 0.006);
    g.shadowColor = "rgba(63,240,210,0.9)"; g.shadowBlur = 10;
    g.beginPath();
    g.moveTo(cx - half * 0.55, top + S * 0.10); g.lineTo(cx - half * 0.2, top + S * 0.22); g.lineTo(cx + half * 0.25, top + S * 0.18);
    g.lineTo(cx + half * 0.5, top + S * 0.09);
    g.moveTo(cx - half * 0.1, top + S * 0.22); g.lineTo(cx, top + S * 0.36);
    g.stroke();
    g.shadowBlur = 0;
    // grass top
    g.fillStyle = "#3f8f5e";
    g.beginPath(); g.ellipse(cx, top, half * 1.02, S * 0.035, 0, 0, 6.2832); g.fill();
    g.fillStyle = "#62b874";
    g.beginPath(); g.ellipse(cx, top - S * 0.008, half * 0.96, S * 0.022, 0, 0, 6.2832); g.fill();
    // trees: round tops on short trunks
    for (const tr of is.trees) {
      const tx = cx + tr.x * S, th = tr.h * S;
      g.fillStyle = "#2b4b3a"; g.fillRect(tx - S * 0.004, top - th * 0.55, S * 0.008, th * 0.55);
      g.fillStyle = "#2f7a52"; g.beginPath(); g.arc(tx, top - th * 0.6, th * 0.42, 0, 6.2832); g.fill();
    }
    // a thin waterfall off the edge
    if (is.fall) {
      const fx = cx + half * 0.62;
      const wg = g.createLinearGradient(0, top, 0, top + S * 0.9);
      wg.addColorStop(0, "rgba(220,245,255,0.8)"); wg.addColorStop(1, "rgba(220,245,255,0)");
      g.fillStyle = wg;
      g.fillRect(fx, top, S * 0.018, S * 0.9);
    }
    g.restore();
  }

  function ring(r, t) {
    const cx = r.x * W, cy = r.y * H, R = Math.min(W, H) * r.r;
    g.save();
    g.translate(cx, cy);
    g.globalAlpha = 0.55;
    g.strokeStyle = "rgba(63,240,210,0.6)"; g.shadowColor = "rgba(63,240,210,0.9)"; g.shadowBlur = 12;
    g.lineWidth = 2;
    g.beginPath(); g.arc(0, 0, R, 0, 6.2832); g.stroke();
    g.lineWidth = 1;
    g.setLineDash([R * 0.08, R * 0.06]);
    g.rotate(still ? 0 : t * 0.05);
    g.beginPath(); g.arc(0, 0, R * 0.86, 0, 6.2832); g.stroke();
    g.setLineDash([]);
    g.rotate(still ? 0 : -t * 0.11);
    for (let k = 0; k < 6; k++) {          // six short spokes with a dot: a plain glyph wheel
      g.rotate(Math.PI / 3);
      g.beginPath(); g.moveTo(R * 0.62, 0); g.lineTo(R * 0.74, 0); g.stroke();
      g.beginPath(); g.arc(R * 0.79, 0, R * 0.02, 0, 6.2832); g.fillStyle = "rgba(242,201,92,0.85)"; g.fill();
    }
    g.restore();
  }

  function frame(now) {
    const t = still ? 0 : (now - t0) / 1000;
    g.clearRect(0, 0, W, H);
    const sky = g.createLinearGradient(0, 0, 0, H);
    sky.addColorStop(0, "#031530"); sky.addColorStop(0.55, "#0b3d6e"); sky.addColorStop(1, "#3b86a8");
    g.fillStyle = sky; g.fillRect(0, 0, W, H);
    const sun = g.createRadialGradient(W * 0.78, H * 0.1, 0, W * 0.78, H * 0.1, Math.max(W, H) * 0.55);
    sun.addColorStop(0, "rgba(255,226,150,0.35)"); sun.addColorStop(0.35, "rgba(255,200,110,0.10)"); sun.addColorStop(1, "rgba(255,200,110,0)");
    g.fillStyle = sun; g.fillRect(0, 0, W, H);
    for (const c of clouds) if (c.far) cloud(((c.x + t * c.v * 0.5) % 1.2 - 0.1) * W, c.y * H, c.s * 0.8, 0.35);
    for (const r of rings) ring(r, t);
    for (const is of islands) island(is, t);
    for (const c of clouds) if (!c.far) cloud(((c.x + t * c.v) % 1.3 - 0.15) * W, c.y * H, c.s, 0.55);
    // a cloud sea along the bottom
    const sea = g.createLinearGradient(0, H * 0.82, 0, H);
    sea.addColorStop(0, "rgba(220,240,252,0)"); sea.addColorStop(1, "rgba(220,240,252,0.55)");
    g.fillStyle = sea; g.fillRect(0, H * 0.82, W, H * 0.18);
    for (const m of motes) {
      const y = ((m.y - t * m.v) % 1 + 1) % 1, x = m.x + Math.sin(t * 0.5 + m.p) * 0.01;
      g.globalAlpha = 0.5 + 0.5 * Math.sin(t * 1.3 + m.p);
      g.fillStyle = m.gold ? "#f6d576" : "#7ff7e2";
      g.beginPath(); g.arc(x * W, y * H, m.r, 0, 6.2832); g.fill();
    }
    g.globalAlpha = 1;
    if (!still && !document.hidden) requestAnimationFrame(frame);
  }

  build();
  resize();
  window.addEventListener("resize", () => { resize(); if (still) frame(performance.now()); });
  document.addEventListener("visibilitychange", () => { if (!document.hidden && !still) requestAnimationFrame(frame); });
  requestAnimationFrame(frame);
})();
