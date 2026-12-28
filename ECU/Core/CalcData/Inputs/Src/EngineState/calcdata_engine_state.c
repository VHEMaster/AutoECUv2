/*
 * calcdata_engine_state.c
 *
 *  Created on: Dec 23, 2026
 *      Author: VHEMaster
 */

#include "EngineState/calcdata_engine_state.h"
#include "EngineState/calcdata_engine_rotation.h"
#include "EngineState/calcdata_engine_running_time.h"
#include "EngineState/calcdata_engine_idle.h"
#include "EngineState/calcdata_engine_powermoding.h"
#include "calcdata_scheduler.h"
#include "config_global.h"

typedef enum {
  CALCDATA_ENGINE_STATE_OUTPUT_BANKS_COUNT = 0,
  CALCDATA_ENGINE_STATE_OUTPUT_CYLINDERS_COUNT,
  CALCDATA_ENGINE_STATE_OUTPUT_MAX
}ecu_core_calcdata_engine_state_output_t;

static void engine_counts(ecu_core_ctx_t *ctx, const void *userdata);

static const ecu_core_calcdata_parameter_ref_t outputs[] = {
    [CALCDATA_ENGINE_STATE_OUTPUT_BANKS_COUNT] = {
        .address = CALCDATA_ADDRESS_GLOBAL,
        .global = ECU_CALCDATA_GLOBAL_READ_PARAM_BANKS_COUNT
    },
    [CALCDATA_ENGINE_STATE_OUTPUT_CYLINDERS_COUNT] = {
        .address = CALCDATA_ADDRESS_GLOBAL,
        .global = ECU_CALCDATA_GLOBAL_READ_PARAM_CYLINDERS_COUNT
    },
};

static const ecu_core_calcdata_step_t step_config = {
    .scope = CALCDATA_SCOPE_GLOBAL,
    .process = engine_counts,
    .outputs = outputs,
    .outputs_count = ITEMSOF(outputs)
};

static const ecu_core_calcdata_node_get_func_t children[] = {
    [CALCDATA_ENGINE_STATE_CHILD_ROTATION] = calcdata_engine_rotation_get_node,
    [CALCDATA_ENGINE_STATE_CHILD_RUNNING_TIME] = calcdata_engine_running_time_get_node,
    [CALCDATA_ENGINE_STATE_CHILD_IDLE] = calcdata_engine_idle_get_node,
    [CALCDATA_ENGINE_STATE_CHILD_POWERMODING] = calcdata_engine_powermoding_get_node,
};

static const ecu_core_calcdata_node_t node_config = {
    .id = CALCDATA_NODE_ENGINE_STATE,
    .steps = &step_config,
    .steps_count = 1,
    .children = children,
    .children_count = ITEMSOF(children)
};

static void engine_counts(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  const ecu_config_cylinders_t *cylinders = &ctx->runtime.global.topology;

  calcdata_step_publish(ctx, step, CALCDATA_ENGINE_STATE_OUTPUT_BANKS_COUNT, (ecu_core_runtime_value_ctx_t) {
      .value = cylinders->banks_count,
      .valid = true
  });
  calcdata_step_publish(ctx, step, CALCDATA_ENGINE_STATE_OUTPUT_CYLINDERS_COUNT, (ecu_core_runtime_value_ctx_t) {
      .value = cylinders->cylinders_count,
      .valid = true
  });
}

error_t calcdata_engine_state_get_node(const ecu_core_calcdata_node_t **node)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(node == NULL, err = E_PARAM);
    *node = &node_config;
  } while(0);

  return err;
}
