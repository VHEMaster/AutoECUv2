/*
 * calcdata_engine_running_time.c
 *
 *  Created on: Dec 23, 2026
 *      Author: VHEMaster
 */

#include "EngineState/calcdata_engine_running_time.h"
#include "EngineState/calcdata_engine_state.h"
#include "calcdata_scheduler.h"
#include "config_global.h"
#include "EngineState/calcdata_engine_internal.h"

typedef enum {
  CALCDATA_ENGINE_RUNNING_TIME_INPUT_RUNUP_FLAG = 0,

  CALCDATA_ENGINE_RUNNING_TIME_INPUT_MAX
}ecu_core_calcdata_engine_running_time_input_t;

typedef enum {
  CALCDATA_ENGINE_RUNNING_TIME_OUTPUT_RUNNING_TIME_CURRENT = 0,
  CALCDATA_ENGINE_RUNNING_TIME_OUTPUT_RUNNED_TIME_OVERALL,

  CALCDATA_ENGINE_RUNNING_TIME_OUTPUT_MAX
}ecu_core_calcdata_engine_running_time_output_t;

static void engine_time(ecu_core_ctx_t *ctx, const void *userdata);

static const ecu_core_calcdata_dependency_t dependencies[] = {
    [CALCDATA_ENGINE_RUNNING_TIME_INPUT_RUNUP_FLAG] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_GLOBAL,
            .global = ECU_CALCDATA_GLOBAL_READ_PARAM_RUNUP_FLAG
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
};

static const ecu_core_calcdata_parameter_ref_t outputs[] = {
    [CALCDATA_ENGINE_RUNNING_TIME_OUTPUT_RUNNING_TIME_CURRENT] = {
        .address = CALCDATA_ADDRESS_GLOBAL,
        .global = ECU_CALCDATA_GLOBAL_READ_PARAM_RUNNING_TIME_CURRENT
    },
    [CALCDATA_ENGINE_RUNNING_TIME_OUTPUT_RUNNED_TIME_OVERALL] = {
        .address = CALCDATA_ADDRESS_GLOBAL,
        .global = ECU_CALCDATA_GLOBAL_READ_PARAM_RUNNED_TIME_OVERALL
    },
};

static const ecu_core_calcdata_step_t step_config = {
    .scope = CALCDATA_SCOPE_GLOBAL,
    .process = engine_time,
    .dependencies = dependencies,
    .dependencies_count = ITEMSOF(dependencies),
    .outputs = outputs,
    .outputs_count = ITEMSOF(outputs)
};

static const ecu_core_calcdata_node_t node_config = {
    .id = CALCDATA_ENGINE_STATE_CHILD_RUNNING_TIME,
    .steps = &step_config,
    .steps_count = 1
};

static void engine_time(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  const ecu_core_runtime_value_ctx_t *runup = step->inputs[CALCDATA_ENGINE_RUNNING_TIME_INPUT_RUNUP_FLAG].value;
  float total = engine_internal(ctx, ECU_CALCDATA_GLOBAL_READ_PARAM_RUNNED_TIME_OVERALL);
  float current = engine_internal(ctx, ECU_CALCDATA_GLOBAL_READ_PARAM_RUNNING_TIME_CURRENT);
  time_us_t now = ctx->runtime.global.misc.calc_tick;
  float delta = time_diff(now, ctx->runtime.global.misc.calc_tick_last) * TIME_S_IN_US;

  ctx->runtime.global.misc.calc_tick_last = now;
  if(ecu_get_value_safe(runup, 0)) {
    current += delta;
    total += delta;
  } else {
    current = 0.0f;
  }
  calcdata_step_publish(ctx, step, CALCDATA_ENGINE_RUNNING_TIME_OUTPUT_RUNNING_TIME_CURRENT, (ecu_core_runtime_value_ctx_t) {
      .value = current,
      .valid = true
  });
  calcdata_step_publish(ctx, step, CALCDATA_ENGINE_RUNNING_TIME_OUTPUT_RUNNED_TIME_OVERALL, (ecu_core_runtime_value_ctx_t) {
      .value = total,
      .valid = true
  });
}

error_t calcdata_engine_running_time_get_node(const ecu_core_calcdata_node_t **node)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(node == NULL, err = E_PARAM);
    *node = &node_config;
  } while(0);

  return err;
}
