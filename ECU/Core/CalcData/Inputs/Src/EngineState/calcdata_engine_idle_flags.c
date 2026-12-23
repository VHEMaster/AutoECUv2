/*
 * calcdata_engine_idle_flags.c
 *
 *  Created on: Dec 23, 2026
 *      Author: VHEMaster
 */

#include "EngineState/calcdata_engine_idle_flags.h"
#include "EngineState/calcdata_engine_idle.h"
#include "calcdata_scheduler.h"
#include "config_global.h"

typedef enum {
  CALCDATA_ENGINE_IDLE_FLAGS_INPUT_RUNUP_FLAG = 0,
  CALCDATA_ENGINE_IDLE_FLAGS_INPUT_POS_IDLE_FLAG,
  CALCDATA_ENGINE_IDLE_FLAGS_INPUT_RPM_IDLE_FLAG,

  CALCDATA_ENGINE_IDLE_FLAGS_INPUT_MAX
}ecu_core_calcdata_engine_idle_flags_input_t;

typedef enum {
  CALCDATA_ENGINE_IDLE_FLAGS_OUTPUT_IDLE_FLAG = 0,
  CALCDATA_ENGINE_IDLE_FLAGS_OUTPUT_ECON_IDLE_FLAG,

  CALCDATA_ENGINE_IDLE_FLAGS_OUTPUT_MAX
}ecu_core_calcdata_engine_idle_flags_output_t;

static void engine_idle_flags(ecu_core_ctx_t *ctx, const void *userdata);

static const ecu_core_calcdata_dependency_t dependencies[] = {
    [CALCDATA_ENGINE_IDLE_FLAGS_INPUT_RUNUP_FLAG] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_GLOBAL,
            .global = ECU_CALCDATA_GLOBAL_READ_PARAM_RUNUP_FLAG
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_ENGINE_IDLE_FLAGS_INPUT_POS_IDLE_FLAG] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_GLOBAL,
            .global = ECU_CALCDATA_GLOBAL_READ_PARAM_POS_IDLE_FLAG
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_ENGINE_IDLE_FLAGS_INPUT_RPM_IDLE_FLAG] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_GLOBAL,
            .global = ECU_CALCDATA_GLOBAL_READ_PARAM_RPM_IDLE_FLAG
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
};

static const ecu_core_calcdata_parameter_ref_t outputs[] = {
    [CALCDATA_ENGINE_IDLE_FLAGS_OUTPUT_IDLE_FLAG] = {
        .address = CALCDATA_ADDRESS_GLOBAL,
        .global = ECU_CALCDATA_GLOBAL_READ_PARAM_IDLE_FLAG
    },
    [CALCDATA_ENGINE_IDLE_FLAGS_OUTPUT_ECON_IDLE_FLAG] = {
        .address = CALCDATA_ADDRESS_GLOBAL,
        .global = ECU_CALCDATA_GLOBAL_READ_PARAM_ECON_IDLE_FLAG
    },
};

static const ecu_core_calcdata_step_t step_config = {
    .scope = CALCDATA_SCOPE_GLOBAL,
    .process = engine_idle_flags,
    .dependencies = dependencies,
    .dependencies_count = ITEMSOF(dependencies),
    .outputs = outputs,
    .outputs_count = ITEMSOF(outputs)
};

static const ecu_core_calcdata_node_t node_config = {
    .id = CALCDATA_ENGINE_IDLE_CHILD_FLAGS,
    .steps = &step_config,
    .steps_count = 1
};

static void engine_idle_flags(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  const ecu_core_runtime_value_ctx_t *runup = step->inputs[CALCDATA_ENGINE_IDLE_FLAGS_INPUT_RUNUP_FLAG].value;
  const ecu_core_runtime_value_ctx_t *position = step->inputs[CALCDATA_ENGINE_IDLE_FLAGS_INPUT_POS_IDLE_FLAG].value;
  const ecu_core_runtime_value_ctx_t *speed = step->inputs[CALCDATA_ENGINE_IDLE_FLAGS_INPUT_RPM_IDLE_FLAG].value;
  bool idle = ecu_get_value_safe(runup, 0) && ecu_get_value_safe(position, 0);
  bool low = ecu_get_value_safe(speed, 0);

  calcdata_step_publish(ctx, step, CALCDATA_ENGINE_IDLE_FLAGS_OUTPUT_IDLE_FLAG, (ecu_core_runtime_value_ctx_t) {
      .value = idle && low,
      .valid = true
  });
  calcdata_step_publish(ctx, step, CALCDATA_ENGINE_IDLE_FLAGS_OUTPUT_ECON_IDLE_FLAG, (ecu_core_runtime_value_ctx_t) {
      .value = idle && !low,
      .valid = true
  });
}

error_t calcdata_engine_idle_flags_get_node(const ecu_core_calcdata_node_t **node)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(node == NULL, err = E_PARAM);
    *node = &node_config;
  } while(0);

  return err;
}
