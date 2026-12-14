/*
 * calcdata_inputs.c
 *
 *  Created on: Jun 5, 2025
 *      Author: VHEMaster
 */

#include "calcdata_inputs.h"
#include "config_global.h"
#include "calcdata_proc.h"
#include "calcdata_virtual.h"

#include "calcdata_inputs_sensors.h"
#include "calcdata_inputs_calc.h"

static void calcdata_inputs_use_virtual(ecu_core_ctx_t *ctx, ecu_calcdata_bank_read_params_t param,
    ecu_config_calcdata_relation_input_source_index_t source)
{
  for(ecu_bank_t b = 0; b < ctx->runtime.global.banks_count; b++) {
    const ecu_core_runtime_value_ctx_t *value = &ctx->runtime.global.parameters.calcdata[ECU_CALCDATA_TYPE_BANK][b].params[ECU_COMMON_READ][param];
    (void)core_calcdata_proc_set_input(ctx, b, source, value);
  }
}

void core_calcdata_inputs_process(ecu_core_ctx_t *ctx, ecu_core_calcdata_inputs_stage_t stage)
{
  const ecu_config_calcdata_processing_flags_t *processing = &ctx->calibration->calcdata.processing_flags;

  switch(stage) {
    case CORE_CALCDATA_INPUTS_STAGE_1:
      core_calcdata_inputs_sensors_process(ctx);
      break;
    case CORE_CALCDATA_INPUTS_STAGE_2:
      if(!processing->disable_idle) {
        calcdata_inputs_calc_idle_target_rpm_deviation(ctx);
      } else {
        calcdata_inputs_use_virtual(ctx, ECU_CALCDATA_BANK_READ_PARAM_IDLE_TARGET_RPM_DEVIATION, CALCDATA_RELATION_INPUT_SOURCE_CALC_IDLE_TARGET_RPM_DEVIATION);
      }
      calcdata_inputs_calc_barometric_pressure(ctx);
      if(!processing->disable_air) {
        calcdata_inputs_calc_iat_manifold(ctx);
      } else {
        calcdata_inputs_use_virtual(ctx, ECU_CALCDATA_BANK_READ_PARAM_IAT_MANIFOLD, CALCDATA_RELATION_INPUT_SOURCE_CALC_IAT_MANIFOLD);
      }
      calcdata_inputs_calc_runup_flag(ctx);
      break;
    case CORE_CALCDATA_INPUTS_STAGE_3:
      if(!processing->disable_air) {
        calcdata_inputs_calc_cycle_charge(ctx);
        calcdata_inputs_calc_mass_air_flow(ctx);
      } else {
        calcdata_inputs_use_virtual(ctx, ECU_CALCDATA_BANK_READ_PARAM_CYCLE_CHARGE, CALCDATA_RELATION_INPUT_SOURCE_CALC_CYCLE_CHARGE);
        calcdata_inputs_use_virtual(ctx, ECU_CALCDATA_BANK_READ_PARAM_MASS_AIR_FLOW, CALCDATA_RELATION_INPUT_SOURCE_CALC_MASS_AIR_FLOW);
        (void)calcdata_virtual_publish(ctx, ECU_CALCDATA_TYPE_GLOBAL, 0, ECU_CALCDATA_GLOBAL_READ_PARAM_MASS_AIR_FLOW, NULL);
      }
      break;
    default:
      break;
  }
}
