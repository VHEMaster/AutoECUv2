/*
 * general_output.c
 *
 *  Created on: Dec 18, 2026
 *      Author: VHEMaster
 */

#include "general_output.h"
#include "math_fast.h"

error_t general_output_init(general_output_ctx_t *ctx)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(ctx == NULL, err = E_PARAM);

    memset(ctx, 0, sizeof(*ctx));
    ctx->ready = true;
  } while(0);

  return err;
}

error_t general_output_reset(general_output_ctx_t *ctx)
{
  error_t err = E_OK;

  RETURN_IF(ctx == NULL || ctx->ready == false, E_NOTRDY);

  ctx->configured = false;
  ctx->active_mask = 0u;
  for(uint32_t i = 0; i < GENERAL_OUTPUT_CHANNELS_MAX; i++) {
    general_output_channel_ctx_t *channel = &ctx->channels[i];
    const general_output_channel_config_t *config = &ctx->config.channels[i];
    if(channel->locked) {
      if(channel->drive_ready && output_set_value(channel->output_id, config->inverted) != E_OK) {
        channel->diag.output_drive_error = true;
        err = E_IO;
        continue;
      }
      (void)ecu_config_gpio_output_unlock(config->output_pin);
    }
    memset(channel, 0, sizeof(*channel));
  }

  return err;
}

static error_t general_output_channel_configure(general_output_channel_ctx_t *channel,
    const general_output_channel_config_t *config)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(!fast_isfinite(config->calcdata.threshold_on) || !fast_isfinite(config->calcdata.threshold_off) ||
        config->calcdata.threshold_on < config->calcdata.threshold_off ||
        config->delay_on > TIME_TIMEBASE_MASK || config->delay_off > TIME_TIMEBASE_MASK, err = E_PARAM);

    channel->data.calcdata.value = config->calcdata.inverted;
    if(config->output_pin != ECU_OUT_NONE) {
      err = ecu_config_gpio_output_lock(config->output_pin);
      BREAK_IF(err != E_OK);
      channel->locked = true;
      err = ecu_config_gpio_output_set_mode(config->output_pin, ECU_GPIO_TYPE_DIRECT);
      BREAK_IF(err != E_OK);
      err = ecu_config_gpio_output_get_id(config->output_pin, &channel->output_id);
      BREAK_IF(err != E_OK);
      channel->drive_ready = true;
      err = output_set_value(channel->output_id, config->inverted);
      BREAK_IF(err != E_OK);
    }
  } while(0);

  return err;
}

error_t general_output_configure(general_output_ctx_t *ctx, const general_output_config_t *config)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(config == NULL, err = E_PARAM);

    err = general_output_reset(ctx);
    BREAK_IF(err != E_OK);

    ctx->config = *config;
    BREAK_IF(config->enabled == false);

    for(uint32_t i = 0; i < GENERAL_OUTPUT_CHANNELS_MAX; i++) {
      CONTINUE_IF(config->channels[i].enabled == false);

      err = general_output_channel_configure(&ctx->channels[i], &config->channels[i]);
      BREAK_IF(err != E_OK);

      ctx->active_mask |= 1u << i;
    }
    BREAK_IF_ACTION(err != E_OK, (void)general_output_reset(ctx));

    ctx->configured = true;
  } while(0);

  return err;
}

static void general_output_process(general_output_channel_ctx_t *channel,
    const general_output_channel_config_t *config, time_us_t now)
{
  general_output_data_t *data = &channel->data;
  const general_output_inputs_t *inputs = &channel->inputs;
  general_output_value_t command;
  time_delta_us_t delay;
  bool target;
  bool active;

  data->calcdata.valid = inputs->value.valid && fast_isfinite(inputs->value.value);
  if(data->calcdata.valid) {
    active = data->calcdata.value ^ config->calcdata.inverted;
    active = inputs->value.value >= (active ? config->calcdata.threshold_off : config->calcdata.threshold_on);
    data->calcdata.value = active ^ config->calcdata.inverted;
  } else {
    data->calcdata.value = config->calcdata.inverted;
  }

  command = data->calcdata;
  data->failsafe_active = !command.valid;
  data->requested = command.valid ? command.value : config->failsafe_value;
  if(!command.valid || data->requested == channel->normal) {
    channel->pending = false;
    channel->normal = data->requested;
  } else {
    if(!channel->pending) {
      channel->pending = true;
      channel->pending_time = now;
    }
    delay = data->requested ? config->delay_on : config->delay_off;
    if(time_diff(now, channel->pending_time) >= delay) {
      channel->pending = false;
      channel->normal = data->requested;
    }
  }

  // Keep the normal timers running while the diagnostic command owns the output.
  data->force_active = inputs->force.valid && fast_isfinite(inputs->force.value);
  target = data->force_active ? inputs->force.value > ECU_RUNTIME_PARAMETER_FALSE : channel->normal;

  do {
    if(!data->active.valid || target != data->active.value) {
      if(channel->locked && output_set_value(channel->output_id, target ^ config->inverted) != E_OK) {
        data->active.valid = false;
        channel->diag.output_drive_error = true;
        break;
      }
      data->active.value = target;
      data->active.valid = true;
    }
  } while(0);
}

void general_output_loop_slow(general_output_ctx_t *ctx)
{
  if(ctx->configured) {
    time_us_t now = time_now_us();
    for(uint32_t mask = ctx->active_mask; mask != 0u; mask &= mask - 1u) {
      uint32_t i = __builtin_ctz(mask);
      general_output_process(&ctx->channels[i], &ctx->config.channels[i], now);
    }
  }
}

error_t general_output_get_data(const general_output_ctx_t *ctx, uint32_t channel, general_output_data_t *data)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(ctx == NULL || data == NULL || channel >= GENERAL_OUTPUT_CHANNELS_MAX, err = E_PARAM);

    *data = ctx->channels[channel].data;
  } while(0);

  return err;
}

error_t general_output_get_diag(const general_output_ctx_t *ctx, uint32_t channel, general_output_diag_t *diag)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(ctx == NULL || diag == NULL || channel >= GENERAL_OUTPUT_CHANNELS_MAX, err = E_PARAM);

    *diag = ctx->channels[channel].diag;
  } while(0);

  return err;
}
