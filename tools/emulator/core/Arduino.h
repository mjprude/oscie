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

// map, min, max, constrain, sq, radians and degrees, verbatim from the Teensy core's wiring.h:
// libraries rely on their exact types (the reverb calls map() with floats).
#include <utility>
template <class T, class A, class B, class C, class D>
long map(T _x, A _in_min, B _in_max, C _out_min, D _out_max, typename std::enable_if<std::is_integral<T>::value >::type* = 0)
{
	// when the input number is an integer type, do all math as 32 bit signed long
	long x = _x, in_min = _in_min, in_max = _in_max, out_min = _out_min, out_max = _out_max;
	// Arduino's traditional algorithm
#if 0
	return (x - in_min) * (out_max - out_min) / (in_max - in_min) + out_min;
#endif
#if 0
	// st42's suggestion: https://github.com/arduino/Arduino/issues/2466#issuecomment-69873889
	if ((in_max - in_min) > (out_max - out_min)) {
		return (x - in_min) * (out_max - out_min+1) / (in_max - in_min+1) + out_min;
	} else {
		return (x - in_min) * (out_max - out_min) / (in_max - in_min) + out_min;
	}
#endif
	// first compute the ranges and check if input doesn't matter
	long in_range = in_max - in_min;
	long out_range = out_max - out_min;
	if (in_range == 0) return out_min + out_range / 2;
	// compute the numerator
	long num = (x - in_min) * out_range;
	// before dividing, add extra for proper round off (towards zero)
	if (out_range >= 0) {
		num += in_range / 2;
	} else {
		num -= in_range / 2;
	}
	// divide by input range and add output offset to complete map() compute
	long result = num / in_range + out_min;
	// fix "a strange behaviour with negative numbers" (see ArduinoCore-API issue #51)
	//   this step can be deleted if you don't care about non-linear output
	//   behavior extrapolating slightly beyond the mapped input & output range
	if (out_range >= 0) {
		if (in_range * num < 0) return result - 1;
	} else {
		if (in_range * num >= 0) return result + 1;
	}
	return result;
	// more conversation:
	// https://forum.pjrc.com/threads/44503-map()-function-improvements
}
// map() transforms input "x" from one numerical range to another.  For example, if
// you have analogInput() from 0 to 1023 and you want 5 to 25, use
// map(x, 0, 1023, 5, 25).  When "x" is an integer, the math is performed using
// integers and an integer number is returned.  When "x" is a floating point number,
// math is performed and result returned as floating point, to allow for fine grain
// mapping.
template <class T, class A, class B, class C, class D>
T map(T x, A in_min, B in_max, C out_min, D out_max, typename std::enable_if<std::is_floating_point<T>::value >::type* = 0)
{
	// when the input is a float or double, do all math using the input's type
	return (x - (T)in_min) * ((T)out_max - (T)out_min) / ((T)in_max - (T)in_min) + (T)out_min;
}
//#include <algorithm> // this isn't really needed, is it?  (slows down compiling)
#include <utility>
// https://forum.pjrc.com/threads/44596-Teensyduino-1-37-Beta-2-(Arduino-1-8-3-support)?p=145150&viewfull=1#post145150

// Returns the minimum of 2 input numbers.
template<class A, class B>
constexpr auto min(A&& a, B&& b) -> decltype(a < b ? std::forward<A>(a) : std::forward<B>(b)) {
  return a < b ? std::forward<A>(a) : std::forward<B>(b);
}
// Returns the maximum of 2 input numbers.
template<class A, class B>
constexpr auto max(A&& a, B&& b) -> decltype(a < b ? std::forward<A>(a) : std::forward<B>(b)) {
  return a >= b ? std::forward<A>(a) : std::forward<B>(b);
}
#define constrain(amt, low, high) ({ \
  typeof(amt) _amt = (amt); \
  typeof(low) _low = (low); \
  typeof(high) _high = (high); \
  (_amt < _low) ? _low : ((_amt > _high) ? _high : _amt); \
})
//#define round(x) ((long) __builtin_round(x))

#define radians(deg) ((deg)*DEG_TO_RAD)
#define degrees(rad) ((rad)*RAD_TO_DEG)
#define sq(x) ({ \
  typeof(x) _x = (x); \
  _x * _x; \
})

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
