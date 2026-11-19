#pragma once

#include <Arduino.h>
#include <AudioStream.h>

#include "params.h"

// An LFO for the audio graph: sine, triangle, square or saw. Unlike the library's waveforms, it
// tells the loop where it is, so the params nudged in software follow the same wave and the
// encoder's LED flashes at its real peaks. Every shape but the square starts and ends its cycle at
// 0, rising, as the library's do; the square is up for the first half.
class AudioSynthLfo : public AudioStream
{
public:
  AudioSynthLfo() : AudioStream(0, nullptr) {}

  // 0 silences it and puts it back to the start of its cycle.
  void frequency(float hz);
  // An LfoShape. It takes over straight away.
  void shape(int lfoShape) { currentShape = lfoShape; }

  // The output, -1 to 1, as of the end of the last block.
  float value() const { return lastValue; }
  // How many times it has peaked: once a cycle, at the top of the shape it's playing.
  uint32_t peaks() const { return peakCount; }

  void update() override;

private:
  volatile uint32_t increment = 0;
  volatile int currentShape = LFO_SHAPE_SINE;
  volatile float lastValue = 0.0f;
  volatile uint32_t peakCount = 0;
  // Stopped, it waits just short of the end of a cycle, so its first sample starts one and a peak at
  // the very start (the square's) counts.
  static constexpr uint32_t BEFORE_START = 0xFFFFFFFFu;
  uint32_t phase = BEFORE_START;
};
