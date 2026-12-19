/*
 * general_output.c
 *
 *  Created on: Dec 18, 2026
 *      Author: VHEMaster
 */

#include "general_output.h"
#include "math_fast.h"
#include "powermoding.h"

// Q16 Hz keeps integer frequencies exact at the fast loop sample rate.
#define GENERAL_OUTPUT_DDS_SCALE    (65536u)
#define GENERAL_OUTPUT_DDS_PERIOD   (TIME_FAST_LOOP_FREQUENCY * GENERAL_OUTPUT_DDS_SCALE)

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
  general_output_channel_ctx_t *channel;
  const general_output_channel_config_t *config;

  RETURN_IF(ctx == NULL || ctx->ready == false, E_NOTRDY);

  ctx->configured = false;
  ctx->active_mask = 0u;
  ctx->dds_mask = 0u;
  ctx->previous_mode = POWERMODING_MODE_UNKNOWN;
  ctx->mode_seen = false;

  for(uint32_t i = 0; i < GENERAL_OUTPUT_CHANNELS_MAX; i++) {
    channel = &ctx->channels[i];
    config = &ctx->config.channels[i];

    if(channel->feedback_locked) {
      (void)ecu_config_gpio_input_unlock(config->feedback.input_pin);
      channel->feedback_locked = false;
    }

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

static error_t general_output_feedback_configure(general_output_channel_ctx_t *channel,
    const general_output_feedback_config_t *config)
{
  error_t err = E_OK;

  do {
    BREAK_IF(config->source == GENERAL_OUTPUT_FEEDBACK_DISABLED);
    BREAK_IF_ACTION(config->source >= GENERAL_OUTPUT_FEEDBACK_MAX ||
        (config->input_type != ECU_GPIO_INPUT_TYPE_ANALOG && config->input_type != ECU_GPIO_INPUT_TYPE_DIGITAL) ||
        config->delay_on > TIME_TIMEBASE_MASK || config->delay_off > TIME_TIMEBASE_MASK ||
        config->debounce_time_on > TIME_TIMEBASE_MASK || config->debounce_time_off > TIME_TIMEBASE_MASK, err = E_PARAM);
    if(config->input_type == ECU_GPIO_INPUT_TYPE_ANALOG) {
      BREAK_IF_ACTION(!fast_isfinite(config->voltage_threshold_on) || !fast_isfinite(config->voltage_threshold_off) ||
          config->voltage_threshold_on < config->voltage_threshold_off, err = E_PARAM);
    }
    if(config->source == GENERAL_OUTPUT_FEEDBACK_GPIO) {
      BREAK_IF_ACTION(config->input_pin == ECU_IN_NONE, err = E_PARAM);
      err = ecu_config_gpio_input_lock(config->input_pin);
      BREAK_IF(err != E_OK);
      channel->feedback_locked = true;
      err = ecu_config_gpio_input_set_mode(config->input_pin, config->input_type);
      BREAK_IF(err != E_OK);
      err = ecu_config_gpio_input_get_id(config->input_pin, &channel->feedback_id);
    }
  } while(0);

  return err;
}

static error_t general_output_channel_configure(general_output_channel_ctx_t *channel,
    const general_output_channel_config_t *config)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(config->mode >= GENERAL_OUTPUT_MODE_MAX, err = E_PARAM);
    if(config->mode == GENERAL_OUTPUT_MODE_PWM) {
      BREAK_IF_ACTION(!fast_isfinite(config->pwm.frequency) || config->pwm.frequency <= 0.0f ||
          config->pwm.frequency > GENERAL_OUTPUT_FREQUENCY_MAX || !fast_isfinite(config->pwm.gain) ||
          !fast_isfinite(config->pwm.offset), err = E_PARAM);
    } else if(config->mode == GENERAL_OUTPUT_MODE_FREQUENCY) {
      BREAK_IF_ACTION(!fast_isfinite(config->frequency.dutycycle) || config->frequency.dutycycle < 0.0f ||
          config->frequency.dutycycle > 1.0f || !fast_isfinite(config->frequency.gain) ||
          !fast_isfinite(config->frequency.offset), err = E_PARAM);
    }
    BREAK_IF_ACTION(config->mode != GENERAL_OUTPUT_MODE_DIGITAL &&
        config->feedback.source != GENERAL_OUTPUT_FEEDBACK_DISABLED, err = E_PARAM);

    BREAK_IF_ACTION(!fast_isfinite(config->calcdata.threshold_on) || !fast_isfinite(config->calcdata.threshold_off) ||
        config->calcdata.threshold_on < config->calcdata.threshold_off ||
        config->delay_on > TIME_TIMEBASE_MASK || config->delay_off > TIME_TIMEBASE_MASK, err = E_PARAM);

    BREAK_IF_ACTION(config->source >= GENERAL_OUTPUT_SOURCE_MAX ||
        ((config->powermoding.active_modes | config->powermoding.valid_modes) & ~POWERMODING_MODE_MASK_ALL), err = E_PARAM);
    for(uint32_t i = 0; i < GENERAL_OUTPUT_TRANSITIONS_MAX; i++) {
      const general_output_transition_t *rule = &config->powermoding.transitions[i];

      CONTINUE_IF(rule->action == GENERAL_OUTPUT_TRANSITION_NONE);
      RETURN_IF(rule->action >= GENERAL_OUTPUT_TRANSITION_MAX || rule->duration > TIME_TIMEBASE_MASK ||
          (rule->action != GENERAL_OUTPUT_TRANSITION_HOLD && !rule->duration) ||
          !rule->to_modes || (!rule->initial && !rule->from_modes) ||
          ((rule->from_modes | rule->to_modes) & ~POWERMODING_MODE_MASK_ALL), E_PARAM);
    }
    err = general_output_feedback_configure(channel, &config->feedback);
    BREAK_IF(err != E_OK);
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
      if(config->channels[i].mode != GENERAL_OUTPUT_MODE_DIGITAL) {
        ctx->dds_mask |= 1u << i;
      }
    }
    BREAK_IF_ACTION(err != E_OK, (void)general_output_reset(ctx));

    ctx->configured = true;

  } while(0);

  return err;
}

