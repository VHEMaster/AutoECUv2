/*
 * calcdata_engine_idle_deviation.c
 *
 *  Created on: Dec 23, 2026
 *      Author: VHEMaster
 */

#include "EngineState/calcdata_engine_idle_deviation.h"
#include "EngineState/calcdata_engine_idle.h"
#include "calcdata_scheduler.h"
#include "config_global.h"

typedef enum {
  CALCDATA_ENGINE_IDLE_DEVIATION_INPUT_RPM = 0,
  CALCDATA_ENGINE_IDLE_DEVIATION_INPUT_IDLE_TARGET_RPM,

  CALCDATA_ENGINE_IDLE_DEVIATION_INPUT_MAX
}ecu_core_calcdata_engine_idle_deviation_input_t;

typedef enum {
  CALCDATA_ENGINE_IDLE_DEVIATION_OUTPUT_IDLE_TARGET_RPM_DEVIATION = 0,

  CALCDATA_ENGINE_IDLE_DEVIATION_OUTPUT_MAX
}ecu_core_calcdata_engine_idle_deviation_output_t;

static void engine_deviation(ecu_core_ctx_t *ctx, const void *userdata);

static const ecu_core_calcdata_dependency_t dependencies[] = {
    [CALCDATA_ENGINE_IDLE_DEVIATION_INPUT_RPM] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_IO,
            .io = {
                .role = CALCDATA_IO_ROLE_CKP,
                .slot = ECU_CONFIG_IO_CKP_PRIMARY,
                .read_write = ECU_COMMON_READ,
                .parameter = ECU_SENSOR_CKP_READ_PARAM_RPM
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_ENGINE_IDLE_DEVIATION_INPUT_IDLE_TARGET_RPM] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_IDLE_TARGET_RPM
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
};

static const ecu_core_calcdata_parameter_ref_t outputs[] = {
    [CALCDATA_ENGINE_IDLE_DEVIATION_OUTPUT_IDLE_TARGET_RPM_DEVIATION] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_IDLE_TARGET_RPM_DEVIATION
        }
    },
};

static const ecu_core_calcdata_step_t step_config = {
    .scope = CALCDATA_SCOPE_BANK,
    .process = engine_deviation,
    .dependencies = dependencies,
    .dependencies_count = ITEMSOF(dependencies),
    .outputs = outputs,
    .outputs_count = ITEMSOF(outputs)
};

static const ecu_core_calcdata_node_t node_config = {
    .id = CALCDATA_ENGINE_IDLE_CHILD_DEVIATION,
    .steps = &step_config,
    .steps_count = 1
};

static void engine_deviation(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  const ecu_core_runtime_value_ctx_t *rpm = step->inputs[CALCDATA_ENGINE_IDLE_DEVIATION_INPUT_RPM].value;
  const ecu_core_runtime_value_ctx_t *target = step->inputs[CALCDATA_ENGINE_IDLE_DEVIATION_INPUT_IDLE_TARGET_RPM].value;
  float value = 1.0f;

  if(rpm->valid && target->valid && target->value != 0.0f) {
    value = rpm->value / target->value;
  }
  calcdata_step_publish(ctx, step, CALCDATA_ENGINE_IDLE_DEVIATION_OUTPUT_IDLE_TARGET_RPM_DEVIATION, (ecu_core_runtime_value_ctx_t) {
      .value = value,
      .valid = true
  });
}

error_t calcdata_engine_idle_deviation_get_node(const ecu_core_calcdata_node_t **node)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(node == NULL, err = E_PARAM);
    *node = &node_config;
  } while(0);

  return err;
}
