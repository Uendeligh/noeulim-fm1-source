// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Uendeligh
// Run after the assembled installer library by page_script_test.py.
const assert = (await import("node:assert/strict")).default;
const access = {inputs: [], outputs: []};
function connect(name, text) {
  const input = {name, open() {}, close() { this.closed = true; }};
  const output = {name, open() {}, close() { this.closed = true; }, upgrades: 0, send(data) {
    if (data === UPGRADE) { this.upgrades++; return; }
    assert.equal(data, HS_QUERY);
    const d = [0, 0x59, 0x11, 0, 0, 0, ...new TextEncoder().encode(text)];
    while (d.length < 34) d.push(0);
    input.onmidimessage({data: [0xf0, ...pack7(d), 0xf7]});
  }};
  access.inputs.push(input);
  access.outputs.push(output);
  return output;
}
function reset() { access.inputs.length = access.outputs.length = 0; }
class FastUpdater extends NoeulimUpdater {
  async waitFor(want) { return this.find(want); }
  async serve(link, image, finish) {
    assert.equal(finish, 0xe0000000);
    reset();
    connect("USB-MIDI", "ota-OTHER_015");
    if (this.nextLoader) connect("Felucca", this.nextLoader);
    if (this.extraLoader) connect("FM-1 Update", this.nextLoader);
    return {finished: true};
  }
  async write(ota) {
    assert.equal(ota.id.model, "ota-FM-1");
    this.written = ota.link.output;
    reset();
    if (this.afterWrite) connect("FM-1", this.afterWrite);
    return {finished: true};
  }
}
const up = new FastUpdater(access);
const installStock = () => up.install(new Uint8Array(), STOCK, () => {});
const realTimeout = globalThis.setTimeout;
globalThis.setTimeout = (fn, ms, ...args) => realTimeout(fn, 0, ...args);
try {
  const broken = connect("NOEULIM", "FM-1_015");
  broken.open = () => { throw Error("port unavailable"); };
  await assert.rejects(installStock, {code: "notfound"});
  assert(access.inputs[0].closed && broken.closed);
  reset();
  connect("USB-MIDI", "ota-OTHER_015");
  await assert.rejects(installStock, {code: "notfound"});
  assert.equal(up.written, undefined);
  reset();
  connect("NOEULIM", "FM-1_4010000");
  connect("Felucca", "ota-FM-1_900");
  await assert.rejects(installStock, {code: "ambiguous"});
  assert(access.outputs.every(o => !o.upgrades));
  reset();
  connect("NOEULIM", "FM-1_4010000");
  await assert.rejects(installStock, {code: "noloader"});
  assert.equal(up.written, undefined);
  reset();
  connect("NOEULIM", "FM-1_4010000");
  up.nextLoader = "ota-FM-1_900";
  up.afterWrite = STOCK;
  assert.equal(await installStock(), STOCK);
  assert.equal(up.written.name, "Felucca");
  reset();
  connect("NOEULIM", "FM-1_4010000");
  up.extraLoader = true;
  up.written = undefined;
  await assert.rejects(installStock, {code: "ambiguous"});
  assert.equal(up.written, undefined);
  up.extraLoader = false;
  reset();
  connect("Felucca", "ota-FM-1_900");
  assert.equal(await installStock(), STOCK);
  reset();
  const selected = connect("Felucca", "ota-FM-1_900");
  up.afterWrite = "FM-1_0015";
  await assert.rejects(installStock, {code: "mismatch", detail: "FM-1_0015"});
  assert.equal(up.written, selected);
  assert(selected.closed);
  reset();
  connect("Felucca", "ota-FM-1_900");
  up.afterWrite = null;
  await assert.rejects(installStock, {code: "noreturn"});
} finally { globalThis.setTimeout = realTimeout; }
