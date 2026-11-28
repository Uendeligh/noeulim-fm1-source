// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Uendeligh
// The page's ground: ink drops that hold the showreel's current landscape and move as it does (the sea swells,
// snow falls, the aurora ripples, rain streaks, willows and bamboo sway), splash out from the reel when it turns
// and gather left to right into the next one, leave faint ink trails, swirl around a pointer and ride the scroll.
// Drop positions come from the reel's first frames (the darker the ink, the likelier a drop). The guide turns the
// landscape as its sections pass; the emulator's is the picture on its own screen.
const W = 240, H = 138;
const canvas = document.getElementById("ink-field");
const ctx = canvas && canvas.getContext("2d");
const reduced = matchMedia("(prefers-reduced-motion: reduce)");
const scenes = ["sea","snow","aurora","rain","willow","grove"];
const guide = document.body.classList.contains("guide"), emu = document.body.classList.contains("emu"), quiet = guide || emu;
const screen240 = emu ? document.getElementById("screen") : null;
const PAPER = [245, 241, 232], INK = "41,45,39", RED = "150,62,44", JADE = "62,128,108";
let drops = [], targets = [], scene = 0, request = 0, previous = null, clock = 0, turned = -9;
let live = false, seen = null, pointer = null, scrollY0 = scrollY, scrollKick = 0, dpr = 1, scale = 1, ox = 0, oy = 0;

function rand(seed) { return () => (seed = (seed * 1664525 + 1013904223) >>> 0) / 4294967296; }

function sample(image, count, r, sy = 0) {  // points over the ink of one frame (from line sy), as [x, y, red] in 0..1 of it
  const c = document.createElement("canvas");
  c.width = W; c.height = H;
  const g = c.getContext("2d", {willReadFrequently: true});
  g.drawImage(image, 0, sy, W, H, 0, 0, W, H);
  const px = g.getImageData(0, 0, W, H).data, lum = new Float32Array(W * H);
  for (let i = 0; i < W * H; i++) lum[i] = .3 * px[i * 4] + .59 * px[i * 4 + 1] + .11 * px[i * 4 + 2];
  const paper = lum.slice().sort()[Math.floor(W * H * .9)];
  if (sy) {                                 // the emulator: no landscape while a menu or a dark screen fills it
    const tally = new Map();
    for (const l of lum) tally.set(l, (tally.get(l) || 0) + 1);
    if (Math.max(...tally.values()) > W * H * .5) return [];
  }
  const out = [];
  for (let tries = 0; out.length < count && tries < count * 80; tries++) {
    const x = Math.floor(r() * W), y = Math.floor(r() * H), i = y * W + x;
    const red = px[i * 4] - px[i * 4 + 1] > 60;
    const ink = Math.max(0, (paper - lum[i]) / paper - .2) / .8;
    if (red || r() < ink * ink * 5) out.push([(x + r()) / W, (y + r()) / H, red]);
  }
  return out.sort((a, b) => a[0] - b[0]);   // left to right: a turn sweeps across instead of tangling
}

function layout() {
  dpr = Math.min(2, devicePixelRatio || 1);
  canvas.width = innerWidth * dpr; canvas.height = innerHeight * dpr;
  scale = Math.max(innerWidth / W, innerHeight * .62 / H) * dpr;   // the window's width, or most of its height on a phone
  ox = (canvas.width - W * scale) / 2; oy = (canvas.height - H * scale) / 2;
  for (let i = 0; i < drops.length; i++) aim(drops[i], i, 0);
  paper(1);
}

function aim(d, i, delay) {
  const t = targets[scene][i % targets[scene].length];
  d.u = t[0]; d.v = t[1]; d.red = t[2]; d.delay = delay;
  d.tx = ox + d.u * W * scale; d.ty = oy + d.v * H * scale;
}

// The landscape's own motion, as an offset (in frame pixels) of a drop held at (u, v).
function sway(u, v, t, k) {
  if (live) return [Math.sin(t * .7 + v * 7) * 1.6, Math.sin(t * .9 + u * 11) * 1.2];
  switch (scene) {
    case 0: return [Math.sin(t * .6 + v * 9) * 2, Math.sin(u * 22 - t * 1.6) * (v > .45 ? 2.2 : .6)];          // swell
    case 1: return [Math.sin(t * .9 + k) * .5, 0];                                                                // still snow
    case 2: return [Math.sin(v * 14 + t * 1.1 + u * 5) * (v < .6 ? 4.5 : .4), Math.sin(u * 9 + t) * (v < .6 ? 1.5 : 0)];   // curtains
    case 3: return [Math.sin(t * 2.1 + k) * .35, Math.sin(t * 2.1 + k) * .35];                                     // rain-dark hills
    case 4: return [Math.sin(t * 1.3 + v * 3 + u * 2) * v * v * 7, 0];                                            // willow strands
    default: return [Math.sin(t * .9 + u * 3) * (1 - v) * (1 - v) * 9, 0];                                         // bamboo tops
  }
}

