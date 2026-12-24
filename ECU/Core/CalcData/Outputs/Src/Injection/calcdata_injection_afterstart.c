/*
 * calcdata_injection_afterstart.c
 *
 *  Created on: Dec 23, 2026
 *      Author: VHEMaster
 */

#include "Injection/calcdata_injection_afterstart.h"
#include "Injection/calcdata_injection.h"
#include "calcdata_scheduler.h"
#include "config_global.h"

typedef enum {
  CALCDATA_INJECTION_AFTERSTART_INPUT_RUNNED_TIME_OVERALL = 0,
  CALCDATA_INJECTION_AFTERSTART_INPUT_STARTUP_COLD_INJ_TIME,
  CALCDATA_INJECTION_AFTERSTART_INPUT_STARTUP_COLD_INJ_CORR,

  CALCDATA_INJECTION_AFTERSTART_INPUT_MAX
}ecu_core_calcdata_injection_afterstart_input_t;

typedef enum {
  CALCDATA_INJECTION_AFTERSTART_OUTPUT_AFTERSTART = 0,

  CALCDATA_INJECTION_AFTERSTART_OUTPUT_MAX
}ecu_core_calcdata_injection_afterstart_output_t;

static void fuel_afterstart(ecu_core_ctx_t *ctx, const void *userdata);

static const ecu_core_calcdata_dependency_t dependencies[] = {
    [CALCDATA_INJECTION_AFTERSTART_INPUT_RUNNED_TIME_OVERALL] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_GLOBAL,
            .global = ECU_CALCDATA_GLOBAL_READ_PARAM_RUNNED_TIME_OVERALL
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_INJECTION_AFTERSTART_INPUT_STARTUP_COLD_INJ_TIME] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_STARTUP_COLD_INJ_TIME
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_INJECTION_AFTERSTART_INPUT_STARTUP_COLD_INJ_CORR] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_STARTUP_COLD_INJ_CORR
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
};

static const ecu_core_calcdata_parameter_ref_t outputs[] = {
    [CALCDATA_INJECTION_AFTERSTART_OUTPUT_AFTERSTART] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_INJECTION_AFTERSTART
        }
    },
};

static const ecu_core_calcdata_step_t step_config = {
    .scope = CALCDATA_SCOPE_BANK,
    .process = fuel_afterstart,
    .dependencies = dependencies,
    .dependencies_count = ITEMSOF(dependencies),
    .outputs = outputs,
    .outputs_count = ITEMSOF(outputs)
};

static const ecu_core_calcdata_node_t node_config = {
    .id = CALCDATA_INJECTION_CHILD_AFTERSTART,
    .steps = &step_config,
    .steps_count = 1
};

static void fuel_afterstart(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  const ecu_core_runtime_value_ctx_t *total = step->inputs[CALCDATA_INJECTION_AFTERSTART_INPUT_RUNNED_TIME_OVERALL].value;
  const ecu_core_runtime_value_ctx_t *duration = step->inputs[CALCDATA_INJECTION_AFTERSTART_INPUT_STARTUP_COLD_INJ_TIME].value;
  const ecu_core_runtime_value_ctx_t *correction = step->inputs[CALCDATA_INJECTION_AFTERSTART_INPUT_STARTUP_COLD_INJ_CORR].value;
  float factor = 1.0f;
  bool valid = duration->valid && total->valid;

  if(duration->value > 0.0f && total->value < duration->value) {
    valid &= correction->valid;
    factor += correction->value * (1.0f - total->value / duration->value);
  }
  calcdata_step_publish(ctx, step, CALCDATA_INJECTION_AFTERSTART_OUTPUT_AFTERSTART, (ecu_core_runtime_value_ctx_t) {
      .value = factor,
      .valid = valid
  });
}

error_t calcdata_injection_afterstart_get_node(const ecu_core_calcdata_node_t **node)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(node == NULL, err = E_PARAM);
    *node = &node_config;
  } while(0);

  return err;
}
