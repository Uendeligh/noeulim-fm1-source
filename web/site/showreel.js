// SPDX-License-Identifier: GPL-3.0-only
// Each sheet holds 48 consecutive 240 × 138 landscape crops from the firmware renderer.
const width = 240, height = 138;
const sheets = ["sea","snow","aurora","rain","willow","grove"].map(name => {
  const image = new Image();
  image.src = "reel/" + name + ".webp";
  return image;
});

function frame(ctx, sheet, seconds) {
  const index = Math.min(47, Math.floor(seconds * 12));
  ctx.drawImage(sheet, index % 8 * width, Math.floor(index / 8) * height,
                width, height, 0, 0, width, height);
}

// Reveal the incoming pixels along a wave, snowfall, meteor, ripple, branch or bamboo stalk.
function reveal(ctx, scene, progress) {
  ctx.beginPath();
  if (scene === 3) {
    ctx.ellipse(152, 97, 220 * progress, 140 * progress, 0, 0, Math.PI * 2);
  } else if (scene === 1 || scene === 4) {
    for (let x = 0; x < width; x += 3) {
      const lag = scene === 1 ? (x * 17 % 23) : 10 + 9 * Math.cos(x / 10);
      ctx.rect(x, 0, 3, Math.max(0, progress * (height + 24) - lag));
    }
  } else {
    for (let y = 0; y < height; y += 2) {
      const lag = scene === 0 ? 13 + 12 * Math.sin(y / 12)
                : scene === 2 ? (height - y) * .55 : 8 * Math.floor(y / 27);
      ctx.rect(0, y, Math.max(0, progress * (width + 80) - lag), 2);
    }
  }
  ctx.clip();
}

export function drawReel(ctx, seconds) {
  const shot = Math.floor(seconds / 3.6);
  const index = shot % sheets.length;
  const local = seconds - shot * 3.6;
  const blend = .4;
  const current = sheets[index];
  if (!current.naturalWidth) return null;
  frame(ctx, current, local + (shot ? blend : 0));
  const incoming = sheets[(index + 1) % sheets.length];
  if (local > 3.6 - blend && incoming.naturalWidth) {
    const lead = local - (3.6 - blend);
    ctx.save();
    reveal(ctx, index, lead / blend);
    frame(ctx, incoming, lead);
    ctx.restore();
  }
  return index;
}

export function firstFrameReady() { return sheets[0].decode(); }
