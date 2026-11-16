# synth-101 emulator

The synth as a Mac app: the firmware in `src/`, unchanged, running against a stand-in for the Teensy, with a panel to play it from.

```sh
make -C tools/emulator run
```

It needs SDL2 (`brew install sdl2`), plus the libraries a `pio run` has already fetched. Make rebuilds whatever changed in `src/`, so after editing the firmware, quit the emulator and `make run` again.

## Playing it

- **Keys:** `A W S E D F T G Y H U J K O L` on the computer keyboard play the fifteen keys, C3 to D4, at full velocity as the real keys do. You can also click them, and drag across them for a glissando.
- **Knobs:** drag the pots up and down, or scroll over them. Click or drag the sliders. Hold Shift for fine moves. The knobs stay where you leave them between runs.
- **Encoder:** scroll over it or over the screen, or use ← →. Click it, or hold Return, to press it.
- **MIDI:** it listens to every MIDI source on the Mac. Your Teensy's keys play it, and with `M` on (the default), the Teensy's knobs move the matching knobs on screen. It also shows up as a source named `synth-101 emulator`, sending what the real synth would send.
- **Serial:** the terminal it runs in is the USB serial port, so `params`, `cpu`, `ls`, `save` and the rest work as on the hardware.
- **Patches:** the SD card is the folder `~/.synth-101-emulator/sd`. Copy patches between it and the real card's `patches/` folder in either direction.

## Options

```
--sd FOLDER         use another folder as the SD card
--record FILE.wav   record everything played
--hold KEYS         hold these keys from the start, e.g. --hold ADG
--screenshot FILE   save the panel as a BMP after 3 seconds, then quit
```

`--hold`, `--record` and `--screenshot` together check a change without anyone at the keyboard. For example, `--hold ADG --record chord.wav --screenshot panel.bmp` plays a chord for three seconds, records it, and captures the screen.

## What's real and what isn't

Real, compiled from the same source as the firmware build:
- the firmware;
- the Teensy Audio Library objects and the core's `AudioStream` (block scheduling, update order, `AudioMemory` and its limit);
- the hexefx plate reverb;
- Adafruit GFX, which draws the screen.

Stand-ins, in `core/`:
- **The Teensy's DSP instructions:** `core/dspinst.h` reproduces each one bit for bit.
- **The audio interrupt:** a lock that the audio thread holds while the graph updates, so `AudioNoInterrupts()` behaves as on the Teensy.
- **The SGTL5000:** its headphone and DAC volume steps become gains on the output.
- **Hardware drivers:** the OLED and encoder drivers, `SD`, `Wire`, `Serial` and `usbMIDI`.

Differences from the hardware:
- **Output level:** the output is the codec's digital level. The analog stage after the codec, and whatever it plugs into, aren't modeled. The meter's CLIP light shows when the mix goes over the DAC's full scale.
- **CPU figures:** `cpu` and the Stats page measure the Mac, not the Teensy.
- **Encoder direction:** it hasn't been checked against the hardware. If turning feels backwards, flip the sign in `host::turnEncoder`.
- **PSRAM:** `EXTMEM` is ordinary memory.
- **Line in:** there is no line in.
