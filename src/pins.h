#pragma once

#include <Arduino.h>
#include <Wire.h>

// Every Teensy 4.1 pin the synth uses, and the ones still free.
//
// Set here:
//   Keys              2, 3, 4, 5, 9, 28-37
//   Sliders and pots  A10-A17 (pins 24-27, 38-41)
//   Volume knob       A8 (pin 22)
//   OLED and encoder  Wire1: 16 (SCL1), 17 (SDA1)
//
// Fixed by the libraries, so not set here:
//   Audio shield Rev D  I2S on 7 (OUT1A), 8 (IN1), 20 (LRCLK1), 21 (BCLK1), 23 (MCLK1), and the
//                       SGTL5000's control bus, Wire: 18 (SDA), 19 (SCL)
//   Patches             the built-in SD slot (BUILTIN_SDCARD), on its own pads, not header pins
//
//
// Free:
//   0, 1    Serial1 RX/TX; the natural pair for a 5-pin DIN MIDI port
//   14      A0
//   15      A1, unless the audio shield's volume thumbwheel is fitted, which uses it
//   6       unless a memory chip is fitted under the audio shield (its chip select)
//   10-13   SPI, wired to the audio shield's SD slot and memory chip: usable while those are
//           empty, or shared with other SPI parts. 13 also lights the onboard LED.
// The pads underneath (42-54) belong to the built-in SD slot and the optional PSRAM/flash.

// The keyboard, lowest key first. Each plays MIDI_FIRST_NOTE plus its position.
constexpr int keyPins[] = {2, 3, 4, 5, 9, 32, 31, 30, 29, 28, 33, 34, 35, 36, 37};

// The knobs, in S1-S4, P1-P4 order.
constexpr int controlPins[] = {A13, A12, A11, A10, A17, A16, A15, A14};

// The volume knob: a pot of its own, apart from the sliders and pots, so no set or layout moves it.
constexpr int VOLUME_KNOB_PIN = A8;

// The OLED and the encoder share this I2C bus.
#define PERIPHERAL_WIRE Wire1

// Not Teensy pins: the encoder's push switch and LED, on the encoder board's seesaw chip.
constexpr int ENCODER_SWITCH_PIN = 24;
constexpr int ENCODER_LED_PIN = 6;
