/*
 * timing_knockwindow.c
 *
 *  Created on: 5 окт. 2026 г.
 *      Author: VHEMaster
 */



#include "config_global.h"
#include "timing_common.h"
#include "config_hw.h"
#include "common.h"
#include "interpolation.h"

static void knockwindow_pulsedadc_sampling_cplt_cb_t(void *usrdata, const pulsedadc_sampling_cplt_ctx_t *cplt_ctx);
static void knockwindow_pulsedadc_sampling_error_cb_t(void *usrdata);
static void knockwindow_buffer_normalize(knockwindow_setup_runtime_ctx_t *setup_runtime, knockwindow_sampling_cplt_ctx_t *sampling_cplt_ctx);

error_t knockwindow_init(knockwindow_ctx_t *ctx, const knockwindow_init_ctx_t *init_ctx)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(ctx == NULL || init_ctx == NULL, err = E_PARAM);
    BREAK_IF_ACTION(init_ctx->calibration_config == NULL, err = E_PARAM);

    memset(ctx, 0u, sizeof(knockwindow_ctx_t));
    memcpy(&ctx->init, init_ctx, sizeof(knockwindow_init_ctx_t));


    ctx->ready = true;

  } while(0);

  return err;
}

error_t knockwindow_configure(knockwindow_ctx_t *ctx, const knockwindow_config_t *config)
{
  error_t err = E_OK;
  const knockwindow_config_setup_ctx_t *config_setup;
  knockwindow_setup_ctx_t *setup;

  do {
    BREAK_IF_ACTION(ctx == NULL || config == NULL, err = E_PARAM);
    BREAK_IF_ACTION(ctx->ready == false, err = E_NOTRDY);

    ctx->configured = false;

    if(&ctx->config != config) {
      memcpy(&ctx->config, config, sizeof(knockwindow_config_t));
    }

    if(ctx->config.enabled) {
      for(uint8_t i = 0; i < KNOCKWINDOW_CONFIG_SETUP_MAX; i++) {
        config_setup = &ctx->config.setups[i];
        setup = &ctx->setups[i];

        if(config_setup->enabled) {
          err = ecu_devices_get_pulsedadc_ctx(config_setup->pulsedadc_instance, &setup->pulsedadc_ctx);
          BREAK_IF(err != E_OK);

          err = ecu_devices_pulsedadc_register_cb(config_setup->pulsedadc_instance,
              knockwindow_pulsedadc_sampling_cplt_cb_t,
              knockwindow_pulsedadc_sampling_error_cb_t,
              setup);
          BREAK_IF(err != E_OK);
        }
      }

      ctx->configured = true;
    }

  } while(0);

  return err;
}

error_t knockwindow_reset(knockwindow_ctx_t *ctx)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(ctx == NULL, err = E_PARAM);
    BREAK_IF_ACTION(ctx->ready == false, err = E_NOTRDY);

    ctx->configured = false;

  } while(0);

  return err;
}

error_t knockwindow_get_runtime_data_ptr(knockwindow_ctx_t *ctx, knockwindow_runtime_ctx_t **runtime_data)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(ctx == NULL, err = E_PARAM);
    BREAK_IF_ACTION(runtime_data == NULL, err = E_PARAM);
    BREAK_IF_ACTION(ctx->ready == false, err = E_NOTRDY);

    *runtime_data = &ctx->runtime;

  } while(0);

  return err;
}

