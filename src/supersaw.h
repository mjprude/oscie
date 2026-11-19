#pragma once

#include <Arduino.h>
#include <AudioStream.h>

// Seven saws, one in the middle and three either side detuned from it, summed: the Roland JP-8000's
// supersaw, with its detune and mix curves as Adam Szabo measured them ("How to Emulate the
// Super Saw", 2010). Each saw runs free from a random phase, so no two notes start alike, and the
// saws are PolyBLEP-smoothed, so high notes don't alias. Input 0 bends the pitch, as the library's
// modulated waveforms' does: full scale is frequencyModulation()'s octaves.
class AudioSynthSupersaw : public AudioStream
{
public:
  static constexpr int NUM_SAWS = 7;

  AudioSynthSupersaw();

  void frequency(float hz);
  // The level the sum averages (RMS) as loud as a single saw at this amplitude. 0 silences it, and
  // it skips its work and sends nothing.
  void amplitude(float level);
  void frequencyModulation(float octaves);
  // Both 0-1, along the JP-8000's knobs: spread is how far the outer saws are detuned from the
  // middle one, and mix how loud they are against it.
  void spread(float amount);
  void mix(float amount);

  void update() override;

private:
  audio_block_t *inputQueueArray[1];
  // Set from the loop, read in the audio interrupt.
  volatile float baseIncrement = 0.0f; // cycles per sample
  volatile float level = 0.0f;
  volatile float modOctaves = 1.0f;
  volatile float detune = 0.0f;
  volatile float centerGain = 1.0f;
  volatile float sideGain = 0.0f;
  float phases[NUM_SAWS]; // 0-1 through each saw's cycle
};
