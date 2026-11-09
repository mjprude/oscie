#include <Arduino.h>
#include <Audio.h>
#include <Wire.h>
#include <SPI.h>
#include <SD.h>
#include <SerialFlash.h>
#include <map>
#include <string>
#include "audio_helpers.h"
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_seesaw.h>

// GUItool: begin automatically generated code
AudioSynthWaveform waveform1;     // xy=164,340
AudioSynthWaveform waveform2;     // xy=164,340
AudioSynthWaveform waveform3;     // xy=164,340
AudioSynthWaveform waveform4;     // xy=164,340
AudioSynthWaveform waveform5;     // xy=164,340
AudioSynthWaveform waveform6;     // xy=164,340
AudioSynthWaveform detune1;       // dual-osc det
AudioSynthWaveform detune2;       // dual-osc detune companion
AudioSynthWaveform detune3;       // dual-osc detune companion
AudioSynthWaveform detune4;       // dual-osc detune companion
AudioSynthWaveform detune5;       // dual-osc detune companion
AudioSynthWaveform detune6;       // dual-osc detune companion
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
AudioConnection patchCord7(detune1, 0, envelope1, 0);
AudioConnection patchCord8(detune2, 0, envelope2, 0);
AudioConnection patchCord9(detune3, 0, envelope3, 0);
AudioConnection patchCord10(detune4, 0, envelope4, 0);
AudioConnection patchCord11(detune5, 0, envelope5, 0);
AudioConnection patchCord12(detune6, 0, envelope6, 0);
AudioConnection patchCord13(envelope1, 0, voiceMixA, 0);
AudioConnection patchCord14(envelope2, 0, voiceMixA, 1);
AudioConnection patchCord15(envelope3, 0, voiceMixA, 2);
AudioConnection patchCord16(envelope4, 0, voiceMixA, 3);
AudioConnection patchCord17(envelope5, 0, voiceMixB, 0);
AudioConnection patchCord18(envelope6, 0, voiceMixB, 1);
AudioConnection patchCord19(voiceMixA, 0, voiceMixMain, 0);
AudioConnection patchCord20(voiceMixB, 0, voiceMixMain, 1);
AudioConnection patchCord21(voiceMixMain, waveshape1);
AudioConnection patchCord22(sine1, 0, filter1, 1);
AudioConnection patchCord23(waveshape1, 0, filter1, 0);
AudioConnection patchCord24(filter1, 0, amp1, 0);
AudioConnection patchCord25(amp1, freeverb1);
AudioConnection patchCord26(freeverb1, fft1024_1);
AudioConnection patchCord27(freeverb1, 0, i2s1, 0);
AudioConnection patchCord28(freeverb1, 0, i2s1, 1);
AudioConnection patchCord29(freeverb1, 0, usb1, 0);
AudioConnection patchCord30(freeverb1, 0, usb1, 1);
AudioControlSGTL5000 sgtl5000_1; // xy=300.5,404
// GUItool: end automatically generated code

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define OLED_ADDR 0x3D

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire1, OLED_RESET);

#define ENCODER_ADDR 0x36

Adafruit_seesaw encoder(&Wire1);
bool encoderReady = false;
int32_t lastEncoderPosition = 0;

struct WaveShape
{
  const char *name;
  short type;
};

const WaveShape waveShapes[] = {
    {"Sine", WAVEFORM_SINE},
    {"Saw", WAVEFORM_SAWTOOTH},
    {"Tri", WAVEFORM_TRIANGLE},
    {"Square", WAVEFORM_SQUARE},
};

constexpr int NUM_WAVE_SHAPES = sizeof(waveShapes) / sizeof(waveShapes[0]);

struct WaveCombo
{
  int primary;
  int detune;
};

// Every unordered pair of shapes, including doubles (Sine+Sine, Sine+Saw, ...).
constexpr int NUM_WAVE_COMBOS = NUM_WAVE_SHAPES * (NUM_WAVE_SHAPES + 1) / 2;
WaveCombo waveCombos[NUM_WAVE_COMBOS];
int waveComboIndex = 0;

