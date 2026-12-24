// SPDX-FileCopyrightText: 2026 Fernando Azevedo PU2TQF
// SPDX-License-Identifier: BSD-3-Clause
// Reads the Intel HEX image and writes the data of the user over the identity block (firmware/inc/app/identity.h).

const MAGIC = "CWTRNID1";
/** Field name, size with the ending 0 byte. The order is the layout of identity_t, after the language byte. */
export const FIELDS = [["call", 11], ["name", 9], ["state", 5], ["qth", 17], ["zone", 3], ["rig", 9], ["antenna", 11]];

export function parseHex(text) {
  const parts = [];
  let end = 0;
  for (const line of text.split(/\r?\n/)) {
    if (!line) continue;
    const bytes = line.slice(1).match(/../g).map((h) => parseInt(h, 16));
    if (line[0] !== ":" || bytes.some(Number.isNaN) || bytes.length !== bytes[0] + 5 || (bytes.reduce((a, b) => a + b, 0) & 255) !== 0) throw new Error("bad HEX line");
    if (bytes[3] === 1) break;
    if (bytes[3] !== 0) throw new Error("unexpected HEX record");
    const address = (bytes[1] << 8) | bytes[2];
    parts.push([address, bytes.slice(4, -1)]);
    end = Math.max(end, address + bytes[0]);
  }
  const image = new Uint8Array(end).fill(255);
  for (const [address, data] of parts) image.set(data, address);
  return image;
}

export function toHex(image) {
  const line = (address, type, data) => {
    const bytes = [data.length, address >> 8, address & 255, type, ...data];
    bytes.push(-bytes.reduce((a, b) => a + b, 0) & 255);
    return ":" + bytes.map((b) => b.toString(16).padStart(2, "0")).join("").toUpperCase();
  };
  const lines = [];
  for (let i = 0; i < image.length; i += 32) lines.push(line(i, 0, [...image.subarray(i, i + 32)]));
  return lines.concat(line(0, 1, []), "").join("\n");
}

/** Capital letters without accents, and only characters that have a Morse code. */
export function clean(field, value) {
  const size = FIELDS.find((f) => f[0] === field)[1] - 1;
  const allowed = field === "call" ? /[^A-Z0-9/]/g : field === "zone" ? /[^0-9]/g : /[^A-Z0-9 /.,?-]/g;
  return value.normalize("NFD").replace(/[\u0300-\u036f]/g, "").toUpperCase().replace(allowed, "").replace(/ +/g, " ").trimStart().slice(0, size);
}

export function findIdentity(bytes) {
  const magic = [...MAGIC].map((c) => c.charCodeAt(0));
  let found = -1;
  for (let i = 0; i + 74 <= bytes.length; i++) {
    if (magic.every((m, k) => bytes[i + k] === m)) {
      if (found >= 0) throw new Error("two identity blocks");
      found = i;
    }
  }
  if (found < 0) throw new Error("no identity block");
  return found;
}

/** Writes @p user ({language: "pt"|"en", call, name, ...}) in place. An empty field keeps the value of the image. */
export function personalize(bytes, user, at = findIdentity(bytes)) {
  let offset = at + MAGIC.length;
  if (user.language) bytes[offset] = user.language === "en" ? 1 : 0;
  offset += 1;
  for (const [field, size] of FIELDS) {
    const text = clean(field, user[field] || "").trimEnd();
    if (text) for (let i = 0; i < size; i++) bytes[offset + i] = i < text.length ? text.charCodeAt(i) : 0;
    offset += size;
  }
  return bytes;
}
