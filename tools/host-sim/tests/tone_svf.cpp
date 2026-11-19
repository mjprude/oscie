// Can Tone move from a biquad to a state-variable filter, so the LFOs can sweep it per sample
// instead of the loop stepping its coefficients (which crackled at 5Hz)? A hot sawtooth and a
// full-scale square, as Drive can put out, through each filter at Q 0.707, then through the SVF
// with LFO 1 sweeping it 2.5 octaves either way at 5Hz.
//
// On 2026-11-19, unswept, the SVF matched the biquad's level within 0.02dB from 500Hz to 16kHz
// (at 16kHz it needs Q 0.85 to stay stable), and clipped no more than the biquad, which overshoots
// a hot saw into the rails above 8kHz. Swept up to 18kHz it needs Q 1.1, and a 0.95 saw then sat
// at the rails 1.9% of the time, against the biquad's 0.4% unswept. Real input is quieter than
// that.
#include <cmath>

#include "filter_biquad.h"
#include "filter_variable.h"
#include "harness.h"
#include "mixer.h"
#include "synth_waveform.h"

constexpr float NOTE_HZ = 110.0f;

struct Rms
{
  double sum = 0;
  long n = 0;
  void add(const audio_block_t *b)
  {
    if (!b)
    {
      return;
    }
    for (int i = 0; i < AUDIO_BLOCK_SAMPLES; i++)
    {
      sum += (double)b->data[i] * b->data[i];
      n++;
    }
  }
  double db() const { return 10.0 * log10(sum / n / (32767.0 * 32767.0)); }
};

// The Q stableResonance() in synth.cpp gives for a cutoff and how far above it modulation reaches.
float stableQ(float hz, float modOctaves)
{
  const float f = fminf(1.282f, (float)M_PI * hz * powf(2.0f, modOctaves) / AUDIO_SAMPLE_RATE_EXACT);
  return fmaxf(0.707f, 1.01f * 2.0f * f / (4.0f - f * f));
}

void run(short wave, float level, float toneHz, float lfoHz, float lfoOctaves)
{
  AudioSynthWaveform osc, lfo;
  AudioMixer4 toneMod;
  AudioFilterBiquad biquad;
  AudioFilterStateVariable svf;
  osc.begin(level, NOTE_HZ, wave);
  lfo.begin(WAVEFORM_SINE);
  lfo.frequency(lfoHz);
  lfo.amplitude(lfoOctaves > 0.0f ? 1.0f : 0.0f);
  for (int ch = 0; ch < 4; ch++)
  {
    toneMod.gain(ch, 0.0f);
  }
  toneMod.gain(0, lfoOctaves / 5.0f);
  biquad.setLowpass(0, toneHz, 0.707f);
  svf.octaveControl(5.0f);
  svf.frequency(toneHz);
  const float q = stableQ(toneHz, lfoOctaves);
  svf.resonance(q);

  Stat inStat, biquadStat, svfStat;
  Rms biquadRms, svfRms;
  const int blocks = (int)(AUDIO_SAMPLE_RATE_EXACT * 2.0f / AUDIO_BLOCK_SAMPLES);
  for (int block = 0; block < blocks; block++)
  {
    const bool measure = block > 8;
    osc.update();
    lfo.update();
    wire(lfo, 0, toneMod, 0);
    toneMod.update();
    wire(osc, 0, biquad, 0);
    biquad.update();
    wire(osc, 0, svf, 0);
    wire(toneMod, 0, svf, 1);
    svf.update();
    if (measure)
    {
      inStat.add(osc.out[0]);
      biquadStat.add(biquad.out[0]);
      biquadRms.add(biquad.out[0]);
      svfStat.add(svf.out[0]);
      svfRms.add(svf.out[0]);
    }
    clearOut({&osc, &lfo, &toneMod, &biquad, &svf});
  }

  printf("%s %.2f, Tone %.0fHz, SVF Q %.3f", wave == WAVEFORM_SAWTOOTH ? "saw" : "square", level, toneHz, q);
  if (lfoOctaves > 0.0f)
  {
    printf(", LFO %.0fHz +-%.1f oct", lfoHz, lfoOctaves);
  }
  printf("\n");
  inStat.print("in");
  biquadStat.print("biquad");
  svfStat.print("svf");
  printf("  biquad %.2fdB, svf %.2fdB (svf %+.2fdB)\n", biquadRms.db(), svfRms.db(), svfRms.db() - biquadRms.db());
}

int main()
{
  for (short wave : {WAVEFORM_SAWTOOTH, WAVEFORM_SQUARE})
  {
    const float level = wave == WAVEFORM_SQUARE ? 1.0f : 0.95f;
    for (float hz : {500.0f, 2000.0f, 8000.0f, 16000.0f})
    {
      run(wave, level, hz, 0.0f, 0.0f);
    }
    for (float hz : {500.0f, 4000.0f, 16000.0f})
    {
      run(wave, level, hz, 5.0f, 2.5f);
    }
  }
}
