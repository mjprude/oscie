#include "params.h"

#include "audio_helpers.h"

float paramValues[NUM_PARAMS] = {};

const char *const controlNames[NUM_CONTROLS] = {
    "S1", "S2", "S3", "S4", "Pot1", "Pot2", "Pot3", "Pot4"};

const int defaultControlParam[NUM_CONTROLS] = {
    PARAM_ATTACK, PARAM_DECAY, PARAM_RELEASE, PARAM_OCTAVE,
    PARAM_CUTOFF, PARAM_RESONANCE, PARAM_REVERB, PARAM_LFO_RATE};

int controlParam[NUM_CONTROLS] = {};

int controlOwningParam(int param, int exceptControl)
{
  for (int i = 0; i < NUM_CONTROLS; ++i)
  {
    if (i != exceptControl && controlParam[i] == param)
    {
      return i;
    }
  }
  return -1;
}

float attackMsFromParam(float value)
{
  return 1.0f + (value * 1000.0f);
}

float decayMsFromParam(float value)
{
  return 10.0f + (value * 1000.0f);
}

float sustainLevelFromParam(float value)
{
  return 0.05f + (value * 0.90f);
}

float releaseMsFromParam(float value)
{
  return 10.0f + (value * 5000.0f);
}

float cutoffHzFromParam(float value)
{
  return 220.0f + (value * 4800.0f);
}

float resonanceFromParam(float value)
{
  return 0.5f + (value * 8.0f);
}

// Bottom of the range is fully dry; above that, the reverb raises both room size and wet level.
float reverbMixFromParam(float value)
{
  return (value <= 0.01f) ? 0.0f : value;
}

float lfoHzFromParam(float value)
{
  return (value <= 0.01f) ? 0.0f : 0.10f + (value * 4.0f);
}

// 0 to 100 cents.
float detuneRatioFromParam(float value)
{
  return powf(2.0f, (value * 100.0f) / 1200.0f);
}

// Crossfade between the oscillators, so the pair never peaks above one oscillator at full level.
float osc2LevelFromParam(float value)
{
  return value;
}

// -19 to +19 semitones.
int osc2SemitonesFromParam(float value)
{
  return static_cast<int>(lroundf(value * 2.0f * OSC2_TUNE_RANGE)) - OSC2_TUNE_RANGE;
}

// -48dB to 0dB across the knob, with mute at the very bottom.
int dacVolumeStepFromParam(float value)
{
  constexpr int RANGE_STEPS = 96;
  if (value <= 0.01f)
  {
    return 0;
  }
  return DAC_VOLUME_MAX_STEP - RANGE_STEPS + static_cast<int>(value * RANGE_STEPS + 0.5f);
}

void formatValue(char *buf, size_t len, float value, int decimals, const char *unit, bool showSign = false)
{
  char number[16];
  dtostrf(value, 0, decimals, number);
  snprintf(buf, len, "%s%s%s", (showSign && value >= 0.0f) ? "+" : "", number, unit);
}

void formatAttack(char *buf, size_t len, float value)
{
  formatValue(buf, len, attackMsFromParam(value), 0, "ms");
}

void formatDecay(char *buf, size_t len, float value)
{
  formatValue(buf, len, decayMsFromParam(value), 0, "ms");
}

void formatSustain(char *buf, size_t len, float value)
{
  formatValue(buf, len, sustainLevelFromParam(value), 2, "");
}

void formatRelease(char *buf, size_t len, float value)
{
  formatValue(buf, len, releaseMsFromParam(value), 0, "ms");
}

void formatOctave(char *buf, size_t len, float value)
{
  formatValue(buf, len, octaveShiftFromSlider(value), 2, "", true);
}

void formatCutoff(char *buf, size_t len, float value)
{
  formatValue(buf, len, cutoffHzFromParam(value), 0, "Hz");
}

