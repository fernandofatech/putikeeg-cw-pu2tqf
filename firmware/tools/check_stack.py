#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Fernando Azevedo PU2TQF
# SPDX-License-Identifier: BSD-3-Clause
"""Worst-case stack of the image: the deepest call chain of main() plus both nested interrupts.

Usage: check_stack.py <asm-dir> <file.mem> [reserve]. Reads the SDCC .asm files. Exits 1 when less than
`reserve` bytes stay free. Library helpers without a source count as LIBRARY bytes.
"""
import pathlib, re, sys
LIBRARY = 10
root, mem = pathlib.Path(sys.argv[1]), pathlib.Path(sys.argv[2]).read_text()
reserve = int(sys.argv[3]) if len(sys.argv) > 3 else 16
size = int(re.search(r"with (\d+) bytes available", mem).group(1))
code, statics = {}, {}
for path in sorted(root.rglob("*.asm")):
    if "CompilerId" in str(path): continue  # the compiler check of CMake has a main() too
    name, area = None, ""
    for line in path.read_text(errors="replace").splitlines():
        if m := re.match(r"\s*\.area\s+(\w+)", line): area = m.group(1)
        if area not in ("CSEG", "HOME"): continue
        if m := re.match(r"(_\w+):", line):
            name = (path.name, m.group(1)); code[name] = []
            continue
        if name and (m := re.match(r"\s+(push|pop|lcall|acall|ljmp|sjmp|ajmp|mov)\s+(\S.*)", line)):
            code[name].append((m.group(1), m.group(2).split(";")[0].strip()))
def find(module, label):
    if (module, label) in code: return (module, label)
    return next((k for k in code if k[1] == label), None)
memo = {}
def depth(key, chain=()):
    """Bytes below the return address of this function."""
    if key in memo: return memo[key]
    if key in chain: raise SystemExit(f"recursion: {' > '.join(k[1] for k in chain + (key,))}")
    pushed, worst, path = 0, 0, []
    for op, arg in code[key]:
        if op == "push": pushed += 1; worst = max(worst, pushed) if pushed > worst else worst; 
        elif op == "pop": pushed = max(0, pushed - 1)
        elif op in ("lcall", "acall") or (op.endswith("jmp") and arg.startswith("_")):
            tail = 0 if op.endswith("jmp") else 2
            target = find(key[0], arg)
            below, sub = depth(target, chain + (key,)) if target else (LIBRARY, [arg])
            if pushed + tail + below > worst: worst, path = pushed + tail + below, sub
    memo[key] = (worst, [key[1]] + path)
    return memo[key]
main, path = depth(find("main.c", "_main"))
tick, _ = depth(find("tick_timer3.c", "_tick_isr")); tone, _ = depth(find("sidetone.c", "_sidetone_timer0_isr"))
total = main + 2 + tick + 2 + tone + 2
print(f"check_stack: main {main}, tick interrupt {tick + 2}, tone interrupt {tone + 2}: {total} of {size} bytes, {size - total} free")
print("check_stack: deepest chain " + " > ".join(path))
sys.exit(0 if size - total >= reserve else 1)
