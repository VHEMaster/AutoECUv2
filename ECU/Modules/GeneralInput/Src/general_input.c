/*
 * general_input.c
 *
 *  Created on: Dec 18, 2026
 *      Author: VHEMaster
 */

#include "general_input.h"
#include "math_fast.h"

error_t general_input_init(general_input_ctx_t *ctx)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(ctx == NULL, err = E_PARAM);

    memset(ctx, 0, sizeof(*ctx));
    ctx->ready = true;

  } while(0);

  return err;
}

error_t general_input_reset(general_input_ctx_t *ctx)
{
  error_t err = E_OK;

  RETURN_IF(ctx == NULL || ctx->ready == false, E_NOTRDY);

  ctx->configured = false;
  ctx->active_mask = 0u;

  for(uint32_t i = 0; i < GENERAL_INPUT_CHANNELS_MAX; i++) {
    if(ctx->channels[i].locked) {
      (void)ecu_config_gpio_input_unlock(ctx->config.channels[i].input_pin);
    }
  }

  memset(ctx->channels, 0, sizeof(ctx->channels));

  return err;
}

static error_t general_input_channel_configure(general_input_channel_ctx_t *channel,
    const general_input_channel_config_t *config)
{
  error_t err = E_OK;
  const general_input_analog_config_t *analog = &config->analog;
  const general_input_digital_config_t *digital = &config->digital;

  do {
    BREAK_IF_ACTION(config->input_type != ECU_GPIO_INPUT_TYPE_DIGITAL &&
        config->input_type != ECU_GPIO_INPUT_TYPE_ANALOG, err = E_PARAM);

    BREAK_IF_ACTION(config->processing >= GENERAL_INPUT_PROCESSING_MAX ||
        !fast_isfinite(config->failsafe_value) || config->sample_timeout > TIME_TIMEBASE_MASK, err = E_PARAM);

    if(config->input_type == ECU_GPIO_INPUT_TYPE_ANALOG) {
      BREAK_IF_ACTION(!fast_isfinite(analog->gain) || !fast_isfinite(analog->offset) ||
          !fast_isfinite(analog->valid_min) || !fast_isfinite(analog->valid_max) ||
          !fast_isfinite(analog->clamp_min) || !fast_isfinite(analog->clamp_max) ||
          analog->valid_min > analog->valid_max || analog->clamp_min > analog->clamp_max, err = E_PARAM);
    }
    BREAK_IF_ACTION(!fast_isfinite(digital->threshold_on) || !fast_isfinite(digital->threshold_off) ||
        digital->threshold_on < digital->threshold_off || !fast_isfinite(digital->value_on) ||
        !fast_isfinite(digital->value_off) || digital->debounce_time_on > TIME_TIMEBASE_MASK ||
        digital->debounce_time_off > TIME_TIMEBASE_MASK, err = E_PARAM);

    channel->data.value.value = config->failsafe_value;
    channel->data.value.valid = config->failsafe_valid;

    if(config->input_pin != ECU_IN_NONE) {
      err = ecu_config_gpio_input_lock(config->input_pin);
      BREAK_IF(err != E_OK);

      channel->locked = true;
      err = ecu_config_gpio_input_set_mode(config->input_pin, config->input_type);
      BREAK_IF(err != E_OK);

      err = ecu_config_gpio_input_get_id(config->input_pin, &channel->input_id);
      BREAK_IF(err != E_OK);
    }

  } while(0);

  return err;
}

error_t general_input_configure(general_input_ctx_t *ctx, const general_input_config_t *config)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(config == NULL, err = E_PARAM);

    err = general_input_reset(ctx);
    BREAK_IF(err != E_OK);

    ctx->config = *config;
    BREAK_IF(config->enabled == false);

    for(uint32_t i = 0; i < GENERAL_INPUT_CHANNELS_MAX; i++) {
      CONTINUE_IF(config->channels[i].enabled == false);

      err = general_input_channel_configure(&ctx->channels[i], &config->channels[i]);
      BREAK_IF(err != E_OK);

      ctx->active_mask |= 1u << i;
    }
    BREAK_IF_ACTION(err != E_OK, (void)general_input_reset(ctx));

    ctx->configured = true;

  } while(0);

  return err;
}

