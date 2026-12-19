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
  ctx->capture_mask = 0u;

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
  const general_input_pulse_config_t *pulse = &config->pulse;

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

    if(config->processing == GENERAL_INPUT_PROCESSING_PULSE) {
      BREAK_IF_ACTION(config->input_type != ECU_GPIO_INPUT_TYPE_DIGITAL ||
          pulse->source >= GENERAL_INPUT_PULSE_MAX || config->sample_timeout < TIME_FAST_LOOP_PERIOD_US ||
          !fast_isfinite(pulse->frequency_min) || !fast_isfinite(pulse->frequency_max) ||
          pulse->frequency_min < 0.0f || pulse->frequency_max <= 0.0f || pulse->frequency_max > 1000.0f ||
          pulse->frequency_min > pulse->frequency_max || !fast_isfinite(pulse->dutycycle_min) ||
          !fast_isfinite(pulse->dutycycle_max) || pulse->dutycycle_min < 0.0f || pulse->dutycycle_max > 1.0f ||
          pulse->dutycycle_min > pulse->dutycycle_max || !fast_isfinite(pulse->gain) ||
          !fast_isfinite(pulse->offset), err = E_PARAM);

      BREAK_IF_ACTION(pulse->filter >= GENERAL_INPUT_FILTER_MAX, err = E_PARAM);
      if(pulse->filter == GENERAL_INPUT_FILTER_LPF) {
        BREAK_IF_ACTION(!fast_isfinite(pulse->lpf_alpha) || pulse->lpf_alpha <= 0.0f ||
            pulse->lpf_alpha > 1.0f, err = E_PARAM);
      } else if(pulse->filter == GENERAL_INPUT_FILTER_RMS) {
        BREAK_IF_ACTION(!pulse->rms_samples || pulse->rms_samples > GENERAL_INPUT_RMS_SAMPLES_MAX, err = E_PARAM);
      }
      if(pulse->wait_for_valid_pulses) {
        BREAK_IF_ACTION(!pulse->valid_pulses, err = E_PARAM);
        channel->data.value.valid = false;
      }
      channel->capture.timeout = config->sample_timeout / TIME_FAST_LOOP_PERIOD_US;
    }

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
  uint32_t rms_used = 0u;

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
      if(config->channels[i].processing == GENERAL_INPUT_PROCESSING_PULSE) {
        const general_input_pulse_config_t *pulse = &config->channels[i].pulse;

        ctx->capture_mask |= 1u << i;
        if(pulse->filter == GENERAL_INPUT_FILTER_RMS) {
          BREAK_IF_ACTION(rms_used + pulse->rms_samples > ITEMSOF(ctx->rms_pool), err = E_OVERFLOW);
          ctx->channels[i].rms.offset = (uint16_t)rms_used;
          rms_used += pulse->rms_samples;
        }
      }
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

STATIC_INLINE void general_input_capture_error(general_input_capture_t *capture)
{
  capture->buffer.count = 0u;
  capture->buffer.error = true;
  capture->confirmations = 0u;
  capture->started = false;
  capture->elapsed = 0u;
}

STATIC_INLINE void general_input_capture(general_input_capture_t *capture, bool level, uint16_t debounce_samples)
{
  general_input_pulse_buffer_t *buffer = &capture->buffer;

  do {
    if(!capture->initialized) {
      capture->initialized = true;
      capture->level = level;
      break;
    }

    if(++capture->elapsed > capture->timeout) {
      general_input_capture_error(capture);
    }
    BREAK_IF_ACTION(level == capture->level, capture->confirmations = 0u);
    BREAK_IF_ACTION(capture->confirmations < debounce_samples, capture->confirmations++);

    // Both edges are delayed by the same sample count, preserving the first-edge intervals.
    capture->confirmations = 0u;

    capture->level = level;
    if(level) {
      if(capture->started) {
        if(buffer->count < GENERAL_INPUT_PULSES_MAX) {
          general_input_pulse_sample_t *sample = &buffer->samples[buffer->count++];
          sample->period = capture->elapsed;
          sample->high = capture->high;
        } else {
          general_input_capture_error(capture);
        }
      }
      capture->started = true;
      capture->elapsed = 0u;
    } else {
      capture->high = capture->elapsed;
    }
  } while(0);
}

