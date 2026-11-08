#include <Arduino.h>
#include <Audio.h>
#include <Wire.h>
#include <SPI.h>
#include <SD.h>
#include <SerialFlash.h>
#include <map>
#include <string>

constexpr int MIDI_CHANNEL = 1;
constexpr int MIDI_VELOCITY = 100;

struct MidiCCState
{
  bool initialized;
  uint8_t lastValue;
};

MidiCCState ccState[8] = {};

constexpr int NUM_MIDI_CCS = 8;

// GUItool: begin automatically generated code
AudioSynthWaveform waveform1;     // xy=164,340
AudioSynthWaveform waveform2;     // xy=164,340
AudioSynthWaveform waveform3;     // xy=164,340
AudioSynthWaveform waveform4;     // xy=164,340
AudioSynthWaveform waveform5;     // xy=164,340
AudioSynthWaveform waveform6;     // xy=164,340
AudioEffectEnvelope envelope1;    // xy=352,262
AudioEffectEnvelope envelope2;    // xy=352,262
AudioEffectEnvelope envelope3;    // xy=352,262
AudioEffectEnvelope envelope4;    // xy=352,262
AudioEffectEnvelope envelope5;    // xy=352,262
AudioEffectEnvelope envelope6;    // xy=352,262
AudioMixer4 voiceMixA;            // xy=446,188
AudioMixer4 voiceMixB;            // xy=446,324
AudioMixer4 voiceMixMain;         // xy=533,258
AudioSynthWaveformSine sine1;     // xy=545,436
AudioEffectWaveshaper waveshape1; // xy=546,273
AudioFilterStateVariable filter1; // xy=712,339
AudioAmplifier amp1;              // xy=873,298
AudioEffectFreeverb freeverb1;    // xy=904,158
AudioAnalyzeFFT1024 fft1024_1;    // xy=1073,344
AudioOutputI2S i2s1;              // xy=1239,171
AudioOutputUSB usb1;              // xy=1239,235
AudioConnection patchCord1(waveform1, envelope1);
AudioConnection patchCord2(waveform2, envelope2);
AudioConnection patchCord3(waveform3, envelope3);
AudioConnection patchCord4(waveform4, envelope4);
AudioConnection patchCord5(waveform5, envelope5);
AudioConnection patchCord6(waveform6, envelope6);
AudioConnection patchCord7(envelope1, 0, voiceMixA, 0);
AudioConnection patchCord8(envelope2, 0, voiceMixA, 1);
AudioConnection patchCord9(envelope3, 0, voiceMixA, 2);
AudioConnection patchCord10(envelope4, 0, voiceMixA, 3);
AudioConnection patchCord11(envelope5, 0, voiceMixB, 0);
AudioConnection patchCord12(envelope6, 0, voiceMixB, 1);
AudioConnection patchCord13(voiceMixA, 0, voiceMixMain, 0);
AudioConnection patchCord14(voiceMixB, 0, voiceMixMain, 1);
AudioConnection patchCord15(voiceMixMain, waveshape1);
AudioConnection patchCord16(sine1, 0, filter1, 1);
AudioConnection patchCord17(waveshape1, 0, filter1, 0);
AudioConnection patchCord18(filter1, 0, amp1, 0);
AudioConnection patchCord19(amp1, freeverb1);
AudioConnection patchCord20(freeverb1, fft1024_1);
AudioConnection patchCord21(freeverb1, 0, i2s1, 0);
AudioConnection patchCord22(freeverb1, 0, i2s1, 1);
AudioConnection patchCord23(freeverb1, 0, usb1, 0);
AudioConnection patchCord24(freeverb1, 0, usb1, 1);
AudioControlSGTL5000 sgtl5000_1; // xy=300.5,404
// GUItool: end automatically generated code

std::map<std::string, int> pots = {
    {"S1", A13},
    {"S2", A12},
    {"S3", A11},
    {"S4", A10},
    {"Pot1", A17},
    {"Pot2", A16},
    {"Pot3", A15},
    {"Pot4", A14}};

struct KeyDefinition
{
  const char *name;
  int pin;
  float frequency;
};

