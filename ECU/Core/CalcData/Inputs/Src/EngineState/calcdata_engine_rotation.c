/*
 * calcdata_engine_rotation.c
 *
 *  Created on: Dec 23, 2026
 *      Author: VHEMaster
 */

#include "EngineState/calcdata_engine_rotation.h"
#include "EngineState/calcdata_engine_state.h"
#include "calcdata_scheduler.h"
#include "config_global.h"
#include "powermoding.h"
#include "EngineState/calcdata_engine_internal.h"

typedef enum {
  CALCDATA_ENGINE_ROTATION_INPUT_RPM = 0,

  CALCDATA_ENGINE_ROTATION_INPUT_MAX
}ecu_core_calcdata_engine_rotation_input_t;

typedef enum {
  CALCDATA_ENGINE_ROTATION_OUTPUT_ROTATES_FLAG = 0,
  CALCDATA_ENGINE_ROTATION_OUTPUT_RUNUP_FLAG,
  CALCDATA_ENGINE_ROTATION_OUTPUT_RUNDOWN_FLAG,

  CALCDATA_ENGINE_ROTATION_OUTPUT_MAX
}ecu_core_calcdata_engine_rotation_output_t;

static void engine_rotation(ecu_core_ctx_t *ctx, const void *userdata);

static const ecu_core_calcdata_dependency_t dependencies[] = {
    [CALCDATA_ENGINE_ROTATION_INPUT_RPM] = {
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
};

static const ecu_core_calcdata_parameter_ref_t outputs[] = {
    [CALCDATA_ENGINE_ROTATION_OUTPUT_ROTATES_FLAG] = {
        .address = CALCDATA_ADDRESS_GLOBAL,
        .global = ECU_CALCDATA_GLOBAL_READ_PARAM_ROTATES_FLAG
    },
    [CALCDATA_ENGINE_ROTATION_OUTPUT_RUNUP_FLAG] = {
        .address = CALCDATA_ADDRESS_GLOBAL,
        .global = ECU_CALCDATA_GLOBAL_READ_PARAM_RUNUP_FLAG
    },
    [CALCDATA_ENGINE_ROTATION_OUTPUT_RUNDOWN_FLAG] = {
        .address = CALCDATA_ADDRESS_GLOBAL,
        .global = ECU_CALCDATA_GLOBAL_READ_PARAM_RUNDOWN_FLAG
    },
};

static const ecu_core_calcdata_step_t step_config = {
    .scope = CALCDATA_SCOPE_GLOBAL,
    .process = engine_rotation,
    .dependencies = dependencies,
    .dependencies_count = ITEMSOF(dependencies),
    .outputs = outputs,
    .outputs_count = ITEMSOF(outputs)
};

static const ecu_core_calcdata_node_t node_config = {
    .id = CALCDATA_ENGINE_STATE_CHILD_ROTATION,
    .steps = &step_config,
    .steps_count = 1
};

static void engine_rotation(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  const ecu_core_runtime_value_ctx_t *rpm = step->inputs[CALCDATA_ENGINE_ROTATION_INPUT_RPM].value;
  const ecu_config_calcdata_setup_t *setup = &ctx->calibration->calcdata.setup;
  bool runup = engine_internal(ctx, ECU_CALCDATA_GLOBAL_READ_PARAM_RUNUP_FLAG) != ECU_RUNTIME_PARAMETER_FALSE;
  bool rundown = engine_internal(ctx, ECU_CALCDATA_GLOBAL_READ_PARAM_RUNDOWN_FLAG) != ECU_RUNTIME_PARAMETER_FALSE;
  ecu_powermoding_mode_t mode;

  if(!rpm->valid || rpm->value < setup->runup_rpm_threshold_low) {
    runup = false;
  } else if(rpm->value > setup->runup_rpm_threshold_high) {
    runup = true;
  }
  if(powermoding_mode_get(&mode) == E_OK) {
    if(mode > POWERMODING_MODE_IGN_RUNDOWN) {
      rundown = false;
    } else if(rpm->valid || runup) {
      rundown = true;
    }
  }
  calcdata_step_publish(ctx, step, CALCDATA_ENGINE_ROTATION_OUTPUT_ROTATES_FLAG, (ecu_core_runtime_value_ctx_t) {
      .value = rpm->valid,
      .valid = true
  });
  calcdata_step_publish(ctx, step, CALCDATA_ENGINE_ROTATION_OUTPUT_RUNUP_FLAG, (ecu_core_runtime_value_ctx_t) {
      .value = runup,
      .valid = true
  });
  calcdata_step_publish(ctx, step, CALCDATA_ENGINE_ROTATION_OUTPUT_RUNDOWN_FLAG, (ecu_core_runtime_value_ctx_t) {
      .value = rundown,
      .valid = true
  });
}

error_t calcdata_engine_rotation_get_node(const ecu_core_calcdata_node_t **node)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(node == NULL, err = E_PARAM);
    *node = &node_config;
  } while(0);

  return err;
}
