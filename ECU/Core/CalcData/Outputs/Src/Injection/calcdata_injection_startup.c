/*
 * calcdata_injection_startup.c
 *
 *  Created on: Dec 23, 2026
 *      Author: VHEMaster
 */

#include "Injection/calcdata_injection_startup.h"
#include "Injection/calcdata_injection.h"
#include "calcdata_scheduler.h"
#include "config_global.h"

typedef enum {
  CALCDATA_INJECTION_STARTUP_INPUT_STARTUP_REVS = 0,
  CALCDATA_INJECTION_STARTUP_INPUT_STARTUP_LARGE_INJ_CHARGE,
  CALCDATA_INJECTION_STARTUP_INPUT_STARTUP_SMALL_INJ_CHARGE,
  CALCDATA_INJECTION_STARTUP_INPUT_STARTUP_POS_INJ_INFLUENCE,

  CALCDATA_INJECTION_STARTUP_INPUT_MAX
}ecu_core_calcdata_injection_startup_input_t;

typedef enum {
  CALCDATA_INJECTION_STARTUP_OUTPUT_STARTUP_MASS = 0,

  CALCDATA_INJECTION_STARTUP_OUTPUT_MAX
}ecu_core_calcdata_injection_startup_output_t;

static void fuel_startup(ecu_core_ctx_t *ctx, const void *userdata);

static const ecu_core_calcdata_dependency_t dependencies[] = {
    [CALCDATA_INJECTION_STARTUP_INPUT_STARTUP_REVS] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_GLOBAL,
            .global = ECU_CALCDATA_GLOBAL_READ_PARAM_STARTUP_REVS
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_INJECTION_STARTUP_INPUT_STARTUP_LARGE_INJ_CHARGE] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_STARTUP_LARGE_INJ_CHARGE
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_INJECTION_STARTUP_INPUT_STARTUP_SMALL_INJ_CHARGE] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_STARTUP_SMALL_INJ_CHARGE
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_INJECTION_STARTUP_INPUT_STARTUP_POS_INJ_INFLUENCE] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_STARTUP_POS_INJ_INFLUENCE
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
};

static const ecu_core_calcdata_parameter_ref_t outputs[] = {
    [CALCDATA_INJECTION_STARTUP_OUTPUT_STARTUP_MASS] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_INJECTION_STARTUP_MASS
        }
    },
};

static const ecu_core_calcdata_step_t step_config = {
    .scope = CALCDATA_SCOPE_BANK,
    .process = fuel_startup,
    .dependencies = dependencies,
    .dependencies_count = ITEMSOF(dependencies),
    .outputs = outputs,
    .outputs_count = ITEMSOF(outputs)
};

static const ecu_core_calcdata_node_t node_config = {
    .id = CALCDATA_INJECTION_CHILD_STARTUP,
    .steps = &step_config,
    .steps_count = 1
};

static void fuel_startup(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  const ecu_core_runtime_value_ctx_t *count = step->inputs[CALCDATA_INJECTION_STARTUP_INPUT_STARTUP_REVS].value;
  const ecu_core_runtime_value_ctx_t *large = step->inputs[CALCDATA_INJECTION_STARTUP_INPUT_STARTUP_LARGE_INJ_CHARGE].value;
  const ecu_core_runtime_value_ctx_t *small = step->inputs[CALCDATA_INJECTION_STARTUP_INPUT_STARTUP_SMALL_INJ_CHARGE].value;
  const ecu_core_runtime_value_ctx_t *position = step->inputs[CALCDATA_INJECTION_STARTUP_INPUT_STARTUP_POS_INJ_INFLUENCE].value;
  const ecu_config_calcdata_setup_t *setup = &ctx->calibration->calcdata.setup;
  float delta = count->value - setup->startup_large_revs;
  float mass = large->value;
  bool valid = large->valid;

  if(delta >= setup->startup_large_to_small_trans_revs) {
    valid = small->valid;
    mass = small->value;
  } else if(delta >= 0.0f) {
    valid &= small->valid;
    mass = BLEND(large->value, small->value, delta / setup->startup_large_to_small_trans_revs);
  }
  if(position->valid) {
    mass *= position->value;
  }
  calcdata_step_publish(ctx, step, CALCDATA_INJECTION_STARTUP_OUTPUT_STARTUP_MASS, (ecu_core_runtime_value_ctx_t) {
      .value = mass,
      .valid = count->valid && valid
  });
}

error_t calcdata_injection_startup_get_node(const ecu_core_calcdata_node_t **node)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(node == NULL, err = E_PARAM);
    *node = &node_config;
  } while(0);

  return err;
}
