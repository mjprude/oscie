#include <Arduino.h>
#include <Audio.h>
#include <Wire.h>
#include <SPI.h>
#include <SD.h>
#include <SerialFlash.h>
#include "audio_helpers.h"
#include <Adafruit_seesaw.h>
#include "params.h"
#include "screen.h"

// GUItool: begin automatically generated code
AudioSynthWaveform waveform1; // xy=164,340
AudioSynthWaveform waveform2; // xy=164,340
AudioSynthWaveform waveform3; // xy=164,340
AudioSynthWaveform waveform4; // xy=164,340
AudioSynthWaveform waveform5; // xy=164,340
AudioSynthWaveform waveform6; // xy=164,340
AudioSynthWaveform detune1;   // dual-osc det
AudioSynthWaveform detune2;   // dual-osc detune companion
AudioSynthWaveform detune3;   // dual-osc detune companion
AudioSynthWaveform detune4;   // dual-osc detune companion
AudioSynthWaveform detune5;   // dual-osc detune companion
AudioSynthWaveform detune6;   // dual-osc detune companion
// Each voice's oscillator pair, summed before its envelope (an input only takes one connection).
AudioMixer4 oscMix1;
AudioMixer4 oscMix2;
AudioMixer4 oscMix3;
AudioMixer4 oscMix4;
AudioMixer4 oscMix5;
AudioMixer4 oscMix6;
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
AudioAmplifier reverbSend;        // level into the reverb, see reverbSendGain()
AudioEffectFreeverb freeverb1;    // xy=904,158
AudioMixer4 outMix;               // ch0 dry, ch1 reverb
AudioAnalyzeFFT1024 fft1024_1;    // xy=1073,344
AudioOutputI2S i2s1;              // xy=1239,171
AudioOutputUSB usb1;              // xy=1239,235
AudioConnection patchCord1(waveform1, 0, oscMix1, 0);
AudioConnection patchCord2(waveform2, 0, oscMix2, 0);
AudioConnection patchCord3(waveform3, 0, oscMix3, 0);
AudioConnection patchCord4(waveform4, 0, oscMix4, 0);
AudioConnection patchCord5(waveform5, 0, oscMix5, 0);
AudioConnection patchCord6(waveform6, 0, oscMix6, 0);
AudioConnection patchCord7(detune1, 0, oscMix1, 1);
AudioConnection patchCord8(detune2, 0, oscMix2, 1);
AudioConnection patchCord9(detune3, 0, oscMix3, 1);
AudioConnection patchCord10(detune4, 0, oscMix4, 1);
AudioConnection patchCord11(detune5, 0, oscMix5, 1);
AudioConnection patchCord12(detune6, 0, oscMix6, 1);
AudioConnection patchCordOscMix1(oscMix1, envelope1);
AudioConnection patchCordOscMix2(oscMix2, envelope2);
AudioConnection patchCordOscMix3(oscMix3, envelope3);
AudioConnection patchCordOscMix4(oscMix4, envelope4);
AudioConnection patchCordOscMix5(oscMix5, envelope5);
AudioConnection patchCordOscMix6(oscMix6, envelope6);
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
AudioConnection patchCord25(amp1, reverbSend);
AudioConnection patchCord26(reverbSend, freeverb1);
AudioConnection patchCord27(amp1, 0, outMix, 0);
AudioConnection patchCord28(freeverb1, 0, outMix, 1);
AudioConnection patchCord29(outMix, fft1024_1);
AudioConnection patchCord30(outMix, 0, i2s1, 0);
AudioConnection patchCord31(outMix, 0, i2s1, 1);
AudioConnection patchCord32(outMix, 0, usb1, 0);
AudioConnection patchCord33(outMix, 0, usb1, 1);
AudioRecordQueue scopeQueue;
AudioConnection patchCord34(outMix, 0, scopeQueue, 0);
AudioControlSGTL5000 sgtl5000_1; // xy=300.5,404
// GUItool: end automatically generated code

#define ENCODER_ADDR 0x36
#define ENCODER_SWITCH_PIN 24 // seesaw pin wired to the encoder's push switch

Adafruit_seesaw encoder(&Wire1);
bool encoderReady = false;
int32_t lastEncoderPosition = 0;

struct WaveShape
{
  const char *name;
  short type;
};