void formatResonance(char *buf, size_t len, float value)
{
  formatValue(buf, len, resonanceFromParam(value), 2, "");
}

void formatReverb(char *buf, size_t len, float value)
{
  const float mix = reverbMixFromParam(value);
  if (mix > 0.0f)
  {
    formatValue(buf, len, mix * 100.0f, 0, "%");
  }
  else
  {
    snprintf(buf, len, "off");
  }
}

void formatLfoRate(char *buf, size_t len, float value)
{
  const float hz = lfoHzFromParam(value);
  if (hz > 0.0f)
  {
    formatValue(buf, len, hz, 2, "Hz");
  }
  else
  {
    snprintf(buf, len, "off");
  }
}

void formatDetune(char *buf, size_t len, float value)
{
  const float cents = 1200.0f * log2f(detuneRatioFromParam(value));
  formatValue(buf, len, cents, 1, "c");
}

void formatVolume(char *buf, size_t len, float value)
{
  const int step = dacVolumeStepFromParam(value);
  if (step == 0)
  {
    snprintf(buf, len, "mute");
    return;
  }
  formatValue(buf, len, -0.5f * (DAC_VOLUME_MAX_STEP - step), 1, "dB");
}

void formatOscMix(char *buf, size_t len, float value)
{
  const int osc2 = static_cast<int>(lroundf(osc2LevelFromParam(value) * 100.0f));
  snprintf(buf, len, "%d/%d", 100 - osc2, osc2);
}

// Interval names by semitone, up to an octave and a fifth.
const char *const intervalNames[OSC2_TUNE_RANGE + 1] = {
    "Unison", "m2", "M2", "m3", "M3", "P4", "TT", "P5", "m6", "M6", "m7", "M7", "Oct",
    "m9", "M9", "m10", "M10", "P11", "A11", "P12"};

// "+P5" for a fifth up, "-P5" for a fifth down.
void formatOsc2Tune(char *buf, size_t len, float value)
{
  const int semitones = osc2SemitonesFromParam(value);
  if (semitones == 0)
  {
    snprintf(buf, len, "%s", intervalNames[0]);
    return;
  }
  snprintf(buf, len, "%c%s", semitones > 0 ? '+' : '-', intervalNames[abs(semitones)]);
}

// Defaults match the startup values the synth used before params existed.
const ParamDef paramDefs[NUM_PARAMS] = {
    {"Attack", "Atk", "attack", 0.004f, formatAttack},           // 5ms
    {"Decay", "Dec", "decay", 0.07f, formatDecay},               // 80ms
    {"Sustain", "Sus", "sustain", 0.667f, formatSustain},        // 0.65
    {"Release", "Rel", "release", 0.038f, formatRelease},        // 200ms
    {"Octave", "Oct", "octave", 0.5f, formatOctave},             // no shift
    {"Cutoff", "Cut", "cutoff", 0.204f, formatCutoff},           // 1200Hz
    {"Resonance", "Res", "resonance", 0.075f, formatResonance},  // 1.1
    {"Reverb", "Rvb", "reverb", 0.0f, formatReverb},             // off
    {"LFO Rate", "LFO", "lfo_rate", 0.0f, formatLfoRate},        // off
    {"Detune", "Det", "detune", 0.03f, formatDetune},            // 3 cents, a slow beat
    {"Osc Mix", "Mix", "osc_mix", 0.4f, formatOscMix},           // 60/40, the balance before this was a param
    {"Osc 2 Tune", "Tun", "osc2_tune", 0.5f, formatOsc2Tune},    // unison
    {"Volume", "Vol", "volume", 0.792f, formatVolume, false},    // -10dB
};

void paramsBegin()
{
  for (int i = 0; i < NUM_PARAMS; ++i)
  {
    paramValues[i] = paramDefs[i].defaultValue;
  }
  for (int i = 0; i < NUM_CONTROLS; ++i)
  {
    controlParam[i] = defaultControlParam[i];
  }
}
