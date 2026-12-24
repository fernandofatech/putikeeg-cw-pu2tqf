# Install on the trainer

> **The original firmware is lost.** The chip does not let anyone read its program, so no backup is possible, and no copy is published. Continue only if you accept that.

The easiest way is the [installer on the site](https://firmware.moretes.com/putikeeg-cw-pu2tqf/en/install/), which adds your callsign.

## Parts

- USB-to-serial adapter (CH340, CP2102, FT232 or similar)
- 1N5819 or BAT48 Schottky diode
- 100 Ω resistor
- No adapter? See how to [use an ESP32](esp32.md)
- Thin wires and a soldering iron, or test clips

## Wiring

> **Correction: wires in `P3.0` and `P3.1` alone are not enough.** On the `CW_MINI_V2.0D` board these two pads go through two places that come empty from the factory, one marked `100` and one for a diode. Without parts there, the pads do not reach the chip. Solder the 100 Ω resistor and the diode **in those places**, with the diode band toward the pads. Then connect the pads straight to the adapter, with no other parts in the line.

![Wiring diagram](../wiring.en.svg)

| Pad on the board | In the line | Adapter |
|---|---|---|
| `P3.0` | Diode, band toward the adapter | `TX` |
| `P3.1` | 100 Ω resistor | `RX` |
| `GND` | Plain wire | `GND` |
| `VCC` | Do not connect | |

![Wires on the board, photo of the original project](../fw_download.jpg)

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
