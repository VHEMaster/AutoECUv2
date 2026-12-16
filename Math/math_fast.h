/*
 * math_fast.h
 *
 *  Created on: 23 апр. 2022 г.
 *      Author: VHEMaster
 */

#ifndef MATH_FAST_H_
#define MATH_FAST_H_

#include "compiler.h"

STATIC_INLINE bool fast_isfinite(float number)
{
  union {
    float f;
    uint32_t i;
  } conv;

  conv.f = number;
  return ((((conv.i >> 23) & 0xFFu) - 0xFFu) >> 31);
}

STATIC_INLINE float fast_sqrt_asm(float number)
{
  float retval;

  __ASM("VSQRT.F32 %0,%1" : "=t"(retval) : "t"(number));

  return retval;
}

STATIC_INLINE float fast_sqrt_accurate(float number)
{
  const float half = 0.5f;

  union {
    float f;
    uint32_t i;
  } conv = {number};

  conv.i = 0x1FBD1DF5 + (conv.i >> 1);
  conv.f = half * (conv.f + number / conv.f);
  conv.f = half * (conv.f + number / conv.f);
  return conv.f;
}

STATIC_INLINE float fast_rsqrt_accurate(float number)
{
  const float x2 = number * 0.5f;
  const float threehalfs = 1.5f;

  union {
    float f;
    uint32_t i;
  } conv = {number};

  conv.i = 0x5F3759DF - (conv.i >> 1);
  conv.f *= threehalfs - x2 * conv.f * conv.f;
  conv.f *= threehalfs - x2 * conv.f * conv.f;
  return conv.f;
}

STATIC_INLINE float fast_log_accurate(float number)
{
  const uint32_t base = 0x3F2AAAABu;
  const float ln2 = 0.6931471805599453f;
  int32_t exponent;
  float r;
  float p;

  union {
    float f;
    uint32_t i;
  } conv = {number};

  exponent = conv.i >> 23;
  conv.i = ((conv.i - base) & 0x007FFFFFu) + base;
  exponent -= conv.i >> 23;

  r = conv.f - 1.0f;
  p = FMAF(r, 0.22182204f, -0.27009676f);
  p = FMAF(r, p, 0.33270794f);
  p = FMAF(r, p, -0.49971325f);
  p = FMAF(r * r, p, r);

  return FMAF(exponent, ln2, p);
}

#define fast_sqrt(x)    fast_sqrt_asm(x)
#define fast_rsqrt(x)   fast_rsqrt_accurate(x)
#define fast_log(x)     fast_log_accurate(x)

#endif /* MATH_FAST_H_ */