OPTIMIZE_FAST
ITCM_FUNC void knockwindow_signal_update_callback(knockwindow_ctx_t *ctx, const timing_base_data_t *timing_base_data)
{
  error_t err;
  timing_base_crankshaft_mode_t crankshaft_mode;
  const ecu_config_engine_calibration_t *calibration_config;
  const timing_base_data_crankshaft_t *crankshaft_data;
  const knockwindow_config_t *config;
  const knockwindow_config_setup_ctx_t *config_setup;
  const knockwindow_config_setup_cylinder_t *cy_config;
  const knockwindow_runtime_input_ctx_t *inputs;
  knockwindow_runtime_ctx_t *runtime;
  knockwindow_setup_runtime_ctx_t *setup_runtime;
  knockwindow_setup_runtime_cylinder_ctx_t *runtime_cy;
  knockwindow_setup_ctx_t *setup;
  uint16_t samples_requested;
  time_float_delta_us_t window_delta;
  ecu_bank_t bank_cy;
  time_us_t now;
  bool continue_flag;

  uint32_t cylinders_count;
  float window_start, window_end, window_start_advanced, window_prepare, window_overflow, uspd;

  do {
    config = &ctx->config;

    BREAK_IF(ctx->configured == false);
    BREAK_IF(config->enabled == false);

    crankshaft_mode = timing_base_data->crankshaft.mode;
    calibration_config = ctx->init.calibration_config;
    cylinders_count = calibration_config->cylinders.cylinders_count;

    for(knockwindow_config_setup_t s = 0; s < KNOCKWINDOW_CONFIG_SETUP_MAX; s++) {
      config_setup = &config->setups[s];
      CONTINUE_IF(config_setup->enabled == false);

      setup = &ctx->setups[s];
      BREAK_IF(setup->pulsedadc_ctx == NULL);

      setup->timing_base_data = timing_base_data;

      runtime = &ctx->runtime;

      setup_runtime = &setup->runtime;

      for(ecu_cylinder_t i = 0, cy; i < cylinders_count; i++) {
        continue_flag = false;
        cy_config = &config_setup->cylinders_supported[i];
        cy = cy_config->cy;

        CONTINUE_IF(cy_config->enabled == false && setup_runtime->cylinder_occupied != cy);

        bank_cy = calibration_config->cylinders.setup.cylinders[cy].bank;
        inputs = &runtime->input_banked[bank_cy];
        crankshaft_data = &timing_base_data->sequentialed[TIMING_RUNTIME_CYLINDER_SEQUENTIAL].cylinders[cy].crankshaft_data;
        runtime_cy = &setup_runtime->cylinder[cy];

        if(crankshaft_mode < TIMING_CRANKSHAFT_MODE_VALID) {
          continue_flag = true;
        }

        if(inputs->allowed.valid != true || inputs->allowed.value != ECU_RUNTIME_PARAMETER_TRUE) {
          continue_flag = true;
        }

        if(inputs->knock_window_start.valid != true || inputs->knock_window_end.valid != true) {
          continue_flag = true;
        }

        window_start = -inputs->knock_window_start.value;
        window_end = -inputs->knock_window_end.value;
        window_start_advanced = window_start - config->window_start_advance;
        window_prepare = window_start_advanced - config->window_prepare_advance;
        window_overflow = window_end + config->window_overflow_threshold;

        if(runtime_cy->state == KNOCKWINDOW_STATE_SYNC) {
          if(crankshaft_data->valid &&
              (crankshaft_data->sensor_data.current.position > window_end ||
              crankshaft_data->sensor_data.current.position < window_prepare)) {
            runtime_cy->state = KNOCKWINDOW_STATE_WAITING;
          }
        } else if(runtime_cy->state == KNOCKWINDOW_STATE_WAITING) {
          if(setup_runtime->working == false) {
            if(crankshaft_data->valid == true && continue_flag == false) {
              if(crankshaft_data->sensor_data.current.position >= window_prepare && crankshaft_data->sensor_data.current.position < window_end) {
                if(crankshaft_data->sensor_data.current.position < window_start_advanced) {
                  uspd = crankshaft_data->sensor_data.us_per_degree_pulsed;
                  window_delta = (window_end - window_start_advanced) * uspd;
                  samples_requested = window_delta * setup->pulsedadc_ctx->sampling_frequency * TIME_S_IN_US;
                  setup_runtime->sampling_frequency = setup->pulsedadc_ctx->sampling_frequency;
                  setup_runtime->cylinder_occupied = cy;
                  setup_runtime->uspd = uspd;
                  setup_runtime->position_start = -window_start_advanced;
                  setup_runtime->position_cplt = -window_end;
                  setup_runtime->position_start_target = -window_start;
                  setup_runtime->position_cplt_target = -window_end;
                  setup_runtime->samples_requested = samples_requested;
                  setup_runtime->cplt_irq = false;
                  setup_runtime->error_irq = false;
                  err = pulsedadc_prepare(setup->pulsedadc_ctx, samples_requested);
                  if(err == E_OVERFLOW) {
                    runtime_cy->state = KNOCKWINDOW_STATE_SYNC;
                    continue;
                  } else if(err != E_OK) {
                    runtime_cy->state = KNOCKWINDOW_STATE_SYNC;
                    // TODO: error handling
                    break;
                  }
                  runtime_cy->state = KNOCKWINDOW_STATE_PREPARED;
                  setup_runtime->working = true;
                } else {
                  runtime_cy->state = KNOCKWINDOW_STATE_SYNC;
                  // TODO: OVERSHOOT
                  break;
                }
              }
            } else {
              runtime_cy->state = KNOCKWINDOW_STATE_SYNC;
              continue;
            }
          }
        } else if(setup_runtime->working == true && setup_runtime->cylinder_occupied == cy) {
          if(runtime_cy->state == KNOCKWINDOW_STATE_PREPARED) {
            if(crankshaft_data->valid == true && continue_flag == false) {
              if(crankshaft_data->sensor_data.current.position >= window_start_advanced) {
                if(crankshaft_data->sensor_data.current.position < window_end) {
                  now = time_now_us();
                  setup_runtime->working_started_time = now;
                  setup_runtime->position_start = time_interpolate_value(
                      crankshaft_data->sensor_data.previous.timestamp, now, crankshaft_data->sensor_data.current.timestamp,
                      crankshaft_data->sensor_data.previous.position, crankshaft_data->sensor_data.current.position);
                  err = pulsedadc_start(setup->pulsedadc_ctx);
                  if(err != E_OK) {
                    runtime_cy->state = KNOCKWINDOW_STATE_SYNC;
                    setup_runtime->cylinder_occupied = ECU_CYLINDER_MAX;
                    setup_runtime->working = false;
                    // TODO: error handling
                    break;
                  }
                  runtime_cy->state = KNOCKWINDOW_STATE_SAMPLING;
                } else {
                  runtime_cy->state = KNOCKWINDOW_STATE_SYNC;
                  setup_runtime->cylinder_occupied = ECU_CYLINDER_MAX;
                  setup_runtime->working = false;
                  // TODO: OVERSHOOT
                  break;
                }
              }
            } else {
              err = pulsedadc_stop(setup->pulsedadc_ctx);
              if(err != E_OK) {
                // TODO: error handling
                break;
              }
              runtime_cy->state = KNOCKWINDOW_STATE_SYNC;
              setup_runtime->cylinder_occupied = ECU_CYLINDER_MAX;
              setup_runtime->working = false;
              break;
            }
          } else if(runtime_cy->state == KNOCKWINDOW_STATE_SAMPLING) {
            if(setup_runtime->cplt_irq) {
              if(setup->sampling_cplt_ctx.samples_buffer != NULL &&
                  setup->sampling_cplt_ctx.samples_count > 0u) {
                setup->sampling_cplt_ctx.position_start = -setup_runtime->position_start;
                setup->sampling_cplt_ctx.position_cplt = -setup_runtime->position_cplt;
                setup->sampling_cplt_ctx.cylinder = setup_runtime->cylinder_occupied;
                setup->sampling_cplt_ctx.setup_index = s;

                if(continue_flag == false) {
                  knockwindow_buffer_normalize(setup_runtime, &setup->sampling_cplt_ctx);

                  if(ctx->init.callback != NULL) {
                    ctx->init.callback(ctx->init.callback_usrdata, &setup->sampling_cplt_ctx);
                  }
                }
              }

              runtime_cy->state = KNOCKWINDOW_STATE_SYNC;
              setup_runtime->cplt_irq = false;
              setup_runtime->cylinder_occupied = ECU_CYLINDER_MAX;
              setup_runtime->working = false;
            } else if(setup_runtime->error_irq) {
              runtime_cy->state = KNOCKWINDOW_STATE_SYNC;
              setup_runtime->error_irq = false;
              setup_runtime->cylinder_occupied = ECU_CYLINDER_MAX;
              setup_runtime->working = false;
            } else if(crankshaft_data->sensor_data.current.position >= window_overflow || continue_flag == true) {
              err = pulsedadc_get_samples(setup->pulsedadc_ctx, &setup->sampling_cplt_ctx.samples_buffer, &setup->sampling_cplt_ctx.samples_count);
              if(err != E_OK) {
                setup->sampling_cplt_ctx.samples_buffer = NULL;
                setup->sampling_cplt_ctx.samples_count = 0u;
              }
              err = pulsedadc_stop(setup->pulsedadc_ctx);
              if(err != E_OK) {
                runtime_cy->state = KNOCKWINDOW_STATE_SYNC;
                setup_runtime->cylinder_occupied = ECU_CYLINDER_MAX;
                setup_runtime->working = false;
                setup_runtime->cplt_irq = false;
                setup_runtime->error_irq = false;
                break;
              }

              if(setup->sampling_cplt_ctx.samples_buffer != NULL &&
                  setup->sampling_cplt_ctx.samples_count > 0u) {
                setup_runtime->position_cplt = -crankshaft_data->sensor_data.current.position;
                setup->sampling_cplt_ctx.time_start = setup_runtime->working_started_time;
                setup->sampling_cplt_ctx.time_cplt = time_now_us();
                setup->sampling_cplt_ctx.position_start = -setup_runtime->position_start;
                setup->sampling_cplt_ctx.position_cplt = -setup_runtime->position_cplt;
                setup->sampling_cplt_ctx.cylinder = setup_runtime->cylinder_occupied;
                setup->sampling_cplt_ctx.setup_index = s;

                if(continue_flag == false) {
                  knockwindow_buffer_normalize(setup_runtime, &setup->sampling_cplt_ctx);

                  if(ctx->init.callback != NULL) {
                    ctx->init.callback(ctx->init.callback_usrdata, &setup->sampling_cplt_ctx);
                  }
                }
              }

              setup_runtime->cplt_irq = false;
              setup_runtime->error_irq = false;

              runtime_cy->state = KNOCKWINDOW_STATE_SYNC;
              setup_runtime->working = false;
            }
          }
        }
      }
    }
  } while(0);
}

