#include <Arduino.h>
#include <Wire.h>

#include "controls.h"
#include "menu.h"
#include "midi.h"
#include "params.h"
#include "patch.h"
#include "screen.h"
#include "serial_commands.h"
#include "synth.h"

void scanI2C()
{
  Serial.println("Scanning I2C bus...");
  for (uint8_t addr = 0x08; addr < 0x78; ++addr)
  {
    Wire1.beginTransmission(addr);
    if (Wire1.endTransmission() == 0)
    {
      Serial.print("I2C device found at 0x");
      Serial.println(addr, HEX);
    }
  }
}

// The keyboard's pins, lowest key first. Each plays MIDI_FIRST_NOTE plus its position.
const int keyPins[] = {2, 3, 4, 5, 9, 32, 31, 30, 29, 28, 33, 34, 35, 36, 37};

constexpr size_t NUM_KEYS = sizeof(keyPins) / sizeof(keyPins[0]);
bool prevKeyDown[NUM_KEYS] = {};

void setup()
{
  Serial.begin(115200);
  midiBegin();
  synthBegin();

  Wire1.begin();
  scanI2C();

  paramsBegin();
  patchesBegin();
  restoreLastUsed();

  controlsBegin();
  for (size_t i = 0; i < NUM_KEYS; i++)
  {
    pinMode(keyPins[i], INPUT_PULLUP);
  }

  if (screenBegin())
  {
    screenShowControlsFor(PATCH_CONTROLS_MS);
  }
}

void loop()
{
  pollSerialCommands();
  pollMidi();

  const ControlsInput input = readControls();
  const bool toggleScreen = updateMenu(input);

  // With no menu open, the encoder steps through the oscillator shape pairs.
  bool waveChanged = false;
  if (!menuIsOpen() && input.encoderDelta != 0)
  {
    synthStepWaveCombo(input.encoderDelta);
    waveChanged = true;
  }

  applyControls(input, menuLetsControlDrive);
  updateLastUsed();

  synthUpdate();

  screenUpdate(toggleScreen, waveChanged ? SCREEN_CONTROL_WAVE : input.changedControl, pickupHint(input),
               synthWaveReadout(), menuReadout());

  bool keyDown[NUM_KEYS] = {};
  for (size_t k = 0; k < NUM_KEYS; ++k)
  {
    keyDown[k] = (digitalRead(keyPins[k]) == LOW);
    const int note = MIDI_FIRST_NOTE + static_cast<int>(k);

    if (keyDown[k] && !prevKeyDown[k])
    {
      synthNoteOn(note, 1.0f); // the keys have no velocity
      sendMidiNote(note, true);
    }

    if (!keyDown[k] && prevKeyDown[k])
    {
      synthNoteOff(note);
      sendMidiNote(note, false);
    }

    prevKeyDown[k] = keyDown[k];
  }

  delay(2);
}