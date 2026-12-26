/*
 * calcdata_injection_counter.c
 *
 *  Created on: Dec 23, 2026
 *      Author: VHEMaster
 */

#include "Injection/calcdata_injection_counter.h"
#include "Injection/calcdata_injection.h"
#include "calcdata_scheduler.h"
#include "config_global.h"

typedef enum {
  CALCDATA_INJECTION_COUNTER_INPUT_RUNUP_FLAG = 0,
  CALCDATA_INJECTION_COUNTER_INPUT_RPM,
  CALCDATA_INJECTION_COUNTER_INPUT_REVS_COUNT,

  CALCDATA_INJECTION_COUNTER_INPUT_MAX
}ecu_core_calcdata_injection_counter_input_t;

typedef enum {
  CALCDATA_INJECTION_COUNTER_OUTPUT_STARTUP_REVS = 0,

  CALCDATA_INJECTION_COUNTER_OUTPUT_MAX
}ecu_core_calcdata_injection_counter_output_t;

static void fuel_counter(ecu_core_ctx_t *ctx, const void *userdata);

static const ecu_core_calcdata_dependency_t dependencies[] = {
    [CALCDATA_INJECTION_COUNTER_INPUT_RUNUP_FLAG] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_GLOBAL,
            .global = ECU_CALCDATA_GLOBAL_READ_PARAM_RUNUP_FLAG
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_INJECTION_COUNTER_INPUT_RPM] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_DIRECT,
            .direct.bitfield = {
                .entity = ECU_COMMON_ENTITY_TIMING,
                .type = ECU_TIMING_TYPE_BASE,
                .instance = ECU_TIMING_BASE_1,
                .read_write = ECU_COMMON_READ,
                .parameter = ECU_TIMING_BASE_READ_PARAM_RPM
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_INJECTION_COUNTER_INPUT_REVS_COUNT] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_DIRECT,
            .direct.bitfield = {
                .entity = ECU_COMMON_ENTITY_TIMING,
                .type = ECU_TIMING_TYPE_BASE,
                .instance = ECU_TIMING_BASE_1,
                .read_write = ECU_COMMON_READ,
                .parameter = ECU_TIMING_BASE_READ_PARAM_REVS_COUNT
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
};

static const ecu_core_calcdata_parameter_ref_t outputs[] = {
    [CALCDATA_INJECTION_COUNTER_OUTPUT_STARTUP_REVS] = {
        .address = CALCDATA_ADDRESS_GLOBAL,
        .global = ECU_CALCDATA_GLOBAL_READ_PARAM_STARTUP_REVS
    },
};

static const ecu_core_calcdata_step_t step_config = {
    .scope = CALCDATA_SCOPE_GLOBAL,
    .process = fuel_counter,
    .dependencies = dependencies,
    .dependencies_count = ITEMSOF(dependencies),
    .outputs = outputs,
    .outputs_count = ITEMSOF(outputs)
};

static const ecu_core_calcdata_node_t node_config = {
    .id = CALCDATA_INJECTION_CHILD_COUNTER,
    .steps = &step_config,
    .steps_count = 1
};

static void fuel_counter(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  const ecu_core_runtime_value_ctx_t *runup = step->inputs[CALCDATA_INJECTION_COUNTER_INPUT_RUNUP_FLAG].value;
  const ecu_core_runtime_value_ctx_t *speed = step->inputs[CALCDATA_INJECTION_COUNTER_INPUT_RPM].value;
  const ecu_core_runtime_value_ctx_t *revs = step->inputs[CALCDATA_INJECTION_COUNTER_INPUT_REVS_COUNT].value;
  const ecu_config_calcdata_setup_startup_t *startup = &ctx->calibration->calcdata.setup.startup;
  uint32_t count = ctx->runtime.state.global.injection_startup_revs_counter;
  uint32_t current = revs->valid && revs->value >= 0 && revs->value < 4294967296.0f ? (uint32_t)revs->value : 0;

  if(!speed->valid || !revs->valid || ecu_get_value_safe(runup, 0)) {
    count = 0;
  } else {
    count += current - ctx->runtime.state.global.injection_revs_counter;
    if(count >= startup->transition_reset && count >= startup->large_revs) {
      count = 0;
    }
  }
  ctx->runtime.state.global.injection_revs_counter = current;
  ctx->runtime.state.global.injection_startup_revs_counter = count;
  calcdata_step_publish(ctx, step, CALCDATA_INJECTION_COUNTER_OUTPUT_STARTUP_REVS, (ecu_core_runtime_value_ctx_t) {
      .value = count,
      .valid = true
  });
}

error_t calcdata_injection_counter_get_node(const ecu_core_calcdata_node_t **node)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(node == NULL, err = E_PARAM);
    *node = &node_config;
  } while(0);

  return err;
}
