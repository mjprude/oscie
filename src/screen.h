#pragma once

#include <Arduino.h>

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
  float reverbMix; // 0 when the reverb is bypassed
  float lfoHz; // 0 when the LFO is off
};

// Current oscillator pair. Types are WAVEFORM_* constants from the Audio library.
struct WaveReadout
{
  const char *primaryName;
  short primaryType;
  const char *detuneName;
  short detuneType;
};

// Values for screenUpdate's changedControl: 0-7 are the controls (S1-S4, P1-P4).
constexpr int SCREEN_CONTROL_NONE = -1;
constexpr int SCREEN_CONTROL_WAVE = 8;

// Initializes the OLED and starts the scope. Returns false if the OLED didn't respond.
bool screenBegin();

// Call every loop. toggleMode switches between the face (scope) and the controls list.
void screenUpdate(bool toggleMode, int changedControl, const ControlReadouts &readouts, const WaveReadout &wave);
