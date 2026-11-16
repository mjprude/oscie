// I2C. The emulated devices (OLED, encoder) don't go through it; it only answers scans, with an
// acknowledgement from the addresses the real ones sit at.
#pragma once

#include "Arduino.h"

class TwoWire : public Stream
{
public:
  void begin() {}
  void setClock(uint32_t) {}
  void beginTransmission(uint8_t address) { address_ = address; }
  uint8_t endTransmission(bool = true);
  uint8_t requestFrom(uint8_t, uint8_t, bool = true) { return 0; }
  size_t write(uint8_t) override { return 1; }
  using Print::write;
  int available() override { return 0; }
  int read() override { return -1; }
  int peek() override { return -1; }

private:
  uint8_t address_ = 0;
};

extern TwoWire Wire, Wire1, Wire2;
