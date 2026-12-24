// SPDX-FileCopyrightText: 2026 Fernando Azevedo PU2TQF
// SPDX-License-Identifier: BSD-3-Clause
// Usage: node test_installer.mjs [firmware.ihx]
import assert from "node:assert/strict";
import fs from "node:fs";
import { program } from "../assets/stc.js";
import { parseHex, toHex, personalize, findIdentity, clean } from "../assets/firmware.js";
const log = JSON.parse(fs.readFileSync(new URL("stcgal_session.json", import.meta.url)));
const image = Uint8Array.from({ length: 1300 }, (_, i) => (i * 7 + (i >> 8)) & 255);
const hex = (b) => Buffer.from(b).toString("hex");

function chip({ corrupt = -1, model } = {}) {
  let at = 0, out = [], pulses = 0, baud = 2400, sent = 0;
  const answer = () => {
    while (at < log.length && log[at].mcu) {
      const b = [...Buffer.from(log[at].mcu, "hex")];
      if (model && at === 0) { b[5 + 21] = model; let s = 0; for (let i = 2; i < b.length - 3; i++) s += b[i]; b[b.length - 3] = (s >> 8) & 255; b[b.length - 2] = s & 255; }
      if (sent === corrupt) b[6] ^= 0xff;
      out.push(...b); at++;
    }
  };
  return {
    get done() { return at === log.length; },
    async write(b) {
      if (b.length === 1) { if (b[0] === 0x7f && ++pulses === 3) answer(); return; }
      assert.equal(hex(b), log[at].host, `frame ${sent}`); assert.equal(baud, log[at].baud); at++; sent++; answer();
    },
    async read(n) { if (out.length < n) throw new Error("timeout"); return Uint8Array.from(out.splice(0, n)); },
    available: () => out.length, clear() {}, async setBaud(b) { baud = b; },
  };
}
const link = chip();
const states = [];
const result = await program(link, image, { pulseMs: 0, on: { state: (s) => states.push(s) } });
assert.ok(link.done, "the session ends like the stcgal session");
assert.equal(result.model, "STC8H3K64S2");
assert.deepEqual(states, ["waiting", "found", "trimmed", "erasing", "writing", "options", "done"]);
await assert.rejects(program(chip({ model: 0x01 }), image, { pulseMs: 0 }), { code: "wrong-chip" });
await assert.rejects(program(chip({ corrupt: 7 }), image, { pulseMs: 0 }), { code: "no-answer" });
await assert.rejects(program(chip(), new Uint8Array(61441), { pulseMs: 0 }), { code: "too-large" });

assert.equal(clean("name", "João!"), "JOAO");
assert.equal(clean("call", "pu2tqf/p "), "PU2TQF/P");
if (process.argv[2]) {
  const original = parseHex(fs.readFileSync(process.argv[2], "utf8"));
  assert.deepEqual(parseHex(toHex(original)), original);
  const mine = personalize(original.slice(), { language: "en", call: "w1aw", name: "Hiram", state: "CT", qth: "Newington", zone: "5", rig: "", antenna: "Yagi" });
  const at = findIdentity(original);
  const changed = [...mine.keys()].filter((i) => mine[i] !== original[i]);
  assert.ok(changed.length > 0 && changed.every((i) => i >= at + 8 && i < at + 74), "only the identity block changes");
  assert.equal(Buffer.from(mine.subarray(at + 9, at + 20)).toString("latin1"), "W1AW\0\0\0\0\0\0\0");
  assert.equal(Buffer.from(mine.subarray(at + 54, at + 57)).toString("latin1"), "20W", "an empty field keeps the default");
}
console.log("installer: all checks passed");
