// The supersaw oscillator (src/supersaw.cpp): is it in tune, with and without the pitch input; how
// loud is it across Spread and Mix next to one library saw; does a voice playing it clip the filter
// at Q 5 more than the Saw+Saw pair does; and what does it cost next to one library oscillator?
//
// On 2026-11-19: in tune to 0.2 cents, bent or not. RMS matched one saw (0.139) at every Spread and
// Mix but Spread 0, where the saws share a pitch and their random phases decide it; peaks were
// about twice one saw's. Through the filter, C5 touched the rails 0.03% of the time (Saw+Saw peaked
// at 0.76). On the Mac it cost 14x a library saw, which needn't hold on the Teensy.
#include <chrono>
#include <cmath>
#include <vector>

// The Teensy core's, which the host stub leaves out.
template <class A, class B> auto min(A a, B b) { return a < b ? a : b; }
template <class T, class L, class H> T constrain(T x, L lo, H hi) { return x < lo ? lo : (x > hi ? hi : x); }

#include "../../../src/supersaw.cpp"
#include "filter_variable.h"
#include "harness.h"
#include "mixer.h"
#include "synth_dc.h"
#include "synth_waveform.h"

constexpr float OSC_LEVEL = 0.24f;

std::vector<float> render(AudioSynthSupersaw &saw, float seconds, AudioSynthWaveformDc *mod = nullptr)
{
  std::vector<float> out;
  const int blocks = (int)(AUDIO_SAMPLE_RATE_EXACT * seconds / AUDIO_BLOCK_SAMPLES);
  for (int b = 0; b < blocks; ++b)
  {
    if (mod)
    {
      mod->update();
      wire(*mod, 0, saw, 0);
    }
    saw.update();
    for (int i = 0; i < AUDIO_BLOCK_SAMPLES; ++i)
    {
      out.push_back(saw.out[0] ? saw.out[0]->data[i] / 32767.0f : 0.0f);
    }
    clearOut({&saw});
    if (mod)
    {
      clearOut({mod});
    }
  }
  return out;
}

// The strongest frequency within a semitone of hz, to a tenth of a cent (Goertzel).
float strongestNear(const std::vector<float> &x, float hz)
{
  float best = hz, bestPower = -1.0f;
  for (float cents = -100.0f; cents <= 100.0f; cents += 0.1f)
  {
    const float f = hz * powf(2.0f, cents / 1200.0f);
    const double w = 2.0 * M_PI * f / AUDIO_SAMPLE_RATE_EXACT;
    double s1 = 0, s2 = 0;
    const double c = 2.0 * cos(w);
    for (float v : x)
    {
      const double s = v + c * s1 - s2;
      s2 = s1;
      s1 = s;
    }
    const float power = (float)(s1 * s1 + s2 * s2 - c * s1 * s2);
    if (power > bestPower)
    {
      bestPower = power;
      best = f;
    }
  }
  return best;
}

void tuning()
{
  printf("Tuning (Spread 0, so every saw is on the note):\n");
  for (float hz : {110.0f, 440.0f, 1760.0f})
  {
    AudioSynthSupersaw saw;
    saw.amplitude(OSC_LEVEL);
    saw.frequency(hz);
    const float heard = strongestNear(render(saw, 2.0f), hz);
    printf("  %6.0fHz: %+.1f cents\n", hz, 1200.0f * log2f(heard / hz));
  }
  // Half of full scale into the pitch input, at 1 octave, is half an octave up.
  AudioSynthSupersaw saw;
  AudioSynthWaveformDc dc;
  dc.amplitude(0.5f);
  saw.amplitude(OSC_LEVEL);
  saw.frequency(440.0f);
  saw.frequencyModulation(1.0f);
  const float expected = 440.0f * sqrtf(2.0f);
  const float heard = strongestNear(render(saw, 2.0f, &dc), expected);
  printf("  440Hz bent half an octave: %+.1f cents off\n", 1200.0f * log2f(heard / expected));
}

void levels()
{
  AudioSynthWaveformModulated one;
  one.begin(WAVEFORM_SAWTOOTH);
  one.amplitude(OSC_LEVEL);
  one.frequency(220.0f);
  double sum = 0;
  int n = 0;
  for (int b = 0; b < 700; ++b)
  {
    one.update();
    for (int i = 0; i < AUDIO_BLOCK_SAMPLES; ++i, ++n)
    {
      const float v = one.out[0]->data[i] / 32767.0f;
      sum += v * v;
    }
    clearOut({&one});
  }
  printf("Levels at amplitude %.2f, 220Hz, 2s (one library saw: RMS %.3f, peak %.2f):\n", OSC_LEVEL, sqrt(sum / n),
         OSC_LEVEL);
  for (float spread : {0.0f, 0.5f, 0.8f, 1.0f})
  {
    for (float mixAmount : {0.0f, 0.5f, 1.0f})
    {
      AudioSynthSupersaw saw;
      saw.amplitude(OSC_LEVEL);
      saw.frequency(220.0f);
      saw.spread(spread);
      saw.mix(mixAmount);
      const std::vector<float> x = render(saw, 2.0f);
      double s = 0;
      float peak = 0;
      for (float v : x)
      {
        s += v * v;
        peak = fmaxf(peak, fabsf(v));
      }
      printf("  spread %.1f mix %.1f: RMS %.3f, peak %.2f\n", spread, mixAmount, sqrt(s / x.size()), peak);
    }
  }
}

