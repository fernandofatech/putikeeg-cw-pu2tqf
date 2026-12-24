// SPDX-FileCopyrightText: 2026 Fernando Azevedo PU2TQF
// SPDX-License-Identifier: BSD-3-Clause
// The course on the page. The lessons come from the firmware (course.json).
import { play, silence, tone, setTable, codeOf, show, bars } from "./morse.js";

const en = document.documentElement.lang === "en";
const T = (pt, english) => (en ? english : pt);
const L = (o) => (en ? o.en : o.pt);
const STORE = "cw-course";
const h = (tag, props = {}, ...children) => { const e = Object.assign(document.createElement(tag), props); e.append(...children.filter((c) => c != null)); return e; };
const pick = (list) => list[Math.floor(Math.random() * list.length)];
const shuffle = (list) => { const a = [...list]; for (let i = a.length - 1; i > 0; i--) { const j = Math.floor(Math.random() * (i + 1)); [a[i], a[j]] = [a[j], a[i]]; } return a; };
const wait = (ms) => new Promise((r) => setTimeout(r, ms));
const STAGES = [T("Conhecer", "Meet"), T("Reconhecer", "Recognize"), T("Transmitir", "Send"), T("Palavras", "Words")];

let data, state, lesson = 0, stage = 0, run = 0, unbind = () => {};
const load = () => { try { return JSON.parse(localStorage.getItem(STORE)) || {}; } catch { return {}; } };
const save = () => { try { localStorage.setItem(STORE, JSON.stringify(state)); } catch { /* private window */ } };
const speed = () => ({ wpm: state.wpm, eff: Math.min(state.eff, state.wpm), hz: state.hz });
const known = (n) => data.lessons.slice(0, n + 1).map((l) => l.chars).join("");
const stagesOf = (n) => (data.lessons[n].chars ? [0, 1, 2, 3] : [2, 3]);
const isDone = (n) => stagesOf(n).every((s) => (state.done[n] || []).includes(s));
const marks = { $: () => state.call || "PU2TQF", "%": () => "NANDO", "&": () => "SP", "@": () => "SP BRAZIL", "^": () => "11", "~": () => "20W", "!": () => "DIPOLE" };
const letters = "ABCDEFGHIJKLMNOPQRSTUVWXYZ";
function expand(text) {
  const dx = pick(data.countries.slice(5)).code + pick(letters) + pick(letters);
  return text.replace(/[$#%&@^~!]/g, (c) => (c === "#" ? dx : marks[c]()));
}
const phonetic = (c) => (c >= "A" && c <= "Z" ? data.phonetic[c.charCodeAt(0) - 65] : "");

const main = document.querySelector("#lesson"), nav = document.querySelector("#lessons");

function renderNav() {
  nav.replaceChildren(...data.lessons.map((l, n) => {
    const b = h("button", { type: "button", className: n === lesson ? "current" : "" }, h("span", { className: "num" }, String(n + 1)), h("span", {}, show(L(l.title))), h("span", { className: "mark" }, isDone(n) ? "✓" : ""));
    if (n === lesson) b.setAttribute("aria-current", "true");
    b.onclick = () => open(n);
    return h("li", {}, b);
  }));
  const all = data.lessons.filter((_, n) => isDone(n)).length;
  document.querySelector("#total").textContent = T(`${all} de 20 aulas, ${state.xp} XP`, `${all} of 20 lessons, ${state.xp} XP`);
}

function open(n, s) {
  silence(); unbind(); run++;
  lesson = n;
  const left = stagesOf(n).filter((x) => !(state.done[n] || []).includes(x));
  stage = s ?? left[0] ?? stagesOf(n)[0];
  history.replaceState(null, "", `#${n + 1}`);
  renderNav();
  const l = data.lessons[n];
  const tabs = h("div", { className: "stages" }, ...stagesOf(n).map((x) => {
    const b = h("button", { type: "button", className: x === stage ? "current" : "" }, STAGES[x] + ((state.done[n] || []).includes(x) ? " ✓" : ""));
    b.onclick = () => open(n, x);
    return b;
  }));
  const work = h("div", { className: "work" });
  main.replaceChildren(h("h2", {}, T(`Aula ${n + 1}: `, `Lesson ${n + 1}: `) + show(L(l.title))), tabs, work);
  [meet, listen, send, words][stage](work, l, n);
}

function finish(work, right, total, n, s) {
  unbind();
  const percent = Math.round((100 * right) / total), passed = percent >= 80;
  if (passed) { state.done[n] = [...new Set([...(state.done[n] || []), s])]; save(); renderNav(); }
  const list = stagesOf(n), next = list[list.indexOf(s) + 1];
  const go = h("button", { type: "button", className: "primary" }, !passed ? T("Tentar de novo", "Try again") : next !== undefined ? T("Próxima etapa", "Next stage") : n < 19 ? T("Próxima aula", "Next lesson") : T("Voltar ao começo", "Back to the start"));
  go.onclick = () => (!passed ? open(n, s) : next !== undefined ? open(n, next) : open(n < 19 ? n + 1 : 0));
  work.replaceChildren(h("p", { className: "score" }, `${percent}%`), h("p", {}, passed ? T("Etapa concluída.", "Stage complete.") : T("Faltou pouco: 80% passa. O que você errou vai voltar mais vezes.", "Almost: 80% passes. What you missed will come back more often.")), go);
  go.focus();
}

function meet(work, l, n) {
  const heard = new Set();
  const next = h("button", { type: "button", className: "primary", disabled: true }, T("Já conheço, próxima etapa", "I know them, next stage"));
  next.onclick = () => finish(work, 1, 1, n, 0);
  const cards = [...l.chars].map((c) => {
    const b = h("button", { type: "button", className: "card" }, h("strong", {}, show(c)), bars(codeOf(c)), h("small", {}, phonetic(c) || "\u00a0"));
    b.setAttribute("aria-label", T(`Ouvir ${show(c)}`, `Play ${show(c)}`));
    b.onclick = () => { play(c, speed()); heard.add(c); b.classList.add("heard"); next.disabled = heard.size < l.chars.length; };
    return b;
  });
  work.append(h("p", {}, T("Toque em cada um e repita o som com a boca: “di” para o curto, “dah” para o longo. Decore a melodia, não os pontos.", "Tap each one and say the sound: “di” for short, “dah” for long. Learn the melody, not the dots.")), h("div", { className: "cards" }, ...cards), next);
}

/** Listening quiz. make() returns {text, options}. */
async function quiz(work, total, make, n, s) {
  const mine = run;
  let right = 0;
  for (let i = 0; i < total; i++) {
    const { text, options } = make();
    const bar = h("progress", { max: total, value: i });
    const hint = h("p", { className: "hint" }, T("Qual foi?", "Which one was it?"));
    const again = h("button", { type: "button", className: "quiet" }, T("Ouvir de novo (R)", "Play again (R)"));
    again.onclick = () => play(text, speed());
    const buttons = options.map((o, k) => h("button", { type: "button", className: "option" }, show(o), h("kbd", {}, String(k + 1))));
    work.replaceChildren(bar, hint, h("div", { className: "options" + (options.length === 4 ? " four" : "") }, ...buttons), again);
    const choice = await new Promise((resolve) => {
      buttons.forEach((b, k) => { b.onclick = () => resolve(k); });
      const keys = (e) => { if (e.target.closest("input,select")) return; const k = Number(e.key) - 1; if (buttons[k]) resolve(k); else if (e.key.toLowerCase() === "r") again.click(); };
      addEventListener("keydown", keys); unbind = () => { removeEventListener("keydown", keys); resolve(-1); };
      play(text, speed());
    });
    unbind(); if (mine !== run) return;
    const ok = options[choice] === text;
    buttons.forEach((b, k) => { b.disabled = true; if (options[k] === text) b.classList.add("right"); else if (k === choice) b.classList.add("wrong"); });
    if (ok) { right++; state.xp += 5; hint.textContent = T("Certo!", "Right!"); } else {
      hint.replaceChildren(T("Era ", "It was "), h("strong", {}, show(text)), " ", text.length === 1 ? bars(codeOf(text)) : "");
    }
    for (const c of ok ? (text.length === 1 ? text : "") : text) state.weak[c] = Math.max(0, Math.min(9, (state.weak[c] || 0) + (ok ? -1 : 3)));
    save();
    if (!ok) { await wait(300); await play(text, speed()); }
    await wait(ok ? 600 : 900);
    if (mine !== run) return;
  }
  finish(work, right, total, n, s);
}

function listen(work, l, n) {
  const pool = known(n);
  let last = "";
  quiz(work, 16, () => {
    const bag = [...pool].flatMap((c) => Array((l.chars.includes(c) ? 6 : 1) + (state.weak[c] || 0)).fill(c)).filter((c) => c !== last);
    const text = last = pick(bag);
    return { text, options: shuffle([text, ...shuffle([...pool].filter((c) => c !== text)).slice(0, 3)]) };
  }, n, 1);
}
function words(work, l, n) {
  const items = l.items.split("|");
  let last = -1;
  quiz(work, 10, () => {
    let k; do k = Math.floor(Math.random() * items.length); while (k === last); last = k;
    const text = expand(items[k]), options = new Set([text]);
    while (options.size < 3) options.add(expand(pick(items)));
    return { text, options: shuffle([...options]) };
  }, n, 3);
}

/** Straight key on the space bar, the mouse or a finger. The dit length follows the hand of the user. */
function send(work, l, n) {
  const mine = run, total = 8, items = l.chars ? [...l.chars] : l.items.split("|");
  const reverse = Object.fromEntries(Object.entries(data.morse).map(([c, code]) => [code, c]));
  let i = 0, right = 0, text = "", at = 0, code = "", down = 0, dit = 120, timer = 0, missed = false, last = "";
  const bar = h("progress", { max: total }), target = h("p", { className: "target" }), live = h("p", { className: "live" }), hint = h("p", { className: "hint" });
  const key = h("button", { type: "button", className: "key" }, T("Segure aqui ou na barra de espaço", "Hold here or the space bar"));
  const hear = h("button", { type: "button", className: "quiet" }, T("Ouvir", "Play")), skip = h("button", { type: "button", className: "quiet" }, T("Pular", "Skip"));
  work.replaceChildren(bar, h("p", {}, T("Transmita o que aparece. Curto para o ponto, três vezes mais longo para o traço.", "Key what you see. Short for the dit, three times longer for the dah.")), target, live, hint, key, h("p", {}, hear, " ", skip));
  const draw = () => {
    const done = h("span", { className: "sent" }, show(text.slice(0, at)));
    target.replaceChildren(done, h("span", { className: "now" }, show(text[at] || "")), show(text.slice(at + 1)));
    hint.replaceChildren(...(text[at] ? [bars(codeOf(text[at]))] : []));
  };
  const next = () => {
    if (i === total) return finish(work, right, total, n, 2);
    bar.value = i; at = 0; code = ""; missed = false;
    do text = expand(pick(items)); while (text === last && items.length > 1);
    last = text; live.textContent = ""; draw();
  };
  const settle = () => {
    const got = reverse[code] || "?"; code = "";
    if (got === text[at]) { at++; while (text[at] === " ") at++; live.textContent = show(got); state.xp += 1; } else { missed = true; live.textContent = T(`Você fez ${show(got)}. De novo.`, `You sent ${show(got)}. Once more.`); }
    draw();
    if (at >= text.length) { if (!missed) { right++; state.xp += 8; } i++; save(); live.textContent = T("Certo!", "Right!"); setTimeout(() => { if (mine === run) next(); }, 700); }
  };
  const press = () => { if (down || at >= text.length) return; clearTimeout(timer); down = performance.now(); tone(true, state.hz); key.classList.add("down"); };
  const release = () => {
    if (!down) return;
    const ms = performance.now() - down; down = 0; tone(false, state.hz); key.classList.remove("down");
    const dah = ms > 2 * dit; code += dah ? "-" : ".";
    dit = Math.min(250, Math.max(50, dit * 0.8 + (dah ? ms / 3 : ms) * 0.2));
    live.replaceChildren(bars(code)); timer = setTimeout(settle, Math.max(350, dit * 3));
  };
  key.addEventListener("pointerdown", (e) => { key.setPointerCapture(e.pointerId); press(); });
  key.addEventListener("pointerup", release); key.addEventListener("pointercancel", release);
  key.addEventListener("contextmenu", (e) => e.preventDefault());
  const keyDown = (e) => { if (e.key === " " && !e.target.closest("input,select")) { e.preventDefault(); if (!e.repeat) press(); } };
  const keyUp = (e) => { if (e.key === " " && !e.target.closest("input,select")) { e.preventDefault(); release(); } };
  addEventListener("keydown", keyDown); addEventListener("keyup", keyUp);
  unbind = () => { removeEventListener("keydown", keyDown); removeEventListener("keyup", keyUp); clearTimeout(timer); };
  hear.onclick = () => { play(text, speed()); hear.blur(); };
  skip.onclick = () => { skip.blur(); i++; next(); };
  next();
}

async function init() {
  data = await (await fetch(new URL("course.json", import.meta.url))).json();
  setTable(data.morse);
  state = { done: {}, weak: {}, xp: 0, wpm: 20, eff: 8, hz: 600, ...load() };
  for (const id of ["wpm", "eff", "hz"]) {
    const input = document.querySelector(`#${id}`), out = document.querySelector(`#${id}-value`);
    input.value = state[id]; out.textContent = state[id];
    input.oninput = () => { state[id] = Number(input.value); out.textContent = input.value; save(); };
    input.onchange = () => play("A", speed());
  }
  const first = data.lessons.findIndex((_, n) => !isDone(n)), asked = Number(location.hash.slice(1)) - 1;
  open(data.lessons[asked] ? asked : Math.max(0, first));
}
init();
