/*
 * calcdata_engine_powermoding.c
 *
 *  Created on: Dec 23, 2026
 *      Author: VHEMaster
 */

#include "EngineState/calcdata_engine_powermoding.h"
#include "EngineState/calcdata_engine_state.h"
#include "calcdata_scheduler.h"
#include "config_global.h"
#include "calcdata_flags.h"
#include "powermoding.h"

typedef enum {
  CALCDATA_ENGINE_POWERMODING_INPUT_ROTATES_FLAG = 0,
  CALCDATA_ENGINE_POWERMODING_INPUT_RUNUP_FLAG,
  CALCDATA_ENGINE_POWERMODING_INPUT_RUNDOWN_FLAG,
  CALCDATA_ENGINE_POWERMODING_INPUT_POS_IDLE_FLAG,
  CALCDATA_ENGINE_POWERMODING_INPUT_RPM_IDLE_FLAG,
  CALCDATA_ENGINE_POWERMODING_INPUT_IDLE_FLAG,
  CALCDATA_ENGINE_POWERMODING_INPUT_ECON_IDLE_FLAG,
  CALCDATA_ENGINE_POWERMODING_INPUT_RUNNING_TIME_CURRENT,
  CALCDATA_ENGINE_POWERMODING_INPUT_RUNNED_TIME_OVERALL,

  CALCDATA_ENGINE_POWERMODING_INPUT_MAX
}ecu_core_calcdata_engine_powermoding_input_t;

static void engine_flags(ecu_core_ctx_t *ctx, const void *userdata);

static const ecu_core_calcdata_dependency_t dependencies[] = {
    [CALCDATA_ENGINE_POWERMODING_INPUT_ROTATES_FLAG] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_GLOBAL,
            .global = ECU_CALCDATA_GLOBAL_READ_PARAM_ROTATES_FLAG
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_ENGINE_POWERMODING_INPUT_RUNUP_FLAG] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_GLOBAL,
            .global = ECU_CALCDATA_GLOBAL_READ_PARAM_RUNUP_FLAG
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_ENGINE_POWERMODING_INPUT_RUNDOWN_FLAG] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_GLOBAL,
            .global = ECU_CALCDATA_GLOBAL_READ_PARAM_RUNDOWN_FLAG
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_ENGINE_POWERMODING_INPUT_POS_IDLE_FLAG] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_GLOBAL,
            .global = ECU_CALCDATA_GLOBAL_READ_PARAM_POS_IDLE_FLAG
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_ENGINE_POWERMODING_INPUT_RPM_IDLE_FLAG] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_GLOBAL,
            .global = ECU_CALCDATA_GLOBAL_READ_PARAM_RPM_IDLE_FLAG
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_ENGINE_POWERMODING_INPUT_IDLE_FLAG] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_GLOBAL,
            .global = ECU_CALCDATA_GLOBAL_READ_PARAM_IDLE_FLAG
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_ENGINE_POWERMODING_INPUT_ECON_IDLE_FLAG] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_GLOBAL,
            .global = ECU_CALCDATA_GLOBAL_READ_PARAM_ECON_IDLE_FLAG
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_ENGINE_POWERMODING_INPUT_RUNNING_TIME_CURRENT] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_GLOBAL,
            .global = ECU_CALCDATA_GLOBAL_READ_PARAM_RUNNING_TIME_CURRENT
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_ENGINE_POWERMODING_INPUT_RUNNED_TIME_OVERALL] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_GLOBAL,
            .global = ECU_CALCDATA_GLOBAL_READ_PARAM_RUNNED_TIME_OVERALL
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
};

static const ecu_core_calcdata_step_t step_config = {
    .scope = CALCDATA_SCOPE_GLOBAL,
    .process = engine_flags,
    .dependencies = dependencies,
    .dependencies_count = ITEMSOF(dependencies)
};

static const ecu_core_calcdata_node_t node_config = {
    .id = CALCDATA_ENGINE_STATE_CHILD_POWERMODING,
    .steps = &step_config,
    .steps_count = 1
};

static void engine_flags(ecu_core_ctx_t *ctx, const void *userdata)
{
  calcdata_flags_update(ctx);
}

error_t calcdata_engine_powermoding_get_node(const ecu_core_calcdata_node_t **node)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(node == NULL, err = E_PARAM);
    *node = &node_config;
  } while(0);

  return err;
}
