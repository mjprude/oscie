#include <Arduino.h>
#include <Wire.h>

#include "controls.h"
#include "defaults.h"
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

// Flashes the encoder's LED at each peak of each LFO in its color, while that LFO has a target
// and the LED's on in Settings. Flashes at the same time add their colors.
void showLfosOnEncoderLed()
{
  uint32_t color = 0;
  for (int lfo = 0; lfo < NUM_LFOS && lfoLedEnabled; ++lfo)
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
  pollSerialCommands();
  pollMidi();

  const ControlsInput input = readControls();
  updateMenu(input);

  // Holding the button down and turning steps through the oscillator shape pairs.
  bool waveChanged = false;
  if (menuEncoderChangesWave() && input.encoderDelta != 0)
  {
    synthStepWaveCombo(input.encoderDelta);
    waveChanged = true;
  }

  applyControls(input, menuLetsControlDrive);
  const bool volumeChanged = applyVolumeKnob();
  updateLastUsed();

  synthUpdate();
  showLfosOnEncoderLed();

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