static void general_output_powermoding(general_output_channel_ctx_t *channel,
    const general_output_powermoding_config_t *config, ecu_powermoding_mode_t previous,
    ecu_powermoding_mode_t mode, bool initial, time_us_t now)
{
  general_output_data_t *data = &channel->data;
  general_output_value_t *value = &data->powermoding;
  const general_output_transition_t *rule;

  if(mode != previous) {
    data->transition_active = data->transition_active && powermoding_mode_mask_check(channel->hold_modes, mode);
    for(uint32_t i = 0; i < GENERAL_OUTPUT_TRANSITIONS_MAX; i++) {
      rule = &config->transitions[i];

      CONTINUE_IF(rule->action == GENERAL_OUTPUT_TRANSITION_NONE);
      CONTINUE_IF(!powermoding_mode_mask_check(rule->to_modes, mode));

      if((initial && rule->initial) ||
          powermoding_mode_mask_check(rule->from_modes, previous)) {
        if(rule->action != GENERAL_OUTPUT_TRANSITION_HOLD) {
          value->value = rule->action == GENERAL_OUTPUT_TRANSITION_FORCE_ON;
          value->valid = true;
        }
        channel->hold_modes = rule->action == GENERAL_OUTPUT_TRANSITION_HOLD ?
            rule->to_modes : POWERMODING_MODE_MASK_NONE;
        channel->transition_time = now;
        channel->transition_duration = rule->duration;
        data->transition_active = true;
        break;
      }
    }
  }

  if(data->transition_active && channel->transition_duration != 0u &&
      time_diff(now, channel->transition_time) >= channel->transition_duration) {
    data->transition_active = false;
  }

  if(!data->transition_active) {
    value->valid = powermoding_mode_mask_check(config->valid_modes, mode);
    value->value = powermoding_mode_mask_check(config->active_modes, mode);
  }
}

