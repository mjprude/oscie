#pragma once

#include <Arduino.h>
#include <Audio.h>

constexpr int MIDI_CHANNEL = 1;
constexpr int MIDI_VELOCITY = 100;
constexpr int NUM_MIDI_CCS = 8;
constexpr int NUM_VOICES = 6;
constexpr int MAX_KEYS = 32;

struct KeyDefinition
{
  const char *name;
  int pin;
  float frequency;
};

struct MidiCCState
{
  bool initialized;
  uint8_t lastValue;
};

struct VoiceState
{
  bool active;
  int keyIndex;
  uint32_t stamp;
};

extern KeyDefinition layout[];
extern MidiCCState ccState[NUM_MIDI_CCS];
extern VoiceState voices[NUM_VOICES];
extern bool prevKeyDown[MAX_KEYS];
extern int keyToVoice[MAX_KEYS];
extern uint32_t voiceStampCounter;

extern AudioSynthWaveformModulated waveform1;
extern AudioSynthWaveformModulated waveform2;
extern AudioSynthWaveformModulated waveform3;
extern AudioSynthWaveformModulated waveform4;
extern AudioSynthWaveformModulated waveform5;
extern AudioSynthWaveformModulated waveform6;
extern AudioSynthWaveformModulated detune1;
extern AudioSynthWaveformModulated detune2;
extern AudioSynthWaveformModulated detune3;
extern AudioSynthWaveformModulated detune4;
extern AudioSynthWaveformModulated detune5;
extern AudioSynthWaveformModulated detune6;
extern AudioEffectEnvelope envelope1;
extern AudioEffectEnvelope envelope2;
extern AudioEffectEnvelope envelope3;
extern AudioEffectEnvelope envelope4;
extern AudioEffectEnvelope envelope5;
extern AudioEffectEnvelope envelope6;
extern AudioEffectEnvelope filterEnv1;
extern AudioEffectEnvelope filterEnv2;
extern AudioEffectEnvelope filterEnv3;
extern AudioEffectEnvelope filterEnv4;
extern AudioEffectEnvelope filterEnv5;
extern AudioEffectEnvelope filterEnv6;
extern AudioMixer4 filterMod1;
extern AudioMixer4 filterMod2;
extern AudioMixer4 filterMod3;
extern AudioMixer4 filterMod4;
extern AudioMixer4 filterMod5;
extern AudioMixer4 filterMod6;
extern AudioFilterStateVariable voiceFilter1;
extern AudioFilterStateVariable voiceFilter2;
extern AudioFilterStateVariable voiceFilter3;
extern AudioFilterStateVariable voiceFilter4;
extern AudioFilterStateVariable voiceFilter5;
extern AudioFilterStateVariable voiceFilter6;
extern AudioSynthWaveformModulated *oscillators[NUM_VOICES];
extern AudioSynthWaveformModulated *detuneOscillators[NUM_VOICES];
extern AudioEffectEnvelope *envelopes[NUM_VOICES];
extern AudioEffectEnvelope *filterEnvelopes[NUM_VOICES];
extern AudioMixer4 *filterMods[NUM_VOICES];
extern AudioFilterStateVariable *voiceFilters[NUM_VOICES];

float readPotNorm(int pin);
float octaveShiftFromSlider(float sliderNorm);
int midiNoteFromKeyIndex(int keyIndex);
uint8_t scaleToMidiCC(float normalized);
void sendMidiNote(int keyIndex, bool noteOn);
void sendMidiCCIfChanged(uint8_t ccNumber, float normalized);
// osc2Ratio is the second oscillator's pitch relative to the first (coarse tune and detune).
void startVoice(int voiceIndex, int keyIndex, float octaveShift, float osc2Ratio);
void releaseVoiceForKey(int keyIndex);
int allocateVoice();
