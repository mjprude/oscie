// The encoder board's seesaw chip: its encoder count and push switch come from the panel.
#pragma once

#include <Wire.h>

#define SEESAW_ADDRESS (0x49)

class Adafruit_seesaw : public Print
{
public:
  Adafruit_seesaw(TwoWire *i2c_bus = nullptr) {}
  bool begin(uint8_t addr = SEESAW_ADDRESS, int8_t flow = -1, bool reset = true) { return true; }
  void pinMode(uint8_t pin, uint8_t mode) {}
  bool digitalRead(uint8_t pin);
  int32_t getEncoderPosition(uint8_t encoder = 0);
  int32_t getEncoderDelta(uint8_t encoder = 0);
  void setEncoderPosition(int32_t pos, uint8_t encoder = 0);
  void enableEncoderInterrupt(uint8_t encoder = 0) {}
  size_t write(uint8_t) override { return 1; }
  using Print::write;
};
