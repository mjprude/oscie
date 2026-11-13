#include "params.h"


float paramValues[NUM_PARAMS] = {};

const char *const controlNames[NUM_CONTROLS] = {
    "S1", "S2", "S3", "S4", "Pot1", "Pot2", "Pot3", "Pot4"};

const int defaultControlParam[NUM_CONTROLS] = {
    PARAM_ATTACK, PARAM_DECAY, PARAM_RELEASE, PARAM_OCTAVE,
    PARAM_CUTOFF, PARAM_RESONANCE, PARAM_REVERB, PARAM_LFO_RATE};

int controlParam[NUM_CONTROLS] = {};

const LfoDestDef lfoDestDefs[NUM_LFO_DESTS] = {
    {"None", "none"},
    {"Cutoff", "cutoff"},
    {"Pitch", "pitch"},
    {"Osc2 Pitch", "osc2_pitch"},
    {"Amplitude", "amplitude"},
    {"Osc Mix", "osc_mix"},
    {"Resonance", "resonance"},
};

// The LFO started out hard-wired to the filter cutoff.
const int defaultLfoTargets[NUM_LFO_TARGETS] = {LFO_DEST_CUTOFF, LFO_DEST_NONE};
int lfoTargets[NUM_LFO_TARGETS] = {};

int lfoDestFromKey(const char *key)
{
  for (int i = 0; i < NUM_LFO_DESTS; ++i)
  {
    if (strcmp(lfoDestDefs[i].key, key) == 0)
    {
      return i;
    }
  }
  return LFO_DEST_NONE;
}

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

float octaveShiftFromParam(float value)
{
  return (value * 4.0f) - 2.0f;
}

float cutoffHzFromParam(float value)
{
  return 220.0f + (value * 4800.0f);
}

// The filter only accepts Q from 0.7 to 5.0 (AudioFilterStateVariable::resonance() clamps the
// rest), so the knob covers exactly that.
constexpr float RESONANCE_MIN = 0.7f;
constexpr float RESONANCE_MAX = 5.0f;

float resonanceFromParam(float value)
{
  return RESONANCE_MIN + value * (RESONANCE_MAX - RESONANCE_MIN);
}

float filterEnvOctavesFromParam(float value)
{
  return value * FILTER_ENV_OCTAVES;
}

// Unlike the amp envelope, the filter's sustain can go all the way to 0 or 1.
float filterSustainLevelFromParam(float value)
{
  return value;
}

// Bottom of the range is fully dry; above that, the reverb raises both room size and wet level.
float reverbMixFromParam(float value)
{
  return (value <= 0.01f) ? 0.0f : value;
}

// The LFO rate sweeps exponentially from LFO_MIN_HZ to LFO_MAX_HZ, so equal turns of the knob
// multiply the rate by the same amount. paramFromLfoHz() inverts this from the same constants.
constexpr float LFO_MIN_HZ = 0.05f;
constexpr float LFO_MAX_HZ = 80.0f;

// Exponential, so short delays get as much of the knob as long ones.
float delayMsFromParam(float value)
{
  return DELAY_MIN_MS * powf(DELAY_MAX_MS / DELAY_MIN_MS, value);
}

// Bottom of the range is off, like the reverb.
float delayMixFromParam(float value)
{
  return (value <= 0.01f) ? 0.0f : value;
}

float delayFeedbackFromParam(float value)
{
  return value * DELAY_MAX_FEEDBACK;
}

float lfoHzFromParam(float value)
{
  return (value <= 0.01f) ? 0.0f : LFO_MIN_HZ * powf(LFO_MAX_HZ / LFO_MIN_HZ, value);
}

float lfoDepthFromParam(float value)
{
  return value;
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
  formatValue(buf, len, octaveShiftFromParam(value), 2, "", true);
}

void formatFilterEnvAmount(char *buf, size_t len, float value)
{
  formatValue(buf, len, filterEnvOctavesFromParam(value), 1, "oct", true);
}