const WaveShape waveShapes[] = {
    {"Square", WAVEFORM_SQUARE},
    {"Saw", WAVEFORM_SAWTOOTH},
    {"Tri", WAVEFORM_TRIANGLE},
    {"Sine", WAVEFORM_SINE},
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

int wrapIndex(int index, int count)
{
  return (index % count + count) % count;
}

// Returns how many detents the encoder has turned since the last call.
int32_t pollEncoder()
{
  if (!encoderReady)
  {
    return 0;
  }

  const int32_t position = encoder.getEncoderPosition();
  const int32_t delta = position - lastEncoderPosition;
  lastEncoderPosition = position;
  return delta;
}

enum class ButtonEvent
{
  None,
  Pressed,
  Released,
};

// Reports each debounced press and release of the encoder's push switch.
ButtonEvent pollEncoderButton()
{
  if (!encoderReady)
  {
    return ButtonEvent::None;
  }

  static bool wasPressed = false;
  static uint32_t lastChangeMs = 0;

  const bool pressed = !encoder.digitalRead(ENCODER_SWITCH_PIN);
  if (pressed != wasPressed && millis() - lastChangeMs > 30)
  {
    wasPressed = pressed;
    lastChangeMs = millis();
    return pressed ? ButtonEvent::Pressed : ButtonEvent::Released;
  }
  return ButtonEvent::None;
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

struct ControlDef
{
  int pin;
  uint8_t midiCC;
};

// Order: S1-S4, P1-P4.
const ControlDef controlDefs[NUM_CONTROLS] = {
    {A13, 5},
    {A12, 6},
    {A11, 7},
    {A10, 8},
    {A17, 1},
    {A16, 2},
    {A15, 3},
    {A14, 4}};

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
ControlChangeState controlStates[NUM_CONTROLS] = {};

// Returns the index (S1-S4, P1-P4) of the control that moved the most, or SCREEN_CONTROL_NONE.
// The first reading of each control just records it, so startup doesn't count as a move.
int updateChangedControls(const float controls[NUM_CONTROLS])
{
  int changedIndex = SCREEN_CONTROL_NONE;
  float largestDelta = 0.0f;
  for (int i = 0; i < NUM_CONTROLS; ++i)
  {
    if (!controlStates[i].initialized)
    {
      controlStates[i].lastValue = controls[i];
      controlStates[i].initialized = true;
      continue;
    }

    const float delta = fabsf(controls[i] - controlStates[i].lastValue);
    if (delta > 0.01f)
    {
      controlStates[i].lastValue = controls[i];
      if (changedIndex == SCREEN_CONTROL_NONE || delta > largestDelta)
      {
        changedIndex = i;
        largestDelta = delta;
      }
    }
  }
  return changedIndex;
}

// Pickup: after a knob is assigned, its position won't match its new param's value, so the param
// ignores the knob until the knob reaches the value. That way nothing jumps.
constexpr float PICKUP_WINDOW = 0.02f;

bool controlPickedUp[NUM_CONTROLS] = {true, true, true, true, true, true, true, true};
float controlLastReading[NUM_CONTROLS] = {};

void updateParamFromControl(int control, float reading)
{
  const int param = controlParam[control];
  if (!controlPickedUp[control])
  {
    const float target = paramValues[param];
    const bool crossed = (controlLastReading[control] - target) * (reading - target) <= 0.0f;
    if (!crossed && fabsf(reading - target) > PICKUP_WINDOW)
    {
      return;
    }
    controlPickedUp[control] = true;
  }

  paramValues[param] = reading;
}

// Which way control has to move to pick up its param: 1 up, -1 down, 0 if it already has.
int pickupHint(int control, float reading)
{
  if (control < 0 || control >= NUM_CONTROLS || controlPickedUp[control])
  {
    return 0;
  }
  return paramValues[controlParam[control]] > reading ? 1 : -1;
}

// Assigning a knob: hold the encoder button and move a knob to pick it, then turn the encoder
// to choose its param and tap to confirm. The picked knob changes nothing until then. Params
// another knob already drives are skipped.
enum class AssignState
{
  Idle,
  Holding,   // button down, waiting for a knob to move
  Selecting, // knob picked, encoder chooses its param
};

constexpr uint32_t ASSIGN_HOLD_MS = 300;      // a press longer than this is a hold, not a tap
constexpr uint32_t ASSIGN_TIMEOUT_MS = 10000; // Selecting cancels after this long without input

AssignState assignState = AssignState::Idle;
int assignControl = SCREEN_CONTROL_NONE;
int assignParam = 0;
bool assignHoldReleased = false; // the release that ends the picking hold doesn't confirm
uint32_t assignChangedMs = 0;    // when the button went down (Holding) or the last input (Selecting)

// Moves param by steps, skipping params another control drives. control's own param is never
// skipped, so this always lands somewhere.
int stepParam(int param, int32_t steps, int control)
{
  const int direction = steps > 0 ? 1 : -1;
  for (int32_t n = abs(steps); n > 0; --n)
  {
    do
    {
      param = wrapIndex(param + direction, NUM_PARAMS);
    } while (controlOwningParam(param, control) >= 0);
  }
  return param;
}

// Returns true if the button was tapped and the screen should toggle.
bool updateAssign(ButtonEvent button, int32_t encoderDelta, int changedControl)
{
  const uint32_t now = millis();
  switch (assignState)
  {
  case AssignState::Idle:
    if (button == ButtonEvent::Pressed)
    {
      assignState = AssignState::Holding;
      assignChangedMs = now;
    }
    return false;

  case AssignState::Holding:
    if (changedControl != SCREEN_CONTROL_NONE)
    {
      assignState = AssignState::Selecting;
      assignControl = changedControl;
      assignParam = controlParam[changedControl];
      assignHoldReleased = false;
      assignChangedMs = now;
    }
    else if (button == ButtonEvent::Released)
    {
      assignState = AssignState::Idle;
      return now - assignChangedMs < ASSIGN_HOLD_MS;
    }
    return false;

  case AssignState::Selecting:
    if (encoderDelta != 0)
    {
      assignParam = stepParam(assignParam, encoderDelta, assignControl);
      assignChangedMs = now;
    }

    if (button == ButtonEvent::Released && assignHoldReleased)
    {
      controlParam[assignControl] = assignParam;
      controlPickedUp[assignControl] = false;
      assignState = AssignState::Idle;
    }
    else if (button != ButtonEvent::None)
    {
      assignHoldReleased = assignHoldReleased || button == ButtonEvent::Released;
      assignChangedMs = now;
    }
    else if (now - assignChangedMs >= ASSIGN_TIMEOUT_MS)
    {
      // The knob may have moved while it was being picked.
      controlPickedUp[assignControl] = false;
      assignState = AssignState::Idle;
    }
    return false;
  }
  return false;
}

// While holding, no knob changes anything (the first one to move gets picked); while selecting,
// only the picked knob is held back.
bool controlDrivesParam(int control)
{
  switch (assignState)
  {
  case AssignState::Holding:
    return false;
  case AssignState::Selecting:
    return control != assignControl;
  default:
    return true;
  }
}

AssignReadout assignReadout()
{
  AssignReadout readout = {false, SCREEN_CONTROL_NONE, 0};
  if (assignState == AssignState::Holding)
  {
    readout.active = millis() - assignChangedMs >= ASSIGN_HOLD_MS;
  }
  else if (assignState == AssignState::Selecting)
  {
    readout.active = true;
    readout.control = assignControl;
    readout.param = assignParam;
  }
  return readout;
}

// Freeverb's comb filters ring louder as room size (feedback) goes up, and with several notes
// held they saturate inside the effect and crackle. Scale the send into the reverb by the combs'
// power gain so the level stays roughly constant across the room-size range.
constexpr float REVERB_SEND_GAIN = 1.0f;
constexpr float REVERB_MIN_ROOM = 0.05f;

float reverbCombFeedback(float room)
{
  // Mirrors AudioEffectFreeverb::roomsize().
  return (constrain(room, 0.0f, 1.0f) * 9175.04f + 22937.0f) / 32768.0f;
}

float reverbSendGain(float room)
{
  const float g = reverbCombFeedback(room);
  const float g0 = reverbCombFeedback(REVERB_MIN_ROOM);
  return REVERB_SEND_GAIN * sqrtf((1.0f - g * g) / (1.0f - g0 * g0));
}

AudioMixer4 *const oscMixes[] = {&oscMix1, &oscMix2, &oscMix3, &oscMix4, &oscMix5, &oscMix6};

// Osc 2 Tune in semitones, with hysteresis so a knob resting on a boundary doesn't flip between
// two pitches. The screen rounds plainly, so right at a boundary it can be one off.
int osc2Semitones(float value)
{
  static int current = 0;
  const float target = value * 2.0f * OSC2_TUNE_RANGE - OSC2_TUNE_RANGE;
  if (fabsf(target - current) > 0.6f)
  {
    current = osc2SemitonesFromParam(value);
  }
  return current;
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
  paramsBegin();

  if (encoder.begin(ENCODER_ADDR))
  {
    encoderReady = true;
    lastEncoderPosition = encoder.getEncoderPosition();
    encoder.pinMode(ENCODER_SWITCH_PIN, INPUT_PULLUP);
    Serial.println("Encoder initialized");
  }
  else
  {
    Serial.print("Encoder init failed at 0x");
    Serial.println(ENCODER_ADDR, HEX);
  }

  if (!screenBegin())
  {
    return;
  }

  sgtl5000_1.enable();
  // The headphone amp sits at 0dB; the Volume param works through the DAC, which ramps smoothly.
  sgtl5000_1.volume(0.8f);
  sgtl5000_1.dacVolumeRamp();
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
    detuneOscillators[i]->amplitude(0.24f); // matches the primary; Osc Mix balances them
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
  reverbSend.gain(0.0f);
  freeverb1.roomsize(REVERB_MIN_ROOM);
  freeverb1.damping(0.25f);
}

void loop()
{
  float controls[NUM_CONTROLS];
  for (int i = 0; i < NUM_CONTROLS; ++i)
  {
    controls[i] = readPotNorm(controlDefs[i].pin);
    sendMidiCCIfChanged(controlDefs[i].midiCC, controls[i]);
  }

  const ButtonEvent button = pollEncoderButton();
  const int32_t encoderDelta = pollEncoder();
  const int changedControl = updateChangedControls(controls);
  const bool toggleScreen = updateAssign(button, encoderDelta, changedControl);

  // Outside assign mode the encoder cycles the wave combo.
  bool waveChanged = false;
  if (assignState == AssignState::Idle && encoderDelta != 0)
  {
    waveComboIndex = wrapIndex(waveComboIndex + encoderDelta, NUM_WAVE_COMBOS);
    applyWaveCombo(waveComboIndex);
    waveChanged = true;
  }

  for (int i = 0; i < NUM_CONTROLS; ++i)
  {
    if (controlDrivesParam(i))
    {
      updateParamFromControl(i, controls[i]);
    }
    controlLastReading[i] = controls[i];
  }

  float cutoff = cutoffHzFromParam(paramValues[PARAM_CUTOFF]);
  float resonance = resonanceFromParam(paramValues[PARAM_RESONANCE]);
  float reverbMix = reverbMixFromParam(paramValues[PARAM_REVERB]);
  float room = REVERB_MIN_ROOM + (reverbMix * 0.90f);
  float octaveShift = octaveShiftFromSlider(paramValues[PARAM_OCTAVE]);
  float osc2Ratio = powf(2.0f, osc2Semitones(paramValues[PARAM_OSC2_TUNE]) / 12.0f) *
                    detuneRatioFromParam(paramValues[PARAM_DETUNE]);

  const float osc2Level = osc2LevelFromParam(paramValues[PARAM_OSC_MIX]);
  for (AudioMixer4 *mix : oscMixes)
  {
    mix->gain(0, 1.0f - osc2Level);
    mix->gain(1, osc2Level);
  }

  static float lfoPhase = 0.0f;
  float lfoValue = 0.0f;
  float lfoSpeed = lfoHzFromParam(paramValues[PARAM_LFO_RATE]);

  if (lfoSpeed <= 0.0f)
  {
    lfoPhase = 0.0f;
    lfoValue = 0.0f;
    sine1.amplitude(0.0f);
  }
  else
  {
    lfoPhase += (2.0f * PI / 60.0f) * lfoSpeed;
    lfoValue = sinf(lfoPhase);
    sine1.frequency(lfoSpeed);
    sine1.amplitude(0.04f);
  }

  filter1.frequency(cutoff);
  filter1.resonance(resonance);
  filter1.octaveControl(4.0f);
  freeverb1.roomsize(room);
  reverbSend.gain(reverbMix > 0.0f ? reverbSendGain(room) : 0.0f);
  outMix.gain(0, 1.0f - (0.5f * reverbMix));
  outMix.gain(1, reverbMix);

  // Each call is a few I2C transfers, so ignore single-step jitter from the knob.
  static int lastVolumeStep = -1;
  const int volumeStep = dacVolumeStepFromParam(paramValues[PARAM_VOLUME]);
  if (lastVolumeStep < 0 || abs(volumeStep - lastVolumeStep) >= 2 || (volumeStep == 0) != (lastVolumeStep == 0))
  {
    lastVolumeStep = volumeStep;
    sgtl5000_1.dacVolume(static_cast<float>(volumeStep) / DAC_VOLUME_MAX_STEP);
  }

  float attackMs = attackMsFromParam(paramValues[PARAM_ATTACK]);
  float decayMs = decayMsFromParam(paramValues[PARAM_DECAY]);
  float sustainLevel = sustainLevelFromParam(paramValues[PARAM_SUSTAIN]);
  float releaseMs = releaseMsFromParam(paramValues[PARAM_RELEASE]);

  const WaveCombo &combo = waveCombos[waveComboIndex];
  const WaveReadout wave = {waveShapes[combo.primary].name, waveShapes[combo.primary].type,
                            waveShapes[combo.detune].name, waveShapes[combo.detune].type};
  const int hint = pickupHint(changedControl, changedControl >= 0 ? controls[changedControl] : 0.0f);
  screenUpdate(toggleScreen, waveChanged ? SCREEN_CONTROL_WAVE : changedControl, hint, wave, assignReadout());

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

      oscillators[i]->frequency(freq);
      oscillators[i]->pulseWidth(pulseA);

      detuneOscillators[i]->frequency(freq * osc2Ratio);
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
      startVoice(voiceIndex, static_cast<int>(k), octaveShift, osc2Ratio);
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