# Phase 1 — compact, everything inside the synth

Scope: battery + 2× USB-C + the existing headphone jack. Nothing else (no Cat6/box, DIN, 1/4", guitar buffer).
3.5 mm line in/out is optional and undecided. A guitar straight into line in will sound dull without the buffer.

## What it does
- **J1 USB-C, power/computer:** charges the LiPo, and USB audio + USB MIDI to a computer through P1 into the Teensy's micro-B.
- **J2 USB-C, host:** USB MIDI keyboards/controllers via the Teensy's USB host pads, 5 V out through polyfuse F1.
- **Battery:** LiPo → PowerBoost 1000C → 5 V to Teensy VIN. SW1 power switch. Cut the Teensy's VUSB–VIN pads.
- **Low battery:** PowerBoost LBO only (no fuel gauge).

## Wiring notes (see Sheet 1 in oscie-io.html for the rest)
- J2: remove the breakout's two 5.1k CC resistors and fit 56k from each CC to 5 V.
- P1: the J1 data and VBUS lines go into the Teensy micro-B. Check the back of Adafruit #4104 for solder pads.
  If it has them, solder J1's VBUS/D+/D−/GND straight to it (no ribbon). If not, cut a short right-angle micro-B data cable.
- LBO: never wire it straight to the Teensy (it is pulled up to Vbat, up to 4.2 V). Use a diode:
  ```
  Teensy pin 11 ──|<|── PowerBoost LBO      (1N4148, band toward LBO)
  ```
  ```cpp
  pinMode(11, INPUT_PULLUP);
  bool lowBattery = digitalRead(11) == LOW;   // ~3.2 V: plug in within minutes
  ```
  Latch the warning after about 1 s of LOW, because LBO can flicker under load near the threshold.
- Pin 14 (A0) is free again in phase 1 (no DIN MIDI), if a battery-voltage divider is ever wanted.

## Battery
- #2011 2000 mAh: ~8 h synth alone, ~5 h with a USB controller on J2 (estimates; measure with a USB-C meter).
- With the 1000C's 1 A charge rate, don't go below 1000 mAh. Otherwise pick the biggest flat pack that fits (#258 1200 mAh minimum).

## Shopping
Adafruit cart: keep #6050 ×2, PowerBoost 1000C #2465, LiPo #2011.
Drop: MAX17048 #5580, JST-PH jumper #4714, IDC helper #2104, power-only USB-C #4907.
Maybe: #4104 micro-B plug (only if it has solder pads). The #3560 ribbon isn't needed either way.

Also needed:
- OS102011MA1QN1 (SW1), RXEF050 (F1) and a 1N4148, all on the Digi-Key cart.
- 2× 56k resistors, from your kits.
- Sullins PBC05SBAN right-angle 5-pin header for the Teensy host pads, plus the SparkFun host cable if used.

Everything else can wait for a later phase.

## Firmware to-do
- USBHost_t36 MIDI on J2, alongside the existing USB device MIDI.
- LBO low-battery warning on pin 11.
