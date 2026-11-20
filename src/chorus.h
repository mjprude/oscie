#pragma once

#include <Arduino.h>
#include <AudioStream.h>

// The Roland Juno-60's chorus, mode I: a bucket-brigade delay on each side, swept between a few
// milliseconds by one slow triangle, the right side's upside down from the left's, each mixed back
// with the dry sound. The delays' own filtering takes the top off the delayed sound, as the
// bucket-brigade chips' did. Inputs 0 and 1 are left and right, as are the outputs.
class AudioEffectJunoChorus : public AudioStream
{
public:
  // A power of two, longer than any delay sweep() takes.
  static constexpr int BUFFER_SAMPLES = 512;

  AudioEffectJunoChorus();

  // The triangle's rate, and the delays it sweeps between.
  void sweep(float hz, float minMs, float maxMs);
  // How much of the sound is delayed, 0-1. 0 is dry, and passes the input straight through
  // without doing any work; 0.5 is the Juno's, the dry and delayed sounds at dryAndWetGain each;
  // 1 is all delayed, a vibrato. Changes ramp across a block.
  void mix(float amount);
  void dryAndWetGain(float gain);

  void update() override;

private:
  audio_block_t *inputQueueArray[2];
  // Set from the loop, read in the audio interrupt.
  volatile float lfoIncrement = 0.0f; // cycles per sample
  volatile float centerDelay = 0.0f;  // samples
  volatile float delaySwing = 0.0f;   // samples either side of the center
  volatile float targetMix = 0.0f;
  volatile float fullGain = 1.0f;
  float currentMix = 0.0f;
  float lfoPhase = 0.0f; // 0-1 through the triangle
  float buffers[2][BUFFER_SAMPLES] = {};
  int writeIndex = 0;
  float toneStates[2] = {};
  int silentBlocks = 0; // in a row, with no input on either side
  bool needsClear = false;
};
