/*
 * calcdata_inputs_calc.c
 *
 *  Created on: Jun 6, 2025
 *      Author: VHEMaster
 */

#include "calcdata_inputs_calc.h"
#include "config_temperature.h"
#include "config_global.h"

#include "calcdata_proc.h"
#include "calcdata_virtual.h"
#include "calcdata_flags.h"
#include "math_misc.h"
#include "powermoding.h"

STATIC_INLINE float calcdata_inputs_calc_global_publish(ecu_core_ctx_t *ctx,
    ecu_calcdata_global_read_params_t param, float value)
{
  const ecu_core_runtime_value_ctx_t calculated = {
      .value = value,
      .valid = true,
  };
  const ecu_core_runtime_value_ctx_t *final = calcdata_virtual_publish(ctx, ECU_CALCDATA_TYPE_GLOBAL, 0, param, &calculated);

  return ecu_get_value_safe(final, 0.0f);
}

void calcdata_inputs_calc_runup_flag(ecu_core_ctx_t *ctx)
{
  error_t err;
  ecu_powermoding_mode_t powermode;
  const ecu_core_runtime_banked_source_ctx_t *ctx_source = &ctx->runtime.banked.source;
  const ecu_config_calcdata_t *ctx_cal_calcdata = &ctx->calibration->calcdata;
  ecu_core_runtime_global_ctx_t *ctx_rt_global = &ctx->runtime.global;

  time_us_t now = time_now_us();
  time_us_t time_delta = time_diff(now, ctx_rt_global->misc.calc_tick_last);
  const ecu_core_runtime_value_ctx_t *global_internal =
      ctx_rt_global->parameters_virtual[ECU_CORE_RUNTIME_PARAMS_VIRT_SOURCE_INTERNAL].calcdata[ECU_CALCDATA_TYPE_GLOBAL][0].params[ECU_COMMON_READ];
  time_float_s_t runned_time_overall = global_internal[ECU_CALCDATA_GLOBAL_READ_PARAM_RUNNED_TIME_OVERALL].value;
  time_float_s_t running_time_current = global_internal[ECU_CALCDATA_GLOBAL_READ_PARAM_RUNNING_TIME_CURRENT].value;

  const uint32_t banks_count = ctx_rt_global->banks_count;
  const ckp_data_t *ckp_data;
  timing_base_data_crankshaft_t crankshaft_data;
  float runup_rpm_th_l = ctx_cal_calcdata->setup.runup_rpm_threshold_low;
  float runup_rpm_th_h = ctx_cal_calcdata->setup.runup_rpm_threshold_high;
  const ecu_core_runtime_value_ctx_t *idle_pos_value[ECU_BANK_MAX];
  const ecu_core_runtime_value_ctx_t *rpm_thr_flag_l;
  const ecu_core_runtime_value_ctx_t *rpm_thr_flag_h;
  const ecu_core_runtime_value_ctx_t *rpm_val;

  bool rotates_flag = global_internal[ECU_CALCDATA_GLOBAL_READ_PARAM_ROTATES_FLAG].value != ECU_RUNTIME_PARAMETER_FALSE;
  bool runup_flag = global_internal[ECU_CALCDATA_GLOBAL_READ_PARAM_RUNUP_FLAG].value != ECU_RUNTIME_PARAMETER_FALSE;
  bool rundown_flag = global_internal[ECU_CALCDATA_GLOBAL_READ_PARAM_RUNDOWN_FLAG].value != ECU_RUNTIME_PARAMETER_FALSE;
  bool rpm_idle_flag = global_internal[ECU_CALCDATA_GLOBAL_READ_PARAM_RPM_IDLE_FLAG].value != ECU_RUNTIME_PARAMETER_FALSE;
  bool pos_idle_flag = global_internal[ECU_CALCDATA_GLOBAL_READ_PARAM_POS_IDLE_FLAG].value != ECU_RUNTIME_PARAMETER_FALSE;
  bool t_pos_idle_flag;
  bool t_rpm_idle_flag;
  float pos_idle_flag_cmp_value;
  float rpm_idle_flag_cmp_value;

  err = ecu_timings_base_get_crankshaft_data(ECU_TIMING_BASE_1, &crankshaft_data);
  if(err != E_OK) {
    BREAKPOINT(0);
  }

  ckp_data = &crankshaft_data.sensor_data;

  if(ckp_data->validity >= CKP_DATA_VALID) {
    if(ckp_data->rpm > runup_rpm_th_h) {
      runup_flag = true;
    } else if(ckp_data->rpm < runup_rpm_th_l) {
      runup_flag = false;
    }
    rotates_flag = true;
  } else {
    runup_flag = false;
    rotates_flag = false;
  }

  err = powermoding_mode_get(&powermode);
  if(err == E_OK) {
    if(powermode <= POWERMODING_MODE_IGN_RUNDOWN) {
      if(rotates_flag || runup_flag) {
        rundown_flag = true;
      }
    } else {
      rundown_flag = false;
    }
  }

  rotates_flag = calcdata_inputs_calc_global_publish(ctx, ECU_CALCDATA_GLOBAL_READ_PARAM_ROTATES_FLAG,
      rotates_flag ? ECU_RUNTIME_PARAMETER_TRUE : ECU_RUNTIME_PARAMETER_FALSE) != ECU_RUNTIME_PARAMETER_FALSE;

  runup_flag = calcdata_inputs_calc_global_publish(ctx, ECU_CALCDATA_GLOBAL_READ_PARAM_RUNUP_FLAG,
      runup_flag ? ECU_RUNTIME_PARAMETER_TRUE : ECU_RUNTIME_PARAMETER_FALSE) != ECU_RUNTIME_PARAMETER_FALSE;

  rundown_flag = calcdata_inputs_calc_global_publish(ctx, ECU_CALCDATA_GLOBAL_READ_PARAM_RUNDOWN_FLAG,
      rundown_flag ? ECU_RUNTIME_PARAMETER_TRUE : ECU_RUNTIME_PARAMETER_FALSE) != ECU_RUNTIME_PARAMETER_FALSE;

  if(runup_flag) {
    running_time_current += time_delta * TIME_S_IN_US;
    runned_time_overall += time_delta * TIME_S_IN_US;
  } else {
    running_time_current = 0.0f;
    rpm_idle_flag = false;
  }

  switch(ctx_cal_calcdata->setup.idle.pos_flag_mode) {
    case CALCDATA_IDLE_POS_FLAG_MODE_TPS:
      for(ecu_bank_t b = 0; b < banks_count; b++) {
        idle_pos_value[b] = &ctx_source->banks[b].inputs[CALCDATA_RELATION_INPUT_SOURCE_SENSOR_BANKED_TPS_THROTTLE_POSITION].value;
      }
      break;
    case CALCDATA_IDLE_POS_FLAG_MODE_APS:
      for(ecu_bank_t b = 0; b < banks_count; b++) {
        idle_pos_value[b] = &ctx_source->banks[b].inputs[CALCDATA_RELATION_INPUT_SOURCE_SENSOR_GLOBAL_APS_PEDAL_POSITION].value;
      }
      break;
    case CALCDATA_IDLE_POS_FLAG_MODE_MAP:
      for(ecu_bank_t b = 0; b < banks_count; b++) {
        idle_pos_value[b] = &ctx_source->banks[b].inputs[CALCDATA_RELATION_INPUT_SOURCE_SENSOR_BANKED_MAP_PRESSURE].value;
      }
      break;
    case CALCDATA_IDLE_POS_FLAG_MODE_MAF:
      for(ecu_bank_t b = 0; b < banks_count; b++) {
        idle_pos_value[b] = &ctx_source->banks[b].inputs[CALCDATA_RELATION_INPUT_SOURCE_SENSOR_BANKED_MAF_MASSAIRFLOW].value;
      }
      break;
    case CALCDATA_IDLE_POS_FLAG_MODE_NONE:
    default:
      memset(idle_pos_value, 0, sizeof(idle_pos_value));
      break;
  }

  t_pos_idle_flag = true;
  for(ecu_bank_t b = 0; b < banks_count; b++) {
    if(idle_pos_value[b] != NULL && idle_pos_value[b]->valid) {
      if(pos_idle_flag) {
        pos_idle_flag_cmp_value = ctx_cal_calcdata->setup.idle.pos_flag_thr_h;
      } else {
        pos_idle_flag_cmp_value = ctx_cal_calcdata->setup.idle.pos_flag_thr_l;
      }
      if(idle_pos_value[b]->value > pos_idle_flag_cmp_value) {
        t_pos_idle_flag = false;
        break;
      }
    } else {
      t_pos_idle_flag = false;
      break;
    }
  }
  pos_idle_flag = calcdata_inputs_calc_global_publish(ctx, ECU_CALCDATA_GLOBAL_READ_PARAM_POS_IDLE_FLAG,
      t_pos_idle_flag ? ECU_RUNTIME_PARAMETER_TRUE : ECU_RUNTIME_PARAMETER_FALSE) != ECU_RUNTIME_PARAMETER_FALSE;

  t_rpm_idle_flag = true;
  for(ecu_bank_t b = 0; b < banks_count; b++) {
    rpm_val = &ctx_source->banks[b].inputs[CALCDATA_RELATION_INPUT_SOURCE_SENSOR_GLOBAL_CKP_RPM].value;
    (void)core_calcdata_proc_get_output_ptr(ctx, b, CALCDATA_OUTPUT_IDLE_RPM_THR_FLAG_L, &rpm_thr_flag_l);
    (void)core_calcdata_proc_get_output_ptr(ctx, b, CALCDATA_OUTPUT_IDLE_RPM_THR_FLAG_H, &rpm_thr_flag_h);

    if(rpm_val->valid == false || rpm_thr_flag_l == NULL || rpm_thr_flag_h == NULL ||
        !rpm_thr_flag_l->valid || !rpm_thr_flag_h->valid) {
      t_rpm_idle_flag = false;
      break;
    }

    if(rpm_idle_flag) {
      rpm_idle_flag_cmp_value = rpm_thr_flag_h->value;
    } else {
      rpm_idle_flag_cmp_value = rpm_thr_flag_l->value;
    }
    if(rpm_val->value > rpm_idle_flag_cmp_value) {
      t_rpm_idle_flag = false;
      break;
    }
  }
  rpm_idle_flag = calcdata_inputs_calc_global_publish(ctx, ECU_CALCDATA_GLOBAL_READ_PARAM_RPM_IDLE_FLAG,
      t_rpm_idle_flag ? ECU_RUNTIME_PARAMETER_TRUE : ECU_RUNTIME_PARAMETER_FALSE) != ECU_RUNTIME_PARAMETER_FALSE;

  (void)calcdata_inputs_calc_global_publish(ctx, ECU_CALCDATA_GLOBAL_READ_PARAM_IDLE_FLAG,
      runup_flag && pos_idle_flag && rpm_idle_flag ? ECU_RUNTIME_PARAMETER_TRUE : ECU_RUNTIME_PARAMETER_FALSE);
  (void)calcdata_inputs_calc_global_publish(ctx, ECU_CALCDATA_GLOBAL_READ_PARAM_ECON_IDLE_FLAG,
      runup_flag && pos_idle_flag && !rpm_idle_flag ? ECU_RUNTIME_PARAMETER_TRUE : ECU_RUNTIME_PARAMETER_FALSE);

  (void)calcdata_inputs_calc_global_publish(ctx, ECU_CALCDATA_GLOBAL_READ_PARAM_RUNNED_TIME_OVERALL, runned_time_overall);
  (void)calcdata_inputs_calc_global_publish(ctx, ECU_CALCDATA_GLOBAL_READ_PARAM_RUNNING_TIME_CURRENT, running_time_current);

  calcdata_flags_update(ctx);

  ctx_rt_global->misc.calc_tick_last = now;
}

