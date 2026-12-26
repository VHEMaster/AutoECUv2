/*
 * calcdata_ignition_write.c
 *
 *  Created on: Dec 23, 2026
 *      Author: VHEMaster
 */

#include "Ignition/calcdata_ignition_write.h"
#include "Ignition/calcdata_ignition.h"
#include "calcdata_scheduler.h"
#include "config_global.h"

typedef enum {
  CALCDATA_IGNITION_WRITE_INPUT_ADVANCE = 0,

  CALCDATA_IGNITION_WRITE_INPUT_ALLOWED,
  CALCDATA_IGNITION_WRITE_INPUT_MAX
}ecu_core_calcdata_ignition_write_input_t;

static error_t ignition_write_configure(const ecu_core_ctx_t *ctx, ecu_core_calcdata_builder_t *builder);
static void ignition_write(ecu_core_ctx_t *ctx, const void *userdata);

static const ecu_core_calcdata_dependency_t dependencies[] = {
    [CALCDATA_IGNITION_WRITE_INPUT_ADVANCE] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_IGNITION_ADVANCE
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_IGNITION_WRITE_INPUT_ALLOWED] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_IGNITION_ALLOWED
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
};

typedef enum {
  CALCDATA_IGNITION_WRITE_STEP_ALLOWED = 0,
  CALCDATA_IGNITION_WRITE_STEP_WRITE,
  CALCDATA_IGNITION_WRITE_STEP_CYLINDER
}ecu_core_calcdata_ignition_write_step_t;

typedef enum {
  CALCDATA_IGNITION_WRITE_OUTPUT_ALLOWED = 0
}ecu_core_calcdata_ignition_write_output_t;

static void ignition_allowed(ecu_core_ctx_t *ctx, const void *userdata);

static const ecu_core_calcdata_parameter_ref_t outputs[] = {
    [CALCDATA_IGNITION_WRITE_OUTPUT_ALLOWED] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_IGNITION_ALLOWED
        }
    }
};

typedef enum {
  CALCDATA_IGNITION_CYLINDER_WRITE_INPUT_IGNITION_ADVANCE_ADDITIVE = 0
}ecu_core_calcdata_ignition_cylinder_write_input_t;

static const ecu_core_calcdata_dependency_t cylinder_write_dependencies[] = {
    [CALCDATA_IGNITION_CYLINDER_WRITE_INPUT_IGNITION_ADVANCE_ADDITIVE] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_CYLINDER,
            .cylinder = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_CYLINDER,
                .parameter = ECU_CALCDATA_CYLINDER_READ_PARAM_IGNITION_ADVANCE_ADDITIVE
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
};

static error_t ignition_cylinder_write_configure(const ecu_core_ctx_t *ctx, ecu_core_calcdata_builder_t *builder)
{
  ecu_core_calcdata_parameter_ref_t output = {
      .address = CALCDATA_ADDRESS_DIRECT,
      .direct.bitfield = {
          .entity = ECU_COMMON_ENTITY_TIMING,
          .type = ECU_TIMING_TYPE_IGNITION,
          .instance = ECU_TIMING_IGNITION_1,
          .read_write = ECU_COMMON_WRITE,
          .parameter = ECU_TIMING_IGNITION_WRITE_PARAM_CY1_ADVANCE_ADDITIVE + builder->instance->location.cylinder
      }
  };

  return calcdata_builder_output(builder, &output);
}

static void ignition_cylinder_write(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  ecu_core_runtime_value_ctx_t *params = ctx->runtime.global.parameters_virtual[ECU_CORE_RUNTIME_PARAMS_VIRT_SOURCE_INTERNAL]
      .timings[ECU_TIMING_TYPE_IGNITION][ECU_TIMING_IGNITION_1].params[ECU_COMMON_WRITE];

  params[ECU_TIMING_IGNITION_WRITE_PARAM_CY1_ADVANCE_ADDITIVE + step->location.cylinder] =
      *step->inputs[CALCDATA_IGNITION_CYLINDER_WRITE_INPUT_IGNITION_ADVANCE_ADDITIVE].value;
}

