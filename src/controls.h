#pragma once

#include <Arduino.h>

#include "params.h"

// The knobs (S1-S4, P1-P4), the encoder and its push switch.

enum class ButtonEvent
{
  None,
  Pressed,
  Released,
};

// One loop's input.
struct ControlsInput
{
  float readings[NUM_CONTROLS]; // 0-1, in S1-S4, P1-P4 order
  int changedControl;           // the knob that moved the most, or SCREEN_CONTROL_NONE
  uint8_t movedControls;        // a bit per knob (1 << control) for each that moved
  ButtonEvent button;           // debounced
  int32_t encoderDelta;         // detents turned since the last read
};

// Starts the encoder and sets up the knobs' ADC.
void controlsBegin();

// What the encoder's LED shows (see defaults.h); set from Settings and saved in settings.txt.
enum LedMode
{
  LED_OFF,
  LED_LFO,
  LED_BEAT,
  NUM_LED_MODES
};
extern int ledMode;

// Whether the knob has moved in the last CONTROL_SETTLE_MS.
bool controlMoving(int control);

// Lights the encoder's LED in color (0xRRGGBB), 0 for off. Only a change goes to the board.
void setEncoderLed(uint32_t color);

// Reads everything, and sends each knob's MIDI CC.
ControlsInput readControls();

// Feeds each knob's reading into its param, through pickup: a knob that needs pickup leaves its
// param alone until it reaches the param's value, so nothing jumps. Knobs sharing a param take
// turns: the one that last picked it up drives it, and another takes over by moving to its value. Knobs that mayDrive turns
// down are skipped. The first call only records where the knobs are.
void applyControls(const ControlsInput &input, bool (*mayDrive)(int control));

// After a knob gets a new param, or its param gets a new value, it has to pick it up again.
void controlNeedsPickup(int control);
void allControlsNeedPickup();
// The knob takes its param from where it is, without picking it up first.
void controlSkipPickup(int control);

// Sets VOLUME_KNOB_PARAM from the volume knob, directly, with no pickup: at startup, and then
// whenever the knob moves, so a resting knob leaves the param to the serial commands. Returns
// whether it moved; one at rest has to move VOLUME_KNOB_WAKE_DELTA to count.
bool applyVolumeKnob();

// Reads every knob, the volume knob too, for ms, and prints each one's mean, min, max and spread
// in raw ADC counts, for finding noisy wiring. Blocks the UI (not the audio) while it reads.
void printKnobNoise(uint32_t ms);

// Which way the changed knob has to move to pick up its param: 1 up, -1 down, 0 if it has.
int pickupHint(const ControlsInput &input);
