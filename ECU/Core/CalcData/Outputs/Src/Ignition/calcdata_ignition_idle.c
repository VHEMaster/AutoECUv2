/*
 * calcdata_ignition_idle.c
 *
 *  Created on: Dec 23, 2026
 *      Author: VHEMaster
 */

#include "Ignition/calcdata_ignition_idle.h"
#include "Ignition/calcdata_ignition.h"
#include "calcdata_scheduler.h"
#include "config_global.h"

typedef enum {
  CALCDATA_IGNITION_IDLE_INPUT_IDLE_TARGET_IGNITION_ADVANCE = 0,
  CALCDATA_IGNITION_IDLE_INPUT_IDLE_PID,

  CALCDATA_IGNITION_IDLE_INPUT_MAX
}ecu_core_calcdata_ignition_idle_input_t;

typedef enum {
  CALCDATA_IGNITION_IDLE_OUTPUT_IDLE = 0,

  CALCDATA_IGNITION_IDLE_OUTPUT_MAX
}ecu_core_calcdata_ignition_idle_output_t;

static void spark_idle(ecu_core_ctx_t *ctx, const void *userdata);

static const ecu_core_calcdata_dependency_t dependencies[] = {
    [CALCDATA_IGNITION_IDLE_INPUT_IDLE_TARGET_IGNITION_ADVANCE] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_IDLE_TARGET_IGNITION_ADVANCE
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_IGNITION_IDLE_INPUT_IDLE_PID] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_IGNITION_IDLE_PID
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
};

static const ecu_core_calcdata_parameter_ref_t outputs[] = {
    [CALCDATA_IGNITION_IDLE_OUTPUT_IDLE] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_IGNITION_IDLE_ADVANCE
        }
    },
};

static const ecu_core_calcdata_step_t step_config = {
    .scope = CALCDATA_SCOPE_BANK,
    .process = spark_idle,
    .dependencies = dependencies,
    .dependencies_count = ITEMSOF(dependencies),
    .outputs = outputs,
    .outputs_count = ITEMSOF(outputs)
};

static const ecu_core_calcdata_node_t node_config = {
    .id = CALCDATA_IGNITION_CHILD_IDLE,
    .steps = &step_config,
    .steps_count = 1
};

static void spark_idle(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  const ecu_core_runtime_value_ctx_t *target = step->inputs[CALCDATA_IGNITION_IDLE_INPUT_IDLE_TARGET_IGNITION_ADVANCE].value;
  const ecu_core_runtime_value_ctx_t *correction = step->inputs[CALCDATA_IGNITION_IDLE_INPUT_IDLE_PID].value;
  calcdata_step_publish(ctx, step, CALCDATA_IGNITION_IDLE_OUTPUT_IDLE, (ecu_core_runtime_value_ctx_t) {
      .value = target->value + ecu_get_value_safe(correction, 0),
      .valid = target->valid
  });
}

error_t calcdata_ignition_idle_get_node(const ecu_core_calcdata_node_t **node)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(node == NULL, err = E_PARAM);
    *node = &node_config;
  } while(0);

  return err;
}