static general_output_value_t general_output_select(general_output_source_t source,
    general_output_value_t power, general_output_value_t calc)
{
  general_output_value_t result = {0};

  switch(source) {
    case GENERAL_OUTPUT_SOURCE_POWERMODING:
      result = power;
      break;
    case GENERAL_OUTPUT_SOURCE_CALCDATA:
      result = calc;
      break;
    case GENERAL_OUTPUT_SOURCE_CALCDATA_PREFERRED:
      result = calc.valid ? calc : power;
      break;
    case GENERAL_OUTPUT_SOURCE_POWERMODING_PREFERRED:
      result = power.valid ? power : calc;
      break;
    case GENERAL_OUTPUT_SOURCE_AND:
      result.valid = (power.valid && calc.valid) || (power.valid && !power.value) || (calc.valid && !calc.value);
      result.value = power.value && calc.value;
      break;
    case GENERAL_OUTPUT_SOURCE_OR:
      result.value = (power.valid && power.value) || (calc.valid && calc.value);
      result.valid = (power.valid && calc.valid) || result.value;
      break;
    default:
      break;
  }

  return result;
}

static void general_output_feedback(general_output_channel_ctx_t *channel,
    const general_output_feedback_config_t *config, time_us_t now)
{
  ecu_core_runtime_value_ctx_t *feedback = &channel->data.feedback;
  bool active = channel->data.active.value;
  bool expected = active ^ config->inverted;
  bool mismatch;
  time_delta_us_t delay;
  input_value_t raw;
  error_t err;

  do {
    BREAK_IF(config->source == GENERAL_OUTPUT_FEEDBACK_DISABLED);

    if(channel->feedback_locked) {
      err = input_get_value(channel->feedback_id, &raw, NULL);
      feedback->valid = err == E_OK;
      if(feedback->valid) {
        feedback->value = config->input_type == ECU_GPIO_INPUT_TYPE_ANALOG ? raw * INPUTS_ANALOG_MULTIPLIER_R : (float)raw;
      } else if(err != E_AGAIN) {
        channel->diag.feedback_input_error = true;
      }
    } else {
      *feedback = channel->inputs.feedback;
      feedback->valid = feedback->valid && fast_isfinite(feedback->value);
    }

    if(channel->feedback_wait) {
      delay = active ? config->delay_on : config->delay_off;
      BREAK_IF(time_diff(now, channel->feedback_time) < delay);
      channel->feedback_wait = false;
    }
    if(!feedback->valid) {
      channel->mismatch = false;
      channel->diag.feedback_input_error = true;
      break;
    }

    if(config->input_type == ECU_GPIO_INPUT_TYPE_ANALOG) {
      mismatch = expected ? feedback->value < config->voltage_threshold_on : feedback->value > config->voltage_threshold_off;
    } else {
      mismatch = (feedback->value != ECU_RUNTIME_PARAMETER_FALSE) != expected;
    }
    if(mismatch && !channel->mismatch) {
      channel->mismatch_time = now;
    }
    channel->mismatch = mismatch;
    delay = active ? config->debounce_time_on : config->debounce_time_off;
    if(mismatch && time_diff(now, channel->mismatch_time) >= delay) {
      if(active) {
        channel->diag.feedback_on_error = true;
      } else {
        channel->diag.feedback_off_error = true;
      }
    }
  } while(0);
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
    if(inputs->value.value >= config->calcdata.threshold_on) {
      active = true;
    } else if(inputs->value.value <= config->calcdata.threshold_off) {
      active = false;
    }
    data->calcdata.value = active ^ config->calcdata.inverted;
  } else {
    data->calcdata.value = config->calcdata.inverted;
  }

  command = general_output_select(config->source, data->powermoding, data->calcdata);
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

  data->force_active = inputs->force.valid && fast_isfinite(inputs->force.value);
  target = data->force_active ? inputs->force.value > ECU_RUNTIME_PARAMETER_FALSE : channel->normal;

  do {
    if(!data->active.valid || target != data->active.value) {
      if(channel->locked && output_set_value(channel->output_id, target ^ config->inverted) != E_OK) {
        data->active.valid = false;
        data->feedback.valid = false;
        channel->diag.output_drive_error = true;
        break;
      }
      data->active.value = target;
      data->active.valid = true;
      channel->feedback_time = now;
      channel->feedback_wait = true;
      channel->mismatch = false;
    }

    general_output_feedback(channel, &config->feedback, now);
  } while(0);
}

