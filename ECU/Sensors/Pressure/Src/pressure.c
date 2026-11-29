/*
 * pressure.c
 *
 *  Created on: Nov 29, 2026
 *      Author: VHEMaster
 */

#include "pressure.h"
#include "compiler.h"
#include "interpolation.h"
#include <string.h>

error_t pressure_init(pressure_ctx_t *ctx, const pressure_init_ctx_t *init_ctx)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(ctx == NULL || init_ctx == NULL, err = E_PARAM);

    memset(ctx, 0u, sizeof(pressure_ctx_t));
    memcpy(&ctx->init, init_ctx, sizeof(pressure_init_ctx_t));

    ctx->ready = true;

  } while(0);

  return err;
}

static void pressure_gpio_input_cb(ecu_gpio_input_pin_t pin, ecu_gpio_input_level_t level, void *usrdata)
{
  pressure_ctx_t *ctx = (pressure_ctx_t *)usrdata;
  if(ctx == NULL || !ctx->configured || ctx->config.signal_mode != PRESSURE_SIGNAL_MODE_FREQUENCY) {
    return;
  }

  time_us_t now = time_now_us();
  uint8_t index = ctx->input_freq_index;
  if(level == ECU_IN_LEVEL_LOW) {
    index = 0;
  } else if(level == ECU_IN_LEVEL_HIGH) {
    index = 1;
  }

  time_us_t previous = ctx->input_freq_times[index];
  time_delta_us_t delta = time_diff(now, previous);
  if(previous == 0 || delta >= PRESSURE_FREQ_TIMEOUT_US) {
    ctx->input_freq_values[index] = 0.0f;
  } else if(delta > 0) {
    ctx->input_freq_values[index] = (float)TIME_US_IN_S / (float)delta;
  }

  ctx->input_freq_times[index] = now;
  if(++ctx->input_freq_index >= PRESSURE_FREQ_ITEMS_COUNT) {
    ctx->input_freq_index = 0;
  }
  ctx->freq_last_time = now;
}

