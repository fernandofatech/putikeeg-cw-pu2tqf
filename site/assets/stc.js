// SPDX-FileCopyrightText: 2026 Fernando Azevedo PU2TQF
// SPDX-FileCopyrightText: 2013-2023 Grigori Goronzy
// SPDX-License-Identifier: MIT
// STC8H download protocol for Web Serial. Ported from the stc8d protocol of stcgal (github.com/grigorig/stcgal).

export const HANDSHAKE_BAUD = 2400;
export const TRANSFER_BAUD = 115200;
const BLOCK = 64;
const MODELS = { 0xf74c: "STC8H3K64S2", 0xf744: "STC8H3K64S4" };
const CODE_SIZE = 61440; // the rest of the 64 KB is the EEPROM

export class StcError extends Error {
  constructor(code, detail = "") { super(`${code} ${detail}`.trim()); this.code = code; }
}
class FrameError extends Error {}

const u16 = (v) => [(v >> 8) & 255, v & 255];
const u32 = (v) => [(v >>> 24) & 255, (v >>> 16) & 255, (v >>> 8) & 255, v & 255];
const get16 = (b, i) => (b[i] << 8) | b[i + 1];
const get32 = (b, i) => ((b[i] << 24) | (b[i + 1] << 16) | (b[i + 2] << 8) | b[i + 3]) >>> 0;
// Python rounds a tie to the even number.
const round = (x) => { const f = Math.floor(x); const d = x - f; return d < 0.5 ? f : d > 0.5 ? f + 1 : f % 2 === 0 ? f : f + 1; };
const sleep = (ms) => new Promise((r) => setTimeout(r, ms));

export function frame(payload) {
  const body = [0x6a, ...u16(payload.length + 6), ...payload];
  const sum = body.reduce((a, b) => a + b, 0) & 0xffff;
  return Uint8Array.from([0x46, 0xb9, ...body, ...u16(sum), 0x16]);
}

/**
 * link: { write(bytes), read(count, timeoutMs) -> bytes or throws, available() -> number, setBaud(baud), clear() }
 * on: { state(name, detail), progress(0..1) }; isCancelled() stops the wait for the chip.
 */
