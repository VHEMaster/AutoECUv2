/*
 * temperature.c
 *
 *  Created on: Nov 29, 2026
 *      Author: VHEMaster
 */

#include "temperature.h"
#include "compiler.h"
#include "interpolation.h"
#include "math_misc.h"
#include <string.h>

error_t temperature_init(temperature_ctx_t *ctx, const temperature_init_ctx_t *init_ctx)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(ctx == NULL || init_ctx == NULL, err = E_PARAM);

    memset(ctx, 0u, sizeof(temperature_ctx_t));
    memcpy(&ctx->init, init_ctx, sizeof(temperature_init_ctx_t));

    ctx->ready = true;

  } while(0);

  return err;
}

static error_t temperature_validate(const temperature_config_t *config)
{
  uint32_t items;
  const float *axis = NULL;

  RETURN_IF((unsigned)config->calc_mode >= TEMPERATURE_CALC_MODE_MAX, E_PARAM);
  RETURN_IF(!config->enabled, E_OK);

  switch(config->calc_mode) {
    case TEMPERATURE_CALC_MODE_VOLTAGE_STEP_TABLE:
      RETURN_IF(!(config->signal_step_voltage_to_value.input_step > 0.0f), E_PARAM);
      items = config->signal_step_voltage_to_value.items;
      break;
    case TEMPERATURE_CALC_MODE_VOLTAGE_REF_TABLE:
      axis = config->signal_voltage_to_value.input;
      items = config->signal_voltage_to_value.items;
      break;
    case TEMPERATURE_CALC_MODE_RESISTANCE_REF_TABLE:
      axis = config->signal_resistance_to_value.input;
      items = config->signal_resistance_to_value.items;
      break;
    case TEMPERATURE_CALC_MODE_RESISTANCE_CALCULATED:
      RETURN_IF(!(config->signal_resistance_calculated.calibration_resistance > 0.0f), E_PARAM);
      RETURN_IF(!(config->signal_resistance_calculated.thermistor_beta > 0.0f), E_PARAM);
      RETURN_IF(!(config->signal_resistance_calculated.calibration_temperature > MATH_MISC_TEMPERATURE_ZERO_K), E_PARAM);
      return E_OK;
    default:
      return E_PARAM;
  }

  RETURN_IF(items < TEMPERATURE_RELATION_ITEMS_MIN || items > TEMPERATURE_RELATION_ITEMS_MAX, E_PARAM);
  RETURN_IF(axis != NULL && !math_axis_is_increasing(axis, items), E_PARAM);
  return E_OK;
}

error_t temperature_configure(temperature_ctx_t *ctx, const temperature_config_t *config)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(ctx == NULL || config == NULL, err = E_PARAM);
    BREAK_IF_ACTION(ctx->ready == false, err = E_NOTRDY);

    err = temperature_validate(config);
    BREAK_IF(err != E_OK);

    if(ctx->configured == true) {
      err = temperature_reset(ctx);
      BREAK_IF(err != E_OK);
    }

    ctx->configured = false;

    if(&ctx->config != config) {
      memcpy(&ctx->config, config, sizeof(temperature_config_t));
    }

    if(ctx->config.enabled == true) {
      err = ecu_config_gpio_input_get_id(ctx->config.input_pin, &ctx->input_id);
      BREAK_IF(err != E_OK);

      err = ecu_config_gpio_input_lock(ctx->config.input_pin);
      BREAK_IF(err != E_OK);
      ctx->pin_locked = true;

      err = ecu_config_gpio_input_set_mode(ctx->config.input_pin, ECU_GPIO_INPUT_TYPE_ANALOG);
      BREAK_IF(err != E_OK);

      err = ecu_config_gpio_input_register_callback(ctx->config.input_pin, NULL);
      BREAK_IF(err != E_OK);

      ctx->startup_time = time_now_us();
      ctx->configured = true;
    }

  } while(0);

  if(err != E_OK) {
    (void)temperature_reset(ctx);
  }

  return err;
}

