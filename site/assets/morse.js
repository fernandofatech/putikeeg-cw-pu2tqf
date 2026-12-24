// SPDX-FileCopyrightText: 2026 Fernando Azevedo PU2TQF
// SPDX-License-Identifier: BSD-3-Clause
// Morse sound and pictures for the pages, with Farnsworth spacing.
export const PROSIGNS = { "\u0001": "SK", "\u0002": "AR", "\u0003": "BT", "\u0004": "KN", "\u0005": "AS" };
let morse = {};
let audio = null, gain = null, osc = null, stopAt = 0;
export const setTable = (table) => { morse = table; };
export const show = (text) => [...text].map((c) => (PROSIGNS[c] ? `<${PROSIGNS[c]}>` : c)).join("");
export const codeOf = (c) => morse[c] || "";

export function context() {
  if (!audio) {
    audio = new AudioContext(); osc = audio.createOscillator(); gain = audio.createGain();
    gain.gain.value = 0; osc.connect(gain).connect(audio.destination); osc.start();
  }
  if (audio.state === "suspended") audio.resume();
  return audio;
}
export function tone(on, hz = 600) {
  const a = context(); osc.frequency.value = hz;
  gain.gain.cancelScheduledValues(a.currentTime); gain.gain.setTargetAtTime(on ? 0.35 : 0, a.currentTime, 0.003);
}
export function silence() { if (audio) { gain.gain.cancelScheduledValues(0); gain.gain.setTargetAtTime(0, audio.currentTime, 0.003); } stopAt++; }

/** Plays the text; the promise ends with the sound, false when another sound took over. */
export async function play(text, { wpm = 20, eff = 8, hz = 600 } = {}) {
  const a = context(); silence(); const mine = stopAt;
  osc.frequency.value = hz;
  const dit = 1.2 / wpm, unit = eff < wpm ? (60 / eff - 31 * dit) / 19 : dit;
  let t = a.currentTime + 0.06;
  for (const word of text.split(" ")) {
    for (const c of word) {
      for (const e of codeOf(c)) {
        const d = e === "-" ? 3 * dit : dit;
        gain.gain.setValueAtTime(0, t); gain.gain.linearRampToValueAtTime(0.35, t + 0.006);
        gain.gain.setValueAtTime(0.35, t + d - 0.003); gain.gain.linearRampToValueAtTime(0, t + d + 0.003);
        t += d + dit;
      }
      t += 3 * unit - dit;
    }
    t += 4 * unit;
  }
  t -= 7 * unit;
  await new Promise((r) => setTimeout(r, Math.max(0, (t - a.currentTime) * 1000)));
  return mine === stopAt;
}

/** Dits and dahs as bars. */
export function bars(code) {
  const span = document.createElement("span");
  span.className = "code"; span.setAttribute("aria-hidden", "true");
  for (const e of code) { const i = document.createElement("i"); i.className = e === "-" ? "dah" : "dit"; span.append(i); }
  return span;
}
