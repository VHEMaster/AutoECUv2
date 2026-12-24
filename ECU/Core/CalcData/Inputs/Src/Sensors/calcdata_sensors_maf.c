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

static error_t sensor_maf_configure(const ecu_core_ctx_t *ctx, ecu_core_calcdata_builder_t *builder);
static void sensor_maf(ecu_core_ctx_t *ctx, const void *userdata);

static BSS_SECTION float maf_share[ECU_BANK_MAX];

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
    .configure = sensor_maf_configure,
    .userdata = &sensor_maf_binding,
    .outputs = outputs,
    .outputs_count = ITEMSOF(outputs)
};

static const ecu_core_calcdata_node_t node_config = {
    .id = CALCDATA_SENSORS_CHILD_MAF,
    .steps = &step_config,
    .steps_count = 1
};

static error_t sensor_maf_configure(const ecu_core_ctx_t *ctx, ecu_core_calcdata_builder_t *builder)
{
  ecu_core_calcdata_parameter_ref_t ref = {
      .address = CALCDATA_ADDRESS_IO,
      .io = {
          .role = sensor_maf_binding.role,
          .slot = sensor_maf_binding.slot,
          .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
          .read_write = ECU_COMMON_READ,
          .parameter = sensor_maf_binding.parameter
      }
  };
  ecu_core_calcdata_instance_t *step = builder->instance;
  ecu_bank_t bank = step->location.bank;
  ecu_core_calcdata_binding_t binding;
  uint32_t count = 1;
  error_t err = E_OK;

  do {
    err = calcdata_sensor_configure(ctx, builder);
    BREAK_IF(err != E_OK);

    maf_share[bank] = 1.0f;
    step->userdata = &maf_share[bank];
    BREAK_IF(!step->inputs_count);

    // A global MAF and banks mapped to the same channel both share one measurement.
    for(ecu_bank_t i = 0; i < ctx->calibration->cylinders.banks_count; i++) {
      CONTINUE_IF(i == bank);
      err = calcdata_resolve(ctx, i, ECU_CYLINDER_MAX, &ref, &binding);
      if(err == E_NOTRDY) {
        err = E_OK;
        continue;
      }
      BREAK_IF(err != E_OK);
      if(binding.value == step->inputs[CALCDATA_SENSOR_INPUT_VALUE].value) {
        count++;
      }
    }
    BREAK_IF(err != E_OK);
    maf_share[bank] = 1.0f / count;
  } while(0);

  return err;
}

static void sensor_maf(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  const float *share = step->userdata;
  ecu_core_runtime_value_ctx_t value = calcdata_sensor_value(step, CALCDATA_SENSOR_INPUT_VALUE);

  value.value *= *share;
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
