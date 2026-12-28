/*
 * interpolation.c
 *
 *  Created on: 10 мар. 2022 г.
 *      Author: VHEMaster
 */

#include "interpolation.h"
#include "math_misc.h"
#include "compiler.h"

OPTIMIZE_FAST
sMathInterpolateInput math_interpolate_input(float value, const float *table, uint32_t size)
{
  sMathInterpolateInput result = {0};
  uint32_t idx0, idx1;
  float val0, val1;
  int find_index = -1;

  if(value != value || size == 0)
    return result;

  if(size == 1)
  {
    idx0 = 0;
    idx1 = 0;
    val0 = table[0];
    val1 = table[0];
  }
  else if(value <= table[1])
  {
    idx0 = 0;
    idx1 = 1;
    val0 = table[idx0];
    val1 = table[idx1];
  }
  else if(value >= table[size - 2])
  {
    idx0 = size - 2;
    idx1 = size - 1;
    val0 = table[idx0];
    val1 = table[idx1];
  }
  else
  {
    find_index = math_binary_search(table, 0, size - 1, value);
    if(find_index >= 0) {
      idx0 = find_index;
      idx1 = find_index + 1;
      val0 = table[idx0];
      val1 = table[idx1];
    } else {
      idx0 = 0;
      idx1 = 0;
      val0 = 0;
      val1 = 0;
    }
  }

  result.indexes[0] = idx0;
  result.indexes[1] = idx1;

  if(val1 != val0)
    result.mult = (value - val0) / (val1 - val0);
  else result.mult = 1.0f;

  return result;
}

OPTIMIZE_FAST
sMathInterpolateInput math_interpolate_input_offset(float value, const float *table, uint32_t size, uint32_t offset)
{
  sMathInterpolateInput result = {0};
  uint32_t idx0, idx1;
  float val0, val1;
  int find_index = -1;
  uint32_t offset_items = offset / sizeof(*table);

  if(value != value || size == 0)
    return result;

  if(size == 1)
  {
    idx0 = 0;
    idx1 = 0;
    val0 = table[0];
    val1 = table[0];
  }
  else if(value <= table[1 * offset_items])
  {
    idx0 = 0;
    idx1 = 1;
    val0 = table[idx0 * offset_items];
    val1 = table[idx1 * offset_items];
  }
  else if(value >= table[(size - 2)  * offset_items])
  {
    idx0 = size - 2;
    idx1 = size - 1;
    val0 = table[idx0 * offset_items];
    val1 = table[idx1 * offset_items];
  }
  else
  {
    find_index = math_binary_search_strided(table, offset, size - 1, value);
    if(find_index >= 0) {
      idx0 = find_index;
      idx1 = find_index + 1;
      val0 = table[idx0 * offset_items];
      val1 = table[idx1 * offset_items];
    } else {
      idx0 = 0;
      idx1 = 0;
      val0 = 0;
      val1 = 0;
    }
  }

  result.indexes[0] = idx0;
  result.indexes[1] = idx1;

  if(val1 != val0)
    result.mult = (value - val0) / (val1 - val0);
  else result.mult = 1.0f;

  return result;
}

OPTIMIZE_FAST
float math_interpolate_1d_limit(const sMathInterpolateInput *input, const float *table)
{
  float result;
  float output[2];
  float mult = CLAMPF(input->mult, 0.0f, 1.0f);

  output[0] = table[input->indexes[0]];
  output[1] = table[input->indexes[1]];

  result = (output[1] - output[0]) * mult + output[0];

  return result;
}

OPTIMIZE_FAST
float math_interpolate_1d_nolimit(const sMathInterpolateInput *input, const float *table)
{
  float result;
  float output[2];

  output[0] = table[input->indexes[0]];
  output[1] = table[input->indexes[1]];

  result = (output[1] - output[0]) * input->mult + output[0];

  return result;
}

OPTIMIZE_FAST
float math_interpolate_1d_ex(const sMathInterpolateInput *input, const float *table, bool limit)
{
  if(limit) {
    return math_interpolate_1d_limit(input, table);
  } else {
    return math_interpolate_1d_nolimit(input, table);
  }

}

OPTIMIZE_FAST
float math_interpolate_2d_limit(const sMathInterpolateInput *input_x, const sMathInterpolateInput *input_y,
    uint32_t x_size, const float (*table)[x_size])
{
  float result = 0.0f;
  float output_1d[2];
  float input_2d[2][2];
  float mult[2];

  mult[0] = CLAMPF(input_x->mult, 0.0f, 1.0f);
  mult[1] = CLAMPF(input_y->mult, 0.0f, 1.0f);

  input_2d[0][0] = table[input_y->indexes[0]][input_x->indexes[0]];
  input_2d[0][1] = table[input_y->indexes[0]][input_x->indexes[1]];
  input_2d[1][0] = table[input_y->indexes[1]][input_x->indexes[0]];
  input_2d[1][1] = table[input_y->indexes[1]][input_x->indexes[1]];

  output_1d[0] = (input_2d[0][1] - input_2d[0][0]) * mult[0] + input_2d[0][0];
  output_1d[1] = (input_2d[1][1] - input_2d[1][0]) * mult[0] + input_2d[1][0];
  result = (output_1d[1] - output_1d[0]) * mult[1] + output_1d[0];

  return result;
}

