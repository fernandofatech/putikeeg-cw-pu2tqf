// SPDX-FileCopyrightText: 2026 Fernando Azevedo PU2TQF
// SPDX-License-Identifier: BSD-3-Clause
// The trainer on the page: runs the firmware (WebAssembly) and gives it a screen, buttons, a key and a speaker.
import { findIdentity, personalize } from "./firmware.js";

const INK = [16, 28, 48], GLASS = [190, 215, 235];
const KEYS = { ArrowLeft: ["b", 1], ArrowRight: ["b", 2], Enter: ["b", 3], Escape: ["b", 0], Backspace: ["b", 0], z: ["k", 0], x: ["k", 1], " ": ["k", 0] };
const EEPROM = 4096;
let scriptLoad = null;
const loadScript = (url) => (scriptLoad ??= new Promise((ok, fail) => {
  const s = document.createElement("script");
  s.src = url; s.onload = ok; s.onerror = () => fail(new Error("trainer.js"));
  document.head.append(s);
}));

export async function mountDevice(host, { storage = "cw-trainer", keyboard = true, user = null } = {}) {
  const base = new URL("./sim/", import.meta.url);
  const en = document.documentElement.lang === "en";
  const names = en ? ["Back", "Previous", "Next", "OK"] : ["Voltar", "Anterior", "Próximo", "OK"];
  host.innerHTML = `
    <div class="device-body">
      <canvas width="128" height="64" role="img" aria-label="${en ? "Trainer screen" : "Tela do treinador"}"></canvas>
      <div class="device-buttons">${names.map((n, i) => `<button type="button" data-b="${i}" aria-label="${n}"></button>`).join("")}</div>
      <p class="device-name">CW TRAINER</p>
    </div>
    <div class="device-key">
      <button type="button" data-k="0"><span class="el dit"></span><kbd>Z</kbd></button>
      <button type="button" data-k="1"><span class="el dah"></span><kbd>X</kbd></button>
    </div>`;
  await loadScript(new URL("trainer.js", base));
  const m = await createTrainer({ locateFile: (f) => new URL(f, base).href });
  const context = host.querySelector("canvas").getContext("2d");
  const picture = context.createImageData(128, 64);

  let audio = null, gain = null, osc = null, anchor = 0, simMs = 0, last = 0, saved = "", running = true;
  function wakeAudio() {
    if (!audio) {
      audio = new AudioContext({ latencyHint: "interactive" });
      osc = audio.createOscillator(); gain = audio.createGain();
      gain.gain.value = 0; osc.connect(gain).connect(audio.destination); osc.start();
    }
    if (audio.state === "suspended") audio.resume();
  }
  const load = () => { try { return storage && JSON.parse(localStorage.getItem(storage)); } catch { return null; } };
  function save() {
    if (!storage) return;
    const at = m._sim_eeprom();
    const text = JSON.stringify([...m.HEAPU8.subarray(at, at + 1536)]);
    if (text !== saved) { saved = text; try { localStorage.setItem(storage, text); } catch { /* private window */ } }
  }
  function start(owner) {
    if (owner) personalize(m.HEAPU8, owner, findIdentity(m.HEAPU8));
    m._sim_reset();
    const old = load();
    if (Array.isArray(old) && old.length <= EEPROM) m.HEAPU8.set(old, m._sim_eeprom());
    const english = owner?.language ? owner.language === "en" : en;
    m._sim_start(english ? 1 : 0, (Date.now() ^ (performance.now() * 1000)) >>> 0);
    simMs = 0; anchor = 0;
  }
  function step(now) {
    if (!running) return;
    const ms = Math.min(100, Math.round(now - last));
    if (ms > 0) {
      last = now;
      const drawn = m._sim_run(ms);
      if (audio && audio.state === "running") {
        const soon = audio.currentTime + 0.012;
        if (anchor + simMs / 1000 < soon || anchor + simMs / 1000 > soon + 0.12) anchor = soon + 0.01 - simMs / 1000;
        const at = m._sim_edges() >> 2, ramp = m._sim_ramp_ms() / 1000;
        osc.frequency.value = m._sim_tone_hz();
        for (let i = 0; i < m._sim_edge_count(); i++) {
          const e = m.HEAPU32[at + i], t = anchor + (simMs + (e >> 1)) / 1000, on = e & 1;
          gain.gain.setValueAtTime(on ? 0 : 0.35, t);
          gain.gain.linearRampToValueAtTime(on ? 0.35 : 0, t + ramp);
        }
      }
      simMs += ms;
      if (drawn) {
        const p = m._sim_pixels();
        for (let i = 0; i < 8192; i++) picture.data.set([...(m.HEAPU8[p + i] ? INK : GLASS), 255], i * 4);
        context.putImageData(picture, 0, 0);
      }
    }
    requestAnimationFrame(step);
  }
  const act = (kind, index, down) => (kind === "b" ? m._sim_button(index, down) : m._sim_key(index, down));
  for (const el of host.querySelectorAll("button")) {
    const kind = el.dataset.b !== undefined ? "b" : "k", index = Number(el.dataset.b ?? el.dataset.k);
    const up = () => { el.classList.remove("down"); act(kind, index, 0); };
    el.addEventListener("pointerdown", (e) => { wakeAudio(); el.setPointerCapture(e.pointerId); el.classList.add("down"); act(kind, index, 1); });
    el.addEventListener("pointerup", up); el.addEventListener("pointercancel", up);
    el.addEventListener("contextmenu", (e) => e.preventDefault());
    // Enter or space on a focused button: the page keyboard handler skips it.
    el.addEventListener("click", (e) => { if (e.detail === 0) { wakeAudio(); act(kind, index, 1); setTimeout(() => act(kind, index, 0), 80); } });
  }
  if (keyboard) {
    const on = (e, down) => {
      if (e.ctrlKey || e.metaKey || e.altKey || e.target.closest("input,select,textarea,button,a,summary")) return;
      const k = KEYS[e.key.length === 1 ? e.key.toLowerCase() : e.key];
      if (!k) return;
      e.preventDefault();
      if (e.repeat) return;
      wakeAudio(); act(k[0], k[1], down);
    };
    addEventListener("keydown", (e) => on(e, 1)); addEventListener("keyup", (e) => on(e, 0));
    addEventListener("blur", () => { for (const [kind, i] of Object.values(KEYS)) act(kind, i, 0); });
  }
  start(user);
  last = performance.now();
  requestAnimationFrame(step);
  setInterval(save, 2000); addEventListener("pagehide", save);
  return { restart: start, module: m, stop: () => { running = false; } };
}
