// SPDX-License-Identifier: GPL-3.0-only
import {drawReel, firstFrameReady} from "./showreel.js";

const canvas = document.getElementById("showreel");
const ctx = canvas.getContext("2d");
const toggle = document.getElementById("motion-toggle");
const korean = document.documentElement.lang === "ko";
const names = korean ? ["노을 바다", "설원", "오로라", "산골비", "봄 버들", "대숲"]
                     : ["Sunset Sea", "Snowfield", "Aurora", "Mountain Rain", "Spring Willows", "Bamboo Grove"];
const reduced = matchMedia("(prefers-reduced-motion: reduce)");
let enabled = !reduced.matches;
let visible = false, request = 0, previous = null, elapsed = 0, index = 0;
function paint(now) {
  if (previous === null || now - previous >= 1000 / 30) {
    if (previous !== null) elapsed += (now - previous) / 1000;
    previous = now;
    const next = drawReel(ctx, elapsed);
    if (next !== null && next !== index) {
      index = next;
      document.dispatchEvent(new CustomEvent("scene", {detail: index}));
      canvas.parentElement.parentElement.style.setProperty("--scene", index);
      if (!reduced.matches) document.getElementById("scene-name").animate(
        [{opacity:.3,transform:"translateY(.22em)"},{opacity:1,transform:"none"}], {duration:260});
      document.getElementById("scene-name").textContent = names[index];
      document.getElementById("scene-count").textContent = "0" + (index + 1) + " / 06";
    }
  }
  request = requestAnimationFrame(paint);
}
function update() {
  cancelAnimationFrame(request);
  previous = null;
  document.documentElement.classList.toggle("motion-paused", !enabled);
  toggle.textContent = enabled ? (korean ? "움직임 멈춤" : "Pause motion") : (korean ? "움직임 재생" : "Play motion");
  if (ctx && enabled && visible && !document.hidden) request = requestAnimationFrame(paint);
}
if (ctx) {
  firstFrameReady().then(() => {
    drawReel(ctx, elapsed);
    toggle.hidden = false;
  }).catch(() => { enabled = false; update(); });
}
toggle.onclick = () => { enabled = !enabled; update(); };
reduced.addEventListener("change", () => { enabled = !reduced.matches; update(); });
document.addEventListener("visibilitychange", update);
new IntersectionObserver(([entry]) => { visible = entry.isIntersecting; update(); }).observe(canvas);
update();

const audio = document.getElementById("scene-audio");
const playhead = document.querySelector(".waveform span");
audio.addEventListener("timeupdate", () => {
  if (audio.duration) playhead.style.left = (audio.currentTime / audio.duration * 100) + "%";
});

const steps = [...document.querySelectorAll(".panel-steps article")];
const display = document.querySelector(".device-screen");
let pending = false;
function showStep() {
  pending = false;
  const guideLine = innerHeight * (innerWidth <= 720 ? .7 : .5);
  const step = steps.filter(item => item.getBoundingClientRect().top <= guideLine).pop() || steps[0];
  if (step.classList.contains("current")) return;
  for (const item of steps) item.classList.toggle("current", item === step);
  display.src = "img/gallery/" + step.dataset.screen + ".png";
  document.getElementById("panel-mode").textContent = step.dataset.mode;
  if (enabled && !reduced.matches) display.animate([{opacity:.4}, {opacity:1}], {duration:230});
}
function scheduleStep() {
  if (!pending) requestAnimationFrame(showStep);
  pending = true;
}
new IntersectionObserver(([entry]) => {
  if (entry.isIntersecting) {
    window.addEventListener("scroll", scheduleStep, {passive:true});
    window.addEventListener("resize", scheduleStep);
    scheduleStep();
  } else {
    window.removeEventListener("scroll", scheduleStep);
    window.removeEventListener("resize", scheduleStep);
  }
}).observe(document.querySelector(".walkthrough"));
