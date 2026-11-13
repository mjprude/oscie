#include "controls.h"

#include <Adafruit_seesaw.h>
#include <Wire.h>

#include "midi.h"
#include "screen.h"

#define ENCODER_ADDR 0x36
#define ENCODER_SWITCH_PIN 24 // seesaw pin wired to the encoder's push switch

Adafruit_seesaw encoder(&Wire1);
bool encoderReady = false;
int32_t lastEncoderPosition = 0;

struct ControlDef
{
  int pin;
  uint8_t midiCC;
};

// Order: S1-S4, P1-P4.
const ControlDef controlDefs[NUM_CONTROLS] = {
    {A13, 5},
    {A12, 6},
    {A11, 7},
    {A10, 8},
    {A17, 1},
    {A16, 2},
    {A15, 3},
    {A14, 4}};

void controlsBegin()
{
  analogReadResolution(12);

  if (encoder.begin(ENCODER_ADDR))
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

// A knob at rest has to move further to count than one that's moving, so a noisy one sitting still
// doesn't keep popping up its readout (or closing menus). It's moving until it's been still this long.
constexpr float CONTROL_WAKE_DELTA = 0.03f;
constexpr float CONTROL_MOVE_DELTA = 0.01f;
constexpr uint32_t CONTROL_SETTLE_MS = 1000;

// Order: S1-S4, P1-P4.
ControlChangeState controlStates[NUM_CONTROLS] = {};

// Returns the index (S1-S4, P1-P4) of the control that moved the most, or SCREEN_CONTROL_NONE.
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
    input.readings[i] = static_cast<float>(analogRead(controlDefs[i].pin)) / 4095.0f;
    sendMidiCCIfChanged(controlDefs[i].midiCC, input.readings[i]);
  }
  input.button = pollEncoderButton();
  input.encoderDelta = pollEncoder();
  input.changedControl = updateChangedControls(input.readings);
  return input;
}

constexpr float PICKUP_WINDOW = 0.02f;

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

void updateParamFromControl(int control, float reading)
{
  const int param = controlParam[control];
  if (!controlPickedUp[control])
  {
    const float target = paramValues[param];
    const bool crossed = (controlLastReading[control] - target) * (reading - target) <= 0.0f;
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

int pickupHint(const ControlsInput &input)
{
  const int control = input.changedControl;
  if (control < 0 || control >= NUM_CONTROLS || controlPickedUp[control])
  {
    return 0;
  }
  return paramValues[controlParam[control]] > input.readings[control] ? 1 : -1;
}