void calcdata_inputs_calc_iat_manifold(ecu_core_ctx_t *ctx)
{
  error_t err;
  const uint32_t banks_count = ctx->runtime.global.banks_count;
  ecu_core_runtime_value_ctx_t output_value;
  const ecu_core_runtime_value_ctx_t *iat_alpha_blending;

  const ecu_core_runtime_value_ctx_t *final_value;
  ecu_core_runtime_banked_source_bank_iat_ctx_t *data_iat[ECU_BANK_MAX];
  const ecu_config_calcdata_setup_iat_t *iat_config_base;
  const ecu_config_calcdata_setup_iat_sensor_t *iat_config[ECU_BANK_MAX];
  const ecu_core_runtime_global_instance_parameters_ctx_t *iat_sensdata[ECU_BANK_MAX];
  const ecu_core_runtime_value_ctx_t *ect_value[ECU_BANK_MAX];
  const ecu_core_runtime_value_ctx_t *iat_value[ECU_BANK_MAX];
  const ecu_core_runtime_value_ctx_t *iat_trusted[ECU_BANK_MAX];
  ecu_config_io_iat_t iat_type[ECU_BANK_MAX];
  ecu_config_calcdata_output_varianted_index_t calc_variant;
  timing_base_data_crankshaft_t crankshaft_data;
  const ckp_data_t *crankshaft;
  float blending, blending_volume_sum, lpf_value;
  bool data_iat_valid;

  err = ecu_timings_base_get_crankshaft_data(ECU_TIMING_BASE_1, &crankshaft_data);
  if(err != E_OK) {
    BREAKPOINT(0);
  }

  iat_config_base = &ctx->calibration->calcdata.setup.iat_model;
  crankshaft = &crankshaft_data.sensor_data;

  for(ecu_bank_t b = 0; b < banks_count; b++) {
    ect_value[b] = &ctx->runtime.banked.source.banks[b].inputs[CALCDATA_RELATION_INPUT_SOURCE_SENSOR_GLOBAL_ECT_TEMPERATURE].value;
    data_iat[b] = &ctx->runtime.banked.source.banks[b].data_iat;

    iat_type[b] = data_iat[b]->active_type;
    iat_sensdata[b] = ctx->runtime.banked.raw.banks[b].sensors_iat[iat_type[b]];
    if(iat_sensdata[b] != NULL) {
      iat_value[b] = &iat_sensdata[b]->params[ECU_COMMON_READ][ECU_SENSOR_TEMPERATURE_READ_PARAM_TEMPERATURE];
      iat_trusted[b] = &iat_sensdata[b]->params[ECU_COMMON_READ][ECU_SENSOR_TEMPERATURE_READ_PARAM_TRUSTED];
    } else {
      iat_value[b] = NULL;
      iat_trusted[b] = NULL;
    }
    iat_config[b] = &iat_config_base->sensors[iat_type[b]];
  }

  //TODO: implement the usage
  UNUSED(iat_trusted);

  for(ecu_bank_t b = 0; b < banks_count; b++) {
    data_iat_valid = false;
    if(iat_config[b] != NULL && iat_value[b] != NULL && iat_config[b] != NULL) {

      calc_variant = iat_config[b]->alpha_blending.calc_variant;
      (void)core_calcdata_proc_get_output_varianted_ptr(ctx, b, CALCDATA_OUTPUT_IAT_ALPHA_BLENDING, calc_variant, &iat_alpha_blending);

      if(iat_alpha_blending != NULL && iat_alpha_blending->valid && ect_value[b]->valid && crankshaft->validity >= CKP_DATA_VALID) {
        blending = CLAMPF(iat_alpha_blending->value, 0.0f, 1.0f);
        data_iat_valid = true;
        blending_volume_sum = 0;
        for(ecu_config_calcdata_setup_iat_sensor_alpha_blending_filter_number_t f = 0;
            f < CALCDATA_IAT_ALPHA_BLENDING_FILTER_MAX; f++) {
          data_iat[b]->blending[f].unfiltered = blending;
          blending_volume_sum += iat_config[b]->alpha_blending.filters[f].volume;
        }
        if(blending_volume_sum > 0.0f) {
          blending_volume_sum = 1.0f / blending_volume_sum;
        } else {
          data_iat_valid = false;
          data_iat[b]->blending_valid = false;
          for(ecu_config_calcdata_setup_iat_sensor_alpha_blending_filter_number_t f = 0;
              f < CALCDATA_IAT_ALPHA_BLENDING_FILTER_MAX; f++) {
            data_iat[b]->blending[f].filtered = data_iat[b]->blending[f].unfiltered;
          }
        }

        if(data_iat[b]->blending_valid) {
          for(ecu_config_calcdata_setup_iat_sensor_alpha_blending_filter_number_t f = 0;
              f < CALCDATA_IAT_ALPHA_BLENDING_FILTER_MAX; f++) {
            lpf_value = iat_config[b]->alpha_blending.filters[f].low_pass;
            lpf_value *= 1000.0f / crankshaft->period;
            data_iat[b]->blending[f].filtered = BLEND(data_iat[b]->blending[f].filtered,
                data_iat[b]->blending[f].unfiltered, lpf_value);
          }

          blending = 0.0f;
          for(ecu_config_calcdata_setup_iat_sensor_alpha_blending_filter_number_t f = 0;
              f < CALCDATA_IAT_ALPHA_BLENDING_FILTER_MAX; f++) {
            blending += data_iat[b]->blending[f].filtered * iat_config[b]->alpha_blending.filters[f].volume * blending_volume_sum;
          }
        } else {
          for(ecu_config_calcdata_setup_iat_sensor_alpha_blending_filter_number_t f = 0;
              f < CALCDATA_IAT_ALPHA_BLENDING_FILTER_MAX; f++) {
            data_iat[b]->blending[f].filtered = data_iat[b]->blending[f].unfiltered;
          }
        }

        output_value.value = BLEND(ect_value[b]->value, iat_value[b]->value, blending);
        output_value.valid = true;
      } else {
        output_value = *iat_value[b];
      }
    } else {
      memset(&output_value, 0u, sizeof(output_value));
    }
    data_iat[b]->blending_valid = data_iat_valid;

    final_value = calcdata_virtual_publish(ctx,
        ECU_CALCDATA_TYPE_BANK, b, ECU_CALCDATA_BANK_READ_PARAM_IAT_MANIFOLD, &output_value);
    (void)core_calcdata_proc_set_input(ctx, b,
        CALCDATA_RELATION_INPUT_SOURCE_CALC_IAT_MANIFOLD, final_value);
  }
}

