#pragma once

#include <Arduino.h>

// Groups of params, for the assign menu and the overlay.
enum ParamSection
{
  SECTION_ENVELOPE,
  SECTION_FILTER,
  SECTION_OSCILLATORS,
  SECTION_LFO1,
  SECTION_LFO2,
  SECTION_EFFECTS,
  SECTION_OUTPUT,
  NUM_SECTIONS
};

extern const char *const sectionNames[NUM_SECTIONS];

// Everything a knob can control, grouped by section in menu order. Values are stored normalized
// 0-1 in paramValues; the *FromParam helpers turn them into real units. Patches store params by
// key, so reordering these is safe.
enum Param
{
  PARAM_ATTACK,
  PARAM_DECAY,
  PARAM_SUSTAIN,
  PARAM_RELEASE,

  PARAM_CUTOFF,
  PARAM_RESONANCE,
  PARAM_FILTER_ENV_AMOUNT,
  PARAM_FILTER_ATTACK,
  PARAM_FILTER_DECAY,
  PARAM_FILTER_SUSTAIN,
  PARAM_FILTER_RELEASE,

  PARAM_OCTAVE,
  PARAM_PITCH,
  PARAM_OSC_MIX,
  PARAM_OSC2_TUNE,
  PARAM_DETUNE,
  PARAM_PULSE_WIDTH,
  PARAM_SUPERSAW_SPREAD,
  PARAM_SUPERSAW_MIX,
  PARAM_NOISE,

  PARAM_LFO1_RATE,
  PARAM_LFO1_AMOUNT,

  PARAM_LFO2_RATE,
  PARAM_LFO2_AMOUNT,

  PARAM_DRIVE,
  PARAM_TONE,
  PARAM_CHORUS,
  PARAM_REVERB,
  PARAM_REVERB_ROOM,
  PARAM_DELAY_TIME,
  PARAM_DELAY_MIX,
  PARAM_DELAY_FEEDBACK,

  PARAM_PAN,
  PARAM_VOLUME,
  NUM_PARAMS
};

struct ParamDef
{
  const char *name;   // shown under the section name, so "Attack" can appear in two sections
  const char *label;  // three letters, for the controls list
  // For the layout. On a slider, ten characters at most, section first ("FILT-SUS"); on a pot,
  // two lines of seven at most, section then param ("FILTER\nDECAY").
  const char *sliderName;
  const char *potName;
  const char *key;    // saved in patches; never change it once patches use it
  ParamSection section;
  float defaultValue; // normalized 0-1, from the DEFAULT_* values in defaults.h
  // Patches store real units (ms, Hz, octaves...), so a saved sound survives a change to a
  // param's range. These convert between the normalized value and those units.
  float (*toUnits)(float value);
  float (*fromUnits)(float units);
  void (*format)(char *buf, size_t len, float value);
  bool inPatches = true; // false for settings that belong to the instrument, not the sound
};

// Indexed by Param.
extern const ParamDef paramDefs[NUM_PARAMS];
extern float paramValues[NUM_PARAMS];

// Physical controls, in order S1-S4, P1-P4.
constexpr int NUM_CONTROLS = 8;

extern const char *const controlNames[NUM_CONTROLS];

// Which param each control drives. No two controls share a param.
extern int controlParam[NUM_CONTROLS];

// Two LFOs, each with its own Rate and Amount params and its own targets.
constexpr int NUM_LFOS = 2;
constexpr int lfoRateParams[NUM_LFOS] = {PARAM_LFO1_RATE, PARAM_LFO2_RATE};
constexpr int lfoAmountParams[NUM_LFOS] = {PARAM_LFO1_AMOUNT, PARAM_LFO2_AMOUNT};

// How Drive bends the sound, set from Settings and saved in patches. Soft rounds the peaks off
// (tanh); Asym does it more on one side than the other, which adds even harmonics; Hard clips them
// flat; Fold folds them back down, so it grows metallic as it's driven.
enum DriveType
{
  DRIVE_SOFT,
  DRIVE_ASYM,
  DRIVE_HARD,
  DRIVE_FOLD,
  NUM_DRIVE_TYPES
};

struct DriveTypeDef
{
  const char *name; // for Settings: "Drive " plus this
  const char *key;  // saved in patches; never change it once patches use it
};

extern const DriveTypeDef driveTypeDefs[NUM_DRIVE_TYPES];

// -1 if the key isn't one.
int driveTypeFromKey(const char *key);

