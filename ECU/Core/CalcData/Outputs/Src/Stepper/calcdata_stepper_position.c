/*
 * calcdata_stepper_position.c
 *
 *  Created on: Dec 23, 2026
 *      Author: VHEMaster
 */

#include "Stepper/calcdata_stepper_position.h"
#include "Stepper/calcdata_stepper.h"
#include "calcdata_scheduler.h"
#include "config_global.h"
#include "Stepper/calcdata_stepper_channel.h"

typedef enum {
  CALCDATA_STEPPER_POSITION_INPUT_BASE = 0,
  CALCDATA_STEPPER_POSITION_INPUT_MOVING,
  CALCDATA_STEPPER_POSITION_INPUT_PID_TOTAL,
  CALCDATA_STEPPER_POSITION_INPUT_RUNUP_FLAG,
  CALCDATA_STEPPER_POSITION_INPUT_RUNDOWN_FLAG,
  CALCDATA_STEPPER_POSITION_INPUT_IDLEVALVE_RUNDOWN_POS,
  CALCDATA_STEPPER_POSITION_INPUT_IDLEVALVE_IDLE_TARGET_POS,

  CALCDATA_STEPPER_POSITION_INPUT_MAX
}ecu_core_calcdata_stepper_position_input_t;

typedef enum {
  CALCDATA_STEPPER_POSITION_OUTPUT_POSITION = 0,

  CALCDATA_STEPPER_POSITION_OUTPUT_MAX
}ecu_core_calcdata_stepper_position_output_t;

static void stepper_position(ecu_core_ctx_t *ctx, const void *userdata);

static const ecu_core_calcdata_dependency_t dependencies[] = {
    [CALCDATA_STEPPER_POSITION_INPUT_BASE] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_STEPPER_BASE
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_STEPPER_POSITION_INPUT_MOVING] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_STEPPER_MOVING
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_STEPPER_POSITION_INPUT_PID_TOTAL] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_STEPPER_PID_TOTAL
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_STEPPER_POSITION_INPUT_RUNUP_FLAG] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_GLOBAL,
            .global = ECU_CALCDATA_GLOBAL_READ_PARAM_RUNUP_FLAG
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_STEPPER_POSITION_INPUT_RUNDOWN_FLAG] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_GLOBAL,
            .global = ECU_CALCDATA_GLOBAL_READ_PARAM_RUNDOWN_FLAG
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_STEPPER_POSITION_INPUT_IDLEVALVE_RUNDOWN_POS] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_STEPPER_IDLEVALVE_RUNDOWN_POS
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_STEPPER_POSITION_INPUT_IDLEVALVE_IDLE_TARGET_POS] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_STEPPER_IDLEVALVE_IDLE_TARGET_POS
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
};

static const ecu_core_calcdata_parameter_ref_t outputs[] = {
    [CALCDATA_STEPPER_POSITION_OUTPUT_POSITION] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_STEPPER_POSITION
        }
    },
};

static const ecu_core_calcdata_step_t step_config = {
    .scope = CALCDATA_SCOPE_BANK,
    .process = stepper_position,
    .dependencies = dependencies,
    .dependencies_count = ITEMSOF(dependencies),
    .outputs = outputs,
    .outputs_count = ITEMSOF(outputs)
};

static const ecu_core_calcdata_node_t node_config = {
    .id = CALCDATA_STEPPER_CHILD_POSITION,
    .steps = &step_config,
    .steps_count = 1
};

static void stepper_position(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  ecu_bank_t bank = step->location.bank;
  const ecu_core_runtime_value_ctx_t *base = step->inputs[CALCDATA_STEPPER_POSITION_INPUT_BASE].value;
  const ecu_core_runtime_value_ctx_t *moving = step->inputs[CALCDATA_STEPPER_POSITION_INPUT_MOVING].value;
  const ecu_core_runtime_value_ctx_t *feedback = step->inputs[CALCDATA_STEPPER_POSITION_INPUT_PID_TOTAL].value;
  const ecu_core_runtime_value_ctx_t *runup = step->inputs[CALCDATA_STEPPER_POSITION_INPUT_RUNUP_FLAG].value;
  const ecu_core_runtime_value_ctx_t *rundown = step->inputs[CALCDATA_STEPPER_POSITION_INPUT_RUNDOWN_FLAG].value;
  const ecu_core_runtime_value_ctx_t *park = step->inputs[CALCDATA_STEPPER_POSITION_INPUT_IDLEVALVE_RUNDOWN_POS].value;
  const ecu_core_runtime_value_ctx_t *target = step->inputs[CALCDATA_STEPPER_POSITION_INPUT_IDLEVALVE_IDLE_TARGET_POS].value;
  float position = base->value;

  if(ecu_get_value_safe(rundown, 0)) {
    position = park->value;
  } else if(ecu_get_value_safe(runup, 0)) {
    position = target->value + ecu_get_value_safe(feedback, 0);
    if(ecu_get_value_safe(moving, 0)) {
      position = MAX(position, base->value);
    }
  }
  calcdata_step_publish(ctx, step, CALCDATA_STEPPER_POSITION_OUTPUT_POSITION, (ecu_core_runtime_value_ctx_t) {
      .value = position,
      .valid = stepper_channel(ctx, bank) < ECU_DEVICE_STEPPER_MAX
  });
}

error_t calcdata_stepper_position_get_node(const ecu_core_calcdata_node_t **node)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(node == NULL, err = E_PARAM);
    *node = &node_config;
  } while(0);

  return err;
}