// One voice or a chord, oscillator 1 (supersaw or library saw) and osc 2 (library saw, 40%) into
// the filter at Q 5, with a 0.25Hz sine sweeping the cutoff from 1494Hz up to 1.6 octaves either
// way, as resonance_clipping.cpp's patch does.
void filterClipping(bool supersaw, const std::vector<int> &notes)
{
  constexpr float LFO_HZ = 0.25f;
  AudioSynthWaveform lfo;
  lfo.begin(WAVEFORM_SINE);
  lfo.frequency(LFO_HZ);
  lfo.amplitude(1.0f);
  struct Voice
  {
    AudioSynthSupersaw saw;
    AudioSynthWaveformModulated osc, detune;
    AudioMixer4 oscMix, filterMod;
    AudioFilterStateVariable filter;
  };
  std::vector<Voice *> voices;
  for (int note : notes)
  {
    Voice *v = new Voice;
    const float hz = 440.0f * powf(2.0f, (note - 69) / 12.0f);
    v->saw.amplitude(supersaw ? OSC_LEVEL : 0.0f);
    v->saw.frequency(hz);
    v->saw.spread(0.5f);
    v->saw.mix(0.75f);
    v->osc.begin(WAVEFORM_SAWTOOTH);
    v->osc.amplitude(supersaw ? 0.0f : OSC_LEVEL);
    v->osc.frequency(hz);
    v->detune.begin(WAVEFORM_SAWTOOTH);
    v->detune.amplitude(OSC_LEVEL);
    v->detune.frequency(hz * powf(2.0f, 3.0f / 1200.0f));
    v->oscMix.gain(0, 0.6f);
    v->oscMix.gain(1, 0.4f);
    v->oscMix.gain(3, 0.6f);
    v->filterMod.gain(1, 0.529f * 3.0f / 6.0f);
    v->filter.octaveControl(6.0f);
    v->filter.frequency(1494.0f);
    v->filter.resonance(5.0f);
    voices.push_back(v);
  }
  Stat in, out;
  const int blocks = (int)(AUDIO_SAMPLE_RATE_EXACT / LFO_HZ / AUDIO_BLOCK_SAMPLES);
  for (int b = 0; b < blocks; ++b)
  {
    lfo.update();
    for (Voice *v : voices)
    {
      v->osc.update();
      v->detune.update();
      v->saw.update();
      wire(v->osc, 0, v->oscMix, 0);
      wire(v->detune, 0, v->oscMix, 1);
      wire(v->saw, 0, v->oscMix, 3);
      v->oscMix.update();
      wire(lfo, 0, v->filterMod, 1);
      v->filterMod.update();
      wire(v->oscMix, 0, v->filter, 0);
      wire(v->filterMod, 0, v->filter, 1);
      v->filter.update();
      if (b > 8)
      {
        in.add(v->oscMix.out[0]);
        out.add(v->filter.out[0]);
      }
      clearOut({&v->osc, &v->detune, &v->saw, &v->oscMix, &v->filterMod, &v->filter});
    }
    clearOut({&lfo});
  }
  printf("  %s, notes", supersaw ? "Supersaw+Saw" : "Saw+Saw     ");
  for (int note : notes)
  {
    printf(" %d", note);
  }
  printf(":\n");
  in.print("filter in");
  out.print("filter out");
  for (Voice *v : voices)
  {
    delete v;
  }
}

template <class T> double nsPerBlock(T &object)
{
  constexpr int BLOCKS = 20000;
  const auto start = std::chrono::steady_clock::now();
  for (int b = 0; b < BLOCKS; ++b)
  {
    object.update();
    clearOut({&object});
  }
  return std::chrono::duration<double, std::nano>(std::chrono::steady_clock::now() - start).count() / BLOCKS;
}

void cost()
{
  AudioSynthSupersaw saw;
  saw.amplitude(OSC_LEVEL);
  saw.frequency(220.0f);
  saw.spread(0.5f);
  saw.mix(0.75f);
  AudioSynthWaveformModulated one;
  one.begin(WAVEFORM_SAWTOOTH);
  one.amplitude(OSC_LEVEL);
  one.frequency(220.0f);
  nsPerBlock(saw); // warm up
  nsPerBlock(one);
  const double s = nsPerBlock(saw), o = nsPerBlock(one);
  printf("Cost on this Mac: supersaw %.0fns a block, library saw %.0fns: %.1fx\n", s, o, s / o);
}

int main()
{
  tuning();
  levels();
  printf("Filter at Q 5, cutoff swept:\n");
  for (bool supersaw : {false, true})
  {
    for (const std::vector<int> &notes : std::vector<std::vector<int>>{{48}, {60}, {72}, {48, 52, 55, 60}})
    {
      filterClipping(supersaw, notes);
    }
  }
  cost();
}
