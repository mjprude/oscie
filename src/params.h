#pragma once

#include <Arduino.h>

// Groups of params, for the assign menu and the overlay.
enum ParamSection
{
  SECTION_ENVELOPE,
  SECTION_FILTER,
  SECTION_OSCILLATORS,
  SECTION_LFO,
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
  PARAM_OSC_MIX,
  PARAM_OSC2_TUNE,
  PARAM_DETUNE,

  PARAM_LFO_RATE,
  PARAM_LFO_AMOUNT,

  PARAM_REVERB,

  PARAM_VOLUME,
  NUM_PARAMS
};

struct ParamDef
{
  const char *name;   // shown under the section name, so "Attack" can appear in two sections
  const char *label;  // three letters, for the controls list
  const char *key;    // saved in patches; never change it once patches use it
  ParamSection section;
  float defaultValue; // normalized 0-1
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
extern const int defaultControlParam[NUM_CONTROLS];

// The control other than exceptControl that drives param, or -1 if none does.
int controlOwningParam(int param, int exceptControl);

// Sets every param to its default, and the controls to the default layout.
void paramsBegin();

float attackMsFromParam(float value);
float decayMsFromParam(float value);
float sustainLevelFromParam(float value);
float releaseMsFromParam(float value);
float cutoffHzFromParam(float value);
float resonanceFromParam(float value);
// The filter envelope can open the cutoff up by this many octaves at full amount.
constexpr float FILTER_ENV_OCTAVES = 6.0f;
float filterEnvOctavesFromParam(float value);
float filterSustainLevelFromParam(float value);
float reverbMixFromParam(float value); // 0 when the reverb is bypassed
float lfoHzFromParam(float value);     // 0 when the LFO is off
// How far the LFO swings the filter cutoff either way, in octaves.
constexpr float LFO_MAX_OCTAVES = 2.0f;
float lfoOctavesFromParam(float value);
float detuneRatioFromParam(float value);
float osc2LevelFromParam(float value); // the primary gets 1 minus this
constexpr int OSC2_TUNE_RANGE = 19; // semitones either way: an octave and a fifth
int osc2SemitonesFromParam(float value);
// Volume works through the codec's DAC volume (sgtl5000.dacVolume(step / 192)), which ramps
// between levels instead of stepping. 0 is mute, then 0.5dB steps up to 0dB at DAC_VOLUME_MAX_STEP.
constexpr int DAC_VOLUME_MAX_STEP = 192;
int dacVolumeStepFromParam(float value);
