// The Audio library, for the Mac: the real objects synth-101 uses, plus stand-ins for the parts
// that are hardware — the I2S output (the Mac's speakers), the USB audio output (silent) and the
// SGTL5000 codec (its volume controls become gains on the output).
#pragma once

#include <Arduino.h>
#include <AudioStream.h>

#include "effect_delay.h"
#include "effect_envelope.h"
#include "effect_fade.h"
#include "effect_multiply.h"
#include "effect_waveshaper.h"
#include "filter_biquad.h"
#include "filter_variable.h"
#include "mixer.h"
#include "record_queue.h"
#include "synth_dc.h"
#include "synth_pinknoise.h"
#include "synth_waveform.h"

#define AudioNoInterrupts() (NVIC_DISABLE_IRQ(IRQ_SOFTWARE))
#define AudioInterrupts() (NVIC_ENABLE_IRQ(IRQ_SOFTWARE))

// Takes each block's left and right for the panel's audio callback, which runs the graph.
class AudioOutputI2S : public AudioStream
{
public:
  AudioOutputI2S();
  void begin() {}
  void update() override;

private:
  audio_block_t *inputQueueArray[2];
};

// The USB audio interface to the computer. The emulator plays through the Mac instead.
class AudioOutputUSB : public AudioStream
{
public:
  AudioOutputUSB() : AudioStream(2, inputQueueArray) {}
  void begin() {}
  void update() override;

private:
  audio_block_t *inputQueueArray[2];
};

// The codec's two volume controls, as the real chip sets them: the headphone amp in 0.5dB steps
// from +12dB (volume 1) down, and the DAC from 0dB (dacVolume 1) down to mute (0), also in 0.5dB
// steps, ramping between levels when dacVolumeRamp() is on.
class AudioControlSGTL5000
{
public:
  bool enable() { return true; }
  bool disable() { return true; }
  bool volume(float n);
  bool volume(float left, float right) { return volume(left); }
  unsigned short dacVolume(float n);
  unsigned short dacVolume(float left, float right) { return dacVolume(left); }
  bool dacVolumeRamp();
  bool dacVolumeRampLinear() { return dacVolumeRamp(); }
  bool dacVolumeRampDisable();
  bool muteHeadphone();
  bool unmuteHeadphone();
  bool muteLineout() { return true; }
  bool unmuteLineout() { return true; }
  bool inputSelect(int) { return true; }
  bool lineInLevel(uint8_t) { return true; }
  bool lineOutLevel(uint8_t) { return true; }
  bool micGain(unsigned int) { return true; }
};
