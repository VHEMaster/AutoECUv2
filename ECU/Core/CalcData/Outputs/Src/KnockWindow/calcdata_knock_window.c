/*
 * calcdata_knock_window.c
 *
 *  Created on: Dec 23, 2026
 *      Author: VHEMaster
 */

#include "KnockWindow/calcdata_knock_window.h"
#include "calcdata_scheduler.h"
#include "config_adaptation.h"
#include "config_global.h"

typedef enum {
  CALCDATA_KNOCK_WINDOW_INPUT_START = 0,
  CALCDATA_KNOCK_WINDOW_INPUT_END,

  CALCDATA_KNOCK_WINDOW_INPUT_ALLOWED,
  CALCDATA_KNOCK_WINDOW_INPUT_MAX
}ecu_core_calcdata_knock_window_input_t;

static error_t knockwindow_write_configure(const ecu_core_ctx_t *ctx, ecu_core_calcdata_builder_t *builder);
static void knockwindow_write(ecu_core_ctx_t *ctx, const void *userdata);

static const ecu_core_calcdata_dependency_t dependencies[] = {
    [CALCDATA_KNOCK_WINDOW_INPUT_START] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_KNOCK_WINDOW_START
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_KNOCK_WINDOW_INPUT_END] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_KNOCK_WINDOW_END
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
    [CALCDATA_KNOCK_WINDOW_INPUT_ALLOWED] = {
        .parameter = {
            .address = CALCDATA_ADDRESS_BANK,
            .bank = {
                .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
                .parameter = ECU_CALCDATA_BANK_READ_PARAM_KNOCK_WINDOW_ALLOWED
            }
        },
        .time = CALCDATA_DEPENDENCY_CURRENT
    },
};

typedef enum {
  CALCDATA_KNOCK_WINDOW_STEP_ALLOWED = 0,
  CALCDATA_KNOCK_WINDOW_STEP_WRITE,
  CALCDATA_KNOCK_WINDOW_STEP_CYLINDER,
  CALCDATA_KNOCK_WINDOW_STEP_GLOBAL
}ecu_core_calcdata_knock_window_step_t;

typedef enum {
  CALCDATA_KNOCK_WINDOW_OUTPUT_ALLOWED = 0
}ecu_core_calcdata_knock_window_output_t;

static void knockwindow_allowed(ecu_core_ctx_t *ctx, const void *userdata);

static const ecu_core_calcdata_parameter_ref_t outputs[] = {
    [CALCDATA_KNOCK_WINDOW_OUTPUT_ALLOWED] = {
        .address = CALCDATA_ADDRESS_BANK,
        .bank = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_BANK,
            .parameter = ECU_CALCDATA_BANK_READ_PARAM_KNOCK_WINDOW_ALLOWED
        }
    }
};

typedef enum {
  CALCDATA_KNOCK_WINDOW_CYLINDER_OUTPUT_KNOCK_RETARD = 0
}ecu_core_calcdata_knock_window_cylinder_output_t;

static const ecu_core_calcdata_parameter_ref_t cylinder_outputs[] = {
    [CALCDATA_KNOCK_WINDOW_CYLINDER_OUTPUT_KNOCK_RETARD] = {
        .address = CALCDATA_ADDRESS_CYLINDER,
        .cylinder = {
            .instance_mode = CALCDATA_INSTANCE_CURRENT_CYLINDER,
            .parameter = ECU_CALCDATA_CYLINDER_READ_PARAM_KNOCK_RETARD
        }
    }
};

typedef enum {
  CALCDATA_KNOCK_INPUT_X,
  CALCDATA_KNOCK_INPUT_Y
}ecu_core_knock_input_t;

static error_t knock_window_cylinder_configure(const ecu_core_ctx_t *ctx, ecu_core_calcdata_builder_t *builder)
{
  const ecu_config_calcdata_t *config = &ctx->calibration->calcdata;
  ecu_cylinder_t cylinder = builder->instance->location.cylinder;
  const ecu_config_adaptation_t *binding = &config->adaptations.cylinder[CALCDATA_ADAPTATION_KNOCK_RETARD][cylinder];
  const ecu_config_calcdata_table_t *base;
  ecu_core_calcdata_dependency_t input;
  error_t err = E_OK;

  do {
    BREAK_IF(binding->calibration_table_index == ECU_CONFIG_CALIBRATION_TABLE_NONE);
    BREAK_IF_ACTION((uint32_t)binding->base >= CALCDATA_TABLE_COMMON_MAX, err = E_PARAM);
    base = &config->tables.common[binding->base];
    BREAK_IF_ACTION(base->type != CALCDATA_OUTPUT_TYPE_2D || binding->inherit_axes, err = E_PARAM);
    input.parameter = base->axis_x.parameter;
    input.time = base->axis_x.time;
    err = calcdata_builder_input(builder, &input);
    BREAK_IF(err != E_OK);
    input.parameter = base->axis_y.parameter;
    input.time = base->axis_y.time;
    err = calcdata_builder_input(builder, &input);
  } while(0);

  return err;
}

