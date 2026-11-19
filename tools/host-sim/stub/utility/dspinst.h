// Portable versions of the Cortex-M7 instructions the library's dspinst.h wraps in asm, with the
// same semantics (smmul, smmulr, smmlar, ssat asr, smulwb, smulwt, pkhbt, qadd16).
#pragma once
#include <cstdint>
static inline int32_t multiply_32x32_rshift32(int32_t a, int32_t b) {
	return (int32_t)(((int64_t)a * b) >> 32);
}
static inline int32_t multiply_32x32_rshift32_rounded(int32_t a, int32_t b) {
	return (int32_t)(((int64_t)a * b + 0x80000000LL) >> 32);
}
static inline int32_t multiply_accumulate_32x32_rshift32_rounded(int32_t sum, int32_t a, int32_t b) {
	return (int32_t)((((int64_t)sum << 32) + (int64_t)a * b + 0x80000000LL) >> 32);
}
static inline int32_t signed_saturate_rshift(int32_t val, int bits, int rshift) {
	int32_t v = val >> rshift, max = (1 << (bits - 1)) - 1, min = -(1 << (bits - 1));
	return v > max ? max : (v < min ? min : v);
}
static inline int32_t signed_multiply_32x16b(int32_t a, uint32_t b) {
	return (int32_t)(((int64_t)a * (int16_t)(b & 0xFFFF)) >> 16);
}
static inline int32_t signed_multiply_32x16t(int32_t a, uint32_t b) {
	return (int32_t)(((int64_t)a * (int16_t)(b >> 16)) >> 16);
}
// smlawb/smlawt: the add wraps, as the instruction's does (it only sets the Q flag).
static inline int32_t signed_multiply_accumulate_32x16b(int32_t sum, int32_t a, uint32_t b) {
	return (int32_t)((uint32_t)sum + (uint32_t)signed_multiply_32x16b(a, b));
}
static inline int32_t signed_multiply_accumulate_32x16t(int32_t sum, int32_t a, uint32_t b) {
	return (int32_t)((uint32_t)sum + (uint32_t)signed_multiply_32x16t(a, b));
}
static inline uint32_t pack_16b_16b(int32_t a, int32_t b) {
	return ((uint32_t)a << 16) | ((uint32_t)b & 0xFFFF);
}
static inline uint32_t signed_add_16_and_16(uint32_t a, uint32_t b) {
	auto sat = [](int32_t v) { return (uint32_t)(uint16_t)(int16_t)(v > 32767 ? 32767 : (v < -32768 ? -32768 : v)); };
	return (sat((int16_t)(a >> 16) + (int16_t)(b >> 16)) << 16) | sat((int16_t)a + (int16_t)b);
}
static uint32_t q_flag = 0; // the APSR Q bit, set by saturating instructions
static inline int32_t substract_32_saturate(uint32_t a, uint32_t b) {
	int64_t r = (int64_t)(int32_t)a - (int32_t)b;
	if (r > INT32_MAX) { q_flag = 1; return INT32_MAX; }
	if (r < INT32_MIN) { q_flag = 1; return INT32_MIN; }
	return (int32_t)r;
}
static inline uint32_t get_q_psr(void) { return q_flag; }
static inline void clr_q_psr(void) { q_flag = 0; }
static inline uint32_t pack_16t_16t(int32_t a, int32_t b) {
	return ((uint32_t)a & 0xFFFF0000) | (((uint32_t)b >> 16) & 0xFFFF);
}