// Layout mapping using your exact pin choices
// Frequencies are mapped to standard Equal Temperament
KeyDefinition layout[] = {
    {"C", 2, 130.81f},
    {"C#", 3, 138.59f},
    {"D", 4, 146.83f},
    {"D#", 5, 155.56f},
    {"E", 9, 164.81f},
    {"F", 32, 174.61f},
    {"F#", 31, 185.00f},
    {"G", 30, 196.00f},
    {"G#", 29, 207.65f},
    {"A", 28, 220.00f},
    {"A#", 33, 233.08f},
    {"B", 34, 246.94f},
    {"C2", 35, 261.63f},
    {"C#2", 36, 277.18f},
    {"D2", 37, 293.66f}};

constexpr size_t NUM_KEYS = sizeof(layout) / sizeof(layout[0]);
constexpr float ADC_MAX = 4095.0f;
constexpr int NUM_VOICES = 6;

// Gentle soft-clipping transfer curve for waveshaper1
float shaperCurve[17] = {
    -1.00f, -0.92f, -0.82f, -0.70f, -0.56f, -0.40f, -0.24f, -0.08f,
    0.00f,
    0.08f, 0.24f, 0.40f, 0.56f, 0.70f, 0.82f, 0.92f, 1.00f};

struct VoiceState
{
  bool active;
  int keyIndex;
  uint32_t stamp;
};

AudioSynthWaveform *oscillators[NUM_VOICES] = {
    &waveform1, &waveform2, &waveform3, &waveform4, &waveform5, &waveform6};

AudioEffectEnvelope *envelopes[NUM_VOICES] = {
    &envelope1, &envelope2, &envelope3, &envelope4, &envelope5, &envelope6};

VoiceState voices[NUM_VOICES] = {};
bool prevKeyDown[NUM_KEYS] = {};
int keyToVoice[NUM_KEYS] = {};
uint32_t voiceStampCounter = 0;

float readPotNorm(int pin)
{
  return static_cast<float>(analogRead(pin)) / ADC_MAX;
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
  const int index = ccNumber - 1;
  const uint8_t value = scaleToMidiCC(normalized);
  const MidiCCState &state = ccState[index];

  if (!state.initialized || abs(static_cast<int>(value) - static_cast<int>(state.lastValue)) >= 2)
  {
    usbMIDI.sendControlChange(ccNumber, value, MIDI_CHANNEL);
    usbMIDI.send_now();
    ccState[index].initialized = true;
    ccState[index].lastValue = value;
  }
}

void startVoice(int voiceIndex, int keyIndex)
{
  const float freq = layout[keyIndex].frequency;
  oscillators[voiceIndex]->frequency(freq);
  envelopes[voiceIndex]->noteOn();
  voices[voiceIndex].active = true;
  voices[voiceIndex].keyIndex = keyIndex;
  voices[voiceIndex].stamp = ++voiceStampCounter;
  keyToVoice[keyIndex] = voiceIndex;
  sendMidiNote(keyIndex, true);
}

void releaseVoiceForKey(int keyIndex)
{
  const int voiceIndex = keyToVoice[keyIndex];
  if (voiceIndex < 0 || voiceIndex >= NUM_VOICES)
  {
    return;
  }

  envelopes[voiceIndex]->noteOff();
  voices[voiceIndex].active = false;
  voices[voiceIndex].keyIndex = -1;
  keyToVoice[keyIndex] = -1;
  sendMidiNote(keyIndex, false);
}

int allocateVoice()
{
  // Try free voice first
  for (int i = 0; i < NUM_VOICES; ++i)
  {
    if (!voices[i].active)
    {
      return i;
    }
  }

  // Voice steal: oldest active voice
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
  if (stolenKey >= 0 && stolenKey < static_cast<int>(NUM_KEYS))
  {
    keyToVoice[stolenKey] = -1;
  }

  envelopes[oldest]->noteOff();
  voices[oldest].active = false;
  voices[oldest].keyIndex = -1;

  return oldest;
}

// waveshape morphing example
// Waveshape configuration
const int TABLE_SIZE = 257;
float activeTable[TABLE_SIZE];

