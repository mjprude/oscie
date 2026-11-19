#include "lfo_waveform.h"

#include <synth_waveform.h> // AudioWaveformSine

namespace
{

// Each shape at a phase, 0 to 2^32 through its cycle. The sine is the library's table, interpolated
// as its sine wave does it.
float shapeValue(int shape, uint32_t phase)
{
  const float p = phase * (1.0f / 4294967296.0f);
  switch (shape)
  {
  case LFO_SHAPE_TRIANGLE:
    return (p < 0.25f) ? 4.0f * p : (p < 0.75f) ? 2.0f - 4.0f * p : 4.0f * p - 4.0f;
  case LFO_SHAPE_SQUARE:
    return (p < 0.5f) ? 1.0f : -1.0f;
  case LFO_SHAPE_SAW:
    return (p < 0.5f) ? 2.0f * p : 2.0f * p - 2.0f;
  default:
  {
    const uint32_t index = phase >> 24;
    const int32_t scale = (phase >> 8) & 0xFFFF;
    const int32_t sample =
        (AudioWaveformSine[index] * (0x10000 - scale) + AudioWaveformSine[index + 1] * scale) >> 16;
    return sample * (1.0f / 32767.0f);
  }
  }
}

// Where in its cycle each shape peaks, as a phase. The square's top is the start of its cycle; the
// saw's is just before it drops, halfway.
uint32_t peakPhase(int shape)
{
  switch (shape)
  {
  case LFO_SHAPE_SQUARE:
    return 0;
  case LFO_SHAPE_SAW:
    return 0x80000000u;
  default:
    return 0x40000000u;
  }
}

} // namespace

void AudioSynthLfo::frequency(float hz)
{
  increment = (hz > 0.0f) ? static_cast<uint32_t>(hz * (4294967296.0f / AUDIO_SAMPLE_RATE_EXACT)) : 0;
}

void AudioSynthLfo::update()
{
  const uint32_t inc = increment;
  const int shape = currentShape;
  if (inc == 0)
  {
    phase = BEFORE_START;
    lastValue = 0.0f;
    return;
  }
  audio_block_t *block = allocate();
  if (!block)
  {
    phase += inc * AUDIO_BLOCK_SAMPLES;
    return;
  }

  float value = 0.0f;
  for (int i = 0; i < AUDIO_BLOCK_SAMPLES; ++i)
  {
    const uint32_t previous = phase;
    phase += inc;
    // Did this sample pass the peak, wrapping round the end of the cycle or not?
    if (phase - peakPhase(shape) < phase - previous)
    {
      peakCount = peakCount + 1;
    }
    value = shapeValue(shape, phase);
    block->data[i] = static_cast<int16_t>(value * 32767.0f);
  }
  lastValue = value;
  transmit(block);
  release(block);
}
