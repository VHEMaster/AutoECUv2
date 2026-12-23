/*
 * calcdata_sensors_barometric.c
 *
 *  Created on: Dec 23, 2026
 *      Author: VHEMaster
 */

#include "Sensors/calcdata_sensors_barometric.h"
#include "Sensors/calcdata_sensors.h"
#include "calcdata_scheduler.h"
#include "config_global.h"

typedef enum {
  CALCDATA_SENSORS_BAROMETRIC_INPUT_BPS_PRESSURE = 0,

  CALCDATA_SENSORS_BAROMETRIC_INPUT_MAX
}ecu_core_calcdata_sensors_barometric_input_t;

typedef enum {
  CALCDATA_SENSORS_BAROMETRIC_OUTPUT_BAROMETRIC_PRESSURE = 0,

  CALCDATA_SENSORS_BAROMETRIC_OUTPUT_MAX
}ecu_core_calcdata_sensors_barometric_output_t;

static void sensor_barometric(ecu_core_ctx_t *ctx, const void *userdata);

static const ecu_core_calcdata_dependency_t dependencies[] = {
    [CALCDATA_SENSORS_BAROMETRIC_INPUT_BPS_PRESSURE] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_GLOBAL,
            .global = ECU_CALCDATA_GLOBAL_READ_PARAM_BPS_PRESSURE
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
};

static const ecu_core_calcdata_parameter_ref_t outputs[] = {
    [CALCDATA_SENSORS_BAROMETRIC_OUTPUT_BAROMETRIC_PRESSURE] = {
        .address = CALCDATA_ADDRESS_GLOBAL,
        .global = ECU_CALCDATA_GLOBAL_READ_PARAM_BAROMETRIC_PRESSURE
    },
};

static const ecu_core_calcdata_step_t step_config = {
    .scope = CALCDATA_SCOPE_GLOBAL,
    .process = sensor_barometric,
    .dependencies = dependencies,
    .dependencies_count = ITEMSOF(dependencies),
    .outputs = outputs,
    .outputs_count = ITEMSOF(outputs)
};

static const ecu_core_calcdata_node_t node_config = {
    .id = CALCDATA_SENSORS_CHILD_BAROMETRIC,
    .steps = &step_config,
    .steps_count = 1
};

static void sensor_barometric(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  const ecu_core_runtime_value_ctx_t *bps = step->inputs[CALCDATA_SENSORS_BAROMETRIC_INPUT_BPS_PRESSURE].value;
  ecu_core_runtime_value_ctx_t result = {
      .valid = true,
      .value = bps->valid ? bps->value : 1.0f
  };

  calcdata_step_publish(ctx, step, CALCDATA_SENSORS_BAROMETRIC_OUTPUT_BAROMETRIC_PRESSURE, result);
}

error_t calcdata_sensors_barometric_get_node(const ecu_core_calcdata_node_t **node)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(node == NULL, err = E_PARAM);
    *node = &node_config;
  } while(0);

  return err;
}