void buildWaveCombos()
{
  int n = 0;
  for (int a = 0; a < NUM_WAVE_SHAPES; ++a)
  {
    for (int b = a; b < NUM_WAVE_SHAPES; ++b)
    {
      waveCombos[n++] = {a, b};
    }
  }
}

void applyWaveCombo(int comboIndex)
{
  const WaveCombo &combo = waveCombos[comboIndex];
  for (int i = 0; i < NUM_VOICES; ++i)
  {
    oscillators[i]->begin(waveShapes[combo.primary].type);
    detuneOscillators[i]->begin(waveShapes[combo.detune].type);
  }
}

// Returns true if the encoder moved and the wave combo changed.
bool pollEncoder()
{
  if (!encoderReady)
  {
    return false;
  }

  const int32_t position = encoder.getEncoderPosition();
  const int32_t delta = position - lastEncoderPosition;
  if (delta == 0)
  {
    return false;
  }

  lastEncoderPosition = position;
  waveComboIndex = ((waveComboIndex + delta) % NUM_WAVE_COMBOS + NUM_WAVE_COMBOS) % NUM_WAVE_COMBOS;
  applyWaveCombo(waveComboIndex);
  return true;
}

void scanI2C()
{
  Serial.println("Scanning I2C bus...");
  for (uint8_t addr = 0x08; addr < 0x78; ++addr)
  {
    Wire1.beginTransmission(addr);
    if (Wire1.endTransmission() == 0)
    {
      Serial.print("I2C device found at 0x");
      Serial.println(addr, HEX);
    }
  }
}

std::map<std::string, int> pots = {
    {"S1", A13},
    {"S2", A12},
    {"S3", A11},
    {"S4", A10},
    {"Pot1", A17},
    {"Pot2", A16},
    {"Pot3", A15},
    {"Pot4", A14}};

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

const int TABLE_SIZE = 257;
float activeTable[TABLE_SIZE];

struct ControlChangeState
{
  float lastValue;
  bool initialized;
};

// Order: S1-S4, P1-P4.
ControlChangeState controlStates[8] = {};

// Values each control is actually driving, for display.
struct ControlReadouts
{
  float attackMs;
  float decayMs;
  float sustainLevel;
  float releaseMs;
  float octaveShift;
  float cutoffHz;
  float resonance;
  float reverbRoom;
  float lfoHz; // 0 when the LFO is off
};

void printReadout(int x, int y, const char *label, float value, int decimals, const char *unit)
{
  display.setCursor(x, y);
  display.print(label);
  display.print(":");
  display.print(value, decimals);
  display.print(unit);
}

void renderControlScreen(const ControlReadouts &r)
{
  const WaveCombo &combo = waveCombos[waveComboIndex];

  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.print("Wave: ");
  display.print(waveShapes[combo.primary].name);
  display.print(" + ");
  display.print(waveShapes[combo.detune].name);

  // Left column: sliders (envelope + octave). Right column: pots (filter, reverb, LFO).
  constexpr int L = 0;
  constexpr int R = 64;
  printReadout(L, 12, "Atk", r.attackMs, 0, "ms");
  printReadout(L, 22, "Dec", r.decayMs, 0, "ms");
  printReadout(L, 32, "Sus", r.sustainLevel, 2, "");
  printReadout(L, 42, "Rel", r.releaseMs, 0, "ms");

  display.setCursor(L, 52);
  display.print("Oct:");
  if (r.octaveShift >= 0.0f)
  {
    display.print("+");
  }
  display.print(r.octaveShift, 2);

  printReadout(R, 12, "Cut", r.cutoffHz, 0, "Hz");
  printReadout(R, 22, "Res", r.resonance, 2, "");
  printReadout(R, 32, "Rvb", r.reverbRoom, 2, "");
  if (r.lfoHz > 0.0f)
  {
    printReadout(R, 42, "LFO", r.lfoHz, 2, "Hz");
  }
  else
  {
    display.setCursor(R, 42);
    display.print("LFO:off");
  }

  display.display();
}

