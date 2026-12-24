#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Fernando Azevedo PU2TQF
# SPDX-License-Identifier: BSD-3-Clause
"""Updates docs/screens and docs/wiring.*.svg. Usage: make_docs_art.py <pbm-dir-pt> <pbm-dir-en>

The PBM screens come from test_app_flow. Only the screens that a page uses are kept.
"""
import pathlib, re, shutil, subprocess, sys, tempfile
ROOT = pathlib.Path(__file__).resolve().parent.parent
texts = [p.read_text() for pattern in ("docs/pt/*.md", "docs/en/*.md", "README*.md", "site/pages/*.html") for p in ROOT.glob(pattern)]
used = {n for t in texts for n in re.findall(r"(?:screens/(?:pt|en)|\{\{shots\}\})/(\w+)\.png", t)}
for key, source in zip(("pt", "en"), sys.argv[1:3]):
    target = ROOT / "docs/screens" / key
    shutil.rmtree(target, ignore_errors=True)
    with tempfile.TemporaryDirectory() as work:
        for name in used: shutil.copy(pathlib.Path(source) / f"{name}.pbm", work)
        subprocess.run([sys.executable, ROOT / "firmware/tools/screens.py", work, target, "4"], check=True)
    i = ("pt", "en").index(key) + 1
    (ROOT / f"docs/wiring.{key}.svg").write_text(re.sub(r"\[\[(.*?)\|\|(.*?)\]\]", lambda m: m[i], (ROOT / "site/pages/wiring.svg").read_text()))
print(len(used), "screens")
