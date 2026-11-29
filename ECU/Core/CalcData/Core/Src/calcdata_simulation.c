/*
 * calcdata_simulation.c
 *
 *  Created on: Jun 7, 2025
 *      Author: VHEMaster
 */

#include "calcdata_simulation.h"
#include "config_pressure.h"
#include "config_temperature.h"
#include "config_global.h"

volatile bool calcdata_simulation_apply = true;

void core_calcdata_simulation(ecu_core_ctx_t *ctx)
{
  ecu_core_runtime_global_parameters_ctx_t *params_base = &ctx->runtime.global.parameters_virtual[ECU_CORE_RUNTIME_PARAMS_VIRT_SOURCE_SIMULATED];
  ecu_core_runtime_value_ctx_t *params;
  ecu_core_runtime_value_ctx_t *value;

  if(calcdata_simulation_apply) {
    params = params_base->sensors[ECU_SENSOR_TYPE_TEMPERATURE][ECU_SENSOR_TEMPERATURE_3].params[ECU_COMMON_READ];
    value = &params[ECU_SENSOR_TEMPERATURE_READ_PARAM_TEMPERATURE]; value->value = 35.0f; value->valid = true;
    value = &params[ECU_SENSOR_TEMPERATURE_READ_PARAM_TRUSTED]; value->value = ECU_RUNTIME_PARAMETER_TRUE; value->valid = true;

    params = params_base->sensors[ECU_SENSOR_TYPE_TEMPERATURE][ECU_SENSOR_TEMPERATURE_4].params[ECU_COMMON_READ];
    value = &params[ECU_SENSOR_TEMPERATURE_READ_PARAM_TEMPERATURE]; value->value = 36.0f; value->valid = true;
    value = &params[ECU_SENSOR_TEMPERATURE_READ_PARAM_TRUSTED]; value->value = ECU_RUNTIME_PARAMETER_TRUE; value->valid = true;

    params = params_base->sensors[ECU_SENSOR_TYPE_TEMPERATURE][ECU_SENSOR_TEMPERATURE_1].params[ECU_COMMON_READ];
    value = &params[ECU_SENSOR_TEMPERATURE_READ_PARAM_TEMPERATURE]; value->value = 15.0f; value->valid = true;
    value = &params[ECU_SENSOR_TEMPERATURE_READ_PARAM_TRUSTED]; value->value = ECU_RUNTIME_PARAMETER_TRUE; value->valid = true;

    params = params_base->sensors[ECU_SENSOR_TYPE_MAF][ECU_SENSOR_MAF_1].params[ECU_COMMON_READ];
    value = &params[ECU_SENSOR_MAF_READ_PARAM_MASSAIRFLOW]; value->value = 250.0f; value->valid = true;
    value = &params[ECU_SENSOR_MAF_READ_PARAM_TRUSTED]; value->value = ECU_RUNTIME_PARAMETER_TRUE; value->valid = true;

    params = params_base->sensors[ECU_SENSOR_TYPE_PRESSURE][ECU_SENSOR_PRESSURE_1].params[ECU_COMMON_READ];
    value = &params[ECU_SENSOR_PRESSURE_READ_PARAM_PRESSURE]; value->value = 0.880f; value->valid = true;
    value = &params[ECU_SENSOR_PRESSURE_READ_PARAM_TRUSTED]; value->value = ECU_RUNTIME_PARAMETER_TRUE; value->valid = true;

    params = params_base->sensors[ECU_SENSOR_TYPE_TPS][ECU_SENSOR_TPS_1].params[ECU_COMMON_READ];
    value = &params[ECU_SENSOR_TPS_READ_PARAM_THROTTLE_POSITION]; value->value = 28.0f; value->valid = true;
    value = &params[ECU_SENSOR_TPS_READ_PARAM_TRUSTED]; value->value = ECU_RUNTIME_PARAMETER_TRUE; value->valid = true;

    params = params_base->sensors[ECU_SENSOR_TYPE_EGT][ECU_SENSOR_EGT_1].params[ECU_COMMON_READ];
    value = &params[ECU_SENSOR_EGT_READ_PARAM_TEMPERATURE]; value->value = 700.0f; value->valid = true;
    value = &params[ECU_SENSOR_EGT_READ_PARAM_TRUSTED]; value->value = ECU_RUNTIME_PARAMETER_TRUE; value->valid = true;

    params = params_base->sensors[ECU_SENSOR_TYPE_EGT][ECU_SENSOR_EGT_2].params[ECU_COMMON_READ];
    value = &params[ECU_SENSOR_EGT_READ_PARAM_TEMPERATURE]; value->value = 720.0f; value->valid = true;
    value = &params[ECU_SENSOR_EGT_READ_PARAM_TRUSTED]; value->value = ECU_RUNTIME_PARAMETER_TRUE; value->valid = true;

    params = params_base->sensors[ECU_SENSOR_TYPE_APS][ECU_SENSOR_APS_1].params[ECU_COMMON_READ];
    value = &params[ECU_SENSOR_APS_READ_PARAM_PEDAL_POSITION]; value->value = 32.5f; value->valid = true;
    value = &params[ECU_SENSOR_APS_READ_PARAM_TRUSTED]; value->value = ECU_RUNTIME_PARAMETER_TRUE; value->valid = true;
  }
}
