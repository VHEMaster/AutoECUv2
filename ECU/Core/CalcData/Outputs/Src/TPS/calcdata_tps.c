/*
 * calcdata_tps.c
 *
 *  Created on: Dec 23, 2026
 *      Author: VHEMaster
 */

#include "TPS/calcdata_tps.h"
#include "calcdata_scheduler.h"
#include "config_global.h"

typedef enum {
  CALCDATA_TPS_INPUT_THROTTLE_POSITION = 0,
  CALCDATA_TPS_INPUT_IDLE_TPS_IGNITION_CTRL,

  CALCDATA_TPS_INPUT_MAX
}ecu_core_calcdata_tps_input_t;

typedef enum {
  CALCDATA_TPS_OUTPUT_IGNITION_INFLUENCE = 0,

  CALCDATA_TPS_OUTPUT_MAX
}ecu_core_calcdata_tps_output_t;

static void tps_influence(ecu_core_ctx_t *ctx, const void *userdata);

static const ecu_core_calcdata_dependency_t dependencies[] = {
    [CALCDATA_TPS_INPUT_THROTTLE_POSITION] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_TPS_THROTTLE_POSITION
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_TPS_INPUT_IDLE_TPS_IGNITION_CTRL] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_IDLE_TPS_IGNITION_CTRL
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
};

static const ecu_core_calcdata_parameter_ref_t outputs[] = {
    [CALCDATA_TPS_OUTPUT_IGNITION_INFLUENCE] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_TPS_IGNITION_INFLUENCE
        }
    },
};

static const ecu_core_calcdata_step_t step_config = {
    .scope = CALCDATA_SCOPE_BANK,
    .process = tps_influence,
    .dependencies = dependencies,
    .dependencies_count = ITEMSOF(dependencies),
    .outputs = outputs,
    .outputs_count = ITEMSOF(outputs)
};

static const ecu_core_calcdata_node_t node_config = {
    .id = CALCDATA_NODE_TPS,
    .steps = &step_config,
    .steps_count = 1
};

static void tps_influence(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  const ecu_core_runtime_value_ctx_t *position = step->inputs[CALCDATA_TPS_INPUT_THROTTLE_POSITION].value;
  const ecu_core_runtime_value_ctx_t *threshold = step->inputs[CALCDATA_TPS_INPUT_IDLE_TPS_IGNITION_CTRL].value;
  ecu_core_runtime_value_ctx_t result = {0};

  if(ctx->calibration->calcdata.setup.idle.ignition_ctrl_source == CALCDATA_IDLE_IGN_CTRL_SRC_TPS &&
      position->valid && threshold->valid) {
    if(threshold->value > 0.0f && position->value < threshold->value) {
      result.value = 1.0f - position->value / threshold->value;
    }
    result.valid = true;
  }
  calcdata_step_publish(ctx, step, CALCDATA_TPS_OUTPUT_IGNITION_INFLUENCE, result);
}

error_t calcdata_tps_get_node(const ecu_core_calcdata_node_t **node)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(node == NULL, err = E_PARAM);
    *node = &node_config;
  } while(0);

  return err;
}