static void knock_window_cylinder(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;

  const ecu_config_adaptation_t *binding =
      &ctx->calibration->calcdata.adaptations.cylinder[CALCDATA_ADAPTATION_KNOCK_RETARD][step->location.cylinder];
  ecu_config_engine_runtime_t *runtime;
  ecu_adaptation_view_t view;
  float retard = 0.0f;

  if(step->inputs_count && binding->type == CALCDATA_CALIBRATION_TYPE_ADDITIVE &&
      step->inputs[CALCDATA_KNOCK_INPUT_X].value->valid && step->inputs[CALCDATA_KNOCK_INPUT_Y].value->valid &&
      ecu_config_global_get_engine_runtime_config(&runtime) == E_OK &&
      ecu_adaptation_get(&runtime->corrections, binding->calibration_table_index, &view) == E_OK) {
    retard = ecu_adaptation_lookup(binding, &view, step->inputs[CALCDATA_KNOCK_INPUT_X].value->value,
        step->inputs[CALCDATA_KNOCK_INPUT_Y].value->value);
  }
  calcdata_step_publish(ctx, step, CALCDATA_KNOCK_WINDOW_CYLINDER_OUTPUT_KNOCK_RETARD, (ecu_core_runtime_value_ctx_t) {
      .value = MAX(0.0f, retard),
      .valid = true
  });
}

typedef enum {
  CALCDATA_KNOCK_WINDOW_GLOBAL_OUTPUT_KNOCK_RETARD = 0
}ecu_core_calcdata_knock_window_global_output_t;

static const ecu_core_calcdata_parameter_ref_t global_outputs[] = {
    [CALCDATA_KNOCK_WINDOW_GLOBAL_OUTPUT_KNOCK_RETARD] = {
        .address = CALCDATA_ADDRESS_GLOBAL,
        .global = ECU_CALCDATA_GLOBAL_READ_PARAM_KNOCK_RETARD
    }
};

static error_t knock_window_global_configure(const ecu_core_ctx_t *ctx, ecu_core_calcdata_builder_t *builder)
{
  ecu_core_calcdata_dependency_t input = {
      .parameter = {
          .address = CALCDATA_ADDRESS_CYLINDER,
          .cylinder = {
              .instance_mode = CALCDATA_INSTANCE_FIXED,
              .parameter = ECU_CALCDATA_CYLINDER_READ_PARAM_KNOCK_RETARD
          }
      },
      .time = CALCDATA_DEPENDENCY_CURRENT
  };
  error_t err = E_OK;

  for(ecu_cylinder_t i = 0; i < ctx->plan_topology->cylinders_count; i++) {
    input.parameter.cylinder.instance = i;
    err = calcdata_builder_input(builder, &input);
    BREAK_IF(err != E_OK);
  }

  return err;
}

static void knock_window_global(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  const ecu_core_runtime_value_ctx_t *retard;
  ecu_core_runtime_value_ctx_t maximum = {0};

  for(uint32_t i = 0; i < step->inputs_count; i++) {
    retard = step->inputs[i].value;
    if(retard->valid) {
      maximum.value = MAX(maximum.value, retard->value);
      maximum.valid = true;
    }
  }

  calcdata_step_publish(ctx, step, CALCDATA_KNOCK_WINDOW_GLOBAL_OUTPUT_KNOCK_RETARD, maximum);
}

