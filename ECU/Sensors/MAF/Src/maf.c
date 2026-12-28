/*
 * maf.c
 *
 *  Created on: May 14, 2024
 *      Author: VHEMaster
 */

#include "maf.h"
#include "common.h"
#include "interpolation.h"
#include "math_misc.h"

error_t maf_init(maf_ctx_t *ctx, const maf_init_ctx_t *init_ctx)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(ctx == NULL || init_ctx == NULL, err = E_PARAM);

    memset(ctx, 0u, sizeof(maf_ctx_t));
    memcpy(&ctx->init, init_ctx, sizeof(maf_init_ctx_t));

    ctx->ready = true;

  } while(0);

  return err;
}

STATIC_INLINE bool maf_is_frequency(maf_config_calc_mode_t mode)
{
  return mode == MAF_CALC_MODE_FREQUENCY_REF_TABLE || mode == MAF_CALC_MODE_FREQUENCY_OFFSET_GAIN;
}

static error_t maf_validate(const maf_config_t *config)
{
  uint32_t items;
  const float *axis = NULL;

  RETURN_IF(config->calc_mode >= MAF_CALC_MODE_MAX, E_PARAM);
  RETURN_IF(!config->enabled, E_OK);

  switch(config->calc_mode) {
    case MAF_CALC_MODE_VOLTAGE_STEP_TABLE:
      RETURN_IF(!(config->signal_step_voltage_to_value.input_step > 0.0f), E_PARAM);
      items = config->signal_step_voltage_to_value.items;
      break;
    case MAF_CALC_MODE_VOLTAGE_REF_TABLE:
      axis = config->signal_voltage_to_value.input;
      items = config->signal_voltage_to_value.items;
      break;
    case MAF_CALC_MODE_FREQUENCY_REF_TABLE:
      axis = config->signal_frequency_to_value.input;
      items = config->signal_frequency_to_value.items;
      break;
    default:
      return E_OK;
  }

  RETURN_IF(items < MAF_RELATION_ITEMS_MIN || items > MAF_RELATION_ITEMS_MAX, E_PARAM);
  RETURN_IF(axis != NULL && !math_axis_is_increasing(axis, items), E_PARAM);

  return E_OK;
}

static void maf_gpio_input_cb(ecu_gpio_input_pin_t pin, ecu_gpio_input_level_t level, void *usrdata)
{
  maf_ctx_t *ctx = (maf_ctx_t *)usrdata;

  if(ctx == NULL || !ctx->configured || !maf_is_frequency(ctx->config.calc_mode)) {
    return;
  }

  input_frequency_capture(&ctx->frequency, level);
}