ITCM_FUNC void general_input_loop_fast(general_input_ctx_t *ctx)
{
  input_value_t raw;
  bool level;

  if(ctx->configured) {
    for(uint32_t i, mask = ctx->capture_mask; mask != 0u; mask &= mask - 1u) {
      i = POSITION_VAL(mask);
      general_input_channel_ctx_t *channel = &ctx->channels[i];

      if(channel->locked) {
        if(input_get_value(channel->input_id, &raw, NULL) != E_OK) {
          general_input_capture_error(&channel->capture);
          channel->capture.initialized = false;
          continue;
        }
        level = raw != 0;
      } else {
        if(!channel->source.valid || !fast_isfinite(channel->source.value)) {
          general_input_capture_error(&channel->capture);
          channel->capture.initialized = false;
          continue;
        }
        level = channel->source.value != ECU_RUNTIME_PARAMETER_FALSE;
      }
      general_input_capture(&channel->capture, level ^ ctx->config.channels[i].digital.inverted,
          ctx->config.channels[i].pulse.debounce_samples);
    }
  }
}

static void general_input_pulse_invalid(general_input_channel_ctx_t *channel,
    const general_input_channel_config_t *config)
{
  channel->valid_pulses = 0u;
  channel->filter_ready = false;
  channel->rms.count = 0u;
  channel->rms.index = 0u;
  channel->data.value.value = config->failsafe_value;
  channel->data.value.valid = config->failsafe_valid && !config->pulse.wait_for_valid_pulses;
}

static float general_input_rms(general_input_rms_t *rms, float *squares, uint8_t samples, float value)
{
  float sum = 0.0f;

  squares[rms->index++] = value * value;
  if(rms->index >= samples) {
    rms->index = 0u;
  }
  if(rms->count < samples) {
    rms->count++;
  }

  // Recompute the bounded sum to avoid drift when long periods leave the window.
  for(uint32_t i = 0; i < rms->count; i++) {
    sum += squares[i];
  }

  return fast_sqrt(sum / rms->count);
}

static void general_input_pulse_process(general_input_ctx_t *ctx, uint32_t index)
{
  general_input_channel_ctx_t *channel = &ctx->channels[index];
  const general_input_channel_config_t *config = &ctx->config.channels[index];
  const general_input_pulse_config_t *pulse = &config->pulse;
  general_input_pulse_buffer_t *buffer = &channel->capture.buffer;
  general_input_pulse_buffer_t pending;
  float frequency, dutycycle, value;
  uint32_t prim;

  prim = EnterCritical();
  pending = *buffer;
  buffer->count = 0u;
  buffer->error = false;
  ExitCritical(prim);

  if(pending.error) {
    channel->diag.input_error = true;
    general_input_pulse_invalid(channel, config);
  }
  for(uint32_t i = 0; i < pending.count; i++) {
    const general_input_pulse_sample_t *sample = &pending.samples[i];
    frequency = (float)TIME_FAST_LOOP_FREQUENCY / sample->period;
    dutycycle = (float)sample->high / sample->period;

    if(frequency < pulse->frequency_min || frequency > pulse->frequency_max ||
        dutycycle < pulse->dutycycle_min || dutycycle > pulse->dutycycle_max) {
      channel->diag.range_error = true;
      general_input_pulse_invalid(channel, config);
      continue;
    }

    if(pulse->source == GENERAL_INPUT_PULSE_FREQUENCY) {
      value = frequency;
    } else if(pulse->source == GENERAL_INPUT_PULSE_DUTYCYCLE) {
      value = dutycycle;
    } else {
      value = (float)(sample->period * TIME_FAST_LOOP_PERIOD_US);
    }

    if(pulse->filter == GENERAL_INPUT_FILTER_LPF) {
      if(channel->filter_ready) {
        value = BLEND(channel->filtered, value, pulse->lpf_alpha);
      }
      channel->filtered = value;
      channel->filter_ready = true;
    } else if(pulse->filter == GENERAL_INPUT_FILTER_RMS) {
      value = general_input_rms(&channel->rms, &ctx->rms_pool[channel->rms.offset], pulse->rms_samples, value);
    }

    value = value * pulse->gain + pulse->offset;
    if(!fast_isfinite(value)) {
      channel->diag.range_error = true;
      general_input_pulse_invalid(channel, config);
      continue;
    }
    if(pulse->wait_for_valid_pulses && channel->valid_pulses < pulse->valid_pulses) {
      channel->valid_pulses++;
      CONTINUE_IF(channel->valid_pulses < pulse->valid_pulses);
    }
    channel->data.value.value = value;
    channel->data.value.valid = true;
  }
}

void general_input_loop_slow(general_input_ctx_t *ctx)
{
  time_us_t now = time_now_us();

  if(ctx->configured) {
    for(uint32_t i, mask = ctx->active_mask; mask != 0u; mask &= mask - 1u) {
      i = POSITION_VAL(mask);
      if(ctx->config.channels[i].processing == GENERAL_INPUT_PROCESSING_PULSE) {
        general_input_pulse_process(ctx, i);
        continue;
      }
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