// Function to calculate and load the morphed lookup table
void updateWaveshape(float morphParam)
{
  // morphParam comes in as 0.0 to 1.0 from your pot

  // 1. Calculate a Pre-Gain factor.
  // At pot = 0, gain is 1.0 (clean). At pot = 1, gain is 20.0 (heavy overdrive).
  float preGain = 1.0f + (morphParam * 19.0f);

  for (int i = 0; i < TABLE_SIZE; i++)
  {
    // Map index 'i' to the transfer function input range of [-1.0, 1.0]
    float inputVal = ((float)i / (TABLE_SIZE - 1)) * 2.0f - 1.0f;

    // 2. Multiply the input mapping by our gain factor to force saturation
    float drivenInput = inputVal * preGain;

    // 3. Apply soft clipping using tanh
    // This squashes everything cleanly into a rich, overdriven curve
    float saturatedValue = tanh(drivenInput);

    // 4. CRITICAL: Normalize the volume output!
    // Without this, pushing the gain makes it incredibly loud.
    // Dividing by tanh(preGain) forces the maximum edge of the array to ALWAYS equal 1.0 or -1.0
    activeTable[i] = saturatedValue / tanh(preGain);
  }

  // Push the freshly calculated curve into the DSP block
  waveshape1.shape(activeTable, TABLE_SIZE);
}

// void updateWaveshape(float morphParam)
// {
//   // Let's create an extreme boost so even low signals clip
//   // At morphParam = 1.0, this turns everything into a harsh square wave
//   float gainBoost = 1.0 + (morphParam * 15.0); // Boost input volume up to 16x mentally

//   for (int i = 0; i < TABLE_SIZE; i++)
//   {
//     // Map array index to [-1.0, 1.0] range
//     float inputVal = ((float)i / (TABLE_SIZE - 1)) * 2.0 - 1.0;

//     // Scale up the input mapping to simulate hitting a guitar amp hard
//     float boostedInput = inputVal * gainBoost;

//     // Hard clip the results rigidly to stay within safe [-1.0, 1.0] bounds
//     if (boostedInput > 1.0f)
//       boostedInput = 1.0f;
//     if (boostedInput < -1.0f)
//       boostedInput = -1.0f;

//     activeTable[i] = boostedInput;
//   }

//   // Push the aggressively clipped table directly into the DSP hardware
//   waveshape1.shape(activeTable, TABLE_SIZE);
// }
// void updateWaveshape(float morphParam)
// {
//   for (int i = 0; i < TABLE_SIZE; i++)
//   {
//     // Map index 'i' to an input range of [-1.0, 1.0]
//     float inputVal = ((float)i / (TABLE_SIZE - 1)) * 2.0 - 1.0;

//     // Target 1: Clean/Linear Bypass (y = x)
//     float cleanShape = inputVal;

//     // Target 2: Hard Saturated / Soft-Clipped Shape (using hyperbolic tangent)
//     // We scale the input to push it into clipping, then normalize back to -1.0 to 1.0 range
//     float drive = 3.0;
//     float distortedShape = tanh(inputVal * drive) / tanh(drive);

//     // Linearly interpolate (crossfade) between Clean and Distorted based on the pot
//     activeTable[i] = (cleanShape * (1.0 - morphParam)) + (distortedShape * morphParam);
//   }

//   // Load the newly calculated table into the audio effect module
//   waveshape1.shape(activeTable, TABLE_SIZE);
// }

void setup()
{
  Serial.begin(115200);
  usbMIDI.begin();
  AudioMemory(120);

  sgtl5000_1.enable();
  sgtl5000_1.volume(0.45f);

  analogReadResolution(12);

  for (size_t i = 0; i < NUM_KEYS; i++)
  {
    pinMode(layout[i].pin, INPUT_PULLUP);
    keyToVoice[i] = -1;
  }

  for (int i = 0; i < NUM_VOICES; ++i)
  {
    voices[i].active = false;
    voices[i].keyIndex = -1;
    voices[i].stamp = 0;

    oscillators[i]->begin(WAVEFORM_SAWTOOTH);
    oscillators[i]->amplitude(0.16f); // Summed across voices
    oscillators[i]->frequency(220.0f);

    envelopes[i]->attack(5.0f);
    envelopes[i]->decay(80.0f);
    envelopes[i]->sustain(0.65f);
    envelopes[i]->release(200.0f);
  }

  // 4 + 2 sub-mixers
  for (int ch = 0; ch < 4; ++ch)
  {
    voiceMixA.gain(ch, 0.35f);
    voiceMixB.gain(ch, 0.35f);
    voiceMixMain.gain(ch, 0.80f);
  }

  sine1.frequency(5.0f);
  sine1.amplitude(0.2f);

  updateWaveshape(0.0);

  filter1.frequency(1200.0f);
  filter1.resonance(1.1f);
  filter1.octaveControl(4.0f);

  amp1.gain(0.90f);

  freeverb1.roomsize(0.35f);
  freeverb1.damping(0.25f);
}

