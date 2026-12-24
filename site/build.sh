#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 Fernando Azevedo PU2TQF
# SPDX-License-Identifier: BSD-3-Clause
# Builds the site into site/_dist. Needs firmware/build (firmware/build.sh), Emscripten and Python with markdown.
set -euo pipefail
cd "$(dirname "$0")/.."
firmware=firmware/build/putikeeg_cw_trainer.ihx
[ -f "$firmware" ] || ./firmware/build.sh
./site/sim/build.sh site/assets/sim
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
command cc -std=gnu11 -I firmware/Tests/fakes -I firmware/inc -o "$work/export" site/course_export.c firmware/src/app/content.c firmware/src/cw/morse.c
"$work/export" > "$work/course.json"
"${PYTHON:-python3}" site/build.py site/_dist "$work/course.json" "$firmware"