// Where an LFO can go. Cutoff, the pitches, Amplitude, PWM, Tone and Filter Env are modulated at
// audio rate; the rest (Saw Spread among them) are nudged in software each loop, which is smooth enough for those at LFO
// rates. How far full Amount takes each is in defaults.h. Only LFO 1 can go to LFO 2's Rate and
// Amount (see lfoCanTarget()).
enum LfoDest
{
  LFO_DEST_NONE,
  LFO_DEST_CUTOFF,
  LFO_DEST_PITCH,
  LFO_DEST_OSC2_PITCH,
  LFO_DEST_AMPLITUDE,
  LFO_DEST_OSC_MIX,
  LFO_DEST_RESONANCE,
  LFO_DEST_PULSE_WIDTH, // only Square has a width to change
  LFO_DEST_SUPERSAW_SPREAD, // only Supersaw has a spread
  LFO_DEST_PAN,
  LFO_DEST_NOISE,
  LFO_DEST_TONE,
  LFO_DEST_FILTER_ENV_AMOUNT,
  LFO_DEST_LFO2_RATE,
  LFO_DEST_LFO2_AMOUNT,
  NUM_LFO_DESTS
};

struct LfoDestDef
{
  const char *name; // fits the menu's big text: ten characters at most
  const char *key;  // saved in patches; never change it once patches use it
};

extern const LfoDestDef lfoDestDefs[NUM_LFO_DESTS];

// LFO_DEST_NONE if the key isn't one.
int lfoDestFromKey(const char *key);

// Whether lfo can go to dest. An LFO can't modulate itself, or LFO 1, which comes first.
bool lfoCanTarget(int lfo, int dest);

// Each LFO's wave, saved in patches.
enum LfoShape
{
  LFO_SHAPE_SINE,
  LFO_SHAPE_TRIANGLE,
  LFO_SHAPE_SQUARE,
  LFO_SHAPE_SAW,
  NUM_LFO_SHAPES
};

struct LfoShapeDef
{
  const char *name; // for the LFO page: "Wave " plus this
  const char *key;  // saved in patches; never change it once patches use it
};

extern const LfoShapeDef lfoShapeDefs[NUM_LFO_SHAPES];

// -1 if the key isn't one.
int lfoShapeFromKey(const char *key);

extern int lfoShapes[NUM_LFOS];

// Each LFO's destinations (LfoDest), saved in patches. Two targets on one destination add up, as
// do both LFOs.
constexpr int NUM_LFO_TARGETS = 2;
extern int lfoTargets[NUM_LFOS][NUM_LFO_TARGETS];

// The control other than exceptControl that drives param, or -1 if none does.
int controlOwningParam(int param, int exceptControl);

// Sets every param to its default, the controls to the default layout, and the LFO targets to
// their defaults.
void paramsBegin();

float attackMsFromParam(float value);
float decayMsFromParam(float value);
float sustainLevelFromParam(float value); // amp and filter envelopes alike
float releaseMsFromParam(float value);
int octavesFromParam(float value);      // whole octaves
float pitchOctavesFromParam(float value); // in octaves, smoothly; see pitchInSemitones
// Whether Pitch moves in whole semitones, like a transpose, instead of bending smoothly; set from
// Settings and saved in settings.txt (patch.h), so no patch changes it.
extern bool pitchInSemitones;
float cutoffHzFromParam(float value);
float resonanceFromParam(float value);
float filterEnvOctavesFromParam(float value);
float drivePercentFromParam(float value); // 0 is the mix's usual gentle saturation
float toneHzFromParam(float value);
float chorusHzFromParam(float value);   // 0 when the chorus is off
float reverbMixFromParam(float value);  // 0 when the reverb is bypassed
float reverbRoomFromParam(float value); // the reverb's size, 0-1: longer tails
float delayMsFromParam(float value);
float delayMixFromParam(float value); // 0 when the delay is off
float delayFeedbackFromParam(float value);
float lfoHzFromParam(float value);     // 0 when the LFO is off
// An LFO's depth, 0-1. Each destination scales it to its own range (see LfoDest).
float lfoDepthFromParam(float value);
float detuneRatioFromParam(float value);
float osc2LevelFromParam(float value); // the primary gets 1 minus this
float pulseWidthPercentFromParam(float value);
// Supersaw's knobs, 0-1 as the JP-8000's were; its oscillator applies their curves (supersaw.h).
float supersawSpreadFromParam(float value);
float supersawMixFromParam(float value);
float noiseLevelFromParam(float value); // 0-1; NOISE_MAX_GAIN scales it into each voice
float panFromParam(float value); // -1 hard left, 0 center, 1 hard right
// Semitones either way: an octave and a fifth. Not in defaults.h, since intervalNames in
// params.cpp needs a name for every step.
constexpr int OSC2_TUNE_RANGE = 19;
int osc2SemitonesFromParam(float value);
// Volume works through the codec's DAC volume (sgtl5000.dacVolume(step / 192)), which ramps
// between levels instead of stepping. 0 is mute, then 0.5dB steps up to 0dB at DAC_VOLUME_MAX_STEP.
constexpr int DAC_VOLUME_MAX_STEP = 192;
int dacVolumeStepFromParam(float value);
