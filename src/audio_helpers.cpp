#include "audio_helpers.h"

MidiCCState ccState[NUM_MIDI_CCS] = {};
VoiceState voices[NUM_VOICES] = {};
bool prevKeyDown[MAX_KEYS] = {};
int keyToVoice[MAX_KEYS] = {};
uint32_t voiceStampCounter = 0;

AudioSynthWaveform *oscillators[NUM_VOICES] = {
    &waveform1, &waveform2, &waveform3, &waveform4, &waveform5, &waveform6};
AudioSynthWaveform *detuneOscillators[NUM_VOICES] = {
    &detune1, &detune2, &detune3, &detune4, &detune5, &detune6};
AudioEffectEnvelope *envelopes[NUM_VOICES] = {
    &envelope1, &envelope2, &envelope3, &envelope4, &envelope5, &envelope6};
AudioEffectEnvelope *filterEnvelopes[NUM_VOICES] = {
    &filterEnv1, &filterEnv2, &filterEnv3, &filterEnv4, &filterEnv5, &filterEnv6};
AudioMixer4 *filterMods[NUM_VOICES] = {
    &filterMod1, &filterMod2, &filterMod3, &filterMod4, &filterMod5, &filterMod6};
AudioFilterStateVariable *voiceFilters[NUM_VOICES] = {
    &voiceFilter1, &voiceFilter2, &voiceFilter3, &voiceFilter4, &voiceFilter5, &voiceFilter6};

float readPotNorm(int pin)
{
  return static_cast<float>(analogRead(pin)) / 4095.0f;
}

float octaveShiftFromSlider(float sliderNorm)
{
  return (sliderNorm * 4.0f) - 2.0f;
}

int midiNoteFromKeyIndex(int keyIndex)
{
  return 48 + keyIndex;
}

uint8_t scaleToMidiCC(float normalized)
{
  return static_cast<uint8_t>(constrain(normalized * 127.0f + 0.5f, 0.0f, 127.0f));
}

void sendMidiNote(int keyIndex, bool noteOn)
{
  if (keyIndex < 0 || keyIndex >= static_cast<int>(MAX_KEYS))
  {
    return;
  }

  const int note = midiNoteFromKeyIndex(keyIndex);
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

void startVoice(int voiceIndex, int keyIndex, float octaveShift, float osc2Ratio)
{
  if (voiceIndex < 0 || voiceIndex >= NUM_VOICES || keyIndex < 0 || keyIndex >= static_cast<int>(MAX_KEYS))
  {
    return;
  }

  const float baseFreq = layout[keyIndex].frequency * powf(2.0f, octaveShift);

  oscillators[voiceIndex]->frequency(baseFreq);
  oscillators[voiceIndex]->amplitude(0.24f);
  oscillators[voiceIndex]->phase(0.0f);

  detuneOscillators[voiceIndex]->frequency(baseFreq * osc2Ratio);

  envelopes[voiceIndex]->noteOn();
  filterEnvelopes[voiceIndex]->noteOn();
  voices[voiceIndex].active = true;
  voices[voiceIndex].keyIndex = keyIndex;
  voices[voiceIndex].stamp = ++voiceStampCounter;
  keyToVoice[keyIndex] = voiceIndex;
}

void releaseVoiceForKey(int keyIndex)
{
  if (keyIndex < 0 || keyIndex >= static_cast<int>(MAX_KEYS))
  {
    return;
  }

  const int voiceIndex = keyToVoice[keyIndex];
  if (voiceIndex < 0 || voiceIndex >= NUM_VOICES)
  {
    return;
  }

  envelopes[voiceIndex]->noteOff();
  filterEnvelopes[voiceIndex]->noteOff();
  voices[voiceIndex].active = false;
  voices[voiceIndex].keyIndex = -1;
  keyToVoice[keyIndex] = -1;
}

int allocateVoice()
{
  for (int i = 0; i < NUM_VOICES; ++i)
  {
    if (!voices[i].active)
    {
      return i;
    }
  }

  int oldest = 0;
  uint32_t oldestStamp = voices[0].stamp;
  for (int i = 1; i < NUM_VOICES; ++i)
  {
    if (voices[i].stamp < oldestStamp)
    {
      oldestStamp = voices[i].stamp;
      oldest = i;
    }
  }

  const int stolenKey = voices[oldest].keyIndex;
  if (stolenKey >= 0 && stolenKey < static_cast<int>(MAX_KEYS))
  {
    keyToVoice[stolenKey] = -1;
  }

  envelopes[oldest]->noteOff();
  filterEnvelopes[oldest]->noteOff();
  voices[oldest].active = false;
  voices[oldest].keyIndex = -1;
  return oldest;
}
