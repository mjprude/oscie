#include "midi.h"

constexpr int MIDI_CHANNEL = 1;
constexpr int MIDI_VELOCITY = 100;
constexpr int MIDI_FIRST_NOTE = 48;
constexpr int NUM_MIDI_CCS = 8;

struct MidiCCState
{
  bool initialized;
  uint8_t lastValue;
};

MidiCCState ccState[NUM_MIDI_CCS] = {};

uint8_t scaleToMidiCC(float normalized)
{
  return static_cast<uint8_t>(constrain(normalized * 127.0f + 0.5f, 0.0f, 127.0f));
}

void sendMidiNote(int keyIndex, bool noteOn)
{
  if (keyIndex < 0)
  {
    return;
  }

  const int note = MIDI_FIRST_NOTE + keyIndex;
  if (noteOn)
  {
    usbMIDI.sendNoteOn(note, MIDI_VELOCITY, MIDI_CHANNEL);
  }
  else
  {
    usbMIDI.sendNoteOff(note, 0, MIDI_CHANNEL);
  }
  usbMIDI.send_now();
}

void sendMidiCCIfChanged(uint8_t ccNumber, float normalized)
{
  if (ccNumber == 0 || ccNumber > NUM_MIDI_CCS)
  {
    return;
  }

  const uint8_t mappedValue = scaleToMidiCC(normalized);
  MidiCCState &state = ccState[ccNumber - 1];

  if (!state.initialized || abs(static_cast<int>(mappedValue) - static_cast<int>(state.lastValue)) >= 2)
  {
    usbMIDI.sendControlChange(ccNumber, mappedValue, MIDI_CHANNEL);
    usbMIDI.send_now();
    state.lastValue = mappedValue;
    state.initialized = true;
  }
}
