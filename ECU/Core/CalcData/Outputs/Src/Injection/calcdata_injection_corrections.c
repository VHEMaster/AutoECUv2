/*
 * calcdata_injection_corrections.c
 *
 *  Created on: Dec 24, 2026
 *      Author: VHEMaster
 */

#include "Injection/calcdata_injection_corrections.h"
#include "Injection/calcdata_injection.h"
#include "calcdata_scheduler.h"
#include "config_global.h"

typedef enum {
  CALCDATA_INJECTION_CORRECTIONS_STEP_AFTERSTART = 0,
  CALCDATA_INJECTION_CORRECTIONS_STEP_WARMUP,
  CALCDATA_INJECTION_CORRECTIONS_STEP_LAMBDA_BANK,
  CALCDATA_INJECTION_CORRECTIONS_STEP_LAMBDA_CYLINDER
}ecu_core_calcdata_injection_corrections_step_t;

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

static const ecu_core_calcdata_dependency_t afterstart_dependencies[] = {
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

static const ecu_core_calcdata_parameter_ref_t afterstart_outputs[] = {
    [CALCDATA_INJECTION_AFTERSTART_OUTPUT_AFTERSTART] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_INJECTION_AFTERSTART
        }
    },
};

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

static const ecu_core_calcdata_dependency_t warmup_dependencies[] = {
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

static const ecu_core_calcdata_parameter_ref_t warmup_outputs[] = {
    [CALCDATA_INJECTION_WARMUP_OUTPUT_WARMUP] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_INJECTION_WARMUP
        }
    },
};

typedef enum {
  CALCDATA_INJECTION_LAMBDA_OUTPUT_TRIM = 0
}ecu_core_calcdata_injection_lambda_output_t;

static void fuel_lambda_trim(ecu_core_ctx_t *ctx, const void *userdata);

static const ecu_core_calcdata_parameter_ref_t lambda_bank_outputs[] = {
    [CALCDATA_INJECTION_LAMBDA_OUTPUT_TRIM] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_LAMBDA_TRIM
        }
    }
};

static const ecu_core_calcdata_parameter_ref_t lambda_cylinder_outputs[] = {
    [CALCDATA_INJECTION_LAMBDA_OUTPUT_TRIM] = {
        .address = CALCDATA_ADDRESS_CYLINDER,
        .cylinder = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_CYLINDER,
            .parameter = ECU_CALCDATA_CYLINDER_READ_PARAM_LAMBDA_TRIM
        }
    }
};

static const ecu_core_calcdata_step_t steps[] = {
    {
        .id = CALCDATA_INJECTION_CORRECTIONS_STEP_AFTERSTART,
        .scope = CALCDATA_SCOPE_BANK,
        .process = fuel_afterstart,
        .dependencies = afterstart_dependencies,
        .dependencies_count = ITEMSOF(afterstart_dependencies),
        .outputs = afterstart_outputs,
        .outputs_count = ITEMSOF(afterstart_outputs)
    },
    {
        .id = CALCDATA_INJECTION_CORRECTIONS_STEP_WARMUP,
        .scope = CALCDATA_SCOPE_BANK,
        .process = fuel_warmup,
        .dependencies = warmup_dependencies,
        .dependencies_count = ITEMSOF(warmup_dependencies),
        .outputs = warmup_outputs,
        .outputs_count = ITEMSOF(warmup_outputs)
    },
    {
        .id = CALCDATA_INJECTION_CORRECTIONS_STEP_LAMBDA_BANK,
        .scope = CALCDATA_SCOPE_BANK,
        .process = fuel_lambda_trim,
        .outputs = lambda_bank_outputs,
        .outputs_count = ITEMSOF(lambda_bank_outputs)
    },
    {
        .id = CALCDATA_INJECTION_CORRECTIONS_STEP_LAMBDA_CYLINDER,
        .scope = CALCDATA_SCOPE_CYLINDER,
        .process = fuel_lambda_trim,
        .outputs = lambda_cylinder_outputs,
        .outputs_count = ITEMSOF(lambda_cylinder_outputs)
    }
};

static const ecu_core_calcdata_node_t node_config = {
    .id = CALCDATA_INJECTION_CHILD_CORRECTIONS,
    .steps = steps,
    .steps_count = ITEMSOF(steps)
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

static void fuel_lambda_trim(ecu_core_ctx_t *ctx, const void *userdata)
{
  // No internal feedback until the lambda controller supplies a correction.
  calcdata_step_publish(ctx, userdata, CALCDATA_INJECTION_LAMBDA_OUTPUT_TRIM, (ecu_core_runtime_value_ctx_t) {
      .value = 0.0f,
      .valid = false
  });
}

error_t calcdata_injection_corrections_get_node(const ecu_core_calcdata_node_t **node)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(node == NULL, err = E_PARAM);
    *node = &node_config;
  } while(0);

  return err;
}
