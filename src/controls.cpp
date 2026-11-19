#include "controls.h"

#include <Adafruit_seesaw.h>
#include <seesaw_neopixel.h>
#include <Wire.h>

#include "defaults.h"
#include "midi.h"
#include "pins.h"
#include "screen.h"

#define ENCODER_ADDR 0x36

Adafruit_seesaw encoder(&PERIPHERAL_WIRE);
seesaw_NeoPixel encoderLed(1, ENCODER_LED_PIN, NEO_GRB + NEO_KHZ800, &PERIPHERAL_WIRE);
bool encoderReady = false;
bool lfoLedEnabled = DEFAULT_LFO_LED_ON;
int32_t lastEncoderPosition = 0;

static_assert(sizeof(controlPins) / sizeof(controlPins[0]) == NUM_CONTROLS, "a pin for every knob");

// Each knob's MIDI CC. Order: S1-S4, P1-P4.
const uint8_t controlMidiCCs[NUM_CONTROLS] = {5, 6, 7, 8, 1, 2, 3, 4};

void controlsBegin()
{
  analogReadResolution(12);

  // Starting either one resets the encoder board, which would undo the other's setup. So the LED
  // goes first and the encoder skips the reset.
  if (encoderLed.begin(ENCODER_ADDR) && encoder.begin(ENCODER_ADDR, -1, false))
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
}

void setEncoderLed(uint32_t color)
{
  static uint32_t shown = 0; // the board starts with it off
  if (!encoderReady || color == shown)
  {
    return;
  }
  shown = color;
  encoderLed.setPixelColor(0, color);
  encoderLed.show();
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

struct ControlChangeState
{
  float lastValue;
  uint32_t lastMoveMs;
  bool initialized;
};

// Order: S1-S4, P1-P4.
ControlChangeState controlStates[NUM_CONTROLS] = {};

// Returns the index (S1-S4, P1-P4) of the control that moved the most, or SCREEN_CONTROL_NONE.
// A knob at rest has to move CONTROL_WAKE_DELTA to count, and a moving one CONTROL_MOVE_DELTA.
// The first reading of each control just records it, so startup doesn't count as a move.
int updateChangedControls(const float controls[NUM_CONTROLS])
{
  int changedIndex = SCREEN_CONTROL_NONE;
  float largestDelta = 0.0f;
  for (int i = 0; i < NUM_CONTROLS; ++i)
  {
    ControlChangeState &state = controlStates[i];
    if (!state.initialized)
    {
      state.lastValue = controls[i];
      state.initialized = true;
      continue;
    }

    const bool moving = state.lastMoveMs != 0 && millis() - state.lastMoveMs < CONTROL_SETTLE_MS;
    const float delta = fabsf(controls[i] - state.lastValue);
    if (delta > (moving ? CONTROL_MOVE_DELTA : CONTROL_WAKE_DELTA))
    {
      state.lastValue = controls[i];
      state.lastMoveMs = millis();
      if (changedIndex == SCREEN_CONTROL_NONE || delta > largestDelta)
      {
        changedIndex = i;
        largestDelta = delta;
      }
    }
  }
  return changedIndex;
}

ControlsInput readControls()
{
  ControlsInput input;
  for (int i = 0; i < NUM_CONTROLS; ++i)
  {
    input.readings[i] = static_cast<float>(analogRead(controlPins[i])) / 4095.0f;
    sendMidiCCIfChanged(controlMidiCCs[i], input.readings[i]);
  }
  input.button = pollEncoderButton();
  input.encoderDelta = pollEncoder();
  input.changedControl = updateChangedControls(input.readings);
  return input;
}

bool controlPickedUp[NUM_CONTROLS] = {true, true, true, true, true, true, true, true};
float controlLastReading[NUM_CONTROLS] = {};

void controlNeedsPickup(int control)
{
  controlPickedUp[control] = false;
}

void allControlsNeedPickup()
{
  for (int i = 0; i < NUM_CONTROLS; ++i)
  {
    controlPickedUp[i] = false;
  }
}

// Where a knob at reading puts its param. Pan has a dead zone around the middle, so center is easy
// to find; the rest of the travel stretches to meet it, so the edges of the zone don't jump.
float paramFromReading(int param, float reading)
{
  if (param != PARAM_PAN)
  {
    return reading;
  }
  const float offset = reading - 0.5f;
  const float outside = max(0.0f, fabsf(offset) - PAN_CENTER_DETENT) / (0.5f - PAN_CENTER_DETENT);
  return 0.5f + copysignf(0.5f * outside, offset);
}

void updateParamFromControl(int control, float reading)
{
  const int param = controlParam[control];
  reading = paramFromReading(param, reading);
  if (!controlPickedUp[control])
  {
    const float target = paramValues[param];
    const bool crossed = (paramFromReading(param, controlLastReading[control]) - target) * (reading - target) <= 0.0f;
    if (!crossed && fabsf(reading - target) > PICKUP_WINDOW)
    {
      return;
    }
    controlPickedUp[control] = true;
  }

  paramValues[param] = reading;
}

void applyControls(const ControlsInput &input, bool (*mayDrive)(int control))
{
  // The first pass only records where the knobs are, so pickup has a real previous reading.
  static bool controlsRead = false;
  for (int i = 0; i < NUM_CONTROLS; ++i)
  {
    if (controlsRead && mayDrive(i))
    {
      updateParamFromControl(i, input.readings[i]);
    }
    controlLastReading[i] = input.readings[i];
  }
  controlsRead = true;
}

// Mute through the bottom end zone, full through the top one, and the travel between stretched to
// fill the rest.
float volumeFromReading(float reading)
{
  return constrain((reading - VOLUME_KNOB_END_ZONE) / (1.0f - 2.0f * VOLUME_KNOB_END_ZONE), 0.0f, 1.0f);
}

bool applyVolumeKnob()
{
  static ControlChangeState state = {};
  uint32_t sum = 0;
  for (int i = 0; i < VOLUME_KNOB_SAMPLES; ++i)
  {
    sum += analogRead(VOLUME_KNOB_PIN);
  }
  const float reading = static_cast<float>(sum) / (VOLUME_KNOB_SAMPLES * 4095.0f);
  const float volume = volumeFromReading(reading);
  if (!state.initialized)
  {
    state.lastValue = reading;
    state.initialized = true;
    paramValues[VOLUME_KNOB_PARAM] = volume;
    return false;
  }

  // Reaching mute or full counts on a smaller move, so a knob turned slowly into an end still
  // lands there.
  const bool moving = state.lastMoveMs != 0 && millis() - state.lastMoveMs < CONTROL_SETTLE_MS;
  const bool reachedEnd = (volume == 0.0f || volume == 1.0f) && volume != paramValues[VOLUME_KNOB_PARAM];
  const float delta = fabsf(reading - state.lastValue);
  if (delta <= (moving || reachedEnd ? VOLUME_KNOB_MOVE_DELTA : VOLUME_KNOB_WAKE_DELTA))
  {
    return false;
  }
  state.lastValue = reading;
  state.lastMoveMs = millis();
  paramValues[VOLUME_KNOB_PARAM] = volume;
  return true;
}

int pickupHint(const ControlsInput &input)
{
  const int control = input.changedControl;
  if (control < 0 || control >= NUM_CONTROLS || controlPickedUp[control])
  {
    return 0;
  }
  const int param = controlParam[control];
  return paramValues[param] > paramFromReading(param, input.readings[control]) ? 1 : -1;
}
