/*
 * calcdata_ignition_final.c
 *
 *  Created on: Dec 23, 2026
 *      Author: VHEMaster
 */

#include "Ignition/calcdata_ignition_final.h"
#include "Ignition/calcdata_ignition.h"
#include "calcdata_scheduler.h"
#include "config_global.h"

typedef enum {
  CALCDATA_IGNITION_FINAL_INPUT_RUNUP_FLAG = 0,
  CALCDATA_IGNITION_FINAL_INPUT_IDLE_FLAG,
  CALCDATA_IGNITION_FINAL_INPUT_STARTUP,
  CALCDATA_IGNITION_FINAL_INPUT_RUNNING,
  CALCDATA_IGNITION_FINAL_INPUT_IDLE,
  CALCDATA_IGNITION_FINAL_INPUT_TRANSITION,

  CALCDATA_IGNITION_FINAL_INPUT_MAX
}ecu_core_calcdata_ignition_final_input_t;

typedef enum {
  CALCDATA_IGNITION_FINAL_OUTPUT_FINAL = 0,

  CALCDATA_IGNITION_FINAL_OUTPUT_MAX
}ecu_core_calcdata_ignition_final_output_t;

static void spark_final(ecu_core_ctx_t *ctx, const void *userdata);

static const ecu_core_calcdata_dependency_t dependencies[] = {
    [CALCDATA_IGNITION_FINAL_INPUT_RUNUP_FLAG] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_GLOBAL,
            .global = ECU_CALCDATA_GLOBAL_READ_PARAM_RUNUP_FLAG
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_IGNITION_FINAL_INPUT_IDLE_FLAG] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_GLOBAL,
            .global = ECU_CALCDATA_GLOBAL_READ_PARAM_IDLE_FLAG
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_IGNITION_FINAL_INPUT_STARTUP] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_IGNITION_STARTUP
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_IGNITION_FINAL_INPUT_RUNNING] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_IGNITION_RUNNING
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_IGNITION_FINAL_INPUT_IDLE] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_IGNITION_IDLE
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_IGNITION_FINAL_INPUT_TRANSITION] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_IGNITION_TRANSITION
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
};

static const ecu_core_calcdata_parameter_ref_t outputs[] = {
    [CALCDATA_IGNITION_FINAL_OUTPUT_FINAL] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_IGNITION_FINAL
        }
    },
};

static const ecu_core_calcdata_step_t step_config = {
    .scope = CALCDATA_SCOPE_BANK,
    .process = spark_final,
    .dependencies = dependencies,
    .dependencies_count = ITEMSOF(dependencies),
    .outputs = outputs,
    .outputs_count = ITEMSOF(outputs)
};

static const ecu_core_calcdata_node_t node_config = {
    .id = CALCDATA_IGNITION_CHILD_FINAL,
    .steps = &step_config,
    .steps_count = 1
};

static void spark_final(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  const ecu_core_runtime_value_ctx_t *runup = step->inputs[CALCDATA_IGNITION_FINAL_INPUT_RUNUP_FLAG].value;
  const ecu_core_runtime_value_ctx_t *idle = step->inputs[CALCDATA_IGNITION_FINAL_INPUT_IDLE_FLAG].value;
  const ecu_core_runtime_value_ctx_t *startup = step->inputs[CALCDATA_IGNITION_FINAL_INPUT_STARTUP].value;
  const ecu_core_runtime_value_ctx_t *running = step->inputs[CALCDATA_IGNITION_FINAL_INPUT_RUNNING].value;
  const ecu_core_runtime_value_ctx_t *low = step->inputs[CALCDATA_IGNITION_FINAL_INPUT_IDLE].value;
  const ecu_core_runtime_value_ctx_t *transition = step->inputs[CALCDATA_IGNITION_FINAL_INPUT_TRANSITION].value;
  const ecu_core_runtime_value_ctx_t *result = startup;

  if(ecu_get_value_safe(runup, 0)) {
    result = transition->valid ? transition : ecu_get_value_safe(idle, 0) ? low : running;
  }
  calcdata_step_publish(ctx, step, CALCDATA_IGNITION_FINAL_OUTPUT_FINAL, *result);
}

error_t calcdata_ignition_final_get_node(const ecu_core_calcdata_node_t **node)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(node == NULL, err = E_PARAM);
    *node = &node_config;
  } while(0);

  return err;
}