OPTIMIZE_FAST
float math_interpolate_2d_nolimit(const sMathInterpolateInput *input_x, const sMathInterpolateInput *input_y,
    uint32_t x_size, const float (*table)[x_size])
{
  float result = 0.0f;
  float output_1d[2];
  float input_2d[2][2];

  input_2d[0][0] = table[input_y->indexes[0]][input_x->indexes[0]];
  input_2d[0][1] = table[input_y->indexes[0]][input_x->indexes[1]];
  input_2d[1][0] = table[input_y->indexes[1]][input_x->indexes[0]];
  input_2d[1][1] = table[input_y->indexes[1]][input_x->indexes[1]];

  output_1d[0] = (input_2d[0][1] - input_2d[0][0]) * input_x->mult + input_2d[0][0];
  output_1d[1] = (input_2d[1][1] - input_2d[1][0]) * input_x->mult + input_2d[1][0];
  result = (output_1d[1] - output_1d[0]) * input_y->mult + output_1d[0];

  return result;
}

OPTIMIZE_FAST
float math_interpolate_2d_ex(const sMathInterpolateInput *input_x, const sMathInterpolateInput *input_y,
    uint32_t x_size, const float (*table)[x_size], bool limit)
{
  if(limit) {
    return math_interpolate_2d_limit(input_x, input_y, x_size, table);
  } else {
    return math_interpolate_2d_nolimit(input_x, input_y, x_size, table);
  }
}

OPTIMIZE_FAST
float math_interpolate_2d_point(const sMathInterpolateInput *input_x, const sMathInterpolateInput *input_y,
    uint32_t x_size, const float (*table)[x_size])
{
  float result = 0.0f;
  uint8_t index_x = 0;
  uint8_t index_y = 0;

  if(input_x->mult >= 0.5f)
    index_x = 1;
  if(input_y->mult >= 0.5f)
    index_y = 1;

  result = table[input_y->indexes[index_y]][input_x->indexes[index_x]];

  return result;
}

OPTIMIZE_FAST
float math_interpolate_1d_set(const sMathInterpolateInput *input, float *table, float new_value, float limit_l, float limit_h)
{
  float previous;
  float diff;
  float output[2];

  output[0] = table[input->indexes[0]];
  output[1] = table[input->indexes[1]];

  previous = (output[1] - output[0]) * input->mult + output[0];

  diff = new_value - previous;

  table[input->indexes[0]] = output[0] + diff * (1.0f - input->mult);
  table[input->indexes[1]] = output[1] + diff * input->mult;


  for(int i = 0; i < 2; i++) {
    if(table[input->indexes[i]] > limit_h)
      table[input->indexes[i]] = limit_h;
    else if(table[input->indexes[i]] < limit_l)
      table[input->indexes[i]] = limit_l;
  }

  return diff;
}

OPTIMIZE_FAST
float math_interpolate_2d_set(const sMathInterpolateInput *input_x, const sMathInterpolateInput *input_y,
    uint32_t x_size, float (*table)[x_size], float new_value, float limit_l, float limit_h)
{
  float previous;
  float diff;
  float output_1d[2];
  float input_2d[2][2];

  input_2d[0][0] = table[input_y->indexes[0]][input_x->indexes[0]];
  input_2d[0][1] = table[input_y->indexes[0]][input_x->indexes[1]];
  input_2d[1][0] = table[input_y->indexes[1]][input_x->indexes[0]];
  input_2d[1][1] = table[input_y->indexes[1]][input_x->indexes[1]];

  output_1d[0] = (input_2d[0][1] - input_2d[0][0]) * input_x->mult + input_2d[0][0];
  output_1d[1] = (input_2d[1][1] - input_2d[1][0]) * input_x->mult + input_2d[1][0];
  previous = (output_1d[1] - output_1d[0]) * input_y->mult + output_1d[0];
  diff = new_value - previous;

  table[input_y->indexes[0]][input_x->indexes[0]] = input_2d[0][0] + diff * (1.0f - input_x->mult) * (1.0f - input_y->mult);
  table[input_y->indexes[0]][input_x->indexes[1]] = input_2d[0][1] + diff * input_x->mult * (1.0f - input_y->mult);
  table[input_y->indexes[1]][input_x->indexes[0]] = input_2d[1][0] + diff * (1.0f - input_x->mult) * input_y->mult;
  table[input_y->indexes[1]][input_x->indexes[1]] = input_2d[1][1] + diff * input_x->mult * input_y->mult;

  for(int i = 0; i < 2; i++) {
    for(int j = 0; j < 2; j++) {
      if(table[input_y->indexes[i]][input_x->indexes[j]] > limit_h)
        table[input_y->indexes[i]][input_x->indexes[j]] = limit_h;
      else if(table[input_y->indexes[i]][input_x->indexes[j]] < limit_l)
        table[input_y->indexes[i]][input_x->indexes[j]] = limit_l;
    }
  }

  return diff;
}

