#include "midi.h"

#include "defaults.h"

#include "looper.h"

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

void sendMidiNote(int note, bool noteOn, uint8_t velocity)
{
  if (noteOn)
  {
    usbMIDI.sendNoteOn(note, velocity, MIDI_CHANNEL);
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

void onNoteOn(uint8_t channel, uint8_t note, uint8_t velocity)
{
  // A note-on at velocity 0 is a note-off.
  if (velocity == 0)
  {
    looperNoteOff(note, SOURCE_MIDI_IN);
  }
  else
  {
    looperNoteOn(note, velocity / 127.0f, SOURCE_MIDI_IN);
  }
}

void onNoteOff(uint8_t channel, uint8_t note, uint8_t velocity)
{
  looperNoteOff(note, SOURCE_MIDI_IN);
}

bool logging = false;

void setMidiLogging(bool on)
{
  logging = on;
}

bool midiLogging()
{
  return logging;
}

void midiBegin()
{
  usbMIDI.begin();
  usbMIDI.setHandleNoteOn(onNoteOn);
  usbMIDI.setHandleNoteOff(onNoteOff);
  usbMIDI.setHandleClock(looperMidiClock);
  usbMIDI.setHandleStart(looperMidiStart);
  usbMIDI.setHandleStop(looperMidiStop);
  usbMIDI.setHandleContinue(looperMidiContinue);
}

void pollMidi()
{
  while (usbMIDI.read())
  {
    // read() has already called the handlers above.
    if (logging && usbMIDI.getType() != usbMIDI.Clock) // 24 a beat would bury the rest
    {
      Serial.printf("MIDI in: type 0x%02X ch %d data %d %d\n", usbMIDI.getType(), usbMIDI.getChannel(),
                    usbMIDI.getData1(), usbMIDI.getData2());
    }
  }
}
