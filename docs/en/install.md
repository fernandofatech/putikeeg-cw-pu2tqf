# Install on the trainer

> **The original firmware is lost.** The chip does not let anyone read its program, so no backup is possible, and no copy is published. Continue only if you accept that.

The easiest way is the [installer on the site](https://firmware.moretes.com/putikeeg-cw-pu2tqf/en/install/), which adds your callsign.

## Parts

- 3.3 V USB-to-serial adapter (CH340, CP2102, FT232 or similar)
- 1N5819 or BAT48 Schottky diode
- 100 Ω resistor
- Soldering iron and three wires
- No adapter? See how to [use an ESP32](esp32.md)

## Wiring

![Wiring diagram](../wiring.en.svg)

1. Disconnect the battery.
2. Find the two empty places next to the pads `VCC`, `GND`, `P3.0` and `P3.1`. One has the mark `100 Ω`, the other `D1`.
3. Solder the resistor in `100 Ω` and the diode in `D1`, with the band toward the pads.
4. Connect the three wires.

| Pad on the board | Adapter |
|---|---|
| `P3.0` | `TX` |
| `P3.1` | `RX` |
| `GND` | `GND` |
| `VCC` | Do not connect |

**Do not skip the two parts.** These places come empty from the factory, and without parts there the pads `P3.0` and `P3.1` do not reach the chip. The diode also stops the adapter from feeding the chip while the trainer is off.

This photo of the original project shows the parts in place. Its author soldered the wires to the parts and did not use the pads.

![Resistor and diode soldered on the board, photo of the original project](../fw_download.jpg)

## From the browser

1. Use Chrome or Edge on a computer.
2. Keep the trainer off and the adapter in the USB port.
3. Fill in your data, tick the warning and press **Install**.
4. Choose the port of the adapter.
5. Switch the trainer on when the page asks.
6. Wait for "Done!" and switch the trainer off and on.

## From the command line

```sh
pip install stcgal
./firmware/flash.sh /dev/ttyUSB0
```

On macOS the port looks like `/dev/cu.usbserial-110`; on Windows, `COM3`. Switch the trainer on when `stcgal` says that it is waiting.

If the download stops halfway, repeat it. The boot loader is in an area of the chip that cannot be erased.
