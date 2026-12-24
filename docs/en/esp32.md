# Install with an ESP32

No USB-to-serial adapter? A common ESP32 board can do the job, because it already has a USB converter.

> **Not confirmed yet.** This wiring comes from the schematic and the real boards, but the first download with an ESP32 is still to be done. The [plain adapter](install.md) is the way of the original project.

## Why not the USB-C port of the trainer?

The case says `DC 5V`, and that is all it is. In the schematic the data contacts of the USB-C port go nowhere, and the board has no USB converter. The way to the chip is the four pads `VCC`, `GND`, `P3.0` and `P3.1`, next to the battery connector.

## Step by step

![The five steps of the download](../wiring-steps.en.svg)

## Wiring

> **Correction: wires in `P3.0` and `P3.1` alone are not enough.** On the `CW_MINI_V2.0D` board these two pads go through two places that come empty from the factory, one marked `100` and one for a diode. Without parts there, the pads do not reach the chip. Solder the 100 Ω resistor and the diode **in those places**, with the diode band toward the pads. Then connect the pads straight to the adapter, with no other parts in the line.

![Wiring between the trainer and the ESP32](../wiring-esp32.en.svg)

| Trainer | In the line | ESP32 |
|---|---|---|
| `GND` | Plain wire | `GND` |
| `P3.0` | 1N5819 or BAT48 diode, band toward the ESP32 | `RX` |
| `P3.1` | 100 Ω resistor | `TX` |
| `VCC` | Do not connect | |

`RX` and `TX` look swapped, and they are right. The names are from the point of view of the ESP32 chip, and here we use only the USB converter, at the other end of those lines.

## Which ESP32 works

- A board with a `CP2102` or `CH340` converter, a square or long chip near the USB port.
- Not a board with USB straight to the processor, such as many ESP32-S3 and C3 boards.
- The program in the ESP32 is not erased. It only has to stay stopped during the download: hold the `EN` button or join the `EN` pin to `GND`.

## Take care

- Connect the wires with the battery out. Connect the battery last, with the trainer switched off.
- Leave the USB-C port of the trainer without a cable.
- Use a micro-USB data cable. Many cables only charge.
- The pins are loose in the pads without solder. Hold them firmly, because a bad contact stops the download.
- The original firmware is lost forever. Read [Install on the trainer](install.md) first.

With everything connected, open the [installer](https://firmware.moretes.com/putikeeg-cw-pu2tqf/en/install/), choose the port of the ESP32 and switch the trainer on when the page asks.
