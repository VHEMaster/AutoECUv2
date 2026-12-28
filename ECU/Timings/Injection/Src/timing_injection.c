/*
 * timing_injection.c
 *
 *  Created on: Aug 14, 2024
 *      Author: VHEMaster
 */

#include <math.h>
#include <math_fast.h>
#include "config_global.h"
#include "timing_common.h"
#include "config_hw.h"
#include "common.h"
#include "interpolation.h"

error_t injection_init(injection_ctx_t *ctx, const injection_init_ctx_t *init_ctx)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(ctx == NULL || init_ctx == NULL, err = E_PARAM);
    BREAK_IF_ACTION(init_ctx->calibration_config == NULL, err = E_PARAM);

    memset(ctx, 0u, sizeof(injection_ctx_t));
    memcpy(&ctx->init, init_ctx, sizeof(injection_init_ctx_t));


    ctx->ready = true;

  } while(0);

  return err;
}

error_t injection_configure(injection_ctx_t *ctx, const injection_config_t *config)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(ctx == NULL || config == NULL, err = E_PARAM);
    BREAK_IF_ACTION(ctx->ready == false, err = E_NOTRDY);

    ctx->configured = false;
    ctx->runtime_ignition = NULL;

    if(&ctx->config != config) {
      memcpy(&ctx->config, config, sizeof(injection_config_t));
    }

    if(ctx->config.enabled) {
      // TODO: assign proper instance
      err = ecu_timings_ignition_get_runtime_data_ptr(ECU_TIMING_IGNITION_1, &ctx->runtime_ignition);
      BREAK_IF_ACTION(err != E_OK, err = E_FAULT);
      BREAK_IF_ACTION(ctx->runtime_ignition == NULL, err = E_FAULT);

      err = ecu_config_gpio_input_get_id(config->power_voltage_pin, &ctx->power_voltage_pin);
      BREAK_IF(err != E_OK);

      ctx->configured = true;
    }

  } while(0);

  return err;
}

error_t injection_reset(injection_ctx_t *ctx)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(ctx == NULL, err = E_PARAM);
    BREAK_IF_ACTION(ctx->ready == false, err = E_NOTRDY);

    ctx->configured = false;

  } while(0);

  return err;
}

error_t injection_get_runtime_data_ptr(injection_ctx_t *ctx, injection_runtime_ctx_t **runtime_data)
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

