#include "params.h"

#include "defaults.h"

float paramValues[NUM_PARAMS] = {};

const char *const controlNames[NUM_CONTROLS] = {
    "S1", "S2", "S3", "S4", "Pot1", "Pot2", "Pot3", "Pot4"};

int controlParam[NUM_CONTROLS] = {};

const LfoDestDef lfoDestDefs[NUM_LFO_DESTS] = {
    {"None", "none"},
    {"Cutoff", "cutoff"},
    {"Pitch", "pitch"},
    {"Osc2 Pitch", "osc2_pitch"},
    {"Amplitude", "amplitude"},
    {"Osc Mix", "osc_mix"},
    {"Resonance", "resonance"},
    {"PWM", "pulse_width"},
    {"Saw Spread", "supersaw_spread"},
    {"Pan", "pan"},
    {"Noise", "noise"},
    {"Tone", "tone"},
    {"Filter Env", "filter_env_amount"},
    {"LFO2 Rate", "lfo2_rate"},
    {"LFO2 Amt", "lfo2_depth"},
};

int lfoTargets[NUM_LFOS][NUM_LFO_TARGETS] = {};

const LfoShapeDef lfoShapeDefs[NUM_LFO_SHAPES] = {
    {"Sine", "sine"},
    {"Tri", "triangle"},
    {"Sqr", "square"},
    {"Saw", "saw"},
};

int lfoShapes[NUM_LFOS] = {};

int lfoShapeFromKey(const char *key)
{
  for (int i = 0; i < NUM_LFO_SHAPES; ++i)
  {
    if (strcmp(lfoShapeDefs[i].key, key) == 0)
    {
      return i;
    }
  }
  return -1;
}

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

bool lfoCanTarget(int lfo, int dest)
{
  return lfo == 0 || (dest != LFO_DEST_LFO2_RATE && dest != LFO_DEST_LFO2_AMOUNT);
}

const DriveTypeDef driveTypeDefs[NUM_DRIVE_TYPES] = {
    {"Soft", "soft"},
    {"Asym", "asym"},
    {"Hard", "hard"},
    {"Fold", "fold"},
};

int driveTypeFromKey(const char *key)
{
  for (int i = 0; i < NUM_DRIVE_TYPES; ++i)
  {
    if (strcmp(driveTypeDefs[i].key, key) == 0)
    {
      return i;
    }
  }
  return -1;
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
  return ATTACK_MIN_MS + value * (ATTACK_MAX_MS - ATTACK_MIN_MS);
}

float decayMsFromParam(float value)
{
  return DECAY_MIN_MS + value * (DECAY_MAX_MS - DECAY_MIN_MS);
}

// The whole way, 0-1, for the amp and filter envelopes alike.
float sustainLevelFromParam(float value)
{
  return value;
}

float releaseMsFromParam(float value)
{
  return RELEASE_MIN_MS + value * (RELEASE_MAX_MS - RELEASE_MIN_MS);
}

int octavesFromParam(float value)
{
  return static_cast<int>(lroundf((value * 2.0f - 1.0f) * OCTAVE_RANGE));
}

int pitchSemitonesFromParam(float value)
{
  return static_cast<int>(lroundf((value * 2.0f - 1.0f) * PITCH_RANGE));
}

float bendOctavesFromParam(float value)
{
  return (value * 2.0f - 1.0f) * BEND_RANGE;
}

float cutoffHzFromParam(float value)
{
  return CUTOFF_MIN_HZ + value * (CUTOFF_MAX_HZ - CUTOFF_MIN_HZ);
}

float resonanceFromParam(float value)
{
  return RESONANCE_MIN + value * (RESONANCE_MAX - RESONANCE_MIN);
}

float filterEnvOctavesFromParam(float value)
{
  return value * FILTER_ENV_OCTAVES;
}

// Bottom of the range is fully dry and bypasses the reverb.
float reverbMixFromParam(float value)
{
  return (value <= 0.01f) ? 0.0f : value;
}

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

