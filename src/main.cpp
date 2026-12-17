#include <Arduino.h>
#include <Wire.h>

#include "controls.h"
#include "defaults.h"
#include "looper.h"
#include "menu.h"
#include "midi.h"
#include "params.h"
#include "patch.h"
#include "pins.h"
#include "screen.h"
#include "serial_commands.h"
#include "synth.h"

void scanI2C()
{
  Serial.println("Scanning I2C bus...");
  for (uint8_t addr = 0x08; addr < 0x78; ++addr)
  {
    PERIPHERAL_WIRE.beginTransmission(addr);
    if (PERIPHERAL_WIRE.endTransmission() == 0)
    {
      Serial.print("I2C device found at 0x");
      Serial.println(addr, HEX);
    }
  }
}

// Lights the encoder's LED as Settings says. With the LFOs, it flashes at each peak of each LFO in
// its color, while that LFO has a target; flashes at the same time add their colors. With the
// beat, it flashes on each beat, the downbeat in its own color.
void showOnEncoderLed()
{
  uint32_t color = 0;
  if (ledMode == LED_BEAT && clockMsIntoBeat() < BEAT_LED_FLASH_MS)
  {
    color = clockBeatInBar() == 0 ? DOWNBEAT_LED_COLOR : BEAT_LED_COLOR;
  }
  for (int lfo = 0; lfo < NUM_LFOS && ledMode == LED_LFO; ++lfo)
  {
    bool hasTarget = false;
    for (int slot = 0; slot < NUM_LFO_TARGETS; ++slot)
    {
      hasTarget = hasTarget || lfoTargets[lfo][slot] != LFO_DEST_NONE;
    }
    const uint32_t peakMs = synthLfoLastPeakMs(lfo);
    if (hasTarget && peakMs != 0 && millis() - peakMs < LFO_LED_FLASH_MS)
    {
      color |= lfoLedColors[lfo];
    }
  }
  setEncoderLed(color);
}

constexpr size_t NUM_KEYS = sizeof(keyPins) / sizeof(keyPins[0]);
bool prevKeyDown[NUM_KEYS] = {};
bool keyTakenByMenu[NUM_KEYS] = {}; // pressed with the encoder button held, so it plays no note

// A knob drives its param unless the menu is holding it back, or the loop is moving the param.
bool controlMayDrive(int control)
{
  return menuLetsControlDrive(control) && !looperOwnsParam(controlParam[control]);
}

// Feeds the knobs into their params, and records what they change. A knob that moves takes its
// param back from the loop, straight to where the knob is.
void applyKnobs(const ControlsInput &input)
{
  for (int control = 0; control < NUM_CONTROLS; ++control)
  {
    const int param = controlParam[control];
    if ((input.movedControls & (1 << control)) && menuLetsControlDrive(control) && looperOwnsParam(param))
    {
      looperDropParam(param);
      controlSkipPickup(control);
    }
  }

  float before[NUM_PARAMS];
  memcpy(before, paramValues, sizeof(before));
  applyControls(input, controlMayDrive);
  for (int control = 0; control < NUM_CONTROLS; ++control)
  {
    const int param = controlParam[control];
    if (controlMoving(control) && paramValues[param] != before[param])
    {
      looperRecordParam(param);
    }
  }
}

void setup()
{
  Serial.begin(115200);
  midiBegin();
  synthBegin();

  PERIPHERAL_WIRE.begin();
  scanI2C();

  paramsBegin();
  patchesBegin();
  restoreLastUsed();
  restoreSettings();

  controlsBegin();
  for (size_t i = 0; i < NUM_KEYS; i++)
  {
    pinMode(keyPins[i], INPUT_PULLUP);
  }

  if (screenBegin())
  {
    screenShowLayoutFor(PATCH_LAYOUT_MS);
  }
}

void loop()
{
  looperUpdate();
  pollSerialCommands();
  pollMidi();

  const ControlsInput input = readControls();
  updateMenu(input);

  // Holding the button down and turning steps through the oscillator shape pairs.
  bool waveChanged = false;
  if (menuEncoderChangesWave() && input.encoderDelta != 0)
  {
    synthStepWaveCombo(input.encoderDelta);
    looperWaveChanged();
    waveChanged = true;
  }

  applyKnobs(input);
  const bool volumeChanged = applyVolumeKnob();
  updateLastUsed();
  updateSettings();

  synthUpdate();
  showOnEncoderLed();

  if (volumeChanged)
  {
    screenUpdate(SCREEN_CONTROL_VOLUME, 0, synthWaveReadout(), menuReadout());
  }
  else
  {
    screenUpdate(waveChanged ? SCREEN_CONTROL_WAVE : input.changedControl, pickupHint(input),
                 synthWaveReadout(), menuReadout());
  }

  bool keyDown[NUM_KEYS] = {};
  for (size_t k = 0; k < NUM_KEYS; ++k)
  {
    keyDown[k] = (digitalRead(keyPins[k]) == LOW);
    const int note = MIDI_FIRST_NOTE + static_cast<int>(k);

    if (keyDown[k] && !prevKeyDown[k])
    {
      keyTakenByMenu[k] = menuTakesKeys();
      if (keyTakenByMenu[k])
      {
        menuKeyPressed(note);
      }
      else
      {
        looperNoteOn(note, 1.0f, SOURCE_KEYS); // the keys have no velocity, so they play at full
      }
    }

    else if (keyDown[k] && keyTakenByMenu[k])
    {
      menuKeyHeld(note);
    }

    if (!keyDown[k] && prevKeyDown[k] && !keyTakenByMenu[k])
    {
      looperNoteOff(note, SOURCE_KEYS);
    }

    prevKeyDown[k] = keyDown[k];
  }

  delay(2);
}