void calcdata_inputs_calc_cycle_charge(ecu_core_ctx_t *ctx)
{
  const uint32_t banks_count = ctx->runtime.global.banks_count;
  const uint32_t cylinders_count = ctx->runtime.global.cylinders_count;
  const ecu_core_runtime_value_ctx_t *final_value;
  const ecu_core_runtime_banked_source_bank_ctx_t *bank_ctx;
  const ecu_config_calcdata_setup_air_calc_model_source_t *source_ptr;
  const ecu_config_calcdata_setup_air_calc_model_t *air_calc_model;
  const ecu_config_cylinders_t *cy_config;
  ecu_core_runtime_banked_source_bank_air_calc_ctx_t *air_calc_ctx;
  const ecu_core_runtime_value_ctx_t *iat_value;
  const ecu_core_runtime_value_ctx_t *input_value;
  const ecu_core_runtime_value_ctx_t *iat_influence;
  ecu_core_runtime_value_ctx_t output_value;
  float air_density;
  float air_density_norm;
  float cy_displacement_cc;

  cy_config = &ctx->calibration->cylinders;
  cy_displacement_cc = cy_config->engine_displacement / cylinders_count;

  for(ecu_bank_t b = 0; b < banks_count; b++) {
    memset(&output_value, 0, sizeof(output_value));

    for(ecu_config_calcdata_setup_air_calc_model_index_t i = 0;
        i < CALCDATA_AIR_CALC_MODEL_INDEX_MAX; i++) {

      air_calc_model = &ctx->calibration->calcdata.setup.air_calc_model;
      source_ptr = &air_calc_model->sources[i];
      air_calc_ctx = &ctx->runtime.banked.source.banks[b].data_air_calc;

      if(source_ptr->model != CALCDATA_AIR_CALC_MODEL_SOURCE_NONE &&
          source_ptr->model < CALCDATA_AIR_CALC_MODEL_SOURCE_MAX) {

        bank_ctx = &ctx->runtime.banked.source.banks[b];
        iat_value = &bank_ctx->inputs[CALCDATA_RELATION_INPUT_SOURCE_CALC_IAT_MANIFOLD].value;
        (void)core_calcdata_proc_get_output_varianted_ptr(ctx, b, CALCDATA_OUTPUT_VOLUMETRIC_EFFICIENCY, source_ptr->ve_out_variant, &input_value);

        air_density_norm = math_calc_air_density_mgcc(air_calc_model->normal_conditions.air_temperature,
            air_calc_model->normal_conditions.absolute_pressure);

        switch(source_ptr->iat_influence.direct_type) {
          case CALCDATA_IAT_DIRECT_INFLUENCE_TYPE_RECALC:
            if(iat_value->valid) {
              air_density = math_calc_air_density_mgcc(iat_value->value,
                  air_calc_model->normal_conditions.absolute_pressure);
            } else {
              air_density = air_density_norm;
            }
            break;
          case CALCDATA_IAT_DIRECT_INFLUENCE_TYPE_TABLE:
            air_density = air_density_norm;
            (void)core_calcdata_proc_get_output_varianted_ptr(ctx, b, CALCDATA_OUTPUT_IAT_DIRECT_INFLUENCE,
                source_ptr->iat_influence.direct_table_variant, &iat_influence);
            if(iat_influence != NULL && iat_influence->valid) {
              air_density *= iat_influence->value;
            }
            break;
          case CALCDATA_IAT_DIRECT_INFLUENCE_TYPE_NONE:
          default:
            air_density = air_density_norm;
            break;
        }

        if(input_value != NULL && input_value->valid) {
          switch(source_ptr->model) {
            case CALCDATA_AIR_CALC_MODEL_SOURCE_MAP:
            case CALCDATA_AIR_CALC_MODEL_SOURCE_TPS:
            case CALCDATA_AIR_CALC_MODEL_SOURCE_MAF:
              output_value.value = input_value->value * air_density * cy_displacement_cc;
              output_value.valid = true;

              air_calc_ctx->active_index = i;
              air_calc_ctx->active_model = source_ptr->model;
              break;
            default:
              continue;
          }
          break;
        }
      } else {
        break;
      }
    }

    if(!output_value.valid) {
      air_calc_ctx->active_index = CALCDATA_AIR_CALC_MODEL_INDEX_MAX;
      air_calc_ctx->active_model = CALCDATA_AIR_CALC_MODEL_SOURCE_NONE;
    }

    final_value = calcdata_virtual_publish(ctx,
        ECU_CALCDATA_TYPE_BANK, b, ECU_CALCDATA_BANK_READ_PARAM_CYCLE_CHARGE, &output_value);
    (void)core_calcdata_proc_set_input(ctx, b,
        CALCDATA_RELATION_INPUT_SOURCE_CALC_CYCLE_CHARGE, final_value);
  }
}