error_t pressure_configure(pressure_ctx_t *ctx, const pressure_config_t *config)
{
  error_t err = E_OK;
  bool support = false;

  do {
    BREAK_IF_ACTION(ctx == NULL || config == NULL, err = E_PARAM);
    BREAK_IF_ACTION((unsigned)config->signal_mode >= PRESSURE_SIGNAL_MODE_MAX, err = E_PARAM);
    BREAK_IF_ACTION((unsigned)config->calc_mode >= PRESSURE_CALC_MODE_MAX, err = E_PARAM);

    BREAK_IF_ACTION(ctx->ready == false, err = E_NOTRDY);

    if(config->enabled && config->calc_mode != PRESSURE_CALC_MODE_OFFSET_GAIN) {
      const pressure_config_signal_mode_cfg_t *signal = &config->signal_to_value[config->signal_mode];
      BREAK_IF_ACTION(signal->table.items < PRESSURE_RELATION_ITEMS_MIN ||
          signal->table.items > PRESSURE_RELATION_ITEMS_MAX, err = E_PARAM);
      BREAK_IF_ACTION(config->calc_mode == PRESSURE_CALC_MODE_TABLE_VALUE &&
          !(signal->input_step > 0.0f), err = E_PARAM);
    }

    if(ctx->configured == true) {
      err = pressure_reset(ctx);
      BREAK_IF(err != E_OK);
    }

    ctx->configured = false;

    if(&ctx->config != config) {
      memcpy(&ctx->config, config, sizeof(pressure_config_t));
    }

    if(ctx->config.enabled == true) {
      err = ecu_config_gpio_input_get_id(ctx->config.input_pin, &ctx->input_id);
      BREAK_IF(err != E_OK);

      err = ecu_config_gpio_input_lock(ctx->config.input_pin);
      BREAK_IF(err != E_OK);
      ctx->pin_locked = true;

      switch(ctx->config.signal_mode) {
        case PRESSURE_SIGNAL_MODE_VOLTAGE:
        case PRESSURE_SIGNAL_MODE_RESISTANCE:
          err = ecu_config_gpio_input_set_mode(ctx->config.input_pin, ECU_GPIO_INPUT_TYPE_ANALOG);
          BREAK_IF(err != E_OK);
          err = ecu_config_gpio_input_register_callback(ctx->config.input_pin, NULL);
          BREAK_IF(err != E_OK);
          break;
        case PRESSURE_SIGNAL_MODE_FREQUENCY:
          err = ecu_config_gpio_input_has_mode_support(ctx->config.input_pin, ECU_GPIO_INPUT_TYPE_CAPTURE, &support);
          BREAK_IF(err != E_OK);
          if(support != false) {
            err = ecu_config_gpio_input_set_mode(ctx->config.input_pin, ECU_GPIO_INPUT_TYPE_CAPTURE);
            BREAK_IF(err != E_OK);
          } else {
            err = ecu_config_gpio_input_has_mode_support(ctx->config.input_pin, ECU_GPIO_INPUT_TYPE_DIGITAL, &support);
            BREAK_IF(err != E_OK);
            if(support != false) {
              err = ecu_config_gpio_input_set_mode(ctx->config.input_pin, ECU_GPIO_INPUT_TYPE_DIGITAL);
              BREAK_IF(err != E_OK);
            } else {
              err = E_NOTSUPPORT;
            }
          }
          BREAK_IF(err != E_OK);

          err = ecu_config_gpio_input_set_capture_edge(ctx->config.input_pin, ECU_IN_CAPTURE_EDGE_BOTH);
          BREAK_IF(err != E_OK);
          err = ecu_config_gpio_input_set_usrdata(ctx->config.input_pin, ctx);
          BREAK_IF(err != E_OK);
          err = ecu_config_gpio_input_register_callback(ctx->config.input_pin, pressure_gpio_input_cb);
          BREAK_IF(err != E_OK);
          break;
        default:
          err = E_PARAM;
      }
      BREAK_IF(err != E_OK);

      ctx->startup_time = time_now_us();
      ctx->configured = true;
    }

  } while(0);

  if(err != E_OK) {
    (void)pressure_reset(ctx);
  }

  return err;
}

error_t pressure_reset(pressure_ctx_t *ctx)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(ctx == NULL, err = E_PARAM);
    BREAK_IF_ACTION(ctx->ready == false, err = E_NOTRDY);

    ctx->configured = false;
    ctx->started = false;
    ctx->sampled = false;
    ctx->input_freq_index = 0;
    ctx->freq_last_time = 0;
    ctx->diag.data = 0;
    memset(&ctx->data, 0, sizeof(ctx->data));
    memset(ctx->input_freq_times, 0, sizeof(ctx->input_freq_times));
    memset(ctx->input_freq_values, 0, sizeof(ctx->input_freq_values));

    if(ctx->pin_locked == true) {
      (void)ecu_config_gpio_input_register_callback(ctx->config.input_pin, NULL);
      (void)ecu_config_gpio_input_unlock(ctx->config.input_pin);
      ctx->pin_locked = false;
    }

  } while(0);

  return err;
}

static bool pressure_get_frequency(pressure_ctx_t *ctx, time_us_t now, float *input_value)
{
  float sum = 0.0f;
  uint8_t count = 0;

  if(time_diff(now, ctx->freq_last_time) < PRESSURE_FREQ_TIMEOUT_US) {
    for(uint8_t i = 0; i < PRESSURE_FREQ_ITEMS_COUNT; i++) {
      float frequency = ctx->input_freq_values[i];
      if(frequency > 0.0f && time_diff(now, ctx->input_freq_times[i]) < PRESSURE_FREQ_TIMEOUT_US) {
        sum += frequency;
        count++;
      }
    }
  }

  *input_value = count > 0 ? sum / count : 0.0f;
  ctx->diag.bits.freq_no_signal = count == 0;
  return count != 0;
}