static const ecu_core_calcdata_step_t steps[] = {
    {
        .id = CALCDATA_IGNITION_WRITE_STEP_ALLOWED,
        .scope = CALCDATA_SCOPE_BANK,
        .process = ignition_allowed,
        .dependencies = dependencies,
        .dependencies_count = CALCDATA_IGNITION_WRITE_INPUT_ALLOWED,
        .outputs = outputs,
        .outputs_count = ITEMSOF(outputs)
    },
    {
        .id = CALCDATA_IGNITION_WRITE_STEP_WRITE,
        .scope = CALCDATA_SCOPE_BANK,
        .process = ignition_write,
        .configure = ignition_write_configure,
        .dependencies = dependencies,
        .dependencies_count = ITEMSOF(dependencies)
    },
    {
        .id = CALCDATA_IGNITION_WRITE_STEP_CYLINDER,
        .scope = CALCDATA_SCOPE_CYLINDER,
        .process = ignition_cylinder_write,
        .configure = ignition_cylinder_write_configure,
        .dependencies = cylinder_write_dependencies,
        .dependencies_count = ITEMSOF(cylinder_write_dependencies)
    }
};

static const ecu_core_calcdata_node_t node_config = {
    .id = CALCDATA_IGNITION_CHILD_WRITE,
    .steps = steps,
    .steps_count = ITEMSOF(steps)
};

static error_t ignition_write_configure(const ecu_core_ctx_t *ctx, ecu_core_calcdata_builder_t *builder)
{
  ecu_core_calcdata_parameter_ref_t output = {
      .address = CALCDATA_ADDRESS_DIRECT,
      .direct.bitfield = {
          .entity = ECU_COMMON_ENTITY_TIMING,
          .type = ECU_TIMING_TYPE_IGNITION,
          .instance = ECU_TIMING_IGNITION_1,
          .read_write = ECU_COMMON_WRITE
      }
  };
  uint32_t count = ECU_TIMING_IGNITION_WRITE_PARAM_B1_END - ECU_TIMING_IGNITION_WRITE_PARAM_B1_START + 1;
  error_t err = E_OK;

  do {
    for(uint32_t i = 0; i < count; i++) {
      output.direct.bitfield.parameter = ECU_TIMING_IGNITION_WRITE_PARAM_B1_START + builder->instance->location.bank * count + i;
      err = calcdata_builder_output(builder, &output);
      BREAK_IF(err != E_OK);
    }
  } while(0);

  return err;
}

static void ignition_allowed(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  const ecu_core_runtime_value_ctx_t *advance = step->inputs[CALCDATA_IGNITION_WRITE_INPUT_ADVANCE].value;

  calcdata_step_publish(ctx, step, CALCDATA_IGNITION_WRITE_OUTPUT_ALLOWED, (ecu_core_runtime_value_ctx_t) {
      .value = advance->valid,
      .valid = true
  });
}

static void ignition_write(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  const ecu_core_runtime_value_ctx_t *advance = step->inputs[CALCDATA_IGNITION_WRITE_INPUT_ADVANCE].value;
  ecu_core_runtime_value_ctx_t *params = ctx->runtime.global.parameters_virtual[ECU_CORE_RUNTIME_PARAMS_VIRT_SOURCE_INTERNAL]
      .timings[ECU_TIMING_TYPE_IGNITION][ECU_TIMING_IGNITION_1].params[ECU_COMMON_WRITE] + step->location.bank * step->outputs_count;

  params[ECU_TIMING_IGNITION_WRITE_PARAM_B1_ALLOWED] = *step->inputs[CALCDATA_IGNITION_WRITE_INPUT_ALLOWED].value;
  params[ECU_TIMING_IGNITION_WRITE_PARAM_B1_ADVANCE] = *advance;
}

error_t calcdata_ignition_write_get_node(const ecu_core_calcdata_node_t **node)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(node == NULL, err = E_PARAM);
    *node = &node_config;
  } while(0);

  return err;
}
