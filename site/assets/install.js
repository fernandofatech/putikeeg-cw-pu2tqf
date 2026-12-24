// SPDX-FileCopyrightText: 2026 Fernando Azevedo PU2TQF
// SPDX-License-Identifier: BSD-3-Clause
import { parseHex, toHex, personalize, clean, FIELDS } from "./firmware.js";
import { program, openSerial, StcError } from "./stc.js";
import { mountDevice } from "./device.js";

const en = document.documentElement.lang === "en";
const T = (pt, english) => (en ? english : pt);
const $ = (s) => document.querySelector(s);
const form = $("#owner"), go = $("#install"), stop = $("#cancel"), agree = $("#agree"), status = $("#status"), bar = $("#progress");
const STORE = "cw-owner";
let busy = false, cancelled = false, device = null, timer = 0;

const owner = () => Object.fromEntries([...new FormData(form)]);
try { for (const [k, v] of Object.entries(JSON.parse(localStorage.getItem(STORE)) || {})) if (form.elements[k]) form.elements[k].value = v; } catch { /* first visit */ }
form.addEventListener("submit", (e) => e.preventDefault());
form.addEventListener("input", (e) => {
  if (FIELDS.some(([f]) => f === e.target.name)) {
    const end = e.target.value.length - e.target.selectionEnd, text = clean(e.target.name, e.target.value);
    if (text !== e.target.value) { e.target.value = text; const at = Math.max(0, text.length - end); e.target.setSelectionRange(at, at); }
  }
  try { localStorage.setItem(STORE, JSON.stringify(owner())); } catch { /* private window */ }
  clearTimeout(timer); timer = setTimeout(() => device?.restart(filled()), 400);
});
const filled = () => ({ call: "PU2TQF", name: "NANDO", state: "SP", qth: "SP BRAZIL", zone: "11", rig: "20W", antenna: "DIPOLE", ...Object.fromEntries(Object.entries(owner()).filter(([, v]) => v)) });
mountDevice($("#preview"), { storage: null, keyboard: false, user: filled() }).then((d) => { device = d; }).catch(() => $("#preview").remove());

async function image() {
  const r = await fetch(new URL("firmware.ihx", import.meta.url), { cache: "no-cache" });
  if (!r.ok) throw new Error("firmware");
  return personalize(parseHex(await r.text()), owner());
}
$("#download").onclick = async () => {
  const url = URL.createObjectURL(new Blob([toHex(await image())], { type: "text/plain" }));
  Object.assign(document.createElement("a"), { href: url, download: `cw-trainer-${(owner().call || "PU2TQF").replace("/", "-")}.ihx` }).click();
  setTimeout(() => URL.revokeObjectURL(url), 5000);
};

const say = (text, kind = "") => { status.textContent = text; status.className = kind; };
const ERRORS = {
  "wrong-chip": T("Este chip não é o STC8H3K64S2 do treinador. Nada foi apagado.", "This chip is not the STC8H3K64S2 of the trainer. Nothing was erased."),
  "no-answer": T("O chip parou de responder. Confira os fios, desligue o treinador e tente de novo: o gravador do chip não se apaga.", "The chip stopped answering. Check the wires, switch the trainer off and try again: the boot loader of the chip cannot be erased."),
  "bad-answer": T("Resposta inesperada do chip. Confira os fios e tente de novo.", "Unexpected answer from the chip. Check the wires and try again."),
  trim: T("O relógio do chip não calibrou. Desligue o treinador e tente de novo.", "The clock of the chip did not calibrate. Switch the trainer off and try again."),
  locked: T("O chip está bloqueado.", "The chip is locked."),
  cancelled: T("Cancelado. Nada foi apagado.", "Cancelled. Nothing was erased."),
};
const STATES = {
  waiting: () => T("Agora ligue o treinador. Se ele já estava ligado, desligue, espere 5 segundos e ligue.", "Now switch the trainer on. If it was on, switch it off, wait 5 seconds and switch it on."),
  found: (d) => T(`Achei o ${d.model}, gravador ${d.bsl}. Calibrando...`, `Found the ${d.model}, boot loader ${d.bsl}. Calibrating...`),
  trimmed: () => T("Relógio calibrado.", "Clock calibrated."),
  erasing: () => T("Apagando. Não desligue.", "Erasing. Do not switch off."),
  writing: () => T("Gravando. Não desligue.", "Writing. Do not switch off."),
  options: () => T("Últimos ajustes...", "Last settings..."),
  done: () => T("Pronto! Desligue e ligue o treinador. Bons contatos e 73!", "Done! Switch the trainer off and on. Good contacts and 73!"),
};
const refresh = () => { go.disabled = busy || !agree.checked; stop.hidden = !busy; };
agree.onchange = refresh; stop.onclick = () => { cancelled = true; };
if (!("serial" in navigator)) { $("#no-serial").hidden = false; go.hidden = true; }
addEventListener("beforeunload", (e) => { if (busy) e.preventDefault(); });
go.onclick = async () => {
  let link = null;
  busy = true; cancelled = false; refresh(); bar.hidden = true;
  try {
    const port = await navigator.serial.requestPort();
    const data = await image();
    link = await openSerial(port);
    await program(link, data, {
      isCancelled: () => cancelled,
      on: { state: (s, d) => { say(STATES[s](d), s === "done" ? "good" : ""); if (s === "writing") bar.hidden = false; if (s === "erasing") stop.disabled = true; }, progress: (p) => { bar.value = p; } },
    });
  } catch (e) {
    if (e.name === "NotFoundError") say(T("Nenhuma porta escolhida.", "No port was chosen."));
    else if (e instanceof StcError) say(ERRORS[e.code] || e.message, "bad");
    else say(T("Não consegui usar a porta: ", "Could not use the port: ") + e.message, "bad");
  } finally {
    try { await link?.close(); } catch { /* unplugged */ }
    busy = false; stop.disabled = false; refresh();
  }
};
refresh();