export async function program(link, image, { clockHz = 24000000, on = {}, isCancelled = () => false, pulseMs = 30 } = {}) {
  const state = (name, detail) => on.state && on.state(name, detail);
  const send = (payload) => link.write(frame(payload));

  async function receive(timeout) {
    const first = (await link.read(1, timeout))[0];
    if (first !== 0x68) {
      if (first !== 0x46) throw new FrameError("start");
      const rest = await link.read(2, timeout);
      if (rest[0] !== 0xb9 || rest[1] !== 0x68) throw new FrameError("start");
    }
    const size = await link.read(2, timeout);
    const length = get16(size, 0);
    if (length < 6 || length > 600) throw new FrameError("length");
    const body = await link.read(length - 3, timeout);
    if (body[body.length - 1] !== 0x16) throw new FrameError("end");
    let sum = 0x68 + size[0] + size[1];
    for (let i = 0; i < body.length - 3; i++) sum += body[i];
    if ((sum & 0xffff) !== get16(body, body.length - 3)) throw new FrameError("checksum");
    return body.slice(0, body.length - 3);
  }
  async function pulse(value, timeout = 0) {
    for (let waited = 0; ; waited += pulseMs) {
      if (isCancelled()) throw new StcError("cancelled");
      if (timeout && waited > timeout) throw new StcError("no-answer");
      await link.write(Uint8Array.of(value));
      await sleep(pulseMs);
      if (link.available() > 0) return;
    }
  }
  async function ask(payload, first, second) {
    await send(payload);
    let r;
    try { r = await receive(15000); } catch (e) { throw new StcError("no-answer", e.message); }
    if (r[0] === 0x0f && r.length === 1) throw new StcError("locked");
    if (r[0] !== first || (second !== undefined && r[1] !== second)) throw new StcError("bad-answer", first.toString(16));
    return r;
  }

  if (image.length > CODE_SIZE) throw new StcError("too-large");
  const data = new Uint8Array(Math.ceil(image.length / 512) * 512).fill(255);
  data.set(image);

  state("waiting");
  let status = null;
  link.clear();
  while (!status) {
    try {
      await pulse(0x7f);
      status = await receive(500);
      if (status[0] === 0x80) {
        await link.write(Uint8Array.from([0x46, 0xb9, 0x6a, 0x00, 0x07, 0x80, 0x00, 0xf1, 0x16]));
        await pulse(0x7f);
        status = await receive(500);
      }
      if (status.length < 40) status = null;
    } catch (e) {
      if (e instanceof StcError) throw e;
      status = null;
    }
  }
  const magic = get16(status, 20);
  if (!MODELS[magic]) throw new StcError("wrong-chip", magic.toString(16));
  const bsl = status[17];
  state("found", { model: MODELS[magic], bsl: `${bsl >> 4}.${bsl & 15}` });
  const guard = bsl >= 0x72;

  // Trim the internal oscillator, in two rounds.
  const target = round(clockHz / HANDSHAKE_BAUD);
  const calibrate = async (challenge) => {
    await send([0x00, challenge.length / 2, ...challenge]);
    await pulse(0xfe, 1000);
    let r;
    try { r = await receive(15000); } catch (e) { throw new StcError("no-answer", e.message); }
    if (r.length < 2 || r[0] !== 0 || r.length < 2 + 2 * r[1]) throw new StcError("bad-answer", "trim");
    return r;
  };
  const ranges = [0x00, 0x10, 0x20, 0x30].flatMap((r) => [0x00, r, 0xff, r]);
  let answer = await calibrate(ranges);
  let divider = 0;
  let center = 0;
  let range = 0;
  for (let d = 1; d <= 5 && !divider; d++) {
    for (let i = 0; i < answer[1] >> 1; i++) {
      const a = get16(answer, 2 + 4 * i);
      const b = get16(answer, 4 + 4 * i);
      if (a <= target * d && b >= target * d) {
        center = round(((target * d - a) * 255) / (b - a));
        range = ranges[4 * i + 3];
        divider = d;
        break;
      }
    }
  }
  if (!divider || center < 6 || center > 250) throw new StcError("trim");
  const fine = [];
  for (let i = -6; i < 6; i++) fine.push(center + i, range);
  answer = await calibrate(fine);
  let best = null;
  for (let i = 0; i < answer[1]; i++) {
    const count = get16(answer, 2 + 2 * i);
    const error = Math.abs(count - target * divider);
    if (!best || error < best.error) best = { error, count, trim: fine[2 * i] };
  }
  const frequency = round((best.count * HANDSHAKE_BAUD) / divider);
  if (Math.abs(frequency / clockHz - 1) > 0.02) throw new StcError("trim", String(frequency));
  state("trimmed", { frequency });

  await ask([0x01, 0x00, 0x00, ...u16(round(65536 - 24e6 / (TRANSFER_BAUD * 4))), range, best.trim, 0x98], 0x01);
  await link.setBaud(TRANSFER_BAUD);
  await ask([0x05, ...(guard ? [0x00, 0x00, 0x5a, 0xa5] : [])], 0x05);

  state("erasing");
  await ask([0x03, 0x00, ...(guard ? [0x00, 0x5a, 0xa5] : [])], 0x03);

  state("writing");
  for (let i = 0; i < data.length; i += BLOCK) {
    await ask([i === 0 ? 0x22 : 0x02, ...u16(i), ...(guard ? [0x5a, 0xa5] : []), ...data.subarray(i, i + BLOCK)], 0x02, 0x54);
    if (on.progress) on.progress((i + BLOCK) / data.length);
  }
  if (guard) await ask([0x07, 0x00, 0x00, 0x5a, 0xa5], 0x07, 0x54);

  state("options");
  const options = new Array(40).fill(255);
  options[3] = options[6] = options[22] = 0;
  options.splice(24, 4, ...u32(frequency));
  options.splice(28, 3, best.trim, range, divider);
  options[32] = status[9];
  options.splice(36, 4, status[10], status[11], status[15], CODE_SIZE / 256);
  await ask([0x04, 0x00, 0x00, ...(guard ? [0x5a, 0xa5] : []), ...options], 0x04, 0x54);

  await send([0xff]); // restart
  state("done");
  return { frequency, model: MODELS[magic] };
}

/** Web Serial link with even parity. The port must be closed. */
export async function openSerial(port) {
  let buffer = [];
  let reader = null;
  let loop = null;
  let wake = null;
  const open = async (baud) => {
    await port.open({ baudRate: baud, parity: "even", bufferSize: 4096 });
    reader = port.readable.getReader();
    loop = (async () => {
      try {
        for (;;) {
          const { value, done } = await reader.read();
          if (done) break;
          buffer.push(...value);
          if (wake) wake();
        }
      } catch { /* the port closed or a parity error came: the frame check finds a loss */ }
    })();
  };
  const close = async () => {
    try { await reader.cancel(); } catch { /* already closed */ }
    await loop;
    reader.releaseLock();
    await port.close();
  };
  await open(HANDSHAKE_BAUD);
  return {
    async write(bytes) {
      const writer = port.writable.getWriter();
      try { await writer.write(bytes); } finally { writer.releaseLock(); }
    },
    async read(count, timeout) {
      const end = Date.now() + timeout;
      while (buffer.length < count) {
        const left = end - Date.now();
        if (left <= 0) throw new Error("timeout");
        await new Promise((r) => { const t = setTimeout(r, left); wake = () => { clearTimeout(t); r(); }; });
        wake = null;
      }
      return Uint8Array.from(buffer.splice(0, count));
    },
    available: () => buffer.length,
    clear: () => { buffer = []; },
    async setBaud(baud) { await close(); buffer = []; await open(baud); },
    close,
  };
}
