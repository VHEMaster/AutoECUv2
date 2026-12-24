/*
 * calcdata_ignition_running.c
 *
 *  Created on: Dec 23, 2026
 *      Author: VHEMaster
 */

#include "Ignition/calcdata_ignition_running.h"
#include "Ignition/calcdata_ignition.h"
#include "calcdata_scheduler.h"
#include "config_global.h"

typedef enum {
  CALCDATA_IGNITION_RUNNING_INPUT_ADVANCE = 0,
  CALCDATA_IGNITION_RUNNING_INPUT_APS_IGNITION_INFLUENCE,
  CALCDATA_IGNITION_RUNNING_INPUT_TPS_IGNITION_INFLUENCE,
  CALCDATA_IGNITION_RUNNING_INPUT_IDLE_INITIAL_IGNITION_ADVANCE,
  CALCDATA_IGNITION_RUNNING_INPUT_POS_IDLE_FLAG,

  CALCDATA_IGNITION_RUNNING_INPUT_MAX
}ecu_core_calcdata_ignition_running_input_t;

typedef enum {
  CALCDATA_IGNITION_RUNNING_OUTPUT_RUNNING = 0,

  CALCDATA_IGNITION_RUNNING_OUTPUT_MAX
}ecu_core_calcdata_ignition_running_output_t;

static void spark_running(ecu_core_ctx_t *ctx, const void *userdata);

static const ecu_core_calcdata_dependency_t dependencies[] = {
    [CALCDATA_IGNITION_RUNNING_INPUT_ADVANCE] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_IGNITION_BASE_ADVANCE
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_IGNITION_RUNNING_INPUT_APS_IGNITION_INFLUENCE] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_APS_IGNITION_INFLUENCE
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_IGNITION_RUNNING_INPUT_TPS_IGNITION_INFLUENCE] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_TPS_IGNITION_INFLUENCE
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_IGNITION_RUNNING_INPUT_IDLE_INITIAL_IGNITION_ADVANCE] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_IDLE_INITIAL_IGNITION_ADVANCE
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_IGNITION_RUNNING_INPUT_POS_IDLE_FLAG] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_GLOBAL,
            .global = ECU_CALCDATA_GLOBAL_READ_PARAM_POS_IDLE_FLAG
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
};

static const ecu_core_calcdata_parameter_ref_t outputs[] = {
    [CALCDATA_IGNITION_RUNNING_OUTPUT_RUNNING] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_IGNITION_RUNNING_ADVANCE
        }
    },
};

static const ecu_core_calcdata_step_t step_config = {
    .scope = CALCDATA_SCOPE_BANK,
    .process = spark_running,
    .dependencies = dependencies,
    .dependencies_count = ITEMSOF(dependencies),
    .outputs = outputs,
    .outputs_count = ITEMSOF(outputs)
};

static const ecu_core_calcdata_node_t node_config = {
    .id = CALCDATA_IGNITION_CHILD_RUNNING,
    .steps = &step_config,
    .steps_count = 1
};

static void spark_running(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  const ecu_core_runtime_value_ctx_t *advance = step->inputs[CALCDATA_IGNITION_RUNNING_INPUT_ADVANCE].value;
  const ecu_core_runtime_value_ctx_t *aps = step->inputs[CALCDATA_IGNITION_RUNNING_INPUT_APS_IGNITION_INFLUENCE].value;
  const ecu_core_runtime_value_ctx_t *tps = step->inputs[CALCDATA_IGNITION_RUNNING_INPUT_TPS_IGNITION_INFLUENCE].value;
  const ecu_core_runtime_value_ctx_t *initial = step->inputs[CALCDATA_IGNITION_RUNNING_INPUT_IDLE_INITIAL_IGNITION_ADVANCE].value;
  const ecu_core_runtime_value_ctx_t *position = step->inputs[CALCDATA_IGNITION_RUNNING_INPUT_POS_IDLE_FLAG].value;
  const ecu_config_calcdata_setup_idle_t *idle = &ctx->calibration->calcdata.setup.idle;
  bool valid = advance->valid;
  bool low_valid = idle->use_initial_ign_advance ? initial->valid : valid;
  float value = advance->value;
  float low = idle->use_initial_ign_advance ? initial->value : value;

  if(ecu_get_value_safe(position, 0)) {
    valid = low_valid;
    value = low;
  } else if(idle->ignition_ctrl_source == CALCDATA_IDLE_IGN_CTRL_SRC_APS && aps->valid) {
    valid &= low_valid;
    value = BLEND(value, low, aps->value);
  } else if(idle->ignition_ctrl_source == CALCDATA_IDLE_IGN_CTRL_SRC_TPS && tps->valid) {
    valid &= low_valid;
    value = BLEND(value, low, tps->value);
  }
  calcdata_step_publish(ctx, step, CALCDATA_IGNITION_RUNNING_OUTPUT_RUNNING, (ecu_core_runtime_value_ctx_t) {
      .value = value,
      .valid = valid
  });
}

error_t calcdata_ignition_running_get_node(const ecu_core_calcdata_node_t **node)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(node == NULL, err = E_PARAM);
    *node = &node_config;
  } while(0);

  return err;
}