void calcdata_inputs_calc_mass_air_flow(ecu_core_ctx_t *ctx)
{
  const uint32_t cylinders_count = ctx->runtime.global.cylinders_count;
  const uint32_t banks_count = ctx->runtime.global.banks_count;
  ecu_core_runtime_value_ctx_t output_value;
  const ecu_core_runtime_value_ctx_t *final_value;
  const ecu_core_runtime_value_ctx_t *value;
  const ecu_core_runtime_value_ctx_t *input_ckp_rpm;
  const ecu_core_runtime_value_ctx_t *input_cycle_charge;
  const ecu_core_runtime_banked_source_bank_input_ctx_t *inputs;
  uint32_t cylinders_per_bank;

  for(ecu_bank_t b = 0; b < banks_count; b++) {
    memset(&output_value, 0, sizeof(output_value));

    cylinders_per_bank = 0;
    for(uint32_t c = 0; c < cylinders_count; c++) {
      if(ctx->calibration->cylinders.cylinders[c].bank == b) {
        cylinders_per_bank++;
      }
    }

    inputs = ctx->runtime.banked.source.banks[b].inputs;

    input_ckp_rpm = &inputs[CALCDATA_RELATION_INPUT_SOURCE_SENSOR_GLOBAL_CKP_RPM].value;
    input_cycle_charge = &inputs[CALCDATA_RELATION_INPUT_SOURCE_CALC_CYCLE_CHARGE].value;

    if(input_ckp_rpm->valid && input_cycle_charge->valid) {
      output_value.value = input_cycle_charge->value;
      output_value.value *= input_ckp_rpm->value * 0.5f;
      output_value.value *= cylinders_per_bank;
      output_value.value *= 0.00006f;
      output_value.valid = true;
    } else {
      memset(&output_value, 0, sizeof(output_value));
    }

    final_value = calcdata_virtual_publish(ctx,
        ECU_CALCDATA_TYPE_BANK, b, ECU_CALCDATA_BANK_READ_PARAM_MASS_AIR_FLOW, &output_value);
    (void)core_calcdata_proc_set_input(ctx, b,
        CALCDATA_RELATION_INPUT_SOURCE_CALC_MASS_AIR_FLOW, final_value);
  }

  output_value.value = 0.0f;
  output_value.valid = banks_count > 0;
  for(ecu_bank_t b = 0; b < banks_count; b++) {
    value =
        &ctx->runtime.banked.source.banks[b].inputs[CALCDATA_RELATION_INPUT_SOURCE_CALC_MASS_AIR_FLOW].value;
    output_value.value += value->value;
    output_value.valid &= value->valid;
  }
  (void)calcdata_virtual_publish(ctx, ECU_CALCDATA_TYPE_GLOBAL, 0, ECU_CALCDATA_GLOBAL_READ_PARAM_MASS_AIR_FLOW, &output_value);
}