OPTIMIZE_FAST ITCM_FUNC
static injection_config_perf_calc_strategy_t injection_performance_calc_pressure(
    const injection_config_group_setup_t *group_config, const injection_runtime_input_ctx_t *input,
    float *injector_input_pressure, float *injector_output_pressure, float *injector_pressure_diff)
{
  injection_config_perf_calc_strategy_t strategy;
  const ecu_core_runtime_value_ctx_t *fps;
  const ecu_core_runtime_value_ctx_t *map;
  const ecu_core_runtime_value_ctx_t *bps;
  bool fps_valid;
  bool map_valid;
  float fuel_pressure;
  float fuel_pressure_diff;
  float output_pressure;
  float manifold_pressure;
  float barometric_pressure;
  float fuel_pressure_raw;
  float manifold_pressure_raw;
  float barometric_pressure_raw;

  strategy = group_config->performance_calc_strategy;
  fps = NULL;
  map = NULL;
  fps_valid = false;
  map_valid = false;

  if(strategy == INJECTION_CONFIG_GROUP_PERF_CALC_STRATEGY_FPS_MAP ||
      strategy == INJECTION_CONFIG_GROUP_PERF_CALC_STRATEGY_FPS) {
    if(group_config->performance_fuel_pressure_io_type < ECU_CONFIG_IO_FPS_MAX) {
      fps = &input->fuel_pressures[group_config->performance_fuel_pressure_io_type];
      fps_valid = fps->valid;
    }
  }
  if(strategy == INJECTION_CONFIG_GROUP_PERF_CALC_STRATEGY_STATIC_MAP ||
      strategy == INJECTION_CONFIG_GROUP_PERF_CALC_STRATEGY_FPS_MAP) {
    if(group_config->performance_fuel_pressure_map_io_type < ECU_CONFIG_IO_MAP_MAX) {
      map = &input->manifold_pressures[group_config->performance_fuel_pressure_map_io_type];
      map_valid = map->valid;
    }
  }

  switch(strategy) {
    case INJECTION_CONFIG_GROUP_PERF_CALC_STRATEGY_FPS_MAP:
      if(!map_valid) {
        strategy = INJECTION_CONFIG_GROUP_PERF_CALC_STRATEGY_SIMPLE;
      } else if(!fps_valid) {
        if(group_config->performance_calc_fallback_strategy == INJECTION_CONFIG_GROUP_PERF_CALC_FALLBACK_STRATEGY_STATIC_MAP) {
          strategy = INJECTION_CONFIG_GROUP_PERF_CALC_STRATEGY_STATIC_MAP;
        } else {
          strategy = INJECTION_CONFIG_GROUP_PERF_CALC_STRATEGY_SIMPLE;
        }
      }
      break;
    case INJECTION_CONFIG_GROUP_PERF_CALC_STRATEGY_STATIC_MAP:
      if(!map_valid) {
        strategy = INJECTION_CONFIG_GROUP_PERF_CALC_STRATEGY_SIMPLE;
      }
      break;
    case INJECTION_CONFIG_GROUP_PERF_CALC_STRATEGY_FPS:
      if(!fps_valid) {
        strategy = INJECTION_CONFIG_GROUP_PERF_CALC_STRATEGY_SIMPLE;
      }
      break;
    case INJECTION_CONFIG_GROUP_PERF_CALC_STRATEGY_SIMPLE:
      break;
    default:
      strategy = INJECTION_CONFIG_GROUP_PERF_CALC_STRATEGY_SIMPLE;
      break;
  }

  fuel_pressure_raw = group_config->performance_fuelramp_nominal_pressure;
  fuel_pressure = fuel_pressure_raw;
  barometric_pressure_raw = 1.0f;
  barometric_pressure = 1.0f;

  if(strategy == INJECTION_CONFIG_GROUP_PERF_CALC_STRATEGY_FPS_MAP ||
      strategy == INJECTION_CONFIG_GROUP_PERF_CALC_STRATEGY_FPS) {
    fuel_pressure_raw = fps->value;
    if(fuel_pressure_raw >= group_config->performance_fuel_pressure_fuelramp_clamp_max) {
      // TODO: DTC here, when running
      // TODO: optionally, stop the injection
      fuel_pressure = group_config->performance_fuel_pressure_fuelramp_clamp_max;
    } else if(fuel_pressure_raw <= group_config->performance_fuel_pressure_fuelramp_clamp_min) {
      // TODO: DTC here, when running
      // TODO: optionally, stop the injection
      fuel_pressure = group_config->performance_fuel_pressure_fuelramp_clamp_min;
    } else {
      fuel_pressure = fuel_pressure_raw;
    }
  }

  if(group_config->performance_fuel_pressure_bps_io_type < ECU_CONFIG_IO_BPS_MAX) {
    bps = &input->barometric_pressures[group_config->performance_fuel_pressure_bps_io_type];
    if(bps->valid) {
      barometric_pressure_raw = bps->value;
      if(barometric_pressure_raw >= group_config->performance_fuel_pressure_barometric_clamp_max) {
        // TODO: DTC here
        // TODO: optionally, stop the injection
        barometric_pressure = group_config->performance_fuel_pressure_barometric_clamp_max;
      } else if(barometric_pressure_raw <= group_config->performance_fuel_pressure_barometric_clamp_min) {
        // TODO: DTC here
        // TODO: optionally, stop the injection
        barometric_pressure = group_config->performance_fuel_pressure_barometric_clamp_min;
      } else {
        barometric_pressure = barometric_pressure_raw;
      }
    }
  }

  if(strategy == INJECTION_CONFIG_GROUP_PERF_CALC_STRATEGY_STATIC_MAP ||
      strategy == INJECTION_CONFIG_GROUP_PERF_CALC_STRATEGY_FPS_MAP) {
    manifold_pressure_raw = map->value;
    if(manifold_pressure_raw >= group_config->performance_fuel_pressure_manifold_clamp_max) {
      // TODO: DTC here, when running
      // TODO: optionally, stop the injection
      manifold_pressure = group_config->performance_fuel_pressure_manifold_clamp_max;
    } else if(manifold_pressure_raw <= group_config->performance_fuel_pressure_manifold_clamp_min) {
      // TODO: DTC here, when running
      // TODO: optionally, stop the injection
      manifold_pressure = group_config->performance_fuel_pressure_manifold_clamp_min;
    } else {
      manifold_pressure = manifold_pressure_raw;
    }

    // Do not hide a non-positive pressure differential by clamping the inputs.
    if(fuel_pressure_raw + barometric_pressure_raw <= manifold_pressure_raw) {
      fuel_pressure = fuel_pressure_raw;
      barometric_pressure = barometric_pressure_raw;
      manifold_pressure = manifold_pressure_raw;

      // TODO: stop the injection
    }
    fuel_pressure_diff = fuel_pressure + barometric_pressure - manifold_pressure;
    output_pressure = manifold_pressure;
  } else {
    if(fuel_pressure_raw <= 0.0f) {
      fuel_pressure = fuel_pressure_raw;
    }
    fuel_pressure_diff = fuel_pressure;
    output_pressure = barometric_pressure;
  }

  *injector_pressure_diff = fuel_pressure_diff;
  *injector_input_pressure = fuel_pressure + barometric_pressure;
  *injector_output_pressure = output_pressure;

  return strategy;
}

OPTIMIZE_FAST ITCM_FUNC
static float injection_performance_calc_multiplier(const injection_config_group_setup_t *group_config,
    const injection_runtime_input_ctx_t *input, float pressure_diff)
{
  const ecu_core_runtime_value_ctx_t *fts;
  float density_ratio_inv;
  float temperature_factor;
  float pressure_reference;

  RETURN_IF(pressure_diff <= 0.0f || group_config->performance_static_fuel_pressure <= 0.0f, 0.0f);

  density_ratio_inv = 1.0f;
  if(group_config->performance_use_fuel_temperature_sensor &&
      group_config->performance_fuel_temperature_expansion > 0.0f &&
      (uint32_t)group_config->performance_fuel_temperature_io_type < ECU_CONFIG_IO_FTS_MAX) {
    fts = &input->fuel_temperatures[group_config->performance_fuel_temperature_io_type];
    if(fts->valid) {
      temperature_factor = 1.0f + group_config->performance_fuel_temperature_expansion *
          (fts->value - group_config->performance_fuel_temperature_reference);
      density_ratio_inv = temperature_factor;
    }
  }

  pressure_reference = group_config->performance_static_fuel_pressure * density_ratio_inv;
  RETURN_IF(pressure_reference <= 0.0f, 0.0f);

  return fast_sqrt(pressure_diff / pressure_reference);
}