// Returns true if any control moved enough to warrant a redraw.
bool updateChangedControls(float s1, float s2, float s3, float s4,
                           float pot1, float pot2, float pot3, float pot4)
{
  const float controls[] = {s1, s2, s3, s4, pot1, pot2, pot3, pot4};

  bool changed = false;
  for (size_t i = 0; i < sizeof(controls) / sizeof(controls[0]); ++i)
  {
    const float delta = fabsf(controls[i] - controlStates[i].lastValue);
    if (!controlStates[i].initialized || delta > 0.01f)
    {
      controlStates[i].lastValue = controls[i];
      controlStates[i].initialized = true;
      changed = true;
    }
  }
  return changed;
}

void updateWaveshape(float morphParam)
{
  float preGain = 1.0f + (morphParam * 19.0f);
  for (int i = 0; i < TABLE_SIZE; i++)
  {
    float inputVal = ((float)i / (TABLE_SIZE - 1)) * 2.0f - 1.0f;
    float drivenInput = inputVal * preGain;
    float saturatedValue = tanh(drivenInput);
    activeTable[i] = saturatedValue / tanh(preGain);
  }
  waveshape1.shape(activeTable, TABLE_SIZE);
}

void setup()
{
  Serial.begin(115200);
  usbMIDI.begin();
  AudioMemory(120);

  Wire1.begin();
  scanI2C();

  buildWaveCombos();

  if (encoder.begin(ENCODER_ADDR))
  {
    encoderReady = true;
    lastEncoderPosition = encoder.getEncoderPosition();
    Serial.println("Encoder initialized");
  }
  else
  {
    Serial.print("Encoder init failed at 0x");
    Serial.println(ENCODER_ADDR, HEX);
  }

  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR, false, false))
  {
    Serial.print("OLED init failed at 0x");
    Serial.println(OLED_ADDR, HEX);
    return;
  }

  Serial.println("OLED initialized");
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println("Synth-101");
  display.println("OLED OK");
  display.display();

  delay(250);
  display.clearDisplay();
  display.fillScreen(SSD1306_WHITE);
  display.display();
  delay(250);
  display.clearDisplay();
  display.fillRect(16, 16, 96, 32, SSD1306_WHITE);
  display.display();
  delay(250);
  display.clearDisplay();
  display.setTextSize(2);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(18, 20);
  display.println("OK");
  display.display();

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

    oscillators[i]->begin(WAVEFORM_PULSE);
    oscillators[i]->amplitude(0.22f);
    oscillators[i]->pulseWidth(0.25f);
    detuneOscillators[i]->begin(WAVEFORM_PULSE);
    detuneOscillators[i]->amplitude(0.16f);
    detuneOscillators[i]->pulseWidth(0.35f);

    envelopes[i]->attack(5.0f);
    envelopes[i]->decay(80.0f);
    envelopes[i]->sustain(0.65f);
    envelopes[i]->release(200.0f);
  }

  applyWaveCombo(waveComboIndex);

  for (int ch = 0; ch < 4; ++ch)
  {
    voiceMixA.gain(ch, 0.35f);
    voiceMixB.gain(ch, 0.35f);
    voiceMixMain.gain(ch, 0.80f);
  }

  sine1.frequency(5.0f);
  sine1.amplitude(0.1f);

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
  float pot1 = readPotNorm(pots["Pot1"]);
  float pot2 = readPotNorm(pots["Pot2"]);
  float pot3 = readPotNorm(pots["Pot3"]);
  float pot4 = readPotNorm(pots["Pot4"]);

  float s1 = readPotNorm(pots["S1"]);
  float s2 = readPotNorm(pots["S2"]);
  float s3 = readPotNorm(pots["S3"]);
  float s4 = readPotNorm(pots["S4"]);

  sendMidiCCIfChanged(1, pot1);
  sendMidiCCIfChanged(2, pot2);
  sendMidiCCIfChanged(3, pot3);
  sendMidiCCIfChanged(4, pot4);
  sendMidiCCIfChanged(5, s1);
  sendMidiCCIfChanged(6, s2);
  sendMidiCCIfChanged(7, s3);
  sendMidiCCIfChanged(8, s4);

  float cutoff = 220.0f + (pot1 * 4800.0f);
  float resonance = 0.5f + (pot2 * 8.0f);
  float room = 0.05f + (pot3 * 0.90f);
  float octaveShift = octaveShiftFromSlider(s4);

  static float lfoPhase = 0.0f;
  float lfoValue = 0.0f;
  float lfoSpeed = 0.0f;

  if (pot4 <= 0.01f)
  {
    lfoPhase = 0.0f;
    lfoValue = 0.0f;
    sine1.amplitude(0.0f);
  }
  else
  {
    lfoSpeed = 0.10f + (pot4 * 4.0f);
    lfoPhase += (2.0f * PI / 60.0f) * lfoSpeed;
    lfoValue = sinf(lfoPhase);
    sine1.frequency(lfoSpeed);
    sine1.amplitude(0.04f);
  }

  filter1.frequency(cutoff);
  filter1.resonance(resonance);
  filter1.octaveControl(4.0f);
  freeverb1.roomsize(room);

  float attackMs = 1.0f + (s1 * 1000.0f);
  float decayMs = 10.0f + (s2 * 1000.0f);
  float sustainLevel = 0.05f + (s2 * 0.90f);
  float releaseMs = 10.0f + (s3 * 1000.0f);

  const bool waveChanged = pollEncoder();
  const bool controlsChanged = updateChangedControls(s1, s2, s3, s4, pot1, pot2, pot3, pot4);
  if (waveChanged || controlsChanged)
  {
    renderControlScreen({attackMs, decayMs, sustainLevel, releaseMs, octaveShift,
                         cutoff, resonance, room, lfoSpeed});
  }

  for (int i = 0; i < NUM_VOICES; ++i)
  {
    envelopes[i]->attack(attackMs);
    envelopes[i]->decay(decayMs);
    envelopes[i]->sustain(sustainLevel);
    envelopes[i]->release(releaseMs);

    if (voices[i].active && voices[i].keyIndex >= 0)
    {
      const float freq = layout[voices[i].keyIndex].frequency * powf(2.0f, octaveShift);
      const float pulseA = constrain(0.25f + (lfoValue * 0.08f), 0.18f, 0.32f);
      const float pulseB = constrain(0.35f + (lfoValue * 0.07f), 0.28f, 0.42f);
      const float detuneRatio = 1.0f + (0.002f * (1.0f + pot4 * 8.0f));

      oscillators[i]->frequency(freq);
      oscillators[i]->pulseWidth(pulseA);

      detuneOscillators[i]->frequency(freq * detuneRatio);
      detuneOscillators[i]->pulseWidth(pulseB);
    }
  }

  bool keyDown[NUM_KEYS] = {};
  for (size_t k = 0; k < NUM_KEYS; ++k)
  {
    keyDown[k] = (digitalRead(layout[k].pin) == LOW);

    if (keyDown[k] && !prevKeyDown[k])
    {
      int voiceIndex = allocateVoice();
      startVoice(voiceIndex, static_cast<int>(k), octaveShift, pot4);
      sendMidiNote(static_cast<int>(k), true);
    }

    if (!keyDown[k] && prevKeyDown[k])
    {
      releaseVoiceForKey(static_cast<int>(k));
      sendMidiNote(static_cast<int>(k), false);
    }

    prevKeyDown[k] = keyDown[k];
  }

  delay(2);
}