#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Fernando Azevedo PU2TQF
# SPDX-License-Identifier: BSD-3-Clause
"""Draws docs/wiring.*.svg, docs/wiring-esp32.*.svg and docs/wiring-steps.*.svg."""
import pathlib
DOCS = pathlib.Path(__file__).resolve().parent.parent / "docs"
INK, GREY, RED = "#101c30", "#46546b", "#c8321f"
WIRES = {"orange": "#f08a1d", "brown": "#9a6b4f", "yellow": "#f2d40c", "green": "#1fa06a", "red": "#e0252d"}
out = []
def text(x, y, s, size=34, fill=INK, weight=600, anchor="start"): out.append(f'<text x="{x}" y="{y}" font-size="{size}" fill="{fill}" font-weight="{weight}" text-anchor="{anchor}">{s}</text>')
def box(x, y, w, h, fill, rx=8, stroke="none", sw=0): out.append(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{rx}" fill="{fill}" stroke="{stroke}" stroke-width="{sw}"/>')
def dot(x, y, r, fill): out.append(f'<circle cx="{x}" cy="{y}" r="{r}" fill="{fill}"/>')
def path(d, color, width): out.append(f'<path d="{d}" fill="none" stroke="{color}" stroke-width="{width}" stroke-linecap="round" stroke-linejoin="round"/>')
def wire(d, color): path(d, INK, 18); path(d, WIRES[color], 12)
def pin(x, y, way=1): path(f"M{x} {y}h{30 * way}", "#aeb6c0", 7); box(x + 30 if way > 0 else x - 85, y - 16, 55, 32, "#1b1b1b", 4)
def socket(x, y): box(x, y - 16, 60, 32, "#1b1b1b", 4)
def number(x, y, n): dot(x, y, 28, RED); text(x, y + 12, n, 36, "#fff", 800, "middle")
def save(name, key, width, height, title):
    (DOCS / f"{name}.{key}.svg").write_text(f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {width} {height}" role="img" aria-label="{title}" font-family="Avenir Next, Segoe UI, system-ui, sans-serif"><rect width="{width}" height="{height}" fill="#fff"/>{"".join(out)}</svg>\n')
    out.clear()

def board(T):
    """The trainer, with the two empty places of the board filled. Returns the y of each pad."""
    box(20, 40, 640, 660, "#1f7a52", 16, "#1d3f9b", 12)
    text(50, 100, T("TREINADOR", "TRAINER"), 38, "#fff", 800); text(630, 98, "CW_MINI_V2.0D", 26, "#cfe8dc", anchor="end")
    pads = {"P3.1": 200, "P3.0": 340, "GND": 480, "VCC": 600}
    chip = 60
    box(chip, 165, 120, 350, "#17191d", 8); text(chip + 60, 350, "STC8H", 28, "#fff", 700, "middle")
    for name, y in pads.items():
        path(f"M{180 if name != 'VCC' else 420} {y}H600", "#e0c66a", 7)
        dot(600, y, 24, "#d9c98a"); dot(600, y, 11, "#222"); text(562, y - 22, name, 34, "#fff", 800, "end")
    for y in (200, 340):
        box(222, y - 36, 236, 72, "none", 6, "#fff", 4)
        for x in (232, 390): box(x, y - 26, 58, 52, "#cfd4da", 4)
    box(285, 180, 110, 40, "#e2c79a", 16, "#8a744a", 2)
    for x, c in ((303, "#7a4322"), (324, "#111"), (345, "#7a4322"), (372, "#c9a227")): box(x, 180, 11, 40, c, 0)
    box(285, 318, 110, 44, "#222", 6); box(366, 318, 16, 44, "#f4f4f4", 0)
    number(250, 132, 1); number(250, 272, 2)
    text(290, 144, "100 Ω", 32, "#ffe28a", 800); text(290, 284, T("diodo, faixa →", "diode, band →"), 26, "#ffe28a", 800)
    path("M580 580l40 40M620 580l-40 40", "#ff4a3a", 9); text(395, 612, T("não ligar", "leave open"), 32, "#ffd6d0", 700, "end")
    return pads

def wiring(key, T, esp32):
    pads = board(T)
    box(1020, 70, 360, 600, "#17191d", 12)
    if esp32:
        box(1140, 30, 120, 70, "#c3c8ce", 8); text(1200, 150, "ESP32", 40, "#fff", 800, "middle")
        labels = {"P3.1": "TX", "P3.0": "RX", "GND": "GND"}
        text(1200, 575, T("EN ligado ao GND", "EN joined to GND"), 32, "#ffd84d", 800, "middle"); text(1200, 615, T("ou o nosso gravador", "or our flash tool"), 28, "#c9d0d8", 600, "middle")
    else:
        text(1200, 130, T("ADAPTADOR", "ADAPTER"), 38, "#fff", 800, "middle"); text(1200, 165, "USB-serial", 28, "#c9d0d8", 600, "middle")
        labels = {"P3.1": "RX", "P3.0": "TX", "GND": "GND"}
    for name, color in (("P3.1", "red"), ("P3.0", "yellow"), ("GND", "orange")):
        y = pads[name]; wire(f"M690 {y}H960", color); pin(600, y); socket(960, y)
        dot(1046, y, 12, "#ffd84d"); text(1072, y + 13, labels[name], 38, "#ffd84d", 800)
    text(840, 85, T("três fios diretos", "three plain wires"), 32, INK, 700, "middle")
    save("wiring-esp32" if esp32 else "wiring", key, 1400, 720, T("Ligação: resistor de 100 ohms e diodo soldados na placa; P3.1, P3.0 e GND vão direto para fora; VCC fica aberto", "Wiring: 100 ohm resistor and diode soldered on the board; P3.1, P3.0 and GND go straight out; VCC stays open"))

def steps(key, T):
    cards = [T(["Abra e ache", "os 4 furos"], ["Open it, find", "the 4 pads"]), T(["Solde 2 peças", "e ligue 3 fios"], ["Solder 2 parts,", "connect 3 wires"]),
             T(["Ponha a bateria,", "deixe desligado"], ["Battery in,", "switch off"]), T(["Rode o", "gravador"], ["Run the", "flash tool"]), T(["Agora ligue", "o treinador"], ["Now switch", "the trainer on"])]
    for n, lines in enumerate(cards):
        x = 20 + n * 276; c = x + 128
        box(x, 50, 256, 330, "#f5f8fb", 14, INK if n < 4 else RED, 4); number(x + 40, 50, n + 1)
        if n == 0:
            box(c - 80, 100, 160, 130, "#1f7a52", 8, "#1d3f9b", 6)
            for k in range(4): dot(c - 50, 122 + k * 28, 9, "#ffd84d")
            box(c, 140, 50, 50, "#17191d", 4)
        elif n == 1:
            for k, color in enumerate(("orange", "yellow", "red")): wire(f"M{c - 45} {120 + k * 45}H{c + 45}", color); box(c - 85, 104 + k * 45, 45, 32, "#1b1b1b", 4); box(c + 45, 104 + k * 45, 45, 32, "#1b1b1b", 4)
        elif n == 2:
            box(c - 80, 120, 150, 90, "#dfe4ea", 8, INK, 5); box(c + 70, 145, 14, 40, INK, 3); text(c - 5, 182, "3.7 V", 38, INK, 800, "middle")
        elif n == 3:
            box(c - 75, 100, 150, 100, INK, 8); box(c - 50, 128, 100, 44, RED, 6); box(c - 100, 206, 200, 16, "#8d949e", 6)
        else:
            path(f"M{c - 38} 128a56 56 0 1 0 76 0M{c} 100v62", RED, 16)
        for k, line in enumerate(lines): text(c, 300 + k * 42, line, 28, INK, 700, "middle")
        if n < 4: path(f"M{x + 259} 215h14m-9 -9l9 9l-9 9", INK, 5)
    save("wiring-steps", key, 1400, 400, T("Cinco passos: abrir, soldar as peças e ligar os fios, pôr a bateria, rodar o gravador e ligar o treinador", "Five steps: open, solder the parts and connect the wires, insert the battery, run the flash tool and switch the trainer on"))

for index, key in enumerate(("pt", "en")):
    pick = lambda *both: both[index]
    wiring(key, pick, False); wiring(key, pick, True); steps(key, pick)
