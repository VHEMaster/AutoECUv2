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

typedef struct {
    ecu_sensor_type_t type;
    ecu_sensor_instance_t instance;
    ecu_runtime_param_index_t value_param;
    ecu_runtime_param_index_t trusted_param;
    float value;
    bool trusted;
}calcdata_simulation_sensor_t;

typedef struct {
    float value;
    bool enabled;
}calcdata_simulation_parameter_t;

static calcdata_simulation_sensor_t simulated_sensors[] = {
    {
        .type = ECU_SENSOR_TYPE_TEMPERATURE,
        .instance = ECU_SENSOR_TEMPERATURE_3,
        .value_param = ECU_SENSOR_TEMPERATURE_READ_PARAM_TEMPERATURE,
        .trusted_param = ECU_SENSOR_TEMPERATURE_READ_PARAM_TRUSTED,
        .value = 35.0f,
        .trusted = true,
    },
    {
        .type = ECU_SENSOR_TYPE_TEMPERATURE,
        .instance = ECU_SENSOR_TEMPERATURE_4,
        .value_param = ECU_SENSOR_TEMPERATURE_READ_PARAM_TEMPERATURE,
        .trusted_param = ECU_SENSOR_TEMPERATURE_READ_PARAM_TRUSTED,
        .value = 36.0f,
        .trusted = true,
    },
    {
        .type = ECU_SENSOR_TYPE_TEMPERATURE,
        .instance = ECU_SENSOR_TEMPERATURE_1,
        .value_param = ECU_SENSOR_TEMPERATURE_READ_PARAM_TEMPERATURE,
        .trusted_param = ECU_SENSOR_TEMPERATURE_READ_PARAM_TRUSTED,
        .value = 15.0f,
        .trusted = true,
    },
    /*
    {
        .type = ECU_SENSOR_TYPE_MAF,
        .instance = ECU_SENSOR_MAF_1,
        .value_param = ECU_SENSOR_MAF_READ_PARAM_MASSAIRFLOW,
        .trusted_param = ECU_SENSOR_MAF_READ_PARAM_TRUSTED,
        .value = 250.0f,
        .trusted = true,
    },
    {
        .type = ECU_SENSOR_TYPE_PRESSURE,
        .instance = ECU_SENSOR_PRESSURE_1,
        .value_param = ECU_SENSOR_PRESSURE_READ_PARAM_PRESSURE,
        .trusted_param = ECU_SENSOR_PRESSURE_READ_PARAM_TRUSTED,
        .value = 0.880f,
        .trusted = true,
    },
    {
        .type = ECU_SENSOR_TYPE_TPS,
        .instance = ECU_SENSOR_TPS_1,
        .value_param = ECU_SENSOR_TPS_READ_PARAM_THROTTLE_POSITION,
        .trusted_param = ECU_SENSOR_TPS_READ_PARAM_TRUSTED,
        .value = 28.0f,
        .trusted = true,
    },
    */
    {
        .type = ECU_SENSOR_TYPE_EGT,
        .instance = ECU_SENSOR_EGT_1,
        .value_param = ECU_SENSOR_EGT_READ_PARAM_TEMPERATURE,
        .trusted_param = ECU_SENSOR_EGT_READ_PARAM_TRUSTED,
        .value = 700.0f,
        .trusted = true,
    },
    {
        .type = ECU_SENSOR_TYPE_EGT,
        .instance = ECU_SENSOR_EGT_2,
        .value_param = ECU_SENSOR_EGT_READ_PARAM_TEMPERATURE,
        .trusted_param = ECU_SENSOR_EGT_READ_PARAM_TRUSTED,
        .value = 720.0f,
        .trusted = true,
    },
    {
        .type = ECU_SENSOR_TYPE_APS,
        .instance = ECU_SENSOR_APS_1,
        .value_param = ECU_SENSOR_APS_READ_PARAM_PEDAL_POSITION,
        .trusted_param = ECU_SENSOR_APS_READ_PARAM_TRUSTED,
        .value = 32.5f,
        .trusted = true,
    },
};

static calcdata_simulation_parameter_t simulated_calcdata_cylinders[ECU_CYLINDER_MAX][ECU_CALCDATA_CYLINDER_READ_PARAM_MAX];
static calcdata_simulation_parameter_t simulated_calcdata_global[ECU_CALCDATA_GLOBAL_READ_PARAM_MAX];