void formatFilterSustain(char *buf, size_t len, float value)
{
  formatValue(buf, len, filterSustainLevelFromParam(value), 2, "");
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

void formatLfoAmount(char *buf, size_t len, float value)
{
  formatValue(buf, len, lfoDepthFromParam(value) * 100.0f, 0, "%");
}

void formatDelayTime(char *buf, size_t len, float value)
{
  formatValue(buf, len, delayMsFromParam(value), 0, "ms");
}

void formatDelayMix(char *buf, size_t len, float value)
{
  const float mix = delayMixFromParam(value);
  if (mix > 0.0f)
  {
    formatValue(buf, len, mix * 100.0f, 0, "%");
  }
  else
  {
    snprintf(buf, len, "off");
  }
}

void formatDelayFeedback(char *buf, size_t len, float value)
{
  formatValue(buf, len, delayFeedbackFromParam(value) * 100.0f, 0, "%");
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

// Inverses of the *FromParam helpers, for loading patches. Where the bottom of a range means
// "off", any value above off maps to just above it, so it stays on.
constexpr float JUST_ABOVE_OFF = 0.011f;

float paramFromAttackMs(float ms)
{
  return (ms - 1.0f) / 1000.0f;
}

float paramFromDecayMs(float ms)
{
  return (ms - 10.0f) / 1000.0f;
}

float paramFromSustainLevel(float level)
{
  return (level - 0.05f) / 0.90f;
}

float paramFromReleaseMs(float ms)
{
  return (ms - 10.0f) / 5000.0f;
}

float paramFromCutoffHz(float hz)
{
  return (hz - 220.0f) / 4800.0f;
}

float paramFromResonance(float resonance)
{
  return (resonance - RESONANCE_MIN) / (RESONANCE_MAX - RESONANCE_MIN);
}

float paramFromFilterEnvOctaves(float octaves)
{
  return octaves / FILTER_ENV_OCTAVES;
}

float paramFromFilterSustainLevel(float level)
{
  return level;
}

float paramFromOctaveShift(float octaves)
{
  return (octaves + 2.0f) / 4.0f;
}

float paramFromOsc2Level(float level)
{
  return level;
}

float osc2SemitonesFloatFromParam(float value)
{
  return static_cast<float>(osc2SemitonesFromParam(value));
}

float paramFromOsc2Semitones(float semitones)
{
  return (semitones + OSC2_TUNE_RANGE) / (2.0f * OSC2_TUNE_RANGE);
}

float detuneCentsFromParam(float value)
{
  return 1200.0f * log2f(detuneRatioFromParam(value));
}

float paramFromDetuneCents(float cents)
{
  return cents / 100.0f;
}

float paramFromLfoHz(float hz)
{
  return (hz <= 0.0f) ? 0.0f : max(logf(hz / LFO_MIN_HZ) / logf(LFO_MAX_HZ / LFO_MIN_HZ), JUST_ABOVE_OFF);
}

float lfoDepthPercentFromParam(float value)
{
  return lfoDepthFromParam(value) * 100.0f;
}

float paramFromLfoDepthPercent(float percent)
{
  return percent / 100.0f;
}

float paramFromDelayMs(float ms)
{
  return logf(ms / DELAY_MIN_MS) / logf(DELAY_MAX_MS / DELAY_MIN_MS);
}

float paramFromDelayMix(float mix)
{
  return (mix <= 0.0f) ? 0.0f : max(mix, JUST_ABOVE_OFF);
}

float delayFeedbackPercentFromParam(float value)
{
  return delayFeedbackFromParam(value) * 100.0f;
}

float paramFromDelayFeedbackPercent(float percent)
{
  return percent / 100.0f / DELAY_MAX_FEEDBACK;
}

float paramFromReverbMix(float mix)
{
  return (mix <= 0.0f) ? 0.0f : max(mix, JUST_ABOVE_OFF);
}

float identity(float value)
{
  return value;
}

const char *const sectionNames[NUM_SECTIONS] = {
    "Envelope", "Filter", "Oscillators", "LFO", "Effects", "Output"};

// Defaults match the startup values the synth used before params existed. The filter envelope
// defaults to no amount, so it changes nothing until it's turned up.
const ParamDef paramDefs[NUM_PARAMS] = {
    {"Attack", "Atk", "AMP-ATK", "AMP\nATTACK", "attack", SECTION_ENVELOPE, 0.004f, // 5ms
     attackMsFromParam, paramFromAttackMs, formatAttack},
    {"Decay", "Dec", "AMP-DEC", "AMP\nDECAY", "decay", SECTION_ENVELOPE, 0.07f, // 80ms
     decayMsFromParam, paramFromDecayMs, formatDecay},
    {"Sustain", "Sus", "AMP-SUS", "AMP\nSUSTAIN", "sustain", SECTION_ENVELOPE, 0.667f, // 0.65
     sustainLevelFromParam, paramFromSustainLevel, formatSustain},
    {"Release", "Rel", "AMP-REL", "AMP\nRELEASE", "release", SECTION_ENVELOPE, 0.038f, // 200ms
     releaseMsFromParam, paramFromReleaseMs, formatRelease},

    {"Cutoff", "Cut", "FILT-CUT", "FILTER\nCUTOFF", "cutoff", SECTION_FILTER, 0.204f, // 1200Hz
     cutoffHzFromParam, paramFromCutoffHz, formatCutoff},
    {"Resonance", "Res", "FILT-RES", "FILTER\nRESO", "resonance", SECTION_FILTER, 0.093f, // 1.1
     resonanceFromParam, paramFromResonance, formatResonance},
    {"Env Amount", "FEn", "FILT-ENV", "FILTER\nENV AMT", "filter_env_amount", SECTION_FILTER, 0.0f, // off
     filterEnvOctavesFromParam, paramFromFilterEnvOctaves, formatFilterEnvAmount},
    {"Attack", "FAt", "FILT-ATK", "FILTER\nATTACK", "filter_attack", SECTION_FILTER, 0.004f, // 5ms
     attackMsFromParam, paramFromAttackMs, formatAttack},
    {"Decay", "FDe", "FILT-DEC", "FILTER\nDECAY", "filter_decay", SECTION_FILTER, 0.2f, // 210ms
     decayMsFromParam, paramFromDecayMs, formatDecay},
    {"Sustain", "FSu", "FILT-SUS", "FILTER\nSUSTAIN", "filter_sustain", SECTION_FILTER, 0.5f, // 0.5
     filterSustainLevelFromParam, paramFromFilterSustainLevel, formatFilterSustain},
    {"Release", "FRe", "FILT-REL", "FILTER\nRELEASE", "filter_release", SECTION_FILTER, 0.038f, // 200ms
     releaseMsFromParam, paramFromReleaseMs, formatRelease},

    {"Octave", "Oct", "OSC-OCTAVE", "OSC\nOCTAVE", "octave", SECTION_OSCILLATORS, 0.5f, // no shift
     octaveShiftFromParam, paramFromOctaveShift, formatOctave},
    {"Osc Mix", "Mix", "OSC-MIX", "OSC\nMIX", "osc_mix", SECTION_OSCILLATORS, 0.4f, // 60/40
     osc2LevelFromParam, paramFromOsc2Level, formatOscMix},
    {"Osc 2 Tune", "Tun", "OSC2-TUNE", "OSC 2\nTUNE", "osc2_tune", SECTION_OSCILLATORS, 0.5f, // unison
     osc2SemitonesFloatFromParam, paramFromOsc2Semitones, formatOsc2Tune},
    {"Detune", "Det", "OSC-DETUNE", "OSC\nDETUNE", "detune", SECTION_OSCILLATORS, 0.03f, // 3 cents
     detuneCentsFromParam, paramFromDetuneCents, formatDetune},

    {"Rate", "LFO", "LFO-RATE", "LFO\nRATE", "lfo_rate", SECTION_LFO, 0.0f, // off
     lfoHzFromParam, paramFromLfoHz, formatLfoRate},
    // A new key since it changed from octaves to percent. 5% on the cutoff is 0.15 octave, close
    // to the old fixed depth of 0.16.
    {"Amount", "LAm", "LFO-AMOUNT", "LFO\nAMOUNT", "lfo_depth", SECTION_LFO, 0.05f,
     lfoDepthPercentFromParam, paramFromLfoDepthPercent, formatLfoAmount},

    {"Reverb", "Rvb", "REVERB-MIX", "REVERB\nMIX", "reverb", SECTION_EFFECTS, 0.0f, // off
     reverbMixFromParam, paramFromReverbMix, formatReverb},
    {"Delay Time", "DlT", "DELAY-TIME", "DELAY\nTIME", "delay_time", SECTION_EFFECTS, 0.692f, // 300ms
     delayMsFromParam, paramFromDelayMs, formatDelayTime},
    {"Delay Mix", "DlM", "DELAY-MIX", "DELAY\nMIX", "delay_mix", SECTION_EFFECTS, 0.0f, // off
     delayMixFromParam, paramFromDelayMix, formatDelayMix},
    {"Delay Fdbk", "DlF", "DELAY-FDBK", "DELAY\nFDBK", "delay_feedback", SECTION_EFFECTS, 0.444f, // 40%, the old fixed amount
     delayFeedbackPercentFromParam, paramFromDelayFeedbackPercent, formatDelayFeedback},

    // Not saved in patches, so it needs no unit conversion.
    {"Volume", "Vol", "VOLUME", "OUTPUT\nVOLUME", "volume", SECTION_OUTPUT, 0.792f, // -10dB
     identity, identity, formatVolume, false},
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
  for (int i = 0; i < NUM_LFO_TARGETS; ++i)
  {
    lfoTargets[i] = defaultLfoTargets[i];
  }
}
