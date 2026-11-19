// Does the LFO object (src/lfo_waveform.cpp) play each shape as meant and peak once a cycle? 2Hz
// for 20 cycles of each, checking each block's last sample against value() and the biggest step
// between samples.
//
// On 2026-11-19: each shape peaked once a cycle, the square's first one, where it starts, included,
// and value() matched the output. Sine and triangle stepped at most 0.0003 a sample; the only big
// steps were the square's and saw's own drops.
#include <cmath>

// The firmware source, compiled into the test, since run.sh only copies library files.
#include "../../../src/lfo_waveform.cpp"
#include "harness.h"

int main()
{
  const char *names[] = {"sine", "triangle", "square", "saw"};
  for (int shape = 0; shape < NUM_LFO_SHAPES; ++shape)
  {
    AudioSynthLfo lfo;
    lfo.shape(shape);
    lfo.frequency(2.0f);
    const int blocks = (int)(AUDIO_SAMPLE_RATE_EXACT * 10.0f / AUDIO_BLOCK_SAMPLES);
    int last = 0, mismatches = 0, maxStep = 0, bigStepsMidCycle = 0, samples = 0;
    float minV = 1, maxV = -1;
    const int samplesPerCycle = (int)(AUDIO_SAMPLE_RATE_EXACT / 2.0f);
    for (int b = 0; b < blocks; ++b)
    {
      lfo.update();
      audio_block_t *out = lfo.out[0];
      for (int i = 0; i < AUDIO_BLOCK_SAMPLES; ++i, ++samples)
      {
        const int v = out->data[i];
        const int step = abs(v - last);
        if (samples > 0)
        {
          maxStep = std::max(maxStep, step);
          const int intoCycle = samples % samplesPerCycle;
          const bool nearEnd = intoCycle < 2 || intoCycle > samplesPerCycle - 2;
          const bool nearHalf = abs(intoCycle - samplesPerCycle / 2) < 2;
          if (step > 1000 && !nearEnd && !(nearHalf && (shape == LFO_SHAPE_SQUARE || shape == LFO_SHAPE_SAW)))
          {
            bigStepsMidCycle++;
          }
        }
        last = v;
        minV = fminf(minV, v / 32767.0f);
        maxV = fmaxf(maxV, v / 32767.0f);
      }
      if (fabsf(lfo.value() - out->data[AUDIO_BLOCK_SAMPLES - 1] / 32767.0f) > 0.001f)
      {
        mismatches++;
      }
      clearOut({&lfo});
    }
    printf("%-8s peaks %u in %.0f cycles, range %+.3f to %+.3f, biggest step %.4f, big steps mid-cycle %d, "
           "value() mismatches %d\n",
           names[shape], lfo.peaks(), samples / (float)samplesPerCycle, minV, maxV, maxStep / 32767.0f,
           bigStepsMidCycle, mismatches);
  }
}