// Loose drops: what the landscape lets fall or blow (frame pixels per second, and how it is drawn).
function loose(d, dt, t) {
  const s = scale / dpr;
  if (live) { d.fx += (6 + d.k * 6) * dt; d.fy += Math.sin(t + d.k * 8) * 5 * dt; }
  else switch (scene) {
    case 0: d.fx += (14 + d.k * 10) * dt; d.fy += Math.sin(t * 1.7 + d.k * 6) * 4 * dt; break;      // spray
    case 1: d.fy += (7 + d.k * 6) * dt; d.fx += Math.sin(t * .8 + d.k * 9) * 5 * dt; break;          // snow
    case 2: d.fy -= (2 + d.k * 3) * dt; d.fx += Math.sin(t * .5 + d.k * 7) * 3 * dt; break;          // rising light
    case 3: d.fy += (95 + d.k * 40) * dt; d.fx -= 22 * dt; break;                                    // rain
    case 4: d.fx += (9 + d.k * 8) * dt; d.fy += Math.sin(t * 1.4 + d.k * 8) * 6 * dt; break;         // willow leaves
    default: d.fy += (10 + d.k * 8) * dt; d.fx += Math.sin(t * 1.2 + d.k * 7) * 9 * dt;              // maple leaves
  }
  let wrap = 0;
  if (d.fy > H + 4) { d.fy = -4; d.fx = d.k * W; wrap = 1; }
  if (d.fy < -4) { d.fy = H + 4; d.fx = d.k * W; wrap = 1; }
  if (d.fx > W + 4) { d.fx = -4; wrap = 1; }
  if (d.fx < -4) { d.fx = W + 4; wrap = 1; }
  d.tx = ox + d.fx * s * dpr; d.ty = oy + d.fy * s * dpr;
  if (wrap) { d.x = d.px = d.tx; d.y = d.py = d.ty; d.vx = d.vy = 0; }   // re-enter at the far edge, not across the page
}

function step(dt) {
  clock += dt;
  const since = clock - turned, reach = 120 * dpr, f = scale / 6, stir = pointer ? Math.exp((pointer.t - performance.now()) / 400) : 0;
  scrollKick *= Math.pow(.02, dt);
  for (const d of drops) {
    let tx, ty;
    if (d.free) { loose(d, dt, clock); tx = d.tx; ty = d.ty; }
    else { const o = sway(d.u, d.v, clock, d.k * 6.28); tx = d.tx + o[0] * f; ty = d.ty + o[1] * f; }
    const pull = since < d.delay ? .4 : d.free ? 30 : 11;             // held back until its turn in the sweep
    d.vx += (tx - d.x) * pull * dt; d.vy += (ty - d.y) * pull * dt + scrollKick * d.depth * dt;
    if (stir > .02) {
      const dx = d.x - pointer.x, dy = d.y - pointer.y, q = dx * dx + dy * dy;
      if (q < reach * reach && q > 1) {                                   // the ink parts and curls a little while the pointer moves
        const n = Math.sqrt(q), w = stir * (1 - n / reach) * 2200 * dt / n;
        d.vx += (dx - dy * .35) * w; d.vy += (dy + dx * .35) * w;
      }
    }
    const damp = Math.pow(d.free ? .0005 : .015, dt);
    d.vx *= damp; d.vy *= damp;
    d.px = d.x; d.py = d.y;
    d.x += d.vx * dt; d.y += d.vy * dt;
  }
}

function paper(a) {
  ctx.fillStyle = `rgba(${PAPER},${a})`;
  ctx.fillRect(0, 0, canvas.width, canvas.height);
}

function draw(dt) {
  paper(dt ? Math.min(1, dt * 11) : 1);                                  // the old ink fades: trails behind fast drops
  const accent = scene === 2 ? JADE : RED;
  for (const d of drops) {
    const tint = d.red || (d.free && (scene === 5 || scene === 2)) ? accent : INK;
    const speed = Math.hypot(d.x - d.px, d.y - d.py);
    if (speed > 4 * dpr || (d.free && scene === 3)) {               // a stroke when it moves fast
      ctx.strokeStyle = `rgba(${tint},${d.a * .6})`;
      ctx.lineWidth = d.r * dpr * .6;
      ctx.lineCap = "round";
      ctx.beginPath(); ctx.moveTo(d.px, d.py); ctx.lineTo(d.x, d.y);
      if (d.free && scene === 3) ctx.lineTo(d.x + 3 * dpr, d.y - 12 * dpr);
      ctx.stroke();
    } else {
      ctx.fillStyle = `rgba(${tint},${d.a})`;
      ctx.beginPath();
      ctx.ellipse(d.x, d.y, d.r * dpr, d.r * d.squash * dpr, d.k * 6.28, 0, Math.PI * 2);
      ctx.fill();
    }
  }
}

function running() { return !reduced.matches && !document.documentElement.classList.contains("motion-paused") && !document.hidden; }