static calcdata_simulation_parameter_t simulated_calcdata_banks[ECU_BANK_MAX][ECU_CALCDATA_BANK_READ_PARAM_MAX] = {
    [ECU_BANK_1] = {
        [ECU_CALCDATA_BANK_READ_PARAM_IAT_MANIFOLD] = {.value = 45.0f, .enabled = false},
        [ECU_CALCDATA_BANK_READ_PARAM_CYCLE_CHARGE] = {.value = 400.0f, .enabled = false},
        [ECU_CALCDATA_BANK_READ_PARAM_MASS_AIR_FLOW] = {.value = 150.0f, .enabled = false},
        [ECU_CALCDATA_BANK_READ_PARAM_INJECTION_MASS] = {.value = 30.0f, .enabled = false},
        [ECU_CALCDATA_BANK_READ_PARAM_VOLUMETRIC_EFFICIENCY] = {.value = 1.0f, .enabled = false},
    },
    [ECU_BANK_2] = {
        [ECU_CALCDATA_BANK_READ_PARAM_IAT_MANIFOLD] = {.value = 45.0f, .enabled = false},
        [ECU_CALCDATA_BANK_READ_PARAM_CYCLE_CHARGE] = {.value = 400.0f, .enabled = false},
        [ECU_CALCDATA_BANK_READ_PARAM_MASS_AIR_FLOW] = {.value = 150.0f, .enabled = false},
        [ECU_CALCDATA_BANK_READ_PARAM_INJECTION_MASS] = {.value = 30.0f, .enabled = false},
        [ECU_CALCDATA_BANK_READ_PARAM_VOLUMETRIC_EFFICIENCY] = {.value = 1.0f, .enabled = false},
    },
};

static void calcdata_simulation_parameters_apply(ecu_core_runtime_global_instance_parameters_ctx_t *instance,
    const calcdata_simulation_parameter_t *simulation, bool apply)
{
  ecu_core_runtime_value_ctx_t *params = instance->params[ECU_COMMON_READ];
  const ecu_runtime_param_index_t count = instance->count[ECU_COMMON_READ];

  if(apply) {
    for(ecu_runtime_param_index_t p = 0; p < count; p++) {
      if(simulation[p].enabled) {
        params[p].value = simulation[p].value;
        params[p].valid = true;
      } else {
        params[p].valid = false;
      }
    }
  } else {
    for(ecu_runtime_param_index_t p = 0; p < count; p++) {
      params[p].valid = false;
    }
  }
}

volatile bool calcdata_simulation_apply = true;

void core_calcdata_simulation(ecu_core_ctx_t *ctx)
{
  const bool apply = calcdata_simulation_apply;
  ecu_core_runtime_global_parameters_ctx_t *params_base = &ctx->runtime.global.parameters_virtual[ECU_CORE_RUNTIME_PARAMS_VIRT_SOURCE_SIMULATED];

  const calcdata_simulation_sensor_t *sensor;
  ecu_core_runtime_value_ctx_t *params, *value, *trusted;

  for(uint32_t i = 0; i < ITEMSOF(simulated_sensors); i++) {
    sensor = &simulated_sensors[i];
    params = params_base->sensors[sensor->type][sensor->instance].params[ECU_COMMON_READ];
    value = &params[sensor->value_param];
    trusted = &params[sensor->trusted_param];

    if(apply) {
      value->value = sensor->value;
      trusted->value = sensor->trusted ? ECU_RUNTIME_PARAMETER_TRUE : ECU_RUNTIME_PARAMETER_FALSE;
    }

    value->valid = apply;
    trusted->valid = apply;
  }

  calcdata_simulation_parameters_apply(&params_base->calcdata[ECU_CALCDATA_TYPE_GLOBAL][0], simulated_calcdata_global, apply);
  for(ecu_bank_t b = 0; b < ECU_BANK_MAX; b++) {
    calcdata_simulation_parameters_apply(&params_base->calcdata[ECU_CALCDATA_TYPE_BANK][b], simulated_calcdata_banks[b], apply);
  }
  for(ecu_cylinder_t cy = 0; cy < ECU_CYLINDER_MAX; cy++) {
    calcdata_simulation_parameters_apply(&params_base->calcdata[ECU_CALCDATA_TYPE_CYLINDER][cy], simulated_calcdata_cylinders[cy], apply);
  }
}
