/*
 * calcdata_injection_base.c
 *
 *  Created on: Dec 23, 2026
 *      Author: VHEMaster
 */

#include "Injection/calcdata_injection_base.h"
#include "Injection/calcdata_injection.h"
#include "calcdata_scheduler.h"
#include "config_global.h"

typedef enum {
  CALCDATA_INJECTION_BASE_INPUT_CYCLE_CHARGE = 0,
  CALCDATA_INJECTION_BASE_INPUT_AIR_TO_FUEL_RATIO,

  CALCDATA_INJECTION_BASE_INPUT_MAX
}ecu_core_calcdata_injection_base_input_t;

typedef enum {
  CALCDATA_INJECTION_BASE_OUTPUT_BASE_MASS = 0,

  CALCDATA_INJECTION_BASE_OUTPUT_MAX
}ecu_core_calcdata_injection_base_output_t;

static void fuel_base(ecu_core_ctx_t *ctx, const void *userdata);

static const ecu_core_calcdata_dependency_t dependencies[] = {
    [CALCDATA_INJECTION_BASE_INPUT_CYCLE_CHARGE] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_CYCLE_CHARGE
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_INJECTION_BASE_INPUT_AIR_TO_FUEL_RATIO] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_AIR_TO_FUEL_RATIO
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
};

static const ecu_core_calcdata_parameter_ref_t outputs[] = {
    [CALCDATA_INJECTION_BASE_OUTPUT_BASE_MASS] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_INJECTION_BASE_MASS
        }
    },
};

static const ecu_core_calcdata_step_t step_config = {
    .scope = CALCDATA_SCOPE_BANK,
    .process = fuel_base,
    .dependencies = dependencies,
    .dependencies_count = ITEMSOF(dependencies),
    .outputs = outputs,
    .outputs_count = ITEMSOF(outputs)
};

static const ecu_core_calcdata_node_t node_config = {
    .id = CALCDATA_INJECTION_CHILD_BASE,
    .steps = &step_config,
    .steps_count = 1
};

static void fuel_base(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  const ecu_core_runtime_value_ctx_t *charge = step->inputs[CALCDATA_INJECTION_BASE_INPUT_CYCLE_CHARGE].value;
  const ecu_core_runtime_value_ctx_t *afr = step->inputs[CALCDATA_INJECTION_BASE_INPUT_AIR_TO_FUEL_RATIO].value;
  float mass = 0.0f;

  if(charge->valid && afr->valid && afr->value > 0.0f) {
    mass = charge->value / afr->value;
  }
  calcdata_step_publish(ctx, step, CALCDATA_INJECTION_BASE_OUTPUT_BASE_MASS, (ecu_core_runtime_value_ctx_t) {
      .value = mass,
      .valid = mass > 0.0f
  });
}

error_t calcdata_injection_base_get_node(const ecu_core_calcdata_node_t **node)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(node == NULL, err = E_PARAM);
    *node = &node_config;
  } while(0);

  return err;
}
