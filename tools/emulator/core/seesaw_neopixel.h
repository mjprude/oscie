// The encoder's RGB LED, shown on the panel.
#pragma once

#include <Wire.h>

#include "Adafruit_seesaw.h"

typedef uint16_t neoPixelType;
#define NEO_GRB ((1 << 6) | (1 << 4) | (0 << 2) | (2))
#define NEO_RGB ((0 << 6) | (0 << 4) | (1 << 2) | (2))
#define NEO_KHZ800 0x0000

class seesaw_NeoPixel
{
public:
  seesaw_NeoPixel(uint16_t n, uint8_t p = 6, neoPixelType t = NEO_GRB + NEO_KHZ800, TwoWire *Wi = nullptr) {}
  bool begin(uint8_t addr = SEESAW_ADDRESS, int8_t flow = -1) { return true; }
  void show();
  void setPixelColor(uint16_t n, uint32_t c) { color_ = c; }
  void setPixelColor(uint16_t n, uint8_t r, uint8_t g, uint8_t b) { color_ = (uint32_t(r) << 16) | (g << 8) | b; }
  void setBrightness(uint8_t b) { brightness_ = b; }
  void clear() { color_ = 0; }
  static uint32_t Color(uint8_t r, uint8_t g, uint8_t b) { return (uint32_t(r) << 16) | (g << 8) | b; }

private:
  uint32_t color_ = 0;
  uint8_t brightness_ = 0; // 0 is full, as in the real library
};
