#pragma once

#include <Arduino.h>

// USB MIDI out: a note for each key and a CC for each knob.

// keyIndex is the key's position on the keyboard, from MIDI note 48 up.
void sendMidiNote(int keyIndex, bool noteOn);

// ccNumber is 1-8. Only sends when the value has moved by more than a step or two, so knob noise
// doesn't flood the port.
void sendMidiCCIfChanged(uint8_t ccNumber, float normalized);
