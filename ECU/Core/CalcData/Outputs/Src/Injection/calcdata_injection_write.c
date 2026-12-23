/*
 * calcdata_injection_write.c
 *
 *  Created on: Dec 23, 2026
 *      Author: VHEMaster
 */

#include "Injection/calcdata_injection_write.h"
#include "Injection/calcdata_injection.h"
#include "calcdata_scheduler.h"
#include "config_global.h"

typedef enum {
  CALCDATA_INJECTION_WRITE_INPUT_ALLOWED = 0,
  CALCDATA_INJECTION_WRITE_INPUT_MASS,
  CALCDATA_INJECTION_WRITE_INPUT_FINAL_PHASE,
  CALCDATA_INJECTION_WRITE_INPUT_FPS_PRESSURE,
  CALCDATA_INJECTION_WRITE_INPUT_BAROMETRIC_PRESSURE,
  CALCDATA_INJECTION_WRITE_INPUT_THROTTLE_PRESSURE,
  CALCDATA_INJECTION_WRITE_INPUT_MAP_PRESSURE,
  CALCDATA_INJECTION_WRITE_INPUT_FTS_TEMPERATURE,

  CALCDATA_INJECTION_WRITE_INPUT_MAX
}ecu_core_calcdata_injection_write_input_t;

static error_t injection_write_configure(const ecu_core_ctx_t *ctx, ecu_core_calcdata_builder_t *builder);
static void injection_write(ecu_core_ctx_t *ctx, const void *userdata);

static const ecu_core_calcdata_dependency_t dependencies[] = {
    [CALCDATA_INJECTION_WRITE_INPUT_ALLOWED] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_INJECTION_ALLOWED
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_INJECTION_WRITE_INPUT_MASS] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_INJECTION_MASS
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_INJECTION_WRITE_INPUT_FINAL_PHASE] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_INJECTION_FINAL_PHASE
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_INJECTION_WRITE_INPUT_FPS_PRESSURE] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_FPS_PRESSURE
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_INJECTION_WRITE_INPUT_BAROMETRIC_PRESSURE] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_GLOBAL,
            .global = ECU_CALCDATA_GLOBAL_READ_PARAM_BAROMETRIC_PRESSURE
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_INJECTION_WRITE_INPUT_THROTTLE_PRESSURE] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_THROTTLE_PRESSURE
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_INJECTION_WRITE_INPUT_MAP_PRESSURE] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_MAP_PRESSURE
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_INJECTION_WRITE_INPUT_FTS_TEMPERATURE] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_FTS_TEMPERATURE
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
};

static const ecu_core_calcdata_step_t step_config = {
    .scope = CALCDATA_SCOPE_BANK,
    .process = injection_write,
    .configure = injection_write_configure,
    .dependencies = dependencies,
    .dependencies_count = ITEMSOF(dependencies)
};

static const ecu_core_calcdata_node_t node_config = {
    .id = CALCDATA_INJECTION_CHILD_WRITE,
    .steps = &step_config,
    .steps_count = 1
};

static error_t injection_write_configure(const ecu_core_ctx_t *ctx, ecu_core_calcdata_builder_t *builder)
{
  ecu_core_calcdata_parameter_ref_t output = {
      .address = CALCDATA_ADDRESS_DIRECT,
      .direct.bitfield = {
          .entity = ECU_COMMON_ENTITY_TIMING,
          .type = ECU_TIMING_TYPE_INJECTION,
          .instance = ECU_TIMING_INJECTION_1,
          .read_write = ECU_COMMON_WRITE
      }
  };
  uint32_t count = ECU_TIMING_INJECTION_WRITE_PARAM_B1_END - ECU_TIMING_INJECTION_WRITE_PARAM_B1_START + 1;
  error_t err = E_OK;

  do {
    for(uint32_t i = 0; i < count; i++) {
      output.direct.bitfield.parameter = ECU_TIMING_INJECTION_WRITE_PARAM_B1_START + builder->instance->location.bank * count + i;
      err = calcdata_builder_output(builder, &output);
      BREAK_IF(err != E_OK);
    }
  } while(0);

  return err;
}

static void injection_write(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  const ecu_core_runtime_value_ctx_t *allowed = step->inputs[CALCDATA_INJECTION_WRITE_INPUT_ALLOWED].value;
  const ecu_core_runtime_value_ctx_t *mass = step->inputs[CALCDATA_INJECTION_WRITE_INPUT_MASS].value;
  const ecu_core_runtime_value_ctx_t *phase = step->inputs[CALCDATA_INJECTION_WRITE_INPUT_FINAL_PHASE].value;
  const ecu_core_runtime_value_ctx_t *pressure = step->inputs[CALCDATA_INJECTION_WRITE_INPUT_FPS_PRESSURE].value;
  const ecu_core_runtime_value_ctx_t *bps = step->inputs[CALCDATA_INJECTION_WRITE_INPUT_BAROMETRIC_PRESSURE].value;
  const ecu_core_runtime_value_ctx_t *throttle = step->inputs[CALCDATA_INJECTION_WRITE_INPUT_THROTTLE_PRESSURE].value;
  const ecu_core_runtime_value_ctx_t *map = step->inputs[CALCDATA_INJECTION_WRITE_INPUT_MAP_PRESSURE].value;
  const ecu_core_runtime_value_ctx_t *temperature = step->inputs[CALCDATA_INJECTION_WRITE_INPUT_FTS_TEMPERATURE].value;
  ecu_core_runtime_value_ctx_t *params = ctx->runtime.global.parameters_virtual[ECU_CORE_RUNTIME_PARAMS_VIRT_SOURCE_INTERNAL]
      .timings[ECU_TIMING_TYPE_INJECTION][ECU_TIMING_INJECTION_1].params[ECU_COMMON_WRITE] + step->location.bank * step->outputs_count;

  params[ECU_TIMING_INJECTION_WRITE_PARAM_B1_ALLOWED] = *allowed;
  params[ECU_TIMING_INJECTION_WRITE_PARAM_B1_INJECTION_MASS] = *mass;
  params[ECU_TIMING_INJECTION_WRITE_PARAM_B1_INJECTION_PHASE] = *phase;
  params[ECU_TIMING_INJECTION_WRITE_PARAM_B1_FUEL_PRESSURE] = *pressure;
  params[ECU_TIMING_INJECTION_WRITE_PARAM_B1_BAROMETRIC_PRESSURE] = *bps;
  params[ECU_TIMING_INJECTION_WRITE_PARAM_B1_THROTTLE_PRESSURE] = *throttle;
  params[ECU_TIMING_INJECTION_WRITE_PARAM_B1_MANIFOLD_PRESSURE] = *map;
  params[ECU_TIMING_INJECTION_WRITE_PARAM_B1_FUEL_TEMPERATURE] = *temperature;
}

error_t calcdata_injection_write_get_node(const ecu_core_calcdata_node_t **node)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(node == NULL, err = E_PARAM);
    *node = &node_config;
  } while(0);

  return err;
}