void calcdata_inputs_calc_barometric_pressure(ecu_core_ctx_t *ctx)
{
  const uint32_t banks_count = ctx->runtime.global.banks_count;
  ecu_core_runtime_value_ctx_t output_value;
  const ecu_core_runtime_value_ctx_t *input_value;
  const ecu_core_runtime_value_ctx_t *final_value;

  output_value.value = 1.0f;
  output_value.valid = false;

  for(ecu_bank_t b = 0; b < banks_count; b++) {
    input_value = &ctx->runtime.banked.source.banks[b].inputs[CALCDATA_RELATION_INPUT_SOURCE_SENSOR_GLOBAL_BPS_PRESSURE].value;

    if(input_value->valid) {
      output_value.value = input_value->value;
      output_value.valid = true;
    } else {
      output_value.value = 1.0f;
      output_value.valid = true;
    }
    break;

    // TODO: use MAP sensors when in IDLE state.
  }

  final_value = calcdata_virtual_publish(ctx, ECU_CALCDATA_TYPE_GLOBAL, 0, ECU_CALCDATA_GLOBAL_READ_PARAM_BAROMETRIC_PRESSURE, &output_value);

  (void)core_calcdata_proc_set_input(ctx, ECU_BANK_MAX,
      CALCDATA_RELATION_INPUT_SOURCE_CALC_BAROMETRIC_PRESSURE, final_value);
}

