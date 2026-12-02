/*
 * math_misc.h
 *
 *  Created on: 12 мар. 2022 г.
 *      Author: VHEMaster
 */

#ifndef MATH_MISC_H_
#define MATH_MISC_H_

#include "compiler.h"
#include "math_misc.h"
#include "interpolation.h"
#include <float.h>
#include <stddef.h>

#define MATH_MISC_FLOW_FACTOR_TABLE_SIZE  (32u)
#define MATH_MISC_FLOW_CRITICAL_DROP      (0.4717182123f)

extern const float math_misc_flow_factor_table[MATH_MISC_FLOW_FACTOR_TABLE_SIZE];

OPTIMIZE_FAST
STATIC_INLINE void math_minmax(const float *array, unsigned int size, float *pmin, float *pmax)
{
  float min = FLT_MAX;
  float max = -FLT_MAX;
  float value;

  while(size--) {
    value = *array++;
    if(value < min)
      min = value;
    if(value > max)
      max = value;
  }

  if(pmax)
    *pmax = max;
  if(pmin)
    *pmin = min;

}

OPTIMIZE_FAST
STATIC_INLINE float math_median(const float *array, unsigned int size)
{
  float value = 0;
  float sorted[size];
  unsigned char changed = 0;

  for(int i = 0; i < size; i++) {
    sorted[i] = array[i];
  }

  for (int i = 0; i < size - 1; i++) {
    changed = 0;
    for (int j = 0; j < size - i - 1; j++) {
      if (sorted[j] > sorted[j + 1]) {
        value = sorted[j];
        sorted[j] = sorted[j + 1];
        sorted[j + 1] = value;
        changed = 1;
      }
    }
    if(!changed)
      break;
  }

  value = sorted[size >> 1];

  return value;
}

OPTIMIZE_FAST
STATIC_INLINE int math_binary_search(const float *array, int start_index, int end_index, float element)
{
  int iterations = 0;
  while(start_index <= end_index && ++iterations < 256) {
    int middle = start_index + ((end_index - start_index ) >> 1);
    if (array[middle] <= element && array[middle + 1] > element)
      return middle;
    if (array[middle + 1] <= element)
      start_index = middle + 1;
    else if(array[middle] >= element)
      end_index = middle - 1;
  }
  return -1;
}

/* Find the left index of an interval in ascending float keys spaced stride bytes apart.
 * The caller supplies at least two keys and handles values outside [first, last).
 */
STATIC_INLINE size_t math_binary_search_strided(const void *array, size_t stride, size_t last, float element)
{
  const unsigned char *bytes = array;
  size_t low = 0;
  size_t high = last;

  while(high - low > 1) {
    size_t middle = low + (high - low) / 2;
    const float *key = (const float *)(bytes + middle * stride);
    if(element < *key) {
      high = middle;
    } else {
      low = middle;
    }
  }

  return low;
}

OPTIMIZE_FAST
STATIC_INLINE float math_calc_air_density_mgcc(float temperature, float pressure)
{
  const float R = 0.00287052874f;

  temperature += 273.15f;
  return pressure / (R * temperature);
}

OPTIMIZE_FAST
STATIC_INLINE float math_calc_ntc_thermistor(float calibration_temperature, float calibration_resistance, float beta, float resistance)
{
  float value;

  value = 1.0f / beta;
  value *= logf(resistance / calibration_resistance);
  value += 1.0f / (calibration_temperature + 273.15f);
  value = 1.0f / value;
  value -= 273.15f;

  return value;
}

OPTIMIZE_FAST
STATIC_INLINE float math_flow_factor(float relative_pressure_drop)
{
  const float critical_drop = MATH_MISC_FLOW_CRITICAL_DROP;
  const float critical_drop_inv = 1.0f / critical_drop;
  const uint32_t count = ITEMSOF(math_misc_flow_factor_table);

  sMathInterpolateInput input;
  float position;
  uint32_t index;

  position = CLAMPF(relative_pressure_drop, 0.0f, critical_drop) *
      ((float)(count - 1u) * critical_drop_inv);

  index = MIN((uint32_t)position, count - 2u);

  input.indexes[0] = index;
  input.indexes[1] = index + 1;
  input.mult = position - (float)index;

  return math_interpolate_1d_nolimit(&input, math_misc_flow_factor_table);
}

#endif /* MATH_MISC_H_ */
