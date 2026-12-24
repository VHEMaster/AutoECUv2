/*
 * calcdata_injection_warmup.c
 *
 *  Created on: Dec 23, 2026
 *      Author: VHEMaster
 */

#include "Injection/calcdata_injection_warmup.h"
#include "Injection/calcdata_injection.h"
#include "calcdata_scheduler.h"
#include "config_global.h"

typedef enum {
  CALCDATA_INJECTION_WARMUP_INPUT_IDLE_FLAG = 0,
  CALCDATA_INJECTION_WARMUP_INPUT_WARMUP_IDLE_INJ_CORR,

  CALCDATA_INJECTION_WARMUP_INPUT_MAX
}ecu_core_calcdata_injection_warmup_input_t;

typedef enum {
  CALCDATA_INJECTION_WARMUP_OUTPUT_WARMUP = 0,

  CALCDATA_INJECTION_WARMUP_OUTPUT_MAX
}ecu_core_calcdata_injection_warmup_output_t;

static void fuel_warmup(ecu_core_ctx_t *ctx, const void *userdata);

static const ecu_core_calcdata_dependency_t dependencies[] = {
    [CALCDATA_INJECTION_WARMUP_INPUT_IDLE_FLAG] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_GLOBAL,
            .global = ECU_CALCDATA_GLOBAL_READ_PARAM_IDLE_FLAG
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_INJECTION_WARMUP_INPUT_WARMUP_IDLE_INJ_CORR] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_WARMUP_IDLE_INJ_CORR
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
};

static const ecu_core_calcdata_parameter_ref_t outputs[] = {
    [CALCDATA_INJECTION_WARMUP_OUTPUT_WARMUP] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_INJECTION_WARMUP
        }
    },
};

static const ecu_core_calcdata_step_t step_config = {
    .scope = CALCDATA_SCOPE_BANK,
    .process = fuel_warmup,
    .dependencies = dependencies,
    .dependencies_count = ITEMSOF(dependencies),
    .outputs = outputs,
    .outputs_count = ITEMSOF(outputs)
};

static const ecu_core_calcdata_node_t node_config = {
    .id = CALCDATA_INJECTION_CHILD_WARMUP,
    .steps = &step_config,
    .steps_count = 1
};

static void fuel_warmup(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  const ecu_core_runtime_value_ctx_t *idle = step->inputs[CALCDATA_INJECTION_WARMUP_INPUT_IDLE_FLAG].value;
  const ecu_core_runtime_value_ctx_t *correction = step->inputs[CALCDATA_INJECTION_WARMUP_INPUT_WARMUP_IDLE_INJ_CORR].value;
  calcdata_step_publish(ctx, step, CALCDATA_INJECTION_WARMUP_OUTPUT_WARMUP, (ecu_core_runtime_value_ctx_t) {
      .value = ecu_get_value_safe(idle, 0) ? 1.0f + correction->value : 1.0f,
      .valid = idle->valid && (!idle->value || correction->valid)
  });
}

error_t calcdata_injection_warmup_get_node(const ecu_core_calcdata_node_t **node)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(node == NULL, err = E_PARAM);
    *node = &node_config;
  } while(0);

  return err;
}
