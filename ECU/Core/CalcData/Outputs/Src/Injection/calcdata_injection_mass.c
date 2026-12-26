/*
 * calcdata_injection_mass.c
 *
 *  Created on: Dec 23, 2026
 *      Author: VHEMaster
 */

#include "Injection/calcdata_injection_mass.h"
#include "Injection/calcdata_injection.h"
#include "calcdata_scheduler.h"
#include "config_global.h"

typedef enum {
  CALCDATA_INJECTION_MASS_INPUT_RUNUP_FLAG = 0,
  CALCDATA_INJECTION_MASS_INPUT_STARTUP_MASS,
  CALCDATA_INJECTION_MASS_INPUT_BASE_MASS,
  CALCDATA_INJECTION_MASS_INPUT_AFTERSTART,
  CALCDATA_INJECTION_MASS_INPUT_WARMUP,
  CALCDATA_INJECTION_MASS_INPUT_STARTUP_SMALL_INJ_CHARGE,
  CALCDATA_INJECTION_MASS_INPUT_RUNNING_TIME_CURRENT,
  CALCDATA_INJECTION_MASS_INPUT_STARTUP_RUNUP_INJ_DURATION,
  CALCDATA_INJECTION_MASS_INPUT_FUEL_TRIM,
  CALCDATA_INJECTION_MASS_INPUT_LAMBDA_TRIM,

  CALCDATA_INJECTION_MASS_INPUT_MAX
}ecu_core_calcdata_injection_mass_input_t;

typedef enum {
  CALCDATA_INJECTION_MASS_OUTPUT_MASS = 0,
  CALCDATA_INJECTION_MASS_OUTPUT_RUNUP_FACTOR,

  CALCDATA_INJECTION_MASS_OUTPUT_MAX
}ecu_core_calcdata_injection_mass_output_t;

static void fuel_mass(ecu_core_ctx_t *ctx, const void *userdata);

static const ecu_core_calcdata_dependency_t dependencies[] = {
    [CALCDATA_INJECTION_MASS_INPUT_RUNUP_FLAG] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_GLOBAL,
            .global = ECU_CALCDATA_GLOBAL_READ_PARAM_RUNUP_FLAG
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_INJECTION_MASS_INPUT_STARTUP_MASS] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_INJECTION_STARTUP_MASS
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_INJECTION_MASS_INPUT_BASE_MASS] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_INJECTION_BASE_MASS
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_INJECTION_MASS_INPUT_AFTERSTART] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_INJECTION_AFTERSTART
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_INJECTION_MASS_INPUT_WARMUP] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_INJECTION_WARMUP
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_INJECTION_MASS_INPUT_STARTUP_SMALL_INJ_CHARGE] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_STARTUP_SMALL_INJ_CHARGE
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_INJECTION_MASS_INPUT_RUNNING_TIME_CURRENT] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_GLOBAL,
            .global = ECU_CALCDATA_GLOBAL_READ_PARAM_RUNNING_TIME_CURRENT
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_INJECTION_MASS_INPUT_STARTUP_RUNUP_INJ_DURATION] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_STARTUP_RUNUP_INJ_DURATION
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_INJECTION_MASS_INPUT_FUEL_TRIM] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_FUEL_TRIM
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_INJECTION_MASS_INPUT_LAMBDA_TRIM] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_LAMBDA_TRIM
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
};

static const ecu_core_calcdata_parameter_ref_t outputs[] = {
    [CALCDATA_INJECTION_MASS_OUTPUT_MASS] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_INJECTION_MASS
        }
    },
    [CALCDATA_INJECTION_MASS_OUTPUT_RUNUP_FACTOR] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_INJECTION_RUNUP_FACTOR
        }
    },
};

static const ecu_core_calcdata_step_t step_config = {
    .scope = CALCDATA_SCOPE_BANK,
    .process = fuel_mass,
    .dependencies = dependencies,
    .dependencies_count = ITEMSOF(dependencies),
    .outputs = outputs,
    .outputs_count = ITEMSOF(outputs)
};

static const ecu_core_calcdata_node_t node_config = {
    .id = CALCDATA_INJECTION_CHILD_MASS,
    .steps = &step_config,
    .steps_count = 1
};

static void fuel_mass(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  const ecu_core_runtime_value_ctx_t *fuel_trim = step->inputs[CALCDATA_INJECTION_MASS_INPUT_FUEL_TRIM].value;
  const ecu_core_runtime_value_ctx_t *lambda_trim = step->inputs[CALCDATA_INJECTION_MASS_INPUT_LAMBDA_TRIM].value;
  const ecu_core_runtime_value_ctx_t *runup = step->inputs[CALCDATA_INJECTION_MASS_INPUT_RUNUP_FLAG].value;
  const ecu_core_runtime_value_ctx_t *startup = step->inputs[CALCDATA_INJECTION_MASS_INPUT_STARTUP_MASS].value;
  const ecu_core_runtime_value_ctx_t *base = step->inputs[CALCDATA_INJECTION_MASS_INPUT_BASE_MASS].value;
  const ecu_core_runtime_value_ctx_t *cold = step->inputs[CALCDATA_INJECTION_MASS_INPUT_AFTERSTART].value;
  const ecu_core_runtime_value_ctx_t *warm = step->inputs[CALCDATA_INJECTION_MASS_INPUT_WARMUP].value;
  const ecu_core_runtime_value_ctx_t *small = step->inputs[CALCDATA_INJECTION_MASS_INPUT_STARTUP_SMALL_INJ_CHARGE].value;
  const ecu_core_runtime_value_ctx_t *elapsed = step->inputs[CALCDATA_INJECTION_MASS_INPUT_RUNNING_TIME_CURRENT].value;
  const ecu_core_runtime_value_ctx_t *duration = step->inputs[CALCDATA_INJECTION_MASS_INPUT_STARTUP_RUNUP_INJ_DURATION].value;
  float mass = startup->value;
  float factor = 0.0f;
  bool valid = startup->valid;
  ecu_core_runtime_value_ctx_t result;

  if(ecu_get_value_safe(runup, 0)) {
    valid = base->valid && cold->valid && warm->valid;
    mass = base->value * cold->value * warm->value;
    factor = 1.0f;
    if(small->valid && duration->valid && elapsed->valid && mass < small->value && duration->value > 0.0f && elapsed->value < duration->value) {
      factor = elapsed->value / duration->value;
      mass = BLEND(small->value, mass, factor);
    }
  }
  mass *= calcdata_injection_trim_factor(fuel_trim) * calcdata_injection_trim_factor(lambda_trim);
  result = ctx->calibration->calcdata.setup.injection_mass_failsafe;
  if(runup->valid && valid && mass > 0.0f) {
    result.value = mass;
    result.valid = true;
  }
  calcdata_step_publish(ctx, step, CALCDATA_INJECTION_MASS_OUTPUT_MASS, result);
  calcdata_step_publish(ctx, step, CALCDATA_INJECTION_MASS_OUTPUT_RUNUP_FACTOR, (ecu_core_runtime_value_ctx_t) {
      .value = factor,
      .valid = true
  });
}

error_t calcdata_injection_mass_get_node(const ecu_core_calcdata_node_t **node)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(node == NULL, err = E_PARAM);
    *node = &node_config;
  } while(0);

  return err;
}
