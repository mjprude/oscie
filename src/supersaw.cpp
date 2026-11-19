#include "supersaw.h"

namespace
{

// Each saw's pitch offset from the middle one at full detune, as a fraction of its frequency.
constexpr float DETUNE_OFFSETS[AudioSynthSupersaw::NUM_SAWS] = {
    -0.11002313f, -0.06288439f, -0.01952356f, 0.0f, 0.01991221f, 0.06216538f, 0.10745242f};
constexpr int CENTER_SAW = 3;

// The JP-8000's detune knob, 0-1, to how much of DETUNE_OFFSETS it gives: barely anything across
// the first half, then fast.
float detuneCurve(float x)
{
  constexpr float coefficients[] = {10028.7312891634f, -50818.8652045924f, 111363.4808729368f, -138150.6761080548f,
                                    106649.6679158292f, -53046.9642751875f, 17019.9518580080f,  -3425.0836591318f,
                                    404.2703938388f,    -24.1878824391f,    0.6717417634f,      0.0030115596f};
  // Doubles: the terms nearly cancel, which float can't follow.
  double y = 0.0;
  for (float c : coefficients)
  {
    y = y * x + c;
  }
  return static_cast<float>(y);
}

// 2^x, to about 0.2 cents, for the pitch input.
inline float fastExp2(float x)
{
  const float whole = floorf(x);
  const float f = x - whole;
  const float p = 1.0f + f * (0.6960656f + f * (0.2244943f + f * 0.0794402f));
  union
  {
    float f;
    int32_t i;
  } bits = {p};
  bits.i += static_cast<int32_t>(whole) << 23;
  return bits.f;
}

// The correction that rounds off a saw's drop at phase 0, for a step of dt a sample.
inline float polyBlep(float phase, float dt)
{
  if (phase < dt)
  {
    const float t = phase / dt;
    return t + t - t * t - 1.0f;
  }
  if (phase > 1.0f - dt)
  {
    const float t = (phase - 1.0f) / dt;
    return t * t + t + t + 1.0f;
  }
  return 0.0f;
}

} // namespace

AudioSynthSupersaw::AudioSynthSupersaw() : AudioStream(1, inputQueueArray)
{
  // A different start for every saw of every instance.
  static uint32_t seed = 0x2545F491u;
  for (float &phase : phases)
  {
    seed = seed * 1664525u + 1013904223u;
    phase = (seed >> 8) * (1.0f / 16777216.0f);
  }
  mix(0.0f);
}

void AudioSynthSupersaw::frequency(float hz)
{
  baseIncrement = constrain(hz, 0.0f, AUDIO_SAMPLE_RATE_EXACT / 2.0f) / AUDIO_SAMPLE_RATE_EXACT;
}

void AudioSynthSupersaw::amplitude(float newLevel)
{
  level = constrain(newLevel, 0.0f, 1.0f);
}

void AudioSynthSupersaw::frequencyModulation(float octaves)
{
  modOctaves = constrain(octaves, 0.0f, 12.0f);
}

void AudioSynthSupersaw::spread(float amount)
{
  detune = detuneCurve(constrain(amount, 0.0f, 1.0f));
}

void AudioSynthSupersaw::mix(float amount)
{
  const float x = constrain(amount, 0.0f, 1.0f);
  const float center = -0.55366f * x + 0.99785f;
  const float side = -0.73764f * x * x + 1.2841f * x + 0.044372f;
  // Detuned apart, the saws add up by power, so this keeps the sum as loud as one saw at any mix.
  const float scale = 1.0f / sqrtf(center * center + (NUM_SAWS - 1) * side * side);
  centerGain = center * scale;
  sideGain = side * scale;
}

void AudioSynthSupersaw::update()
{
  audio_block_t *mod = receiveReadOnly(0);
  const float gain = level;
  if (gain == 0.0f)
  {
    if (mod)
    {
      release(mod);
    }
    return;
  }
  audio_block_t *block = allocate();
  if (!block)
  {
    if (mod)
    {
      release(mod);
    }
    return;
  }

  const float base = baseIncrement;
  const float spread = detune;
  float increments[NUM_SAWS];
  float gains[NUM_SAWS];
  float phase[NUM_SAWS];
  for (int k = 0; k < NUM_SAWS; ++k)
  {
    increments[k] = base * (1.0f + DETUNE_OFFSETS[k] * spread);
    gains[k] = gain * (k == CENTER_SAW ? centerGain : sideGain);
    phase[k] = phases[k];
  }
  const float modScale = modOctaves / 32768.0f;

  for (int i = 0; i < AUDIO_BLOCK_SAMPLES; ++i)
  {
    const float bend = mod ? fastExp2(mod->data[i] * modScale) : 1.0f;
    float sum = 0.0f;
    for (int k = 0; k < NUM_SAWS; ++k)
    {
      // Stays under half a cycle a sample, so the saw doesn't fold back down.
      const float dt = min(increments[k] * bend, 0.49f);
      float p = phase[k] + dt;
      if (p >= 1.0f)
      {
        p -= 1.0f;
      }
      phase[k] = p;
      sum += gains[k] * (2.0f * p - 1.0f - polyBlep(p, dt));
    }
    block->data[i] = static_cast<int16_t>(constrain(sum * 32767.0f, -32768.0f, 32767.0f));
  }

  for (int k = 0; k < NUM_SAWS; ++k)
  {
    phases[k] = phase[k];
  }
  if (mod)
  {
    release(mod);
  }
  transmit(block);
  release(block);
}
