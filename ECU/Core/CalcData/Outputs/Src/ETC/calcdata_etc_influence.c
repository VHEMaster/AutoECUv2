/*
 * calcdata_etc_influence.c
 *
 *  Created on: Dec 23, 2026
 *      Author: VHEMaster
 */

#include "ETC/calcdata_etc_influence.h"
#include "ETC/calcdata_etc.h"
#include "calcdata_scheduler.h"
#include "config_global.h"
#include "ETC/calcdata_etc_channel.h"

typedef enum {
  CALCDATA_ETC_INFLUENCE_INPUT_APS_PEDAL_POSITION = 0,
  CALCDATA_ETC_INFLUENCE_INPUT_APS_IGNITION_CTRL,

  CALCDATA_ETC_INFLUENCE_INPUT_MAX
}ecu_core_calcdata_etc_influence_input_t;

typedef enum {
  CALCDATA_ETC_INFLUENCE_OUTPUT_APS_IGNITION_INFLUENCE = 0,

  CALCDATA_ETC_INFLUENCE_OUTPUT_MAX
}ecu_core_calcdata_etc_influence_output_t;

static void etc_influence(ecu_core_ctx_t *ctx, const void *userdata);

static const ecu_core_calcdata_dependency_t dependencies[] = {
    [CALCDATA_ETC_INFLUENCE_INPUT_APS_PEDAL_POSITION] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_GLOBAL,
            .global = ECU_CALCDATA_GLOBAL_READ_PARAM_APS_PEDAL_POSITION
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_ETC_INFLUENCE_INPUT_APS_IGNITION_CTRL] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_ETC_APS_IGNITION_CTRL
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
};

static const ecu_core_calcdata_parameter_ref_t outputs[] = {
    [CALCDATA_ETC_INFLUENCE_OUTPUT_APS_IGNITION_INFLUENCE] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_APS_IGNITION_INFLUENCE
        }
    },
};

static const ecu_core_calcdata_step_t step_config = {
    .scope = CALCDATA_SCOPE_BANK,
    .process = etc_influence,
    .dependencies = dependencies,
    .dependencies_count = ITEMSOF(dependencies),
    .outputs = outputs,
    .outputs_count = ITEMSOF(outputs)
};

static const ecu_core_calcdata_node_t node_config = {
    .id = CALCDATA_ETC_CHILD_INFLUENCE,
    .steps = &step_config,
    .steps_count = 1
};

static void etc_influence(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  ecu_bank_t bank = step->location.bank;
  const ecu_core_runtime_value_ctx_t *position = step->inputs[CALCDATA_ETC_INFLUENCE_INPUT_APS_PEDAL_POSITION].value;
  const ecu_core_runtime_value_ctx_t *threshold = step->inputs[CALCDATA_ETC_INFLUENCE_INPUT_APS_IGNITION_CTRL].value;
  ecu_core_runtime_value_ctx_t result = {0};

  if(ctx->calibration->calcdata.setup.idle.ignition_ctrl_source == CALCDATA_IDLE_IGN_CTRL_SRC_APS &&
      position->valid && threshold->valid && etc_channel(ctx, bank) < ECU_MODULE_ETC_MAX) {
    if(threshold->value > 0.0f && position->value < threshold->value) {
      result.value = 1.0f - position->value / threshold->value;
    }
    result.valid = true;
  }
  calcdata_step_publish(ctx, step, CALCDATA_ETC_INFLUENCE_OUTPUT_APS_IGNITION_INFLUENCE, result);
}

error_t calcdata_etc_influence_get_node(const ecu_core_calcdata_node_t **node)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(node == NULL, err = E_PARAM);
    *node = &node_config;
  } while(0);

  return err;
}