static void general_input_process(general_input_channel_ctx_t *channel,
    const general_input_channel_config_t *config, time_us_t now)
{
  const general_input_analog_config_t *analog = &config->analog;
  const general_input_digital_config_t *digital = &config->digital;
  ecu_core_runtime_value_ctx_t *result = &channel->data.value;
  input_value_t raw;
  float value;
  bool active;
  time_delta_us_t delay;
  error_t err = E_OK;

  do {
    if(channel->locked) {
      err = input_get_value(channel->input_id, &raw, NULL);
      BREAK_IF_ACTION(err == E_AGAIN && time_diff(now, channel->last_sample) < config->sample_timeout, err = E_OK);
      BREAK_IF_ACTION(err != E_OK, err = E_IO);

      value = config->input_type == ECU_GPIO_INPUT_TYPE_ANALOG ? raw * INPUTS_ANALOG_MULTIPLIER_R : (float)raw;
    } else {
      BREAK_IF_ACTION(channel->source.valid == false, err = E_NOTRDY);

      value = channel->source.value;
    }
    channel->last_sample = now;
    BREAK_IF_ACTION(!fast_isfinite(value), err = E_BADVALUE);

    if(config->input_type == ECU_GPIO_INPUT_TYPE_ANALOG) {
      BREAK_IF_ACTION(value < analog->valid_min || value > analog->valid_max, err = E_BADVALUE);

      value = value * analog->gain + analog->offset;
      BREAK_IF_ACTION(!fast_isfinite(value), err = E_BADVALUE);

      value = CLAMPF(value, analog->clamp_min, analog->clamp_max);
      if(config->processing == GENERAL_INPUT_PROCESSING_ANALOG) {
        result->value = value;
        result->valid = true;
        break;
      }
      if(value >= digital->threshold_on) {
        channel->comparator = true;
      } else if(value <= digital->threshold_off) {
        channel->comparator = false;
      }
    } else {
      channel->comparator = value != ECU_RUNTIME_PARAMETER_FALSE;
    }

    active = channel->comparator ^ digital->inverted;
    BREAK_IF_ACTION(channel->active_valid && active == channel->active, channel->pending = false);

    if(!channel->pending || channel->candidate != active) {
      channel->pending = true;
      channel->candidate = active;
      channel->candidate_time = now;
    }
    delay = active ? digital->debounce_time_on : digital->debounce_time_off;
    if(time_diff(now, channel->candidate_time) >= delay) {
      channel->pending = false;
      channel->active = active;
      channel->active_valid = true;
      result->value = config->processing == GENERAL_INPUT_PROCESSING_ANALOG ?
          (active ? digital->value_on : digital->value_off) :
          (active ? ECU_RUNTIME_PARAMETER_TRUE : ECU_RUNTIME_PARAMETER_FALSE);
      result->valid = true;
    }

  } while(0);

  if(err != E_OK) {
    if(err == E_BADVALUE) {
      channel->diag.range_error = true;
    } else {
      channel->diag.input_error = true;
    }
    channel->pending = false;
    channel->comparator = false;
    channel->active_valid = false;
    result->value = config->failsafe_value;
    result->valid = config->failsafe_valid;
  }
}

void general_input_loop_slow(general_input_ctx_t *ctx)
{
  time_us_t now = time_now_us();

  if(ctx->configured) {
    for(uint32_t i, mask = ctx->active_mask; mask != 0u; mask &= mask - 1u) {
      i = POSITION_VAL(mask);
      general_input_process(&ctx->channels[i], &ctx->config.channels[i], now);
    }
  }
}

error_t general_input_get_data(const general_input_ctx_t *ctx, uint32_t channel, general_input_data_t *data)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(ctx == NULL || data == NULL || channel >= GENERAL_INPUT_CHANNELS_MAX, err = E_PARAM);

    *data = ctx->channels[channel].data;

  } while(0);

  return err;
}

error_t general_input_get_diag(const general_input_ctx_t *ctx, uint32_t channel, general_input_diag_t *diag)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(ctx == NULL || diag == NULL || channel >= GENERAL_INPUT_CHANNELS_MAX, err = E_PARAM);

    *diag = ctx->channels[channel].diag;

  } while(0);

  return err;
}