static const ecu_core_calcdata_step_t steps[] = {
    {
        .id = CALCDATA_KNOCK_WINDOW_STEP_ALLOWED,
        .scope = CALCDATA_SCOPE_BANK,
        .process = knockwindow_allowed,
        .dependencies = dependencies,
        .dependencies_count = CALCDATA_KNOCK_WINDOW_INPUT_ALLOWED,
        .outputs = outputs,
        .outputs_count = ITEMSOF(outputs)
    },
    {
        .id = CALCDATA_KNOCK_WINDOW_STEP_WRITE,
        .scope = CALCDATA_SCOPE_BANK,
        .process = knockwindow_write,
        .configure = knockwindow_write_configure,
        .dependencies = dependencies,
        .dependencies_count = ITEMSOF(dependencies)
    },
    {
        .id = CALCDATA_KNOCK_WINDOW_STEP_CYLINDER,
        .scope = CALCDATA_SCOPE_CYLINDER,
        .configure = knock_window_cylinder_configure,
        .process = knock_window_cylinder,
        .outputs = cylinder_outputs,
        .outputs_count = ITEMSOF(cylinder_outputs)
    },
    {
        .id = CALCDATA_KNOCK_WINDOW_STEP_GLOBAL,
        .scope = CALCDATA_SCOPE_GLOBAL,
        .process = knock_window_global,
        .configure = knock_window_global_configure,
        .outputs = global_outputs,
        .outputs_count = ITEMSOF(global_outputs)
    }
};

static const ecu_core_calcdata_node_t node_config = {
    .id = CALCDATA_NODE_KNOCK_WINDOW,
    .steps = steps,
    .steps_count = ITEMSOF(steps)
};

static error_t knockwindow_write_configure(const ecu_core_ctx_t *ctx, ecu_core_calcdata_builder_t *builder)
{
  ecu_core_calcdata_parameter_ref_t output = {
      .address = CALCDATA_ADDRESS_DIRECT,
      .direct.bitfield = {
          .entity = ECU_COMMON_ENTITY_TIMING,
          .type = ECU_TIMING_TYPE_KNOCKWINDOW,
          .instance = ECU_TIMING_KNOCKWINDOW_1,
          .read_write = ECU_COMMON_WRITE
      }
  };
  uint32_t count = ECU_TIMING_KNOCKWINDOW_WRITE_PARAM_B1_END - ECU_TIMING_KNOCKWINDOW_WRITE_PARAM_B1_START + 1;
  error_t err = E_OK;

  do {
    for(uint32_t i = 0; i < count; i++) {
      output.direct.bitfield.parameter = ECU_TIMING_KNOCKWINDOW_WRITE_PARAM_B1_START + builder->instance->location.bank * count + i;
      err = calcdata_builder_output(builder, &output);
      BREAK_IF(err != E_OK);
    }
  } while(0);

  return err;
}

static void knockwindow_allowed(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  const ecu_core_runtime_value_ctx_t *start = step->inputs[CALCDATA_KNOCK_WINDOW_INPUT_START].value;
  const ecu_core_runtime_value_ctx_t *end = step->inputs[CALCDATA_KNOCK_WINDOW_INPUT_END].value;

  calcdata_step_publish(ctx, step, CALCDATA_KNOCK_WINDOW_OUTPUT_ALLOWED, (ecu_core_runtime_value_ctx_t) {
      .value = start->valid && end->valid,
      .valid = true
  });
}

static void knockwindow_write(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  const ecu_core_runtime_value_ctx_t *start = step->inputs[CALCDATA_KNOCK_WINDOW_INPUT_START].value;
  const ecu_core_runtime_value_ctx_t *end = step->inputs[CALCDATA_KNOCK_WINDOW_INPUT_END].value;
  ecu_core_runtime_value_ctx_t *params = ctx->runtime.global.parameters_virtual[ECU_CORE_RUNTIME_PARAMS_VIRT_SOURCE_INTERNAL]
      .timings[ECU_TIMING_TYPE_KNOCKWINDOW][ECU_TIMING_KNOCKWINDOW_1].params[ECU_COMMON_WRITE] + step->location.bank * step->outputs_count;

  params[ECU_TIMING_KNOCKWINDOW_WRITE_PARAM_B1_ALLOWED] = *step->inputs[CALCDATA_KNOCK_WINDOW_INPUT_ALLOWED].value;
  params[ECU_TIMING_KNOCKWINDOW_WRITE_PARAM_B1_KNOCK_WINDOW_START] = *start;
  params[ECU_TIMING_KNOCKWINDOW_WRITE_PARAM_B1_KNOCK_WINDOW_END] = *end;
}

error_t calcdata_knock_window_get_node(const ecu_core_calcdata_node_t **node)
{
  error_t err = E_OK;

  do {
    BREAK_IF_ACTION(node == NULL, err = E_PARAM);
    *node = &node_config;
  } while(0);

  return err;
}
