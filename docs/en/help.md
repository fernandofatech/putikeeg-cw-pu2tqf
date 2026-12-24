# Help

## Installation

**The page waits and nothing happens.** The chip accepts a download only right after a complete power-up. Switch the trainer off, wait five seconds and switch it on. If it still waits, check that `P3.0` goes to `TX` and `P3.1` to `RX`, and that the resistor and the diode are soldered in the places `100 Ω` and `D1`. Without them the pads do not reach the chip. The band of the diode goes toward the pads.

**The screen glows while the trainer is off.** The adapter feeds the chip through the data line, because there is no diode. Disconnect the adapter and it goes dark.

**There is no Install button.** Use Chrome or Edge on a computer. Safari, Firefox and phones have no access to the serial port.

**The port is not in the list.** Install the driver of the adapter and close other programs that use the port.

**It stopped halfway.** Switch off and start again. The boot loader area cannot be erased.

**Can I go back to the original?** No. See [Install](install.md).

## Use

**There is no sound.** Turn the volume wheel the other way. With the case open and upside down it is easy to turn it down by mistake. Headphones in the `PH` jack also switch the speaker off.

**The paddle repeats while I hold it.** That is how it works: one side repeats dits, the other repeats dahs. Release during the last element you want. If it is too fast, lower the sending speed.

**It thinks my key is another type.** Settings, Detect key. Make a very short dit and a very long dah.

**Dit and dah are swapped.** Repeat the detection and start with the side you want for the dit.

**Dark screen.** Switch on while you hold button 1.

**It says "Not saved".** Charge the battery. At low voltage the trainer does not write, to protect what it already saved.

**It is too fast.** Lower the *overall speed*, not the character speed. [Here is why](course.md).

**How do I reset everything?** Settings, Reset progress. The callsign and the key stay.