function frame(now) {
  if (quiet && previous !== null && now - previous < 30) { request = running() ? requestAnimationFrame(frame) : 0; return; }
  const dt = previous === null ? 0 : Math.min(.05, (now - previous) / 1000);
  previous = now;
  step(dt); draw(dt);
  request = running() ? requestAnimationFrame(frame) : 0;
}

function wake() {
  if (!request && running()) { previous = null; request = requestAnimationFrame(frame); }
  if (!running() && drops.length) {
    for (const d of drops) { d.x = d.px = d.tx; d.y = d.py = d.ty; }
    draw(0);
  }
}

function splash() {                          // out from the reel, then each drop waits its turn, left to right
  const box = document.querySelector(".print-window, .device"), b = box && box.getBoundingClientRect();
  const cx = b ? (b.left + b.width / 2) * dpr : canvas.width / 2, cy = b ? (b.top + b.height / 2) * dpr : canvas.height / 2;
  turned = clock;
  for (let i = 0; i < drops.length; i++) {
    const d = drops[i];
    if (!d.free) aim(d, i, .1 + d.u * .5);
    const dx = d.x - cx, dy = d.y - cy, n = Math.hypot(dx, dy) || 1, kick = (90 + d.k * 200) * dpr * (guide ? .5 : 1);
    d.vx += dx / n * kick; d.vy += dy / n * kick - 40 * dpr;
  }
}

function turn(next) {
  if (next === scene || !targets.length) return;
  scene = next;
  splash();
  wake();
}

function follow() {                          // the emulator's picture, a new one splashed in, a slow change traced again
  if (!running() || !targets.length) return;
  const points = sample(screen240, drops.length, rand(7), 24);
  if (points.length < drops.length / 4) return;
  const mark = new Float32Array(48);         // a coarse map of where the ink is: how much the picture has changed
  for (const p of points) mark[Math.min(5, Math.floor(p[1] * 6)) * 8 + Math.min(7, Math.floor(p[0] * 8))] += 1 / points.length;
  const change = seen ? mark.reduce((sum, m, i) => sum + Math.abs(m - seen[i]), 0) : 2;
  if (change < .2) return;                   // (tracing the same picture again would only shuffle the drops)
  seen = mark; live = true; targets[scene] = points;
  if (change > .5) splash(); else drops.forEach((d, i) => { if (!d.free) aim(d, i, 0); });
}

const marks = guide ? [...document.querySelectorAll("main h2")] : [];
function section() { turn([0, 1, 5, 2][marks.filter(m => m.getBoundingClientRect().top < innerHeight * .55).length] ?? 0); }

async function start() {
  const images = scenes.map(name => { const i = new Image(); i.src = new URL("reel/" + name + ".webp", import.meta.url); return i; });
  await Promise.all(images.map(i => i.decode()));
  const count = Math.round(Math.min(3400, Math.max(800, innerWidth * innerHeight / 380))), r = rand(7);
  targets = images.map(i => sample(i, count, r));
  drops = Array.from({length: count}, () => {
    const k = r();
    return {x: 0, y: 0, px: 0, py: 0, vx: 0, vy: 0, k, free: r() < .14, fx: r() * W, fy: r() * H,
            r: .6 + r() * r() * 3, squash: .6 + r() * .4, a: (.1 + r() * .22) * (quiet ? 1.25 : 1), depth: .4 + r() * .9, delay: 0};
  });
  layout();
  for (const d of drops) { d.x = d.px = canvas.width / 2 + (r() - .5) * 80; d.y = d.py = canvas.height / 2 + (r() - .5) * 80; }
  splash();
  wake();
  if (guide) { addEventListener("scroll", section, {passive: true}); section(); }
  if (emu) setInterval(follow, 1500);
}

if (ctx) {
  document.addEventListener("scene", e => turn(e.detail));
  const toggle = document.getElementById("ink-toggle");      // (the home page has its own, motion.js)
  if (toggle) {
    const words = document.documentElement.lang === "ko" ? ["움직임 멈춤", "움직임 재생"] : ["Pause motion", "Play motion"];
    const name = () => {
      toggle.hidden = reduced.matches;
      toggle.textContent = words[+document.documentElement.classList.contains("motion-paused")];
    };
    toggle.onclick = () => { document.documentElement.classList.toggle("motion-paused"); name(); };
    reduced.addEventListener("change", name);
    name();
  }
  addEventListener("resize", () => { if (drops.length) { layout(); wake(); } });
  addEventListener("scroll", () => { scrollKick += (scrollY - scrollY0) * -40 * dpr; scrollY0 = scrollY; }, {passive: true});
  addEventListener("pointermove", e => { pointer = {x: e.clientX * dpr, y: e.clientY * dpr, t: performance.now()}; }, {passive: true});
  document.addEventListener("pointerleave", () => { pointer = null; });
  document.addEventListener("visibilitychange", wake);
  reduced.addEventListener("change", wake);
  new MutationObserver(wake).observe(document.documentElement, {attributes: true, attributeFilter: ["class"]});
  start().catch(() => { canvas.hidden = true; });
}
