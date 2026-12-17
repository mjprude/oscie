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
int ledMode = LED_OFF;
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

bool controlMoving(int control)
{
  const uint32_t lastMoveMs = controlStates[control].lastMoveMs;
  return lastMoveMs != 0 && millis() - lastMoveMs < CONTROL_SETTLE_MS;
}

// Returns the index (S1-S4, P1-P4) of the control that moved the most, or SCREEN_CONTROL_NONE,
// and sets a bit in moved for each that moved. A knob at rest has to move CONTROL_WAKE_DELTA to
// count, and a moving one CONTROL_MOVE_DELTA. The first reading of each control just records it,
// so startup doesn't count as a move.
int updateChangedControls(const float controls[NUM_CONTROLS], uint8_t &moved)
{
  moved = 0;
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

    const float delta = fabsf(controls[i] - state.lastValue);
    if (delta > (controlMoving(i) ? CONTROL_MOVE_DELTA : CONTROL_WAKE_DELTA))
    {
      state.lastValue = controls[i];
      state.lastMoveMs = millis();
      moved |= 1 << i;
      if (changedIndex == SCREEN_CONTROL_NONE || delta > largestDelta)
      {
        changedIndex = i;
        largestDelta = delta;
      }
    }
  }
  return changedIndex;
}

// A slider's reading, 0-1: 0 through the bottom end zone, 1 through the top one, and the travel
// between stretched to fill the rest.
float sliderFromRaw(float raw)
{
  return constrain((raw - SLIDER_END_ZONE) / (1.0f - 2.0f * SLIDER_END_ZONE), 0.0f, 1.0f);
}

ControlsInput readControls()
{
  ControlsInput input;
  for (int i = 0; i < NUM_CONTROLS; ++i)
  {
    const float raw = static_cast<float>(analogRead(controlPins[i])) / 4095.0f;
    input.readings[i] = i < NUM_SLIDERS ? sliderFromRaw(raw) : raw;
    sendMidiCCIfChanged(controlMidiCCs[i], input.readings[i]);
  }
  input.button = pollEncoderButton();
  input.encoderDelta = pollEncoder();
  input.changedControl = updateChangedControls(input.readings, input.movedControls);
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

// Two knobs can share a param, but only one holds it at a time: picking it up takes it from the
// other, which needs pickup again.
void dropOtherHolders(int control)
{
  for (int i = 0; i < NUM_CONTROLS; ++i)
  {
    if (i != control && controlParam[i] == controlParam[control])
    {
      controlPickedUp[i] = false;
    }
  }
}

bool otherControlHolds(int control)
{
  for (int i = 0; i < NUM_CONTROLS; ++i)
  {
    if (i != control && controlParam[i] == controlParam[control] && controlPickedUp[i])
    {
      return true;
    }
  }
  return false;
}

void controlSkipPickup(int control)
{
  controlPickedUp[control] = true;
  dropOtherHolders(control);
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
    // Taking a shared param from the knob holding it takes a move, so two knobs resting near the
    // same value don't trade it back and forth.
    if (otherControlHolds(control) && !controlMoving(control))
    {
      return;
    }
    controlPickedUp[control] = true;
  }

  dropOtherHolders(control); // knobs all start picked up, so the first to drive keeps it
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

// Reads the knobs for ms in the same order the main loop does (each knob once, then the volume
// knob VOLUME_KNOB_SAMPLES times), so any crosstalk between channels shows up as it does in play.
void printKnobNoise(uint32_t ms)
{
  constexpr int count = NUM_CONTROLS + 1; // the volume knob last
  uint16_t lowest[count];
  uint16_t highest[count] = {};
  uint32_t sum[count] = {};
  for (int i = 0; i < count; ++i)
  {
    lowest[i] = 4095;
  }

  uint32_t passes = 0;
  const uint32_t startMs = millis();
  while (millis() - startMs < ms)
  {
    for (int i = 0; i < count; ++i)
    {
      const bool volume = i == NUM_CONTROLS;
      const int pin = volume ? VOLUME_KNOB_PIN : controlPins[i];
      for (int s = 0; s < (volume ? VOLUME_KNOB_SAMPLES : 1); ++s)
      {
        const uint16_t reading = analogRead(pin);
        lowest[i] = min(lowest[i], reading);
        highest[i] = max(highest[i], reading);
        sum[i] += reading;
      }
    }
    ++passes;
  }

  Serial.printf("%u passes over %ums, raw 0-4095\n", static_cast<unsigned>(passes), static_cast<unsigned>(ms));
  Serial.println("Knob   mean   min   max  spread");
  for (int i = 0; i < count; ++i)
  {
    const bool volume = i == NUM_CONTROLS;
    const uint32_t reads = passes * (volume ? VOLUME_KNOB_SAMPLES : 1);
    const int spread = highest[i] - lowest[i];
    Serial.printf("%-5s %5u %5u %5u %5d (%.1f%%)\n", volume ? "Vol" : controlNames[i],
                  static_cast<unsigned>(sum[i] / reads), lowest[i],
                  highest[i], spread, 100.0f * spread / 4095.0f);
  }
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
