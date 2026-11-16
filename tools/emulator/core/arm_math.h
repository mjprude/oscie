// CMSIS-DSP: only its types are used by the sources the emulator compiles.
#pragma once
#include <stdint.h>
typedef float float32_t;
typedef double float64_t;
typedef int8_t q7_t;
typedef int16_t q15_t;
typedef int32_t q31_t;
typedef int64_t q63_t;

// Saturates a 64-bit value to 32 bits, as CMSIS does.
static inline q31_t clip_q63_to_q31(q63_t x)
{
  return ((q31_t)(x >> 32) != ((q31_t)x >> 31)) ? ((0x7FFFFFFF ^ ((q31_t)(x >> 63)))) : (q31_t)x;
}
