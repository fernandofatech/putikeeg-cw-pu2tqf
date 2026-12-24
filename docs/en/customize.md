# Customize

## Without compiling

The [installer on the site](https://fernandofatech.github.io/putikeeg-cw-pu2tqf/en/install/) changes this data before the download:

| Field | Length | Where it appears |
|---|---|---|
| Callsign | 10 | Start screen, menu, exercises and QSOs |
| Name | 8 | QSOs |
| State | 4 | POTA and phrases |
| QTH | 16 | QSOs |
| CQ zone | 2 | Contest |
| Radio and antenna | 8 and 10 | Longer talk |
| Language | | First start |

Letters without accents, digits and `/ . , ? -`. The button **Download the file with my data** makes an `.ihx` file for `stcgal`.

## In the code

Edit `firmware/src/app/identity.c` and build. It is a short file with one field per line.

Other easy changes:

- **Lessons, abbreviations and QSOs**: `firmware/src/app/content.c`. The marks `$ # % & @ ^ ~ !` become your callsign, the DX station, name, state, QTH, zone, radio and antenna.
- **Screen texts**: `firmware/src/app/text_table.h`, English and Portuguese side by side.
- **Icons**: `firmware/tools/make_icons.py`.

The course on the site reads the same files. The tests tell you when a text does not fit the screen or when a lesson uses a letter that it did not teach yet.

## Another language

The font has the Latin alphabet, with Portuguese accents drawn on top. For a third language, add a column in `text_table.h` and in `content.c`. Less than 3 KB are free on the chip, so you may have to replace a language instead of adding one.
