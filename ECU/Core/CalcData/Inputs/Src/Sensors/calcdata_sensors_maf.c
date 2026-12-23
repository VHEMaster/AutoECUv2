/*
 * calcdata_sensors_maf.c
 *
 *  Created on: Dec 23, 2026
 *      Author: VHEMaster
 */

#include "Sensors/calcdata_sensors_maf.h"
#include "Sensors/calcdata_sensors.h"
#include "calcdata_scheduler.h"
#include "config_global.h"
#include "Sensors/calcdata_sensor_binding.h"

typedef enum {
  CALCDATA_SENSORS_MAF_OUTPUT_MAF_MASSAIRFLOW = 0,

  CALCDATA_SENSORS_MAF_OUTPUT_MAX
}ecu_core_calcdata_sensors_maf_output_t;

static void sensor_maf(ecu_core_ctx_t *ctx, const void *userdata);

static const ecu_core_calcdata_sensor_binding_t sensor_maf_binding = {
    .role = CALCDATA_IO_ROLE_MAF,
    .slot = ECU_CONFIG_IO_MAF_PRIMARY,
    .parameter = ECU_SENSOR_MAF_READ_PARAM_MASSAIRFLOW,
    .trusted = ECU_SENSOR_MAF_READ_PARAM_TRUSTED
};

static const ecu_core_calcdata_parameter_ref_t outputs[] = {
    [CALCDATA_SENSORS_MAF_OUTPUT_MAF_MASSAIRFLOW] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_MAF_MASSAIRFLOW
        }
    },
};

static const ecu_core_calcdata_step_t step_config = {
    .scope = CALCDATA_SCOPE_BANK,
    .process = sensor_maf,
    .configure = calcdata_sensor_configure,
    .userdata = &sensor_maf_binding,
    .outputs = outputs,
    .outputs_count = ITEMSOF(outputs)
};

static const ecu_core_calcdata_node_t node_config = {
    .id = CALCDATA_SENSORS_CHILD_MAF,
    .steps = &step_config,
    .steps_count = 1
};

static void sensor_maf(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  ecu_core_runtime_value_ctx_t value = calcdata_sensor_value(step, CALCDATA_SENSOR_INPUT_VALUE);
  uint32_t count = 0;
  ecu_sensor_maf_t channel;

  if(step->inputs_count) {
    for(ecu_bank_t i = 0; i < ctx->runtime.global.banks_count; i++) {
      channel = ctx->calibration->io.banked.global.common.sensor_maf[ECU_CONFIG_IO_MAF_PRIMARY];
      if(channel >= ECU_SENSOR_MAF_MAX) {
        channel = ctx->calibration->io.banked.banks[i].common.sensor_maf[ECU_CONFIG_IO_MAF_PRIMARY];
      }
      if(channel == step->inputs[CALCDATA_SENSOR_INPUT_VALUE].id.bitfield.instance) {
        count++;
      }
    }
    if(count) {
      value.value /= count;
    }
  }
  calcdata_step_publish(ctx, step, CALCDATA_SENSORS_MAF_OUTPUT_MAF_MASSAIRFLOW, value);
}

error_t calcdata_sensors_maf_get_node(const ecu_core_calcdata_node_t **node)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(node == NULL, err = E_PARAM);
    *node = &node_config;
  } while(0);

  return err;
}
