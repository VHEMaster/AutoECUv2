/*
 * calcdata_ignition_transition.c
 *
 *  Created on: Dec 23, 2026
 *      Author: VHEMaster
 */

#include "Ignition/calcdata_ignition_transition.h"
#include "Ignition/calcdata_ignition.h"
#include "calcdata_scheduler.h"
#include "config_global.h"

typedef enum {
  CALCDATA_IGNITION_TRANSITION_INPUT_RUNUP_FLAG = 0,
  CALCDATA_IGNITION_TRANSITION_INPUT_POS_IDLE_FLAG,
  CALCDATA_IGNITION_TRANSITION_INPUT_RUNNING_TIME_CURRENT,
  CALCDATA_IGNITION_TRANSITION_INPUT_STARTUP_RUNUP_IGN_DURATION,
  CALCDATA_IGNITION_TRANSITION_INPUT_STARTUP_RUNUP_IGN_ADVANCE,
  CALCDATA_IGNITION_TRANSITION_INPUT_IDLE_TARGET_IGNITION_ADVANCE,

  CALCDATA_IGNITION_TRANSITION_INPUT_MAX
}ecu_core_calcdata_ignition_transition_input_t;

typedef enum {
  CALCDATA_IGNITION_TRANSITION_OUTPUT_TRANSITION = 0,

  CALCDATA_IGNITION_TRANSITION_OUTPUT_MAX
}ecu_core_calcdata_ignition_transition_output_t;

static void spark_transition(ecu_core_ctx_t *ctx, const void *userdata);

static const ecu_core_calcdata_dependency_t dependencies[] = {
    [CALCDATA_IGNITION_TRANSITION_INPUT_RUNUP_FLAG] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_GLOBAL,
            .global = ECU_CALCDATA_GLOBAL_READ_PARAM_RUNUP_FLAG
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_IGNITION_TRANSITION_INPUT_POS_IDLE_FLAG] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_GLOBAL,
            .global = ECU_CALCDATA_GLOBAL_READ_PARAM_POS_IDLE_FLAG
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_IGNITION_TRANSITION_INPUT_RUNNING_TIME_CURRENT] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_GLOBAL,
            .global = ECU_CALCDATA_GLOBAL_READ_PARAM_RUNNING_TIME_CURRENT
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_IGNITION_TRANSITION_INPUT_STARTUP_RUNUP_IGN_DURATION] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_STARTUP_RUNUP_IGN_DURATION
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_IGNITION_TRANSITION_INPUT_STARTUP_RUNUP_IGN_ADVANCE] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_STARTUP_RUNUP_IGN_ADVANCE
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_IGNITION_TRANSITION_INPUT_IDLE_TARGET_IGNITION_ADVANCE] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_IDLE_TARGET_IGNITION_ADVANCE
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
};

static const ecu_core_calcdata_parameter_ref_t outputs[] = {
    [CALCDATA_IGNITION_TRANSITION_OUTPUT_TRANSITION] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_IGNITION_TRANSITION
        }
    },
};

static const ecu_core_calcdata_step_t step_config = {
    .scope = CALCDATA_SCOPE_BANK,
    .process = spark_transition,
    .dependencies = dependencies,
    .dependencies_count = ITEMSOF(dependencies),
    .outputs = outputs,
    .outputs_count = ITEMSOF(outputs)
};

static const ecu_core_calcdata_node_t node_config = {
    .id = CALCDATA_IGNITION_CHILD_TRANSITION,
    .steps = &step_config,
    .steps_count = 1
};

static void spark_transition(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  const ecu_core_runtime_value_ctx_t *runup = step->inputs[CALCDATA_IGNITION_TRANSITION_INPUT_RUNUP_FLAG].value;
  const ecu_core_runtime_value_ctx_t *position = step->inputs[CALCDATA_IGNITION_TRANSITION_INPUT_POS_IDLE_FLAG].value;
  const ecu_core_runtime_value_ctx_t *elapsed = step->inputs[CALCDATA_IGNITION_TRANSITION_INPUT_RUNNING_TIME_CURRENT].value;
  const ecu_core_runtime_value_ctx_t *duration = step->inputs[CALCDATA_IGNITION_TRANSITION_INPUT_STARTUP_RUNUP_IGN_DURATION].value;
  const ecu_core_runtime_value_ctx_t *start = step->inputs[CALCDATA_IGNITION_TRANSITION_INPUT_STARTUP_RUNUP_IGN_ADVANCE].value;
  const ecu_core_runtime_value_ctx_t *target = step->inputs[CALCDATA_IGNITION_TRANSITION_INPUT_IDLE_TARGET_IGNITION_ADVANCE].value;
  ecu_core_runtime_value_ctx_t result = {0};

  if(ecu_get_value_safe(runup, 0) && ecu_get_value_safe(position, 0) && duration->valid &&
      elapsed->value < duration->value && duration->value > 0.0f && start->valid && target->valid) {
    result.value = BLEND(start->value, target->value, elapsed->value / duration->value);
    result.valid = true;
  }
  calcdata_step_publish(ctx, step, CALCDATA_IGNITION_TRANSITION_OUTPUT_TRANSITION, result);
}

error_t calcdata_ignition_transition_get_node(const ecu_core_calcdata_node_t **node)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(node == NULL, err = E_PARAM);
    *node = &node_config;
  } while(0);

  return err;
}
