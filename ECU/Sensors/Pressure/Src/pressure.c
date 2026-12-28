/*
 * pressure.c
 *
 *  Created on: Nov 29, 2026
 *      Author: VHEMaster
 */

#include "pressure.h"
#include "common.h"
#include "interpolation.h"
#include "math_misc.h"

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

STATIC_INLINE bool pressure_is_frequency(pressure_config_calc_mode_t mode)
{
  return mode == PRESSURE_CALC_MODE_FREQUENCY_REF_TABLE || mode == PRESSURE_CALC_MODE_FREQUENCY_OFFSET_GAIN;
}

static error_t pressure_validate(const pressure_config_t *config)
{
  uint32_t items;
  const float *axis = NULL;

  RETURN_IF(config->calc_mode >= PRESSURE_CALC_MODE_MAX, E_PARAM);
  RETURN_IF(!config->enabled, E_OK);

  switch(config->calc_mode) {
    case PRESSURE_CALC_MODE_VOLTAGE_STEP_TABLE:
      RETURN_IF(!(config->signal_step_voltage_to_value.input_step > 0.0f), E_PARAM);
      items = config->signal_step_voltage_to_value.items;
      break;
    case PRESSURE_CALC_MODE_VOLTAGE_REF_TABLE:
      axis = config->signal_voltage_to_value.input;
      items = config->signal_voltage_to_value.items;
      break;
    case PRESSURE_CALC_MODE_FREQUENCY_REF_TABLE:
      axis = config->signal_frequency_to_value.input;
      items = config->signal_frequency_to_value.items;
      break;
    case PRESSURE_CALC_MODE_RESISTANCE_REF_TABLE:
      axis = config->signal_resistance_to_value.input;
      items = config->signal_resistance_to_value.items;
      break;
    default:
      return E_OK;
  }

  RETURN_IF(items < PRESSURE_RELATION_ITEMS_MIN || items > PRESSURE_RELATION_ITEMS_MAX, E_PARAM);
  RETURN_IF(axis != NULL && !math_axis_is_increasing(axis, items), E_PARAM);

  return E_OK;
}

static void pressure_gpio_input_cb(ecu_gpio_input_pin_t pin, ecu_gpio_input_level_t level, void *usrdata)
{
  pressure_ctx_t *ctx = (pressure_ctx_t *)usrdata;
  if(ctx == NULL || !ctx->configured || !pressure_is_frequency(ctx->config.calc_mode)) {
    return;
  }

  input_frequency_capture(&ctx->frequency, level);
}

error_t pressure_configure(pressure_ctx_t *ctx, const pressure_config_t *config)
{
  error_t err = E_OK;
  bool support = false;

  do {
    BREAK_IF_ACTION(ctx == NULL || config == NULL, err = E_PARAM);
    BREAK_IF_ACTION(ctx->ready == false, err = E_NOTRDY);

    err = pressure_validate(config);
    BREAK_IF(err != E_OK);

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

      switch(ctx->config.calc_mode) {
        case PRESSURE_CALC_MODE_VOLTAGE_STEP_TABLE:
        case PRESSURE_CALC_MODE_VOLTAGE_REF_TABLE:
        case PRESSURE_CALC_MODE_VOLTAGE_OFFSET_GAIN:
        case PRESSURE_CALC_MODE_RESISTANCE_REF_TABLE:
          err = ecu_config_gpio_input_set_mode(ctx->config.input_pin, ECU_GPIO_INPUT_TYPE_ANALOG);
          BREAK_IF(err != E_OK);
          err = ecu_config_gpio_input_register_callback(ctx->config.input_pin, NULL);
          BREAK_IF(err != E_OK);
          break;
        case PRESSURE_CALC_MODE_FREQUENCY_REF_TABLE:
        case PRESSURE_CALC_MODE_FREQUENCY_OFFSET_GAIN:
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
    ctx->diag.data = 0;
    memset(&ctx->data, 0, sizeof(ctx->data));
    memset(&ctx->frequency, 0, sizeof(ctx->frequency));

    if(ctx->pin_locked == true) {
      (void)ecu_config_gpio_input_register_callback(ctx->config.input_pin, NULL);
      (void)ecu_config_gpio_input_unlock(ctx->config.input_pin);
      ctx->pin_locked = false;
    }

  } while(0);

  return err;
}

static float pressure_calculate(const pressure_config_t *config, float input, float *low, float *high)
{
  const pressure_config_step_t *step = &config->signal_step_voltage_to_value;
  const pressure_config_ref_t *ref;
  const pressure_config_gain_t *gain;

  switch(config->calc_mode) {
    case PRESSURE_CALC_MODE_VOLTAGE_STEP_TABLE:
      *low = step->input_low;
      *high = step->input_high;
      return math_interpolate_1d_step(input, step->input_step, step->output, step->items);
    case PRESSURE_CALC_MODE_VOLTAGE_REF_TABLE:
      ref = &config->signal_voltage_to_value;
      break;
    case PRESSURE_CALC_MODE_FREQUENCY_REF_TABLE:
      ref = &config->signal_frequency_to_value;
      break;
    case PRESSURE_CALC_MODE_RESISTANCE_REF_TABLE:
      ref = &config->signal_resistance_to_value;
      break;
    case PRESSURE_CALC_MODE_VOLTAGE_OFFSET_GAIN:
    case PRESSURE_CALC_MODE_FREQUENCY_OFFSET_GAIN:
      gain = pressure_is_frequency(config->calc_mode) ? &config->signal_frequency_voltage_gain :
          &config->signal_voltage_offset_gain;
      *low = gain->input_low;
      *high = gain->input_high;
      return input * gain->gain + gain->offset;
    default:
      *low = 1.0f;
      *high = -1.0f;
      return 0.0f;
  }

  *low = ref->input_low;
  *high = ref->input_high;
  
  return math_interpolate_1d_direct(input, ref->input, ref->output, ref->items);
}

void pressure_loop_slow(pressure_ctx_t *ctx)
{
  time_us_t now;
  float input_value, input_low, input_high, value;
  float old_value, allowed_rate;
  bool signal_present = true;
  bool low, high, frequency;
  input_value_t analog;
  error_t err;

  if(ctx == NULL || !ctx->configured) {
    return;
  }

  now = time_now_us();
  if(!ctx->started) {
    ctx->started = time_diff(now, ctx->startup_time) > ctx->config.boot_time;
    return;
  }

  frequency = pressure_is_frequency(ctx->config.calc_mode);
  if(frequency) {
    err = input_frequency_read(&ctx->frequency, &input_value);
    if(err == E_AGAIN) {
      return;
    }

    signal_present = err == E_OK;
    ctx->diag.bits.freq_no_signal = !signal_present;
  } else {
    err = input_get_value(ctx->input_id, &analog, NULL);
    if(err != E_OK && err != E_AGAIN) {
      ctx->data.valid = false;
      return;
    }
    input_value = (float)analog * INPUTS_ANALOG_MULTIPLIER_R;
  }

  value = pressure_calculate(&ctx->config, input_value, &input_low, &input_high);
  low = signal_present && input_value < input_low;
  high = signal_present && input_value > input_high;
  if(frequency) {
    ctx->diag.bits.freq_low |= low;
    ctx->diag.bits.freq_high |= high;
  } else {
    ctx->diag.bits.level_low |= low;
    ctx->diag.bits.level_high |= high;
  }

  if(signal_present && ctx->sampled && ctx->config.slew_rate > 0.0f) {
    old_value = ctx->data.pressure;
    allowed_rate = ctx->config.slew_rate * ((float)time_diff(now, ctx->poll_time) * 0.000001f);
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
