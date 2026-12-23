/*
 * calcdata_sensors_ect.c
 *
 *  Created on: Dec 23, 2026
 *      Author: VHEMaster
 */

#include "Sensors/calcdata_sensors_ect.h"
#include "Sensors/calcdata_sensors.h"
#include "calcdata_scheduler.h"
#include "config_global.h"
#include "Sensors/calcdata_sensor_binding.h"
#include "math_fast.h"

typedef enum {
  CALCDATA_SENSORS_ECT_OUTPUT_ECT_TEMPERATURE = 0,

  CALCDATA_SENSORS_ECT_OUTPUT_MAX
}ecu_core_calcdata_sensors_ect_output_t;

static void sensor_ect(ecu_core_ctx_t *ctx, const void *userdata);

static const ecu_core_calcdata_sensor_binding_t sensor_ect_binding = {
    .role = CALCDATA_IO_ROLE_ECT,
    .slot = 0,
    .parameter = ECU_SENSOR_TEMPERATURE_READ_PARAM_TEMPERATURE,
    .trusted = ECU_SENSOR_TEMPERATURE_READ_PARAM_TRUSTED
};

static const ecu_core_calcdata_parameter_ref_t outputs[] = {
    [CALCDATA_SENSORS_ECT_OUTPUT_ECT_TEMPERATURE] = {
        .address = CALCDATA_ADDRESS_GLOBAL,
        .global = ECU_CALCDATA_GLOBAL_READ_PARAM_ECT_TEMPERATURE
    },
};

static const ecu_core_calcdata_step_t step_config = {
    .scope = CALCDATA_SCOPE_GLOBAL,
    .process = sensor_ect,
    .configure = calcdata_sensor_configure,
    .userdata = &sensor_ect_binding,
    .outputs = outputs,
    .outputs_count = ITEMSOF(outputs)
};

static const ecu_core_calcdata_node_t node_config = {
    .id = CALCDATA_SENSORS_CHILD_ECT,
    .steps = &step_config,
    .steps_count = 1
};

static void sensor_ect(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  const ecu_config_calcdata_setup_ect_t *ect = &ctx->calibration->calcdata.setup.ect_model;
  ecu_core_runtime_value_ctx_t result = {0};
  uint32_t count = 0;
  ecu_core_runtime_value_ctx_t input;
  float delta;

  for(uint32_t i = 0; i < step->inputs_count; i += CALCDATA_SENSOR_INPUT_MAX) {
    input = calcdata_sensor_value(step, i);

    if(input.valid) {
      if(ect->calc_model == CALCDATA_ECT_CALC_MODEL_MAXIMAL) {
        // Preserve the historical minimum until the calibration policy is changed.
        if(!count || result.value > input.value) {
          result.value = input.value;
        }
      } else if(ect->calc_model == CALCDATA_ECT_CALC_MODEL_MEAN) {
        result.value += input.value;
      } else if(ect->calc_model == CALCDATA_ECT_CALC_MODEL_RMS) {
        delta = input.value - ect->rms_min;
        if(delta > 0.0f) {
          result.value += delta * delta;
        }
      }
      count++;
    }
  }
  if(count) {
    result.valid = true;
    if(ect->calc_model == CALCDATA_ECT_CALC_MODEL_MEAN) {
      result.value /= count;
    } else if(ect->calc_model == CALCDATA_ECT_CALC_MODEL_RMS) {
      result.value = fast_sqrt(result.value / count) + ect->rms_min;
    }
  }
  calcdata_step_publish(ctx, step, CALCDATA_SENSORS_ECT_OUTPUT_ECT_TEMPERATURE, result);
}

error_t calcdata_sensors_ect_get_node(const ecu_core_calcdata_node_t **node)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(node == NULL, err = E_PARAM);
    *node = &node_config;
  } while(0);

  return err;
}
