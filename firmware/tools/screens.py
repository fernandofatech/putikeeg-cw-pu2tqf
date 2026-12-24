#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Fernando Azevedo PU2TQF
# SPDX-License-Identifier: BSD-3-Clause
"""Turns the PBM screens of test_app_flow into PNG files. Usage: screens.py <pbm-dir> <png-dir> [scale]"""
import pathlib, struct, sys, zlib
src, dst = pathlib.Path(sys.argv[1]), pathlib.Path(sys.argv[2]); k = int(sys.argv[3]) if len(sys.argv) > 3 else 4
dst.mkdir(parents=True, exist_ok=True)
INK, PAPER = bytes((16, 28, 48)), bytes((190, 215, 235))
def chunk(tag, data): return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", zlib.crc32(tag + data))
for pbm in sorted(src.glob("*.pbm")):
    rows = pbm.read_text().split("\n")[2:66]
    raw = b"".join((b"\0" + b"".join((INK if c == "1" else PAPER) * k for c in row)) * k for row in rows)
    (dst / (pbm.stem + ".png")).write_bytes(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", 128*k, 64*k, 8, 2, 0, 0, 0)) + chunk(b"IDAT", zlib.compress(raw, 9)) + chunk(b"IEND", b""))
