// Helpers for driving Teensy Audio Library objects on the host. There's no audio interrupt or
// AudioConnection: each block, a test calls update() on every object in the order the real graph
// would (declaration order in synth.cpp), wiring each output into the next input by hand, then
// clearOut() on all of them.
#pragma once
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <initializer_list>
#include <AudioStream.h>

// src's output out goes to dst's input in, as an AudioConnection would. Call after src.update().
inline void wire(AudioStream &src, int out, AudioStream &dst, int in)
{
  audio_block_t *b = src.out[out];
  if (!b)
  {
    return;
  }
  b->ref_count++;
  dst.inputQueue[in] = b;
}

// Drops what each object transmitted this block. Call once every object has updated.
inline void clearOut(std::initializer_list<AudioStream *> objects)
{
  for (AudioStream *s : objects)
  {
    for (audio_block_t *&b : s->out)
    {
      if (b)
      {
        AudioStream::release(b);
        b = nullptr;
      }
    }
  }
}

// Peak level and how often a signal sits at the int16 rails, which is where the library clips.
struct Stat
{
  int peak = 0;
  long rails = 0;
  long n = 0;

  void add(const audio_block_t *b)
  {
    if (!b)
    {
      return;
    }
    for (int i = 0; i < AUDIO_BLOCK_SAMPLES; i++)
    {
      const int v = b->data[i];
      peak = std::max(peak, std::abs(v));
      if (v >= 32767 || v <= -32768)
      {
        rails++;
      }
      n++;
    }
  }

  void print(const char *name) const
  {
    printf("  %-12s peak %5.2f of full scale, at the rails %6.3f%% of samples\n", name, peak / 32767.0,
           100.0 * rails / std::max(1L, n));
  }
};
