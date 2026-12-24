/*
 * calcdata_injection_phase.c
 *
 *  Created on: Dec 23, 2026
 *      Author: VHEMaster
 */

#include "Injection/calcdata_injection_phase.h"
#include "Injection/calcdata_injection.h"
#include "calcdata_scheduler.h"
#include "config_global.h"

typedef enum {
  CALCDATA_INJECTION_PHASE_INPUT_RUNUP_FACTOR = 0,
  CALCDATA_INJECTION_PHASE_INPUT_STARTUP_INJECTION_PHASE,
  CALCDATA_INJECTION_PHASE_INPUT_PHASE,

  CALCDATA_INJECTION_PHASE_INPUT_MAX
}ecu_core_calcdata_injection_phase_input_t;

typedef enum {
  CALCDATA_INJECTION_PHASE_OUTPUT_FINAL_PHASE = 0,

  CALCDATA_INJECTION_PHASE_OUTPUT_MAX
}ecu_core_calcdata_injection_phase_output_t;

static void fuel_phase(ecu_core_ctx_t *ctx, const void *userdata);

static const ecu_core_calcdata_dependency_t dependencies[] = {
    [CALCDATA_INJECTION_PHASE_INPUT_RUNUP_FACTOR] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_INJECTION_RUNUP_FACTOR
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_INJECTION_PHASE_INPUT_STARTUP_INJECTION_PHASE] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_STARTUP_INJECTION_PHASE
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_INJECTION_PHASE_INPUT_PHASE] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_INJECTION_PHASE
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
};

static const ecu_core_calcdata_parameter_ref_t outputs[] = {
    [CALCDATA_INJECTION_PHASE_OUTPUT_FINAL_PHASE] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_INJECTION_FINAL_PHASE
        }
    },
};

static const ecu_core_calcdata_step_t step_config = {
    .scope = CALCDATA_SCOPE_BANK,
    .process = fuel_phase,
    .dependencies = dependencies,
    .dependencies_count = ITEMSOF(dependencies),
    .outputs = outputs,
    .outputs_count = ITEMSOF(outputs)
};

static const ecu_core_calcdata_node_t node_config = {
    .id = CALCDATA_INJECTION_CHILD_PHASE,
    .steps = &step_config,
    .steps_count = 1
};

static void fuel_phase(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  const ecu_core_runtime_value_ctx_t *factor = step->inputs[CALCDATA_INJECTION_PHASE_INPUT_RUNUP_FACTOR].value;
  const ecu_core_runtime_value_ctx_t *startup = step->inputs[CALCDATA_INJECTION_PHASE_INPUT_STARTUP_INJECTION_PHASE].value;
  const ecu_core_runtime_value_ctx_t *running = step->inputs[CALCDATA_INJECTION_PHASE_INPUT_PHASE].value;
  ecu_core_runtime_value_ctx_t result = *startup;

  if(factor->value >= 1.0f) {
    result = *running;
  } else if(factor->value > 0.0f) {
    result.value = BLEND(startup->value, running->value, factor->value);
    result.valid &= running->valid;
  }
  result.valid &= factor->valid;
  calcdata_step_publish(ctx, step, CALCDATA_INJECTION_PHASE_OUTPUT_FINAL_PHASE, result);
}

error_t calcdata_injection_phase_get_node(const ecu_core_calcdata_node_t **node)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(node == NULL, err = E_PARAM);
    *node = &node_config;
  } while(0);

  return err;
}