OPTIMIZE_FAST
float math_interpolate_2d_set_point(const sMathInterpolateInput *input_x, const sMathInterpolateInput *input_y,
    uint32_t x_size, float (*table)[x_size], float new_value, float limit_l, float limit_h)
{
  float previous;
  float diff;
  uint8_t index_x = 0;
  uint8_t index_y = 0;

  if(input_x->mult >= 0.5f)
    index_x = 1;
  if(input_y->mult >= 0.5f)
    index_y = 1;

  previous = table[input_y->indexes[index_y]][input_x->indexes[index_x]];
  diff = new_value - previous;

  if(new_value > limit_h)
    new_value = limit_h;
  else if(new_value < limit_l)
    new_value = limit_l;

  table[input_y->indexes[index_y]][input_x->indexes[index_x]] = new_value;

  return diff;
}

OPTIMIZE_FAST
float math_interpolate_1d_offset(const sMathInterpolateInput *input, const float *table, uint32_t offset)
{
  float result;
  float output[2];
  uint32_t offset_items = offset / sizeof(*table);

  output[0] = table[input->indexes[0] * offset_items];
  output[1] = table[input->indexes[1] * offset_items];

  result = (output[1] - output[0]) * input->mult + output[0];

  return result;
}

OPTIMIZE_FAST
float math_interpolate(float input_left, float input_mid, float input_right, float base_left, float base_right)
{
  float result;
  float mult;

  if(input_right == input_left) {
    result = (base_left + base_right) * 0.5f;
  } else {
    mult = (input_mid - input_left) / (input_right - input_left);
    result = (base_right - base_left) * mult + base_left;
  }

  return result;
}

float math_interpolate_1d_step(float value, float step, const float *output, uint32_t size)
{
  float position;
  uint32_t index;

  if(size == 0u || !(step > 0.0f)) {
    return 0.0f;
  }

  position = value / step;
  if(!(position > 0.0f)) {
    return output[0];
  }
  if(position >= (float)(size - 1u)) {
    return output[size - 1u];
  }

  index = (uint32_t)position;
  
  return output[index] + (position - index) * (output[index + 1u] - output[index]);
}

OPTIMIZE_FAST
ITCM_FUNC float math_interpolate_1d_direct(float value, const float *input, const float *output, uint32_t size)
{
  uint32_t idx0, idx1;
  float val0, val1;
  int find_index = -1;
  float mult, result;

  if(value != value || size == 0)
    return 0;

  if(size == 1)
  {
    idx0 = 0;
    idx1 = 0;
    val0 = input[0];
    val1 = input[0];
  }
  else if(value <= input[1])
  {
    idx0 = 0;
    idx1 = 1;
    val0 = input[idx0];
    val1 = input[idx1];
  }
  else if(value >= input[size - 2])
  {
    idx0 = size - 2;
    idx1 = size - 1;
    val0 = input[idx0];
    val1 = input[idx1];
  }
  else
  {
    find_index = math_binary_search(input, 0, size - 1, value);
    if(find_index >= 0) {
      idx0 = find_index;
      idx1 = find_index + 1;
      val0 = input[idx0];
      val1 = input[idx1];
    } else {
      idx0 = 0;
      idx1 = 0;
      val0 = 0;
      val1 = 0;
    }
  }

  if(val1 != val0)
    mult = (value - val0) / (val1 - val0);
  else mult = 1.0f;


  result = (output[idx1] - output[idx0]) * mult + output[idx0];

  return result;
}

uint32_t math_interpolate_1d_window(const sMathInterpolateInput *input, float threshold, uint32_t indexes[2])
{
  uint32_t count = 0;

  if(input->mult < 0.0f || input->mult > 1.0f || threshold < 0.0f || threshold > 1.0f)
    return 0;

  if(1.0f - input->mult >= threshold)
    indexes[count++] = input->indexes[0];
  if(input->mult >= threshold && (!count || input->indexes[1] != indexes[0]))
    indexes[count++] = input->indexes[1];

  return count;
}

uint32_t math_interpolate_2d_window(const sMathInterpolateInput *input_x, const sMathInterpolateInput *input_y,
    uint32_t x_size, float threshold, uint32_t indexes[4])
{
  uint32_t x[2], y[2];
  uint32_t nx = math_interpolate_1d_window(input_x, threshold, x);
  uint32_t ny = math_interpolate_1d_window(input_y, threshold, y);
  uint32_t count = 0;

  for(uint32_t j = 0; j < ny; j++) {
    for(uint32_t i = 0; i < nx; i++)
      indexes[count++] = y[j] * x_size + x[i];
  }

  return count;
}