OPTIMIZE_FAST
ITCM_FUNC void injection_signal_update_callback(injection_ctx_t *ctx, const timing_base_data_t *timing_base_data)
{
  error_t err;
  time_us_t now, last;
  time_float_delta_us_t time_delta;
  ignition_runtime_ctx_t *runtime_ignition;

  timing_base_crankshaft_mode_t crankshaft_mode;
  injection_config_group_mode_t group_mode;
  input_value_t input_analog_value;
  float power_voltage;


  injection_config_group_phase_slew_rate_mode_t phase_slew_rate_mode;
  timing_base_runtime_cylinder_sequentialed_type_t sequentialed_mode_req;
  timing_base_runtime_cylinder_sequentialed_type_t sequentialed_mode_cy;
  bool needtoclear;
  bool needtoclear_cy;
  output_value_t output_value;
  bool output_valid;
  uint32_t banks_count;
  uint32_t cylinders_count;
  float banks_count_r;

  const injection_config_t *config;
  const injection_config_group_setup_t *group_config;
  const injection_config_group_cylinder_setup_t *cy_config;
  const timing_base_data_crankshaft_t *crankshaft;
  const ecu_config_engine_calibration_t *calibration_config;
  const timing_base_data_crankshaft_t *crankshaft_data_cy;

  float signal_prepare_advance;
  injection_runtime_ctx_t *runtime;
  injection_runtime_group_ctx_t *runtime_gr;
  injection_runtime_group_cylinder_ctx_t *runtime_cy;
  ecu_core_runtime_value_ctx_t *ignition_acceptance_cy;
  ecu_core_runtime_value_ctx_t *ignition_inhibition_cy;
  ecu_cylinder_t cy_opposite;
  ecu_bank_t bank_cy;

  bool input_valid;
  bool input_valid_b[ECU_BANK_MAX];
  bool input_allowed_b[ECU_BANK_MAX];
  float input_injection_phase_b[ECU_BANK_MAX];
  float input_injection_mass_b[ECU_BANK_MAX];

  float lag_time_gr;
  float lag_time_gr_b[ECU_BANK_MAX];
  float lag_time_gr_mean;
  sMathInterpolateInput performance_dynamic_input_x;
  sMathInterpolateInput performance_dynamic_input_y;
  const injection_config_relation_2d_t *performance_dynamic_table;
  float lag_time_cy;
  float pulse_time_cy;
  float degrees_per_cycle;
  float enrichment_late_phase_gr;
  float injection_time_gr_mean;
  float injection_phase_gr_mean;


  float position_cy;
  float injection_phase_gr_b[ECU_BANK_MAX];
  float injection_phase_gr_requested;
  float injection_phase_gr_accept_vs_requested;
  float injection_phase_gr_scale;
  float injection_phase_gr_adder;
  float injection_phase_gr_add_rpm;
  float injection_phase_cy;
  float injection_phase_cy_add;

  float injection_time_cy;

  float signal_prepare_advance_cy;
  float us_per_degree;
  float us_per_degree_inv;
  float degrees_before_prepare;
  float degrees_before_inject_cur;
  float degrees_before_inject_prev;

  float crankshaft_rpm;
  float crankshaft_period;
  float phase_slew_rate;

  float dutycycle_cy;
  float dutycycle_gr_max;
  float dutycycle_gr_mean;
  uint32_t dutycycle_gr_count;
  float dutycycle_period;
  float dutycycle_period_cy;
  float dutycycle_period_inv;
  float dutycycle_period_inv_cy;

  time_us_t time_to_activate;
  time_us_t time_to_inject;
  int32_t delta_us;

  float performance_mult_gr;
  float performance_initial_us_gr;
  float injection_mass_us_gr;
  float injection_mass_gr;
  float injection_time_gr_cy[ECU_CYLINDER_MAX];
  float performance_gr_b[ECU_BANK_MAX];

  float injector_input_pressure_gr;
  float injector_output_pressure_gr;
  float injector_pressure_diff_gr;
  float injector_input_pressure_gr_mean;
  float injector_output_pressure_gr_mean;
  float injector_pressure_diff_gr_mean;
  float phase_distance;

  uint32_t process_update_trigger_counter_gr;
  uint8_t process_update_trigger_counter_gr_1of2;
  bool process_update_trigger = false;
  bool slew_adder_valid;

  do {
    runtime_ignition = ctx->runtime_ignition;

    BREAK_IF(ctx->configured == false);
    BREAK_IF(ctx->config.enabled == false);
    BREAK_IF(runtime_ignition == NULL);

    now = time_now_us();
    last = ctx->signal_handle_last;
    time_delta = time_diff(now, last);
    ctx->signal_handle_last = now;
    BREAK_IF(last == 0);

    calibration_config = ctx->init.calibration_config;
    config = &ctx->config;
    runtime = &ctx->runtime;
    crankshaft = &timing_base_data->crankshaft;

    banks_count = calibration_config->cylinders.banks_count;
    cylinders_count = calibration_config->cylinders.cylinders_count;

    banks_count_r = 1.0f / banks_count;

    (void)input_get_value(ctx->power_voltage_pin, &input_analog_value, NULL);
    power_voltage = (float)input_analog_value * INPUTS_ANALOG_MULTIPLIER_R;
    runtime->power_voltage = power_voltage;
    runtime->inhibited = timing_base_data->inhibited;

    crankshaft_mode = crankshaft->mode;
    crankshaft_rpm = crankshaft->sensor_data.rpm;
    crankshaft_period = crankshaft->sensor_data.period;
    signal_prepare_advance = config->signal_prepare_advance;

    dutycycle_period = crankshaft->sensor_data.period;
    dutycycle_period_inv = 1.0f / dutycycle_period;

    switch(config->uspd_source) {
      default:
      case INJECTION_CONFIG_USPD_SOURCE_PER_SENSOR_PULSE:
        us_per_degree = crankshaft->sensor_data.us_per_degree_pulsed;
        break;
      case INJECTION_CONFIG_USPD_SOURCE_PER_REVOLUTION:
        us_per_degree = crankshaft->sensor_data.us_per_degree_revolution;
        break;
    }
    us_per_degree_inv = 1.0f / us_per_degree;

    input_valid = banks_count > 0 ? true : false;
    for(ecu_bank_t b = 0; b < banks_count; b++) {
      input_allowed_b[b] = runtime->input_banked[b].allowed.value;
      input_valid_b[b] = runtime->input_banked[b].allowed.valid;
      if(input_allowed_b[b]) {
        input_injection_phase_b[b] = runtime->input_banked[b].injection_phase.value;
        input_injection_mass_b[b] = runtime->input_banked[b].injection_mass.value;
        input_valid_b[b] &= runtime->input_banked[b].injection_phase.valid;
        input_valid_b[b] &= runtime->input_banked[b].injection_mass.valid;
      } else {
        input_injection_phase_b[b] = 360.0f;
        input_injection_mass_b[b] = 0.0f;
      }
      input_valid &= input_valid_b[b];
    }
    runtime->signal_prepare_advance = signal_prepare_advance;

    for(injection_config_group_t gr = 0; gr < INJECTION_CONFIG_GROUP_MAX; gr++) {
      group_config = &config->groups[gr];
      runtime_gr = &runtime->groups[gr];
      if(group_config->enabled) {
        if(input_valid) {
          process_update_trigger_counter_gr = runtime->process_update_trigger_counter;
          process_update_trigger_counter_gr_1of2 = process_update_trigger_counter_gr & 1;

          if(group_config->process_update_trigger == INJECTION_CONFIG_GROUP_PROCESS_UPDATE_TRIGGER_ALWAYS) {
            process_update_trigger = true;
          } else if(group_config->process_update_trigger == INJECTION_CONFIG_GROUP_PROCESS_UPDATE_TRIGGER_1OF2_1ST) {
            process_update_trigger = process_update_trigger_counter_gr_1of2 == 0;
          } else if(group_config->process_update_trigger == INJECTION_CONFIG_GROUP_PROCESS_UPDATE_TRIGGER_1OF2_2ND) {
            process_update_trigger = process_update_trigger_counter_gr_1of2 == 1;
          }

          if(process_update_trigger == true)
          {
            if(group_config->rpm_to_phase_add.items > 0) {
              injection_phase_gr_add_rpm = math_interpolate_1d_direct(crankshaft_rpm, group_config->rpm_to_phase_add.input,
                  group_config->rpm_to_phase_add.output, group_config->rpm_to_phase_add.items);
            } else {
              injection_phase_gr_add_rpm = 0;
            }

            // TODO: IMPLEMENT THAT FEATURE
            if(group_config->enrichment_late_phase_mode > INJECTION_CONFIG_GROUP_LATE_PHASE_MODE_DISABLED) {
              enrichment_late_phase_gr = math_interpolate_1d_direct(crankshaft_rpm, group_config->enrichment_late_phase.input,
                  group_config->enrichment_late_phase.output, group_config->enrichment_late_phase.items);
            } else {
              enrichment_late_phase_gr = 0;
            }

            runtime_gr->enrichment_late_phase = enrichment_late_phase_gr;

            //TODO: implement late phase

            phase_slew_rate = group_config->phase_slew_rate;
            phase_slew_rate_mode = group_config->phase_slew_rate_mode;
            if(phase_slew_rate_mode == INJECTION_CONFIG_GROUP_PHASE_SLEW_RATE_MODE_BY_SECOND) {
              injection_phase_gr_scale = time_delta * TIME_S_IN_US;
            } else if(phase_slew_rate_mode == INJECTION_CONFIG_GROUP_PHASE_SLEW_RATE_MODE_BY_REVOLUTION) {
              injection_phase_gr_scale = time_delta / crankshaft_period;
            } else {
              injection_phase_gr_scale = 0.0f;
            }

            for(ecu_bank_t b = 0; b < banks_count; b++) {
              injection_phase_gr_requested = input_injection_phase_b[b] + group_config->phase_add + injection_phase_gr_add_rpm;
              runtime_gr->phase_requested_banked[b] = injection_phase_gr_requested;

              slew_adder_valid = false;
              if(runtime_gr->initialized && crankshaft_mode >= TIMING_CRANKSHAFT_MODE_VALID && injection_phase_gr_scale > 0.0f && phase_slew_rate > 0.0f) {
                slew_adder_valid = true;
                injection_phase_gr_b[b] = runtime_gr->phase_banked[b];
                injection_phase_gr_accept_vs_requested = injection_phase_gr_requested - injection_phase_gr_b[b];
                if(injection_phase_gr_accept_vs_requested > 0.0f) {
                  injection_phase_gr_adder = phase_slew_rate;
                } else if(injection_phase_gr_accept_vs_requested < 0.0f) {
                  injection_phase_gr_adder = -phase_slew_rate;
                } else {
                  injection_phase_gr_adder = 0.0f;
                }

                injection_phase_gr_adder *= injection_phase_gr_scale;

                if(slew_adder_valid) {
                  if(injection_phase_gr_adder == injection_phase_gr_adder) {
                    if((injection_phase_gr_accept_vs_requested > 0.0f && injection_phase_gr_adder > injection_phase_gr_accept_vs_requested) ||
                        (injection_phase_gr_accept_vs_requested < 0.0f && injection_phase_gr_adder < injection_phase_gr_accept_vs_requested)) {
                      injection_phase_gr_adder = injection_phase_gr_accept_vs_requested;
                    }
                  } else {
                    slew_adder_valid = false;
                  }
                }
              }

              if(slew_adder_valid) {
                injection_phase_gr_b[b] += injection_phase_gr_adder;
              } else {
                injection_phase_gr_b[b] = injection_phase_gr_requested;
              }
            }


            injection_time_gr_mean = 0.0f;
            injection_phase_gr_mean = 0.0f;
            injector_input_pressure_gr_mean = 0.0f;
            injector_output_pressure_gr_mean = 0.0f;
            injector_pressure_diff_gr_mean = 0.0f;
            for(ecu_bank_t b = 0; b < banks_count; b++) {
              runtime_gr->performance_calc_strategy_banked[b] = injection_performance_calc_pressure(group_config,
                  &runtime->input_banked[b], &injector_input_pressure_gr, &injector_output_pressure_gr, &injector_pressure_diff_gr);
              performance_mult_gr = injection_performance_calc_multiplier(group_config,
                  &runtime->input_banked[b], injector_pressure_diff_gr);

              injector_input_pressure_gr_mean += injector_input_pressure_gr;
              injector_output_pressure_gr_mean += injector_output_pressure_gr;
              injector_pressure_diff_gr_mean += injector_pressure_diff_gr;

              runtime_gr->injector_input_pressure[b] = injector_input_pressure_gr;
              runtime_gr->injector_output_pressure[b] = injector_output_pressure_gr;
              runtime_gr->injector_pressure_diff[b] = injector_pressure_diff_gr;

              performance_initial_us_gr = group_config->performance_static;
              performance_initial_us_gr *= 1.6666667e-5f;
              performance_initial_us_gr *= performance_mult_gr;

              injection_mass_us_gr = performance_initial_us_gr;
              if(group_config->performance_static_units == INJECTION_CONFIG_GROUP_PERF_UNITS_CC) {
                injection_mass_us_gr *= group_config->performance_fuel_mass_per_cc * 0.001f;
              }

              performance_gr_b[b] = injection_mass_us_gr;
              injection_phase_gr_mean += injection_phase_gr_b[b];
              runtime_gr->phase_banked[b] = injection_phase_gr_b[b];
            }

            for(ecu_cylinder_t cy = 0; cy < cylinders_count; cy++) {
              bank_cy = calibration_config->cylinders.setup.cylinders[cy].bank;
              injection_mass_us_gr = performance_gr_b[bank_cy];
              injection_mass_gr = input_injection_mass_b[bank_cy] * runtime->fuel_factor[cy];

              if(injection_mass_gr > 0.0f && injection_mass_gr >= group_config->inject_mass_low_threshold &&
                  isfinite(injection_mass_us_gr) && injection_mass_us_gr > 0.0f) {
                injection_mass_gr -= group_config->inject_mass_reduction;
                injection_time_gr_cy[cy] = injection_mass_gr / injection_mass_us_gr;
              } else {
                injection_time_gr_cy[cy] = 0.0f;
              }

              if(!isfinite(injection_time_gr_cy[cy]) || injection_time_gr_cy[cy] < 0.0f) {
                injection_time_gr_cy[cy] = 0.0f;
              }
              injection_time_gr_mean += injection_time_gr_cy[cy];
            }
            if(cylinders_count) {
              injection_time_gr_mean /= cylinders_count;
            }
            injection_phase_gr_mean *= banks_count_r;
            injector_input_pressure_gr_mean *= banks_count_r;
            injector_output_pressure_gr_mean *= banks_count_r;
            injector_pressure_diff_gr_mean *= banks_count_r;

            performance_dynamic_table = &group_config->voltage_pressure_to_performance_dynamic;
            if(group_config->performance_dynamic_mode == INJECTION_CONFIG_GROUP_PERF_DYNAMIC_MODE_2D) {
              performance_dynamic_input_x = math_interpolate_input(power_voltage, performance_dynamic_table->input_x,
                  performance_dynamic_table->items_x);
              for(ecu_bank_t b = 0; b < banks_count; b++) {
                performance_dynamic_input_y = math_interpolate_input(runtime_gr->injector_pressure_diff[b],
                    performance_dynamic_table->input_y, performance_dynamic_table->items_y);
                performance_dynamic_input_y.mult = CLAMPF(performance_dynamic_input_y.mult, 0.0f, 1.0f);
                lag_time_gr_b[b] = math_interpolate_2d(&performance_dynamic_input_x, &performance_dynamic_input_y,
                    INJECTION_RELATION_ITEMS_MAX, performance_dynamic_table->output);
              }
            } else {
              lag_time_gr = math_interpolate_1d_direct(power_voltage, group_config->voltage_to_performance_dynamic.input,
                  group_config->voltage_to_performance_dynamic.output, group_config->voltage_to_performance_dynamic.items);
              for(ecu_bank_t b = 0; b < banks_count; b++) {
                lag_time_gr_b[b] = lag_time_gr;
              }
            }

            lag_time_gr_mean = lag_time_gr_b[ECU_BANK_1];
            for(ecu_bank_t b = ECU_BANK_2; b < banks_count; b++) {
              lag_time_gr_mean += lag_time_gr_b[b];
            }
            lag_time_gr_mean *= banks_count_r;

            runtime_gr->lag_time = lag_time_gr_mean;
            runtime_gr->time_inject_mean = injection_time_gr_mean;
            runtime_gr->phase_mean = injection_phase_gr_mean;
            runtime_gr->injector_input_pressure_mean = injector_input_pressure_gr_mean;
            runtime_gr->injector_output_pressure_mean = injector_output_pressure_gr_mean;
            runtime_gr->injector_pressure_diff_mean = injector_pressure_diff_gr_mean;

            runtime_gr->initialized = true;

            needtoclear = false;
            sequentialed_mode_req = TIMING_RUNTIME_CYLINDER_SEQUENTIALED_NONE;

            group_mode = group_config->mode;
            if(crankshaft_mode >= TIMING_CRANKSHAFT_MODE_VALID) {
              if(crankshaft_mode >= TIMING_CRANKSHAFT_MODE_VALID &&
                  group_mode == INJECTION_CONFIG_GROUP_MODE_SEMISEQUENTIAL_ONLY) {
                sequentialed_mode_req = TIMING_RUNTIME_CYLINDER_SEMISEQUENTIAL_DISTRIBUTOR;
              } else if(crankshaft_mode == TIMING_CRANKSHAFT_MODE_VALID_PHASED &&
                  group_mode == INJECTION_CONFIG_GROUP_MODE_SEQUENTIAL_ONLY) {
                sequentialed_mode_req = TIMING_RUNTIME_CYLINDER_SEQUENTIAL;
              } else if(group_mode == INJECTION_CONFIG_GROUP_MODE_SEQUENTIAL_AND_SEMISEQUENTIAL) {
                if(crankshaft_mode == TIMING_CRANKSHAFT_MODE_VALID_PHASED) {
                  sequentialed_mode_req = TIMING_RUNTIME_CYLINDER_SEQUENTIAL;
                } else {
                  sequentialed_mode_req = TIMING_RUNTIME_CYLINDER_SEMISEQUENTIAL_DISTRIBUTOR;
                }
              } else {
                needtoclear = true;
              }
            } else {
              needtoclear = true;
            }

            dutycycle_gr_max = 0;
            dutycycle_gr_mean = 0;
            dutycycle_gr_count = 0;

            if(!needtoclear) {
              for(ecu_cylinder_t cy = 0; cy < cylinders_count; cy++) {
                needtoclear_cy = false;
                cy_config = &group_config->cylinders[cy];
                runtime_cy = &runtime_gr->cylinders[cy];

                sequentialed_mode_cy = runtime_cy->sequentialed_mode;
                if(sequentialed_mode_cy != sequentialed_mode_req) {
                  if(sequentialed_mode_cy == TIMING_RUNTIME_CYLINDER_SEQUENTIALED_NONE) {
                    sequentialed_mode_cy = sequentialed_mode_req;
                    needtoclear_cy = true;
                  } else if(sequentialed_mode_req == TIMING_RUNTIME_CYLINDER_SEMISEQUENTIAL_DISTRIBUTOR &&
                      sequentialed_mode_cy == TIMING_RUNTIME_CYLINDER_SEQUENTIAL) {
                    // TODO: maybe implement handover here?
                    sequentialed_mode_cy = sequentialed_mode_req;
                    needtoclear_cy = true;
                  }
                }

                if(!needtoclear_cy) {
                  if(!cy_config->disabled) {

                    injection_phase_cy_add = cy_config->phase_add;

                    cy_opposite = calibration_config->cylinders.setup.cylinders[cy].cy_opposed;
                    if(cy_opposite < ECU_CYLINDER_MAX && cy != cy_opposite &&
                        sequentialed_mode_cy == TIMING_RUNTIME_CYLINDER_SEMISEQUENTIAL_DISTRIBUTOR) {
                      if(cy_opposite > cy && !group_config->cylinders[cy_opposite].disabled) {
                        injection_phase_cy_add = MIN(injection_phase_cy_add, group_config->cylinders[cy_opposite].phase_add);
                      } else if(group_config->cylinders[cy_opposite].output_pin == group_config->cylinders[cy].output_pin) {
                        if(runtime_cy->initialized) {
                          memset(runtime_cy, 0, sizeof(*runtime_cy));
                        }
                        if(cy_opposite < cy && !group_config->cylinders[cy_opposite].disabled) {
                          runtime_cy->final_phase = runtime_gr->cylinders[cy_opposite].final_phase;
                          runtime_cy->final_time_pulse = runtime_gr->cylinders[cy_opposite].final_time_pulse;
                          runtime_cy->time_inject = runtime_gr->cylinders[cy_opposite].time_inject;
                          runtime_cy->dutycycle = runtime_gr->cylinders[cy_opposite].dutycycle;
                        } else {
                          runtime_cy->final_phase = 0.0f;
                          runtime_cy->final_time_pulse = 0;
                          runtime_cy->time_inject = 0.0f;
                          runtime_cy->dutycycle = 0.0f;
                        }
                        runtime_ignition->cylinders[cy].ignition_inhibition =
                            runtime_ignition->cylinders[cy_opposite].ignition_inhibition;
                        continue;
                      }
                    }

                    bank_cy = calibration_config->cylinders.setup.cylinders[cy].bank;
                    injection_phase_cy = injection_phase_gr_b[bank_cy] + injection_phase_cy_add;
                    crankshaft_data_cy = &timing_base_data->sequentialed[sequentialed_mode_cy].cylinders[cy].crankshaft_data;
                    position_cy = crankshaft_data_cy->sensor_data.current_position;
                    output_valid = false;

                    if(runtime_ignition != NULL) {
                      ignition_acceptance_cy = &runtime_ignition->cylinders[cy].ignition_acceptance;
                      ignition_inhibition_cy = &runtime_ignition->cylinders[cy].ignition_inhibition;
                    } else {
                      ignition_acceptance_cy = NULL;
                      ignition_inhibition_cy = NULL;
                    }

                    lag_time_cy = lag_time_gr_b[bank_cy];
                    lag_time_cy *= cy_config->performance_dynamic_mul;
                    lag_time_cy += cy_config->performance_dynamic_add;

                    injection_time_cy = injection_time_gr_cy[cy];
                    injection_time_cy *= cy_config->performance_static_mul;

                    dutycycle_period_inv_cy = dutycycle_period_inv;
                    if(injection_time_cy > 0.0f) {
                      if(sequentialed_mode_cy == TIMING_RUNTIME_CYLINDER_SEQUENTIAL) {
                        injection_time_cy *= group_config->performance_static_seq_mul;
                        injection_time_cy += group_config->performance_static_seq_add;
                        injection_time_cy += cy_config->performance_static_add;
                        dutycycle_period_inv_cy *= 0.5f;

                      } else {
                        injection_time_cy *= group_config->performance_static_semiseq_mul;
                        injection_time_cy += group_config->performance_static_semiseq_add;
                        injection_time_cy += cy_config->performance_static_add;
                        injection_time_cy *= 0.5f;
                      }
                    }

                    if(injection_time_cy > 0.0f) {
                      pulse_time_cy = lag_time_cy + injection_time_cy;
                      dutycycle_cy = pulse_time_cy * dutycycle_period_inv_cy;
                    } else {
                      pulse_time_cy = 0.0f;
                      dutycycle_cy = 0.0f;
                    }

                    if(dutycycle_cy > dutycycle_gr_max) {
                      dutycycle_gr_max = dutycycle_cy;
                    }
                    dutycycle_gr_mean += dutycycle_cy;
                    dutycycle_gr_count++;

                    if(sequentialed_mode_cy == TIMING_RUNTIME_CYLINDER_SEQUENTIAL) {
                      degrees_per_cycle = 720.0f;
                    } else {
                      degrees_per_cycle = 360.0f;
                    }
                    runtime_cy->degrees_per_cycle = degrees_per_cycle;
                    signal_prepare_advance_cy = signal_prepare_advance;

                    if(group_config->phase_mode == INJECTION_CONFIG_GROUP_PHASE_MODE_ENDING) {
                      signal_prepare_advance_cy += pulse_time_cy * us_per_degree_inv;
                    }

                    while(injection_phase_cy > degrees_per_cycle * 0.5f) {
                      injection_phase_cy -= degrees_per_cycle;
                    }

                    if(position_cy < injection_phase_cy) {
                      degrees_before_inject_cur = -position_cy + injection_phase_cy;
                    } else {
                      degrees_before_inject_cur = degrees_per_cycle - position_cy + injection_phase_cy;
                    }
                    degrees_before_inject_prev = runtime_cy->degrees_before_inject;

                    if(runtime_cy->initialized && runtime_cy->inhibited) {
                      memset(runtime_cy, 0, sizeof(*runtime_cy));
                    }

                    if(runtime_cy->initialized == true) {
                      if(degrees_before_inject_cur - degrees_before_inject_prev > 0.0f &&
                          degrees_before_inject_cur - degrees_before_inject_prev < 180.0f) {
                        degrees_before_inject_cur = degrees_before_inject_prev;
                      }

                      if(!runtime_cy->scheduled && !runtime_cy->injected) {
                        degrees_before_prepare = degrees_before_inject_cur - signal_prepare_advance_cy;
                        if(degrees_before_prepare < 0.0f) {
                          runtime_cy->final_phase = injection_phase_cy;
                          runtime_cy->time_lag = lag_time_cy;
                          runtime_cy->time_inject = injection_time_cy;

                          if(dutycycle_cy > group_config->dutycycle_warning) {
                            // TODO: warning!
                          }
                          if(dutycycle_cy > group_config->dutycycle_limit) {
                            runtime_cy->dutycycle_limit_flag = true;
                            // TODO: Limit warning!
                            if(group_config->dutycycle_limit_mode == INJECTION_CONFIG_GROUP_DUTYCYCLE_LIMIT_MODE_CUTOFF) {
                              pulse_time_cy = 0;
                            } else if(group_config->dutycycle_limit_mode == INJECTION_CONFIG_GROUP_DUTYCYCLE_LIMIT_MODE_CLAMP) {
                              dutycycle_period_cy = dutycycle_period;
                              if(sequentialed_mode_cy == TIMING_RUNTIME_CYLINDER_SEQUENTIAL) {
                                dutycycle_period_cy *= 2.0f;
                              }
                              pulse_time_cy = dutycycle_period_cy * group_config->dutycycle_limit;
                            }
                          } else {
                            runtime_cy->dutycycle_limit_flag = false;
                          }

                          runtime_cy->dutycycle = dutycycle_cy;

                          if(pulse_time_cy > 0.0f) {
                            delta_us = LROUNDF((signal_prepare_advance + degrees_before_prepare) * us_per_degree);
                            if(delta_us >= 0) {
                              time_to_activate = time_add(crankshaft_data_cy->sensor_data.current.timestamp, delta_us);
                            } else {
                              time_to_activate = time_sub(crankshaft_data_cy->sensor_data.current.timestamp, -delta_us);
                            }
                            time_to_inject = time_add(time_to_activate, LROUNDF(pulse_time_cy));
                            runtime_cy->final_time_pulse = time_diff(time_to_inject, time_to_activate);

                            runtime_cy->time_start = time_now_tick();
                            err = timing_pulse_schedule(cy_config->output_pin,
                                time_to_activate, time_to_inject,
                                TIMING_LATE_POLICY_KEEP_WIDTH);
                            runtime_cy->time_end = time_now_tick();
                            runtime_cy->time_diff = time_diff(runtime_cy->time_end, runtime_cy->time_start) * TIME_US_IN_TICK;
                            BREAK_IF_ACTION(err != E_OK, BREAKPOINT(0));
                          } else {
                            runtime_cy->final_time_pulse = 0;
                          }

                          runtime_cy->scheduled = true;

                          if(runtime_ignition != NULL && ignition_acceptance_cy != NULL) {
                            *ignition_acceptance_cy = runtime_ignition->input_banked[bank_cy].ignition_advance;
                          }

                          if(runtime->inhibited) {
                            if(runtime_ignition != NULL && ignition_inhibition_cy != NULL) {
                              ignition_inhibition_cy->valid = true;
                              ignition_inhibition_cy->value = ECU_RUNTIME_PARAMETER_TRUE;
                            }
                            runtime_cy->inhibited = true;
                          }
                        }
                      } else {
                        if(degrees_before_inject_prev - degrees_before_inject_cur < -90.0f) {
                          if(runtime_cy->scheduled) {
                            runtime_cy->injected = true;
                            runtime_cy->scheduled = false;

                            if(sequentialed_mode_cy == TIMING_RUNTIME_CYLINDER_SEMISEQUENTIAL_DISTRIBUTOR &&
                                sequentialed_mode_req == TIMING_RUNTIME_CYLINDER_SEQUENTIAL) {
                              timing_position_clamp(injection_phase_gr_b[bank_cy] +
                                  injection_phase_cy_add -
                                  crankshaft->sensor_data.current.position -
                                  calibration_config->cylinders.setup.cylinders[cy].pos_offset,
                                  true, &phase_distance);

                              if(fabsf(phase_distance) < 90.0f) {
                                sequentialed_mode_cy = sequentialed_mode_req;
                                needtoclear_cy = true;
                              }
                            }
                          }
                        } else {
                          runtime_cy->injected = false;
                        }
                      }
                    } else {
                      runtime_cy->final_phase = 0.0f;
                      runtime_cy->final_time_pulse = 0;
                      runtime_cy->time_inject = 0.0f;
                      runtime_cy->dutycycle = 0.0f;
                      if(runtime->inhibited == true) {
                        runtime_cy->initialized = false;
                        runtime_cy->scheduled = false;
                        runtime_cy->injected = false;
                        runtime_cy->inhibited = false;
                      } else {
                        runtime_cy->inhibited = false;
                        runtime_cy->initialized = true;
                        runtime_cy->scheduled = false;
                        runtime_cy->injected = true;
                      }
                    }

                    runtime_cy->degrees_before_inject = degrees_before_inject_cur;

                    if(output_valid) {
                      err = ecu_config_gpio_output_write(cy_config->output_pin, output_value);
                      BREAK_IF_ACTION(err != E_OK, BREAKPOINT(0));
                    }
                  } else {
                    if(runtime_cy->initialized) {
                      memset(runtime_cy, 0, sizeof(*runtime_cy));
                    } else {
                      runtime_cy->final_phase = 0.0f;
                      runtime_cy->final_time_pulse = 0;
                      runtime_cy->time_inject = 0.0f;
                      runtime_cy->dutycycle = 0.0f;
                    }
                  }
                }

                if(needtoclear_cy) {
                  if(runtime_cy->initialized) {
                    memset(runtime_cy, 0, sizeof(*runtime_cy));
                  }
                }
                runtime_cy->sequentialed_mode = sequentialed_mode_cy;
              }
            } else {
              for(ecu_cylinder_t cy = 0; cy < cylinders_count; cy++) {
                runtime_cy = &runtime_gr->cylinders[cy];
                memset(runtime_cy, 0, sizeof(*runtime_cy));
                runtime_cy->sequentialed_mode = sequentialed_mode_req;
              }
            }

            if(dutycycle_gr_count > 0) {
              dutycycle_gr_mean /= dutycycle_gr_count;
            }
            runtime_gr->dutycycle_mean = dutycycle_gr_mean;
            runtime_gr->dutycycle_max = dutycycle_gr_max;

            runtime->process_update_trigger_counter = process_update_trigger_counter_gr + 1;
          }
        } else {
          if(runtime_gr->initialized) {
            memset(runtime_gr, 0, sizeof(*runtime_gr));
          }
          for(ecu_cylinder_t cy = 0; cy < cylinders_count; cy++) {
            if(group_config->cylinders[cy].disabled == false) {
              err = timing_pulse_clean(group_config->cylinders[cy].output_pin);
              if(err != E_OK) {
                // TODO: error handling
              }
            }
          }
        }
      } else {
        if(runtime_gr->initialized) {
          memset(runtime_gr, 0, sizeof(*runtime_gr));
        }
      }
    }
  } while(0);
}

