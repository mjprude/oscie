#pragma once

#include <Arduino.h>

// Current oscillator pair. Types are WAVEFORM_* constants from the Audio library.
struct WaveReadout
{
  const char *primaryName;
  short primaryType;
  const char *detuneName;
  short detuneType;
};

// What the assign screen shows, while a knob's param is being chosen.
struct AssignReadout
{
  bool active;
  const char *controlName; // nullptr while waiting for a knob to move
  int param;               // the param being previewed
  bool isCurrent;          // the knob already drives this param
};

// Values for screenUpdate's changedControl: 0-7 are the controls (S1-S4, P1-P4).
constexpr int SCREEN_CONTROL_NONE = -1;
constexpr int SCREEN_CONTROL_WAVE = 8;

// Initializes the OLED and starts the scope. Returns false if the OLED didn't respond.
bool screenBegin();

// Call every loop. toggleMode switches between the face (scope) and the controls list.
// While assign.active, the assign screen takes over in either mode.
void screenUpdate(bool toggleMode, int changedControl, const WaveReadout &wave, const AssignReadout &assign);