void calcdata_inputs_calc_idle_target_rpm_deviation(ecu_core_ctx_t *ctx)
{
  const uint32_t banks_count = ctx->runtime.global.banks_count;
  ecu_core_runtime_value_ctx_t output_value;
  const ecu_core_runtime_value_ctx_t *final_value;
  const ecu_core_runtime_value_ctx_t *input_rpm;
  const ecu_core_runtime_value_ctx_t *input_idle_target_rpm;
  float value;

  for(ecu_bank_t b = 0; b < banks_count; b++) {
    (void)core_calcdata_proc_get_input_ptr(ctx, b, CALCDATA_RELATION_INPUT_SOURCE_SENSOR_GLOBAL_CKP_RPM, &input_rpm);
    (void)core_calcdata_proc_get_output_ptr(ctx, b, CALCDATA_OUTPUT_IDLE_TARGET_RPM, &input_idle_target_rpm);

    if(input_idle_target_rpm->valid && input_rpm->valid) {
      value = input_rpm->value / input_idle_target_rpm->value;
      if(value == value) {
        output_value.value = value;
        output_value.valid = true;
      } else {
        output_value.value = 1.0f;
        output_value.valid = true;
      }
    } else {
      output_value.value = 1.0f;
      output_value.valid = true;
    }

    final_value = calcdata_virtual_publish(ctx,
        ECU_CALCDATA_TYPE_BANK, b, ECU_CALCDATA_BANK_READ_PARAM_IDLE_TARGET_RPM_DEVIATION, &output_value);
    (void)core_calcdata_proc_set_input(ctx, b,
        CALCDATA_RELATION_INPUT_SOURCE_CALC_IDLE_TARGET_RPM_DEVIATION, final_value);
  }
}
