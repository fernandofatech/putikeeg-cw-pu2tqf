#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Fernando Azevedo PU2TQF
# SPDX-License-Identifier: BSD-3-Clause
"""Records the frames that the real stcgal exchanges with a model of the chip. Usage: make_fixture.py <out.json>

The model answers like an STC8H3K64S2 boot loader 7.3; test_installer.mjs then expects the same frames from stc.js.
"""
import json, struct, sys, time, types
import serial, stcgal.protocols as P, stcgal.frontend as F
time.sleep = lambda _s: None
def mcu(payload):
    body = b"\x68" + struct.pack(">H", len(payload) + 6) + payload
    return b"\x46\xb9" + body + struct.pack(">H", sum(body) & 0xFFFF) + b"\x16"
status = bytearray(48)
status[0] = 0x50; status[1:5] = struct.pack(">I", 23_998_400); status[9:12] = b"\xfd\xf7\xbf"; status[15:17] = b"\xff\x04"
status[17] = 0x73; status[18] = ord("U"); status[20:22] = b"\xf7\x4c"; status[22] = 5; status[23:25] = b"\x8c\xa0"
status[35:37] = b"\x04\xa7"; status[37:40] = b"\x25\x06\x18"
BASE = {0x00: (4200, 13.1), 0x10: (5600, 15.3), 0x20: (8300, 22.7), 0x30: (11800, 31.9)}
def count(trim, rng): return int(BASE[rng][0] + BASE[rng][1] * trim)
class Chip:
    def __init__(self, **_k): self.out = b""; self.baud = []; self.pulses = 0
    baudrate = property(lambda s: s.baud[-1], lambda s, v: s.baud.append(v))
    def flushInput(self): pass
    def flush(self): pass
    def close(self): pass
    def inWaiting(self): return len(self.out)
    def read(self, n): data, self.out = self.out[:n], self.out[n:]; return data
    def reply(self, payload): log.append({"mcu": mcu(payload).hex()}); self.out += mcu(payload)
    def write(self, data):
        if data == b"\x7f":
            self.pulses += 1
            if self.pulses == 3: self.reply(bytes(status))
            return
        if len(data) == 1: return
        log.append({"host": data.hex(), "baud": self.baudrate}); p = data[5:-3]
        if p[0] == 0:
            pairs = [(p[2 + 2 * i], p[3 + 2 * i]) for i in range(p[1])]
            self.reply(bytes([0, p[1]]) + b"".join(struct.pack(">H", count(*x)) for x in pairs))
        elif p[0] in (1, 5): self.reply(bytes([p[0]]))
        elif p[0] == 3: self.reply(b"\x03\xf7\x4c\xc5\x01\x02\x03\x04")
        elif p[0] in (0x22, 2): self.reply(b"\x02T")
        elif p[0] in (7, 4): self.reply(bytes([p[0]]) + b"T")
log = []
P.serial.Serial = Chip
P.StcBaseProtocol.progress_bar_cb = lambda *a: None
image = bytes((i * 7 + (i >> 8)) & 255 for i in range(1300))
path = sys.argv[1] + ".bin"
open(path, "wb").write(image)
sys.argv = ["stcgal", "-P", "stc8d", "-p", "chip", "-t", "24000", "-o", "program_eeprom_split=61440", path]
out = path[:-4]
try: F.cli()
except SystemExit as e: assert not e.code, e.code
json.dump(log, open(out, "w"), indent=0)
import os; os.remove(path)
