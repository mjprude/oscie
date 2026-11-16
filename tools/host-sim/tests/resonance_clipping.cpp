// Does the voice filter clip at high resonance? A patch with Q 5 and LFO 1 sweeping the cutoff
// across the notes' harmonics, through the real oscillators, pink noise, oscMix, filterMod and
// state-variable filter, then voiceMixA and voiceMixMain, over one full LFO cycle. The amp
// envelope is left out (the patch's sustain is 0.97).
//
// On 2026-11-15, Q 5 put a full-velocity voice's filter output at the rails 1-2% of the time, in
// bursts as the resonant peak crossed a harmonic; Q 2.5, or halving the filter's input at Q 5,
// peaked around 0.78. The mixers after it never clipped, even on a four-note chord.
#include <cmath>
#include <vector>

#include "filter_variable.h"
#include "harness.h"
#include "mixer.h"
#include "synth_dc.h"
#include "synth_pinknoise.h"
#include "synth_waveform.h"

// The patch, in the units synthUpdate() works out from its params.
constexpr float CUTOFF_HZ = 1494.0f;
constexpr float LFO_HZ = 0.25f;
constexpr float LFO_AMOUNT = 0.529f;
constexpr float LFO_CUTOFF_OCTAVES = 3.0f;
constexpr float FILTER_ENV_OCTAVES = 6.0f;
constexpr float OSC_LEVEL = 0.24f;
constexpr float OSC2_LEVEL = 0.4f;
constexpr float NOISE_GAIN = 0.65f * 0.155f;
constexpr float SHIFT_OCTAVES = 1.0f + 1.212f; // Octave +1, Pitch +1.21
constexpr float DETUNE_CENTS = 22.3f;

struct Voice
{
  AudioSynthWaveformModulated osc, detune;
  AudioMixer4 oscMix, filterMod;
  AudioFilterStateVariable filter;
};

void run(const std::vector<int> &notes, float q, float filterInputGain)
{
  AudioSynthWaveformDc constantOne;
  AudioSynthWaveform lfo1;
  AudioSynthNoisePink pinkNoise;
  AudioMixer4 lfoToOsc, pwmMod, voiceMixA, voiceMixMain;
  constantOne.amplitude(1.0f);
  lfo1.begin(WAVEFORM_SINE);
  lfo1.frequency(LFO_HZ);
  lfo1.amplitude(1.0f);
  pinkNoise.amplitude(1.0f);
  for (int ch = 0; ch < 4; ch++)
  {
    lfoToOsc.gain(ch, 0.0f); // no pitch target
    pwmMod.gain(ch, 0.0f);   // 50% pulse width, no PWM target
    voiceMixA.gain(ch, 0.35f);
    voiceMixMain.gain(ch, 0.8f);
  }

  std::vector<Voice *> voices;
  for (int note : notes)
  {
    Voice *v = new Voice;
    const float hz = 440.0f * powf(2.0f, (note - 69) / 12.0f + SHIFT_OCTAVES);
    for (AudioSynthWaveformModulated *osc : {&v->osc, &v->detune})
    {
      osc->begin(WAVEFORM_PULSE);
      osc->amplitude(OSC_LEVEL);
      osc->frequencyModulation(1.0f);
    }
    v->osc.frequency(hz);
    v->detune.frequency(hz * powf(2.0f, DETUNE_CENTS / 1200.0f));
    v->oscMix.gain(0, (1.0f - OSC2_LEVEL) * filterInputGain);
    v->oscMix.gain(1, OSC2_LEVEL * filterInputGain);
    v->oscMix.gain(2, NOISE_GAIN * filterInputGain);
    v->oscMix.gain(3, 0.0f);
    v->filterMod.gain(0, 0.0f); // Env Amt 0
    v->filterMod.gain(1, LFO_AMOUNT * LFO_CUTOFF_OCTAVES / FILTER_ENV_OCTAVES);
    v->filterMod.gain(2, 0.0f);
    v->filterMod.gain(3, 0.0f);
    v->filter.octaveControl(FILTER_ENV_OCTAVES);
    v->filter.frequency(CUTOFF_HZ);
    v->filter.resonance(q);
    voices.push_back(v);
  }

  Stat filterIn, filterOut, mixA, mixMain;
  const int blocks = (int)(AUDIO_SAMPLE_RATE_EXACT / LFO_HZ / AUDIO_BLOCK_SAMPLES);
  for (int block = 0; block < blocks; block++)
  {
    const bool measure = block > 8; // past the filters settling
    constantOne.update();
    lfo1.update();
    pinkNoise.update();
    wire(lfo1, 0, lfoToOsc, 0);
    lfoToOsc.update();
    wire(constantOne, 0, pwmMod, 0);
    wire(lfo1, 0, pwmMod, 1);
    pwmMod.update();
    int ch = 0;
    for (Voice *v : voices)
    {
      for (AudioSynthWaveformModulated *osc : {&v->osc, &v->detune})
      {
        wire(lfoToOsc, 0, *osc, 0);
        wire(pwmMod, 0, *osc, 1);
        osc->update();
      }
      wire(v->osc, 0, v->oscMix, 0);
      wire(v->detune, 0, v->oscMix, 1);
      wire(pinkNoise, 0, v->oscMix, 2);
      v->oscMix.update();
      wire(lfo1, 0, v->filterMod, 1);
      v->filterMod.update();
      wire(v->oscMix, 0, v->filter, 0);
      wire(v->filterMod, 0, v->filter, 1);
      v->filter.update();
      wire(v->filter, 0, voiceMixA, ch++);
      if (measure)
      {
        filterIn.add(v->oscMix.out[0]);
        filterOut.add(v->filter.out[0]);
      }
    }
    voiceMixA.update();
    wire(voiceMixA, 0, voiceMixMain, 0);
    voiceMixMain.update();
    if (measure)
    {
      mixA.add(voiceMixA.out[0]);
      mixMain.add(voiceMixMain.out[0]);
    }

    clearOut({&constantOne, &lfo1, &pinkNoise, &lfoToOsc, &pwmMod, &voiceMixA, &voiceMixMain});
    for (Voice *v : voices)
    {
      clearOut({&v->osc, &v->detune, &v->oscMix, &v->filterMod, &v->filter});
    }
  }

  printf("notes");
  for (int note : notes)
  {
    printf(" %d", note);
  }
  printf(", Q %.1f, filter input gain %.2f\n", q, filterInputGain);
  filterIn.print("filter in");
  filterOut.print("filter out");
  mixA.print("voiceMixA");
  mixMain.print("voiceMixMain");
  for (Voice *v : voices)
  {
    delete v;
  }
}

int main()
{
  for (float gain : {1.0f, 0.5f})
  {
    for (int note : {48, 55, 60, 67, 72})
    {
      run({note}, 5.0f, gain);
    }
    run({48, 52, 55, 60}, 5.0f, gain);
  }
  run({60}, 2.5f, 1.0f);
  run({48, 52, 55, 60}, 1.1f, 1.0f);
}
