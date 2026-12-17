#pragma once

#include <Arduino.h>

// USB MIDI: the keys, the loop and the knobs go out as notes and CCs, and notes coming in play
// the synth.

// velocity is 1-127; a note off ignores it.
void sendMidiNote(int note, bool noteOn, uint8_t velocity);

// ccNumber is 1-8. Only sends when the value has moved by more than a step or two, so knob noise
// doesn't flood the port.
void sendMidiCCIfChanged(uint8_t ccNumber, float normalized);

// Incoming notes on any channel play the synth, at their velocity, and MIDI clock and transport
// go to the looper. Call midiBegin() once and pollMidi() every loop.
void midiBegin();
void pollMidi();

// Prints every message received over USB MIDI to serial, for checking what's arriving, except
// clock pulses.
void setMidiLogging(bool on);
bool midiLogging();
