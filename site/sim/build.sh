#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 Fernando Azevedo PU2TQF
# SPDX-License-Identifier: BSD-3-Clause

# Compile the complete firmware to WebAssembly for the site. Usage: build.sh <output-dir>. Needs emcc.
set -euo pipefail
sim_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
fw="${sim_dir}/../../firmware"
out="$1"
mkdir -p "${out}/gen"
version="$(head -n 1 "${fw}/VERSION")"
printf '#define FIRMWARE_VERSION "%s"\n' "${version}" > "${out}/gen/version.h"
f="${fw}/Tests/fakes"
emcc -O2 -std=gnu11 --no-entry \
  -I"${f}" -I"${fw}/inc" -I"${fw}/src/app" -I"${fw}/src/gfx" -I"${fw}/src/settings" -I"${out}/gen" \
  -DMCU_CLOCK_HZ=24000000UL -DFLASH_CODE_SIZE=61440UL \
  "${sim_dir}/sim.c" "${fw}"/src/app/*.c "${fw}/src/cw/"{keyer,player,morse,timing}.c "${fw}/src/sidetone/sidetone.c" \
  "${fw}/src/util/"{rng,crc8}.c "${fw}/src/settings/settings.c" "${fw}/src/buttons/buttons.c" "${fw}/src/eeprom/eeprom.c" \
  "${fw}/src/gfx/"{font_u8g2,fonts,gfx}.c "${fw}/src/lcd/lcd_fb.c" \
  "${f}/"{fake_paddle_pins,fake_lcd_contrast,fake_backlight,fake_tick,fake_tick_elapsed,fake_delay,fake_lcd_pins,fake_button_pins,fake_iap,fake_sidetone_pwm}.c \
  -sALLOW_MEMORY_GROWTH=0 -sMODULARIZE=1 -sEXPORT_NAME=createTrainer -sENVIRONMENT=web,node \
  -sEXPORTED_RUNTIME_METHODS=HEAPU8,HEAPU32 -o "${out}/trainer.js"
rm -r "${out}/gen"