OPTIMIZE_FAST
ITCM_FUNC static void knockwindow_pulsedadc_sampling_cplt_cb_t(void *usrdata, const pulsedadc_sampling_cplt_ctx_t *cplt_ctx)
{
  knockwindow_setup_ctx_t *setup = (knockwindow_setup_ctx_t *)usrdata;
  const timing_base_data_crankshaft_t *crankshaft_data;
  const timing_base_data_t *timing_base_data;
  ecu_cylinder_t cy = setup->runtime.cylinder_occupied;
  ckp_data_position_t sensordata_current;
  ckp_data_position_t sensordata_previous;
  uint32_t prim;
  time_us_t now;

  do {
    BREAK_IF(!setup->runtime.working);
    BREAK_IF(cy >= ECU_CYLINDER_MAX);

    timing_base_data = setup->timing_base_data;
    BREAK_IF(timing_base_data == NULL);

    crankshaft_data = &timing_base_data->sequentialed[TIMING_RUNTIME_CYLINDER_SEQUENTIAL].cylinders[cy].crankshaft_data;

    prim = EnterCritical();
    now = time_now_us();
    sensordata_current = crankshaft_data->sensor_data.current;
    sensordata_previous = crankshaft_data->sensor_data.previous;
    ExitCritical(prim);

    setup->runtime.position_cplt = time_interpolate_value(
        sensordata_previous.timestamp, now, sensordata_current.timestamp,
        sensordata_previous.position, sensordata_current.position);

    setup->sampling_cplt_ctx.samples_buffer = cplt_ctx->samples_buffer;
    setup->sampling_cplt_ctx.samples_count = cplt_ctx->samples_count;
    setup->sampling_cplt_ctx.time_start = cplt_ctx->time_start;
    setup->sampling_cplt_ctx.time_cplt = cplt_ctx->time_cplt;

    setup->runtime.cplt_irq = true;
  } while(0);
}

