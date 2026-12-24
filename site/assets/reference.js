// SPDX-FileCopyrightText: 2026 Fernando Azevedo PU2TQF
// SPDX-License-Identifier: BSD-3-Clause
// Every play button of the page: data-morse holds the text.
import { play, setTable } from "./morse.js";
const ready = fetch(new URL("course.json", import.meta.url)).then((r) => r.json()).then((d) => setTable(d.morse));
document.addEventListener("click", async (e) => {
  const b = e.target.closest("[data-morse]");
  if (b) { await ready; play(b.dataset.morse, { wpm: 20, eff: b.dataset.morse.length > 1 ? 13 : 20 }); }
});
