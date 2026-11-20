// The Juno chorus (src/chorus.cpp): what dry-and-wet gain keeps its Juno mix (0.5) where the dry
// sound's level was, does the level hold across the rest of the mix knob, how near it takes a loud
// chord to the rails, how different it makes the two sides, and does its delay really sweep between
// the times it's given, narrowing at I+II's rate to hold the pitch wobble?
//
// On 2026-11-19: the left delay swept 1.68-5.33ms against 1.66-5.35 asked. Gain 0.7 kept single
// notes (C2, C6) within 0.3dB of dry and a four-note chord 1.1dB under, peaking at 0.91 with no
// clipping; 0.8 matched the chord but touched the rails. L/R correlation fell from 1 to 0.35-0.69.
// Across the rest of the knob (mix 0.25, 0.75, all delayed at 1) every case stayed within 1.5dB of
// dry and peaked under 0.81; all delayed, the sides' correlation fell to about 0 on C6 and the chord.
// With Chorus Rate: I (0.513Hz) and II (0.863Hz) swept the whole range; at 9.75Hz it narrowed to
// 3.31-3.72ms, the Juno's I+II 3.3-3.7.
//
// Sources are library saws at OSC_LEVEL, centered (the same into both sides), as the panner sends
// them. The rest of the graph is left out: it's the same with the chorus on or off.
#include <cmath>
#include <cstring>
#include <vector>

// The Teensy core's, which the host stub leaves out.
template <class A, class B> auto min(A a, B b) { return a < b ? a : b; }
template <class T, class L, class H> T constrain(T x, L lo, H hi) { return x < lo ? lo : (x > hi ? hi : x); }

#include "../../../src/chorus.cpp"
#include "harness.h"
#include "mixer.h"
#include "synth_waveform.h"

constexpr float OSC_LEVEL = 0.24f;
// Chorus I, as in defaults.h.
constexpr float RATE_HZ = 0.513f;
constexpr float MIN_MS = 1.66f;
constexpr float MAX_MS = 5.35f;
constexpr float MAX_WOBBLE = 0.008f;

struct Result
{
  double rms[2] = {};
  int peak = 0;
  long rails = 0;
  double correlation = 0; // between the sides
  long samples = 0;        // both sides'
};

// notes play together, each a saw at OSC_LEVEL, for one whole sweep.
Result run(const std::vector<float> &notes, float mix, float gain)
{
  std::vector<AudioSynthWaveform> saws(notes.size());
  for (size_t n = 0; n < notes.size(); ++n)
  {
    saws[n].begin(OSC_LEVEL, notes[n], WAVEFORM_SAWTOOTH);
  }
  AudioMixer4 sum;
  AudioEffectJunoChorus chorus;
  chorus.sweep(RATE_HZ, MIN_MS, MAX_MS, MAX_WOBBLE);
  chorus.mix(mix);
  chorus.dryAndWetGain(gain);

  Result r;
  double sums[2] = {}, cross = 0;
  long n = 0;
  const int blocks = (int)(AUDIO_SAMPLE_RATE_EXACT / RATE_HZ / AUDIO_BLOCK_SAMPLES) + 10;
  for (int b = 0; b < blocks; ++b)
  {
    for (size_t s = 0; s < saws.size(); ++s)
    {
      saws[s].update();
      wire(saws[s], 0, sum, s);
    }
    sum.update();
    wire(sum, 0, chorus, 0);
    wire(sum, 0, chorus, 1);
    chorus.update();
    if (b >= 10 && chorus.out[0] && chorus.out[1])
    {
      for (int i = 0; i < AUDIO_BLOCK_SAMPLES; ++i)
      {
        const int l = chorus.out[0]->data[i], rt = chorus.out[1]->data[i];
        sums[0] += (double)l * l;
        sums[1] += (double)rt * rt;
        cross += (double)l * rt;
        for (int v : {l, rt})
        {
          r.peak = std::max(r.peak, std::abs(v));
          r.rails += (v >= 32767 || v <= -32768);
        }
        ++n;
      }
    }
    std::vector<AudioStream *> all = {&sum, &chorus};
    for (auto &s : saws)
    {
      all.push_back(&s);
    }
    for (AudioStream *s : all)
    {
      for (audio_block_t *&o : s->out)
      {
        if (o)
        {
          AudioStream::release(o);
          o = nullptr;
        }
      }
    }
  }
  for (int side = 0; side < 2; ++side)
  {
    r.rms[side] = sqrt(sums[side] / n) / 32767.0;
  }
  r.correlation = cross / sqrt(sums[0] * sums[1]);
  r.samples = 2 * n;
  return r;
}

