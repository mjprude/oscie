// Portable versions of every helper in the Audio library's utility/dspinst.h, which wraps
// Cortex-M7 instructions in asm. Each matches its instruction (named alongside) bit for bit:
// rounding, saturation, which half-word. Defining dspinst_h_ keeps the real header out.
#ifndef dspinst_h_
#define dspinst_h_

#include <stdint.h>

// The APSR's Q flag, set by the saturating instructions.
static uint32_t host_q_flag = 0;

static inline int16_t lo16(uint32_t x) { return (int16_t)(x & 0xFFFF); }
static inline int16_t hi16(uint32_t x) { return (int16_t)(x >> 16); }

static inline int32_t host_ssat(int64_t v, int bits)
{
  const int64_t max = (1LL << (bits - 1)) - 1, min = -(1LL << (bits - 1));
  if (v > max) { host_q_flag = 1; return (int32_t)max; }
  if (v < min) { host_q_flag = 1; return (int32_t)min; }
  return (int32_t)v;
}

// ssat val, bits, asr rshift
static inline int32_t signed_saturate_rshift(int32_t val, int bits, int rshift) { return host_ssat(val >> rshift, bits); }
// ssat 16
static inline int16_t saturate16(int32_t val) { return (int16_t)host_ssat(val, 16); }
// smulwb, smulwt
static inline int32_t signed_multiply_32x16b(int32_t a, uint32_t b) { return (int32_t)(((int64_t)a * lo16(b)) >> 16); }
static inline int32_t signed_multiply_32x16t(int32_t a, uint32_t b) { return (int32_t)(((int64_t)a * hi16(b)) >> 16); }
// smmul, smmulr, smmlar, smmlsr
static inline int32_t multiply_32x32_rshift32(int32_t a, int32_t b) { return (int32_t)(((int64_t)a * b) >> 32); }
static inline int32_t multiply_32x32_rshift32_rounded(int32_t a, int32_t b)
{
  return (int32_t)(((int64_t)a * b + 0x80000000LL) >> 32);
}
static inline int32_t multiply_accumulate_32x32_rshift32_rounded(int32_t sum, int32_t a, int32_t b)
{
  return (int32_t)((int64_t)(((uint64_t)(int64_t)sum << 32) + (uint64_t)((int64_t)a * b) + 0x80000000ULL) >> 32);
}
static inline int32_t multiply_subtract_32x32_rshift32_rounded(int32_t sum, int32_t a, int32_t b)
{
  return (int32_t)((int64_t)(((uint64_t)(int64_t)sum << 32) - (uint64_t)((int64_t)a * b) + 0x80000000ULL) >> 32);
}
// pkhtb ..., asr #16; pkhtb; pkhbt ..., lsl #16
static inline uint32_t pack_16t_16t(int32_t a, int32_t b) { return ((uint32_t)a & 0xFFFF0000) | (((uint32_t)b >> 16) & 0xFFFF); }
static inline uint32_t pack_16t_16b(int32_t a, int32_t b) { return ((uint32_t)a & 0xFFFF0000) | ((uint32_t)b & 0xFFFF); }
static inline uint32_t pack_16b_16b(int32_t a, int32_t b) { return ((uint32_t)a << 16) | ((uint32_t)b & 0xFFFF); }
static inline uint32_t pack_16x16(int32_t a, int32_t b) { return pack_16b_16b(a, b); }
// qadd16, qsub16 (these leave Q alone), shadd16, shsub16
static inline uint32_t host_sat16(int32_t v) { return (uint16_t)(int16_t)(v > 32767 ? 32767 : (v < -32768 ? -32768 : v)); }
static inline uint32_t signed_add_16_and_16(uint32_t a, uint32_t b)
{
  return (host_sat16(hi16(a) + hi16(b)) << 16) | host_sat16(lo16(a) + lo16(b));
}
static inline int32_t signed_subtract_16_and_16(int32_t a, int32_t b)
{
  return (int32_t)((host_sat16(hi16(a) - hi16(b)) << 16) | host_sat16(lo16(a) - lo16(b)));
}
static inline int32_t signed_halving_add_16_and_16(int32_t a, int32_t b)
{
  return (int32_t)(((uint32_t)(uint16_t)((hi16(a) + hi16(b)) >> 1) << 16) | (uint16_t)((lo16(a) + lo16(b)) >> 1));
}
static inline int32_t signed_halving_subtract_16_and_16(int32_t a, int32_t b)
{
  return (int32_t)(((uint32_t)(uint16_t)((hi16(a) - hi16(b)) >> 1) << 16) | (uint16_t)((lo16(a) - lo16(b)) >> 1));
}
// smlawb, smlawt: the add wraps (and would set Q)
static inline int32_t signed_multiply_accumulate_32x16b(int32_t sum, int32_t a, uint32_t b)
{
  return (int32_t)((uint32_t)sum + (uint32_t)(int32_t)(((int64_t)a * lo16(b)) >> 16));
}
static inline int32_t signed_multiply_accumulate_32x16t(int32_t sum, int32_t a, uint32_t b)
{
  return (int32_t)((uint32_t)sum + (uint32_t)(int32_t)(((int64_t)a * hi16(b)) >> 16));
}
static inline uint32_t logical_and(uint32_t a, uint32_t b) { return a & b; }
// smuad, smuadx: the add wraps (and would set Q)
static inline int32_t multiply_16tx16t_add_16bx16b(uint32_t a, uint32_t b)
{
  return (int32_t)((uint32_t)(hi16(a) * hi16(b)) + (uint32_t)(lo16(a) * lo16(b)));
}
static inline int32_t multiply_16tx16b_add_16bx16t(uint32_t a, uint32_t b)
{
  return (int32_t)((uint32_t)(hi16(a) * lo16(b)) + (uint32_t)(lo16(a) * hi16(b)));
}
// smlald, smlaldx
static inline int64_t multiply_accumulate_16tx16t_add_16bx16b(int64_t sum, uint32_t a, uint32_t b)
{
  return sum + (int64_t)hi16(a) * hi16(b) + (int64_t)lo16(a) * lo16(b);
}
static inline int64_t multiply_accumulate_16tx16b_add_16bx16t(int64_t sum, uint32_t a, uint32_t b)
{
  return sum + (int64_t)hi16(a) * lo16(b) + (int64_t)lo16(a) * hi16(b);
}
// smulbb, smulbt, smultb, smultt
static inline int32_t multiply_16bx16b(uint32_t a, uint32_t b) { return lo16(a) * lo16(b); }
static inline int32_t multiply_16bx16t(uint32_t a, uint32_t b) { return lo16(a) * hi16(b); }
static inline int32_t multiply_16tx16b(uint32_t a, uint32_t b) { return hi16(a) * lo16(b); }
static inline int32_t multiply_16tx16t(uint32_t a, uint32_t b) { return hi16(a) * hi16(b); }
// qsub
static inline int32_t substract_32_saturate(uint32_t a, uint32_t b) { return host_ssat((int64_t)(int32_t)a - (int32_t)b, 32); }
// smull, then the 64-bit product shifted right by 31 - z
static inline int32_t FRACMUL_SHL(int32_t x, int32_t y, int z) { return (int32_t)(((int64_t)x * y) >> (31 - z)); }
// mrs APSR; clearing it
static inline uint32_t get_q_psr(void) { return host_q_flag; }
static inline void clr_q_psr(void) { host_q_flag = 0; }

#endif
