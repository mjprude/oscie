// What the emulator's panel sees of the emulated Teensy: the hardware the firmware reads (keys,
// knobs, encoder) and writes (OLED, encoder LED, audio, MIDI). Plain C++, so the panel can use it
// without the Arduino headers.
#pragma once

#include <stdint.h>

#include <atomic>
#include <string>

namespace host
{
constexpr int SCREEN_WIDTH = 128;
constexpr int SCREEN_HEIGHT = 64;
constexpr int NUM_KEYS = 15;
constexpr int NUM_CONTROLS = 8; // S1-S4, then P1-P4
constexpr int SAMPLE_RATE = 44100;

// Inputs.
void setKeyDown(int key, bool down);
void setControl(int control, float value); // 0-1, as far as the knob's travel goes
float control(int control);
void turnEncoder(int detents);
void setEncoderPressed(bool pressed);

// Outputs.
uint32_t encoderLed(); // 0xRRGGBB
// The OLED's pixels, row by row, 1 lit; false until the firmware first draws.
bool screen(uint8_t pixels[SCREEN_WIDTH * SCREEN_HEIGHT], bool &dimmed);
int keyNote(int key);
// The Teensy pins each key and knob is wired to (pins.h), for drawing the wiring.
int keyPin(int key);
int controlPin(int control);
std::string controlLabel(int control); // the param a knob drives, from the firmware's layout

// Runs the audio graph for this many stereo frames, interleaved, -1 to 1.
void renderAudio(float *out, int frames);
// Output peak since the last call, before the -1 to 1 limit, and whether it went over.
float takeOutputPeak();

// MIDI arriving from outside (any connected source), whole messages.
void midiIn(const uint8_t *message, int length);
// Where the firmware's usbMIDI sends go.
void setMidiOut(void (*send)(const uint8_t *message, int length));
// Whether CCs 1-8 arriving from outside move the matching knob, as the synth itself sends them.
extern std::atomic<bool> followMidiControls;

// The folder that stands in for the SD card. Set before runFirmware().
void setSdRoot(const std::string &path);
// setup(), then loop() until running goes false.
void runFirmware(const std::atomic<bool> &running);
} // namespace host
