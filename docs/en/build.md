# Build and contribute

## Tools

CMake 3.20 or newer, SDCC 4.6 and a C compiler. For the site also Python, Node and Emscripten.

```sh
./firmware/build.sh        # makes firmware/build/putikeeg_cw_trainer.ihx
./firmware/test.sh         # tests on the computer
pip install markdown
./site/build.sh            # makes the site in site/_dist
python3 -m http.server -d site/_dist
```

## How the code is divided

| Folder | Content |
|---|---|
| `firmware/src/app/` | Screens, course, exercises, games and progress (this project) |
| `firmware/src/{lcd,gfx,cw,sidetone,buttons,eeprom,...}` | Drivers and keyer, from the project of UT2UBM |
| `firmware/Tests/` | Tests, with models of the pins and the EEPROM |
| `site/sim/` | The firmware compiled to WebAssembly |
| `site/assets/stc.js` | STC8H download for Web Serial |
| `references/`, `hardware/` | Research and board schematic, from the original project |

## Limits of the chip

STC8H3K64S2: 60 KB of program, 3 KB of external RAM and 256 bytes of internal RAM. `build.sh` fails above the limit. `firmware/tools/check_stack.py` computes the worst possible stack.

## What the tests guarantee

- Each lesson uses only characters that were taught, and each text fits the screen in both languages.
- A power loss while the progress is saved does not lose what was there before.
- The whole firmware runs end to end, with measured sound timing.
- The browser installer sends the same bytes as `stcgal`.

Version 1.0.0 was confirmed on a real trainer on 2026-12-24: screen, sound, straight key and paddle. Battery life is not measured yet. If you test yours, please report the result in an [issue](https://github.com/fernandofatech/putikeeg-cw-pu2tqf/issues).