float detuneRatioFromParam(float value)
{
  return powf(2.0f, (value * DETUNE_MAX_CENTS) / 1200.0f);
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

// Mute at the very bottom, then half-dB steps.
int dacVolumeStepFromParam(float value)
{
  constexpr int RANGE_STEPS = static_cast<int>(VOLUME_RANGE_DB * 2.0f);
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
  formatValue(buf, len, octavesFromParam(value), 0, "", true);
}

void formatPitch(char *buf, size_t len, float value)
{
  formatValue(buf, len, pitchSemitonesFromParam(value), 0, "st", true);
}

void formatBend(char *buf, size_t len, float value)
{
  formatValue(buf, len, bendOctavesFromParam(value), 2, "", true);
}

void formatFilterEnvAmount(char *buf, size_t len, float value)
{
  formatValue(buf, len, filterEnvOctavesFromParam(value), 1, "oct", true);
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
  return (ms - ATTACK_MIN_MS) / (ATTACK_MAX_MS - ATTACK_MIN_MS);
}

float paramFromDecayMs(float ms)
{
  return (ms - DECAY_MIN_MS) / (DECAY_MAX_MS - DECAY_MIN_MS);
}

float paramFromSustainLevel(float level)
{
  return level;
}

float paramFromReleaseMs(float ms)
{
  return (ms - RELEASE_MIN_MS) / (RELEASE_MAX_MS - RELEASE_MIN_MS);
}

float paramFromCutoffHz(float hz)
{
  return (hz - CUTOFF_MIN_HZ) / (CUTOFF_MAX_HZ - CUTOFF_MIN_HZ);
}

float paramFromResonance(float resonance)
{
  return (resonance - RESONANCE_MIN) / (RESONANCE_MAX - RESONANCE_MIN);
}

float paramFromFilterEnvOctaves(float octaves)
{
  return octaves / FILTER_ENV_OCTAVES;
}

float octavesFloatFromParam(float value)
{
  return static_cast<float>(octavesFromParam(value));
}

float paramFromOctaves(float octaves)
{
  return (octaves / OCTAVE_RANGE + 1.0f) / 2.0f;
}

// Pitch keeps the "pitch" key from when it was smooth, so it's saved in octaves.
float pitchOctavesFromParam(float value)
{
  return pitchSemitonesFromParam(value) / 12.0f;
}

float paramFromPitchOctaves(float octaves)
{
  return (octaves * 12.0f / PITCH_RANGE + 1.0f) / 2.0f;
}

float paramFromBendOctaves(float octaves)
{
  return (octaves / BEND_RANGE + 1.0f) / 2.0f;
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
  return cents / DETUNE_MAX_CENTS;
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

float reverbRoomFromParam(float value)
{
  return value;
}

float paramFromReverbRoom(float room)
{
  return room;
}

void formatReverbRoom(char *buf, size_t len, float value)
{
  formatValue(buf, len, reverbRoomFromParam(value) * 100.0f, 0, "%");
}

float pulseWidthPercentFromParam(float value)
{
  return PULSE_WIDTH_MIN_PERCENT + value * (PULSE_WIDTH_MAX_PERCENT - PULSE_WIDTH_MIN_PERCENT);
}

float drivePercentFromParam(float value)
{
  return value * 100.0f;
}

float paramFromDrivePercent(float percent)
{
  return percent / 100.0f;
}

void formatDrive(char *buf, size_t len, float value)
{
  formatValue(buf, len, drivePercentFromParam(value), 0, "%");
}

// Exponential, like the cutoff.
float chorusHzFromParam(float value)
{
  if (value <= CHORUS_OFF_ZONE)
  {
    return 0.0f;
  }
  const float x = (value - CHORUS_OFF_ZONE) / (1.0f - CHORUS_OFF_ZONE);
  return CHORUS_MIN_HZ * powf(CHORUS_MAX_HZ / CHORUS_MIN_HZ, x);
}

float paramFromChorusHz(float hz)
{
  if (hz <= 0.0f)
  {
    return 0.0f;
  }
  const float x = constrain(logf(hz / CHORUS_MIN_HZ) / logf(CHORUS_MAX_HZ / CHORUS_MIN_HZ), 0.0f, 1.0f);
  // Just past the off zone at the slowest, so a slow chorus doesn't load as off.
  return max(CHORUS_OFF_ZONE + x * (1.0f - CHORUS_OFF_ZONE), CHORUS_OFF_ZONE + 0.001f);
}

void formatChorus(char *buf, size_t len, float value)
{
  const float hz = chorusHzFromParam(value);
  if (hz > 0.0f)
  {
    formatValue(buf, len, hz, 2, "Hz");
  }
  else
  {
    snprintf(buf, len, "off");
  }
}

float toneHzFromParam(float value)
{
  return TONE_MIN_HZ * powf(TONE_MAX_HZ / TONE_MIN_HZ, value);
}

float paramFromToneHz(float hz)
{
  return logf(hz / TONE_MIN_HZ) / logf(TONE_MAX_HZ / TONE_MIN_HZ);
}

void formatTone(char *buf, size_t len, float value)
{
  formatValue(buf, len, toneHzFromParam(value), 0, "Hz");
}

float paramFromPulseWidthPercent(float percent)
{
  return (percent - PULSE_WIDTH_MIN_PERCENT) / (PULSE_WIDTH_MAX_PERCENT - PULSE_WIDTH_MIN_PERCENT);
}

void formatPulseWidth(char *buf, size_t len, float value)
{
  formatValue(buf, len, pulseWidthPercentFromParam(value), 0, "%");
}

float supersawSpreadFromParam(float value)
{
  return value;
}

float supersawMixFromParam(float value)
{
  return value;
}

float percentFromParam(float value)
{
  return value * 100.0f;
}

float paramFromPercent(float percent)
{
  return percent / 100.0f;
}

void formatPercent(char *buf, size_t len, float value)
{
  formatValue(buf, len, percentFromParam(value), 0, "%");
}

float noiseLevelFromParam(float value)
{
  return value;
}

float noisePercentFromParam(float value)
{
  return noiseLevelFromParam(value) * 100.0f;
}

float paramFromNoisePercent(float percent)
{
  return percent / 100.0f;
}

void formatNoise(char *buf, size_t len, float value)
{
  formatValue(buf, len, noisePercentFromParam(value), 0, "%");
}

float panFromParam(float value)
{
  return value * 2.0f - 1.0f;
}

float paramFromPan(float pan)
{
  return (pan + 1.0f) / 2.0f;
}

// "C" in the middle, else which side and how far: "L40", "R100".
void formatPan(char *buf, size_t len, float value)
{
  const int percent = static_cast<int>(lroundf(panFromParam(value) * 100.0f));
  if (percent == 0)
  {
    snprintf(buf, len, "C");
  }
  else
  {
    snprintf(buf, len, "%c%d", percent < 0 ? 'L' : 'R', abs(percent));
  }
}

// Volume isn't in patches, so it has no units otherwise; this is just for its default.
float paramFromVolumeDb(float db)
{
  return (db + VOLUME_RANGE_DB) / VOLUME_RANGE_DB;
}

const char *const sectionNames[NUM_SECTIONS] = {
    "Envelope", "Filter", "Oscillators", "LFO 1", "LFO 2", "Effects", "Output"};

// Defaults come from defaults.h, in real units, through each param's fromUnits.
const ParamDef paramDefs[NUM_PARAMS] = {
    {"Attack", "Atk", "AMP-ATK", "AMP\nATTACK", "attack", SECTION_ENVELOPE, paramFromAttackMs(DEFAULT_AMP_ATTACK_MS),
     attackMsFromParam, paramFromAttackMs, formatAttack},
    {"Decay", "Dec", "AMP-DEC", "AMP\nDECAY", "decay", SECTION_ENVELOPE, paramFromDecayMs(DEFAULT_AMP_DECAY_MS),
     decayMsFromParam, paramFromDecayMs, formatDecay},
    {"Sustain", "Sus", "AMP-SUS", "AMP\nSUSTAIN", "sustain", SECTION_ENVELOPE, paramFromSustainLevel(DEFAULT_AMP_SUSTAIN),
     sustainLevelFromParam, paramFromSustainLevel, formatSustain},
    {"Release", "Rel", "AMP-REL", "AMP\nRELEASE", "release", SECTION_ENVELOPE, paramFromReleaseMs(DEFAULT_AMP_RELEASE_MS),
     releaseMsFromParam, paramFromReleaseMs, formatRelease},

    {"Cutoff", "Cut", "CUTOFF", "FILTER\nCUTOFF", "cutoff", SECTION_FILTER, paramFromCutoffHz(DEFAULT_CUTOFF_HZ),
     cutoffHzFromParam, paramFromCutoffHz, formatCutoff},
    {"Resonance", "Res", "RESO", "FILTER\nRESO", "resonance", SECTION_FILTER, paramFromResonance(DEFAULT_RESONANCE),
     resonanceFromParam, paramFromResonance, formatResonance},
    {"Env Amt", "FEn", "FILT-ENV", "FILTER\nENV AMT", "filter_env_amount", SECTION_FILTER, paramFromFilterEnvOctaves(DEFAULT_FILTER_ENV_OCTAVES),
     filterEnvOctavesFromParam, paramFromFilterEnvOctaves, formatFilterEnvAmount},
    {"Attack", "FAt", "FILT-ATK", "FILTER\nATTACK", "filter_attack", SECTION_FILTER, paramFromAttackMs(DEFAULT_FILTER_ATTACK_MS),
     attackMsFromParam, paramFromAttackMs, formatAttack},
    {"Decay", "FDe", "FILT-DEC", "FILTER\nDECAY", "filter_decay", SECTION_FILTER, paramFromDecayMs(DEFAULT_FILTER_DECAY_MS),
     decayMsFromParam, paramFromDecayMs, formatDecay},
    {"Sustain", "FSu", "FILT-SUS", "FILTER\nSUSTAIN", "filter_sustain", SECTION_FILTER, paramFromSustainLevel(DEFAULT_FILTER_SUSTAIN),
     sustainLevelFromParam, paramFromSustainLevel, formatSustain},
    {"Release", "FRe", "FILT-REL", "FILTER\nRELEASE", "filter_release", SECTION_FILTER, paramFromReleaseMs(DEFAULT_FILTER_RELEASE_MS),
     releaseMsFromParam, paramFromReleaseMs, formatRelease},

    {"Octave", "Oct", "OCTAVE", "OSC\nOCTAVE", "octave", SECTION_OSCILLATORS, paramFromOctaves(DEFAULT_OCTAVE),
     octavesFloatFromParam, paramFromOctaves, formatOctave},
    {"Pitch", "Pch", "OSC-PITCH", "OSC\nPITCH", "pitch", SECTION_OSCILLATORS, paramFromPitchOctaves(DEFAULT_PITCH_SEMITONES / 12.0f),
     pitchOctavesFromParam, paramFromPitchOctaves, formatPitch},
    {"Bend", "Bnd", "OSC-BEND", "OSC\nBEND", "bend", SECTION_OSCILLATORS, paramFromBendOctaves(DEFAULT_BEND_OCTAVES),
     bendOctavesFromParam, paramFromBendOctaves, formatBend},
    {"Osc Mix", "Mix", "OSC-MIX", "OSC\nMIX", "osc_mix", SECTION_OSCILLATORS, paramFromOsc2Level(DEFAULT_OSC2_LEVEL),
     osc2LevelFromParam, paramFromOsc2Level, formatOscMix},
    {"Osc 2 Tune", "Tun", "OSC2-TUNE", "OSC 2\nTUNE", "osc2_tune", SECTION_OSCILLATORS, paramFromOsc2Semitones(DEFAULT_OSC2_SEMITONES),
     osc2SemitonesFloatFromParam, paramFromOsc2Semitones, formatOsc2Tune},
    {"Detune", "Det", "DETUNE", "OSC\nDETUNE", "detune", SECTION_OSCILLATORS, paramFromDetuneCents(DEFAULT_DETUNE_CENTS),
     detuneCentsFromParam, paramFromDetuneCents, formatDetune},
    {"Pulse Wdth", "PWd", "PULSE-WID", "PULSE\nWIDTH", "pulse_width", SECTION_OSCILLATORS,
     paramFromPulseWidthPercent(DEFAULT_PULSE_WIDTH_PERCENT), pulseWidthPercentFromParam, paramFromPulseWidthPercent,
     formatPulseWidth},
    {"Saw Spread", "Spr", "SAW-SPREAD", "SUPRSAW\nSPREAD", "supersaw_spread", SECTION_OSCILLATORS,
     paramFromPercent(DEFAULT_SUPERSAW_SPREAD_PERCENT), percentFromParam, paramFromPercent, formatPercent},
    {"Saw Mix", "SMx", "SAW-MIX", "SUPRSAW\nMIX", "supersaw_mix", SECTION_OSCILLATORS,
     paramFromPercent(DEFAULT_SUPERSAW_MIX_PERCENT), percentFromParam, paramFromPercent, formatPercent},
    {"Noise", "Noi", "NOISE", "PINK\nNOISE", "noise", SECTION_OSCILLATORS, paramFromNoisePercent(DEFAULT_NOISE_PERCENT),
     noisePercentFromParam, paramFromNoisePercent, formatNoise},

    // LFO 1 keeps the keys from when there was only one LFO. Amount's is a new key since it changed
    // from octaves to percent.
    {"Rate", "L1R", "LFO1-RATE", "LFO 1\nRATE", "lfo_rate", SECTION_LFO1, paramFromLfoHz(DEFAULT_LFO1_RATE_HZ),
     lfoHzFromParam, paramFromLfoHz, formatLfoRate},
    {"Amt", "L1A", "LFO1-AMT", "LFO 1\nAMT", "lfo_depth", SECTION_LFO1, paramFromLfoDepthPercent(DEFAULT_LFO1_AMOUNT_PERCENT),
     lfoDepthPercentFromParam, paramFromLfoDepthPercent, formatLfoAmount},

    {"Rate", "L2R", "LFO2-RATE", "LFO 2\nRATE", "lfo2_rate", SECTION_LFO2, paramFromLfoHz(DEFAULT_LFO2_RATE_HZ),
     lfoHzFromParam, paramFromLfoHz, formatLfoRate},
    {"Amt", "L2A", "LFO2-AMT", "LFO 2\nAMT", "lfo2_depth", SECTION_LFO2, paramFromLfoDepthPercent(DEFAULT_LFO2_AMOUNT_PERCENT),
     lfoDepthPercentFromParam, paramFromLfoDepthPercent, formatLfoAmount},

    {"Drive", "Drv", "DRIVE", "OUTPUT\nDRIVE", "drive", SECTION_EFFECTS, paramFromDrivePercent(DEFAULT_DRIVE_PERCENT),
     drivePercentFromParam, paramFromDrivePercent, formatDrive},
    {"Tone", "Ton", "TONE", "OUTPUT\nTONE", "tone", SECTION_EFFECTS, paramFromToneHz(DEFAULT_TONE_HZ),
     toneHzFromParam, paramFromToneHz, formatTone},
    {"Chorus", "Cho", "CHORUS", "CHORUS\nRATE", "chorus", SECTION_EFFECTS, paramFromChorusHz(DEFAULT_CHORUS_HZ),
     chorusHzFromParam, paramFromChorusHz, formatChorus},
    {"Reverb Mix", "Rvb", "REVERB-MIX", "REVERB\nMIX", "reverb", SECTION_EFFECTS, paramFromReverbMix(DEFAULT_REVERB_MIX),
     reverbMixFromParam, paramFromReverbMix, formatReverb},
    {"Room Size", "Rom", "REVB-ROOM", "REVERB\nROOM", "reverb_room", SECTION_EFFECTS, paramFromReverbRoom(DEFAULT_REVERB_ROOM),
     reverbRoomFromParam, paramFromReverbRoom, formatReverbRoom},
    {"Delay Time", "DlT", "DELAY-TIME", "DELAY\nTIME", "delay_time", SECTION_EFFECTS, paramFromDelayMs(DEFAULT_DELAY_TIME_MS),
     delayMsFromParam, paramFromDelayMs, formatDelayTime},
    {"Delay Mix", "DlM", "DELAY-MIX", "DELAY\nMIX", "delay_mix", SECTION_EFFECTS, paramFromDelayMix(DEFAULT_DELAY_MIX),
     delayMixFromParam, paramFromDelayMix, formatDelayMix},
    {"Delay Fdbk", "DlF", "DELAY-FDBK", "DELAY\nFDBK", "delay_feedback", SECTION_EFFECTS, paramFromDelayFeedbackPercent(DEFAULT_DELAY_FEEDBACK_PERCENT),
     delayFeedbackPercentFromParam, paramFromDelayFeedbackPercent, formatDelayFeedback},

    {"Pan", "Pan", "PAN", "OUTPUT\nPAN", "pan", SECTION_OUTPUT, paramFromPan(DEFAULT_PAN), panFromParam, paramFromPan,
     formatPan},
    // Not saved in patches, so it needs no unit conversion.
    {"Volume", "Vol", "VOLUME", "OUTPUT\nVOLUME", "volume", SECTION_OUTPUT, paramFromVolumeDb(DEFAULT_VOLUME_DB),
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
  memcpy(lfoTargets, defaultLfoTargets, sizeof(lfoTargets));
  memcpy(lfoShapes, defaultLfoShapes, sizeof(lfoShapes));
}
