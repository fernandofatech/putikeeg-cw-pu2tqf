#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Fernando Azevedo PU2TQF
# SPDX-License-Identifier: BSD-3-Clause
"""Draws docs/wiring-esp32.*.svg and docs/wiring-steps.*.svg: an ESP32 board as the serial adapter of the trainer."""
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

def wiring(key, T):
    box(20, 90, 300, 720, "#1f7a52", 16, "#1d3f9b", 12)
    text(170, 150, T("TREINADOR", "TRAINER"), 38, "#fff", 800, "middle")
    holes = {"VCC": 220, "GND": 330, "P3.0": 440, "P3.1": 550}
    box(228, 180, 64, 410, "none", 4, "#fff", 3)
    for name, y in holes.items(): dot(260, y, 18, "#d9c98a"); dot(260, y, 9, "#222"); text(212, y + 13, name, 38, "#fff", 800, "end")
    path("M240 200l40 40M280 200l-40 40", "#ff4a3a", 9)
    text(345, 233, T("VCC fica vazio", "Leave VCC empty"), 38, RED, 800)
    box(70, 640, 200, 90, "#efe9d2", 6, "#8d8668", 3); text(170, 697, "BATTERY", 32, "#5c563d", 800, "middle")
    text(170, 775, T("conectada", "connected"), 32, "#fff", 600, "middle")
    box(740, 385, 190, 220, "#fbfbf8", 10, "#9aa3ad", 4); text(835, 645, T("protoboard", "breadboard"), 32, GREY, 600, "middle")
    for y in (440, 550):
        box(752, y - 20, 166, 40, "#ffe9a8", 20, "#d9a400", 3)
        for x in range(772, 900, 42): box(x - 7, y - 7, 14, 14, "#555", 2)
    box(1100, 90, 280, 720, "#17191d", 12); box(1190, 40, 110, 80, "#c3c8ce", 8); text(1245, 28, "micro-USB", 30, GREY, 600, "middle")
    text(1215, 175, "ESP32", 38, "#fff", 800, "middle"); dot(1335, 160, 17, "#cfd6de"); text(1335, 217, "EN", 32, "#ffd84d", 800, "middle")
    box(1235, 300, 125, 480, "#c9b56b", 8); text(1297, 555, "Wi-Fi", 34, "#4b4220", 700, "middle")
    for name, y in (("19", 260), ("GND", 330), ("21", 400), ("RX", 470), ("TX", 540), ("22", 610), ("23", 680), ("GND", 750)):
        used = 330 <= y <= 540 and name != "21"
        dot(1122, y, 11, "#ffd84d" if used else "#8d949e"); text(1142, y + 12, name, 36 if used else 30, "#ffd84d" if used else "#8d949e", 800 if used else 500)
    wire("M345 330H1050", "orange"); pin(260, 330); socket(1050, 330)
    wire("M345 440H420", "brown"); pin(260, 440); socket(420, 440)
    wire("M345 550H420", "green"); pin(260, 550); socket(420, 550)
    path("M480 440H772M480 550H772", "#aeb6c0", 7)
    box(530, 417, 140, 46, "#222", 6); box(632, 417, 18, 46, "#f4f4f4", 0)
    box(530, 529, 140, 42, "#e2c79a", 17, "#8a744a", 2)
    for x, c in ((555, "#7a4322"), (581, "#111"), (607, "#7a4322"), (643, "#c9a227")): box(x, 529, 12, 42, c, 0)
    wire("M983 440C1015 440 1015 470 1050 470", "yellow"); pin(898, 440); socket(1050, 470)
    wire("M983 550C1015 550 1015 540 1050 540", "red"); pin(898, 550); socket(1050, 540)
    text(600, 398, T("diodo, faixa →", "diode, band →"), 34, INK, 700, "middle"); text(600, 617, T("resistor 100 Ω", "100 Ω resistor"), 34, INK, 700, "middle")
    number(385, 285, 1); number(385, 392, 2); number(385, 605, 3)
    text(700, 712, T("ESP32 parada: segure o botão EN", "Keep the ESP32 stopped: hold the EN"), 34, INK, 700, "middle")
    text(700, 755, T("ou ligue o pino EN ao GND dela.", "button or join its EN and GND pins."), 34, INK, 700, "middle")
    save("wiring-esp32", key, 1400, 840, T("Ligação do treinador a uma ESP32: GND ao GND, P3.0 pelo diodo ao RX, P3.1 pelo resistor ao TX, VCC vazio", "Trainer to ESP32 wiring: GND to GND, P3.0 through the diode to RX, P3.1 through the resistor to TX, VCC empty"))

def steps(key, T):
    cards = [T(["Abra e ache", "os 4 furos"], ["Open it, find", "the 4 pads"]), T(["Ligue os fios,", "bateria solta"], ["Connect wires,", "battery out"]),
             T(["Ponha a bateria,", "deixe desligado"], ["Battery in,", "switch off"]), T(["Clique em", "Instalar"], ["Press", "Install"]), T(["Agora ligue", "o treinador"], ["Now switch", "the trainer on"])]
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
    save("wiring-steps", key, 1400, 400, T("Cinco passos: abrir, ligar os fios, pôr a bateria, clicar em instalar e ligar o treinador", "Five steps: open, connect the wires, insert the battery, press install and switch the trainer on"))

for index, key in enumerate(("pt", "en")):
    pick = lambda *both: both[index]
    wiring(key, pick); steps(key, pick)
