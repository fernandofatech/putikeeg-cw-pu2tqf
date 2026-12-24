// SPDX-FileCopyrightText: 2026 Fernando Azevedo PU2TQF
// SPDX-License-Identifier: BSD-3-Clause
// End-to-end check of the whole firmware: real buttons, keyer, player and envelope. Usage: node test.mjs <trainer.js>
import { createRequire } from "node:module";
import path from "node:path";
import assert from "node:assert/strict";
const create = createRequire(import.meta.url)(path.resolve(process.argv[2]));
const m = await create();
const MORSE = { A: ".-", E: ".", N: "-.", T: "-", F: "..-.", B: "-..." };
let time = 0, log = [];
function run(ms) {
  for (let left = ms; left > 0; left -= 10) {
    const step = Math.min(10, left);
    m._sim_run(step);
    const at = m._sim_edges() >> 2;
    for (let i = 0; i < m._sim_edge_count(); i++) {
      const e = m.HEAPU32[at + i];
      log.push([time + (e >> 1), e & 1]);
    }
    time += step;
  }
}
const press = (b, ms = 60) => { m._sim_button(b, 1); run(ms); m._sim_button(b, 0); run(60); };
const key = (ring, ms) => { m._sim_key(ring, 1); run(ms); m._sim_key(ring, 0); run(60); };
// The edge is the start of the 6 ms fall, which belongs to the mark.
const marks = () => { const r = []; for (let i = 0; i + 1 < log.length; i++) if (log[i][1] && !log[i + 1][1]) r.push(log[i + 1][0] - log[i][0] + 6); return r; };
const code = (dit) => marks().map((ms) => (ms > 2 * dit ? "-" : ".")).join("");
const screen = () => { const p = m._sim_pixels(); return Buffer.from(m.HEAPU8.slice(p, p + 8192)).toString("base64"); };
function start(saved) {
  m._sim_reset();
  if (saved) m.HEAPU8.set(saved, m._sim_eeprom());
  m._sim_start(0, 1234); time = 0; log = []; run(2700);
}
start();
press(3); // introduction
press(3); assert.equal(code(60), "."); assert.ok(Math.abs(marks()[0] - 60) <= 4, `dit ${marks()}`);
log = []; press(3); run(300); assert.equal(code(60), "-"); assert.ok(Math.abs(marks()[0] - 180) <= 4, `dah ${marks()}`);
log = []; press(3); run(500); assert.equal(code(60), ".-");
for (let i = 0; i < 5; i++) press(3);
key(0, 80); key(1, 300); // detection: dit, dah
run(1700); log = []; run(700); // the trainer plays A
let before = screen();
log = []; key(0, 40); run(60); key(1, 40); run(900); // the user keys A on the paddle at 12 WPM
assert.equal(code(100), ".-", `keyed ${marks()}`);
assert.ok(Math.abs(marks()[0] - 100) <= 5 && Math.abs(marks()[1] - 300) <= 5, `12 WPM: ${marks()}`);
assert.notEqual(screen(), before, "the right answer changes the screen");
press(0); // leaves and saves
const saved = m.HEAPU8.slice(m._sim_eeprom(), m._sim_eeprom() + 4096);
assert.ok(saved.subarray(512, 1536).some((b) => b !== 0xff), "the progress is in the EEPROM");
before = screen(); start(saved); assert.equal(screen(), before, "a restart shows the same rank and lesson");
for (let i = 0; i < 40; i++) { press(2, 60); run(200); } // a long use must not fill any log of the port models
run(120000);
console.log("sim: all checks passed");
