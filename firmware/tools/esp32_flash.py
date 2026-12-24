#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Fernando Azevedo PU2TQF
# SPDX-License-Identifier: BSD-3-Clause
"""Runs stcgal through the USB converter of an ESP32 board. Needs: pip install stcgal

    esp32_flash.py PORT              identify the chip, write nothing
    esp32_flash.py PORT FILE.ihx     erase the chip and write FILE.ihx

Two differences to plain stcgal:
- DTR off and RTS on hold the ESP32 in reset, so its own program stays quiet on the shared lines.
- Between two groups of sync bytes the line to P3.0 goes low. Without the diode D1 a line that stays high feeds the
  chip through its input protection, the chip never powers off, and it never enters its boot loader.
"""

import sys
import time

import serial
import stcgal.frontend
import stcgal.protocols

STATUS_START = b"\x46\xb9\x68"
PLAIN_SERIAL = serial.Serial
PLAIN_PULSE = stcgal.protocols.StcBaseProtocol.pulse


class Esp32Serial(PLAIN_SERIAL):
    """A serial port that holds the ESP32 in reset and can give back bytes that were read too early."""

    def __init__(self, port=None, **options):
        self.pushed = bytearray()
        super().__init__(None, **options)
        self.dtr = False
        self.rts = True
        self.port = port
        self.open()
        self.drain()

    def drain(self):
        """Wait for silence. The macOS driver repeats old bytes after an open; a short reset pulse ends that."""
        old_timeout, self.timeout = self.timeout, 0.1
        start = quiet = time.time()
        flips = 0
        while time.time() - quiet < 0.6:
            if self.read(65536):
                quiet = time.time()
            if time.time() - start > 2 * (flips + 1):
                flips += 1
                if flips > 5:
                    raise serial.SerialException("the port does not go quiet")
                self.rts = False
                time.sleep(0.02)
                self.rts = True
        self.timeout = old_timeout

    def read(self, size=1):
        early = bytes(self.pushed[:size])
        del self.pushed[:size]
        return early if len(early) == size else early + super().read(size - len(early))


def wait_for_status(port):
    """Repeat: line low for 0.8 s, then sync bytes, until the chip sends its status packet."""
    received = bytearray()
    old_timeout, port.timeout = port.timeout, 0

    def take():
        data = port.read(512)
        received.extend(data)
        return bool(data)

    while True:
        port.break_condition = True
        end = time.time() + 0.8
        is_awake = False
        while time.time() < end and not is_awake:
            time.sleep(0.004)
            is_awake = take()
        port.break_condition = False
        time.sleep(0.004)
        end = time.time() + (1.5 if is_awake else 0.6)
        while time.time() < end:
            port.write(b"\x7f")
            port.flush()
            time.sleep(0.012)
            if not take():
                continue
            stop = time.time() + 0.35
            while time.time() < stop:
                time.sleep(0.01)
                if take():
                    stop = time.time() + 0.2
            found = received.find(STATUS_START)
            if found >= 0:
                port.pushed[:] = received[found:]
                port.timeout = old_timeout
                return
        del received[:-64]


def pulse(self, character=b"\x7f", timeout=0):
    # With a timeout stcgal is in the clock trim, where the chip needs a steady pulse train.
    if timeout > 0:
        PLAIN_PULSE(self, character, timeout)
    else:
        wait_for_status(self.ser)


def main():
    if len(sys.argv) not in (2, 3) or sys.argv[1].startswith("-"):
        print(__doc__)
        return 2
    serial.Serial = Esp32Serial
    stcgal.protocols.StcBaseProtocol.pulse = pulse
    arguments = ["-P", "stc8d", "-p", sys.argv[1], "-b", "57600"]
    if len(sys.argv) == 3:
        arguments += ["-t", "24000", "-o", "program_eeprom_split=61440", sys.argv[2]]
    sys.argv = ["stcgal", *arguments]
    print("Switch the trainer off for 8 seconds, then on. Repeat until its old screen does not come back.")
    return stcgal.frontend.cli()


if __name__ == "__main__":
    sys.exit(main())
