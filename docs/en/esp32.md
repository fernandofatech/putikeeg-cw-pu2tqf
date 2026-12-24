# Install with an ESP32

No USB-to-serial adapter? A common ESP32 board does the job, because it already has a USB converter. The program in it is not erased.

> **It worked.** On 2026-12-24 we wrote the first trainer this way, with a CP2102 ESP32 board on a Mac. The download took 19 seconds.

![The five steps of the download](../wiring-steps.en.svg)

## Why not the USB-C port of the trainer?

The case says `DC 5V`, and that is all it is. The data contacts of the USB-C port go nowhere, and the board has no USB converter. The way to the chip is the pads next to the battery connector.

## Wiring

![Wiring between the trainer and the ESP32](../wiring-esp32.en.svg)

First [solder the resistor and the diode](install.md) in the places `100 Ω` and `D1`. Then connect three wires:

| Trainer | ESP32 |
|---|---|
| `GND` | `GND` |
| `P3.0` | `RX` |
| `P3.1` | `TX` |
| `VCC` | Do not connect |

`RX` and `TX` look swapped, and they are right. The names are from the point of view of the ESP32 chip, and here we use only the USB converter, at the other end of those lines.

## Write the firmware

1. In the [installer](https://firmware.moretes.com/putikeeg-cw-pu2tqf/en/install/), fill in your data and press **Download the file with my data**.
2. Get [`esp32_flash.py`](https://github.com/fernandofatech/putikeeg-cw-pu2tqf/blob/develop/firmware/tools/esp32_flash.py) and install `stcgal`:

        pip install stcgal

3. Connect the battery, keep the trainer off and connect the ESP32 to the computer.
4. Test the wiring. This command only identifies the chip and writes nothing:

        python3 esp32_flash.py /dev/cu.usbserial-0001

5. If you see `STC8H3K64S2`, write the firmware. **This erases the original firmware forever:**

        python3 esp32_flash.py /dev/cu.usbserial-0001 file.ihx

With both commands, switch the trainer off, count to 8 and switch it on. If the old screen comes back, repeat. It can take several attempts. When the screen turns white or stays still, touch nothing until the program ends.

On Linux the port looks like `/dev/ttyUSB0`; on Windows, `COM3`.

## Without the diode

We had no diode and no resistor for our trainer, so we made two solder bridges, one in each place. It worked because `esp32_flash.py` pulls the line low in the pauses and lets the chip power off. With other programs the bridge probably does not work, and the diode is still the right way.

With the bridge, the screen glows a little when the trainer is off and the ESP32 is on. That ends when you disconnect the ESP32.

## Which ESP32 works

- A board with a `CP2102` or `CH340` converter, a separate chip near the USB port. We tested only the `CP2102`.
- Not a board with USB straight to the processor, such as many ESP32-S3 and C3 boards.
- `esp32_flash.py` keeps the ESP32 stopped. With any other program, join its `EN` pin to its `GND`.

## Take care

- Solder and connect the wires with the battery out.
- Leave the USB-C port of the trainer without a cable.
- Use a USB data cable. Many cables only charge.
- Without solder the pins are loose in the pads. Hold them firmly.
- At the end, switch the trainer off, disconnect the battery and remove the wires.