void loop()
{

  // --- Read controls ---
  float pot1 = readPotNorm(pots["Pot1"]); // Filter cutoff
  float pot2 = readPotNorm(pots["Pot2"]); // Filter resonance
  float pot3 = readPotNorm(pots["Pot3"]); // Reverb
  float pot4 = readPotNorm(pots["Pot4"]); // FM depth

  float s1 = readPotNorm(pots["S1"]); // Envelope attack
  float s2 = readPotNorm(pots["S2"]); // Envelope decay
  float s3 = readPotNorm(pots["S3"]); // Envelope sustain
  float s4 = readPotNorm(pots["S4"]); // Envolope release

  sendMidiCCIfChanged(1, pot1);
  sendMidiCCIfChanged(2, pot2);
  sendMidiCCIfChanged(3, pot3);
  sendMidiCCIfChanged(4, pot4);
  sendMidiCCIfChanged(5, s1);
  sendMidiCCIfChanged(6, s2);
  sendMidiCCIfChanged(7, s3);
  sendMidiCCIfChanged(8, s4);

  // Real-time synth params
  float cutoff = 120.0f + (pot1 * 7000.0f);
  float resonance = 0.70f + (pot2 * 4.20f);
  float room = 0.05f + (pot3 * 0.90f);
  // float lfoFreq = pot4 * 0.18f;

  // 2. Smooth the analog reading to eliminate zipper noise/crackles

  // 3. Update the waveshape lookup table if it moves significantly
  updateWaveshape(pot4);
  // static float lastSentPot4 = -1.0;
  // if (abs(pot4 - lastSentPot4) > 0.005)
  // {
  //   updateWaveshape(pot4);
  //   lastSentPot4 = pot4;
  // }

  filter1.frequency(cutoff);
  filter1.resonance(resonance);
  freeverb1.roomsize(room);
  // sgtl5000_1.volume(pot4 * 0.80f + 0.20f); // Volume control
  // sine1.frequency(lfoFreq);

  float attackMs = 1.0f + (s1 * 1000.0f);
  float decayMs = 10.0f + (s2 * 1000.0f);
  float sustainLevel = 0.05f + (s3 * 0.90f);
  float releaseMs = 10.0f + (s4 * 1000.0f);

  for (int i = 0; i < NUM_VOICES; ++i)
  {
    envelopes[i]->attack(attackMs);
    envelopes[i]->decay(decayMs);
    envelopes[i]->sustain(sustainLevel);
    envelopes[i]->release(releaseMs);
  }

  // --- Keyboard scan: edge-based polyphony ---
  bool keyDown[NUM_KEYS] = {};
  for (size_t k = 0; k < NUM_KEYS; ++k)
  {
    keyDown[k] = (digitalRead(layout[k].pin) == LOW);

    // key press
    if (keyDown[k] && !prevKeyDown[k])
    {
      int voiceIndex = allocateVoice();
      startVoice(voiceIndex, static_cast<int>(k));
    }

    // key release
    if (!keyDown[k] && prevKeyDown[k])
    {
      releaseVoiceForKey(static_cast<int>(k));
    }

    prevKeyDown[k] = keyDown[k];
  }

  // --- Send MIDI CC for knobs/sliders ---
  sendMidiCCIfChanged(1, readPotNorm(pots["Pot1"])); // CC 1 for Pot1
  sendMidiCCIfChanged(2, readPotNorm(pots["Pot2"])); // CC 2 for Pot2
  sendMidiCCIfChanged(3, readPotNorm(pots["Pot3"])); // CC 3 for Pot3
  sendMidiCCIfChanged(4, readPotNorm(pots["Pot4"])); // CC 4 for Pot4
  sendMidiCCIfChanged(5, readPotNorm(pots["S1"]));   // CC 5 for S1
  sendMidiCCIfChanged(6, readPotNorm(pots["S2"]));   // CC 6 for S2
  sendMidiCCIfChanged(7, readPotNorm(pots["S3"]));   // CC 7 for S3
  sendMidiCCIfChanged(8, readPotNorm(pots["S4"]));   // CC 8 for S4

  delay(2);
}