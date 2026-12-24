# CW Trainer by PU2TQF

[Português](README.pt-BR.md) · **[Site](https://firmware.moretes.com/putikeeg-cw-pu2tqf/en/)** · [Free course](https://firmware.moretes.com/putikeeg-cw-pu2tqf/en/course/) · [Install](https://firmware.moretes.com/putikeeg-cw-pu2tqf/en/install/) · [Wiki](https://firmware.moretes.com/putikeeg-cw-pu2tqf/en/wiki/)

![The trainer with the callsign on its screen](docs/social.png)

New firmware for the PuTiKeeg CW Trainer (board `CW_MINI_V2.0D`) that teaches Morse code from zero to your first
contact, in English and Portuguese. It runs [in the browser](https://firmware.moretes.com/putikeeg-cw-pu2tqf/en/trainer/) too, so you can try it before you open
anything.

<p><img src="docs/screens/en/home_continue.png" width="24%" alt="Home screen"> <img src="docs/screens/en/listen_grid.png" width="24%" alt="Listening exercise"> <img src="docs/screens/en/qso_01.png" width="24%" alt="Simulated contact"> <img src="docs/screens/en/game_world.png" width="24%" alt="Around the world game"></p>

> [!NOTE]
> **Project complete, version 1.0.0.** Written to a real trainer and tested on 2026-12-24: screen, sound, straight key
> and paddle.

> [!WARNING]
> **The original firmware cannot be recovered.** The chip does not let anyone read its program, so there is no backup.
> Continue only if you accept that.

## What it does

- **A real course.** 20 lessons, 44 characters. Meet the sound, recognize it, send it, then read words. Letters play
  at 20 WPM with long pauses, so you learn the sound and not the dots.
- **Life on the air.** 44 abbreviations, 20 Q codes, the phonetic alphabet, prefixes of 18 countries and courtesy
  words. Six simulated contacts: answer a CQ, call CQ, POTA, contest, DX pileup and a longer talk.
- **Games.** Three lives, 60 seconds, around the world and speed. XP, 10 ranks and 18 medals.
- **Your key.** Straight key or paddle, found with one dit and one dah. Iambic A and B.
- **Your callsign.** It opens the screen and enters the exercises and contacts.

## Install

The [web installer](https://firmware.moretes.com/putikeeg-cw-pu2tqf/en/install/) adds your callsign, name, city, radio and antenna and writes everything from Chrome
or Edge. You need a USB-to-serial adapter, and you solder a Schottky diode and a 100 Ω resistor in two empty places
of the board, because the USB-C port of the trainer only charges the battery. [Wiring and steps](docs/en/install.md).

No adapter? [A common ESP32 board does the job](docs/en/esp32.md). We wrote the first trainer that way.

## Customize

Fill in the form on the site, with nothing to compile, or edit
[`identity.c`](firmware/src/app/identity.c). Lessons and contacts live in
[`content.c`](firmware/src/app/content.c). [Guide](docs/en/customize.md).

## Build

```sh
./firmware/build.sh   # CMake and SDCC 4.6
./firmware/test.sh    # tests on the computer
./site/build.sh       # site, with Emscripten and Python markdown
```

[How the code is divided and what the tests check](docs/en/build.md). Found a problem or tested it on your trainer? Open an
[issue](https://github.com/fernandofatech/putikeeg-cw-pu2tqf/issues).

## Credits and license

This is a fork of [putikeeg_cw_trainer](https://github.com/Quard/putikeeg_cw_trainer) by Vadym Zakovinko, UT2UBM. The
reverse engineering of the board, the drivers for screen, sound, buttons and EEPROM, the keyer and the player come from
that project. The course, screens, games, contacts, simulator, installer and site are new.

Code: [BSD-3-Clause](LICENSE). Hardware files: [CERN-OHL-P-2.0](hardware/LICENSE). Font and installer protocol:
[third-party notices](THIRD_PARTY_NOTICES.md). Independent project, not affiliated with PuTiKeeg.
