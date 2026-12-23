/*
 * calcdata_sensors_iat.c
 *
 *  Created on: Dec 23, 2026
 *      Author: VHEMaster
 */

#include "Sensors/calcdata_sensors_iat.h"
#include "Sensors/calcdata_sensors.h"
#include "calcdata_scheduler.h"
#include "config_global.h"
#include "Sensors/calcdata_sensor_binding.h"

typedef enum {
  CALCDATA_SENSORS_IAT_OUTPUT_IAT_TEMPERATURE = 0,
  CALCDATA_SENSORS_IAT_OUTPUT_IAT_TYPE,
  CALCDATA_SENSORS_IAT_OUTPUT_IAT_TRUSTED,

  CALCDATA_SENSORS_IAT_OUTPUT_MAX
}ecu_core_calcdata_sensors_iat_output_t;

static void sensor_iat(ecu_core_ctx_t *ctx, const void *userdata);

static const ecu_core_calcdata_sensor_binding_t sensor_iat_binding = {
    .role = CALCDATA_IO_ROLE_IAT,
    .slot = 0,
    .parameter = ECU_SENSOR_TEMPERATURE_READ_PARAM_TEMPERATURE,
    .trusted = ECU_SENSOR_TEMPERATURE_READ_PARAM_TRUSTED
};

static const ecu_core_calcdata_parameter_ref_t outputs[] = {
    [CALCDATA_SENSORS_IAT_OUTPUT_IAT_TEMPERATURE] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_IAT_TEMPERATURE
        }
    },
    [CALCDATA_SENSORS_IAT_OUTPUT_IAT_TYPE] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_IAT_TYPE
        }
    },
    [CALCDATA_SENSORS_IAT_OUTPUT_IAT_TRUSTED] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_IAT_TRUSTED
        }
    },
};

static const ecu_core_calcdata_step_t step_config = {
    .scope = CALCDATA_SCOPE_BANK,
    .process = sensor_iat,
    .configure = calcdata_sensor_configure,
    .userdata = &sensor_iat_binding,
    .outputs = outputs,
    .outputs_count = ITEMSOF(outputs)
};

static const ecu_core_calcdata_node_t node_config = {
    .id = CALCDATA_SENSORS_CHILD_IAT,
    .steps = &step_config,
    .steps_count = 1
};

static void sensor_iat(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  ecu_bank_t bank = step->location.bank;
  ecu_core_runtime_banked_source_bank_iat_ctx_t *state = &ctx->runtime.banked.source.banks[bank].data_iat;
  ecu_core_runtime_value_ctx_t temperature = {0};
  ecu_core_runtime_value_ctx_t trusted = {0};
  ecu_core_runtime_value_ctx_t type = {0};
  const ecu_config_calcdata_setup_iat_sensor_t *sensor;
  ecu_config_io_iat_t slot;

  if(step->inputs_count) {
    sensor = step->userdata;
    slot = sensor - ctx->calibration->calcdata.setup.iat_model.sensors;

    trusted = *step->inputs[CALCDATA_SENSOR_INPUT_TRUSTED].value;
    if(calcdata_sensor_value(step, CALCDATA_SENSOR_INPUT_VALUE).valid) {
      state->active_type = slot;
    }
    if(state->active_type == slot) {
      temperature = *step->inputs[CALCDATA_SENSOR_INPUT_VALUE].value;
      type.valid = true;
      type.value = slot;
    }
  }
  calcdata_step_publish(ctx, step, CALCDATA_SENSORS_IAT_OUTPUT_IAT_TEMPERATURE, temperature);
  calcdata_step_publish(ctx, step, CALCDATA_SENSORS_IAT_OUTPUT_IAT_TYPE, type);
  calcdata_step_publish(ctx, step, CALCDATA_SENSORS_IAT_OUTPUT_IAT_TRUSTED, trusted);
}

error_t calcdata_sensors_iat_get_node(const ecu_core_calcdata_node_t **node)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(node == NULL, err = E_PARAM);
    *node = &node_config;
  } while(0);

  return err;
}