error_t maf_configure(maf_ctx_t *ctx, const maf_config_t *config)
{
  error_t err = E_OK;
  bool support = false;

  do {
    BREAK_IF_ACTION(ctx == NULL || config == NULL, err = E_PARAM);
    BREAK_IF_ACTION(ctx->ready == false, err = E_NOTRDY);

    err = maf_validate(config);
    BREAK_IF(err != E_OK);

    if(ctx->configured == true) {
      err = maf_reset(ctx);
      BREAK_IF(err != E_OK);
    }

    ctx->configured = false;

    if(&ctx->config != config) {
      memcpy(&ctx->config, config, sizeof(maf_config_t));
    }

    if(ctx->config.enabled == true) {
      err = ecu_config_gpio_input_get_id(ctx->config.input_pin, &ctx->input_id);
      BREAK_IF(err != E_OK);

      err = ecu_config_gpio_input_lock(ctx->config.input_pin);
      BREAK_IF(err != E_OK);
      ctx->pin_locked = true;

      switch(ctx->config.calc_mode) {
        case MAF_CALC_MODE_VOLTAGE_STEP_TABLE:
        case MAF_CALC_MODE_VOLTAGE_REF_TABLE:
        case MAF_CALC_MODE_VOLTAGE_OFFSET_GAIN:
          err = ecu_config_gpio_input_set_mode(ctx->config.input_pin, ECU_GPIO_INPUT_TYPE_ANALOG);
          BREAK_IF(err != E_OK);
          err = ecu_config_gpio_input_register_callback(ctx->config.input_pin, NULL);
          BREAK_IF(err != E_OK);
          break;
        case MAF_CALC_MODE_FREQUENCY_REF_TABLE:
        case MAF_CALC_MODE_FREQUENCY_OFFSET_GAIN:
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
          err = ecu_config_gpio_input_register_callback(ctx->config.input_pin, maf_gpio_input_cb);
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
    (void)maf_reset(ctx);
  }

  return err;
}

error_t maf_reset(maf_ctx_t *ctx)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(ctx == NULL, err = E_PARAM);
    BREAK_IF_ACTION(ctx->ready == false, err = E_NOTRDY);

    ctx->configured = false;
    ctx->started = false;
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

static float maf_calculate(const maf_config_t *config, float input, float *low, float *high)
{
  const maf_config_step_t *step = &config->signal_step_voltage_to_value;
  const maf_config_ref_t *ref;
  const maf_config_gain_t *gain;

  switch(config->calc_mode) {
    case MAF_CALC_MODE_VOLTAGE_STEP_TABLE:
      *low = step->input_low;
      *high = step->input_high;
      return math_interpolate_1d_step(input, step->input_step, step->output, step->items);
    case MAF_CALC_MODE_VOLTAGE_REF_TABLE:
      ref = &config->signal_voltage_to_value;
      break;
    case MAF_CALC_MODE_FREQUENCY_REF_TABLE:
      ref = &config->signal_frequency_to_value;
      break;
    case MAF_CALC_MODE_VOLTAGE_OFFSET_GAIN:
    case MAF_CALC_MODE_FREQUENCY_OFFSET_GAIN:
      gain = maf_is_frequency(config->calc_mode) ? &config->signal_frequency_voltage_gain :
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

void maf_loop_slow(maf_ctx_t *ctx)
{
  error_t err = E_OK;
  input_value_t input_analog_value;
  float input_low, input_high;
  bool frequency;
  time_us_t now = time_now_us();
  float input_value;
  bool data_valid = false;

  do {
    BREAK_IF(ctx == NULL);
    if(ctx->configured == true) {
      if(ctx->started == true) {
        data_valid = true;

        frequency = maf_is_frequency(ctx->config.calc_mode);
        if(!frequency) {
          err = input_get_value(ctx->input_id, &input_analog_value, NULL);
          BREAK_IF_ACTION(err != E_OK && err != E_AGAIN, ctx->data.valid = false);
          
          input_value = (float)input_analog_value * INPUTS_ANALOG_MULTIPLIER_R;
        } else {
          err = input_frequency_read(&ctx->frequency, &input_value);
          BREAK_IF(err == E_AGAIN);

          data_valid = err == E_OK;
          ctx->diag.bits.freq_no_signal = !data_valid;
        }

        ctx->data.input_value = input_value;
        ctx->data.mass_air_flow = maf_calculate(&ctx->config, input_value, &input_low, &input_high);
        if(data_valid) {
          if(frequency) {
            ctx->diag.bits.freq_low |= input_value < input_low;
            ctx->diag.bits.freq_high |= input_value > input_high;
          } else {
            ctx->diag.bits.level_low |= input_value < input_low;
            ctx->diag.bits.level_high |= input_value > input_high;
          }
          data_valid = input_value >= input_low && input_value <= input_high;
        }
        ctx->data.valid = data_valid;

      } else if(time_diff(now, ctx->startup_time) > ctx->config.boot_time) {
        ctx->started = true;
      }
    } else {
      ctx->startup_time = now;
      memset(&ctx->data, 0, sizeof(ctx->data));
      memset(&ctx->frequency, 0, sizeof(ctx->frequency));
    }
  } while(0);
}

error_t maf_get_value(maf_ctx_t *ctx, maf_data_t *data)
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

error_t maf_get_diag(maf_ctx_t *ctx, maf_diag_t *diag)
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
