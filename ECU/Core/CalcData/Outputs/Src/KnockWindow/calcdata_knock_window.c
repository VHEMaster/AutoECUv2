/*
 * calcdata_knock_window.c
 *
 *  Created on: Dec 23, 2026
 *      Author: VHEMaster
 */

#include "KnockWindow/calcdata_knock_window.h"
#include "calcdata_scheduler.h"
#include "config_global.h"

typedef enum {
  CALCDATA_KNOCK_WINDOW_INPUT_START = 0,
  CALCDATA_KNOCK_WINDOW_INPUT_END,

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
};

static const ecu_core_calcdata_step_t step_config = {
    .scope = CALCDATA_SCOPE_BANK,
    .process = knockwindow_write,
    .configure = knockwindow_write_configure,
    .dependencies = dependencies,
    .dependencies_count = ITEMSOF(dependencies)
};

static const ecu_core_calcdata_node_t node_config = {
    .id = CALCDATA_NODE_KNOCK_WINDOW,
    .steps = &step_config,
    .steps_count = 1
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

static void knockwindow_write(ecu_core_ctx_t *ctx, const void *userdata)
{
  const ecu_core_calcdata_instance_t *step = userdata;
  const ecu_core_runtime_value_ctx_t *start = step->inputs[CALCDATA_KNOCK_WINDOW_INPUT_START].value;
  const ecu_core_runtime_value_ctx_t *end = step->inputs[CALCDATA_KNOCK_WINDOW_INPUT_END].value;
  ecu_core_runtime_value_ctx_t *params = ctx->runtime.global.parameters_virtual[ECU_CORE_RUNTIME_PARAMS_VIRT_SOURCE_INTERNAL]
      .timings[ECU_TIMING_TYPE_KNOCKWINDOW][ECU_TIMING_KNOCKWINDOW_1].params[ECU_COMMON_WRITE] + step->location.bank * step->outputs_count;

  params[ECU_TIMING_KNOCKWINDOW_WRITE_PARAM_B1_ALLOWED].valid = true;
  params[ECU_TIMING_KNOCKWINDOW_WRITE_PARAM_B1_ALLOWED].value = start->valid && end->valid;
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
