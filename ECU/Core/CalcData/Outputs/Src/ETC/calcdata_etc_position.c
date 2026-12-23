/*
 * calcdata_etc_position.c
 *
 *  Created on: Dec 23, 2026
 *      Author: VHEMaster
 */

#include "ETC/calcdata_etc_position.h"
#include "ETC/calcdata_etc.h"
#include "calcdata_scheduler.h"
#include "config_global.h"
#include "ETC/calcdata_etc_channel.h"

typedef enum {
  CALCDATA_ETC_POSITION_INPUT_BASE = 0,
  CALCDATA_ETC_POSITION_INPUT_MOVING,
  CALCDATA_ETC_POSITION_INPUT_PID_TOTAL,
  CALCDATA_ETC_POSITION_INPUT_RUNUP_FLAG,
  CALCDATA_ETC_POSITION_INPUT_RUNDOWN_FLAG,
  CALCDATA_ETC_POSITION_INPUT_RUNDOWN_POS,
  CALCDATA_ETC_POSITION_INPUT_IDLE_TARGET_POS,
  CALCDATA_ETC_POSITION_INPUT_STOPPED_POS,
  CALCDATA_ETC_POSITION_INPUT_RUNNING_POS,
  CALCDATA_ETC_POSITION_INPUT_STARTUP_POS,

  CALCDATA_ETC_POSITION_INPUT_MAX
}ecu_core_calcdata_etc_position_input_t;

typedef enum {
  CALCDATA_ETC_POSITION_OUTPUT_POSITION = 0,

  CALCDATA_ETC_POSITION_OUTPUT_MAX
}ecu_core_calcdata_etc_position_output_t;

static void etc_position(ecu_core_ctx_t *ctx, const void *userdata);

static const ecu_core_calcdata_dependency_t dependencies[] = {
    [CALCDATA_ETC_POSITION_INPUT_BASE] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_ETC_BASE
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_ETC_POSITION_INPUT_MOVING] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_ETC_MOVING
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_ETC_POSITION_INPUT_PID_TOTAL] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_ETC_PID_TOTAL
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_ETC_POSITION_INPUT_RUNUP_FLAG] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_GLOBAL,
            .global = ECU_CALCDATA_GLOBAL_READ_PARAM_RUNUP_FLAG
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_ETC_POSITION_INPUT_RUNDOWN_FLAG] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_GLOBAL,
            .global = ECU_CALCDATA_GLOBAL_READ_PARAM_RUNDOWN_FLAG
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_ETC_POSITION_INPUT_RUNDOWN_POS] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_ETC_RUNDOWN_POS
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_ETC_POSITION_INPUT_IDLE_TARGET_POS] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_ETC_IDLE_TARGET_POS
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_ETC_POSITION_INPUT_STOPPED_POS] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_ETC_STOPPED_POS
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_ETC_POSITION_INPUT_RUNNING_POS] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_ETC_RUNNING_POS
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_ETC_POSITION_INPUT_STARTUP_POS] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_ETC_STARTUP_POS
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
};

static const ecu_core_calcdata_parameter_ref_t outputs[] = {
    [CALCDATA_ETC_POSITION_OUTPUT_POSITION] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_ETC_POSITION
        }
    },
};

static const ecu_core_calcdata_step_t step_config = {
    .scope = CALCDATA_SCOPE_BANK,
    .process = etc_position,
    .dependencies = dependencies,
    .dependencies_count = ITEMSOF(dependencies),
    .outputs = outputs,
    .outputs_count = ITEMSOF(outputs)
};

static const ecu_core_calcdata_node_t node_config = {
    .id = CALCDATA_ETC_CHILD_POSITION,
    .steps = &step_config,
    .steps_count = 1
};

static void etc_position(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  ecu_bank_t bank = step->location.bank;
  const ecu_core_runtime_value_ctx_t *base = step->inputs[CALCDATA_ETC_POSITION_INPUT_BASE].value;
  const ecu_core_runtime_value_ctx_t *moving = step->inputs[CALCDATA_ETC_POSITION_INPUT_MOVING].value;
  const ecu_core_runtime_value_ctx_t *feedback = step->inputs[CALCDATA_ETC_POSITION_INPUT_PID_TOTAL].value;
  const ecu_core_runtime_value_ctx_t *runup = step->inputs[CALCDATA_ETC_POSITION_INPUT_RUNUP_FLAG].value;
  const ecu_core_runtime_value_ctx_t *rundown = step->inputs[CALCDATA_ETC_POSITION_INPUT_RUNDOWN_FLAG].value;
  const ecu_core_runtime_value_ctx_t *park = step->inputs[CALCDATA_ETC_POSITION_INPUT_RUNDOWN_POS].value;
  const ecu_core_runtime_value_ctx_t *target = step->inputs[CALCDATA_ETC_POSITION_INPUT_IDLE_TARGET_POS].value;
  const ecu_core_runtime_value_ctx_t *stopped = step->inputs[CALCDATA_ETC_POSITION_INPUT_STOPPED_POS].value;
  const ecu_core_runtime_value_ctx_t *running = step->inputs[CALCDATA_ETC_POSITION_INPUT_RUNNING_POS].value;
  const ecu_core_runtime_value_ctx_t *startup = step->inputs[CALCDATA_ETC_POSITION_INPUT_STARTUP_POS].value;
  float position = base->value;

  if(ecu_get_value_safe(rundown, 0)) {
    position = park->value;
  } else if(ecu_get_value_safe(runup, 0)) {
    position = target->value + ecu_get_value_safe(feedback, 0);
    position += running->value * ((100.0f - target->value) * 0.01f);
    if(ecu_get_value_safe(moving, 0)) {
      position = MAX(position, base->value);
    }
  } else {
    position += stopped->value * ((100.0f - startup->value) * 0.01f);
  }
  calcdata_step_publish(ctx, step, CALCDATA_ETC_POSITION_OUTPUT_POSITION, (ecu_core_runtime_value_ctx_t) {
      .value = position,
      .valid = etc_channel(ctx, bank) < ECU_MODULE_ETC_MAX
  });
}

error_t calcdata_etc_position_get_node(const ecu_core_calcdata_node_t **node)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(node == NULL, err = E_PARAM);
    *node = &node_config;
  } while(0);

  return err;
}