ITCM_FUNC static void knockwindow_pulsedadc_sampling_error_cb_t(void *usrdata)
{
  knockwindow_setup_ctx_t *setup = (knockwindow_setup_ctx_t *)usrdata;

  if(setup->runtime.working) {
    setup->runtime.error_irq = true;
  }
}

ITCM_FUNC static void knockwindow_buffer_normalize(knockwindow_setup_runtime_ctx_t *setup_runtime, knockwindow_sampling_cplt_ctx_t *sampling_cplt_ctx)
{
  float position_start_target = setup_runtime->position_start_target;
  float position_cplt_target = setup_runtime->position_cplt_target;
  float position_start = sampling_cplt_ctx->position_start;
  float position_cplt = sampling_cplt_ctx->position_cplt;
  const uint16_t *samples_buffer = sampling_cplt_ctx->samples_buffer;

  float position_start_diff = position_start - position_start_target;
  float position_cplt_diff =  position_cplt_target - position_cplt;

  float sampling_frequency = setup_runtime->sampling_frequency;
  float uspd = setup_runtime->uspd;

  float multiplying = uspd * sampling_frequency * TIME_S_IN_US;
  float r_multiplying = 1.0f / multiplying;

  uint32_t samples_count = sampling_cplt_ctx->samples_count;

  uint32_t samples_cut_start = 0;
  uint32_t samples_cut_end = 0;

  position_start = FMAF(r_multiplying, -0.5f, position_start);

  if(position_start_diff > 0) {
    samples_cut_start = roundf(position_start_diff * multiplying);
    if(samples_cut_start > samples_count)
      samples_cut_start = samples_count;
    samples_buffer += samples_cut_start;
    samples_count -= samples_cut_start;
    position_start = FMAF(-(float)samples_cut_start, r_multiplying, position_start);
  }

  if(position_cplt_diff > 0) {
    samples_cut_end = roundf(position_cplt_diff * multiplying);
    if(samples_cut_end > samples_count)
      samples_cut_end = samples_count;
    samples_count -= samples_cut_end;
    position_cplt = FMAF((float)samples_cut_end, r_multiplying, position_cplt);
  }

  sampling_cplt_ctx->samples_buffer = samples_buffer;
  sampling_cplt_ctx->samples_count = samples_count;
  sampling_cplt_ctx->position_start = position_start;
  sampling_cplt_ctx->position_cplt = position_cplt;
}
