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
  int control; // SCREEN_CONTROL_NONE while waiting for a knob to move
  int param;   // the param being previewed
};

// Values for screenUpdate's changedControl: 0-7 are the controls (S1-S4, P1-P4).
constexpr int SCREEN_CONTROL_NONE = -1;
constexpr int SCREEN_CONTROL_WAVE = 8;

// Initializes the OLED and starts the scope. Returns false if the OLED didn't respond.
bool screenBegin();

// Call every loop. toggleMode switches between the face (scope) and the controls list.
// pickupHint is which way changedControl has to move to reach its param's value: 1 up, -1 down,
// 0 if it's already driving the param. While assign.active, the assign screen takes over in either mode.
void screenUpdate(bool toggleMode, int changedControl, int pickupHint, const WaveReadout &wave,
                  const AssignReadout &assign);
