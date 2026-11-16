---
name: host-sim
description: Run Teensy Audio Library code on the Mac to answer DSP questions with real numbers — does a stage clip, how loud is it, is a filter stable, what does a gain change do. Use before reasoning about or changing gain staging, filters, mixers or other audio-object behaviour in synth-101, instead of porting library code to Python or estimating by hand.
---

# Host simulation of the audio library

`tools/host-sim/` compiles the Teensy Audio Library's own source files, unchanged, for the Mac, so a test runs the library's exact fixed-point code that the Teensy runs. Its answers are bit-exact except for the stand-ins below. A hand port (Python, float math) can drift from the real code; this can't.

## Running a test

```sh
tools/host-sim/run.sh tools/host-sim/tests/resonance_clipping.cpp [extra library sources...]
```

`run.sh` copies the needed sources from `~/.platformio/packages/framework-arduinoteensy/libraries/Audio` (or `$PLATFORMIO_CORE_DIR`) into `.pio/host-sim/<test>/`, builds and runs. It always compiles the oscillators, mixer, DC, pink noise and state-variable filter. Name any other library files as extra arguments, e.g. `effect_envelope.cpp effect_multiply.cpp filter_biquad.cpp`.

Read the existing tests in `tools/host-sim/tests/` first; `resonance_clipping.cpp` is the pattern to copy.

## Writing a test

- Set the objects up the way `synthBegin()` and `synthUpdate()` in `src/synth.cpp` do, with the values those functions work out from the patch. Ask the user for their `params` serial output instead of guessing a patch. Put the patch's values as named constants at the top of the test.
- No `AudioConnection` exists. Each block, call `update()` on every object in the graph's order (declaration order in `synth.cpp`). After each `update()`, `wire(src, out, dst, in)` its output to the inputs that use it. At the end of the block, `clearOut({...})` every object. All of these come from `harness.h`.
- Measure with `Stat` (`harness.h`): it reports the peak and the share of samples at the int16 rails, which is where the library clips. Read a block from `object.out[n]` after its `update()` and before `clearOut`. Skip the first few blocks while filters settle.
- Run long enough to cover what moves, e.g. a whole LFO cycle.
- Compare variants in one run (before and after a change, several notes, a chord) so the answer is a table, not one number.
- Start the file with a comment saying what question it answers and what it found, with the date, so the test keeps its result.

## When it won't build

- **`undeclared identifier` for a DSP helper** (e.g. `signed_multiply_32x16t`): the library's `utility/dspinst.h` wraps ARM instructions in asm. Add a portable version to `tools/host-sim/stub/utility/dspinst.h`. First look up the instruction the real one uses (`grep -A6 'helper_name(' .../Audio/utility/dspinst.h`) and match its semantics exactly: rounding, saturation, which half-word. A wrong helper makes every result wrong.
- **A missing core function or macro** (e.g. `random`, `__disable_irq`): add it to `stub/Arduino.h` or `stub/AudioStream.h`.
- **Undefined table symbols** (`AudioWaveformSine`, `step_table`): pass the `data_*.c` file that defines them. `run.sh` compiles `.c` files as C, because in C++ their `const` tables wouldn't link.

## The whole synth

For a question about the whole instrument (a patch's level through the reverb and delay, what the screen shows, how a control behaves), use the emulator in `tools/emulator/` instead. It runs the real firmware. `--hold`, `--record` and `--screenshot` let it play, record and capture the panel without anyone at the keyboard; see its README.

## Limits

- No envelopes or effects run unless the test compiles them. Leaving one out is fine when it can't change the answer, but say so in the test's comment.
- `run.sh` only finds files in the Teensy Audio library. hexefx effects (the plate reverb) live in `.pio/libdeps/teensy41/hexefx_audiolib_i16` and would need `run.sh` extended.
- The sample rate is the core's `AUDIO_SAMPLE_RATE_EXACT` (44100 on Teensy 4).
- It answers questions about numbers. Whether something sounds right is the user's call: they flash and listen.
