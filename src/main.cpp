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

struct KeyDefinition
{
  const char *name;
  int pin;
  float frequency;
};

KeyDefinition layout[] = {
    {"C", 2, 130.81f},
    {"C#", 3, 138.59f},
    {"D", 4, 146.83f},
    {"D#", 5, 155.56f},
    {"E", 9, 164.81f},
    {"F", 32, 174.61f},
    {"F#", 31, 185.00f},
    {"G", 30, 196.00f},
    {"G#", 29, 207.65f},
    {"A", 28, 220.00f},
    {"A#", 33, 233.08f},
    {"B", 34, 246.94f},
    {"C2", 35, 261.63f},
    {"C#2", 36, 277.18f},
    {"D2", 37, 293.66f}};

constexpr size_t NUM_KEYS = sizeof(layout) / sizeof(layout[0]);
bool prevKeyDown[NUM_KEYS] = {};

void setup()
{
  Serial.begin(115200);
  usbMIDI.begin();
  synthBegin();

  Wire1.begin();
  scanI2C();

  paramsBegin();
  patchesBegin();
  restoreLastUsed();

  controlsBegin();
  for (size_t i = 0; i < NUM_KEYS; i++)
  {
    pinMode(layout[i].pin, INPUT_PULLUP);
  }

  if (screenBegin())
  {
    screenShowControlsFor(PATCH_CONTROLS_MS);
  }
}

void loop()
{
  pollSerialCommands();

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
    keyDown[k] = (digitalRead(layout[k].pin) == LOW);

    if (keyDown[k] && !prevKeyDown[k])
    {
      synthNoteOn(static_cast<int>(k), layout[k].frequency);
      sendMidiNote(static_cast<int>(k), true);
    }

    if (!keyDown[k] && prevKeyDown[k])
    {
      synthNoteOff(static_cast<int>(k));
      sendMidiNote(static_cast<int>(k), false);
    }

    prevKeyDown[k] = keyDown[k];
  }

  delay(2);
}