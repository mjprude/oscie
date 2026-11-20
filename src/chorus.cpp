#include "chorus.h"

namespace
{

// The low-pass on the delayed sound, standing in for the filters around the Juno's
// bucket-brigade chips, which keep their clock out of the audio.
constexpr float BBD_TONE_HZ = 8000.0f;

inline int16_t saturate16(float x)
{
  return static_cast<int16_t>(x > 32767.0f ? 32767.0f : (x < -32768.0f ? -32768.0f : x));
}

} // namespace

AudioEffectJunoChorus::AudioEffectJunoChorus() : AudioStream(2, inputQueueArray) {}

void AudioEffectJunoChorus::sweep(float hz, float minMs, float maxMs, float maxWobble)
{
  const float samplesPerMs = AUDIO_SAMPLE_RATE_EXACT / 1000.0f;
  // Room for the swing and for the interpolation's second sample.
  const float longest = BUFFER_SAMPLES - 2.0f;
  const float lo = constrain(minMs * samplesPerMs, 1.0f, longest);
  const float hi = constrain(maxMs * samplesPerMs, lo, longest);
  lfoIncrement = hz / AUDIO_SAMPLE_RATE_EXACT;
  centerDelay = 0.5f * (lo + hi);
  // The triangle covers twice the swing each half cycle, so the delay changes by 4 * swing * hz
  // samples a second, and the pitch by that over the sample rate.
  const float widest = 0.5f * (hi - lo);
  delaySwing = hz > 0.0f ? min(widest, maxWobble * AUDIO_SAMPLE_RATE_EXACT / (4.0f * hz)) : widest;
}

void AudioEffectJunoChorus::mix(float amount)
{
  targetMix = constrain(amount, 0.0f, 1.0f);
}

void AudioEffectJunoChorus::dryAndWetGain(float gain)
{
  fullGain = gain;
}

void AudioEffectJunoChorus::update()
{
  const float from = currentMix;
  const float to = targetMix;
  currentMix = to;

  if (from == 0.0f && to == 0.0f)
  {
    // Dry: hand the input on untouched. The delays restart from silence when it comes back on.
    for (int side = 0; side < 2; ++side)
    {
      audio_block_t *in = receiveReadOnly(side);
      if (in)
      {
        transmit(in, side);
        release(in);
      }
    }
    needsClear = true;
    return;
  }
  if (needsClear)
  {
    memset(buffers, 0, sizeof(buffers));
    toneStates[0] = toneStates[1] = 0.0f;
    needsClear = false;
  }

  audio_block_t *in[2] = {receiveReadOnly(0), receiveReadOnly(1)};
  // Once the delays have run dry, silence in is silence out.
  silentBlocks = (in[0] || in[1]) ? 0 : silentBlocks + 1;
  if (silentBlocks * AUDIO_BLOCK_SAMPLES > BUFFER_SAMPLES)
  {
    return;
  }
  audio_block_t *out[2] = {allocate(), allocate()};
  if (!out[0] || !out[1])
  {
    for (int side = 0; side < 2; ++side)
    {
      if (in[side])
      {
        release(in[side]);
      }
      if (out[side])
      {
        release(out[side]);
      }
    }
    return;
  }

  const float toneCoefficient = 1.0f - expf(-2.0f * (float)M_PI * BBD_TONE_HZ / AUDIO_SAMPLE_RATE_EXACT);
  const float increment = lfoIncrement;
  const float center = centerDelay;
  const float fromSwing = currentSwing;
  const float toSwing = delaySwing;
  currentSwing = toSwing;
  const float gain = fullGain;
  for (int i = 0; i < AUDIO_BLOCK_SAMPLES; ++i)
  {
    const float mixNow = from + (to - from) * (i + 1) / AUDIO_BLOCK_SAMPLES;
    // Dry fades from 1 to gain as the delayed sound comes up to it, at the Juno's 0.5; then the
    // delayed sound rises to 1 as the dry fades out.
    const float dryGain = mixNow < 0.5f ? 1.0f + 2.0f * mixNow * (gain - 1.0f) : 2.0f * (1.0f - mixNow) * gain;
    const float wetGain = mixNow < 0.5f ? 2.0f * mixNow * gain : gain + (2.0f * mixNow - 1.0f) * (1.0f - gain);

    lfoPhase += increment;
    if (lfoPhase >= 1.0f)
    {
      lfoPhase -= 1.0f;
    }
    const float triangle = lfoPhase < 0.5f ? 4.0f * lfoPhase - 1.0f : 3.0f - 4.0f * lfoPhase;
    const float swing = fromSwing + (toSwing - fromSwing) * (i + 1) / AUDIO_BLOCK_SAMPLES;

    for (int side = 0; side < 2; ++side)
    {
      const float dry = in[side] ? in[side]->data[i] : 0.0f;
      float *buffer = buffers[side];
      buffer[writeIndex] = dry;

      // Linear between the two samples either side of the delay.
      const float delay = center + (side == 0 ? swing : -swing) * triangle;
      const int whole = static_cast<int>(delay);
      const float fraction = delay - whole;
      const float a = buffer[(writeIndex - whole) & (BUFFER_SAMPLES - 1)];
      const float b = buffer[(writeIndex - whole - 1) & (BUFFER_SAMPLES - 1)];
      const float delayed = a + fraction * (b - a);
      toneStates[side] += toneCoefficient * (delayed - toneStates[side]);

      out[side]->data[i] = saturate16(dry * dryGain + toneStates[side] * wetGain);
    }
    writeIndex = (writeIndex + 1) & (BUFFER_SAMPLES - 1);
  }

  for (int side = 0; side < 2; ++side)
  {
    transmit(out[side], side);
    release(out[side]);
    if (in[side])
    {
      release(in[side]);
    }
  }
}
