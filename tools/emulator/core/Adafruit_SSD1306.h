// The 128x64 OLED: the real Adafruit GFX draws into the same page-ordered buffer the SSD1306
// driver keeps, and display() hands it to the panel instead of sending it over I2C.
#pragma once

#include <Adafruit_GFX.h>
#include <Wire.h>

#define SSD1306_BLACK 0
#define SSD1306_WHITE 1
#define SSD1306_INVERSE 2
#define BLACK SSD1306_BLACK
#define WHITE SSD1306_WHITE
#define INVERSE SSD1306_INVERSE
#define SSD1306_EXTERNALVCC 0x01
#define SSD1306_SWITCHCAPVCC 0x02

class Adafruit_SSD1306 : public Adafruit_GFX
{
public:
  Adafruit_SSD1306(uint8_t w, uint8_t h, TwoWire *twi = &Wire, int8_t rst_pin = -1, uint32_t clkDuring = 400000UL,
                   uint32_t clkAfter = 100000UL);
  ~Adafruit_SSD1306();

  bool begin(uint8_t switchvcc = SSD1306_SWITCHCAPVCC, uint8_t i2caddr = 0, bool reset = true,
             bool periphBegin = true);
  void display();
  void clearDisplay();
  void invertDisplay(bool i) override;
  void dim(bool dim);
  void drawPixel(int16_t x, int16_t y, uint16_t color) override;
  bool getPixel(int16_t x, int16_t y);
  uint8_t *getBuffer() { return buffer; }
  void ssd1306_command(uint8_t) {}
  void startscrollright(uint8_t, uint8_t) {}
  void startscrollleft(uint8_t, uint8_t) {}
  void stopscroll() {}

private:
  uint8_t *buffer = nullptr;
  bool inverted = false;
  bool dimmed = false;
};