// An impulse into the left side, mix 1, at points through a few sweeps at hz: where the echo lands,
// in ms, against the range expected.
void sweepCheck(const char *name, float hz, float expectLo, float expectHi)
{
  printf("%s, %.3fHz: delay on the left should run %.2f-%.2fms\n ", name, hz, expectLo, expectHi);
  AudioEffectJunoChorus chorus;
  chorus.sweep(hz, MIN_MS, MAX_MS, MAX_WOBBLE);
  chorus.mix(1.0f);
  chorus.dryAndWetGain(0.5f);
  const int blocksPerSweep = std::max(120, (int)(AUDIO_SAMPLE_RATE_EXACT / hz / AUDIO_BLOCK_SAMPLES));
  float lo = 1e9f, hi = 0.0f;
  for (int b = 0; b < blocksPerSweep; ++b)
  {
    audio_block_t *in = AudioStream::allocate();
    memset(in->data, 0, sizeof(in->data));
    const bool ping = b % 3 == 0;
    if (ping)
    {
      in->data[0] = 20000;
    }
    chorus.inputQueue[0] = in;
    chorus.update();
    // Echoes land in the next block or two; follow this ping until the next.
    if (ping)
    {
      int best = -1;
      float bestValue = 0;
      std::vector<int16_t> trail(chorus.out[0]->data, chorus.out[0]->data + AUDIO_BLOCK_SAMPLES);
      for (audio_block_t *&o : chorus.out)
      {
        if (o)
        {
          AudioStream::release(o);
          o = nullptr;
        }
      }
      for (int extra = 0; extra < 2; ++extra)
      {
        chorus.update();
        trail.insert(trail.end(), chorus.out[0]->data, chorus.out[0]->data + AUDIO_BLOCK_SAMPLES);
        for (audio_block_t *&o : chorus.out)
        {
          if (o)
          {
            AudioStream::release(o);
            o = nullptr;
          }
        }
      }
      b += 2;
      for (size_t i = 1; i < trail.size(); ++i)
      {
        if (trail[i] > bestValue)
        {
          bestValue = trail[i];
          best = (int)i;
        }
      }
      const float ms = best * 1000.0f / AUDIO_SAMPLE_RATE_EXACT;
      lo = std::min(lo, ms);
      hi = std::max(hi, ms);
      continue;
    }
    for (audio_block_t *&o : chorus.out)
    {
      if (o)
      {
        AudioStream::release(o);
        o = nullptr;
      }
    }
  }
  printf(" got %.2f-%.2fms (the echo's peak lands on whole samples, and the low-pass smears it a little)\n", lo, hi);
}

int main()
{
  // I and II sweep the whole way; I+II's 9.75Hz narrows it to 0.008 / (4 * 9.75) s either side of
  // the middle: 3.30-3.71ms, as the Juno's I+II.
  const float mid = 0.5f * (MIN_MS + MAX_MS), narrow = 1000.0f * MAX_WOBBLE / (4.0f * 9.75f);
  sweepCheck("I", 0.513f, MIN_MS, MAX_MS);
  sweepCheck("II", 0.863f, MIN_MS, MAX_MS);
  sweepCheck("I+II", 9.75f, mid - narrow, mid + narrow);
  printf("\n");

  const float C3 = 130.81f, E3 = 164.81f, G3 = 196.0f, C4 = 261.63f, C2 = 65.41f, C6 = 1046.5f;
  struct Case
  {
    const char *name;
    std::vector<float> notes;
  };
  const Case cases[] = {
      {"C2 alone", {C2}},
      {"C6 alone", {C6}},
      {"C major x4", {C3, E3, G3, C4}},
  };

  for (const Case &c : cases)
  {
    const Result dry = run(c.notes, 0.0f, 1.0f);
    printf("%s: dry RMS %.3f, peak %.2f\n", c.name, dry.rms[0], dry.peak / 32767.0);
    for (float gain : {0.5f, 0.6f, 0.65f, 0.7f, 0.8f})
    {
      const Result r = run(c.notes, 0.5f, gain);
      printf("  gain %.2f: RMS L %.3f R %.3f (%+.1fdB), peak %.2f, rails %.3f%%, L/R correlation %.2f\n", gain,
             r.rms[0], r.rms[1], 20 * log10(r.rms[0] / dry.rms[0]), r.peak / 32767.0,
             100.0 * r.rails / std::max(1L, r.samples), r.correlation);
    }
    for (float mix : {0.25f, 0.75f, 1.0f})
    {
      const Result r = run(c.notes, mix, 0.7f);
      printf("  mix %.2f at 0.70: RMS L %.3f (%+.1fdB), peak %.2f, rails %.3f%%, L/R correlation %.2f\n", mix,
             r.rms[0], 20 * log10(r.rms[0] / dry.rms[0]), r.peak / 32767.0, 100.0 * r.rails / std::max(1L, r.samples),
             r.correlation);
    }
  }
}
