#pragma once

#include <Arduino.h>

// USB MIDI: the keys and knobs go out as notes and CCs, and notes coming in play the synth.

// The keyboard's lowest key is this MIDI note (C3), and the rest follow chromatically.
constexpr int MIDI_FIRST_NOTE = 48;

void sendMidiNote(int note, bool noteOn);

// ccNumber is 1-8. Only sends when the value has moved by more than a step or two, so knob noise
// doesn't flood the port.
void sendMidiCCIfChanged(uint8_t ccNumber, float normalized);

// Incoming notes on any channel play the synth; velocity is ignored for now. Call midiBegin() once
// and pollMidi() every loop.
void midiBegin();
void pollMidi();
