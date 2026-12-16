/*
 * calcdata_outputs_injection.c
 *
 *  Created on: Jun 22, 2025
 *      Author: VHEMaster
 */

#include "calcdata_outputs_injection.h"
#include "config_global.h"
#include "config_pressure.h"

#include "calcdata_proc.h"
#include "calcdata_virtual.h"

void calcdata_outputs_injection(ecu_core_ctx_t *ctx)
{
  error_t err;
  const uint32_t banks_count = ctx->runtime.global.banks_count;
  time_float_s_t runned_time_overall = ctx->runtime.global.misc.runned_time_overall;
  time_float_s_t running_time_current = ctx->runtime.global.misc.running_time_current;
  bool runup_flag = ctx->runtime.global.misc.runup_flag;
  bool idle_flag = ctx->runtime.global.misc.idle_flag;

  float startup_large_revs = ctx->calibration->calcdata.setup.startup_large_revs;
  float startup_large_to_small_trans_revs = ctx->calibration->calcdata.setup.startup_large_to_small_trans_revs;
  float startup_transition_reset = ctx->calibration->calcdata.setup.startup_transition_reset;
  float startup_revs_counter = ctx->runtime.global.misc.injection_startup_revs_counter;
  uint32_t ckp_revs_count;
  bool turning_flag;

  timing_base_data_t timing_data;;
  const ecu_core_runtime_banked_source_bank_ctx_t *runtime_banked;

  const ecu_core_runtime_value_ctx_t *input_inj_phase_run;
  const ecu_core_runtime_value_ctx_t *input_inj_phase_start;
  const ecu_core_runtime_value_ctx_t *runup_inj_duration;

  const ecu_core_runtime_value_ctx_t *runup_inj_cold_corr;
  const ecu_core_runtime_value_ctx_t *runup_inj_cold_time;

  const ecu_core_runtime_value_ctx_t *runup_pos_inj_influence;
  const ecu_core_runtime_value_ctx_t *runup_inj_small_charge;
  const ecu_core_runtime_value_ctx_t *runup_inj_large_charge;
  const ecu_core_runtime_value_ctx_t *runup_inj_warmup_idle_corr;

  const ecu_core_runtime_value_ctx_t *input_inj_afr;
  const ecu_core_runtime_value_ctx_t *input_cycle_charge;
  ecu_core_runtime_value_ctx_t output;
  const ecu_core_runtime_global_instance_parameters_ctx_t *map_throttle;
  const ecu_core_runtime_value_ctx_t *map_throttle_trusted;
  const ecu_core_runtime_value_ctx_t *map_throttle_pressure;

  ecu_core_runtime_global_instance_parameters_ctx_t *output_ptr;

  float output_inj_phase;
  float output_inj_mass_run;
  float output_inj_mass_start;
  float output_inj_mass_start_final;
  float output_inj_mass;

  float value_afr, value_cycle_charge;
  float time_blending;
  float cold_inj_coff;
  uint32_t revs_delta;
  ecu_timing_injection_write_params_t param_index;
  ecu_timing_injection_write_params_t param_index_base;

  // TODO: assign proper instance
  err = ecu_timings_base_get_data(ECU_TIMING_BASE_1, &timing_data);
  if(err != E_OK) {
    BREAKPOINT(0);
    return;
  }

  turning_flag = timing_data.crankshaft.sensor_data.validity >= CKP_DATA_VALID;
  ckp_revs_count = timing_data.crankshaft.sensor_data.revs_count;
  output_ptr = &ctx->runtime.global.parameters_virtual[ECU_CORE_RUNTIME_PARAMS_VIRT_SOURCE_INTERNAL].timings[ECU_TIMING_TYPE_INJECTION][ECU_TIMING_INJECTION_1];

  if(!turning_flag) {
    revs_delta = 0;
    startup_revs_counter = 0;
    ctx->runtime.global.misc.injection_revs_counter = ckp_revs_count;
  } else {
    revs_delta = ckp_revs_count - ctx->runtime.global.misc.injection_revs_counter;
    ctx->runtime.global.misc.injection_revs_counter = ckp_revs_count;
    if(!runup_flag) {
      startup_revs_counter = 0;
    } else {
      startup_revs_counter += revs_delta;
    }
  }

  for(ecu_bank_t bank = 0; bank < banks_count; bank++) {
    runtime_banked = &ctx->runtime.banked.source.banks[bank];

    input_cycle_charge = &runtime_banked->inputs[CALCDATA_RELATION_INPUT_SOURCE_CALC_CYCLE_CHARGE].value;
    (void)core_calcdata_proc_get_output_ptr(ctx, bank, CALCDATA_OUTPUT_AIR_TO_FUEL_RATIO, &input_inj_afr);

    (void)core_calcdata_proc_get_output_ptr(ctx, bank, CALCDATA_OUTPUT_INJECTION_PHASE, &input_inj_phase_run);
    (void)core_calcdata_proc_get_output_ptr(ctx, bank, CALCDATA_OUTPUT_STARTUP_INJECTION_PHASE, &input_inj_phase_start);
    (void)core_calcdata_proc_get_output_ptr(ctx, bank, CALCDATA_OUTPUT_STARTUP_RUNUP_INJ_DURATION, &runup_inj_duration);

    (void)core_calcdata_proc_get_output_ptr(ctx, bank, CALCDATA_OUTPUT_STARTUP_POS_INJ_INFLUENCE, &runup_pos_inj_influence);
    (void)core_calcdata_proc_get_output_ptr(ctx, bank, CALCDATA_OUTPUT_STARTUP_SMALL_INJ_CHARGE, &runup_inj_small_charge);
    (void)core_calcdata_proc_get_output_ptr(ctx, bank, CALCDATA_OUTPUT_STARTUP_LARGE_INJ_CHARGE, &runup_inj_large_charge);

    (void)core_calcdata_proc_get_output_ptr(ctx, bank, CALCDATA_OUTPUT_STARTUP_COLD_INJ_CORR, &runup_inj_cold_corr);
    (void)core_calcdata_proc_get_output_ptr(ctx, bank, CALCDATA_OUTPUT_STARTUP_COLD_INJ_TIME, &runup_inj_cold_time);

    (void)core_calcdata_proc_get_output_ptr(ctx, bank, CALCDATA_OUTPUT_WARMUP_IDLE_INJ_CORR, &runup_inj_warmup_idle_corr);

    if(startup_revs_counter < startup_large_revs) {
      output_inj_mass_start = runup_inj_large_charge->value;
    } else if(startup_revs_counter >= startup_transition_reset) {
      output_inj_mass_start = runup_inj_large_charge->value;
      startup_revs_counter = 0;
    } else if(startup_revs_counter >= startup_large_revs + startup_large_to_small_trans_revs) {
      output_inj_mass_start = runup_inj_small_charge->value;
    } else {
      time_blending = (startup_revs_counter - startup_large_revs) / startup_large_to_small_trans_revs;
      time_blending = CLAMPF(time_blending, 0.0f, 1.0f);
      output_inj_mass_start = BLEND(runup_inj_large_charge->value, runup_inj_small_charge->value, time_blending);
    }

    if(runup_pos_inj_influence->valid) {
      output_inj_mass_start_final = output_inj_mass_start * runup_pos_inj_influence->value;
    } else {
      output_inj_mass_start_final = output_inj_mass_start;
    }


    if(runup_flag) {
      if(input_cycle_charge->valid /* && input_inj_phase->valid */ && input_inj_afr->valid) {
        value_cycle_charge = input_cycle_charge->value;
        value_afr = input_inj_afr->value;
        output_inj_mass_run = value_cycle_charge / value_afr;
      } else {
        output_inj_mass_run = 0.0f;
      }

      time_blending = runned_time_overall / runup_inj_cold_time->value;
      if(time_blending == time_blending && time_blending < 1.0f) {
        cold_inj_coff = runup_inj_cold_corr->value * (1.0f - time_blending);
        output_inj_mass_run *= cold_inj_coff + 1.0f;
      }
      if(idle_flag) {
        output_inj_mass_run *= runup_inj_warmup_idle_corr->value + 1.0f;
      }

      time_blending = running_time_current / runup_inj_duration->value;
      if(output_inj_mass_run < runup_inj_small_charge->value && time_blending == time_blending && time_blending < 1.0f) {
        output_inj_phase = BLEND(input_inj_phase_start->value, input_inj_phase_run->value, time_blending);
        output_inj_mass = BLEND(runup_inj_small_charge->value, output_inj_mass_run, time_blending);
      } else {
        output_inj_phase = input_inj_phase_run->value;
        output_inj_mass = output_inj_mass_run;
      }
    } else {
      output_inj_phase = input_inj_phase_start->value;
      output_inj_mass = output_inj_mass_start_final;
    }

    param_index_base = ECU_TIMING_INJECTION_WRITE_PARAM_B1_START + ((ECU_TIMING_INJECTION_WRITE_PARAM_B1_END - ECU_TIMING_INJECTION_WRITE_PARAM_B1_START + 1) * bank);

    param_index = param_index_base + ECU_TIMING_INJECTION_WRITE_PARAM_B1_ALLOWED - ECU_TIMING_INJECTION_WRITE_PARAM_B1_START;
    output_ptr->params[ECU_COMMON_WRITE][param_index].value = ECU_RUNTIME_PARAMETER_TRUE;
    output_ptr->params[ECU_COMMON_WRITE][param_index].valid = true;

    param_index = param_index_base + ECU_TIMING_INJECTION_WRITE_PARAM_B1_INJECTION_MASS - ECU_TIMING_INJECTION_WRITE_PARAM_B1_START;

    output.value = output_inj_mass;
    output.valid = true;

    output_ptr->params[ECU_COMMON_WRITE][param_index] = *calcdata_virtual_publish(ctx,
        ECU_CALCDATA_TYPE_BANK, bank, ECU_CALCDATA_BANK_READ_PARAM_INJECTION_MASS, &output);

    param_index = param_index_base + ECU_TIMING_INJECTION_WRITE_PARAM_B1_INJECTION_PHASE - ECU_TIMING_INJECTION_WRITE_PARAM_B1_START;
    output_ptr->params[ECU_COMMON_WRITE][param_index].value = output_inj_phase;
    output_ptr->params[ECU_COMMON_WRITE][param_index].valid = true;

    param_index = param_index_base + ECU_TIMING_INJECTION_WRITE_PARAM_B1_FUEL_PRESSURE - ECU_TIMING_INJECTION_WRITE_PARAM_B1_START;
    output_ptr->params[ECU_COMMON_WRITE][param_index] = runtime_banked->inputs[CALCDATA_RELATION_INPUT_SOURCE_SENSOR_BANKED_FPS_PRESSURE].value;

    param_index = param_index_base + ECU_TIMING_INJECTION_WRITE_PARAM_B1_MANIFOLD_PRESSURE - ECU_TIMING_INJECTION_WRITE_PARAM_B1_START;
    output_ptr->params[ECU_COMMON_WRITE][param_index] = runtime_banked->inputs[CALCDATA_RELATION_INPUT_SOURCE_SENSOR_BANKED_MAP_PRESSURE].value;

    param_index = param_index_base + ECU_TIMING_INJECTION_WRITE_PARAM_B1_BAROMETRIC_PRESSURE - ECU_TIMING_INJECTION_WRITE_PARAM_B1_START;
    output_ptr->params[ECU_COMMON_WRITE][param_index] = runtime_banked->inputs[CALCDATA_RELATION_INPUT_SOURCE_CALC_BAROMETRIC_PRESSURE].value;

    param_index = param_index_base + ECU_TIMING_INJECTION_WRITE_PARAM_B1_FUEL_TEMPERATURE - ECU_TIMING_INJECTION_WRITE_PARAM_B1_START;
    output_ptr->params[ECU_COMMON_WRITE][param_index] = runtime_banked->inputs[CALCDATA_RELATION_INPUT_SOURCE_SENSOR_BANKED_FTS_TEMPERATURE].value;

    //TODO: REFACTOR
    param_index = param_index_base + ECU_TIMING_INJECTION_WRITE_PARAM_B1_THROTTLE_PRESSURE - ECU_TIMING_INJECTION_WRITE_PARAM_B1_START;
    map_throttle = ctx->runtime.banked.raw.banks[bank].sensors_map[ECU_CONFIG_IO_MAP_THROTTLE];
    if(map_throttle != NULL) {
      map_throttle_trusted = &map_throttle->params[ECU_COMMON_READ][ECU_SENSOR_PRESSURE_READ_PARAM_TRUSTED];
      map_throttle_pressure = &map_throttle->params[ECU_COMMON_READ][ECU_SENSOR_PRESSURE_READ_PARAM_PRESSURE];
      output.value = map_throttle_pressure->value;
      output.valid = map_throttle_pressure->valid && map_throttle_trusted->valid &&
          map_throttle_trusted->value == ECU_RUNTIME_PARAMETER_TRUE;
    } else {
      memset(&output, 0, sizeof(output));
    }
    output_ptr->params[ECU_COMMON_WRITE][param_index] = output;
  }

  ctx->runtime.global.misc.injection_startup_revs_counter = startup_revs_counter;
}
