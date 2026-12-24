/*
 * calcdata_ignition_advance.c
 *
 *  Created on: Dec 23, 2026
 *      Author: VHEMaster
 */

#include "Ignition/calcdata_ignition_advance.h"
#include "Ignition/calcdata_ignition.h"
#include "calcdata_scheduler.h"
#include "config_global.h"

typedef enum {
  CALCDATA_IGNITION_ADVANCE_INPUT_RUNUP_FLAG = 0,
  CALCDATA_IGNITION_ADVANCE_INPUT_IDLE_FLAG,
  CALCDATA_IGNITION_ADVANCE_INPUT_STARTUP,
  CALCDATA_IGNITION_ADVANCE_INPUT_RUNNING,
  CALCDATA_IGNITION_ADVANCE_INPUT_IDLE,
  CALCDATA_IGNITION_ADVANCE_INPUT_TRANSITION,
  CALCDATA_IGNITION_ADVANCE_INPUT_ADDITIVE,

  CALCDATA_IGNITION_ADVANCE_INPUT_MAX
}ecu_core_calcdata_ignition_advance_input_t;

typedef enum {
  CALCDATA_IGNITION_ADVANCE_OUTPUT_ADVANCE = 0,

  CALCDATA_IGNITION_ADVANCE_OUTPUT_MAX
}ecu_core_calcdata_ignition_advance_output_t;

static void spark_advance(ecu_core_ctx_t *ctx, const void *userdata);

static const ecu_core_calcdata_dependency_t dependencies[] = {
    [CALCDATA_IGNITION_ADVANCE_INPUT_RUNUP_FLAG] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_GLOBAL,
            .global = ECU_CALCDATA_GLOBAL_READ_PARAM_RUNUP_FLAG
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_IGNITION_ADVANCE_INPUT_IDLE_FLAG] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_GLOBAL,
            .global = ECU_CALCDATA_GLOBAL_READ_PARAM_IDLE_FLAG
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_IGNITION_ADVANCE_INPUT_STARTUP] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_IGNITION_STARTUP_ADVANCE
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_IGNITION_ADVANCE_INPUT_RUNNING] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_IGNITION_RUNNING_ADVANCE
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_IGNITION_ADVANCE_INPUT_IDLE] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_IGNITION_IDLE_ADVANCE
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_IGNITION_ADVANCE_INPUT_TRANSITION] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_IGNITION_TRANSITION_ADVANCE
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_IGNITION_ADVANCE_INPUT_ADDITIVE] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_IGNITION_ADDITIVE
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
};

static const ecu_core_calcdata_parameter_ref_t outputs[] = {
    [CALCDATA_IGNITION_ADVANCE_OUTPUT_ADVANCE] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_IGNITION_ADVANCE
        }
    },
};

static const ecu_core_calcdata_step_t step_config = {
    .scope = CALCDATA_SCOPE_BANK,
    .process = spark_advance,
    .dependencies = dependencies,
    .dependencies_count = ITEMSOF(dependencies),
    .outputs = outputs,
    .outputs_count = ITEMSOF(outputs)
};

static const ecu_core_calcdata_node_t node_config = {
    .id = CALCDATA_IGNITION_CHILD_ADVANCE,
    .steps = &step_config,
    .steps_count = 1
};

static void spark_advance(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  const ecu_core_runtime_value_ctx_t *additive = step->inputs[CALCDATA_IGNITION_ADVANCE_INPUT_ADDITIVE].value;
  const ecu_core_runtime_value_ctx_t *runup = step->inputs[CALCDATA_IGNITION_ADVANCE_INPUT_RUNUP_FLAG].value;
  const ecu_core_runtime_value_ctx_t *idle = step->inputs[CALCDATA_IGNITION_ADVANCE_INPUT_IDLE_FLAG].value;
  const ecu_core_runtime_value_ctx_t *startup = step->inputs[CALCDATA_IGNITION_ADVANCE_INPUT_STARTUP].value;
  const ecu_core_runtime_value_ctx_t *running = step->inputs[CALCDATA_IGNITION_ADVANCE_INPUT_RUNNING].value;
  const ecu_core_runtime_value_ctx_t *low = step->inputs[CALCDATA_IGNITION_ADVANCE_INPUT_IDLE].value;
  const ecu_core_runtime_value_ctx_t *transition = step->inputs[CALCDATA_IGNITION_ADVANCE_INPUT_TRANSITION].value;
  ecu_core_runtime_value_ctx_t result = *startup;

  if(ecu_get_value_safe(runup, 0)) {
    result = transition->valid ? *transition : ecu_get_value_safe(idle, 0) ? *low : *running;
  }
  result.value += ecu_get_value_safe(additive, 0.0f);
  calcdata_step_publish(ctx, step, CALCDATA_IGNITION_ADVANCE_OUTPUT_ADVANCE, result);
}

error_t calcdata_ignition_advance_get_node(const ecu_core_calcdata_node_t **node)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(node == NULL, err = E_PARAM);
    *node = &node_config;
  } while(0);

  return err;
}