static void general_output_dds_update(general_output_channel_ctx_t *channel,
    const general_output_channel_config_t *config)
{
  general_output_dds_t *dds = &channel->dds;
  general_output_data_t *data = &channel->data;
  const general_output_inputs_t *inputs = &channel->inputs;
  float frequency = 0.0f;
  float dutycycle = 0.0f;
  uint32_t increment = 0u;
  uint32_t threshold = 0u;
  uint32_t prim;

  data->force_active = inputs->force.valid && fast_isfinite(inputs->force.value);
  data->calcdata.valid = inputs->value.valid && fast_isfinite(inputs->value.value);
  if(data->calcdata.valid) {
    if(config->mode == GENERAL_OUTPUT_MODE_PWM) {
      frequency = config->pwm.frequency;
      dutycycle = inputs->value.value * config->pwm.gain + config->pwm.offset;
    } else {
      frequency = inputs->value.value * config->frequency.gain + config->frequency.offset;
      dutycycle = config->frequency.dutycycle;
    }
    data->calcdata.valid = fast_isfinite(frequency) && fast_isfinite(dutycycle);
  }

  if(data->calcdata.valid) {
    frequency = CLAMPF(frequency, 0.0f, GENERAL_OUTPUT_FREQUENCY_MAX);
    dutycycle = CLAMPF(dutycycle, 0.0f, 1.0f);
    increment = (uint32_t)(frequency * GENERAL_OUTPUT_DDS_SCALE + 0.5f);
    threshold = increment ? (uint32_t)(dutycycle * GENERAL_OUTPUT_DDS_PERIOD) : 0u;
  }
  data->calcdata.value = threshold != 0u;
  data->failsafe_active = !data->calcdata.valid && !data->force_active;
  data->requested = data->calcdata.valid ? data->calcdata.value : config->failsafe_value;
  if(data->force_active || !data->calcdata.valid) {
    bool active = data->force_active ? inputs->force.value > ECU_RUNTIME_PARAMETER_FALSE : config->failsafe_value;
    increment = 0u;
    threshold = active ? GENERAL_OUTPUT_DDS_PERIOD : 0u;
  }

  prim = EnterCritical();
  if(!increment || !dds->increment) {
    dds->phase = 0u;
  }
  if(!dds->phase || !threshold || threshold == GENERAL_OUTPUT_DDS_PERIOD) {
    dds->threshold = threshold;
  }
  dds->increment = increment;
  dds->next_threshold = threshold;
  ExitCritical(prim);
}

ITCM_FUNC void general_output_loop_fast(general_output_ctx_t *ctx)
{
  if(ctx->configured) {
    for(uint32_t i, mask = ctx->dds_mask; mask != 0u; mask &= mask - 1u) {
      i = POSITION_VAL(mask);
      general_output_channel_ctx_t *channel = &ctx->channels[i];
      general_output_dds_t *dds = &channel->dds;
      general_output_value_t *active = &channel->data.active;
      bool target = dds->phase < dds->threshold;

      dds->phase += dds->increment;
      if(dds->phase >= GENERAL_OUTPUT_DDS_PERIOD) {
        dds->phase -= GENERAL_OUTPUT_DDS_PERIOD;
        dds->threshold = dds->next_threshold;
      }

      CONTINUE_IF(active->valid && active->value == target);
      if(channel->locked && output_set_value(channel->output_id, target ^ ctx->config.channels[i].inverted) != E_OK) {
        active->valid = false;
        channel->diag.output_drive_error = true;
        continue;
      }
      active->value = target;
      active->valid = true;
    }
  }
}

void general_output_loop_slow(general_output_ctx_t *ctx)
{
  time_us_t now = time_now_us();
  ecu_powermoding_mode_t mode;

  if(ctx->configured) {

    if(powermoding_mode_get(&mode) != E_OK || mode >= POWERMODING_MODE_MAX) {
      mode = POWERMODING_MODE_UNKNOWN;
    }
    for(uint32_t i, mask = ctx->active_mask; mask != 0u; mask &= mask - 1u) {
      i = POSITION_VAL(mask);
      if(ctx->config.channels[i].mode != GENERAL_OUTPUT_MODE_DIGITAL) {
        general_output_dds_update(&ctx->channels[i], &ctx->config.channels[i]);
        continue;
      }
      general_output_powermoding(&ctx->channels[i], &ctx->config.channels[i].powermoding,
          ctx->previous_mode, mode, !ctx->mode_seen, now);
      general_output_process(&ctx->channels[i], &ctx->config.channels[i], now);
    }
    ctx->previous_mode = mode;
    if(mode != POWERMODING_MODE_UNKNOWN) {
      ctx->mode_seen = true;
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
