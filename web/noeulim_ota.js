// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Uendeligh
// Install sequence adapted from fm1ota.js, Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments.
// Inlined after fm1ota.js by tools/make_pages.py.
async function releaseMidi(link) {
  link.close();
  await Promise.allSettled([link.input.close(), link.output.close()]);
}

class NoeulimUpdater extends Updater {
  async find(want) {
    const outputs = [...this.access.outputs.values()].filter(o => o.state !== "disconnected");
    const inputs = [...this.access.inputs.values()].filter(input => input.state !== "disconnected" &&
      /\bnoeulim\b|fm-?1|felucca|ota|composite|sinco|usb-midi/i.test(input.name || ""));
    const baseName = name => name.replace(/\s+\d+$/, "");
    let found = null;
    try {
      for (const input of inputs) {
        const base = baseName(input.name);
        const same = outputs.filter(o => baseName(o.name || "") === base);
        if (same.length > 1 || inputs.filter(i => baseName(i.name) === base).length > 1)
          throw fail("ambiguous", "Connect only one FM-1 MIDI pair.");
        if (!same.length) continue;
        const output = same[0];
        try { await input.open(); await output.open(); }
        catch (_) {
          await Promise.allSettled([input.close(), output.close()]);
          continue;
        }
        const link = new Link(input, output);
        try {
          const id = await handshake(link, 2);
          if (id && (id.model === "FM-1" || id.model === "ota-FM-1")) {
            if (found) throw fail("ambiguous", "Connect only one FM-1.");
            found = {link, id};
          }
        } finally {
          if (found?.link !== link) await releaseMidi(link);
        }
      }
      if (found && (!want || want(found.id))) return found;
    } catch (e) {
      if (found) await releaseMidi(found.link);
      throw e;
    }
    if (found) await releaseMidi(found.link);
    return null;
  }

  async install(image, product, step) {
    if (!/^FM-1_\d+$/.test(product)) throw fail("model", "Expected an FM-1 package.");
    const dev = await this.find();
    if (!dev) throw fail("notfound", "FM-1 not found.");
    let ota = dev;
    if (dev.id.model === "FM-1") {
      try {
        if (dev.id.open) await this.arm(dev, image, product);
        step("start", dev.id.text);
        dev.link.send(UPGRADE);
        await sleep(2000);
        const check = await this.serve(dev.link, image, 0xE0000000, 8000, n => step("verify", n));
        if (!check.finished) throw fail(check.lost ? "lost" : "stopped", "Package check interrupted.");
      } finally { await releaseMidi(dev.link); }
      step("loader");
      await sleep(3000);
      ota = await this.waitFor(id => id.model === "ota-FM-1", 30000);
      if (!ota) throw fail("noloader", "FM-1 loader did not appear.");
    }
    let written;
    try { written = await this.write(ota, image, step); }
    finally { await releaseMidi(ota.link); }
    if (!written.finished) throw fail(written.lost ? "lost" : "stopped", "FM-1 write interrupted.");
    step("reboot");
    await sleep(3000);
    const back = await this.waitFor(id => id.model === "FM-1", 40000);
    if (!back) throw fail("noreturn", "FM-1 did not return.");
    await releaseMidi(back.link);
    if (back.id.text !== product) throw fail("mismatch", "Unexpected FM-1 identity.", back.id.text);
    step("done", back.id.text);
    return back.id.text;
  }
}