void pressure_loop_slow(pressure_ctx_t *ctx)
{
  if(ctx == NULL || !ctx->configured) {
    return;
  }

  time_us_t now = time_now_us();
  if(!ctx->started) {
    ctx->started = time_diff(now, ctx->startup_time) > ctx->config.boot_time;
    return;
  }

  const pressure_config_signal_mode_cfg_t *signal = &ctx->config.signal_to_value[ctx->config.signal_mode];
  float input_value;
  bool signal_present = true;
  if(ctx->config.signal_mode == PRESSURE_SIGNAL_MODE_FREQUENCY) {
    signal_present = pressure_get_frequency(ctx, now, &input_value);
  } else {
    input_value_t analog;
    error_t err = input_get_value(ctx->input_id, &analog, NULL);
    if(err != E_OK && err != E_AGAIN) {
      ctx->data.valid = false;
      return;
    }
    input_value = (float)analog * INPUTS_ANALOG_MULTIPLIER_R;
  }

  bool low = signal_present && input_value < signal->input_low;
  bool high = signal_present && input_value > signal->input_high;
  if(ctx->config.signal_mode == PRESSURE_SIGNAL_MODE_FREQUENCY) {
    ctx->diag.bits.freq_low |= low;
    ctx->diag.bits.freq_high |= high;
  } else {
    ctx->diag.bits.level_low |= low;
    ctx->diag.bits.level_high |= high;
  }

  float value;
  switch(ctx->config.calc_mode) {
    case PRESSURE_CALC_MODE_TABLE_REF_VALUE:
      value = math_interpolate_1d_direct(input_value, signal->table.input, signal->table.output, signal->table.items);
      break;
    case PRESSURE_CALC_MODE_TABLE_VALUE: {
      uint32_t last = signal->table.items - 1;
      float position = CLAMPF(input_value / signal->input_step, 0.0f, (float)last);
      uint32_t index = (uint32_t)position;
      sMathInterpolateInput interpolation = {
          .indexes = {index, MIN(index + 1, last)},
          .mult = position - index,
      };
      value = math_interpolate_1d(&interpolation, signal->table.output);
      break;
    }
    case PRESSURE_CALC_MODE_OFFSET_GAIN:
      value = input_value * signal->gain + signal->offset;
      break;
    default:
      ctx->data.valid = false;
      return;
  }

  if(signal_present && ctx->sampled && ctx->config.slew_rate > 0.0f) {
    float old_value = ctx->data.pressure;
    float allowed_rate = ctx->config.slew_rate * ((float)time_diff(now, ctx->poll_time) * 0.000001f);
    value = old_value + CLAMPF(value - old_value, -allowed_rate, allowed_rate);
  }

  ctx->data.input_value = input_value;
  ctx->data.pressure = value;
  ctx->data.valid = signal_present && !low && !high;
  ctx->poll_time = now;
  ctx->sampled = signal_present;
}

error_t pressure_get_value(pressure_ctx_t *ctx, pressure_data_t *data)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(ctx == NULL, err = E_PARAM);
    BREAK_IF_ACTION(data == NULL, err = E_PARAM);
    BREAK_IF_ACTION(ctx->ready == false, err = E_NOTRDY);
    BREAK_IF_ACTION(ctx->configured == false, err = E_NOTRDY);

    *data = ctx->data;

  } while(0);

  return err;
}

error_t pressure_get_diag(pressure_ctx_t *ctx, pressure_diag_t *diag)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(ctx == NULL, err = E_PARAM);
    BREAK_IF_ACTION(diag == NULL, err = E_PARAM);
    BREAK_IF_ACTION(ctx->ready == false, err = E_NOTRDY);
    BREAK_IF_ACTION(ctx->configured == false, err = E_NOTRDY);

    *diag = ctx->diag;

  } while(0);

  return err;
}
