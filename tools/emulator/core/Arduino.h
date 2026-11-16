// The Teensy core, for the Mac: pins, time, Serial and usbMIDI, backed by the emulator's panel
// (host.h) instead of hardware.
#pragma once

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef __cplusplus
#include <type_traits>

#include "Print.h"

typedef uint8_t byte;
typedef bool boolean;

#define HIGH 1
#define LOW 0
#define INPUT 0
#define OUTPUT 1
#define INPUT_PULLUP 2
#define INPUT_PULLDOWN 3

#ifndef PI
#define PI 3.1415926535897932384626433832795
#endif
#define HALF_PI 1.5707963267948966192313216916398
#define TWO_PI 6.283185307179586476925286766559
#define DEG_TO_RAD 0.017453292519943295769236907684886
#define RAD_TO_DEG 57.295779513082320876798154814105

// Teensy 4.1's analog pins.
enum
{
  A0 = 14, A1, A2, A3, A4, A5, A6, A7, A8, A9, A10, A11, A12, A13,
  A14 = 38, A15, A16, A17
};

template <class A, class B>
constexpr auto min(const A &a, const B &b) -> typename std::common_type<A, B>::type
{
  return (b < a) ? b : a;
}
template <class A, class B>
constexpr auto max(const A &a, const B &b) -> typename std::common_type<A, B>::type
{
  return (a < b) ? b : a;
}
template <class T, class L, class H>
constexpr T constrain(T x, L low, H high)
{
  return x < low ? low : (x > high ? high : x);
}
template <class T>
constexpr T sq(T x)
{
  return x * x;
}
template <class T>
constexpr T radians(T deg)
{
  return deg * DEG_TO_RAD;
}
template <class T>
constexpr T degrees(T rad)
{
  return rad * RAD_TO_DEG;
}
inline long map(long x, long inMin, long inMax, long outMin, long outMax)
{
  return (x - inMin) * (outMax - outMin) / (inMax - inMin) + outMin;
}

uint32_t millis();
uint32_t micros();
void delay(uint32_t ms);
void delayMicroseconds(uint32_t us);
inline void yield() {}

void pinMode(uint8_t pin, uint8_t mode);
int digitalRead(uint8_t pin);
void digitalWrite(uint8_t pin, uint8_t value);
int analogRead(uint8_t pin);
void analogReadResolution(unsigned int bits);

int32_t random(int32_t howbig);
int32_t random(int32_t howsmall, int32_t howbig);
void randomSeed(uint32_t seed);

char *dtostrf(double value, int width, unsigned int precision, char *buf);

inline void arm_dcache_flush_delete(void *, uint32_t) {}
inline void arm_dcache_flush(void *, uint32_t) {}
inline void *extmem_malloc(size_t size) { return malloc(size); }
inline void extmem_free(void *p) { free(p); }

// Calls a function at a steady interval. Nothing here needs one (the emulator's audio output
// drives the audio library), so it never fires.
class IntervalTimer
{
public:
  template <typename F, typename P>
  bool begin(F, P) { return true; }
  void end() {}
};

// The USB serial port: the terminal the emulator runs in.
class HostSerial : public Stream
{
public:
  void begin(unsigned long) {}
  explicit operator bool() const { return true; }
  int available() override;
  int read() override;
  int peek() override;
  size_t write(uint8_t b) override;
  size_t write(const uint8_t *buffer, size_t size) override;
  using Print::write;
  void flush() override;
};
extern HostSerial Serial;

// usbMIDI: the emulator's CoreMIDI ports.
class HostMidi
{
public:
  enum
  {
    InvalidType = 0x00,
    NoteOff = 0x80,
    NoteOn = 0x90,
    AfterTouchPoly = 0xA0,
    ControlChange = 0xB0,
    ProgramChange = 0xC0,
    AfterTouchChannel = 0xD0,
    PitchBend = 0xE0,
    SystemExclusive = 0xF0,
  };
  typedef void (*NoteHandler)(uint8_t channel, uint8_t note, uint8_t velocity);
  typedef void (*ControlHandler)(uint8_t channel, uint8_t control, uint8_t value);

  void begin() {}
  void setHandleNoteOn(NoteHandler f) { noteOn_ = f; }
  void setHandleNoteOff(NoteHandler f) { noteOff_ = f; }
  void setHandleControlChange(ControlHandler f) { controlChange_ = f; }
  bool read(uint8_t channel = 0);
  uint8_t getType() const { return type_; }
  uint8_t getChannel() const { return channel_; }
  uint8_t getData1() const { return data1_; }
  uint8_t getData2() const { return data2_; }
  void sendNoteOn(uint8_t note, uint8_t velocity, uint8_t channel);
  void sendNoteOff(uint8_t note, uint8_t velocity, uint8_t channel);
  void sendControlChange(uint8_t control, uint8_t value, uint8_t channel);
  void send_now() {}

private:
  NoteHandler noteOn_ = nullptr;
  NoteHandler noteOff_ = nullptr;
  ControlHandler controlChange_ = nullptr;
  uint8_t type_ = 0, channel_ = 0, data1_ = 0, data2_ = 0;
};
extern HostMidi usbMIDI;
#endif // __cplusplus