error_t temperature_reset(temperature_ctx_t *ctx)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(ctx == NULL, err = E_PARAM);
    BREAK_IF_ACTION(ctx->ready == false, err = E_NOTRDY);

    ctx->configured = false;
    ctx->started = false;
    ctx->poll_time = 0;
    ctx->poll_delta = 0;
    ctx->diag.data = 0;
    memset(&ctx->data, 0, sizeof(ctx->data));

    if(ctx->pin_locked == true) {
      (void)ecu_config_gpio_input_unlock(ctx->config.input_pin);
      ctx->pin_locked = false;
    }

  } while(0);

  return err;
}

static float temperature_calculate(const temperature_config_t *config, float input, float *low, float *high)
{
  const temperature_config_step_t *step = &config->signal_step_voltage_to_value;
  const temperature_config_ref_t *ref;
  const temperature_config_resistance_calc_t *ntc = &config->signal_resistance_calculated;

  switch(config->calc_mode) {
    case TEMPERATURE_CALC_MODE_VOLTAGE_STEP_TABLE:
      *low = step->input_low;
      *high = step->input_high;
      return math_interpolate_1d_step(input, step->input_step, step->output, step->items);
    case TEMPERATURE_CALC_MODE_VOLTAGE_REF_TABLE:
      ref = &config->signal_voltage_to_value;
      break;
    case TEMPERATURE_CALC_MODE_RESISTANCE_REF_TABLE:
      ref = &config->signal_resistance_to_value;
      break;
    case TEMPERATURE_CALC_MODE_RESISTANCE_CALCULATED:
      *low = ntc->input_low;
      *high = ntc->input_high;
      return math_calc_ntc_thermistor(ntc->calibration_temperature, ntc->calibration_resistance,
          ntc->thermistor_beta, input);
    default:
      *low = 1.0f;
      *high = -1.0f;
      return 0.0f;
  }

  *low = ref->input_low;
  *high = ref->input_high;

  return math_interpolate_1d_direct(input, ref->input, ref->output, ref->items);
}

void temperature_loop_slow(temperature_ctx_t *ctx)
{
  error_t err = E_OK;
  input_value_t input_analog_value;
  float input_low, input_high;
  float value, value_old, allowed_rate, value_diff;
  time_us_t now = time_now_us();
  time_delta_us_t time_delta;
  bool data_valid = false;

  do {
    BREAK_IF(ctx == NULL);
    if(ctx->configured == true) {
      if(ctx->started == true) {
        data_valid = true;

        time_delta = time_diff(now, ctx->poll_time);

        err = input_get_value(ctx->input_id, &input_analog_value, NULL);
        if(err != E_OK && err != E_AGAIN) {
          ctx->data.valid = false;
          break;
        }

        ctx->data.input_value = (float)input_analog_value * INPUTS_ANALOG_MULTIPLIER_R;
        value = temperature_calculate(&ctx->config, ctx->data.input_value, &input_low, &input_high);
        if(ctx->data.input_value > input_high) {
          ctx->diag.bits.level_high = true;
          data_valid = false;
        }
        if(ctx->data.input_value < input_low) {
          ctx->diag.bits.level_low = true;
          data_valid = false;
        }

        if(ctx->poll_time != 0 && ctx->config.slew_rate > 0.0f) {
          value_old = ctx->data.temperature;
          allowed_rate = ctx->config.slew_rate * ((float)time_delta * 0.000001f);
          value_diff = value - value_old;
          value_diff = CLAMPF(value_diff, -allowed_rate, allowed_rate);
          value = value_old + value_diff;
        }

        ctx->data.temperature = value;
        ctx->data.valid = data_valid;
        ctx->poll_delta = time_delta;

        ctx->poll_time = now;
      } else if(time_diff(now, ctx->startup_time) > ctx->config.boot_time) {
        ctx->started = true;
      }
    } else {
      ctx->startup_time = now;
      ctx->poll_time = 0;
      ctx->data.input_value = 0;
      ctx->data.temperature = 0;
    }
  } while(0);
}

error_t temperature_get_value(temperature_ctx_t *ctx, temperature_data_t *data)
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

error_t temperature_get_diag(temperature_ctx_t *ctx, temperature_diag_t *diag)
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
